// Standalone feature test. Run during Big QA, not during feature implementation.
#include "../src/verse_lists.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace fs=std::filesystem;
using bible::verse_lists::Store;
using bible::verse_lists::Entry;

namespace {
void check(bool ok,const char* title) {
    if(!ok) throw std::runtime_error(title);
}
std::string read(const fs::path& p) {
    std::ifstream input(p,std::ios::binary);
    check(static_cast<bool>(input),"read test bytes");
    return {std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
}
void overwrite(const fs::path& p,const std::string& text) {
    std::ofstream output(p,std::ios::binary|std::ios::trunc);
    output.write(text.data(),static_cast<std::streamsize>(text.size()));
    output.close();
    check(static_cast<bool>(output),"write malformed test fixture");
}
struct PrivateFixture {
    fs::path dir,p;
    PrivateFixture() {
        dir=fs::temp_directory_path()/(
            L"AlkitabKlasik-VerseLists-QA-"+std::to_wstring(GetCurrentProcessId())+
            L"-"+std::to_wstring(GetTickCount64()));
        check(fs::create_directory(dir),"create private unique temp profile");
        p=dir/L"verse-lists.tsv";
    }
    ~PrivateFixture() {
        std::error_code ec;
        fs::remove(p,ec);
        fs::remove(dir,ec);
    }
};
}

int main() {
    try {
        PrivateFixture fixture;
        Store draft;
        check(!draft.save(fixture.p),"unloaded store cannot write");
        check(draft.load(fixture.p)&&draft.collections.empty(),"missing file starts empty");
        check(!draft.add_collection(L" \t "),"empty name is rejected");
        check(!draft.add_collection(L"Judul\nBaru"),"line injection is rejected");
        check(!draft.add_collection(std::wstring(65,L'A')),"names over 64 characters are rejected");
        check(draft.add_collection(L"  Persiapan\t  Natal  "),"valid name normalizes spaces");
        check(draft.add_collection(L"Pemuridan \u00D1"),"Unicode name is accepted");
        check(draft.collections.at(0).name==L"Persiapan Natal","canonical collection label");
        check(!draft.add_collection(L"persiapan natal"),"case-insensitive duplicate rejected");
        check(!draft.rename_collection(L"Hilang",L"Baru"),"unknown list cannot be renamed");
        check(!draft.rename_collection(L"Persiapan Natal",L"Pemuridan \u00D1"),
              "cannot rename another list's name");
        check(draft.rename_collection(L"Persiapan Natal",L"PERSIAPAN NATAL"),
              "case-only rename is accepted");
        check(draft.collections.at(0).name==L"PERSIAPAN NATAL","case-only rename persisted in memory");
        check(draft.add_entry(L"persiapan natal",Entry{L"AYT",L"Yohanes",1,5}),"first verse add");
        check(draft.add_entry(L"persiapan natal",Entry{L"WEB",L"John",1,5}),"second edition add");
        check(draft.add_entry(L"persiapan natal",Entry{L"AGS",L"Yohanes",1,5}),
              "same canonical book/chapter/verse in another edition is retained");
        check(!draft.add_entry(L"persiapan natal",Entry{L"AYT",L"yohanes",1,5}),
              "duplicate canonical reference rejected in same edition");
        check(!draft.add_entry(L"persiapan natal",Entry{L"ayt",L"Yohanes",1,5}),
              "edition keys require uppercase IDs");
        check(!draft.add_entry(L"persiapan natal",Entry{L"AYT",L"Yohanes",0,5}),
              "invalid chapter rejected");
        check(!draft.add_entry(L"persiapan natal",Entry{L"AYT",L"Yohanes",1,0}),
              "invalid verse rejected");
        check(!draft.add_entry(L"persiapan natal",Entry{L"AYT",L"Yohanes\nV",1,5}),
              "book field cannot inject rows");
        check(draft.move_entry(L"persiapan natal",2,0),"reorder moves the referenced entry");
        check(!draft.move_entry(L"persiapan natal",0,3),"out-of-range move rejected");
        check(draft.rename_collection(L"persiapan natal",L"  Ibadah   Natal "),
              "rename nonempty list");
        check(draft.collections.at(0).entries.at(0).edition==L"AGS","rename retains ordering and entries");
        check(draft.save(fixture.p),"save atomically");

        Store readback,stale;
        check(readback.load(fixture.p)&&stale.load(fixture.p),"two independent local sessions read same snapshot");
        check(readback.collections.at(0).name==L"Ibadah Natal"&&readback.collections.at(1).name==L"Pemuridan \u00D1",
              "collection order and Unicode round-trip");
        const auto& verses=readback.collections.at(0).entries;
        check(verses.size()==3&&verses[0].edition==L"AGS"&&verses[1].edition==L"AYT"&&
              verses[2].edition==L"WEB"&&verses[2].book==L"John"&&verses[2].chapter==1&&verses[2].verse==5,
              "entry order, edition names, book and verse round-trip");
        check(!readback.remove_entry(L"Ibadah Natal",3),"out-of-range removal rejected");
        check(readback.remove_entry(L"Ibadah Natal",1),"remove exact AYT entry");
        check(readback.remove_collection(L"Pemuridan \u00D1"),"remove selected second collection");
        check(readback.save(fixture.p),"persist removals");
        auto committed=read(fixture.p);
        check(stale.add_collection(L"Perubahan Lama"),"stale session can prepare its edits");
        check(!stale.save(fixture.p),"stale session cannot replace newer file");
        check(read(fixture.p)==committed,"conflicting save leaves current bytes untouched");

        Store reload;
        check(reload.load(fixture.p)&&reload.collections.size()==1&&
              reload.collections.at(0).entries.size()==2,"removals remain after load");
        const std::string malformed="ALKITAB-VERSE-LISTS\t1\nC\tIbadah Natal\nV\tAYT\tYohanes\t1\tbad\n";
        overwrite(fixture.p,malformed);
        check(!reload.load(fixture.p),"malformed file rejected");
        check(reload.collections.at(0).entries.size()==2,"malformed load preserves memory snapshot");
        check(!reload.save(fixture.p),"malformed read invalidates write authorization");
        check(read(fixture.p)==malformed,"malformed file bytes preserved verbatim");
        std::cout<<"PASS verse-list normalization, rename, order, editions, stale writes and malformed preservation\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL verse-lists: "<<e.what()<<'\n';
        return 1;
    }
}
