#include "app/ui.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <initializer_list>

#include "core/text.hpp"
#include "core/version.hpp"

namespace apollon {
namespace ui {

namespace {

constexpr int kW = Canvas::kWidth;
constexpr int kH = Canvas::kHeight;
constexpr float kPi = 3.14159265358979323846f;

// Index du prochain caractere UTF-8 (les octets de continuation 10xxxxxx sont sautes).
std::size_t utf8_next_index(const std::string& s, std::size_t i) {
    if (i >= s.size()) {
        return s.size();
    }
    const unsigned char c = static_cast<unsigned char>(s[i]);
    std::size_t len = 1;
    if ((c & 0xE0u) == 0xC0u) {
        len = 2;
    } else if ((c & 0xF0u) == 0xE0u) {
        len = 3;
    } else if ((c & 0xF8u) == 0xF0u) {
        len = 4;
    }
    if (i + len > s.size()) {
        len = 1;
    }
    return i + len;
}

void utf8_pop_back(std::string& s) {
    if (s.empty()) {
        return;
    }
    s.pop_back();
    while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0u) == 0x80u) {
        s.pop_back();
    }
}

struct Pen {
    Canvas& c;
    float cx;
    float cy;
    float s;
    float lw;
    uint32_t color;
    float alpha;

    void line(float x0, float y0, float x1, float y1, float w = 0.0f) {
        c.line(cx + x0 * s, cy + y0 * s, cx + x1 * s, cy + y1 * s, w > 0.0f ? w * s : lw, color, alpha);
    }
    void poly(std::initializer_list<std::pair<float, float>> pts, bool close = false) {
        auto it = pts.begin();
        if (it == pts.end()) {
            return;
        }
        float px = it->first;
        float py = it->second;
        ++it;
        for (; it != pts.end(); ++it) {
            line(px, py, it->first, it->second);
            px = it->first;
            py = it->second;
        }
        if (close) {
            const auto& first = *pts.begin();
            line(px, py, first.first, first.second);
        }
    }
    void circle(float x, float y, float r, bool filled = false, float w = 0.0f) {
        if (filled) {
            c.fill_circle(cx + x * s, cy + y * s, r * s, color, alpha);
        } else {
            c.stroke_circle(cx + x * s, cy + y * s, r * s, w > 0.0f ? w * s : lw, color, alpha);
        }
    }
    void ellipse(float x, float y, float rx, float ry, bool filled = false, float w = 0.0f) {
        if (filled) {
            c.fill_ellipse(cx + x * s, cy + y * s, rx * s, ry * s, color, alpha);
        } else {
            c.stroke_ellipse(cx + x * s, cy + y * s, rx * s, ry * s, w > 0.0f ? w * s : lw, color, alpha);
        }
    }
    void arc(float x, float y, float r, float a0, float a1, float w = 0.0f) {
        c.ring_arc(cx + x * s, cy + y * s, r * s, w > 0.0f ? w * s : lw, a0, a1, color, alpha);
    }
    void rect(float x, float y, float w, float h, float rad = 0.0f, bool filled = true, float stroke = 0.0f) {
        const int ix = static_cast<int>(std::round(cx + (x - w * 0.5f) * s));
        const int iy = static_cast<int>(std::round(cy + (y - h * 0.5f) * s));
        const int iw = static_cast<int>(std::round(w * s));
        const int ih = static_cast<int>(std::round(h * s));
        const int ir = static_cast<int>(std::round(rad * s));
        if (filled) {
            c.fill_round_rect(ix, iy, iw, ih, ir, color, alpha);
        } else {
            c.stroke_round_rect(ix, iy, iw, ih, ir, stroke > 0.0f ? stroke * s : lw, color, alpha);
        }
    }
};

}  // namespace

