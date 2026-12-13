#include "ui.h"
#include <cmath>

namespace menu {
namespace {
// Vector paths use a 132 by 210 coordinate system. The local transform lets
// the two shoes share their construction while keeping different poses.
struct Illustration {
    ImDrawList* d;
    ImVec2 origin;
    float angle = 0, scale = 1;

    ImVec2 p(float x, float y) const {
        const float c = std::cos(angle) * scale, s = std::sin(angle) * scale;
        return {origin.x + x*c - y*s, origin.y + y*c + x*s};
    }
    void move(float x, float y) { d->PathLineTo(p(x, y)); }
    void curve(float a, float b, float c, float e, float x, float y) {
        d->PathBezierCubicCurveTo(p(a,b), p(c,e), p(x,y), 9);
    }
    void stroke(ImU32 color, float width) { d->PathStroke(color, 0, width * scale); }
    void shape(ImU32 top, ImU32 bottom) {
        // Color just the new vertices, including their existing antialiased fringe.
        int first = d->VtxBuffer.Size;
        d->PathFillConcave(IM_COL32_WHITE);
        if (first == d->VtxBuffer.Size) return;
        float ymin = d->VtxBuffer[first].pos.y, ymax = ymin;
        for (int k = first; k < d->VtxBuffer.Size; ++k) {
            float y = d->VtxBuffer[k].pos.y;
            ymin = y < ymin ? y : ymin;
            ymax = y > ymax ? y : ymax;
        }
        for (int k = first; k < d->VtxBuffer.Size; ++k) {
            auto& v = d->VtxBuffer[k];
            const float t = (v.pos.y - ymin) / (ymax - ymin + .001f);
            v.col = (ui::mix(top, bottom, t) & ~IM_COL32_A_MASK) | (v.col & IM_COL32_A_MASK);
        }
    }
    void oval(float x, float y, float rx, float ry, ImU32 col, float tilt = 0) {
        d->AddEllipseFilled(p(x,y), {rx*scale, ry*scale}, col, angle + tilt, 32);
    }
    void bead(float x, float y, float rx, float ry, ImU32 top, ImU32 bottom, float tilt = 0) {
        d->PathEllipticalArcTo(p(x,y), {rx*scale, ry*scale}, angle + tilt, 0, 6.08f, 30);
        shape(top, bottom);
    }
};
constexpr ImU32 rgb(unsigned hex, int alpha = 255) {
    return IM_COL32((hex >> 16) & 255, (hex >> 8) & 255, hex & 255, alpha);
}

void boot(Illustration b) {
    constexpr ImU32 leather = rgb(0x9c7755), dark = rgb(0x57473a), light = rgb(0xe6c293);
    b.move(-14,13); b.curve(-20,34,-19,53,-16,65); b.curve(-14,81,15,82,18,65);
    b.curve(21,49,15,27,12,13); b.shape(light,rgb(0xf4dba8));
    b.move(-16,37); b.curve(-18,50,-19,73,-3,73); b.curve(26,78,17,48,14,32);
    b.shape(dark,rgb(0xc99762));
    b.move(-14,13); b.curve(-14,-2,-1,-5,9,3); b.curve(16,8,15,18,14,29);
    b.curve(13,40,20,51,16,61); b.curve(11,72,-12,69,-16,63);
    b.curve(-21,54,-14,37,-14,13); b.shape(rgb(0x6a543e),rgb(0xc4905a));
    b.bead(0,15,13.8f,13,rgb(0x9c8564),rgb(0xe5c698));
    b.bead(0,16,11.6f,11.8f,rgb(0x342c25),rgb(0x716354));
    b.move(-8,22); b.curve(-7,15,7,16,8,22); b.move(10,41); b.move(-9,41);
    b.shape(rgb(0x63584b),rgb(0x997d5b));
    b.move(-12,23); b.curve(-14,34,-25,49,-14,60); b.curve(-4,70,17,65,17,54);
    b.curve(18,45,13,35,12,23); b.curve(4,34,-7,33,-12,23); b.shape( leather,light);
    b.bead(0,54,16.8f,11.85f,rgb(0xf1d1a7),rgb(0xbc8654));
    b.move(-15,56); b.curve(-9,48,8,48,15,53); b.stroke(rgb(0xffe5b5,180),1);
    b.move(-16,60); b.curve(-13,69,8,73,16,63); b.stroke(rgb(0xfce1a9,170),1.35f);
    for (int i = 0; i < 3; ++i) {
        float y = 29.f + 5*i;
        for (float side : {-1.f,1.f}) {
            b.oval(8*side,y,1.95f,1.95f,dark);
            b.move(8*side,y); b.curve(5*side,y+1,-4*side,y+4,-8*side,y+5); b.stroke(rgb(0x584635),2.4f);
            b.move(8*side,y); b.curve(5*side,y+1,-4*side,y+4,-8*side,y+5); b.stroke(rgb(0xf3deb6),1.2f);
        }
    }
    b.move(-10,43); b.curve(-17,46,-14,51,-16,52); b.stroke(dark,1.1f);
    b.oval(-6,53,6,2,rgb(0xffebc4,106),-.2f);
}
} // namespace

void mascot(float cx, float cy) {
    auto* d = ImGui::GetWindowDrawList();
    Illustration a{d, {cx - 66, cy - 105}};
    boot({d,a.p(64,115),.66f,.93f});
    boot({d,a.p(105,132),-.13f,1.f});

    // An offset highlight, a warm lower rim and a slight blush at the cheeks.
    a.oval(72,54,51.8f,52.5f,rgb(0xcf7920));
    for (int i = 0; i < 55; ++i) {
        float t = i / 55.f, r = 51.35f * (1 - t);
        ImU32 col = t < .38f ? ui::mix(rgb(0xed951d),rgb(0xffc226),t/.38f)
                             : ui::mix(rgb(0xffc226),rgb(0xffea73),(t-.38f)/.62f);
        a.oval(72 + 4*t,53 - 25*t,r,r*1.015f,col);
    }
    a.move(35,19); a.curve(49,1,78,-4,99,10); a.stroke(rgb(0xffed9b,140),1.3f);
    a.oval(89,10,8,2.4f,rgb(0xfff6b7,90),.24f);
    a.oval(39,64,10,5,rgb(0xff8322,68)); a.oval(104,64,10,5,rgb(0xff8322,68));

    // Smile with the upper shadow and the small divisions of the teeth.
    a.move(44,62); a.curve(58,71,83,71,99,60); a.curve(91,85,60,92,44,62.4f);
    a.shape(rgb(0x9e4618),rgb(0xe48725));
    a.move(46,64); a.curve(60,71,81,72,97,62.5f); a.curve(84,84,61,86,46,64.4f);
    a.shape(rgb(0xffecd0),rgb(0xd6a778));
    a.move(48,65.5f); a.curve(59,70,81,72,95,64.7f); a.curve(84,77,62,78,48,65.9f);
    a.shape(rgb(0xfffbef),rgb(0xfde5bb));
    for (int i = -2; i <= 2; ++i) {
        float x = 72.f + i*7.2f;
        a.move(x,69.6f - i*i*.63f); a.move(x - i*.65f,78.7f - i*i*.94f); a.stroke(rgb(0xb3855d,85),.75f);
    }
    a.move(41,64); a.curve(42,61,44,60,48,61); a.stroke(rgb(0xb96620,190),1.6f);
    a.move(95,59); a.curve(99,58,101,59,102,62); a.stroke(rgb(0xb96620,190),1.6f);

    // Raised brows and a slim tortoiseshell frame.
    a.move(46,17); a.curve(48,14,61,10,63,12); a.curve(65,14,64,18,62,18.5f);
    a.move(48,22); a.curve(46,22,45,19,46,17.25f); a.shape(rgb(0x783811),rgb(0xb9641c));
    a.move(79,12); a.curve(86,10,97,13,96,16); a.curve(96,19,95,20,92,19);
    a.move(79,17); a.curve(77,17,77,13,78.8f,12); a.shape(rgb(0x743611),rgb(0xb6641b));
    a.move(25,40); a.curve(56,35,86,37,120,41); a.stroke(rgb(0x322015),5.6f);
    a.move(25,38); a.curve(51,34,94,36,119,39); a.stroke(rgb(0x765436),1.2f);
    for (float x : {54.f, 90.f}) {
        Illustration g{d,a.p(x,x == 54.f ? 48.f : 49.f),.04f};
        g.oval(0,4,18,15,rgb(0xb85b0e,90));
        g.move(-18,-6); g.curve(-17,-20,16,-18,18,-8); g.curve(19,-1,13,15,0,15);
        g.curve(-14,15,-18,2,-18,-5.8f); g.shape(rgb(0x352619),rgb(0x1f130d));
        g.move(-16,-6); g.curve(-16,-16,11,-17,16,-7); g.curve(16,2,10,13,0,13);
        g.curve(-11,13,-16,1,-16,-5.8f); g.shape(rgb(0x443931),rgb(0x201d1e));
        g.move(-15,-3); g.curve(-8,-6,4,-4,14,0); g.curve(8,16,-8,18,-15,-2.8f);
        g.shape(rgb(0x221f20),rgb(0x443b31));
        g.move(-15,-9); g.curve(-7,-15,5,-14,12,-10); g.stroke(rgb(0xddc0a2,88),1.05f);
        g.oval(-10,-7,3.4f,1.3f,rgb(0xf6ede2,39),-.5f);
        g.move(2,13); g.curve(8,12,13,7,15,-1); g.stroke(rgb(0xf8c891,68),.8f);
    }
    a.move(68,41); a.curve(70,39,74,39,76,41); a.stroke(rgb(0x33261c),4.4f);
    a.move(68,39); a.curve(70,37,74,37,76,39); a.stroke(rgb(0xab8756),.9f);

    // The left glove hooks one finger over the temple of the glasses.
    constexpr ImU32 cream = rgb(0xfff3d7), white = rgb(0xfffae8), warm = rgb(0xe2bf90);
    constexpr ImU32 shade = rgb(0xb69167), seam = rgb(0x8c5929,108);
    a.bead(13,49,10,11,cream,warm,.12f);
    a.bead(11,55,10,5,warm,cream,.22f);
    a.bead(11,41,7.8f,13,white,warm,-.21f);
    a.bead(7,32,4.4f,10.8f,white,warm,-.14f);
    a.move(12,41); a.curve(11,28,13,19,20,19); a.curve(28,20,25,27,22,27);
    a.curve(18,28,21,36,20,43); a.shape(white,warm);
    a.move(14,35); a.curve(16,27,34,26,36,32); a.curve(38,38,34,39,30,37);
    a.curve(23,36,23,41,18,45); a.shape(white,warm);
    a.move(14,37); a.curve(16,31,23,30,27,30); a.stroke(seam,.9f);
    a.move(10,39); a.curve(16,35,21,39,22,45); a.curve(23,49,31,40,34,44);
    a.curve(39,51,25,52,20,56); a.curve(10,60,4,45,9.8f,39.3f); a.shape(cream,warm);
    a.move(12,37); a.curve(20,36,21,41,21,44); a.stroke(seam,1.1f);
    a.oval(12,44,4,7,rgb(0xfff8dc,136),-.42f);
    a.bead(9,58,8.6f,3.2f,white,warm,.2f);

    // Right glove and foreshortened thumb.
    a.bead(115,125,8.6f,5.7f,cream,shade,.12f);
    a.bead(116,121,9.1f,4.8f,white,warm,.12f);
    a.move(107,108); a.curve(104,101,110,96,108,87); a.curve(106,80,112,76,116,80);
    a.curve(120,84,116,94,119,97); a.curve(132,101,126,123,116,122);
    a.curve(109,122,104,118,107,108.3f); a.shape(white,warm);
    a.oval(112,88,2,7,rgb(0xffffff,137),-.06f);
    for (int i = 2; i >= 0; --i) {
        const float x = 119.f - i, y = 104.f + i*6.4f;
        a.bead(x,y,10.6f-i*.85f,4.8f,white,warm,.19f);
        a.move(x-7,y+1); a.curve(x-3,y+3,x+4,y+5,x+8,y+4); a.stroke(seam,1.f);
    }
    a.move(105,107); a.curve(106,111,110,112,113,112); a.stroke(seam,1.1f);
}
} // namespace menu
