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
    fs::path root=base/L"atlas-context",manifest=root/L"manifest.tsv",image=root/L"02-08.jpg";
    Files() {assert(fs::create_directories(root));}
    ~Files() {
        std::error_code ignored;
        for(const auto& p:{image,manifest,root,base}) fs::remove(p,ignored);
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
    }
    gd::GdiplusShutdown(token);
    CoUninitialize();
    std::cout<<"Atlas image pack: verified JPEG, wrong ref, wrong shape, missing, corrupt and duplicate cases passed\n";
}
