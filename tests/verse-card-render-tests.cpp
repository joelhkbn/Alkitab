#include "verse_card_render.hpp"
#include <objidl.h>
#include <gdiplus.h>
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
        in.close();
        const auto sketch=render_card(card,Theme::sketsa);
        expect(sketch.status==Result::ok && sketch.actual_size==card.size && sketch.fit_font>0 && sketch.can_export(), "Sketsa fits + exports on every preset");
        expect(save_png(sketch,file)==Result::ok, "Sketsa encodes directly to the requested PNG");
        // Keep the Rendered instance alive for the built-in GDI+ decoder lifetime.
        Gdiplus::Bitmap decoded(file.c_str());
        Gdiplus::Color corner, other;
        expect(decoded.GetLastStatus()==Gdiplus::Ok &&
               decoded.GetWidth()==static_cast<UINT>(card.size.width) && decoded.GetHeight()==static_cast<UINT>(card.size.height) &&
               decoded.GetPixel(0,0,&corner)==Gdiplus::Ok && decoded.GetPixel(card.size.width-1,card.size.height-1,&other)==Gdiplus::Ok &&
               corner.GetValue()==0xff232733u && corner.GetValue()==other.GetValue(), "Sketsa flat charcoal + requested dimensions");
        // A vertical scan at the exact center can fall between two words.
        // Test a narrow band across the center, separating the muted credit
        // at the foot of the page from the near-white illustration and text.
        int central_ink=0, source_ink=0;
        for (int y=0;y<card.size.height;++y) {
            for(int x=card.size.width/2-24;x<card.size.width/2+24;x+=2) {
                Gdiplus::Color c;
                if (decoded.GetPixel(x,y,&c)!=Gdiplus::Ok) continue;
                if (c.GetRed()>225 && y>card.size.height/10 && y<card.size.height*8/10) ++central_ink;
                if (c.GetRed()>75 && c.GetRed()<=159 && y>card.size.height*9/10) ++source_ink;
            }
        }
        expect(central_ink>150 && source_ink>20,"Sketsa has a centered mark and visible edition credit");
    }
    const struct { Theme theme; std::uint32_t edge; } paper[] = {
        {Theme::kertas_lawas,0xffdac0a1u}, {Theme::catatan_stabilo,0xfffaf1edu},
        {Theme::serif_editorial,0xfff7f4ebu},
        {Theme::ilustrasi_hangat,0xfffff4e3u}, {Theme::buku_spiral,0xfffdfcf8u},
    };
    for (auto design : paper) {
        for (std::size_t i=0; i<presets.size(); ++i) {
            const Card c{presets[i].pixels,L"Kalimat pertama, kalimat kedua untuk menguji teks asli ini.",
                         L"Rujukan 23:18",L"AYT"};
            const auto themed=render_card(c,design.theme);
            expect(themed.can_export() && themed.actual_size==c.size && themed.fit_font>0,"fresh style accepts each preset");
            const auto file=scratch/(L"synthetic-kartu-"+std::to_wstring(i)+L".png");
            expect(save_png(themed,file)==Result::ok,"fresh style encodes PNG");
            Gdiplus::Bitmap decoded(file.c_str());
            Gdiplus::Color bg;
            const auto delta=[](int a,int b){return a>b?a-b:b-a;};
            bool shape=decoded.GetLastStatus()==Gdiplus::Ok &&
                       decoded.GetWidth()==static_cast<UINT>(c.size.width) &&
                       decoded.GetHeight()==static_cast<UINT>(c.size.height) &&
                       decoded.GetPixel(0,0,&bg)==Gdiplus::Ok;
            if (design.theme==Theme::kertas_lawas) {
                shape=shape && delta(bg.GetBlue(),161) <= 2 && delta(bg.GetRed(),218) <= 2;
            } else {
                shape=shape && bg.GetValue()==design.edge;
            }
            expect(shape,"fresh style has exact PNG dimensions and its own background");
            int body_ink=0, credits=0, emph=0;
            for (int x=c.size.width/10;x<c.size.width*9/10;x+=8) {
                for (int y=c.size.height/5;y<c.size.height;y+=3) {
                    Gdiplus::Color px;
                    if (decoded.GetPixel(x,y,&px)!=Gdiplus::Ok) continue;
                    if (px.GetRed()<110 && y<c.size.height*17/20) ++body_ink;
                    if (px.GetRed()<144 && y>c.size.height*9/10) ++credits;
                    if (px.GetValue()==0xffe1c3d0u && y<c.size.height*4/5) ++emph;
                }
            }
            expect(body_ink>80 && credits>10,"fresh style keeps verse and source credit visible");
            if (design.theme==Theme::catatan_stabilo)
                expect(emph>24,"marker is drawn behind a whole-word phrase");
        }
        const auto long_body=std::wstring(L"Long lines need room even on an unusually shaped page. ");
        std::wstring passage;
        for (int i=1;i<=7;++i) passage+=std::to_wstring(i)+L" "+long_body+L"\r\n";
        const Card medium{{1200,1500},passage,L"Uji tata letak 4:1\u20137",L"AGS"};
        expect(render_card(medium,design.theme).can_export(),"long multi-line passage fits standard custom canvas");
        for (const Size extreme : {Size{240,240},Size{240,1920},Size{1920,240}}) {
            const Card short_input{extreme,L"Damai besertamu.",L"Uji 1:1",L"WEB"};
            expect(render_card(short_input,design.theme).can_export(),"readable short text at bounded custom limits");
            const Card excessive{extreme,std::wstring(max_verse_length,L'W'),L"Uji 1:1",L"WEB"};
            const auto error=render_card(excessive,design.theme);
            expect(error.status==Result::text_too_long && !error.can_export(),"long blocked on custom rather than clipped");
        }
        const auto denied=render_card(Card{{1080,1080},L"One verse only.",L"Contoh 1:1",L"DEMO"},design.theme);
        expect(denied.status==Result::ok && !denied.can_export(),"fresh style does not export demo");
    }
    // All published credits must leave space for the extra designer line.
    for (const auto theme : {Theme::terang, Theme::klasik, Theme::malam, Theme::sketsa,
                 Theme::kertas_lawas, Theme::catatan_stabilo, Theme::serif_editorial,
                 Theme::ilustrasi_hangat, Theme::buku_spiral}) {
        for (const auto edition : ids) {
            for (auto dims : {Size{240,240},Size{240,1920},Size{1920,240}}) {
                const Card brief{dims,L"Damai.",L"Uji 1:1",edition};
                const auto result=render_card(brief,theme);
                if (!result.can_export())
                    std::wcerr<<L"Footer fit: "<<static_cast<int>(theme)<<L" "<<edition
                              <<L" "<<dims.width<<L"x"<<dims.height<<L"\n";
                expect(result.can_export(),"credit and short verse fit the minimum and extreme canvases");
            }
        }
    }
    const Card demo{{1080,1080},L"Sintetis saja untuk pratinjau.",L"Contoh 1:1",L"DEMO"};
    const auto demo_image=render_card(demo);
    expect(demo_image.status==Result::ok && !demo_image.can_export() && save_png(demo_image,scratch/L"must-not-save.png")==Result::export_disabled && !fs::exists(scratch/L"must-not-save.png"),
           "unlicensed demo cannot export");
    const auto overflow=render_card(Card{{1080,1080},std::wstring(8192,L'W'),L"Banyak 1:1",L"AYT"});
    expect(overflow.status==Result::text_too_long && !overflow.can_export(),"long text rejected, not clipped");
    const auto custom=render_card(Card{{1024,800},L"Kalimat pendek untuk kartu.",L"Rujukan 10:11",L"WEB"});
    expect(custom.can_export() && custom.actual_size==Size{1024,800},"default Sketsa supports exact custom pixels");
    const auto long_ref=render_card(Card{{1080,1350},L"Contoh.",L"1 Tesalonika 5:16\u201318",L"AYT"});
    expect(long_ref.can_export(),"Sketsa adjusts the book around long citations");
    HDC desk=GetDC(nullptr);
    HDC dc=CreateCompatibleDC(desk);
    HBITMAP b=CreateCompatibleBitmap(desk,400,240);
    const auto old=SelectObject(dc,b);
    expect(draw_preview(dc,RECT{0,0,400,240},demo_image),"letterboxed preview");
    SelectObject(dc,old); DeleteObject(b); DeleteDC(dc); ReleaseDC(nullptr,desk);
    std::cout << (checks-failed) << '/' << checks << " verse card renderer smoke checks passed.\n";
    return failed ? 1 : 0;
}