#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <utility>

namespace atlas {
struct Place {
    const wchar_t* name;
    double lon, lat;
    const wchar_t *ref, *note;
    bool uncertain;
};
struct Era {
    const wchar_t *name, *summary, *overview;
    std::vector<Place> sites;
    std::vector<std::pair<int,int>> links;
};
inline const Era eras[] = {
#include "atlas_early.inl"
#include "atlas_kingdoms.inl"
#include "atlas_nt.inl"
};
inline constexpr int eraCount=static_cast<int>(sizeof(eras)/sizeof(eras[0]));
static_assert(eraCount==12,"Twelve atlas chapters");
struct GeoPt { double lon,lat; };
struct Feature { int start,count,type; };
#include "atlas_earth.inl"

// Local equirectangular view, scaled at the central parallel. The original
// geographic anchors never move, even when a label needs a leader line.
struct Camera {
    double midX=0,midY=0,cosLat=1,spanX=1,spanY=1,scale=1,zoom=1;
    double panX=0,panY=0;
    int width=0,height=0;
    void reset(const Era& era) {
        double west=180,east=-180,north=-90,south=90;
        for (const auto& p:era.sites) {
            west=std::min(west,p.lon); east=std::max(east,p.lon);
            south=std::min(south,p.lat); north=std::max(north,p.lat);
        }
        midX=(east+west)/2; midY=(north+south)/2;
        cosLat=std::cos(midY*0.017453292519943295);
        spanX=std::max(.75,(east-west)*cosLat); spanY=std::max(.75,north-south);
        panX=panY=0; zoom=1;
    }
    void fit(int w,int h,double unit) {
        width=w;height=h;
        const auto marginX=std::min(80*unit,w*.17),marginY=std::min(65*unit,h*.19);
        scale=std::max(1.,zoom*std::min((w-2*marginX)/spanX,(h-2*marginY)/spanY));
    }
    double x(double lon) const {return width*.5+(lon-midX-panX)*scale*cosLat;}
    double y(double lat) const {return height*.5-(lat-midY-panY)*scale;}
    void center(double lon,double lat) {
        panX=std::clamp(lon-midX,-spanX/cosLat*.65,spanX/cosLat*.65);
        panY=std::clamp(lat-midY,-spanY*.65,spanY*.65);
    }
    void zoomOn(double factor,double lon,double lat) {
        zoom=std::clamp(zoom*factor,1.,16.);
        if (zoom<=1) {panX=0;panY=0;}
        else center(lon,lat);
    }
};
inline std::wstring numbered(int i,const wchar_t* text) {
    return (i<9?L"0":L"")+std::to_wstring(i+1)+L"  \u00b7  "+text;
}
} // atlas
