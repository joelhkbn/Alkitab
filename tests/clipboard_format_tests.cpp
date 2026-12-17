#include "../src/clipboard_format.hpp"

#include <cstddef>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {
int failures = 0;
int checks = 0;

void expect(bool ok, const char* label) {
    ++checks;
    if (!ok) {
        ++failures;
        std::cerr << "FAIL: " << label << '\n';
    }
}

void expect_payload(const std::optional<bible::CopyPayload>& payload,
                    std::wstring_view expected_reference,
                    std::wstring_view expected_text,
                    const char* label) {
    expect(payload && payload->reference == expected_reference &&
           payload->text == expected_text, label);
}

void expect_invalid(const bible::Data& data, const std::vector<std::size_t>& selection,
                    std::wstring_view edition, const char* label) {
    expect(!bible::format_selection_copy(data, selection, edition), label);
}

bool uses_only_crlf(const std::wstring& text) {
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == L'\r' && (i + 1 >= text.size() || text[i + 1] != L'\n')) return false;
        if (text[i] == L'\n' && (i == 0 || text[i - 1] != L'\r')) return false;
    }
    return true;
}
} // namespace

int main() {
    const bible::Data fixture{{
        {L"Matius", 17, 20, L"Isi pertama."},
        {L"Matius", 17, 22, L"Isi kedua."},
        {L"Matius", 17, 23, L"Isi ketiga."},
        {L"Matius", 18, 1, L"Pasal berikutnya."},
        {L"Markus", 17, 24, L"Kitab berbeda (data sintetis)."},
        {L"1 Yohanes", 1, 1, L"\u201cDamai\u201d \u2022 caf\u00e9 \u2022 cafe\u0301 \U0001f4d6"},
        {L"Yohanes", 1, 5, L"baris 1\nbaris 2\rbaris 3\r\n\r\nbaris 5\r"},
        {L"Roma", 8, 1, L"  <teks apa adanya>  "},
        {L"Roma", 8, 0, L"Nomor ayat nol."},
        {L"Roma", 8, -1, L"Nomor ayat negatif."},
        {L"Roma", 8, 2, std::wstring(L"abc\0def", 7)},
    }, false};

    expect_payload(bible::format_selection_copy(fixture, {1}, L"AYT"),
                   L"Matius 17:22", L"Matius 17:22 (AYT)\r\nIsi kedua.",
                   "single verse has no duplicated number or trailing line break");
    expect_payload(bible::format_selection_copy(fixture, {1, 2}, L"WEB"),
                   L"Matius 17:22\u201323",
                   L"Matius 17:22\u201323 (WEB)\r\n22 Isi kedua.\r\n23 Isi ketiga.",
                   "consecutive verses use en dash heading and one numbered line per verse");
    expect_payload(bible::format_selection_copy(fixture, {0, 1, 2}, L"AGS"),
                   L"Matius 17:20\u201323",
                   L"Matius 17:20\u201323 (AGS)\r\n20 Isi pertama.\r\n22 Isi kedua.\r\n23 Isi ketiga.",
                   "sparse range preserves actual verse numbers and never fabricates verse 21");
    expect_payload(bible::format_selection_copy(fixture, {5}, L"DEMO"),
                   L"1 Yohanes 1:1",
                   L"1 Yohanes 1:1 (DEMO)\r\n\u201cDamai\u201d \u2022 caf\u00e9 \u2022 cafe\u0301 \U0001f4d6",
                   "numbered-book reference and Unicode code units preserved exactly");
    const auto mixed_ending = bible::format_selection_copy(fixture, {6}, L"AYT");
    expect_payload(mixed_ending,
                   L"Yohanes 1:5",
                   L"Yohanes 1:5 (AYT)\r\nbaris 1\r\nbaris 2\r\nbaris 3\r\n\r\nbaris 5\r\n",
                   "normalizes mixed LF CR CRLF without collapsing blank or trailing lines");
    expect(mixed_ending && uses_only_crlf(mixed_ending->text), "no bare LF or CR remains");
    expect_payload(bible::format_selection_copy(fixture, {7}, L"AYT"),
                   L"Roma 8:1", L"Roma 8:1 (AYT)\r\n  <teks apa adanya>  ",
                   "plain-text formatting preserves user-visible spaces and angle brackets");

    expect_invalid(fixture, {}, L"AYT", "empty selection");
    expect_invalid(bible::Data{}, {0}, L"AYT", "selection with no source data");
    expect_invalid(fixture, {fixture.verses.size()}, L"AYT", "one-past-end selection");
    expect_invalid(fixture, {0, fixture.verses.size()}, L"AYT", "out-of-bounds index after valid one");
    expect_invalid(fixture, {static_cast<std::size_t>(-1)}, L"AYT", "wrapped negative selection index");
    expect_invalid(fixture, {0, 0}, L"AYT", "duplicate verse in selection");
    expect_invalid(fixture, {1, 0}, L"AYT", "reversed verse ordering");
    expect_invalid(fixture, {2, 3}, L"AYT", "cross-chapter input");
    expect_invalid(fixture, {2, 4}, L"AYT", "mixed-book input even when chapter and ascending numbers match");
    expect_invalid(fixture, {8}, L"AYT", "verse zero is not a verse");
    expect_invalid(fixture, {9}, L"AYT", "negative verse is invalid");
    expect_invalid(fixture, {10}, L"AYT", "embedded NUL in verse content");
    expect_invalid(fixture, {7, 10}, L"AYT", "embedded NUL after an otherwise valid selected verse");
    expect_invalid(fixture, {0}, L"", "missing edition label");
    expect_invalid(fixture, {0}, L"AYT\nlain", "line feed in edition label");
    expect_invalid(fixture, {0}, L"AYT\tlain", "tab in edition label");
    expect_invalid(fixture, {0}, std::wstring_view(L"AYT\0X", 5), "embedded NUL in edition label");
    expect_invalid(fixture, {0}, L"AYT\x001b" L"lain", "escape character in edition label");

    expect_invalid(fixture, {0}, L"AYT\x007f" L"lain", "DEL in edition label");
    expect_invalid(fixture, {0}, std::wstring(33, L'A'), "edition longer than 32 code units");
    expect_payload(bible::format_selection_copy(fixture, {0}, std::wstring(32, L'A')),
                   L"Matius 17:20",
                   L"Matius 17:20 (" + std::wstring(32, L'A') + L")\r\nIsi pertama.",
                   "edition of exactly 32 code units is accepted");

    const bible::Data invalid_reference{{
        {L"", 1, 1, L"Missing book name."},
        {L"Yohanes\nJudul paksa", 1, 1, L"Newline in book name."},
        {L"Yohanes\x007f", 1, 1, L"DEL in book name."},
        {L"Yohanes", 0, 1, L"Zero chapter."},
    }, false};
    expect_invalid(invalid_reference, {0}, L"AYT", "empty book display");
    expect_invalid(invalid_reference, {1}, L"AYT", "line break in book display");
    expect_invalid(invalid_reference, {2}, L"AYT", "DEL in book display");
    expect_invalid(invalid_reference, {3}, L"AYT", "chapter zero");

    const bible::Data multiline_range{{
        {L"Yohanes", 1, 1, L"Pertama\r"},
        {L"Yohanes", 1, 2, L"Kedua\nlanjutan\r\nakhir"},
    }, false};
    expect_payload(bible::format_selection_copy(multiline_range, {0, 1}, L"WEB"),
                   L"Yohanes 1:1\u20132",
                   L"Yohanes 1:1\u20132 (WEB)\r\n1 Pertama\r\n\r\n2 Kedua\r\nlanjutan\r\nakhir",
                   "verse separator is retained independently of a body's final newline");

    std::cout << checks - failures << '/' << checks << " clipboard format checks passed.\n";
    return failures == 0 ? 0 : 1;
}
