#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <utility>
#include <vector>

#include "reader.hpp"

namespace bible {

enum class PericopeState { missing, invalid, ready };
using PericopeAnchor = std::tuple<std::wstring, int, int>;
using PericopeTitles = std::vector<std::wstring>;

struct PericopeHeadings {
    PericopeState state = PericopeState::missing;
    std::size_t row_count = 0;
    std::map<PericopeAnchor, PericopeTitles> entries;
};

namespace pericope_detail {

inline void plain_title(std::wstring& title) {
    constexpr std::wstring_view marker = L"<br/>";
    std::size_t start = 0;
    while ((start = title.find(marker, start)) != std::wstring::npos) {
        title.replace(start, marker.size(), 1, L'\n');
        ++start;
    }
}

inline bool fields(std::string_view line, std::wstring& book,
                   int& chapter, int& verse, std::wstring& title) {
    const auto a = line.find('\t');
    if (a == std::string_view::npos) return false;
    const auto b = line.find('\t', a + 1);
    if (b == std::string_view::npos) return false;
    const auto c = line.find('\t', b + 1);
    if (c == std::string_view::npos || line.find('\t', c + 1) != std::string_view::npos) return false;

    std::wstring chapter_text, verse_text;
    if (!detail::decode_utf8(line.substr(0, a), book) || book.empty() || book.size() > 100 ||
        detail::trim(book).size() != book.size() ||
        !detail::decode_utf8(line.substr(a + 1, b - a - 1), chapter_text) ||
        !detail::positive_field(chapter_text, chapter) ||
        !detail::decode_utf8(line.substr(b + 1, c - b - 1), verse_text) ||
        !detail::positive_field(verse_text, verse) ||
        !detail::decode_utf8(line.substr(c + 1), title)) return false;

    plain_title(title);
    return std::any_of(title.begin(), title.end(), [](wchar_t letter) { return !detail::space(letter); });
}

} // namespace pericope_detail

// Read one separately installed edition-specific sidecar. This accepts no
// partial results: a malformed file leaves verse reading intact without headings.
inline PericopeHeadings load_pericopes(const std::filesystem::path& path) {
    constexpr std::uintmax_t max_bytes = 4u * 1024u * 1024u;
    constexpr std::size_t max_rows = 10000;
    constexpr std::size_t max_line_bytes = 4096;

    std::error_code ec;
    const auto status = std::filesystem::status(path, ec);
    if (status.type() == std::filesystem::file_type::not_found ||
        ec == std::errc::no_such_file_or_directory) return {};
    PericopeHeadings invalid;
    invalid.state = PericopeState::invalid;
    if (ec || !std::filesystem::is_regular_file(status)) return invalid;
    const auto n = std::filesystem::file_size(path, ec);
    if (ec || !n || n > max_bytes) return invalid;

    std::ifstream file(path, std::ios::binary);
    if (!file) return invalid;
    std::string bytes(static_cast<std::size_t>(n), '\0');
    file.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (!file || file.peek() != std::char_traits<char>::eof() || file.bad()) return invalid;

    std::string_view remaining(bytes);
    if (remaining.substr(0, 3) == "\xef\xbb\xbf") remaining.remove_prefix(3);
    PericopeHeadings loaded;
    std::wstring prev_book, prev_key;
    while (!remaining.empty()) {
        const auto end = remaining.find('\n');
        auto line = remaining.substr(0, end);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (line.empty() || line.size() > max_line_bytes || loaded.row_count == max_rows) return invalid;

        std::wstring book, title;
        int chapter = 0, verse = 0;
        if (!pericope_detail::fields(line, book, chapter, verse, title)) return invalid;
        if (book != prev_book) {
            prev_key = detail::book_key(book);
            if (prev_key.empty()) return invalid;
            prev_book = std::move(book);
        }
        auto& titles = loaded.entries[PericopeAnchor{prev_key, chapter, verse}];
        if (std::find(titles.begin(), titles.end(), title) != titles.end()) return invalid;
        titles.push_back(std::move(title));
        ++loaded.row_count;
        if (end == std::string_view::npos) break;
        remaining.remove_prefix(end + 1);
    }
    if (!loaded.row_count) return invalid;
    loaded.state = PericopeState::ready;
    return loaded;
}

// Exact anchor only. The returned pointer is owned by the sidecar table, and
// remains valid while that table lives and is not replaced or edited.
inline const PericopeTitles* pericopes_at(const PericopeHeadings& headings,
                                        std::wstring_view book, int chapter, int verse) {
    if (headings.state != PericopeState::ready || chapter <= 0 || verse <= 0) return nullptr;
    const auto key = detail::book_key(book);
    if (key.empty()) return nullptr;
    const auto found = headings.entries.find(PericopeAnchor{key, chapter, verse});
    return found == headings.entries.end() ? nullptr : &found->second;
}

} // namespace bible
