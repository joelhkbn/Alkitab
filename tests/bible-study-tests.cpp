#include "bible_study.hpp"
#include <cassert>
#include <iostream>
#include <set>
int main() {
    const auto edition=bible::load(L"data/ayt.tsv");
    std::set<std::wstring> names,titles;
    assert(biblestudy::wordCount>=50&&biblestudy::noteCount>=30);
    int samaria=0,mustar=0,contains=0;
    for(size_t i=0;i<biblestudy::wordCount;++i) {
        const auto& row=biblestudy::words[i];
        assert(row.head[0]&&row.definition[0]&&names.insert(parables::folded(row.head)).second);
        assert(!biblestudy::exactWord(row,L"samariabid"));
        if(biblestudy::exactWord(row,L" SAMARIA ")) ++samaria;
        if(biblestudy::exactWord(row,L"mustar")) ++mustar;
        bible::detail::Ref ref;
        assert(bible::detail::parse_ref(row.ref,ref)&&ref.chapter>0&&ref.first>0);
        if(!edition.sample) assert(parables::firstVerse(edition,row.ref)<edition.verses.size());
    }
    for(size_t i=0;i<biblestudy::noteCount;++i) {
        const auto& row=biblestudy::notes[i];
        assert(row.title[0]&&row.context[0]&&row.reading[0]&&row.application[0]&&titles.insert(row.title).second);
        if(biblestudy::covers(row,{L"Lukas",10,33,L""})) ++contains;
        assert(!biblestudy::covers(row,{L"Lukas",10,6,L""}));
        bible::detail::Ref ref;
        assert(bible::detail::parse_ref(row.ref,ref)&&ref.chapter>0&&ref.first>0);
        if(!edition.sample){
            assert(bible::compare_verse(edition,ref.book,ref.chapter,ref.first));
            assert(bible::compare_verse(edition,ref.book,ref.last_chapter,ref.last));
        }
    }
    assert(samaria==2&&mustar==1&&contains==1);
    const auto alpha=[](wchar_t c){return (c>=L'A'&&c<=L'Z')||(c>=L'a'&&c<=L'z')||c==L'\u00e9'||c==L'\u0301';};
    std::wstring_view text=L"1  Hari-hari ke Ef\u00e9sus";
    assert(biblestudy::wordAt(text,4,alpha)==L"Hari-hari");
    assert(biblestudy::wordAt(text,0,alpha).empty());
    assert(biblestudy::wordAt(text,1,alpha).empty());
    assert(biblestudy::wordAt(text,17,alpha)==L"Ef\u00e9sus");
    assert(biblestudy::wordAt(L"e\u0301lene",1,alpha)==L"e\u0301lene");
    std::cout<<biblestudy::wordCount<<" dictionary entries and "<<biblestudy::noteCount<<" commentary ranges validated\n";
}
