#include "../src/reader_shortcuts.hpp"

#include <iostream>

namespace {
using Action = bible::MenuShortcut;

struct ShortcutCase {
    unsigned key;
    bool ctrl;
    bool shift;
    bool alt;
    bool repeat;
    Action expected;
    const char* label;
};

constexpr ShortcutCase cases[]{
    {'D', true, false, false, false, Action::ToggleBookmark, "Ctrl+D toggles the current bookmark"},
    {'D', true, true, false, false, Action::OpenBookmarks, "Ctrl+Shift+D opens the bookmark menu"},
    {'H', true, false, false, false, Action::OpenRecent, "Ctrl+H opens the recent-reading menu"},
    {'D', true, false, false, true, Action::IgnoreRepeat, "held Ctrl+D cannot toggle twice"},
    {'D', true, true, false, true, Action::IgnoreRepeat, "held Ctrl+Shift+D does not reopen modal menu"},
    {'H', true, false, false, true, Action::IgnoreRepeat, "held Ctrl+H does not reopen modal menu"},
    {'D', false, false, false, false, Action::None, "ordinary D still types"},
    {'D', false, true, false, false, Action::None, "ordinary Shift+D still types"},
    {'H', false, false, false, false, Action::None, "ordinary H still types"},
    {'D', true, false, true, false, Action::None, "Ctrl+Alt+D is not stolen"},
    {'D', true, true, true, false, Action::None, "Ctrl+Shift+Alt+D is not stolen"},
    {'H', true, false, true, true, Action::None, "held Ctrl+Alt+H is not stolen"},
    {'H', true, true, false, false, Action::None, "Ctrl+Shift+H is not recognized"},
    {'H', true, true, false, true, Action::None, "unrelated repeat is not suppressed"},
    {'K', true, false, false, false, Action::None, "Ctrl+K remains owned by search"},
    {'C', true, false, false, false, Action::None, "Ctrl+C remains owned by copy"},
    {'D', false, false, false, true, Action::None, "held plain D is not suppressed"},
    {0x73u, true, false, false, false, Action::None, "function key passes through"},
};
static_assert(bible::reader_menu_shortcut('D', true, true, false, false) ==
              Action::OpenBookmarks, "shortcut classifier must remain constexpr");
} // namespace

int main() {
    int failures = 0;
    int count = 0;
    for (const auto& c : cases) {
        ++count;
        if (bible::reader_menu_shortcut(c.key, c.ctrl, c.shift, c.alt, c.repeat) != c.expected) {
            ++failures;
            std::cerr << "FAIL: " << c.label << '\n';
        }
    }
    std::cout << (count - failures) << '/' << count << " shortcut classifier checks passed.\n";
    return failures ? 1 : 0;
}
