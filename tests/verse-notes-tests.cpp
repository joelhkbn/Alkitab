#include "../src/verse_notes.hpp"

#include <objbase.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
namespace fs = std::filesystem;
using Status = bible::VerseNotesStatus;
constexpr auto file_name = L"verse-notes.tsv";
constexpr auto bad_name = L"broken-notes.tsv";
constexpr auto full_name = L"full-notes.tsv";
int tests = 0;
int failures = 0;

void expect(bool ok, const char* label) {
    ++tests;
    if (!ok) {
        ++failures;
        std::cerr << "FAIL: " << label << '\n';
    }
}

class Profile {
public:
    Profile() {
        GUID id{};
        wchar_t id_text[39]{};
        if (FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id, id_text, 39))
            throw std::runtime_error("Could not generate temporary-profile GUID");
        path = fs::temp_directory_path() / (std::wstring(L"Ecun-VerseNotes-QA-") + id_text);
        if (!fs::create_directory(path))
            throw std::runtime_error("Could not create unique temporary profile");
    }
    ~Profile() {
        std::error_code ignored;
        for (const auto name : {file_name, bad_name, full_name}) {
            fs::remove(path / name, ignored);
            fs::remove(path / (std::wstring(name) + L".lock"), ignored);
        }
        fs::remove(path, ignored);  // Non-recursive: only our exact files and directory.
    }
    Profile(const Profile&) = delete;
    Profile& operator=(const Profile&) = delete;
    fs::path path;
};

bool has(const bible::VerseNotes& notes, const bible::VerseNoteKey& key, std::wstring_view text) {
    for (const auto& note : notes.entries) {
        if (note.key.edition == key.edition && note.key.book == key.book &&
            note.key.chapter == key.chapter && note.key.verse == key.verse && note.text == text) return true;
    }
    return false;
}

void write_blob(const fs::path& path, std::string_view value) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(value.data(), static_cast<std::streamsize>(value.size()));
    if (!out) throw std::runtime_error("Writing disposable note fixture failed");
}

std::string read_blob(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Reading disposable note fixture failed");
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
} // namespace

