// Original illustrated vignettes for the earliest four atlas eras.
inline void drawEarly(Art& a, int era) {
    if (era == 0) {
        // Abraham: the camp at dusk.
        a.sky(0x45416C,0xF6A26F);
        a.oval(463,92,40,40,0xFFD295);
        a.oval(67,48,2,2,0xFFE3B6); a.oval(105,34,1,1,0xFFE3B6);
        a.poly({{0,155},{85,125},{151,145},{214,113},{303,140},{360,112},{437,147},{512,120},{600,157},{600,300},{0,300}},0x875675);
        a.poly({{0,196},{98,157},{180,186},{271,165},{387,171},{485,150},{600,186},{600,300},{0,300}},0xB66B61);
        a.poly({{0,221},{133,204},{272,218},{389,194},{517,206},{600,199},{600,300},{0,300}},0x784550);
        a.poly({{282,300},{408,229},{475,219},{434,250},{406,300}},0xAA675A);
        a.oval(191,251,143,16,0x5E394F);
        a.poly({{52,239},{146,158},{221,160},{290,238}},0x4E344A);
        a.poly({{146,158},{221,160},{290,238},{180,232},{111,235}},0x774852);
        a.poly({{146,158},{179,231},{111,235}},0x382A3C);
        a.line(146,159,89,232,2,0xBC7B64); a.line(221,162,268,230,2,0xB77461);
        a.line(88,217,54,250,1.3f,0xDB9277); a.line(251,202,313,249,1.3f,0xDB9277);
        a.oval(329,250,44,8,0x63414E); a.oval(330,243,24,6,0xBD6F51);
        a.poly({{316,243},{322,231},{324,235},{332,215},{337,232},{343,227},{345,243}},0xF48149);
        a.poly({{325,243},{330,233},{332,237},{336,228},{339,243}},0xFFD784);
        a.person(370,251,68,0x3B303F,0xD18B72);
        a.person(399,253,51,0x553B4B,0xE4AE83);
        for (int j=0;j<6;++j) { float x=26.0f+j*108.0f; a.line(x,273,x+24,276,1,0xAD6A67); }
    } else if (era == 1) {
        // Exodus: people on a desert track between escarpments.
        a.sky(0x668789,0xF4D6A0);
        a.oval(421,80,35,35,0xFFF0BA);
        a.poly({{0,43},{51,73},{83,84},{112,114},{160,127},{191,165},{230,180},{0,230}},0x99634D);
        a.poly({{0,43},{51,73},{35,128},{66,184},{0,211}},0x754F50);
        a.poly({{600,51},{538,78},{511,108},{460,128},{437,161},{377,183},{600,230}},0xB47350);
        a.poly({{600,51},{538,78},{556,133},{503,193},{600,218}},0x906050);
        a.poly({{0,191},{180,177},{278,194},{369,181},{600,194},{600,300},{0,300}},0xCB9368);
        a.poly({{0,224},{139,216},{222,207},{281,202},{355,208},{600,232},{600,300},{0,300}},0xD6A578);
        a.poly({{140,300},{307,226},{355,206},{388,205},{365,218},{327,247},{289,300}},0xF0C695);
        a.line(18,263,145,253,1.5f,0xA97158); a.line(462,239,574,253,2,0xA97158);
        a.person(286,272,75,0x543D45,0xA45548); a.person(335,249,56,0x6B4944,0x497578);
        a.person(374,235,47,0x5D4643,0x954B48); a.person(401,226,38,0x6A4D47,0x637A72);
        a.person(422,218,30,0x76564B,0xB78761); a.person(439,212,24,0x855F50,0x6B7672);
        a.line(304,221,308,273,2,0x624750);
    } else if (era == 2) {
        // Canaan: a hill settlement, represented without reconstructing a particular excavation.
        a.sky(0x80AFAC,0xE9D9AB);
        a.oval(495,62,30,30,0xF9E1A5);
        a.poly({{0,154},{92,103},{149,135},{223,115},{305,157},{382,126},{465,154},{540,110},{600,129},{600,300},{0,300}},0x8DA18A);
        a.poly({{0,180},{71,157},{148,178},{231,173},{308,171},{420,173},{517,147},{600,174},{600,300},{0,300}},0x6F8267);
        a.poly({{0,235},{89,207},{221,215},{382,198},{524,212},{600,201},{600,300},{0,300}},0x9C8865);
        a.poly({{102,300},{234,241},{331,220},{349,227},{287,245},{243,274},{201,300}},0xCDB88B);
        a.rect(167,160,253,68,0xAD805C); a.rect(180,149,226,22,0xD0AA77);
        a.rect(179,120,50,104,0xD4B382); a.rect(383,129,41,95,0xDAB989);
        a.rect(175,118,58,10,0xE3BF91); a.rect(380,127,48,8,0xE3BF91);
        a.rect(257,118,46,43,0xD6B185); a.rect(303,128,53,33,0xBB8F66);
        a.rect(326,102,32,28,0xD2AB7C); a.rect(250,117,57,5,0xE3C59A);
        a.rect(319,195,31,33,0x614B3D); a.oval(334.5f,196,15.5f,14,0x614B3D);
        a.rect(194,143,6,13,0x79644E); a.rect(402,151,6,13,0x79644E);
        for (int j=0;j<5;++j) { float y=174.0f+j*10.0f; a.line(230,y,308,y,1,0x88694F); a.line(355,y,382,y,1,0x88694F); }
        for (int j=0;j<4;++j) { float x=74.0f+j*26.0f; a.rect(x-1,190,2,17,0x585943); a.oval(x,184,11,11,0x4F6D57); }
        a.person(278,263,33,0x695348,0xE9C498); a.person(253,280,39,0x5B5851,0xB77E5E);
    } else if (era == 3) {
        // Judges: a meeting beneath a palm, inspired by Deborah's story.
        a.sky(0x798E89,0xE9BF83);
        a.oval(458,87,42,42,0xFFE1A1);
        a.poly({{0,168},{100,132},{181,152},{277,120},{383,162},{498,139},{600,156},{600,300},{0,300}},0x7F8769);
        a.poly({{0,207},{67,181},{167,194},{279,179},{410,201},{514,176},{600,193},{600,300},{0,300}},0xA19463);
        a.poly({{0,232},{146,214},{278,233},{420,215},{600,232},{600,300},{0,300}},0x8E7356);
        a.oval(193,247,108,14,0x706248); a.oval(417,255,88,9,0x77644A);
        a.poly({{141,243},{155,187},{169,115},{177,108},{182,116},{170,185},{165,241}},0x645846);
        a.line(147,229,166,230,1.5f,0xA89068); a.line(150,211,168,213,1.5f,0xA89068);
        a.line(154,194,170,196,1.5f,0xA89068); a.line(157,177,173,180,1.5f,0xA89068);
        a.poly({{172,116},{136,102},{100,105},{75,123},{102,118},{133,120},{162,129}},0x42644F);
        a.poly({{173,116},{136,86},{109,80},{84,86},{112,91},{132,105},{165,122}},0x4B7055);
        a.poly({{173,114},{166,81},{177,60},{193,47},{184,76},{183,102},{181,120}},0x537858);
        a.poly({{172,113},{199,83},{231,70},{255,74},{230,85},{213,103},{181,123}},0x477253);
        a.poly({{177,115},{217,103},{250,108},{273,128},{246,121},{215,122},{183,128}},0x3F6350);
        a.poly({{177,120},{208,121},{226,141},{226,161},{214,145},{194,135},{176,129}},0x4B7055);
        a.person(207,245,88,0x6E4845,0xDFC183);
        a.person(308,252,69,0x4C5551,0xB48063); a.person(352,250,79,0x655149,0x7E8C71);
        a.person(391,253,59,0x705744,0xD0A475);
        a.line(233,209,261,203,3,0x77574C); a.line(258,204,277,209,1,0xC69D76);
        a.poly({{430,280},{454,261},{472,268},{491,265},{515,282}},0x756349);
    } else if (era == 12) {
        // Mara: the travelers gather at water, not a surveyed spring.
        a.sky(0x779FA0,0xF3D8A6); a.oval(412,69,35,35,0xFFF0B4);
        a.poly({{0,112},{94,93},{158,135},{227,111},{329,156},{419,116},{467,138},{544,102},{600,136},{600,300},{0,300}},0x9E765C);
        a.poly({{0,182},{129,155},{255,174},{353,180},{489,148},{600,172},{600,300},{0,300}},0xC49A6F);
        a.poly({{0,231},{110,198},{256,207},{413,187},{600,206},{600,300},{0,300}},0xD5AD80);
        a.oval(369,241,150,39,0xA78262); a.oval(369,240,139,32,0x58867D); a.oval(372,241,112,22,0x79ADA0);
        a.line(288,236,353,234,1.4f,0xB8CBC0); a.line(365,249,447,247,1.5f,0xA4C2B4);
        a.person(158,242,80,0x5D4945,0xA16046); a.person(209,248,64,0x6B5547,0x6F8877);
        a.person(237,216,46,0x796255,0xD6AE83); a.person(521,232,63,0x605547,0xB58260);
        a.line(148,194,145,244,3.1f,0x624738);
        a.line(160,198,149,207,4.9f,0xA16046); a.oval(149,207,3.1f,3.2f,0xD7A482);
        a.poly({{341,234},{364,232},{372,227},{374,230},{370,233},{402,237},{400,242},{346,239}},0x684A39);
        a.line(347,235,391,239,1.4f,0xAB7851);
        a.line(339,243,357,244,1,0xC1D6BE); a.line(397,244,419,245,1.1f,0xC1D6BE);
        for(int i=0;i<7;++i) {float x=506.0f+i*9; a.line(x,269,x+(i%2?5:-5),251.0f-i%3*4,1.5f,0x64735B);}
        a.poly({{35,281},{61,263},{85,267},{101,285}},0x956D55);
    } else if (era == 13) {
        // Jacob at Bethel: a symbolic stairway in a dream.
        a.sky(0x252641,0x745170); a.oval(105,57,30,30,0xE2BD94); a.oval(115,47,29,29,0x3B314C);
        for(int i=0;i<19;++i) {float x=float((i*81+19)%582+8), y=float((i*39+14)%117+8); a.oval(x,y,1.2f+i%3*.38f,1.2f+i%3*.38f,0xEED5A6);}
        a.poly({{0,171},{67,146},{144,160},{229,133},{340,187},{431,140},{529,161},{600,141},{600,300},{0,300}},0x52405D);
        a.poly({{0,217},{83,193},{165,209},{252,193},{361,215},{496,191},{600,217},{600,300},{0,300}},0x40374F);
        a.oval(421,53,66,35,0x66546F); a.oval(421,52,51,26,0x866D7D);
        a.oval(421,51,36,18,0xAD8C8B); a.oval(421,51,20,10,0xD6B39D);
        a.poly({{208,244},{410,57},{440,57},{291,244}},0x745667);
        a.line(208,244,396,70,3,0xD4A77D); a.line(291,244,427,71,3,0xD4A77D);
        a.line(396,70,408,59,1.4f,0xBD9C92); a.line(427,71,437,60,1.4f,0xBD9C92);
        for(int i=0;i<13;++i){float t=float(i)/12; a.line(212+195*t,239-179*t,295+140*t,239-179*t,2.4f-t*1.2f,i<10?0xDDC09B:0xBA968B);}
        a.person(337,156,28,0xEDC59E,0xCE9D90); a.person(395,106,23,0xF5D5AF,0xBB958E);
        a.oval(163,255,103,12,0x312B44); a.poly({{88,252},{113,236},{162,232},{209,241},{245,253}},0xB87663);
        a.poly({{97,251},{127,240},{165,239},{205,246},{227,255}},0x927375);
        a.oval(104,239,13,8,0xD7AB8D); a.oval(98,235,8,5,0x514251); a.poly({{73,249},{85,241},{101,244},{111,253}},0x847484);
    } else if (era == 14) {
        // Goshen: pastoral households in a stylized Delta landscape.
        a.sky(0x7BAAA6,0xF2DBA7); a.oval(498,67,34,34,0xFDE5B2);
        a.poly({{0,145},{103,131},{171,147},{249,120},{351,146},{467,131},{600,147},{600,300},{0,300}},0x90A17B);
        a.poly({{0,177},{163,150},{287,176},{417,166},{600,159},{600,300},{0,300}},0x779766);
        a.poly({{10,300},{162,219},{344,195},{461,163},{510,159},{487,170},{392,207},{166,300}},0x629A96);
        a.line(261,234,342,218,2,0xA6C3A4); a.line(107,273,188,250,2,0xA6C3A4);
        a.poly({{0,186},{116,176},{199,191},{297,185},{202,201},{154,211},{0,248}},0xB3AB75);
        a.poly({{399,300},{497,226},{600,210},{600,300}},0xA7A271);
        a.rect(106,160,58,37,0xCBA16C); a.rect(100,157,70,7,0x9D745B); a.rect(128,178,13,19,0x755D49);
        a.rect(174,170,43,26,0xD5B180); a.rect(171,168,49,5,0xA47B5E);
        a.person(428,264,59,0x69604A,0xC39770); a.person(474,247,50,0x526657,0xCFAD79);
        for(int i=0;i<4;++i) {float x=483.0f+i*26,y=268.0f-(i%2)*11; a.oval(x,y,12,7,0xF0E3BB); a.oval(x+11,y+1,4,4,0x695D50); a.line(x-5,y+4,x-6,y+10,1.2f,0x695D50); a.line(x+4,y+4,x+5,y+10,1.2f,0x695D50);}
        for(int i=0;i<8;++i) {float x=9.0f+i*9; a.line(x,281,x+5,258.0f-i%4*3,1.6f,0x4C745B); a.oval(x+5,257.0f-i%4*3,1.5f,4,0x5D7150);}
    }
}

