#pragma once
#include "atlas_raster.hpp"
#include "parables.hpp"

namespace parables {
class Illustrations {
    std::filesystem::path folder;
    std::map<std::string,atlasart::Digest,std::less<>> index;
public:
    explicit Illustrations(const std::filesystem::path& data) {
        if(data.empty()) return;
        folder=data/L"parables";
        auto content=atlasart::bytes(folder/L"manifest.tsv",65536);
        if(content.compare(0,3,"\xEF\xBB\xBF")==0) content.erase(0,3);
        std::istringstream rows(std::move(content));
        std::string line;
        if(!std::getline(rows,line)) return;
        if(!line.empty()&&line.back()=='\r') line.pop_back();
        if(line!="alkitab-parables-art-v1") return;
        decltype(index) verified;
        std::set<atlasart::Digest> distinct;
        while(std::getline(rows,line)) {
            if(!line.empty()&&line.back()=='\r') line.pop_back();
            if(line.empty()) continue;
            const auto a=line.find('\t');
            const auto b=a==std::string::npos?a:line.find('\t',a+1);
            const auto c=b==std::string::npos?b:line.find('\t',b+1);
            if(c==std::string::npos) return;
            const auto id=line.substr(0,a);
            const auto* found=std::find_if(entries,entries+count,[&](const Entry& e){return atlasart::utf8(e.id)==id;});
            atlasart::Digest digest{};
            if(found==entries+count||line.substr(a+1,b-a-1)!=atlasart::utf8(found->title)||
               line.substr(b+1,c-b-1)!=atlasart::utf8(found->primary)||
               !atlasart::parseDigest(line.substr(c+1),digest)||!distinct.insert(digest).second||
               !verified.emplace(id,digest).second) return;
        }
        index=std::move(verified);
    }
    std::string jpeg(const Entry& entry) const {
        const auto id=atlasart::utf8(entry.id);
        const auto it=index.find(id);
        if(it==index.end()) return {};
        auto raw=atlasart::bytes(folder/(id+".jpg"),512*1024);
        if(raw.size()<4||raw.compare(0,3,"\xFF\xD8\xFF")!=0||!atlasart::matchesDigest(raw,it->second)) return {};
        return raw;
    }
};
} // namespace parables
