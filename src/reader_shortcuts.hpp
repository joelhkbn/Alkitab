#pragma once

namespace bible {

enum class MenuShortcut { None, IgnoreRepeat, ToggleBookmark, OpenBookmarks, OpenRecent };

// Win32 virtual keys for letters equal their uppercase ASCII code; no user32 dependency for tests.
constexpr MenuShortcut reader_menu_shortcut(unsigned virtualKey,bool ctrl,bool shift,bool alt,bool repeat) {
    if(!ctrl||alt) return MenuShortcut::None;
    if(virtualKey=='D') {
        if(repeat) return MenuShortcut::IgnoreRepeat;
        return shift?MenuShortcut::OpenBookmarks:MenuShortcut::ToggleBookmark;
    }
    if(virtualKey=='H'&&!shift) {
        return repeat?MenuShortcut::IgnoreRepeat:MenuShortcut::OpenRecent;
    }
    return MenuShortcut::None;
}

} // namespace bible