void draw_sparkle(Canvas& c, float cx, float cy, float size, uint32_t color, float alpha) {
    const float r = size;
    c.line(cx - r, cy, cx + r, cy, 1.6f, color, alpha);
    c.line(cx, cy - r, cx, cy + r, 1.6f, color, alpha);
    const float d = r * 0.38f;
    c.line(cx - d, cy - d, cx + d, cy + d, 1.2f, color, alpha * 0.7f);
    c.line(cx + d, cy - d, cx - d, cy + d, 1.2f, color, alpha * 0.7f);
    c.fill_circle(cx, cy, std::max(1.2f, r * 0.22f), color, alpha);
}

void draw_pad_glyph(Canvas& c, PadGlyph glyph, float cx, float cy, float radius, uint32_t color, float alpha) {
    const float r = radius;
    const float lw = std::max(1.8f, r * 0.24f);
    switch (glyph) {
        case PadGlyph::Cross:
            c.stroke_circle(cx, cy, r, 1.6f, color, alpha * 0.55f);
            c.line(cx - r * 0.42f, cy, cx + r * 0.42f, cy, lw, color, alpha);
            c.line(cx, cy - r * 0.42f, cx, cy + r * 0.42f, lw, color, alpha);
            break;
        case PadGlyph::Circle:
            c.stroke_circle(cx, cy, r, 1.6f, color, alpha * 0.55f);
            c.stroke_circle(cx, cy, r * 0.40f, lw, color, alpha);
            break;
        case PadGlyph::Square:
            c.stroke_circle(cx, cy, r, 1.6f, color, alpha * 0.55f);
            c.stroke_round_rect(static_cast<int>(cx - r * 0.40f), static_cast<int>(cy - r * 0.40f),
                                static_cast<int>(r * 0.80f), static_cast<int>(r * 0.80f), static_cast<int>(r * 0.10f),
                                lw, color, alpha);
            break;
        case PadGlyph::Triangle:
            c.stroke_circle(cx, cy, r, 1.6f, color, alpha * 0.55f);
            c.line(cx, cy - r * 0.44f, cx + r * 0.44f, cy + r * 0.36f, lw, color, alpha);
            c.line(cx + r * 0.44f, cy + r * 0.36f, cx - r * 0.44f, cy + r * 0.36f, lw, color, alpha);
            c.line(cx - r * 0.44f, cy + r * 0.36f, cx, cy - r * 0.44f, lw, color, alpha);
            break;
        case PadGlyph::Options:
            c.stroke_round_rect(static_cast<int>(cx - r * 1.5f), static_cast<int>(cy - r * 0.65f),
                                static_cast<int>(r * 3.0f), static_cast<int>(r * 1.3f), static_cast<int>(r * 0.6f),
                                1.7f, color, alpha);
            c.line(cx - r * 0.6f, cy - r * 0.2f, cx + r * 0.6f, cy - r * 0.2f, 1.8f, color, alpha);
            c.line(cx - r * 0.6f, cy + r * 0.25f, cx + r * 0.25f, cy + r * 0.25f, 1.8f, color, alpha);
            break;
    }
}

