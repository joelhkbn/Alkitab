// Original, schematic scene illustrations; included inside namespace atlasart.
inline void drawKingdoms(Art& a,int era) {
    auto goldDust = [&](unsigned color,float floor) {
        for (int i=0; i<44; ++i) {
            const float x=static_cast<float>((i*157+17)%596+2);
            const float y=floor+static_cast<float>((i*47+9)%36);
            a.line(x,y,x+static_cast<float>(2+i%13),y,.7f,color);
        }
    };
    auto town = [&](float left,float base,float scale,unsigned shadow,unsigned stone,unsigned lit) {
        const auto block=[&](float x,float h,float w){
            a.rect(left+x*scale,base-h*scale,w*scale,h*scale,stone);
            a.rect(left+x*scale,base-h*scale,5*scale,h*scale,shadow);
            a.line(left+x*scale,base-h*scale,left+(x+w)*scale,base-h*scale,1.3f*scale,lit);
            a.rect(left+(x+w*.52f)*scale,base-(h-11)*scale,3.6f*scale,7*scale,shadow);
        };
        block(0,34,23); block(20,48,35); block(54,57,31); block(84,42,21);
        block(101,32,26); block(126,51,26); block(150,31,36);
        a.rect(left-4*scale,base-17*scale,193*scale,17*scale,stone);
        a.rect(left+84*scale,base-16*scale,17*scale,16*scale,shadow);
        a.oval(left+92.5f*scale,base-16*scale,8.5f*scale,5.f*scale,shadow);
        a.line(left-4*scale,base-17*scale,left+189*scale,base-17*scale,1.4f*scale,lit);
    };
    if (era==4) {
        a.sky(0x294965,0xf1bd78);
        a.oval(464,102,51,51,0xffd891); a.oval(464,102,39,39,0xffe6a9);
        a.poly({{0,193},{57,151},{118,159},{175,129},{239,157},{296,132},{365,156},{449,133},{509,157},{600,144},{600,300},{0,300}},0xaa8079);
        a.poly({{0,212},{100,178},{163,188},{234,157},{322,167},{347,191},{412,205},{600,180},{600,300},{0,300}},0x786777);
        a.poly({{0,255},{96,217},{159,222},{228,193},{285,185},{344,189},{400,218},{479,231},{600,213},{600,300},{0,300}},0x574b5b);
        town(166,194,1.25f,0x51435a,0xd39572,0xffcc91);
        a.rect(255,113,55,60,0xad7463); a.rect(260,102,44,13,0xe1a37d);
        a.rect(254,110,57,5,0xffcc96); a.rect(267,128,25,27,0x654859);
        for(int i=0;i<3;++i) a.rect(static_cast<float>(271+8*i),126,2.9f,28,0xe6ac85);
        a.poly({{0,272},{106,248},{183,251},{245,229},{334,224},{401,243},{527,248},{600,231},{600,300},{0,300}},0x3c3b4a);
        a.poly({{241,300},{260,267},{292,240},{283,212},{312,224},{327,245},{318,270},{338,300}},0x9e755e);
        goldDust(0x775a55,258);
        a.person(204,275,54,0x273746,0xd88d65); a.person(172,276,37,0x51465d,0xc08e74);
        a.person(229,263,34,0x81595e,0xd5a170);
    } else if (era==5) {
        a.sky(0x506982,0xf1b685);
        a.oval(308,86,32,32,0xffd99b);
        a.poly({{0,156},{105,120},{190,145},{247,134},{320,163},{383,137},{438,150},{526,119},{600,138},{600,300},{0,300}},0xa88b8d);
        a.poly({{0,148},{158,153},{226,181},{279,209},{310,235},{326,300},{0,300}},0x3d6668);
        a.poly({{600,154},{445,166},{392,188},{353,218},{320,247},{315,300},{600,300}},0xa66c5a);
        a.poly({{0,228},{94,200},{178,208},{225,229},{311,240},{286,300},{0,300}},0x295256);
        a.poly({{600,217},{505,206},{446,211},{390,234},{317,247},{330,300},{600,300}},0x7b4d4d);
        a.poly({{316,219},{333,226},{313,248},{320,261},{292,285},{289,300},{270,300},{282,276},{297,261},{294,247}},0xf2c38f);
        town(39,158,.95f,0x294356,0x86aaa2,0xe2c390);
        town(405,167,.86f,0x604453,0xd99b77,0xfbd3a1);
        a.poly({{107,96},{110,131},{107,131}},0x233b47);
        a.poly({{108,99},{143,100},{131,113},{107,110}},0x23606b);
        a.poly({{489,103},{492,140},{489,140}},0x523846);
        a.poly({{490,105},{524,107},{515,121},{490,118}},0xac554e);
        a.oval(36,241,16,6,0x598382); a.oval(575,246,20,6,0x9d6659);
        goldDust(0x9f806c,260);
    } else if (era==6) {
        a.sky(0x1d294c,0xae7787);
        a.oval(439,65,26,26,0xe6c6a9); a.oval(450,60,23,23,0x454360);
        for(int i=0;i<22;++i) {
            const float x=static_cast<float>((29+i*199)%593), y=static_cast<float>((17+i*71)%105);
            a.oval(x,y,(i%4==0)?1.5f:.7f,(i%4==0)?1.5f:.7f,0xd8bdd0);
        }
        a.poly({{0,177},{90,154},{155,163},{217,143},{290,162},{374,137},{467,146},{547,123},{600,139},{600,300},{0,300}},0x584766);
        a.rect(415,134,176,38,0x4b4261);
        a.rect(466,116,96,48,0x65516d); a.rect(482,97,66,29,0x74617b);
        a.rect(497,82,32,25,0x8b6980);
        a.line(499,86,529,86,1.8f,0xaf8792);
        for(int i=0;i<7;++i) a.rect(static_cast<float>(424+i*22),145,8,13,0x33364f);
        a.poly({{0,192},{132,187},{245,204},{367,188},{489,172},{600,180},{600,300},{0,300}},0x415c71);
        for(int i=0;i<35;++i) {
            const float y=187.f+static_cast<float>((i*19)%54), x=static_cast<float>((i*139+37)%603);
            a.line(x,y,x+static_cast<float>(8+i%18),y,1.f,(i%3==0)?0xa98ca0:0x678194);
        }
        a.poly({{0,216},{109,213},{189,228},{246,247},{359,260},{499,254},{600,267},{600,300},{0,300}},0x262e45);
        a.person(138,267,68,0x4e405d,0xb17982); a.person(191,277,56,0x63516f,0xa88ca2);
        a.person(95,263,48,0x433e61,0x86617c);
        for (int i=0;i<8;++i) {
            const float x=22.f+static_cast<float>(i*7), y=202.f+static_cast<float>((i*7)%19);
            a.line(x,262,x-9.f,y,1.5f,0x25263a); a.oval(x-9.f,y,2,5,0x403249);
        }
        goldDust(0x4a435d,264);
    } else if (era==7) {
        a.sky(0x587f88,0xf5d69f);
        a.oval(91,88,30,30,0xffdfa2);
        a.poly({{0,152},{69,113},{119,130},{174,115},{235,157},{294,135},{348,156},{423,140},{498,161},{600,131},{600,300},{0,300}},0xb49b87);
        a.poly({{0,194},{83,165},{158,170},{225,151},{294,173},{397,154},{467,173},{530,155},{600,170},{600,300},{0,300}},0x9d8c69);
        a.poly({{0,246},{117,210},{201,215},{282,201},{401,212},{507,180},{600,198},{600,300},{0,300}},0xc3a87c);
        for(int r=0;r<5;++r) {
            const float y=208.f-static_cast<float>(r*15), left=247.f+static_cast<float>(r%2*10);
            for(int j=0;j<9-r;++j) {
                const float x=left+j*31.f;
                a.rect(x,y,30,14,(j+r)%2==0?0xdba679:0xc9916c);
                a.line(x+1,y+1,x+28,y+1,1,0xf2c38f);
                a.line(x+1,y+13,x+29,y+13,1,0x996e59);
            }
        }
        a.poly({{0,273},{106,249},{227,263},{289,247},{408,252},{513,225},{600,237},{600,300},{0,300}},0x986a54);
        a.person(208,251,62,0x546968,0xd2a378);
        a.person(284,279,54,0x8a514a,0xe8b27c);
        a.person(510,246,45,0x686b5d,0xb88063);
        a.line(219,210,243,206,5,0xa27358); a.line(268,248,244,249,4,0xa27566);
        a.poly({{232,241},{255,240},{263,248},{238,251}},0xe0a87a);
        a.poly({{325,268},{353,267},{363,276},{330,279}},0xe2ac7b);
        a.poly({{363,275},{385,270},{398,279},{387,285},{365,285}},0xbf8969);
        goldDust(0xb9876a,263);
    }
}

