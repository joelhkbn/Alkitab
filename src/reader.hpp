#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace bible {

struct Verse {
    std::wstring book;
    int chapter;
    int number;
    std::wstring text;
};

struct Data {
    std::vector<Verse> verses;
    bool sample = true;
};

namespace detail {

inline bool space(wchar_t c) {
    return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n' ||
           c == L'\u00a0' || c == L'\u2007' || c == L'\u202f';
}

inline std::wstring_view trim(std::wstring_view s) {
    while (!s.empty() && space(s.front())) s.remove_prefix(1);
    while (!s.empty() && space(s.back())) s.remove_suffix(1);
    return s;
}

inline wchar_t lower(wchar_t c) {
    if ((c >= L'A' && c <= L'Z') || (c >= L'\u00c0' && c <= L'\u00d6') ||
        (c >= L'\u00d8' && c <= L'\u00de')) return static_cast<wchar_t>(c + 32);
    if (c < 128) return c;
    return static_cast<wchar_t>(std::towlower(c));
}

inline std::wstring fold(std::wstring_view in) {
    std::wstring out;
    out.reserve(in.size());
    for (auto c : in) {
        if (space(c)) {
            if (!out.empty() && out.back() != L' ') out += L' ';
        } else out += lower(c);
    }
    if (!out.empty() && out.back() == L' ') out.pop_back();
    return out;
}

inline std::wstring book_key(std::wstring_view in) {
    const auto folded = fold(in);
    std::wstring key;
    for (auto c : folded) if (c != L' ' && c != L'.' && c != L'-') key += c;
    // Each row begins with the stable Indonesian canonical key.
    static constexpr std::wstring_view aliases[] = {
        L"kejadian kej ge gen genesis", L"keluaran kel ex exo exodus",
        L"imamat im lev leviticus", L"bilangan bil num numbers",
        L"ulangan ul deut deuteronomy", L"yosua yos josh joshua",
        L"hakimhakim hak judg judges", L"rut ruth",
        L"1samuel 1sam", L"2samuel 2sam", L"1rajaraja 1raj 1kings", L"2rajaraja 2raj 2kings",
        L"1tawarikh 1taw 1chr 1chronicles", L"2tawarikh 2taw 2chr 2chronicles",
        L"ezra ezr", L"nehemia neh nehemiah", L"ester est esther",
        L"ayub ayb job", L"mazmur mzm maz ps psa psalm psalms",
        L"amsal ams pro prov proverbs", L"pengkhotbah pkh pengk eccl ecclesiastes",
        L"kidungagung kid kidung song songofsongs songofsolomon",
        L"yesaya yes isa isaiah", L"yeremia yer jer jeremiah",
        L"ratapan rat lam lamentations", L"yehezkiel yeh ezek ezekiel",
        L"daniel dan", L"hosea hos", L"yoel joe joel", L"amos am",
        L"obaja ob obad obadiah", L"yunus yun jonah",
        L"mikha mik mic micah", L"nahum nah",
        L"habakuk hab habakkuk", L"zefanya zef zeph zephaniah",
        L"hagai hag haggai", L"zakharia zakaria zak zakh zech zechariah", L"maleakhi mal malachi",
        L"matius mat mt matt matthew", L"markus mrk mk mar mark", L"lukas luk lk luke",
        L"yohanes yoh joh jn jhn john", L"kisahpararasul kis kisah acts",
        L"roma rom rm romans", L"1korintus 1kor 1co 1cor 1corinthians", L"2korintus 2kor 2co 2cor 2corinthians",
        L"galatia gal galatians", L"efesus ef eph ephesians",
        L"filipi flp phil philippians", L"kolose kol col colossians",
        L"1tesalonika 1tes 1th 1thess 1thessalonians", L"2tesalonika 2tes 2th 2thess 2thessalonians",
        L"1timotius 1tim 1timothy", L"2timotius 2tim 2timothy", L"titus tit",
        L"filemon flm phlm philemon", L"ibrani ibr heb hebrews",
        L"yakobus yak jas james", L"1petrus 1ptr 1pe 1pet 1peter", L"2petrus 2ptr 2pe 2pet 2peter",
        L"1yohanes 1yoh 1jn 1john", L"2yohanes 2yoh 2jn 2john", L"3yohanes 3yoh 3jn 3john",
        L"yudas yud jude", L"wahyu why rev revelation",
    };
    for (const auto row : aliases) {
        if (key.size() > row.size()) continue;
        const auto first_space = row.find(L' ');
        auto left = row;
        while (!left.empty()) {
            const auto end = left.find(L' ');
            if (left.substr(0, end) == key) return std::wstring(row.substr(0, first_space));
            if (end == std::wstring_view::npos) break;
            left.remove_prefix(end + 1);
        }
    }
    return key;
}

inline bool decode_utf8(std::string_view s, std::wstring& out) {
    out.clear();
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size();) {
        const auto lead = static_cast<unsigned char>(s[i++]);
        std::uint32_t cp = lead;
        unsigned extra = 0;
        std::uint32_t least = 0;
        if (lead < 0x80) {}
        else if (lead >= 0xc2 && lead <= 0xdf) { cp = lead & 0x1f; extra = 1; least = 0x80; }
        else if (lead >= 0xe0 && lead <= 0xef) { cp = lead & 0x0f; extra = 2; least = 0x800; }
        else if (lead >= 0xf0 && lead <= 0xf4) { cp = lead & 0x07; extra = 3; least = 0x10000; }
        else return false;
        if (extra > s.size() - i) return false;
        while (extra-- != 0) {
            const auto c = static_cast<unsigned char>(s[i++]);
            if ((c & 0xc0) != 0x80) return false;
            cp = (cp << 6) | (c & 0x3f);
        }
        if (cp < least || cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff) ||
            (cp < 0x20 && cp != 0x09) || (cp >= 0x7f && cp <= 0x9f)) return false;
        if constexpr (sizeof(wchar_t) == 2) {
            if (cp > 0xffff) {
                cp -= 0x10000;
                out += static_cast<wchar_t>(0xd800 + (cp >> 10));
                out += static_cast<wchar_t>(0xdc00 + (cp & 0x3ff));
                continue;
            }
        }
        out += static_cast<wchar_t>(cp);
    }
    return true;
}

