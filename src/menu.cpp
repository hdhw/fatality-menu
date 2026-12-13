#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "menu.h"
#include "pages.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <cctype>
#include <array>
#include <sstream>

namespace menu {
using namespace ImGui;
using namespace ui;
namespace fs = std::filesystem;
namespace {
constexpr const char* tabs[]={"RAGE","LEGIT","VISUALS","MISC","LUA","SKINS"};
constexpr const char* visual_tabs[]={"Local","Enemy","Team","World"};
constexpr const char* theme_key="3.0/MENU/Theme";
constexpr const char* scale_key="3.0/MENU/DPI scale";
std::vector<Page> pages;
using Settings=std::map<std::string,Value>;
Settings settings;
int tab=0, sub[6]={}, profile[2]={};
std::vector<int> profiles[2]={{0},{0}};
const Strings types={"General","Pistols","Heavy pistols","SMGs","Rifles","Scout","AWP","Auto snipers","Heavy"};
bool close_requested=false, dark=false;
float mark_x=-1,mark_w=0;
std::string focus_key;
double focus_end=0;
char query[80]{}, config_name[40]="Default";
std::vector<std::string> files;
int file_index=0;
std::string waiting;

std::string key_for(const Page& p, const Item& item) {
    if(p.tab>1 || p.sub || !profile[p.tab]) return item.key;
    return item.key+"/"+std::to_string(profile[p.tab]);
}
Value& state(const Page& p,const Item& item) {
    return settings.try_emplace(key_for(p,item),item.initial).first->second;
}
void reset() {
    settings.clear();
    for(int n=0;n<2;n++) { profiles[n]={0}; profile[n]=0; }
    for(auto& p:pages) for(auto& g:p.groups) for(auto& i:g.items) settings[i.key]=i.initial;
}
void palette() {
    dark=settings.at(theme_key).n==1;
    panel=dark?IM_COL32(29,29,29,255):IM_COL32(31,26,62,255);
    bg=dark?IM_COL32(21,21,21,255):IM_COL32(20,16,42,255);
    edge=dark?IM_COL32(45,45,45,255):IM_COL32(66,57,99,255);
    dim=dark?IM_COL32(125,125,125,255):IM_COL32(136,125,173,255);
    fg=dark?IM_COL32(243,243,243,255):IM_COL32(245,242,255,255);
    accent=dark?IM_COL32(255,61,75,255):IM_COL32(255,31,100,255);
    auto& c=GetStyle().Colors;
    auto color=[&](ImGuiCol index,ImU32 v){ c[index]=ColorConvertU32ToFloat4(v); };
    color(ImGuiCol_PopupBg,panel);color(ImGuiCol_WindowBg,bg);color(ImGuiCol_Border,edge);
    color(ImGuiCol_FrameBg,bg);color(ImGuiCol_FrameBgHovered,edge);color(ImGuiCol_FrameBgActive,edge);
    color(ImGuiCol_Text,fg);color(ImGuiCol_TextDisabled,dim);color(ImGuiCol_CheckMark,accent);
    color(ImGuiCol_Header,mix(bg,edge,.6f));color(ImGuiCol_HeaderHovered,edge);color(ImGuiCol_HeaderActive,edge);
    color(ImGuiCol_ScrollbarBg,bg);color(ImGuiCol_ScrollbarGrab,edge);color(ImGuiCol_ScrollbarGrabHovered,dim);
    color(ImGuiCol_ScrollbarGrabActive,accent);color(ImGuiCol_NavCursor,accent);color(ImGuiCol_SliderGrab,accent);
    color(ImGuiCol_Button,bg);color(ImGuiCol_ButtonHovered,edge);color(ImGuiCol_ButtonActive,dim);
}
void header() {
    auto* d=GetWindowDrawList();
    d->AddRectFilled({0,0},{Width,50},panel);
    const ImU32 shadow=IM_COL32(0,0,12,175);
    d->AddRectFilledMultiColor({0,50},{Width,62},shadow,shadow,0,0);
    label(25,27,"FATALITY",IM_COL32(255,38,67,255),logo);
    label(23,29,"FATALITY",IM_COL32(77,56,255,255),logo);
    label(24,28,"FATALITY",0xfffefbff,logo);
    int x=134, target_x=0, target_w=0;
    constexpr int widths[]={49,50,67,47,40,54};
    for(int n=0;n<6;n++) {
        int i=(dark && n>=4)?9-n:n;
        PushID(i);
        int w=widths[i];
        if(hit("tab",x-5,12,w+10,32)) {tab=i;waiting.clear();}
        const bool active=tab==i;
        const ImU32 color=mix(dim,fg,fade("bright",active||IsItemHovered()));
        if(active) { target_x=x;target_w=w; }
        if(active&&dark) d->AddRectFilled({float(x-6),11},{float(x+w+6),40},edge,3);
        icon(i,float(x+7),27.5f,dark&&active?accent:color);
        label(float(x+17),28,tabs[i],color,active?heavy:bold);
        x+=w+16;
        PopID();
    }
    float speed=1.f-expf(-GetIO().DeltaTime*26);
    if(mark_x<0) {mark_x=float(target_x);mark_w=float(target_w);}
    mark_x+=(target_x-mark_x)*speed;mark_w+=(target_w-mark_w)*speed;
    if(!dark) d->AddRectFilled({roundf(mark_x),38},{roundf(mark_x+mark_w),40},accent);
    label(792,19,"dev",fg,bold,1);
    label(792,31,"never",accent,bold,1);
    label(792-ceilf(length("never",bold))-3,31,"alpha - expires:",dim,regular,1);
    d->AddCircleFilled({810,25},14,mix(bg,0xff000000,.22f),36);
    if(hit("profile",670,6,156,38)) OpenPopup("profile menu");
    SetNextWindowPos({670,45});SetNextWindowSize({157,92});
    if(BeginPopup("profile menu",ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollbar)) {
        label(682,61,"dev",fg,bold);label(814,61,"alpha",dim,regular,1);
        if(button("theme",681,74,135,23,dark?"Fatality theme":"Dark theme")) {settings.at(theme_key).n=!dark;CloseCurrentPopup();}
        if(button("close",681,103,135,23,"Exit")) close_requested=true;
        EndPopup();
    }
}
void subnavigation() {
    auto* d=GetWindowDrawList();
    if(tab<2) {
        for(int i=0;i<(tab==0?2:1);++i) {
            int x=i?62:12;
            if(hit(i?"aa":"aim",x,65,i?58:48,23)) sub[tab]=i;
            bool active=sub[tab]==i;
            const char* name=i?"Anti-aim":"Aimbot";
            label(float(x),76,name,active||IsItemHovered()?fg:dim,active?bold:regular);
            if(active) d->AddRectFilled({float(x),85},{float(x)+ceilf(length(name,bold)),87},accent);
        }
        if(sub[tab]) return;
        int y=113,remove=-1;
        for(int id:profiles[tab]) {
            PushID(id);
            if(hit("category",10,y-10,105,21)) profile[tab]=id;
            if(id && BeginPopupContextItem("remove")) {
                if(MenuItem("Remove")) remove=id;
                EndPopup();
            }
            bool active=profile[tab]==id;
            label(23,float(y),types[id].c_str(),active||IsItemHovered()?fg:dim,active?bold:regular);
            if(active) d->AddRectFilled({14,float(y-8)},{16,float(y+8)},accent);
            PopID();y+=24;
        }
        auto& list=profiles[tab];
        if(remove>0) {
            list.erase(std::remove(list.begin(),list.end(),remove),list.end());
            if(profile[tab]==remove) profile[tab]=0;
        }
        if(list.size()<types.size()) {
            if(hit("add",14,511,97,27)) OpenPopup("category list");
            label(63,525,"+ Add",IsItemHovered()?fg:dim,regular,.5f);
            SetNextWindowPos({12,513},{}, {0,1});
            if(BeginPopup("category list")) {
                for(int i=1;i<int(types.size());++i) if(std::find(list.begin(),list.end(),i)==list.end()) {
                    if(MenuItem(types[i].c_str())) {list.push_back(i);profile[tab]=i;}
                }
                EndPopup();
            }
        }
    } else if(tab==2) {
        for(int i=0;i<4;++i) {
            int y=75+24*i;
            if(hit(visual_tabs[i],11,y-10,99,21)) sub[tab]=i;
            bool active=sub[tab]==i;
            label(23,float(y),visual_tabs[i],active||IsItemHovered()?fg:dim,active?bold:regular);
            if(active) d->AddRectFilled({14,float(y-8)},{16,float(y+8)},accent);
        }
    }
}
void popup_at(const char* id,int x,int y,int w,int h,const Item& i,Value& v,bool bind) {
    x=std::clamp(x,3,Width-w-3);y=std::clamp(y,3,Height-h-3);
    SetNextWindowPos({float(x),float(y)});SetNextWindowSize({float(w),float(h)});
    if(!BeginPopup(id,ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollbar)) return;
    int r=x+w-12;
    label(float(x+12),float(y+15),i.name.c_str(),fg,bold);
    if(bind) {
        label(float(x+12),float(y+42),"Key",dim);
        label(float(x+12),float(y+68),"Mode",dim);
        if(button("pick key",r-100,y+31,100,22,waiting==i.key?"Press a key":v.key?GetKeyName(ImGuiKey(v.key)):"None")) waiting=i.key;
        if(i.kind==Kind::Toggle) combo("mode",r,y+68,v.mode,{"Toggle","Hold","Always"});
        else label(float(r),float(y+68),i.kind==Kind::Select?"Cycle":"Toggle",fg,regular,1);
        if(waiting==i.key && !IsWindowAppearing()) {
            for(int k=ImGuiKey_NamedKey_BEGIN;k<=ImGuiKey_MouseX2;++k) {
                if(!IsKeyPressed(ImGuiKey(k),false)) continue;
                v.key=(k==ImGuiKey_Escape||k==ImGuiKey_Delete||k==ImGuiKey_Backspace)?0:k;
                waiting.clear();CloseCurrentPopup();break;
            }
        }
        if(button("clear",x+12,y+87,83,22,"Clear")) { v.key=0;v.mode=0;waiting.clear();CloseCurrentPopup(); }
        if(button("defaults",r-83,y+87,83,22,"Reset")) {v=i.initial;waiting.clear();CloseCurrentPopup();}
    } else {
        const bool move=i.name=="Autostop";
        const bool audio=i.name=="Hitsound";
        const bool esp=i.name=="Box"||i.name=="Armor"||i.name=="Health"||i.name=="Ammo";
        label(float(x+12),float(y+42),move?"Conditions":audio?"Sound":esp?"Style":"Mode",dim);
        if(move) combo("extra",r,y+42,v.extra,{"Early","Between shots","In air","On key"},true);
        else if(audio) combo("extra",r,y+42,v.extra,{"Default","Bell","Pop","Tap"});
        else if(esp) combo("extra",r,y+42,v.extra,{"Default","Solid","Gradient"});
        else combo("extra",r,y+42,v.extra,{"Default","Static","Dynamic","Custom"});
        label(float(x+12),float(y+69),audio?"Volume":esp?"Opacity":i.name=="Thirdperson"?"Distance":"Amount",dim);
        slider("level",r,y+69,v.level,0,100,"%");
        if(button("reset",x+12,y+87,w-24,22,"Reset")) {v.extra=0;v.level=50;CloseCurrentPopup();}
    }
    EndPopup();
}
void draw_row(Page& p, Group& g,Item& i,int cy) {
    Value& v=state(p,i);
    PushID(key_for(p,i).c_str());
    int x=g.x+16,r=g.x+g.w-18;
    float yy=float(cy);
    int field=(i.kind==Kind::Toggle?17:i.kind==Kind::Colors?0:100);
    const int detail=(i.hasGear?22:0)+i.swatches*28;
    if(i.kind==Kind::Select || i.kind==Kind::Multi)
        field=std::clamp(int(r-x-length(i.name.c_str())-detail-5),66,100);
    const int label_w=std::max(20,r-x-field-detail-2);
    if(hit("caption",x,cy-10,label_w,20) && i.kind==Kind::Toggle) v.n=!v.n;
    const bool hot=IsItemHovered();
    if(IsItemClicked(ImGuiMouseButton_Right)) {waiting.clear(); OpenPopup("bind");}
    bool highlighted=i.key==focus_key && GetTime()<focus_end;
    if(highlighted) GetWindowDrawList()->AddRectFilled({float(x-6),yy-11},{float(r+6),yy+11},GetColorU32(accent,.14f),2);
    bool warning=i.name=="Untrusted features";
    ImU32 color=highlighted?accent:warning?IM_COL32(241,172,100,255):fg;
    if(i.name=="Scoreboard items" || i.name=="Automatic release") color=dim;
    if(hot) color=mix(color,accent,.32f);
    label(float(x),yy,i.name.c_str(),color);
    if(v.key) {
        auto key=GetKeyName(ImGuiKey(v.key));
        if(length(i.name.c_str())+length(key)+7<label_w) label(float(x+label_w-4),yy,key,dim,regular,1);
    }
    switch(i.kind) {
        case Kind::Toggle:{ bool val=v.n!=0;tick("tick",r,cy,val); v.n=val; break; }
        case Kind::Range:slider(i.name=="Hit-chance"?"accuracy":"slider",r,cy,v.n,i.min,i.max,i.suffix.c_str());break;
        case Kind::Select:case Kind::Multi:combo("select",r,cy,v.n,i.options,i.kind==Kind::Multi,field); break;
        default:break;
    }
    if(i.kind!=Kind::Colors && IsItemClicked(ImGuiMouseButton_Right)) {waiting.clear();OpenPopup("bind");}
    int right=r-field-3;
    for(int k=i.swatches-1;k>=0;--k) {
        PushID(k); swatch("color",right,cy,v.color[k]); PopID(); right-=23;
    }
    if(i.hasGear && gear("gear",right-9,cy)) OpenPopup("settings");
    popup_at("settings",right-185,cy+10,202,120,i,v,false);
    popup_at("bind",g.x+16,cy+9,202,120,i,v,true);
    PopID();
}
void draw_preview(Page& p) {
    mascot(476,279);
    auto* d=GetWindowDrawList();
    for(auto& i:p.groups[1].items) {
        auto& val=state(p,i);
        if(!val.n)continue;
        auto c=val.color[0];
        if(i.name=="Box") {
            d->AddRect({405,170},{546,389},IM_COL32(0,0,0,165));
            d->AddRect({406,171},{545,388},c);
        } else if(i.name=="Name") label(476,159,"dev",c,bold,.5f);
        else if(i.name=="Health") d->AddRectFilled({399,197},{402,389},c);
        else if(i.name=="Armor") d->AddRectFilled({550,222},{553,389},c);
        else if(i.name=="Ammo") d->AddRectFilled({406,392},{514,395},c);
        else if(i.name=="Item name")label(476,406,"Item",c,regular,.5f);
        else if(i.name=="Item icon") icon(5,476,425,c);
        else if(i.name=="Info")label(558,178,"100",fg);
        else if(i.name=="Skeleton") {
            d->AddLine({476,194},{476,323},c);d->AddLine({424,217},{531,267},c);
            d->AddLine({476,323},{456,354},c);d->AddLine({476,323},{510,375},c);
        }
    }
}
void page() {
    if(tab==5) {skins();return;}
    if(tab==4) {lua();return;}
    subnavigation();
    for(auto& p:pages) if(p.tab==tab && p.sub==sub[tab]) {
        for(auto& g:p.groups) {
            group(g.x,g.y,g.w,g.h,g.title.c_str());
            int cy=g.y+28;
            for(auto& i:g.items) {
                if(i.kind==Kind::Preview) draw_preview(p);
                else draw_row(p,g,i,cy);
                cy+=g.step;
            }
        }
    }
}

fs::path directory() {
    wchar_t name[32768]={};
    GetModuleFileNameW(nullptr,name,32768);
    return fs::path(name).parent_path()/L"profiles";
}
bool valid(const std::string& name) {
    return !name.empty() && name.size()<sizeof(config_name) && name.front()!=' ' && name.back()!=' ' &&
        std::all_of(name.begin(),name.end(),[](unsigned char ch){return std::isalnum(ch)||ch=='_'||ch==' '||ch=='-';});
}
void refresh() {
    files.clear();file_index=0;
    std::error_code ec;
    fs::directory_iterator it(directory(),ec),end;
    for(;!ec && it!=end;it.increment(ec)) {
        if(it->path().extension()!=".fui" || !it->is_regular_file(ec)) continue;
        auto name=it->path().stem().u8string();
        if(valid(name)) files.push_back(name);
    }
    std::sort(files.begin(),files.end());
    auto found=std::find(files.begin(),files.end(),config_name);
    if(found!=files.end()) file_index=int(found-files.begin());
}
void save() {
    if(!valid(config_name)) { notify("Use letters, numbers, spaces, - or _");return; }
    std::error_code ec;
    fs::create_directories(directory(),ec);
    if(ec) {notify("Cannot create profiles folder");return;}
    auto path=directory()/(std::string(config_name)+".fui");
    auto temp=path;temp+=".tmp";
    std::ofstream out(temp);
    out<<"FUI1\n";
    for(int t=0;t<2;++t) for(int id:profiles[t]) out<<"group "<<t<<' '<<id<<'\n';
    for(auto& [k,v]:settings) out<<"value "<<std::quoted(k)<<' '<<v.n<<' '<<v.color[0]<<' '<<v.color[1]<<' '<<v.color[2]<<' '
        <<v.key<<' '<<v.mode<<' '<<v.extra<<' '<<v.level<<'\n';
    out.close();
    if(!out || !MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING)) {notify("Could not save profile");return;}
    refresh();notify(std::string("Saved ")+config_name);
}
void load_profile() {
    if(files.empty()) {notify("No saved profiles");return;}
    const std::string name=files[file_index];
    std::ifstream in(directory()/(name+".fui"));
    std::string marker,k;
    if(!(in>>marker)||marker!="FUI1") {notify("Invalid profile");return;}
    Settings next;
    std::vector<int> ids[2]={{0},{0}};
    while(in>>marker) {
        if(marker=="group") {
            int t,id;
            if(!(in>>t>>id)||t<0||t>1||id<0||id>=int(types.size())) {notify("Invalid group");return;}
            if(std::find(ids[t].begin(),ids[t].end(),id)==ids[t].end()) ids[t].push_back(id);
        } else if(marker=="value") {
            Value v;
            if(!(in>>std::quoted(k)>>v.n>>v.color[0]>>v.color[1]>>v.color[2]>>v.key>>v.mode>>v.extra>>v.level)
                ||(v.key && (v.key<ImGuiKey_NamedKey_BEGIN||v.key>ImGuiKey_MouseX2))||v.mode<0||v.mode>2||k.size()>150) {
                notify("Invalid setting");return;
            }
            next[k]=v;
        } else {notify("Invalid profile");return;}
    }
    reset();
    for(int t=0;t<2;++t) profiles[t]=ids[t];
    for(auto& p:pages) for(auto& g:p.groups) for(auto& i:g.items) {
        for(int group=0;group<((p.tab<2&&!p.sub)?int(types.size()):1);group++) {
            auto key=i.key+(group?"/"+std::to_string(group):"");
            if(auto it=next.find(key);it!=next.end()) settings[key]=it->second;
        }
    }
    std::snprintf(config_name,sizeof config_name,"%s",name.c_str());
    notify("Loaded "+name);
}
void profiles_popup() {
    SetNextWindowPos({20,305});SetNextWindowSize({270,247});
    if(!BeginPopup("profiles",ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollbar)) return;
    label(33,321,"CONFIGURATIONS",fg,bold);
    input("##name",33,336,244,24,config_name,sizeof config_name,"Profile name");
    SetCursorScreenPos({33,367});
    PushStyleColor(ImGuiCol_ChildBg,bg);
    if(BeginChild("##files",{244,106})) {
        if(files.empty()) {SetCursorPos({8,8});TextDisabled("No saved profiles");}
        for(int n=0;n<int(files.size());++n) {
            PushStyleColor(ImGuiCol_Text,n==file_index?accent:dim);
            if(Selectable(files[n].c_str(),false,ImGuiSelectableFlags_NoAutoClosePopups,{0,18})) {
                file_index=n;std::snprintf(config_name,sizeof config_name,"%s",files[n].c_str());
            }
            PopStyleColor();
        }
    }
    EndChild(); PopStyleColor();
    if(button("save",33,481,118,24,"Save")) save();
    if(button("load",159,481,118,24,"Load")) load_profile();
    if(button("reset",33,513,118,24,"Reset")) {reset();notify("Settings reset");}
    if(button("delete",159,513,118,24,"Delete")&&!files.empty()) OpenPopup("confirm");
    if(BeginPopup("confirm")) {
        if(!files.empty()) {
            Text("Delete %s?",files[file_index].c_str());
            if(Button("Delete")) {
                std::error_code ec;
                fs::remove(directory()/(files[file_index]+".fui"),ec);
                notify(ec?"Could not delete profile":"Profile deleted");refresh();CloseCurrentPopup();
            }
            SameLine();if(Button("Cancel")) CloseCurrentPopup();
        }
        EndPopup();
    }
    EndPopup();
}
bool matches(const std::string& text,const std::string& q) {
    return std::search(text.begin(),text.end(),q.begin(),q.end(),[](unsigned char a,unsigned char b){return std::tolower(a)==std::tolower(b);})!=text.end();
}
void search_popup() {
    SetNextWindowPos({20,272});SetNextWindowSize({357,280});
    if(!BeginPopup("search",ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollbar)) return;
    label(33,289,"SEARCH",fg,bold);
    if(IsWindowAppearing()) SetKeyboardFocusHere();
    input("##query",33,304,331,24,query,sizeof query,"Start typing...");
    SetCursorScreenPos({33,336});
    PushStyleColor(ImGuiCol_ChildBg,bg);
    if(BeginChild("results",{331,202})) {
        int count=0;
        auto result=[&](int t,int s,const std::string& title,const std::string& path,const std::string& id) {
            if(!matches(title+" "+path,query))return;
            int n=count++;
            PushID(n);
            const auto pos=GetCursorScreenPos();
            if(Selectable("##result",false,ImGuiSelectableFlags_NoAutoClosePopups,{0,18}) ||
                (!n && IsKeyPressed(ImGuiKey_Enter))) {
                tab=t;sub[tab]=s;
                focus_key=id;focus_end=GetTime()+1.8;
                CloseCurrentPopup();
            }
            label(pos.x+6,pos.y+9,title.c_str(),IsItemHovered()?accent:fg);
            label(pos.x+318,pos.y+9,path.c_str(),dim,regular,1);
            PopID();
        };
        for(auto& p:pages) for(auto& g:p.groups) for(auto& i:g.items)
            result(p.tab,p.sub,i.name,std::string(tabs[p.tab])+" / "+(p.tab==3?"":p.name+" / ")+g.title,i.key);
        for(auto section:{"Weapons","Paint kit","Inventory","Agents","Options"}) result(5,0,section,"SKINS","");
        result(4,0,"Scripts","LUA","");
        if(!count) TextDisabled("No results");
    }
    EndChild(); PopStyleColor();EndPopup();
}
void footer() {
    auto* d=GetWindowDrawList();
    const ImU32 shadow=IM_COL32(0,0,12,175);
    d->AddRectFilledMultiColor({0,548},{Width,560},0,0,shadow,shadow);
    d->AddRectFilled({0,560},{Width,Height},panel);
    bool key=GetIO().KeyCtrl && !GetIO().WantTextInput;
    if(key && IsKeyPressed(ImGuiKey_F)) OpenPopup("search");
    if(key && IsKeyPressed(ImGuiKey_S)) save();
    if(key && IsKeyPressed(ImGuiKey_O)) {refresh();OpenPopup("profiles");}
    constexpr int centers[]={33,62,90,814};
    constexpr const char* names[]={"Search (Ctrl+F)","Save (Ctrl+S)","Configurations (Ctrl+O)","Information"};
    for(int k=0;k<4;++k) {
        int x=centers[k];
        bool pressed=hit(names[k],x-12,562,25,24);
        icon(6+k,float(x),574,mix(dim,fg,fade(names[k],IsItemHovered())));
        if(IsItemHovered(ImGuiHoveredFlags_DelayNormal))SetTooltip("%s",names[k]);
        if(pressed) {
            if(k==0) OpenPopup("search");
            else if(k==1) save();
            else if(k==2) {refresh();OpenPopup("profiles");}
            else OpenPopup("info");
        }
    }
    search_popup();profiles_popup();
    SetNextWindowPos({544,405});SetNextWindowSize({280,147});
    if(BeginPopup("info",ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollbar)) {
        label(559,423,"FATALITY",fg,heavy);label(808,423,"CS2",accent,bold,1);
        label(559,447,"Standalone menu preview",fg);
        label(559,467,"Right-click a setting to bind a key.",dim);
        label(559,485,"Drag empty space to move the menu.",dim);
        label(559,503,"Ctrl+F searches all tabs.",dim);
        if(button("exit",559,516,249,24,"Exit"))close_requested=true;
        EndPopup();
    }
}
void keybinds() {
    if(GetIO().WantTextInput || IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup))return;
    for(auto& p:pages) for(auto& g:p.groups) for(auto& i:g.items) {
        if(i.kind==Kind::Preview)continue;
        auto& v=state(p,i);
        if(!v.key)continue;
        const auto key=ImGuiKey(v.key);
        if(i.kind==Kind::Toggle) {
            if(v.mode==2)v.n=1;
            else if(v.mode==1)v.n=IsKeyDown(key);
            else if(IsKeyPressed(key,false))v.n=!v.n;
        } else if(IsKeyPressed(key,false)) {
            if(i.kind==Kind::Range) v.n=v.n==i.max?i.min:i.max;
            else if(i.kind==Kind::Select) v.n=(v.n+1)%int(i.options.size());
            else if(i.kind==Kind::Multi) v.n=v.n?0:(1<<int(i.options.size()))-1;
        }
    }
}
} // namespace
void init() {
    setup();pages=make_pages();reset();palette();
}
void select_page(int t,int s) {
    tab=std::clamp(t,0,5);
    sub[tab]=std::clamp(s,0,tab==0?1:tab==2?3:0);
    mark_x=-1;
}
int scale_index() {return std::clamp(settings.at(scale_key).n,0,5);}
bool wants_close(){return close_requested;}
void draw() {
    palette();
    SetNextWindowPos({0,0});SetNextWindowSize({Width,Height});
    PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
    PushStyleVar(ImGuiStyleVar_WindowRounding,0);
    Begin("##Fatality",nullptr,ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBringToFrontOnFocus);
    PopStyleVar(2);
    keybinds();header();page();footer();notifications();
    End();
}
} // namespace menu
