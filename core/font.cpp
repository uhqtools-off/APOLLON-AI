#include "core/font.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <vector>

namespace apollon {

namespace {

struct Pt {
    float x;
    float y;
};

struct Dot {
    float x;
    float y;
    float r;
};

struct GlyphDef {
    std::vector<std::vector<Pt>> paths;
    std::vector<Dot> dots;
    float advance = 0.5f;
};

constexpr float kPi = 3.14159265358979323846f;

struct Builder {
    GlyphDef def;

    void line(float x0, float y0, float x1, float y1) {
        def.paths.push_back({Pt{x0, y0}, Pt{x1, y1}});
    }
    void poly(std::initializer_list<Pt> pts) { def.paths.push_back(std::vector<Pt>(pts)); }
    void ellipse(float cx, float cy, float rx, float ry) { arc(cx, cy, rx, ry, 0.0f, 360.0f); }
    void arc(float cx, float cy, float rx, float ry, float a0, float a1) {
        const float sweep = std::fabs(a1 - a0);
        int n = static_cast<int>(sweep / 11.0f) + 2;
        if (n < 3) {
            n = 3;
        }
        if (n > 44) {
            n = 44;
        }
        std::vector<Pt> pts;
        pts.reserve(static_cast<std::size_t>(n + 1));
        for (int i = 0; i <= n; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(n);
            const float a = (a0 + (a1 - a0) * t) * kPi / 180.0f;
            pts.push_back(Pt{static_cast<float>(cx + rx * std::cos(a)), static_cast<float>(cy + ry * std::sin(a))});
        }
        def.paths.push_back(std::move(pts));
    }
    void dot(float x, float y, float r = 0.058f) { def.dots.push_back(Dot{x, y, r}); }
    void adv(float a) { def.advance = a; }
};

// Construit le squelette d'un glyphe en coordonnees em : baseline y=0, haut negatif.
GlyphDef make_body_glyph(char c) {
    Builder g;
    switch (c) {
        case ' ':
            g.adv(0.30f);
            break;
        case 'A':
            g.poly({{0.06f, 0.00f}, {0.35f, -0.72f}, {0.64f, 0.00f}});
            g.line(0.15f, -0.24f, 0.55f, -0.24f);
            g.adv(0.70f);
            break;
        case 'B':
            g.line(0.10f, 0.00f, 0.10f, -0.72f);
            g.line(0.10f, -0.72f, 0.37f, -0.72f);
            g.arc(0.37f, -0.54f, 0.22f, 0.18f, -90.0f, 90.0f);
            g.line(0.37f, -0.36f, 0.10f, -0.36f);
            g.line(0.37f, -0.36f, 0.39f, -0.36f);
            g.arc(0.39f, -0.18f, 0.25f, 0.18f, -90.0f, 90.0f);
            g.line(0.39f, 0.00f, 0.10f, 0.00f);
            g.adv(0.66f);
            break;
        case 'C':
            g.arc(0.36f, -0.36f, 0.29f, 0.36f, 45.0f, 315.0f);
            g.adv(0.64f);
            break;
        case 'D':
            g.line(0.10f, 0.00f, 0.10f, -0.72f);
            g.line(0.10f, -0.72f, 0.30f, -0.72f);
            g.arc(0.30f, -0.36f, 0.32f, 0.36f, -90.0f, 90.0f);
            g.line(0.30f, 0.00f, 0.10f, 0.00f);
            g.adv(0.68f);
            break;
        case 'E':
            g.line(0.10f, 0.00f, 0.10f, -0.72f);
            g.line(0.10f, -0.72f, 0.53f, -0.72f);
            g.line(0.10f, -0.36f, 0.45f, -0.36f);
            g.line(0.10f, 0.00f, 0.53f, 0.00f);
            g.adv(0.58f);
            break;
        case 'F':
            g.line(0.10f, 0.00f, 0.10f, -0.72f);
            g.line(0.10f, -0.72f, 0.52f, -0.72f);
            g.line(0.10f, -0.36f, 0.44f, -0.36f);
            g.adv(0.56f);
            break;
        case 'G':
            g.arc(0.36f, -0.36f, 0.30f, 0.36f, 38.0f, 360.0f);
            g.line(0.66f, -0.36f, 0.66f, -0.06f);
            g.line(0.40f, -0.34f, 0.66f, -0.34f);
            g.adv(0.72f);
            break;
        case 'H':
            g.line(0.10f, 0.00f, 0.10f, -0.72f);
            g.line(0.58f, 0.00f, 0.58f, -0.72f);
            g.line(0.10f, -0.36f, 0.58f, -0.36f);
            g.adv(0.68f);
            break;
        case 'I':
            g.line(0.14f, 0.00f, 0.14f, -0.72f);
            g.adv(0.28f);
            break;
        case 'J':
            g.line(0.40f, -0.72f, 0.40f, -0.18f);
            g.arc(0.22f, -0.18f, 0.18f, 0.18f, 0.0f, 180.0f);
            g.adv(0.48f);
            break;
        case 'K':
            g.line(0.10f, 0.00f, 0.10f, -0.72f);
            g.line(0.56f, -0.72f, 0.12f, -0.32f);
            g.line(0.24f, -0.43f, 0.60f, 0.00f);
            g.adv(0.66f);
            break;
        case 'L':
            g.line(0.10f, 0.00f, 0.10f, -0.72f);
            g.line(0.10f, 0.00f, 0.50f, 0.00f);
            g.adv(0.54f);
            break;
        case 'M':
            g.poly({{0.08f, 0.00f}, {0.08f, -0.72f}, {0.40f, -0.26f}, {0.72f, -0.72f}, {0.72f, 0.00f}});
            g.adv(0.82f);
            break;
        case 'N':
            g.poly({{0.10f, 0.00f}, {0.10f, -0.72f}, {0.58f, 0.00f}, {0.58f, -0.72f}});
            g.adv(0.70f);
            break;
        case 'O':
            g.ellipse(0.36f, -0.36f, 0.29f, 0.36f);
            g.adv(0.74f);
            break;
        case 'P':
            g.line(0.10f, 0.00f, 0.10f, -0.72f);
            g.line(0.10f, -0.72f, 0.36f, -0.72f);
            g.arc(0.36f, -0.54f, 0.23f, 0.18f, -90.0f, 90.0f);
            g.line(0.36f, -0.36f, 0.10f, -0.36f);
            g.adv(0.62f);
            break;
        case 'Q':
            g.ellipse(0.36f, -0.36f, 0.29f, 0.36f);
            g.line(0.44f, -0.13f, 0.66f, 0.08f);
            g.adv(0.74f);
            break;
        case 'R':
            g.line(0.10f, 0.00f, 0.10f, -0.72f);
            g.line(0.10f, -0.72f, 0.36f, -0.72f);
            g.arc(0.36f, -0.54f, 0.23f, 0.18f, -90.0f, 90.0f);
            g.line(0.36f, -0.36f, 0.10f, -0.36f);
            g.line(0.37f, -0.36f, 0.61f, 0.00f);
            g.adv(0.64f);
            break;
        case 'S':
            g.arc(0.30f, -0.54f, 0.22f, 0.18f, 315.0f, 90.0f);
            g.arc(0.30f, -0.18f, 0.22f, 0.18f, 270.0f, 540.0f);
            g.adv(0.60f);
            break;
        case 'T':
            g.line(0.04f, -0.72f, 0.56f, -0.72f);
            g.line(0.30f, -0.72f, 0.30f, 0.00f);
            g.adv(0.60f);
            break;
        case 'U':
            g.line(0.10f, -0.72f, 0.10f, -0.22f);
            g.arc(0.33f, -0.22f, 0.23f, 0.22f, 0.0f, 180.0f);
            g.line(0.56f, -0.72f, 0.56f, -0.22f);
            g.adv(0.68f);
            break;
        case 'V':
            g.poly({{0.06f, -0.72f}, {0.33f, 0.00f}, {0.60f, -0.72f}});
            g.adv(0.66f);
            break;
        case 'W':
            g.poly({{0.06f, -0.72f}, {0.25f, 0.00f}, {0.45f, -0.56f}, {0.65f, 0.00f}, {0.84f, -0.72f}});
            g.adv(0.90f);
            break;
        case 'X':
            g.line(0.06f, -0.72f, 0.58f, 0.00f);
            g.line(0.58f, -0.72f, 0.06f, 0.00f);
            g.adv(0.64f);
            break;
        case 'Y':
            g.poly({{0.06f, -0.72f}, {0.32f, -0.34f}, {0.58f, -0.72f}});
            g.line(0.32f, -0.34f, 0.32f, 0.00f);
            g.adv(0.64f);
            break;
        case 'Z':
            g.poly({{0.06f, -0.72f}, {0.54f, -0.72f}, {0.06f, 0.00f}, {0.54f, 0.00f}});
            g.adv(0.60f);
            break;

        case 'a':
            g.ellipse(0.25f, -0.25f, 0.20f, 0.25f);
            g.line(0.45f, -0.50f, 0.45f, 0.00f);
            g.adv(0.57f);
            break;
        case 'b':
            g.line(0.10f, -0.76f, 0.10f, 0.00f);
            g.ellipse(0.30f, -0.25f, 0.20f, 0.25f);
            g.adv(0.60f);
            break;
        case 'c':
            g.arc(0.28f, -0.25f, 0.21f, 0.25f, 45.0f, 315.0f);
            g.adv(0.53f);
            break;
        case 'd':
            g.ellipse(0.29f, -0.25f, 0.20f, 0.25f);
            g.line(0.49f, -0.76f, 0.49f, 0.00f);
            g.adv(0.59f);
            break;
        case 'e':
            g.arc(0.28f, -0.25f, 0.21f, 0.25f, 0.0f, -300.0f);
            g.line(0.07f, -0.26f, 0.49f, -0.26f);
            g.adv(0.57f);
            break;
        case 'f':
            g.line(0.20f, 0.00f, 0.20f, -0.64f);
            g.arc(0.32f, -0.64f, 0.12f, 0.12f, 180.0f, 340.0f);
            g.line(0.04f, -0.46f, 0.36f, -0.46f);
            g.adv(0.46f);
            break;
        case 'g':
            g.ellipse(0.28f, -0.25f, 0.20f, 0.25f);
            g.line(0.48f, -0.50f, 0.48f, 0.08f);
            g.arc(0.28f, 0.08f, 0.20f, 0.13f, 0.0f, 180.0f);
            g.adv(0.59f);
            break;
        case 'h':
            g.line(0.10f, -0.76f, 0.10f, 0.00f);
            g.arc(0.28f, -0.28f, 0.18f, 0.22f, 180.0f, 360.0f);
            g.line(0.46f, -0.28f, 0.46f, 0.00f);
            g.adv(0.58f);
            break;
        case 'i':
            g.line(0.14f, -0.50f, 0.14f, 0.00f);
            g.dot(0.14f, -0.68f, 0.050f);
            g.adv(0.28f);
            break;
        case 'j':
            g.line(0.20f, -0.50f, 0.20f, 0.06f);
            g.arc(0.10f, 0.06f, 0.10f, 0.12f, 0.0f, 165.0f);
            g.dot(0.20f, -0.68f, 0.050f);
            g.adv(0.33f);
            break;
        case 'k':
            g.line(0.10f, -0.76f, 0.10f, 0.00f);
            g.line(0.44f, -0.50f, 0.12f, -0.22f);
            g.line(0.24f, -0.31f, 0.48f, 0.00f);
            g.adv(0.56f);
            break;
        case 'l':
            g.line(0.14f, -0.76f, 0.14f, 0.00f);
            g.adv(0.28f);
            break;
        case 'm':
            g.line(0.10f, -0.50f, 0.10f, 0.00f);
            g.arc(0.27f, -0.28f, 0.17f, 0.22f, 180.0f, 360.0f);
            g.line(0.44f, -0.28f, 0.44f, 0.00f);
            g.arc(0.61f, -0.28f, 0.17f, 0.22f, 180.0f, 360.0f);
            g.line(0.78f, -0.28f, 0.78f, 0.00f);
            g.adv(0.90f);
            break;
        case 'n':
            g.line(0.10f, -0.50f, 0.10f, 0.00f);
            g.arc(0.28f, -0.28f, 0.18f, 0.22f, 180.0f, 360.0f);
            g.line(0.46f, -0.28f, 0.46f, 0.00f);
            g.adv(0.58f);
            break;
        case 'o':
            g.ellipse(0.29f, -0.25f, 0.21f, 0.25f);
            g.adv(0.60f);
            break;
        case 'p':
            g.line(0.10f, -0.50f, 0.10f, 0.22f);
            g.ellipse(0.30f, -0.25f, 0.20f, 0.25f);
            g.adv(0.60f);
            break;
        case 'q':
            g.ellipse(0.29f, -0.25f, 0.20f, 0.25f);
            g.line(0.49f, -0.50f, 0.49f, 0.22f);
            g.adv(0.59f);
            break;
        case 'r':
            g.line(0.10f, -0.50f, 0.10f, 0.00f);
            g.arc(0.25f, -0.33f, 0.15f, 0.17f, 180.0f, 300.0f);
            g.adv(0.41f);
            break;
        case 's':
            g.arc(0.25f, -0.375f, 0.165f, 0.125f, 315.0f, 90.0f);
            g.arc(0.25f, -0.125f, 0.165f, 0.125f, 270.0f, 540.0f);
            g.adv(0.50f);
            break;
        case 't':
            g.line(0.17f, -0.68f, 0.17f, -0.13f);
            g.arc(0.29f, -0.13f, 0.12f, 0.13f, 180.0f, 0.0f);
            g.line(0.02f, -0.46f, 0.36f, -0.46f);
            g.adv(0.44f);
            break;
        case 'u':
            g.line(0.10f, -0.50f, 0.10f, -0.22f);
            g.arc(0.28f, -0.22f, 0.18f, 0.22f, 180.0f, 0.0f);
            g.line(0.46f, -0.50f, 0.46f, 0.00f);
            g.adv(0.58f);
            break;
        case 'v':
            g.poly({{0.06f, -0.50f}, {0.26f, 0.00f}, {0.46f, -0.50f}});
            g.adv(0.53f);
            break;
        case 'w':
            g.poly({{0.05f, -0.50f}, {0.21f, 0.00f}, {0.38f, -0.42f}, {0.55f, 0.00f}, {0.71f, -0.50f}});
            g.adv(0.77f);
            break;
        case 'x':
            g.line(0.07f, -0.50f, 0.47f, 0.00f);
            g.line(0.47f, -0.50f, 0.07f, 0.00f);
            g.adv(0.54f);
            break;
        case 'y':
            g.line(0.06f, -0.50f, 0.27f, 0.00f);
            g.poly({{0.48f, -0.50f}, {0.27f, 0.00f}, {0.13f, 0.22f}});
            g.adv(0.56f);
            break;
        case 'z':
            g.poly({{0.07f, -0.50f}, {0.45f, -0.50f}, {0.07f, 0.00f}, {0.45f, 0.00f}});
            g.adv(0.52f);
            break;

        case '0':
            g.ellipse(0.31f, -0.36f, 0.21f, 0.35f);
            g.adv(0.62f);
            break;
        case '1':
            g.line(0.31f, -0.70f, 0.31f, 0.00f);
            g.line(0.31f, -0.70f, 0.15f, -0.56f);
            g.adv(0.58f);
            break;
        case '2':
            g.arc(0.31f, -0.51f, 0.21f, 0.19f, 180.0f, 360.0f);
            g.line(0.52f, -0.51f, 0.10f, 0.00f);
            g.line(0.10f, 0.00f, 0.54f, 0.00f);
            g.adv(0.62f);
            break;
        case '3':
            g.arc(0.31f, -0.53f, 0.20f, 0.19f, 180.0f, 420.0f);
            g.line(0.41f, -0.365f, 0.31f, -0.36f);
            g.arc(0.31f, -0.18f, 0.22f, 0.18f, 270.0f, 520.0f);
            g.adv(0.62f);
            break;
        case '4':
            g.poly({{0.43f, 0.00f}, {0.43f, -0.70f}, {0.07f, -0.20f}, {0.57f, -0.20f}});
            g.adv(0.64f);
            break;
        case '5':
            g.line(0.52f, -0.70f, 0.16f, -0.70f);
            g.line(0.16f, -0.70f, 0.14f, -0.43f);
            g.line(0.14f, -0.43f, 0.29f, -0.44f);
            g.arc(0.31f, -0.22f, 0.22f, 0.22f, 265.0f, 520.0f);
            g.adv(0.62f);
            break;
        case '6':
            g.ellipse(0.31f, -0.20f, 0.22f, 0.20f);
            g.arc(0.31f, -0.44f, 0.21f, 0.26f, 330.0f, 160.0f);
            g.adv(0.62f);
            break;
        case '7':
            g.line(0.10f, -0.70f, 0.54f, -0.70f);
            g.line(0.54f, -0.70f, 0.24f, 0.00f);
            g.adv(0.60f);
            break;
        case '8':
            g.ellipse(0.31f, -0.54f, 0.185f, 0.17f);
            g.ellipse(0.31f, -0.18f, 0.22f, 0.185f);
            g.adv(0.62f);
            break;
        case '9':
            g.ellipse(0.31f, -0.50f, 0.22f, 0.20f);
            g.arc(0.31f, -0.26f, 0.21f, 0.26f, 150.0f, -30.0f);
            g.adv(0.62f);
            break;

        case '.':
            g.dot(0.13f, -0.05f);
            g.adv(0.26f);
            break;
        case ',':
            g.dot(0.13f, -0.05f);
            g.line(0.12f, -0.04f, 0.06f, 0.10f);
            g.adv(0.26f);
            break;
        case ':':
            g.dot(0.13f, -0.40f);
            g.dot(0.13f, -0.05f);
            g.adv(0.26f);
            break;
        case ';':
            g.dot(0.13f, -0.40f);
            g.dot(0.13f, -0.05f);
            g.line(0.12f, -0.04f, 0.06f, 0.10f);
            g.adv(0.26f);
            break;
        case '!':
            g.line(0.13f, -0.72f, 0.13f, -0.22f);
            g.dot(0.13f, -0.05f);
            g.adv(0.26f);
            break;
        case '?':
            g.arc(0.28f, -0.54f, 0.19f, 0.18f, 200.0f, 400.0f);
            g.line(0.42f, -0.42f, 0.28f, -0.24f);
            g.line(0.28f, -0.24f, 0.28f, -0.18f);
            g.dot(0.28f, -0.05f);
            g.adv(0.54f);
            break;
        case '\'':
            g.line(0.10f, -0.72f, 0.10f, -0.52f);
            g.adv(0.20f);
            break;
        case '"':
            g.line(0.09f, -0.72f, 0.09f, -0.52f);
            g.line(0.23f, -0.72f, 0.23f, -0.52f);
            g.adv(0.34f);
            break;
        case '-':
            g.line(0.06f, -0.28f, 0.36f, -0.28f);
            g.adv(0.42f);
            break;
        case '_':
            g.line(0.02f, 0.12f, 0.48f, 0.12f);
            g.adv(0.52f);
            break;
        case '/':
            g.line(0.04f, 0.10f, 0.44f, -0.76f);
            g.adv(0.48f);
            break;
        case '\\':
            g.line(0.04f, -0.76f, 0.44f, 0.10f);
            g.adv(0.48f);
            break;
        case '(':
            g.arc(0.36f, -0.28f, 0.26f, 0.48f, 250.0f, 110.0f);
            g.adv(0.32f);
            break;
        case ')':
            g.arc(-0.04f, -0.28f, 0.26f, 0.48f, 290.0f, 430.0f);
            g.adv(0.32f);
            break;
        case '[':
            g.poly({{0.28f, -0.76f}, {0.10f, -0.76f}, {0.10f, 0.14f}, {0.28f, 0.14f}});
            g.adv(0.34f);
            break;
        case ']':
            g.poly({{0.06f, -0.76f}, {0.24f, -0.76f}, {0.24f, 0.14f}, {0.06f, 0.14f}});
            g.adv(0.34f);
            break;
        case '{':
            g.poly({{0.32f, -0.76f}, {0.20f, -0.70f}, {0.20f, -0.36f}, {0.08f, -0.28f},
                    {0.20f, -0.20f}, {0.20f, 0.08f}, {0.32f, 0.14f}});
            g.adv(0.40f);
            break;
        case '}':
            g.poly({{0.08f, -0.76f}, {0.20f, -0.70f}, {0.20f, -0.36f}, {0.32f, -0.28f},
                    {0.20f, -0.20f}, {0.20f, 0.08f}, {0.08f, 0.14f}});
            g.adv(0.40f);
            break;
        case '+':
            g.line(0.27f, -0.54f, 0.27f, -0.08f);
            g.line(0.04f, -0.31f, 0.50f, -0.31f);
            g.adv(0.54f);
            break;
        case '=':
            g.line(0.06f, -0.42f, 0.48f, -0.42f);
            g.line(0.06f, -0.22f, 0.48f, -0.22f);
            g.adv(0.54f);
            break;
        case '*':
            g.line(0.23f, -0.52f, 0.23f, -0.20f);
            g.line(0.09f, -0.44f, 0.37f, -0.28f);
            g.line(0.37f, -0.44f, 0.09f, -0.28f);
            g.adv(0.46f);
            break;
        case '#':
            g.line(0.22f, -0.66f, 0.22f, -0.06f);
            g.line(0.42f, -0.66f, 0.42f, -0.06f);
            g.line(0.08f, -0.48f, 0.56f, -0.48f);
            g.line(0.08f, -0.24f, 0.56f, -0.24f);
            g.adv(0.64f);
            break;
        case '@':
            g.arc(0.40f, -0.36f, 0.30f, 0.36f, 40.0f, 320.0f);
            g.ellipse(0.38f, -0.34f, 0.13f, 0.15f);
            g.line(0.51f, -0.34f, 0.51f, -0.20f);
            g.line(0.51f, -0.20f, 0.62f, -0.20f);
            g.adv(0.84f);
            break;
        case '%':
            g.ellipse(0.20f, -0.54f, 0.11f, 0.12f);
            g.ellipse(0.54f, -0.18f, 0.11f, 0.12f);
            g.line(0.58f, -0.70f, 0.16f, 0.00f);
            g.adv(0.74f);
            break;
        case '&':
            g.arc(0.30f, -0.52f, 0.17f, 0.18f, 170.0f, 400.0f);
            g.line(0.42f, -0.43f, 0.10f, -0.04f);
            g.arc(0.29f, -0.16f, 0.20f, 0.16f, 300.0f, 175.0f);
            g.adv(0.68f);
            break;
        case '<':
            g.poly({{0.44f, -0.56f}, {0.10f, -0.30f}, {0.44f, -0.04f}});
            g.adv(0.54f);
            break;
        case '>':
            g.poly({{0.10f, -0.56f}, {0.44f, -0.30f}, {0.10f, -0.04f}});
            g.adv(0.54f);
            break;
        case '|':
            g.line(0.14f, -0.76f, 0.14f, 0.14f);
            g.adv(0.28f);
            break;
        case '~':
            g.arc(0.19f, -0.28f, 0.12f, 0.10f, 180.0f, 360.0f);
            g.arc(0.38f, -0.28f, 0.12f, 0.10f, 0.0f, 180.0f);
            g.adv(0.58f);
            break;
        case '^':
            g.poly({{0.08f, -0.28f}, {0.26f, -0.60f}, {0.44f, -0.28f}});
            g.adv(0.52f);
            break;
        case '`':
            g.line(0.08f, -0.72f, 0.16f, -0.54f);
            g.adv(0.24f);
            break;
        default:
            // Caractere inconnu : petit losange.
            g.poly({{0.26f, -0.66f}, {0.42f, -0.36f}, {0.26f, -0.06f}, {0.10f, -0.36f}, {0.26f, -0.66f}});
            g.adv(0.52f);
            break;
    }
    return g.def;
}

GlyphDef make_glyph_def(char ch, FontFace face) {
    char c = ch;
    if (face == FontFace::Display) {
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - 'a' + 'A');
        }
    }
    GlyphDef def = make_body_glyph(c);
    if (face == FontFace::Display) {
        if (c == ' ') {
            def.advance = 0.36f;
            return def;
        }
        const float center = def.advance * 0.5f;
        for (auto& path : def.paths) {
            for (Pt& p : path) {
                p.x = (p.x - center) * 1.05f + center;
            }
        }
        for (Dot& d : def.dots) {
            d.x = (d.x - center) * 1.05f + center;
            d.r *= 1.12f;
        }
        def.advance = def.advance * 1.05f + 0.055f;
    }
    return def;
}

