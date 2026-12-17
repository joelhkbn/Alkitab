#include "parables.hpp"
#include <cassert>
#include <iostream>
#include <set>
int main() {
    assert(parables::count>=30);
    std::set<std::wstring> ids,titles;
    std::set<std::wstring_view> themes;
    const parables::Entry *samaritan=nullptr,*sower=nullptr;
    auto ayt=bible::load(L"data/ayt.tsv");
    int totalRefs=0;
    for(size_t i=0;i<parables::count;++i) {
        const auto& e=parables::entries[i];
        assert(ids.insert(e.id).second&&titles.insert(e.title).second);
        assert(e.title[0]&&e.theme[0]&&e.history[0]&&e.exegesis[0]&&e.application[0]);
        assert(std::wstring_view(e.id).find_first_not_of(L"abcdefghijklmnopqrstuvwxyz0123456789-")==std::wstring_view::npos);
        themes.insert(parables::category(e));
        if(std::wstring_view(e.id)==L"orang-samaria") samaritan=&e;
        if(std::wstring_view(e.id)==L"penabur") sower=&e;
        for(auto passage:parables::references(e)) {
            bible::detail::Ref ref;
            assert(bible::detail::parse_ref(passage,ref)&&ref.chapter>=1&&ref.first>=1);
            assert(ref.last_chapter==ref.chapter&&ref.last>=ref.first);
            if(!ayt.sample) for(int v=ref.first;v<=ref.last;++v)
                assert(bible::compare_verse(ayt,ref.book,ref.chapter,v)!=nullptr);
            ++totalRefs;
        }
    }
    assert(samaritan&&sower&&parables::references(*sower).size()>=3);
    assert(themes.size()>=5&&themes.size()<=12);
    assert(parables::matches(*samaritan,L"SAMARIA 10:25",L"Lukas",{}));
    assert(!parables::matches(*samaritan,L"Samaria",L"Markus",{}));
    assert(parables::matches(*sower,L"penabur",L"Markus",L"Hidup sebagai murid"));
    assert(!parables::matches(*sower,L"tidak-ada-999000",{},{}));
    assert(parables::firstVerse(bible::Data{},samaritan->primary)==0);
    if(!ayt.sample) {
        const auto v=parables::firstVerse(ayt,samaritan->primary);
        assert(v<ayt.verses.size()&&ayt.verses[v].book==L"Lukas"&&ayt.verses[v].chapter==10&&ayt.verses[v].number==25);
    }
    std::cout<<parables::count<<" study entries, "<<totalRefs<<" Gospel citations"<<(ayt.sample?"":" verified in AYT")<<"\n";
}
