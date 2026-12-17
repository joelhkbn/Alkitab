#pragma once

// Include after the native ReadingDialog base. Before the unnamed application
// namespace, include <commdlg.h>, verse_card_model.hpp and verse_card_render.hpp.
class VerseCardDialog final : public ReadingDialog {
    using Card=bible::verse_card::Card;
    using Size=bible::verse_card::Size;
    using Theme=bible::verse_card::Theme;
    using Result=bible::verse_card::Result;
public:
    VerseCardDialog(HINSTANCE hInstance,HWND ownerWindow,Card selected)
      : ReadingDialog(hInstance,ownerWindow,L"Buat Kartu Ayat",905,650),content(std::move(selected)) {}
    std::wstring outcome;
private:
    static constexpr UINT Ratio=2170,Style=2171,Width=2172,Height=2173,Refresh=2174,Save=2175,
        Status=2176,Preview=2177;
    using Rendered=bible::verse_card::Rendered;
    struct ThemeChoice { Theme key; const wchar_t* name; };
    static constexpr ThemeChoice themeChoices[] = {
        {Theme::terang,L"Terang"}, {Theme::klasik,L"Klasik"}, {Theme::malam,L"Malam"},
        {Theme::sketsa,L"Sketsa"}, {Theme::kertas_lawas,L"Kertas Lawas"},
        {Theme::catatan_stabilo,L"Catatan Stabilo"}, {Theme::serif_editorial,L"Serif Editorial"},
        {Theme::ilustrasi_hangat,L"Ilustrasi Hangat"}, {Theme::buku_spiral,L"Buku Spiral"}
    };
    static constexpr int defaultThemeIndex=3;
    static constexpr size_t presetCount=bible::verse_card::presets.size();
    Card content;
    std::optional<Rendered> image;
    Size renderedSize{};
    Theme renderedTheme=Theme::sketsa;
    bool initialized=false,previewAttached=false;
    HWND heading=nullptr,canvas=nullptr,ratioLabel=nullptr,ratio=nullptr,styleLabel=nullptr,style=nullptr;
    HWND widthLabel=nullptr,widthBox=nullptr,heightLabel=nullptr,heightBox=nullptr,dimensions=nullptr;
    HWND refresh=nullptr,save=nullptr,feedback=nullptr,close=nullptr;
    static void comboItem(HWND control,const wchar_t* text) {
        SendMessageW(control,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text));
    }
    size_t ratioIndex() const {
        const auto i=SendMessageW(ratio,CB_GETCURSEL,0,0);
        return i<0?0:static_cast<size_t>(i);
    }
    bool custom() const { return ratioIndex()>=presetCount; }
    Theme selectedTheme() const {
        const auto index=SendMessageW(style,CB_GETCURSEL,0,0);
        return index>=0 && static_cast<size_t>(index)<std::size(themeChoices)
            ? themeChoices[index].key : themeChoices[defaultThemeIndex].key;
    }
    static int positive(const std::wstring& value) {
        if(value.empty()||value.size()>6) return 0;
        int result=0;
        for(wchar_t c:value) {
            if(c<L'0'||c>L'9') return 0;
            result=result*10+(c-L'0');
        }
        return result;
    }
    std::optional<Size> selectedSize() const {
        const auto index=ratioIndex();
        if(index<presetCount) return bible::verse_card::presets[index].pixels;
        const auto w=positive(textOf(widthBox,7)),h=positive(textOf(heightBox,7));
        if(index==presetCount) return bible::verse_card::custom_ratio(w,h);
        const Size value{w,h};
        return bible::verse_card::valid_size(value)?std::optional<Size>{value}:std::nullopt;
    }
    void status(const std::wstring& text) { SetWindowTextW(feedback,text.c_str()); }
    void showDimensions() {
        if(const auto value=selectedSize()) {
            const auto label=std::to_wstring(value->width)+L" × "+std::to_wstring(value->height)+L" piksel";
            SetWindowTextW(dimensions,label.c_str());
        } else SetWindowTextW(dimensions,L"Ukuran belum valid");
    }
    void syncCustomFields() {
        const bool active=custom();
        const bool ratioMode=ratioIndex()==presetCount;
        SetWindowTextW(widthLabel,ratioMode?L"Rasio A":L"Lebar");
        SetWindowTextW(heightLabel,ratioMode?L"Rasio B":L"Tinggi");
        for(const HWND h:{widthLabel,widthBox,heightLabel,heightBox}) ShowWindow(h,active?SW_SHOWNA:SW_HIDE);
        RECT bounds{};
        if(GetClientRect(dialog,&bounds)) arrange(static_cast<int>(bounds.right),static_cast<int>(bounds.bottom));
    }
    void markStale() {
        if(!initialized) return;
        image.reset();
        EnableWindow(save,FALSE);
        showDimensions();
        status(L"Pengaturan berubah. Perbarui pratinjau sebelum menyimpan.");
        InvalidateRect(canvas,nullptr,TRUE);
    }
    void renderPreview() {
        const auto size=selectedSize();
        if(!size) {
            image.reset(); EnableWindow(save,FALSE); InvalidateRect(canvas,nullptr,TRUE);
            status(L"Isi ukuran yang valid: 240–4096 piksel per sisi, rasio maksimal 8:1.");
            return;
        }
        if(!previewAttached) { status(L"Jendela pratinjau tidak bisa dibuka."); return; }
        Card request=content;
        request.size=*size;
        renderedTheme=selectedTheme();
        renderedSize=*size;
        image.emplace(bible::verse_card::render_card(request,renderedTheme));
        showDimensions();
        const bool ok=image->status==Result::ok;
        EnableWindow(save,ok&&image->can_export());
        InvalidateRect(canvas,nullptr,TRUE);
        if(!ok) status(bible::verse_card::result_message(image->status));
        else if(!image->can_export()) status(bible::verse_card::result_message(Result::export_disabled));
        else status(L"Pratinjau siap. Simpan PNG hanya ke lokasi yang kamu pilih.");
    }
    static std::wstring defaultFile(const std::wstring& source) {
        std::wstring name=L"Kartu Ayat - ";
        for(wchar_t c:source) {
            if(name.size()>=108) break;
            if(c>=L' '&&std::wstring_view(L"<>:\"/\\|?*").find(c)==std::wstring_view::npos) name.push_back(c);
            else name.push_back(L'-');
        }
        while(!name.empty()&&(name.back()==L'.'||name.back()==L' ')) name.pop_back();
        return name+L".png";
    }
    void chooseSavePath() {
        const auto s=selectedSize();
        if(!image||image->status!=Result::ok||!image->can_export()) return;
        if(!s||*s!=renderedSize||selectedTheme()!=renderedTheme) { markStale(); return; }
        std::vector<wchar_t> path(32768,L'\0');
        const auto suggested=defaultFile(content.reference);
        std::copy(suggested.cbegin(),suggested.cend(),path.begin());
        OPENFILENAMEW picker{};
        picker.lStructSize=sizeof(picker);
        picker.hwndOwner=dialog;
        picker.lpstrTitle=L"Simpan kartu ayat sebagai PNG";
        picker.lpstrFilter=L"Gambar PNG (*.png)\0*.png\0\0";
        picker.lpstrFile=path.data();
        picker.nMaxFile=static_cast<DWORD>(path.size());
        picker.lpstrDefExt=L"png";
        picker.Flags=OFN_EXPLORER|OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
        if(!GetSaveFileNameW(&picker)) {
            if(CommDlgExtendedError()!=0) status(L"Lokasi simpan tidak bisa dibuka. Coba lagi.");
            return;
        }
        const std::filesystem::path target(path.data());
        auto ext=target.extension().wstring();
        for(auto& c:ext) c=static_cast<wchar_t>(std::towlower(c));
        if(ext!=L".png") { status(L"Pilih nama yang diakhiri .png. Tidak ada berkas yang disimpan."); return; }
        const auto result=bible::verse_card::save_png(*image,target);
        if(result!=Result::ok) { status(bible::verse_card::result_message(result)); return; }
        outcome=L"Kartu ayat disimpan: "+target.filename().wstring();
        status(outcome);
    }
    static LRESULT CALLBACK previewProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR cookie) {
        if(msg==WM_NCDESTROY) RemoveWindowSubclass(hwnd,previewProc,id);
        if(msg==WM_ERASEBKGND) return 1;
        if(msg==WM_PAINT&&cookie) {
            auto* self=reinterpret_cast<VerseCardDialog*>(cookie);
            PAINTSTRUCT ps{};
            HDC dc=BeginPaint(hwnd,&ps);
            if(dc) {
                RECT bounds{};
                GetClientRect(hwnd,&bounds);
                self->paintPreview(dc,bounds);
            }
            EndPaint(hwnd,&ps); return 0;
        }
        if(msg==WM_PRINTCLIENT&&cookie&&w) {
            auto* self=reinterpret_cast<VerseCardDialog*>(cookie);
            RECT bounds{};
            GetClientRect(hwnd,&bounds);
            self->paintPreview(reinterpret_cast<HDC>(w),bounds); return 0;
        }
        return DefSubclassProc(hwnd,msg,w,l);
    }
    void paintPreview(HDC dc,const RECT& bounds) const {
        FillRect(dc,&bounds,GetSysColorBrush(COLOR_3DFACE));
        RECT in=bounds;
        InflateRect(&in,-px(8),-px(8));
        if(in.right<=in.left||in.bottom<=in.top) return;
        if(image&&image->status==Result::ok&&bible::verse_card::draw_preview(dc,in,*image)) return;
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,GetSysColor(COLOR_WINDOWTEXT));
        wchar_t caption[]=L"Pratinjau kartu ayat";
        DrawTextW(dc,caption,-1,&in,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
    }
    HWND controls() override {
        const auto title=content.reference+L" · "+content.edition;
        heading=ui(L"STATIC",title.c_str(),SS_LEFT|SS_NOPREFIX);
        canvas=ui(L"STATIC",L"Pratinjau Kartu Ayat",SS_LEFT|WS_BORDER,Preview);
        previewAttached=SetWindowSubclass(canvas,previewProc,Preview,reinterpret_cast<DWORD_PTR>(this))!=FALSE;
        ratioLabel=ui(L"STATIC",L"Ukuran gambar",SS_LEFT);
        ratio=ui(L"COMBOBOX",L"",WS_VSCROLL|WS_TABSTOP|CBS_DROPDOWNLIST,Ratio);
        for(const auto& p:bible::verse_card::presets) {
            const std::wstring line=std::wstring(p.label)+L" · "+std::to_wstring(p.pixels.width)+L" × "+std::to_wstring(p.pixels.height);
            comboItem(ratio,line.c_str());
        }
        comboItem(ratio,L"Rasio khusus (A : B)");
        comboItem(ratio,L"Ukuran khusus (piksel)");
        SendMessageW(ratio,CB_SETCURSEL,bible::verse_card::default_preset,0);
        styleLabel=ui(L"STATIC",L"Gaya kartu",SS_LEFT);
        style=ui(L"COMBOBOX",L"",WS_VSCROLL|WS_TABSTOP|CBS_DROPDOWNLIST,Style);
        for(const auto& choice:themeChoices) comboItem(style,choice.name);
        SendMessageW(style,CB_SETCURSEL,defaultThemeIndex,0);
        widthLabel=ui(L"STATIC",L"Lebar",SS_LEFT);
        widthBox=ui(L"EDIT",L"1080",WS_TABSTOP|ES_NUMBER|ES_AUTOHSCROLL,Width,WS_EX_CLIENTEDGE);
        heightLabel=ui(L"STATIC",L"Tinggi",SS_LEFT);
        heightBox=ui(L"EDIT",L"1350",WS_TABSTOP|ES_NUMBER|ES_AUTOHSCROLL,Height,WS_EX_CLIENTEDGE);
        SendMessageW(widthBox,EM_SETLIMITTEXT,6,0); SendMessageW(heightBox,EM_SETLIMITTEXT,6,0);
        dimensions=ui(L"STATIC",L"",SS_LEFT|SS_NOPREFIX);
        refresh=button(L"Perbarui pratinjau",Refresh,true);
        feedback=ui(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,Status);
        save=button(L"Simpan PNG…",Save);
        close=button(L"Tutup",IDCANCEL);
        SendMessageW(dialog,DM_SETDEFID,Refresh,0);
        syncCustomFields();
        initialized=true;
        renderPreview();
        return ratio;
    }
    void arrange(int w,int h) override {
        const int m=px(13),gap=px(8),footer=h-px(42);
        place(heading,m,m,w-2*m,px(27));
        const bool side=w>=px(650);
        const bool own=custom();
        const int panelW=side?px(239):w-2*m;
        const int panelX=side?w-m-panelW:m;
        const int sectionY=px(43);
        const int yRatio=sectionY+px(18);
        const int yStyle=side?sectionY+px(67):yRatio;
        const int yCustom=side?sectionY+px(104):sectionY+px(52);
        const int pairW=(panelW-gap)/2;
        const int optionsW=side?panelW:pairW;
        const int styleX=side?panelX:panelX+pairW+gap;
        place(ratioLabel,panelX,sectionY,optionsW,px(18));
        place(ratio,panelX,yRatio,optionsW,px(175));
        place(styleLabel,styleX,yStyle-px(18),optionsW,px(18));
        place(style,styleX,yStyle,optionsW,px(238));
        place(widthLabel,panelX,yCustom,pairW,px(18));
        place(widthBox,panelX,yCustom+px(18),pairW,px(24));
        place(heightLabel,panelX+pairW+gap,yCustom,pairW,px(18));
        place(heightBox,panelX+pairW+gap,yCustom+px(18),pairW,px(24));
        const int yAction=own?yCustom+px(48):yStyle+px(33);
        if(side) {
            place(dimensions,panelX,yAction,panelW,px(20));
            place(refresh,panelX,yAction+px(26),panelW,px(29));
            place(canvas,m,sectionY,panelX-m-gap,footer-sectionY-gap);
        } else {
            place(dimensions,panelX,yAction,optionsW,px(26));
            place(refresh,styleX,yAction,optionsW,px(26));
            const int yCanvas=yAction+px(33);
            place(canvas,m,yCanvas,w-2*m,footer-yCanvas-gap);
        }
        place(feedback,m,footer,w-2*m-px(188),px(36));
        place(save,w-m-px(180),footer,px(110),px(29));
        place(close,w-m-px(62),footer,px(62),px(29));
    }
    bool action(UINT id,UINT notification) override {
        if(!initialized) return false;
        if(id==Ratio&&notification==CBN_SELCHANGE) { syncCustomFields(); markStale(); return true; }
        if(id==Style&&notification==CBN_SELCHANGE) { markStale(); return true; }
        if((id==Width||id==Height)&&notification==EN_CHANGE) { markStale(); return true; }
        if(notification!=BN_CLICKED) return false;
        if(id==Refresh) { renderPreview(); return true; }
        if(id==Save) { chooseSavePath(); return true; }
        return false;
    }
};