void draw_icon(Canvas& c, Icon icon, float cx, float cy, float size, uint32_t color, float alpha) {
    const float s = size / 24.0f;
    const float lw = std::max(1.5f, 2.05f * s);
    Pen p{c, cx, cy, s, lw, color, alpha};
    switch (icon) {
        case Icon::Orbit:
            p.ellipse(0, 0, 10.5f, 4.8f, false, 2.0f);
            p.circle(0, 0, 3.4f, true);
            p.circle(8.2f, -3.2f, 1.9f, true);
            break;
        case Icon::Sparkles: {
            auto star = [&](float ox, float oy, float r) {
                p.line(ox, oy - r, ox + r * 0.28f, oy - r * 0.28f);
                p.line(ox + r * 0.28f, oy - r * 0.28f, ox + r, oy);
                p.line(ox + r, oy, ox + r * 0.28f, oy + r * 0.28f);
                p.line(ox + r * 0.28f, oy + r * 0.28f, ox, oy + r);
                p.line(ox, oy + r, ox - r * 0.28f, oy + r * 0.28f);
                p.line(ox - r * 0.28f, oy + r * 0.28f, ox - r, oy);
                p.line(ox - r, oy, ox - r * 0.28f, oy - r * 0.28f);
                p.line(ox - r * 0.28f, oy - r * 0.28f, ox, oy - r);
            };
            star(-1.5f, 1.0f, 9.5f);
            star(7.5f, -7.0f, 4.0f);
            break;
        }
        case Icon::Activity:
            p.poly({{-11.0f, 1.0f}, {-6.0f, 1.0f}, {-3.0f, -8.0f}, {1.0f, 9.0f}, {4.0f, -3.0f},
                    {6.0f, 1.0f}, {11.0f, 1.0f}});
            break;
        case Icon::Terminal:
            p.rect(0, 0, 22.0f, 18.0f, 4.0f, false, 2.0f);
            p.poly({{-6.5f, -3.5f}, {-2.0f, 0.0f}, {-6.5f, 3.5f}});
            p.line(0.5f, 4.5f, 6.5f, 4.5f);
            break;
        case Icon::Settings:
            p.line(-10.0f, -6.0f, 10.0f, -6.0f);
            p.line(-10.0f, 0.0f, 10.0f, 0.0f);
            p.line(-10.0f, 6.0f, 10.0f, 6.0f);
            p.circle(-4.0f, -6.0f, 2.8f, true);
            p.circle(5.0f, 0.0f, 2.8f, true);
            p.circle(-1.5f, 6.0f, 2.8f, true);
            break;
        case Icon::Key:
            p.circle(-5.2f, -5.0f, 4.6f, false, 2.1f);
            p.line(-1.6f, -1.4f, 9.0f, 9.2f);
            p.line(4.6f, 4.8f, 7.6f, 1.8f);
            p.line(7.6f, 7.8f, 10.2f, 5.2f);
            break;
        case Icon::Globe:
            p.circle(0, 0, 9.5f, false, 2.0f);
            p.ellipse(0, 0, 4.2f, 9.5f, false, 1.8f);
            p.line(-9.0f, -3.2f, 9.0f, -3.2f, 1.7f);
            p.line(-9.0f, 3.2f, 9.0f, 3.2f, 1.7f);
            break;
        case Icon::Database:
            p.ellipse(0, -6.2f, 8.8f, 3.2f, false, 1.9f);
            p.line(-8.8f, -6.2f, -8.8f, 5.8f, 1.9f);
            p.line(8.8f, -6.2f, 8.8f, 5.8f, 1.9f);
            p.arc(0, 0.2f, 8.8f, 0.0f, 180.0f, 1.7f);
            p.arc(0, 6.0f, 8.8f, 0.0f, 180.0f, 1.9f);
            break;
        case Icon::Shield:
            p.poly({{0.0f, -10.5f}, {8.5f, -7.2f}, {8.5f, 0.0f}, {6.2f, 5.2f}, {0.0f, 10.5f},
                    {-6.2f, 5.2f}, {-8.5f, 0.0f}, {-8.5f, -7.2f}}, true);
            p.poly({{-4.0f, 0.0f}, {-1.2f, 3.0f}, {4.2f, -3.2f}});
            break;
        case Icon::Clock:
            p.circle(0, 0, 9.5f, false, 2.0f);
            p.line(0.0f, -5.2f, 0.0f, 0.0f, 2.1f);
            p.line(0.0f, 0.0f, 4.2f, 2.4f, 2.1f);
            break;
        case Icon::Check:
            p.poly({{-9.0f, 0.0f}, {-3.0f, 6.0f}, {9.0f, -7.0f}});
            break;
        case Icon::Alert:
            p.poly({{0.0f, -10.0f}, {10.0f, 8.5f}, {-10.0f, 8.5f}}, true);
            p.line(0.0f, -3.8f, 0.0f, 2.2f);
            p.circle(0.0f, 5.3f, 1.4f, true);
            break;
        case Icon::Lock:
            p.rect(0, 3.2f, 16.0f, 12.0f, 3.2f, false, 2.0f);
            p.arc(0, -2.5f, 5.2f, 180.0f, 360.0f, 2.0f);
            p.line(-5.2f, -2.5f, -5.2f, 0.0f);
            p.line(5.2f, -2.5f, 5.2f, 0.0f);
            p.circle(0.0f, 3.4f, 1.6f, true);
            break;
        case Icon::Trash:
            p.line(-8.5f, -6.0f, 8.5f, -6.0f);
            p.poly({{-3.2f, -6.0f}, {-3.2f, -9.0f}, {3.2f, -9.0f}, {3.2f, -6.0f}});
            p.poly({{-6.2f, -6.0f}, {-5.2f, 9.0f}, {5.2f, 9.0f}, {6.2f, -6.0f}});
            p.line(-2.0f, -2.5f, -1.5f, 5.5f, 1.7f);
            p.line(2.0f, -2.5f, 1.5f, 5.5f, 1.7f);
            break;
        case Icon::Edit:
            p.poly({{-8.5f, 8.0f}, {-6.5f, 2.0f}, {4.5f, -9.0f}, {9.0f, -4.5f}, {-2.0f, 6.5f}}, true);
            p.line(4.5f, -9.0f, 9.0f, -4.5f);
            break;
        case Icon::Menu:
            p.rect(-5.5f, -5.5f, 7.0f, 7.0f, 2.0f, true);
            p.rect(5.5f, -5.5f, 7.0f, 7.0f, 2.0f, true);
            p.rect(-5.5f, 5.5f, 7.0f, 7.0f, 2.0f, true);
            p.rect(5.5f, 5.5f, 7.0f, 7.0f, 2.0f, true);
            break;
        case Icon::Cpu:
            p.rect(0, 0, 14.0f, 14.0f, 3.0f, false, 2.0f);
            p.rect(0, 0, 6.0f, 6.0f, 1.5f, false, 1.8f);
            for (float off : {-4.0f, 0.0f, 4.0f}) {
                p.line(off, -7.0f, off, -10.5f, 1.8f);
                p.line(off, 7.0f, off, 10.5f, 1.8f);
                p.line(-7.0f, off, -10.5f, off, 1.8f);
                p.line(7.0f, off, 10.5f, off, 1.8f);
            }
            break;
        case Icon::Play:
            p.poly({{-5.5f, -8.5f}, {9.0f, 0.0f}, {-5.5f, 8.5f}}, true);
            break;
        case Icon::Bolt:
            p.poly({{1.5f, -10.5f}, {-6.0f, 1.0f}, {-0.5f, 1.0f}, {-2.0f, 10.5f}, {6.0f, -2.0f}, {0.5f, -2.0f}}, true);
            break;
        case Icon::Info:
            p.circle(0, 0, 9.5f, false, 2.0f);
            p.circle(0, -5.0f, 1.3f, true);
            p.line(0.0f, -1.0f, 0.0f, 6.0f, 2.1f);
            break;
        case Icon::Folder:
            p.poly({{-10.0f, -7.0f}, {-2.5f, -7.0f}, {-0.5f, -4.5f}, {10.0f, -4.5f}});
            p.poly({{-10.0f, -7.0f}, {-10.0f, 7.5f}, {10.0f, 7.5f}, {10.0f, -4.5f}});
            break;
        case Icon::Book:
            p.poly({{0.0f, -7.0f}, {-5.0f, -9.0f}, {-10.0f, -8.0f}, {-10.0f, 7.0f}, {-5.0f, 6.0f}, {0.0f, 8.0f}});
            p.poly({{0.0f, -7.0f}, {5.0f, -9.0f}, {10.0f, -8.0f}, {10.0f, 7.0f}, {5.0f, 6.0f}, {0.0f, 8.0f}});
            p.line(0.0f, -7.0f, 0.0f, 8.0f);
            break;
    }
}

