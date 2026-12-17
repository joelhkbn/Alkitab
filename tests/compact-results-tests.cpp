#include "../src/result_layout.hpp"

#include <array>
#include <cstdint>
#include <iostream>
#include <limits>

namespace {
int count = 0;
int failures = 0;

void expect(bool ok, const char* label) {
    ++count;
    if (!ok) {
        ++failures;
        std::cerr << "FAIL: " << label << '\n';
    }
}

constexpr int scale(int dip, unsigned dpi) {
    return (dip * static_cast<int>(dpi) + 48) / 96;
}

bool hidden_with_full_list(const bible::ResultActionLayout& r, int height) {
    return !r.visible && !r.stacked && r.listHeight == (height > 0 ? height : 0) &&
           r.openX == 0 && r.openY == 0 && r.openWidth == 0 &&
           r.closeX == 0 && r.closeY == 0 && r.closeWidth == 0 && r.buttonHeight == 0;
}

bool placement_is_bounded(const bible::ResultActionLayout& r,
                          int width, int height, unsigned dpi) {
    if (!r.visible) return hidden_with_full_list(r, height);
    const auto right = [](int x, int w) { return static_cast<std::int64_t>(x) + w; };
    const auto bottom = [](int y, int h) { return static_cast<std::int64_t>(y) + h; };
    if (width <= 0 || height <= 0 || r.openWidth <= 0 || r.closeWidth <= 0 ||
        r.buttonHeight != scale(25, dpi) || r.listHeight < scale(20, dpi) ||
        r.openX < 0 || r.closeX < 0 || r.openY < r.listHeight || r.closeY < r.listHeight ||
        right(r.openX, r.openWidth) > width || right(r.closeX, r.closeWidth) > width ||
        bottom(r.openY, r.buttonHeight) > height || bottom(r.closeY, r.buttonHeight) > height) {
        return false;
    }
    if (r.stacked) {
        return r.openX == 0 && r.closeX == 0 &&
               bottom(r.openY, r.buttonHeight) <= r.closeY &&
               r.openWidth >= scale(76, dpi) && r.closeWidth >= scale(58, dpi);
    }
    return r.openX == 0 && r.openY == r.closeY &&
           right(r.openX, r.openWidth) < r.closeX &&
           r.openWidth >= scale(76, dpi) && r.closeWidth >= scale(58, dpi);
}

bool same_layout(const bible::ResultActionLayout& a, const bible::ResultActionLayout& b) {
    return a.visible == b.visible && a.stacked == b.stacked &&
           a.listHeight == b.listHeight &&
           a.openX == b.openX && a.openY == b.openY && a.openWidth == b.openWidth &&
           a.closeX == b.closeX && a.closeY == b.closeY && a.closeWidth == b.closeWidth &&
           a.buttonHeight == b.buttonHeight;
}
} // namespace

