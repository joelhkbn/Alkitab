#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <objbase.h>
#include <richedit.h>
#include <algorithm>
#include <array>
#include <cwctype>
#include <filesystem>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>
#include "clipboard_format.hpp"
#include "bulk_references.hpp"
#include "cross_refs.hpp"
#include "edition_compare.hpp"
#include "pericope_headings.hpp"
#include "reader.hpp"
#include "reader_shortcuts.hpp"
#include "result_layout.hpp"
#include "verse_lists.hpp"
#include "verse_notes.hpp"
#include "verse_card_model.hpp"
#include "verse_card_render.hpp"
#include "atlas_map.hpp"
#include "atlas_art.hpp"
#include "atlas_raster.hpp"
#include "parables.hpp"
#include "parables_art.hpp"
#include "bible_study.hpp"

namespace fs = std::filesystem;

namespace {
constexpr UINT ID_EDITION=1001, ID_OLD=1002, ID_NEW=1003, ID_BOOK=1004, ID_CHAPTER=1005;
constexpr UINT ID_PREV_CH=1006, ID_NEXT_CH=1007, ID_READ=1008, ID_QUERY=1009;
constexpr UINT ID_SCOPE=1010, ID_FIND=1011, ID_PREV_RESULT=1012, ID_NEXT_RESULT=1013;
constexpr UINT ID_FIND_ALL=1014, ID_RESULTS=1015, ID_STATUS=1016, ID_SOURCE=1017;
constexpr UINT ID_CLOSE_RESULTS=1018, ID_GO_RESULT=1019, ID_ABOUT=1020, ID_QUIT=1021;
constexpr UINT ID_TOOLS=1100, ID_BOOKMARK_ADD=1110, ID_BOOKMARK_REMOVE=1111, ID_BOOKMARK_TOGGLE=1112;
constexpr UINT ID_RECENT_MENU=1120, ID_RECENT_CLEAR=1130, ID_READ_MODE=1140, ID_BOOKMARK_BASE=1200, ID_RECENT_BASE=1300;
constexpr UINT ID_PERICOPES=1141;
constexpr UINT ID_VERSE_NOTE=1150, ID_VERSE_LISTS=1151, ID_EDITION_COMPARE=1152;
constexpr UINT ID_RELATED=1153, ID_BULK_REFS=1154;
constexpr UINT ID_VERSE_CARD=1155, ID_GUIDE=1156, ID_ATLAS=1157, ID_PARABLES=1158, ID_DICTIONARY=1159, ID_COMMENTARY=1160;
constexpr size_t MAX_BOOKMARKS=30, MAX_RECENT=10;
constexpr COLORREF paper=RGB(255,253,246), shell=RGB(237,234,225), navy=RGB(9,53,127),
                   cobalt=RGB(21,77,166), textColor=RGB(32,36,47), focusGold=RGB(251,234,183);
constexpr size_t npos=std::numeric_limits<size_t>::max();
const std::array<const wchar_t*,9> toolNames{L"Kitab",L"Cari",L"Salin",L"Penanda",L"Riwayat",L"A−",L"A+",L"Kartu Ayat",L"Perumpamaan"};
const std::array<const wchar_t*,9> toolTips{L"Pilih kitab",L"Cari ayat (Ctrl+K)",L"Salin ayat + referensi (Ctrl+C)",
    L"Daftar penanda (Ctrl+Shift+D)",L"Bacaan sebelumnya",L"Perkecil huruf (Ctrl+−)",L"Perbesar huruf (Ctrl++)",
    L"Buat Kartu Ayat (Ctrl+Shift+G)",L"Perumpamaan Yesus (Ctrl+Shift+P)"};

struct Edition { const wchar_t* file; const wchar_t* label; const wchar_t* display; const wchar_t* credit; bool demo; };
constexpr Edition editions[]={
    {L"ayt.tsv",L"AYT",L"AYT · Alkitab Yang Terbuka",L"AYT · Alkitab Yang Terbuka / Yayasan Lembaga SABDA. Lihat pemberitahuan lisensi di folder data.",false},
    {L"ags.tsv",L"AGS",L"AGS · PB (draf)",L"AGS · Alkitab Gratis untuk Semua. Perjanjian Baru (draf) · CC BY-SA 4.0. Lihat sumber dan atribusi di folder data.",false},
    {L"web.tsv",L"WEB",L"WEB · World English Bible",L"WEB · World English Bible (bahasa Inggris). Lihat pemberitahuan sumber di folder data.",false},
    {L"tl.tsv",L"TL",L"TL · Terjemahan Lama",L"TL · Terjemahan Lama. Lihat pemberitahuan sumber di folder data.",false},
    {L"sample.tsv",L"DEMO",L"Demo · bukan teks Alkitab",L"Mode demo: teks uji, bukan teks Alkitab.",true}
};
struct Chapter { int number=0; std::vector<size_t> indexes; };
struct Book { std::wstring name; bool newer=false; std::vector<Chapter> chapters; };
struct Position { int book=-1; int chapter=-1; int verse=0; };
struct Mark { Position at; std::wstring title; };
struct Span { LONG start, end; size_t index; LONG leading; };
struct Ref { bool valid=false; int book=-1; int chapter=0; int first=0; int last=0; int lastChapter=0; };
struct BookmarkLock {
    HANDLE mutex=CreateMutexW(nullptr,FALSE,L"Local\\AlkitabKlasik.Penanda.v1");
    bool held=false;
    explicit BookmarkLock(DWORD waitMs=400) {
        if(mutex) { const DWORD rc=WaitForSingleObject(mutex,waitMs); held=rc==WAIT_OBJECT_0||rc==WAIT_ABANDONED; }
    }
    BookmarkLock(const BookmarkLock&)=delete;
    BookmarkLock& operator=(const BookmarkLock&)=delete;
    ~BookmarkLock() { if(held) ReleaseMutex(mutex); if(mutex) CloseHandle(mutex); }
};

std::wstring trim(std::wstring s) {
    size_t a=0,b=s.size();
    while(a<b&&std::iswspace(s[a])) ++a;
    while(b>a&&std::iswspace(s[b-1])) --b;
    return s.substr(a,b-a);
}
std::wstring compact(const std::wstring& s) {
    std::wstring ret;
    for(auto ch: s) if(std::iswalnum(ch)) ret.push_back(static_cast<wchar_t>(std::towlower(ch)));
    return ret;
}
bool samePosition(const Position& a,const Position& b) {
    return a.book==b.book&&a.chapter==b.chapter&&a.verse==b.verse;
}
bool storedKey(std::wstring_view s) {
    return !s.empty()&&s.size()<=100&&std::all_of(s.begin(),s.end(),[](wchar_t c){
        return (c>=L'a'&&c<=L'z')||(c>=L'0'&&c<=L'9');
    });
}
bool recentResetId(std::wstring_view value) {
    if(value.size()!=38||value.front()!=L'{'||value.back()!=L'}') return false;
    for(size_t i=1;i+1<value.size();++i) {
        const wchar_t c=value[i];
        if(i==9||i==14||i==19||i==24) { if(c!=L'-') return false; }
        else if(!((c>=L'0'&&c<=L'9')||(c>=L'a'&&c<=L'f')||(c>=L'A'&&c<=L'F'))) return false;
    }
    return true;
}
bool storedNumber(std::wstring_view s,int& out) {
    if(s.empty()||s.size()>3) return false;
    out=0;
    for(wchar_t c:s) {
        if(c<L'0'||c>L'9') return false;
        out=out*10+static_cast<int>(c-L'0');
    }
    return true;
}
fs::path iniPath() {
    DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",nullptr,0);
    if(n==0 || n>32768) return {};
    std::wstring base(n,L'\0');
    DWORD written=GetEnvironmentVariableW(L"LOCALAPPDATA",base.data(),n);
    if(written==0||written>=n) return {};
    base.resize(written);
    return fs::path(base)/L"AlkitabKlasik"/L"settings.ini";
}
std::wstring iniRead(const fs::path& path,const wchar_t* key,const wchar_t* fallback=L"") {
    if(path.empty()) return fallback;
    wchar_t buf[512]{};
    GetPrivateProfileStringW(L"reader",key,fallback,buf,512,path.c_str());
    return buf;
}
UINT windowDpi(HWND w) {
    using FN=UINT (WINAPI*)(HWND);
    auto fn=reinterpret_cast<FN>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow"));
    const auto value=fn?fn(w):96u;
    return std::clamp(value,96u,480u);
}
void applyDpiAwareness() {
    using FN=BOOL (WINAPI*)(HANDLE);
    auto fn=reinterpret_cast<FN>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetProcessDpiAwarenessContext"));
    if(fn) {
        // If a manifest already selected a DPI context this call may be denied; leave that context alone.
        fn(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-4)));
    } else SetProcessDPIAware();
}
RECT workArea(HMONITOR monitor) {
    MONITORINFO info{};
    info.cbSize=sizeof(info);
    if(monitor&&GetMonitorInfoW(monitor,&info)) return info.rcWork;
    RECT fallback{0,0,1080,690};
    SystemParametersInfoW(SPI_GETWORKAREA,0,&fallback,0);
    return fallback;
}
int areaSpan(LONG start,LONG end,int fallback) {
    const auto span=static_cast<long long>(end)-start;
    return span>0?static_cast<int>(std::min(span,32767LL)):fallback;
}
int areaOrigin(LONG wanted,LONG start,LONG end,int extent) {
    const long long lo=start, hi=std::max(lo,static_cast<long long>(end)-extent);
    return static_cast<int>(std::clamp(static_cast<long long>(wanted),lo,hi));
}
void solid(HDC dc,RECT rect,COLORREF color) {
    SetDCBrushColor(dc,color);
    FillRect(dc,&rect,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}
void line(HDC dc,int x,int y,int x2,int y2,COLORREF color) {
    auto pen=SelectObject(dc,GetStockObject(DC_PEN));
    SetDCPenColor(dc,color);
    MoveToEx(dc,x,y,nullptr); LineTo(dc,x2,y2); SelectObject(dc,pen);
}
void shape(HDC dc,POINT* pts,int n,COLORREF fill,COLORREF outline) {
    auto pen=SelectObject(dc,GetStockObject(DC_PEN));
    auto brush=SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCPenColor(dc,outline); SetDCBrushColor(dc,fill);
    Polygon(dc,pts,n); SelectObject(dc,brush); SelectObject(dc,pen);
}
void drawGlyph(HDC dc,int icon,int x,int y,int w) {
    int mode=SaveDC(dc);
    SetMapMode(dc,MM_ANISOTROPIC);
    SetWindowExtEx(dc,24,24,nullptr); SetViewportExtEx(dc,w,w,nullptr); SetViewportOrgEx(dc,x,y,nullptr);
    const COLORREF ink=RGB(23,35,68), ivory=RGB(255,246,216), gold=RGB(250,205,94), red=RGB(208,54,54);
    if(icon==0||icon==3) {
        POINT pages[]={{3,5},{10,4},{12,6},{20,4},{21,5},{21,18},{15,18},{12,20},{8,18},{3,18}};
        shape(dc,pages,10,ivory,ink);
        line(dc,12,7,12,19,ink);
        line(dc,5,9,10,9,RGB(132,122,99)); line(dc,5,12,10,12,RGB(132,122,99));
        if(icon==3) {
            POINT ribbon[]={{15,4},{20,4},{20,15},{17,13},{15,15}};
            shape(dc,ribbon,5,red,ink);
        } else {
            line(dc,15,9,19,9,RGB(132,122,99)); line(dc,15,12,19,12,RGB(132,122,99));
        }
    } else if(icon==1||icon==4) {
        auto pen=SelectObject(dc,GetStockObject(DC_PEN));
        auto brush=SelectObject(dc,GetStockObject(DC_BRUSH));
        SetDCPenColor(dc,ink); SetDCBrushColor(dc,icon==1?RGB(174,224,248):gold);
        Ellipse(dc,4,3,icon==1?17:20,icon==1?16:19);
        SelectObject(dc,brush); SelectObject(dc,pen);
        if(icon==1) {
            line(dc,15,14,21,20,ink); line(dc,16,14,22,20,gold); line(dc,16,15,22,21,gold);
            line(dc,7,9,8,6,RGB(255,255,255)); line(dc,8,6,11,5,RGB(255,255,255));
        } else {
            line(dc,12,6,12,11,ink); line(dc,12,11,16,13,ink);
            line(dc,2,10,5,10,ivory); line(dc,2,10,2,6,ivory);
        }
    } else if(icon==2) {
        POINT back[]={{4,4},{14,4},{18,8},{18,17},{4,17}};
        POINT front[]={{8,7},{17,7},{21,11},{21,21},{8,21}};
        shape(dc,back,5,RGB(154,189,244),ink); shape(dc,front,5,ivory,ink);
        line(dc,11,12,18,12,RGB(128,141,175)); line(dc,11,15,18,15,RGB(128,141,175));
        line(dc,11,18,17,18,RGB(128,141,175));
    } else {
        POINT letter[]={{3,19},{8,5},{11,5},{16,19},{13,19},{12,16},{7,16},{6,19}};
        shape(dc,letter,8,gold,ink);
        POINT hole[]={{8,13},{9,8},{11,13}};
        shape(dc,hole,3,ink,ink);
        line(dc,16,10,23,10,ivory); line(dc,16,11,23,11,ivory);
        if(icon==6) { line(dc,19,7,19,15,ivory); line(dc,20,7,20,15,ivory); }
    }
    RestoreDC(dc,mode);
}

// Native modal panels inherit the reader's owner, font scale and keyboard navigation.
class ReadingDialog {
public:
    ReadingDialog(HINSTANCE app,HWND parent,const wchar_t* caption,int width,int height)
        : instance(app),owner(parent),dialogTitle(caption),preferredWidth(width),preferredHeight(height) {}
    ReadingDialog(const ReadingDialog&)=delete;
    ReadingDialog& operator=(const ReadingDialog&)=delete;
    virtual ~ReadingDialog() { if(font) DeleteObject(font); }
    INT_PTR run() {
        struct alignas(DWORD) Blank { DLGTEMPLATE dlg; WORD menu,cls,caption; } layout{};
        layout.dlg.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|WS_THICKFRAME|DS_MODALFRAME;
        layout.dlg.dwExtendedStyle=WS_EX_CONTROLPARENT;
        layout.dlg.cx=220; layout.dlg.cy=160;
        return DialogBoxIndirectParamW(instance,&layout.dlg,owner,dispatch,reinterpret_cast<LPARAM>(this));
    }
protected:
    HINSTANCE instance;
    HWND owner,dialog=nullptr;
    UINT dpi=96;
    HWND ui(const wchar_t* cls,const wchar_t* text,DWORD style,UINT id=0,DWORD ex=0) {
        HWND h=CreateWindowExW(ex,cls,text,style|WS_CHILD|WS_VISIBLE,0,0,1,1,dialog,
            reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)),instance,nullptr);
        if(h&&font) SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);
        return h;
    }
    HWND button(const wchar_t* title,UINT id,bool defaultButton=false) {
        return ui(L"BUTTON",title,WS_TABSTOP|(defaultButton?BS_DEFPUSHBUTTON:BS_PUSHBUTTON),id);
    }
    void place(HWND h,int x,int y,int w,int ht) {
        if(h) MoveWindow(h,x,y,std::max(1,w),std::max(1,ht),TRUE);
    }
    int px(int size) const { return MulDiv(size,static_cast<int>(dpi),96); }
    void finish(INT_PTR result) { EndDialog(dialog,result); }
    static std::wstring textOf(HWND h,int limit) {
        if(!h) return {};
        int count=std::min(GetWindowTextLengthW(h),limit);
        if(count<=0) return {};
        std::wstring text(static_cast<size_t>(count)+1,L'\0');
        int actual=GetWindowTextW(h,text.data(),count+1);
        text.resize(static_cast<size_t>(std::max(0,actual)));
        return text;
    }
    static std::wstring windowsLines(std::wstring_view text) {
        std::wstring result;
        result.reserve(text.size());
        for(size_t i=0;i<text.size();++i) {
            if(text[i]==L'\r'||text[i]==L'\n') {
                if(text[i]==L'\r'&&i+1<text.size()&&text[i+1]==L'\n') ++i;
                result+=L"\r\n";
            } else result+=text[i];
        }
        return result;
    }
    virtual LONG initialLeft(const RECT& anchor,int width) const {
        return anchor.left+(anchor.right-anchor.left-width)/2;
    }
    virtual int minimumWidth() const { return 355; }
    virtual int minimumHeight() const { return 300; }
    virtual HWND controls()=0;
    virtual void arrange(int width,int height)=0;
    virtual bool action(UINT id,UINT notification)=0;
private:
    const wchar_t* dialogTitle;
    int preferredWidth,preferredHeight;
    HFONT font=nullptr;
    bool ready=false;
    static BOOL CALLBACK childFont(HWND h,LPARAM font) {
        SendMessageW(h,WM_SETFONT,static_cast<WPARAM>(font),TRUE);
        return TRUE;
    }
    void resetFont() {
        HFONT next=CreateFontW(-MulDiv(9,dpi,72),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        if(!next) return;
        EnumChildWindows(dialog,childFont,reinterpret_cast<LPARAM>(next));
        if(font) DeleteObject(font);
        font=next;
    }
    void arrangeClient() {
        RECT rc{};
        if(ready&&GetClientRect(dialog,&rc)&&rc.right>0&&rc.bottom>0)
            arrange(static_cast<int>(rc.right),static_cast<int>(rc.bottom));
    }
    static INT_PTR CALLBACK dispatch(HWND hwnd,UINT msg,WPARAM w,LPARAM l) {
        if(msg==WM_INITDIALOG) {
            auto self=reinterpret_cast<ReadingDialog*>(l);
            if(!self) return FALSE;
            self->dialog=hwnd;
            SetWindowLongPtrW(hwnd,DWLP_USER,reinterpret_cast<LONG_PTR>(self));
            self->dpi=windowDpi(self->owner);
            SetWindowTextW(hwnd,self->dialogTitle);
            self->resetFont();
            HWND initial=self->controls();
            self->ready=true;
            RECT area=workArea(MonitorFromWindow(self->owner,MONITOR_DEFAULTTONEAREST)),anchor=area;
            GetWindowRect(self->owner,&anchor);
            const int width=std::min(self->px(self->preferredWidth),areaSpan(area.left,area.right,640));
            const int height=std::min(self->px(self->preferredHeight),areaSpan(area.top,area.bottom,440));
            const auto wantedX=self->initialLeft(anchor,width);
            const auto wantedY=anchor.top+(anchor.bottom-anchor.top-height)/2;
            SetWindowPos(hwnd,nullptr,areaOrigin(wantedX,area.left,area.right,width),
                areaOrigin(wantedY,area.top,area.bottom,height),width,height,SWP_NOZORDER|SWP_NOACTIVATE);
            self->arrangeClient();
            if(initial) { SetFocus(initial); return FALSE; }
            return TRUE;
        }
        auto self=reinterpret_cast<ReadingDialog*>(GetWindowLongPtrW(hwnd,DWLP_USER));
        if(!self) return FALSE;
        if(msg==WM_SIZE) { self->arrangeClient(); return TRUE; }
        if(msg==WM_GETMINMAXINFO&&l) {
            const RECT area=workArea(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST));
            auto info=reinterpret_cast<MINMAXINFO*>(l);
            info->ptMinTrackSize.x=std::min(self->px(self->minimumWidth()),areaSpan(area.left,area.right,640));
            info->ptMinTrackSize.y=std::min(self->px(self->minimumHeight()),areaSpan(area.top,area.bottom,440));
            return TRUE;
        }
        if(msg==WM_DPICHANGED&&l) {
            self->dpi=std::clamp(static_cast<UINT>(HIWORD(w)),96u,480u);
            self->resetFont();
            auto r=reinterpret_cast<const RECT*>(l);
            const RECT area=workArea(MonitorFromRect(r,MONITOR_DEFAULTTONEAREST));
            const int width=std::min(areaSpan(r->left,r->right,1),areaSpan(area.left,area.right,640));
            const int height=std::min(areaSpan(r->top,r->bottom,1),areaSpan(area.top,area.bottom,440));
            SetWindowPos(hwnd,nullptr,areaOrigin(r->left,area.left,area.right,width),
                areaOrigin(r->top,area.top,area.bottom,height),width,height,SWP_NOZORDER|SWP_NOACTIVATE);
            self->arrangeClient();
            return TRUE;
        }
        if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(w)==IDCANCEL)) { self->finish(IDCANCEL); return TRUE; }
        if(msg==WM_COMMAND&&self->action(LOWORD(w),HIWORD(w))) return TRUE;
        return FALSE;
    }
};

