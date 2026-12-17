#pragma once
#include "parables.hpp"

namespace biblestudy {
struct Word {const wchar_t* head;const wchar_t* aliases;const wchar_t* category;const wchar_t* definition;const wchar_t* ref;const wchar_t* another;};
inline constexpr Word words[]={
#include "bible_dictionary_data.inl"
 {nullptr,nullptr,nullptr,nullptr,nullptr,nullptr}
};
inline constexpr size_t wordCount=sizeof(words)/sizeof(words[0])-1;
struct Commentary {const wchar_t* title;const wchar_t* ref;const wchar_t* context;const wchar_t* reading;const wchar_t* application;};
inline constexpr Commentary notes[]={
#include "bible_commentary_ot.inl"
#include "bible_commentary_data.inl"
 {nullptr,nullptr,nullptr,nullptr,nullptr}
};
inline constexpr size_t noteCount=sizeof(notes)/sizeof(notes[0])-1;

inline bool keyword(std::wstring_view hay,std::wstring_view needle) {
    const auto q=parables::folded(needle),field=parables::folded(hay);
    std::wstring_view token=q;
    while(!token.empty()){
        const auto sep=token.find(L' ');
        if(field.find(token.substr(0,sep))==std::wstring::npos) return false;
        if(sep==std::wstring_view::npos) break;
        token.remove_prefix(sep+1);
    }
    return true;
}
inline bool exactWord(const Word& entry,std::wstring_view sought) {
    const auto q=parables::folded(sought);
    if(q.empty()) return false;
    if(parables::folded(entry.head)==q) return true;
    std::wstring_view tail=entry.aliases;
    while(!tail.empty()) {
        const auto split=tail.find(L';');
        if(parables::folded(tail.substr(0,split))==q) return true;
        if(split==std::wstring_view::npos) break;
        tail.remove_prefix(split+1);
    }
    return false;
}
inline bool covers(const Commentary& entry,const bible::Verse& verse) {
    bible::detail::Ref ref;
    if(!bible::detail::parse_ref(entry.ref,ref)||ref.first<=0||ref.last<=0||
      ref.key!=bible::detail::book_key(verse.book)) return false;
    return std::pair<int,int>{ref.chapter,ref.first}<=std::pair<int,int>{verse.chapter,verse.number}&&
           std::pair<int,int>{verse.chapter,verse.number}<=std::pair<int,int>{ref.last_chapter,ref.last};
}
inline std::wstring searchLine(const Word& row) {
    return std::wstring(row.head)+L" "+row.aliases+L" "+row.category+L" "+row.definition+L" "+row.ref;
}
inline std::wstring searchLine(const Commentary& row) {
    return std::wstring(row.title)+L" "+row.ref+L" "+row.context+L" "+row.reading+L" "+row.application;
}
// Text-editor byte offsets are UTF-16 code-unit positions. A word can contain
// internal hyphens/apostrophes; whitespace, digits and verse numbers are not a word.
template<class Alphabet>
std::wstring_view wordAt(std::wstring_view text,size_t offset,Alphabet alphabet) {
    if(offset>=text.size()||!alphabet(text[offset])) return {};
    const auto connector=[](wchar_t ch){return ch==L'-'||ch==L'\''||ch==L'\u2019'||ch==L'\u2010';};
    size_t left=offset,right=offset+1;
    while(left>0) {
        if(alphabet(text[left-1])) --left;
        else if(left>1&&connector(text[left-1])&&alphabet(text[left-2])) left-=2;
        else break;
    }
    while(right<text.size()) {
        if(alphabet(text[right])) ++right;
        else if(right+1<text.size()&&connector(text[right])&&alphabet(text[right+1])) right+=2;
        else break;
    }
    return text.substr(left,right-left);
}
} // namespace biblestudy
