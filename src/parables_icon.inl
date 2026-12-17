// Open book with a seedling: stories rooted in familiar things.
void drawParablesIcon(HDC dc,int x,int y,int size) {
    const int save=SaveDC(dc);
    if(!save) return;
    SetMapMode(dc,MM_ANISOTROPIC);
    SetWindowExtEx(dc,24,24,nullptr);SetViewportExtEx(dc,size,size,nullptr);SetViewportOrgEx(dc,x,y,nullptr);
    constexpr auto border=RGB(16,41,78), ivory=RGB(255,250,224), parchment=RGB(243,216,149),
                   leaf=RGB(74,180,121), shade=RGB(42,114,94);
    POINT left[]={{1,7},{5,6},{12,9},{12,22},{7,19},{1,19}};
    POINT right[]={{12,9},{19,6},{23,7},{23,19},{17,19},{12,22}};
    shape(dc,left,6,ivory,border);shape(dc,right,6,parchment,border);
    solid(dc,{11,10,12,21},border);
    solid(dc,{12,5,13,13},shade);
    POINT plant[]={{12,7},{13,3},{18,0},{18,4},{15,7}};
    POINT plant2[]={{12,9},{8,8},{5,3},{8,3},{11,5}};
    shape(dc,plant,5,leaf,shade);shape(dc,plant2,5,leaf,shade);
    line(dc,3,12,9,14,border);line(dc,3,15,9,17,border);
    line(dc,15,14,21,12,border);line(dc,15,17,21,15,border);
    RestoreDC(dc,save);
}