int main() {
    try {
        Profile profile;
        const auto notes_path = profile.path / file_name;
        const auto bad_path = profile.path / bad_name;
        const auto full_path = profile.path / full_name;
        const bible::VerseNoteKey ayt{L"AYT", L"yohanes", 3, 16};
        const bible::VerseNoteKey web{L"WEB", L"yohanes", 3, 16};
        const bible::VerseNoteKey other{L"AYT", L"yohanes", 3, 17};
        const std::wstring original = L"\u201cCatatan sintetis\u201d\r\n"
                                      L"caf\u00e9\tcafe\u0301 \U0001f4d6\n"
                                      L"baris terakhir\r";
        const std::wstring edited = L"Isi tes sudah berubah.\r\nBaris kedua.";

        const auto missing = bible::load_verse_notes(notes_path);
        expect(missing.status == Status::Ok && missing.entries.empty() && !fs::exists(notes_path),
               "a missing store loads empty without creating data");
        expect(bible::write_verse_note(notes_path, ayt, original, std::nullopt) == Status::Ok,
               "new note can be created with no prior value");
        const auto after_create = bible::load_verse_notes(notes_path);
        expect(after_create.status == Status::Ok && after_create.entries.size() == 1 &&
               has(after_create, ayt, original),
               "Unicode, combining marks, non-BMP, tab and newline forms round-trip exactly");

        expect(bible::write_verse_note(notes_path, web, L"Different edition note", std::nullopt) == Status::Ok,
               "same canonical reference can have a separate WEB note");
        expect(bible::write_verse_note(notes_path, other, L"Different verse note", std::nullopt) == Status::Ok,
               "adjacent verse gets its own independent note");
        const auto after_multiple = bible::load_verse_notes(notes_path);
        expect(after_multiple.status == Status::Ok && after_multiple.entries.size() == 3 &&
               has(after_multiple, ayt, original) && has(after_multiple, web, L"Different edition note") &&
               has(after_multiple, other, L"Different verse note"),
               "edition and exact verse number remain part of the identity");

        expect(bible::write_verse_note(notes_path, ayt, edited, original) == Status::Ok,
               "matching original note allows an edit");
        const auto fresh_contents = read_blob(notes_path);
        expect(bible::write_verse_note(notes_path, ayt, L"Stale editor attempted this", original) == Status::Conflict &&
               read_blob(notes_path) == fresh_contents,
               "stale edit is rejected without modifying file bytes");
        expect(bible::write_verse_note(notes_path, ayt, L"Stale creation", std::nullopt) == Status::Conflict &&
               read_blob(notes_path) == fresh_contents,
               "caller that observed an empty note cannot replace a newer note");
        expect(bible::write_verse_note(notes_path, ayt, L"", original) == Status::Conflict &&
               read_blob(notes_path) == fresh_contents,
               "stale clear cannot remove updated note");
        expect(bible::write_verse_note(notes_path, ayt, L"", edited) == Status::Ok,
               "empty text with matching original deletes that note");
        const auto after_delete = bible::load_verse_notes(notes_path);
        expect(after_delete.status == Status::Ok && after_delete.entries.size() == 2 &&
               !has(after_delete, ayt, edited) && has(after_delete, web, L"Different edition note") &&
               has(after_delete, other, L"Different verse note"),
               "deleting one note preserves notes belonging to the other verse and edition");
        expect(bible::write_verse_note(notes_path, ayt, edited, original) == Status::Conflict,
               "stale edit cannot resurrect a deleted note");
        const auto after_clear_bytes = read_blob(notes_path);
        expect(bible::write_verse_note(notes_path, ayt, L"", std::nullopt) == Status::Ok &&
               read_blob(notes_path) == after_clear_bytes,
               "clearing absent note is a no-op");

        {
            const HANDLE locked = CreateFileW(notes_path.c_str(), GENERIC_READ, FILE_SHARE_READ,
                                               nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (locked == INVALID_HANDLE_VALUE) throw std::runtime_error("Could not lock disposable store");
            const auto status = bible::write_verse_note(notes_path, web, L"Locked write", L"Different edition note");
            CloseHandle(locked);
            expect(status == Status::IoError && read_blob(notes_path) == after_clear_bytes,
                   "failed atomic replacement on a locked store preserves prior bytes");
        }

        const std::string broken = "AlkitabKlasikNotes\t1\nAYT\tyohanes\t3\t16\tzz\n";
        write_blob(bad_path, broken);
        const auto bad = bible::load_verse_notes(bad_path);
        expect(bad.status == Status::Malformed && bad.entries.empty(), "invalid encoded body is detected");
        expect(bible::write_verse_note(bad_path, ayt, L"Must not overwrite", std::nullopt) == Status::Malformed &&
               read_blob(bad_path) == broken, "malformed store remains byte-for-byte unchanged");
        const std::string duplicate =
            "AlkitabKlasikNotes\t1\nAYT\tyohanes\t3\t16\t61\nAYT\tyohanes\t3\t16\t62\n";
        write_blob(bad_path, duplicate);
        expect(bible::write_verse_note(bad_path, other, L"Must not overwrite", std::nullopt) == Status::Malformed &&
               read_blob(bad_path) == duplicate, "duplicated keys in source are not silently collapsed");
        const std::string truncated = "AlkitabKlasikNotes\t1\nAYT\tyohanes\t3\t16\t61";
        write_blob(bad_path, truncated);
        expect(bible::write_verse_note(bad_path, other, L"Must not overwrite", std::nullopt) == Status::Malformed &&
               read_blob(bad_path) == truncated, "a partial final line is not mistaken for a valid writable store");

        const std::wstring too_long(bible::max_verse_note_units + 1, L'x');
        expect(bible::write_verse_note(notes_path, ayt, too_long, std::nullopt) == Status::Limit &&
               read_blob(notes_path) == after_clear_bytes, "oversize note is refused without altering existing notes");
        expect(bible::write_verse_note(notes_path, ayt, std::wstring_view(L"a\0b", 3), std::nullopt) == Status::Invalid &&
               read_blob(notes_path) == after_clear_bytes, "embedded NUL is not stored");
        expect(bible::write_verse_note(notes_path, {L"AYT", L"yohanes", 3, 0}, L"Not a verse", std::nullopt) == Status::Invalid,
               "notes are explicitly attached to a positive verse");

        std::string full = "AlkitabKlasikNotes\t1\n";
        for (std::size_t i = 1; i <= bible::max_verse_notes; ++i)
            full += "AYT\tmazmur\t119\t" + std::to_string(i) + "\t61\n";
        write_blob(full_path, full);
        expect(bible::write_verse_note(full_path, ayt, L"Over capacity", std::nullopt) == Status::Limit &&
               read_blob(full_path) == full, "capacity refusal does not evict any existing items");
    } catch (const std::exception& e) {
        std::cerr << "Could not execute isolated fixture: " << e.what() << '\n';
        return 2;
    }

    std::cout << (tests - failures) << '/' << tests << " verse-note checks passed.\n";
    return failures ? 1 : 0;
}
