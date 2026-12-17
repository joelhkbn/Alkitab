#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <filesystem>
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace bible::verse_lists {
inline constexpr size_t max_collections=24, max_entries=120, max_name=64;
inline constexpr DWORD max_file_size=2*1024*1024;
struct Entry { std::wstring edition,book; int chapter=0,verse=0; };
struct Collection { std::wstring name; std::vector<Entry> entries; };

namespace detail {
struct Handle {
    HANDLE value=INVALID_HANDLE_VALUE;
    explicit Handle(HANDLE v):value(v) {}
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
    ~Handle(){ if(value&&value!=INVALID_HANDLE_VALUE) CloseHandle(value); }
    bool valid() const { return value&&value!=INVALID_HANDLE_VALUE; }
    bool close(){ if(!valid()) return false; bool ok=CloseHandle(value)!=FALSE; value=INVALID_HANDLE_VALUE; return ok; }
};
inline std::wstring normalize_label(std::wstring_view text) {
    std::wstring out; bool spacing=false;
    for(wchar_t ch:text){
        if(ch==L' '||ch==L'\t'||ch==0xA0){ spacing=!out.empty(); continue; }
        if(ch<32||ch==127||ch==0x2028||ch==0x2029||(ch>=0x202A&&ch<=0x202E)||(ch>=0x2066&&ch<=0x2069)) return {};
        if(spacing) {out.push_back(L' ');spacing=false;}
        out.push_back(ch);
        if(out.size()>max_name) return {};
    }
    return out;
}
inline bool equal_fold(std::wstring_view a,std::wstring_view b) {
    if(a.size()>max_name||b.size()>max_name) return false;
    return CompareStringOrdinal(a.data(),static_cast<int>(a.size()),b.data(),static_cast<int>(b.size()),TRUE)==CSTR_EQUAL;
}
inline bool identity_token(std::wstring_view text) {
    return !text.empty()&&text.size()<=max_name&&normalize_label(text)==text;
}
inline bool valid_entry(const Entry& x) {
    if(x.edition.empty()||x.edition.size()>16||!identity_token(x.book)||x.chapter<1||x.chapter>999||x.verse<1||x.verse>999) return false;
    return std::all_of(x.edition.begin(),x.edition.end(),[](wchar_t c){
        return (c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9')||c==L'-'||c==L'_';
    });
}
inline bool same_entry(const Entry& a,const Entry& b) {
    return a.edition==b.edition&&equal_fold(a.book,b.book)&&a.chapter==b.chapter&&a.verse==b.verse;
}
inline bool decode(const std::string& bytes,std::wstring& text) {
    if(bytes.empty()) {text.clear();return true;}
    if(bytes.size()>max_file_size) return false;
    const int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes.data(),static_cast<int>(bytes.size()),nullptr,0);
    if(n<=0) return false;
    text.resize(static_cast<size_t>(n));
    return MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes.data(),static_cast<int>(bytes.size()),text.data(),n)==n;
}
inline bool encode(const std::wstring& text,std::string& bytes) {
    if(text.empty()) {bytes.clear();return true;}
    if(text.size()>max_file_size) return false;
    const int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),nullptr,0,nullptr,nullptr);
    if(n<=0||n>static_cast<int>(max_file_size)) return false;
    bytes.resize(static_cast<size_t>(n));
    return WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text.data(),static_cast<int>(text.size()),bytes.data(),n,nullptr,nullptr)==n;
}
inline bool read_bytes(const std::filesystem::path& path,std::string& bytes,bool& exists) {
    exists=false; bytes.clear();
    Handle f(CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr));
    if(!f.valid()){
        const DWORD e=GetLastError();
        return e==ERROR_FILE_NOT_FOUND||e==ERROR_PATH_NOT_FOUND;
    }
    exists=true;
    LARGE_INTEGER size{};
    if(!GetFileSizeEx(f.value,&size)||size.QuadPart<0||size.QuadPart>max_file_size) return false;
    bytes.resize(static_cast<size_t>(size.QuadPart));
    if(bytes.empty()) return true;
    DWORD read=0;
    return ReadFile(f.value,bytes.data(),static_cast<DWORD>(bytes.size()),&read,nullptr)&&read==static_cast<DWORD>(bytes.size());
}
inline std::wstring mutex_name(const std::filesystem::path& path) {
    std::error_code ec;
    auto absolute=std::filesystem::absolute(path,ec).lexically_normal().wstring();
    if(ec) absolute=path.lexically_normal().wstring();
    std::uint64_t hash=14695981039346656037ull;
    for(wchar_t c:absolute){hash^=static_cast<unsigned>(std::towlower(c==L'/'?L'\\':c));hash*=1099511628211ull;}
    return L"Local\\AlkitabKlasikVerseLists-"+std::to_wstring(hash);
}
struct Lock {
    Handle h;
    bool held=false;
    explicit Lock(const std::filesystem::path& path):h(CreateMutexW(nullptr,FALSE,mutex_name(path).c_str())) {
        if(h.valid()){const auto result=WaitForSingleObject(h.value,400);held=result==WAIT_OBJECT_0||result==WAIT_ABANDONED;}
    }
    ~Lock(){if(held) ReleaseMutex(h.value);}
};
inline bool replace_bytes(const std::filesystem::path& path,const std::string& bytes) {
    static std::atomic_uint sequence{0};
    std::filesystem::path tmp=path;
    tmp+=L".tmp-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L"-"+std::to_wstring(sequence.fetch_add(1));
    Handle f(CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
    if(!f.valid()) return false;
    DWORD count=0;
    const bool write=WriteFile(f.value,bytes.data(),static_cast<DWORD>(bytes.size()),&count,nullptr)
        &&count==static_cast<DWORD>(bytes.size())&&FlushFileBuffers(f.value);
    const bool closed=f.close();
    const bool success=write&&closed&&MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    if(!success) DeleteFileW(tmp.c_str());
    return success;
}
inline int number(std::wstring_view s) {
    if(s.empty()||s.size()>3) return 0;
    int n=0;
    for(wchar_t c:s){if(c<L'0'||c>L'9') return 0;n=10*n+static_cast<int>(c-L'0');}
    return n;
}
inline std::vector<std::wstring_view> fields(std::wstring_view s) {
    std::vector<std::wstring_view> out;
    for(;;) {
        const auto cut=s.find(L'\t');
        out.push_back(s.substr(0,cut));
        if(cut==s.npos||out.size()>5) return out;
        s.remove_prefix(cut+1);
    }
}
} // namespace detail

