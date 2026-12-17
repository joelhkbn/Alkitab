// Native study dialogs; included by main.cpp after ReadingDialog and list helpers.
struct StudyReferenceRow {
    std::wstring reference, problem;
    std::vector<size_t> ids;
    size_t omitted=0;
};

std::wstring bulkReferenceProblem(const bible::BulkReference& row) {
    using S=bible::BulkReferenceStatus;
    switch(row.status) {
        case S::ready: return {};
        case S::invalid: return L"Format rujukan tidak dikenali.";
        case S::missing_book: return L"Kitab tidak tersedia di edisi ini.";
        case S::missing_chapter: return L"Pasal "+std::to_wstring(row.missing_chapter)+L" tidak tersedia di edisi ini.";
        case S::missing_verse: return L"Ayat "+std::to_wstring(row.missing_chapter)+L":"+std::to_wstring(row.missing_verse)+L" tidak tersedia di edisi ini.";
        case S::too_many_verses: return L"Rentang terlalu panjang. Pecah menjadi beberapa rujukan.";
    }
    return L"Rujukan tidak tersedia.";
}

StudyReferenceRow fromBulkReference(bible::BulkReference row) {
    std::wstring label=row.reference.empty()?row.input:row.reference;
    return {std::move(label),bulkReferenceProblem(row),std::move(row.verse_indices),row.omitted_verse_numbers};
}

bool copyStudyText(HWND owner,const std::wstring& text) {
    if(text.empty()) return false;
    HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,(text.size()+1)*sizeof(wchar_t));
    if(!memory) return false;
    auto *p=static_cast<wchar_t*>(GlobalLock(memory));
    if(!p) { GlobalFree(memory); return false; }
    std::copy(text.cbegin(),text.cend(),p); p[text.size()]=L'\0';
    GlobalUnlock(memory);
    if(!OpenClipboard(owner)) { GlobalFree(memory); return false; }
    const bool ok=EmptyClipboard()&&SetClipboardData(CF_UNICODETEXT,memory)!=nullptr;
    CloseClipboard();
    if(!ok) GlobalFree(memory);
    return ok;
}

