#pragma once

#include <array>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace bible::verse_card {

struct Size {
    int width=0;
    int height=0;
};
constexpr bool operator==(Size a,Size b) noexcept {
    return a.width==b.width&&a.height==b.height;
}
constexpr bool operator!=(Size a,Size b) noexcept { return !(a==b); }

struct Preset {
    const wchar_t* label;
    Size pixels;
};

inline constexpr std::array<Preset,6> presets{{
    {L"16:9",{1920,1080}},
    {L"9:16",{1080,1920}},
    {L"1:1",{1080,1080}},
    {L"3:4",{1080,1440}},
    {L"4:3",{1440,1080}},
    {L"4:5",{1080,1350}}
}};

inline constexpr std::size_t default_preset = 1; // Vertical phone wallpaper (9:16).
inline constexpr int min_dimension=240;
inline constexpr int max_dimension=4096;
inline constexpr int max_aspect=8; // Limit extremely elongated artwork.
inline constexpr int default_long_edge=1920;
inline constexpr int max_ratio_component=100000;
inline constexpr std::uint64_t max_pixels=16777216; // 64 MiB of 32-bit pixels.
inline constexpr std::size_t max_verse_length=8192;
inline constexpr std::size_t max_reference_length=256;
inline constexpr std::size_t max_edition_length=64;

constexpr bool valid_size(Size s) noexcept {
    if(s.width<min_dimension||s.width>max_dimension||s.height<min_dimension||s.height>max_dimension) return false;
    const auto w=static_cast<std::uint64_t>(s.width),h=static_cast<std::uint64_t>(s.height);
    return w<=max_aspect*h&&h<=max_aspect*w&&w*h<=max_pixels;
}

constexpr std::optional<Size> custom_ratio(int width,int height,int long_edge=default_long_edge) noexcept {
    if(width<1||height<1||width>max_ratio_component||height>max_ratio_component||
       long_edge<min_dimension||long_edge>max_dimension) return std::nullopt;
    const auto w=static_cast<std::uint64_t>(width),h=static_cast<std::uint64_t>(height);
    if(w>max_aspect*h||h>max_aspect*w) return std::nullopt;
    const auto longest=w>h?w:h;
    const auto edge=static_cast<std::uint64_t>(long_edge);
    // Actual image sizes are integral; choose the nearest pixel for the short side.
    const Size s{static_cast<int>((edge*w+longest/2)/longest),
                 static_cast<int>((edge*h+longest/2)/longest)};
    return valid_size(s)?std::optional<Size>{s}:std::nullopt;
}

namespace detail {
constexpr bool outer_space(wchar_t c) noexcept { return c==L' '||c==L'\t'; }
constexpr bool blank(wchar_t c) noexcept {
    return outer_space(c)||c==L'\r'||c==L'\n'||c==0x00A0||c==0x2007||c==0x202F;
}
constexpr void trim(std::wstring_view& text) noexcept {
    while(!text.empty()&&outer_space(text.front())) text.remove_prefix(1);
    while(!text.empty()&&outer_space(text.back())) text.remove_suffix(1);
}
constexpr bool ratio_number(std::wstring_view text,int& value) noexcept {
    trim(text);
    if(text.empty()||text.size()>6) return false;
    value=0;
    for(wchar_t c:text){
        if(c<L'0'||c>L'9') return false;
        value=value*10+static_cast<int>(c-L'0');
        if(value>max_ratio_component) return false;
    }
    return value>0;
}
inline bool valid_text(std::wstring_view value,std::size_t maximum,bool multiline) noexcept {
    if(value.empty()||value.size()>maximum) return false;
    bool nonblank=false;
    for(std::size_t i=0;i<value.size();++i){
        const wchar_t c=value[i];
        const auto code=static_cast<std::uint32_t>(c);
        if((code<32&&!(multiline&&(c==L'\r'||c==L'\n'||c==L'\t')))||
           (code>=0x7F&&code<=0x9F)||code>0x10FFFF||
           (code>=0x202A&&code<=0x202E)) return false;
#if WCHAR_MAX <= 0xFFFF
        if(code>=0xD800&&code<=0xDBFF) {
            if(i+1>=value.size()) return false;
            const auto low=static_cast<std::uint32_t>(value[++i]);
            if(low<0xDC00||low>0xDFFF) return false;
        } else if(code>=0xDC00&&code<=0xDFFF) return false;
#else
        if(code>=0xD800&&code<=0xDFFF) return false;
#endif
        if(!blank(c)) nonblank=true;
    }
    return nonblank;
}
} // namespace detail

constexpr std::optional<Size> parse_ratio(std::wstring_view text,int long_edge=default_long_edge) noexcept {
    detail::trim(text);
    const auto divider=text.find(L':');
    if(divider==std::wstring_view::npos) return std::nullopt;
    int w=0,h=0;
    if(!detail::ratio_number(text.substr(0,divider),w)||!detail::ratio_number(text.substr(divider+1),h)) return std::nullopt;
    return custom_ratio(w,h,long_edge);
}

// Pure validated render input. The renderer separately measures whether the verse
// fits this particular image at a readable type size; never truncate here.
struct Card {
    Size size{1080,1080};
    std::wstring verse;
    std::wstring reference;
    std::wstring edition;
};
inline bool valid_card(const Card& card) noexcept {
    return valid_size(card.size)&&detail::valid_text(card.verse,max_verse_length,true)&&
        detail::valid_text(card.reference,max_reference_length,false)&&
        detail::valid_text(card.edition,max_edition_length,false);
}

static_assert(presets.size()==6,"all requested aspect presets");
static_assert(valid_size(presets[0].pixels)&&valid_size(presets[1].pixels)&&valid_size(presets[2].pixels)&&
              valid_size(presets[3].pixels)&&valid_size(presets[4].pixels)&&valid_size(presets[5].pixels),
              "all preset sizes within bitmap budget");
static_assert(custom_ratio(21,9).has_value()&&*custom_ratio(21,9)==Size{1920,823},"custom nearest-pixel aspect");
static_assert(!custom_ratio(0,1).has_value()&&!custom_ratio(101,1).has_value(),"reject invalid aspect ratios");
static_assert(parse_ratio(L" 4 : 5 ").has_value()&&*parse_ratio(L" 4 : 5 ")==Size{1536,1920},
              "custom text entry uses the same bounded ratio model");

} // namespace bible::verse_card
