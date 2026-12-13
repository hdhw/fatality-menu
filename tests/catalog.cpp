#include "skins.cpp"
#include "lua.cpp"
#include <cstdio>
#include <cstdlib>
using namespace ImGui;
menu::SkinsState state;
menu::LuaState scripts;
bool use_scripts = false;
int count;
void verify(bool ok, const char* feature){
   if(!ok) {std::printf("FAIL %s\n",feature); std::exit(1);}
   std::printf("PASS %s\n",feature); ++count;
}
void frame(float x = -1, float y = -1,bool down = false, int wheel = 0) {
    ImGuiIO& io = GetIO();
    io.AddMousePosEvent(x,y);
    io.AddMouseButtonEvent(0,down);
    if(wheel) io.AddMouseWheelEvent(0,(float)wheel);
    NewFrame();
    SetNextWindowPos({0,0});SetNextWindowSize({848,588});
    Begin("test",nullptr, ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove);
    if (use_scripts) menu::scripts(scripts);
    else {menu::inventory(state); menu::catalog(state); menu::options(state);}
    End();Render();
}
void click(float x, float y) {frame(x,y);frame(x,y,true);frame(x,y);frame(x,y);}
int main(){
    CreateContext();auto& io=GetIO();io.DisplaySize={848,588}; io.IniFilename=nullptr;
    io.LogFilename=nullptr; ui::setup();io.Fonts->Build();
    frame();frame();
    verify(state.inventory.size()==2 && state.editor.paint==7 && state.editor.item==9, "initial state");
    click(88,127); verify(state.editor.item==7, "item selection");
    click(358,121); verify(state.editor.paint==0, "paint selection");
    click(211,406); verify(state.editor.wear>=48 && state.editor.wear<=52, "wear slider");
    click(257,484); verify(!state.editor.t,"equip T checkbox");
    click(209,512); verify(state.inventory.size()==3 && state.inventory[2].item==7 && !state.inventory[2].t,"add");
    click(627,109); verify(state.editor.item==4 && !state.editor.t,"load selection");
    click(257,484); click(88,512);verify(state.inventory.size()==3 && state.inventory[1].t,"save");
    click(637,369);verify(state.inventory.size()==2,"remove");
    click(759,369);verify(state.inventory.size()==2 && state.inventory[1].item==4,"reload samples");
    frame(83,137);frame(83,137,false,-1); frame(83,137);verify(state.itemFilter.scroll>120, "mouse wheel");
    frame(256,130);frame(256,130,true);frame(256,304,true);frame(256,304);verify(state.itemFilter.scroll>700,"drag scrollbar");
    click(252,96); click(245,146); verify(state.itemFilter.restricted, "gear filter");
    click(159,170);verify(!state.itemFilter.restricted,"gear reset");
    click(74,96); io.AddInputCharactersUTF8("Galil");frame(74,96);frame(74,96);
    verify(std::string(state.itemFilter.query)=="Galil", "search");
    click(86,121); verify(state.editor.item==9, "choose search result");
    click(524,96);click(518,146);verify(state.paintFilter.restricted,"paint filter");
    click(300,302);click(372,121);verify(state.editor.paint==4, "choose filtered paint");
    for(int i=0;i<24;i++)click(213,512);
    verify(state.inventory.size()==26 && state.inventoryScroll>0, "inventory auto-scroll");
    for(int i=0;i<27;i++)click(595,369);
    verify(state.inventory.empty(), "empty inventory");
    use_scripts=true;frame();frame();
    click(81,154);verify(scripts.selected==1,"choose second script");
    click(256,454);verify(scripts.entries[1].enabled,"enable second script");
    click(244,99);verify(!scripts.entries[1].enabled,"refresh startup set");
    click(256,480);verify(scripts.entries[1].startup,"toggle startup");
    click(244,99);verify(scripts.entries[1].enabled,"refresh switches");
    click(111,99);io.AddInputCharactersUTF8("hello");frame();frame();click(84,132);
    verify(scripts.selected==0 && std::string(scripts.filter)=="hello", "filter script names");
    click(256,454);click(127,513);verify(scripts.entries[0].enabled,"reload one script");
    DestroyContext();std::printf("%d passed\n",count);
}