class StudyReferencesDialog final : public ReadingDialog {
public:
    StudyReferencesDialog(HINSTANCE app,HWND owner,const bible::Data& activeData,std::wstring activeEdition,
                          fs::path listsFile,std::wstring initial)
      : ReadingDialog(app,owner,L"Kumpulkan Rujukan",750,550),data(activeData),edition(std::move(activeEdition)),
        file(std::move(listsFile)),inputSeed(std::move(initial)) {}
    StudyReferencesDialog(HINSTANCE app,HWND owner,const bible::Data& activeData,std::wstring activeEdition,
                          fs::path listsFile,std::wstring reference,std::vector<StudyReferenceRow> related,
                          std::wstring feedback)
      : ReadingDialog(app,owner,L"Ayat Terkait",740,485),data(activeData),edition(std::move(activeEdition)),
        file(std::move(listsFile)),relatedMode(true),sourceRef(std::move(reference)),initialStatus(std::move(feedback)),
        rows(std::move(related)) {}
    std::vector<size_t> opening;
    std::wstring outcome;
private:
    static constexpr UINT RelatedList=2150,RelatedPreview=2151,RelatedOpen=2152,RelatedDestination=2153,
        RelatedAdd=2154,RelatedStatus=2155;
    static constexpr UINT BulkInput=2160,BulkCheck=2161,BulkList=2162,BulkPreview=2163,BulkDestination=2164,
        BulkAdd=2165,BulkCopy=2166,BulkStatus=2167;
    static constexpr size_t maxClipboardChars=800000, maxPreviewChars=120000;
    const bible::Data& data;
    std::wstring edition;
    fs::path file;
    bool relatedMode=false, overLimit=false, initialized=false;
    std::wstring inputSeed,sourceRef,initialStatus,checkedInput;
    std::vector<StudyReferenceRow> rows;
    std::vector<std::wstring> destinations;
    HWND headline=nullptr,input=nullptr,check=nullptr,items=nullptr,preview=nullptr,destination=nullptr;
    HWND listLabel=nullptr,add=nullptr,mainAction=nullptr,feedback=nullptr,close=nullptr;
    void status(const std::wstring& text) { SetWindowTextW(feedback,text.c_str()); }
    const StudyReferenceRow* selected() const {
        const LRESULT i=SendMessageW(items,LB_GETCURSEL,0,0);
        return i>=0&&static_cast<size_t>(i)<rows.size()?&rows[static_cast<size_t>(i)]:nullptr;
    }
    static bool ready(const StudyReferenceRow& row) { return row.problem.empty()&&!row.ids.empty(); }
    bool allReady() const {
        return !overLimit&&!rows.empty()&&std::all_of(rows.cbegin(),rows.cend(),ready);
    }
    std::wstring chosenList() const {
        const LRESULT i=SendMessageW(destination,CB_GETCURSEL,0,0);
        return i>0&&static_cast<size_t>(i)<=destinations.size()?destinations[static_cast<size_t>(i)-1]:L"";
    }
    void actions() {
        const auto* r=selected();
        const bool usable=relatedMode?r&&ready(*r):allReady();
        EnableWindow(mainAction,usable);
        EnableWindow(add,usable&&!chosenList().empty());
    }
    void fillDestinations() {
        bible::verse_lists::Store stored;
        if(!file.empty()&&stored.load(file))
            for(const auto& c:stored.collections) destinations.push_back(c.name);
        const auto label=destinations.empty()?L"Belum ada daftar":L"Pilih daftar…";
        SendMessageW(destination,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label));
        for(const auto& name:destinations) SendMessageW(destination,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name.c_str()));
        SendMessageW(destination,CB_SETCURSEL,0,0);
        EnableWindow(destination,!destinations.empty());
        SetWindowTextW(listLabel,destinations.empty()?L"Daftar:":L"Simpan ke:");
    }
    bool appendText(std::wstring& text,const StudyReferenceRow& row,size_t cap) const {
        text+=row.reference+L" ("+edition+L")\r\n";
        if(!ready(row)) { text+=row.problem; return text.size()<=cap; }
        int chapter=-1; std::wstring_view previousBook;
        for(size_t i:row.ids) {
            if(i>=data.verses.size()) return false;
            const auto& v=data.verses[i];
            if(!previousBook.empty()&&(previousBook!=v.book||chapter!=v.chapter))
                text+=L"\r\n"+v.book+L" "+std::to_wstring(v.chapter)+L"\r\n";
            const auto body=windowsLines(v.text);
            if(text.size()+body.size()+16>cap) return false;
            text+=std::to_wstring(v.number)+L" "+body+L"\r\n";
            chapter=v.chapter; previousBook=v.book;
        }
        if(row.omitted>0) text+=L"\r\nBeberapa nomor ayat di dalam rentang tidak ada di edisi ini.";
        return text.size()<=cap;
    }
    void showPreview() {
        std::wstring rendered;
        if(const auto* row=selected()) {
            if(!appendText(rendered,*row,maxPreviewChars)) rendered+=L"\r\nPratinjau disingkat karena rentangnya sangat panjang.";
        } else rendered=relatedMode?L"Belum ada rujukan untuk dipratinjau.":L"Masukkan rujukan lalu klik Periksa.";
        SetWindowTextW(preview,rendered.c_str());
        SendMessageW(preview,EM_SETSEL,0,0); SendMessageW(preview,EM_SCROLLCARET,0,0);
        actions();
    }
    void fillRows() {
        SendMessageW(items,LB_RESETCONTENT,0,0);
        for(const auto& r:rows) {
            auto label=r.reference;
            if(!ready(r)) label+=L" · tidak tersedia";
            SendMessageW(items,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
        }
        if(!rows.empty()) SendMessageW(items,LB_SETCURSEL,0,0);
        showPreview();
    }
    std::wstring readInput() const {
        return textOf(input,static_cast<int>(bible::bulk_max_input)+1);
    }
    void invalidateBulk() {
        if(!initialized||relatedMode) return;
        checkedInput.clear();
        if(!rows.empty()||overLimit) { rows.clear(); overLimit=false; fillRows(); }
        status(L"Rujukan berubah. Klik Periksa lagi.");
    }
    bool checkedInputCurrent() {
        if(relatedMode||checkedInput==readInput()) return true;
        invalidateBulk();
        return false;
    }
    static LRESULT CALLBACK bulkEditProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR cookie) {
        if(msg==WM_NCDESTROY) RemoveWindowSubclass(hwnd,bulkEditProc,id);
        const LRESULT result=DefSubclassProc(hwnd,msg,w,l);
        // Multiline EDIT does not notify EN_CHANGE on WM_SETTEXT. Keep result
        // controls and preview current for accessibility/programmatic updates too.
        if(msg==WM_SETTEXT&&result&&cookie) reinterpret_cast<StudyReferencesDialog*>(cookie)->invalidateBulk();
        return result;
    }
    void resolve() {
        checkedInput=readInput();
        auto result=bible::resolve_bulk_references(data,checkedInput);
        rows.clear(); overLimit=result.limit_reached;
        for(auto& r:result.rows) rows.push_back(fromBulkReference(std::move(r)));
        fillRows();
        const auto good=std::count_if(rows.cbegin(),rows.cend(),ready);
        if(overLimit) status(L"Batas rujukan tercapai. Pecah input sebelum menyalin atau menyimpan.");
        else if(rows.empty()) status(L"Masukkan minimal satu rujukan, misalnya Yoh 3:16.");
        else if(static_cast<size_t>(good)!=rows.size()) status(std::to_wstring(good)+L" dari "+std::to_wstring(rows.size())+
            L" rujukan siap. Perbaiki yang tidak tersedia.");
        else status(std::to_wstring(good)+L" rujukan siap · "+edition+L".");
    }
    void addToList() {
        if(!checkedInputCurrent()) return;
        const auto title=chosenList();
        if(title.empty()) { status(L"Pilih satu Daftar Ayat yang sudah dibuat."); return; }
        const auto* row=selected();
        if(relatedMode?(!row||!ready(*row)):!allReady()) { status(L"Periksa rujukan yang tersedia sebelum menyimpan."); return; }
        bible::verse_lists::Store fresh;
        if(file.empty()||!fresh.load(file)) { status(L"Daftar tidak terbaca. Data lama tidak diubah."); return; }
        const auto* list=fresh.find(title);
        if(!list) { status(L"Daftar sudah berubah. Buka ulang untuk memilih lagi."); return; }
        std::set<size_t> included;
        std::vector<bible::verse_lists::Entry> pending;
        auto collect=[&](const StudyReferenceRow& r) {
            for(size_t id:r.ids) {
                if(id>=data.verses.size()||!included.insert(id).second) continue;
                const auto& v=data.verses[id];
                bible::verse_lists::Entry e{edition,v.book,v.chapter,v.number};
                if(!std::any_of(list->entries.cbegin(),list->entries.cend(),[&](const auto& old){return sameListEntry(old,e);}))
                    pending.push_back(std::move(e));
                if(pending.size()>bible::verse_lists::max_entries-list->entries.size()) return false;
            }
            return true;
        };
        const bool fits=relatedMode?collect(*row):std::all_of(rows.cbegin(),rows.cend(),collect);
        if(!fits) { status(L"Batas 120 ayat per daftar. Tidak ada ayat yang ditambahkan."); return; }
        if(pending.empty()) { status(L"Semua ayat ini sudah ada di daftar tersebut."); return; }
        const auto count=pending.size();
        for(auto& e:pending) if(!fresh.add_entry(title,std::move(e))) {
            status(L"Ayat tidak dapat ditambahkan. Data lama tidak diubah."); return;
        }
        if(!prepareUserData(file)||!fresh.save(file)) {
            status(L"Gagal menyimpan atau daftar berubah. Tidak ada data yang ditimpa."); return;
        }
        outcome=std::to_wstring(count)+L" ayat ditambahkan ke "+title+L" ("+edition+L").";
        status(outcome);
    }
    void copyAll() {
        if(!checkedInputCurrent()||!allReady()) return;
        std::wstring text;
        for(const auto& r:rows) {
            if(!text.empty()) text+=L"\r\n";
            if(!appendText(text,r,maxClipboardChars)) { status(L"Teks terlalu panjang. Salin dalam beberapa bagian."); return; }
        }
        if(!copyStudyText(dialog,text)) { status(L"Clipboard tidak bisa diisi. Coba lagi."); return; }
        status(std::to_wstring(rows.size())+L" rujukan disalin · "+edition+L".");
    }
    HWND controls() override {
        const auto title=relatedMode?sourceRef+L" · "+edition+L" | Referensi OpenBible.info":L"Edisi "+edition+L" · Pisahkan rujukan dengan titik koma atau baris baru.";
        headline=ui(L"STATIC",title.c_str(),SS_LEFT|SS_NOPREFIX);
        if(!relatedMode) {
            input=ui(L"EDIT",L"",WS_TABSTOP|WS_VSCROLL|ES_MULTILINE|ES_WANTRETURN|ES_AUTOVSCROLL,BulkInput,WS_EX_CLIENTEDGE);
            SendMessageW(input,EM_SETLIMITTEXT,static_cast<WPARAM>(bible::bulk_max_input)+1,0);
            SetWindowTextW(input,inputSeed.c_str());
            SetWindowSubclass(input,bulkEditProc,BulkInput,reinterpret_cast<DWORD_PTR>(this));
            check=button(L"Periksa",BulkCheck,true);
            SendMessageW(dialog,DM_SETDEFID,BulkCheck,0);
        }
        items=ui(L"LISTBOX",L"",WS_TABSTOP|WS_VSCROLL|WS_HSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,
                 relatedMode?RelatedList:BulkList,WS_EX_CLIENTEDGE);
        SendMessageW(items,LB_SETHORIZONTALEXTENT,static_cast<WPARAM>(px(620)),0);
        preview=ui(L"EDIT",L"",WS_TABSTOP|WS_VSCROLL|ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY|ES_NOHIDESEL,
                   relatedMode?RelatedPreview:BulkPreview,WS_EX_CLIENTEDGE);
        listLabel=ui(L"STATIC",L"Simpan ke:",SS_LEFT|SS_CENTERIMAGE);
        destination=ui(L"COMBOBOX",L"",WS_TABSTOP|WS_VSCROLL|CBS_DROPDOWNLIST,
                       relatedMode?RelatedDestination:BulkDestination);
        add=button(L"Tambah ke daftar",relatedMode?RelatedAdd:BulkAdd);
        feedback=ui(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,relatedMode?RelatedStatus:BulkStatus);
        mainAction=button(relatedMode?L"Buka ayat":L"Salin semua",relatedMode?RelatedOpen:BulkCopy);
        close=button(L"Tutup",IDCANCEL);
        fillDestinations(); fillRows(); initialized=true;
        if(relatedMode) status(initialStatus);
        else status(L"Contoh: Yoh 15:1–8; Gal 5:22–23; Mzm 1");
        return relatedMode?(rows.empty()?close:items):input;
    }
    void arrange(int w,int h) override {
        const int m=px(12),gap=px(7),listW=std::clamp(w/3,px(102),px(230)),detail=m+listW+gap;
        const int y=relatedMode?px(42):px(104), row=h-px(79),footer=h-px(41);
        place(headline,m,m,w-2*m,px(28));
        if(!relatedMode) {
            place(input,m,px(42),w-2*m-px(84),px(54));
            place(check,w-m-px(76),px(42),px(76),px(28));
        }
        place(items,m,y,listW,row-y-gap);
        place(preview,detail,y,w-detail-m,row-y-gap);
        place(listLabel,m,row,px(62),px(26));
        place(destination,m+px(64),row,w-2*m-px(189),px(155));
        place(add,w-m-px(118),row,px(118),px(27));
        place(feedback,m,footer,w-2*m-px(168),px(37));
        place(mainAction,w-m-px(162),footer,px(94),px(28));
        place(close,w-m-px(61),footer,px(61),px(28));
    }
    bool action(UINT id,UINT notification) override {
        if(!initialized) return false;
        if(id==(relatedMode?RelatedList:BulkList)&&notification==LBN_SELCHANGE) { showPreview(); return true; }
        if(id==(relatedMode?RelatedDestination:BulkDestination)&&notification==CBN_SELCHANGE) { actions(); return true; }
        if(id==BulkInput&&notification==EN_CHANGE) {
            invalidateBulk(); return true;
        }
        if((id==RelatedOpen&&notification==BN_CLICKED)||(id==RelatedList&&notification==LBN_DBLCLK)) {
            if(const auto* r=selected();r&&ready(*r)) { opening=r->ids; finish(RelatedOpen); }
            return true;
        }
        if(notification!=BN_CLICKED) return false;
        if(id==BulkCheck) { resolve(); return true; }
        if(id==BulkCopy) { copyAll(); return true; }
        if(id==RelatedAdd||id==BulkAdd) { addToList(); return true; }
        return false;
    }
};
