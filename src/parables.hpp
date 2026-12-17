#pragma once
#include <algorithm>
#include <cwctype>
#include <string>
#include <string_view>
#include <vector>
#include "edition_compare.hpp"
#include "reader.hpp"

namespace parables {
struct Entry {
    const wchar_t *id,*title,*primary,*parallel,*theme,*history,*exegesis,*application;
};
inline constexpr Entry entries[]={
#include "parables_data_matius.inl"
#include "parables_data_markus_lukas.inl"
#include "parables_data_lukas.inl"
#include "parables_data_tambahan.inl"
    {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr}
};
inline constexpr size_t count=sizeof(entries)/sizeof(entries[0])-1;
inline std::wstring_view strip(std::wstring_view value) {
    while(!value.empty()&&std::iswspace(value.front())) value.remove_prefix(1);
    while(!value.empty()&&std::iswspace(value.back())) value.remove_suffix(1);
    return value;
}
inline std::vector<std::wstring_view> references(const Entry& entry) {
    std::vector<std::wstring_view> out{entry.primary};
    std::wstring_view tail(entry.parallel);
    while(!tail.empty()) {
        const auto delimiter=tail.find(L';');
        const auto ref=strip(tail.substr(0,delimiter));
        if(!ref.empty()) out.push_back(ref);
        if(delimiter==std::wstring_view::npos) break;
        tail.remove_prefix(delimiter+1);
    }
    return out;
}
inline bool inGospel(std::wstring_view ref,std::wstring_view gospel) {
    if(gospel.empty()) return true;
    return ref.size()>gospel.size()&&ref[gospel.size()]==L' '&&ref.substr(0,gospel.size())==gospel;
}
inline std::wstring folded(std::wstring_view value) {
    std::wstring result;
    result.reserve(value.size());
    bool afterGap=true;
    for(wchar_t c:value) {
        if(std::iswalnum(c)||c==L':'||c==L'-') {
            result.push_back(static_cast<wchar_t>(std::towlower(c)));
            afterGap=false;
        } else if(!afterGap) {result+=L' ';afterGap=true;}
    }
    if(!result.empty()&&result.back()==L' ') result.pop_back();
    return result;
}
inline std::wstring_view category(const Entry& entry) {
    const std::wstring_view t=entry.theme;
    if(t.find(L"Kerajaan")!=t.npos||t==L"Tanggapan pada undangan") return L"Kerajaan Allah";
    if(t==L"Belas kasih"||t==L"Belas kasihan"||t==L"Anugerah") return L"Belas kasih dan anugerah";
    if(t.find(L"bertobat")!=t.npos||t.find(L"pertobatan")!=t.npos||t.find(L"Pertobatan")!=t.npos) return L"Pertobatan";
    if(t.find(L"Doa")!=t.npos) return L"Doa";
    if(t.find(L"ampunan")!=t.npos||t==L"Pengampunan") return L"Pengampunan";
    if(t.find(L"Harta")!=t.npos) return L"Harta dan tanggung jawab";
    if(t.find(L"menanti")!=t.npos||t==L"Kesiapan"||t==L"Membaca tanda") return L"Kesiapan";
    if(t==L"Kesetiaan"||t==L"Tanggung jawab") return L"Kesetiaan";
    if(t==L"Yesus gembala") return L"Siapa Yesus";
    if(t==L"Kerendahan hati") return t;
    return L"Hidup sebagai murid";
}
inline bool matches(const Entry& entry,std::wstring_view query,std::wstring_view gospel,std::wstring_view theme) {
    if(!theme.empty()&&category(entry)!=theme) return false;
    if(!gospel.empty()) {
        const auto refs=references(entry);
        if(std::none_of(refs.begin(),refs.end(),[&](auto ref){return inGospel(ref,gospel);})) return false;
    }
    const auto words=folded(query);
    if(words.empty()) return true;
    std::wstring joined;
    for(auto field:{entry.title,entry.primary,entry.parallel,entry.theme,entry.history,entry.exegesis,entry.application}) {
        joined+=field;joined+=L' ';
    }
    joined+=category(entry);
    const auto haystack=folded(joined);
    std::wstring_view token=words;
    while(!token.empty()) {
        const auto sep=token.find(L' ');
        if(haystack.find(token.substr(0,sep))==std::wstring::npos) return false;
        if(sep==std::wstring_view::npos) break;
        token.remove_prefix(sep+1);
    }
    return true;
}
inline size_t firstVerse(const bible::Data& data,std::wstring_view ref) {
    bible::detail::Ref key;
    if(data.sample||!bible::detail::parse_ref(ref,key)||key.chapter<=0||key.first<=0) return data.verses.size();
    const auto* verse=bible::compare_verse(data,key.book,key.chapter,key.first);
    return verse?static_cast<size_t>(verse-data.verses.data()):data.verses.size();
}
} // namespace parables
