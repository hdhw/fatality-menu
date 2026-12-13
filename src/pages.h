#pragma once
#include "ui.h"
#include <map>

namespace menu {
using Strings = std::vector<std::string>;
enum class Kind { Toggle, Range, Select, Multi, Colors, Preview };
struct Value {
    int n = 0;
    ImU32 color[3] = {0xfff6f4ff,0xff655581,0xfff6f4ff};
    int key = 0, mode = 0, extra = 0, level = 50;
};
struct Item {
    std::string name;
    Kind kind = Kind::Toggle;
    Value initial;
    int min = 0, max = 100;
    std::string suffix;
    Strings options;
    bool hasGear = false;
    int swatches = 0;
    std::string key;
    Item(const char* text, bool on = false) : name(text) { initial.n = on; }
    Item gear() const { Item v=*this; v.hasGear=true; return v; }
    Item colors(ImU32 a, ImU32 b=0, ImU32 c=0) const {
        Item v=*this; v.swatches=c?3:b?2:1;
        v.initial.color[0]=a; v.initial.color[1]=b; v.initial.color[2]=c;
        return v;
    }
};
struct Group {
    int x,y,w,h;
    std::string title;
    std::vector<Item> items;
    int step=28;
};
struct Page {
    int tab, sub;
    std::string name;
    std::vector<Group> groups;
};
std::vector<Page> make_pages();
void lua();
void mascot(float cx,float cy);
}
