// Headless UI test. Compile this translation unit in place of menu.cpp and main.cpp.
#include "menu.cpp"
#include <cstdio>
using namespace ImGui;
namespace {
int checks = 0, errors = 0;
void check(bool condition, const char* name) {
    ++checks;
    if(!condition) ++errors;
    std::printf("%s %s\n",condition ? "PASS" : "FAIL",name);
}
void frame(float x = -2, float y = -2, int down = -1) {
    auto& io = GetIO();
    io.AddMousePosEvent(x,y);
    io.AddMouseButtonEvent(0,down==0);
    io.AddMouseButtonEvent(1,down==1);
    NewFrame(); menu::draw(); Render();
}
void click(float x,float y,int key=0) {frame(x,y);frame(x,y,key);frame(x,y);frame(x,y);}
void press(ImGuiKey key) { GetIO().AddKeyEvent(key,true);frame();GetIO().AddKeyEvent(key,false);frame(); }
bool popup() { return IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup); }
}
int main() {
    using namespace menu;
    CreateContext(); auto& io=GetIO();
    io.IniFilename=nullptr;io.LogFilename=nullptr;io.DisplaySize={Width,Height};
    init();io.Fonts->Build();frame();frame();
    auto& setting=settings.at("0.0/GENERAL/Aimbot");
    check(tab==0 && !setting.n,"initial page");
    click(800,130);check(setting.n,"checkbox");
    click(644,130);check(!setting.n,"label toggles checkbox");
    click(285,130);check(settings.at("0.0/WEAPON/Hit-chance").n==51,"slider");
    click(295,214); check(popup(),"multi-select opens");
    click(268,237);check(settings.at("0.0/WEAPON/Hitboxes").n==1 && popup(),"multi-select stays open");
    click(268,258);check(settings.at("0.0/WEAPON/Hitboxes").n==3,"second option");
    click(450,470);check(!popup(),"click away");
    click(543,130); check(popup(),"gear menu");
    click(510,211);check(settings.at("0.0/EXTRA/Autostop").level!=50,"gear slider");
    click(520,360);
    click(644,130,1);check(popup(),"bind menu");
    click(754,181);press(ImGuiKey_K);check(setting.key==ImGuiKey_K,"key capture");
    press(ImGuiKey_K);check(setting.n==1,"key toggles local setting");
    click(87,76);check(sub[0]==1,"second page");
    click(215,27);check(tab==1,"legit tab");
    click(280,27);click(45,100);check(tab==2 && sub[2]==1,"enemy page");
    click(328,218);check(settings.at("2.1/ESP/Box").n==1,"preview toggle");
    click(282,218); check(popup(),"color picker");
    click(155,305);click(571,510);check(settings.at("2.1/ESP/Box").color[0]!=IM_COL32(171,161,224,255),"pick color");
    click(365,27);click(738,94);click(735,136);check(tab==3&&dark,"dark theme");
    click(733,122);click(734,183);check(scale_index()==2,"DPI selector");
    click(422,27);check(tab==5,"dark skins tab");
    click(495,27);check(tab==4,"dark Lua tab");
    click(810,25);click(740,84);check(!dark,"return to purple");
    click(497,27); check(tab==5,"purple skins tab");
    click(434,27); check(tab==4,"purple Lua tab");
    click(33,574);check(popup(),"search popup");
    io.AddInputCharactersUTF8("exposure");frame();frame();
    check(std::string(query)=="exposure","search input");
    click(70,344);check(tab==2 && sub[2]==3 && !popup(),"search result navigation");
    std::snprintf(config_name,sizeof config_name,"test-%lu",GetCurrentProcessId());
    click(62,574);check(!files.empty(),"save profile");
    settings.at(scale_key).n=5;
    click(90,574);check(popup(),"profiles popup");
    click(240,492);check(scale_index()==2 && settings.at("0.0/GENERAL/Aimbot").key==ImGuiKey_K,"profile round trip");
    click(500,230);click(814,574);check(popup(),"information popup");
    click(668,527);check(wants_close(),"exit control");
    DestroyContext();
    std::printf("%d checks, %d failures\n",checks,errors);
    return errors?1:0;
}