std::vector<std::string> wrap_px(const Canvas& c, const std::string& text, int max_width, int size, FontFace face,
                                 int max_lines) {
    std::vector<std::string> lines;
    if (max_lines < 1) {
        max_lines = 1;
    }
    const std::string clean = collapse_spaces(text);
    if (clean.empty()) {
        lines.push_back(std::string());
        return lines;
    }
    std::vector<std::string> words;
    std::size_t i = 0;
    while (i < clean.size()) {
        while (i < clean.size() && clean[i] == ' ') {
            ++i;
        }
        std::size_t j = i;
        while (j < clean.size() && clean[j] != ' ') {
            ++j;
        }
        if (j > i) {
            words.push_back(clean.substr(i, j - i));
        }
        i = j;
    }
    std::string cur;
    for (const std::string& w : words) {
        if (!cur.empty()) {
            const std::string candidate = cur + " " + w;
            if (c.text_width(candidate, size, face) <= max_width) {
                cur = candidate;
                continue;
            }
            lines.push_back(cur);
            cur.clear();
        }
        // Le mot tient sur une ligne : cas normal.
        if (c.text_width(w, size, face) <= max_width) {
            cur = w;
            continue;
        }
        // Mot plus long que la largeur (chemin, URL, identifiant) : coupe par caracteres.
        std::string rest = w;
        while (!rest.empty() && c.text_width(rest, size, face) > max_width) {
            std::size_t cut = 0;
            std::size_t pos = 0;
            while (pos < rest.size()) {
                const std::size_t next = utf8_next_index(rest, pos);
                if (cut > 0 && c.text_width(rest.substr(0, next), size, face) > max_width) {
                    break;
                }
                cut = next;
                pos = next;
            }
            lines.push_back(rest.substr(0, cut));
            rest = rest.substr(cut);
        }
        cur = rest;
    }
    if (!cur.empty()) {
        lines.push_back(cur);
    }
    if (static_cast<int>(lines.size()) > max_lines) {
        lines.resize(static_cast<std::size_t>(max_lines));
        std::string& last = lines.back();
        while (!last.empty() && c.text_width(last + "...", size, face) > max_width) {
            utf8_pop_back(last);
        }
        last += "...";
    }
    // Une ligne coupee peut depasser la largeur a cause du "..." si max_width est minuscule.
    for (std::string& line : lines) {
        while (line.size() > 3 && c.text_width(line, size, face) > max_width) {
            const std::size_t keep = line.size() - 3;
            line = line.substr(0, keep);
            while (!line.empty() && (static_cast<unsigned char>(line.back()) & 0xC0u) == 0x80u) {
                line.pop_back();
            }
            line += "...";
        }
    }
    return lines;
}

