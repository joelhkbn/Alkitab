#pragma once
// Light editorial folio, with one scrolling reading surface and native selectable text.
class ParablesDialog final : public ReadingDialog {
    enum : UINT { SEARCH=2360,GOSPEL,THEME,ITEMS,TITLE,HISTORY,EXEGESIS,APPLICATION,REFS,COUNT,STATUS,RESET,PREV,NEXT,SOURCE,IMAGE,IMAGECAPTION,FOLIO,JUMP_HISTORY,JUMP_EXEGESIS,JUMP_APPLICATION,REF_CHIP=2382 };
    static constexpr COLORREF paper=RGB(255,253,249), white=RGB(255,255,255), side=RGB(246,248,250),
        ink=RGB(28,39,55), subdued=RGB(75,90,105), navy=RGB(24,62,95), rule=RGB(216,223,230),
        selected=RGB(223,236,249), tinted=RGB(239,244,248), accent=RGB(34,100,155);
    static constexpr std::array<const wchar_t*,5> gospels{L"",L"Matius",L"Markus",L"Lukas",L"Yohanes"};
    const bible::Data& data;
    std::wstring edition;
    size_t remembered;
    std::vector<std::wstring> themeChoices;
    std::vector<size_t> visible;
    std::vector<std::wstring_view> refs;
    std::array<LONG,3> sectionStarts{};
    std::array<HWND,3> jumps{};
    HWND catalog=nullptr,search=nullptr,gospel=nullptr,theme=nullptr,reset=nullptr,items=nullptr,count=nullptr,
        kicker=nullptr,title=nullptr,refChip=nullptr,ref=nullptr,status=nullptr,prev=nullptr,next=nullptr,
        open=nullptr,close=nullptr,source=nullptr,folio=nullptr,notes=nullptr,image=nullptr,imageCaption=nullptr,jumpLabel=nullptr;
    atlas::GraphicsSession graphics;
    parables::Illustrations illustrations;
    atlasart::RasterScene pictures;
    HFONT headline=nullptr,strong=nullptr,secondaryFont=nullptr,body=nullptr;
    UINT fontsDpi=0;
    bool richNotes=false,showImage=false,built=false,redrawing=false;
    int sideEdge=0,headerEdge=0,footerEdge=0,bodyTop=0,bodyHeight=0,measureX=0,measureW=0,
        heroH=0,artW=0,artH=0,guideX=0,guideW=0,scroll=0,fullHeight=0,viewHeight=0,wheelDebt=0;
    bool paired=false;

