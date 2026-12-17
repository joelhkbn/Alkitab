// A little illustrated verse card, drawn at the toolbar's current DPI.
void drawVerseCardIcon(HDC dc,int x,int y,int size) {
    const int saved=SaveDC(dc);
    if(!saved) return;
    SetMapMode(dc,MM_ANISOTROPIC);
    SetWindowExtEx(dc,24,24,nullptr); SetViewportExtEx(dc,size,size,nullptr); SetViewportOrgEx(dc,x,y,nullptr);
    constexpr auto ink=RGB(13,38,78), cardPaper=RGB(255,253,243), dusk=RGB(32,104,145);
    const auto gold=RGB(255,220,104);
    solid(dc,{3,0,22,24},ink);
    solid(dc,{4,1,21,23},cardPaper);
    solid(dc,{5,2,20,15},dusk);
    POINT hills[]={{5,13},{8,10},{13,14},{17,10},{19,12},{19,14},{5,14}};
    shape(dc,hills,7,RGB(101,202,173),RGB(101,202,173));
    solid(dc,{11,3,13,13},gold);
    solid(dc,{8,6,16,8},gold);
    solid(dc,{6,16,19,18},ink);
    solid(dc,{8,20,17,21},ink);
    RestoreDC(dc,saved);
}
