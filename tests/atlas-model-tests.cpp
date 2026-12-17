#include "atlas_model.hpp"
#include "reader.hpp"
#include <cassert>
#include <iostream>
#include <set>

int main() {
    using namespace atlas;
    std::set<std::wstring> names;
    int places=0,links=0;
    for(auto& e:eras) {
        assert(e.name[0] && names.insert(e.name).second && e.summary[0] && e.overview[0]);
        assert(!e.sites.empty());
        Camera c;
        c.reset(e);
        for(const auto& p:e.sites) {
            assert(p.lon>=10 && p.lon<=60 && p.lat>=16 && p.lat<=53);
            assert(p.name[0] && p.note[0]);
            bible::detail::Ref ref;
            assert(bible::detail::parse_ref(p.ref,ref));
            assert(ref.first>0 && ref.chapter>0 && !ref.book.empty());
            ++places;
        }
        for(auto [from,to]:e.links) {
            assert(from!=to && from>=0 && to>=0);
            assert(static_cast<size_t>(from)<e.sites.size() && static_cast<size_t>(to)<e.sites.size());
            ++links;
        }
        for(auto [w,h]:{std::pair<int,int>{368,267},{708,528},{1392,810}}) {
            c.fit(w,h,1);
            for(const auto& p:e.sites) {
                assert(c.x(p.lon)>0 && c.x(p.lon)<w && c.y(p.lat)>0 && c.y(p.lat)<h);
                c.zoomOn(20,p.lon,p.lat);
                c.fit(w,h,1);
                assert(c.zoom==16 && std::abs(c.x(p.lon)-w*.5)<.01 && std::abs(c.y(p.lat)-h*.5)<.01);
                c.zoomOn(0,p.lon,p.lat);
                c.fit(w,h,1);
                assert(c.zoom==1 && c.panX==0 && c.panY==0);
            }
        }
    }
    for(const auto& s:shapes) {
        assert(s.type>=0 && s.type<=2 && s.start>=0 && s.count>=(s.type==2?2:3));
        assert(static_cast<size_t>(s.start+s.count)<=sizeof(points)/sizeof(points[0]));
    }
    assert(places==103 && links==40);
    // The two stories at Bethel share a location, not an invented second city.
    assert(eras[0].sites[3].lon==eras[0].sites[7].lon && eras[0].sites[3].lat==eras[0].sites[7].lat);
    assert(std::wstring(eras[0].sites[3].ref)==L"Kejadian 12:8");
    assert(std::wstring(eras[0].sites[7].ref)==L"Kejadian 28:12");
    assert(eras[1].sites[7].uncertain && std::wstring(eras[1].sites[7].ref)==L"Keluaran 15:23");
    assert(eras[1].sites[8].uncertain && std::wstring(eras[1].sites[8].ref)==L"Kejadian 47:27");
    assert(std::wstring(eras[6].sites[1].ref)==L"2 Raja-raja 24:15");
    std::cout<<names.size()<<" eras, "<<places<<" places and "<<links<<" links: atlas model OK\n";
}
