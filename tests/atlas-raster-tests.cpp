#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <cassert>
#include <iostream>
#include "atlas_raster.hpp"

namespace {
namespace fs=std::filesystem;
using namespace atlasart;
void write(const fs::path& p,const std::string& s) {
    std::ofstream out(p,std::ios::binary|std::ios::trunc);
    assert(out.write(s.data(),static_cast<std::streamsize>(s.size())));
}
std::string hash(const std::string& s) {
    HCRYPTPROV p=0;HCRYPTHASH h=0;Digest value{};
    assert(CryptAcquireContextW(&p,nullptr,MS_ENH_RSA_AES_PROV_W,PROV_RSA_AES,CRYPT_VERIFYCONTEXT));
    assert(CryptCreateHash(p,CALG_SHA_256,0,0,&h));
    assert(CryptHashData(h,reinterpret_cast<const BYTE*>(s.data()),static_cast<DWORD>(s.size()),0));
    DWORD n=static_cast<DWORD>(value.size());
    assert(CryptGetHashParam(h,HP_HASHVAL,value.data(),&n,0));
    CryptDestroyHash(h);CryptReleaseContext(p,0);
    constexpr char alphabet[]="0123456789abcdef";
    std::string result;
    for(BYTE b:value) {result+=alphabet[b>>4];result+=alphabet[b&15];}
    return result;
}
struct Files {
    fs::path base=fs::temp_directory_path()/(L"alkitab-atlas-raster-"+std::to_wstring(GetCurrentProcessId())+
        L"-"+std::to_wstring(GetTickCount64()));
    fs::path root=base/L"atlas-context",manifest=root/L"manifest.tsv",image=root/L"02-08.jpg",
             gallery=root/L"gallery.tsv",star=root/L"kelahiran-bintang.jpg";
    Files() {assert(fs::create_directories(root));}
    ~Files() {
        std::error_code ignored;
        for(const auto& p:{image,manifest,star,gallery,root,base}) fs::remove(p,ignored);
    }
};
void jpeg(const fs::path& p,int w,int h) {
    UINT count=0,n=0;
    assert(gd::GetImageEncodersSize(&count,&n)==gd::Ok&&count&&n);
    std::vector<BYTE> buffer(n);
    auto encoders=reinterpret_cast<gd::ImageCodecInfo*>(buffer.data());
    assert(gd::GetImageEncoders(count,n,encoders)==gd::Ok);
    const CLSID* cls=nullptr;
    for(UINT i=0;i<count;++i) if(IsEqualGUID(encoders[i].FormatID,gd::ImageFormatJPEG)) cls=&encoders[i].Clsid;
    assert(cls);
    gd::Bitmap bmp(w,h,PixelFormat24bppRGB);
    {
        gd::Graphics g(&bmp);
        assert(g.Clear(gd::Color(178,112,56))==gd::Ok);
        gd::SolidBrush blue(gd::Color(76,92,140));
        assert(g.FillRectangle(&blue,3,3,30,30)==gd::Ok);
    }
    assert(bmp.Save(p.c_str(),cls)==gd::Ok);
}
}
int main() {
    const auto com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    assert(SUCCEEDED(com));
    gd::GdiplusStartupInput settings;
    settings.SuppressExternalCodecs=TRUE;
    ULONG_PTR token=0;
    assert(gd::GdiplusStartup(&token,&settings,nullptr)==gd::Ok);
    {
        Files files;
        RasterScene scene;
        assert(!scene.load(RasterStore(files.base),1,7));
        jpeg(files.image,590,295);
        auto input=bytes(files.image,512*1024);
        const auto digest=hash(input);
        const std::string header="alkitab-atlas-gpt-image-v1\n";
        const std::string exact="02-08\tMara\tKeluaran 15:23\t"+digest+"\n";
        write(files.manifest,header+exact);
        RasterStore good(files.base);
        assert(good.jpeg(1,7)==input&&good.jpeg(1,6).empty());
        assert(scene.load(good,1,7));
        assert(!scene.load(good,1,6));
        auto altered=input;
        altered.back()^=1;
        write(files.image,altered);
        assert(!scene.load(good,1,7));
        write(files.image,input);
        write(files.manifest,header+"02-08\tMara\tKeluaran 15:24\t"+digest+"\n");
        assert(!scene.load(RasterStore(files.base),1,7));
        write(files.manifest,header+exact+exact);
        assert(!scene.load(RasterStore(files.base),1,7));
        write(files.manifest,header+exact+"02-09\tGosyen (Delta Nil)\tKejadian 47:27\t"+digest+"\n");
        assert(!scene.load(RasterStore(files.base),1,7));
        jpeg(files.image,400,400);
        write(files.manifest,header+"02-08\tMara\tKeluaran 15:23\t"+hash(bytes(files.image,512*1024))+"\n");
        assert(!scene.load(RasterStore(files.base),1,7));
        const auto* star=galleryScene("kelahiran-bintang");
        assert(star&&std::wstring_view(star->ref)==L"Matius 2:2");
        assert(!galleryScene("unknown")&&galleryOrder(8,0)[1]==4&&galleryOrder(8,8)[0]==2&&galleryOrder(8,1)[0]==3);
        assert(galleryOrder(8,2)[0]==-1);
        assert(galleryOrder(9,4)[0]==8&&galleryOrder(9,4)[1]==9);
        assert(galleryOrder(9,6)[0]==7&&galleryOrder(9,1)[0]==-1);
        assert(galleryOrder(1,0)[0]==13&&galleryOrder(1,0)[1]==14);
        assert(galleryOrder(1,2)[0]==15&&galleryOrder(1,1)[0]==-1);
        const auto* crossing=galleryScene("keluaran-penyeberangan-laut");
        assert(crossing&&std::wstring_view(crossing->ref)==L"Keluaran 14:21");
        assert(std::wstring_view(crossing->setting)==L"Kawasan penyeberangan tidak diketahui");
        const auto* tabita=galleryScene("rasul-tabita-yope");
        assert(tabita&&std::wstring_view(tabita->ref)==L"Kisah Para Rasul 9:40");
        jpeg(files.star,650,325);
        const auto starHash=hash(bytes(files.star,512*1024));
        const std::string galleryHeader="alkitab-atlas-gallery-v1\n";
        const std::string validStar="kelahiran-bintang\tOrang majus melihat bintang\tMatius 2:2\t"+starHash+"\n";
        assert(!scene.load(RasterStore(files.base),*star));
        write(files.gallery,galleryHeader+validStar);
        RasterStore both(files.base);
        assert(both.hasGallery(*star)&&scene.load(both,*star));
        assert(!both.hasGallery(galleryScenes[0]));
        write(files.gallery,galleryHeader+"kelahiran-bintang\tOrang majus melihat bintang\tMatius 2:11\t"+starHash+"\n");
        assert(!RasterStore(files.base).hasGallery(*star));
        write(files.gallery,galleryHeader+"../kelahiran-bintang\tOrang majus melihat bintang\tMatius 2:2\t"+starHash+"\n");
        assert(!RasterStore(files.base).hasGallery(*star));
    }
    gd::GdiplusShutdown(token);
    CoUninitialize();
    std::cout<<"Atlas image pack: verified JPEG, wrong ref, wrong shape, missing, corrupt, duplicate and related gallery cases passed\n";
}