inline bool digit(wchar_t c) { return c >= L'0' && c <= L'9'; }

inline bool read_positive(std::wstring_view& s, int& out) {
    s = trim(s);
    out = 0;
    if (s.empty() || !digit(s.front())) return false;
    unsigned digits = 0;
    while (!s.empty() && digit(s.front())) {
        if (++digits > 3) return false;
        out = out * 10 + (s.front() - L'0');
        s.remove_prefix(1);
    }
    s = trim(s);
    return out > 0;
}

inline bool positive_field(std::wstring_view s, int& out) {
    return read_positive(s, out) && s.empty();
}

struct Ref {
    std::wstring key;
    int chapter = 0;
    int first = 0;
    int last = 999;
    int last_chapter = 0;
    std::wstring book;
};

inline bool dash(wchar_t c) {
    return c == L'-' || c == L'\u2011' || c == L'\u2012' ||
           c == L'\u2013' || c == L'\u2014' || c == L'\u2212';
}

inline bool read_word(std::wstring_view& s, std::wstring_view word) {
    if (s.size() <= word.size() || !space(s[word.size()])) return false;
    for (std::size_t i = 0; i < word.size(); ++i)
        if (lower(s[i]) != word[i]) return false;
    s = trim(s.substr(word.size()));
    return true;
}

inline bool ref_format_mark(wchar_t c) {
    return c == L'\u061c' || c == L'\u200e' || c == L'\u200f' ||
           (c >= L'\u202a' && c <= L'\u202e') ||
           (c >= L'\u2066' && c <= L'\u2069') || c == L'\ufeff';
}

inline bool normalize_ref_char(wchar_t c) {
    return ref_format_mark(c) || c == L'\u200b' ||
           c == L'\uff1a' || c == L'\uff0e';
}

inline bool parse_ref(std::wstring_view in, Ref& out) {
    if (in.size() > 4096) return false;
    std::wstring clean;
    // Restrict paste normalization to references; text search retains original punctuation.
    bool needs_clean = false;
    for (const auto c : in) if (normalize_ref_char(c)) { needs_clean = true; break; }
    if (needs_clean) {
        clean.reserve(in.size());
        for (auto c : in) {
            if (ref_format_mark(c)) continue;
            if (c == L'\u200b') c = L' ';
            else if (c == L'\uff1a') c = L':';
            else if (c == L'\uff0e') c = L'.';
            clean += c;
        }
        in = clean;
    }
    in = trim(in);
    if (in.empty()) return false;
    if ((in.front() == L'(' && in.back() == L')') ||
        (in.front() == L'[' && in.back() == L']'))
        in = trim(in.substr(1, in.size() - 2));
    if (in.empty() || in.find_first_of(L"()[]") != std::wstring_view::npos) return false;

    std::size_t i = 0;
    while (i < in.size() && digit(in[i])) ++i; // optional numbered-book prefix
    const auto letter_start = i;
    while (i < in.size() && !digit(in[i])) ++i;
    if (i == in.size() || i == letter_start) return false;
    auto book = trim(in.substr(0, i));
    if (book.size() > 6 && fold(book.substr(book.size() - 5)) == L"pasal" &&
        space(book[book.size() - 6])) book = trim(book.substr(0, book.size() - 5));
    Ref parsed;
    parsed.book.assign(book);
    parsed.key = book_key(book);
    if (parsed.key.empty()) return false;
    auto loc = in.substr(i);
    if (!read_positive(loc, parsed.chapter)) return false;
    parsed.last_chapter = parsed.chapter;
    if (!loc.empty()) {
        if (loc.front() == L':' || loc.front() == L'.') loc.remove_prefix(1);
        else if (!digit(loc.front()) && !read_word(loc, L"ayat")) return false;
        if (!read_positive(loc, parsed.first)) return false;
        parsed.last = parsed.first;
        if (!loc.empty()) {
            if (!dash(loc.front())) return false;
            loc.remove_prefix(1);
            int tail = 0;
            if (!read_positive(loc, tail)) return false;
            if (!loc.empty() && (loc.front() == L':' || loc.front() == L'.')) {
                loc.remove_prefix(1);
                parsed.last_chapter = tail;
                if (!read_positive(loc, parsed.last)) return false;
            } else parsed.last = tail;
            if (!loc.empty() || parsed.last_chapter < parsed.chapter ||
                (parsed.last_chapter == parsed.chapter && parsed.last < parsed.first)) return false;
        }
    }
    out = std::move(parsed);
    return true;
}


} // namespace detail

