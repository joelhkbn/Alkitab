#pragma once
// Native study window, included after ReadingDialog.
class ParablesDialog final : public ReadingDialog {
    enum : UINT { SEARCH=2360,GOSPEL,THEME,ITEMS,TITLE,HISTORY,EXEGESIS,APPLICATION,REFS,COUNT,STATUS,RESET,PREV,NEXT,SOURCE };
    const bible::Data& data;
    std::wstring edition;
    size_t remembered;
    static constexpr std::array<const wchar_t*,5> gospels{L"",L"Matius",L"Markus",L"Lukas",L"Yohanes"};
    std::vector<std::wstring> themeChoices;
    std::vector<size_t> visible;
    std::vector<std::wstring_view> refs;
    HWND intro=nullptr,search=nullptr,gospel=nullptr,theme=nullptr,reset=nullptr,items=nullptr,count=nullptr,
         title=nullptr,refLabel=nullptr,ref=nullptr,status=nullptr,prev=nullptr,next=nullptr,open=nullptr,close=nullptr,source=nullptr;
    std::array<HWND,3> captions{},panes{};
    HFONT headline=nullptr;
    UINT headlineDpi=0;
    bool built=false;
    int minimumWidth() const override {return 580;}
    int minimumHeight() const override {return 460;}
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
    static void add(HWND h,UINT message,const std::wstring_view value) {
        const std::wstring owned(value);
        SendMessageW(h,message,0,reinterpret_cast<LPARAM>(owned.c_str()));
    }
    void readAction() {
        const int i=static_cast<int>(SendMessageW(ref,CB_GETCURSEL,0,0));
        opening=i>=0&&static_cast<size_t>(i)<refs.size()?parables::firstVerse(data,refs[static_cast<size_t>(i)]):data.verses.size();
        const bool availableVerse=opening<data.verses.size();
        EnableWindow(open,availableVerse);
        const auto text=availableVerse?L"Edisi aktif: "+edition+L". Buka ayat menuju awal rujukan yang dipilih.":
            index()==parables::count?std::wstring{}:L"Rujukan ini tidak tersedia di edisi "+edition+L". Catatan tetap bisa dibaca.";
        SetWindowTextW(status,text.c_str());
    }
    void showSelection() {
        const auto i=index();
        const bool found=i<parables::count;
        if(found) remembered=i;
        const auto* e=found?&parables::entries[i]:nullptr;
        SetWindowTextW(title,e?e->title:L"Tidak ada hasil");
        const std::array<const wchar_t*,3> notes{
            e?e->history:L"Coba kata yang lebih pendek atau kosongkan filter.",
            e?e->exegesis:L"",e?e->application:L""};
        for(size_t j=0;j<panes.size();++j) {
            SetWindowTextW(panes[j],windowsLines(notes[j]).c_str());
            SendMessageW(panes[j],EM_SETSEL,0,0);SendMessageW(panes[j],EM_SCROLLCARET,0,0);
        }
        SendMessageW(ref,CB_RESETCONTENT,0,0);
        refs=e?parables::references(*e):std::vector<std::wstring_view>{};
        int choice=0;
        const auto selectedGospel=currentGospel();
        bool picked=false;
        for(size_t j=0;j<refs.size();++j) {
            add(ref,CB_ADDSTRING,refs[j]);
            if(!picked&&parables::inGospel(refs[j],selectedGospel)) {choice=static_cast<int>(j);picked=true;}
        }
        if(!refs.empty()) SendMessageW(ref,CB_SETCURSEL,choice,0);
        EnableWindow(ref,!refs.empty());
        EnableWindow(prev,found&&listIndex()>0);
        EnableWindow(next,found&&static_cast<size_t>(listIndex()+1)<visible.size());
        readAction();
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
        const auto label=std::to_wstring(visible.size())+L" dari "+std::to_wstring(parables::count)+L" bahan studi";
        SetWindowTextW(count,label.c_str());
        showSelection();
    }
    static LRESULT CALLBACK searchProc(HWND wnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR ptr){
        auto& self=*reinterpret_cast<ParablesDialog*>(ptr);
        if(msg==WM_GETDLGCODE&&l&&reinterpret_cast<const MSG*>(l)->wParam==VK_RETURN) return DLGC_WANTALLKEYS;
        if(msg==WM_KEYDOWN&&w==VK_RETURN){SetFocus(self.items);return 0;}
        if(msg==WM_CHAR&&w==VK_RETURN) return 0;
        if(msg==WM_NCDESTROY) RemoveWindowSubclass(wnd,searchProc,id);
        return DefSubclassProc(wnd,msg,w,l);
    }
    HWND controls() override {
        intro=ui(L"STATIC",L"Catatan studi tentang perumpamaan dan kiasan Yesus. Mulai dari teks, lalu lihat konteks dan penerapannya.",SS_LEFT|SS_NOPREFIX);
        search=ui(L"EDIT",L"",ES_AUTOHSCROLL|WS_TABSTOP,SEARCH,WS_EX_CLIENTEDGE);
        SendMessageW(search,EM_SETLIMITTEXT,180,0);
        SendMessageW(search,EM_SETCUEBANNER,FALSE,reinterpret_cast<LPARAM>(L"Cari judul, tema, kata atau rujukan\u2026"));
        SetWindowSubclass(search,searchProc,SEARCH,reinterpret_cast<DWORD_PTR>(this));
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
        reset=button(L"&Reset",RESET);
        count=ui(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,COUNT);
        items=ui(L"LISTBOX",L"",LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL|WS_TABSTOP,ITEMS,WS_EX_CLIENTEDGE);
        prev=button(L"\u2039  &Sebelum",PREV);next=button(L"&Berikut  \u203a",NEXT);
        title=ui(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,TITLE);
        refLabel=ui(L"STATIC",L"Rujukan",SS_LEFT|SS_CENTERIMAGE|SS_NOPREFIX);
        ref=ui(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,REFS);
        constexpr std::array<const wchar_t*,3> headings{L"Konteks historis",L"Eksegesis  /  Apa yang disampaikan teks?",L"Hermeneutika  /  Bagaimana menerapkannya?"};
        for(size_t j=0;j<panes.size();++j) {
            captions[j]=ui(L"STATIC",headings[j],SS_LEFT|SS_NOPREFIX);
            panes[j]=ui(L"EDIT",L"",ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,HISTORY+static_cast<UINT>(j),WS_EX_CLIENTEDGE);
        }
        status=ui(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,STATUS);
        open=button(L"Buka &ayat",IDOK,true);close=button(L"&Tutup",IDCANCEL);source=button(L"Su&mber",SOURCE);
        built=true;
        filter();
        return search;
    }
    void arrange(int width,int height) override {
        const int m=px(12),g=px(7),bar=px(28),inside=width-2*m;
        const int gw=px(105),tw=px(123),rw=px(65),sw=inside-g*3-gw-tw-rw;
        const int top=px(50);
        place(intro,m,m,inside,px(34));
        place(search,m,top,sw,bar);
        place(gospel,m+sw+g,top,gw,px(190));
        place(theme,m+sw+gw+2*g,top,tw,px(250));
        place(reset,width-m-rw,top,rw,bar);
        const int y=top+bar+g,aside=std::clamp(inside/3,px(181),px(293)),right=m+aside+g;
        const int rightW=width-m-right,buttons=height-m-bar,half=(aside-g)/2;
        place(count,m,y,aside,px(22));place(items,m,y+px(22),aside,buttons-y-px(22)-g);
        place(prev,m,buttons,half,bar);place(next,m+half+g,buttons,aside-half-g,bar);
        if(!headline||headlineDpi!=dpi) {
            auto titleFont=CreateFontW(-MulDiv(14,dpi,72),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
            if(titleFont) {SendMessageW(title,WM_SETFONT,reinterpret_cast<WPARAM>(titleFont),TRUE);
                      if(headline) DeleteObject(headline);
                      headline=titleFont;headlineDpi=dpi;}
        }
        place(title,right,y,rightW,px(54));
        const int refY=y+px(54),refLabelW=px(58);
        place(refLabel,right,refY,refLabelW,bar);
        place(ref,right+refLabelW,refY,rightW-refLabelW,px(198));
        const int notesY=refY+bar+g,ending=buttons-px(32),total=ending-notesY;
        int roll=notesY;
        for(size_t i=0;i<panes.size();++i) {
            const int block=i==2?ending-roll:total/3,label=px(20);
            place(captions[i],right,roll,rightW,label);
            place(panes[i],right,roll+label,rightW,block-label-g);
            roll+=block;
        }
        place(status,right,ending,rightW,px(30));
        const int closeW=px(93),sourceW=px(80);
        place(open,right,buttons,rightW-closeW-sourceW-g*2,bar);
        place(source,width-m-closeW-sourceW-g,buttons,sourceW,bar);
        place(close,width-m-closeW,buttons,closeW,bar);
    }
    bool action(UINT id,UINT notification) override {
        if(!built) return false;
        if(id==SEARCH&&notification==EN_CHANGE) filter();
        else if((id==GOSPEL||id==THEME)&&notification==CBN_SELCHANGE) filter();
        else if(id==ITEMS&&notification==LBN_SELCHANGE) showSelection();
        else if(id==REFS&&notification==CBN_SELCHANGE) readAction();
        else if(notification==BN_CLICKED) {
            if(id==IDOK) {if(opening<data.verses.size()) finish(IDOK);}
            else if(id==SOURCE) MessageBoxW(dialog,
                L"Rujukan utama: Injil Matius, Markus, Lukas, dan Yohanes. Ayat dibuka di edisi yang sedang aktif.\r\n\r\n"
                L"AYT (Alkitab Yang Terbuka): Yayasan Lembaga SABDA. Lihat data\\NOTICES.txt untuk lisensi dan sumber penerbit.\r\n\r\n"
                L"Catatan historis, eksegesis, dan hermeneutika disusun sebagai bahan studi editorial, bukan teks Alkitab atau tafsir resmi SABDA. "
                L"Kumpulan ini memuat pilihan perumpamaan dan beberapa kiasan pendek, bukan daftar baku.",
                L"Sumber Perumpamaan Yesus",MB_OK|MB_ICONINFORMATION);
            else if(id==RESET) {
                SendMessageW(gospel,CB_SETCURSEL,0,0);SendMessageW(theme,CB_SETCURSEL,0,0);
                SetWindowTextW(search,L"");filter();SetFocus(search);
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
    ParablesDialog(HINSTANCE app,HWND owner,const bible::Data& source,std::wstring label,size_t last)
       :ReadingDialog(app,owner,L"Perumpamaan Yesus",914,658),data(source),edition(std::move(label)),remembered(last) {}
    ~ParablesDialog() override {if(headline) DeleteObject(headline);}
    size_t rememberedIndex() const {return remembered;}
};
