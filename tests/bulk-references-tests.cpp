#include "bulk_references.hpp"

#include <iostream>
#include <string>
#include <vector>

int main() {
    using Status = bible::BulkReferenceStatus;
    int checks = 0;
    int failures = 0;
    const auto expect = [&](bool ok, const char* name) {
        ++checks;
        if (!ok) {
            ++failures;
            std::cerr << "FAIL " << name << '\n';
        }
    };
    const bible::Data data{{{L"Matius", 18, 2, L"Synthetic 182"},
                            {L"Matius", 17, 22, L"Synthetic 1722"},
                            {L"Matius", 17, 20, L"Synthetic 1720"},
                            {L"1 Yohanes", 4, 8, L"Synthetic letter"},
                            {L"Matius", 18, 1, L"Synthetic 181"},
                            {L"Matius", 20, 1, L"Synthetic 201"},
                            {L"Zakharia", 1, 1, L"Synthetic alias"}}, false};
    const auto batch = bible::resolve_bulk_references(
        data, L" Mat 17:20-22 ;\r\n1Yoh4:8 ; what is this?; Kej 1:1 ;"
              L" Mat 19:1 ; Mat 17:21 ; Mat 17:20-18:2\u2028Mat 17:20\u2029Zakaria 1:1 ; ");
    expect(!batch.limit_reached && batch.rows.size() == 9, "independent ordered segments");
    if (batch.rows.size() == 9) {
        expect(batch.rows[0].status == Status::ready, "sparse range endpoints found");
        expect(batch.rows[0].verse_indices == std::vector<std::size_t>{2, 1},
               "range sorted without inventing missing verse");
        expect(batch.rows[0].omitted_verse_numbers == 1 && batch.rows[0].reference == L"Matius 17:20\u201322",
               "sparse interior reported without renumbering");
        expect(batch.rows[1].verse_indices == std::vector<std::size_t>{3}, "numbered book alias");
        expect(batch.rows[2].status == Status::invalid && batch.rows[2].input == L"what is this?",
               "invalid row retained");
        expect(batch.rows[3].status == Status::missing_book && batch.rows[3].verse_indices.empty(),
               "missing book has no substitution");
        expect(batch.rows[4].status == Status::missing_chapter && batch.rows[4].missing_chapter == 19,
               "missing chapter remains explicit");
        expect(batch.rows[5].status == Status::missing_verse && batch.rows[5].missing_verse == 21 &&
                   batch.rows[5].verse_indices.empty(), "missing exact verse has no nearest substitution");
        expect(batch.rows[6].verse_indices == std::vector<std::size_t>{2, 1, 4, 0} &&
                   batch.rows[6].omitted_verse_numbers == 1, "cross-chapter range retains canonical order");
        expect(batch.rows[7].verse_indices == std::vector<std::size_t>{2},
               "later request for same verse is preserved");
        expect(batch.rows[8].verse_indices == std::vector<std::size_t>{6} &&
                   batch.rows[8].reference == L"Zakharia 1:1", "alternate spelling retains edition title");
    }
    const auto issue = bible::resolve_bulk_references(
        data, L"Mat 17:21\u201318:2; Mat 17:20-18:3; Mat 18:1-20:1; Mat 18:2-17:20; 17-18; Mat 17");
    expect(issue.rows.size() == 6, "edge requests produce one result each");
    if (issue.rows.size() == 6) {
        expect(issue.rows[0].status == Status::missing_verse && issue.rows[0].missing_verse == 21,
               "range missing opening endpoint");
        expect(issue.rows[1].status == Status::missing_verse && issue.rows[1].missing_chapter == 18 &&
                   issue.rows[1].missing_verse == 3, "range missing closing endpoint");
        expect(issue.rows[2].status == Status::missing_chapter && issue.rows[2].missing_chapter == 19,
               "missing entire interior chapter never silently skipped");
        expect(issue.rows[3].status == Status::invalid && issue.rows[4].status == Status::invalid,
               "reversed and implicit references rejected");
        expect(issue.rows[5].status == Status::ready && issue.rows[5].reference == L"Matius 17",
               "whole chapter works without fake verse zero");
    }

    std::wstring many;
    for (std::size_t i = 0; i <= bible::bulk_max_rows; ++i) many += L"Mat 17:20;";
    const auto capped = bible::resolve_bulk_references(data, many);
    expect(capped.limit_reached && capped.rows.size() == bible::bulk_max_rows,
           "batch row cap is explicit");
    const auto clipped = bible::resolve_bulk_references(
        data, std::wstring(L"Mat 17:20;") + std::wstring(bible::bulk_max_input, L'x'));
    expect(clipped.limit_reached && clipped.rows.size() == 1 &&
               clipped.rows[0].status == Status::ready, "partial last input row not resolved");

    bible::Data large;
    for (int chapter = 1; chapter <= 2; ++chapter)
        for (int number = 1; number <= 501; ++number)
            large.verses.push_back({L"Matius", chapter, number, L"Synthetic"});
    const auto oversized = bible::resolve_bulk_references(large, L"Mat 1:1-2:501");
    expect(oversized.rows.size() == 1 && oversized.rows[0].status == Status::too_many_verses &&
               oversized.rows[0].verse_indices.empty(), "oversized range returns no silent partial verses");

    std::cout << (checks - failures) << "/" << checks << " bulk reference checks passed.\n";
    return failures ? 1 : 0;
}
