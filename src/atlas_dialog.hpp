#pragma once
// Included immediately after ReadingDialog; atlas_map.hpp is global.
class AtlasDialog final : public ReadingDialog {
    enum : UINT { ERA=2310,SITE,DETAIL,OPEN,MAP,PREV,NEXT,FIT,PLUS,MINUS };
    const bible::Data& data;
    std::wstring edition;
    atlas::GraphicsSession engine;
    atlas::Map drawing;
    HWND eras=nullptr,sites=nullptr,detail=nullptr,open=nullptr,map=nullptr,
        previous=nullptr,next=nullptr,fit=nullptr,plus=nullptr,minus=nullptr,
        closeBtn=nullptr,description=nullptr,title=nullptr,hint=nullptr,credit=nullptr;
    POINT drag{};
    bool moving=false;
    const atlas::Era& current() const {return atlas::eras[drawing.eraIndex];}
    const atlas::Place& pin() const {return current().sites[drawing.selected];}
    int minimumWidth() const override {return 695;}
    int minimumHeight() const override {return 476;}
    void select(int n,bool follow=true) {
        if(n<0||n>=static_cast<int>(current().sites.size())) return;
        drawing.selected=n;
        SendMessageW(sites,LB_SETCURSEL,n,0);
        const auto& p=pin();
        if(follow&&drawing.camera.zoom>1) drawing.camera.center(p.lon,p.lat);
        std::wstring text=std::wstring(p.name)+L"   \u00b7   "+p.ref+L"\n";
        if(p.uncertain) text+=L"Lokasi perkiraan atau wilayah umum.\n";
        text+=p.note;
        bible::detail::Ref target;
        const bible::Verse* v=nullptr;
        if(!data.sample&&bible::detail::parse_ref(p.ref,target))
            v=bible::compare_verse(data,target.book,target.chapter,target.first);
        opening=v?static_cast<size_t>(v-data.verses.data()):data.verses.size();
        if(v) text+=L"\n\n"+edition+L"   /   "+bible::reference(*v)+L"\n"+v->text;
        else text+=L"\n\nAyat ini tidak tersedia di edisi aktif. Pilih edisi lengkap untuk membacanya.";
        SetWindowTextW(detail,windowsLines(text).c_str());
        SendMessageW(detail,EM_SETSEL,0,0);SendMessageW(detail,EM_SCROLLCARET,0,0);
        EnableWindow(open,v!=nullptr);InvalidateRect(map,nullptr,FALSE);
    }
    void chapter(int index,int choice=0) {
        if(index<0||index>=atlas::eraCount) return;
        drawing.reset(index);SendMessageW(eras,CB_SETCURSEL,index,0);
        const auto& e=current();
        SendMessageW(sites,LB_RESETCONTENT,0,0);
        for(int i=0;i<static_cast<int>(e.sites.size());++i) {
            auto name=atlas::numbered(i,e.sites[i].name);
            if(e.sites[i].uncertain) name+=L"  ?";
            SendMessageW(sites,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(name.c_str()));
        }
        SetWindowTextW(description,windowsLines(std::wstring(e.summary)+L"\n\nBacaan: "+e.overview).c_str());
        SendMessageW(description,EM_SETSEL,0,0);
        auto count=L"&Tempat  ("+std::to_wstring(e.sites.size())+L")    \u00b7    Klik dua kali untuk baca";
        SetWindowTextW(title,count.c_str());
        SetWindowTextW(hint,!e.links.empty()?L"?  Lokasi perkiraan     \u00b7     Garis putus-putus: hubungan antartempat, bukan jalur pasti."
            :index==5?L"?  Perkiraan     \u00b7     Hijau: Israel     \u00b7     Cokelat: Yehuda     \u00b7     Ungu: Aram"
            :L"?  Lokasi perkiraan atau wilayah umum     \u00b7     Titik menunjukkan tempat, bukan batas wilayah.");
        EnableWindow(previous,index>0);EnableWindow(next,index+1<atlas::eraCount);
        updateZoom();select(std::clamp(choice,0,static_cast<int>(e.sites.size())-1));
    }
    void updateZoom() {
        EnableWindow(plus,drawing.camera.zoom<16);
        EnableWindow(minus,drawing.camera.zoom>1);
    }
    void zoom(double factor) {
        auto& cam=drawing.camera;
        cam.zoomOn(factor,pin().lon,pin().lat);
        updateZoom();InvalidateRect(map,nullptr,FALSE);
    }
    void paint(HDC dc) {
        RECT rc{};GetClientRect(map,&rc);
        if(!dc||rc.right<=0||rc.bottom<=0) return;
        if(!engine.token) {
            FillRect(dc,&rc,GetSysColorBrush(COLOR_WINDOW));
            DrawTextW(dc,L"Peta tidak bisa digambar. Daftar tempat dan ayat tetap tersedia.",-1,&rc,DT_WORDBREAK);
            return;
        }
        HDC buffer=CreateCompatibleDC(dc);
        HBITMAP pixels=buffer?CreateCompatibleBitmap(dc,rc.right,rc.bottom):nullptr;
        const auto old=pixels?SelectObject(buffer,pixels):nullptr;
        drawing.draw(pixels?buffer:dc,rc.right,rc.bottom,dpi);
        if(pixels) { BitBlt(dc,0,0,rc.right,rc.bottom,buffer,0,0,SRCCOPY);SelectObject(buffer,old);DeleteObject(pixels); }
        if(buffer) DeleteDC(buffer);
    }
    static LRESULT CALLBACK mapProc(HWND wnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR ref) {
        auto& self=*reinterpret_cast<AtlasDialog*>(ref);
        auto& cam=self.drawing.camera;
        const int x=static_cast<short>(LOWORD(l)),y=static_cast<short>(HIWORD(l));
        switch(msg) {
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps{};HDC dc=BeginPaint(wnd,&ps);self.paint(dc);EndPaint(wnd,&ps);return 0;
        }
        case WM_PRINT: case WM_PRINTCLIENT: self.paint(reinterpret_cast<HDC>(w));return 0;
        case WM_MOUSEWHEEL:
            if(GET_WHEEL_DELTA_WPARAM(w)) self.zoom(GET_WHEEL_DELTA_WPARAM(w)>0?1.5:1/1.5);
            return 0;
        case WM_LBUTTONDOWN: {
            int which=self.drawing.hit(static_cast<float>(x),static_cast<float>(y));
            if(which>=0) {self.select(which,false);SetFocus(self.sites);}
            else if(cam.zoom>1) {SetCapture(wnd);self.drag={x,y};self.moving=true;}
            return 0;
        }
        case WM_MOUSEMOVE:
            if(self.moving&&GetCapture()==wnd) {
                cam.center(cam.midX+cam.panX-(x-self.drag.x)/(cam.scale*cam.cosLat),
                           cam.midY+cam.panY+(y-self.drag.y)/cam.scale);
                self.drag={x,y};InvalidateRect(wnd,nullptr,FALSE);
            }
            return 0;
        case WM_LBUTTONUP: if(GetCapture()==wnd) ReleaseCapture();self.moving=false;return 0;
        case WM_CAPTURECHANGED: self.moving=false;return 0;
        case WM_SETCURSOR: {
            POINT p{};GetCursorPos(&p);ScreenToClient(wnd,&p);
            const bool hot=self.drawing.hit(static_cast<float>(p.x),static_cast<float>(p.y))>=0;
            SetCursor(LoadCursorW(nullptr,hot?IDC_HAND:cam.zoom>1?IDC_SIZEALL:IDC_ARROW));return TRUE;
        }
        case WM_NCDESTROY: RemoveWindowSubclass(wnd,mapProc,id);break;
        }
        return DefSubclassProc(wnd,msg,w,l);
    }
    HWND controls() override {
        eras=ui(L"COMBOBOX",L"",WS_TABSTOP|WS_VSCROLL|CBS_DROPDOWNLIST|CBS_NOINTEGRALHEIGHT,ERA);
        SendMessageW(eras,CB_SETMINVISIBLE,12,0);
        for(int i=0;i<atlas::eraCount;i++) {
            auto name=atlas::numbered(i,atlas::eras[i].name);
            SendMessageW(eras,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name.c_str()));
        }
        previous=button(L"\u2039  &Sebelumnya",PREV);next=button(L"&Berikutnya  \u203a",NEXT);
        minus=button(L"\u2212",MINUS);plus=button(L"+",PLUS);fit=button(L"&Peta penuh",FIT);
        map=ui(L"STATIC",L"Peta interaktif",SS_NOTIFY,MAP,WS_EX_CLIENTEDGE);
        SetWindowSubclass(map,mapProc,MAP,reinterpret_cast<DWORD_PTR>(this));
        hint=ui(L"STATIC",L"",SS_NOPREFIX);credit=ui(L"STATIC",
            L"Made with Natural Earth  \u00b7  Pesisir modern sebagai acuan. Skala perkiraan.  \u00b7  Klik titik atau nama tempat.",SS_NOPREFIX);
        description=ui(L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,2320,WS_EX_CLIENTEDGE);
        title=ui(L"STATIC",L"",SS_LEFT);
        sites=ui(L"LISTBOX",L"",WS_TABSTOP|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL, SITE,WS_EX_CLIENTEDGE);
        detail=ui(L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,DETAIL,WS_EX_CLIENTEDGE);
        open=button(L"Buka &ayat",OPEN,true);
        closeBtn=button(L"&Tutup",IDCANCEL);
        chapter(startEra,startSite);
        return eras;
    }
    void arrange(int width,int height) override {
        int m=px(12),gap=px(8),bar=px(29),y=m+bar+gap;
        int side=std::clamp(width/3,px(260),px(380)),sx=width-m-side;
        int mw=sx-m-gap,body=height-m-y,legend=width<px(910)?px(86):px(62);
        int left=m; const int extra=px(2*105+2*38+106)+5*gap;
        auto top=[&](HWND h,int w,int ht){place(h,left,m,w,ht);left+=w+gap;};
        top(eras,width-2*m-extra,px(329));top(previous,px(105),bar);top(next,px(105),bar);
        top(minus,px(38),bar);top(plus,px(38),bar);top(fit,px(106),bar);
        int mh=body-legend;
        place(map,m,y,mw,mh);
        place(hint,m,y+mh+px(6),mw,legend/2-px(3));
        place(credit,m,y+mh+legend/2+px(4),mw,legend/2-px(3));
        int descH=std::min(px(126),body/4),titleH=px(20);
        int listH=std::min(px(246),(body-descH-titleH-bar-4*gap)*52/100);
        place(description,sx,y,side,descH);y+=descH+gap;
        place(title,sx,y,side,titleH);y+=titleH;
        place(sites,sx,y,side,listH);y+=listH+gap;
        place(detail,sx,y,side,height-m-bar-gap-y);
        place(open,sx,height-m-bar,side-gap-px(90),bar);place(closeBtn,width-m-px(90),height-m-bar,px(90),bar);
    }
    bool action(UINT id,UINT note) override {
        if(id==ERA&&note==CBN_SELCHANGE) chapter(static_cast<int>(SendMessageW(eras,CB_GETCURSEL,0,0)));
        else if(id==SITE&&(note==LBN_SELCHANGE||note==LBN_DBLCLK)) {
            select(static_cast<int>(SendMessageW(sites,LB_GETCURSEL,0,0)));
            if(note==LBN_DBLCLK&&opening<data.verses.size()) finish(IDOK);
        } else if(note==BN_CLICKED) {
            if(id==OPEN||id==IDOK) {if(opening<data.verses.size()) finish(IDOK);}
            else if(id==PREV||id==NEXT) chapter(drawing.eraIndex+(id==PREV?-1:1));
            else if(id==FIT||id==PLUS||id==MINUS) zoom(id==FIT?0:id==PLUS?1.6:1/1.6);
            else return false;
        } else return false;
        return true;
    }
    int startEra,startSite;
public:
    size_t opening=0;
    AtlasDialog(HINSTANCE app,HWND parent,const bible::Data& source,std::wstring label,int lastEra,int lastSite)
        :ReadingDialog(app,parent,L"Peta Alkitab",1080,704),data(source),edition(std::move(label)),
         startEra(lastEra),startSite(lastSite) {}
    int eraIndex() const {return drawing.eraIndex;}
    int siteIndex() const {return drawing.selected;}
};