inline void drawKingdomsPlace(Art& a, int era, int place) {
    if (place < 0 || era < 4 || era > 7 || place >= (era == 5 ? 8 : 7)) return;
    const unsigned deep = era==4?0x353141:era==5?0x263f48:era==6?0x252b45:0x49392e;
    const unsigned ink  = era==4?0xffdda2:era==5?0xf2d79e:era==6?0xc0d1e6:0xffd79b;
    const unsigned gem  = era==4?0xf0a37d:era==5?0x9fd2c2:era==6?0xbf8fa6:0xdd946c;
    if (era==6 && place==1) {
        drawKingdoms(a,6);
        // The people, not the buildings, are the focus of this scene.
        a.poly({{0,300},{32,261},{122,253},{221,266},{309,246},{409,272},{600,263},{600,300}},0x28293d);
        a.person(92,276,58,0x866075,0xc69eaa);
        a.person(143,281,80,0x534b69,0xd59c92);
        a.person(186,274,58,0x77607c,0xbb9ca9);
        a.person(226,286,86,0x4e4a63,0xc6aeb5);
        a.person(268,280,59,0x674d63,0xa9829b);
        a.person(302,266,48,0x706480,0xcba4a9);
        a.oval(249,281,12,7,0xa77975);
        a.line(241,279,256,279,1.2f,0xc09687);
        return;
    }
    const unsigned skyTop[4][8]={
        {0x86667a,0x465974,0x23314e,0x718d8c,0x4d6e85,0x617c72,0x6d5364,0},
        {0x728685,0x416b73,0x774d5d,0x9a7266,0x4f7f80,0x70717c,0x504852,0x616484},
        {0x624b59,0x242a4a,0x76828f,0x3b304c,0x705968,0x857175,0x4f4b66,0},
        {0x79698b,0x6d826c,0x3e4a66,0x927771,0x7a8874,0x657579,0x765e60,0}};
    const unsigned skyBottom[4][8]={
        {0xe9be8d,0xf4c17f,0x876d92,0xe5d298,0xd0c4a4,0xe3b88e,0xe6ae89,0},
        {0xdbbb98,0xbad5a4,0xecaa80,0xebc695,0xbacfc0,0xe3bf95,0xc58f7e,0xd7ad9c},
        {0xd59a84,0x8a697e,0xd1b8a7,0xa181a1,0xe5b29f,0xe4b37e,0xba8b92,0},
        {0xe5bc8d,0xe9ce9b,0xb58b9f,0xe4bc93,0xd5d6a3,0xdcc6a9,0xe3b691,0}};
    const auto top=skyTop[era-4][place], bottom=skyBottom[era-4][place];
    a.sky(top,bottom);
    const float drift=static_cast<float>((place*23)%42), sunX=74.f+static_cast<float>((place*41)%153);
    a.oval(sunX,74+drift,era==6?22.f:29.f,era==6?22.f:29.f,ink);
    if(era==6 || (era==4 && place==2)) a.oval(sunX+10,68+drift,20,20,top);
    a.poly({{0,153+drift},{59,139},{109,157},{177,114+drift},{234,139},{273,157},{343,117+drift},{402,149},{492,125+drift},{600,150},{600,300},{0,300}},gem);
    a.poly({{0,205},{68,177+drift},{158,189},{236,162+drift},{318,190},{402,179},{489,184},{600,154+drift},{600,300},{0,300}},top);
    a.poly({{0,250},{77,237},{149,226+drift},{242,214},{358,243},{466,229},{600,225},{600,300},{0,300}},deep);
    if ((era==5 && (place==4 || place==7)) || (era==6 && (place==2 || place==5))) {
        a.poly({{0,246},{87,220},{190,217},{280,208},{320,215},{224,235},{129,236},{50,263},{0,268}},0x6e9c9e);
        for(int i=0;i<9;++i) a.line(static_cast<float>(8+i*23),247-static_cast<float>((i*7)%20),static_cast<float>(27+i*23),247-static_cast<float>((i*7)%20),.9f,ink);
    } else {
        a.poly({{37,300},{157,245},{219,227},{303,235},{252,253},{191,300}},gem);
    }
    for(int i=0;i<25;++i){
        const float x=static_cast<float>((i*147+31)%220),y=static_cast<float>(255+(i*13)%42);
        a.line(x,y,x+3+i%11,y,.55f,top);
    }
    if(era==6 && place==3) {
        // A formal hall, distinct from the exterior camp and neighboring places.
        a.rect(0,0,600,38,deep);
        for(int i=0;i<4;++i) {
            const float x=static_cast<float>(31+i*158);
            a.rect(x,26,26,219,deep);
            a.rect(x-3,23,32,10,gem);
            a.rect(x-4,231,34,10,gem);
            a.rect(x+4,39,4,189,top);
        }
        a.poly({{0,275},{118,245},{482,245},{600,275},{600,300},{0,300}},0x6c4c62);
        a.poly({{134,300},{219,245},{393,245},{472,300}},0x98677b);
    }
    if(era==4 && place==2) {
        for(int i=0;i<26;++i){
            const float x=static_cast<float>((i*67+9)%560);
            const float y=16.f+static_cast<float>((i*23)%114);
            a.oval(x,y,i%6==0?1.7f:.7f,i%6==0?1.7f:.7f,ink);
        }
    }
    if(era==7 && place==2) {
        a.poly({{0,225},{117,180},{188,193},{186,214},{87,254},{0,264}},0xac8180);
        for(int i=0;i<4;++i) {
            const float x=55.f+i*27.f;
            a.rect(x,99,9,103,gem); a.rect(x-3,96,15,5,ink);
        }
        a.line(46,98,164,98,4,deep); a.line(44,202,156,202,3,ink);
    }
    const float left=143.f+static_cast<float>((place*29)%100), rise=era==6&&place==3?37.f:47.f;
    constexpr float scale=1.86f;
    auto r=[&](float x,float y,float w,float h,unsigned c){a.rect(left+x*scale,rise+y*scale,w*scale,h*scale,c);};
    auto o=[&](float x,float y,float rx,float ry,unsigned c){a.oval(left+x*scale,rise+y*scale,rx*scale,ry*scale,c);};
    auto l=[&](float x,float y,float xx,float yy,float w,unsigned c){a.line(left+x*scale,rise+y*scale,left+xx*scale,rise+yy*scale,w*scale,c);};
    const auto citadel=[&](float x,float y,int count,bool peaks) {
        for (int i=0;i<count;++i) {
            const float q=x+i*26.f, h=(i==1?41.f:27.f);
            r(q,y-h,24,h,ink); r(q+4,y-h+6,5,9,deep);
            if(peaks) { r(q,y-h-6,7,6,ink); r(q+16,y-h-6,8,6,ink); }
        }
        r(x-5,y-9,count*26.f+8,12,gem);
    };
    const auto flag=[&](float x,float y,bool reverse,unsigned c) {
        l(x,y,x,y+32.f,2.4f,ink);
        l(x,y+1,x+(reverse?-25.f:25.f),y+6.f,4.3f,c);
        l(x,y+5,x+(reverse?-18.f:18.f),y+10.f,4.3f,c);
    };
    const auto ridge=[&](float x,float y,float w,unsigned c) {
        l(x,y,x+w*.32f,y-18,4,c); l(x+w*.32f,y-18,x+w*.62f,y-12,4,c); l(x+w*.62f,y-12,x+w,y,4,c);
    };
    const auto person=[&](float x,float y,float h,unsigned coat) {a.person(left+x*scale,rise+y*scale,h*scale,coat,ink);};
    const auto urn=[&](float x,float y) {
        r(x-8,y-18,16,6,gem); o(x,y,11,13,ink); r(x-7,y+7,14,4,gem);
    };
    const auto scroll=[&](float x,float y,float w) {
        r(x,y,w,35,ink); o(x,y+17,4,20,gem); o(x+w,y+17,4,20,gem);
        for (int i=0;i<3;++i) l(x+9,y+9+8.f*i,x+w-8,y+9+8.f*i,1.8f,deep);
    };
    const auto stonework=[&](float x,float y,int n) {
        for (int row=0;row<3;++row) for(int j=0;j<n-(row==2?1:0);++j)
            r(x+22.f*j+(row==1?7.f:0.f),y-row*12.f,19,9,(row+j)%2==0?ink:gem);
    };
    const auto star=[&](float x,float y,float s) {
        l(x-s,y,x+s,y,1.6f,ink); l(x,y-s,x,y+s,1.6f,ink);
    };
    if(era==4) switch(place) {
        case 0: // Hebron: anointing and kingship
            person(63,115,54,0xc68772); person(96,115,68,0xad8d8f);
            urn(95,38); l(89,51,76,62,2.6f,ink); o(75,65,2.3f,3.6f,gem);
            break;
        case 1: // Jerusalem: Zion and temple construction
            citadel(40,111,3,true); r(63,65,35,26,ink);
            l(57,66,81,49,3,gem); l(81,49,104,66,3,gem);
            r(74,70,11,23,deep); break;
        case 2: // Gibeon: Solomon's dream
            star(79,35,8); star(105,56,4); star(51,54,6);
            r(39,91,81,16,gem); o(51,82,10,9,ink); o(78,88,24,7,ink); break;
        case 3: // Gezer: gates and construction
            stonework(39,102,4); r(66,65,30,43,deep); o(81,63,15,13,deep);
            r(57,65,8,48,ink); r(97,65,8,48,ink); l(47,113,113,113,2,gem); break;
        case 4: // Megiddo: tell and route through the valley
            ridge(25,90,111,gem); ridge(29,105,103,ink); citadel(52,82,2,true);
            l(111,112,76,119,3,gem); l(76,119,52,126,3,gem); break;
        case 5: // Hazor: northern city works
            stonework(37,102,4); r(40,67,23,23,ink); r(91,59,24,29,ink);
            l(46,125,68,91,2.5f,gem); l(57,125,80,91,2.5f,gem);
            for(int j=0;j<4;++j) l(49.f+j*4,119.f-j*6,61.f+j*4,119.f-j*6,1.5f,gem); break;
        case 6: // Bethlehem: Samuel anoints David, before rule
            person(56,110,58,0x9a766a); person(93,110,49,0xdb9f76);
            urn(65,41); l(72,49,85,60,2.1f,ink); o(85,62,2,3,gem);
            o(113,108,12,5,ink); o(122,105,4,4,ink); break;
    }
    if(era==5) switch(place) {
        case 0: // Shechem: the meeting and division
            flag(58,47,true,gem); flag(96,47,false,0xdf9980);
            person(54,110,45,0x719a9b); person(100,110,45,0xa98476);
            l(78,81,75,90,2,ink); l(75,90,81,99,2,ink); l(81,99,77,111,2,ink); break;
        case 1: // Samaria: the northern capital founded on a hill
            ridge(27,108,108,gem); citadel(44,91,3,true); flag(78,41,false,gem); break;
        case 2: // Jerusalem: center of Judah
            citadel(43,103,3,true); ridge(19,115,120,gem);
            flag(85,41,false,0xe5a780); break;
        case 3: // Bethel: southern shrine associated with Jeroboam
        case 4: { // Dan: northern shrine; distinct natural surroundings
            const bool north=place==4;
            r(54,88,52,19,ink); r(48,84,64,7,gem); r(44,105,72,7,gem);
            o(79,73,15,7,ink); o(93,68,6,6,ink); l(91,62,88,56,1.8f,ink); l(96,62,100,57,1.8f,ink);
            for(int i=0;i<3;++i) if(north) l(41,116+i*5.f,118,116+i*5.f,1.8f,gem);
                else l(27+i*4.f,104,36+i*3.f,79+i*5.f,2.4f,gem);
            break;
        }
        case 5: // Tirzah: provisional view of the former northern seat
            ridge(19,109,115,gem); citadel(49,88,2,false);
            l(74,53,91,53,2.2f,ink); l(74,58,86,58,1.4f,ink); break;
        case 6: // Lachish: fortified Judean city
            citadel(35,105,4,true); stonework(43,112,3);
            l(12,119,51,104,5,gem); break;
        case 7: // Damascus: Aramean city and oasis
            citadel(43,103,3,false);
            for(int i=0;i<3;++i) l(35,110+i*5.f,120,111+i*5.f,1.4f,gem);
            l(116,96,119,60,3,gem); l(119,61,107,56,2,gem); l(119,61,130,54,2,gem); break;
    }
    if(era==6) switch(place) {
        case 0: // Jerusalem: ruined buildings, no depiction of violence
            stonework(37,108,4); r(61,74,13,22,gem); r(97,63,14,34,ink);
            l(61,68,54,53,4,gem); l(91,56,96,43,3,gem); l(105,58,114,47,3,gem); break;
        case 1: // Babylon: tiered city and exile
            for(int i=0;i<4;++i) r(38+i*10.f,96-i*13.f,85-i*20.f,13,(i%2)?ink:gem);
            l(35,114,123,114,2,ink); l(44,121,117,121,1.4f,gem); break;
        case 2: // Jericho plain: open lowland and uncertain pin
            ridge(22,72,113,gem); l(26,88,124,88,2,ink); l(31,107,119,107,2,gem);
            person(70,111,38,0x9a7d9e); person(88,114,35,0xb38287); break;
        case 3: // Riblah: presentation before the Babylonian king
            r(86,59,30,51,gem); r(80,89,40,8,ink);
            person(97,96,47,0xa1748c); person(55,110,54,0x877a9f); l(85,111,116,111,3,gem); break;
        case 4: // Mizpah: officers meet Gedaliah
            person(43,109,54,0x807799); person(71,105,61,0xab7b8a);
            person(98,108,51,0x7e92a4); r(51,87,50,7,gem); urn(78,78); break;
        case 5: // Tahpanhes: migration toward Egypt
            person(52,112,42,0xa1839d); person(75,111,35,0x9987a9);
            l(116,108,115,61,3,gem); l(115,61,102,55,2,ink);
            l(115,61,129,53,2,ink); l(115,64,126,63,2,ink);
            l(28,119,131,119,2,gem); break;
        case 6: // Lachish: last fortified cities during Babylonian pressure
            citadel(34,105,3,true); ridge(39,119,78,gem);
            l(101,114,133,100,4,gem); break;
    }
    if(era==7) switch(place) {
        case 0: // Babylon: Ezra begins the return journey
            for(int i=0;i<3;++i) r(38+i*8.f,84-i*11.f,50-i*16.f,11,gem);
            person(99,112,52,0xb4735d); scroll(61,90,27); break;
        case 1: // Jerusalem: restoration and rebuilding
            stonework(53,104,4); person(43,119,48,0x7e7775);
            r(55,83,18,6,ink); l(48,89,63,81,2.2f,gem); break;
        case 2: // Susa: Persian citadel and news reaching Nehemiah
            for(int i=0;i<3;++i) {
                r(42+i*17.f,48,6,57,gem); r(39+i*17.f,45,12,5,ink);
            }
            l(34,45,87,45,3,ink); l(37,109,95,109,3,ink);
            person(111,110,49,0xb78064); break;
        case 3: // Bethlehem: family return rolls, and village silhouette
            citadel(74,95,2,false); scroll(30,78,56); break;
        case 4: // Jericho: community contributes to the wall
            stonework(47,104,4); l(39,94,38,55,3,gem);
            l(38,55,27,48,2,ink); l(38,55,49,46,2,ink); l(38,57,51,55,2,ink); break;
        case 5: // Anathoth: origins recorded in the return list
            scroll(52,52,55); ridge(26,107,109,gem);
            o(47,99,3,4,ink); o(116,95,3,4,ink); break;
        case 6: // Tekoa: people assigned work on the repaired wall
            stonework(35,105,3); person(106,118,48,0xa87a63);
            l(117,86,129,68,3,gem); l(122,66,134,74,4,ink); break;
    }
}
