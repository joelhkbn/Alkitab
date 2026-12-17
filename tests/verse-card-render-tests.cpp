#include "verse_card_render.hpp"
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>

int main() {
    using namespace bible::verse_card;
    namespace fs = std::filesystem;
    const auto scratch=fs::temp_directory_path()/(L"Alkitab-Kartu-QA-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    if (!fs::create_directory(scratch)) return 1;
    struct Cleanup {
        fs::path root;
        ~Cleanup() {
            std::error_code ignored;
            for (std::size_t i=0;i<presets.size();++i)
                fs::remove(root/(L"synthetic-kartu-"+std::to_wstring(i)+L".png"),ignored);
            fs::remove(root/L"must-not-save.png",ignored);
            fs::remove(root,ignored);
        }
    } cleanup{scratch};
    int checks = 0, failed = 0;
    const auto expect = [&](bool yes,const char* label) {
        ++checks;
        if (!yes) { ++failed; std::cerr << "Fail " << label << '\n'; }
    };
    const std::array<Theme,3> flavors={Theme::terang,Theme::klasik,Theme::malam};
    const wchar_t* ids[]={L"AYT",L"AGS",L"WEB"};
    for (std::size_t i=0; i<presets.size(); ++i) {
        const Card card{presets[i].pixels, L"Ini teks sintetis untuk melihat lekuk huruf.\r\nPembaca dapat menilai ruang, ritme, dan jarak tanpa mengutip ayat.", L"Rujukan uji 3:16", ids[i%3]};
        auto output=render_card(card,flavors[i%flavors.size()]);
        if (output.status!=Result::ok) std::wcerr << L"Render "<<presets[i].label<<L": "<<result_message(output.status)<<L"\n";
        expect(output.status==Result::ok && output.actual_size==card.size && output.fit_font>0 && output.can_export(),"fit + exact canvas + enabled export");
        const auto file=scratch/(std::wstring(L"synthetic-kartu-")+std::to_wstring(i)+L".png");
        expect(save_png(output,file)==Result::ok,"PNG encode");
        std::array<unsigned char,24> bytes{};
        std::ifstream in(file,std::ios::binary); in.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
        const auto be=[&](std::size_t n){
           return (std::uint32_t(bytes[n])<<24) | (std::uint32_t(bytes[n+1])<<16) | (std::uint32_t(bytes[n+2])<<8) | std::uint32_t(bytes[n+3]);
        };
        expect(bool(in) && bytes[0]==137 && bytes[1]==80 && be(16)==static_cast<std::uint32_t>(card.size.width) && be(20)==static_cast<std::uint32_t>(card.size.height),"lossless PNG dimensions");
    }
    const Card demo{{1080,1080},L"Sintetis saja untuk pratinjau.",L"Contoh 1:1",L"DEMO"};
    const auto demo_image=render_card(demo);
    expect(demo_image.status==Result::ok && !demo_image.can_export() && save_png(demo_image,scratch/L"must-not-save.png")==Result::export_disabled && !fs::exists(scratch/L"must-not-save.png"),
           "unlicensed demo cannot export");
    const auto overflow=render_card(Card{{1080,1080},std::wstring(8192,L'W'),L"Banyak 1:1",L"AYT"});
    expect(overflow.status==Result::text_too_long && !overflow.can_export(),"long text rejected, not clipped");
    HDC desk=GetDC(nullptr);
    HDC dc=CreateCompatibleDC(desk);
    HBITMAP b=CreateCompatibleBitmap(desk,400,240);
    const auto old=SelectObject(dc,b);
    expect(draw_preview(dc,RECT{0,0,400,240},demo_image),"letterboxed preview");
    SelectObject(dc,old); DeleteObject(b); DeleteDC(dc); ReleaseDC(nullptr,desk);
    std::cout << (checks-failed) << '/' << checks << " verse card renderer smoke checks passed.\n";
    return failed ? 1 : 0;
}