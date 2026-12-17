#pragma once
#include <objidl.h>
#include <gdiplus.h>
#include "atlas_model.hpp"

namespace atlas {
namespace gd=Gdiplus;
struct GraphicsSession {
    ULONG_PTR token=0;
    GraphicsSession() {
        gd::GdiplusStartupInput settings;
        settings.SuppressExternalCodecs=TRUE;
        if(gd::GdiplusStartup(&token,&settings,nullptr)!=gd::Ok) token=0;
    }
    ~GraphicsSession() { if(token) gd::GdiplusShutdown(token); }
    GraphicsSession(const GraphicsSession&)=delete;
    GraphicsSession& operator=(const GraphicsSession&)=delete;
};
struct Hotspot { gd::RectF label; int id; };
class Map {
    using P=gd::PointF;
    using R=gd::RectF;
    using C=gd::Color;
    using Pen=gd::Pen;
    using Brush=gd::SolidBrush;
    using Font=gd::Font;
    std::vector<Hotspot> hits;
    std::vector<R> occupied;
    std::vector<P> anchors;
    float u=1,W=0,H=0;
    const C sea=C(174,211,226),paper=C(248,240,215),ink=C(30,55,72),
        warm=C(163,65,32),blue=C(25,87,121),teal=C(27,110,104);
    P project(double x,double y) const {
        return P(static_cast<float>(camera.x(x)),static_cast<float>(camera.y(y)));
    }
    bool fits(const R& r) const {
        if(r.X<4*u||r.Y<4*u||r.GetRight()>W-4*u||r.GetBottom()>H-4*u) return false;
        for(const auto& z:occupied) if(r.IntersectsWith(z)) return false;
        return true;
    }
    static void centerText(gd::Graphics& g,const wchar_t* str,const Font& font,const Brush& b,R r) {
        gd::StringFormat s;
        s.SetAlignment(gd::StringAlignmentCenter);
        s.SetLineAlignment(gd::StringAlignmentCenter);
        s.SetFormatFlags(gd::StringFormatFlagsNoWrap);
        g.DrawString(str,-1,&font,r,&s,&b);
    }
    void basemap(gd::Graphics& g) {
        g.Clear(sea);
        Brush land(paper),water(sea);
        Pen coast(C(105,152,160),1.1f*u),stream(C(89,157,186),1.45f*u);
        stream.SetLineJoin(gd::LineJoinRound); coast.SetLineJoin(gd::LineJoinRound);
        std::vector<P> poly;
        for(int kind:{0,2,1}) for(const auto& f:shapes) {
            if(f.type!=kind) continue;
            poly.clear();
            float minX=W,minY=H,maxX=0,maxY=0;
            for(int i=0;i<f.count;i++) {
                const auto& q=points[f.start+i];
                auto p=project(q.lon,q.lat);
                minX=std::min(minX,p.X);minY=std::min(minY,p.Y);
                maxX=std::max(maxX,p.X);maxY=std::max(maxY,p.Y);
                poly.push_back(p);
            }
            if(minX>=W||maxX<=0||minY>=H||maxY<=0) continue;
            if(kind==2) g.DrawLines(&stream,poly.data(),f.count);
            else {
                g.FillPolygon(kind?&water:&land,poly.data(),f.count);
                g.DrawPolygon(&coast,poly.data(),f.count);
            }
        }
        const double grid=camera.scale/u>240?.25:camera.scale/u>130?.5:camera.scale/u>65?1:camera.scale/u>28?2:5;
        Pen rule(C(32,80,118,124),u*.75f);
        for(double a=10;a<=60;a+=grid) {
            const float x=project(a,0).X;
            if(x>0&&x<W) g.DrawLine(&rule,x,0.f,x,H);
        }
        for(double a=16;a<=53;a+=grid) {
            const float y=project(0,a).Y;
            if(y>0&&y<H) g.DrawLine(&rule,0.f,y,W,y);
        }
    }
    void furniture(gd::Graphics& g) {
        Brush dark(ink),cream(C(234,255,252,242));
        Pen line(ink,1.5f*u);
        if(W<155*u||H<100*u) return;
        Font tiny(L"Segoe UI",11*u,gd::FontStyleBold,gd::UnitPixel);
        // Keep the era attached to a stand-alone map screenshot too.
        Font head(L"Segoe UI",14*u,gd::FontStyleBold,gd::UnitPixel);
        auto title=numbered(eraIndex,eras[eraIndex].name);
        R measured;g.MeasureString(title.c_str(),-1,&head,P(0,0),&measured);
        R plaque(12*u,12*u,measured.Width+22*u,32*u);
        if(plaque.GetRight()<W-60*u && camera.zoom==1 && H>=250*u) {
            Brush titleInk(C(255,251,234)),accent(C(212,153,78));
            g.FillRectangle(&dark,plaque);g.FillRectangle(&accent,plaque.X,plaque.Y,4*u,plaque.Height);
            centerText(g,title.c_str(),head,titleInk,plaque);
            occupied.push_back(plaque);
        }
        R north(W-46*u,10*u,34*u,55*u);
        occupied.push_back(north);
        g.FillEllipse(&cream,north);
        centerText(g,L"U",tiny,dark,R(north.X,north.Y+2*u,north.Width,17*u));
        const float x=north.X+17*u,y=north.Y+19*u;
        P arrow[]={{x,y},{x-9*u,y+26*u},{x,y+20*u},{x+9*u,y+26*u}};
        g.FillPolygon(&dark,arrow,4);
        P inner[]={{x,y+5*u},{x,y+18*u},{x+6*u,y+22*u}};
        g.FillPolygon(&cream,inner,3);
        double km=1;
        for(int dist:{1,2,5,10,20,25,50,100,200,250,500,1000})
            if(camera.scale*dist/111.2< std::min(W*.3f,102*u)) km=dist;
        const float size=static_cast<float>(camera.scale*km/111.2);
        R scale(12*u,H-45*u,std::max(size+20*u,74*u),33*u);
        occupied.push_back(scale);
        g.FillRectangle(&cream,scale);
        auto text=std::to_wstring(static_cast<int>(km))+L" km";
        centerText(g,text.c_str(),tiny,dark,R(scale.X,scale.Y,scale.Width,20*u));
        const float a=scale.X+(scale.Width-size)/2,b=a+size,yy=scale.Y+25*u;
        g.DrawLine(&line,a,yy,b,yy);g.DrawLine(&line,a,yy-5*u,a,yy);g.DrawLine(&line,b,yy-5*u,b,yy);
    }
    void connectors(gd::Graphics& g,const Era& era) {
        Pen path(C(188,177,71,41),1.8f*u);
        path.SetDashStyle(gd::DashStyleDash);
        Brush tip(warm);
        for(auto [a,b]:era.links) {
            const auto p=anchors[a],q=anchors[b];
            const float dx=q.X-p.X,dy=q.Y-p.Y,len=std::hypot(dx,dy);
            if(len<u) continue;
            g.DrawLine(&path,p,q);
            if(len<34*u) continue;
            const float ox=p.X+dx*.63f,oy=p.Y+dy*.63f,ix=dx*u/len,iy=dy*u/len;
            const P tri[]={{ox+5*ix,oy+5*iy},{ox-5*ix-4*iy,oy-5*iy+4*ix},{ox-5*ix+4*iy,oy-5*iy-4*ix}};
            g.FillPolygon(&tip,tri,3);
        }
    }
    C pinColor(int id) const {
        if(eraIndex==5) return id==2||id==6?C(143,67,45):id==7?C(98,88,126):teal;
        return blue;
    }
    void makeLabel(gd::Graphics& g,int id,const Font& font) {
        auto& place=eras[eraIndex].sites[id];
        P pin=anchors[id];
        if(pin.X<0||pin.X>W||pin.Y<0||pin.Y>H) return;
        const bool chosen=id==selected;
        std::wstring text=place.name;
        if(place.uncertain&&text.find(L"(perkiraan)")==std::wstring::npos) text+=L" ?";
        R size;
        g.MeasureString(text.c_str(),-1,&font,P(0,0),&size);
        const float w=std::ceil(size.Width+5*u),h=std::ceil(size.Height+3*u);
        R r;
        bool found=false;
        const int bias=pin.X>W*.68f?-1:1;
        for(float d:{9.f,21.f,38.f,58.f,82.f,108.f,140.f}) {
            for(auto off:{P(1,0),P(-1,0),P(0,-1),P(0,1),P(1,-1),P(-1,-1),P(1,1),P(-1,1)}) {
                r=R(pin.X+off.X*bias*(w*.5f+d*u)-w*.5f,pin.Y+off.Y*(h*.5f+d*u)-h*.5f,w,h);
                if(fits(r)) {found=true;break;}
            }
            if(found) break;
        }
        if(!found) return; // Zoom or the keyboard list always reaches dense clusters.
        Pen leader(C(153,54,76,84),u);
        float endX=std::clamp(pin.X,r.X,r.GetRight()),endY=std::clamp(pin.Y,r.Y,r.GetBottom());
        g.DrawLine(&leader,pin,P(endX,endY));
        Brush bg(chosen?(eraIndex==5?pinColor(id):ink):C(242,255,253,243)),fg(chosen?C(255,255,255):pinColor(id));
        g.FillRectangle(&bg,r);
        centerText(g,text.c_str(),font,fg,r);
        hits.push_back({r,id});
        r.Inflate(2*u,2*u);occupied.push_back(r);
    }
    void landmarks(gd::Graphics& g) {
        Font water(L"Georgia",14*u,gd::FontStyleItalic,gd::UnitPixel);
        Font region(L"Segoe UI",12*u,gd::FontStyleBold,gd::UnitPixel);
        Brush marine(C(42,97,122)),country(C(148,121,90));
        auto label=[&](double x,double y,const wchar_t* name,bool wet=false) {
            const auto p=project(x,y);
            R size; auto& font=wet?water:region;
            g.MeasureString(name,-1,&font,P(0,0),&size);
            R r(p.X-size.Width/2,p.Y-size.Height/2,size.Width+3*u,size.Height+2*u);
            if(fits(r)) {centerText(g,name,font,wet?marine:country,r);occupied.push_back(r);}
        };
        // Use chapter-specific labels, not zoom to infer the region.
        if(eraIndex==1) {
            label(32.8,32.06,L"Laut Tengah",true);
            label(31.45,29.6,L"M E S I R");
            label(33.6,30.07,L"S I N A I");
            label(35.91,31.28,L"Laut Mati",true);
            label(35.72,28.98,L"Teluk Aqaba",true);
            label(32.5,29,L"Teluk Suez",true);
        } else if(eraIndex==10) {
            label(32.8,36.11,L"Laut Tengah",true);
            label(32.97,35.06,L"S I P R U S");
            label(33.5,37.14,L"A S I A   K E C I L");
        } else if((eraIndex>=2&&eraIndex<=5)||eraIndex==8) {
            label(34.18,32.65,L"Laut Tengah",true);
            label(35.3,32.88,L"G A L I L E A");
            label(35.95,31.66,L"M O A B");
            label(35.84,31.4,L"Laut Mati",true);
            if(eraIndex!=8) label(35.91,32.83,L"Danau Galilea",true);
            label(35.79,32.23,L"Yordan",true);
            if(eraIndex==5) {
                label(35.1,32.05,L"I S R A E L");label(35,31.45,L"Y E H U D A");
            }
        } else {
            if(eraIndex==11) label(29.5,34.9,L"Laut Tengah",true);
            else label(32.2,33.3,L"Laut Tengah",true);
            label(31.4,29.7,L"M E S I R");
            label(32.1,37.68,L"A S I A   K E C I L");
            label(42.8,34.7,L"M E S O P O T A M I A");
            label(43.92,35.8,L"Tigris",true);
            label(40.3,34.5,L"Efrat",true);
            label(33.85,29.85,L"S I N A I");
            label(35,27.35,L"Laut Merah",true);
            label(24.85,39.1,L"Laut Aegea",true);
            label(29.7,42.3,L"Laut Hitam",true);
        }
    }
public:
    Camera camera;
    int eraIndex=0,selected=0;
    int hit(float x,float y) const {
        for(const auto& spot:hits) if(spot.label.Contains(x,y)) return spot.id;
        int result=-1;float best=12*u;
        for(int i=0;i<static_cast<int>(anchors.size());++i) {
            const auto& p=anchors[i];float d=std::hypot(p.X-x,p.Y-y);
            // Bethel has two stories at one geographic anchor. Clicking a
            // selected point must not silently switch to its first story.
            if(d<best||(result>=0&&d==best&&i==selected)) {best=d;result=i;}
        }
        return result;
    }
    void reset(int index) {
        eraIndex=index;selected=0;camera.reset(eras[index]);anchors.clear();hits.clear();
    }
    void draw(HDC dc,int w,int h,UINT dpi) {
        u=dpi/96.f;W=static_cast<float>(w);H=static_cast<float>(h);
        camera.fit(w,h,u);occupied.clear();hits.clear();anchors.clear();
        const auto& era=eras[eraIndex];
        gd::Graphics g(dc);
        g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(gd::TextRenderingHintAntiAliasGridFit);
        basemap(g);
        furniture(g);
        for(auto& p:era.sites) {
            auto a=project(p.lon,p.lat);
            anchors.push_back(a);
            occupied.emplace_back(a.X-7*u,a.Y-7*u,14*u,14*u);
        }
        connectors(g,era);
        Font reg(L"Segoe UI",12.5f*u,gd::FontStyleBold,gd::UnitPixel);
        Font bold(L"Segoe UI",14*u,gd::FontStyleBold,gd::UnitPixel);
        makeLabel(g,selected,bold);
        const int count=static_cast<int>(era.sites.size());
        for(int i=0;i<count;i++) if(i!=selected) makeLabel(g,i,reg);
        landmarks(g);
        for(int i=0;i<=count;i++) {
            if(i==selected) continue;
            const int id=i==count?selected:i;
            const auto p=anchors[id];
            const bool chosen=id==selected;
            const auto color=chosen&&eraIndex!=5?warm:pinColor(id);
            Brush paint(color),white(C(255,255,255));
            if(chosen) {
                Brush halo(C(70,200,80,26));
                g.FillEllipse(&halo,p.X-14*u,p.Y-14*u,28*u,28*u);
            }
            float r=(chosen?6.f:4.6f)*u;
            g.FillEllipse(&white,p.X-r-u,p.Y-r-u,2*(r+u),2*(r+u));
            if(era.sites[id].uncertain) {
                Pen outline(color,2.2f*u);
                g.DrawEllipse(&outline,p.X-r+u,p.Y-r+u,2*(r-u),2*(r-u));
            } else g.FillEllipse(&paint,p.X-r,p.Y-r,2*r,2*r);
        }
    }
};
} // atlas
