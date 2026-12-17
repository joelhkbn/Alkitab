// Original contextual scenes, not archaeological reconstructions.
inline void drawNT(Art& a, int era) {
    if (era == 8) { // Teaching on the shore of Galilee.
        a.sky(0x254A67,0xF5B78A);
        a.oval(443,89,37,37,0xFFDBA4);
        a.line(38,63,142,63,2,0xE9B49A);
        a.line(468,37,562,37,2,0xCE9FA2);
        a.poly({{0,163},{51,138},{109,151},{163,118},{215,130},{272,156},{327,136},{400,159},{462,122},{526,141},{600,109},{600,207},{0,207}},0x7D7789);
        a.poly({{0,172},{72,157},{146,171},{224,154},{290,182},{386,155},{452,172},{524,148},{600,163},{600,219},{0,219}},0x516E7E);
        a.rect(0,184,600,116,0x558D93);
        for (int i=0;i<12;++i) {
            const float x=282.f+float((i*83)%243), y=192.f+float(i*6);
            a.line(x,y,x+30.f+float((i*13)%48),y,1.7f,i%3==0?0xF1CFAD:0x86AFAB);
        }
        a.poly({{0,205},{95,194},{145,205},{195,210},{267,228},{319,254},{404,274},{600,291},{600,300},{0,300}},0xA68B69);
        a.poly({{0,232},{62,226},{115,233},{165,227},{254,245},{292,267},{379,289},{600,300},{0,300}},0x6D6553);
        a.poly({{448,204},{491,204},{483,211},{457,211}},0x394B50);
        a.line(468,205,468,183,1.7f,0x394B50);
        a.poly({{468,182},{469,201},{488,201}},0xD0B69C);
        a.oval(138,249,46,7,0x544F46);
        a.person(155,243,81,0xE8DAB6,0xA45747);
        a.line(166,192,192,182,3.1f,0x795442);
        a.oval(193,182,2.5f,2.5f,0x795442);
        a.person(77,254,38,0x554853,0x9F714F);
        a.person(105,241,32,0x705461,0xC29372);
        a.person(226,258,41,0x525963,0xA8764D);
        a.person(258,269,39,0x464956,0x8A7873);
        a.person(293,277,42,0x655056,0xA17464);
        for (int i=0;i<11;++i) {
            const float x=float((i*79)%505), y=272.f+float((i*11)%26);
            a.line(x,y,x+13,y-2,1.6f,0x958064);
        }
        a.poly({{0,292},{19,281},{33,288},{52,285},{77,300},{0,300}},0x414E46);
        return;
    }
    if (era == 9) { // An early assembly in a lamplit courtyard.
        a.sky(0x18313C,0x58606A);
        a.oval(369,62,19,19,0xEAD59F);
        for (int i=0;i<12;++i) a.oval(15.f+float((i*67)%578),22.f+float((i*31)%82),1.2f,1.2f,0xBDAC93);
        a.poly({{0,105},{102,99},{152,117},{205,109},{205,238},{0,238}},0x42505A);
        a.poly({{440,116},{517,108},{517,80},{600,96},{600,242},{440,242}},0x3E4A55);
        a.rect(0,0,96,300,0x5B4741);
        a.rect(504,0,96,300,0x5A4847);
        a.rect(77,0,38,260,0x85624F);
        a.rect(485,0,36,260,0x82614E);
        a.rect(104,14,393,19,0x805D4E);
        a.rect(0,242,600,58,0x665047);
        a.poly({{189,300},{303,212},{420,300}},0x8D6954);
        for (int i=0;i<6;++i) {
            const float y=249.f+float(i*9);
            a.line(0,y,600,y,1,0xA17C62);
        }
        for (int i=0;i<5;++i) {
            const float y=49.f+float(i*39), shift=i%2==0?23.f:41.f;
            a.line(0,y,112,y,1.8f,0xAA8166);a.line(shift,y,shift,y+39,1.8f,0xAA8166);
            a.line(490,y,600,y,1.8f,0xAA8166);a.line(490.f+shift,y,490.f+shift,y+39,1.8f,0xAA8166);
        }
        a.oval(298,244,142,28,0x795949);
        a.oval(299,213,31,31,0xBA7850);
        a.oval(299,213,22,22,0xD7985D);
        a.oval(299,213,13,13,0xE9AD67);
        a.person(143,259,72,0x68515C,0xA87E64);
        a.person(194,243,80,0xA16F56,0xC59975);
        a.person(243,234,64,0x586A65,0xA1A083);
        a.person(358,233,69,0x7D5A67,0xCA9769);
        a.person(410,248,84,0x696D59,0xC4AD84);
        a.person(458,264,61,0x8A6554,0xB48C71);
        a.oval(299,227,67,14,0x6C493E);
        a.oval(299,222,66,13,0xC09265);
        a.rect(257,227,6,31,0x6C493E);
        a.rect(333,227,6,31,0x6C493E);
        a.oval(300,221,15,5,0x6D5143);
        a.poly({{296,220},{295,214},{303,203},{306,216},{302,220}},0xFFE0A0);
        a.oval(275,221,8,3,0xE9BA7D);
        a.oval(325,221,8,3,0xD4A275);
        return;
    }
    if (era == 10) { // Voyage toward Cyprus.
        a.sky(0x2E697E,0xF5B57D);
        a.oval(115,127,38,38,0xFFE2A2);
        a.poly({{345,166},{432,137},{459,144},{512,117},{568,137},{600,120},{600,188},{346,186}},0x6E7173);
        a.poly({{369,172},{430,160},{453,166},{491,152},{542,157},{593,146},{600,153},{600,189},{369,189}},0x577176);
        a.rect(0,180,600,120,0x367985);
        a.poly({{0,233},{98,222},{184,236},{255,231},{319,243},{429,238},{500,250},{600,234},{600,300},{0,300}},0x28616E);
        a.poly({{0,274},{123,257},{230,274},{335,261},{458,276},{600,268},{600,300},{0,300}},0x214F61);
        for (int i=0;i<24;++i) {
            const float x=float((i*131)%519), y=188.f+float((i*17)%105);
            a.line(x,y,x+21.f+float((i*13)%45),y-1,1.7f,i%4==0?0xD7CC9A:0x579198);
        }
        a.poly({{177,218},{208,230},{438,231},{473,219},{450,239},{417,255},{261,255},{211,241}},0x664538);
        a.poly({{196,224},{218,232},{438,233},{457,227},{438,239},{224,239}},0xD19662);
        a.line(249,237,419,238,2.5f,0xF0B780);
        a.line(301,96,301,234,5,0x553A35);
        a.line(248,109,374,100,4,0x684A3D);
        a.line(257,106,202,226,1.6f,0x725147);
        a.line(376,101,451,230,1.6f,0x725147);
        a.poly({{250,111},{369,103},{354,140},{356,166},{377,191},{258,196},{258,150}},0xF2D59D);
        a.poly({{250,111},{284,109},{293,139},{291,170},{304,194},{258,196},{258,150}},0xCB9D72);
        a.line(277,156,348,153,2,0xC59670);
        a.line(271,175,355,171,1.7f,0xBA8B64);
        a.person(238,231,31,0x655050,0xA9725D);
        a.person(396,233,38,0x44535B,0xAB7756);
        a.person(421,232,26,0x65645E,0xD1A77B);
        a.poly({{304,107},{304,94},{332,99}},0xA85B46);
        a.line(172,244,224,242,2,0xB3C6AF);
        a.line(410,260,488,250,2,0xB3C6AF);
        a.arc(478,81,28,13,185,165,2,0x445C66);
        a.arc(502,81,28,13,185,165,2,0x445C66);
        return;
    }
    if (era != 11) return;
    // Philippi: the riverside meeting during Paul's second journey.
    a.sky(0x3E626B,0xC9D0A4);
    a.oval(426,81,30,30,0xEBDBAA);
    a.poly({{0,156},{70,127},{122,139},{192,98},{249,123},{327,99},{387,130},{464,111},{515,130},{600,96},{600,216},{0,216}},0x7C9F8B);
    a.poly({{0,160},{67,147},{152,158},{210,148},{267,166},{315,153},{383,168},{450,142},{543,122},{600,140},{600,228},{0,228}},0x668777);
    a.poly({{368,153},{433,147},{491,153},{600,139},{600,184},{370,178}},0x7A7662);
    a.rect(405,132,31,34,0xA49D7E);
    a.poly({{401,133},{420,121},{441,132}},0x926F5E);
    a.rect(467,127,31,33,0xADA382);
    a.poly({{463,129},{482,116},{504,128}},0x9C7762);
    a.rect(507,113,56,46,0xB1A586);
    a.poly({{502,114},{536,97},{568,114}},0x846E5F);
    for (int i=0;i<4;++i) a.rect(514.f+float(i*12),119,4,35,0x8D826A);
    a.poly({{0,177},{115,170},{256,177},{342,177},{433,189},{600,176},{600,300},{0,300}},0x536B58);
    a.poly({{415,181},{374,193},{276,211},{282,233},{351,251},{387,270},{341,300},{590,300},{559,268},{450,242},{374,225},{373,211},{451,185}},0x75A49D);
    a.poly({{318,229},{351,247},{428,269},{448,283},{434,300},{386,300},{399,283},{383,267},{329,249}},0x9DBDB0);
    a.poly({{0,236},{89,217},{164,223},{203,234},{265,239},{311,255},{324,274},{313,300},{0,300}},0x596952);
    a.poly({{0,276},{84,257},{156,257},{204,275},{274,280},{305,300},{0,300}},0x777457);
    a.line(0,66,33,252,13,0x3D5146);
    a.line(18,135,94,97,8,0x3D5146);
    a.oval(31,98,45,22,0x52745A);
    a.oval(84,95,41,25,0x506D54);
    a.oval(30,74,44,21,0x405E4B);
    a.person(117,264,76,0xD9C59B,0x896B58);
    a.person(165,262,61,0x72526C,0xAB8296);
    a.person(208,270,57,0x9F7860,0xD1AE7D);
    a.person(254,280,47,0x735C77,0x9986A1);
    for (int i=0;i<9;++i) {
        const float x=376.f+float((i*39)%148), y=244.f+float(i*6);
        a.line(x,y,x+22,y+1,1.5f,0xAFCABD);
    }
}



