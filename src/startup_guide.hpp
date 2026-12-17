#pragma once

// Include after ReadingDialog (keeps the same DPI and keyboard behavior).
class StartupGuideDialog final : public ReadingDialog {
public:
    StartupGuideDialog(HINSTANCE app, HWND parent, bool hidden)
        : ReadingDialog(app,parent,L"Panduan cepat",488,388),hideNext(hidden) {}

    bool hideNext;
private:
    static constexpr UINT guideTextId=1701, hideCheckId=1702;
    HWND intro=nullptr, guideText=nullptr, hideCheck=nullptr, startButton=nullptr;

    int minimumHeight() const override { return 300; }

    HWND controls() override {
        intro=ui(L"STATIC",L"Selamat datang! Ini cara cepat mulai membaca dan membuat kartu.",SS_NOPREFIX);
        guideText=ui(L"EDIT",
            L"1. Baca Alkitab\r\n"
            L"Pilih edisi, kitab, lalu pasal. Ketik rujukan (misalnya Yoh 3:16) atau kata di kotak Cari.\r\n\r\n"
            L"2. Buat Kartu Ayat\r\n"
            L"Klik kanan satu ayat atau sorot beberapa ayat lalu pilih Buat Kartu Ayat. Bisa juga lewat ikon Kartu Ayat atau Ctrl+Shift+G.\r\n\r\n"
            L"3. Simpan atau bagikan\r\n"
            L"Pilih ukuran dan gaya. Klik Simpan PNG, Salin gambar, atau Medsos. Untuk WhatsApp Web, pilih chat lalu tempel gambar dengan Ctrl+V.\r\n\r\n"
            L"4. Jelajahi Peta Alkitab\r\n"
            L"Buka Bahan > Peta Alkitab atau tekan Ctrl+Shift+M. Pilih zaman, klik sebuah tempat, lalu pilih Buka ayat.\r\n\r\n"
            L"Panduan ini bisa dibuka lagi lewat Info > Panduan cepat.",
            ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,guideTextId,WS_EX_CLIENTEDGE);
        hideCheck=ui(L"BUTTON",L"&Jangan tampilkan lagi",BS_AUTOCHECKBOX|WS_TABSTOP,hideCheckId);
        if(hideCheck) SendMessageW(hideCheck,BM_SETCHECK,hideNext?BST_CHECKED:BST_UNCHECKED,0);
        startButton=button(L"&Mulai baca",IDOK,true);
        return startButton;
    }

    void arrange(int width,int height) override {
        const int m=px(15), gap=px(10), row=px(30), buttonW=px(112);
        const int controlsY=std::max(m,height-m-row);
        const int bodyY=m+px(40);
        place(intro,m,m,width-2*m,px(34));
        place(guideText,m,bodyY,width-2*m,controlsY-bodyY-gap);
        place(hideCheck,m,controlsY,width-2*m-buttonW-gap,row);
        place(startButton,width-m-buttonW,controlsY,buttonW,row);
    }

    bool action(UINT id,UINT notification) override {
        if(id!=IDOK||notification!=BN_CLICKED) return false;
        if(hideCheck) hideNext=SendMessageW(hideCheck,BM_GETCHECK,0,0)==BST_CHECKED;
        finish(IDOK);
        return true;
    }
};

inline bool showStartupGuide(HINSTANCE instance, HWND owner, bool hidden) {
    StartupGuideDialog panel(instance,owner,hidden);
    return panel.run()==IDOK?panel.hideNext:hidden;
}
