#pragma once
// This window is used both from the study menu and from a precise reader selection.
class BibleStudyDialog final : public ReadingDialog {
    enum : UINT { QUERY=2380,LIST,TITLE,BODY,INFO,REFERENCE,ALL,CREDITS };
    const bible::Data& data;
    const std::wstring edition;
    const bool dictionary;
    const std::wstring initialWord;
    const size_t initialVerse;
    bool exact,built=false,richBody=false;
    std::vector<size_t> visible;
    HWND heading=nullptr,query=nullptr,list=nullptr,title=nullptr,body=nullptr,info=nullptr,reference=nullptr,
         all=nullptr,credits=nullptr,open=nullptr,close=nullptr;
    HFONT strong=nullptr;
    UINT fontDpi=0;
    int minimumWidth() const override {return 520;}
    int minimumHeight() const override {return 365;}
    void setBody(const std::wstring& text,const std::vector<std::pair<LONG,LONG>>& sections) {
        SetWindowTextW(body,richBody?text.c_str():windowsLines(text).c_str());
        if(richBody) {
            SendMessageW(body,EM_SETSEL,0,-1);
            CHARFORMAT2W cf{};cf.cbSize=sizeof(cf);cf.dwMask=CFM_BOLD|CFM_COLOR|CFM_SIZE|CFM_FACE;
            wcscpy_s(cf.szFaceName,L"Segoe UI");cf.crTextColor=RGB(31,41,55);cf.yHeight=225;
            SendMessageW(body,EM_SETCHARFORMAT,SCF_SELECTION,reinterpret_cast<LPARAM>(&cf));
            PARAFORMAT2 pf{};pf.cbSize=sizeof(pf);pf.dwMask=PFM_LINESPACING|PFM_SPACEAFTER|PFM_SPACEBEFORE;
            pf.bLineSpacingRule=5;pf.dyLineSpacing=24;
            SendMessageW(body,EM_SETPARAFORMAT,0,reinterpret_cast<LPARAM>(&pf));
            for(size_t i=0;i<sections.size();++i) {
                SendMessageW(body,EM_SETSEL,sections[i].first,sections[i].second);
                cf.dwEffects=CFE_BOLD;cf.crTextColor=RGB(27,67,103);cf.yHeight=250;
                SendMessageW(body,EM_SETCHARFORMAT,SCF_SELECTION,reinterpret_cast<LPARAM>(&cf));
                pf.dySpaceBefore=i?145:0;pf.dySpaceAfter=35;
                SendMessageW(body,EM_SETPARAFORMAT,0,reinterpret_cast<LPARAM>(&pf));
            }
        }
        SendMessageW(body,EM_SETSEL,0,0);SendMessageW(body,EM_SCROLLCARET,0,0);
    }
    void selection() {
        const auto i=SendMessageW(list,LB_GETCURSEL,0,0);
        const bool found=i>=0&&static_cast<size_t>(i)<visible.size();
        std::wstring label,reading,line;
        std::vector<std::pair<LONG,LONG>> sections;
        auto section=[&](const wchar_t* name,const wchar_t* copy) {
            if(!reading.empty()) reading+=richBody?L"\r":L"\n\n";
            const LONG start=static_cast<LONG>(reading.size());
            reading+=name;
            sections.emplace_back(start,static_cast<LONG>(reading.size()));
            reading+=richBody?L"\r":L"\n";
            reading+=copy;
        };
        opening=data.verses.size();
        if(found) {
            const auto row=visible[static_cast<size_t>(i)];
            if(dictionary) {
                const auto& item=biblestudy::words[row];
                label=item.head;
                const std::wstring itemHeading=std::wstring(L"Definisi  /  ")+item.category;
                section(itemHeading.c_str(),item.definition);
                line=item.ref;
                if(item.another[0]) section(L"Lihat juga",item.another);
                opening=parables::firstVerse(data,item.ref);
            } else {
                const auto& entry=biblestudy::notes[row];
                label=entry.title;line=entry.ref;
                section(L"Konteks",entry.context);
                section(L"Pembacaan teks",entry.reading);
                section(L"Penerapan dan batas",entry.application);
                opening=exact&&initialVerse<data.verses.size()?initialVerse:parables::firstVerse(data,entry.ref);
            }
        } else if(exact&&dictionary) {
            label=L"Belum ada definisi";
            reading=L"Belum ada entri yang cocok untuk \""+initialWord+
                L"\". Coba kata lain di kotak pencarian atau pilih Semua.";
        } else if(exact&&initialVerse<data.verses.size()) {
            line=bible::reference(data.verses[initialVerse]);
            label=L"Belum ada tafsiran untuk "+line;
            reading=L"Kumpulan awal ini belum memiliki catatan yang mencakup ayat tersebut. Pilih Semua untuk mencari catatan lain.";
        } else {
            label=L"Tidak ada hasil";
            reading=L"Coba kata kunci yang lebih pendek atau pilih Semua.";
        }
        SetWindowTextW(title,label.c_str());
        SetWindowTextW(reference,(line.empty()?L"":L"Rujukan: "+line).c_str());
        setBody(reading,sections);
        EnableWindow(open,opening<data.verses.size());
        std::wstring state=std::to_wstring(visible.size())+L" dari "+
            std::to_wstring(dictionary?biblestudy::wordCount:biblestudy::noteCount)+(dictionary?L" istilah":L" catatan");
        if(exact&&!dictionary&&initialVerse<data.verses.size()) state+=L"  \u00b7  Ayat dipilih: "+bible::reference(data.verses[initialVerse]);
        else if(exact&&dictionary) state+=L"  \u00b7  Kata dipilih: "+initialWord;
        if(found&&opening>=data.verses.size()) state+=L"  \u00b7  Rujukan tidak tersedia di "+edition;
        SetWindowTextW(info,state.c_str());
    }
    void refresh() {
        visible.clear();SendMessageW(list,LB_RESETCONTENT,0,0);
        const auto text=textOf(query,144);
        if(dictionary) {
            for(size_t i=0;i<biblestudy::wordCount;++i) {
                const auto& e=biblestudy::words[i];
                if(exact?!biblestudy::exactWord(e,initialWord):!biblestudy::keyword(biblestudy::searchLine(e),text)) continue;
                visible.push_back(i);
            }
            const auto clue=parables::folded(exact?initialWord:text);
            std::sort(visible.begin(),visible.end(),[&](const auto a,const auto b){
                const auto* left=biblestudy::words[a].head;
                const auto* right=biblestudy::words[b].head;
                if(!clue.empty()) {
                    const bool hitLeft=parables::folded(left)==clue,hitRight=parables::folded(right)==clue;
                    if(hitLeft!=hitRight) return hitLeft;
                }
                return std::wstring_view(left)<std::wstring_view(right);
            });
            for(auto i:visible) SendMessageW(list,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(biblestudy::words[i].head));
        } else {
            bible::detail::Ref typed;
            const bool exactQuery=!exact&&bible::detail::parse_ref(text,typed)&&typed.chapter>0&&typed.first>0;
            for(size_t i=0;i<biblestudy::noteCount;++i) {
                const auto& e=biblestudy::notes[i];
                if(exact) {
                    if(initialVerse>=data.verses.size()||!biblestudy::covers(e,data.verses[initialVerse])) continue;
                } else if(exactQuery) {
                    if(!biblestudy::covers(e,{typed.book,typed.chapter,typed.first,L""})||
                       !biblestudy::covers(e,{typed.book,typed.last_chapter,typed.last,L""})) continue;
                } else if(!biblestudy::keyword(biblestudy::searchLine(e),text)) continue;
                visible.push_back(i);
                SendMessageW(list,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(e.title));
            }
        }
        if(!visible.empty()) SendMessageW(list,LB_SETCURSEL,0,0);
        selection();
    }
    HWND controls() override {
        heading=ui(L"STATIC",dictionary?L"Istilah, benda, tempat, dan kebiasaan dalam bacaan Alkitab.":
            L"Catatan studi pilihan. Periksa konteks, isi bacaan, dan penerapannya.",SS_LEFT|SS_NOPREFIX);
        query=ui(L"EDIT",dictionary?initialWord.c_str():L"",ES_AUTOHSCROLL|WS_TABSTOP,QUERY,WS_EX_CLIENTEDGE);
        SendMessageW(query,EM_SETLIMITTEXT,144,0);
        SendMessageW(query,EM_SETCUEBANNER,FALSE,reinterpret_cast<LPARAM>(dictionary?L"Cari istilah atau kata kunci":L"Cari judul, kata, atau rujukan"));
        all=button(L"&Semua",ALL);
        list=ui(L"LISTBOX",L"",LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_VSCROLL|WS_TABSTOP,LIST,WS_EX_CLIENTEDGE);
        title=ui(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,TITLE);
        const auto bodyStyle=ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY|WS_TABSTOP|WS_VSCROLL;
        body=ui(L"RICHEDIT50W",L"",bodyStyle,BODY,WS_EX_CLIENTEDGE);
        richBody=body!=nullptr;
        if(richBody) SendMessageW(body,EM_SETBKGNDCOLOR,0,RGB(255,255,255));
        else body=ui(L"EDIT",L"",bodyStyle,BODY,WS_EX_CLIENTEDGE);
        info=ui(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,INFO);
        reference=ui(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,REFERENCE);
        open=button(L"Buka &ayat",IDOK);
        credits=button(L"Su&mber",CREDITS);
        close=button(L"&Tutup",IDCANCEL);
        built=true;refresh();
        return exact?close:query;
    }
    void arrange(int width,int height) override {
        const int m=px(12),g=px(8),bar=px(26),full=width-2*m,head=px(22),y=m+head+bar+g*2;
        const int side=std::clamp(full*3/10,px(140),px(250)),right=m+side+g,rightW=width-m-right;
        const int bottom=height-m-bar,titleH=px(41),refH=px(23),foot=px(23);
        place(heading,m,m,full,head);place(query,m,m+head+g,full-px(90)-g,bar);
        place(all,width-m-px(90),m+head+g,px(90),bar);
        place(list,m,y,side,bottom-y-g);
        if(!strong||fontDpi!=dpi) {
            auto newFont=CreateFontW(-MulDiv(13,dpi,72),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                               OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
            if(newFont){SendMessageW(title,WM_SETFONT,reinterpret_cast<WPARAM>(newFont),TRUE);
                        if(strong) DeleteObject(strong);
                        strong=newFont;fontDpi=dpi;}
        }
        place(title,right,y,rightW,titleH);
        place(reference,right,y+titleH,rightW,refH);
        const int bodyY=y+titleH+refH;
        const int bodyH=bottom-bodyY-foot-g;
        place(body,right,bodyY,rightW,bodyH);
        if(richBody) {
            const int pad=px(9);
            RECT rc{};GetClientRect(body,&rc);
            rc.left+=pad;rc.right-=pad;rc.top+=pad;rc.bottom-=pad;
            if(rc.right>rc.left&&rc.bottom>rc.top)
                SendMessageW(body,EM_SETRECTNP,0,reinterpret_cast<LPARAM>(&rc));
        }
        place(info,right,bottom-foot,rightW,foot-g/2);
        place(credits,m,bottom,side,bar);
        place(open,right,bottom,rightW-px(90)-g,bar);
        place(close,width-m-px(90),bottom,px(90),bar);
    }
    bool action(UINT id,UINT note) override {
        if(!built) return false;
        if(id==QUERY&&note==EN_CHANGE){exact=false;refresh();}
        else if(id==LIST&&note==LBN_SELCHANGE) selection();
        else if(note==BN_CLICKED) {
            if(id==ALL) {exact=false;SetWindowTextW(query,L"");refresh();SetFocus(query);}
            else if(id==IDOK) {if(opening<data.verses.size()) finish(IDOK);}
            else if(id==CREDITS) MessageBoxW(dialog,L"Definisi dan tafsiran ini adalah catatan studi ringkas yang ditulis untuk Alkitab Klasik. "
                L"Ini bukan kamus lengkap atau tafsir resmi SABDA. Baca bagian Alkitab secara utuh dan pertimbangkan konteksnya.\r\n\r\n"
                L"Rujukan dibuka di edisi aktif. Untuk Alkitab Yang Terbuka (AYT) dari Yayasan Lembaga SABDA, lihat data\\NOTICES.txt.",
                L"Sumber bahan studi",MB_OK|MB_ICONINFORMATION);
            else return false;
        } else return false;
        return true;
    }
public:
    size_t opening=0;
    BibleStudyDialog(HINSTANCE app,HWND parent,const bible::Data& sourceData,std::wstring label,
                    bool words,std::wstring sought,size_t verse)
        :ReadingDialog(app,parent,words?L"Kamus Alkitab":L"Tafsiran Alkitab",800,520),
         data(sourceData),edition(std::move(label)),dictionary(words),initialWord(std::move(sought)),initialVerse(verse),
         exact(words?!initialWord.empty():verse<data.verses.size()) {}
    ~BibleStudyDialog() override {if(strong) DeleteObject(strong);}
};
