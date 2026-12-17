#pragma once
#include "reader.hpp"
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
namespace bible {
struct CopyPayload {
    std::wstring reference;
    std::wstring text;
};
namespace detail {
inline void append_clipboard_lines(std::wstring& dest,std::wstring_view source) {
    for(std::size_t i=0;i<source.size();++i) {
        const wchar_t c=source[i];
        if(c==L'\r'||c==L'\n') {
            if(c==L'\r'&&i+1<source.size()&&source[i+1]==L'\n') ++i;
            dest+=L"\r\n";
        } else dest.push_back(c);
    }
}
} // namespace detail

// Produce the complete Windows Unicode clipboard payload; no Win32 or user data access here.
inline std::optional<CopyPayload> format_selection_copy(const Data& data,const std::vector<std::size_t>& selected,std::wstring_view edition) {
    if(selected.empty()||edition.empty()||edition.size()>32||selected.front()>=data.verses.size()) return std::nullopt;
    for(wchar_t c:edition) if(c<0x20||c==0x7f) return std::nullopt;
    const Verse& first=data.verses[selected.front()];
    if(first.book.empty()||first.chapter<=0) return std::nullopt;
    for(wchar_t c:first.book) if(c<0x20||c==0x7f) return std::nullopt;
    int prev=0;
    for(std::size_t i:selected) {
        if(i>=data.verses.size()) return std::nullopt;
        const Verse& v=data.verses[i];
        if(v.book!=first.book||v.chapter!=first.chapter||v.number<=prev||v.text.find(L'\0')!=std::wstring::npos) return std::nullopt;
        prev=v.number;
    }
    CopyPayload out;
    out.reference=reference(first);
    if(selected.size()>1) out.reference+=L"\u2013"+std::to_wstring(prev);
    out.text=out.reference;
    out.text+=L" (";
    out.text.append(edition);
    out.text+=L")\r\n";
    for(std::size_t n=0;n<selected.size();++n) {
        const auto& v=data.verses[selected[n]];
        if(n) out.text+=L"\r\n";
        if(selected.size()>1) out.text+=std::to_wstring(v.number)+L" ";
        detail::append_clipboard_lines(out.text,v.text);
    }
    return out;
}
} // namespace bible
