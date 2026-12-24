#include "app/mascot.hpp"

#include <algorithm>
#include <cmath>

#include "app/ui.hpp"

namespace apollon {

void draw_mascot(Canvas& c, float cx, float cy, const MascotState& st) {
    const float s = std::max(0.3f, st.scale);
    const float t = static_cast<float>(st.now_ms % 3600000ull) / 1000.0f;
    const uint32_t accent = st.accent;
    const MascotMood mood = st.mood;

    const float bob = std::sin(t * 1.65f) * 7.0f * s;
    const float fast_bob = (mood == MascotMood::Waving || mood == MascotMood::Happy) ? std::sin(t * 6.2f) * 4.0f * s : 0.0f;
    const float yoff = bob + fast_bob;

    auto X = [cx, s](float v) { return cx + v * s; };
    auto Y = [cy, yoff, s](float v) { return cy + yoff + v * s; };

    auto rr = [&](float lx, float ly, float w, float h, float rad, uint32_t color, float alpha) {
        const int ix = static_cast<int>(std::round(X(lx - w * 0.5f)));
        const int iy = static_cast<int>(std::round(Y(ly - h * 0.5f)));
        const int iw = static_cast<int>(std::round(w * s));
        const int ih = static_cast<int>(std::round(h * s));
        const int ir = static_cast<int>(std::round(rad * s));
        c.fill_round_rect(ix, iy, iw, ih, ir, color, alpha);
    };
    auto rr_grad = [&](float lx, float ly, float w, float h, float rad, uint32_t top, uint32_t bottom, float alpha) {
        const int ix = static_cast<int>(std::round(X(lx - w * 0.5f)));
        const int iy = static_cast<int>(std::round(Y(ly - h * 0.5f)));
        const int iw = static_cast<int>(std::round(w * s));
        const int ih = static_cast<int>(std::round(h * s));
        const int ir = static_cast<int>(std::round(rad * s));
        c.fill_round_rect_grad(ix, iy, iw, ih, ir, top, bottom, alpha);
    };
    auto stroke_rr = [&](float lx, float ly, float w, float h, float rad, float width, uint32_t color, float alpha) {
        const int ix = static_cast<int>(std::round(X(lx - w * 0.5f)));
        const int iy = static_cast<int>(std::round(Y(ly - h * 0.5f)));
        const int iw = static_cast<int>(std::round(w * s));
        const int ih = static_cast<int>(std::round(h * s));
        const int ir = static_cast<int>(std::round(rad * s));
        c.stroke_round_rect(ix, iy, iw, ih, ir, width * s, color, alpha);
    };
    auto line_l = [&](float x0, float y0, float x1, float y1, float width, uint32_t color, float alpha) {
        c.line(X(x0), Y(y0), X(x1), Y(y1), width * s, color, alpha);
    };
    auto fill_ell = [&](float lx, float ly, float rx, float ry, uint32_t color, float alpha) {
        c.fill_ellipse(X(lx), Y(ly), rx * s, ry * s, color, alpha);
    };
    auto stroke_ell = [&](float lx, float ly, float rx, float ry, float width, uint32_t color, float alpha) {
        c.stroke_ellipse(X(lx), Y(ly), rx * s, ry * s, width * s, color, alpha);
    };
    auto glow = [&](float lx, float ly, float radius, uint32_t color, float strength) {
        c.radial_glow(X(lx), Y(ly), radius * s, color, strength);
    };
    auto arc_l = [&](float lx, float ly, float r, float width, float a0, float a1, uint32_t color, float alpha) {
        c.ring_arc(X(lx), Y(ly), r * s, width * s, a0, a1, color, alpha);
    };

    const uint32_t kOutline = colors::rgb(0x1B2D52);
    const uint32_t kShellTop = colors::rgb(0xF2F7FF);
    const uint32_t kShellBottom = colors::rgb(0xBFD5FA);
    const uint32_t kShell = colors::rgb(0xDCE9FF);
    const uint32_t kVisorTop = colors::rgb(0x10264A);
    const uint32_t kVisorBottom = colors::rgb(0x061226);

    // Halo et anneaux de pensee.
    glow(0.0f, 8.0f, 176.0f, accent, 0.10f);
    if (mood == MascotMood::Thinking) {
        const float a = t * 65.0f;
        c.ring_arc(X(0.0f), Y(14.0f), 146.0f * s, 2.4f * s, a, a + 92.0f, accent, 0.34f);
        c.ring_arc(X(0.0f), Y(14.0f), 154.0f * s, 1.8f * s, a + 170.0f, a + 250.0f, colors::kViolet, 0.30f);
    }

    // Plateforme antigravite.
    fill_ell(0.0f, 144.0f, 122.0f, 30.0f, accent, 0.08f);
    stroke_ell(0.0f, 143.0f, 102.0f, 21.0f, 2.4f, accent, 0.55f);
    stroke_ell(0.0f, 143.0f, 68.0f, 12.0f, 1.6f, colors::kCyanSoft, 0.35f);
    fill_ell(0.0f, 151.0f, 58.0f, 8.0f, colors::kBlack, 0.34f);

    // Pieds flottants + reacteurs.
    const float foot_lift = std::sin(t * 2.3f) * 3.0f;
    const float thrust = 0.55f + 0.45f * std::sin(t * 9.0f);
    for (float side : {-1.0f, 1.0f}) {
        const float fx = side * 43.0f;
        fill_ell(fx, 124.0f + foot_lift, 13.0f, 17.0f, accent, 0.16f + 0.10f * thrust);
        fill_ell(fx, 122.0f + foot_lift, 6.0f, 10.0f, accent, 0.30f + 0.25f * thrust);
        c.fill_ellipse(X(fx), Y(108.0f + foot_lift), 27.0f * s, 17.0f * s, kOutline, 1.0f);
        c.fill_ellipse(X(fx), Y(108.0f + foot_lift), 24.0f * s, 14.5f * s, kShell, 1.0f);
        fill_ell(fx - 6.0f, 103.0f + foot_lift, 11.0f, 5.0f, colors::kWhite, 0.55f);
    }

    // Oreilles / casques.
    for (float side : {-1.0f, 1.0f}) {
        const float ex = side * 96.0f;
        fill_ell(ex, 6.0f, 24.0f, 24.0f, kOutline, 1.0f);
        fill_ell(ex, 6.0f, 21.0f, 21.0f, colors::rgb(0xC9DCFB), 1.0f);
        glow(ex, 6.0f, 30.0f, accent, 0.16f);
        stroke_ell(ex, 6.0f, 9.0f, 9.0f, 3.0f, accent, 0.95f);
        fill_ell(ex, 6.0f, 3.6f, 3.6f, accent, 0.95f);
    }

    // Bras (avant le corps pour les epaules).
    auto draw_arm = [&](float sx, float sy, float ex, float ey, float hx, float hy) {
        line_l(sx, sy, ex, ey, 21.0f, kOutline, 1.0f);
        line_l(sx, sy, ex, ey, 15.0f, kShell, 1.0f);
        line_l(ex, ey, hx, hy, 21.0f, kOutline, 1.0f);
        line_l(ex, ey, hx, hy, 15.0f, kShell, 1.0f);
        fill_ell(ex, ey, 10.5f, 10.5f, kOutline, 1.0f);
        fill_ell(ex, ey, 8.0f, 8.0f, kShell, 1.0f);
        fill_ell(hx, hy, 16.0f, 16.0f, kOutline, 1.0f);
        fill_ell(hx, hy, 13.0f, 13.0f, kShell, 1.0f);
        fill_ell(hx, hy, 5.2f, 5.2f, accent, 0.85f);
    };

    if (mood == MascotMood::Waving) {
        const float wave = std::sin(t * 9.0f) * 11.0f;
        draw_arm(-85.0f, 38.0f, -114.0f, 70.0f, -110.0f, 94.0f);
        draw_arm(85.0f, 34.0f, 126.0f, 8.0f + wave * 0.3f, 110.0f, -38.0f + wave);
        // Traces de salut.
        for (int i = 0; i < 2; ++i) {
            const float off = 20.0f + static_cast<float>(i) * 12.0f;
            arc_l(128.0f + static_cast<float>(i) * 5.0f, -42.0f, off, 2.6f, 285.0f, 355.0f, colors::kCyanSoft,
                  0.55f - 0.16f * static_cast<float>(i));
        }
    } else if (mood == MascotMood::Happy) {
        const float lift = std::sin(t * 5.0f) * 5.0f;
        draw_arm(-85.0f, 34.0f, -124.0f, 10.0f + lift, -118.0f, -30.0f + lift);
        draw_arm(85.0f, 34.0f, 124.0f, 10.0f + lift, 118.0f, -30.0f + lift);
    } else if (mood == MascotMood::Thinking) {
        draw_arm(-85.0f, 38.0f, -112.0f, 72.0f, -106.0f, 94.0f);
        const float tap = std::sin(t * 3.4f) * 4.0f;
        draw_arm(85.0f, 36.0f, 116.0f, 62.0f, 54.0f, 14.0f + tap);
    } else if (mood == MascotMood::Sad) {
        draw_arm(-85.0f, 40.0f, -112.0f, 78.0f, -104.0f, 104.0f);
        draw_arm(85.0f, 40.0f, 112.0f, 78.0f, 104.0f, 104.0f);
    } else {
        const float sway = std::sin(t * 1.65f + 0.8f) * 3.0f;
        draw_arm(-85.0f, 38.0f, -113.0f, 68.0f, -108.0f + sway, 92.0f);
        draw_arm(85.0f, 38.0f, 113.0f, 68.0f, 108.0f - sway, 92.0f);
    }

    // Corps coque perlee.
    rr(0.0f, 14.0f, 196.0f, 184.0f, 88.0f, kOutline, 1.0f);
    rr_grad(0.0f, 14.0f, 188.0f, 176.0f, 84.0f, kShellTop, kShellBottom, 1.0f);
    stroke_rr(0.0f, 14.0f, 188.0f, 176.0f, 84.0f, 2.0f, colors::kCyan, 0.38f);
    fill_ell(-30.0f, -26.0f, 50.0f, 34.0f, colors::kWhite, 0.50f);
    fill_ell(42.0f, 68.0f, 34.0f, 20.0f, colors::rgb(0x8FB8EF), 0.30f);
    fill_ell(-54.0f, 42.0f, 20.0f, 12.0f, accent, 0.12f);

    // Embleme de poitrine : petite orbite.
    stroke_ell(0.0f, 74.0f, 19.0f, 7.5f, 2.2f, accent, 0.80f);
    fill_ell(0.0f, 74.0f, 5.0f, 5.0f, accent, 0.95f);
    fill_ell(16.0f, 70.0f, 2.8f, 2.8f, colors::kViolet, 0.95f);

    // Visiere.
    rr(0.0f, -7.0f, 143.0f, 93.0f, 43.0f, kOutline, 1.0f);
    rr_grad(0.0f, -7.0f, 136.0f, 86.0f, 40.0f, kVisorTop, kVisorBottom, 1.0f);
    stroke_rr(0.0f, -7.0f, 136.0f, 86.0f, 40.0f, 1.4f, accent, 0.35f);
    // Reflet de verre.
    line_l(-44.0f, -32.0f, -24.0f, -45.0f, 5.0f, colors::kWhite, 0.20f);
    fill_ell(-48.0f, -28.0f, 3.2f, 3.2f, colors::kWhite, 0.40f);
    line_l(42.0f, 28.0f, 52.0f, 20.0f, 3.0f, colors::kWhite, 0.10f);

    // Yeux.
    const bool blinking = (st.now_ms % 4300ull) > 4000ull && mood != MascotMood::Thinking;
    const float eye_y = -10.0f;
    auto eye_glow = [&](float ex, float ey) { glow(ex, ey, 28.0f, accent, 0.28f); };

    if (mood == MascotMood::Happy || mood == MascotMood::Waving) {
        for (float side : {-1.0f, 1.0f}) {
            const float ex = side * 30.0f;
            eye_glow(ex, eye_y + 2.0f);
            arc_l(ex, eye_y + 6.0f, 12.0f, 4.8f, 200.0f, 340.0f, accent, 1.0f);
        }
    } else if (blinking) {
        for (float side : {-1.0f, 1.0f}) {
            const float ex = side * 30.0f;
            rr(ex, eye_y + 3.0f, 21.0f, 5.5f, 2.8f, accent, 0.95f);
        }
    } else if (mood == MascotMood::Thinking) {
        const float look_x = std::sin(t * 2.2f) * 6.0f;
        const float look_y = -5.0f;
        for (float side : {-1.0f, 1.0f}) {
            const float ex = side * 30.0f + look_x;
            eye_glow(ex, eye_y + look_y);
            rr(ex, eye_y + look_y, 17.0f, 27.0f, 8.5f, accent, 1.0f);
            fill_ell(ex - 4.0f, eye_y + look_y - 7.0f, 3.6f, 4.4f, colors::kWhite, 0.92f);
        }
    } else if (mood == MascotMood::Sad) {
        for (float side : {-1.0f, 1.0f}) {
            const float ex = side * 30.0f;
            const float ey = eye_y + 6.0f;
            eye_glow(ex, ey);
            rr(ex, ey, 16.0f, 21.0f, 8.0f, accent, 0.92f);
            fill_ell(ex - 3.5f, ey - 5.0f, 3.0f, 3.6f, colors::kWhite, 0.80f);
        }
        line_l(-46.0f, -32.0f, -20.0f, -26.0f, 3.6f, accent, 0.75f);
        line_l(46.0f, -32.0f, 20.0f, -26.0f, 3.6f, accent, 0.75f);
    } else {
        for (float side : {-1.0f, 1.0f}) {
            const float ex = side * 30.0f;
            eye_glow(ex, eye_y);
            rr(ex, eye_y, 17.0f, 28.0f, 8.5f, accent, 1.0f);
            fill_ell(ex - 4.0f, eye_y - 7.0f, 3.8f, 4.8f, colors::kWhite, 0.95f);
        }
    }

    // Joues roses.
    const float blush = (mood == MascotMood::Happy || mood == MascotMood::Waving) ? 0.52f : 0.34f;
    fill_ell(-52.0f, 24.0f, 12.0f, 7.0f, colors::kPink, blush);
    fill_ell(52.0f, 24.0f, 12.0f, 7.0f, colors::kPink, blush);

    // Bouche.
    if (mood == MascotMood::Happy || mood == MascotMood::Waving) {
        fill_ell(0.0f, 27.0f, 13.0f, 9.5f, accent, 0.92f);
        fill_ell(0.0f, 30.5f, 7.5f, 4.6f, colors::kPink, 0.72f);
    } else if (mood == MascotMood::Thinking) {
        fill_ell(4.0f, 25.0f, 4.6f, 4.6f, accent, 0.90f);
    } else if (mood == MascotMood::Sad) {
        arc_l(0.0f, 34.0f, 13.0f, 3.6f, 200.0f, 340.0f, accent, 0.90f);
    } else {
        arc_l(0.0f, 20.0f, 15.0f, 3.8f, 25.0f, 155.0f, accent, 0.95f);
    }

    // Antenne.
    const float sway = std::sin(t * 1.3f) * 4.5f + (mood == MascotMood::Waving ? std::sin(t * 8.0f) * 3.0f : 0.0f);
    line_l(0.0f, -74.0f, sway, -118.0f, 8.0f, kOutline, 1.0f);
    line_l(0.0f, -74.0f, sway, -118.0f, 4.4f, colors::rgb(0xA9C2EA), 1.0f);
    const float pulse = 0.80f + 0.20f * std::sin(t * 3.2f);
    glow(sway, -124.0f, 34.0f * pulse, accent, 0.42f);
    fill_ell(sway, -124.0f, 13.0f, 13.0f, kOutline, 1.0f);
    fill_ell(sway, -124.0f, 10.5f, 10.5f, accent, 0.98f);
    fill_ell(sway - 3.5f, -127.5f, 3.6f, 3.6f, colors::kWhite, 0.90f);
    if (mood == MascotMood::Thinking) {
        const float a = t * 4.2f;
        const float ox = sway + std::cos(a) * 24.0f;
        const float oy = -124.0f + std::sin(a) * 9.0f;
        fill_ell(ox, oy, 4.2f, 4.2f, colors::kCyanSoft, 0.95f);
    }

    // Etincelles decoratives.
    if (st.sparkle || mood == MascotMood::Happy || mood == MascotMood::Waving) {
        const float tw = 0.65f + 0.35f * std::sin(t * 4.0f);
        ui::draw_sparkle(c, X(-136.0f), Y(-96.0f), 9.0f * s, colors::kCyanSoft, 0.75f * tw);
        ui::draw_sparkle(c, X(134.0f), Y(-108.0f), 7.0f * s, colors::kAmber, 0.70f * tw);
        ui::draw_sparkle(c, X(142.0f), Y(-34.0f), 5.5f * s, colors::kPink, 0.65f * (1.1f - tw));
    }
}

}  // namespace apollon
