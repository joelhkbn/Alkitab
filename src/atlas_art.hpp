#pragma once
#include <objidl.h>
#include <gdiplus.h>
#include <initializer_list>
#include "atlas_model.hpp"

// Original vector artwork. Coordinates are local to a 600 x 300 illustration,
// never geographic coordinates. Rendering is offline and independent of zoom.
namespace atlasart {
namespace gd=Gdiplus;
struct Art {
    gd::Graphics& g;
    static gd::Color rgb(unsigned c) {return gd::Color(0xFF000000u|c);}
    struct XY {
        float x,y;
        XY(double x0,double y0):x(static_cast<float>(x0)),y(static_cast<float>(y0)) {}
    };
    void sky(unsigned top,unsigned bottom) {
        gd::LinearGradientBrush b(gd::PointF(0,0),gd::PointF(0,300),rgb(top),rgb(bottom));
        g.FillRectangle(&b,-1,-1,602,302);
    }
    void rect(float x,float y,float w,float h,unsigned c) {
        gd::SolidBrush b(rgb(c));
        g.FillRectangle(&b,x,y,w,h);
    }
    void oval(float cx,float cy,float rx,float ry,unsigned c) {
        gd::SolidBrush b(rgb(c));
        g.FillEllipse(&b,cx-rx,cy-ry,rx*2,ry*2);
    }
    void poly(std::initializer_list<XY> points,unsigned c) {
        gd::SolidBrush b(rgb(c));
        std::vector<gd::PointF> path;
        path.reserve(points.size());
        for(const auto& v:points) path.emplace_back(v.x,v.y);
        if(path.size()>=3) g.FillPolygon(&b,path.data(),static_cast<int>(path.size()));
    }
    void line(float x0,float y0,float x1,float y1,float w,unsigned c) {
        gd::Pen pen(rgb(c),w);
        pen.SetLineCap(gd::LineCapRound,gd::LineCapRound,gd::DashCapRound);
        g.DrawLine(&pen,x0,y0,x1,y1);
    }
    void arc(float x,float y,float w,float h,float start,float sweep,float weight,unsigned c) {
        gd::Pen pen(rgb(c),weight);
        g.DrawArc(&pen,x,y,w,h,start,sweep);
    }
    void person(float x,float y,float h,unsigned robe,unsigned shawl) {
        const auto state=g.Save();
        g.TranslateTransform(x,y);
        g.ScaleTransform(h/100,h/100);
        gd::SolidBrush shadow(gd::Color(45,33,30,46));
        g.FillEllipse(&shadow,-19.f,-3.8f,47.f,7.5f);
        oval(-6,-3,6,3,0x362E33);oval(8,-3,6,3,0x362E33);
        poly({{-6,-78},{6,-78},{13,-70},{12,-45},{17,-7},{5,-4},{-16,-6},{-10,-47},{-14,-67}},robe);
        poly({{-6,-78},{6,-79},{12,-71},{7,-50},{13,-24},{8,-26},{-2,-60},{-10,-67}},shawl);
        oval(1,-87,9,11,0xAE6D46);
        poly({{-9,-85},{-8,-95},{-2,-100},{5,-99},{10,-94},{11,-91},{3,-92},{-2,-85},{-1,-76},{-12,-67}},shawl);
        poly({{-9,-91},{-8,-94},{4,-96},{10,-94},{11,-92},{3,-93}},robe);
        poly({{3,-79},{7,-82},{10,-83},{9,-77},{6,-75}},0x5C4040);
        line(10,-68,13,-51,6,robe);
        line(13,-51,18,-47,4,0xAB704D);
        g.Restore(state);
    }
};
#include "atlas_art_early.inl"
#include "atlas_art_kingdoms.inl"
#include "atlas_art_nt.inl"

inline void draw(HDC dc,int width,int height,int era,int place) {
    if(!dc||width<=0||height<=0||era<0||era>=atlas::eraCount||place<0||
       place>=static_cast<int>(atlas::eras[era].sites.size())) return;
    gd::Graphics g(dc);
    g.SetPageUnit(gd::UnitPixel);
    g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(gd::PixelOffsetModeHalf);
    g.ScaleTransform(width/600.f,height/300.f);
    Art art{g};
    if(era<4) drawEarlyPlace(art,era,place);
    else if(era<8) drawKingdomsPlace(art,era,place);
    else drawNTPlace(art,era,place);
}
} // namespace atlasart
