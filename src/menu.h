#pragma once

namespace menu {
inline constexpr int Width = 848, Height = 588;
void init();
void draw();
void select_page(int tab, int sub = 0);
bool wants_close();
int scale_index();
void skins();
}
