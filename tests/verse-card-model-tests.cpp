// Headless model tests for the isolated Kartu Ayat lane; run after integration.
#include "../src/verse_card_model.hpp"
#include <array>
#include <climits>
#include <iostream>
#include <stdexcept>
#include <string>

namespace cards=bible::verse_card;

namespace {
void check(bool ok,const char* why) {
    if(!ok) throw std::runtime_error(why);
}
void sizes() {
    constexpr std::array<std::wstring_view,6> labels{L"16:9",L"9:16",L"1:1",L"3:4",L"4:3",L"4:5"};
    constexpr std::array<cards::Size,6> dimensions{{
        {1920,1080},{1080,1920},{1080,1080},{1080,1440},{1440,1080},{1080,1350}
    }};
    check(cards::presets.size()==labels.size(),"all six presets are present");
    for(std::size_t i=0;i<labels.size();++i){
        check(cards::presets[i].label==labels[i]&&cards::presets[i].pixels==dimensions[i]&&
              cards::valid_size(dimensions[i]),"preset label and exact pixel size");
    }
    check(cards::custom_ratio(21,9)==cards::Size{1920,823},"nonintegral custom rounded to nearest pixel");
    check(cards::custom_ratio(2,3,1800)==cards::Size{1200,1800},"custom portrait with explicit long edge");
    check(cards::parse_ratio(L" 31 : 20 ",1550)==cards::Size{1550,1000},"whitespace in custom W:H handled");
    check(cards::parse_ratio(L"1:8")==cards::Size{240,1920}&&
          cards::custom_ratio(8,1)==cards::Size{1920,240},"both orientations at 8:1 fit");
    check(cards::valid_size({4096,512})&&cards::valid_size({512,4096})&&cards::valid_size({4096,4096})&&
          cards::valid_size({240,240}),"min/max dimensions and maximum pixel budget");
    check(!cards::valid_size({4096,511})&&!cards::valid_size({239,1920})&&
          !cards::valid_size({4097,4096})&&!cards::valid_size({-1,1080}),"out-of-budget or malformed dimensions");
    check(!cards::custom_ratio(9,1)&&!cards::custom_ratio(1,9),"aspect ratio outside 8:1 is rejected");
    check(!cards::custom_ratio(0,1)&&!cards::custom_ratio(-20,9),"zero and negative ratio components are rejected");
    check(!cards::custom_ratio(100001,100000),"ratio component above max is rejected");
    check(!cards::custom_ratio(1,1,4097),"long edge above maximum is rejected");
    check(cards::custom_ratio(1,8,1919)==cards::Size{240,1919},"short edge rounded to exact minimum is accepted");
    check(!cards::custom_ratio(1,8,1915),"short edge rounded below minimum is rejected");
    check(!cards::parse_ratio(L"4x5")&&!cards::parse_ratio(L"4:5:3")&&!cards::parse_ratio(L"4.5:3")&&
          !cards::parse_ratio(L"+4:5")&&!cards::parse_ratio(L" 0 : 4 ")&&!cards::parse_ratio(L"16:"),
          "custom text accepts only positive W:H integers");
}
void texts() {
    cards::Card good{{1080,1350},L"Ayat untuk uji.\r\nBaris kedua.\tLanjutan",L"Yohanes 1:5",L"AYT"};
    check(cards::valid_card(good),"bounded multiline text and valid metadata");
    auto bad=good;bad.size={1080,0};
    check(!cards::valid_card(bad),"invalid size cannot form a card");
    bad=good;bad.verse=L" \r\n\t\u00A0";
    check(!cards::valid_card(bad),"only whitespace cannot form a verse card");
    bad=good;bad.verse=std::wstring(cards::max_verse_length+1,L'A');
    check(!cards::valid_card(bad),"oversized verse rejected without truncation");
    bad.verse.pop_back();
    check(cards::valid_card(bad),"verse exactly at code-unit limit is accepted for measuring");
    bad=good;bad.reference.clear();
    check(!cards::valid_card(bad),"reference is required");
    bad=good;bad.reference=L"Yohanes\n1:5";
    check(!cards::valid_card(bad),"reference cannot inject lines");
    bad=good;bad.reference=std::wstring(cards::max_reference_length+1,L'R');
    check(!cards::valid_card(bad),"reference bound");
    bad=good;bad.edition.clear();
    check(!cards::valid_card(bad),"edition attribution is required");
    bad.edition=std::wstring(cards::max_edition_length+1,L'X');
    check(!cards::valid_card(bad),"edition bound");
    bad.edition=L"AYT\r\nTB";
    check(!cards::valid_card(bad),"edition cannot inject lines");
    bad=good;bad.verse.push_back(L'\0');
    check(!cards::valid_card(bad),"embedded NUL rejected");
    bad=good;bad.verse.push_back(static_cast<wchar_t>(0x202E));
    check(!cards::valid_card(bad),"unsafe directional override rejected");
    auto unicode=good;
    unicode.verse=L"Hati \u00E9 e\u0301 \u4E2D \u05E9 \U0001F4D6 \U0001F320";
    check(cards::valid_card(unicode),"accents, combining marks, broad Unicode and high-plane code points");
    bad=good;bad.verse.push_back(static_cast<wchar_t>(0xD800));
    check(!cards::valid_card(bad),"unpaired high surrogate rejected");
    bad=good;bad.verse.push_back(static_cast<wchar_t>(0xDC00));
    check(!cards::valid_card(bad),"unpaired low surrogate rejected");
#if WCHAR_MAX <= 0xFFFF
    unicode.verse=L"A ";
    unicode.verse.push_back(static_cast<wchar_t>(0xD83D));
    unicode.verse.push_back(static_cast<wchar_t>(0xDCD6));
    check(cards::valid_card(unicode),"well-formed Windows surrogate pair accepted");
#else
    bad=good;bad.verse.push_back(static_cast<wchar_t>(0x110000));
    check(!cards::valid_card(bad),"code point above Unicode maximum rejected");
#endif
}
}

int main() {
    try {
        sizes();
        texts();
        std::cout<<"PASS Kartu Ayat model: presets, aspect and pixel limits, text and Unicode validation\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL Kartu Ayat model: "<<e.what()<<'\n';
        return 1;
    }
}