uint64_t wall_minute() {
    return unix_now() / 60ull;
}

void draw_wallpaper(Canvas& c) {
    c.fill_vgrad(0, 0, kW, kH, colors::kBg, colors::kBgBottom);
    // Nebuleuses douces.
    c.radial_glow(240.0f, 120.0f, 700.0f, colors::kCyan, 0.13f);
    c.radial_glow(1650.0f, 880.0f, 760.0f, colors::kViolet, 0.15f);
    c.radial_glow(1480.0f, 90.0f, 520.0f, colors::kBlue, 0.10f);
    c.radial_glow(640.0f, 990.0f, 560.0f, colors::kBlue, 0.07f);
    c.radial_glow(960.0f, 80.0f, 420.0f, colors::kPink, 0.035f);

    // Etoiles deterministes.
    uint32_t seed = 0x51F15EEDu;
    auto rnd = [&seed]() -> uint32_t {
        seed = seed * 1664525u + 1013904223u;
        return seed >> 8;
    };
    for (int i = 0; i < 190; ++i) {
        const float x = static_cast<float>(rnd() % static_cast<uint32_t>(kW));
        const float y = 88.0f + static_cast<float>(rnd() % 760u);
        const float r = 0.6f + static_cast<float>(rnd() % 100u) / 100.0f * 1.35f;
        const float a = 0.15f + static_cast<float>(rnd() % 100u) / 100.0f * 0.55f;
        const uint32_t kind = rnd() % 5u;
        const uint32_t col = kind == 0 ? colors::kCyanSoft : (kind == 1 ? colors::kViolet : colors::kWhite);
        c.fill_circle(x, y, r, col, a);
        if ((rnd() % 23u) == 0u) {
            draw_sparkle(c, x, y, 5.0f + static_cast<float>(rnd() % 4u), col, a * 0.8f);
        }
    }

    // Grille en perspective derriere le dock.
    const float horizon = 800.0f;
    const float vanish_y = 640.0f;
    c.fill_rect_alpha(0, 798, kW, 1, colors::kCyan, 0.16f);
    c.fill_rect_alpha(0, 796, kW, 2, colors::kCyan, 0.05f);
    for (int i = 0; i < 22; ++i) {
        const float xb = -900.0f + static_cast<float>(i) * 180.0f;
        const float t = (horizon - vanish_y) / (1080.0f - vanish_y);
        const float xt = 960.0f + (xb - 960.0f) * t;
        c.line(xt, horizon, xb, 1080.0f, 1.2f, colors::kCyan, 0.045f);
    }
    for (int i = 0; i <= 8; ++i) {
        const float t = static_cast<float>(i) / 8.0f;
        const float y = horizon + t * t * 280.0f;
        c.line(0.0f, y, static_cast<float>(kW), y, 1.0f, colors::kBlue, 0.045f + t * 0.03f);
    }
    c.fill_vgrad(0, 0, kW, 96, colors::kBgDeep, colors::kBgDeep, 0.30f);
    c.fill_vgrad(0, 930, kW, 150, colors::kBgDeep, colors::kBgDeep, 0.42f);
}

