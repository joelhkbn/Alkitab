#include "reader.hpp"
#include <filesystem>
#include <iostream>
#include <set>
#include <string>
int main(){
 struct Edition { const wchar_t* name; size_t books; size_t floor; const wchar_t* ref; };
 const Edition editions[]={{L"ayt.tsv",66,30000,L"Yoh 3:16"},{L"ags.tsv",27,7900,L"Yoh 3:16"},{L"web.tsv",66,30000,L"John 3:16"}};
 bool all=true;
 for(const auto& e:editions){
  auto data=bible::load(std::filesystem::path(L"data") / e.name);
  std::set<std::wstring> books; for(auto& v:data.verses){books.insert(v.book);}
  const auto hits=bible::search(data,e.ref);
  bool ok=!data.sample && data.verses.size()>=e.floor && books.size()==e.books && hits.size()==1;
  if(ok){const auto& v=data.verses[hits.front()];ok=v.chapter==3 && v.number==16;}
  std::wcout<<e.name<<L": "<<books.size()<<L" books, "<<data.verses.size()<<L" rows, "<<hits.size()<<L" reference matches "<<(ok?L"PASS":L"FAIL")<<L'\n';
  all=all&&ok;
 }
 auto ayt=bible::load(std::filesystem::path(L"data") / L"ayt.tsv"); if(bible::search(ayt,L"Zak 1:1").size()!=1 || bible::search(ayt,L"Zakaria 1:1").size()!=1){std::cout<<"Zakharia aliases FAIL\n"; all=false;} else std::cout<<"Zakharia aliases PASS\n"; return all?0:1;
}
