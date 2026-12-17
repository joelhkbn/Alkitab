#include "edition_compare.hpp"

#include <filesystem>
#include <iostream>
#include <string_view>

namespace {

struct Checks {
    int total = 0;
    int failed = 0;
    void expect(bool ok) {
        ++total;
        if (!ok) ++failed;
    }
};

void exact_synthetic(Checks& checks) {
    const bible::Data fixture{{{L"Yohanes", 3, 15, L"Synthetic A"},
                               {L"Yohanes", 3, 17, L"Synthetic B"},
                               {L"Yohanes", 4, 16, L"Synthetic C"},
                               {L"1 Yohanes", 3, 16, L"Synthetic D"},
                               {L"Zakharia", 1, 1, L"Synthetic E"}}, false};
    checks.expect(bible::compare_verse(fixture, L"Yoh", 3, 15) == &fixture.verses[0]);
    checks.expect(bible::compare_verse(fixture, L"JOHN", 3, 17) == &fixture.verses[1]);
    checks.expect(bible::compare_verse(fixture, L"Yohanes", 3, 16) == nullptr);
    checks.expect(bible::compare_verse(fixture, L"Yohanes", 4, 16) == &fixture.verses[2]);
    checks.expect(bible::compare_verse(fixture, L"1Yoh.", 3, 16) == &fixture.verses[3]);
    checks.expect(bible::compare_verse(fixture, L"  1 JOHN  ", 3, 16) == &fixture.verses[3]);
    checks.expect(bible::compare_verse(fixture, L"Zakaria", 1, 1) == &fixture.verses[4]);
    checks.expect(bible::compare_verse(fixture, L"Zak", 1, 2) == nullptr);
    checks.expect(bible::compare_verse(fixture, L"Kej", 1, 1) == nullptr);
    checks.expect(bible::compare_verse(fixture, L"Unknown", 3, 16) == nullptr);
    checks.expect(bible::compare_verse(fixture, L"", 3, 15) == nullptr);
    checks.expect(bible::compare_verse(fixture, L"Yoh", 0, 15) == nullptr);
    checks.expect(bible::compare_verse(fixture, L"Yoh", 3, 0) == nullptr);
    checks.expect(bible::compare_verse(fixture, L"Yoh", -3, -15) == nullptr);
    const bible::Data empty;
    checks.expect(bible::compare_verse(empty, L"Yoh", 3, 16) == nullptr);
}

void installed_corpus(Checks& checks, const std::filesystem::path& directory) {
    struct Edition {
        const wchar_t* name;
        bool has_mat_17_21;
        bool has_kej_1_1;
        bool has_kis_8_37;
    };
    constexpr Edition editions[] = {
        {L"ayt.tsv", true, true, true},
        {L"ags.tsv", false, false, false},
        {L"web.tsv", true, true, false},
    };
    for (const auto& item : editions) {
        const auto data = bible::load(directory / item.name);
        checks.expect(!data.sample && !data.verses.empty());
        const auto* john = bible::compare_verse(data, L"Yoh", 3, 16);
        checks.expect(john && john->chapter == 3 && john->number == 16 &&
                      bible::detail::book_key(john->book) == L"yohanes");
        checks.expect(john && bible::compare_verse(data, L"John", 3, 16) == john);

        const auto* matthew = bible::compare_verse(data, L"Mat", 17, 21);
        checks.expect((matthew != nullptr) == item.has_mat_17_21);
        checks.expect(bible::compare_verse(data, L"Mat", 17, 20) != nullptr);
        checks.expect(bible::compare_verse(data, L"Mat", 17, 22) != nullptr);

        const auto* genesis = bible::compare_verse(data, L"Kej", 1, 1);
        checks.expect((genesis != nullptr) == item.has_kej_1_1);

        const auto* acts = bible::compare_verse(data, L"Kis", 8, 37);
        checks.expect((acts != nullptr) == item.has_kis_8_37);
    }
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc > 2 || (argc == 2 && std::string_view(argv[1]) != "--with-corpus")) {
        std::cerr << "Usage: edition-compare-tests [--with-corpus]\n";
        return 2;
    }
    Checks checks;
    exact_synthetic(checks);
    // Run from the project root when checking the bundled edition TSVs.
    if (argc == 2) installed_corpus(checks, std::filesystem::path(L"data"));
    std::cout << (checks.total - checks.failed) << "/" << checks.total
              << " edition comparison checks passed.\n";
    return checks.failed ? 1 : 0;
}