void draw_top_bar(Canvas& c, Lang lang, uint64_t minute, bool tls_debug) {
    c.fill_vgrad(0, 0, kW, 84, colors::rgb(0x071226), colors::rgb(0x050B18), 0.86f);
    c.fill_rect_alpha(0, 83, kW, 2, colors::kCyan, 0.10f);
    c.fill_rect_alpha(0, 84, kW, 1, colors::kBorder, 0.55f);
    c.fill_vgrad(0, 0, kW, 2, colors::kCyan, colors::kCyan, 0.30f);

    // Logo orbital.
    c.radial_glow(72.0f, 42.0f, 56.0f, colors::kCyan, 0.20f);
    c.stroke_ellipse(72.0f, 42.0f, 23.0f, 10.0f, 2.2f, colors::kCyan, 0.95f);
    c.stroke_ellipse(72.0f, 42.0f, 11.0f, 18.0f, 1.4f, colors::kBlue, 0.55f);
    c.fill_circle(72.0f, 42.0f, 5.4f, colors::kWhite, 0.98f);
    c.fill_circle(88.0f, 34.0f, 3.2f, colors::kViolet, 0.98f);
    c.fill_circle(55.0f, 50.0f, 2.2f, colors::kCyanSoft, 0.9f);

    c.text(106, 14, "APOLLON", colors::kText, 31, FontFace::Display);
    c.text(108, 51, tr(lang, Str::BrandSub), colors::kMuted, 12, FontFace::Display, TextAlign::Left, 0.95f);

    // Chips d'etat.
    auto status_pill = [&](int x, int w, const char* label, uint32_t accent, Icon icon) {
        c.fill_round_rect(x, 23, w, 38, 19, colors::kPanelLight, 0.72f);
        c.stroke_round_rect(x, 23, w, 38, 19, 1.4f, accent, 0.42f);
        draw_icon(c, icon, static_cast<float>(x + 22), 42.0f, 17.0f, accent, 0.95f);
        c.text(x + 36, 34, label, colors::kText, 13, FontFace::Display, TextAlign::Left, 0.92f);
    };
    if (tls_debug) {
        // Mode debug TLS actif : ne jamais afficher "TLS OK" ni "systeme securise".
        status_pill(1186, 162, tr(lang, Str::TopTlsDebug), colors::kAmber, Icon::Alert);
        status_pill(1362, 262, tr(lang, Str::TopTlsDebugMode), colors::kAmber, Icon::Alert);
    } else {
        status_pill(1186, 162, "TLS OK", colors::kCyan, Icon::Shield);
        status_pill(1362, 262, tr(lang, Str::TopSecure), colors::kGreen, Icon::Lock);
    }

    // Horloge UTC (calculee depuis la minute fournie par le cache de base).
    const std::string iso = utc_now_iso(minute == ~0ull ? unix_now() : minute * 60ull);
    const std::string hhmm = iso.size() >= 16 ? iso.substr(11, 5) : std::string("--:--");
    const std::string date = iso.size() >= 10 ? iso.substr(0, 10) : std::string("----");
    c.text(1858, 17, hhmm, colors::kText, 27, FontFace::Body, TextAlign::Right);
    c.text(1858, 51, std::string("UTC - ") + date, colors::kMuted, 13, FontFace::Display, TextAlign::Right, 0.9f);

    // Langue active.
    c.fill_round_rect(1704, 22, 72, 40, 20, colors::kPanelLight, 0.80f);
    c.stroke_round_rect(1704, 22, 72, 40, 20, 1.5f, colors::kCyan, 0.55f);
    draw_icon(c, Icon::Globe, 1723.0f, 42.0f, 16.0f, colors::kCyanSoft, 0.95f);
    std::string code = lang_code(lang);
    for (char& ch : code) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    c.text(1740, 32, code, colors::kText, 15, FontFace::Display);
}

