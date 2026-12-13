#include "ui.h"
#include <cmath>

namespace ui {

// All paths are in native menu pixels relative to the glyph's center.
void icon(int type, float cx, float cy, ImU32 color) {
    ImDrawList* d = ImGui::GetWindowDrawList();
    auto p = [=](float x, float y) { return ImVec2(cx + x, cy + y); };
    auto line = [&](float x1, float y1, float x2, float y2, float width) {
        const ImVec2 points[] = {p(x1, y1), p(x2, y2)};
        d->AddPolyline(points, 2, color, ImDrawFlags_None, width);
    };
    auto disk = [&](float x, float y, float r, ImU32 c) {
        d->AddCircleFilled(p(x, y), r, c, 24);
    };
    auto ring = [&](float x, float y, float r, float width) {
        d->AddCircle(p(x, y), r + .5f, color, 24, width);
    };
    auto box = [&](float x, float y, float w, float h, ImU32 c, float radius = 0.f) {
        d->AddRectFilled(p(x, y), p(x + w, y + h), c, radius);
    };

    switch (type) {
    case 0: // Framed portrait
    case 1: { // Reticle
        ring(0, 0, 5.25f, 1.35f);
        const float inner = type == 0 ? 4.75f : 3.25f;
        for (int sign : {-1, 1}) {
            line(0, sign * inner, 0, sign * 6.85f, 1.45f);
            line(sign * inner, 0, sign * 6.85f, 0, 1.45f);
        }
        if (type == 0) {
            disk(0, -1.45f, 1.35f, color);
            d->PathLineTo(p(-2.9f, 2.65f));
            d->PathBezierCubicCurveTo(p(-3, -.35f), p(3, -.35f), p(2.9f, 2.65f), 10);
            d->PathFillConvex(color);
        } else {
            disk(0, 0, 1.25f, color);
        }
        break;
    }
    case 2: // Eye
        d->PathLineTo(p(-7.4f, 0));
        d->PathBezierCubicCurveTo(p(-4.8f, -6.7f), p(4.8f, -6.7f), p(7.4f, 0), 14);
        d->PathBezierCubicCurveTo(p(4.8f, 6.7f), p(-4.8f, 6.7f), p(-7.4f, 0), 14);
        d->PathFillConvex(color);
        disk(0, 0, 3.35f, panel);
        disk(0, 0, 2.05f, color);
        break;
    case 3: // Sliders
        for (int sign : {-1, 1}) {
            const float y = sign * 3.5f;
            const float x = sign * -2.7f;
            line(-6.8f, y, x - 2, y, 1.3f);
            line(x + 2, y, 6.8f, y, 1.3f);
            ring(x, y, 2, 1.25f);
        }
        break;
    case 4: // Code brackets
        for (int sign : {-1, 1}) {
            const ImVec2 bracket[] = {p(sign * 3.6f, -3.3f), p(sign * 6.45f, 0), p(sign * 3.6f, 3.3f)};
            d->AddPolyline(bracket, 3, color, ImDrawFlags_None, 1.6f);
        }
        line(-1.3f, 5.85f, 1.35f, -5.9f, 1.5f);
        break;
    case 5: // Palette
        d->PathLineTo(p(-6.25f, 0));
        d->PathBezierCubicCurveTo(p(-6.25f, -3.65f), p(-3.65f, -6.25f), p(0, -6.25f), 7);
        d->PathBezierCubicCurveTo(p(3.25f, -6.25f), p(6.3f, -3.8f), p(6.3f, -.9f), 7);
        d->PathBezierCubicCurveTo(p(6.3f, 1.85f), p(4.75f, 2.2f), p(2.55f, 2.2f), 6);
        d->PathBezierCubicCurveTo(p(-.8f, 2.2f), p(3.85f, 6.2f), p(.15f, 6.2f), 10);
        d->PathBezierCubicCurveTo(p(-3.4f, 6.2f), p(-6.15f, 3.65f), p(-6.25f, .5f), 7);
        d->PathFillConcave(color);
        disk(-4.1f, -.8f, 1.05f, panel);
        disk(-2, -3.8f, 1.05f, panel);
        disk(1.5f, -3.95f, 1.05f, panel);
        disk(4, -1.2f, 1.05f, panel);
        break;
    case 6: // Search
        ring(-1.7f, -1.7f, 4.7f, 1.75f);
        line(1.65f, 1.65f, 6.85f, 6.85f, 1.75f);
        break;
    case 7: { // Save
        const ImVec2 shape[] = {p(-7, -7), p(4.25f, -7), p(7, -4.25f), p(7, 7), p(-7, 7)};
        d->AddConvexPolyFilled(shape, 5, color);
        box(-5.5f, -5.55f, 8.25f, 3.65f, panel, .45f);
        disk(0, 3, 2.45f, panel);
        break;
    }
    case 8: { // Stacked folders
        const ImVec2 back[] = {p(-9, -5), p(-9, 6.5f), p(-8.5f, 7), p(6.5f, 7)};
        d->AddPolyline(back, 4, color, ImDrawFlags_None, 1.6f);
        const ImVec2 front[] = {p(-6.6f, -7.85f), p(-.75f, -7.85f), p(1, -6.2f),
                                p(9, -6.2f), p(9.8f, -5.55f), p(9.8f, 4.3f),
                                p(9, 5.15f), p(-6, 5.15f), p(-6.7f, 4.4f)};
        d->AddConcavePolyFilled(front, IM_ARRAYSIZE(front), color);
        box(-5, -4.65f, 13.25f, 8.15f, panel, .45f);
        break;
    }
    case 9: // Info
        ring(0, 0, 7.25f, 1.65f);
        box(-1, -4, 2, 2, color);
        box(-1, -.75f, 2, 5, color);
        break;
    case 10: { // Gear
        constexpr float turn = 6.28318531f / 8.f;
        for (int tooth = 0; tooth < 8; ++tooth) {
            for (int corner = 0; corner < 4; ++corner) {
                const float r = (corner == 1 || corner == 2) ? 6.85f : 5.25f;
                const float a = (tooth + (corner - 1.5f) * .255f) * turn;
                d->PathLineTo(p(std::cos(a) * r, std::sin(a) * r));
            }
        }
        d->PathFillConcave(color);
        disk(0, 0, 2.25f, panel);
        break;
    }
    case 11: // Reload
        d->PathArcTo(p(0, 0), 5.25f, .1f, 5.35f, 28);
        d->PathStroke(color, ImDrawFlags_None, 1.7f);
        d->AddTriangleFilled(p(5.85f, -6.8f), p(5.85f, -1.7f), p(.65f, -1.7f), color);
        break;
    }
}
} // namespace ui