inline Data load(const std::filesystem::path& path) {
    constexpr std::uintmax_t max_bytes = 32 * 1024 * 1024;
    constexpr std::size_t max_rows = 70000;
    constexpr std::size_t max_line = 32768;
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec) || ec) return {};
    const auto file_bytes = std::filesystem::file_size(path, ec);
    if (ec || !file_bytes || file_bytes > max_bytes) return {};
    std::ifstream file(path, std::ios::binary);
    if (!file) return {};
    Data data;
    std::set<std::tuple<std::wstring, int, int>> seen;
    std::wstring prev_book, prev_key;
    std::string line;
    std::uintmax_t bytes = 0;
    bool first = true;
    for (std::size_t row = 0; std::getline(file, line); ++row) {
        bytes += line.size() + 1;
        if (bytes > max_bytes + 1 || row >= max_rows) return {};
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (first && line.compare(0, 3, "\xef\xbb\xbf") == 0) line.erase(0, 3);
        first = false;
        if (line.empty() || line.front() == '#' || line.size() > max_line) continue;
        const auto a = line.find('\t');
        if (a == std::string::npos) continue;
        const auto b = line.find('\t', a + 1);
        if (b == std::string::npos) continue;
        const auto c = line.find('\t', b + 1);
        if (c == std::string::npos || line.find('\t', c + 1) != std::string::npos) continue;
        const std::string_view sv(line);
        std::wstring book, chapter, number, body;
        if (!detail::decode_utf8(sv.substr(0, a), book) ||
            !detail::decode_utf8(sv.substr(a + 1, b - a - 1), chapter) ||
            !detail::decode_utf8(sv.substr(b + 1, c - b - 1), number) ||
            !detail::decode_utf8(sv.substr(c + 1), body)) continue;
        Verse v{std::wstring(detail::trim(book)), 0, 0, std::wstring(detail::trim(body))};
        if (v.book.empty() || v.book.size() > 100 || v.text.empty() ||
            !detail::positive_field(chapter, v.chapter) ||
            !detail::positive_field(number, v.number)) continue;
        if (v.book != prev_book) {
            prev_book = v.book;
            prev_key = detail::book_key(v.book);
        }
        if (prev_key.empty() || !seen.emplace(prev_key, v.chapter, v.number).second) continue;
        data.verses.push_back(std::move(v));
    }
    if (file.bad() || data.verses.empty()) return {};
    data.sample = detail::fold(path.filename().wstring()) == L"sample.tsv";
    return data;
}

inline std::wstring reference(const Verse& v) {
    return v.book + L" " + std::to_wstring(v.chapter) + L":" + std::to_wstring(v.number);
}

inline std::vector<std::size_t> search(const Data& data, const std::wstring& query) {
    std::vector<std::size_t> matches;
    if (query.size() > 4096) return matches;
    const auto needle = detail::fold(query);
    if (needle.empty()) return matches;
    detail::Ref ref;
    if (detail::parse_ref(needle, ref)) {
        std::wstring prev, key;
        bool known = false;
        for (std::size_t i = 0; i < data.verses.size(); ++i) {
            const auto& v = data.verses[i];
            if (prev != v.book) {
                prev = v.book;
                key = detail::book_key(v.book);
            }
            if (ref.key != key) continue;
            known = true;
            if (v.chapter < ref.chapter || v.chapter > ref.last_chapter ||
                (v.chapter == ref.chapter && v.number < ref.first) ||
                (v.chapter == ref.last_chapter && v.number > ref.last)) continue;
            matches.push_back(i);
        }
        if (known) {
            // Imported verse rows need not have canonical chapter/verse order.
            std::sort(matches.begin(), matches.end(), [&](std::size_t a, std::size_t b) {
                const auto& first = data.verses[a];
                const auto& second = data.verses[b];
                return std::tie(first.chapter, first.number) < std::tie(second.chapter, second.number);
            });
            return matches;
        }
    }
    for (std::size_t i = 0; i < data.verses.size(); ++i) {
        const auto& v = data.verses[i];
        if (detail::fold(v.text).find(needle) != std::wstring::npos ||
            detail::fold(v.book).find(needle) != std::wstring::npos)
            matches.push_back(i);
    }
    return matches;
}

} // namespace bible