void draw_dock(Canvas& c, Lang lang, int active_dock) {
    const int x = 748;
    const int y = 968;
    const int w = 424;
    const int h = 76;
    c.fill_round_rect(x - 8, y + 8, w + 16, h + 6, 46, colors::kBlack, 0.35f);
    c.fill_round_rect_grad(x, y, w, h, 38, colors::rgb(0x172742), colors::rgb(0x0A1328), 0.92f);
    c.stroke_round_rect(x, y, w, h, 38, 1.6f, colors::kBorder, 0.95f);
    c.line(static_cast<float>(x + 44), static_cast<float>(y + 2), static_cast<float>(x + w - 44), static_cast<float>(y + 2),
           1.2f, colors::kWhite, 0.10f);

    struct Item {
        int cx;
        Icon icon;
        int dock;
        Str label;
        uint32_t tint;
    };
    const Item items[4] = {
        {804, Icon::Sparkles, kDockAssistant, Str::AppAssistant, colors::kCyan},
        {906, Icon::Activity, kDockActivity, Str::AppActivity, colors::kBlue},
        {1008, Icon::Terminal, kDockSystem, Str::AppSystem, colors::kViolet},
        {1110, Icon::Settings, kDockSettings, Str::AppSettings, colors::kCyanSoft},
    };
    const float cy = 1004.0f;
    for (const Item& item : items) {
        const bool active = item.dock == active_dock;
        if (active) {
            c.radial_glow(static_cast<float>(item.cx), cy, 52.0f, item.tint, 0.22f);
            c.fill_round_rect(item.cx - 29, 975, 58, 54, 20, item.tint, 0.16f);
            c.stroke_round_rect(item.cx - 29, 975, 58, 54, 20, 1.8f, item.tint, 0.80f);
            c.fill_round_rect(item.cx - 9, 1033, 18, 3, 1, item.tint, 0.95f);
        }
        draw_icon(c, item.icon, static_cast<float>(item.cx), cy, 29.0f, active ? colors::kText : colors::kMuted,
                  active ? 1.0f : 0.78f);
    }

    // Libelle de l'application active au-dessus du dock.
    if (active_dock >= 0 && active_dock < 4) {
        const Item& item = items[active_dock];
        const std::string label = tr(lang, item.label);
        const int tw = c.text_width(label, 19);
        const int pw = tw + 34;
        const int px = item.cx - pw / 2;
        c.fill_round_rect(px, 916, pw, 38, 19, colors::rgb(0x152541), 0.96f);
        c.stroke_round_rect(px, 916, pw, 38, 19, 1.4f, item.tint, 0.55f);
        c.text(item.cx, 927, label, colors::kText, 19, FontFace::Body, TextAlign::Center);
    }

    // Aides des coins.
    draw_pad_glyph(c, PadGlyph::Options, 74.0f, 1006.0f, 12.0f, colors::kCyanSoft, 0.9f);
    c.text(98, 994, tr(lang, Str::OptionsMenu), colors::kMuted, 19, FontFace::Body);
    c.text(1858, 996, std::string("Apollon ") + kProgramVersion + " - C++17", colors::kDim, 17, FontFace::Body,
           TextAlign::Right);
}

