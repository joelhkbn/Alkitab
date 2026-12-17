// Build now if desired; execute only during Big QA.
#include "../src/cross_refs.hpp"
#include <windows.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs=std::filesystem;
namespace refs=bible::cross_refs;
namespace {
void check(bool pass,const char* reason) {
    if(!pass) throw std::runtime_error(reason);
}
struct Fixture {
    fs::path folder,file;
    Fixture() {
        folder=fs::temp_directory_path()/(L"AlkitabKlasik-CrossRefs-QA-"+
                std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
        check(fs::create_directory(folder),"make isolated fixture folder");
        file=folder/L"crossrefs.tsv";
    }
    ~Fixture() {
        std::error_code ec;
        fs::remove(file,ec);
        fs::remove(folder,ec);
    }
    void write(const std::string& contents) {
        std::ofstream out(file,std::ios::binary|std::ios::trunc);
        check(static_cast<bool>(out),"open fixture");
        out.write(contents.data(),static_cast<std::streamsize>(contents.size()));
        out.close();
        check(static_cast<bool>(out),"write fixture");
    }
};
bool has(const std::vector<refs::Target>& rows,std::wstring_view first,int c,int v,
         std::wstring_view last,int end_c,int end_v,int weight) {
    return std::any_of(rows.begin(),rows.end(),[&](const refs::Target& target) {
        return target.book==first&&target.chapter==c&&target.verse==v&&target.end_book==last&&
               target.end_chapter==end_c&&target.end_verse==end_v&&target.weight==weight;
    });
}
void corrupt(Fixture& fixture,refs::Index& index,const std::string& suffix,const char* why) {
    fixture.write("John.3.16\tRom.5.8\t30\n"+suffix);
    check(index.load(fixture.file)==refs::LoadState::Invalid,why);
    check(index.state()==refs::LoadState::Invalid&&index.row_count()==0&&
          index.rows_for(L"Yohanes",3,16).empty(),"invalid file must not expose a partial index");
}

void fixtures() {
    Fixture fixture;
    refs::Index index;
    check(index.state()==refs::LoadState::NotLoaded,"initial state");
    check(index.load(fixture.file)==refs::LoadState::Missing&&index.row_count()==0,"missing data state");
    fixture.write("");
    check(index.load(fixture.file)==refs::LoadState::Ready&&index.row_count()==0&&
          index.rows_for(L"John",3,16).empty(),"present empty data does not masquerade as missing");
    fixture.write("\xEF\xBB\xBF"
                  "John.3.16\tRom.5.8\t-85\r\n"
                  "Gen.1.1\tRev.22.21\t0\r\n"
                  "John.3.16\tRom.5.8-Rom.5.9\t1323\r\n"
                  "John.3.16\tRom.5.8\t-85\r\n"
                  "John.3.16\tRom.16.27-1Cor.1.2\t-1\r\n"
                  "John.3.16\tJohn.3.36-John.4.2\t19"); // No final newline.
    check(index.load(fixture.file)==refs::LoadState::Ready&&index.row_count()==6,"BOM, CRLF and no terminal LF");
    const auto& rows=index.rows_for(L"Yohanes",3,16);
    check(rows.size()==5&&index.rows_for(L"John",3,16).size()==5&&index.rows_for(L" yoh. ",3,16).size()==5,
          "localized, OSIS and aliased source IDs");
    check(rows[0].book==L"Rom"&&rows[0].chapter==5&&rows[0].verse==8&&rows[0].weight==-85&&
          !rows[0].is_range()&&rows[0].end_book.empty()&&rows[0].end_verse==0,"negative weight singleton exact");
    check(rows[1].weight==1323&&rows[1].end_book==L"Rom"&&rows[1].end_chapter==5&&rows[1].end_verse==9,
          "same-chapter range exact");
    check(rows[2].weight==-85&&rows[2].book==rows[0].book&&rows[2].chapter==rows[0].chapter&&
          rows[2].verse==rows[0].verse,"input duplicate/order preserved and not weight sorted");
    check(rows[3].book==L"Rom"&&rows[3].chapter==16&&rows[3].verse==27&&rows[3].end_book==L"1Cor"&&
          rows[3].end_chapter==1&&rows[3].end_verse==2&&rows[3].weight==-1&&rows[3].is_range(),"true cross-book range endpoints");
    check(rows[4].book==L"John"&&rows[4].chapter==3&&rows[4].verse==36&&rows[4].end_book==L"John"&&
          rows[4].end_chapter==4&&rows[4].end_verse==2,"same book cross-chapter endpoint");
    check(index.rows_for(L"Yohanes",3,17).empty()&&index.rows_for(L"John",0,16).empty()&&
          index.rows_for(L"unknown",3,16).empty()&&index.state()==refs::LoadState::Ready,"clean no-match and out-of-bounds");
    check(refs::canonical_book(L"1Kgs")==L"1rajaraja"&&refs::canonical_book(L"1 Raja-raja")==L"1rajaraja"&&
          refs::canonical_book(L"Song")==L"kidungagung"&&refs::canonical_book(L"invalid").empty(),"stable target normalization");

    corrupt(fixture,index,"John.3.17\t1Cor.1.2-Rom.16.27\t1\n","reject cross-book end before start");
    corrupt(fixture,index,"John.3.17\tJohn.4.2-John.3.36\t1\n","reject earlier chapter endpoint");
    corrupt(fixture,index,"John.3.17\tJohn.3.6-John.3.3\t1\n","reject earlier verse endpoint");
    corrupt(fixture,index,"John.3.17\tTob.1.1\t1\n","reject unknown OSIS book");
    corrupt(fixture,index,"John.3.17\tJohn.1000.1\t1\n","reject chapter greater than bound");
    corrupt(fixture,index,"John.3.17\tJohn.4.0\t1\n","reject verse zero");
    corrupt(fixture,index,"John.3.17-John.3.18\tJohn.4.1\t1\n","reject source range");
    corrupt(fixture,index,"John.3.17\tJohn.3.1\t-2147483649\n","reject signed vote overflow");
    corrupt(fixture,index,"John.3.17\tJohn.3.16\t1\textra\n","reject extra columns");
    corrupt(fixture,index,"from\tto\tvotes\n","unexpected TSV version/header is invalid");
    corrupt(fixture,index,std::string(165,'x')+"\n","reject overlong physical line");
    corrupt(fixture,index,std::string("John.3.17\tJohn.3.16\t1\0",22)+"junk\n","reject embedded NUL");
    std::string maximal;
    constexpr int max_per_source=4096;
    for(int i=0;i<max_per_source;++i) maximal+="John.3.16\tRom.5.8\t0\n";
    fixture.write(maximal);
    check(index.load(fixture.file)==refs::LoadState::Ready&&index.rows_for(L"John",3,16).size()==max_per_source,
          "exact per-source limit supported");
    fixture.write(maximal+"John.3.16\tRom.5.9\t0\n");
    check(index.load(fixture.file)==refs::LoadState::Invalid&&index.row_count()==0,"per-source limit enforced atomically");
}

void official(const fs::path& path) {
    refs::Index index;
    check(index.load(path)==refs::LoadState::Ready,"bundled official data loads");
    check(index.row_count()==344799,"bundled 2026-12-14 snapshot exact row count");
    const auto& john=index.rows_for(L"Yohanes",3,16);
    check(has(john,L"Rom",5,8,L"",0,0,1003),"Yohanes 3:16 points to Roma 5:8 (exact source snapshot)");
    check(has(john,L"1Tim",1,15,L"1Tim",1,16,294),"Yohanes 3:16 points to 1 Timotius 1:15-16");
    check(has(index.rows_for(L"Bilangan",3,1),L"Lev",27,34,L"Num",1,1,2),
          "bundled actual cross-book endpoint Imamat 27:34 to Bilangan 1:1");
    std::cout<<"PASS official snapshot: "<<index.row_count()<<" rows\n";
}
} // namespace

int wmain(int argc,wchar_t** argv) {
    try {
        check(argc<=2,"usage: cross-refs-tests.exe [data\\crossrefs.tsv]");
        fixtures();
        std::cout<<"PASS cross-reference headless fixtures\n";
        if(argc==2) official(argv[1]);
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL cross-references: "<<e.what()<<"\n";
        return 1;
    }
}