    int minimumWidth() const override {return 650;}
    int minimumHeight() const override {return 500;}
    int listIndex() const {return static_cast<int>(SendMessageW(items,LB_GETCURSEL,0,0));}
    size_t index() const {
        const int i=listIndex();
        return i>=0&&static_cast<size_t>(i)<visible.size()?visible[static_cast<size_t>(i)]:parables::count;
    }
    std::wstring_view currentGospel() const {
        const auto i=SendMessageW(gospel,CB_GETCURSEL,0,0);
        return i>=0&&static_cast<size_t>(i)<gospels.size()?gospels[static_cast<size_t>(i)]:L"";
    }
    std::wstring_view currentTheme() const {
        const auto i=SendMessageW(theme,CB_GETCURSEL,0,0);
        return i>0&&static_cast<size_t>(i)<=themeChoices.size()?std::wstring_view(themeChoices[static_cast<size_t>(i)-1]):L"";
    }
    static void add(HWND h,UINT message,std::wstring_view value) {
        const std::wstring owned(value);
        SendMessageW(h,message,0,reinterpret_cast<LPARAM>(owned.c_str()));
    }
    static std::wstring displayRef(std::wstring_view value) {
        std::wstring s(value);
        std::replace(s.begin(),s.end(),L'-',L'\u2013');
        return s;
    }
    static void write(HWND h,const std::wstring& value) {SetWindowTextW(h,value.c_str());}
    HWND articleControl(const wchar_t* className,const wchar_t* text,DWORD style,UINT id=0) {
        return CreateWindowExW(0,className,text,WS_CHILD|WS_VISIBLE|style,0,0,1,1,folio,
                                reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)),instance,nullptr);
    }
    HFONT createFont(int point,int weight,const wchar_t* face=L"Segoe UI") const {
        return CreateFontW(-MulDiv(point,dpi,72),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,face);
    }
    static void font(HWND h,HFONT type) {
        if(h&&type) SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(type),TRUE);
    }
    void setupFonts() {
        if(fontsDpi==dpi&&headline) return;
        const HFONT old[]{headline,strong,secondaryFont,body};
        headline=createFont(24,FW_NORMAL,L"Georgia");strong=createFont(10,FW_SEMIBOLD);
        secondaryFont=createFont(9,FW_NORMAL);body=createFont(12,FW_NORMAL);
        font(title,headline);
        for(HWND h:{catalog,kicker,refChip,jumpLabel}) font(h,strong);
        for(HWND h:{status,count,imageCaption}) font(h,secondaryFont);
        font(notes,body);
        for(HFONT h:old) if(h) DeleteObject(h);
        SendMessageW(items,LB_SETITEMHEIGHT,0,px(47));
        fontsDpi=dpi;
    }
    static void drawText(HDC dc,std::wstring_view text,RECT r,UINT flags,HFONT f,COLORREF color) {
        HGDIOBJ prior=f?SelectObject(dc,f):nullptr;
        SetTextColor(dc,color);
        SetBkMode(dc,TRANSPARENT);
        DrawTextW(dc,text.data(),static_cast<int>(text.size()),&r,flags|DT_NOPREFIX);
        if(prior) SelectObject(dc,prior);
    }
    void readAction() {
        const int i=static_cast<int>(SendMessageW(ref,CB_GETCURSEL,0,0));
        opening=i>=0&&static_cast<size_t>(i)<refs.size()?parables::firstVerse(data,refs[static_cast<size_t>(i)]):data.verses.size();
        const bool availableVerse=opening<data.verses.size();
        EnableWindow(open,availableVerse);
        write(refChip,refs.size()==1?displayRef(refs.front()):L"");
        write(status,index()==parables::count?L"":availableVerse?L"Edisi aktif: "+edition:L"Rujukan tidak tersedia di edisi "+edition+L".");
        InvalidateRect(open,nullptr,FALSE);
    }
    void fillNotes(const parables::Entry* entry) {
        sectionStarts.fill(0);
        std::wstring text;
        std::array<LONG,3> sectionEnds{};
        if(!entry) text=L"Coba kata yang lebih pendek atau ubah filter Injil dan tema. Tombol Atur ulang mengembalikan semua bacaan.";
        size_t i=0;
        auto section=[&](const wchar_t* name,const wchar_t* copy) {
            if(!text.empty()) text+=richNotes?L"\r":L"\r\n\r\n";
            sectionStarts[i]=static_cast<LONG>(text.size());
            text+=name;sectionEnds[i++]=static_cast<LONG>(text.size());
            text+=richNotes?L"\r":L"\r\n";
            text+=copy;
        };
        if(entry) {
            section(L"Konteks historis",entry->history);
            section(L"Eksegesis",entry->exegesis);
            section(L"Hermeneutika",entry->application);
        }
        SetWindowTextW(notes,text.c_str());
        if(richNotes) {
            SendMessageW(notes,EM_SETSEL,0,-1);
            CHARFORMAT2W cf{};cf.cbSize=sizeof(cf);cf.dwMask=CFM_BOLD|CFM_COLOR|CFM_SIZE|CFM_FACE;
            wcscpy_s(cf.szFaceName,L"Segoe UI");cf.dwEffects=0;cf.crTextColor=ink;cf.yHeight=240;
            SendMessageW(notes,EM_SETCHARFORMAT,SCF_SELECTION,reinterpret_cast<LPARAM>(&cf));
            PARAFORMAT2 pf{};pf.cbSize=sizeof(pf);pf.dwMask=PFM_LINESPACING|PFM_SPACEAFTER|PFM_SPACEBEFORE;
            pf.bLineSpacingRule=5;pf.dyLineSpacing=24;pf.dySpaceBefore=0;pf.dySpaceAfter=0;
            SendMessageW(notes,EM_SETPARAFORMAT,0,reinterpret_cast<LPARAM>(&pf));
            for(size_t j=0;j<i;++j) {
                SendMessageW(notes,EM_SETSEL,sectionStarts[j],sectionEnds[j]);
                cf.dwEffects=CFE_BOLD;cf.crTextColor=navy;cf.yHeight=267;
                SendMessageW(notes,EM_SETCHARFORMAT,SCF_SELECTION,reinterpret_cast<LPARAM>(&cf));
                pf.dySpaceBefore=j?195:0;pf.dySpaceAfter=58;
                SendMessageW(notes,EM_SETPARAFORMAT,0,reinterpret_cast<LPARAM>(&pf));
            }
        }
        SendMessageW(notes,EM_SETSEL,0,0);
    }
    LONG charY(LONG pos) const {
        if(!notes||!richNotes) return 0;
        POINTL point{-1,-1};
        SendMessageW(notes,EM_POSFROMCHAR,reinterpret_cast<WPARAM>(&point),pos);
        return std::max<LONG>(0,point.y);
    }
    void scrollControls() {
        if(showImage) {
            place(image,measureX,px(22)-scroll,artW,artH);
            place(imageCaption,measureX,px(22)+artH+px(5)-scroll,artW,px(18));
        }
        if(index()<parables::count) {
            const int base=paired?px(22):showImage?px(22)+artH+px(29):px(14);
            place(jumpLabel,guideX+(paired?px(14):0),base+(paired?px(11):0)-scroll,
                  guideW-(paired?px(28):0),px(20));
            if(paired) for(int i=0;i<3;++i)
                place(jumps[static_cast<size_t>(i)],guideX+px(12),base+px(35)+i*px(30)-scroll,guideW-px(24),px(28));
            else {
                const int gap=px(5), w=(guideW-gap*2)/3;
                for(int i=0;i<3;++i)
                    place(jumps[static_cast<size_t>(i)],guideX+i*(w+gap),base+px(23)-scroll,w,px(30));
            }
        }
        place(notes,measureX,bodyTop-scroll,measureW,bodyHeight);
        InvalidateRect(folio,nullptr,TRUE);
    }
    void scrollTo(int goal,bool force=false) {
        const int nextOffset=std::clamp(goal,0,std::max(0,fullHeight-viewHeight));
        if(!force&&nextOffset==scroll) return;
        scroll=nextOffset;
        SCROLLINFO si{sizeof(si),SIF_POS};si.nPos=scroll;
        SetScrollInfo(folio,SB_VERT,&si,TRUE);
        scrollControls();
    }
    void scrollByCode(WPARAM w) {
        const int code=LOWORD(w);
        if(code==SB_LINEUP) scrollTo(scroll-px(32));
        else if(code==SB_LINEDOWN) scrollTo(scroll+px(32));
        else if(code==SB_PAGEUP) scrollTo(scroll-viewHeight+px(34));
        else if(code==SB_PAGEDOWN) scrollTo(scroll+viewHeight-px(34));
        else if(code==SB_TOP) scrollTo(0);
        else if(code==SB_BOTTOM) scrollTo(fullHeight);
        else if(code==SB_THUMBTRACK||code==SB_THUMBPOSITION) {
            SCROLLINFO si{sizeof(si),SIF_TRACKPOS};
            if(GetScrollInfo(folio,SB_VERT,&si)) scrollTo(si.nTrackPos);
        }
    }
    void wheel(WPARAM state) {
        wheelDebt+=GET_WHEEL_DELTA_WPARAM(state);
        const int steps=wheelDebt/WHEEL_DELTA;
        if(!steps) return;
        wheelDebt%=WHEEL_DELTA;
        UINT rows=3;SystemParametersInfoW(SPI_GETWHEELSCROLLLINES,0,&rows,0);
        scrollTo(scroll-steps*(rows==WHEEL_PAGESCROLL?std::max(px(32),viewHeight-px(24)):px(22)*static_cast<int>(std::min(rows,30u))));
    }
    bool folioKey(WPARAM key,bool sectionControl=false) {
        if(key==VK_PRIOR||key==VK_NEXT) {scrollByCode(key==VK_PRIOR?SB_PAGEUP:SB_PAGEDOWN);return true;}
        if(!sectionControl&&(key==VK_UP||key==VK_DOWN)) {scrollByCode(key==VK_UP?SB_LINEUP:SB_LINEDOWN);return true;}
        return false;
    }
    int articleWidth(int available) const {
        const int reading=std::max(px(245),std::min(px(652),available-px(48)));
        return std::min(reading,std::max(1,available-px(10)));
    }
    void analyzeArticle() {
        RECT r{};GetClientRect(folio,&r);
        viewHeight=std::max(1,static_cast<int>(r.bottom));const int width=static_cast<int>(r.right);
        measureW=articleWidth(width);
        measureX=(width-measureW)/2;
        const bool found=index()<parables::count;
        paired=showImage&&measureW>=px(515);
        artW=paired?(measureW*55)/100:measureW;
        artH=showImage?(paired?artW/2:std::max(px(88),std::min(artW/2,px(152)))):0;
        if(showImage&&!paired) artW=std::min(artW,artH*2);
        guideX=paired?measureX+artW+px(15):measureX;
        guideW=measureW-(guideX-measureX);
        heroH=paired?std::max(artH+px(24),px(132)):showImage?artH+px(86):px(66);
        bodyTop=(showImage?px(22):px(14))+(found?heroH+px(7):px(14));
        // Force a full formatting rectangle while measuring wrapped RichEdit lines.
        // Use the returned last baseline so there is no independent text scroll.
        place(notes,measureX,bodyTop,measureW,px(3000));
        if(richNotes) {
            RECT format{0,0,std::max(1,measureW-px(4)),px(3000)};
            SendMessageW(notes,EM_SETRECTNP,0,reinterpret_cast<LPARAM>(&format));
            const int countText=GetWindowTextLengthW(notes);
            bodyHeight=static_cast<int>(charY(std::max(0,countText-1)))+px(29);
        } else {
            const int lines=static_cast<int>(SendMessageW(notes,EM_GETLINECOUNT,0,0));
            bodyHeight=std::max(1,lines)*px(24)+px(18);
        }
        fullHeight=bodyTop+bodyHeight+px(18);
        SCROLLINFO si{sizeof(si),SIF_PAGE|SIF_RANGE|SIF_DISABLENOSCROLL};
        si.nMin=0;si.nMax=std::max(0,fullHeight-1);si.nPage=static_cast<UINT>(viewHeight);
        SetScrollInfo(folio,SB_VERT,&si,TRUE);
        scrollTo(scroll,true);
        if(richNotes) {
            RECT format{0,0,std::max(1,measureW-px(4)),bodyHeight};
            SendMessageW(notes,EM_SETRECTNP,0,reinterpret_cast<LPARAM>(&format));
            InvalidateRect(notes,nullptr,TRUE);
        }
    }
    void showSelection() {
        const auto i=index();
        const bool found=i<parables::count;
        if(found) remembered=i;
        const auto* e=found?&parables::entries[i]:nullptr;
        write(kicker,e?std::wstring(L"TEMA  /  ")+e->theme:L"PENCARIAN");
        write(title,e?e->title:L"Tidak ada hasil");
        setupFonts();
        fillNotes(e);
        showImage=graphics.token&&e&&pictures.loadBytes(illustrations.jpeg(*e));
        write(image,showImage?(std::wstring(L"Ilustrasi GPT Image: ")+e->title):L"");
        for(HWND h:{image,imageCaption}) ShowWindow(h,showImage?SW_SHOWNA:SW_HIDE);
        for(HWND h:jumps) ShowWindow(h,found?SW_SHOWNA:SW_HIDE);
        ShowWindow(jumpLabel,found?SW_SHOWNA:SW_HIDE);
        SendMessageW(ref,CB_RESETCONTENT,0,0);
        refs=e?parables::references(*e):std::vector<std::wstring_view>{};
        int choice=0;
        const auto selectedGospel=currentGospel();
        bool picked=false;
        for(size_t j=0;j<refs.size();++j) {
            add(ref,CB_ADDSTRING,displayRef(refs[j]));
            if(!picked&&parables::inGospel(refs[j],selectedGospel)) {choice=static_cast<int>(j);picked=true;}
        }
        if(!refs.empty()) SendMessageW(ref,CB_SETCURSEL,choice,0);
        ShowWindow(ref,refs.size()>1?SW_SHOWNA:SW_HIDE);
        ShowWindow(refChip,refs.size()==1?SW_SHOWNA:SW_HIDE);
        ShowWindow(open,found?SW_SHOWNA:SW_HIDE);
        EnableWindow(prev,found&&listIndex()>0);
        EnableWindow(next,found&&static_cast<size_t>(listIndex()+1)<visible.size());
        scroll=wheelDebt=0;
        readAction();
        RECT rc{};GetClientRect(dialog,&rc);if(rc.right>px(410)) arrange(rc.right,rc.bottom);
        if(showImage) InvalidateRect(image,nullptr,FALSE);
    }
    void filter() {
        visible.clear();
        const auto key=textOf(search,180);
        const auto gospelKey=currentGospel(),themeKey=currentTheme();
        int chosen=-1;
        SendMessageW(items,WM_SETREDRAW,FALSE,0);
        SendMessageW(items,LB_RESETCONTENT,0,0);
        for(size_t i=0;i<parables::count;++i) {
            const auto& e=parables::entries[i];
            if(!parables::matches(e,key,gospelKey,themeKey)) continue;
            if(i==remembered) chosen=static_cast<int>(visible.size());
            visible.push_back(i);
            add(items,LB_ADDSTRING,e.title);
        }
        if(!visible.empty()) SendMessageW(items,LB_SETCURSEL,std::max(0,chosen),0);
        SendMessageW(items,WM_SETREDRAW,TRUE,0);InvalidateRect(items,nullptr,TRUE);
        write(count,std::to_wstring(visible.size())+L" dari "+std::to_wstring(parables::count));
        showSelection();
    }
    HBRUSH staticTheme(HDC dc,HWND h) const {
        SetTextColor(dc,h==title?navy:(h==catalog||h==refChip||h==jumpLabel)?navy:subdued);
        SetBkMode(dc,TRANSPARENT);
        const COLORREF background=h==catalog||h==count?side:h==imageCaption?paper:h==jumpLabel?(paired?tinted:paper):white;
        SetDCBrushColor(dc,background);
        return static_cast<HBRUSH>(GetStockObject(DC_BRUSH));
    }
    void paintChrome(HDC dc) const {
        RECT r{};GetClientRect(dialog,&r);solid(dc,r,white);
        solid(dc,{0,0,sideEdge,r.bottom},side);
        line(dc,sideEdge,0,sideEdge,r.bottom,rule);
        line(dc,sideEdge+1,headerEdge,r.right,headerEdge,rule);
        line(dc,sideEdge+1,footerEdge,r.right,footerEdge,rule);
    }
    void paintFolio(HDC dc) const {
        RECT r{};GetClientRect(folio,&r);solid(dc,r,paper);
        if(paired) {
            RECT board{guideX,px(22)-scroll,guideX+guideW,px(22)+std::max(artH,px(132))-scroll};
            solid(dc,board,tinted);
            line(dc,board.left,board.top,board.right,board.top,rule);
        }
    }
    void paintImage(HDC dc) const {
        RECT r{};GetClientRect(image,&r);
        if(dc&&r.right>0&&r.bottom>0&&(!showImage||!pictures.paint(dc,r.right,r.bottom))) solid(dc,r,paper);
    }
    bool drawItem(const DRAWITEMSTRUCT& d) {
        const bool focus=(d.itemState&ODS_FOCUS)!=0,down=(d.itemState&ODS_SELECTED)!=0,
                   disabled=(d.itemState&ODS_DISABLED)!=0,hot=(d.itemState&ODS_HOTLIGHT)!=0;
        if(d.CtlID==ITEMS) {
            const auto r=d.rcItem;
            solid(d.hDC,r,down?selected:white);
            line(d.hDC,r.left,r.bottom-1,r.right,r.bottom-1,RGB(234,238,242));
            if(down) solid(d.hDC,{r.left,r.top,r.left+px(3),r.bottom},accent);
            if(d.itemID<visible.size()) {
                const auto& entry=parables::entries[visible[d.itemID]];
                RECT t{r.left+px(10),r.top+px(5),r.right-px(8),r.top+px(24)};
                drawText(d.hDC,entry.title,t,DT_SINGLELINE|DT_END_ELLIPSIS,strong,ink);
                t.top=r.top+px(25);t.bottom=r.bottom-px(4);
                drawText(d.hDC,displayRef(entry.primary),t,DT_SINGLELINE|DT_END_ELLIPSIS,secondaryFont,subdued);
            }
        } else if(d.CtlID==IDOK||(d.CtlID>=JUMP_HISTORY&&d.CtlID<=JUMP_APPLICATION)) {
            RECT r=d.rcItem;
            const bool primary=d.CtlID==IDOK;
            solid(d.hDC,r,disabled?side:primary?(down?accent:navy):paired?(down?selected:tinted):(down?selected:white));
            const wchar_t* labels[]{L"01  Konteks",L"02  Eksegesis",L"03  Penerapan"};
            const wchar_t* fullLabels[]{L"01  Konteks historis",L"02  Eksegesis",L"03  Hermeneutika"};
            if(!primary&&paired) {
                const int y=r.bottom-1;
                line(d.hDC,r.left+px(6),y,r.right-px(6),y,rule);
            }
            const auto label=primary?std::wstring_view(L"Buka ayat"):std::wstring_view((paired?fullLabels:labels)[d.CtlID-JUMP_HISTORY]);
            r.left+=px(primary?4:6);r.right-=px(primary?4:5);
            drawText(d.hDC,label,r,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|(primary||!paired?DT_CENTER:DT_LEFT),
                     strong,disabled?subdued:primary?white:hot?accent:navy);
        } else return false;
        if(focus) {RECT r=d.rcItem;InflateRect(&r,-px(3),-px(3));DrawFocusRect(d.hDC,&r);}
        return true;
    }
    static LRESULT CALLBACK chromeProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR ptr) {
        auto& self=*reinterpret_cast<ParablesDialog*>(ptr);
        switch(msg) {
        case WM_ERASEBKGND: case WM_PRINTCLIENT:self.paintChrome(reinterpret_cast<HDC>(w));return 1;
        case WM_CTLCOLORSTATIC:return reinterpret_cast<LRESULT>(self.staticTheme(reinterpret_cast<HDC>(w),reinterpret_cast<HWND>(l)));
        case WM_DRAWITEM:if(l&&self.drawItem(*reinterpret_cast<const DRAWITEMSTRUCT*>(l))) return TRUE;break;
        case WM_NCDESTROY:RemoveWindowSubclass(h,chromeProc,id);break;
        }
        return DefSubclassProc(h,msg,w,l);
    }
    static LRESULT CALLBACK folioProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR ptr) {
        auto& self=*reinterpret_cast<ParablesDialog*>(ptr);
        switch(msg) {
        case WM_ERASEBKGND:case WM_PRINTCLIENT:self.paintFolio(reinterpret_cast<HDC>(w));return 1;
        case WM_PAINT:{
            PAINTSTRUCT p{};const auto dc=BeginPaint(h,&p);self.paintFolio(dc);EndPaint(h,&p);return 0;
        }
        case WM_CTLCOLORSTATIC:
            if(reinterpret_cast<HWND>(l)==self.notes&&!self.richNotes) {
                SetTextColor(reinterpret_cast<HDC>(w),ink);SetBkColor(reinterpret_cast<HDC>(w),paper);
                SetDCBrushColor(reinterpret_cast<HDC>(w),paper);return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
            }
            return reinterpret_cast<LRESULT>(self.staticTheme(reinterpret_cast<HDC>(w),reinterpret_cast<HWND>(l)));
        case WM_DRAWITEM:if(l&&self.drawItem(*reinterpret_cast<const DRAWITEMSTRUCT*>(l))) return TRUE;break;
        case WM_MOUSEWHEEL:self.wheel(w);return 0;
        case WM_VSCROLL:if(!l) {self.scrollByCode(w);return 0;}break;
        case WM_COMMAND:return SendMessageW(self.dialog,msg,w,l);
        case WM_NCDESTROY:RemoveWindowSubclass(h,folioProc,id);break;
        }
        return DefSubclassProc(h,msg,w,l);
    }
    static LRESULT CALLBACK childProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR ptr) {
        auto& self=*reinterpret_cast<ParablesDialog*>(ptr);
        switch(msg) {
        case WM_ERASEBKGND:if(id==IMAGE) return 1;break;
        case WM_PAINT:if(id==IMAGE) {
            PAINTSTRUCT p{};const auto dc=BeginPaint(h,&p);self.paintImage(dc);EndPaint(h,&p);return 0;
        }break;
        case WM_PRINT:case WM_PRINTCLIENT:
            if(id==IMAGE){self.paintImage(reinterpret_cast<HDC>(w));return 0;}break;
        case WM_MOUSEWHEEL:if(id!=SEARCH&&id!=IDOK){self.wheel(w);return 0;}break;
        case WM_SETFOCUS:
            if(id>=JUMP_HISTORY&&id<=JUMP_APPLICATION) {
                RECT pos{};
                if(GetWindowRect(h,&pos)) {
                    MapWindowPoints(nullptr,self.folio,reinterpret_cast<POINT*>(&pos),2);
                    if(pos.top<0) self.scrollTo(self.scroll+pos.top-self.px(6));
                    else if(pos.bottom>self.viewHeight) self.scrollTo(self.scroll+pos.bottom-self.viewHeight+self.px(6));
                }
            }
            break;
        case WM_GETDLGCODE:
            if(id==SEARCH&&l&&reinterpret_cast<const MSG*>(l)->wParam==VK_RETURN) return DLGC_WANTALLKEYS;
            if(id==IDOK) return DLGC_BUTTON|DLGC_DEFPUSHBUTTON;
            break;
        case WM_KEYDOWN:
            if(id==SEARCH&&w==VK_RETURN){SetFocus(self.items);return 0;}
            if(id!=SEARCH&&id!=IDOK&&self.folioKey(w,id!=HISTORY)) return 0;
            break;
        case WM_CHAR:if(id==SEARCH&&w==VK_RETURN) return 0;break;
        case WM_NCDESTROY:RemoveWindowSubclass(h,childProc,id);break;
        }
        return DefSubclassProc(h,msg,w,l);
    }
    void subclass(HWND h,UINT id) {if(h) SetWindowSubclass(h,childProc,id,reinterpret_cast<DWORD_PTR>(this));}
    HWND controls() override {
        SetWindowSubclass(dialog,chromeProc,1,reinterpret_cast<DWORD_PTR>(this));
        catalog=ui(L"STATIC",L"KUMPULAN BACAAN",SS_LEFT|SS_NOPREFIX);
        search=ui(L"EDIT",L"",ES_AUTOHSCROLL|WS_TABSTOP,SEARCH,WS_EX_CLIENTEDGE);
        SendMessageW(search,EM_SETLIMITTEXT,180,0);
        SendMessageW(search,EM_SETCUEBANNER,FALSE,reinterpret_cast<LPARAM>(L"Cari judul, tema, ayat\u2026"));
        subclass(search,SEARCH);
        gospel=ui(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,GOSPEL);
        for(const auto* item:gospels) add(gospel,CB_ADDSTRING,*item?item:L"Semua Injil");
        SendMessageW(gospel,CB_SETCURSEL,0,0);
        theme=ui(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,THEME);
        std::set<std::wstring> set;
        for(size_t i=0;i<parables::count;++i) set.emplace(parables::category(parables::entries[i]));
        themeChoices.assign(set.begin(),set.end());
        add(theme,CB_ADDSTRING,L"Semua tema");
        for(const auto& item:themeChoices) add(theme,CB_ADDSTRING,item);
        SendMessageW(theme,CB_SETCURSEL,0,0);
        reset=button(L"Atur &ulang",RESET);
        count=ui(L"STATIC",L"",SS_LEFT|SS_CENTERIMAGE|SS_NOPREFIX,COUNT);
        items=ui(L"LISTBOX",L"",LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS|WS_VSCROLL|WS_TABSTOP,ITEMS,WS_EX_CLIENTEDGE);
        prev=button(L"\u2039  &Sebelum",PREV);next=button(L"&Berikut  \u203a",NEXT);
        kicker=ui(L"STATIC",L"",SS_LEFT|SS_NOPREFIX);
        title=ui(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,TITLE);
        refChip=ui(L"STATIC",L"",SS_LEFT|SS_CENTERIMAGE|SS_NOPREFIX,REF_CHIP);
        ref=ui(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,REFS);
        open=ui(L"BUTTON",L"Buka &ayat",BS_OWNERDRAW|WS_TABSTOP,IDOK);subclass(open,IDOK);
        folio=ui(L"STATIC",L"",WS_VSCROLL|WS_CLIPCHILDREN,FOLIO,WS_EX_CONTROLPARENT);
        SetWindowSubclass(folio,folioProc,FOLIO,reinterpret_cast<DWORD_PTR>(this));
        image=articleControl(L"STATIC",L"",SS_NOPREFIX,IMAGE);
        subclass(image,IMAGE);
        imageCaption=articleControl(L"STATIC",L"Ilustrasi adegan, bukan rekonstruksi sejarah",SS_LEFT|SS_NOPREFIX,IMAGECAPTION);
        jumpLabel=articleControl(L"STATIC",L"DALAM CATATAN INI",SS_LEFT|SS_NOPREFIX);
        const wchar_t* labels[]{L"Konteks historis",L"Eksegesis",L"Hermeneutika"};
        for(size_t i=0;i<jumps.size();++i) {
            const UINT id=JUMP_HISTORY+static_cast<UINT>(i);
            jumps[i]=articleControl(L"BUTTON",labels[i],BS_OWNERDRAW|WS_TABSTOP,id);subclass(jumps[i],id);
        }
        const auto noteStyle=ES_MULTILINE|ES_READONLY|WS_TABSTOP;
        notes=articleControl(L"RICHEDIT50W",L"",noteStyle,HISTORY);
        richNotes=notes!=nullptr;
        if(!notes) notes=articleControl(L"EDIT",L"",noteStyle,HISTORY);
        if(richNotes) SendMessageW(notes,EM_SETBKGNDCOLOR,0,paper);
        subclass(notes,HISTORY);
        status=ui(L"STATIC",L"",SS_LEFT|SS_CENTERIMAGE|SS_NOPREFIX,STATUS);
        source=button(L"Su&mber",SOURCE);close=button(L"&Tutup",IDCANCEL);
        setupFonts();built=true;filter();return search;
    }
    void arrange(int width,int height) override {
        if(!built||redrawing||width<=0||height<=0) return;
        redrawing=true;
        setupFonts();
        const int m=px(15),g=px(7),bar=px(28);
        sideEdge=std::clamp(width/4,px(168),px(228));
        const int aside=sideEdge-2*m,buttons=height-m-bar;
        const int folioWidth=std::max(1,width-sideEdge-1);
        // Read the viewport's actual native scrollbar inset after resize, so the
        // heading, verse, artwork and body start on one grid at any DPI.
        RECT prior{},viewport{};
        GetWindowRect(folio,&prior);
        SetWindowPos(folio,nullptr,0,0,folioWidth,std::max<LONG>(1,prior.bottom-prior.top),
                     SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOREDRAW);
        GetClientRect(folio,&viewport);
        const int viewWidth=static_cast<int>(viewport.right);
        const int content=articleWidth(viewWidth),right=sideEdge+1+(viewWidth-content)/2;
        place(catalog,m,px(18),aside,px(20));
        place(search,m,px(43),aside,bar);
        place(gospel,m,px(78),aside,px(175));
        place(theme,m,px(112),aside,px(245));
        SendMessageW(theme,CB_SETDROPPEDWIDTH,px(221),0);
        place(count,m,px(152),aside-px(76),px(25));
        place(reset,sideEdge-m-px(74),px(152),px(74),px(25));
        place(items,m,px(185),aside,buttons-px(185)-g);
        const int half=(aside-g)/2;
        place(prev,m,buttons,half,bar);place(next,m+half+g,buttons,aside-half-g,bar);
        place(kicker,right,px(18),content,px(19));
        int titleH=px(41);
        if(HDC dc=GetDC(title)) {
            const HGDIOBJ old=headline?SelectObject(dc,headline):nullptr;
            RECT r{0,0,std::max(1,content),0};const auto label=textOf(title,160);
            DrawTextW(dc,label.c_str(),-1,&r,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
            titleH=std::max(px(40),static_cast<int>(r.bottom)+px(3));
            if(old) SelectObject(dc,old);
            ReleaseDC(title,dc);
        }
        place(title,right,px(40),content,titleH);
        const bool found=index()<parables::count;
        const int refY=px(40)+titleH+px(1), refW=std::min(px(refs.size()>1?202:149),std::max(px(126),content-px(122)));
        place(refChip,right,refY,refW,bar);
        place(ref,right,refY+px(2),refW,px(190));
        place(open,right+refW+px(5),refY,px(107),bar);
        headerEdge=found?refY+bar+px(8):refY+px(10);
        footerEdge=buttons-px(9);
        place(folio,sideEdge+1,headerEdge+1,width-sideEdge-1,footerEdge-headerEdge-1);
        place(status,right,buttons,std::max(px(78),content-px(167)),bar);
        place(source,width-px(171),buttons,px(74),bar);
        place(close,width-px(89),buttons,px(74),bar);
        analyzeArticle();
        InvalidateRect(dialog,nullptr,TRUE);
        redrawing=false;
    }
    bool action(UINT id,UINT notification) override {
        if(!built) return false;
        if(id==SEARCH&&notification==EN_CHANGE) filter();
        else if((id==GOSPEL||id==THEME)&&notification==CBN_SELCHANGE) filter();
        else if(id==ITEMS&&notification==LBN_SELCHANGE) showSelection();
        else if(id==REFS&&notification==CBN_SELCHANGE) readAction();
        else if(notification==BN_CLICKED) {
            if(id==IDOK) {if(opening<data.verses.size()) finish(IDOK);}
            else if(id>=JUMP_HISTORY&&id<=JUMP_APPLICATION) {
                const size_t section=id-JUMP_HISTORY;
                scrollTo(bodyTop+static_cast<int>(charY(sectionStarts[section]))-px(12));
                SetFocus(notes);
                SendMessageW(notes,EM_SETSEL,sectionStarts[section],sectionStarts[section]);
            } else if(id==SOURCE) MessageBoxW(dialog,
                L"Rujukan utama: Injil Matius, Markus, Lukas, dan Yohanes. Ayat dibuka di edisi yang sedang aktif.\r\n\r\n"
                L"AYT (Alkitab Yang Terbuka): Yayasan Lembaga SABDA. Lihat data\\NOTICES.txt untuk lisensi dan sumber penerbit.\r\n\r\n"
                L"Catatan historis, eksegesis, dan hermeneutika disusun sebagai bahan studi editorial, bukan teks Alkitab atau tafsir resmi SABDA. "
                L"Kumpulan ini memuat pilihan perumpamaan dan beberapa kiasan pendek, bukan daftar baku.",
                L"Sumber Perumpamaan Yesus",MB_OK|MB_ICONINFORMATION);
            else if(id==RESET) {
                SendMessageW(gospel,CB_SETCURSEL,0,0);SendMessageW(theme,CB_SETCURSEL,0,0);
                const bool hadText=GetWindowTextLengthW(search)>0;
                SetWindowTextW(search,L"");if(!hadText) filter();SetFocus(search);
            } else if(id==PREV||id==NEXT) {
                const int n=listIndex()+(id==PREV?-1:1);
                if(n>=0&&static_cast<size_t>(n)<visible.size()) {
                    SendMessageW(items,LB_SETCURSEL,n,0);showSelection();SetFocus(items);
                }
            } else return false;
        } else return false;
        return true;
    }
public:
    size_t opening=0;
    ParablesDialog(HINSTANCE app,HWND owner,const bible::Data& source,std::wstring label,size_t last,const fs::path& assets)
       :ReadingDialog(app,owner,L"Perumpamaan Yesus",1042,749),data(source),edition(std::move(label)),remembered(last),illustrations(assets) {}
    ~ParablesDialog() override {for(HFONT h:{headline,strong,secondaryFont,body}) if(h) DeleteObject(h);}
    size_t rememberedIndex() const {return remembered;}
};
