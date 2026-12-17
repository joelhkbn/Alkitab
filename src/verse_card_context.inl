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
    void showVerseMenu(POINT pt,bool keyboard) {
        DWORD first=0,last=0;
        SendMessageW(reader,EM_GETSEL,reinterpret_cast<WPARAM>(&first),reinterpret_cast<LPARAM>(&last));
        if(first>last) std::swap(first,last);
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
        HMENU menu=CreatePopupMenu();
        if(!menu) return;
        AppendMenuW(menu,MF_STRING|(enabledCard?MF_ENABLED:MF_GRAYED),ID_VERSE_CARD,L"Buat &Kartu Ayat...\tCtrl+Shift+G");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING|(first!=last?MF_ENABLED:MF_GRAYED),1,L"&Salin teks pilihan");
        AppendMenuW(menu,MF_STRING,2,L"&Pilih semua\tCtrl+A");
        const auto command=TrackPopupMenuEx(menu,TPM_RIGHTBUTTON|TPM_RETURNCMD,pt.x,pt.y,window,nullptr);
        DestroyMenu(menu);
        if(command==ID_VERSE_CARD&&enabledCard) verseCard(target);
        else if(command==1) SendMessageW(reader,WM_COPY,0,0);
        else if(command==2) SendMessageW(reader,EM_SETSEL,0,-1);
    }