float stroke_em(FontFace face) {
    return face == FontFace::Display ? 0.108f : 0.084f;
}

float dist_point_segment(float px, float py, float ax, float ay, float bx, float by) {
    const float vx = bx - ax;
    const float vy = by - ay;
    const float wx = px - ax;
    const float wy = py - ay;
    const float len2 = vx * vx + vy * vy;
    float t = 0.0f;
    if (len2 > 1e-9f) {
        t = (wx * vx + wy * vy) / len2;
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 1.0f) {
            t = 1.0f;
        }
    }
    const float dx = px - (ax + vx * t);
    const float dy = py - (ay + vy * t);
    return std::sqrt(dx * dx + dy * dy);
}

}  // namespace

int glyph_advance(char ch, FontFace face, int px) {
    if (px < 6) {
        px = 6;
    }
    if (px > 240) {
        px = 240;
    }
    const GlyphDef def = make_glyph_def(ch, face);
    if (ch == ' ') {
        return std::max(2, static_cast<int>(def.advance * static_cast<float>(px) + 0.5f));
    }
    int adv = static_cast<int>(def.advance * static_cast<float>(px) + 0.5f);
    if (adv < 2) {
        adv = 2;
    }
    return adv;
}

bool rasterize_glyph(char ch, FontFace face, int px, GlyphBitmap* out) {
    if (out == nullptr) {
        return false;
    }
    *out = GlyphBitmap();
    if (px < 6) {
        px = 6;
    }
    if (px > 240) {
        px = 240;
    }
    const GlyphDef def = make_glyph_def(ch, face);
    out->advance = glyph_advance(ch, face, px);
    if (ch == ' ' || (def.paths.empty() && def.dots.empty())) {
        return false;
    }

    const float scale = static_cast<float>(px);
    const float radius = std::max(0.62f, stroke_em(face) * scale * 0.5f);
    const float pad = radius + 2.0f;

    float min_x = 1e9f;
    float min_y = 1e9f;
    float max_x = -1e9f;
    float max_y = -1e9f;
    auto grow = [&](float x, float y, float r) {
        min_x = std::min(min_x, x - r);
        max_x = std::max(max_x, x + r);
        min_y = std::min(min_y, y - r);
        max_y = std::max(max_y, y + r);
    };
    for (const auto& path : def.paths) {
        for (const Pt& p : path) {
            grow(p.x * scale, p.y * scale, pad);
        }
    }
    for (const Dot& d : def.dots) {
        grow(d.x * scale, d.y * scale, d.r * scale + 2.0f);
    }
    const int left = static_cast<int>(std::floor(min_x));
    const int top = static_cast<int>(std::floor(min_y));
    int width = static_cast<int>(std::ceil(max_x)) - left;
    int height = static_cast<int>(std::ceil(max_y)) - top;
    if (width < 1) {
        width = 1;
    }
    if (height < 1) {
        height = 1;
    }
    if (width > 520 || height > 520) {
        return false;
    }

    std::vector<float> seg;
    // Segments : x0,y0,x1,y1 (coordonnees locales au glyphe, origine ligne de base).
    for (const auto& path : def.paths) {
        if (path.size() < 2) {
            continue;
        }
        for (std::size_t i = 0; i + 1 < path.size(); ++i) {
            seg.push_back(path[i].x * scale);
            seg.push_back(path[i].y * scale);
            seg.push_back(path[i + 1].x * scale);
            seg.push_back(path[i + 1].y * scale);
        }
    }

    out->width = width;
    out->height = height;
    out->left = left;
    out->top = top;
    out->alpha.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), 0);

    const float soft = 0.85f;
    for (int iy = 0; iy < height; ++iy) {
        const float py = static_cast<float>(top + iy) + 0.5f;
        for (int ix = 0; ix < width; ++ix) {
            const float pxs = static_cast<float>(left + ix) + 0.5f;
            float best = 1e9f;
            for (std::size_t s = 0; s + 3 < seg.size(); s += 4) {
                const float d = dist_point_segment(pxs, py, seg[s], seg[s + 1], seg[s + 2], seg[s + 3]);
                const float sd = d - radius;
                if (sd < best) {
                    best = sd;
                }
            }
            for (const Dot& d : def.dots) {
                const float dx = pxs - d.x * scale;
                const float dy = py - d.y * scale;
                const float sd = std::sqrt(dx * dx + dy * dy) - d.r * scale;
                if (sd < best) {
                    best = sd;
                }
            }
            if (best >= 0.5f * soft) {
                continue;
            }
            float cov = 0.5f - best / soft;
            if (cov < 0.0f) {
                cov = 0.0f;
            } else if (cov > 1.0f) {
                cov = 1.0f;
            }
            out->alpha[static_cast<std::size_t>(iy) * static_cast<std::size_t>(width) + static_cast<std::size_t>(ix)] =
                static_cast<uint8_t>(cov * 255.0f + 0.5f);
        }
    }
    return true;
}

}  // namespace apollon
