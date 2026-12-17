#pragma once

#include <algorithm>

namespace bible {

struct ResultActionLayout {
    bool visible=false;
    bool stacked=false;
    int listHeight=0;
    int openX=0,openY=0,openWidth=0;
    int closeX=0,closeY=0,closeWidth=0;
    int buttonHeight=0;
};

// Coordinates relative to the results pane. On impossibly small panes, leave the list
// available instead of drawing unreadable/clipped actions; Enter/Escape still work.
constexpr ResultActionLayout fit_result_actions(int widthPx,int heightPx,unsigned dpi) {
    const int width=std::clamp(widthPx,0,32767),height=std::clamp(heightPx,0,32767);
    const int scale=static_cast<int>(std::clamp(dpi,96u,480u));
    const auto dp=[scale](int value){ return (value*scale+48)/96; };
    const int gap=dp(6),openPreferred=dp(110),closePreferred=dp(82);
    const int openMinimum=dp(76),closeMinimum=dp(58),minList=dp(20);
    const int buttonHeight=dp(25),bottomOffset=dp(28),normalReserve=dp(32);
    const int stackGap=dp(4),stackReserve=normalReserve+stackGap+buttonHeight;
    ResultActionLayout out{};
    out.listHeight=height;
    if(width>=openMinimum+gap+closeMinimum&&height>=normalReserve+minList) {
        out.visible=true;
        out.listHeight=height-normalReserve;
        out.buttonHeight=buttonHeight;
        out.openWidth=std::clamp(width-gap-closePreferred,openMinimum,openPreferred);
        out.closeX=out.openWidth+gap;
        out.closeWidth=std::min(closePreferred,width-out.closeX);
        out.openY=out.closeY=height-bottomOffset;
    } else if(width>=openMinimum&&height>=stackReserve+minList) {
        out.visible=true;
        out.stacked=true;
        out.listHeight=height-stackReserve;
        out.buttonHeight=buttonHeight;
        out.openWidth=std::min(openPreferred,width);
        out.closeWidth=std::min(closePreferred,width);
        out.closeY=height-bottomOffset;
        out.openY=out.closeY-stackGap-buttonHeight;
    }
    return out;
}

} // namespace bible
