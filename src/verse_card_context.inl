    // Keep RichEdit's selection intact: a secondary click changes the card's target,
    // not the reader caret. Keyboard context always uses the current selection.
    static LRESULT CALLBACK cardReaderProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR cookie) {
        auto* self=reinterpret_cast<Reader*>(cookie);
        if(msg==WM_NCDESTROY) RemoveWindowSubclass(h,cardReaderProc,id);
        if(msg==WM_RBUTTONDOWN||msg==WM_RBUTTONDBLCLK) { SetFocus(h); return 0; }
        if(msg==WM_RBUTTONUP) {
            POINT p{static_cast<short>(LOWORD(l)),static_cast<short>(HIWORD(l))};
            if(ClientToScreen(h,&p)) self->showVerseMenu(p,false);
            return 0;
        }
        if(msg==WM_CONTEXTMENU) {
            POINT p{static_cast<short>(LOWORD(l)),static_cast<short>(HIWORD(l))};
            self->showVerseMenu(p,p.x==-1&&p.y==-1);
            return 0;
        }
        return DefSubclassProc(h,msg,w,l);
    }
    std::optional<size_t> cardHit(POINT pt,LONG& pos) const {
        RECT area{};
        if(!ScreenToClient(reader,&pt)||!GetClientRect(reader,&area)||!PtInRect(&area,pt)) return {};
        pos=0;
        POINTL origin{-1,-1};
        if(rich) {
            POINTL local{pt.x,pt.y};
            pos=static_cast<LONG>(SendMessageW(reader,EM_CHARFROMPOS,0,reinterpret_cast<LPARAM>(&local)));
            if(pos<0) return {};
            SendMessageW(reader,EM_POSFROMCHAR,reinterpret_cast<WPARAM>(&origin),pos);
        } else {
            const auto hit=SendMessageW(reader,EM_CHARFROMPOS,0,MAKELPARAM(pt.x,pt.y));
            if(hit==-1) return {};
            const auto base=static_cast<LONG>(SendMessageW(reader,EM_LINEINDEX,HIWORD(hit),0));
            if(base<0) return {};
            pos=base+static_cast<WORD>(LOWORD(hit)-LOWORD(base));
            const auto where=SendMessageW(reader,EM_POSFROMCHAR,pos,0);
            if(where==-1) return {};
            origin.y=static_cast<short>(HIWORD(where));
        }
        // EM_CHARFROMPOS clamps points below the document to its last character.
        if(pt.y<origin.y-2||pt.y>origin.y+MulDiv(textPt+7,dpi,72)) return {};
        for(const auto& span:spans)
            if(pos>=span.start&&pos<=span.end) return span.index;
        return {};
    }
    static bool studyAlphabet(wchar_t c) {
        WORD type=0;
        if(GetStringTypeW(CT_CTYPE1,&c,1,&type)&&(type&C1_ALPHA)) return true;
        return (c>=0x0300&&c<=0x036f)||(c>=0x1ab0&&c<=0x1aff)||(c>=0x1dc0&&c<=0x1dff);
    }
    bool pointOnReaderGlyph(POINT screen,LONG cp,wchar_t glyph) const {
        if(cp<0||!ScreenToClient(reader,&screen)) return false;
        POINTL a{-1,-1},b{-1,-1};
        if(rich) {
            SendMessageW(reader,EM_POSFROMCHAR,reinterpret_cast<WPARAM>(&a),cp);
            SendMessageW(reader,EM_POSFROMCHAR,reinterpret_cast<WPARAM>(&b),cp+1);
        } else {
            const auto loc=[&](LONG p)->POINTL {
                const auto v=SendMessageW(reader,EM_POSFROMCHAR,p,0);
                return v==-1?POINTL{-1,-1}:POINTL{static_cast<short>(LOWORD(v)),static_cast<short>(HIWORD(v))};
            };
            a=loc(cp);b=loc(cp+1);
        }
        if(a.x<0||a.y<0||screen.y<a.y||screen.y>=a.y+MulDiv(textPt+5,dpi,72)) return false;
        if(b.y!=a.y||b.x<a.x) {
            HDC dc=GetDC(reader);
            if(!dc) return false;
            const auto old=readFont?SelectObject(dc,readFont):nullptr;
            SIZE size{};GetTextExtentPoint32W(dc,&glyph,1,&size);
            if(old) SelectObject(dc,old);ReleaseDC(reader,dc);
            b.x=a.x+std::max<LONG>(1,size.cx);
        }
        return screen.x>=a.x&&screen.x<b.x;
    }
    const Span* studySpan(LONG pos) const {
        for(const auto& span:spans) if(pos>=span.start&&pos<span.end&&span.index<data.verses.size()) return &span;
        return nullptr;
    }
    std::wstring studyToken(POINT screen,bool keyboard,LONG cp,DWORD first,DWORD last) const {
        if(showingResults||!active||active->demo) return {};
        if(first!=last&&(keyboard||(cp>=static_cast<LONG>(first)&&cp<static_cast<LONG>(last)))) {
            const auto* span=studySpan(static_cast<LONG>(first));
            if(!span||studySpan(static_cast<LONG>(last)-1)!=span||last-first>90) return {};
            const auto& v=data.verses[span->index];
            const auto start=span->start+static_cast<LONG>(std::to_wstring(v.number).size()+2);
            if(static_cast<LONG>(first)<start) return {};
            const auto selected=trim(v.text.substr(first-static_cast<DWORD>(start),last-first));
            if(selected.empty()||std::none_of(selected.begin(),selected.end(),studyAlphabet)||
               !std::all_of(selected.begin(),selected.end(),[](wchar_t ch){
                   return studyAlphabet(ch)||std::iswspace(ch)||ch==L'-'||ch==L'\''||ch==L'\u2019'||ch==L'\u2010';
               })) return {};
            return selected;
        }
        if(keyboard) cp=static_cast<LONG>(first);
        for(const LONG candidate:{cp,cp-1}) {
            const auto* span=studySpan(candidate);
            if(!span) continue;
            const auto& verse=data.verses[span->index];
            const auto start=span->start+static_cast<LONG>(std::to_wstring(verse.number).size()+2);
            if(candidate<start) continue;
            const size_t offset=static_cast<size_t>(candidate-start);
            if(offset>=verse.text.size()||(!keyboard&&!pointOnReaderGlyph(screen,candidate,verse.text[offset]))) continue;
            return std::wstring(biblestudy::wordAt(verse.text,offset,studyAlphabet));
        }
        return {};
    }
    void showVerseMenu(POINT pt,bool keyboard) {
        DWORD first=0,last=0;
        SendMessageW(reader,EM_GETSEL,reinterpret_cast<WPARAM>(&first),reinterpret_cast<LPARAM>(&last));
        if(first>last) std::swap(first,last);
        const POINT pointer=pt;
        LONG pos=-1;
        const auto hit=keyboard?std::optional<size_t>{}:cardHit(pt,pos);
        bool enabledCard=active&&!active->demo&&!showingResults&&!spans.empty()&&(keyboard||hit.has_value());
        std::optional<size_t> target;
        if(keyboard) {
            if(GetFocus()!=reader||!GetCaretPos(&pt)) pt={12,12};
            pt.y+=MulDiv(textPt+2,dpi,72);
            ClientToScreen(reader,&pt);
        } else if(enabledCard) {
            const auto v=data.verses[*hit].number;
            const auto* current=currentExactVerse();
            const bool range=first==last&&current&&current->number==at.verse&&selectedUntil>at.verse&&
                             v>=at.verse&&v<=selectedUntil;
            const bool selected=first!=last&&pos>=static_cast<LONG>(first)&&pos<static_cast<LONG>(last);
            if(!range&&!selected) target=*hit;
        }
        const auto word=studyToken(pointer,keyboard,pos,first,last);
        const auto* keyboardVerse=keyboard&&active&&!active->demo?currentExactVerse():nullptr;
        const size_t commentTarget=keyboardVerse?static_cast<size_t>(keyboardVerse-data.verses.data()):
                             hit&&active&&!active->demo?*hit:data.verses.size();
        HMENU menu=CreatePopupMenu();
        if(!menu) return;
        AppendMenuW(menu,MF_STRING|(enabledCard?MF_ENABLED:MF_GRAYED),ID_VERSE_CARD,L"Buat &Kartu Ayat...\tCtrl+Shift+G");
        const auto wordMenu=word.empty()?L"&Definisi (kamus)...":L"&Definisi: "+word+L"...";
        AppendMenuW(menu,MF_STRING,ID_DICTIONARY,std::wstring(wordMenu).c_str());
        AppendMenuW(menu,MF_STRING|(commentTarget<data.verses.size()?MF_ENABLED:MF_GRAYED),ID_COMMENTARY,L"&Tafsiran ayat ini...");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING|(first!=last?MF_ENABLED:MF_GRAYED),1,L"&Salin teks pilihan");
        AppendMenuW(menu,MF_STRING,2,L"&Pilih semua\tCtrl+A");
        const auto command=TrackPopupMenuEx(menu,TPM_RIGHTBUTTON|TPM_RETURNCMD,pt.x,pt.y,window,nullptr);
        DestroyMenu(menu);
        if(command==ID_VERSE_CARD&&enabledCard) verseCard(target);
        else if(command==ID_DICTIONARY) openStudy(true,word);
        else if(command==ID_COMMENTARY&&commentTarget<data.verses.size()) openStudy(false,{},commentTarget);
        else if(command==1) SendMessageW(reader,WM_COPY,0,0);
        else if(command==2) SendMessageW(reader,EM_SETSEL,0,-1);
    }