int main() {
    const auto actual = bible::fit_result_actions(330, 104, 192);
    expect(actual.visible && !actual.stacked &&
           actual.openX == 0 && actual.openWidth == 154 &&
           actual.closeX == 166 && actual.closeWidth == 164 &&
           actual.openY == 48 && actual.closeY == 48 &&
           actual.buttonHeight == 50 && actual.listHeight == 40,
           "330x104 pane at 192 dpi retains both actions and 40 pixels for results");
    expect(actual.visible && 426 + actual.closeX + actual.closeWidth <= 774 - 18,
           "known compact reader geometry avoids old 66 pixel right overflow");

    const auto wide = bible::fit_result_actions(600, 300, 96);
    expect(wide.visible && !wide.stacked && wide.listHeight == 268 &&
           wide.openX == 0 && wide.openY == 272 && wide.openWidth == 110 &&
           wide.closeX == 116 && wide.closeY == 272 && wide.closeWidth == 82 &&
           wide.buttonHeight == 25,
           "regular-width button geometry and reserve remain unchanged at 96 dpi");

    const auto exact_wide = bible::fit_result_actions(396, 200, 192);
    expect(exact_wide.visible && !exact_wide.stacked && exact_wide.openWidth == 220 &&
           exact_wide.closeX == 232 && exact_wide.closeWidth == 164 &&
           exact_wide.listHeight == 136,
           "220+12+164 wide threshold fits exactly at 192 dpi");
    const auto just_compact = bible::fit_result_actions(395, 200, 192);
    expect(just_compact.visible && !just_compact.stacked && just_compact.openWidth == 219 &&
           just_compact.closeX == 231 && just_compact.closeWidth == 164,
           "one pixel below wide threshold shrinks Open, preserves Close");

    const auto exact_row = bible::fit_result_actions(140, 81, 96);
    expect(exact_row.visible && !exact_row.stacked && exact_row.openWidth == 76 &&
           exact_row.closeX == 82 && exact_row.closeWidth == 58,
           "minimum side-row width uses both minimum readable button sizes");
    const auto stack = bible::fit_result_actions(139, 81, 96);
    expect(stack.visible && stack.stacked && stack.listHeight == 20 &&
           stack.openX == 0 && stack.closeX == 0 && stack.openY == 24 && stack.closeY == 53 &&
           stack.buttonHeight == 25 && placement_is_bounded(stack, 139, 81, 96),
           "stack at 139 DIP fits two rows and reserves exactly the minimum result list");
    expect(hidden_with_full_list(bible::fit_result_actions(139, 80, 96), 80),
           "one pixel below minimum stack height keeps the complete result list");
    expect(bible::fit_result_actions(76, 92, 96).stacked,
           "minimum stack width still supports two readable targets");
    expect(hidden_with_full_list(bible::fit_result_actions(75, 300, 96), 300),
           "below minimum readable button width falls back to keyboard-only actions");
    expect(hidden_with_full_list(bible::fit_result_actions(420, 51, 96), 51),
           "side row too short for a 20 DIP list leaves it unobstructed");
    expect(bible::fit_result_actions(420, 52, 96).listHeight == 20,
           "side row exactly fits the 20 DIP minimum list height");

    expect(hidden_with_full_list(bible::fit_result_actions(0, 350, 96), 350),
           "zero pane width never produces phantom action rectangles");
    expect(hidden_with_full_list(bible::fit_result_actions(-1, 350, 96), 350),
           "negative pane width never produces phantom action rectangles");
    expect(hidden_with_full_list(bible::fit_result_actions(400, 0, 96), 0),
           "zero pane height leaves a harmless empty layout");
    expect(hidden_with_full_list(bible::fit_result_actions(400, -1, 96), 0),
           "negative pane height leaves a harmless empty layout");

    expect(same_layout(bible::fit_result_actions(600, 300, 0), wide) &&
           same_layout(bible::fit_result_actions(600, 300, 48), wide),
           "zero/low synthetic DPI clamps to 96");
    expect(same_layout(bible::fit_result_actions(1100, 700, 480),
                       bible::fit_result_actions(1100, 700, std::numeric_limits<unsigned>::max())),
           "extreme synthetic DPI clamps to 480 before arithmetic");

    constexpr std::array<unsigned, 9> dpis{96, 120, 144, 168, 192, 240, 288, 384, 480};
    constexpr std::array<int, 13> widths{0, 1, 75, 76, 93, 139, 140, 197, 198, 242, 330, 395, 900};
    constexpr std::array<int, 13> heights{0, 1, 19, 20, 31, 51, 52, 80, 81, 104, 130, 240, 700};
    int tested_layouts = 0;
    int invalid_layouts = 0;
    for (unsigned dpi : dpis) {
        for (int w : widths) {
            for (int h : heights) {
                ++tested_layouts;
                if (!placement_is_bounded(bible::fit_result_actions(w, h, dpi), w, h, dpi)) {
                    if (invalid_layouts++ < 8) std::cerr << "Unbounded geometry at " << w << 'x' << h << " dpi=" << dpi << '\n';
                }
            }
        }
    }
    expect(invalid_layouts == 0, "all swept pane sizes and DPI inputs obey bounded layout or clean fallback");
    std::cout << (count - failures) << '/' << count << " compact result geometry assertions passed ("
              << tested_layouts << " geometry combinations).\n";
    return failures ? 1 : 0;
}