bool prepareUserData(const fs::path& file) {
    if(file.empty()||file.parent_path().empty()) return false;
    std::error_code ec;
    fs::create_directories(file.parent_path(),ec);
    return !ec;
}

const wchar_t* noteProblem(bible::VerseNotesStatus code) {
    switch(code) {
        case bible::VerseNotesStatus::Malformed: return L"Berkas catatan tidak bisa dibaca. Data lama tidak diubah.";
        case bible::VerseNotesStatus::IoError: return L"Catatan tidak bisa disimpan ke folder aplikasi.";
        case bible::VerseNotesStatus::Busy: return L"Catatan sedang dipakai. Coba lagi.";
        case bible::VerseNotesStatus::Invalid: return L"Rujukan atau isi catatan tidak valid.";
        case bible::VerseNotesStatus::Limit: return L"Batas catatan tercapai (250 catatan, 4.096 karakter per catatan).";
        case bible::VerseNotesStatus::Conflict: return L"Catatan berubah di jendela lain. Buka ulang sebelum menyimpan.";
        case bible::VerseNotesStatus::Ok: return L"";
    }
    return L"Catatan tidak bisa disimpan.";
}

class VerseNoteDialog final : public ReadingDialog {
public:
    VerseNoteDialog(HINSTANCE app,HWND owner,fs::path path,bible::VerseNoteKey key,std::wstring label,
                    std::wstring excerpt,std::optional<std::wstring> existing)
        : ReadingDialog(app,owner,L"Catatan Ayat",555,375),file(std::move(path)),ref(std::move(key)),
          reference(std::move(label)),preview(std::move(excerpt)),original(std::move(existing)) {}
    std::wstring outcome;
private:
    fs::path file;
    bible::VerseNoteKey ref;
    std::wstring reference,preview;
    std::optional<std::wstring> original;
    HWND headline=nullptr,excerpt=nullptr,input=nullptr,feedback=nullptr,remove=nullptr,saveNote=nullptr,cancel=nullptr;
    constexpr static UINT ID_NOTE_TEXT=2100,ID_NOTE_DELETE=2101;
    HWND controls() override {
        headline=ui(L"STATIC",reference.c_str(),SS_LEFTNOWORDWRAP|SS_NOPREFIX);
        excerpt=ui(L"STATIC",preview.c_str(),SS_LEFT|SS_NOPREFIX);
        const std::wstring value=original?windowsLines(*original):L"";
        input=ui(L"EDIT",value.c_str(),WS_TABSTOP|WS_VSCROLL|ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN,
            ID_NOTE_TEXT,WS_EX_CLIENTEDGE);
        SendMessageW(input,EM_SETLIMITTEXT,static_cast<WPARAM>(bible::max_verse_note_units),0);
        feedback=ui(L"STATIC",L"Tersimpan lokal untuk ayat dan edisi ini.",SS_LEFT|SS_NOPREFIX);
        remove=button(L"Hapus",ID_NOTE_DELETE);
        EnableWindow(remove,original.has_value());
        saveNote=button(L"Simpan",IDOK,true);
        cancel=button(L"Batal",IDCANCEL);
        SendMessageW(dialog,DM_SETDEFID,IDOK,0);
        return input;
    }
    void arrange(int w,int h) override {
        const int m=px(12), footer=h-px(38),notice=footer-px(42);
        place(headline,m,m,w-2*m,px(23));
        place(excerpt,m,px(38),w-2*m,px(39));
        place(input,m,px(81),w-2*m,notice-px(86));
        place(feedback,m,notice,w-2*m,px(40));
        place(remove,m,footer,px(78),px(27));
        place(saveNote,w-m-px(167),footer,px(83),px(27));
        place(cancel,w-m-px(76),footer,px(76),px(27));
    }
    bool action(UINT id,UINT notification) override {
        if(notification!=BN_CLICKED||(id!=IDOK&&id!=ID_NOTE_DELETE)) return false;
        std::wstring value=id==ID_NOTE_DELETE?L"":textOf(input,static_cast<int>(2*bible::max_verse_note_units));
        if((!original&&value.empty())||(original&&value==windowsLines(*original))) {
            outcome=L"Catatan tidak berubah."; finish(IDOK); return true;
        }
        if(value.size()>bible::max_verse_note_units) {
            SetWindowTextW(feedback,L"Catatan melebihi batas 4.096 karakter."); return true;
        }
        if(value.empty()&&original&&MessageBoxW(dialog,
            L"Hapus catatan pribadi untuk rujukan ini?",L"Hapus catatan",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES) return true;
        if(!prepareUserData(file)) {
            SetWindowTextW(feedback,L"Folder catatan tidak bisa dibuat."); return true;
        }
        std::optional<std::wstring_view> expected;
        if(original) expected=*original;
        const auto saved=bible::write_verse_note(file,ref,value,expected);
        if(saved!=bible::VerseNotesStatus::Ok) { SetWindowTextW(feedback,noteProblem(saved)); return true; }
        outcome=(value.empty()?L"Catatan dihapus: ":L"Catatan disimpan: ")+reference;
        finish(IDOK); return true;
    }
};

class EditionCompareDialog final : public ReadingDialog {
public:
    EditionCompareDialog(HINSTANCE app,HWND owner,std::wstring title,std::wstring body)
        : ReadingDialog(app,owner,L"Bandingkan Edisi",655,475),reference(std::move(title)),comparison(std::move(body)) {}
private:
    std::wstring reference,comparison;
    HWND headline=nullptr,read=nullptr,close=nullptr;
    HWND controls() override {
        headline=ui(L"STATIC",reference.c_str(),SS_LEFT|SS_NOPREFIX);
        read=ui(L"EDIT",L"",WS_TABSTOP|WS_VSCROLL|ES_READONLY|ES_MULTILINE|ES_AUTOVSCROLL,
            2120,WS_EX_CLIENTEDGE);
        SendMessageW(read,EM_SETLIMITTEXT,220000,0);
        const std::wstring text=windowsLines(comparison);
        SetWindowTextW(read,text.c_str());
        SendMessageW(read,EM_SETSEL,0,0);
        close=button(L"Tutup",IDCANCEL,true);
        SendMessageW(dialog,DM_SETDEFID,IDCANCEL,0);
        return read;
    }
    void arrange(int w,int h) override {
        const int m=px(12),footer=h-px(38);
        place(headline,m,m,w-2*m,px(39));
        place(read,m,px(50),w-2*m,footer-px(56));
        place(close,w-m-px(83),footer,px(83),px(27));
    }
    bool action(UINT,UINT) override { return false; }
};

std::wstring entryLabel(const bible::verse_lists::Entry& entry) {
    return entry.book+L" "+std::to_wstring(entry.chapter)+L":"+std::to_wstring(entry.verse)+L" ("+entry.edition+L")";
}
bool sameListEntry(const bible::verse_lists::Entry& a,const bible::verse_lists::Entry& b) {
    return a.edition==b.edition&&a.chapter==b.chapter&&a.verse==b.verse&&
        bible::detail::book_key(a.book)==bible::detail::book_key(b.book);
}

#include "study_refs_dialog.hpp"
#include "verse_card_dialog.hpp"
#include "atlas_dialog.hpp"
#include "parables_dialog.hpp"
#include "bible_study_dialog.hpp"

class VerseListsDialog final : public ReadingDialog {
public:
    using Entry=bible::verse_lists::Entry;
    VerseListsDialog(HINSTANCE app,HWND owner,fs::path path,std::optional<Entry> current)
        : ReadingDialog(app,owner,L"Daftar Ayat",665,456),file(std::move(path)),currentRef(std::move(current)) {}
    std::optional<Entry> opening;
    std::wstring outcome;
private:
    constexpr static UINT ID_LIST_NAMES=2130,ID_LIST_REFERENCES=2131,ID_LIST_NAME=2132,ID_LIST_CREATE=2133;
    constexpr static UINT ID_LIST_ADD=2134,ID_LIST_OPEN=2135,ID_LIST_REMOVE=2136;
    constexpr static UINT ID_LIST_RENAME=2137,ID_LIST_DELETE=2138,ID_LIST_UP=2139,ID_LIST_DOWN=2140;
    fs::path file;
    std::optional<Entry> currentRef;
    bible::verse_lists::Store store;
    HWND current=nullptr,listsLabel=nullptr,itemsLabel=nullptr,lists=nullptr,refs=nullptr,nameLabel=nullptr,name=nullptr;
    HWND create=nullptr,rename=nullptr,deleteList=nullptr,up=nullptr,down=nullptr;
    HWND add=nullptr,open=nullptr,remove=nullptr,close=nullptr,feedback=nullptr;
    bool readable=false;
    void feedbackText(const std::wstring& s) { SetWindowTextW(feedback,s.c_str()); }
    const bible::verse_lists::Collection* selectedList() const {
        const LRESULT index=SendMessageW(lists,LB_GETCURSEL,0,0);
        if(index<0||static_cast<size_t>(index)>=store.collections.size()) return nullptr;
        return &store.collections[static_cast<size_t>(index)];
    }
    std::optional<Entry> selectedRef() const {
        const auto* collection=selectedList();
        const LRESULT index=SendMessageW(refs,LB_GETCURSEL,0,0);
        if(!collection||index<0||static_cast<size_t>(index)>=collection->entries.size()) return std::nullopt;
        return collection->entries[static_cast<size_t>(index)];
    }
    void enableActions() {
        EnableWindow(create,readable);
        EnableWindow(name,readable);
        const auto* list=selectedList();
        EnableWindow(add,readable&&list&&currentRef.has_value());
        EnableWindow(rename,readable&&list);
        EnableWindow(deleteList,readable&&list);
        const bool has=selectedRef().has_value();
        EnableWindow(open,has);
        EnableWindow(remove,readable&&has);
        const LRESULT row=SendMessageW(refs,LB_GETCURSEL,0,0);
        EnableWindow(up,readable&&has&&row>0);
        EnableWindow(down,readable&&has&&list&&row>=0&&static_cast<size_t>(row)+1<list->entries.size());
    }
    void showEntries(int selected=0) {
        SendMessageW(refs,LB_RESETCONTENT,0,0);
        if(const auto* c=selectedList()) {
            for(const auto& e:c->entries) {
                const std::wstring item=entryLabel(e);
                SendMessageW(refs,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(item.c_str()));
            }
            if(!c->entries.empty()) SendMessageW(refs,LB_SETCURSEL,
                std::clamp(selected,0,static_cast<int>(c->entries.size())-1),0);
        }
        enableActions();
    }
    void showLists(std::wstring_view preferred={},int selected=0) {
        SendMessageW(lists,LB_RESETCONTENT,0,0);
        int index=0;
        const auto* c=preferred.empty()?nullptr:store.find(preferred);
        if(c) index=static_cast<int>(c-store.collections.data());
        for(const auto& entry:store.collections)
            SendMessageW(lists,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(entry.name.c_str()));
        if(!store.collections.empty()) SendMessageW(lists,LB_SETCURSEL,index,0);
        showEntries(selected);
    }
    bool loadForEdit(bible::verse_lists::Store& copy) {
        if(!readable||!copy.load(file)) {
            feedbackText(L"Daftar ayat tidak bisa dibaca. Data lama tidak diubah.");
            return false;
        }
        return true;
    }
    bool save(bible::verse_lists::Store& copy,std::wstring_view selected,int entryIndex,const std::wstring& status) {
        if(!prepareUserData(file)||!copy.save(file)) {
            feedbackText(L"Daftar gagal disimpan atau berubah di jendela lain. Tidak ada data yang ditimpa.");
            return false;
        }
        store=std::move(copy);
        showLists(selected,entryIndex);
        outcome=status; feedbackText(status);
        return true;
    }
    HWND controls() override {
        const std::wstring label=currentRef?L"Ayat aktif: "+entryLabel(*currentRef):L"Ayat aktif belum dipilih; daftar masih bisa dibuka.";
        current=ui(L"STATIC",label.c_str(),SS_LEFT|SS_NOPREFIX);
        listsLabel=ui(L"STATIC",L"Daftar tersimpan",SS_LEFT);
        itemsLabel=ui(L"STATIC",L"Ayat dalam daftar",SS_LEFT);
        lists=ui(L"LISTBOX",L"",WS_TABSTOP|WS_VSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,ID_LIST_NAMES,WS_EX_CLIENTEDGE);
        refs=ui(L"LISTBOX",L"",WS_TABSTOP|WS_VSCROLL|WS_HSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,
            ID_LIST_REFERENCES,WS_EX_CLIENTEDGE);
        SendMessageW(refs,LB_SETHORIZONTALEXTENT,px(700),0);
        nameLabel=ui(L"STATIC",L"Nama daftar:",SS_LEFT|SS_CENTERIMAGE);
        name=ui(L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL,ID_LIST_NAME,WS_EX_CLIENTEDGE);
        SendMessageW(name,EM_SETLIMITTEXT,static_cast<WPARAM>(bible::verse_lists::max_name),0);
        SendMessageW(name,EM_SETCUEBANNER,FALSE,reinterpret_cast<LPARAM>(L"Nama untuk buat atau ganti nama daftar"));
        create=button(L"Buat daftar",ID_LIST_CREATE);
        rename=button(L"Ganti nama",ID_LIST_RENAME);
        deleteList=button(L"Hapus daftar",ID_LIST_DELETE);
        up=button(L"Naik",ID_LIST_UP);
        down=button(L"Turun",ID_LIST_DOWN);
        add=button(L"Tambah ayat",ID_LIST_ADD);
        open=button(L"Buka ayat",ID_LIST_OPEN,true);
        remove=button(L"Hapus ayat",ID_LIST_REMOVE);
        feedback=ui(L"STATIC",L"",SS_LEFT|SS_NOPREFIX);
        close=button(L"Tutup",IDCANCEL);
        SendMessageW(dialog,DM_SETDEFID,ID_LIST_OPEN,0);
        readable=store.load(file);
        showLists();
        if(!readable) feedbackText(L"Daftar tidak bisa dibaca. Data lama tidak diubah.");
        else if(store.collections.empty()) feedbackText(L"Buat daftar, misalnya Bahan khotbah atau Ibadah Minggu.");
        else feedbackText(L"Daftar tersimpan lokal. Klik dua kali pada ayat untuk membuka.");
        return store.collections.empty()&&readable?name:lists;
    }
    void arrange(int w,int h) override {
        const int m=px(12),gap=px(7), listW=std::clamp(w/3,px(100),px(198)), detailX=m+listW+gap;
        const int row1=h-px(150),row2=h-px(120),row3=h-px(90),footer=h-px(40);
        place(current,m,m,w-2*m,px(25));
        place(listsLabel,m,px(40),listW,px(19));
        place(itemsLabel,detailX,px(40),w-detailX-m,px(19));
        place(lists,m,px(61),listW,row1-px(67));
        place(refs,detailX,px(61),w-detailX-m,row1-px(67));
        place(nameLabel,m,row1,px(77),px(25));
        place(name,m+px(80),row1,w-2*m-px(183),px(25));
        place(create,w-m-px(96),row1,px(96),px(25));
        place(rename,m,row2,px(91),px(25));
        place(deleteList,m+px(98),row2,px(96),px(25));
        place(up,m+px(201),row2,px(43),px(25));
        place(down,m+px(251),row2,px(52),px(25));
        place(add,m,row3,px(101),px(27));
        place(open,m+px(108),row3,px(84),px(27));
        place(remove,m+px(199),row3,px(95),px(27));
        place(feedback,m,footer-px(5),w-2*m-px(90),px(37));
        place(close,w-m-px(82),footer,px(82),px(28));
    }
    bool action(UINT id,UINT notification) override {
        if(id==ID_LIST_NAMES&&notification==LBN_SELCHANGE) { showEntries(); return true; }
        if(id==ID_LIST_REFERENCES&&notification==LBN_SELCHANGE) { enableActions(); return true; }
        if((id==ID_LIST_OPEN&&notification==BN_CLICKED)||(id==ID_LIST_REFERENCES&&notification==LBN_DBLCLK)) {
            opening=selectedRef();
            if(opening) finish(ID_LIST_OPEN);
            else feedbackText(L"Pilih satu ayat dari daftar dulu.");
            return true;
        }
        if(notification!=BN_CLICKED||(id!=ID_LIST_CREATE&&id!=ID_LIST_ADD&&id!=ID_LIST_REMOVE&&
            id!=ID_LIST_RENAME&&id!=ID_LIST_DELETE&&id!=ID_LIST_UP&&id!=ID_LIST_DOWN)) return false;
        if(id==ID_LIST_CREATE) {
            const std::wstring proposed=trim(textOf(name,static_cast<int>(bible::verse_lists::max_name)));
            if(proposed.empty()) { feedbackText(L"Isi nama daftar dulu."); SetFocus(name); return true; }
            bible::verse_lists::Store copy;
            if(!loadForEdit(copy)) return true;
            if(!copy.add_collection(proposed)) {
                feedbackText(L"Nama sudah ada, tidak valid, atau batas 24 daftar tercapai."); return true;
            }
            const std::wstring added=copy.collections.back().name;
            if(save(copy,added,0,L"Daftar dibuat: "+added)) SetWindowTextW(name,L"");
            return true;
        }
        const auto* selected=selectedList();
        if(!selected) { feedbackText(L"Pilih atau buat daftar terlebih dahulu."); return true; }
        const std::wstring title=selected->name;
        if(id==ID_LIST_RENAME) {
            const std::wstring proposed=trim(textOf(name,static_cast<int>(bible::verse_lists::max_name)));
            if(proposed.empty()) { feedbackText(L"Isi nama baru untuk daftar yang dipilih."); SetFocus(name); return true; }
            bible::verse_lists::Store copy;
            if(!loadForEdit(copy)) return true;
            if(!copy.rename_collection(title,proposed)) {
                feedbackText(L"Nama baru sudah dipakai, tidak valid, atau daftar sudah berubah."); return true;
            }
            const auto* renamed=copy.find(proposed);
            if(renamed) {
                const std::wstring newName=renamed->name;
                const int index=static_cast<int>(SendMessageW(refs,LB_GETCURSEL,0,0));
                if(save(copy,newName,index,L"Nama daftar diubah: "+newName)) SetWindowTextW(name,L"");
            }
            return true;
        }
        if(id==ID_LIST_DELETE) {
            const std::vector<Entry> snapshot=selected->entries;
            const std::wstring message=L"Hapus daftar “"+title+L"” beserta "+std::to_wstring(snapshot.size())+
                L" ayat yang tersimpan di dalam daftar ini?\r\n\r\nDaftar lain, teks Alkitab, catatan, dan penanda tidak diubah.";
            if(MessageBoxW(dialog,message.c_str(),L"Hapus daftar ayat",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES) return true;
            bible::verse_lists::Store copy;
            if(!loadForEdit(copy)) return true;
            const auto* fresh=copy.find(title);
            if(!fresh||fresh->entries.size()!=snapshot.size()||
               !std::equal(snapshot.cbegin(),snapshot.cend(),fresh->entries.cbegin(),sameListEntry)) {
                feedbackText(L"Daftar berubah sejak konfirmasi dibuka. Tidak ada data yang dihapus."); return true;
            }
            if(copy.remove_collection(title)) save(copy,L"",0,L"Daftar dihapus: "+title);
            return true;
        }
        if(id==ID_LIST_ADD) {
            if(!currentRef) { feedbackText(L"Buka ayat yang ingin ditambahkan di pembaca."); return true; }
            bible::verse_lists::Store copy;
            if(!loadForEdit(copy)) return true;
            if(!copy.add_entry(title,*currentRef)) {
                feedbackText(L"Ayat sudah ada, daftar berubah, atau batas 120 ayat tercapai."); return true;
            }
            const auto* updated=copy.find(title);
            if(updated) save(copy,title,static_cast<int>(updated->entries.size())-1,L"Ayat ditambahkan: "+entryLabel(*currentRef));
            return true;
        }
        const auto removing=selectedRef();
        if(!removing) { feedbackText(L"Pilih ayat yang ingin dihapus dari daftar."); return true; }
        if(id==ID_LIST_REMOVE) {
            const std::wstring message=L"Hapus "+entryLabel(*removing)+L" dari daftar “"+title+L"”?";
            if(MessageBoxW(dialog,message.c_str(),L"Hapus ayat dari daftar",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES) return true;
        }
        bible::verse_lists::Store copy;
        if(!loadForEdit(copy)) return true;
        const auto* fresh=copy.find(title);
        if(!fresh) { feedbackText(L"Daftar sudah berubah. Buka ulang Daftar Ayat."); return true; }
        const auto it=std::find_if(fresh->entries.cbegin(),fresh->entries.cend(),
            [&](const Entry& other){return sameListEntry(*removing,other);});
        if(it==fresh->entries.cend()) { feedbackText(L"Ayat sudah tidak ada di daftar ini."); return true; }
        const size_t index=static_cast<size_t>(it-fresh->entries.cbegin());
        if(id==ID_LIST_UP||id==ID_LIST_DOWN) {
            const int moved=static_cast<int>(index)+(id==ID_LIST_UP?-1:1);
            if(moved<0||moved>=static_cast<int>(fresh->entries.size())) {
                feedbackText(L"Ayat sudah berada di batas daftar."); return true;
            }
            if(copy.move_entry(title,index,static_cast<size_t>(moved)))
                save(copy,title,moved,L"Urutan ayat diperbarui.");
            return true;
        }
        if(copy.remove_entry(title,index)) save(copy,title,static_cast<int>(index),L"Ayat dihapus dari daftar.");
        return true;
    }
};

#include "startup_guide.hpp"
#include "verse_card_icon.inl"
#include "parables_icon.inl"

class Reader {
public:
    HWND window=nullptr;
    explicit Reader(HINSTANCE inst): instance(inst), settings(iniPath()) {}
    ~Reader() {
        for(HICON i: icons) if(i) DestroyIcon(i);
        if(ui) DeleteObject(ui);
        if(heading) DeleteObject(heading);
        if(readFont) DeleteObject(readFont);
        if(bgBrush) DeleteObject(bgBrush);
        if(statusBrush) DeleteObject(statusBrush);
        if(paperBrush) DeleteObject(paperBrush);
        if(richModule) FreeLibrary(richModule);
    }
    static LRESULT CALLBACK dispatch(HWND hwnd,UINT msg,WPARAM w,LPARAM l) {
        Reader* app=reinterpret_cast<Reader*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if(msg==WM_NCCREATE) {
            auto cs=reinterpret_cast<CREATESTRUCTW*>(l);
            app=static_cast<Reader*>(cs->lpCreateParams);
            app->window=hwnd;
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(app));
        }
        return app?app->on(msg,w,l):DefWindowProcW(hwnd,msg,w,l);
    }
    void guide(bool onStartup) {
        const bool hidden=iniRead(settings,L"hideGuide")==L"1";
        if(onStartup&&hidden) return;
        const HWND before=GetFocus();
        const bool next=showStartupGuide(instance,window,hidden);
        focusIfUseful(before);
        if(hidden==next) return;
        std::error_code ec;
        if(!settings.empty()) fs::create_directories(settings.parent_path(),ec);
        if(settings.empty()||ec||!WritePrivateProfileStringW(L"reader",L"hideGuide",next?L"1":L"0",settings.c_str()))
            setStatus(L"Pilihan panduan belum tersimpan. Aplikasi tetap bisa digunakan.");
    }
    bool key(const MSG& msg) {
        if(msg.message!=WM_KEYDOWN || (msg.hwnd!=window && !IsChild(window,msg.hwnd))) return false;
        bool ctrl=(GetKeyState(VK_CONTROL)&0x8000)!=0;
        bool shift=(GetKeyState(VK_SHIFT)&0x8000)!=0;
        const bool alt=(GetKeyState(VK_MENU)&0x8000)!=0;
        const bool repeat=(static_cast<ULONG_PTR>(msg.lParam)&(static_cast<ULONG_PTR>(1)<<30))!=0;
        switch(bible::reader_menu_shortcut(static_cast<unsigned>(msg.wParam),ctrl,shift,alt,repeat)) {
            case bible::MenuShortcut::IgnoreRepeat: return true;
            case bible::MenuShortcut::ToggleBookmark: changeBookmark(ID_BOOKMARK_TOGGLE); return true;
            case bible::MenuShortcut::OpenBookmarks: bookmarks(); return true;
            case bible::MenuShortcut::OpenRecent: recentMenu(); return true;
            case bible::MenuShortcut::None: break;
        }
        if(ctrl&&shift&&!alt&&msg.wParam=='M') { if(!repeat) openAtlas(); return true; }
        if(ctrl&&shift&&!alt&&msg.wParam=='P') { if(!repeat) openParables(); return true; }
        if(ctrl&&shift&&!alt&&msg.wParam=='G') { if(!repeat) verseCard(); return true; }
        if(ctrl&&msg.wParam=='K') { focusFind(); return true; }
        if(ctrl&&msg.wParam=='C'&&GetFocus()!=query) { copy(); return true; }
        if(ctrl&&(msg.wParam==VK_OEM_PLUS||msg.wParam==VK_ADD)) { fontChange(1); return true; }
        if(ctrl&&(msg.wParam==VK_OEM_MINUS||msg.wParam==VK_SUBTRACT)) { fontChange(-1); return true; }
        if(msg.wParam==VK_F3) { if(matches.empty()) find(false); else moveMatch(shift?-1:1); return true; }
        if(msg.wParam==VK_ESCAPE&&showingResults) { resultView(false); SetFocus(reader); return true; }
        if(msg.wParam==VK_RETURN&&GetFocus()==query) { find(false); return true; }
        if(msg.wParam==VK_RETURN&&GetFocus()==results) { openResult(); return true; }
        return false;
    }
private:
    HINSTANCE instance;
    fs::path settings;
    fs::path dataDir;
    HMODULE richModule=nullptr;
    HFONT ui=nullptr, heading=nullptr, readFont=nullptr;
    HBRUSH bgBrush=nullptr,statusBrush=nullptr,paperBrush=nullptr;
    HWND edition=nullptr,editionLabel=nullptr,oldBooks=nullptr,newBooks=nullptr,booksBox=nullptr,chaptersBox=nullptr;
    HWND booksLabel=nullptr,chaptersLabel=nullptr,passage=nullptr,reader=nullptr,prevChapter=nullptr,nextChapter=nullptr;
    HWND searchLabel=nullptr,query=nullptr,scope=nullptr,searchButton=nullptr,findPrevious=nullptr,findNext=nullptr,searchAll=nullptr;
    HWND results=nullptr,openResultButton=nullptr,closeResults=nullptr,status=nullptr,source=nullptr,tooltips=nullptr;
    std::array<HWND,9> buttons{};
    std::array<HICON,7> icons{};
    HWND readModeToggle=nullptr;
    HMENU viewMenu=nullptr;
    const Edition* active=nullptr;
    std::vector<const Edition*> available;
    bible::Data data;
    bible::cross_refs::Index crossReferences;
    bible::PericopeHeadings pericopes;
    std::vector<Book> books;
    std::vector<std::pair<int,int>> locations;
    std::vector<int> visibleBooks;
    std::vector<Span> spans;
    std::vector<size_t> matches;
    std::vector<Mark> marks;
    std::vector<Mark> recent;
    std::vector<Mark> recentPending;
    std::wstring recentReset;
    std::vector<Position> history;
    Position at;
    size_t currentMatch=0;
    int matchScope=0, matchBook=-1, matchChapter=-1;
    int selectedUntil=0;
    int textPt=13;
    UINT dpi=96;
    bool rich=false,showNew=false,showingResults=false,syncing=false,searchHadAction=false,marksWritable=false,recentWritable=false;
    bool endSessionHandled=false;
    bool readingOnly=false;
    bool showPericopes=true,pericopesTried=false;

    int px(int n) const { return MulDiv(n,static_cast<int>(dpi),96); }
    HWND child(const wchar_t* cls,const wchar_t* title,DWORD style,UINT id=0,DWORD ex=0) {
        return CreateWindowExW(ex,cls,title,style|WS_CHILD|WS_VISIBLE,0,0,1,1,window,
            reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)),instance,nullptr);
    }
    void resize(HWND h,int x,int y,int w,int ht) {
        if(h) MoveWindow(h,x,y,std::max(1,w),std::max(1,ht),TRUE);
    }
    void setStatus(const std::wstring& s) {
        if(status) SetWindowTextW(status,s.c_str());
    }
    void focusIfUseful(HWND target) const {
        if(!target||GetForegroundWindow()!=window) return;
        if((target==window||IsChild(window,target))&&IsWindowVisible(target)&&IsWindowEnabled(target)) SetFocus(target);
    }
    void showControl(HWND control,bool visible) const {
        if(control&&(((GetWindowLongPtrW(control,GWL_STYLE)&WS_VISIBLE)!=0)!=visible))
            ShowWindow(control,visible?SW_SHOWNA:SW_HIDE);
    }
    void setReadingMode(bool on) {
        if(readingOnly==on) return;
        const int anchor=firstVisibleVerse();
        const HWND focused=GetFocus();
        const std::array<HWND,6> navigation{booksLabel,oldBooks,newBooks,booksBox,chaptersLabel,chaptersBox};
        const bool hadNavigationFocus=std::find(navigation.cbegin(),navigation.cend(),focused)!=navigation.cend();
        readingOnly=on;
        for(HWND control:navigation) showControl(control,!on);
        SendMessageW(readModeToggle,BM_SETCHECK,on?BST_CHECKED:BST_UNCHECKED,0);
        if(viewMenu) CheckMenuItem(viewMenu,ID_READ_MODE,MF_BYCOMMAND|(on?MF_CHECKED:MF_UNCHECKED));
        layout();
        // Width changes reflow the paragraph. Keep its first visible verse without resetting text or selection.
        scrollToVerse(anchor);
        if(on&&hadNavigationFocus) focusIfUseful(showingResults?results:reader);
        if(active&&!showingResults) setStatus(on?L"Mode Baca aktif. Panel Kitab dan Pasal disembunyikan.":
            L"Mode Baca nonaktif. Panel Kitab dan Pasal ditampilkan.");
    }
    const Chapter* currentChapter() const {
        if(at.book<0||at.book>=static_cast<int>(books.size())) return nullptr;
        const auto& b=books[at.book];
        if(at.chapter<0||at.chapter>=static_cast<int>(b.chapters.size())) return nullptr;
        return &b.chapters[at.chapter];
    }
    std::wstring headingText() const {
        auto c=currentChapter();
        return c ? books[at.book].name+L" "+std::to_wstring(c->number) : L"Belum ada teks";
    }
    LRESULT on(UINT msg,WPARAM w,LPARAM l) {
        switch(msg) {
            case WM_CREATE: return setup()?0:-1;
            case WM_SIZE: if(booksBox) layout(); return 0;
            case WM_DPICHANGED: {
                dpi=std::clamp(static_cast<UINT>(HIWORD(w)),96u,480u);
                auto r=reinterpret_cast<const RECT*>(l);
                if(r) {
                    const RECT area=workArea(MonitorFromRect(r,MONITOR_DEFAULTTONEAREST));
                    const int width=std::min(areaSpan(r->left,r->right,1),areaSpan(area.left,area.right,1080));
                    const int height=std::min(areaSpan(r->top,r->bottom,1),areaSpan(area.top,area.bottom,690));
                    SetWindowPos(window,nullptr,areaOrigin(r->left,area.left,area.right,width),
                        areaOrigin(r->top,area.top,area.bottom,height),width,height,SWP_NOACTIVATE|SWP_NOZORDER);
                }
                makeFonts(); makeIcons(); layout(); return 0;
            }
            case WM_GETMINMAXINFO: {
                auto info=reinterpret_cast<MINMAXINFO*>(l);
                const RECT area=workArea(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST));
                info->ptMinTrackSize.x=std::min(px(695),areaSpan(area.left,area.right,1080));
                info->ptMinTrackSize.y=std::min(px(420),areaSpan(area.top,area.bottom,690));
                return 0;
            }
            case WM_COMMAND: command(LOWORD(w),HIWORD(w)); return 0;
            case WM_CTLCOLORSTATIC: {
                auto dc=reinterpret_cast<HDC>(w);
                HWND target=reinterpret_cast<HWND>(l);
                if(target==status||target==source) {
                    SetTextColor(dc,RGB(255,255,255)); SetBkColor(dc,navy);
                    return reinterpret_cast<LRESULT>(statusBrush);
                }
                if(target==reader||target==passage) {
                    SetTextColor(dc,textColor); SetBkColor(dc,paper);
                    return reinterpret_cast<LRESULT>(paperBrush);
                }
                SetTextColor(dc,textColor); SetBkColor(dc,shell);
                return reinterpret_cast<LRESULT>(bgBrush);
            }
            case WM_CTLCOLOREDIT: case WM_CTLCOLORLISTBOX: {
                auto dc=reinterpret_cast<HDC>(w);
                SetTextColor(dc,textColor); SetBkColor(dc,paper);
                return reinterpret_cast<LRESULT>(paperBrush);
            }
            case WM_DRAWITEM: {
                auto d=reinterpret_cast<DRAWITEMSTRUCT*>(l);
                if(d&&d->CtlID>=ID_TOOLS&&d->CtlID<ID_TOOLS+buttons.size()) {
                    drawButton(*d,static_cast<int>(d->CtlID-ID_TOOLS)); return TRUE;
                }
                if(d&&(d->CtlID==ID_PREV_CH||d->CtlID==ID_NEXT_CH||
                       d->CtlID==ID_PREV_RESULT||d->CtlID==ID_NEXT_RESULT)) {
                    drawArrow(*d,d->CtlID==ID_PREV_CH||d->CtlID==ID_PREV_RESULT);
                    return TRUE;
                }
                break;
            }
            case WM_PAINT: paint(); return 0;
            case WM_QUERYENDSESSION:
                endSessionHandled=false;
                return TRUE;
            case WM_ENDSESSION:
                if(w&&!endSessionHandled) {
                    // Give Windows a prompt response: checkpoint small local state, with no modal dialog.
                    endSessionHandled=flushRecent(100);
                    save();
                }
                return 0;
            case WM_CLOSE:
                if(!flushRecent()&&IsWindowVisible(window)) {
                    const int choice=MessageBoxW(window,
                        L"Perubahan riwayat terbaru belum bisa disimpan. Keluar tanpa menyimpan perubahan riwayat ini?",
                        L"Riwayat belum tersimpan",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2);
                    if(choice!=IDYES) return 0;
                }
                save(); DestroyWindow(window); return 0;
            case WM_DESTROY: PostQuitMessage(0); return 0;
            case WM_NCDESTROY: {
                auto old=window;
                SetWindowLongPtrW(old,GWLP_USERDATA,0);
                window=nullptr;
                return DefWindowProcW(old,msg,w,l);
            }
        }
        return DefWindowProcW(window,msg,w,l);
    }
    bool setup() {
        dpi=windowDpi(window);
        bgBrush=CreateSolidBrush(shell); statusBrush=CreateSolidBrush(navy); paperBrush=CreateSolidBrush(paper);
        richModule=LoadLibraryExW(L"Msftedit.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        HMENU menu=CreateMenu(), file=CreatePopupMenu(), view=CreatePopupMenu(), bahan=CreatePopupMenu(), help=CreatePopupMenu();
        viewMenu=view;
        AppendMenuW(file,MF_STRING,ID_TOOLS+2,L"Salin ayat\tCtrl+C");
        AppendMenuW(file,MF_SEPARATOR,0,nullptr); AppendMenuW(file,MF_STRING,ID_QUIT,L"Keluar");
        AppendMenuW(view,MF_STRING,ID_TOOLS+1,L"Cari ayat\tCtrl+K");
        AppendMenuW(view,MF_STRING,ID_TOOLS+3,L"Daftar penanda\tCtrl+Shift+D");
        AppendMenuW(view,MF_STRING,ID_BOOKMARK_TOGGLE,L"Tandai atau lepas penanda bacaan\tCtrl+D");
        AppendMenuW(view,MF_STRING,ID_TOOLS+4,L"Kembali ke bacaan sebelumnya");
        AppendMenuW(view,MF_STRING,ID_RECENT_MENU,L"Daftar bacaan terbaru\tCtrl+H");
        AppendMenuW(view,MF_SEPARATOR,0,nullptr);
        AppendMenuW(view,MF_STRING|MF_UNCHECKED,ID_READ_MODE,L"Mode Baca");
        AppendMenuW(view,MF_STRING|MF_GRAYED|MF_CHECKED,ID_PERICOPES,L"Judul perikop AYT");
        AppendMenuW(view,MF_STRING,ID_TOOLS+5,L"Perkecil huruf");
        AppendMenuW(view,MF_STRING,ID_TOOLS+6,L"Perbesar huruf");
        AppendMenuW(bahan,MF_STRING,ID_VERSE_NOTE,L"Catatan Ayat…");
        AppendMenuW(bahan,MF_STRING,ID_VERSE_LISTS,L"Daftar Ayat…");
        AppendMenuW(bahan,MF_STRING,ID_EDITION_COMPARE,L"Bandingkan Edisi…");
        AppendMenuW(bahan,MF_SEPARATOR,0,nullptr);
        AppendMenuW(bahan,MF_STRING,ID_RELATED,L"Ayat Terkait…");
        AppendMenuW(bahan,MF_STRING,ID_BULK_REFS,L"Kumpulkan Rujukan…");
        AppendMenuW(bahan,MF_STRING,ID_VERSE_CARD,L"Buat Kartu Ayat...\tCtrl+Shift+G");
        AppendMenuW(bahan,MF_STRING,ID_ATLAS,L"&Peta Alkitab...\tCtrl+Shift+M");
        AppendMenuW(bahan,MF_STRING,ID_PARABLES,L"Peru&mpamaan Yesus...\tCtrl+Shift+P");
        AppendMenuW(bahan,MF_STRING,ID_DICTIONARY,L"&Kamus Alkitab...");
        AppendMenuW(bahan,MF_STRING,ID_COMMENTARY,L"&Tafsiran Alkitab...");
        AppendMenuW(help,MF_STRING,ID_GUIDE,L"&Panduan cepat...");
        AppendMenuW(help,MF_SEPARATOR,0,nullptr);
        AppendMenuW(help,MF_STRING,ID_ABOUT,L"Tentang & sumber teks");
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(file),L"&Alkitab");
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(view),L"&Tampilan");
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(bahan),L"&Bahan");
        AppendMenuW(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(help),L"&Info");
        SetMenu(window,menu);
        tooltips=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,
                                  CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,window,nullptr,instance,nullptr);
        for(size_t i=0;i<buttons.size();++i) {
            buttons[i]=child(L"BUTTON",toolNames[i],WS_TABSTOP|BS_OWNERDRAW,ID_TOOLS+static_cast<UINT>(i));
            tip(buttons[i],toolTips[i]);
        }
        readModeToggle=child(L"BUTTON",L"Mode Baca",BS_AUTOCHECKBOX|WS_TABSTOP,ID_READ_MODE);
        tip(readModeToggle,L"Tampilkan atau sembunyikan panel Kitab dan Pasal");
        editionLabel=child(L"STATIC",L"Edisi",SS_LEFT);
        edition=child(L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_HASSTRINGS|WS_VSCROLL|WS_TABSTOP,ID_EDITION);
        booksLabel=child(L"STATIC",L"Kitab",SS_LEFT);
        oldBooks=child(L"BUTTON",L"Lama",BS_AUTORADIOBUTTON|WS_GROUP|WS_TABSTOP,ID_OLD);
        newBooks=child(L"BUTTON",L"Baru",BS_AUTORADIOBUTTON|WS_TABSTOP,ID_NEW);
        booksBox=child(L"LISTBOX",L"",LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL|WS_TABSTOP|WS_GROUP,ID_BOOK,WS_EX_CLIENTEDGE);
        chaptersLabel=child(L"STATIC",L"Pasal",SS_LEFT);
        chaptersBox=child(L"LISTBOX",L"",LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL|WS_TABSTOP,ID_CHAPTER,WS_EX_CLIENTEDGE);
        passage=child(L"STATIC",L"",SS_LEFTNOWORDWRAP|SS_CENTERIMAGE,0,WS_EX_CLIENTEDGE);
        prevChapter=child(L"BUTTON",L"Pasal sebelumnya",WS_TABSTOP|BS_OWNERDRAW,ID_PREV_CH);
        nextChapter=child(L"BUTTON",L"Pasal berikutnya",WS_TABSTOP|BS_OWNERDRAW,ID_NEXT_CH);
        tip(prevChapter,L"Pasal sebelumnya"); tip(nextChapter,L"Pasal berikutnya");
        const DWORD readStyle=ES_MULTILINE|ES_READONLY|ES_NOHIDESEL|WS_VSCROLL|WS_TABSTOP;
        if(richModule) {
            reader=child(L"RICHEDIT50W",L"",readStyle,ID_READ,WS_EX_CLIENTEDGE);
            rich=reader!=nullptr;
        }
        if(!reader) reader=child(L"EDIT",L"",readStyle,ID_READ,WS_EX_CLIENTEDGE);
        results=child(L"LISTBOX",L"",LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL|WS_HSCROLL|WS_TABSTOP,ID_RESULTS,WS_EX_CLIENTEDGE);
        openResultButton=child(L"BUTTON",L"Buka ayat",WS_TABSTOP,ID_GO_RESULT);
        closeResults=child(L"BUTTON",L"Tutup",WS_TABSTOP,ID_CLOSE_RESULTS);
        searchLabel=child(L"STATIC",L"Cari:",SS_LEFT|SS_CENTERIMAGE);
        query=child(L"EDIT",L"",ES_AUTOHSCROLL|WS_TABSTOP,ID_QUERY,WS_EX_CLIENTEDGE);
        SendMessageW(query,EM_SETLIMITTEXT,280,0);
        SendMessageW(query,EM_SETCUEBANNER,FALSE,reinterpret_cast<LPARAM>(L"Contoh: Yoh 1:5 atau kasih"));
        scope=child(L"COMBOBOX",L"",CBS_DROPDOWNLIST|CBS_HASSTRINGS|WS_TABSTOP,ID_SCOPE);
        for(const wchar_t* opt:{L"Semua kitab",L"Kitab ini",L"Pasal ini"})
            SendMessageW(scope,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(opt));
        SendMessageW(scope,CB_SETCURSEL,0,0);
        searchButton=child(L"BUTTON",L"Cari",WS_TABSTOP,ID_FIND);
        findPrevious=child(L"BUTTON",L"Hasil sebelumnya",WS_TABSTOP|BS_OWNERDRAW,ID_PREV_RESULT);
        findNext=child(L"BUTTON",L"Hasil berikutnya",WS_TABSTOP|BS_OWNERDRAW,ID_NEXT_RESULT);
        searchAll=child(L"BUTTON",L"Cari Semua",WS_TABSTOP,ID_FIND_ALL);
        tip(findPrevious,L"Hasil sebelumnya (Shift+F3)"); tip(findNext,L"Hasil berikutnya (F3)");
        status=child(L"STATIC",L"",SS_LEFTNOWORDWRAP|SS_CENTERIMAGE,ID_STATUS);
        source=child(L"STATIC",L"",SS_RIGHT|SS_CENTERIMAGE,ID_SOURCE);
        if(!reader||!booksBox||!chaptersBox||!edition||!query||!status||!results) return false;
        if(!SetWindowSubclass(reader,cardReaderProc,ID_VERSE_CARD,reinterpret_cast<DWORD_PTR>(this))) return false;
        if(rich) {
            SendMessageW(reader,EM_SETBKGNDCOLOR,0,paper);
            SendMessageW(reader,EM_EXLIMITTEXT,0,2000000);
        }
        if(!settings.empty()) textPt=std::clamp(static_cast<int>(GetPrivateProfileIntW(L"reader",L"font",13,settings.c_str())),10,28);
        makeFonts(); makeIcons(); layout();
        locateData();
        initEditions();
        resultView(false);
        return true;
    }
    void tip(HWND h,const wchar_t* label) {
        if(!h||!tooltips) return;
        TOOLINFOW t{}; t.cbSize=sizeof(t); t.uFlags=TTF_IDISHWND|TTF_SUBCLASS; t.hwnd=window;
        t.uId=reinterpret_cast<UINT_PTR>(h); t.lpszText=const_cast<LPWSTR>(label);
        SendMessageW(tooltips,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&t));
    }
    void makeFonts() {
        HFONT old=ui,oldHead=heading,oldBody=readFont;
        ui=CreateFontW(-MulDiv(9,dpi,72),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        heading=CreateFontW(-MulDiv(10,dpi,72),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        readFont=CreateFontW(-MulDiv(textPt,dpi,72),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        for(HWND h:{readModeToggle,edition,editionLabel,oldBooks,newBooks,booksBox,chaptersBox,prevChapter,nextChapter,searchLabel,query,scope,
                   searchButton,findPrevious,findNext,searchAll,results,openResultButton,closeResults,status,source})
            if(h) SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(ui),TRUE);
        for(HWND h:{booksLabel,chaptersLabel,passage}) if(h) SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(heading),TRUE);
        if(reader) SendMessageW(reader,WM_SETFONT,reinterpret_cast<WPARAM>(readFont),TRUE);
        if(old) DeleteObject(old);
        if(oldHead) DeleteObject(oldHead);
        if(oldBody) DeleteObject(oldBody);
    }
    void makeIcons() {
        // Resource toolbar art is optional: native color glyphs also support single-source development builds.
        constexpr std::array<int,7> iconIds{201,202,203,204,205,206,207};
        for(size_t i=0;i<icons.size();i++) {
            if(icons[i]) DestroyIcon(icons[i]);
            icons[i]=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(iconIds[i]),IMAGE_ICON,px(22),px(22),0));
            if(buttons[i]) InvalidateRect(buttons[i],nullptr,TRUE);
        }
    }
    void drawButton(const DRAWITEMSTRUCT& d,int i) {
        auto dc=d.hDC; auto r=d.rcItem;
        COLORREF bg=(d.itemState&ODS_SELECTED)?RGB(18,53,117):RGB(15,66,149);
        solid(dc,r,bg);
        RECT edge=r; InflateRect(&edge,-px(1),-px(1));
        if(d.itemState&(ODS_SELECTED|ODS_FOCUS)) {
            SetDCBrushColor(dc,RGB(128,175,235));
            FrameRect(dc,&edge,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        }
        int s=px(22);
        int x=(r.left+r.right-s)/2, y=r.top+px(2);
        if(i==8) drawParablesIcon(dc,x,y,s);
        else if(i==7) drawVerseCardIcon(dc,x,y,s);
        else if(icons[i]) DrawIconEx(dc,x,y,icons[i],s,s,0,nullptr,DI_NORMAL);
        else drawGlyph(dc,i,x,y,s);
        RECT tr{r.left+px(2),r.top+px(23),r.right-px(2),r.bottom-px(1)};
        auto old=ui?SelectObject(dc,ui):nullptr;
        SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(255,255,255));
        const int textWidth=tr.right-tr.left;
        const auto* caption=i==8&&textWidth<px(73)?(textWidth>=px(49)?L"Perump.":L"Cerita"):
                            i==7&&textWidth<px(62)?L"Kartu":toolNames[i];
        DrawTextW(dc,caption,-1,&tr,DT_CENTER|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
        if(old) SelectObject(dc,old);
        if(d.itemState&ODS_FOCUS) { InflateRect(&edge,-px(2),-px(2)); DrawFocusRect(dc,&edge); }
    }
    void drawArrow(const DRAWITEMSTRUCT& d,bool previous) {
        RECT box=d.rcItem;
        const bool disabled=(d.itemState&ODS_DISABLED)!=0;
        const bool pressed=(d.itemState&ODS_SELECTED)!=0;
        DrawFrameControl(d.hDC,&box,DFC_BUTTON,
            DFCS_BUTTONPUSH|(disabled?DFCS_INACTIVE:0)|(pressed?DFCS_PUSHED:0));
        const int x=(box.left+box.right)/2+(pressed?px(1):0), y=(box.top+box.bottom)/2+(pressed?px(1):0);
        COLORREF c=GetSysColor(disabled?COLOR_GRAYTEXT:COLOR_BTNTEXT);
        int dir=previous?-1:1, step=px(3), height=px(4);
        line(d.hDC,x-dir*step,y-height,x+dir*step,y,c);
        line(d.hDC,x+dir*step,y,x-dir*step,y+height,c);
        if(d.itemState&ODS_FOCUS) { InflateRect(&box,-px(3),-px(3)); DrawFocusRect(d.hDC,&box); }
    }
    void paint() {
        PAINTSTRUCT p{}; HDC dc=BeginPaint(window,&p);
        RECT r{}; GetClientRect(window,&r);
        solid(dc,r,shell);
        solid(dc,RECT{0,0,r.right,px(45)},cobalt);
        solid(dc,RECT{0,px(24),r.right,px(45)},RGB(15,66,149));
        line(dc,0,0,r.right,0,RGB(103,151,224));
        line(dc,0,px(44),r.right,px(44),RGB(6,41,102));
        solid(dc,RECT{0,r.bottom-px(22),r.right,r.bottom},navy);
        EndPaint(window,&p);
    }
    void layout() {
        RECT rc{}; GetClientRect(window,&rc);
        const int w=static_cast<int>(rc.right),h=static_cast<int>(rc.bottom);
        if(w<=0||h<=0) return; // Minimized; the next nonzero WM_SIZE lays out all panes.
        const int m=px(9),gap=px(6);
        const int bookWidth=std::clamp(w/5,px(128),px(215));
        const int chapterWidth=px(64);
        const int bookX=m;
        const int chapterX=bookX+bookWidth+gap;
        const int readingX=readingOnly?m:chapterX+chapterWidth+gap;
        const int readingWidth=w-readingX-m;
        const bool wrapSearch=w<px(570);
        const int yTop=px(54), topList=px(102), ySearch=h-px(wrapSearch?85:57), topBottom=ySearch-gap;
        const int extra=std::min(px(22),std::max(0,w-2*m-px(485)));
        const int buttonStep=std::min(px(65),std::max(3,(w-2*m-extra)/static_cast<int>(buttons.size())));
        for(size_t i=0;i<buttons.size();++i)
            resize(buttons[i],m+static_cast<int>(i)*buttonStep,px(4),std::min(px(62),buttonStep-2)+(i==8?extra:0),px(36));
        const int editionX=w-px(204), editionLabelX=w-px(246);
        const int modeW=px(93), modeX=editionLabelX-gap-modeW;
        const bool showMode=modeX>=bookX+px(37);
        const HWND previousFocus=GetFocus();
        showControl(readModeToggle,showMode);
        resize(readModeToggle,modeX,yTop,modeW,px(22));
        if(!showMode&&previousFocus==readModeToggle) focusIfUseful(showingResults?results:reader);
        resize(editionLabel,editionLabelX,yTop+px(4),px(38),px(20));
        resize(edition,editionX,yTop,px(196),px(188));
        resize(booksLabel,bookX,yTop,showMode?std::min(px(100),modeX-bookX-px(3)):px(100),px(20));
        resize(oldBooks,bookX,yTop+px(21),px(54),px(22));
        resize(newBooks,bookX+px(57),yTop+px(21),px(54),px(22));
        resize(chaptersLabel,chapterX,yTop+px(26),chapterWidth,px(20));
        resize(booksBox,bookX,topList,bookWidth,topBottom-topList);
        resize(chaptersBox,chapterX,topList,chapterWidth,topBottom-topList);
        const int passageTop=yTop+px(20), passageH=px(24);
        resize(passage,readingX,passageTop,readingWidth-px(62),passageH);
        resize(prevChapter,w-m-px(58),passageTop,px(27),passageH);
        resize(nextChapter,w-m-px(27),passageTop,px(27),passageH);
        resize(reader,readingX,topList,readingWidth,topBottom-topList);
        const auto actions=bible::fit_result_actions(readingWidth,topBottom-topList,dpi);
        const bool showActions=showingResults&&actions.visible;
        const HWND focused=GetFocus();
        resize(results,readingX,topList,readingWidth,showActions?actions.listHeight:topBottom-topList);
        if(showActions) {
            resize(openResultButton,readingX+actions.openX,topList+actions.openY,actions.openWidth,actions.buttonHeight);
            resize(closeResults,readingX+actions.closeX,topList+actions.closeY,actions.closeWidth,actions.buttonHeight);
        }
        for(HWND button:{openResultButton,closeResults}) {
            if(button&&(((GetWindowLongPtrW(button,GWL_STYLE)&WS_VISIBLE)!=0)!=showActions))
                ShowWindow(button,showActions?SW_SHOWNA:SW_HIDE);
        }
        if(showingResults&&!showActions&&(focused==openResultButton||focused==closeResults)) focusIfUseful(results);
        if(rich&&reader) {
            RECT box{}; GetClientRect(reader,&box);
            box.left+=px(13); box.right-=px(14); box.top+=px(8); box.bottom-=px(4);
            SendMessageW(reader,EM_SETRECT,0,reinterpret_cast<LPARAM>(&box));
        }
        const int qX=m+px(45), packed=w-2*m;
        const int allW=wrapSearch?std::min(px(101),std::max(1,packed/4)):px(101);
        const int nextW=wrapSearch?std::min(px(29),std::max(1,packed/11)):px(29);
        const int btnW=wrapSearch?std::min(px(64),std::max(1,packed/6)):px(64);
        const int allX=w-m-allW,nX=allX-gap-nextW,pX=nX-gap-nextW,btnX=pX-gap-btnW;
        const int scopeX=wrapSearch?m:btnX-gap-px(139);
        const int cbW=wrapSearch?btnX-gap-scopeX:px(139);
        const int controlY=ySearch+(wrapSearch?px(28):0);
        resize(searchLabel,m,ySearch,px(41),px(25));
        resize(query,qX,ySearch,wrapSearch?w-m-qX:scopeX-gap-qX,px(25));
        resize(scope,scopeX,controlY,cbW,px(112));
        resize(searchButton,btnX,controlY,btnW,px(25));
        resize(findPrevious,pX,controlY,nextW,px(25));
        resize(findNext,nX,controlY,nextW,px(25));
        resize(searchAll,allX,controlY,allW,px(25));
        const int sourceX=w-px(145);
        resize(status,m,h-px(22),sourceX-m-gap,px(22));
        resize(source,sourceX,h-px(22),px(136),px(22));
        InvalidateRect(window,nullptr,FALSE);
    }
    void locateData() {
        std::wstring path(32768,L'\0');
        DWORD len=GetModuleFileNameW(nullptr,path.data(),static_cast<DWORD>(path.size()));
        if(len==0||len>=path.size()) return;
        path.resize(len);
        // The portable package owns its data. Do not silently read another app's ancestor folder.
        fs::path sibling=fs::path(path).parent_path()/L"data";
        std::error_code ec;
        if(fs::is_directory(sibling,ec)&&!ec) dataDir=std::move(sibling);
    }
    void initEditions() {
        if(!dataDir.empty()) for(const auto& e:editions) {
            std::error_code ec;
            if(fs::is_regular_file(dataDir/e.file,ec)) {
                available.push_back(&e);
                SendMessageW(edition,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(e.display));
            }
        }
        if(available.empty()) {
            setStatus(L"Tidak ada data. Letakkan edisi berizin di folder data di samping aplikasi.");
            SetWindowTextW(reader,L"Data belum tersedia.\r\n\r\nAplikasi tidak mengambil teks dari internet. Salin paket data yang berizin ke folder ‘data’, lalu buka lagi.");
            SetWindowTextW(passage,L"  Belum ada edisi");
            SetWindowTextW(source,L"TANPA DATA");
            EnableWindow(edition,FALSE);
            return;
        }
        std::wstring preferred=iniRead(settings,L"edition",L"AYT");
        int choice=0;
        for(int i=0;i<static_cast<int>(available.size());++i) if(preferred==available[i]->label) { choice=i; break; }
        SendMessageW(edition,CB_SETCURSEL,choice,0);
        if(!switchEdition(choice,true)) {
            SendMessageW(edition,CB_SETCURSEL,static_cast<WPARAM>(-1),0);
            SetWindowTextW(passage,L"  Edisi belum dibuka");
            SetWindowTextW(source,L"TANPA DATA");
            SetWindowTextW(reader,L"Edisi ini gagal dibuka.\r\n\r\nPeriksa berkas dalam folder data atau pilih edisi lain.");
        } else if(preferred!=available[choice]->label&&!available[choice]->demo) {
            setStatus(preferred+L" tidak tersedia dalam paket ini · dibuka "+available[choice]->label);
        }
    }
    static bool isNewBook(const std::wstring& name,bool inherited) {
        static const std::array<const wchar_t*,33> markers={
            L"matius",L"matthew",L"markus",L"mark",L"lukas",L"luke",L"yohanes",L"john",
            L"kisahpararasul",L"acts",L"roma",L"romans",L"1korintus",L"1corinthians",
            L"2korintus",L"2corinthians",L"galatia",L"ephesians",L"efesus",L"filipi",L"philippians",
            L"kolose",L"colossians",L"ibrani",L"hebrews",L"yakobus",L"james",L"yudas",L"jude",
            L"wahyu",L"revelation",L"1petrus",L"1yohanes"};
        const std::wstring s=compact(name);
        return inherited||std::any_of(markers.begin(),markers.end(),[&](const wchar_t* a){return s==a;});
    }
    void index() {
        books.clear(); locations.assign(data.verses.size(),{-1,-1});
        std::map<std::wstring,int> seen;
        std::vector<std::map<int,int>> chapSeen;
        bool newer=false;
        for(size_t i=0;i<data.verses.size();i++) {
            const auto& v=data.verses[i];
            auto [bookIt,inserted]=seen.emplace(v.book,static_cast<int>(books.size()));
            int b=bookIt->second;
            if(inserted) { newer=isNewBook(v.book,newer); books.push_back(Book{v.book,newer,{}}); chapSeen.emplace_back(); }
            auto& cs=books[b].chapters;
            auto [ci,fresh]=chapSeen[b].emplace(v.chapter,static_cast<int>(cs.size()));
            int c=ci->second;
            if(fresh) cs.push_back(Chapter{v.chapter,{}});
            cs[c].indexes.push_back(i);
        }
        for(int b=0;b<static_cast<int>(books.size());++b) {
            auto& cs=books[b].chapters;
            std::sort(cs.begin(),cs.end(),[](const Chapter&a,const Chapter&b){return a.number<b.number;});
            for(int c=0;c<static_cast<int>(cs.size());++c) {
                auto& ids=cs[c].indexes;
                std::stable_sort(ids.begin(),ids.end(),[&](size_t a,size_t b){return data.verses[a].number<data.verses[b].number;});
                for(size_t i:ids) locations[i]={b,c};
            }
        }
    }
    bool switchEdition(int choice,bool restore,bible::Data* prepared=nullptr) {
        if(choice<0||choice>=static_cast<int>(available.size())) return false;
        const Edition* want=available[choice];
        if(want==active&&!restore) return true;
        const std::wstring oldBook=at.book>=0&&at.book<static_cast<int>(books.size())?books[at.book].name:L"";
        const auto oldChapter=currentChapter();
        int chap=oldChapter?oldChapter->number:1, verse=at.verse, topVerse=firstVisibleVerse();
        bible::Data candidate;
        try { candidate=prepared?std::move(*prepared):bible::load(dataDir/want->file); }
        catch(...) { candidate.verses.clear(); }
        if(candidate.verses.empty()||(!want->demo&&candidate.sample)) {
            if(active) {
                auto found=std::find(available.begin(),available.end(),active);
                if(found!=available.end()) SendMessageW(edition,CB_SETCURSEL,found-available.begin(),0);
            }
            setStatus(std::wstring(L"Gagal membuka ")+want->label+L". Data yang sedang dibaca tidak diganti.");
            return false;
        }
        const bool oldHistorySaved=flushRecent();
        data=std::move(candidate); active=want;
        updatePericopeMenu();
        history.clear(); marks.clear();
        searchHadAction=false;
        clearSearchResults(true);
        index();
        readRecent();
        const bool hasOld=std::any_of(books.begin(),books.end(),[](const Book& b){ return !b.newer; });
        const bool hasNew=std::any_of(books.begin(),books.end(),[](const Book& b){ return b.newer; });
        EnableWindow(oldBooks,hasOld);
        EnableWindow(newBooks,hasNew);
        int b=0,c=0;
        std::wstring target=oldBook;
        if(restore&&iniRead(settings,L"edition")==want->label) {
            target=iniRead(settings,L"book");
            if(!settings.empty()) {
                chap=static_cast<int>(GetPrivateProfileIntW(L"reader",L"chapter",1,settings.c_str()));
                verse=static_cast<int>(GetPrivateProfileIntW(L"reader",L"verse",0,settings.c_str()));
                topVerse=static_cast<int>(GetPrivateProfileIntW(L"reader",L"topVerse",0,settings.c_str()));
            }
        }
        int originalChapter=chap;
        bool bookFound=false, chapterFound=false;
        for(int i=0;i<static_cast<int>(books.size());++i) if(books[i].name==target) { b=i; bookFound=true; break; }
        if(bookFound) {
            for(int i=0;i<static_cast<int>(books[b].chapters.size());++i) if(books[b].chapters[i].number==chap) {
                c=i; chapterFound=true; break;
            }
        }
        const int originalVerse=verse;
        const auto& entry=books[b].chapters[c];
        const bool verseFound=verse<=0||std::any_of(entry.indexes.begin(),entry.indexes.end(),
            [&](size_t id){return data.verses[id].number==verse;});
        if(!bookFound||!chapterFound||!verseFound) verse=0;
        at={-1,-1,0}; showNew=books[b].newer;
        resultView(false); rebuildBooks();
        // Reopening a cleared edition is not a new reading. Explicit navigation will add a visit.
        const bool trackStartup=!(restore&&recent.empty()&&!recentReset.empty());
        jump(b,c,verse,0,false,false,trackStartup);
        if(bookFound&&chapterFound) scrollToVerse(topVerse);
        readBookmarks();
        if(active->demo) setStatus(L"Mode demo · bukan teks Alkitab.");
        else if(!target.empty()&&!bookFound)
            setStatus(target+L" tidak tersedia di "+active->label+L" · dibuka "+headingText());
        else if(bookFound&&!chapterFound)
            setStatus(target+L" "+std::to_wstring(originalChapter)+L" tidak tersedia di "+active->label+L" · dibuka "+headingText());
        else if(bookFound&&chapterFound&&!verseFound)
            setStatus(L"Ayat "+std::to_wstring(originalVerse)+L" tidak tersedia di "+active->label+L" · dibuka "+headingText());
        else setStatus(std::wstring(L"Edisi aktif: ")+active->display+L" · "+std::to_wstring(data.verses.size())+L" ayat");
        if(!oldHistorySaved) {
            wchar_t current[640]{};
            GetWindowTextW(status,current,640);
            setStatus(std::wstring(current)+L" · Riwayat edisi sebelumnya gagal disimpan.");
        }
        SetWindowTextW(source,(std::wstring(active->label)+L" · Offline").c_str());
        return true;
    }
    void rebuildBooks() {
        syncing=true;
        visibleBooks.clear();
        SendMessageW(oldBooks,BM_SETCHECK,showNew?BST_UNCHECKED:BST_CHECKED,0);
        SendMessageW(newBooks,BM_SETCHECK,showNew?BST_CHECKED:BST_UNCHECKED,0);
        SendMessageW(booksBox,LB_RESETCONTENT,0,0);
        for(int b=0;b<static_cast<int>(books.size());++b) if(books[b].newer==showNew) {
            visibleBooks.push_back(b);
            SendMessageW(booksBox,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(books[b].name.c_str()));
        }
        syncing=false;
    }
    void rebuildChapters(int book) {
        SendMessageW(chaptersBox,LB_RESETCONTENT,0,0);
        for(const auto& c:books[book].chapters) {
            std::wstring n=std::to_wstring(c.number);
            SendMessageW(chaptersBox,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(n.c_str()));
        }
    }
    void jump(int b,int c,int verse=0,int last=0,bool remember=true,bool fromMatches=false,bool trackRecent=true) {
        if(b<0||b>=static_cast<int>(books.size())||c<0||c>=static_cast<int>(books[b].chapters.size())) return;
        const bool changed=b!=at.book||c!=at.chapter;
        if(changed&&!fromMatches&&!matches.empty()&&
            ((matchScope>=1&&b!=matchBook)||(matchScope>=2&&c!=matchChapter))) {
            clearSearchResults(true);
            searchHadAction=false;
        }
        if(remember&&changed&&at.book>=0&&at.chapter>=0) {
            history.push_back(at); if(history.size()>30) history.erase(history.begin());
        }
        if(showNew!=books[b].newer) { showNew=books[b].newer; rebuildBooks(); }
        auto it=std::find(visibleBooks.begin(),visibleBooks.end(),b);
        syncing=true;
        if(it!=visibleBooks.end()) SendMessageW(booksBox,LB_SETCURSEL,it-visibleBooks.begin(),0);
        if(b!=at.book) rebuildChapters(b);
        SendMessageW(chaptersBox,LB_SETCURSEL,c,0);
        syncing=false;
        at={b,c,verse}; selectedUntil=last;
        resultView(false);
        render();
        if(trackRecent) recordRecent();
        setStatus(headingText()+L" · "+std::to_wstring(books[b].chapters[c].indexes.size())+L" ayat");
    }
    void moveChapter(int delta) {
        if(!currentChapter()) return;
        int b=at.book,c=at.chapter+delta;
        if(c<0) { if(b==0) return; --b; c=static_cast<int>(books[b].chapters.size())-1; }
        else if(c>=static_cast<int>(books[b].chapters.size())) { if(b+1>=static_cast<int>(books.size())) return; ++b; c=0; }
        jump(b,c);
    }
    void resultView(bool yes) {
        showingResults=yes;
        ShowWindow(reader,yes?SW_HIDE:SW_SHOW);
        ShowWindow(results,yes?SW_SHOW:SW_HIDE);
        EnableWindow(prevChapter,!yes&&currentChapter()&&(at.book>0||at.chapter>0));
        EnableWindow(nextChapter,!yes&&currentChapter()&&(at.book+1<static_cast<int>(books.size())||
            at.chapter+1<static_cast<int>(books[at.book].chapters.size())));
        EnableWindow(findPrevious,!matches.empty()); EnableWindow(findNext,!matches.empty());
        const std::wstring name=yes?L"  Hasil pencarian":L"  "+headingText();
        SetWindowTextW(passage,name.c_str());
        layout();
    }
    bool pericopesAvailable() const {
        return active&&std::wstring_view(active->label)==L"AYT"&&pericopes.state==bible::PericopeState::ready;
    }
    void updatePericopeMenu() {
        if(active&&std::wstring_view(active->label)==L"AYT"&&!pericopesTried) {
            pericopesTried=true;
            if(!dataDir.empty()) try { pericopes=bible::load_pericopes(dataDir/L"ayt-headings.tsv"); } catch(...) {}
        }
        if(viewMenu) {
            CheckMenuItem(viewMenu,ID_PERICOPES,MF_BYCOMMAND|(pericopesAvailable()&&showPericopes?MF_CHECKED:MF_UNCHECKED));
            EnableMenuItem(viewMenu,ID_PERICOPES,MF_BYCOMMAND|(pericopesAvailable()?MF_ENABLED:MF_GRAYED));
            DrawMenuBar(window);
        }
    }
    std::pair<size_t,LONG> pointInVerse(LONG offset) const {
        if(spans.empty()) return {npos,0};
        auto found=std::upper_bound(spans.cbegin(),spans.cend(),offset,
            [](LONG p,const Span& verse){return p<verse.leading;});
        if(found!=spans.cbegin()) --found;
        return {found->index,std::clamp(offset-found->start,0L,found->end-found->start)};
    }
    LONG pointFromVerse(const std::pair<size_t,LONG>& point) const {
        const auto found=std::find_if(spans.cbegin(),spans.cend(),[&](const Span& s){return s.index==point.first;});
        return found==spans.cend()?0:found->start+std::clamp(point.second,0L,found->end-found->start);
    }
    void togglePericopes() {
        if(!pericopesAvailable()) {
            setStatus(L"Judul perikop tersedia untuk paket AYT yang memuat data judul."); return;
        }
        const int top=firstVisibleVerse();
        DWORD first=0,last=0;
        SendMessageW(reader,EM_GETSEL,reinterpret_cast<WPARAM>(&first),reinterpret_cast<LPARAM>(&last));
        const auto from=pointInVerse(static_cast<LONG>(first)), to=pointInVerse(static_cast<LONG>(last));
        showPericopes=!showPericopes;
        updatePericopeMenu();
        render();
        SendMessageW(reader,EM_SETSEL,pointFromVerse(from),pointFromVerse(to));
        scrollToVerse(top);
        setStatus(showPericopes?L"Judul perikop AYT ditampilkan.":L"Judul perikop AYT disembunyikan.");
    }
    void render() {
        auto ch=currentChapter();
        if(!ch) return;
        spans.clear();
        std::wstring block;
        const std::wstring_view newline=rich?L"\r":L"\r\n";
        const bool titled=showPericopes&&pericopesAvailable();
        std::vector<std::pair<LONG,LONG>> headingRuns, highlightRuns;
        LONG from=-1;
        for(size_t id:ch->indexes) {
            const auto& v=data.verses[id];
            const LONG beginning=static_cast<LONG>(block.size());
            const auto* headings=titled?bible::pericopes_at(pericopes,v.book,v.chapter,v.number):nullptr;
            if(headings) for(const auto& title:*headings) {
                std::wstring_view lines(title);
                while(!lines.empty()) {
                    const auto next=lines.find(L'\n');
                    auto line=lines.substr(0,next);
                    if(!line.empty()) {
                        const LONG low=static_cast<LONG>(block.size());
                        block+=line;
                        headingRuns.emplace_back(low,static_cast<LONG>(block.size()));
                        block+=newline;
                    }
                    if(next==std::wstring_view::npos) break;
                    lines.remove_prefix(next+1);
                }
            }
            LONG lo=static_cast<LONG>(block.size());
            block+=std::to_wstring(v.number); block+=L"  ";
            for(wchar_t letter:v.text) block+=letter==L'\r'||letter==L'\n'?L' ':letter;
            LONG hi=static_cast<LONG>(block.size());
            spans.push_back(Span{lo,hi,id,beginning});
            if(v.number>=at.verse&&at.verse>0&&v.number<=std::max(at.verse,selectedUntil)) {
                if(from<0) from=lo;
                if(!highlightRuns.empty()&&highlightRuns.back().second+static_cast<LONG>(newline.size())==lo)
                    highlightRuns.back().second=hi;
                else highlightRuns.emplace_back(lo,hi);
            }
            block+=newline;
        }
        SendMessageW(reader,WM_SETREDRAW,FALSE,0);
        SetWindowTextW(reader,block.c_str());
        if(rich) {
            SendMessageW(reader,EM_SETSEL,0,-1);
            PARAFORMAT2 pf{}; pf.cbSize=sizeof(pf);
            pf.dwMask=PFM_SPACEBEFORE|PFM_SPACEAFTER|PFM_LINESPACING;
            pf.dySpaceAfter=105; pf.bLineSpacingRule=5; pf.dyLineSpacing=23;
            SendMessageW(reader,EM_SETPARAFORMAT,0,reinterpret_cast<LPARAM>(&pf));
            CHARFORMAT2W cf{}; cf.cbSize=sizeof(cf); cf.dwMask=CFM_BACKCOLOR|CFM_COLOR|CFM_BOLD; cf.dwEffects=CFE_AUTOBACKCOLOR;
            cf.crTextColor=textColor;
            SendMessageW(reader,EM_SETCHARFORMAT,SCF_SELECTION,reinterpret_cast<LPARAM>(&cf));
            if(!headingRuns.empty()) {
                cf.dwMask=CFM_BOLD|CFM_COLOR; cf.dwEffects=CFE_BOLD; cf.crTextColor=navy;
                pf.dwMask=PFM_SPACEBEFORE|PFM_SPACEAFTER;
                pf.dySpaceBefore=90; pf.dySpaceAfter=55;
                for(const auto& [lo,hi]:headingRuns) {
                    SendMessageW(reader,EM_SETSEL,lo,hi);
                    SendMessageW(reader,EM_SETCHARFORMAT,SCF_SELECTION,reinterpret_cast<LPARAM>(&cf));
                    SendMessageW(reader,EM_SETPARAFORMAT,0,reinterpret_cast<LPARAM>(&pf));
                }
            }
            for(const auto& [lo,hi]:highlightRuns) {
                SendMessageW(reader,EM_SETSEL,lo,hi);
                cf.dwMask=CFM_BACKCOLOR; cf.dwEffects=0; cf.crBackColor=focusGold;
                SendMessageW(reader,EM_SETCHARFORMAT,SCF_SELECTION,reinterpret_cast<LPARAM>(&cf));
            }
        }
        if(from<0) from=0;
        SendMessageW(reader,EM_SETSEL,from,from);
        SendMessageW(reader,EM_SCROLLCARET,0,0);
        keepPreviousVerseInView(from);
        SendMessageW(reader,WM_SETREDRAW,TRUE,0);
        InvalidateRect(reader,nullptr,TRUE);
    }
    LRESULT visualLineAt(LONG position) const {
        return rich?SendMessageW(reader,EM_EXLINEFROMCHAR,0,position):
            SendMessageW(reader,EM_LINEFROMCHAR,static_cast<WPARAM>(position),0);
    }
    void keepPreviousVerseInView(LONG position) {
        if(position<=0||spans.empty()) return;
        const auto target=std::lower_bound(spans.cbegin(),spans.cend(),position,
            [](const Span& s,LONG p){ return s.start<p; });
        if(target==spans.cend()||target->start!=position) return;
        const LONG anchor=target->leading<target->start?target->leading:
            target!=spans.cbegin()?(target-1)->start:target->start;
        const LRESULT selected=visualLineAt(position), previous=visualLineAt(anchor);
        const LRESULT first=SendMessageW(reader,EM_GETFIRSTVISIBLELINE,0,0);
        if(previous<0||selected<=previous||first<0) return;
        RECT viewport{};
        if(rich) SendMessageW(reader,EM_GETRECT,0,reinterpret_cast<LPARAM>(&viewport));
        if(viewport.bottom<=viewport.top&&!GetClientRect(reader,&viewport)) return;
        // Estimate a conservative line height including paragraph spacing. Only pull in context
        // when at least two rows fit so the highlighted verse stays visible at large font sizes.
        int rowHeight=px(25);
        if(HDC dc=GetDC(reader)) {
            HGDIOBJ font=readFont?SelectObject(dc,readFont):nullptr;
            TEXTMETRICW tm{};
            if(GetTextMetricsW(dc,&tm)) rowHeight=MulDiv(tm.tmHeight+tm.tmExternalLeading,23,20)+px(7);
            if(font) SelectObject(dc,font);
            ReleaseDC(reader,dc);
        }
        const int visibleRows=static_cast<int>(viewport.bottom-viewport.top)/std::max(1,rowHeight);
        if(visibleRows<2) return;
        const int contextRows=std::clamp(visibleRows/3,1,3);
        const LRESULT wanted=std::max(previous,selected-contextRows);
        if(first>wanted) SendMessageW(reader,EM_LINESCROLL,0,wanted-first);
    }
    int firstVisibleVerse() const {
        if(spans.empty()||!reader) return 0;
        const LRESULT top=SendMessageW(reader,EM_GETFIRSTVISIBLELINE,0,0);
        if(top<0) return 0;
        const LRESULT position=SendMessageW(reader,EM_LINEINDEX,static_cast<WPARAM>(top),0);
        if(position<0) return 0;
        auto found=std::upper_bound(spans.begin(),spans.end(),position,
            [](LRESULT p,const Span& verse){ return p<verse.leading; });
        if(found!=spans.begin()) --found;
        return data.verses[found->index].number;
    }
    void scrollToVerse(int verse) {
        if(verse<=0||spans.empty()||!reader) return;
        auto it=std::find_if(spans.begin(),spans.end(),
            [&](const Span& s){ return data.verses[s.index].number==verse; });
        if(it==spans.end()) return;
        const LRESULT target=visualLineAt(it->leading);
        const LRESULT current=SendMessageW(reader,EM_GETFIRSTVISIBLELINE,0,0);
        if(target>=0&&current>=0&&target!=current) SendMessageW(reader,EM_LINESCROLL,0,target-current);
    }
    int bookName(const std::wstring& raw) const {
        const std::wstring key=compact(raw);
        if(key.empty()) return -1;
        const std::wstring canonical=bible::detail::book_key(raw);
        for(int i=0;i<static_cast<int>(books.size());++i)
            if(bible::detail::book_key(books[i].name)==canonical) return i;
        static const std::map<std::wstring,std::vector<std::wstring>> map={
            {L"kejadian",{L"kej",L"ge",L"gen",L"genesis"}}, {L"mazmur",{L"mzm",L"maz",L"ps",L"psalm",L"psalms"}},
            {L"yohanes",{L"yoh",L"joh",L"jn",L"john"}}, {L"matius",{L"mat",L"mt",L"matt",L"matthew"}},
            {L"markus",{L"mrk",L"mk",L"mark"}}, {L"lukas",{L"luk",L"lk",L"luke"}},
            {L"roma",{L"rom",L"rm",L"romans"}}, {L"1korintus",{L"1kor",L"1cor",L"1co",L"1corinthians"}},
            {L"2korintus",{L"2kor",L"2cor",L"2co",L"2corinthians"}}, {L"wahyu",{L"why",L"rev",L"revelation"}},
            {L"keluaran",{L"kel",L"ex",L"exo",L"exodus"}}, {L"amsal",{L"ams",L"prov",L"pro",L"proverbs"}},
            {L"kisahpararasul",{L"kis",L"kisah",L"acts",L"act"}}, {L"1yohanes",{L"1yoh",L"1jn",L"1john"}},
            {L"2yohanes",{L"2yoh",L"2jn",L"2john"}}, {L"3yohanes",{L"3yoh",L"3jn",L"3john"}}
        };
        for(int i=0;i<static_cast<int>(books.size());++i) if(compact(books[i].name)==key) return i;
        auto same=[&](const std::wstring& a,const std::wstring& b) {
            for(const auto& [name,aliases]:map) {
                bool foundA=a==name||std::find(aliases.begin(),aliases.end(),a)!=aliases.end();
                bool foundB=b==name||std::find(aliases.begin(),aliases.end(),b)!=aliases.end();
                if(foundA&&foundB) return true;
            }
            return false;
        };
        for(int i=0;i<static_cast<int>(books.size());++i) if(same(compact(books[i].name),key)) return i;
        if(key.size()<2) return -1;
        int only=-1;
        for(int i=0;i<static_cast<int>(books.size());++i) if(compact(books[i].name).rfind(key,0)==0) {
            if(only>=0) return -1;
            only=i;
        }
        return only;
    }
    Ref referenceQuery(const std::wstring& s) const {
        bible::detail::Ref parsed;
        if(!bible::detail::parse_ref(s,parsed)) return {};
        int b=bookName(parsed.book);
        if(b<0) b=bookName(parsed.key);
        return {b>=0,b,parsed.chapter,parsed.first,parsed.first?parsed.last:0,parsed.last_chapter};
    }
    void focusFind() {
        SetFocus(query); SendMessageW(query,EM_SETSEL,0,-1);
    }
    void clearSearchResults(bool leaveList) {
        matches.clear(); currentMatch=0;
        matchScope=0; matchBook=-1; matchChapter=-1;
        if(results&&SendMessageW(results,LB_GETCOUNT,0,0)>0) SendMessageW(results,LB_RESETCONTENT,0,0);
        if(leaveList&&showingResults) {
            const HWND focused=GetFocus();
            const bool leavingFocusedPane=focused==results||focused==closeResults||focused==openResultButton;
            resultView(false);
            if(leavingFocusedPane) SetFocus(query);
        } else {
            EnableWindow(findPrevious,FALSE); EnableWindow(findNext,FALSE);
        }
    }
    void searchEdited() {
        const bool announce=searchHadAction||showingResults||!matches.empty();
        clearSearchResults(true);
        searchHadAction=false;
        if(announce&&active) setStatus(L"Pencarian berubah. Tekan Enter atau tombol Cari.");
    }
    void find(bool all) {
        if(!active) { setStatus(L"Tidak ada edisi aktif untuk dicari."); return; }
        wchar_t buffer[281]{};
        GetWindowTextW(query,buffer,281);
        std::wstring q=trim(buffer);
        clearSearchResults(false);
        searchHadAction=true;
        if(q.empty()) {
            resultView(false); setStatus(L"Ketik referensi atau kata yang ingin dicari."); focusFind(); return;
        }
        Ref direct=referenceQuery(q);
        const bool crossesChapters=direct.valid&&direct.chapter!=direct.lastChapter;
        if(direct.valid) {
            const auto& cs=books[direct.book].chapters;
            auto lookup=[&](int c){ return std::find_if(cs.begin(),cs.end(),[&](const Chapter& one){ return one.number==c; }); };
            auto start=lookup(direct.chapter);
            auto end=crossesChapters?lookup(direct.lastChapter):start;
            auto noteMissing=[&](const std::wstring& message) {
                resultView(false); setStatus(message+L" di "+active->label+L"."); SetFocus(query);
            };
            if(start==cs.end()||end==cs.end()) {
                const int missing=start==cs.end()?direct.chapter:direct.lastChapter;
                noteMissing(L"Pasal "+books[direct.book].name+L" "+std::to_wstring(missing)+L" tidak ada");
                return;
            }
            auto hasVerse=[&](const Chapter& ch,int number){
                return number<=0||std::any_of(ch.indexes.begin(),ch.indexes.end(),[&](size_t i){ return data.verses[i].number==number; });
            };
            const bool firstPresent=hasVerse(*start,direct.first);
            const bool lastPresent=hasVerse(*end,direct.last);
            if(!firstPresent||!lastPresent) {
                const int ch=firstPresent?direct.lastChapter:direct.chapter;
                const int verse=firstPresent?direct.last:direct.first;
                noteMissing(L"Ayat "+books[direct.book].name+L" "+std::to_wstring(ch)+L":"+std::to_wstring(verse)+L" tidak ada");
                return;
            }
            if(!crossesChapters) {
                jump(direct.book,static_cast<int>(start-cs.begin()),direct.first,direct.last);
                setStatus(L"Dibuka: "+q+L" · "+active->label);
                return;
            }
        }
        std::wstring engineQuery=q;
        if(crossesChapters) {
            // A single reading pane cannot highlight across chapters; show all requested verses instead.
            all=true;
            engineQuery=books[direct.book].name+L" "+std::to_wstring(direct.chapter)+L":"+std::to_wstring(direct.first)
                +L"-"+std::to_wstring(direct.lastChapter)+L":"+std::to_wstring(direct.last);
        }
        try { matches=bible::search(data,engineQuery); }
        catch(...) {
            resultView(false); setStatus(L"Pencarian tidak bisa dilanjutkan."); SetFocus(query); return;
        }
        const LRESULT selected=crossesChapters?0:SendMessageW(scope,CB_GETCURSEL,0,0);
        matches.erase(std::remove_if(matches.begin(),matches.end(),[&](size_t id) {
            if(id>=locations.size()) return true;
            auto [b,c]=locations[id];
            return b<0||c<0||(selected>=1&&b!=at.book)||(selected>=2&&c!=at.chapter);
        }),matches.end());
        if(matches.empty()) {
            resultView(false); setStatus(L"Tidak ada ayat yang cocok di cakupan ini."); SetFocus(query); return;
        }
        matchScope=selected>=1?static_cast<int>(selected):0;
        matchBook=at.book; matchChapter=at.chapter;
        if(!all) { goMatch(0); return; }
        SendMessageW(results,WM_SETREDRAW,FALSE,0);
        SendMessageW(results,LB_RESETCONTENT,0,0);
        const size_t visible=std::min(matches.size(),static_cast<size_t>(2000));
        for(size_t i=0;i<visible;++i) {
            const auto& v=data.verses[matches[i]];
            std::wstring snippet=v.text.substr(0,180);
            for(auto& c:snippet) if(c==L'\n'||c==L'\r'||c==L'\t') c=L' ';
            if(v.text.size()>180) snippet+=L"…";
            std::wstring row=bible::reference(v)+L"   "+snippet;
            SendMessageW(results,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(row.c_str()));
        }
        SendMessageW(results,LB_SETHORIZONTALEXTENT,px(1250),0);
        SendMessageW(results,LB_SETCURSEL,0,0);
        resultView(true);
        SendMessageW(results,WM_SETREDRAW,TRUE,0);
        InvalidateRect(results,nullptr,TRUE); SetFocus(results);
        std::wstring msg=std::to_wstring(matches.size())+L" hasil · "+active->label+L" · Enter: buka · Esc: tutup";
        if(visible<matches.size()) msg+=L" · menampilkan 2.000 pertama";
        setStatus(msg);
    }
    void openResult() {
        LRESULT pos=SendMessageW(results,LB_GETCURSEL,0,0);
        if(pos>=0&&static_cast<size_t>(pos)<matches.size()) { goMatch(static_cast<size_t>(pos)); SetFocus(reader); }
    }
    void goMatch(size_t m) {
        if(m>=matches.size()) return;
        const size_t id=matches[m];
        if(id>=locations.size()) return;
        currentMatch=m;
        auto [b,c]=locations[id];
        const HWND focused=GetFocus();
        const bool leavingFocusedPane=showingResults&&(focused==results||focused==openResultButton||focused==closeResults);
        jump(b,c,data.verses[id].number,0,true,true);
        if(leavingFocusedPane) SetFocus(reader);
        setStatus(L"Hasil "+std::to_wstring(m+1)+L"/"+std::to_wstring(matches.size())+L" · "+bible::reference(data.verses[id])+L" · "+active->label);
    }
    void moveMatch(int d) {
        if(matches.empty()) { find(false); return; }
        const size_t n=matches.size();
        size_t next=d>0?(currentMatch+1)%n:(currentMatch+n-1)%n;
        goMatch(next);
    }
    void copy() {
        if(spans.empty()||!active) { setStatus(L"Belum ada ayat untuk disalin."); return; }
        std::vector<size_t> pending;
        bool explicitSelection=false;
        if(showingResults) {
            LRESULT atRow=SendMessageW(results,LB_GETCURSEL,0,0);
            if(atRow>=0&&static_cast<size_t>(atRow)<matches.size()) pending.push_back(matches[static_cast<size_t>(atRow)]);
        } else {
            DWORD a=0,b=0;
            SendMessageW(reader,EM_GETSEL,reinterpret_cast<WPARAM>(&a),reinterpret_cast<LPARAM>(&b));
            if(a>b) std::swap(a,b);
            explicitSelection=a!=b;
            for(const Span& span:spans) {
                const auto& v=data.verses[span.index];
                bool included=a!=b?static_cast<LONG>(b)>span.start&&static_cast<LONG>(a)<span.end:
                    (at.verse>0&&selectedUntil>at.verse&&static_cast<LONG>(a)<=spans.front().start)?
                       (v.number>=at.verse&&v.number<=selectedUntil):
                       (static_cast<LONG>(a)>=span.leading&&static_cast<LONG>(a)<=span.end);
                if(included) pending.push_back(span.index);
            }
            if(a==b&&selectedUntil>at.verse&&at.verse>0&&!pending.empty()&&data.verses[pending.front()].number==at.verse) {
                pending.clear();
                for(const Span& span:spans) {
                    int v=data.verses[span.index].number;
                    if(v>=at.verse&&v<=selectedUntil) pending.push_back(span.index);
                }
            }
        }
        if(pending.empty()&&explicitSelection) {
            setStatus(L"Pilih teks ayat untuk disalin, bukan judul perikop."); return;
        }
        if(pending.empty()) pending.push_back(spans.front().index);
        const auto payload=bible::format_selection_copy(data,pending,active->label);
        if(!payload) { setStatus(L"Ayat terpilih tidak bisa disalin."); return; }
        const std::wstring& clipboard=payload->text;
        const std::wstring& ref=payload->reference;
        const SIZE_T bytes=(clipboard.size()+1)*sizeof(wchar_t);
        HGLOBAL h=GlobalAlloc(GMEM_MOVEABLE,bytes);
        if(!h) return;
        auto dest=static_cast<wchar_t*>(GlobalLock(h));
        if(!dest) { GlobalFree(h); return; }
        std::copy(clipboard.cbegin(),clipboard.cend(),dest); dest[clipboard.size()]=L'\0';
        GlobalUnlock(h);
        if(!OpenClipboard(window)) { GlobalFree(h); setStatus(L"Clipboard sedang dipakai. Coba salin lagi."); return; }
        bool ok=false;
        if(EmptyClipboard()) ok=SetClipboardData(CF_UNICODETEXT,h)!=nullptr;
        CloseClipboard();
        if(!ok) GlobalFree(h);
        setStatus(ok?L"Disalin: "+ref+L" · "+active->label:L"Clipboard tidak bisa diisi.");
    }
    void fontChange(int change) {
        int next=std::clamp(textPt+change,10,28);
        if(next!=textPt) {
            const int topVerse=firstVisibleVerse();
            textPt=next;
            DWORD a=0,b=0;
            SendMessageW(reader,EM_GETSEL,reinterpret_cast<WPARAM>(&a),reinterpret_cast<LPARAM>(&b));
            makeFonts(); render(); SendMessageW(reader,EM_SETSEL,a,b);
            if(topVerse>0) scrollToVerse(topVerse);
            else SendMessageW(reader,EM_SCROLLCARET,0,0);
        }
        setStatus(L"Ukuran huruf: "+std::to_wstring(textPt)+L" pt");
    }
    std::wstring bookmarkSection() const {
        return active?std::wstring(L"bookmarks.")+active->label:L"";
    }
    std::wstring bookmarkLabel(const Position& p) const {
        if(p.book<0||p.book>=static_cast<int>(books.size())||p.chapter<0||
           p.chapter>=static_cast<int>(books[p.book].chapters.size())) return L"";
        std::wstring label=books[p.book].name+L" "+std::to_wstring(books[p.book].chapters[p.chapter].number);
        if(p.verse>0) label+=L":"+std::to_wstring(p.verse);
        return label;
    }
    Position bookmarkPosition() const {
        if(!active||!currentChapter()||showingResults) return {};
        Position p=at;
        if(p.verse==0) {
            const int visible=firstVisibleVerse();
            if(visible>0&&!spans.empty()&&visible!=data.verses[spans.front().index].number) p.verse=visible;
        }
        return p;
    }
    bool decodeBookmark(std::wstring_view value,Position& out) const {
        const auto split1=value.find(L'|');
        if(split1==std::wstring_view::npos) return false;
        const auto split2=value.find(L'|',split1+1);
        if(split2==std::wstring_view::npos) return false;
        const auto key=value.substr(0,split1);
        int chapter=0,verse=0;
        if(!storedKey(key)||!storedNumber(value.substr(split1+1,split2-split1-1),chapter)||chapter==0||
           !storedNumber(value.substr(split2+1),verse)) return false;
        for(int b=0;b<static_cast<int>(books.size());++b) {
            if(bible::detail::book_key(books[b].name)!=key) continue;
            const auto& cs=books[b].chapters;
            auto found=std::find_if(cs.begin(),cs.end(),[&](const Chapter& c){ return c.number==chapter; });
            if(found==cs.end()) return false;
            if(verse>0&&std::none_of(found->indexes.begin(),found->indexes.end(),[&](size_t i){return data.verses[i].number==verse;}))
                return false;
            out={b,static_cast<int>(found-cs.begin()),verse};
            return true;
        }
        return false;
    }
    bool readStoredPositions(const std::wstring& section,size_t capacity,std::vector<Mark>& positions,std::wstring* reset=nullptr) const {
        positions.clear();
        if(reset) reset->clear();
        if(settings.empty()||section.empty()||!active) return false;
        bool writable=true;
        std::array<wchar_t,8192> raw{};
        const DWORD length=GetPrivateProfileSectionW(section.c_str(),raw.data(),static_cast<DWORD>(raw.size()),settings.c_str());
        if(length>=raw.size()-2) return false;
        size_t rows=0;
        for(size_t start=0;start<length&&raw[start]!=L'\0';) {
            size_t end=start;
            while(end<raw.size()&&raw[end]!=L'\0') ++end;
            if(end>=raw.size()) { writable=false; break; }
            const std::wstring_view row(raw.data()+start,end-start);
            start=end+1;
            if(reset&&row.substr(0,6)==L"reset=") {
                const auto token=row.substr(6);
                if(!reset->empty()||!recentResetId(token)) writable=false;
                else *reset=token;
                continue;
            }
            if(++rows>capacity) { writable=false; break; }
            const auto eq=row.find(L'=');
            Position p;
            int seq=0;
            if(eq==std::wstring_view::npos||eq<2||row[0]!=L'p'||!storedNumber(row.substr(1,eq-1),seq)||seq<1||
               static_cast<size_t>(seq)>capacity||!decodeBookmark(row.substr(eq+1),p)||
               std::any_of(positions.begin(),positions.end(),[&](const Mark& x){return samePosition(x.at,p);})) {
                writable=false; // Preserve the unrecognized entry on disk instead of silently dropping it.
            } else {
                positions.push_back(Mark{p,bookmarkLabel(p)});
            }
        }
        return writable;
    }
    bool writeStoredPositions(const std::wstring& section,size_t capacity,const std::vector<Mark>& positions,std::wstring_view reset={}) {
        if(settings.empty()||section.empty()||positions.size()>capacity||(!reset.empty()&&!recentResetId(reset))) return false;
        std::error_code ec;
        fs::create_directories(settings.parent_path(),ec);
        if(ec) return false;
        if(fs::exists(settings,ec)) {
            const HANDLE writable=CreateFileW(settings.c_str(),FILE_WRITE_DATA,
                FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(writable==INVALID_HANDLE_VALUE) return false;
            CloseHandle(writable);
        } else if(ec) return false;
        std::wstring records;
        if(!reset.empty()) {
            records=L"reset="; records.append(reset); records.push_back(L'\0');
        }
        for(size_t i=0;i<positions.size();++i) {
            const Position& p=positions[i].at;
            if(bookmarkLabel(p).empty()) return false;
            const std::wstring stableKey=bible::detail::book_key(books[p.book].name);
            if(!storedKey(stableKey)) return false;
            const int ch=books[p.book].chapters[p.chapter].number;
            records+=L"p"+std::to_wstring(i+1)+L"="+stableKey+L"|"+std::to_wstring(ch)+L"|"+std::to_wstring(p.verse);
            records.push_back(L'\0');
        }
        if(!records.empty()) records.push_back(L'\0');
        return WritePrivateProfileSectionW(section.c_str(),
            records.empty()?nullptr:records.c_str(),settings.c_str())!=FALSE;
    }
    void readBookmarks() {
        marksWritable=readStoredPositions(bookmarkSection(),MAX_BOOKMARKS,marks);
    }
    bool writeBookmarks() {
        return marksWritable&&writeStoredPositions(bookmarkSection(),MAX_BOOKMARKS,marks);
    }
    std::wstring recentSection() const {
        return active?std::wstring(L"history.")+active->label:L"";
    }
    static bool putRecent(std::vector<Mark>& list,const Mark& item) {
        auto it=std::find_if(list.begin(),list.end(),[&](const Mark& old){ return samePosition(old.at,item.at); });
        if(it!=list.end()) {
            if(it==list.begin()) return false;
            list.erase(it);
        }
        list.insert(list.begin(),item);
        if(list.size()>MAX_RECENT) list.pop_back();
        return true;
    }
    void readRecent() {
        recentPending.clear();
        recentWritable=readStoredPositions(recentSection(),MAX_RECENT,recent,&recentReset);
    }
    void observeRecentReset() {
        if(settings.empty()||!active) return;
        const std::wstring section=recentSection();
        wchar_t marker[40]{};
        GetPrivateProfileStringW(section.c_str(),L"reset",L"",marker,40,settings.c_str());
        const std::wstring_view observed(marker);
        if(!recentResetId(observed)||observed==recentReset) return;
        std::vector<Mark> replacement;
        std::wstring actual;
        if(readStoredPositions(section,MAX_RECENT,replacement,&actual)&&actual==observed) {
            // Pending entries came from before an explicit clear in another window.
            recentPending.clear();
            recent=std::move(replacement);
            recentReset=std::move(actual);
            recentWritable=true;
        }
    }
    void recordRecent() {
        observeRecentReset();
        const std::wstring title=bookmarkLabel(at);
        if(title.empty()) return;
        const Mark record{at,title};
        if(putRecent(recent,record)&&recentWritable) putRecent(recentPending,record);
    }
    bool flushRecent(DWORD waitMs=400) {
        if(!active||recentPending.empty()) return true;
        BookmarkLock lock(waitMs);
        if(!lock.held) return false;
        const std::wstring section=recentSection();
        std::vector<Mark> merged;
        std::wstring reset;
        recentWritable=readStoredPositions(section,MAX_RECENT,merged,&reset);
        if(!recentWritable) return false;
        if(reset!=recentReset&&!reset.empty()) {
            recentPending.clear();
            recent=std::move(merged);
            recentReset=std::move(reset);
            return true;
        }
        for(auto it=recentPending.crbegin();it!=recentPending.crend();++it) putRecent(merged,*it);
        if(!writeStoredPositions(section,MAX_RECENT,merged,recentReset)) return false;
        recent=std::move(merged);
        recentPending.clear();
        return true;
    }
    void openRecent(size_t index) {
        const std::wstring previouslyShown=recentReset;
        observeRecentReset();
        if(previouslyShown!=recentReset) { setStatus(L"Riwayat baru saja dibersihkan. Buka daftar lagi."); return; }
        if(!active||index>=recent.size()) { setStatus(L"Bacaan terbaru itu tidak tersedia di edisi aktif."); return; }
        const Mark item=recent[index];
        jump(item.at.book,item.at.chapter,item.at.verse);
        focusIfUseful(reader);
        setStatus(L"Riwayat dibuka: "+item.title+L" · "+active->label);
    }
    void recentMenu() {
        if(!active) { setStatus(L"Belum ada edisi aktif untuk riwayat."); return; }
        const HWND origin=GetFocus();
        observeRecentReset();
        std::vector<Mark> merged;
        std::wstring reset;
        const bool readable=readStoredPositions(recentSection(),MAX_RECENT,merged,&reset);
        if(readable&&recentWritable&&reset==recentReset) {
            for(auto it=recentPending.crbegin();it!=recentPending.crend();++it) putRecent(merged,*it);
            recent=std::move(merged);
        }
        HMENU menu=CreatePopupMenu();
        std::wstring sectionTitle=std::wstring(L"10 bacaan terbaru · ")+active->label;
        if(!recentWritable||!readable) sectionTitle+=L" (sesi ini)";
        AppendMenuW(menu,MF_GRAYED|MF_STRING,0,sectionTitle.c_str());
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        if(recent.empty()) AppendMenuW(menu,MF_GRAYED|MF_STRING,0,L"Belum ada bacaan terbaru");
        else for(size_t i=0;i<recent.size();++i) AppendMenuW(menu,MF_STRING,ID_RECENT_BASE+i,recent[i].title.c_str());
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        const bool canClear=!settings.empty()&&(!recent.empty()||!merged.empty()||!readable);
        AppendMenuW(menu,MF_STRING|(canClear?0:MF_GRAYED),ID_RECENT_CLEAR,L"Hapus riwayat edisi ini…");
        RECT r{}; GetWindowRect(buttons[4],&r);
        const UINT choice=static_cast<UINT>(TrackPopupMenu(menu,TPM_RETURNCMD|TPM_LEFTALIGN|TPM_TOPALIGN,
            r.left,r.bottom,0,window,nullptr));
        DestroyMenu(menu);
        if(choice>=ID_RECENT_BASE&&choice<ID_RECENT_BASE+MAX_RECENT) openRecent(choice-ID_RECENT_BASE);
        else if(choice==ID_RECENT_CLEAR) { clearRecent(); focusIfUseful(origin); }
        else {
            focusIfUseful(origin);
            if(!recentWritable||!readable) setStatus(L"Riwayat tidak bisa dibaca dari penyimpanan. Daftar ini hanya untuk sesi sekarang.");
        }
    }
    void clearRecent() {
        if(!active||settings.empty()) { setStatus(L"Tidak ada riwayat edisi aktif yang bisa dihapus."); return; }
        observeRecentReset();
        const Edition* clearing=active;
        const std::wstring section=recentSection();
        std::wstring storedReset;
        std::vector<Mark> stored;
        const bool readable=readStoredPositions(section,MAX_RECENT,stored,&storedReset);
        if(readable&&stored.empty()&&recent.empty()&&recentPending.empty()) {
            setStatus(std::wstring(L"Riwayat ")+clearing->label+L" sudah kosong."); return;
        }
        const std::wstring message=std::wstring(L"Hapus daftar bacaan terbaru untuk ")+clearing->display+
            L"?\r\n\r\nPosisi baca, penanda, dan riwayat edisi lain tidak diubah.";
        if(MessageBoxW(window,message.c_str(),L"Hapus riwayat bacaan",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES) {
            setStatus(L"Penghapusan riwayat dibatalkan."); return;
        }
        if(active!=clearing) { setStatus(L"Edisi sudah berubah. Riwayat tidak dihapus."); return; }
        BookmarkLock lock;
        GUID generation{};
        wchar_t token[40]{};
        if(!lock.held||FAILED(CoCreateGuid(&generation))||StringFromGUID2(generation,token,40)==0||
           !writeStoredPositions(section,MAX_RECENT,{},token)) {
            setStatus(std::wstring(L"Riwayat ")+clearing->label+L" tidak bisa dihapus. Data lama tetap ada.");
            return;
        }
        recent.clear(); recentPending.clear(); recentReset=token; recentWritable=true;
        setStatus(std::wstring(L"Riwayat ")+clearing->label+L" dihapus. Posisi baca dan penanda tidak diubah.");
    }
    void changeBookmark(UINT operation) {
        const Position p=bookmarkPosition();
        const std::wstring label=bookmarkLabel(p);
        if(label.empty()) {
            setStatus(showingResults?L"Buka ayat dari hasil cari sebelum menambah penanda.":L"Belum ada bacaan untuk ditandai.");
            return;
        }
        BookmarkLock lock;
        if(!lock.held) { setStatus(L"Penanda sedang dipakai. Coba lagi."); return; }
        readBookmarks(); // Read while locked so another app window's edit is not overwritten.
        if(!marksWritable) {
            setStatus(L"Penanda tidak bisa disimpan. Isi penanda lama tidak diubah.");
            return;
        }
        auto it=std::find_if(marks.begin(),marks.end(),[&](const Mark& old){ return samePosition(old.at,p); });
        const bool exists=it!=marks.end();
        const bool remove=operation==ID_BOOKMARK_REMOVE||(operation==ID_BOOKMARK_TOGGLE&&exists);
        if(remove&&!exists) { setStatus(L"Penanda belum ada: "+label); return; }
        if(!remove&&exists) { setStatus(L"Penanda sudah ada: "+label); return; }
        if(!remove&&marks.size()>=MAX_BOOKMARKS) {
            setStatus(L"Batas 30 penanda untuk edisi ini tercapai. Hapus satu penanda dulu.");
            return;
        }
        auto original=marks;
        if(remove) marks.erase(it);
        else marks.push_back(Mark{p,label});
        if(!writeBookmarks()) {
            marks.swap(original);
            setStatus(L"Penanda tidak bisa disimpan. Isi penanda lama tidak diubah.");
            return;
        }
        setStatus(std::wstring(remove?L"Penanda dihapus: ":L"Penanda disimpan: ")+label+L" · "+active->label);
    }
    void openBookmark(size_t i) {
        if(i>=marks.size()) { setStatus(L"Penanda itu tidak tersedia di edisi aktif."); return; }
        const Mark p=marks[i];
        jump(p.at.book,p.at.chapter,p.at.verse);
        focusIfUseful(reader);
        setStatus(L"Penanda dibuka: "+p.title+L" · "+active->label);
    }
    void bookmarks() {
        if(!active) { setStatus(L"Belum ada edisi aktif untuk penanda."); return; }
        const HWND origin=GetFocus();
        readBookmarks();
        const Position p=bookmarkPosition();
        const bool exists=std::any_of(marks.begin(),marks.end(),[&](const Mark& m){return samePosition(m.at,p);});
        HMENU m=CreatePopupMenu();
        AppendMenuW(m,MF_STRING|((p.book<0||exists||!marksWritable)?MF_GRAYED:0),ID_BOOKMARK_ADD,L"Tambah penanda bacaan");
        AppendMenuW(m,MF_STRING|((!exists||!marksWritable)?MF_GRAYED:0),ID_BOOKMARK_REMOVE,L"Hapus penanda bacaan");
        AppendMenuW(m,MF_SEPARATOR,0,nullptr);
        if(marks.empty())
            AppendMenuW(m,MF_STRING|MF_GRAYED,0,marksWritable?L"Belum ada penanda untuk edisi ini":L"Penanda tersimpan tidak bisa dibaca");
        else for(size_t i=0;i<marks.size();++i)
            AppendMenuW(m,MF_STRING,ID_BOOKMARK_BASE+i,marks[i].title.c_str());
        RECT r{}; GetWindowRect(buttons[3],&r);
        const UINT choice=static_cast<UINT>(TrackPopupMenu(m,TPM_RETURNCMD|TPM_LEFTALIGN|TPM_TOPALIGN,r.left,r.bottom,0,window,nullptr));
        DestroyMenu(m);
        if(choice>=ID_BOOKMARK_BASE&&choice<ID_BOOKMARK_BASE+MAX_BOOKMARKS) openBookmark(choice-ID_BOOKMARK_BASE);
        else {
            if(choice==ID_BOOKMARK_ADD||choice==ID_BOOKMARK_REMOVE) changeBookmark(choice);
            focusIfUseful(origin);
        }
    }
    void previousHistory() {
        if(history.empty()) { setStatus(L"Belum ada riwayat bacaan pada sesi ini."); return; }
        Position p=history.back(); history.pop_back();
        jump(p.book,p.chapter,p.verse,0,false);
    }
    const bible::Verse* currentExactVerse() const {
        if(!active) return nullptr;
        if(showingResults) {
            const LRESULT n=SendMessageW(results,LB_GETCURSEL,0,0);
            if(n<0||static_cast<size_t>(n)>=matches.size()) return nullptr;
            const size_t id=matches[static_cast<size_t>(n)];
            return id<data.verses.size()?&data.verses[id]:nullptr;
        }
        if(spans.empty()) return nullptr;
        DWORD first=0,last=0;
        SendMessageW(reader,EM_GETSEL,reinterpret_cast<WPARAM>(&first),reinterpret_cast<LPARAM>(&last));
        const LONG pos=static_cast<LONG>(std::min(first,last));
        auto it=std::upper_bound(spans.cbegin(),spans.cend(),pos,
            [](LONG index,const Span& s){return index<s.leading;});
        if(it!=spans.cbegin()) --it;
        return it->index<data.verses.size()?&data.verses[it->index]:nullptr;
    }
    static std::wstring shortVerseText(std::wstring_view text) {
        size_t max=195;
        if(text.size()<=max) return std::wstring(text);
        if(text[max-1]>=0xd800&&text[max-1]<=0xdbff) --max;
        return std::wstring(text.substr(0,max))+L"…";
    }
    void verseNote() {
        const auto* verse=currentExactVerse();
        if(!verse||!active) { setStatus(L"Pilih satu ayat untuk membuat catatan."); return; }
        if(settings.empty()) { setStatus(L"Folder catatan lokal belum tersedia."); return; }
        const auto file=settings.parent_path()/L"verse-notes.tsv";
        const auto stored=bible::load_verse_notes(file);
        if(stored.status!=bible::VerseNotesStatus::Ok) {
            setStatus(noteProblem(stored.status)); return;
        }
        bible::VerseNoteKey key{active->label,bible::detail::book_key(verse->book),verse->chapter,verse->number};
        std::optional<std::wstring> original;
        for(const auto& entry:stored.entries) {
            if(entry.key.edition==key.edition&&entry.key.book==key.book&&
               entry.key.chapter==key.chapter&&entry.key.verse==key.verse) {
                original=entry.text; break;
            }
        }
        const std::wstring label=bible::reference(*verse)+L" · "+active->label;
        VerseNoteDialog panel(instance,window,file,std::move(key),label,shortVerseText(verse->text),std::move(original));
        const INT_PTR outcome=panel.run();
        if(outcome==IDOK&&!panel.outcome.empty()) setStatus(panel.outcome);
        else if(outcome==-1) setStatus(L"Jendela catatan tidak bisa dibuka.");
    }
    void openListReference(const bible::verse_lists::Entry& ref) {
        const auto item=std::find_if(available.begin(),available.end(),
            [&](const Edition* e){return ref.edition==e->label;});
        if(item==available.end()) {
            setStatus(L"Edisi "+ref.edition+L" belum terpasang. Bacaan tidak diubah."); return;
        }
        if(*item!=active) {
            bible::Data candidate;
            try { candidate=bible::load(dataDir/(*item)->file); }
            catch(...) {}
            if(candidate.verses.empty()||(!(*item)->demo&&candidate.sample)) {
                setStatus(L"Data edisi "+ref.edition+L" tidak bisa dibuka. Bacaan tidak diubah."); return;
            }
            if(!bible::compare_verse(candidate,ref.book,ref.chapter,ref.verse)) {
                setStatus(entryLabel(ref)+L" tidak tersedia. Bacaan tidak diubah."); return;
            }
            const auto index=static_cast<int>(item-available.begin());
            if(!switchEdition(index,false,&candidate)) return;
            SendMessageW(edition,CB_SETCURSEL,static_cast<WPARAM>(index),0);
        }
        const auto* found=bible::compare_verse(data,ref.book,ref.chapter,ref.verse);
        if(!found) { setStatus(entryLabel(ref)+L" tidak tersedia. Bacaan tidak diubah."); return; }
        const size_t id=static_cast<size_t>(found-data.verses.data());
        if(id>=locations.size()) return;
        const auto [b,c]=locations[id];
        if(b<0||c<0) return;
        jump(b,c,found->number);
        focusIfUseful(reader);
        setStatus(L"Dibuka dari Daftar Ayat: "+entryLabel(ref));
    }
    void verseLists() {
        if(settings.empty()) { setStatus(L"Folder Daftar Ayat lokal belum tersedia."); return; }
        std::optional<bible::verse_lists::Entry> current;
        if(const auto* v=currentExactVerse();v&&active)
            current=bible::verse_lists::Entry{active->label,v->book,v->chapter,v->number};
        VerseListsDialog panel(instance,window,settings.parent_path()/L"verse-lists.tsv",std::move(current));
        const auto outcome=panel.run();
        if(outcome==-1) setStatus(L"Jendela Daftar Ayat tidak bisa dibuka.");
        else if(panel.opening) openListReference(*panel.opening);
        else if(!panel.outcome.empty()) setStatus(panel.outcome);
    }
    void compareEditions() {
        const auto* v=currentExactVerse();
        if(!v||!active||active->demo) { setStatus(L"Pilih ayat dari edisi Alkitab yang terpasang untuk dibandingkan."); return; }
        const std::wstring reference=bible::reference(*v);
        const size_t id=static_cast<size_t>(v-data.verses.data());
        const bool oldTestament=id<locations.size()&&locations[id].first>=0&&!books[locations[id].first].newer;
        std::wstring output=std::wstring(active->display)+L" · Sedang dibaca\r\n"+v->text;
        for(const auto& e:editions) {
            if(&e==active||e.demo) continue;
            std::error_code ec;
            const auto path=dataDir/e.file;
            const bool installed=fs::exists(path,ec);
            // The portable bundle supports AYT, AGS and WEB. An optional TL row only
            // appears when the user's own TL data file is actually present.
            if(std::wstring_view(e.label)==L"TL"&&!installed) continue;
            output+=L"\r\n\r\n"; output+=e.display; output+=L"\r\n";
            if(!installed&&!ec) { output+=L"Edisi ini belum terpasang."; continue; }
            bible::Data editionData;
            if(!ec) try { editionData=bible::load(path); } catch(...) {}
            if(editionData.verses.empty()||editionData.sample) output+=L"Data edisi ini tidak bisa dibuka.";
            else if(const auto* match=bible::compare_verse(editionData,v->book,v->chapter,v->number)) output+=match->text;
            else if(oldTestament&&std::wstring_view(e.label)==L"AGS") output+=L"AGS hanya memuat Perjanjian Baru.";
            else output+=L"Ayat ini tidak ada di edisi ini.";
        }
        EditionCompareDialog panel(instance,window,reference+L"\r\nRujukan sama dicocokkan berdasarkan kitab, pasal dan nomor ayat.",std::move(output));
        if(panel.run()==-1) setStatus(L"Jendela Bandingkan Edisi tidak bisa dibuka.");
    }
    fs::path referencesListPath() const {
        return settings.empty()?fs::path{}:settings.parent_path()/L"verse-lists.tsv";
    }
    int relatedBook(std::wstring_view name) const {
        const auto key=bible::cross_refs::canonical_book(name);
        if(key.empty()) return -1;
        for(size_t i=0;i<books.size();++i)
            if(bible::detail::book_key(books[i].name)==key) return static_cast<int>(i);
        return -1;
    }
    StudyReferenceRow relatedRow(const bible::cross_refs::Target& target) const {
        const int startBook=relatedBook(target.book);
        const int endBook=target.is_range()?relatedBook(target.end_book):startBook;
        const auto startLabel=startBook>=0?books[startBook].name:target.book;
        const auto endLabel=endBook>=0?books[endBook].name:target.end_book;
        const int endChapter=target.is_range()?target.end_chapter:target.chapter;
        const int endVerse=target.is_range()?target.end_verse:target.verse;
        StudyReferenceRow row;
        row.reference=startLabel+L" "+std::to_wstring(target.chapter)+L":"+std::to_wstring(target.verse);
        if(target.is_range()) {
            row.reference+=L"–";
            if(target.book!=target.end_book) row.reference+=endLabel+L" ";
            if(target.book!=target.end_book||endChapter!=target.chapter)
                row.reference+=std::to_wstring(endChapter)+L":";
            row.reference+=std::to_wstring(endVerse);
        }
        if(startBook<0||endBook<0||endBook<startBook) {
            row.problem=L"Kitab rujukan tidak tersedia di edisi ini."; return row;
        }
        const auto& startChapters=books[startBook].chapters;
        const auto& endChapters=books[endBook].chapters;
        const auto beginning=std::find_if(startChapters.cbegin(),startChapters.cend(),
            [&](const Chapter& c){return c.number==target.chapter;});
        const auto ending=std::find_if(endChapters.cbegin(),endChapters.cend(),
            [&](const Chapter& c){return c.number==endChapter;});
        if(beginning==startChapters.end()||ending==endChapters.end()) {
            row.problem=L"Pasal rujukan tidak tersedia di edisi ini."; return row;
        }
        const auto hasVerse=[&](const Chapter& c,int verse) {
            return std::any_of(c.indexes.cbegin(),c.indexes.cend(),[&](size_t id){
                return id<data.verses.size()&&data.verses[id].number==verse;
            });
        };
        if(!hasVerse(*beginning,target.verse)||!hasVerse(*ending,endVerse)) {
            row.problem=L"Ayat awal atau akhir rujukan tidak tersedia di edisi ini."; return row;
        }
        for(int b=startBook;b<=endBook;++b) {
            const auto& chapters=books[b].chapters;
            const auto first=b==startBook?beginning:chapters.cbegin();
            const auto last=b==endBook?ending+1:chapters.cend();
            int previous=0;
            for(auto ch=first;ch!=last;++ch) {
                if((previous>0&&ch->number!=previous+1)||ch->indexes.empty()) {
                    row.ids.clear(); row.problem=L"Sebagian pasal tidak tersedia di edisi ini."; return row;
                }
                const int lower=b==startBook&&ch==beginning?target.verse:1;
                const int upper=b==endBook&&ch==ending?endVerse:data.verses[ch->indexes.back()].number;
                const auto before=row.ids.size();
                for(size_t id:ch->indexes) {
                    const int verse=data.verses[id].number;
                    if(verse>=lower&&verse<=upper) row.ids.push_back(id);
                    if(row.ids.size()>bible::bulk_max_verses_per_row) {
                        row.ids.clear(); row.problem=L"Rentang terlalu panjang untuk ditampilkan sekaligus."; return row;
                    }
                }
                const auto expected=static_cast<size_t>(std::max(0,upper-lower+1));
                const auto added=row.ids.size()-before;
                if(expected>added) row.omitted+=expected-added;
                previous=ch->number;
            }
        }
        if(row.ids.empty()) row.problem=L"Ayat rujukan tidak tersedia di edisi ini.";
        return row;
    }
    void relatedVerses() {
        const auto* sourceVerse=currentExactVerse();
        if(!sourceVerse||!active||active->demo) { setStatus(L"Pilih ayat dari edisi Alkitab untuk melihat Ayat Terkait."); return; }
        const auto sourceIndex=static_cast<size_t>(sourceVerse-data.verses.data());
        if(sourceIndex>=locations.size()) return;
        const Position origin{locations[sourceIndex].first,locations[sourceIndex].second,sourceVerse->number};
        const auto caption=bible::reference(*sourceVerse);
        using State=bible::cross_refs::LoadState;
        auto state=crossReferences.state();
        if(state!=State::Ready) {
            if(dataDir.empty()) state=State::Missing;
            else try { state=crossReferences.load(dataDir/L"crossrefs.tsv"); } catch(...) { state=State::Invalid; }
        }
        std::wstring description;
        std::vector<StudyReferenceRow> rows;
        if(state==State::Missing) description=L"Data Ayat Terkait belum terpasang.";
        else if(state!=State::Ready) description=L"Data Ayat Terkait tidak bisa dibaca.";
        else {
            const auto& availableRows=crossReferences.rows_for(sourceVerse->book,sourceVerse->chapter,sourceVerse->number);
            std::vector<const bible::cross_refs::Target*> ranked;
            for(const auto& target:availableRows) ranked.push_back(&target);
            std::stable_sort(ranked.begin(),ranked.end(),[](const auto* a,const auto* b){return a->weight>b->weight;});
            constexpr size_t limit=80;
            for(size_t i=0;i<std::min(ranked.size(),limit);++i) rows.push_back(relatedRow(*ranked[i]));
            if(rows.empty()) description=L"Belum ada rujukan silang untuk ayat ini.";
            else if(ranked.size()>limit) description=std::to_wstring(limit)+L" dari "+std::to_wstring(ranked.size())+L" rujukan ditampilkan.";
            else description=std::to_wstring(rows.size())+L" rujukan · Klik untuk pratinjau.";
        }
        const HWND before=GetFocus();
        StudyReferencesDialog panel(instance,window,data,active->label,referencesListPath(),caption,std::move(rows),std::move(description));
        const auto result=panel.run();
        if(result==-1) { setStatus(L"Jendela Ayat Terkait tidak bisa dibuka."); return; }
        if(panel.opening.empty()) {
            if(!panel.outcome.empty()) setStatus(panel.outcome);
            focusIfUseful(before); return;
        }
        const size_t first=panel.opening.front(), last=panel.opening.back();
        if(first>=locations.size()||last>=locations.size()) return;
        const auto [b,c]=locations[first];
        if(b<0||c<0) return;
        const bool oneChapter=locations[first]==locations[last];
        if(origin.book>=0&&origin.chapter>=0&&!samePosition(origin,Position{b,c,data.verses[first].number})) {
            history.push_back(origin); if(history.size()>30) history.erase(history.begin());
        }
        jump(b,c,data.verses[first].number,oneChapter?data.verses[last].number:0,false);
        focusIfUseful(reader);
        setStatus(std::wstring(oneChapter?L"Dibuka dari Ayat Terkait: ":L"Awal rentang Ayat Terkait dibuka: ")
            +bible::reference(data.verses[first])+L" · "+active->label);
    }
    void openStudy(bool dictionary,std::wstring word={},size_t selected=npos) {
        const HWND before=GetFocus();
        BibleStudyDialog panel(instance,window,data,active?active->label:L"Demo",dictionary,std::move(word),selected);
        const auto result=panel.run();
        if(result==-1) setStatus(L"Jendela bahan studi tidak bisa dibuka.");
        if(result!=IDOK||panel.opening>=locations.size()||panel.opening>=data.verses.size()) {
            focusIfUseful(before);return;
        }
        auto [b,c]=locations[panel.opening];
        if(b<0||c<0){focusIfUseful(before);return;}
        const auto& verse=data.verses[panel.opening];
        jump(b,c,verse.number);
        focusIfUseful(reader);
        setStatus(std::wstring(dictionary?L"Dibuka dari Kamus: ":L"Dibuka dari Tafsiran: ")+bible::reference(verse));
    }
    size_t lastParable=0;
    void openParables() {
        const HWND before=GetFocus();
        ParablesDialog panel(instance,window,data,active?active->label:L"Demo",lastParable,dataDir);
        const auto result=panel.run();
        lastParable=panel.rememberedIndex();
        if(result==-1) setStatus(L"Jendela Perumpamaan Yesus tidak bisa dibuka.");
        if(result!=IDOK||panel.opening>=locations.size()||panel.opening>=data.verses.size()) {
            focusIfUseful(before);return;
        }
        auto [b,c]=locations[panel.opening];
        if(b<0||c<0){focusIfUseful(before);return;}
        const auto& verse=data.verses[panel.opening];
        jump(b,c,verse.number);
        focusIfUseful(reader);
        setStatus(L"Dibuka dari Perumpamaan Yesus: "+bible::reference(verse));
    }
    int atlasEra=0,atlasSite=0;
    void openAtlas() {
        const HWND before=GetFocus();
        AtlasDialog panel(instance,window,data,active?active->label:L"Demo",dataDir,atlasEra,atlasSite);
        const auto result=panel.run();
        atlasEra=panel.eraIndex();atlasSite=panel.siteIndex();
        if(result==-1) setStatus(L"Jendela Peta Alkitab tidak bisa dibuka.");
        if(result!=IDOK||panel.opening>=locations.size()||panel.opening>=data.verses.size()) {
            focusIfUseful(before);return;
        }
        auto [b,c]=locations[panel.opening];
        if(b<0||c<0) {focusIfUseful(before);return;}
        const auto& verse=data.verses[panel.opening];
        jump(b,c,verse.number);
        focusIfUseful(reader);
        setStatus(L"Dibuka dari Peta Alkitab: "+bible::reference(verse));
    }
    void bulkReferences() {
        if(!active||active->demo) { setStatus(L"Pilih edisi Alkitab untuk mengumpulkan rujukan."); return; }
        const auto* sourceVerse=currentExactVerse();
        const HWND before=GetFocus();
        StudyReferencesDialog panel(instance,window,data,active->label,referencesListPath(),
            sourceVerse?bible::reference(*sourceVerse):L"");
        if(panel.run()==-1) setStatus(L"Jendela Kumpulkan Rujukan tidak bisa dibuka.");
        else if(!panel.outcome.empty()) setStatus(panel.outcome);
        focusIfUseful(before);
    }
    #include "verse_card_context.inl"
    void verseCard(std::optional<size_t> focus=std::nullopt) {
        if(!active||active->demo) {
            setStatus(L"Buka edisi Alkitab yang terpasang untuk membuat kartu ayat."); return;
        }
        std::vector<size_t> ids;
        if(focus) {
            if(*focus>=data.verses.size()) { setStatus(L"Ayat tidak tersedia."); return; }
            ids.push_back(*focus);
        } else if(!showingResults&&!spans.empty()) {
            DWORD first=0,last=0;
            SendMessageW(reader,EM_GETSEL,reinterpret_cast<WPARAM>(&first),reinterpret_cast<LPARAM>(&last));
            if(first>last) std::swap(first,last);
            if(first!=last) {
                for(const auto& span:spans)
                    if(static_cast<LONG>(last)>span.start&&static_cast<LONG>(first)<span.end) ids.push_back(span.index);
                if(ids.empty()) {
                    setStatus(L"Sorot teks ayat, bukan judul perikop, untuk membuat kartu."); return;
                }
            } else if(const auto* v=currentExactVerse();v&&v->number==at.verse&&selectedUntil>at.verse) {
                for(const auto& span:spans) {
                    const auto& selected=data.verses[span.index];
                    if(selected.number>=at.verse&&selected.number<=selectedUntil) ids.push_back(span.index);
                }
            }
        }
        if(ids.empty()) {
            if(const auto* v=currentExactVerse()) ids.push_back(static_cast<size_t>(v-data.verses.data()));
        }
        const auto payload=bible::format_selection_copy(data,ids,active->label);
        if(!payload) { setStatus(L"Pilih ayat yang tersedia untuk dibuatkan kartu."); return; }
        const auto separation=payload->text.find(L"\r\n");
        if(separation==std::wstring::npos) { setStatus(L"Ayat terpilih tidak bisa disiapkan."); return; }
        auto body=payload->text.substr(separation+2);
        if(body.size()>bible::verse_card::max_verse_length) {
            setStatus(L"Teks terlalu panjang untuk satu kartu. Pilih lebih sedikit ayat."); return;
        }
        const HWND before=GetFocus();
        VerseCardDialog panel(instance,window,bible::verse_card::Card{
            bible::verse_card::presets[bible::verse_card::default_preset].pixels,std::move(body),payload->reference,active->label});
        if(panel.run()==-1) setStatus(L"Jendela Buat Kartu Ayat tidak bisa dibuka.");
        else if(!panel.outcome.empty()) setStatus(panel.outcome);
        focusIfUseful(before);
    }
    void save() {
        if(settings.empty()||!active||!currentChapter()) return;
        std::error_code ec;
        fs::create_directories(settings.parent_path(),ec);
        if(ec) return;
        const std::wstring chapter=std::to_wstring(currentChapter()->number), verse=std::to_wstring(at.verse), size=std::to_wstring(textPt);
        const std::wstring topVerse=std::to_wstring(firstVisibleVerse());
        WritePrivateProfileStringW(L"reader",L"edition",active->label,settings.c_str());
        WritePrivateProfileStringW(L"reader",L"book",books[at.book].name.c_str(),settings.c_str());
        WritePrivateProfileStringW(L"reader",L"chapter",chapter.c_str(),settings.c_str());
        WritePrivateProfileStringW(L"reader",L"verse",verse.c_str(),settings.c_str());
        WritePrivateProfileStringW(L"reader",L"topVerse",topVerse.c_str(),settings.c_str());
        WritePrivateProfileStringW(L"reader",L"font",size.c_str(),settings.c_str());
    }
    void about() {
        std::wstring s=L"Alkitab Klasik\r\nPembaca desktop Windows · C++ native · offline\r\n\r\n";
        s+=active?active->credit:L"Tidak ada edisi aktif.";
        s+=L"\r\n\r\nCtrl+K: cari ayat. F3 / Shift+F3: hasil berikutnya / sebelumnya. Ctrl+C: salin teks dan referensi. Ctrl+D: tandai atau lepas penanda. Ctrl+Shift+D: daftar penanda. Ctrl+H: daftar bacaan terbaru.";
        MessageBoxW(window,s.c_str(),L"Tentang Alkitab Klasik",MB_OK|MB_ICONINFORMATION);
    }
    void command(int id,int notification) {
        if(syncing) return;
        if(id>=static_cast<int>(ID_BOOKMARK_BASE)&&static_cast<size_t>(id-ID_BOOKMARK_BASE)<MAX_BOOKMARKS) {
            openBookmark(static_cast<size_t>(id-ID_BOOKMARK_BASE));
            return;
        }
        if(id>=static_cast<int>(ID_RECENT_BASE)&&static_cast<size_t>(id-ID_RECENT_BASE)<MAX_RECENT) {
            openRecent(static_cast<size_t>(id-ID_RECENT_BASE));
            return;
        }
        switch(id) {
            case ID_EDITION: if(notification==CBN_SELCHANGE) switchEdition(static_cast<int>(SendMessageW(edition,CB_GETCURSEL,0,0)),false); break;
            case ID_QUERY: if(notification==EN_CHANGE) searchEdited(); break;
            case ID_SCOPE: if(notification==CBN_SELCHANGE) searchEdited(); break;
            case ID_OLD: case ID_NEW:
                if(notification==BN_CLICKED) {
                    showNew=id==ID_NEW; rebuildBooks();
                    if(!visibleBooks.empty()) jump(visibleBooks.front(),0);
                    else setStatus(L"Tidak ada kitab pada bagian ini untuk edisi aktif.");
                }
                break;
            case ID_BOOK:
                if(notification==LBN_SELCHANGE) {
                    LRESULT pos=SendMessageW(booksBox,LB_GETCURSEL,0,0);
                    if(pos>=0&&static_cast<size_t>(pos)<visibleBooks.size()) jump(visibleBooks[static_cast<size_t>(pos)],0);
                }
                break;
            case ID_CHAPTER:
                if(notification==LBN_SELCHANGE) {
                    LRESULT pos=SendMessageW(chaptersBox,LB_GETCURSEL,0,0);
                    if(pos>=0) jump(at.book,static_cast<int>(pos));
                }
                break;
            case ID_PREV_CH: moveChapter(-1); break;
            case ID_NEXT_CH: moveChapter(1); break;
            case ID_FIND: find(false); break;
            case ID_FIND_ALL: find(true); break;
            case ID_PREV_RESULT: moveMatch(-1); break;
            case ID_NEXT_RESULT: moveMatch(1); break;
            case ID_CLOSE_RESULTS: resultView(false); SetFocus(reader); break;
            case ID_GO_RESULT: openResult(); break;
            case ID_RESULTS: if(notification==LBN_DBLCLK) openResult(); break;
            case ID_TOOLS:
                if(readingOnly) setReadingMode(false);
                focusIfUseful(booksBox);
                break;
            case ID_TOOLS+1: focusFind(); break;
            case ID_TOOLS+2: copy(); break;
            case ID_TOOLS+3: bookmarks(); break;
            case ID_TOOLS+4: previousHistory(); break;
            case ID_TOOLS+5: fontChange(-1); break;
            case ID_TOOLS+6: fontChange(1); break;
            case ID_BOOKMARK_ADD: case ID_BOOKMARK_REMOVE: case ID_BOOKMARK_TOGGLE:
                changeBookmark(static_cast<UINT>(id)); break;
            case ID_RECENT_MENU: recentMenu(); break;
            case ID_RECENT_CLEAR: clearRecent(); break;
            case ID_READ_MODE: if(notification==BN_CLICKED) setReadingMode(!readingOnly); break;
            case ID_PERICOPES: togglePericopes(); break;
            case ID_VERSE_NOTE: verseNote(); break;
            case ID_VERSE_LISTS: verseLists(); break;
            case ID_EDITION_COMPARE: compareEditions(); break;
            case ID_RELATED: relatedVerses(); break;
            case ID_BULK_REFS: bulkReferences(); break;
            case ID_TOOLS+7: case ID_VERSE_CARD: verseCard(); break;
            case ID_ATLAS: openAtlas(); break;
            case ID_TOOLS+8: case ID_PARABLES: openParables(); break;
            case ID_DICTIONARY: openStudy(true); break;
            case ID_COMMENTARY: openStudy(false); break;
            case ID_GUIDE: guide(false); break;
            case ID_ABOUT: about(); break;
            case ID_QUIT: SendMessageW(window,WM_CLOSE,0,0); break;
        }
    }
};
}

int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR arguments,int show) {
    applyDpiAwareness();
    INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_STANDARD_CLASSES|ICC_WIN95_CLASSES};
    InitCommonControlsEx(&controls);
    const wchar_t* key=L"AlkitabKlasikReader";
    WNDCLASSEXW wc{};
    wc.cbSize=sizeof(wc); wc.style=CS_HREDRAW|CS_VREDRAW;
    wc.lpfnWndProc=Reader::dispatch; wc.hInstance=inst;
    wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(101));
    if(!wc.hIcon) wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
    wc.hIconSm=wc.hIcon; wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.hbrBackground=nullptr; wc.lpszClassName=key;
    if(!RegisterClassExW(&wc)) return 1;
    Reader app(inst);
    HWND win=CreateWindowExW(WS_EX_CONTROLPARENT,key,L"Alkitab Klasik",
        WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,
        CW_USEDEFAULT,CW_USEDEFAULT,1080,690,nullptr,nullptr,inst,&app);
    if(!win) return 2;
    const int dpi=static_cast<int>(windowDpi(win));
    const RECT area=workArea(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST));
    const int workW=areaSpan(area.left,area.right,1080),workH=areaSpan(area.top,area.bottom,690);
    const int minW=std::min(MulDiv(695,dpi,96),workW),minH=std::min(MulDiv(420,dpi,96),workH);
    const int maxW=std::max(minW,workW-MulDiv(30,dpi,96)),maxH=std::max(minH,workH-MulDiv(30,dpi,96));
    const int preferredW=std::clamp(MulDiv(1080,dpi,96),minW,maxW);
    const int preferredH=std::clamp(MulDiv(690,dpi,96),minH,maxH);
    RECT first{};
    if(GetWindowRect(win,&first)) SetWindowPos(win,nullptr,
        areaOrigin(first.left,area.left,area.right,preferredW),
        areaOrigin(first.top,area.top,area.bottom,preferredH),preferredW,preferredH,SWP_NOACTIVATE|SWP_NOZORDER);
    ShowWindow(win,show); UpdateWindow(win);
    // Hidden/background launches and explicit unattended runs should never get
    // stuck behind a prompt or change the user's preference for the next launch.
    if(IsWindowVisible(win)&&!IsIconic(win)&&(!arguments||std::wstring_view(arguments)!=L"--no-guide"))
        app.guide(true);
    MSG msg{};
    BOOL rc;
    while((rc=GetMessageW(&msg,nullptr,0,0))>0) {
        if(app.key(msg)) continue;
        if(IsDialogMessageW(win,&msg)) continue;
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
    return rc<0?3:static_cast<int>(msg.wParam);
}
