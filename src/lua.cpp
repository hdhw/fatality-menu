#include "ui.h"
#include <algorithm>
#include <cctype>
#include <string>

namespace menu {
namespace {

// These are local UI examples. No script files are opened or evaluated.
struct ScriptExample {
    const char* name;
    bool enabled, startup;
};

struct LuaState {
    ScriptExample entries[2] = {{"hello_world.lua", true, true}, {"watermark.lua", false, false}};
    char filter[64]{};
    int selected = 0;
    bool checkbox = true, showTime = true;
    int corner = 1, opacity = 100;
    ImU32 color = IM_COL32(255, 31, 100, 255);
};

void scripts(LuaState& s) {
    ui::input("##filter", 42, 84, 182, 30, s.filter, sizeof(s.filter), "Start typing...");
    if (ui::hit("refresh", 230, 84, 30, 30)) {
        for (auto& entry : s.entries) entry.enabled = entry.startup;
        s.filter[0] = 0;
        ui::notify("Scripts reloaded");
    }
    auto* dl = ImGui::GetWindowDrawList();
    const bool hot = ImGui::IsItemHovered();
    dl->AddRectFilled({230,84}, {260,114}, ui::mix(ui::bg, ui::edge, .45f * ui::fade("reload", hot)), 3);
    ui::icon(11, 245, 99, hot ? ui::fg : ui::dim);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) ImGui::SetTooltip("Reload startup scripts");

    dl->AddRectFilled({42,120}, {260,434}, ui::bg, 2);
    int y = 132;
    const std::string query(s.filter);
    for (int i = 0; i < 2; ++i) {
        auto& entry = s.entries[i];
        const std::string text(entry.name);
        if (std::search(text.begin(), text.end(), query.begin(), query.end(),
                [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); }) == text.end())
            continue;
        ImGui::PushID(i);
        if (ui::hit("script", 42, y - 11, 218, 22)) s.selected = i;
        const bool hover = ImGui::IsItemHovered();
        if (hover && ImGui::IsMouseDoubleClicked(0)) {
            s.selected = i;
            entry.enabled = !entry.enabled;
        }
        if (hover) dl->AddRectFilled({42, float(y-11)}, {260, float(y+11)}, ui::panel, 2);
        const bool selected = s.selected == i;
        dl->AddCircleFilled({50, float(y)}, 2, entry.enabled ? ui::accent : ui::edge);
        ui::label(selected ? 62.f : 58.f, float(y), entry.name, selected ? ui::accent : hover ? ui::fg : ui::dim,
                  selected ? ui::bold : ui::regular);
        ImGui::PopID();
        y += 22;
    }
    if (y == 132) ui::label(47, 132, "No results", ui::dim);

    auto& entry = s.entries[s.selected];
    ui::label(40, 454, "Enabled", ui::fg);
    ui::tick("enabled", 262, 454, entry.enabled);
    ui::label(40, 480, "Load on startup", ui::fg);
    ui::tick("startup", 262, 480, entry.startup);
    if (ui::button("reload selected", 42, 502, 218, 24, "Reload")) {
        entry.enabled = true;
        const LuaState defaults;
        if (s.selected == 0) s.checkbox = defaults.checkbox;
        else {
            s.showTime = defaults.showTime;
            s.corner = defaults.corner;
            s.opacity = defaults.opacity;
            s.color = defaults.color;
        }
        ui::notify(std::string(entry.name) + " reloaded");
    }
}

} // namespace

void lua() {
    static LuaState s;
    ImGui::PushID("lua");
    ui::group(24, 66, 256, 478, "SCRIPTS");
    ui::group(296, 66, 256, 478, "ELEMENTS A");
    ui::group(568, 66, 256, 478, "ELEMENTS B");
    scripts(s);
    if (s.entries[0].enabled) {
        ui::label(314, 94, "My checkbox", ui::fg);
        if (ui::tick("example", 534, 94, s.checkbox) && s.checkbox)
            ui::notify("Hello drawing! My first script speaking.");
    }
    if (s.entries[1].enabled) {
        ui::label(586, 94, "Show time", ui::fg);
        ui::tick("time", 806, 94, s.showTime);
        ui::label(586, 120, "Position", ui::fg);
        ui::combo("corner", 806, 120, s.corner, {"Top left", "Top right", "Bottom left", "Bottom right"});
        ui::label(586, 146, "Opacity", ui::fg);
        ui::slider("alpha", 806, 146, s.opacity, 0, 100, "%");
        ui::label(586, 172, "Color", ui::fg);
        ui::swatch("color", 806, 172, s.color);
    }
    ImGui::PopID();
}

} // namespace menu