// Location scenes use shared scenery primitives; the chosen foreground refers to the pin's verse.
inline void ntPlaceStructure(Art& a,float x,float y,float w,float h,unsigned c,unsigned shadow,int roof=0) {
    a.rect(x,y,w,h,c);
    if (roof==1) a.poly({{x-5,y},{x+w*.5f,y-18},{x+w+5,y}},shadow);
    else {
        a.rect(x-3,y,w+6,4,shadow);
        a.rect(x+5,y-6,w*.42f,7,shadow);
    }
    a.poly({{x+w*.69f,y+4},{x+w,y+4},{x+w,y+h},{x+w*.69f,y+h}},shadow);
    a.rect(x+w*.34f,y+h*.58f,w*.15f,h*.43f,0x4A4948);
    a.rect(x+w*.17f,y+h*.22f,6,8,0x6B5A50);
}
inline void ntPlaceBoat(Art& a,float x,float y,float k,unsigned cloth) {
    a.poly({{x-84*k,y},{x+88*k,y},{x+55*k,y+18*k},{x-51*k,y+18*k}},0x60453B);
    a.line(x-70*k,y+5*k,x+68*k,y+5*k,2*k,0xDCA86E);
    a.line(x,y+3*k,x,y-104*k,3*k,0x5A473F);
    a.poly({{x-26*k,y-89*k},{x+51*k,y-91*k},{x+42*k,y-64*k},{x+56*k,y-37*k},{x-30*k,y-33*k},{x-22*k,y-60*k}},cloth);
    a.line(x-27*k,y-89*k,x+52*k,y-91*k,2*k,0x765D50);
    a.line(x+50*k,y-88*k,x+74*k,y,1.3f*k,0x806650);
    a.poly({{x,y-99*k},{x,y-110*k},{x+23*k,y-106*k}},0xA6554B);
}
inline void ntPlaceTree(Art& a,float x,float y,float k,unsigned leaf) {
    a.line(x,y,x-4*k,y-101*k,7*k,0x665044);
    a.line(x-3*k,y-60*k,x+35*k,y-80*k,4*k,0x665044);
    a.line(x-2*k,y-69*k,x-35*k,y-89*k,4*k,0x665044);
    a.oval(x-26*k,y-96*k,29*k,14*k,leaf);
    a.oval(x+23*k,y-90*k,30*k,14*k,leaf);
    a.oval(x+4*k,y-112*k,33*k,17*k,leaf);
}
inline void ntPlaceArch(Art& a,float x,float y,float w,float h,unsigned stone,unsigned dark) {
    a.rect(x,y,w,h,stone);
    a.oval(x+w*.5f,y+h*.58f,w*.28f,h*.23f,dark);
    a.rect(x+w*.22f,y+h*.58f,w*.56f,h*.43f,dark);
    a.rect(x-4,y,w+8,5,0xD9AD79);
    a.line(x,y+h*.18f,x+w,y+h*.18f,1.4f,0x987B68);
}
inline void ntPlaceWell(Art& a,float x,float y,unsigned stone) {
    a.rect(x-37,y-18,74,31,stone);
    a.oval(x,y-17,37,13,0xE2B485);
    a.oval(x,y-17,28,8,0x604D4E);
    a.oval(x,y+11,37,6,stone);
    a.line(x-34,y-2,x+34,y-2,1.5f,0xD4A078);
    a.line(x,y-2,x,y+10,1.5f,0xD4A078);
}
inline void drawNTPlace(Art& a,int era,int place) {
    // Each entry: environment, subject, position, palette variation.
    enum { Hill, Shore, Street, Hall, Road, River };
    enum { Manger, Home, Nets, Storm, Gate, Well, Tree, Sisters, Entry, Cliff,
           Crowd, Pulpit, Departure, Visit, Cloth, Host, Light, Arrival, Community,
           Sending, Dock, Scroll, Audience, Farewell, Courtyard, Hills, Reunion,
           NightDock, Island, Landing, Lydia, Discussion, Study, Columns, Workshop,
           Embark, Welcome };
    struct Scene {int land, event; float x; unsigned sky, glow, accent;};
    constexpr Scene jesus[]={
        {Hill,Manger,364,0x263C61,0xB6837B,0xE4B486},
        {Hill,Home,399,0x6F8690,0xF3C58A,0x987A55},
        {Shore,Nets,348,0x518D9D,0xC5CEAF,0xB28B5B},
        {Shore,Storm,320,0x2C435E,0x747F88,0xCDC1A1},
        {Street,Gate,364,0x777A9F,0xE0B998,0x8B746B},
        {Hill,Well,374,0x567F84,0xE7C68F,0x98745D},
        {Street,Tree,362,0xB18C7A,0xF1CA98,0x607551},
        {Hill,Sisters,366,0x7F7C9D,0xEDBEAA,0xAA826D},
        {Street,Entry,382,0x657B8B,0xF4CEA2,0x9A7759},
        {Hill,Cliff,349,0x697E8F,0xEDD1AD,0x988271},
    };
    constexpr Scene acts[]={
        {Street,Crowd,357,0xA67365,0xF1C082,0xB98962},
        {Street,Pulpit,367,0x737996,0xD8A88D,0x876D63},
        {Shore,Departure,337,0x4F818E,0xD5C296,0x8D6655},
        {Hill,Visit,348,0x7C918E,0xEBD0AA,0x9F8464},
        {Hall,Cloth,345,0x736B88,0xD4A9A0,0xB9866A},
        {Hall,Host,370,0x798A8D,0xEBC093,0x9E795D},
        {Road,Light,360,0x606677,0xF7D3A1,0xB28A5B},
        {Shore,Arrival,351,0x4D788C,0xE6B38F,0x907459},
        {Hall,Community,358,0x555B7D,0xD5A891,0xA98168},
    };
    constexpr Scene paul1[]={
        {Hall,Sending,365,0x696982,0xD5A181,0xAA7455},
        {Shore,Dock,372,0x4C889A,0xF0C48A,0x95765E},
        {Hall,Scroll,390,0x697586,0xE8CA95,0x9B7B5E},
        {Street,Audience,395,0x58758A,0xE5B399,0x896F64},
        {Street,Farewell,358,0x86829A,0xE9B593,0x8C735E},
        {Hall,Pulpit,377,0x777297,0xD9B591,0x917263},
        {Hall,Discussion,351,0x6E807E,0xE4BF87,0x93775F},
        {Street,Courtyard,355,0xA07A77,0xF0C68E,0xAD845A},
        {Road,Hills,372,0x668594,0xE7C89C,0x95926D},
        {Shore,Embark,321,0x406987,0xD6A891,0x896754},
    };
    constexpr Scene paul2[]={
        {Street,Departure,382,0x757F9D,0xEAC5A0,0x947A68},
        {Road,Hills,315,0x758E89,0xF2CCA1,0x9C885D},
        {Hill,Reunion,355,0x709298,0xE0C599,0x977A60},
        {Shore,NightDock,369,0x263957,0xA08291,0x806969},
        {Shore,Island,390,0x49869A,0xC8CCAE,0x668271},
        {Shore,Landing,326,0x778A9F,0xEFBC9B,0x8A755E},
        {River,Lydia,358,0x4C7280,0xDCDBBA,0x9B8164},
        {Street,Discussion,355,0x7D7893,0xE9C691,0x8C735F},
        {Hall,Study,346,0x585977,0xE4BD98,0x9C785F},
        {Street,Columns,363,0x6591A8,0xF2D1A0,0xAA8869},
        {Street,Workshop,348,0x8B8F96,0xEAC190,0xAA7D53},
        {Shore,Embark,358,0x507187,0xCCAB9C,0x8C725D},
        {Hall,Scroll,361,0x696B8E,0xDDB185,0x937460},
        {Shore,Welcome,350,0x5A7B91,0xE0BA95,0x826B59},
    };
    if (place<0) {drawNT(a,era);return;}
    const Scene* s=nullptr;
    if (era==8 && place<10) s=jesus+place;
    if (era==9 && place<9) s=acts+place;
    if (era==10 && place<10) s=paul1+place;
    if (era==11 && place<14) s=paul2+place;
    if (!s) {drawNT(a,era);return;}
    const int env=s->land, subject=s->event;
    const unsigned tint=s->accent;
    const float x=s->x;
    a.sky(s->sky,s->glow);
    a.oval(124.f+float((place*37)%261),76.f+float((place*5)%35),22,22,s->glow);
    for (int i=0;i<4;++i) {
        const float cx=float((place*41+i*167)%525), y=36.f+float((place*13+i*23)%64);
        a.line(cx,y,cx+45.f+float(i*7),y,1.2f,s->glow);
    }
    a.poly({{0,169},{83,134},{127,150},{187,112},{277,151},{337,143},{412,158},{474,131},{537,146},{600,126},{600,222},{0,222}},env==Shore?0x697E82:tint);
    a.poly({{0,179},{71,164},{144,170},{196,153},{250,163},{297,178},{380,150},{456,167},{533,153},{600,160},{600,230},{0,230}},0x777D70);
    if (env==Shore || env==River) {
        const unsigned water=subject==Storm?0x3A6175:0x598D92;
        a.rect(0,185,600,115,water);
        for (int i=0;i<17;++i) {
            const float px=float((i*107+place*17)%522), y=192.f+float((i*13)%102);
            a.line(px,y,px+27.f+float(i%4)*9,y-1,1.6f,i%4==0?s->glow:0x9DB4A4);
        }
        if (subject!=Storm) a.poly({{0,211},{138,204},{213,221},{282,229},{319,254},{383,267},{462,291},{600,300},{0,300}},tint);
        if (env==River) a.poly({{0,227},{181,211},{303,228},{409,257},{501,274},{519,300},{0,300}},0x64735A);
    } else {
        a.poly({{0,205},{153,180},{306,192},{452,179},{600,198},{600,300},{0,300}},tint);
        if (env==Road) {
            a.poly({{99,300},{186,251},{311,224},{379,188},{408,190},{373,219},{279,255},{222,300}},0xC9A787);
        } else {
            a.poly({{0,261},{151,224},{257,239},{454,221},{600,242},{600,300},{0,300}},0xBA9471);
        }
    }
    if (env==Street || env==Hill) {
        ntPlaceStructure(a,34,154,79,69,0xC09D78,0x917460,place%2);
        ntPlaceStructure(a,115,167,50,51,0xCFA880,0xA2856C,(place+1)%2);
        ntPlaceStructure(a,511,158,69,60,0xB28E72,0x816D64,place%2);
    }
    if (env==Hall) {
        a.rect(0,0,85,300,0x77604F);a.rect(513,0,87,300,0x736054);
        a.rect(73,0,36,250,0xAA8668);a.rect(491,0,35,250,0xA68469);
        a.rect(88,0,430,21,0x9D735C);
        a.rect(0,245,600,55,0x946E56);
        for (int i=0;i<5;++i) {
            const float y=47.f+float(i*42);
            a.line(0,y,107,y,2,0xB99675);a.line(491,y,600,y,2,0xB99675);
        }
    }
    for (int i=0;i<10;++i) {
        const float xx=float((i*79+place*23)%554), y=269.f+float((i*13)%29);
        a.line(xx,y,xx+12,y-2,1.4f,env==Shore?0xAE9B84:0x947E66);
    }
    auto walker=[&](float px,float y,float h,unsigned c,unsigned t) {a.person(px,y,h,c,t);};
    auto people=[&](int n,float at,float y,float h) {
        constexpr unsigned robes[]={0xA87865,0x606E70,0xD3B58E,0x755D72,0x7B8164,0x986C5A};
        for (int i=0;i<n;++i)
            walker(at+float(i*35),y+float((i*11)%13),h-float((i*17)%19),robes[(i+place)%6],robes[(i+place+3)%6]);
    };
    auto desk=[&](unsigned ink) {
        a.rect(x-66,226,130,9,0x684E47);
        a.rect(x-56,230,7,30,0x684E47);a.rect(x+48,230,7,30,0x684E47);
        a.oval(x,221,48,10,0xA8795B);
        a.poly({{x-28,218},{x-21,209},{x+23,209},{x+26,218}},0xF1D6A8);
        a.line(x-17,212,x+16,212,1.4f,ink);
        a.line(x-16,215,x+13,215,1.4f,ink);
    };
    switch (subject) {
    case Manger:
        a.poly({{x-81,238},{x-79,154},{x,115},{x+75,149},{x+77,238}},0x6C554C);
        a.poly({{x-94,157},{x,108},{x+93,153},{x+87,162},{x,123},{x-90,169}},0x997457);
        a.rect(x-70,167,8,74,0xB38A60);a.rect(x+61,165,8,76,0xB38A60);
        a.oval(x,221,46,17,0xA77559);
        a.poly({{x-25,220},{x+27,220},{x+16,235},{x-16,235}},0xC89B6B);
        a.oval(x,218,15,5,0xF5DDB1);people(2,x-54,237,57);
        a.line(x,65,x,94,2,0xFCE4AC);a.line(x-13,79,x+13,79,2,0xFCE4AC);break;
    case Home: case Visit:
        ntPlaceStructure(a,x-76,133,146,101,0xD1A77D,0x927158);
        ntPlaceTree(a,x+108,246,.75f,0x6B805B);
        people(2,x-31,258,73);
        if (subject==Visit) walker(x+65,247,57,0xC8B69A,0x79687F);
        else a.oval(x-54,238,11,14,0xA6684F);
        break;
    case Nets:
        ntPlaceBoat(a,x+91,221,.63f,0xE7CCA0);
        people(2,x-134,255,73);
        a.poly({{x-113,220},{x-6,229},{x-47,262}},0xAFB29A);
        for (int i=0;i<6;++i) {
            const float d=float(i*12);
            a.line(x-106+d,224,x-48+d*.31f,257,1.35f,0x746E59);
            a.line(x-98+d*.7f,229+d*.33f,x-9-d*.45f,232+d*.36f,1.35f,0x746E59);
        }
        break;
    case Storm:
        a.oval(122,116,123,27,0x455366);a.oval(481,112,129,24,0x4B5666);
        for (int i=0;i<11;++i) {
            float j=float(i*58);
            a.line(j,135,j-28,178,1.4f,0x9DA9AE);
            a.arc(j-26,230.f+float((i*13)%55),58,24,185,167,4,0xB4C5BD);
        }
        ntPlaceBoat(a,x,242,1.08f,0xD8C7A6);walker(x-35,242,45,0xD7C8AA,0x9C695D);
        break;
    case Gate:
        ntPlaceArch(a,x-69,120,151,121,0xC49D77,0x645854);
        people(3,x-125,249,65);
        a.line(x+60,230,x+132,233,3,0x6E5247);
        a.poly({{x+67,224},{x+111,225},{x+124,236},{x+62,236}},0xDFCFB2);
        walker(x+135,257,61,0xA57B73,0x738184);
        break;
    case Well:
        ntPlaceWell(a,x,226,0xA77959);walker(x-69,255,77,0xDDC6A1,0x9F7059);
        walker(x+73,256,79,0x956579,0xC79782);
        a.oval(x+50,248,13,17,0xAE765A);a.rect(x+46,228,8,8,0xAE765A);
        break;
    case Tree:
        ntPlaceTree(a,x,264,1.24f,0x637C56);
        walker(x+38,170,46,0xD8BA8B,0x854F53);
        walker(x-68,263,81,0xE3CAA3,0xA77D65);people(2,x+76,261,60);break;
    case Sisters:
        ntPlaceStructure(a,x-86,125,174,117,0xD1A981,0x916F60,1);
        walker(x-64,255,80,0x9A6474,0xCE977E);
        walker(x+28,255,72,0x677879,0xAC9C80);
        a.oval(x+91,255,13,12,0xBB835E);a.line(x+84,249,x+95,249,1.7f,0xE1B487);
        break;
    case Entry:
        ntPlaceArch(a,x-73,120,159,125,0xC59B70,0x6F6055);
        a.oval(x-21,236,36,12,0x77675B);
        a.oval(x+13,225,13,8,0x77675B);
        a.line(x-45,240,x-48,263,3,0x77675B);a.line(x+2,239,x+3,261,3,0x77675B);
        a.line(x+13,220,x+14,209,2,0x77675B);
        walker(x-20,236,61,0xD7BC9B,0x994F47);
        people(3,x-125,262,60);people(2,x+80,260,63);
        for (int i=0;i<3;++i) {
            float xx=x+61+float(i*27);
            a.line(xx,239,xx+21,209,2,0x6F805D);a.line(xx+8,224,xx-1,212,2,0x6F805D);
            a.line(xx+9,223,xx+27,220,2,0x6F805D);
        }
        break;
    case Cliff:
        a.poly({{x+25,234},{x+49,140},{x+84,94},{x+130,105},{x+178,80},{600,92},{600,255}},0xA68F7D);
        a.poly({{x+74,234},{x+80,194},{x+104,175},{x+120,201},{x+117,239}},0x5B5557);
        people(4,x-156,259,70);walker(x-5,253,87,0xE6CD9E,0x996C58);break;
    case Crowd:
        ntPlaceArch(a,x-77,125,147,107,0xBC986D,0x6A544B);
        people(7,x-154,256,87);break;
    case Pulpit:
        a.rect(x-48,214,98,22,0x9A735E);a.rect(x-51,233,104,9,0x765D52);
        walker(x,217,90,0xD7B68E,0x805C60);
        people(5,x-99,266,57);break;
    case Cloth:
        a.line(x-96,154,x+82,154,3,0xBC9874);
        a.poly({{x-83,157},{x-29,153},{x-25,217},{x-87,220}},0xBD8491);
        a.poly({{x-12,154},{x+39,155},{x+45,222},{x-15,215}},0xD9B183);
        a.line(x-82,209,x-28,207,1.5f,0xA06E80);a.line(x-8,207,x+40,211,1.5f,0xBA926E);
        walker(x+74,255,91,0xD2AB82,0x8C6A7D);
        break;
    case Host:
        ntPlaceArch(a,x-77,104,154,138,0xB99675,0x65514B);
        people(3,x-63,251,86);
        walker(x+68,247,85,0x9B795A,0xD1AB78);break;
    case Light:
        a.poly({{x-19,32},{x+29,38},{x+50,246},{x-71,246}},0xE8C79B);
        a.poly({{x-5,47},{x+18,47},{x+21,240},{x-54,238}},0xF5D9AB);
        people(2,x-119,257,74);
        a.oval(x,254,31,9,0x75665D);
        a.poly({{x-27,253},{x-13,234},{x+14,238},{x+25,249}},0x94715E);
        a.oval(x-17,235,6,7,0xCEAA8D);
        break;
    case Sending: case Community:
        a.oval(x,251,106,16,0x895F51);people(5,x-85,253,81);
        if (subject==Sending) {
            a.line(x-61,199,x-6,182,4,0xB68A73);
            a.line(x+58,198,x+3,182,4,0xBD9278);
        } else {
            a.oval(x,230,34,7,0xCB9C68);
            a.oval(x-10,228,10,4,0xEBCD9A);
        }
        break;
    case Dock: case Arrival: case Landing: case Embark: case Welcome:
        ntPlaceBoat(a,x+60,247,1.02f,0xEDD2A7);
        a.poly({{0,238},{x-42,228},{x+20,250},{x+5,257},{0,258}},0x8B735B);
        for (int i=0;i<5;++i) {
            float j=x-172+float(i*39);
            a.line(j,235,j+5,257,1.4f,0xB69273);
        }
        people(subject==Welcome?4:subject==Dock?2:3,x-159,248,72);
        if (subject==Landing) {
            a.rect(x+144,173,13,50,0xD2AD80);
            a.poly({{x+140,173},{x+151,157},{x+161,173}},0x815F51);
        }
        if (subject==Embark) a.rect(x-71,235,19,13,0xA58A6D);
        break;
    case Scroll: case Study: case Discussion:
        people(subject==Study?4:3,x-79,251,80);
        walker(x+82,252,83,0x987969,0xD3B28C);
        desk(0x8C664F);
        if (subject==Study) {a.oval(x+34,213,10,4,0x694D43);a.oval(x+34,207,3,6,0xFFD58B);}
        break;
    case Audience:
        ntPlaceArch(a,x+10,116,138,134,0xC5A07B,0x6B5A52);
        a.rect(x+54,207,54,34,0x937765);
        walker(x+83,208,72,0xA47765,0xDAAB7D);
        people(3,x-93,255,76);break;
    case Courtyard:
        ntPlaceTree(a,x+75,245,.9f,0x657958);
        ntPlaceWell(a,x+19,237,0xA77A61);
        people(3,x-99,259,82);break;
    case Farewell: case Departure: case Hills:
        if (subject==Hills) a.poly({{0,177},{109,133},{160,145},{205,124},{262,151},{293,180}},0x8E866E);
        else ntPlaceArch(a,x-83,130,153,114,0xB59373,0x695D54);
        walker(x-39,254,77,0xB48C67,0x77545B);
        walker(x+6,255,69,0x657D76,0xB49A73);
        a.line(x-51,203,x-49,255,2,0x745840);
        a.line(x+19,208,x+22,259,2,0x745840);
        if (subject==Farewell) walker(x+115,254,76,0x8D626F,0xC49A77);
        break;
    case Reunion:
        ntPlaceTree(a,x+99,251,.85f,0x647955);
        walker(x-46,253,83,0xC1A17A,0x9F675B);
        walker(x+42,257,68,0x638080,0xAA9367);
        a.line(x-33,208,x-1,218,4,0xB6957D);a.line(x+32,215,x-1,218,4,0xB6957D);
        break;
    case NightDock:
        a.oval(145,74,14,14,0xDFD0AB);a.oval(151,69,12,12,s->sky);
        for (int i=0;i<14;++i) a.oval(30.f+float(i*83%549),24.f+float(i*37%93),1.3f,1.3f,0xE3CEA5);
        ntPlaceBoat(a,x+62,249,.82f,0xCDB599);
        people(2,x-124,254,76);
        a.oval(x-37,221,9,9,0xF6CA85);a.oval(x-37,221,4,5,0xFFE2A3);break;
    case Island:
        a.poly({{272,212},{309,181},{344,176},{394,114},{428,121},{496,176},{552,185},{581,207}},0x688477);
        a.poly({{394,114},{430,121},{461,146},{431,156},{400,152},{365,157}},0xA5A38A);
        ntPlaceBoat(a,351,264,.67f,0xE6CB9A);
        break;
    case Lydia:
        ntPlaceTree(a,x+118,251,.83f,0x667C59);
        people(4,x-108,263,78);
        a.poly({{x-2,259},{x+58,255},{x+80,271},{x+17,274}},0x96667D);
        break;
    case Columns:
        a.poly({{x-99,153},{x+16,112},{x+128,153}},0xC9A57D);
        a.rect(x-98,153,226,10,0xAE8B70);
        for (int i=0;i<6;++i) a.rect(x-86+float(i*36),164,10,62,0xD1AD86);
        a.rect(x-104,223,236,9,0xA18470);
        walker(x,238,77,0xCDB18C,0x9C6E5D);people(4,x-79,268,63);
        break;
    case Workshop:
        a.poly({{x-106,175},{x,113},{x+101,170},{x+88,192},{x,142},{x-91,192}},0xC09D70);
        a.line(x-91,182,x-91,250,4,0x795E52);
        a.line(x+89,181,x+89,250,4,0x795E52);
        people(3,x-56,258,76);desk(0x86624D);
        a.oval(x+61,227,15,5,0xB88663);
        break;
    }
}
