#pragma once
#include "reader.hpp"
#include <array>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <utility>
#include <vector>

namespace bible::cross_refs {
enum class LoadState { NotLoaded, Missing, Invalid, Ready };

struct Target {
    std::wstring book; // exact stable OSIS ID
    int chapter=0,verse=0;
    int end_chapter=0,end_verse=0; // both zero for a singleton
    std::wstring end_book; // empty for singleton; exact OSIS ID for ranges
    int weight=0;
    bool is_range() const noexcept { return end_chapter>0; }
};

namespace impl {
struct Book { std::string_view osis; std::wstring_view key; };
inline constexpr std::array<Book,66> books{{
    {"Gen",L"kejadian"},{"Exod",L"keluaran"},{"Lev",L"imamat"},{"Num",L"bilangan"},{"Deut",L"ulangan"},
    {"Josh",L"yosua"},{"Judg",L"hakimhakim"},{"Ruth",L"rut"},{"1Sam",L"1samuel"},{"2Sam",L"2samuel"},
    {"1Kgs",L"1rajaraja"},{"2Kgs",L"2rajaraja"},{"1Chr",L"1tawarikh"},{"2Chr",L"2tawarikh"},
    {"Ezra",L"ezra"},{"Neh",L"nehemia"},{"Esth",L"ester"},{"Job",L"ayub"},{"Ps",L"mazmur"},
    {"Prov",L"amsal"},{"Eccl",L"pengkhotbah"},{"Song",L"kidungagung"},{"Isa",L"yesaya"},{"Jer",L"yeremia"},
    {"Lam",L"ratapan"},{"Ezek",L"yehezkiel"},{"Dan",L"daniel"},{"Hos",L"hosea"},{"Joel",L"yoel"},
    {"Amos",L"amos"},{"Obad",L"obaja"},{"Jonah",L"yunus"},{"Mic",L"mikha"},{"Nah",L"nahum"},
    {"Hab",L"habakuk"},{"Zeph",L"zefanya"},{"Hag",L"hagai"},{"Zech",L"zakharia"},{"Mal",L"maleakhi"},
    {"Matt",L"matius"},{"Mark",L"markus"},{"Luke",L"lukas"},{"John",L"yohanes"},{"Acts",L"kisahpararasul"},
    {"Rom",L"roma"},{"1Cor",L"1korintus"},{"2Cor",L"2korintus"},{"Gal",L"galatia"},{"Eph",L"efesus"},
    {"Phil",L"filipi"},{"Col",L"kolose"},{"1Thess",L"1tesalonika"},{"2Thess",L"2tesalonika"},
    {"1Tim",L"1timotius"},{"2Tim",L"2timotius"},{"Titus",L"titus"},{"Phlm",L"filemon"},
    {"Heb",L"ibrani"},{"Jas",L"yakobus"},{"1Pet",L"1petrus"},{"2Pet",L"2petrus"},
    {"1John",L"1yohanes"},{"2John",L"2yohanes"},{"3John",L"3yohanes"},{"Jude",L"yudas"},{"Rev",L"wahyu"}
}};
inline constexpr size_t max_rows=700000,max_per_source=4096,max_line=159;
inline constexpr std::uintmax_t max_file=64*1024*1024;

inline int osis_id(std::string_view key) {
    static const auto index=[]{
        std::unordered_map<std::string_view,int> out;
        out.reserve(books.size());
        for(size_t i=0;i<books.size();++i) out.emplace(books[i].osis,static_cast<int>(i));
        return out;
    }();
    const auto it=index.find(key);
    return it==index.end()?-1:it->second;
}
inline wchar_t ascii_lower(wchar_t ch) {
    return (ch>=L'A'&&ch<=L'Z')?static_cast<wchar_t>(ch+(L'a'-L'A')):ch;
}
inline int lookup_id(std::wstring_view book) {
    if(book.empty()||book.size()>128) return -1;
    const auto normalized=bible::detail::book_key(book);
    for(size_t i=0;i<books.size();++i) {
        if(normalized==books[i].key) return static_cast<int>(i);
        const auto osis=books[i].osis;
        if(normalized.size()!=osis.size()) continue;
        bool equal=true;
        for(size_t j=0;j<osis.size();++j) {
            if(normalized[j]!=ascii_lower(static_cast<wchar_t>(osis[j]))) {equal=false;break;}
        }
        if(equal) return static_cast<int>(i);
    }
    return -1;
}
inline std::wstring osis_name(int id) {
    const auto s=books[static_cast<size_t>(id)].osis;
    return std::wstring(s.begin(),s.end());
}
struct Endpoint { int book=-1,chapter=0,verse=0; };
inline std::uint32_t key(Endpoint e) {
    return (static_cast<std::uint32_t>(e.book)<<20)|(static_cast<std::uint32_t>(e.chapter)<<10)
        |static_cast<std::uint32_t>(e.verse);
}
inline bool number(std::string_view text,int& value) {
    if(text.empty()) return false;
    const auto result=std::from_chars(text.data(),text.data()+text.size(),value);
    return result.ec==std::errc{}&&result.ptr==text.data()+text.size();
}
inline bool endpoint(std::string_view text,Endpoint& out) {
    const auto fst=text.find('.');
    if(fst==std::string_view::npos||fst==0) return false;
    const auto snd=text.find('.',fst+1);
    if(snd==std::string_view::npos) return false;
    const int id=osis_id(text.substr(0,fst));int chapter=0,verse=0;
    if(id<0||!number(text.substr(fst+1,snd-fst-1),chapter)||!number(text.substr(snd+1),verse)||
       chapter<1||chapter>999||verse<1||verse>999) return false;
    out={id,chapter,verse};
    return true;
}
inline bool row(std::string_view line,Endpoint& source,Endpoint& first,Endpoint& last,int& weight) {
    const auto a=line.find('\t');
    if(a==std::string_view::npos) return false;
    const auto b=line.find('\t',a+1);
    if(b==std::string_view::npos||!endpoint(line.substr(0,a),source)||!number(line.substr(b+1),weight)) return false;
    const auto target=line.substr(a+1,b-a-1);
    const auto dash=target.find('-');
    if(!endpoint(target.substr(0,dash),first)) return false;
    if(dash!=std::string_view::npos){
        if(!endpoint(target.substr(dash+1),last)||key(last)<key(first)) return false;
    }
    return true;
}
} // namespace impl

// The same canonical key returned by reader.hpp for installed localized book names.
inline std::wstring canonical_book(std::wstring_view book) {
    const int id=impl::lookup_id(book);
    return id<0?std::wstring{}:std::wstring(impl::books[static_cast<size_t>(id)].key);
}

class Index {
public:
    LoadState state() const noexcept { return state_; }
    size_t row_count() const noexcept { return row_count_; }
    // Load explicitly on first feature use, not at app startup.
    LoadState load(const std::filesystem::path& path) {
        rows_.clear();row_count_=0;state_=LoadState::Invalid;
        if(path.empty()) return state_;
        std::error_code ec;
        const auto status=std::filesystem::status(path,ec);
        if(status.type()==std::filesystem::file_type::not_found&&
            (!ec||ec==std::errc::no_such_file_or_directory)) return state_=LoadState::Missing;
        if(ec||!std::filesystem::is_regular_file(status)) return state_;
        const auto bytes=std::filesystem::file_size(path,ec);
        if(ec||bytes>impl::max_file) return state_;
        try {
            std::ifstream in(path,std::ios::binary);
            if(!in) return state_;
            Rows parsed;parsed.reserve(32000);
            size_t count=0;
            std::array<char,impl::max_line+2> buffer{};
            bool first_line=true;
            std::uintmax_t consumed=0;
            while(in.getline(buffer.data(),static_cast<std::streamsize>(buffer.size()))) {
                const auto fetched=static_cast<size_t>(in.gcount());
                consumed+=fetched;
                if(consumed>impl::max_file||fetched==0) return state_;
                // gcount includes the consumed newline except when EOF ends the final line.
                std::string_view line(buffer.data(),fetched-(in.eof()?0:1));
                if(line.size()>impl::max_line) return state_;
                if(first_line&&line.substr(0,3)=="\xEF\xBB\xBF") line.remove_prefix(3);
                first_line=false;
                if(!line.empty()&&line.back()=='\r') line.remove_suffix(1);
                if(line.empty()) continue;
                impl::Endpoint source,first,last; int weight=0;
                if(count>=impl::max_rows||!impl::row(line,source,first,last,weight)) return state_;
                auto& list=parsed[impl::key(source)];
                if(list.size()>=impl::max_per_source) return state_;
                Target item{impl::osis_name(first.book),first.chapter,first.verse,last.chapter,last.verse,{},weight};
                if(last.book>=0) item.end_book=impl::osis_name(last.book);
                list.push_back(std::move(item));
                ++count;
            }
            if(!in.eof()||in.bad()) return state_;
            rows_=std::move(parsed);row_count_=count;
            return state_=LoadState::Ready;
        } catch(...) {
            return state_; // allocation/I/O failure cannot expose a partial index
        }
    }

    const std::vector<Target>& rows_for(std::wstring_view source_book,int chapter,int verse) const {
        static const std::vector<Target> empty;
        if(state_!=LoadState::Ready||chapter<1||chapter>999||verse<1||verse>999) return empty;
        const int id=impl::lookup_id(source_book);
        if(id<0) return empty;
        const auto it=rows_.find(impl::key({id,chapter,verse}));
        return it==rows_.end()?empty:it->second;
    }
private:
    using Rows=std::unordered_map<std::uint32_t,std::vector<Target>>;
    LoadState state_=LoadState::NotLoaded;
    size_t row_count_=0;
    Rows rows_;
};
} // namespace bible::cross_refs
