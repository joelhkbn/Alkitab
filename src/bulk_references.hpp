#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "reader.hpp"

namespace bible {

enum class BulkReferenceStatus {
    ready,
    invalid,
    missing_book,
    missing_chapter,
    missing_verse,
    too_many_verses
};

struct BulkReference {
    std::wstring input;
    std::wstring reference;
    BulkReferenceStatus status = BulkReferenceStatus::invalid;
    std::vector<std::size_t> verse_indices;
    int missing_chapter = 0;
    int missing_verse = 0;
    std::size_t omitted_verse_numbers = 0;
};

struct BulkReferences {
    std::vector<BulkReference> rows;
    bool limit_reached = false;
};

inline constexpr std::size_t bulk_max_input = 32768;
inline constexpr std::size_t bulk_max_rows = 100;
inline constexpr std::size_t bulk_max_verses_per_row = 1000;

namespace bulk_detail {

using VersesByNumber = std::map<int, std::size_t>;
struct Book {
    std::wstring display_name;
    std::map<int, VersesByNumber> chapters;
};
using BooksByKey = std::map<std::wstring, Book>;

inline BooksByKey index(const Data& data) {
    BooksByKey out;
    std::wstring prior_name;
    Book* current = nullptr;
    for (std::size_t i = 0; i < data.verses.size(); ++i) {
        const auto& verse = data.verses[i];
        if (verse.chapter < 1 || verse.number < 1 || verse.book.empty()) continue;
        if (!current || verse.book != prior_name) {
            auto key = detail::book_key(verse.book);
            if (key.empty()) continue;
            prior_name = verse.book;
            auto entry = out.try_emplace(std::move(key));
            if (entry.second) entry.first->second.display_name = verse.book;
            current = &entry.first->second;
        }
        current->chapters[verse.chapter].try_emplace(verse.number, i);
    }
    return out;
}

inline std::wstring label(std::wstring_view book, const detail::Ref& parsed) {
    std::wstring result(book);
    result += L" " + std::to_wstring(parsed.chapter);
    if (parsed.first == 0) return result;
    result += L":" + std::to_wstring(parsed.first);
    if (parsed.last_chapter != parsed.chapter)
        result += L"\u2013" + std::to_wstring(parsed.last_chapter) + L":" + std::to_wstring(parsed.last);
    else if (parsed.last != parsed.first)
        result += L"\u2013" + std::to_wstring(parsed.last);
    return result;
}

inline void fill(const BooksByKey& books, const detail::Ref& parsed, BulkReference& out) {
    const auto it = books.find(parsed.key);
    if (it == books.end()) {
        out.reference = label(parsed.book, parsed);
        out.status = BulkReferenceStatus::missing_book;
        return;
    }
    const auto& book = it->second;
    out.reference = label(book.display_name, parsed);
    for (int c = parsed.chapter; c <= parsed.last_chapter; ++c) {
        if (book.chapters.find(c) == book.chapters.end()) {
            out.status = BulkReferenceStatus::missing_chapter;
            out.missing_chapter = c;
            return;
        }
    }
    if (parsed.first != 0) {
        const auto& first = book.chapters.find(parsed.chapter)->second;
        const auto& last = book.chapters.find(parsed.last_chapter)->second;
        if (first.find(parsed.first) == first.end()) {
            out.status = BulkReferenceStatus::missing_verse;
            out.missing_chapter = parsed.chapter;
            out.missing_verse = parsed.first;
            return;
        }
        if (last.find(parsed.last) == last.end()) {
            out.status = BulkReferenceStatus::missing_verse;
            out.missing_chapter = parsed.last_chapter;
            out.missing_verse = parsed.last;
            return;
        }
    }

    std::vector<std::size_t> resolved;
    std::size_t skipped = 0;
    for (int c = parsed.chapter; c <= parsed.last_chapter; ++c) {
        const auto& chapter = book.chapters.find(c)->second;
        const int first = c == parsed.chapter && parsed.first != 0 ? parsed.first : 1;
        const int last = c == parsed.last_chapter && parsed.first != 0 ? parsed.last : chapter.rbegin()->first;
        std::size_t actual = 0;
        for (auto v = chapter.lower_bound(first); v != chapter.end() && v->first <= last; ++v) {
            if (resolved.size() == bulk_max_verses_per_row) {
                out.status = BulkReferenceStatus::too_many_verses;
                return;
            }
            resolved.push_back(v->second);
            ++actual;
        }
        if (last >= first) skipped += static_cast<std::size_t>(last - first + 1) - actual;
    }
    out.verse_indices = std::move(resolved);
    out.omitted_verse_numbers = skipped;
    out.status = BulkReferenceStatus::ready;
}

inline bool has_book_name(const detail::Ref& parsed) {
    // The supplied editions use Latin book names and aliases. Numerals and
    // punctuation alone (e.g. "17-18") are not independently valid references.
    for (const auto c : parsed.key)
        if ((c >= L'a' && c <= L'z') ||
            (c >= L'\u00e0' && c <= L'\u00f6') ||
            (c >= L'\u00f8' && c <= L'\u00ff')) return true;
    return false;
}
inline constexpr std::wstring_view separators = L";\r\n\u2028\u2029";

} // namespace bulk_detail

// Entries are independent full references. The caller supplies the current edition:
// order, duplicate requests and gaps in its verse numbering are not rewritten.
inline BulkReferences resolve_bulk_references(const Data& edition, std::wstring_view list) {
    BulkReferences out;
    if (list.size() > bulk_max_input) {
        out.limit_reached = true;
        list = list.substr(0, bulk_max_input);
        const auto last_complete = list.find_last_of(bulk_detail::separators);
        if (last_complete == std::wstring_view::npos) return out;
        list = list.substr(0, last_complete);
    }
    bulk_detail::BooksByKey books;
    bool indexed = false;
    while (!list.empty()) {
        const auto split = list.find_first_of(bulk_detail::separators);
        const auto segment = detail::trim(list.substr(0, split));
        if (!segment.empty()) {
            if (out.rows.size() == bulk_max_rows) {
                out.limit_reached = true;
                break;
            }
            BulkReference row;
            // The reader parser rejects a reference longer than 4096 characters.
            row.input.assign(segment.substr(0, 4096));
            detail::Ref parsed;
            if (detail::parse_ref(segment, parsed) && bulk_detail::has_book_name(parsed)) {
                if (!indexed) {
                    books = bulk_detail::index(edition);
                    indexed = true;
                }
                bulk_detail::fill(books, parsed, row);
            }
            out.rows.push_back(std::move(row));
        }
        if (split == std::wstring_view::npos) break;
        list.remove_prefix(split + 1);
    }
    return out;
}

} // namespace bible
