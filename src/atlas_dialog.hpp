#pragma once
// Included immediately after ReadingDialog; atlas_map.hpp is global.
class AtlasDialog final : public ReadingDialog {
    enum : UINT { ERA=2310,SITE,DETAIL,OPEN,MAP,PREV,NEXT,FIT,PLUS,MINUS,CONTEXT=2321 };
    const bible::Data& data;
    std::wstring edition;
    atlas::GraphicsSession engine;
    atlasart::RasterStore raster;
    atlas::Map drawing;
    HWND eras=nullptr,sites=nullptr,detail=nullptr,open=nullptr,map=nullptr,
        previous=nullptr,next=nullptr,fit=nullptr,plus=nullptr,minus=nullptr,
        closeBtn=nullptr,description=nullptr,title=nullptr,hint=nullptr,credit=nullptr,context=nullptr;
    int pressedPin=-1;
    POINT drag{};
    bool moving=false;
    const atlas::Era& current() const {return atlas::eras[drawing.eraIndex];}
    const atlas::Place& pin() const {return current().sites[drawing.selected];}
    int minimumWidth() const override {return 695;}
    int minimumHeight() const override {return 476;}
    const bible::Verse* findVerse(const wchar_t* ref) const {
        bible::detail::Ref target;
        if(data.sample||!bible::detail::parse_ref(ref,target)) return nullptr;
        return bible::compare_verse(data,target.book,target.chapter,target.first);
    }
    bool hasGallery() const {
        for(auto i:atlasart::galleryOrder(drawing.eraIndex,drawing.selected))
            if(i>=0&&raster.hasGallery(atlasart::galleryScenes[i])) return true;
        return false;
    }
    void select(int n,bool follow=true) {
        if(n<0||n>=static_cast<int>(current().sites.size())) return;
        drawing.selected=n;
        SendMessageW(sites,LB_SETCURSEL,n,0);
        const auto& p=pin();
        if(follow&&drawing.camera.zoom>1) drawing.camera.center(p.lon,p.lat);
        std::wstring text=std::wstring(p.name)+L"   \u00b7   "+p.ref+L"\n";
        if(p.uncertain) text+=L"Lokasi perkiraan atau wilayah umum.\n";
        text+=p.note;
        const auto* v=findVerse(p.ref);
        opening=v?static_cast<size_t>(v-data.verses.data()):data.verses.size();
        if(v) text+=L"\n\n"+edition+L"   /   "+bible::reference(*v)+L"\n"+v->text;
        else text+=L"\n\nAyat ini tidak tersedia di edisi aktif. Pilih edisi lengkap untuk membacanya.";
        SetWindowTextW(detail,windowsLines(text).c_str());
        SendMessageW(detail,EM_SETSEL,0,0);SendMessageW(detail,EM_SCROLLCARET,0,0);
        EnableWindow(open,v!=nullptr);InvalidateRect(map,nullptr,FALSE);
    }
    // An owned popup keeps every location on the map and the list fully usable.
    // Image navigation changes the story card, not the selected map marker.
    class SceneDialog final : public ReadingDialog {
        enum : UINT { PICTURE=2322,CAPTION,NOTE,BACK,FORWARD,ARTBACK,ARTNEXT,ARTCOUNT };
        AtlasDialog& host;
        atlasart::RasterScene raster;
        std::vector<const atlasart::GalleryScene*> related;
        int frame=0;
        size_t verseIndex=0;
        bool galleryImage=false;
        std::wstring sceneHeading,sceneReference;
        HWND image=nullptr,caption=nullptr,note=nullptr,back=nullptr,forward=nullptr,
             read=nullptr,closeBtn=nullptr,artBack=nullptr,artNext=nullptr,artCount=nullptr;
        // Prefer the side opposite the selected pin. Keep the popup still when
        // changing stories so keyboard and mouse browsing never chase a button.
        LONG initialLeft(const RECT& anchor,int width) const override {
            const auto& cam=host.drawing.camera;
            const auto& p=host.pin();
            POINT pt{std::lround(cam.x(p.lon)),std::lround(cam.y(p.lat))};
            const LONG first=anchor.left+px(12),last=anchor.right-width-px(12);
            if(last<=first||!ClientToScreen(host.map,&pt))
                return ReadingDialog::initialLeft(anchor,width);
            return pt.x<(anchor.left+anchor.right)/2?last:first;
        }
        int minimumWidth() const override {return 366;}
        int minimumHeight() const override {return 334;}
        void paint(HDC dc) {
            RECT r{};GetClientRect(image,&r);
            if(!dc||r.right<=0||r.bottom<=0) return;
            if(!host.engine.token) {
                FillRect(dc,&r,GetSysColorBrush(COLOR_WINDOW));
                DrawTextW(dc,L"Ilustrasi tidak dapat ditampilkan.",-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
                return;
            }
            HDC buffer=CreateCompatibleDC(dc);
            HBITMAP pixels=buffer?CreateCompatibleBitmap(dc,r.right,r.bottom):nullptr;
            const auto old=pixels?SelectObject(buffer,pixels):nullptr;
            const auto dest=pixels?buffer:dc;
            if(!raster.paint(dest,r.right,r.bottom)) {
                if(galleryImage) {
                    FillRect(dest,&r,GetSysColorBrush(COLOR_WINDOW));
                    SetBkMode(dest,TRANSPARENT);
                    DrawTextW(dest,L"Gambar adegan ini tidak tersedia.",-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
                } else atlasart::draw(dest,r.right,r.bottom,host.drawing.eraIndex,host.drawing.selected);
            }
            if(pixels) {
                BitBlt(dc,0,0,r.right,r.bottom,buffer,0,0,SRCCOPY);
                SelectObject(buffer,old); DeleteObject(pixels);
            }
            if(buffer) DeleteDC(buffer);
        }
        static LRESULT CALLBACK artworkProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR ref) {
            auto& self=*reinterpret_cast<SceneDialog*>(ref);
            switch(msg) {
            case WM_ERASEBKGND: return 1;
            case WM_PAINT: {
                PAINTSTRUCT ps{};auto dc=BeginPaint(h,&ps);self.paint(dc);EndPaint(h,&ps);return 0;
            }
            case WM_PRINT: case WM_PRINTCLIENT: self.paint(reinterpret_cast<HDC>(w));return 0;
            case WM_NCDESTROY: RemoveWindowSubclass(h,artworkProc,id);break;
            }
            return DefSubclassProc(h,msg,w,l);
        }
        void paintCaption(HDC dc) {
            if(!dc) return;
            RECT area{};GetClientRect(caption,&area);
            FillRect(dc,&area,GetSysColorBrush(COLOR_3DFACE));
            const auto raw=reinterpret_cast<HFONT>(SendMessageW(caption,WM_GETFONT,0,0));
            const auto captionFont=raw?raw:reinterpret_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
            const auto old=SelectObject(dc,captionFont);
            SetBkMode(dc,TRANSPARENT);
            LOGFONTW info{};
            HFONT titleFont=nullptr;
            if(GetObjectW(captionFont,sizeof info,&info)) {
                info.lfHeight=-px(16);info.lfWeight=FW_SEMIBOLD;
                titleFont=CreateFontIndirectW(&info);
                if(titleFont) SelectObject(dc,titleFont);
            }
            RECT heading=area;
            heading.top=px(1);heading.bottom-=px(17);
            heading.left+=px(2);heading.right-=px(2);
            SetTextColor(dc,GetSysColor(COLOR_BTNTEXT));
            const UINT titleFlags=DT_LEFT|DT_NOPREFIX|DT_WORDBREAK;
            RECT titleSize=heading;
            DrawTextW(dc,sceneHeading.c_str(),-1,&titleSize,titleFlags|DT_CALCRECT);
            DrawTextW(dc,sceneHeading.c_str(),-1,&heading,titleFlags|DT_END_ELLIPSIS);
            SelectObject(dc,captionFont);
            if(titleFont) DeleteObject(titleFont);
            RECT secondary=area;
            secondary.top=std::min(area.bottom-px(17),titleSize.bottom+px(4));secondary.left+=px(2);secondary.right-=px(2);
            SetTextColor(dc,GetSysColor(COLOR_BTNTEXT));
            DrawTextW(dc,sceneReference.c_str(),-1,&secondary,DT_LEFT|DT_NOPREFIX|DT_SINGLELINE|DT_END_ELLIPSIS);
            SelectObject(dc,old);
        }
        static LRESULT CALLBACK captionProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR ref) {
            auto& self=*reinterpret_cast<SceneDialog*>(ref);
            switch(msg) {
            case WM_ERASEBKGND: return 1;
            case WM_PAINT: {
                PAINTSTRUCT ps{};const auto dc=BeginPaint(h,&ps);self.paintCaption(dc);EndPaint(h,&ps);return 0;
            }
            case WM_PRINT: case WM_PRINTCLIENT: self.paintCaption(reinterpret_cast<HDC>(w));return 0;
            case WM_NCDESTROY: RemoveWindowSubclass(h,captionProc,id);break;
            }
            return DefSubclassProc(h,msg,w,l);
        }
        void refresh(bool newPlace=false) {
            if(newPlace) {
                frame=0;related.clear();
                for(auto i:atlasart::galleryOrder(host.drawing.eraIndex,host.drawing.selected)) {
                    if(i>=0&&host.raster.hasGallery(atlasart::galleryScenes[i]))
                        related.push_back(&atlasart::galleryScenes[i]);
                }
            }
            const auto& p=host.pin();
            const auto* scene=frame>0?related[static_cast<size_t>(frame-1)]:nullptr;
            galleryImage=scene!=nullptr;
            sceneHeading=scene?scene->title:p.name;
            sceneReference=scene?scene->displayRef:p.ref;
            const auto label=sceneHeading+L"  \u00b7  "+sceneReference;
            SetWindowTextW(caption,label.c_str());
            const bool imageReady=host.engine.token&&(scene?raster.load(host.raster,*scene):
                         raster.load(host.raster,host.drawing.eraIndex,host.drawing.selected));
            const auto* tag=imageReady?L"Ilustrasi GPT Image: ":scene?L"Gambar tidak tersedia: ":L"Ilustrasi vektor: ";
            SetWindowTextW(image,(tag+label).c_str());
            std::wstring story=p.note;
            if(scene) story=std::wstring(L"Latar: ")+scene->setting+L".\n"+scene->note;
            SetWindowTextW(note,windowsLines(story).c_str());
            SendMessageW(note,EM_SETSEL,0,0);
            SendMessageW(note,EM_SCROLLCARET,0,0);
            const auto* v=host.findVerse(scene?scene->ref:p.ref);
            verseIndex=v?static_cast<size_t>(v-host.data.verses.data()):host.data.verses.size();
            EnableWindow(read,v!=nullptr);
            EnableWindow(back,host.drawing.selected>0);
            EnableWindow(forward,host.drawing.selected+1<static_cast<int>(host.current().sites.size()));
            const auto num=static_cast<int>(related.size());
            const auto count=L"Gambar "+std::to_wstring(frame+1)+L" dari "+std::to_wstring(num+1);
            SetWindowTextW(artCount,count.c_str());
            for(auto control:{artBack,artNext,artCount}) ShowWindow(control,num?SW_SHOW:SW_HIDE);
            EnableWindow(artBack,frame>0);
            EnableWindow(artNext,frame<num);
            RECT rc{};GetClientRect(dialog,&rc);
            arrange(rc.right,rc.bottom);
            InvalidateRect(image,nullptr,FALSE);
            InvalidateRect(caption,nullptr,FALSE);
        }
        HWND controls() override {
            image=ui(L"STATIC",L"",SS_NOPREFIX,PICTURE);
            SetWindowSubclass(image,artworkProc,PICTURE,reinterpret_cast<DWORD_PTR>(this));
            caption=ui(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,CAPTION);
            SetWindowSubclass(caption,captionProc,CAPTION,reinterpret_cast<DWORD_PTR>(this));
            note=ui(L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,NOTE);
            artBack=button(L"\u2039  Ga&mbar",ARTBACK);
            artCount=ui(L"STATIC",L"",SS_CENTER|SS_CENTERIMAGE|SS_NOPREFIX,ARTCOUNT);
            artNext=button(L"Gamba&r  \u203a",ARTNEXT);
            back=button(L"\u2039  &Tempat",BACK);
            forward=button(L"T&empat  \u203a",FORWARD);
            read=button(L"Buka &ayat",IDOK);
            closeBtn=button(L"&Tutup",IDCANCEL,true);
            refresh(true);
            return closeBtn;
        }
        void arrange(int width,int height) override {
            const int m=px(10),gap=px(6),bar=px(28),inner=width-2*m;
            const int capH=px(57);
            const int nav=related.empty()?0:bar+gap;
            const int avail=height-2*m-bar-nav-capH-gap*3;
            // Text is part of the feature, not leftover space under the image.
            // At the minimum height, keep enough image for recognition and a
            // scrollable five-line reading area where available.
            const int noteMin=height>=px(395)?px(98):px(75);
            const int ih=std::max(1,std::min(inner/2,avail-noteMin));
            place(caption,m,m,inner,capH);
            const int imageY=m+capH+gap;
            place(image,(width-ih*2)/2,imageY,ih*2,ih);
            int edge=imageY+ih+gap;
            if(nav) {
                const int cell=px(91);
                place(artBack,m,edge,cell,bar);
                place(artCount,m+cell+gap,edge,inner-2*(cell+gap),bar);
                place(artNext,width-m-cell,edge,cell,bar);
                edge+=nav;
            }
            place(note,m,edge,inner,avail-ih);
            const int y=height-m-bar,w=(inner-3*gap)/4;
            place(back,m,y,w,bar);place(forward,m+w+gap,y,w,bar);
            place(read,m+2*(w+gap),y,w,bar);place(closeBtn,m+3*(w+gap),y,inner-3*(w+gap),bar);
        }
        bool action(UINT id,UINT notification) override {
            if(notification!=BN_CLICKED) return false;
            if(id==IDOK&&verseIndex<host.data.verses.size()) {
                host.opening=verseIndex;
                finish(IDOK);return true;
            }
            if(id==ARTBACK||id==ARTNEXT) {
                const int nextFrame=frame+(id==ARTBACK?-1:1);
                if(nextFrame<0||nextFrame>static_cast<int>(related.size())) return true;
                frame=nextFrame;refresh();
                if(!IsWindowEnabled(GetFocus())) SetFocus(id==ARTBACK?artNext:artBack);
                return true;
            }
            if(id!=BACK&&id!=FORWARD) return false;
            host.select(host.drawing.selected+(id==BACK?-1:1));
            refresh(true);
            if(!IsWindowEnabled(GetFocus())||!IsWindowVisible(GetFocus())) SetFocus(closeBtn);
            return true;
        }
    public:
        SceneDialog(HINSTANCE app, HWND parent, AtlasDialog& ownerAtlas)
            :ReadingDialog(app,parent,L"Ilustrasi konteks",462,ownerAtlas.hasGallery()?453:402),host(ownerAtlas) {}
    };
    void showContext() {
        SceneDialog popup(instance,dialog,*this);
        const auto result=popup.run();
        if(result==IDOK&&opening<data.verses.size()) finish(IDOK);
        else if(result==-1) MessageBoxW(dialog,L"Gagal membuka ilustrasi. Catatan tempat tetap tersedia.",
                                       L"Peta Alkitab",MB_OK|MB_ICONWARNING);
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
            self.pressedPin=which;self.drag={x,y};
            if(which>=0) {self.select(which,false);SetFocus(self.sites);SetCapture(wnd);}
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
        case WM_LBUTTONUP: {
            // A selected label may be re-positioned before mouse-up; test the
            // gesture, not the reflowed text bounds.
            const bool clicked=GetCapture()==wnd&&self.pressedPin>=0&&
                std::abs(x-self.drag.x)<self.px(6)&&std::abs(y-self.drag.y)<self.px(6);
            if(GetCapture()==wnd) ReleaseCapture();
            self.moving=false;self.pressedPin=-1;
            if(clicked) PostMessageW(self.dialog,WM_COMMAND,CONTEXT,reinterpret_cast<LPARAM>(self.context));
            return 0;
        }
        case WM_CAPTURECHANGED: self.moving=false;self.pressedPin=-1;return 0;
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
            L"Made with Natural Earth  \u00b7  Pesisir modern sebagai acuan. Skala perkiraan.  \u00b7  Klik titik untuk ilustrasi.",SS_NOPREFIX);
        description=ui(L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,2320,WS_EX_CLIENTEDGE);
        title=ui(L"STATIC",L"",SS_LEFT);
        sites=ui(L"LISTBOX",L"",WS_TABSTOP|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL, SITE,WS_EX_CLIENTEDGE);
        detail=ui(L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,DETAIL,WS_EX_CLIENTEDGE);
        context=button(L"&Ilustrasi",CONTEXT);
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
        const int w=(side-gap*2)/3;
        place(context,sx,height-m-bar,w,bar);
        place(open,sx+w+gap,height-m-bar,w,bar);
        place(closeBtn,sx+2*(w+gap),height-m-bar,side-2*(w+gap),bar);
    }
    bool action(UINT id,UINT note) override {
        if(id==ERA&&note==CBN_SELCHANGE) chapter(static_cast<int>(SendMessageW(eras,CB_GETCURSEL,0,0)));
        else if(id==SITE&&(note==LBN_SELCHANGE||note==LBN_DBLCLK)) {
            select(static_cast<int>(SendMessageW(sites,LB_GETCURSEL,0,0)));
            if(note==LBN_DBLCLK&&opening<data.verses.size()) finish(IDOK);
        } else if(note==BN_CLICKED) {
            if(id==OPEN||id==IDOK) {if(opening<data.verses.size()) finish(IDOK);}
            else if(id==CONTEXT) showContext();
            else if(id==PREV||id==NEXT) chapter(drawing.eraIndex+(id==PREV?-1:1));
            else if(id==FIT||id==PLUS||id==MINUS) zoom(id==FIT?0:id==PLUS?1.6:1/1.6);
            else return false;
        } else return false;
        return true;
    }
    int startEra,startSite;
public:
    size_t opening=0;
    AtlasDialog(HINSTANCE app,HWND parent,const bible::Data& source,std::wstring label,const fs::path& dataDir,int lastEra,int lastSite)
        :ReadingDialog(app,parent,L"Peta Alkitab",1080,704),data(source),edition(std::move(label)),raster(dataDir),
         startEra(lastEra),startSite(lastSite) {}
    int eraIndex() const {return drawing.eraIndex;}
    int siteIndex() const {return drawing.selected;}
};