void draw_glass_panel(Canvas& c, int x, int y, int w, int h, int radius, bool accent) {
    c.fill_round_rect(x - 6, y + 12, w + 12, h + 4, radius + 10, colors::kBlack, 0.26f);
    if (accent) {
        c.fill_round_rect_grad(x, y, w, h, radius, colors::rgb(0x1B2147), colors::rgb(0x0A1228), 0.88f);
    } else {
        c.fill_round_rect_grad(x, y, w, h, radius, colors::rgb(0x13223E), colors::rgb(0x091327), 0.86f);
    }
    c.stroke_round_rect(x, y, w, h, radius, 1.6f, accent ? colors::kViolet : colors::kBorder, accent ? 0.55f : 0.88f);
    c.line(static_cast<float>(x + radius), static_cast<float>(y + 2), static_cast<float>(x + w - radius),
           static_cast<float>(y + 2), 1.3f, colors::kWhite, 0.10f);

    // Coins lumineux facon HUD.
    const uint32_t corner = accent ? colors::kViolet : colors::kCyan;
    const float len = 26.0f;
    const float in = 18.0f;
    const float fx = static_cast<float>(x);
    const float fy = static_cast<float>(y);
    const float fw = static_cast<float>(w);
    const float fh = static_cast<float>(h);
    auto bracket = [&](float cx, float cy, float dx, float dy) {
        c.line(cx + dx * in, cy + dy * in, cx + dx * (in + len), cy + dy * in, 2.4f, corner, 0.62f);
        c.line(cx + dx * in, cy + dy * in, cx + dx * in, cy + dy * (in + len), 2.4f, corner, 0.62f);
    };
    bracket(fx, fy, 1.0f, 1.0f);
    bracket(fx + fw, fy, -1.0f, 1.0f);
    bracket(fx, fy + fh, 1.0f, -1.0f);
    bracket(fx + fw, fy + fh, -1.0f, -1.0f);
}

void draw_focus_ring(Canvas& c, int x, int y, int w, int h, int radius, uint64_t now_ms, uint32_t color,
                     float alpha) {
    const float phase = static_cast<float>(now_ms % 1600ull) / 1600.0f;
    const float wave = 0.5f + 0.5f * std::sin(phase * 2.0f * kPi);
    c.stroke_round_rect(x - 5, y - 5, w + 10, h + 10, radius + 5, 7.0f, color, (0.08f + 0.06f * wave) * alpha);
    c.stroke_round_rect(x - 1, y - 1, w + 2, h + 2, radius + 1, 2.8f, color, (0.72f + 0.28f * wave) * alpha);
}

void draw_hint(Canvas& c, int x, int y, PadGlyph glyph, const std::string& text, uint32_t color, int size) {
    const float r = static_cast<float>(size) * 0.62f;
    draw_pad_glyph(c, glyph, static_cast<float>(x) + r, static_cast<float>(y) + static_cast<float>(size) * 0.5f, r,
                   color, 0.95f);
    c.text(x + static_cast<int>(r * 2.0f) + 10, y, text, color, size, FontFace::Body);
}

void draw_pill(Canvas& c, int x, int y, int w, int h, uint32_t fill, float fill_alpha, uint32_t border,
               float border_alpha, const std::string& text, uint32_t text_color, int text_size, FontFace face,
               TextAlign align) {
    c.fill_round_rect(x, y, w, h, h / 2, fill, fill_alpha);
    c.stroke_round_rect(x, y, w, h, h / 2, 1.5f, border, border_alpha);
    const int tx = align == TextAlign::Left ? x + 20 : (align == TextAlign::Right ? x + w - 20 : x + w / 2);
    const int ty = y + (h - text_size) / 2 - 1;
    c.text(tx, ty, text, text_color, text_size, face, align);
}

}  // namespace ui
}  // namespace apollon
