#pragma once
#include <objidl.h>
#include <gdiplus.h>
#include <wincrypt.h>
#include <array>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "atlas_model.hpp"
#include "atlas_gallery.hpp"

namespace atlasart {
namespace gd=Gdiplus;
namespace path=std::filesystem;
using Digest=std::array<BYTE,32>;

inline std::string bytes(const path::path& file,size_t limit) {
    std::error_code err;
    if(!path::is_regular_file(file,err)||err) return {};
    const auto size=path::file_size(file,err);
    if(err||size==0||size>limit) return {};
    std::ifstream in(file,std::ios::binary);
    std::string buffer(static_cast<size_t>(size),'\0');
    if(!in.read(buffer.data(),static_cast<std::streamsize>(size))||in.peek()!=std::char_traits<char>::eof()) return {};
    return buffer;
}
inline std::string utf8(const wchar_t* s) {
    const int count=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s,-1,nullptr,0,nullptr,nullptr);
    if(count<2) return {};
    std::string out(static_cast<size_t>(count),'\0');
    if(!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s,-1,out.data(),count,nullptr,nullptr)) return {};
    out.pop_back();
    return out;
}
inline std::string sceneId(int era,int site) {
    auto n=[](int i){return (i<10?"0":"")+std::to_string(i);};
    return n(era+1)+"-"+n(site+1);
}
inline int hexDigit(char c) {
    if(c>='0'&&c<='9') return c-'0';
    if(c>='A'&&c<='F') return c-'A'+10;
    if(c>='a'&&c<='f') return c-'a'+10;
    return -1;
}
inline bool parseDigest(const std::string& value,Digest& out) {
    if(value.size()!=out.size()*2) return false;
    for(size_t i=0;i<out.size();++i) {
        const int a=hexDigit(value[i*2]),b=hexDigit(value[i*2+1]);
        if(a<0||b<0) return false;
        out[i]=static_cast<BYTE>(a*16+b);
    }
    return true;
}
inline bool matchesDigest(const std::string& input,const Digest& expected) {
    HCRYPTPROV provider=0;
    HCRYPTHASH hash=0;
    bool ok=false;
    if(CryptAcquireContextW(&provider,nullptr,MS_ENH_RSA_AES_PROV_W,PROV_RSA_AES,CRYPT_VERIFYCONTEXT)) {
        if(CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)) {
            Digest actual{};
            DWORD len=static_cast<DWORD>(actual.size());
            ok=CryptHashData(hash,reinterpret_cast<const BYTE*>(input.data()),static_cast<DWORD>(input.size()),0)
                && CryptGetHashParam(hash,HP_HASHVAL,actual.data(),&len,0) && len==actual.size() && actual==expected;
            CryptDestroyHash(hash);
        }
        CryptReleaseContext(provider,0);
    }
    return ok;
}
class RasterStore {
    struct Entry {bool ready=false;Digest sha{};};
    path::path folder;
    std::map<std::string,Digest,std::less<>> gallery;
    std::string checkedJpeg(const path::path& file,const Digest& sha) const {
        auto input=bytes(folder/file,512*1024);
        if(input.size()<4||input.compare(0,3,"\xff\xd8\xff")!=0||!matchesDigest(input,sha)) return {};
        return input;
    }
    void readGallery() {
        auto data=bytes(folder/L"gallery.tsv",65536);
        if(data.compare(0,3,"\xEF\xBB\xBF")==0) data.erase(0,3);
        std::istringstream rows(std::move(data));
        std::string line;
        if(!std::getline(rows,line)) return;
        if(!line.empty()&&line.back()=='\r') line.pop_back();
        if(line!="alkitab-atlas-gallery-v1") return;
        decltype(gallery) candidate;
        std::set<Digest> distinct;
        while(std::getline(rows,line)) {
            if(!line.empty()&&line.back()=='\r') line.pop_back();
            if(line.empty()) continue;
            const auto a=line.find('\t');
            if(a==std::string::npos) return;
            const auto b=line.find('\t',a+1);
            if(b==std::string::npos) return;
            const auto c=line.find('\t',b+1);
            if(c==std::string::npos) return;
            const auto id=line.substr(0,a);
            const auto* scene=galleryScene(id);
            Digest digest{};
            if(!scene||line.substr(a+1,b-a-1)!=utf8(scene->title)||
               line.substr(b+1,c-b-1)!=utf8(scene->ref)||!parseDigest(line.substr(c+1),digest)||
               !distinct.insert(digest).second||!candidate.emplace(id,digest).second) return;
        }
        gallery=std::move(candidate);
    }
    std::array<std::vector<Entry>,atlas::eraCount> index;
public:
    // No file names or external paths come from the index. A row binds a
    // verified JPEG to an exact place and reference, not just its list order.
    explicit RasterStore(const path::path& data) {
        if(data.empty()) return;
        folder=data/L"atlas-context";
        readGallery();
        std::string dataBytes=bytes(folder/L"manifest.tsv",65536);
        if(dataBytes.empty()) return;
        if(dataBytes.compare(0,3,"\xEF\xBB\xBF")==0) dataBytes.erase(0,3);
        std::istringstream rows(std::move(dataBytes));
        std::string line;
        if(!std::getline(rows,line)) return;
        if(!line.empty()&&line.back()=='\r') line.pop_back();
        if(line!="alkitab-atlas-gpt-image-v1") return;
        auto candidate=index;
        for(int era=0;era<atlas::eraCount;++era) candidate[era].resize(atlas::eras[era].sites.size());
        std::set<Digest> distinct;
        while(std::getline(rows,line)) {
            if(!line.empty()&&line.back()=='\r') line.pop_back();
            if(line.empty()) continue;
            const size_t a=line.find('\t'),b=line.find('\t',a==std::string::npos?a:a+1),
                         c=line.find('\t',b==std::string::npos?b:b+1);
            if(a!=5||b==std::string::npos||c==std::string::npos||line[2]!='-'||
               line.find('\t',c+1)!=std::string::npos) return;
            for(int i:{0,1,3,4}) if(line[i]<'0'||line[i]>'9') return;
            const int era=(line[0]-'0')*10+(line[1]-'0')-1,site=(line[3]-'0')*10+(line[4]-'0')-1;
            if(era<0||era>=atlas::eraCount||site<0||site>=static_cast<int>(candidate[era].size())) return;
            auto& slot=candidate[era][site];
            const auto& marker=atlas::eras[era].sites[site];
            if(slot.ready||!parseDigest(line.substr(c+1),slot.sha)||!distinct.insert(slot.sha).second||
               line.substr(a+1,b-a-1)!=utf8(marker.name)||line.substr(b+1,c-b-1)!=utf8(marker.ref)) return;
            slot.ready=true;
        }
        index=std::move(candidate);
    }
    std::string jpeg(int era,int site) const {
        if(era<0||era>=atlas::eraCount||site<0||site>=static_cast<int>(index[era].size())) return {};
        const auto& asset=index[era][site];
        if(!asset.ready) return {};
        return checkedJpeg(sceneId(era,site)+".jpg",asset.sha);
    }
    bool hasGallery(const GalleryScene& scene) const {return gallery.find(scene.id)!=gallery.end();}
    std::string jpeg(const GalleryScene& scene) const {
        const auto it=gallery.find(scene.id);
        return it==gallery.end()?std::string{}:checkedJpeg(std::string(scene.id)+".jpg",it->second);
    }
};
class RasterScene {
    IStream* stream=nullptr;
    gd::Image* image=nullptr;
    void clear() {
        delete image;image=nullptr;
        if(stream) {stream->Release();stream=nullptr;}
    }
public:
    RasterScene()=default;
    RasterScene(const RasterScene&)=delete;
    RasterScene& operator=(const RasterScene&)=delete;
    ~RasterScene() {clear();}
    bool load(const RasterStore& store,int era,int site) {return loadBytes(store.jpeg(era,site));}
    bool load(const RasterStore& store,const GalleryScene& scene) {return loadBytes(store.jpeg(scene));}
private:
    bool loadBytes(const std::string& input) {
        clear();
        if(input.empty()||CreateStreamOnHGlobal(nullptr,TRUE,&stream)!=S_OK) return false;
        ULONG written=0;
        LARGE_INTEGER zero{};
        if(stream->Write(input.data(),static_cast<ULONG>(input.size()),&written)!=S_OK||
           written!=input.size()||stream->Seek(zero,STREAM_SEEK_SET,nullptr)!=S_OK) {
            clear(); return false;
        }
        image=gd::Image::FromStream(stream,FALSE);
        GUID format{};
        if(!image||image->GetLastStatus()!=gd::Ok||image->GetRawFormat(&format)!=gd::Ok||
           !IsEqualGUID(format,gd::ImageFormatJPEG)||image->GetWidth()<320||image->GetWidth()>880||
           image->GetWidth()!=image->GetHeight()*2) {
            clear();return false;
        }
        return true;
    }
public:
    bool paint(HDC dc,int w,int h) const {
        if(!image||w<1||h<1) return false;
        gd::Graphics g(dc);
        g.SetPageUnit(gd::UnitPixel);
        g.SetInterpolationMode(gd::InterpolationModeHighQualityBicubic);
        g.SetPixelOffsetMode(gd::PixelOffsetModeHalf);
        gd::ImageAttributes edges;
        edges.SetWrapMode(gd::WrapModeTileFlipXY);
        return g.DrawImage(image,gd::Rect(0,0,w,h),0,0,static_cast<int>(image->GetWidth()),
                           static_cast<int>(image->GetHeight()),gd::UnitPixel,&edges)==gd::Ok;
    }
};
} // namespace atlasart