struct Store {
    std::vector<Collection> collections;

    Collection* find(std::wstring_view name) {
        const auto n=detail::normalize_label(name);
        if(n.empty()) return nullptr;
        auto it=std::find_if(collections.begin(),collections.end(),[&](const Collection& c){return detail::equal_fold(c.name,n);});
        return it==collections.end()?nullptr:&*it;
    }
    const Collection* find(std::wstring_view name) const {
        const auto n=detail::normalize_label(name);
        if(n.empty()) return nullptr;
        auto it=std::find_if(collections.begin(),collections.end(),[&](const Collection& c){return detail::equal_fold(c.name,n);});
        return it==collections.end()?nullptr:&*it;
    }
    bool add_collection(std::wstring_view text) {
        auto name=detail::normalize_label(text);
        if(name.empty()||collections.size()>=max_collections||find(name)) return false;
        collections.push_back(Collection{std::move(name),{}});
        return true;
    }
    bool rename_collection(std::wstring_view old_name,std::wstring_view new_name) {
        auto* original=find(old_name);
        auto target=detail::normalize_label(new_name);
        if(!original||target.empty()) return false;
        const auto* duplicate=find(target);
        if(duplicate&&duplicate!=original) return false;
        original->name=std::move(target);
        return true;
    }
    bool remove_collection(std::wstring_view name) {
        const auto* c=find(name);
        if(!c) return false;
        collections.erase(collections.begin()+(c-collections.data()));
        return true;
    }
    bool add_entry(std::wstring_view name,Entry item) {
        auto* c=find(name);
        if(!c||c->entries.size()>=max_entries||!detail::valid_entry(item)) return false;
        if(std::any_of(c->entries.begin(),c->entries.end(),[&](const Entry& old){return detail::same_entry(item,old);})) return false;
        c->entries.push_back(std::move(item));
        return true;
    }
    bool remove_entry(std::wstring_view name,size_t position) {
        auto* c=find(name);
        if(!c||position>=c->entries.size()) return false;
        c->entries.erase(c->entries.begin()+static_cast<ptrdiff_t>(position));
        return true;
    }
    bool move_entry(std::wstring_view name,size_t from,size_t to) {
        auto* c=find(name);
        if(!c||from>=c->entries.size()||to>=c->entries.size()) return false;
        if(from<to) std::rotate(c->entries.begin()+from,c->entries.begin()+from+1,c->entries.begin()+to+1);
        if(from>to) std::rotate(c->entries.begin()+to,c->entries.begin()+from,c->entries.begin()+from+1);
        return true;
    }

