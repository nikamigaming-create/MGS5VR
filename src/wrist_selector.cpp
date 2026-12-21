#include "mgs5vr/wrist_selector.hpp"
#include <windows.h>
#include <algorithm>
#include <cstring>
#include <string>

namespace mgs5vr {
WristSelectorImage makeWristKitImage(const WristKitFrame& frame){
    if(frame.page==KitPage::hidden)return {};
    const auto layout=kitPanel(frame.page,{},{});
    const auto w=layout.pixelWidth,h=layout.pixelHeight;
    WristSelectorImage image{w,h,std::vector<uint32_t>(size_t(w)*h)};
    struct Canvas {
        HDC dc{CreateCompatibleDC(nullptr)};HBITMAP bitmap{};HGDIOBJ prior{};
        ~Canvas(){if(prior)SelectObject(dc,prior);if(bitmap)DeleteObject(bitmap);if(dc)DeleteDC(dc);}
    } canvas;
    const auto dc=canvas.dc;
    if(!dc)return {};
    BITMAPINFO info{};auto& header=info.bmiHeader;
    header.biSize=sizeof(header);header.biWidth=LONG(w);header.biHeight=-LONG(h);
    header.biPlanes=1;header.biBitCount=32;header.biCompression=BI_RGB;
    void* pixels{};
    canvas.bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
    if(!canvas.bitmap||!pixels)return {};
    canvas.prior=SelectObject(dc,canvas.bitmap);SetBkMode(dc,TRANSPARENT);
    const auto fill=[&](KitRectangle r,COLORREF color){
        RECT box{r.left,r.top,r.right,r.bottom};SetDCBrushColor(dc,color);
        FillRect(dc,&box,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    };
    const auto label=[&](const wchar_t* text,KitRectangle r,int size,COLORREF color,
                         UINT alignment=DT_LEFT,int weight=FW_SEMIBOLD){
        const auto font=CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        if(!font)return;
        const auto old=SelectObject(dc,font);SetTextColor(dc,color);
        RECT box{r.left,r.top,r.right,r.bottom};
        DrawTextW(dc,text,-1,&box,alignment|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
        SelectObject(dc,old);DeleteObject(font);
    };
    constexpr auto mint=RGB(113,248,207),cream=RGB(248,240,216),muted=RGB(173,196,192);
    constexpr auto dark=RGB(8,23,26),line=RGB(42,65,66),on=RGB(12,76,68),off=RGB(23,43,47);
    const auto brackets=[&](KitRectangle r,COLORREF color){
        for(bool right:{false,true})for(bool bottom:{false,true}){
            const auto x=right?r.right-6:r.left,y=bottom?r.bottom-6:r.top;
            fill({right?x-24:x,y,right?x+6:x+30,y+6},color);
            fill({x,bottom?y-22:y,x+6,bottom?y+6:y+28},color);
        }
    };
    if(frame.page==KitPage::tab){
        const bool touch=frame.focus==KitKey::open;
        fill({0,0,768,208},touch?on:dark);
        for(int i=0;i<3;++i)fill({44+i*23,54,55+i*23,154},mint);
        label(L"FIELD KIT",{148,0,602,202},86,cream,DT_LEFT,FW_BOLD);
        label(L"\x203a",{596,-14,754,184},142,mint,DT_CENTER);
        brackets({0,0,768,208},touch?cream:mint);
    }else{
        fill({0,0,kitWidth,kitHeight},dark);
        fill({0,0,kitWidth,9},mint);
        fill({0,10,kitWidth,134},RGB(14,34,37));
        label(L"FIELD KIT",{48,10,690,134},70,cream,DT_LEFT,FW_BOLD);
        for(int i=0;i<6;++i)fill({792+i*15,54,799+i*15,89},i<3?line:mint);
        label(L"VR",{906,10,1012,134},39,mint,DT_CENTER,FW_BOLD);
        const auto close=kitButton(KitKey::close);
        fill(close,frame.focus==KitKey::close?on:off);
        label(L"\x00d7",close,84,frame.focus==KitKey::close?mint:cream,DT_CENTER);
        const auto row=[&](KitKey key,const wchar_t* name,const wchar_t* value,bool enabled,bool active=true){
            const auto r=kitButton(key);
            const bool hot=frame.focus==key,down=hot&&frame.pressed;
            fill({26,r.bottom+8,1174,r.bottom+11},line);
            label(name,{48,r.top,r.left-16,r.bottom},59,active?cream:muted);
            fill(r,down?mint:enabled?on:off);
            label(value,r,49,down?dark:enabled?mint:muted,DT_CENTER,FW_BOLD);
            if(hot)brackets({r.left-7,r.top-6,r.right+7,r.bottom+6},mint);
        };
        const auto& s=frame.settings;
        row(KitKey::holsters,L"Body holsters",s.holsters?L"ON":L"OFF",s.holsters);
        row(KitKey::reload,L"Reload",s.reload?L"MANUAL":L"BUTTON",s.reload!=0);
        row(KitKey::chamber,L"Cycle action",s.reload==2?L"ALWAYS":s.reload?L"ON EMPTY":L"AUTO",s.reload!=0,s.reload!=0);
        row(KitKey::throwing,L"Hand throw",s.throwing?L"ON":L"OFF",s.throwing);
        if(frame.saveFailed)
            label(L"Could not save. Tap again.",{48,697,1158,794},45,RGB(255,193,109),DT_CENTER);
        else if(frame.pending)
            label(L"Release controls to apply",{48,697,1158,794},45,cream,DT_CENTER);
        else{
            label(L"Wrist menu",{48,697,704,794},48,cream);
            label(s.picker?L"AVAILABLE":L"UNBOUND",{734,697,1158,794},42,s.picker?mint:muted,DT_CENTER,FW_BOLD);
        }
        brackets({0,0,kitWidth,kitHeight},mint);
    }
    GdiFlush();std::memcpy(image.bgra.data(),pixels,image.bgra.size()*sizeof(uint32_t));
    for(auto& pixel:image.bgra)pixel|=0xff000000u;
    return image;
}
WristSelectorImage makeWristSelectorImage(const EquipmentLabels& labels){
    constexpr int width=1440,height=320;
    WristSelectorImage image{width,height,std::vector<uint32_t>(width*height)};
    struct Canvas {
        HDC dc{CreateCompatibleDC(nullptr)};
        HBITMAP bitmap{};HGDIOBJ prior{};
        ~Canvas(){if(prior)SelectObject(dc,prior);if(bitmap)DeleteObject(bitmap);if(dc)DeleteDC(dc);}
    } canvas;
    if(!canvas.dc)return {};
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=width;info.bmiHeader.biHeight=-height;info.bmiHeader.biPlanes=1;
    info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;void* pixels{};
    canvas.bitmap=CreateDIBSection(canvas.dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
    if(!canvas.bitmap||!pixels)return {};
    canvas.prior=SelectObject(canvas.dc,canvas.bitmap);
    SetBkMode(canvas.dc,TRANSPARENT);
    const auto fill=[&](RECT rect,COLORREF color){auto brush=CreateSolidBrush(color);FillRect(canvas.dc,&rect,brush);DeleteObject(brush);};
    const auto text=[&](std::wstring value,RECT rect,int size,COLORREF color,bool bold=false){
        auto font=CreateFontW(-size,0,0,0,bold?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        const auto prior=SelectObject(canvas.dc,font);SetTextColor(canvas.dc,color);
        DrawTextW(canvas.dc,value.c_str(),static_cast<int>(value.size()),&rect,DT_CENTER|DT_WORDBREAK|DT_NOPREFIX);
        SelectObject(canvas.dc,prior);DeleteObject(font);
    };
    fill({0,0,width,height},RGB(14,22,25));
    text(L"CHOOSE EQUIPMENT",{20,12,width-20,64},38,RGB(235,199,110),true);
    constexpr const wchar_t* names[]{L"PRIMARY",L"SECONDARY",L"SUPPORT",L"ITEMS"};
    for(int n=0;n<4;++n){
        const int left=16+n*356,right=left+340;
        fill({left,70,right,252},RGB(35,50,55));
        fill({left,70,right,74},RGB(143,195,198));
        text(names[n],{left+8,87,right-8,145},40,RGB(247,247,237),true);
        const auto length=strnlen_s(labels[n].data(),labels[n].size());
        const std::string label(labels[n].data(),length);
        text(std::wstring(label.begin(),label.end()),{left+12,156,right-12,242},30,
            label=="UNBOUND"?RGB(130,140,140):RGB(166,218,220));
    }
    text(L"Choose a category. Release the trigger to close.",{20,270,width-20,315},27,RGB(207,220,221));
    GdiFlush();std::memcpy(image.bgra.data(),pixels,image.bgra.size()*sizeof(uint32_t));
    for(auto& pixel:image.bgra)pixel|=0xff000000u;
    return image;
}
WristSelectorImage makeAccWristHintImage(std::string_view idroidBinding){
    constexpr int width=1024,height=256;
    WristSelectorImage image{width,height,std::vector<uint32_t>(width*height)};
    struct Canvas {
        HDC dc{CreateCompatibleDC(nullptr)};HBITMAP bitmap{};HGDIOBJ prior{};
        ~Canvas(){if(prior)SelectObject(dc,prior);if(bitmap)DeleteObject(bitmap);if(dc)DeleteDC(dc);}
    } canvas;
    if(!canvas.dc)return {};
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=width;info.bmiHeader.biHeight=-height;info.bmiHeader.biPlanes=1;
    info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;void* pixels{};
    canvas.bitmap=CreateDIBSection(canvas.dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
    if(!canvas.bitmap||!pixels)return {};
    canvas.prior=SelectObject(canvas.dc,canvas.bitmap);SetBkMode(canvas.dc,TRANSPARENT);
    const auto fill=[&](RECT rect,COLORREF color){
        auto brush=CreateSolidBrush(color);FillRect(canvas.dc,&rect,brush);DeleteObject(brush);
    };
    const auto line=[&](std::wstring value,RECT rect,int size,COLORREF color){
        // Long personal chords retain their complete text. Fit the glyphs to
        // this line instead of clipping the actual configured gesture.
        for(;size>=22;size-=2){
            auto font=CreateFontW(-size,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
            if(!font)return;
            const auto prior=SelectObject(canvas.dc,font);RECT measure{};
            DrawTextW(canvas.dc,value.c_str(),static_cast<int>(value.size()),&measure,DT_CALCRECT|DT_SINGLELINE|DT_NOPREFIX);
            const bool fits=measure.right<=rect.right-rect.left||size==22;
            if(fits){SetTextColor(canvas.dc,color);DrawTextW(canvas.dc,value.c_str(),static_cast<int>(value.size()),&rect,
                DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);}
            SelectObject(canvas.dc,prior);DeleteObject(font);if(fits)return;
        }
    };
    fill({0,0,width,height},RGB(12,22,27));
    fill({0,0,12,height},RGB(235,199,110));
    const std::string gesture(idroidBinding);
    const auto split=gesture.find('\n');
    const auto title=split==std::string::npos?gesture+" : iDROID":gesture.substr(0,split);
    const auto detail=split==std::string::npos?std::string("MISSIONS TO DEPLOY"):gesture.substr(split+1);
    line(std::wstring(title.begin(),title.end()),{30,22,width-22,126},62,RGB(239,245,239));
    line(std::wstring(detail.begin(),detail.end()),{30,130,width-22,236},52,RGB(235,199,110));
    GdiFlush();std::memcpy(image.bgra.data(),pixels,image.bgra.size()*sizeof(uint32_t));
    for(auto& pixel:image.bgra)pixel|=0xff000000u;
    return image;
}
}
