#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <atomic>
#include <charconv>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace bible {

struct VerseNoteKey {
    std::wstring edition, book;  // Edition ID and canonical book key, not display names.
    int chapter = 0, verse = 0;
};

struct VerseNote {
    VerseNoteKey key;
    std::wstring text;
};

enum class VerseNotesStatus { Ok, Malformed, IoError, Busy, Invalid, Limit, Conflict };

struct VerseNotes {
    VerseNotesStatus status = VerseNotesStatus::Ok;
    std::vector<VerseNote> entries;
};

inline constexpr std::size_t max_verse_notes = 250;
inline constexpr std::size_t max_verse_note_units = 4096;

namespace notes_detail {
constexpr DWORD max_file_bytes = 8u * 1024u * 1024u;
constexpr std::string_view signature = "AlkitabKlasikNotes\t1\n";

class Handle {
public:
    explicit Handle(HANDLE value = INVALID_HANDLE_VALUE) : h(value) {}
    ~Handle() { close(); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    HANDLE get() const { return h; }
    explicit operator bool() const { return h != INVALID_HANDLE_VALUE; }
    void close() {
        if (*this) CloseHandle(h);
        h = INVALID_HANDLE_VALUE;
    }
private:
    HANDLE h;
};

inline bool ordinary_file(HANDLE h) {
    BY_HANDLE_FILE_INFORMATION info{};
    return GetFileType(h) == FILE_TYPE_DISK && GetFileInformationByHandle(h, &info) &&
           !(info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
}

inline bool valid(const VerseNoteKey& key) {
    if (key.edition.empty() || key.edition.size() > 16 || key.book.empty() || key.book.size() > 40 ||
        key.chapter <= 0 || key.chapter > 9999 || key.verse <= 0 || key.verse > 9999) return false;
    for (const wchar_t c : key.edition)
        if (!((c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9'))) return false;
    for (const wchar_t c : key.book)
        if (!((c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9'))) return false;
    return true;
}

inline auto identity(const VerseNoteKey& key) {
    return std::tie(key.edition, key.book, key.chapter, key.verse);
}

inline bool number(std::string_view field, int& value) {
    const auto result = std::from_chars(field.data(), field.data() + field.size(), value);
    return !field.empty() && result.ec == std::errc{} && result.ptr == field.data() + field.size() &&
           value > 0 && value <= 9999;
}

inline bool to_utf8(std::wstring_view input, std::string& output) {
    output.clear();
    if (input.empty() || input.size() > max_verse_note_units ||
        input.find(L'\0') != std::wstring_view::npos) return false;
    const auto units = static_cast<int>(input.size());
    const int len = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, input.data(), units,
                                        nullptr, 0, nullptr, nullptr);
    if (len <= 0) return false;
    output.resize(static_cast<std::size_t>(len));
    return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, input.data(), units,
                               output.data(), len, nullptr, nullptr) == len;
}

inline bool from_utf8(std::string_view input, std::wstring& output) {
    output.clear();
    if (input.empty() || input.size() > max_verse_note_units * 3 ||
        input.find('\0') != std::string_view::npos) return false;
    const auto bytes = static_cast<int>(input.size());
    const int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, input.data(), bytes, nullptr, 0);
    if (len <= 0 || static_cast<std::size_t>(len) > max_verse_note_units) return false;
    output.resize(static_cast<std::size_t>(len));
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, input.data(), bytes,
                               output.data(), len) == len;
}

inline void hex_append(std::string& target, std::string_view data) {
    constexpr char digits[] = "0123456789abcdef";
    for (const unsigned char c : data) {
        target.push_back(digits[c >> 4]);
        target.push_back(digits[c & 15]);
    }
}

inline int nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

inline bool note_row(std::string_view line, VerseNote& out) {
    std::string_view fields[5];
    for (int column = 0; column < 4; ++column) {
        const auto end = line.find('\t');
        if (end == std::string_view::npos) return false;
        fields[column] = line.substr(0, end);
        line.remove_prefix(end + 1);
    }
    fields[4] = line;
    if (fields[0].size() > 16 || fields[1].size() > 40 ||
        fields[4].empty() || (fields[4].size() & 1u) ||
        fields[4].size() > max_verse_note_units * 6) return false;

    out.key.edition.assign(fields[0].begin(), fields[0].end());
    out.key.book.assign(fields[1].begin(), fields[1].end());
    if (!number(fields[2], out.key.chapter) || !number(fields[3], out.key.verse) || !valid(out.key)) return false;

    std::string bytes;
    bytes.reserve(fields[4].size() / 2);
    for (std::size_t index = 0; index < fields[4].size(); index += 2) {
        const int a = nibble(fields[4][index]), b = nibble(fields[4][index + 1]);
        if (a < 0 || b < 0) return false;
        bytes.push_back(static_cast<char>(a * 16 + b));
    }
    return from_utf8(bytes, out.text);
}

inline VerseNotes parse(std::string_view data) {
    if (data.substr(0, signature.size()) != signature) return {VerseNotesStatus::Malformed, {}};
    data.remove_prefix(signature.size());
    VerseNotes result;
    using Identity = std::tuple<std::wstring, std::wstring, int, int>;
    std::set<Identity> seen;
    while (!data.empty()) {
        const auto end = data.find('\n');
        if (end == std::string_view::npos || result.entries.size() == max_verse_notes)
            return {VerseNotesStatus::Malformed, {}};
        VerseNote entry;
        if (!note_row(data.substr(0, end), entry) ||
            !seen.emplace(entry.key.edition, entry.key.book, entry.key.chapter, entry.key.verse).second)
            return {VerseNotesStatus::Malformed, {}};
        result.entries.push_back(std::move(entry));
        data.remove_prefix(end + 1);
    }
    return result;
}

inline bool serialize(const VerseNotes& notes, std::string& output) {
    output.assign(signature);
    for (const auto& row : notes.entries) {
        std::string bytes;
        if (!valid(row.key) || !to_utf8(row.text, bytes)) return false;
        for (const wchar_t c : row.key.edition) output.push_back(static_cast<char>(c));
        output.push_back('\t');
        for (const wchar_t c : row.key.book) output.push_back(static_cast<char>(c));
        output.push_back('\t');
        output += std::to_string(row.key.chapter);
        output.push_back('\t');
        output += std::to_string(row.key.verse);
        output.push_back('\t');
        hex_append(output, bytes);
        output.push_back('\n');
        if (output.size() > max_file_bytes) return false;
    }
    return true;
}

inline bool replace(const std::filesystem::path& path, const std::string& data) {
    static std::atomic<unsigned> nonce{0};
    for (int try_count = 0; try_count < 8; ++try_count) {
        auto temp = path;
        temp += L".pending-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
                std::to_wstring(GetTickCount64()) + L"-" + std::to_wstring(nonce.fetch_add(1));
        Handle stream(CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                  FILE_ATTRIBUTE_NORMAL, nullptr));
        if (!stream) {
            if (GetLastError() == ERROR_FILE_EXISTS) continue;
            return false;
        }
        DWORD n = 0;
        const auto bytes = static_cast<DWORD>(data.size());
        const bool written = WriteFile(stream.get(), data.data(), bytes, &n, nullptr) &&
                             n == bytes && FlushFileBuffers(stream.get());
        stream.close();
        if (written && MoveFileExW(temp.c_str(), path.c_str(),
                                   MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
        DeleteFileW(temp.c_str());  // Only the unique, successfully created temporary file.
        return false;
    }
    return false;
}
} // namespace notes_detail

// The local TSV is a private profile file, not a deliverable. Hex encoding keeps
// multiline Unicode unambiguous; it is not encryption.
inline VerseNotes load_verse_notes(const std::filesystem::path& path) {
    if (path.empty()) return {VerseNotesStatus::IoError, {}};
    notes_detail::Handle stream(CreateFileW(path.c_str(), GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, nullptr));
    if (!stream) {
        const auto error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) return {};
        return {VerseNotesStatus::IoError, {}};
    }
    LARGE_INTEGER length{};
    if (!notes_detail::ordinary_file(stream.get()) || !GetFileSizeEx(stream.get(), &length))
        return {VerseNotesStatus::IoError, {}};
    if (length.QuadPart <= 0 || length.QuadPart > notes_detail::max_file_bytes)
        return {VerseNotesStatus::Malformed, {}};
    std::string content(static_cast<std::size_t>(length.QuadPart), '\0');
    DWORD read = 0;
    const auto expected = static_cast<DWORD>(content.size());
    if (!ReadFile(stream.get(), content.data(), expected, &read, nullptr) || read != expected)
        return {VerseNotesStatus::IoError, {}};
    char extra = 0;
    if (!ReadFile(stream.get(), &extra, 1, &read, nullptr) || read)
        return {VerseNotesStatus::IoError, {}};
    return notes_detail::parse(content);
}

// Compare against the author's original note before updating; nullopt means
// it was absent. Empty text deletes that note only. Existing malformed data is
// never rewritten. The separate empty lock file remains in the private profile.
inline VerseNotesStatus write_verse_note(const std::filesystem::path& path, const VerseNoteKey& key,
                                          std::wstring_view text,
                                          std::optional<std::wstring_view> expected) {
    using Status = VerseNotesStatus;
    if (path.empty() || !notes_detail::valid(key)) return Status::Invalid;
    if (text.size() > max_verse_note_units) return Status::Limit;
    std::string encoded;
    if (!text.empty() && !notes_detail::to_utf8(text, encoded)) return Status::Invalid;
    std::error_code ec;
    const auto parent = path.parent_path();
    if (!parent.empty()) std::filesystem::create_directories(parent, ec);
    if (ec) return Status::IoError;

    auto lock_path = path;
    lock_path += L".lock";
    notes_detail::Handle lock(CreateFileW(lock_path.c_str(), GENERIC_READ | GENERIC_WRITE,
         FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    if (!lock || !notes_detail::ordinary_file(lock.get())) return Status::IoError;
    OVERLAPPED offset{};
    if (!LockFileEx(lock.get(), LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &offset)) {
        const auto error = GetLastError();
        return (error == ERROR_LOCK_VIOLATION || error == ERROR_IO_PENDING) ? Status::Busy : Status::IoError;
    }

    auto notes = load_verse_notes(path);
    if (notes.status != Status::Ok) return notes.status;
    auto item = notes.entries.begin();
    for (; item != notes.entries.end(); ++item)
        if (notes_detail::identity(item->key) == notes_detail::identity(key)) break;
    const bool exists = item != notes.entries.end();
    if (exists != expected.has_value() || (exists && std::wstring_view(item->text) != *expected))
        return Status::Conflict;
    if (text.empty()) {
        if (!exists) return Status::Ok;
        notes.entries.erase(item);
    } else if (exists) {
        if (std::wstring_view(item->text) == text) return Status::Ok;
        item->text.assign(text);
    } else {
        if (notes.entries.size() == max_verse_notes) return Status::Limit;
        notes.entries.push_back({key, std::wstring(text)});
    }
    if (!notes_detail::serialize(notes, encoded)) return Status::Limit;
    return notes_detail::replace(path, encoded) ? Status::Ok : Status::IoError;
}

} // namespace bible
