#pragma once

#include <string_view>

#include "reader.hpp"

namespace bible {

// Return the exact reference in this edition only. The pointer remains valid
// until the caller mutates or destroys the supplied Data.
inline const Verse* compare_verse(const Data& edition, std::wstring_view book,
                                  int chapter, int verse) {
    if (chapter <= 0 || verse <= 0 || book.empty()) return nullptr;
    const auto wanted = detail::book_key(book);
    if (wanted.empty()) return nullptr;

    for (const auto& item : edition.verses) {
        // Avoid canonicalizing every row of a full edition.
        if (item.chapter == chapter && item.number == verse &&
            detail::book_key(item.book) == wanted) return &item;
    }
    return nullptr;
}

} // namespace bible
