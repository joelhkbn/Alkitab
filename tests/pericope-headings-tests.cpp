// Standalone AYT pericope fixture checks; execution is deferred until Big QA.
#include "../src/pericope_headings.hpp"
#include <windows.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>

namespace fs=std::filesystem;

namespace {
void expect(bool ok,const char* why) {
    if(!ok) throw std::runtime_error(why);
}
struct Fixture {
    fs::path dir,file;
    Fixture() {
        dir=fs::temp_directory_path()/(L"AlkitabKlasik-Pericopes-QA-"+
            std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
        expect(fs::create_directory(dir),"create isolated fixture");
        file=dir/L"ayt-headings.tsv";
    }
    ~Fixture() {
        std::error_code ec;
        fs::remove(file,ec);
        fs::remove(dir,ec);
    }
    void write(const std::string& content) {
        std::ofstream f(file,std::ios::binary|std::ios::trunc);
        expect(static_cast<bool>(f),"open fixture for writing");
        f.write(content.data(),static_cast<std::streamsize>(content.size()));
        f.close();
        expect(static_cast<bool>(f),"write fixture bytes");
    }
};
void state_invalid(Fixture& fx,const std::string& suffix,const char* why) {
    fx.write("John\t1\t1\tValid heading\n"+suffix);
    const auto broken=bible::load_pericopes(fx.file);
    expect(broken.state==bible::PericopeState::invalid,why);
    expect(broken.row_count==0&&broken.entries.empty()&&
           !bible::pericopes_at(broken,L"Yohanes",1,1),"invalid file cannot publish partial rows");
}
void fixtures() {
    using bible::PericopeState;
    Fixture fx;
    const auto missing=bible::load_pericopes(fx.file);
    expect(missing.state==PericopeState::missing&&missing.row_count==0&&
           !bible::pericopes_at(missing,L"Yohanes",1,1),"missing data is explicit");
    fx.write("");
    const auto empty=bible::load_pericopes(fx.file);
    expect(empty.state==PericopeState::invalid&&empty.row_count==0,"empty file is invalid");
    fx.write("\xEF\xBB\xBF"
             "John\t1\t1\tJudul sama\r\n"
             "Yohanes\t1\t1\tKedua<br/>Baris &amp; teks\r\n"
             "Yohanes\t1\t3\tJudul sama\r\n"
             "Mazmur\t119\t160\tTeks <br> tetap literal\r\n"
             "Yohanes\t3\t16\tKasih dan pengharapan");
    const auto valid=bible::load_pericopes(fx.file);
    expect(valid.state==PericopeState::ready&&valid.row_count==5,
           "BOM, CRLF, terminal LF optional and repeated anchors count");
    const auto* start=bible::pericopes_at(valid,L"Yoh.",1,1);
    expect(start&&start->size()==2&&start->at(0)==L"Judul sama"&&
           start->at(1)==L"Kedua\nBaris &amp; teks","same-anchor different headings keep order; exact <br/> becomes LF");
    const auto* repeated=bible::pericopes_at(valid,L"John",1,3);
    expect(repeated&&repeated->size()==1&&repeated->front()==L"Judul sama"&&repeated!=start,
           "identical labels at distinct anchors stay independent");
    const auto* other=bible::pericopes_at(valid,L"Psalm",119,160);
    expect(other&&other->front()==L"Teks <br> tetap literal","non-exact marker remains literal");
    expect(!bible::pericopes_at(valid,L"Yohanes",1,2)&&
           !bible::pericopes_at(valid,L"Yohanes",1,4)&&
           !bible::pericopes_at(valid,L"Yohanes",2,1)&&
           !bible::pericopes_at(valid,L"Matius",1,1),"never substitute neighboring verse, chapter or book");
    const auto another_edition=bible::load_pericopes(fx.dir/L"ags-headings.tsv");
    expect(another_edition.state==PericopeState::missing&&
           !bible::pericopes_at(another_edition,L"Yohanes",1,1),"missing edition file never borrows AYT headings");

    state_invalid(fx,"John\t1\t0\tInvalid chapter anchor\n","zero verse is invalid");
    state_invalid(fx,"John\t0\t1\tInvalid chapter\n","zero chapter is invalid");
    state_invalid(fx,"John\t1000\t1\tOut of bounds\n","out-of-bounds chapter is invalid");
    state_invalid(fx,"Yohanes\t1\t1\tValid heading\n","exact duplicate at canonical alias anchor is invalid");
    state_invalid(fx,"John\t1\t1\t\n","duplicate anchor with blank title is invalid");
    state_invalid(fx,"John\t1\t1\tDuplicate with extra\tcolumns\n","duplicate anchor with malformed repeated record is invalid");
    state_invalid(fx,"John\t1\t1\t\xC3\x28\n","malformed UTF-8 rejects the whole file");
}

void bundled(const fs::path& p) {
    const auto published=bible::load_pericopes(p);
    expect(published.state==bible::PericopeState::ready,"official snapshot loads");
    expect(published.row_count==2603,"official snapshot exactly 2603 heading rows");
    std::set<std::wstring> books;
    for(const auto& item:published.entries) books.insert(std::get<0>(item.first));
    expect(books.size()==66,"official snapshot covers 66 canonical books");
    const auto* first=bible::pericopes_at(published,L"Kejadian",1,1);
    expect(first&&first->size()==1&&first->front()==L"Permulaan Penciptaan","publisher exact Kejadian 1:1");
    const auto* born=bible::pericopes_at(published,L"Yohanes",3,1);
    const auto* testimony=bible::pericopes_at(published,L"John",3,22);
    expect(born&&born->front()==L"Arti Dilahirkan Kembali"&&testimony&&
           testimony->front()==L"Yohanes Bersaksi tentang Yesus","publisher exact Yohanes 3 anchors");
    const auto* line_break=bible::pericopes_at(published,L"Lukas",15,11);
    expect(line_break&&line_break->front()==L"Perumpamaan Dua Anak Laki-Laki\nAnak Bungsu Meninggalkan Ayahnya",
           "publisher exact Lukas 15:11 permitted line break");
    const auto* first_cor=bible::pericopes_at(published,L"1 Korintus",1,1);
    const auto* second_cor=bible::pericopes_at(published,L"2 Korintus",1,1);
    expect(first_cor&&second_cor&&first_cor!=second_cor&&first_cor->front()==L"Salam dari Paulus"&&
           second_cor->front()==L"Salam dari Paulus","same publisher title at two distinct book anchors");
    std::cout<<"PASS official AYT snapshot: "<<published.row_count<<" rows, "<<books.size()<<" books\n";
}
}

int wmain(int argc,wchar_t** argv) {
    try {
        expect(argc<=2,"usage: pericope-headings-tests.exe [data\\ayt-headings.tsv]");
        fixtures();
        std::cout<<"PASS AYT pericope model fixtures\n";
        if(argc==2) bundled(argv[1]);
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL pericope headings: "<<e.what()<<'\n';
        return 1;
    }
}
