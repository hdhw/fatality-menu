#pragma once
#include "imgui.h"
#include <string>
#include <vector>

namespace ui {
extern ImFont *regular, *bold, *heavy, *logo;
extern ImU32 bg, panel, edge, fg, dim, accent;
void setup();
void group(int x, int y, int w, int h, const char* title);
float length(const char* text, ImFont* font = nullptr);
void label(float x, float cy, const char* text, ImU32 color, ImFont* font = nullptr, float align = 0.f);
bool hit(const char* id, int x, int y, int w, int h);
bool button(const char* id, int x, int y, int w, int h, const char* text);
bool gear(const char* id, int cx, int cy);
bool tick(const char* id, int right, int cy, bool& value);
bool slider(const char* id, int right, int cy, int& value, int lo, int hi, const char* suffix);
bool combo(const char* id, int right, int cy, int& value, const std::vector<std::string>& options, bool multi = false, int width = 100);
void input(const char* id, int x, int y, int w, int h, char* buf, int size, const char* hint);
void swatch(const char* id, int right, int cy, ImU32& value);
void notify(const std::string& message);
void notifications();
ImU32 mix(ImU32 a, ImU32 b, float t);
float fade(const char* id, bool on);
void icon(int type, float cx, float cy, ImU32 color);
}
