#include "ui.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iterator>
#include <string>
#include <vector>

namespace menu {
namespace {

// Sample catalog and inventory for the standalone preview.
constexpr const char* items[] = {
    "Desert Eagle", "Dual Berettas", "Five-SeveN", "Glock-18", "AK-47", "AUG", "AWP",
    "FAMAS", "G3SG1", "Galil AR", "M249", "M4A4", "MAC-10", "P90", "MP5-SD", "UMP-45",
    "XM1014", "PP-Bizon", "MAG-7", "Negev", "Sawed-Off", "Tec-9", "Zeus x27", "P2000",
    "MP7", "MP9", "Nova", "P250", "SCAR-20", "SG 553", "SSG 08", "M4A1-S", "USP-S",
    "CZ75-Auto", "R8 Revolver", "Bayonet", "Classic Knife", "Flip Knife", "Gut Knife",
    "Karambit", "M9 Bayonet", "Huntsman Knife", "Falchion Knife", "Bowie Knife",
    "Butterfly Knife", "Shadow Daggers", "Paracord Knife", "Survival Knife", "Ursus Knife",
    "Navaja Knife", "Nomad Knife", "Stiletto Knife", "Talon Knife", "Skeleton Knife",
    "Kukri Knife", "Sport Gloves", "Driver Gloves", "Hand Wraps", "Moto Gloves",
    "Specialist Gloves", "Hydra Gloves", "Broken Fang Gloves"
};

constexpr ImU32 red    = IM_COL32(249, 93, 87, 255);
constexpr ImU32 pink   = IM_COL32(226, 76, 230, 255);
constexpr ImU32 violet = IM_COL32(169, 96, 248, 255);
constexpr ImU32 blue   = IM_COL32(89, 119, 209, 255);
constexpr ImU32 light  = IM_COL32(115, 161, 208, 255);

struct Paint { const char* name; ImU32 color; bool recent = false; };
constexpr Paint paints[] = {
    {"Chatterbox", red}, {"Chromatic Aberration", pink}, {"Eco", pink}, {"Sugar Rush", pink},
    {"CAUTION!", violet, true}, {"Cerberus", violet}, {"Connexion", violet},
    {"Crimson Tsunami", violet, true}, {"Firefight", violet}, {"Orange DDPAT", violet},
    {"Phoenix Blacklight", violet}, {"Signal", violet}, {"Stone Cold", violet},
    {"Akoben", blue, true}, {"Amber Fade", blue, true}, {"Aqua Terrace", blue},
    {"Black Sand", blue}, {"Blue Titanium", blue, true}, {"Destroyer", blue},
    {"Dusk Ruins", blue}, {"Kami", blue}, {"Rocket Pop", blue}, {"Sandstorm", blue},
    {"Shattered", blue}, {"Tuxedo", blue}, {"Urban Rubble", blue}, {"Vandal", blue},
    {"Winter Forest", blue}, {"Hunting Blind", light}, {"Sage Spray", light},
    {"VariCamo", light}, {"Flora Carnivora", violet}, {"Asiimov", red}
};

struct Entry {
    int item, paint;
    int seed = 0, wear = 0, stat = -1;
    bool ct = true, t = true;
};

struct Filter {
    char query[64]{};
    bool alphabetical = false;
    bool restricted = false;
    float scroll = 0;
};

struct SkinsState {
    std::vector<Entry> inventory = {{1, 31}, {4, 32, 0, 0, -1, true, false}};
    Entry editor{9, 7};
    int editing = -1;
    Filter itemFilter{{}, false, false, 120};
    Filter paintFilter;
    float inventoryScroll = 0;
};

bool matches(const char* name, const std::string& query) {
    const std::string value(name);
    return std::search(value.begin(), value.end(), query.begin(), query.end(),
        [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); }) != value.end();
}

// The original lists have 18 px rows, fractional end rows and a narrow inset scroll thumb.
template <class DrawRow>
int list(const char* id, float x, float y, float height, int count, float& scroll, DrawRow drawRow) {
    constexpr float width = 218, row = 18;
    ImGui::PushID(id);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 top(x, y), bottom(x + width, y + height);
    dl->AddRectFilled(top, bottom, ui::bg, 2);
    const float content = count * row;
    const float overflow = std::max(0.f, content - height);
    const ImGuiIO& io = ImGui::GetIO();
    if (ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(top, bottom))
        scroll -= io.MouseWheel * row * 3;
    scroll = std::clamp(scroll, 0.f, overflow);
    if (overflow > 0) {
        const float thumb = std::max(12.f, height * height / content);
        const float track = height - thumb;
        const float left = bottom.x - 7;
        ImGui::SetCursorScreenPos({left, y});
        ImGui::InvisibleButton("track", {7, height});
        const bool active = ImGui::IsItemActive();
        const bool hot = ImGui::IsItemHovered() || active;
        if (active) {
            float& offset = *ImGui::GetStateStorage()->GetFloatRef(ImGui::GetID("grab"));
            if (ImGui::IsItemActivated()) {
                offset = io.MousePos.y - y - track * scroll / overflow;
                if (offset < 0 || offset > thumb) offset = thumb / 2;
            }
            scroll = overflow * std::clamp((io.MousePos.y - y - offset) / track, 0.f, 1.f);
        }
        const float pos = y + std::round(track * scroll / overflow);
        dl->AddRectFilled({left + 2, pos}, {left + 5, pos + thumb},
                          hot ? ui::dim : ui::mix(ui::bg, ui::edge, .55f));
    }

    int clicked = -1;
    const float usable = width - (overflow > 0 ? 7 : 0);
    ImGui::PushClipRect(top, {x + usable, bottom.y}, true);
    if (!count) ui::label(x + 5, y + 10, "No results", ui::dim);
    for (int i = int(scroll / row); i < count; ++i) {
        const float line = y + row * i - std::round(scroll);
        if (line >= bottom.y) break;
        ImGui::PushID(i);
        ImGui::SetCursorScreenPos({x, line});
        if (ImGui::InvisibleButton("row", {usable, row}, ImGuiButtonFlags_EnableNav)) clicked = i;
        const bool hot = ImGui::IsItemHovered() || ImGui::IsItemFocused();
        if (hot) {
            dl->AddRectFilled({x, line}, {x + usable, line + row}, ui::mix(ui::bg, ui::edge, .36f), 2);
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        }
        drawRow(i, line + row / 2, hot);
        ImGui::PopID();
    }
    ImGui::PopClipRect();
    ImGui::PopID();
    return clicked;
}

void searchBox(int x, Filter& filter, const char* option) {
    ImGui::PushID(x);
    const std::string oldQuery = filter.query;
    ui::input("##query", x, 84, 190, 24, filter.query, sizeof(filter.query), "Start typing...");
    if (oldQuery != filter.query) filter.scroll = 0;
    if (ui::gear("gear", x + 210, 96)) ImGui::OpenPopup("options");
    ImGui::SetNextWindowPos({float(x + 65), 108});
    ImGui::SetNextWindowSize({154, 86});
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ui::panel);
    ImGui::PushStyleColor(ImGuiCol_Border, ui::edge);
    if (ImGui::BeginPopup("options", ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar)) {
        ui::label(float(x + 74), 125, "Alphabetical", ui::fg);
        ui::label(float(x + 74), 146, option, ui::fg);
        if (ui::tick("abc", x + 209, 125, filter.alphabetical)) filter.scroll = 0;
        if (ui::tick("filter", x + 209, 146, filter.restricted)) filter.scroll = 0;
        if (ui::button("reset", x + 74, 161, 136, 23, "Reset filters")) {
            filter = {};
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor(2);
    ImGui::PopID();
}

void catalog(SkinsState& s) {
    for (bool paint : {false, true}) {
        const int x = paint ? 314 : 42;
        Filter& filter = paint ? s.paintFilter : s.itemFilter;
        searchBox(x, filter, paint ? "New only" : "In inventory");
        auto name = [paint](int i) { return paint ? paints[i].name : items[i]; };
        std::vector<int> rows;
        const int count = paint ? int(std::size(paints)) : int(std::size(items));
        for (int i = 0; i < count; ++i) {
            if (filter.restricted) {
                if (paint && !paints[i].recent) continue;
                if (!paint && std::none_of(s.inventory.begin(), s.inventory.end(),
                    [i](const Entry& e) { return e.item == i; })) continue;
            }
            if (matches(name(i), filter.query)) rows.push_back(i);
        }
        if (filter.alphabetical) std::sort(rows.begin(), rows.end(),
            [&](int a, int b) { return std::string(name(a)) < name(b); });
        int& selected = paint ? s.editor.paint : s.editor.item;
        const int hit = list(paint ? "paint" : "items", float(x), 112, paint ? 414.f : 210.f,
            int(rows.size()), filter.scroll, [&](int row, float cy, bool hot) {
                const int id = rows[row];
                const bool current = selected == id;
                const ImU32 color = paint ? paints[id].color : current ? ui::accent : ui::dim;
                const std::string title = std::string(name(id)) + (paint && paints[id].recent ? " (new)" : "");
                ui::label(float(x + (paint && current ? 9 : 4)), cy, title.c_str(),
                          hot ? ui::fg : color, paint && current ? ui::bold : ui::regular);
            });
        if (hit >= 0) selected = rows[hit];
    }
}

void inventory(SkinsState& s) {
    const int hit = list("inventory", 586, 82, 270, int(s.inventory.size()), s.inventoryScroll,
        [&](int i, float cy, bool hot) {
            const auto& e = s.inventory[i];
            const Paint& p = paints[e.paint];
            auto* dl = ImGui::GetWindowDrawList();
            dl->AddCircleFilled({593, cy - 1}, 2, e.ct ? IM_COL32(83, 172, 253, 255) : ui::edge);
            dl->AddCircleFilled({603, cy - 1}, 2, e.t ? IM_COL32(255, 218, 96, 255) : ui::edge);
            const std::string title = std::string(items[e.item]) + " (" + p.name + ")";
            const bool selected = (s.editing < 0 ? 0 : s.editing) == i;
            ui::label(selected ? 618.f : 613.f, cy, title.c_str(), hot ? ui::fg : p.color,
                      selected ? ui::bold : ui::regular);
            if (hot && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
                ImGui::SetTooltip("%s", title.c_str());
        });
    if (hit >= 0) {
        s.editing = hit;
        s.editor = s.inventory[hit];
        s.itemFilter = {};
        s.paintFilter = {};
        s.itemFilter.scroll = std::max(0.f, s.editor.item * 18.f - 90);
        s.paintFilter.scroll = std::max(0.f, s.editor.paint * 18.f - 198);
    }
    if (ui::button("remove", 586, 356, 100, 24, "Remove")) {
        if (!s.inventory.empty()) {
            s.inventory.erase(s.inventory.begin() + std::max(0, s.editing));
            s.editing = -1;
            ui::notify("Removed from inventory");
        } else ui::notify("Inventory is empty");
    }
    if (ui::button("reload", 706, 356, 100, 24, "Reload")) {
        s = SkinsState{};
        ui::notify("Sample inventory reloaded");
    }
}

void options(SkinsState& s) {
    auto& e = s.editor;
    ui::label(40, 380, "Seed", ui::fg);
    ui::slider("seed", 262, 380, e.seed, 0, 1000, "");
    ui::label(40, 406, "Wear", ui::fg);
    ui::slider("wear", 262, 406, e.wear, 0, 100, "%");
    ui::label(40, 432, "StatTrak", ui::fg);
    ui::slider("stat", 262, 432, e.stat, -1, 9999, " kills");
    ui::label(40, 458, "Equip CT", ui::fg);
    ui::tick("ct", 262, 458, e.ct);
    ui::label(40, 484, "Equip T", ui::fg);
    ui::tick("t", 262, 484, e.t);
    const bool save = ui::button("save", 42, 500, 100, 24, "Save");
    const bool add = ui::button("add", 162, 500, 100, 24, "Add");
    if (save && s.editing >= 0) {
        s.inventory[s.editing] = e;
        ui::notify("Changes saved");
    } else if (add || save) {
        s.editing = int(s.inventory.size());
        s.inventory.push_back(e);
        s.inventoryScroll = std::max(0.f, (s.editing + 1) * 18.f - 270);
        ui::notify("Added to inventory");
    }
}

} // namespace

void models() {
    static const char* models[]={"None","10e | Voltaic","2018","2018 New","Arctic","Avery","Blackbird","Classic","Onyx","Violet"};
    static char search[64]={};
    static float scroll=0;
    static int selected=0;
    ui::input("##models",586,422,218,22,search,sizeof search,"Search...");
    std::vector<int> rows;
    for(int i=0;i<int(std::size(models));++i) if(matches(models[i],search)) rows.push_back(i);
    int row=list("models",586,448,78,int(rows.size()),scroll,[&](int i,float cy,bool hot) {
        int index=rows[i];
        ui::label(590,cy,models[index],index==selected?ui::accent:hot?ui::fg:ui::dim);
    });
    if(row>=0) selected=rows[row];
}

void skins() {
    static SkinsState state;
    ImGui::PushID("skins");
    const bool dark = ui::panel == IM_COL32(29,29,29,255);
    ui::group(24, 66, 256, 274, dark ? "ITEMS" : "WEAPONS");
    ui::group(24, 352, 256, 192, "OPTIONS");
    ui::group(296, 66, 256, 478, "PAINT KIT");
    ui::group(568, 66, 256, 331, "INVENTORY");
    ui::group(568, 409, 256, 135, dark ? "CUSTOM MODEL" : "AGENTS");
    if (dark) models();
    inventory(state);
    catalog(state);
    options(state);
    ImGui::PopID();
}

} // namespace menu
