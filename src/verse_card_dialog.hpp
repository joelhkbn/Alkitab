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
        Status=2176,Preview=2177,QuickSize=2180,CopyPicture=2186,WhatsApp=2187,Social=2188;
    static constexpr UINT_PTR RenderTimer=1;
    int minimumHeight() const override { return 440; }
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
    HWND shareLabel=nullptr,copyImage=nullptr,whatsapp=nullptr,social=nullptr,shareHint=nullptr;
    std::array<HWND,presetCount> quick{};
    void allowExport(bool canShare) {
        for(auto control:{save,copyImage,whatsapp,social}) EnableWindow(control,canShare);
    }
    bool currentImage() {
        const auto size=selectedSize();
        if(!image||!image->can_export()) return false;
        if(!size||*size!=renderedSize||selectedTheme()!=renderedTheme) { markStale(); return false; }
        return true;
    }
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
        const auto index=ratioIndex();
        for(size_t i=0;i<presetCount;i++)
            SendMessageW(quick[i],BM_SETCHECK,i==index?BST_CHECKED:BST_UNCHECKED,0);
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
        KillTimer(canvas,RenderTimer);
        image.reset();
        allowExport(false);
        showDimensions();
        status(L"Menyiapkan pratinjau...");
        InvalidateRect(canvas,nullptr,TRUE);
    }
    void renderPreview() {
        KillTimer(canvas,RenderTimer);
        const auto size=selectedSize();
        if(!size) {
            image.reset(); allowExport(false); InvalidateRect(canvas,nullptr,TRUE);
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
        allowExport(ok&&image->can_export());
        InvalidateRect(canvas,nullptr,TRUE);
        if(!ok) status(bible::verse_card::result_message(image->status));
        else if(!image->can_export()) status(bible::verse_card::result_message(Result::export_disabled));
        else status(L"Pratinjau siap. Pilih Simpan PNG atau bagikan gambar.");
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
    bool chooseSavePath() {
        if(!currentImage()) return false;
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
            return false;
        }
        const std::filesystem::path target(path.data());
        auto ext=target.extension().wstring();
        for(auto& c:ext) c=static_cast<wchar_t>(std::towlower(c));
        if(ext!=L".png") { status(L"Pilih nama yang diakhiri .png. Tidak ada berkas yang disimpan."); return false; }
        const auto result=bible::verse_card::save_png(*image,target);
        if(result!=Result::ok) { status(bible::verse_card::result_message(result)); return false; }
        outcome=L"Kartu ayat disimpan: "+target.filename().wstring();
        status(outcome);
        return true;
    }
    bool copyForSharing() {
        if(!currentImage()) return false;
        if(!bible::verse_card::copy_image(dialog,*image)) {
            status(L"Gambar belum tersalin. Coba lagi atau simpan PNG lalu lampirkan.");
            return false;
        }
        status(L"Gambar disalin. Tempel dengan Ctrl+V di aplikasi tujuan.");
        return true;
    }
    // Never include a verse, filename or private data in a URL. The user must
    // choose a recipient or post, paste/attach, then confirm in the destination.
    void shareTo(const wchar_t* address,bool useFile,const wchar_t* hint) {
        if(useFile?!chooseSavePath():!copyForSharing()) return;
        const auto opened=reinterpret_cast<INT_PTR>(ShellExecuteW(dialog,L"open",address,nullptr,nullptr,SW_SHOWNORMAL));
        if(opened>32) status(hint);
        else status(useFile?L"PNG sudah disimpan. Buka situs tujuan dan lampirkan file itu."
                           :L"Gambar disalin. Buka aplikasi tujuan dan tempel dengan Ctrl+V.");
    }
    void shareMenu() {
        if(!currentImage()) return;
        HMENU menu=CreatePopupMenu();
        if(!menu) { status(L"Menu tidak bisa dibuka. Pakai Salin gambar atau Simpan PNG."); return; }
        AppendMenuW(menu,MF_STRING,1,L"Facebook: salin gambar dan buka");
        AppendMenuW(menu,MF_STRING,2,L"Instagram: simpan PNG dan buka...");
        AppendMenuW(menu,MF_STRING,3,L"X: salin gambar dan buka");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,4,L"Salin gambar untuk aplikasi lain");
        RECT rect{}; GetWindowRect(social,&rect);
        const int choice=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_RIGHTALIGN|TPM_RIGHTBUTTON,
                                          rect.right,rect.bottom,dialog,nullptr);
        DestroyMenu(menu);
        switch(choice) {
        case 1: shareTo(L"https://www.facebook.com/",false,L"Facebook: buat postingan, tempel gambar (Ctrl+V), lalu periksa sebelum membagikan."); break;
        case 2: shareTo(L"https://www.instagram.com/",true,L"Instagram: pilih Buat, lalu unggah PNG yang baru disimpan."); break;
        case 3: shareTo(L"https://x.com/compose/post",false,L"X: tempel gambar (Ctrl+V), lalu periksa sebelum membagikan."); break;
        case 4: copyForSharing(); break;
        }
    }
    static LRESULT CALLBACK previewProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR cookie) {
        if(msg==WM_NCDESTROY) { KillTimer(hwnd,RenderTimer); RemoveWindowSubclass(hwnd,previewProc,id); }
        if(msg==WM_TIMER&&w==RenderTimer&&cookie) {
            reinterpret_cast<VerseCardDialog*>(cookie)->renderPreview(); return 0;
        }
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
        for(size_t i=0;i<presetCount;i++) {
            quick[i]=ui(L"BUTTON",bible::verse_card::presets[i].label,
                BS_AUTORADIOBUTTON|BS_PUSHLIKE|(i==0?WS_GROUP:0)|WS_TABSTOP,QuickSize+static_cast<UINT>(i));
        }
        ratio=ui(L"COMBOBOX",L"",WS_GROUP|WS_VSCROLL|WS_TABSTOP|CBS_DROPDOWNLIST,Ratio);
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
        shareLabel=ui(L"STATIC",L"Bagikan gambar",SS_LEFT);
        copyImage=button(L"Salin gambar",CopyPicture);
        whatsapp=button(L"WhatsApp Web",WhatsApp);
        social=button(L"Medsos...",Social);
        shareHint=ui(L"STATIC",L"Klik WhatsApp Web untuk menyalin gambar. Pilih chat, tempel (Ctrl+V), lalu periksa sebelum kirim.",SS_LEFT|SS_NOPREFIX);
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
        const int m=px(12),gap=px(7),footer=h-px(41);
        const bool side=w>=px(650);
        const bool tight=h<px(470);
        const int panelW=side?px(270):w-2*m;
        const int panelX=side?w-m-panelW:m;
        const int pair=(panelW-gap)/2;
        const int sectionY=px(39);
        const int bh=px(tight?23:28);
        place(heading,m,px(10),w-2*m,px(22));
        place(ratioLabel,panelX,sectionY,panelW,px(18));
        const int cols=side?3:6;
        for(size_t i=0;i<presetCount;i++) {
            const int col=static_cast<int>(i)%cols,row=static_cast<int>(i)/cols;
            const int x=panelX+col*(panelW+gap)/cols;
            const int right=panelX+(col+1)*(panelW+gap)/cols-gap;
            place(quick[i],x,sectionY+px(20)+row*(bh+px(4)),right-x,bh);
        }
        int y=sectionY+px(20)+(side?2:1)*(bh+px(4))+px(2);
        place(ratio,panelX,y,side?panelW:pair,px(220));
        if(side) y+=px(32);
        else place(styleLabel,panelX+pair+gap,sectionY,pair,px(18));
        if(custom()) {
            const int top=y+(side?0:px(29));
            place(widthLabel,panelX,top,pair,px(18));
            place(widthBox,panelX,top+px(18),pair,px(24));
            place(heightLabel,panelX+pair+gap,top,pair,px(18));
            place(heightBox,panelX+pair+gap,top+px(18),pair,px(24));
        }
        if(side) {
            if(custom()) y+=px(48);
            place(styleLabel,panelX,y,panelW,px(18));
            place(style,panelX,y+px(18),panelW,px(238));
            y+=px(48);
        } else {
            place(style,panelX+pair+gap,y,pair,px(238));
            y+=px(custom()?77:30);
        }
        const int labelWidth=side?panelW-px(133):pair;
        place(dimensions,panelX,y+px(4),labelWidth,px(21));
        place(refresh,panelX+labelWidth+gap,y,panelW-labelWidth-gap,bh);
        y+=bh+px(tight?6:16);
        if(side) {
            place(shareLabel,panelX,y,panelW,px(18));
            place(whatsapp,panelX,y+px(20),panelW,bh);
            place(social,panelX+pair+gap,y+px(25)+bh,pair,bh);
            place(copyImage,panelX,y+px(25)+bh,pair,bh);
            const int hintY=y+px(30)+2*bh;
            const int hintH=footer-hintY-px(2);
            ShowWindow(shareHint,hintH>=px(48)?SW_SHOWNA:SW_HIDE);
            place(shareHint,panelX,hintY,panelW,hintH);
            place(canvas,m,sectionY,panelX-m-gap,footer-sectionY-gap);
        } else {
            ShowWindow(shareLabel,SW_HIDE); ShowWindow(shareHint,SW_HIDE);
            const int third=(panelW-2*gap)/3;
            place(copyImage,panelX,y,third,bh);
            place(whatsapp,panelX+third+gap,y,third,bh);
            place(social,panelX+2*(third+gap),y,panelW-2*(third+gap),bh);
            const int yCanvas=y+bh+gap;
            place(canvas,m,yCanvas,panelW,footer-yCanvas-gap-px(34));
        }
        if(side) ShowWindow(shareLabel,SW_SHOWNA);
        place(feedback,m,side?footer:footer-px(34),side?w-2*m-px(188):w-2*m,px(34));
        place(save,w-m-px(180),footer,px(110),px(29));
        place(close,w-m-px(62),footer,px(62),px(29));
    }
    bool action(UINT id,UINT notification) override {
        if(!initialized) return false;
        if((id==Ratio||id==Style)&&notification==CBN_SELCHANGE) {
            if(id==Ratio) syncCustomFields();
            markStale(); renderPreview(); return true;
        }
        if((id==Width||id==Height)&&notification==EN_CHANGE) {
            markStale();
            if(!selectedSize()||!SetTimer(canvas,RenderTimer,230,nullptr)) renderPreview();
            return true;
        }
        if(notification!=BN_CLICKED) return false;
        if(id>=QuickSize&&id<QuickSize+presetCount) {
            SendMessageW(ratio,CB_SETCURSEL,id-QuickSize,0);
            syncCustomFields(); markStale(); renderPreview(); return true;
        }
        if(id==Refresh) { renderPreview(); return true; }
        if(id==Save) { chooseSavePath(); return true; }
        if(id==CopyPicture) { copyForSharing(); return true; }
        if(id==Social) { shareMenu(); return true; }
        if(id==WhatsApp) {
            shareTo(L"https://web.whatsapp.com/",false,
                    L"Gambar disalin. Pilih chat di WhatsApp, tempel (Ctrl+V), lalu periksa sebelum mengirim.");
            return true;
        }
        return false;
    }
};