    // Failed or malformed reads never replace cached data or grant write permission.
    bool load(const std::filesystem::path& path) {
        loaded_=false;
        if(path.empty()) return false;
        std::string bytes;
        bool exists=false;
        if(!detail::read_bytes(path,bytes,exists)) return false;
        Store parsed;
        if(exists){
            std::wstring text;
            if(!detail::decode(bytes,text)) return false;
            const std::wstring_view header=L"ALKITAB-VERSE-LISTS\t1\n";
            if(std::wstring_view(text).substr(0,header.size())!=header) return false;
            std::wstring_view lines=std::wstring_view(text).substr(header.size());
            std::wstring current;
            while(!lines.empty()){
                const auto end=lines.find(L'\n');
                if(end==lines.npos) return false;
                const auto f=detail::fields(lines.substr(0,end));
                if(f.size()==2&&f[0]==L"C"){
                    if(detail::normalize_label(f[1])!=f[1]||!parsed.add_collection(f[1])) return false;
                    current=f[1];
                } else if(f.size()==5&&f[0]==L"V"&&!current.empty()){
                    if(!parsed.add_entry(current,Entry{std::wstring(f[1]),std::wstring(f[2]),detail::number(f[3]),detail::number(f[4])})) return false;
                } else return false;
                lines.remove_prefix(end+1);
            }
        }
        collections=std::move(parsed.collections);
        expected_=std::move(bytes); existed_=exists; loaded_=true; path_=path.lexically_normal();
        return true;
    }
    // Saves require a good load of the same path; a concurrent change returns false.
    bool save(const std::filesystem::path& path) const {
        if(!loaded_||path.empty()||path.lexically_normal()!=path_||collections.size()>max_collections) return false;
        std::wstring text=L"ALKITAB-VERSE-LISTS\t1\n";
        Store validated;
        for(const auto& c:collections){
            if(detail::normalize_label(c.name)!=c.name||!validated.add_collection(c.name)||c.entries.size()>max_entries) return false;
            text+=L"C\t"+c.name+L"\n";
            for(const auto& e:c.entries){
                if(!validated.add_entry(c.name,e)) return false;
                text+=L"V\t"+e.edition+L"\t"+e.book+L"\t"+std::to_wstring(e.chapter)+L"\t"+std::to_wstring(e.verse)+L"\n";
            }
        }
        std::string bytes;
        if(!detail::encode(text,bytes)) return false;
        detail::Lock lock(path);
        if(!lock.held) return false;
        std::string current;
        bool exists=false;
        if(!detail::read_bytes(path,current,exists)||existed_!=exists||expected_!=current) return false;
        if(exists&&bytes==current) return true;
        if(!detail::replace_bytes(path,bytes)) return false;
        expected_=std::move(bytes); existed_=true;
        return true;
    }
private:
    std::filesystem::path path_;
    bool loaded_=false;
    mutable bool existed_=false;
    mutable std::string expected_;
};
} // namespace bible::verse_lists
