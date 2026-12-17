#include "reader.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {
int failures = 0;
int cases = 0;

void expect(bool condition, const char* description) {
    ++cases;
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << description << '\n';
    }
}

struct Fixture {
    std::filesystem::path path;
    explicit Fixture(std::string_view content) {
        const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
        path = std::filesystem::current_path() /
               ("alkitab_reader_fixture_" + std::to_string(tick) + ".tsv");
        std::ofstream output(path, std::ios::binary | std::ios::out);
        output.write(content.data(), static_cast<std::streamsize>(content.size()));
        if (!output) throw std::runtime_error("Could not write TSV fixture");
    }
    ~Fixture() {
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
    }
    Fixture(const Fixture&) = delete;
    Fixture& operator=(const Fixture&) = delete;
};

std::vector<std::wstring> matches(const bible::Data& data, const std::wstring& query) {
    std::vector<std::wstring> output;
    for (const auto index : bible::search(data, query)) {
        if (index >= data.verses.size()) {
            expect(false, "search result index is within the data");
            continue;
        }
        output.emplace_back(bible::reference(data.verses[index]));
    }
    return output;
}
} // namespace

int main() {
    try {
        const Fixture fixture{
            "\xEF\xBB\xBF" "Kejadian\t1\t1\tBaris uji pembuka.\r\n"
            "Yohanes\t1\t1\tini adalah frasa uji pertama.\r\n"
            "Yohanes\t1\t2\tini adalah frasa uji kedua: \xE2\x80\x9C" "Damai\xE2\x80\x9D" ".\r\n"
            "Yohanes\t1\t3\tBaris uji ketiga: kafe\xC3\xA9.\r\n"
            "Yohanes\t2\t1\tBaris uji pasal dua.\r\n"
            "1 Yohanes\t1\t1\tBaris uji surat pertama.\r\n"
            "Yoh\t1\t2\tDuplicate alias.\r\n"
            "Yohanes\t1\t4\tBad UTF-8: \xFF.\r\n"
            "kekurangan-kolom\t1\t2\r\n"
            "Yohanes\tbukan-angka\t4\tInvalid chapter.\r\n"
            "Yohanes\t1\tbukan-angka\tInvalid verse.\r\n"
            "Yohanes\t0\t1\tInvalid chapter zero.\r\n"
            "Yohanes\t1\t0\tInvalid verse zero.\r\n"
        };
        const auto data = bible::load(fixture.path);
        expect(!data.sample, "valid fixture is treated as supplied data");
        expect(data.verses.size() == 6, "valid rows retained; malformed, duplicate and invalid UTF-8 rows ignored");

        if (data.verses.size() >= 3) {
            expect(data.verses[2].text.find(L"\u201cDamai\u201d") != std::wstring::npos,
                   "UTF-8 smart quotes round-trip into loaded text");
        }
        expect(matches(data, L"Yohanes 1:2") == std::vector<std::wstring>{L"Yohanes 1:2"},
               "full book name and verse resolve exactly");
        expect(matches(data, L"yOh 1:2") == std::vector<std::wstring>{L"Yohanes 1:2"},
               "short reference is case-insensitive");
        expect(matches(data, L"Yoh 1:1-3") ==
                   (std::vector<std::wstring>{L"Yohanes 1:1", L"Yohanes 1:2", L"Yohanes 1:3"}),
               "one-chapter range resolves in verse order");
        expect(matches(data, L"Yoh 1:1\u20133") ==
                   (std::vector<std::wstring>{L"Yohanes 1:1", L"Yohanes 1:2", L"Yohanes 1:3"}),
               "en dash matches the same inclusive range");
        expect(matches(data, L"1 Yoh 1:1") == std::vector<std::wstring>{L"1 Yohanes 1:1"},
               "number prefix distinguishes a letter from the gospel");
        expect(matches(data, L"  Yoh 1  ").size() == 3, "chapter-only lookup tolerates edge spaces");
        expect(matches(data, L"\u201cDAMAI\u201d") == std::vector<std::wstring>{L"Yohanes 1:2"},
               "phrase honors UTF-8 punctuation and folds ASCII case");
        expect(matches(data, L"KAFE\u00c9") == std::vector<std::wstring>{L"Yohanes 1:3"},
               "Latin-1 accent survives casefold");
        expect(matches(data, L"Yoh 1:99").empty(), "missing verse does not resolve to another verse");
        expect(matches(data, L"FRASA UJI") ==
                   (std::vector<std::wstring>{L"Yohanes 1:1", L"Yohanes 1:2"}),
               "phrase search is case-insensitive");
        expect(matches(data, L"kata-tidak-ada").empty(), "phrase with no matches returns nothing");

        expect(matches(data, L"Yoh 1 ayat 2") == std::vector<std::wstring>{L"Yohanes 1:2"},
               "Indonesian ayat separator resolves the requested verse");
        expect(matches(data, L"Yoh pasal 1 AYAT 2") == std::vector<std::wstring>{L"Yohanes 1:2"},
               "Indonesian pasal and ayat labels are accepted case-insensitively");
        expect(matches(data, L"Yoh 1 2") == std::vector<std::wstring>{L"Yohanes 1:2"},
               "space separator resolves chapter and verse");
        expect(matches(data, L"Yoh 1:2\u20132:1") ==
                   (std::vector<std::wstring>{L"Yohanes 1:2", L"Yohanes 1:3", L"Yohanes 2:1"}),
               "range can cross a chapter and includes both endpoints");
        expect(matches(data, L"Yoh 1:1\u22123").size() == 3,
               "Unicode minus works as a pasted range separator");
        expect(matches(data, L"Yoh 2:1-1:3").empty(), "reversed cross-chapter range is invalid");
        expect(matches(data, L"Yoh 1:3-1").empty(), "reversed verse range is invalid");
        expect(matches(data, L"Yoh 1:0002").empty(), "verse numbers are limited to three digits");
        const bible::Data unsorted{{{L"Yohanes", 2, 1, L"Third"},
                                    {L"Yohanes", 1, 3, L"Second"},
                                    {L"Yohanes", 1, 2, L"First"}}, false};
        expect(matches(unsorted, L"Yoh 1:2-2:1") ==
                   (std::vector<std::wstring>{L"Yohanes 1:2", L"Yohanes 1:3", L"Yohanes 2:1"}),
               "references are chronologically sorted even when imported rows are not");
        const bible::Data aliases{{{L"1 Korintus", 13, 4, L"First"},
                                  {L"2 Tesalonika", 2, 3, L"Second"},
                                  {L"Zakharia", 1, 1, L"Third"}}, false};
        expect(matches(aliases, L"1 Corinthians 13:4").size() == 1,
               "full English Corinthians name matches Indonesian book index");
        expect(matches(aliases, L"2 Thessalonians 2:3").size() == 1,
               "full English Thessalonians name matches Indonesian book index");
        expect(matches(aliases, L"Zakaria 1:1") == std::vector<std::wstring>{L"Zakharia 1:1"},
               "alternate Zakharia spelling matches the canonical book");


        expect(matches(data, L"Yoh1:2") == std::vector<std::wstring>{L"Yohanes 1:2"},
               "compact reference without a separating space resolves");
        expect(matches(data, L"1Yoh1:1") == std::vector<std::wstring>{L"1 Yohanes 1:1"},
               "compact numbered book still resolves to the letter");
        expect(matches(data, L"Yoh.\u00a01\u00a0:\u00a02") == std::vector<std::wstring>{L"Yohanes 1:2"},
               "a dotted abbreviation accepts pasted non-breaking spaces");
        expect(matches(data, L"(Yoh. 1:2)") == std::vector<std::wstring>{L"Yohanes 1:2"},
               "balanced outer parentheses are accepted for a whole reference");
        expect(matches(data, L"[Yoh 1:2]") == std::vector<std::wstring>{L"Yohanes 1:2"},
               "balanced outer brackets are accepted for a whole reference");
        expect(matches(data, L"\u202dYoh.\u202c \u202d1\u202c:\u202d2\u202c").size() == 1,
               "bidi formatting marks from copy/paste do not break references");
        expect(matches(data, L"Yoh\u200b1:2").size() == 1, "zero-width separator between book and chapter works");
        expect(matches(data, L"Yoh\uff0e 1\uff1a2").size() == 1, "fullwidth dot and colon are recognized");
        expect(matches(data, L"(Yoh 1:2]").empty() && matches(data, L"(Yoh 1:2").empty() &&
                   matches(data, L"Yoh 1:2)").empty(),
               "unbalanced or mismatched wrappers are not accepted");
        expect(matches(data, L"lihat (Yoh 1:2)").empty() && matches(data, L"Yoh 1:2 TB").empty(),
               "a wrapped reference inside a phrase or with an edition suffix is not silently extracted");
        const bible::Data punctuation{{{L"Yohanes",1,2,L"isi [uji] tetap persis\uff1a \u202dhai"}}, false};
        expect(matches(punctuation, L"[uji]").size() == 1 &&
                   matches(punctuation, L"persis\uff1a \u202dhai").size() == 1 &&
                   matches(punctuation, L"persis: hai").empty(),
               "keyword search still preserves punctuation and formatting exactly");


        const Fixture malformed{"Yohanes\t0\t3\tInvalid.\nnot-TSV\n"};
        const auto fallback = bible::load(malformed.path);
        expect(fallback.sample, "entirely malformed data keeps the default no-edition flag");
        expect(fallback.verses.empty(), "malformed source is not presented as scripture");

        const auto missing = bible::load(fixture.path.wstring() + L".not-present");
        expect(missing.sample, "missing data keeps the default no-edition flag");
        expect(missing.verses.empty(), "missing file does not produce scripture in the loader");
    } catch (const std::exception& error) {
        std::cerr << "Test initialization failed: " << error.what() << '\n';
        return 2;
    }
    std::cout << (cases - failures) << '/' << cases << " checks passed.\n";
    return failures == 0 ? 0 : 1;
}
