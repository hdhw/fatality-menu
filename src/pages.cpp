#include "pages.h"

namespace menu {
namespace {
constexpr auto white=IM_COL32(255,255,255,255), purple=IM_COL32(171,161,224,255),
    muted=IM_COL32(77,66,102,255), red=IM_COL32(255,30,56,255), green=IM_COL32(53,242,47,255),
    pink=IM_COL32(246,21,96,255), blue=IM_COL32(48,120,206,255), lilac=IM_COL32(200,138,205,255);
Item range(const char* name,int n,int lo=0,int hi=100,const char* unit="%") {
    Item item(name); item.kind=Kind::Range; item.initial.n=n; item.min=lo; item.max=hi;
    item.suffix=unit; return item;
}
Item choice(const char* name,Strings opts,int n=0) {
    Item item(name); item.kind=Kind::Select; item.initial.n=n; item.options=std::move(opts); return item;
}
Item multi(const char* name,Strings opts,int mask=0) {
    Item item=choice(name,std::move(opts),mask); item.kind=Kind::Multi; return item;
}
Item colors(const char* name,ImU32 a,ImU32 b=0,ImU32 c=0) {
    Item item(name); item.kind=Kind::Colors; return item.colors(a,b,c);
}
Item model(const char* name) { return choice(name,{"Disabled","Flat","Shaded","Metallic","Glow","Glass"}); }
Item preview() { Item item("Preview"); item.kind=Kind::Preview; return item; }
std::vector<Item> esp(bool enemy) {
    std::vector<Item> items={Item("Name").colors(white,muted),Item("Box").gear().colors(purple,muted),
        Item("Health").gear().colors(purple,muted),Item("Item name").colors(white),Item("Item icon").colors(white),
        Item("Ammo").gear().colors(purple,muted),Item("Armor").gear().colors(purple,muted),
        multi("Info",{"Money","Armor","Distance","Scoped","Flashed","Ping"}),Item("Skeleton").colors(white)};
    if(enemy) { items.push_back(Item("Offscreen arrow").gear()); items.push_back(Item("Visualize aimbot").colors(purple)); }
    items.push_back(Item("Bullet tracer").colors(lilac));
    return items;
}
} // namespace
std::vector<Page> make_pages() {
    const Strings areas={"Head","Chest","Stomach","Arms","Legs","Feet"};
    const Strings behavior={"None","Static","Random","Offset","Center"};
    const Strings indicators={"None","Default","Minimal","Text"};
    std::vector<Page> pages{
        {0,0,"Aimbot",{
            {126,102,226,442,"WEAPON",{range("Hit-chance",0),range("Pointscale",0),range("Min-damage",0,0,130,""),
                multi("Hitboxes",areas),multi("Multipoint",areas),choice("Target selection",{"Damage","Distance","FOV","Health"})}},
            {364,102,226,442,"EXTRA",{Item("Autostop").gear(),Item("Autoscope"),"Ignore limbs on moving","Autorevolver"}},
            {602,102,222,442,"GENERAL",{"Aimbot","Silent aim",range("Maximum FOV",0,0,180,"°"),"Autofire","Delay shot",
                "Duck peek assist","Force bodyaim","Force shoot","Headshot only","Knife bot","Zeus bot",Item("Nospread").gear(),
                Item("Doubletap").gear(),"Automatic stop"},28}
        }},
        {0,1,"Anti-aim",{
            {24,102,252,442,"ANGLES",{"Anti-aim",choice("Pitch",{"None","Down","Up","Zero","Random"}),choice("Pitch jitter",behavior),
                choice("Yaw base",{"Viewangles","At targets","Freestanding"}), choice("Yaw",{"None","Backward","Static","Spin"}),
                choice("Yaw jitter",behavior),choice("Jitter disabler",{"On change","On update","Disabled"}),Item("Hide shot",true),"Spin",
                Item("Mouse override").colors(red,green),"Override left","Override right","Override back","Override forward"}}
        }},
        {1,0,"Aimbot",{
            {126,102,226,442,"AIMBOT",{"Enabled","Silent aim",choice("Target selection",{"FOV","Distance","Health"}),multi("Hitboxes",areas,1),
                range("FOV",2,0,30,"°"),range("Smooth",30),range("Reaction time",0,0,500," ms"),range("Switch delay",0,0,500," ms"),
                "Visible only","Ignore smoke","Ignore flash",Item("Draw FOV").colors(white)}},
            {364,102,226,205,"RECOIL",{"Enabled",choice("Mode",{"Standalone","Aimbot"}),range("Horizontal",0),range("Vertical",0),range("Start bullet",1,1,10,"")}},
            {364,320,226,224,"EXTRA",{"Autopistol","Autofire","Autowall","Jump check","Team check"}},
            {602,102,222,442,"TRIGGERBOT",{"Enabled",multi("Hitboxes",areas),range("Hit-chance",0),range("Delay",0,0,500," ms"),
                range("Burst time",0,0,500," ms"),"Scoped only","Ignore smoke","Ignore flash"}}
        }},
        {2,0,"Local",{
            {126,66,272,478,"MISC",{Item("Thirdperson").gear(), choice("Overhead override",{"None","Name","Icon","Both"}),
                Item("Fov override").gear(),Item("Viewmodel override").gear(),multi("Remove scope",{"Lines","Overlay","Blur"}),
                Item("Penetration crosshair").gear().colors(red,green),"Force crosshair",choice("Spread",indicators),Item("Bullet tracer").colors(white)}},
            {412,66,272,478,"MODEL",{model("Visible"),model("Invisible"),model("Arms"),model("Viewmodel"),model("Attachments"),Item("Glow").colors(muted)}}
        }},
        {2,3,"World",{
            {126,66,256,202,"ESP",{multi("ESP",{"Items","Projectiles","Bomb","Grenades"}).colors(white),"Weapon icons",model("Weapon visible"),model("Weapon invisible"),
                multi("Glow",{"Items","Projectiles","Bomb"}).colors(white)}},
            {126,282,256,262,"ENVIRONMENT",{"Enabled",range("Exposure",0),Item("World").colors(white,muted),Item("Fog").gear(),
                choice("World effects",{"Disabled","Rain","Snow","Embers"}),Item("Sky").colors(muted,white,white),choice("Skybox",{"Default","Day","Night","Cloudy","Clear"}),
                multi("Disablers",{"Shadows","Fog","Bloom","Post processing","Particles"})}}
        }},
        {3,0,"Misc",{
            {24,66,256,211,"AUTOBUY",{"Enable",choice("Primary",{"None","Rifle","Scout","AWP","SMG"}),choice("Secondary",{"None","Pistol","Duals","Deagle"}),
                choice("Armor",{"None","Vest","Helmet"}),multi("Utility",{"Smoke","Flash","Grenade","Fire"}),multi("Equipment",{"Defuse kit","Taser"})}},
            {24,291,256,156,"GRENADES",{Item("Prediction").colors(red,green),Item("Proximity warning").colors(white),"Automatic release","Straight throw"}},
            {24,461,256,83,"HIT EFFECTS",{choice("Hitsound",{"None","Bell","Metal","Pop","Custom"}).gear(),choice("Hitmarker",{"None","Crosshair","World","Both"})}},
            {296,66,256,240,"MOVEMENT",{"Bunny hop","Multijump","Edge jump",choice("Autostrafer",{"Disabled","Smooth","Directional","Automatic"}),range("Slowwalk",100),
                Item("Peek assist").gear().colors(IM_COL32(195,42,79,255),blue),"Standalone quick stop"}},
            {296,320,256,224,"EXTRA",{choice("Autoaccept",{"Disabled","Enabled","Prompt"}),"Freecam","Untrusted features",choice("Aspect ratio",{"Default","4:3","5:4","16:9","16:10","21:9"}),
                Item("Show impacts").colors(0xffff0000,0xff0000ff),multi("Removals",{"Viewmodel","Flash","Smoke","Shadows","Blur"},1),multi("Performance options",{"Particles","Ragdolls","Ambient effects"})}},
            {568,66,256,83,"MENU",{choice("Theme",{"Fatality","Dark"}),choice("DPI scale",{"Automatic","100%","125%","150%","175%","200%"})}},
            {568,163,256,155,"HUD",{"Radar","Preserve killfeed",choice("Logs",{"None","Console","Screen","Both"}),multi("Scoreboard items",{"Ranks","Wins","Ping","Money"})}},
            {568,332,256,86,"INDICATORS",{choice("Screen",indicators).colors(pink),choice("Crosshair",indicators).colors(pink)}},
            {568,432,256,112,"WINDOWS",{Item("Bomb timer").colors(pink),"Spectator list","Keybinds"}}
        }}
    };
    for(int sub : {1,2}) {
        const bool enemy=sub==1;
        Page p{2,sub,enemy?"Enemy":"Team",{
            {126,66,224,82,"GENERAL",{"Enabled"}},
            {126,162,224,382,"ESP",esp(enemy)},
            {364,66,224,406,"PREVIEW",{preview()}},
            {364,486,224,58,"DISABLERS",{multi("Animations",{"Movement","Landing","Crouch","Lean"})}},
            {602,66,222,82,"MODEL",{model("Visible"),model("Hidden")}},
            {602,162,222,82,"ATTACHMENTS",{model("Visible"),model("Hidden")}}
        }};
        if(enemy) {
            p.groups.push_back({602,258,222,82,"BACKTRACK",{model("Visible"),model("Hidden")}});
            p.groups.push_back({602,354,222,82,"SHOT",{model("Visible"),model("Hidden")}});
        }
        p.groups.push_back({602,enemy?450:258,222,94,"EXTRA",{Item("Ragdolls").gear(),Item("Glow").colors(muted)}});
        pages.push_back(std::move(p));
    }
    for(auto& p:pages) for(auto& g:p.groups) for(auto& i:g.items)
        i.key=std::to_string(p.tab)+"."+std::to_string(p.sub)+"/"+g.title+"/"+i.name;
    return pages;
}
} // namespace menu
