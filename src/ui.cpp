#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "ui.h"
#include "menu.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace ui {
using namespace ImGui;
ImU32 bg = IM_COL32(20,16,42,255), panel = IM_COL32(31,26,62,255), edge = IM_COL32(66,57,99,255);
ImU32 fg = IM_COL32(245,242,255,255), dim = IM_COL32(136,125,173,255), accent = IM_COL32(255,31,100,255);
ImFont *regular, *bold, *heavy, *logo;
static ImFont* resource_font(int id, float size, float intensity) {
    HMODULE mod = GetModuleHandleW(nullptr);
    HRSRC resource = FindResourceW(mod, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));
    void* data = resource ? LockResource(LoadResource(mod,resource)) : nullptr;
    if (!data) return GetIO().Fonts->AddFontDefault();
    ImFontConfig cfg;
    cfg.FontDataOwnedByAtlas = false;
    cfg.RasterizerMultiply = intensity;
    cfg.OversampleH = 3;
    cfg.OversampleV = 2;
    return GetIO().Fonts->AddFontFromMemoryTTF(data,int(SizeofResource(mod,resource)),size,&cfg);
}
void setup() {
    regular = resource_font(201,12,1.12f);
    bold = resource_font(202,12,1.14f);
    heavy = resource_font(203,12,1.14f);
    logo = resource_font(204,18,1.15f);
    GetIO().FontDefault = regular;
    auto& s = GetStyle();
    s.WindowPadding = {8,8}; s.FramePadding = {5,3}; s.ItemSpacing = {5,4};
    s.WindowRounding = s.PopupRounding = 4; s.FrameRounding = 2;
    s.WindowBorderSize = 0; s.PopupBorderSize = 1; s.ScrollbarSize = 5;
    s.DisplayWindowPadding = s.DisplaySafeAreaPadding = {1,1};
    s.MouseCursorScale = 1;
    s.Colors[ImGuiCol_Text] = ColorConvertU32ToFloat4(fg);
    s.Colors[ImGuiCol_TextDisabled] = ColorConvertU32ToFloat4(dim);
    s.Colors[ImGuiCol_CheckMark] = ColorConvertU32ToFloat4(accent);
}
float length(const char* text, ImFont* font) {
    if (!font) font = regular;
    return font->CalcTextSizeA(font->FontSize,FLT_MAX,0,text).x;
}
void label(float x,float cy,const char* text,ImU32 color,ImFont* font,float align) {
    if (!font) font = regular;
    const ImVec2 pos(roundf(x - (align == 0 ? 0 : length(text,font) * align)), roundf(cy - font->FontSize * .5f));
    GetWindowDrawList()->AddText(font,font->FontSize,pos,color,text);
}
ImU32 mix(ImU32 a, ImU32 b, float t) {
    ImVec4 ca = ColorConvertU32ToFloat4(a), cb = ColorConvertU32ToFloat4(b);
    return ColorConvertFloat4ToU32({ca.x+(cb.x-ca.x)*t, ca.y+(cb.y-ca.y)*t,
                                    ca.z+(cb.z-ca.z)*t, ca.w+(cb.w-ca.w)*t});
}
float fade(const char* id, bool on) {
    float* f = GetStateStorage()->GetFloatRef(GetID(id),on ? 1.f : 0.f);
    *f += (float(on) - *f) * (1.f - expf(-GetIO().DeltaTime*22));
    return *f;
}
bool hit(const char* id,int x,int y,int w,int h) {
    SetCursorScreenPos({float(x),float(y)});
    bool pressed = InvisibleButton(id,{float(w),float(h)},ImGuiButtonFlags_EnableNav);
    if (IsItemHovered()) SetMouseCursor(ImGuiMouseCursor_Hand);
    return pressed;
}
void group(int x,int y,int w,int h,const char* title) {
    auto* d=GetWindowDrawList();
    ImVec2 a{float(x),float(y)}, b{float(x+w),float(y+h)};
    d->AddRectFilled(a,b,panel,4);
    d->AddRect(a,b,edge,4);
    if (title && *title) {
        float left = a.x+8, right = a.x+17+ceilf(length(title,bold));
        d->AddRectFilled({left,a.y},{right,a.y+2},panel);
        label(a.x+12,a.y+.5f,title,fg,bold);
    }
}
bool button(const char* id,int x,int y,int w,int h,const char* text) {
    bool pressed = hit(id,x,y,w,h);
    float t = fade(id,IsItemHovered()||IsItemActive());
    auto* d=GetWindowDrawList();
    d->AddRectFilled({float(x),float(y)},{float(x+w),float(y+h)},mix(bg,edge,t*.52f),2);
    label(x+w*.5f,y+h*.5f,text,IsItemActive()?accent:fg,bold,.5f);
    return pressed;
}
bool gear(const char* id,int cx,int cy) {
    bool clicked = hit(id,cx-9,cy-9,18,18);
    icon(10,float(cx),float(cy),mix(dim,fg,fade(id,IsItemHovered())));
    return clicked;
}
bool tick(const char* id,int right,int cy,bool& value) {
    bool clicked = hit(id,right-14,cy-9,17,18);
    if (clicked) value=!value;
    auto* d=GetWindowDrawList();
    const float x=float(right-12), y=float(cy-6);
    d->AddRectFilled({x,y},{x+12,y+12},mix(bg,edge,fade(id,IsItemHovered())*.65f),2);
    if (value) {
        const ImVec2 mark[]={{x+1.7f,y+5.6f},{x+4.6f,y+8.5f},{x+10.3f,y+2.9f}};
        d->AddPolyline(mark,3,accent,ImDrawFlags_None,2.f);
    }
    return clicked;
}
bool slider(const char* id,int right,int cy,int& value,int lo,int hi,const char* suffix) {
    int initial=value;
    const float x=float(right-100),y=float(cy-7);
    hit(id,right-100,cy-8,100,16);
    const bool hot=IsItemHovered(), active=IsItemActive();
    if(active && IsMouseDown(ImGuiMouseButton_Left)) {
        float v=std::clamp((GetMousePos().x-x-1)/98.f,0.f,1.f);
        value=lo+int(roundf(v*(hi-lo)));
    }
    if(hot && GetIO().MouseWheel!=0) value+=GetIO().MouseWheel>0?1:-1;
    if(IsItemFocused()) value+=int(IsKeyPressed(ImGuiKey_RightArrow))-int(IsKeyPressed(ImGuiKey_LeftArrow));
    value=std::clamp(value,lo,hi);
    auto* d=GetWindowDrawList();
    d->AddRectFilled({x,y},{x+100,y+14},mix(bg,edge,fade(id,hot||active)*.4f),2);
    const float fill=100.f*(value-lo)/(hi-lo);
    if(fill>.01f) d->AddRectFilled({x,y},{x+fill,y+14},accent,2);
    char text[64];
    if (value == 0 && std::string(id)=="accuracy") std::snprintf(text,sizeof text,"Auto");
    else std::snprintf(text,sizeof text,"%d%s",value,suffix);
    label(x+50,float(cy),text,fill>0||hot||active?fg:dim,regular,.5f);
    return value!=initial;
}
void input(const char* id,int x,int y,int w,int h,char* buf,int size,const char* hint) {
    SetCursorScreenPos({float(x),float(y)});
    SetNextItemWidth(float(w));
    PushStyleVar(ImGuiStyleVar_FramePadding,{5,(h-regular->FontSize)*.5f});
    PushStyleColor(ImGuiCol_FrameBg,bg);
    PushStyleColor(ImGuiCol_TextDisabled,dim);
    PushStyleColor(ImGuiCol_TextSelectedBg,mix(accent,bg,.5f));
    InputTextWithHint(id,hint,buf,size,ImGuiInputTextFlags_AutoSelectAll);
    PopStyleColor(3); PopStyleVar();
}
static std::string fit(std::string text,float size) {
    if (length(text.c_str()) <= size) return text;
    while(!text.empty() && length(text.c_str())>size-9) text.pop_back();
    return text+"...";
}
bool combo(const char* id,int right,int cy,int& value,const std::vector<std::string>& options,bool multi,int width) {
    if (options.empty()) return false;
    const int x=right-width, y=cy-9, initial=value;
    PushID(id);
    if (hit("box",x,y,width,18)) OpenPopup("list");
    bool open=IsPopupOpen("list"), hot=IsItemHovered();
    auto* d=GetWindowDrawList();
    d->AddRectFilled({float(x),float(y)},{float(right),float(y+18)},mix(bg,edge,fade("hover",hot||open)*.4f),2);
    std::string text;
    auto selected=[&](int i){return multi ? (value & (1<<i))!=0 : i==value;};
    for(int i=0;i<int(options.size());i++) if(selected(i)) {
        if(!text.empty()) text+=", ";
        text+=options[i];
    }
    if(text.empty()) text="None";
    label(float(x+5),float(cy),fit(text,float(width-19)).c_str(),open||hot?fg:dim);
    if(hot && length(text.c_str())>width-19 && IsItemHovered(ImGuiHoveredFlags_DelayNormal)) SetTooltip("%s",text.c_str());
    float cx=float(right-9), yy=float(cy), sign=open?-1.f:1.f;
    ImVec2 arrow[]={{cx-3,yy-sign},{cx,yy+sign*2},{cx+3,yy-sign}};
    d->AddPolyline(arrow,3,open?fg:dim,0,1.3f);
    const int height=int(options.size())*19+6;
    int popw=width;
    for(auto& o:options) popw=std::max(popw,int(ceilf(length(o.c_str(),bold)))+16);
    const int px=right-popw, py=(cy+12+height<menu::Height)?cy+12:cy-12-height;
    SetNextWindowPos({float(px),float(py)});
    SetNextWindowSize({float(popw),float(height)});
    if(BeginPopup("list",ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoMove)) {
        for(int i=0;i<int(options.size());++i) {
            int top=py+3+19*i;
            PushID(i);
            if(hit("select",px+2,top,popw-4,19)) {
                if(multi) value^=1<<i;
                else { value=i; CloseCurrentPopup(); }
            }
            bool hovered=IsItemHovered();
            if(hovered) GetWindowDrawList()->AddRectFilled({float(px+3),float(top)},{float(right-3),float(top+19)},edge,2);
            label(float(px+6),float(top+9),options[i].c_str(),selected(i)?accent:hovered?fg:dim,selected(i)?bold:regular);
            PopID();
        }
        EndPopup();
    }
    PopID();
    return initial!=value;
}
void swatch(const char* id,int right,int cy,ImU32& value) {
    PushID(id);
    if(hit("swatch",right-18,cy-8,18,16)) OpenPopup("picker");
    auto* d=GetWindowDrawList();
    float x=float(right-16),y=float(cy-5);
    d->AddRectFilled({x,y},{x+16,y+10},bg,2);
    d->AddRectFilled({x+1,y+1},{x+15,y+9},value,1);
    if(IsItemHovered()) d->AddRect({x,y},{x+16,y+10},fg,2);
    if(BeginPopupContextItem("colors")) {
        static ImU32 clipboard = 0xffffffff;
        if(MenuItem("Copy color")) clipboard=value;
        if(MenuItem("Paste color")) value=clipboard;
        EndPopup();
    }
    SetNextWindowPos({float(std::clamp(right-195,2,641)),float(std::clamp(cy+12,2,317))});
    if(BeginPopup("picker",ImGuiWindowFlags_NoMove)) {
        ImVec4 color=ColorConvertU32ToFloat4(value);
        SetNextItemWidth(181);
        if(ColorPicker4("##color",&color.x,ImGuiColorEditFlags_NoSmallPreview|ImGuiColorEditFlags_NoSidePreview|
            ImGuiColorEditFlags_AlphaBar|ImGuiColorEditFlags_NoOptions|ImGuiColorEditFlags_DisplayHex)) value=ColorConvertFloat4ToU32(color);
        EndPopup();
    }
    PopID();
}
static double toast_time=-10;
static std::string toast;
void notify(const std::string& message) {toast_time=GetTime();toast=message;}
void notifications() {
    float t=float(GetTime()-toast_time);
    if(t>=2.4f) return;
    float alpha=std::clamp(std::min(t*10,(2.4f-t)*4),0.f,1.f);
    float x=menu::Width-23-length(toast.c_str(),bold)-26, y=518+(1-alpha)*12;
    auto* d=GetForegroundDrawList();
    d->AddRectFilled({x,y},{menu::Width-23,y+28},GetColorU32(bg,alpha),3);
    d->AddRectFilled({x,y},{x+2,y+28},GetColorU32(accent,alpha));
    d->AddText(bold,bold->FontSize,{x+14,y+8},GetColorU32(fg,alpha),toast.c_str());
}
} // namespace ui