// Shared illustrative building blocks for early-era place vignettes.
inline void earlySiteWall(Art& a,float x,float y,float w,float h,unsigned shade,unsigned light,int type) {
    a.rect(x,y,w,h,shade);
    a.rect(x-3,y-3,w+6,6,light);
    if(type==1) {
        for(int i=0;i<5;++i) a.rect(x+i*w/5,y-11,w/10,10,light);
    } else if(type==2) {
        a.poly({{x-5,y},{x+w*.51f,y-h*.62f},{x+w+6,y}},light);
    }
    if(w>25) {
        a.rect(x+w*.39f,y+h*.49f,w*.22f,h*.51f,0x564A49);
        a.oval(x+w*.50f,y+h*.50f,w*.11f,h*.14f,0x564A49);
    }
    for(int i=1;i<4;i++) a.line(x+3,y+i*h/4,x+w*.34f,y+i*h/4,1,light);
}
inline void earlySiteTree(Art& a,float x,float y,float scale,unsigned dark,unsigned light) {
    a.poly({{x-4*scale,y},{x-2*scale,y-39*scale},{x+1*scale,y-58*scale},{x+5*scale,y-60*scale},{x+3*scale,y-35*scale},{x+4*scale,y}},0x77624A);
    a.oval(x-15*scale,y-49*scale,20*scale,11*scale,dark);
    a.oval(x+13*scale,y-51*scale,22*scale,12*scale,dark);
    a.oval(x+1*scale,y-62*scale,25*scale,13*scale,light);
    a.oval(x-12*scale,y-53*scale,16*scale,10*scale,light);
}
inline void earlySiteTent(Art& a,float x,float y,float s,unsigned cloth,unsigned trim) {
    a.poly({{x-54*s,y},{x-4*s,y-49*s},{x+25*s,y-46*s},{x+61*s,y}},cloth);
    a.poly({{x-4*s,y-49*s},{x+18*s,y},{x-30*s,y}},0x4F4142);
    a.line(x-4*s,y-49*s,x-54*s,y,1.8f*s,trim);
    a.line(x+25*s,y-46*s,x+62*s,y,1.3f*s,trim);
    a.line(x+38*s,y-28*s,x+72*s,y+6*s,1.1f*s,trim);
}
inline void drawEarlyPlace(Art& a,int era,int place) {
    if(era==0 && place==7){drawEarly(a,13);return;}
    if(era==1 && place==7){drawEarly(a,12);return;}
    if(era==1 && place==8){drawEarly(a,14);return;}
    if(era==0 && place==5){drawEarly(a,14); a.person(302,235,44,0x6E5549,0xD0AF7A);return;}
    if(era<0 || era>3 || place<0 || place>6){drawEarly(a,era);return;}
    // Per-place landscape palette; these are illustrated readings, not reconstructions.
    static constexpr unsigned colors[4][7][3]={
        {{0x6C8591,0xF0C693,0xAF886E},{0x9D8B93,0xF5D4A3,0xA68C65},{0x689697,0xE2D3A1,0x89936B},
         {0x5F7889,0xEAC097,0xAD9872},{0x9A8F9D,0xFFD29A,0xBE9677},{0x7BAAA6,0xF2DBA7,0x779766},{0x6A8D91,0xF3CDA0,0x969065}},
        {{0x8A8890,0xE6C797,0xB3A06D},{0x6F8D8B,0xF4D8AA,0xB6A779},{0x3D5174,0xEAAC85,0x816471},
         {0x79A7AB,0xF1DAB1,0xAE8668},{0x8F98A0,0xF4D2A1,0xB18D6C},{0x739894,0xDCD4A4,0x9A9D71},{0x6D8294,0xEFC9A0,0x9C9577}},
        {{0x839FA7,0xF0D9A6,0x9D9D73},{0x84A19E,0xECD9AA,0xA69369},{0x748B95,0xDCC3A5,0x9A856F},
         {0x8BA99D,0xE9D8AF,0x91A077},{0x929F94,0xF1D0A5,0xAD926A},{0x638B91,0xE1CB9C,0x7B9571},{0x799894,0xE3D5AB,0x98956D}},
        {{0x7F9EA2,0xE4D2A3,0x91A47A},{0x698F9C,0xD8D5B0,0x8CA376},{0x6A9597,0xF1D3A4,0x98A174},
         {0x818D91,0xF0C9A1,0xAD9A6A},{0x6F99A2,0xF3D5A6,0x9A9D71},{0x848F9C,0xE8D5A9,0x8B9B71},{0x647D89,0xDABCA0,0xA08168}}
    };
    const auto* c=colors[era][place];
    a.sky(c[0],c[1]);
    a.oval(place%2?123.0f:479.0f,63,35,35,0xF8DEA6);
    a.poly({{0,155},{81,117},{139,145},{215,112},{284,145},{337,128},{402,149},{504,113},{600,150},{600,300},{0,300}},c[2]);
    a.poly({{0,193},{94,178},{171,188},{267,163},{379,182},{468,163},{600,187},{600,300},{0,300}},c[2]);
    a.poly({{0,226},{106,197},{228,213},{327,192},{446,204},{540,188},{600,205},{600,300},{0,300}},0xB39A71);
    a.poly({{0,277},{121,248},{225,264},{379,243},{491,261},{600,243},{600,300},{0,300}},0x9D815F);
    if(era==0) {
        if(place==0) { // Ur: urban departure among stepped mud-brick walls.
            a.rect(42,152,184,71,0xA27A59); a.rect(67,129,133,24,0xC09267); a.rect(89,110,92,20,0xCEA574); a.rect(111,91,42,20,0xDDB683);
            a.poly({{114,220},{139,143},{158,145},{150,220}},0xE2BB88);
            earlySiteWall(a,233,168,52,63,0xAE835C,0xD5AF7B,0);
            a.person(366,250,61,0x534F4A,0xA97D61); a.person(401,263,50,0x665849,0xC9A675);
        } else if(place==1) { // Haran: households settling along the plain.
            earlySiteWall(a,169,151,70,75,0xB28764,0xD1AD7C,0); earlySiteWall(a,242,176,56,54,0xA47A58,0xDDBD87,0);
            earlySiteWall(a,320,162,83,68,0xBB946A,0xDDBD87,0);
            earlySiteTree(a,442,232,1.25f,0x5A7257,0x788760);
            a.person(128,252,61,0x6F5451,0xD1A57D); a.person(312,245,52,0x666A59,0xAB8767);
            a.oval(177,240,10,12,0x9A694F); a.oval(194,244,7,8,0xC08A65);
        } else if(place==2) { // Shechem: the distinctive Moreh tree.
            earlySiteTree(a,249,253,2.6f,0x426754,0x66835D);
            earlySiteTent(a,404,230,.70f,0x9D735C,0xDCB183);
            a.person(344,259,75,0x695148,0xCCAB7A); a.person(379,249,53,0x565F51,0xB18669);
            a.line(35,264,154,249,2,0xCCB38B);
        } else if(place==3) { // Abraham's camp between Bethel and Ai.
            a.poly({{0,211},{98,136},{180,161},{251,205},{293,206},{379,161},{469,143},{600,204},{600,300},{0,300}},0x8E826A);
            earlySiteTent(a,316,243,1.30f,0xA2755E,0xE3B07B);
            a.person(420,250,68,0x564E4E,0xA99975); a.oval(241,250,17,7,0xB98A63);
        } else if(place==4) { // The Negeb: journey across open dry country.
            a.poly({{0,210},{98,184},{210,205},{346,178},{517,185},{600,202},{600,300},{0,300}},0xC6A278);
            a.poly({{53,300},{209,245},{356,226},{476,196},{506,196},{441,223},{288,256},{200,300}},0xE1BB89);
            a.person(199,268,63,0x5B484B,0xBB885F); a.person(258,251,56,0x695249,0xBC9C70);
            a.person(311,240,40,0x655449,0x8C8A6C); a.person(356,227,29,0x745E4D,0xC1936E);
            a.line(180,218,174,269,2,0x7F604D);
        } else { // Mamre: a shaded camp under a small grove.
            earlySiteTree(a,100,245,1.86f,0x526B51,0x71805A); earlySiteTree(a,208,240,1.41f,0x607552,0x82916A);
            earlySiteTree(a,494,234,1.06f,0x5F7654,0x7D895F);
            earlySiteTent(a,338,249,1.18f,0x995F53,0xD4A47A);
            a.person(431,251,66,0x534D48,0xD9AE7D); a.oval(259,256,16,5,0xC49871);
        }
    } else if(era==1) {
        if(place==0) { // Raamses: families leaving the Delta.
            earlySiteWall(a,35,122,89,112,0xBA9468,0xD8B788,0); earlySiteWall(a,127,151,76,88,0xAA845E,0xD8AE79,0);
            a.rect(212,176,93,64,0x997855); a.rect(209,173,99,6,0xC4A477);
            a.person(342,254,70,0x68514C,0xB0825A); a.person(397,263,60,0x58695B,0xDAB083); a.person(442,266,44,0x76614B,0xB78465);
        } else if(place==1) { // Succoth: an early stop at a green wadi.
            a.oval(358,222,180,23,0x7F9D83); a.oval(360,223,155,15,0x94B2A0);
            earlySiteTent(a,149,234,1.03f,0xA97E63,0xE7BC90); earlySiteTent(a,485,233,.78f,0x98725E,0xDDAA80);
            a.person(234,259,66,0x62554F,0xD1B085); a.person(276,254,49,0x5F695E,0xA6865D);
        } else if(place==2) { // Sinai: camp at the foot of a mountain.
            a.poly({{33,224},{114,145},{196,123},{284,57},{337,97},{380,142},{484,175},{552,223}},0x6E5971);
            a.poly({{118,226},{196,123},{284,57},{261,106},{304,124},{326,170},{421,224}},0x95727A);
            a.poly({{220,115},{284,57},{337,97},{305,91},{288,99},{270,85}},0xD8AB95);
            earlySiteTent(a,222,247,.65f,0xA67B67,0xD4A281); earlySiteTent(a,341,257,.91f,0x9B6B62,0xE4AB82);
            a.person(417,265,53,0x674D56,0xBC927B);
        } else if(place==3) { // Ezion-Geber: the head of a gulf.
            a.poly({{280,300},{323,235},{435,206},{600,186},{600,300}},0x609B9D);
            a.poly({{335,300},{366,243},{452,216},{600,200},{600,300}},0x80AFAB);
            a.line(424,250,563,228,1.4f,0xC1D2BA);
            earlySiteTent(a,170,231,.90f,0x9F7258,0xE5AE7C);
            a.person(245,244,67,0x64554C,0xA17C63); a.person(286,261,52,0x6A5C4D,0xC29F71);
        } else if(place==4) { // Kadesh: an oasis amid the wilderness of Zin.
            a.oval(318,234,148,26,0x758A72); a.oval(318,232,120,18,0x84A69B);
            earlySiteTree(a,202,243,1.39f,0x4F7253,0x779062); earlySiteTree(a,439,219,1.06f,0x557650,0x789065);
            a.person(357,260,63,0x5D5649,0xD6AE80); a.person(398,265,46,0x6A584C,0xA98267);
        } else if(place==5) { // Plains of Moab: an encampment across the Jordan.
            a.poly({{310,300},{349,259},{308,227},{440,205},{503,178},{530,177},{471,210},{346,230},{390,259},{363,300}},0x6B9D95);
            earlySiteTent(a,99,224,.59f,0xB08765,0xD8B180); earlySiteTent(a,151,245,.93f,0x9B705A,0xDDB386);
            earlySiteTent(a,233,227,.83f,0xB28866,0xE0BC90);
            a.person(242,267,60,0x665849,0xD8B384); a.person(292,265,51,0x65564E,0xAC896A);
        } else { // Nebo: a figure looking west from a ridge.
            a.poly({{292,300},{342,221},{433,198},{499,161},{600,142},{600,300}},0x74695A);
            a.poly({{36,256},{107,224},{218,218},{283,235},{185,240},{111,252}},0x9EBCAD);
            a.person(442,232,101,0x5B5151,0xBB9880); a.line(469,148,477,239,2.5f,0x746054);
            a.line(357,267,528,206,2,0xA59074);
        }
    } else if(era==2) { // Six settlement/terrain vignettes plus the assembly at Shiloh.
        if(place==0) { // Gilgal: camp and twelve remembrance stones.
            earlySiteTent(a,140,221,.81f,0xA3795E,0xDEB180); earlySiteTent(a,225,221,.62f,0xAA8464,0xDDB380);
            a.person(245,262,64,0x605750,0xBDA27B);
            for(int i=0;i<12;++i){float x=311.0f+(i%6)*25,y=243.0f+(i/6)*10; a.oval(x,y,10.0f+float(i%3),7,0x8D806B);}
        } else if(place==6) { // Shiloh: gathering at the Tent of Meeting.
            a.rect(201,179,205,62,0xC79D72);
            a.poly({{196,180},{249,143},{376,143},{411,180}},0xB07960);
            a.rect(291,181,25,60,0x6A4E4E); a.line(233,181,233,237,2,0xE0B88E);
            a.line(374,181,374,239,2,0xE0B88E);
            a.person(139,247,69,0x60544D,0xB4A47C); a.person(454,255,66,0x6B5750,0xD6AA83);
            a.person(486,255,54,0x6B6855,0xA78866);
        } else {
            float x=place==1?125.0f:place==2?220.0f:place==3?164.0f:place==4?150.0f:99.0f;
            float y=place==1?156.0f:place==2?143.0f:place==3?166.0f:place==4?156.0f:135.0f;
            float w=place==5?346.0f:place==1?315.0f:place==2?154.0f:235.0f;
            a.poly({{x-57,226},{x+20,y+26},{x+w-15,y+19},{x+w+80,223}},0x978360);
            earlySiteWall(a,x,y,w,228.0f-y,0xB38E67,0xD7B487,place==1||place==5?1:0);
            if(place!=2) earlySiteWall(a,x+11,y-30.0f,51,71,0xBE9A70,0xE1BD90,place==1?1:0);
            if(place==5) earlySiteWall(a,x+w-102,y-49,68,74,0xAF8B65,0xC6AA80,1);
            if(place==4) a.poly({{63,298},{170,246},{237,227},{251,227},{214,242},{138,300}},0xCEAD82);
            if(place==3){a.person(x-43,246,69,0x605951,0xB18065); a.person(x-9,247,68,0x646B58,0xCFAC83); a.line(x-35,207,x-17,210,2,0xA98971);}
            if(place==2){earlySiteTree(a,435,231,1.1f,0x627357,0x819268); a.poly({{38,244},{64,219},{102,226},{141,248}},0xA68B70);}
            if(place==1){earlySiteTree(a,519,229,1.38f,0x55745A,0x729467); a.line(47,248,110,242,1.6f,0xD4B184);}
        }
    } else { // Scenes from the era of the judges; no reconstructed battle action.
        if(place==0) { // Tabor's rounded slope.
            a.poly({{34,227},{84,196},{139,154},{206,115},{271,100},{326,116},{381,151},{426,184},{500,218}},0x707F65);
            a.poly({{130,235},{206,115},{271,100},{230,145},{277,163},{329,220},{396,235}},0x88906F);
            a.person(368,258,72,0x63584F,0xCBA681); a.person(410,271,62,0x596859,0xA88D6F);
        } else if(place==1) { // Kishon River.
            a.poly({{46,300},{179,258},{331,242},{391,220},{345,208},{418,185},{515,179},{437,192},{383,208},{439,221},{374,249},{264,266},{174,300}},0x6E9D9A);
            for(int i=0;i<10;++i) {float x=108.0f+i*15; a.line(x,263,x-4,250.0f-i%4*4,1.8f,0x617D5D);}
            earlySiteTree(a,464,239,1.40f,0x517453,0x729065);
        } else if(place==2) { // Gideon and the spring at Harod.
            a.oval(318,238,134,34,0x7E8F77); a.oval(318,235,119,23,0x81ABA3);
            earlySiteTent(a,119,214,.74f,0xAA7F65,0xE0B58C); earlySiteTent(a,482,218,.75f,0x97755D,0xDAB58D);
            a.person(226,258,65,0x625C4F,0xC6A583); a.person(405,266,51,0x614F4B,0xA6806B);
        } else if(place==3) { // Ophrah: village scene, no exact identification.
            earlySiteWall(a,179,166,63,67,0xAD835F,0xD4AB7D,0); earlySiteWall(a,254,151,80,81,0xB79266,0xDCB382,0);
            earlySiteWall(a,344,180,58,52,0xA87C59,0xDAB181,0); a.person(126,254,71,0x675B50,0xB59173);
            a.rect(294,249,33,10,0x8D775C); a.oval(311,247,13,6,0xC1A178);
        } else if(place==4) { // Zorah: Manoah's family in hill country.
            earlySiteWall(a,224,158,124,79,0xAD8960,0xDDBB85,0); earlySiteTree(a,394,244,1.29f,0x547354,0x7A8E65);
            a.person(160,248,77,0x63504A,0xCCA883); a.person(199,258,65,0x656553,0xA58869);
        } else if(place==5) { // Timnah: cultivated hillside near an old settlement.
            earlySiteWall(a,369,142,67,63,0xA98663,0xCBA77B,0);
            for(int i=0;i<4;++i){float x=123.0f+i*38; earlySiteTree(a,x,222.0f+i*5.0f,.53f,0x557456,0x769161);}
            a.person(313,260,71,0x67534F,0xA98169); a.line(31,273,261,230,2,0xCEAC80);
        } else { // Gaza: a guarded ancient city gate.
            earlySiteWall(a,118,155,373,79,0xA9815E,0xC9A77D,1);
            earlySiteWall(a,195,126,65,111,0xBA926B,0xDBB48B,1);
            earlySiteWall(a,343,126,66,111,0xBA926B,0xDBB48B,1);
            a.rect(265,191,72,44,0x5C504A); a.oval(301,191,36,24,0x5C504A);
            a.person(133,260,65,0x5D554D,0xA2856D); a.person(444,264,63,0x646254,0xB29476);
        }
    }
}
