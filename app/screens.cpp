// Rendu complet de l'interface Apollon (couche de base mise en cache + couche dynamique animee).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "app/app.hpp"
#include "app/mascot.hpp"
#include "app/tables.hpp"
#include "app/ui.hpp"
#include "core/json.hpp"
#include "core/text.hpp"
#include "core/trace.hpp"
#include "core/version.hpp"

namespace apollon {

namespace {

constexpr int kW = Canvas::kWidth;
constexpr int kH = Canvas::kHeight;
constexpr float kPi = 3.14159265358979323846f;

uint32_t outcome_color(const std::string& outcome) {
    if (outcome == "ok") {
        return colors::kGreen;
    }
    if (outcome == "auth_required" || outcome == "auth_failed") {
        return colors::kAmber;
    }
    return colors::kRed;
}

ui::Icon outcome_icon(const std::string& outcome) {
    if (outcome == "ok") {
        return ui::Icon::Check;
    }
    if (outcome == "auth_required" || outcome == "auth_failed") {
        return ui::Icon::Key;
    }
    if (outcome == "internal_error") {
        return ui::Icon::Clock;
    }
    if (outcome == "network_error") {
        return ui::Icon::Globe;
    }
    return ui::Icon::Alert;
}

void draw_card_shell(Canvas& c, int x, int y, int w, int h) {
    c.fill_round_rect(x, y, w, h, 24, colors::kPanelLight, 0.50f);
    c.stroke_round_rect(x, y, w, h, 24, 1.4f, colors::kBorder, 0.70f);
}

void draw_icon_badge(Canvas& c, float cx, float cy, float r, ui::Icon icon, uint32_t accent) {
    c.fill_circle(cx, cy, r, accent, 0.14f);
    c.stroke_circle(cx, cy, r, 1.4f, accent, 0.45f);
    ui::draw_icon(c, icon, cx, cy, r * 1.02f, accent, 0.98f);
}

}  // namespace

// ---------------------------------------------------------------- couche de base

void App::base_mascot_panel(Canvas& c) {
    const int x = 1200;
    const int y = 108;
    const int w = 656;
    const int h = 824;
    ui::draw_glass_panel(c, x, y, w, h, 32, true);

    // En-tete.
    c.radial_glow(static_cast<float>(x + 56), static_cast<float>(y + 50), 36.0f, colors::kGreen, 0.28f);
    c.fill_circle(static_cast<float>(x + 56), static_cast<float>(y + 50), 5.5f, colors::kGreen, 1.0f);
    c.text(x + 72, y + 34, t(Str::MascotName), colors::kCyan, 23, FontFace::Display);
    c.text(x + w - 42, y + 42, t(Str::MascotTag), colors::kMuted, 12, FontFace::Display, TextAlign::Right, 0.95f);

    // Orbites decoratives derriere la mascotte.
    const float mx = static_cast<float>(x + w / 2);
    c.ring_arc(mx, 496.0f, 172.0f, 1.5f, 205.0f, 335.0f, colors::kCyan, 0.11f);
    c.ring_arc(mx, 496.0f, 212.0f, 1.3f, 15.0f, 115.0f, colors::kViolet, 0.09f);
    c.fill_circle(mx + 170.0f, 430.0f, 3.0f, colors::kCyanSoft, 0.75f);
    c.fill_circle(mx - 190.0f, 556.0f, 2.4f, colors::kViolet, 0.65f);
    c.fill_circle(mx + 132.0f, 598.0f, 2.0f, colors::kBlue, 0.65f);

    // Bulle de dialogue (fond).
    const int bx = x + 36;
    const int bw = w - 72;
    const int by = y + h - 236;
    const int bh = 148;
    c.fill_circle(mx, static_cast<float>(by - 16), 8.5f, colors::rgb(0x132242), 0.96f);
    c.fill_circle(mx, static_cast<float>(by - 28), 5.0f, colors::rgb(0x132242), 0.96f);
    c.stroke_circle(mx, static_cast<float>(by - 16), 8.5f, 1.4f, colors::kCyan, 0.35f);
    c.stroke_circle(mx, static_cast<float>(by - 28), 5.0f, 1.2f, colors::kCyan, 0.30f);
    c.fill_round_rect(bx + 4, by + 8, bw, bh, 28, colors::kBlack, 0.24f);
    c.fill_round_rect_grad(bx, by, bw, bh, 28, colors::rgb(0x18294B), colors::rgb(0x0C1730), 0.95f);
    c.stroke_round_rect(bx, by, bw, bh, 28, 1.6f, colors::kCyan, 0.45f);
    c.fill_round_rect(bx + 16, by + 24, 4, 52, 2, colors::kCyan, 0.80f);

    // Aide Triangle.
    const int hy = y + h - 50;
    const std::string hint = t(Str::HintTriangle);
    const int tw = c.text_width(hint, 18);
    const int total = tw + 26;
    const int hx = x + (w - total) / 2;
    ui::draw_pad_glyph(c, ui::PadGlyph::Triangle, static_cast<float>(hx + 9), static_cast<float>(hy + 10), 10.0f,
                       colors::kCyanSoft, 0.9f);
    c.text(hx + 26, hy, hint, colors::kMuted, 18);
}

void App::base_home(Canvas& c) {
    trace::mark("home:wallpaper:begin");
    ui::draw_wallpaper(c);
    trace::mark("home:wallpaper:done");
    ui::draw_glass_panel(c, 64, 108, 1110, 824, 32, false);
    trace::mark("home:panel:done");

    // Decor orbital du panneau principal.
    c.ring_arc(1104.0f, 348.0f, 232.0f, 1.5f, 195.0f, 332.0f, colors::kCyan, 0.08f);
    c.ring_arc(1104.0f, 348.0f, 182.0f, 1.3f, 208.0f, 325.0f, colors::kBlue, 0.09f);
    c.fill_circle(1086.0f, 182.0f, 3.2f, colors::kCyanSoft, 0.7f);
    c.fill_circle(1160.0f, 252.0f, 2.2f, colors::kBlue, 0.6f);

    // Eyebrow + titre + sous-titre.
    c.radial_glow(126.0f, 158.0f, 22.0f, colors::kCyan, 0.35f);
    c.fill_circle(126.0f, 158.0f, 4.5f, colors::kCyan, 1.0f);
    c.text(144, 146, t(Str::HomeEyebrow), colors::kCyanSoft, 15, FontFace::Display);
    c.text(116, 180, t(Str::HomeTitle), colors::kText, 60, FontFace::Body);
    c.fill_round_rect(116, 250, 96, 4, 2, colors::kCyan, 0.85f);
    auto sub = ui::wrap_px(c, t(Str::HomeSubtitle), 985, 24, FontFace::Body, 2);
    for (std::size_t i = 0; i < sub.size(); ++i) {
        c.text(116, 270 + static_cast<int>(i) * 32, sub[i], colors::kMuted, 24);
    }

    trace::mark("home:title:done");

    // Trois cartes d'etat.
    auto status_card = [&](int x, int w, ui::Icon icon, uint32_t accent, const std::string& label,
                           const std::string& value, uint32_t vcolor, const std::string& subline, uint32_t scolor) {
        c.fill_round_rect(x, 352, w, 124, 24, colors::kPanelLight, 0.50f);
        c.stroke_round_rect(x, 352, w, 124, 24, 1.4f, colors::kBorder, 0.70f);
        draw_icon_badge(c, static_cast<float>(x + 42), 394.0f, 22.0f, icon, accent);
        c.text(x + 78, 368, label, colors::kMuted, 12, FontFace::Display);
        c.text(x + 78, 386, value, vcolor, 25, FontFace::Body);
        c.text(x + 78, 424, subline, scolor, 17, FontFace::Body);
    };
    const bool ready = start_error_.empty();
    status_card(116, 322, ui::Icon::Bolt, ready ? colors::kGreen : colors::kRed, t(Str::CardConnection),
                ready ? t(Str::CardConnectionReady) : t(Str::CardConnectionOff), ready ? colors::kGreen : colors::kRed,
                key_present_ ? t(Str::KeyPresentSub) : t(Str::KeyAbsentSub),
                key_present_ ? colors::kGreen : colors::kAmber);
    const std::string base_short = store_.base_dir().empty() ? std::string("--") : shorten(store_.base_dir(), 25);
    status_card(456, 322, ui::Icon::Database, store_.ready() ? colors::kCyan : colors::kRed, t(Str::CardStorage),
                store_.ready() ? t(Str::CardStorageOk) : t(Str::CardStorageBad),
                store_.ready() ? colors::kText : colors::kRed, base_short,
                store_.used_fallback() ? colors::kAmber : colors::kMuted);
    status_card(796, 322, ui::Icon::Clock, colors::kViolet, t(Str::CardSession),
                strprintf(t(Str::CardSessionValue), store_.boot_count()), colors::kText,
                strprintf(t(Str::CardSessionSub),
                          store_.boot_id().empty() ? "--" : shorten(store_.boot_id(), 12).c_str()),
                colors::kMuted);

    // Bandeau dernier test ou alerte stockage.
    if (!start_error_.empty()) {
        c.fill_round_rect(116, 500, 1006, 78, 22, colors::rgb(0x3A1D28), 0.78f);
        c.stroke_round_rect(116, 500, 1006, 78, 22, 1.5f, colors::kRed, 0.65f);
        ui::draw_icon(c, ui::Icon::Alert, 158.0f, 539.0f, 26.0f, colors::kRed, 0.95f);
        c.text(186, 527, t(Str::HomeStartError), colors::kAmber, 21, FontFace::Body);
    } else {
        c.fill_round_rect(116, 500, 1006, 78, 22, colors::rgb(0x0C1830), 0.72f);
        c.stroke_round_rect(116, 500, 1006, 78, 22, 1.4f, colors::kBorder, 0.62f);
        const uint32_t accent = has_last_https_ ? outcome_color(last_https_.outcome) : colors::kCyan;
        c.radial_glow(152.0f, 539.0f, 26.0f, accent, 0.28f);
        c.fill_circle(152.0f, 539.0f, 5.5f, accent, 0.98f);
        c.text(176, 511, t(Str::LastTestTitle), colors::kMuted, 12, FontFace::Display);
        c.text(176, 532, last_test_summary(), colors::kText, 21, FontFace::Body);
    }

    trace::mark("home:cards:done");

    // Bouton principal : ecrire a l'assistant IA.
    const bool enabled = start_error_.empty();
    const int by = 610;
    const int bh = 96;
    if (enabled) {
        c.fill_round_rect(110, by + 2, 416, bh + 6, 32, colors::kCyan, 0.10f);
        c.stroke_round_rect(110, by + 2, 416, bh + 6, 32, 5.0f, colors::kCyan, 0.10f);
        c.fill_round_rect_grad(116, by, 404, bh, 28, colors::rgb(0x67E8F9), colors::rgb(0x25B5EC), 0.98f);
        c.stroke_round_rect(116, by, 404, bh, 28, 1.6f, colors::kWhite, 0.35f);
        c.line(148.0f, static_cast<float>(by + 3), 488.0f, static_cast<float>(by + 3), 1.4f, colors::kWhite, 0.32f);
        c.text(318, by + 33, t(Str::PrimaryChat), colors::kInk, 26, FontFace::Body, TextAlign::Center);
    } else {
        c.fill_round_rect_grad(116, by, 404, bh, 28, colors::rgb(0x17253F), colors::rgb(0x0F1A30), 0.86f);
        c.stroke_round_rect(116, by, 404, bh, 28, 1.5f, colors::kBorder, 0.70f);
        c.text(318, by + 33, t(Str::PrimaryChat), colors::kDim, 26, FontFace::Body, TextAlign::Center);
    }

    // Raccourcis Tester / Reglages / Activite / Systeme.
    struct Shortcut {
        int x;
        ui::Icon icon;
        uint32_t accent;
        Str label;
    };
    const Shortcut shortcuts[4] = {
        {534, ui::Icon::Bolt, colors::kGreen, Str::QuickTest},
        {684, ui::Icon::Settings, colors::kCyanSoft, Str::QuickSettings},
        {834, ui::Icon::Activity, colors::kBlue, Str::QuickActivity},
        {984, ui::Icon::Terminal, colors::kViolet, Str::QuickSystem},
    };
    for (const Shortcut& s : shortcuts) {
        c.fill_round_rect_grad(s.x, by, 138, bh, 22, colors::rgb(0x172945), colors::rgb(0x0D1A31), 0.86f);
        c.stroke_round_rect(s.x, by, 138, bh, 22, 1.4f, colors::kBorder, 0.72f);
        ui::draw_icon(c, s.icon, static_cast<float>(s.x + 26), static_cast<float>(by + 28), 22.0f, s.accent, 0.95f);
        c.line(static_cast<float>(s.x + 110), static_cast<float>(by + 24), static_cast<float>(s.x + 118),
               static_cast<float>(by + 32), 2.2f, s.accent, 0.60f);
        c.line(static_cast<float>(s.x + 118), static_cast<float>(by + 32), static_cast<float>(s.x + 110),
               static_cast<float>(by + 40), 2.2f, s.accent, 0.60f);
        c.text(s.x + 14, by + 55, t(s.label), colors::kText, 18, FontFace::Body);
    }

    trace::mark("home:actions:done");

    // Separateur + aide Rond.
    c.fill_rect_alpha(116, 726, 1006, 1, colors::kBorder, 0.50f);
    ui::draw_pad_glyph(c, ui::PadGlyph::Circle, 128.0f, 894.0f, 11.0f, colors::kRed, 0.9f);
    c.text(150, 883, t(Str::HintQuit), colors::kMuted, 18, FontFace::Body);

    trace::mark("home:mascotpanel:begin");
    base_mascot_panel(c);
    trace::mark("home:mascotpanel:done");
    trace::mark("home:dock:begin");
    ui::draw_dock(c, lang_, ui::kDockAssistant);
    trace::mark("home:dock:done");
    trace::mark("home:topbar:begin");
    ui::draw_top_bar(c, lang_, base_minute_, tls_debug_);
    trace::mark("home:topbar:done");
    trace::mark("home:done");
}

void App::base_settings(Canvas& c) {
    ui::draw_wallpaper(c);
    ui::draw_glass_panel(c, 64, 108, 1110, 824, 32, false);

    c.radial_glow(126.0f, 154.0f, 22.0f, colors::kCyan, 0.32f);
    c.fill_circle(126.0f, 154.0f, 4.5f, colors::kCyan, 1.0f);
    c.text(144, 142, t(Str::SettingsEyebrow), colors::kCyanSoft, 15, FontFace::Display);
    c.text(116, 172, t(Str::SettingsTitle), colors::kText, 54, FontFace::Body);
    auto sub = ui::wrap_px(c, t(Str::SettingsSubtitle), 980, 22, FontFace::Body, 2);
    for (std::size_t i = 0; i < sub.size(); ++i) {
        c.text(116, 238 + static_cast<int>(i) * 29, sub[i], colors::kMuted, 22);
    }

    // Section langue.
    c.text(116, 302, t(Str::SecLanguage), colors::kCyanSoft, 14, FontFace::Display);
    c.text(116, 326, t(Str::SecLanguageHelp), colors::kMuted, 17, FontFace::Body);
    const Lang langs[3] = {Lang::Fr, Lang::En, Lang::Es};
    const uint32_t lang_accents[3] = {colors::kCyan, colors::kBlue, colors::kAmber};
    const char* codes[3] = {"FR", "EN", "ES"};
    for (int i = 0; i < 3; ++i) {
        const int x = 116 + i * 334;
        const bool selected = static_cast<int>(lang_) == i;
        const uint32_t accent = lang_accents[i];
        c.fill_round_rect_grad(x, 360, 318, 112, 22, selected ? colors::rgb(0x1E3B59) : colors::rgb(0x13223E),
                               selected ? colors::rgb(0x10243D) : colors::rgb(0x0C1730), 0.90f);
        c.stroke_round_rect(x, 360, 318, 112, 22, selected ? 2.0f : 1.4f, selected ? accent : colors::kBorder,
                            selected ? 0.90f : 0.70f);
        c.fill_circle(static_cast<float>(x + 54), 416.0f, 30.0f, accent, selected ? 0.22f : 0.12f);
        c.stroke_circle(static_cast<float>(x + 54), 416.0f, 30.0f, selected ? 2.2f : 1.5f, accent,
                        selected ? 0.95f : 0.55f);
        c.text(x + 54, 404, codes[i], selected ? colors::kText : colors::kMuted, 20, FontFace::Display,
               TextAlign::Center);
        c.text(x + 100, 386, lang_native_name(langs[i]), selected ? colors::kText : colors::kMuted, 24, FontFace::Body);
        c.text(x + 100, 422, lang_subtitle(lang_, langs[i]), colors::kMuted, 16, FontFace::Body);
        c.stroke_circle(static_cast<float>(x + 286), 388.0f, 10.0f, 1.6f, selected ? accent : colors::kBorder, 0.85f);
        if (selected) {
            c.fill_circle(static_cast<float>(x + 286), 388.0f, 9.0f, accent, 0.95f);
            c.line(static_cast<float>(x + 281), 388.0f, static_cast<float>(x + 285), 392.0f, 2.2f, colors::kInk, 1.0f);
            c.line(static_cast<float>(x + 285), 392.0f, static_cast<float>(x + 292), 383.0f, 2.2f, colors::kInk, 1.0f);
        }
    }

    // Section cle API.
    c.text(116, 500, t(Str::SecApiKey), colors::kCyanSoft, 14, FontFace::Display);
    c.fill_round_rect(116, 528, 1006, 108, 24, colors::kPanelLight, 0.50f);
    c.stroke_round_rect(116, 528, 1006, 108, 24, 1.4f, colors::kBorder, 0.70f);
    const uint32_t kaccent = key_present_ ? colors::kGreen : colors::kAmber;
    draw_icon_badge(c, 162.0f, 582.0f, 28.0f, ui::Icon::Key, kaccent);
    c.text(208, 550, key_present_ ? t(Str::KeyStatusSaved) : t(Str::KeyStatusEmpty), colors::kText, 24,
           FontFace::Body);
    c.text(208, 588, key_present_ ? t(Str::KeyHelpSaved) : t(Str::KeyHelpEmpty), colors::kMuted, 17, FontFace::Body);
    ui::draw_icon(c, ui::Icon::Lock, 1082.0f, 582.0f, 24.0f, kaccent, 0.55f);

    // Boutons modifier / supprimer.
    const int btn_y = 664;
    const int btn_h = 86;
    c.fill_round_rect_grad(116, btn_y, 330, btn_h, 24, colors::rgb(0x1B3A57), colors::rgb(0x112640), 0.95f);
    c.stroke_round_rect(116, btn_y, 330, btn_h, 24, 1.6f, colors::kCyan, 0.55f);
    ui::draw_icon(c, ui::Icon::Edit, 152.0f, static_cast<float>(btn_y + 43), 22.0f, colors::kCyanSoft, 0.95f);
    c.text(180, btn_y + 30, t(Str::BtnEditKey), colors::kText, 22, FontFace::Body);

    const bool can_delete = key_present_;
    c.fill_round_rect_grad(462, btn_y, 330, btn_h, 24, can_delete ? colors::rgb(0x3A1E2C) : colors::rgb(0x14213A),
                           can_delete ? colors::rgb(0x261322) : colors::rgb(0x0E182E), 0.95f);
    c.stroke_round_rect(462, btn_y, 330, btn_h, 24, 1.6f, can_delete ? colors::kRed : colors::kBorder,
                        can_delete ? 0.60f : 0.55f);
    ui::draw_icon(c, ui::Icon::Trash, 498.0f, static_cast<float>(btn_y + 43), 22.0f,
                  can_delete ? colors::kRed : colors::kDim, can_delete ? 0.95f : 0.6f);
    c.text(526, btn_y + 30, t(Str::BtnDeleteKey), can_delete ? colors::rgb(0xFFD5DC) : colors::kDim, 22,
           FontFace::Body);
    if (!can_delete) {
        c.text(468, btn_y + 94, t(Str::KeyDeleteDisabled), colors::kDim, 16, FontFace::Body);
    }

    // Petit rappel du fichier.
    c.fill_round_rect(812, 680, 310, 54, 27, colors::rgb(0x0D1A31), 0.75f);
    c.stroke_round_rect(812, 680, 310, 54, 27, 1.4f, colors::kBorder, 0.65f);
    ui::draw_icon(c, ui::Icon::Lock, 842.0f, 707.0f, 18.0f, colors::kGreen, 0.8f);
    c.text(866, 696, "groq_key.txt - 0600", colors::kMuted, 17, FontFace::Body);

    // Pied de panneau.
    c.fill_rect_alpha(116, 778, 1006, 1, colors::kBorder, 0.50f);
    ui::draw_icon(c, ui::Icon::Shield, 128.0f, 804.0f, 18.0f, colors::kGreen, 0.85f);
    c.text(146, 794, t(Str::SettingsFooterSecurity), colors::kMuted, 17, FontFace::Body);
    c.text(116, 824, t(Str::SettingsHints), colors::kDim, 17, FontFace::Body);
    ui::draw_pad_glyph(c, ui::PadGlyph::Circle, 128.0f, 868.0f, 11.0f, colors::kRed, 0.9f);
    c.text(150, 857, t(Str::HintBackHome), colors::kMuted, 18, FontFace::Body);

    base_mascot_panel(c);
    ui::draw_dock(c, lang_, ui::kDockSettings);
    ui::draw_top_bar(c, lang_, base_minute_, tls_debug_);
}

void App::base_key_editor(Canvas& c) {
    ui::draw_wallpaper(c);
    c.fill_rect_alpha(0, 0, kW, kH, colors::kBgDeep, 0.74f);
    ui::draw_glass_panel(c, 260, 96, 1400, 888, 36, false);

    c.fill_circle(332.0f, 146.0f, 4.5f, colors::kCyan, 1.0f);
    c.text(350, 134, t(Str::KeyEyebrow), colors::kCyanSoft, 14, FontFace::Display);
    c.text(324, 160, t(Str::KeyTitle), colors::kText, 46, FontFace::Body);
    auto sub = ui::wrap_px(c, t(Str::KeySubtitle), 1240, 20, FontFace::Body, 2);
    for (std::size_t i = 0; i < sub.size(); ++i) {
        c.text(324, 222 + static_cast<int>(i) * 26, sub[i], colors::kMuted, 20);
    }

    // Champ de saisie masque.
    c.fill_round_rect(324, 286, 1272, 108, 26, colors::rgb(0x071328), 0.94f);
    c.stroke_round_rect(324, 286, 1272, 108, 26, 1.8f, colors::kCyan, 0.55f);
    draw_icon_badge(c, 376.0f, 342.0f, 26.0f, ui::Icon::Key, colors::kCyan);
    c.text(418, 304, t(Str::KeyMaskedLabel), colors::kMuted, 12, FontFace::Display);
    c.line(418.0f, 376.0f, 1556.0f, 376.0f, 1.0f, colors::kBorder, 0.45f);

    // Trois rangees de 10 touches.
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 10; ++col) {
            const int x = 395 + col * 114;
            const int y = 420 + row * 80;
            c.fill_round_rect_grad(x, y, 104, 66, 16, colors::rgb(0x1B2E4F), colors::rgb(0x101D35), 0.95f);
            c.stroke_round_rect(x, y, 104, 66, 16, 1.4f, colors::kBorder, 0.75f);
            c.line(static_cast<float>(x + 18), static_cast<float>(y + 3), static_cast<float>(x + 86),
                   static_cast<float>(y + 3), 1.2f, colors::kWhite, 0.10f);
            c.text(x + 52, y + 17, kKeyboardRows[kb_layout_][row][col], colors::kText, 27, FontFace::Body,
                   TextAlign::Center);
        }
    }

    // Rangee d'actions : mode, effacer, annuler, enregistrer.
    const int ay = 678;
    const int ah = 74;
    const int ax[4] = {426, 642, 898, 1154};
    const int aw[4] = {200, 240, 240, 340};
    for (int i = 0; i < 4; ++i) {
        if (i == 3) {
            c.fill_round_rect(ax[i] - 6, ay - 6, aw[i] + 12, ah + 12, 30, colors::kCyan, 0.10f);
            c.fill_round_rect_grad(ax[i], ay, aw[i], ah, 24, colors::rgb(0x67E8F9), colors::rgb(0x25B5EC), 0.98f);
            c.stroke_round_rect(ax[i], ay, aw[i], ah, 24, 1.6f, colors::kWhite, 0.35f);
        } else {
            c.fill_round_rect_grad(ax[i], ay, aw[i], ah, 24, colors::rgb(0x1A2C4A), colors::rgb(0x101D35), 0.94f);
            c.stroke_round_rect(ax[i], ay, aw[i], ah, 24, 1.5f, i == 2 ? colors::kAmber : colors::kBorder,
                                i == 2 ? 0.45f : 0.75f);
        }
    }
    struct ActionLabel {
        int col;
        const char* text;
        uint32_t color;
        int size;
        FontFace face;
    };
    // Le bouton de mode annonce le mode suivant : minuscules -> ABC -> 123 -> abc.
    const Str next_layout = keyboard_layout_button_label(kb_layout_);
    const ActionLabel labels[4] = {
        {0, t(next_layout), colors::kText, 22, FontFace::Display},
        {1, t(Str::KbBackspace), colors::kText, 22, FontFace::Body},
        {2, t(Str::KbCancel), colors::kText, 22, FontFace::Body},
        {3, t(Str::KbSave), colors::kInk, 23, FontFace::Body},
    };
    for (const ActionLabel& l : labels) {
        const int cx = ax[l.col] + aw[l.col] / 2;
        const int ty = ay + (ah - l.size) / 2 - 2;
        c.text(cx, ty, l.text, l.color, l.size, l.face, TextAlign::Center);
    }

    c.text(960, 790, t(Str::KeyHints), colors::kMuted, 18, FontFace::Body, TextAlign::Center);
    c.text(960, 822, t(Str::KeyUsbHint), colors::kCyanSoft, 17, FontFace::Body, TextAlign::Center);
    c.text(960, 862, "groq_key.txt - 0600", colors::kDim, 15, FontFace::Body, TextAlign::Center);
}

void App::base_chat(Canvas& c) {
    ui::draw_wallpaper(c);
    ui::draw_glass_panel(c, 64, 108, 1792, 824, 32, false);

    c.radial_glow(126.0f, 152.0f, 22.0f, colors::kCyan, 0.32f);
    c.fill_circle(126.0f, 152.0f, 4.5f, colors::kCyan, 1.0f);
    c.text(144, 140, t(Str::ChatEyebrow), colors::kCyanSoft, 15, FontFace::Display);
    c.text(116, 164, t(Str::ChatTitle), colors::kText, 46, FontFace::Body);

    // Pastille du modele actif (config.json, sinon modele par defaut).
    const std::string model = store_.default_model();
    c.fill_round_rect(1416, 148, 400, 46, 23, colors::rgb(0x0D1A31), 0.85f);
    c.stroke_round_rect(1416, 148, 400, 46, 23, 1.4f, colors::kBorder, 0.80f);
    ui::draw_icon(c, ui::Icon::Cpu, 1444.0f, 171.0f, 18.0f, colors::kCyanSoft, 0.9f);
    c.text(1466, 160, shorten(model, 36), colors::kText, 17, FontFace::Body);

    // Conversation.
    c.fill_round_rect(chatui::kConvX, chatui::kConvY, chatui::kConvW, chatui::kConvH, 24, colors::rgb(0x071328), 0.92f);
    c.stroke_round_rect(chatui::kConvX, chatui::kConvY, chatui::kConvW, chatui::kConvH, 24, 1.6f, colors::kCyan, 0.38f);

    // Champ de saisie.
    c.fill_round_rect(chatui::kDraftX, chatui::kDraftY, chatui::kDraftW, chatui::kDraftH, 22, colors::rgb(0x071328), 0.94f);
    c.stroke_round_rect(chatui::kDraftX, chatui::kDraftY, chatui::kDraftW, chatui::kDraftH, 22, 1.8f, colors::kCyan, 0.55f);
    c.fill_round_rect(chatui::kDraftX + 16, chatui::kDraftY + 22, 4, chatui::kDraftH - 44, 2, colors::kCyan, 0.80f);
    c.text(chatui::kDraftTextX, chatui::kDraftY + 12, t(Str::ChatDraftLabel), colors::kMuted, 12, FontFace::Display);

    // Aides sous le champ de saisie.
    c.text(538, 846, t(Str::ChatHints), colors::kMuted, 15, FontFace::Body, TextAlign::Center);
    c.text(538, 872, t(Str::ChatUsbHint), colors::kCyanSoft, 15, FontFace::Body, TextAlign::Center);

    // Clavier virtuel.
    c.fill_round_rect(chatui::kKbX, chatui::kKbY, chatui::kKbW, chatui::kKbH, 24, colors::kPanelLight, 0.42f);
    c.stroke_round_rect(chatui::kKbX, chatui::kKbY, chatui::kKbW, chatui::kKbH, 24, 1.4f, colors::kBorder, 0.70f);
    c.text(chatui::kKeyX0, 250, t(Str::ChatKbLabel), colors::kMuted, 12, FontFace::Display);
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 10; ++col) {
            const int x = chatui::kKeyX0 + col * (chatui::kKeyW + chatui::kKeyGapX);
            const int y = chatui::kKeyY0 + row * (chatui::kKeyH + chatui::kKeyGapY);
            c.fill_round_rect_grad(x, y, chatui::kKeyW, chatui::kKeyH, 16, colors::rgb(0x1B2E4F),
                                   colors::rgb(0x101D35), 0.95f);
            c.stroke_round_rect(x, y, chatui::kKeyW, chatui::kKeyH, 16, 1.4f, colors::kBorder, 0.75f);
            c.line(static_cast<float>(x + 14), static_cast<float>(y + 3),
                   static_cast<float>(x + chatui::kKeyW - 14), static_cast<float>(y + 3), 1.2f, colors::kWhite, 0.10f);
            c.text(x + chatui::kKeyW / 2, y + (chatui::kKeyH - 28) / 2 - 1, kKeyboardRows[kb_layout_][row][col],
                   colors::kText, 28, FontFace::Body, TextAlign::Center);
        }
    }

    // Rangee d'actions : mode, espace, effacer, envoyer.
    for (int i = 0; i < 4; ++i) {
        const int x = chatui::kActionX[i];
        const int y = chatui::kActionY;
        const int w = chatui::kActionW[i];
        const int h = chatui::kActionH;
        if (i == 3) {
            c.fill_round_rect(x - 5, y - 5, w + 10, h + 10, 27, colors::kCyan, 0.10f);
            c.fill_round_rect_grad(x, y, w, h, 22, colors::rgb(0x67E8F9), colors::rgb(0x25B5EC), 0.98f);
            c.stroke_round_rect(x, y, w, h, 22, 1.6f, colors::kWhite, 0.35f);
        } else {
            c.fill_round_rect_grad(x, y, w, h, 22, colors::rgb(0x1A2C4A), colors::rgb(0x101D35), 0.94f);
            c.stroke_round_rect(x, y, w, h, 22, 1.5f, i == 2 ? colors::kAmber : colors::kBorder,
                                i == 2 ? 0.45f : 0.75f);
        }
    }
    struct ActionLabel {
        int col;
        const char* text;
        uint32_t color;
        int size;
        FontFace face;
    };
    // Le bouton de mode annonce le mode suivant : minuscules -> ABC -> 123 -> abc.
    const Str next_layout = keyboard_layout_button_label(kb_layout_);
    const ActionLabel labels[4] = {
        {0, t(next_layout), colors::kText, 21, FontFace::Display},
        {1, t(Str::KbSpace), colors::kText, 20, FontFace::Body},
        {2, t(Str::KbBackspace), colors::kText, 20, FontFace::Body},
        {3, t(Str::ChatSend), colors::kInk, 22, FontFace::Body},
    };
    for (const ActionLabel& l : labels) {
        const int cx = chatui::kActionX[l.col] + chatui::kActionW[l.col] / 2;
        const int ty = chatui::kActionY + (chatui::kActionH - l.size) / 2 - 2;
        c.text(cx, ty, l.text, l.color, l.size, l.face, TextAlign::Center);
    }

    ui::draw_dock(c, lang_, ui::kDockAssistant);
    ui::draw_top_bar(c, lang_, base_minute_, tls_debug_);
}

void App::base_confirm(Canvas& c) {
    base_settings(c);
    c.fill_rect_alpha(0, 0, kW, kH, colors::kBgDeep, 0.66f);
    ui::draw_glass_panel(c, 560, 330, 800, 420, 32, false);
    c.fill_circle(646.0f, 424.0f, 36.0f, colors::kRed, 0.14f);
    c.stroke_circle(646.0f, 424.0f, 36.0f, 1.8f, colors::kRed, 0.55f);
    ui::draw_icon(c, ui::Icon::Trash, 646.0f, 424.0f, 32.0f, colors::kRed, 0.98f);
    c.text(700, 398, t(Str::ConfirmTitle), colors::kText, 32, FontFace::Body);
    auto msg = ui::wrap_px(c, t(Str::ConfirmMessage), 688, 21, FontFace::Body, 3);
    for (std::size_t i = 0; i < msg.size(); ++i) {
        c.text(616, 474 + static_cast<int>(i) * 30, msg[i], colors::kMuted, 21);
    }
    c.fill_rect_alpha(616, 568, 688, 1, colors::kBorder, 0.45f);

    c.fill_round_rect_grad(616, 610, 320, 76, 24, colors::rgb(0x1A2C4A), colors::rgb(0x101D35), 0.95f);
    c.stroke_round_rect(616, 610, 320, 76, 24, 1.6f, colors::kBorder, 0.85f);
    c.text(776, 633, t(Str::ConfirmCancel), colors::kText, 23, FontFace::Body, TextAlign::Center);

    c.fill_round_rect_grad(956, 610, 348, 76, 24, colors::rgb(0x4A1E2E), colors::rgb(0x321321), 0.96f);
    c.stroke_round_rect(956, 610, 348, 76, 24, 1.8f, colors::kRed, 0.65f);
    ui::draw_icon(c, ui::Icon::Trash, 1000.0f, 648.0f, 22.0f, colors::kRed, 0.95f);
    c.text(1030, 633, t(Str::ConfirmDelete), colors::rgb(0xFFD5DC), 23, FontFace::Body);
}

void App::base_activity(Canvas& c) {
    ui::draw_wallpaper(c);
    ui::draw_glass_panel(c, 64, 108, 1792, 824, 32, false);

    c.radial_glow(126.0f, 158.0f, 22.0f, colors::kCyan, 0.32f);
    c.fill_circle(126.0f, 158.0f, 4.5f, colors::kCyan, 1.0f);
    c.text(144, 146, t(Str::ActivityEyebrow), colors::kCyanSoft, 15, FontFace::Display);
    c.text(116, 174, t(Str::ActivityTitle), colors::kText, 54, FontFace::Body);
    c.text(116, 242, t(Str::ActivitySubtitle), colors::kMuted, 22, FontFace::Body);

    const int total_events = store_.activity_count();
    int https_count = 0;
    const Json* events = store_.activity_events();
    if (events != nullptr) {
        for (const Json& ev : events->items()) {
            const Json* kind = ev.find("kind");
            if (kind != nullptr && kind->is_string() && kind->as_string() == "probe_https") {
                ++https_count;
            }
        }
    }

    // Pastille du nombre d'evenements.
    const std::string count_text = strprintf(t(Str::ActivityCount), total_events);
    const int cw = c.text_width(count_text, 18) + 44;
    ui::draw_pill(c, 1808 - cw, 150, cw, 40, colors::kPanelLight, 0.72f, colors::kCyan, 0.45f, count_text,
                  colors::kText, 18, FontFace::Body, TextAlign::Center);

    // Panneau resume a droite.
    const int sx = 1236;
    const int sy = 300;
    const int sw = 572;
    const int sh = 542;
    c.fill_round_rect_grad(sx, sy, sw, sh, 26, colors::rgb(0x152541), colors::rgb(0x0D1931), 0.76f);
    c.stroke_round_rect(sx, sy, sw, sh, 26, 1.5f, colors::kBorder, 0.75f);
    c.text(sx + 30, sy + 24, t(Str::ActivitySummaryTitle), colors::kCyanSoft, 14, FontFace::Display);

    struct Stat {
        int x;
        int y;
        ui::Icon icon;
        uint32_t accent;
        std::string value;
        Str label;
    };
    const Stat stats[4] = {
        {sx + 28, sy + 60, ui::Icon::Bolt, colors::kCyan, std::to_string(total_events), Str::ActivityStatEvents},
        {sx + 294, sy + 60, ui::Icon::Shield, colors::kGreen, std::to_string(https_count), Str::ActivityStatHttps},
        {sx + 28, sy + 186, ui::Icon::Clock, colors::kViolet, std::to_string(store_.boot_count()),
         Str::ActivityStatBoot},
        {sx + 294, sy + 186, ui::Icon::Database, colors::kBlue,
         strprintf("%d/%d", store_.documents_count(), Store::kDocumentCount), Str::ActivityStatDocs},
    };
    for (const Stat& st : stats) {
        draw_card_shell(c, st.x, st.y, 250, 110);
        ui::draw_icon(c, st.icon, static_cast<float>(st.x + 36), static_cast<float>(st.y + 34), 22.0f, st.accent,
                      0.95f);
        c.text(st.x + 24, st.y + 54, st.value, colors::kText, 32, FontFace::Body);
        c.text(st.x + 24, st.y + 90, t(st.label), colors::kMuted, 16, FontFace::Body);
    }

    // Petit radar decoratif.
    const float rx = 1522.0f;
    const float ry = 710.0f;
    c.ring_arc(rx, ry, 88.0f, 1.6f, 20.0f, 160.0f, colors::kCyan, 0.16f);
    c.ring_arc(rx, ry, 68.0f, 1.4f, 180.0f, 330.0f, colors::kViolet, 0.16f);
    c.ring_arc(rx, ry, 48.0f, 1.4f, 40.0f, 130.0f, colors::kBlue, 0.15f);
    c.fill_circle(rx, ry, 5.0f, colors::kCyanSoft, 0.8f);
    c.fill_circle(rx + 68.0f, ry - 52.0f, 3.0f, colors::kViolet, 0.7f);

    // Aides en bas.
    ui::draw_pad_glyph(c, ui::PadGlyph::Circle, 128.0f, 888.0f, 11.0f, colors::kRed, 0.9f);
    c.text(150, 877, t(Str::HintBackHome), colors::kMuted, 18, FontFace::Body);
    if (total_events > 6) {
        c.text(520, 877, t(Str::ActivityScrollHint), colors::kDim, 17, FontFace::Body);
    }
    const std::string opt = t(Str::OptionsMenu);
    const int ow = c.text_width(opt, 18);
    ui::draw_pad_glyph(c, ui::PadGlyph::Options, static_cast<float>(1808 - ow - 24), 888.0f, 11.0f,
                       colors::kCyanSoft, 0.9f);
    c.text(1808, 877, opt, colors::kMuted, 18, FontFace::Body, TextAlign::Right);
}

void App::base_system(Canvas& c) {
    ui::draw_wallpaper(c);
    ui::draw_glass_panel(c, 64, 108, 1792, 824, 32, false);

    c.radial_glow(126.0f, 156.0f, 22.0f, colors::kCyan, 0.32f);
    c.fill_circle(126.0f, 156.0f, 4.5f, colors::kCyan, 1.0f);
    c.text(144, 144, t(Str::SystemEyebrow), colors::kCyanSoft, 15, FontFace::Display);
    c.text(116, 170, t(Str::SystemTitle), colors::kText, 50, FontFace::Body);
    c.text(116, 234, t(Str::SystemSubtitle), colors::kMuted, 21, FontFace::Body);

    auto info_card = [&](int x, int y, ui::Icon icon, uint32_t accent, Str label, const std::string& value,
                         const std::string& subline, bool draw_values) {
        draw_card_shell(c, x, y, 532, 158);
        draw_icon_badge(c, static_cast<float>(x + 52), static_cast<float>(y + 50), 24.0f, icon, accent);
        c.text(x + 92, y + 26, t(label), colors::kMuted, 13, FontFace::Display);
        if (draw_values) {
            c.text(x + 92, y + 54, shorten(value, 40), colors::kText, 22, FontFace::Body);
            c.text(x + 92, y + 102, shorten(subline, 55), colors::kMuted, 17, FontFace::Body);
        }
    };

    const bool sready = store_.ready() && start_error_.empty();
    const uint32_t store_accent = sready ? colors::kGreen : colors::kRed;
    info_card(116, 286, ui::Icon::Bolt, colors::kCyan, Str::SysVersion, std::string(kProgramName) + " " + kProgramVersion,
              t(Str::SysRuntimeVal), true);
    info_card(664, 286, ui::Icon::Cpu, colors::kCyan, Str::SysRuntime, t(Str::SysRuntimeVal),
              t(Str::SysRuntimeSub), true);

    std::string storage_value = store_.base_dir().empty() ? std::string("--") : store_.base_dir();
    if (store_.used_fallback()) {
        storage_value += t(Str::SysFallback);
    }
    const std::string docs_value =
        strprintf(t(Str::SysDocsVal), store_.documents_count(), Store::kDocumentCount,
                  (store_.roundtrip_ok() && sready) ? t(Str::WordOk) : t(Str::WordFail));
    info_card(116, 460, ui::Icon::Database, store_accent, Str::SysStorage, storage_value,
              std::string(t(Str::SysDocs)) + " : " + docs_value, true);

    std::string boot_value = "--";
    std::string boot_sub = "--";
    if (sready) {
        boot_value = strprintf(t(Str::SysBootVal), store_.boot_count(),
                               store_.boot_id().empty() ? "--" : shorten(store_.boot_id(), 12).c_str());
        boot_sub = strprintf(t(Str::CardSessionSub),
                             store_.previous_boot_id().empty() ? "--" : shorten(store_.previous_boot_id(), 16).c_str());
    }
    info_card(664, 460, ui::Icon::Clock, colors::kViolet, Str::SysBoot, boot_value, boot_sub, true);

    // Carte Manette : le fond et le libelle sont fixes, les valeurs sont dynamiques.
    info_card(116, 634, ui::Icon::Play, colors::kCyan, Str::SysPad, std::string(), std::string(), false);

    const std::string frames_sub = strprintf("%s : %d", t(Str::SysFrames), frames_);
    info_card(664, 634, ui::Icon::Activity, colors::kGreen, Str::SysTests, strprintf("%d", tests_run_), frames_sub,
              true);

    // Panneau securite et journal.
    const int px = 1236;
    const int py = 286;
    const int pw = 572;
    const int ph = 506;
    c.fill_round_rect_grad(px, py, pw, ph, 26, colors::rgb(0x152541), colors::rgb(0x0C182F), 0.76f);
    c.stroke_round_rect(px, py, pw, ph, 26, 1.5f, colors::kBorder, 0.75f);
    c.text(px + 30, py + 24, t(Str::SysSecTitle), colors::kCyanSoft, 14, FontFace::Display);
    ui::draw_icon(c, ui::Icon::Shield, static_cast<float>(px + pw - 42), static_cast<float>(py + 34), 22.0f,
                  colors::kGreen, 0.55f);

    // Cle API : libelle puis valeur (trace contigue).
    const std::string key_label = t(Str::SysKey);
    c.text(px + 30, py + 66, key_label, colors::kMuted, 19, FontFace::Body);
    const std::string key_val = key_present_ ? t(Str::SysPresent) : t(Str::SysAbsent);
    c.text(px + 30 + c.text_width(key_label, 19) + 12, py + 64, key_val,
           key_present_ ? colors::kGreen : colors::kAmber, 21, FontFace::Body);
    c.text(px + 30, py + 96, shorten(key_path_, 62), colors::kDim, 15, FontFace::Body);

    // TLS.
    const bool debug_tls = tls_debug_file_active(store_.base_dir());
    const std::string tls_label = t(Str::SysTls);
    c.text(px + 30, py + 132, tls_label, colors::kMuted, 19, FontFace::Body);
    c.text(px + 30 + c.text_width(tls_label, 19) + 12, py + 130, debug_tls ? t(Str::SysTlsDebug) : t(Str::SysTlsOn),
           debug_tls ? colors::kAmber : colors::kGreen, 20, FontFace::Body);

    // Journal.
    c.text(px + 30, py + 174, t(Str::SysJournal), colors::kMuted, 19, FontFace::Body);
    auto jl = ui::wrap_px(c, log_path_.empty() ? std::string("--") : log_path_, 486, 15, FontFace::Body, 2);
    for (std::size_t i = 0; i < jl.size(); ++i) {
        c.text(px + 30, py + 202 + static_cast<int>(i) * 20, jl[i], colors::kDim, 15, FontFace::Body);
    }
    c.fill_rect_alpha(px + 30, py + 258, pw - 60, 1, colors::kBorder, 0.45f);
    auto sec1 = ui::wrap_px(c, t(Str::SysSecLine1), 510, 16, FontFace::Body, 2);
    for (std::size_t i = 0; i < sec1.size(); ++i) {
        c.text(px + 30, py + 276 + static_cast<int>(i) * 23, sec1[i], colors::kMuted, 16, FontFace::Body);
    }
    auto sec2 = ui::wrap_px(c, t(Str::SysSecLine2), 510, 16, FontFace::Body, 2);
    for (std::size_t i = 0; i < sec2.size(); ++i) {
        c.text(px + 30, py + 334 + static_cast<int>(i) * 23, sec2[i], colors::kMuted, 16, FontFace::Body);
    }

    // Aides en bas.
    ui::draw_pad_glyph(c, ui::PadGlyph::Circle, 128.0f, 870.0f, 11.0f, colors::kRed, 0.9f);
    c.text(150, 859, t(Str::HintBackHome), colors::kMuted, 18, FontFace::Body);
    const std::string opt = t(Str::OptionsMenu);
    const int ow = c.text_width(opt, 18);
    ui::draw_pad_glyph(c, ui::PadGlyph::Options, static_cast<float>(1808 - ow - 24), 870.0f, 11.0f,
                       colors::kCyanSoft, 0.9f);
    c.text(1808, 859, opt, colors::kMuted, 18, FontFace::Body, TextAlign::Right);
}

void App::base_waiting(Canvas& c) {
    ui::draw_wallpaper(c);
    ui::draw_glass_panel(c, 64, 108, 1110, 824, 32, false);

    c.fill_circle(126.0f, 156.0f, 4.5f, colors::kCyan, 1.0f);
    c.text(144, 144, t(Str::ResultEyebrow), colors::kCyanSoft, 15, FontFace::Display);
    c.text(116, 170, t(Str::WaitTitle), colors::kText, 46, FontFace::Body);
    c.text(116, 240, t(Str::WaitConnecting), colors::kText, 23, FontFace::Body);
    c.text(116, 276, t(Str::WaitSub), colors::kMuted, 19, FontFace::Body);

    // Scanner circulaire (base).
    const float scx = 350.0f;
    const float scy = 566.0f;
    c.radial_glow(scx, scy, 178.0f, colors::kCyan, 0.08f);
    c.fill_circle(scx, scy, 128.0f, colors::rgb(0x0A1830), 0.92f);
    c.stroke_circle(scx, scy, 128.0f, 2.0f, colors::kBorder, 0.85f);
    for (int i = 0; i < 36; ++i) {
        const float a = static_cast<float>(i) * 10.0f * kPi / 180.0f;
        const float r0 = (i % 3 == 0) ? 146.0f : 152.0f;
        const float r1 = (i % 3 == 0) ? 160.0f : 157.0f;
        c.line(scx + std::cos(a) * r0, scy + std::sin(a) * r0, scx + std::cos(a) * r1, scy + std::sin(a) * r1, 1.6f,
               colors::kCyan, (i % 3 == 0) ? 0.22f : 0.12f);
    }
    c.stroke_circle(scx, scy, 100.0f, 1.6f, colors::kCyan, 0.14f);
    c.stroke_circle(scx, scy, 72.0f, 1.4f, colors::kViolet, 0.13f);
    c.fill_circle(scx, scy, 58.0f, colors::rgb(0x10203B), 0.96f);
    c.stroke_circle(scx, scy, 58.0f, 1.8f, colors::kCyan, 0.45f);
    ui::draw_icon(c, ui::Icon::Shield, scx, scy, 40.0f, colors::kCyanSoft, 0.95f);

    // Colonne d'informations a droite du scanner.
    const int ix = 572;
    const bool kp = pending_key_present_;
    c.fill_round_rect(ix, 350, 300, 46, 23, colors::kPanelLight, 0.62f);
    c.stroke_round_rect(ix, 350, 300, 46, 23, 1.5f, kp ? colors::kGreen : colors::kAmber, 0.55f);
    c.fill_circle(static_cast<float>(ix + 26), 373.0f, 4.5f, kp ? colors::kGreen : colors::kAmber, 0.95f);
    c.text(ix + 40, 361, kp ? t(Str::WaitKeyPresent) : t(Str::WaitKeyAbsent),
           kp ? colors::kText : colors::kAmber, 20, FontFace::Body);

    c.text(ix, 434, t(Str::WaitElapsed), colors::kMuted, 13, FontFace::Display);
    c.text(ix, 604, t(Str::WaitStep), colors::kText, 21, FontFace::Body);
    auto hint = ui::wrap_px(c, t(Str::WaitHint), 530, 19, FontFace::Body, 3);
    for (std::size_t i = 0; i < hint.size(); ++i) {
        c.text(ix, 660 + static_cast<int>(i) * 27, hint[i], colors::kMuted, 19, FontFace::Body);
    }

    base_mascot_panel(c);
    ui::draw_dock(c, lang_, ui::kDockAssistant);
    ui::draw_top_bar(c, lang_, base_minute_, tls_debug_);
}

void App::base_result(Canvas& c) {
    ui::draw_wallpaper(c);
    ui::draw_glass_panel(c, 64, 108, 1110, 824, 32, false);

    const std::string outcome = has_result_ ? result_.outcome : std::string("internal_error");
    const uint32_t ocol = outcome_color(outcome);
    const GroqResult& r = result_;

    c.fill_circle(126.0f, 158.0f, 4.5f, colors::kCyan, 1.0f);
    c.text(144, 146, t(Str::ResultEyebrow), colors::kCyanSoft, 15, FontFace::Display);
    c.text(116, 172, t(Str::ResultTitle), colors::kText, 38, FontFace::Body);

    // Cercle de statut + icone.
    c.fill_circle(204.0f, 322.0f, 74.0f, colors::kBlack, 0.22f);
    c.fill_circle(204.0f, 322.0f, 68.0f, colors::rgb(0x0C1930), 0.94f);
    c.stroke_circle(204.0f, 322.0f, 78.0f, 8.0f, colors::kBorder, 0.55f);
    ui::draw_icon(c, outcome_icon(outcome), 204.0f, 322.0f, 46.0f, ocol, 0.98f);

    // Libelle humain + code brut (paire contigue dans la trace).
    c.text(316, 262, outcome_label(lang_, outcome), colors::kText, 40, FontFace::Body);
    const std::string outcome_lbl = t(Str::ResultOutcome);
    c.text(316, 328, outcome_lbl, colors::kMuted, 18, FontFace::Body);
    c.text(316 + c.text_width(outcome_lbl, 18) + 12, 326, outcome, ocol, 19, FontFace::Body);
    if (!r.checked_at.empty()) {
        c.text(1122, 332, shorten(r.checked_at, 24), colors::kDim, 16, FontFace::Body, TextAlign::Right);
    }

    // HTTP en grand a droite (paire contigue).
    c.text(1122, 244, t(Str::ResultHttpLabel), colors::kMuted, 13, FontFace::Display, TextAlign::Right);
    const std::string http_text = r.has_status ? std::to_string(r.status_code) : std::string(t(Str::ResultNone));
    const uint32_t http_color = !r.has_status ? colors::kMuted
                                              : (r.status_code == 200 ? colors::kGreen
                                                                      : (r.status_code == 401 ? colors::kAmber
                                                                                              : colors::kRed));
    c.text(1122, r.has_status ? 266 : 282, http_text, http_color, r.has_status ? 58 : 30, FontFace::Body,
           TextAlign::Right);

    // Quatre cartes de mesures (libelle puis valeur, trace contigue).
    std::string tls_value;
    uint32_t tls_color = colors::kRed;
    if (r.tls_reached) {
        tls_value = t(Str::ResultTlsOk);
        tls_color = colors::kGreen;
    } else if (r.has_status && r.outcome != "network_error") {
        tls_value = t(Str::ResultTlsUnverified);
        tls_color = colors::kAmber;
    } else {
        tls_value = t(Str::ResultTlsFail);
        tls_color = colors::kRed;
    }
    const int cy = 432;
    const int ch = 122;
    const int cxs[4] = {116, 432, 660, 888};
    const int cws[4] = {300, 212, 212, 212};
    for (int i = 0; i < 4; ++i) {
        draw_card_shell(c, cxs[i], cy, cws[i], ch);
    }
    c.text(cxs[0] + 22, cy + 18, t(Str::ResultTlsLabel), colors::kMuted, 13, FontFace::Display);
    c.text(cxs[0] + 22, cy + 50, tls_value, tls_color, 20, FontFace::Body);

    c.text(cxs[1] + 22, cy + 18, t(Str::ResultLatency), colors::kMuted, 13, FontFace::Display);
    c.text(cxs[1] + 22, cy + 48, r.has_latency ? strprintf("%d ms", r.latency_ms) : std::string(t(Str::ResultNoneFem)),
           r.has_latency ? colors::kText : colors::kMuted, 26, FontFace::Body);

    c.text(cxs[2] + 22, cy + 18, t(Str::ResultModels), colors::kMuted, 13, FontFace::Display);
    c.text(cxs[2] + 22, cy + 48, r.model_count >= 0 ? std::to_string(r.model_count) : std::string(t(Str::ResultNone)),
           r.model_count > 0 ? colors::kText : colors::kAmber, 26, FontFace::Body);

    c.text(cxs[3] + 22, cy + 18, t(Str::ResultKey), colors::kMuted, 13, FontFace::Display);
    c.text(cxs[3] + 22, cy + 48, r.key_present ? t(Str::ResultKeyPresent) : t(Str::ResultKeyAbsent),
           r.key_present ? colors::kGreen : colors::kAmber, 26, FontFace::Body);

    // Message detaille.
    c.fill_round_rect(116, 572, 1006, 118, 24, colors::rgb(0x0C1830), 0.74f);
    c.stroke_round_rect(116, 572, 1006, 118, 24, 1.4f, colors::kBorder, 0.65f);
    c.fill_round_rect(132, 592, 4, 78, 2, ocol, 0.85f);
    c.text(152, 584, t(Str::ResultMessageLabel), colors::kMuted, 12, FontFace::Display);
    auto msg = ui::wrap_px(c, r.message.empty() ? std::string("--") : r.message, 940, 20, FontFace::Body, 3);
    for (std::size_t i = 0; i < msg.size(); ++i) {
        c.text(152, 610 + static_cast<int>(i) * 26, msg[i], colors::kText, 20, FontFace::Body);
    }

    // Boutons.
    const int by = 736;
    const int bh = 84;
    c.fill_round_rect_grad(116, by, 500, bh, 24, colors::rgb(0x17445A), colors::rgb(0x102B44), 0.96f);
    c.stroke_round_rect(116, by, 500, bh, 24, 1.7f, colors::kCyan, 0.65f);
    c.text(366, by + 29, t(Str::ResultBtnRetry), colors::kText, 22, FontFace::Body, TextAlign::Center);

    c.fill_round_rect_grad(632, by, 490, bh, 24, colors::rgb(0x2A1B2B), colors::rgb(0x1A1322), 0.96f);
    c.stroke_round_rect(632, by, 490, bh, 24, 1.6f, colors::kRed, 0.48f);
    c.text(877, by + 29, t(Str::ResultBtnBack), colors::kText, 22, FontFace::Body, TextAlign::Center);

    c.text(116, 850, std::string(t(Str::SysJournal)) + " : " + shorten(log_path_, 80), colors::kDim, 16,
           FontFace::Body);

    base_mascot_panel(c);
    ui::draw_dock(c, lang_, ui::kDockAssistant);
    ui::draw_top_bar(c, lang_, base_minute_, tls_debug_);
}

void App::base_menu(Canvas& c) {
    ui::draw_wallpaper(c);
    c.fill_rect_alpha(0, 0, kW, kH, colors::kBgDeep, 0.58f);
    ui::draw_glass_panel(c, 140, 96, 1640, 888, 36, false);

    c.radial_glow(204.0f, 146.0f, 22.0f, colors::kCyan, 0.32f);
    c.fill_circle(204.0f, 146.0f, 4.5f, colors::kCyan, 1.0f);
    c.text(222, 134, t(Str::MenuEyebrow), colors::kCyanSoft, 15, FontFace::Display);
    c.text(200, 158, t(Str::MenuTitle), colors::kText, 46, FontFace::Body);
    c.text(200, 220, t(Str::MenuSubtitle), colors::kMuted, 20, FontFace::Body);
    c.ring_arc(1704.0f, 152.0f, 64.0f, 1.6f, 195.0f, 335.0f, colors::kCyan, 0.16f);
    c.ring_arc(1704.0f, 152.0f, 40.0f, 1.4f, 20.0f, 150.0f, colors::kViolet, 0.16f);
    c.fill_circle(1704.0f, 152.0f, 4.0f, colors::kCyanSoft, 0.75f);

    for (int i = 0; i < 10; ++i) {
        const MenuEntry& tile = kMenuEntries[i];
        const int col = i % 5;
        const int row = i / 5;
        const int x = 200 + col * 308;
        const int y = 292 + row * 314;
        const int w = 288;
        const int h = 294;
        c.fill_round_rect_grad(x, y, w, h, 26, colors::rgb(0x15253F), colors::rgb(0x0B162C), 0.86f);
        c.stroke_round_rect(x, y, w, h, 26, 1.5f, colors::kBorder, 0.72f);
        c.fill_circle(static_cast<float>(x + 60), static_cast<float>(y + 64), 34.0f, tile.accent, 0.13f);
        c.stroke_circle(static_cast<float>(x + 60), static_cast<float>(y + 64), 34.0f, 1.6f, tile.accent, 0.45f);
        ui::draw_icon(c, tile.icon, static_cast<float>(x + 60), static_cast<float>(y + 64), 34.0f, tile.accent,
                      0.96f);
        c.fill_circle(static_cast<float>(x + w - 26), static_cast<float>(y + 26), 4.5f, tile.accent,
                      tile.live ? 0.95f : 0.35f);
        c.text(x + 24, y + 118, t(tile.name), colors::kText, 22, FontFace::Body);
        auto desc = ui::wrap_px(c, t(tile.desc), 240, 16, FontFace::Body, 3);
        for (std::size_t k = 0; k < desc.size(); ++k) {
            c.text(x + 24, y + 154 + static_cast<int>(k) * 22, desc[k], colors::kMuted, 16, FontFace::Body);
        }
        const std::string badge = tile.live ? t(Str::BadgeLive) : t(Str::BadgeSoon);
        const int bw = c.text_width(badge, 12, FontFace::Display) + 30;
        ui::draw_pill(c, x + 22, y + 244, bw, 30, tile.live ? colors::kGreen : colors::kPanelLight,
                      tile.live ? 0.14f : 0.55f, tile.live ? colors::kGreen : colors::kBorder,
                      tile.live ? 0.55f : 0.70f, badge, tile.live ? colors::kGreen : colors::kMuted, 12,
                      FontFace::Display);
    }

    // Aides en bas du menu.
    const int hy = 928;
    ui::draw_pad_glyph(c, ui::PadGlyph::Cross, 212.0f, static_cast<float>(hy + 10), 11.0f, colors::kCyanSoft, 0.9f);
    const std::string nav = t(Str::MenuNavigateHint);
    c.text(234, hy, nav, colors::kMuted, 18, FontFace::Body);
    const int nx = 234 + c.text_width(nav, 18) + 46;
    ui::draw_pad_glyph(c, ui::PadGlyph::Options, static_cast<float>(nx), static_cast<float>(hy + 10), 12.0f,
                       colors::kCyanSoft, 0.9f);
    c.text(nx + 26, hy, t(Str::MenuCloseHint), colors::kMuted, 18, FontFace::Body);
}

// ---------------------------------------------------------------- couche dynamique

void App::dyn_toast(Canvas& c) {
    if (flash_.empty()) {
        return;
    }
    const std::string note = std::string(t(Str::NotePrefix)) + flash_;
    const std::string disp = shorten(note, 92);
    const int size = 20;
    int w = c.text_width(disp, size) + 60;
    if (w > 1100) {
        w = 1100;
    }
    const int x = 960 - w / 2;
    const int y = 94;
    c.fill_round_rect(x, y, w, 46, 23, colors::rgb(0x1E2B46), 0.97f);
    c.stroke_round_rect(x, y, w, 46, 23, 1.6f, colors::kAmber, 0.75f);
    c.text(960, y + 12, disp, colors::kAmber, size, FontFace::Body, TextAlign::Center);
}

void App::dyn_mascot(Canvas& c, MascotMood mood, const std::string& line, uint32_t accent, bool sparkle, float scale) {
    const int x = 1200;
    const int w = 656;
    const int bx = x + 36;
    const int bw = w - 72;
    const int by = 108 + 824 - 236;
    MascotState st;
    st.now_ms = now_ms_;
    st.mood = mood;
    st.scale = scale;
    st.accent = accent;
    st.sparkle = sparkle;
    draw_mascot(c, static_cast<float>(x + w / 2), 496.0f, st);

    auto lines = ui::wrap_px(c, line, bw - 68, 22, FontFace::Body, 3);
    const int start = by + (lines.size() == 1 ? 54 : (lines.size() == 2 ? 42 : 26));
    for (std::size_t i = 0; i < lines.size(); ++i) {
        c.text(bx + 34, start + static_cast<int>(i) * 31, lines[i], colors::kText, 22, FontFace::Body);
    }
}

void App::dyn_home(Canvas& c) {
    if (focus_home_ == 0) {
        ui::draw_focus_ring(c, 116, 610, 404, 96, 28, now_ms_, start_error_.empty() ? colors::kCyan : colors::kAmber,
                            1.0f);
    } else {
        const int idx = focus_home_ - 1;
        if (idx >= 0 && idx < 4) {
            ui::draw_focus_ring(c, 534 + idx * 150, 610, 138, 96, 22, now_ms_, colors::kCyan, 1.0f);
        }
    }

    // Diagnostic reel en bas du panneau.
    c.fill_circle(120.0f, 746.0f, 3.2f, colors::kCyan, 0.75f);
    c.text(134, 737, t(Str::DiagRuntime), colors::kMuted, 18, FontFace::Body);
    c.fill_circle(120.0f, 780.0f, 3.2f, key_present_ ? colors::kGreen : colors::kAmber, 0.85f);
    const std::string key_line = key_present_ ? strprintf(t(Str::DiagKeyPresent), key_path_.c_str())
                                              : strprintf(t(Str::DiagKeyAbsent), key_path_.c_str());
    c.text(134, 771, key_line, key_present_ ? colors::kGreen : colors::kAmber, 18, FontFace::Body);
    c.fill_circle(120.0f, 814.0f, 3.2f, pad_connected_ ? colors::kGreen : colors::kAmber, 0.85f);
    std::string pad_line;
    if (pad_connected_) {
        if (pad_text_.empty()) {
            pad_line = t(Str::DiagPadOn);
        } else {
            pad_line = strprintf(t(Str::DiagPadWithButtons),
                                 (pad_text_ + " (0x" + hex_u32(last_mask_) + ")").c_str());
        }
    } else {
        pad_line = t(Str::DiagPadOff);
    }
    c.text(134, 805, pad_line, pad_connected_ ? colors::kMuted : colors::kAmber, 18, FontFace::Body);

    const MascotMood mood = wanted_mood();
    const uint32_t accent = mood == MascotMood::Sad ? colors::kRed : (mood == MascotMood::Waving ? colors::kCyan
                                                                                                  : colors::kCyan);
    dyn_mascot(c, mood, mascot_line(), accent, greeting_active(), 1.06f);
    dyn_toast(c);
}

void App::dyn_settings(Canvas& c) {
    if (settings_row_ == 0) {
        const int x = 116 + static_cast<int>(lang_) * 334;
        const uint32_t accents[3] = {colors::kCyan, colors::kBlue, colors::kAmber};
        ui::draw_focus_ring(c, x, 360, 318, 112, 22, now_ms_, accents[static_cast<int>(lang_) % 3], 1.0f);
    } else if (settings_row_ == 1) {
        ui::draw_focus_ring(c, 116, 664, 330, 86, 24, now_ms_, colors::kCyan, 1.0f);
    } else {
        ui::draw_focus_ring(c, 462, 664, 330, 86, 24, now_ms_, key_present_ ? colors::kRed : colors::kDim, 1.0f);
    }
    const MascotMood mood = wanted_mood();
    dyn_mascot(c, mood, mascot_line(), colors::kCyan, greeting_active(), 1.06f);
    dyn_toast(c);
}

void App::dyn_key_editor(Canvas& c) {
    const int n = static_cast<int>(kb_buffer_.size());
    const std::string count_text = strprintf(t(Str::KeyCount), n);
    c.text(1556, 340, count_text, colors::kCyanSoft, 19, FontFace::Body, TextAlign::Right);

    if (n == 0) {
        c.text(418, 336, t(Str::KeyPlaceholder), colors::kDim, 22, FontFace::Body);
    } else {
        const int shown = std::min(n, 24);
        for (int i = 0; i < shown; ++i) {
            c.fill_circle(424.0f + static_cast<float>(i) * 21.0f, 350.0f, 5.6f, colors::kCyanSoft, 0.96f);
        }
        std::string more;
        if (n > 24) {
            more = strprintf("+%d", n - 24);
            c.text(424 + 24 * 21 + 2, 338, more, colors::kCyanSoft, 20, FontFace::Body);
        }
        const int caret_x = 424 + shown * 21 + (n > 24 ? c.text_width(more, 20) + 10 : 2);
        const bool blink = (now_ms_ % 900ull) < 450ull;
        c.fill_round_rect(caret_x, 332, 3, 28, 1, colors::kCyan, blink ? 0.95f : 0.22f);
    }

    if (kb_row_ < 3) {
        const int kx = 395 + kb_col_ * 114;
        const int ky = 420 + kb_row_ * 80;
        ui::draw_focus_ring(c, kx, ky, 104, 66, 16, now_ms_, colors::kCyan, 1.0f);
        c.fill_round_rect_grad(kx + 1, ky + 1, 102, 64, 15, colors::rgb(0x67E8F9), colors::rgb(0x22D3EE), 0.96f);
        c.text(kx + 52, ky + 17, kKeyboardRows[kb_layout_][kb_row_][kb_col_], colors::kInk, 27, FontFace::Body,
               TextAlign::Center);
    } else {
        const int ax[4] = {426, 642, 898, 1154};
        const int aw[4] = {200, 240, 240, 340};
        if (kb_col_ >= 0 && kb_col_ < 4) {
            const uint32_t col = kb_col_ == 3 ? colors::kCyan : (kb_col_ == 2 ? colors::kAmber : colors::kCyanSoft);
            ui::draw_focus_ring(c, ax[kb_col_], 678, aw[kb_col_], 74, 24, now_ms_, col, 1.0f);
            if (kb_col_ == 3) {
                c.fill_round_rect(ax[3] + 2, 680, aw[3] - 4, 70, 22, colors::kWhite, 0.12f);
            }
        }
    }
    dyn_toast(c);
}

void App::dyn_chat(Canvas& c) {
    // Reconstruction des lignes coupees uniquement quand la conversation change.
    if (chat_lines_dirty_) {
        chat_lines_.clear();
        for (const ChatMessage& message : chat_) {
            unsigned char text_kind = 5;
            if (message.role == "user") {
                chat_lines_.push_back({0, t(Str::ChatYou)});
                text_kind = 1;
            } else if (message.role == "assistant") {
                chat_lines_.push_back({2, t(Str::ChatOrbi)});
                text_kind = 3;
            } else if (message.role == "action") {
                chat_lines_.push_back({7, t(Str::ActionLabel)});
                text_kind = 8;
            } else if (message.role == "action_fail") {
                chat_lines_.push_back({9, t(Str::ActionLabel)});
                text_kind = 10;
            } else {
                chat_lines_.push_back({4, t(Str::ChatErrorLabel)});
            }
            // Chaque paragraphe (ligne du texte) est decoupe selon la largeur reelle.
            std::size_t pos = 0;
            while (pos <= message.text.size()) {
                std::size_t end = message.text.find('\n', pos);
                if (end == std::string::npos) {
                    end = message.text.size();
                }
                const std::string paragraph = trim(message.text.substr(pos, end - pos));
                if (paragraph.empty()) {
                    chat_lines_.push_back({6, std::string()});
                } else {
                    const auto wrapped = ui::wrap_px(c, paragraph, chatui::kInnerW, 22, FontFace::Body, 400);
                    for (const std::string& line : wrapped) {
                        chat_lines_.push_back({text_kind, line});
                    }
                }
                if (end >= message.text.size()) {
                    break;
                }
                pos = end + 1;
            }
            chat_lines_.push_back({6, std::string()});
        }
        chat_lines_dirty_ = false;
    }

    const int total = static_cast<int>(chat_lines_.size());
    const int visible_slots = chatui::kMaxVisibleLines - (chat_waiting_ ? 1 : 0);
    const int max_scroll = std::max(0, total - visible_slots);
    if (chat_scroll_ < 0) {
        chat_scroll_ = 0;
    }
    if (chat_scroll_ > max_scroll) {
        chat_scroll_ = max_scroll;
    }

    if (total == 0) {
        // Ecran vide : invitation a ecrire.
        const int cx = chatui::kInnerX + chatui::kInnerW / 2;
        c.radial_glow(static_cast<float>(cx), 392.0f, 88.0f, colors::kCyan, 0.14f);
        ui::draw_icon(c, ui::Icon::Sparkles, static_cast<float>(cx), 392.0f, 46.0f, colors::kCyanSoft, 0.92f);
        c.text(cx, 444, t(Str::ChatEmptyTitle), colors::kText, 30, FontFace::Body, TextAlign::Center);
        const auto hint = ui::wrap_px(c, t(Str::ChatEmptyHint), 620, 20, FontFace::Body, 3);
        for (std::size_t i = 0; i < hint.size(); ++i) {
            c.text(cx, 498 + static_cast<int>(i) * 29, hint[i], colors::kMuted, 20, FontFace::Body, TextAlign::Center);
        }
    } else {
        const int start = std::max(0, total - visible_slots - chat_scroll_);
        for (int i = 0; i < visible_slots; ++i) {
            const int idx = start + i;
            if (idx < 0 || idx >= total) {
                break;
            }
            const ChatLine& line = chat_lines_[static_cast<std::size_t>(idx)];
            const int y = chatui::kInnerY + i * chatui::kLineH;
            switch (line.kind) {
                case 0:
                    c.fill_circle(static_cast<float>(chatui::kInnerX + 4), static_cast<float>(y + 15), 3.2f,
                                  colors::kCyanSoft, 0.95f);
                    c.text(chatui::kInnerX + 16, y + 7, line.text, colors::kCyanSoft, 13, FontFace::Display);
                    break;
                case 2:
                    c.fill_circle(static_cast<float>(chatui::kInnerX + 4), static_cast<float>(y + 15), 3.2f, colors::kViolet,
                                  0.95f);
                    c.text(chatui::kInnerX + 16, y + 7, line.text, colors::kViolet, 13, FontFace::Display);
                    break;
                case 4:
                    c.fill_circle(static_cast<float>(chatui::kInnerX + 4), static_cast<float>(y + 15), 3.2f, colors::kRed, 0.95f);
                    c.text(chatui::kInnerX + 16, y + 7, line.text, colors::kRed, 13, FontFace::Display);
                    break;
                case 7:
                    c.fill_circle(static_cast<float>(chatui::kInnerX + 4), static_cast<float>(y + 15), 3.2f,
                                  colors::kGreen, 0.95f);
                    c.text(chatui::kInnerX + 16, y + 7, line.text, colors::kGreen, 13, FontFace::Display);
                    break;
                case 9:
                    c.fill_circle(static_cast<float>(chatui::kInnerX + 4), static_cast<float>(y + 15), 3.2f,
                                  colors::kAmber, 0.95f);
                    c.text(chatui::kInnerX + 16, y + 7, line.text, colors::kAmber, 13, FontFace::Display);
                    break;
                case 1:
                case 3:
                case 8:
                    c.text(chatui::kInnerX, y + 2, line.text, colors::kText, 22, FontFace::Body);
                    break;
                case 5:
                case 10:
                    c.text(chatui::kInnerX, y + 2, line.text, colors::kAmber, 22, FontFace::Body);
                    break;
                default:
                    break;
            }
        }
        // Barre de defilement si la conversation depasse la zone visible.
        if (total > visible_slots) {
            const int track_x = chatui::kConvX + chatui::kConvW - 14;
            const int track_y = chatui::kInnerY;
            const int track_h = visible_slots * chatui::kLineH;
            c.fill_round_rect(track_x, track_y, 4, track_h, 2, colors::kBorder, 0.35f);
            int thumb_h = track_h * visible_slots / (total > 0 ? total : 1);
            if (thumb_h < 24) {
                thumb_h = 24;
            }
            const float ratio = max_scroll > 0 ? static_cast<float>(chat_scroll_) / static_cast<float>(max_scroll) : 0.0f;
            const int thumb_y = track_y + static_cast<int>((track_h - thumb_h) * (1.0f - ratio));
            c.fill_round_rect(track_x, thumb_y, 4, thumb_h, 2, colors::kCyan, 0.60f);
        }
    }

    // Indicateur de reflexion (reserve dans la derniere ligne de la conversation).
    if (chat_waiting_) {
        const int y = chatui::kInnerY + visible_slots * chatui::kLineH;
        const float phase = static_cast<float>(now_ms_ % 1000ull) / 1000.0f;
        const float a0 = phase * 360.0f;
        c.ring_arc(static_cast<float>(chatui::kInnerX + 9), static_cast<float>(y + 15), 7.5f, 2.6f, a0, a0 + 250.0f,
                   colors::kCyan, 0.95f);
        static const char* const kDots[4] = {"", ".", "..", "..."};
        const int dots = static_cast<int>((now_ms_ / 340ull) % 4ull);
        c.text(chatui::kInnerX + 28, y + 3, std::string(t(Str::ChatThinking)) + kDots[dots], colors::kCyanSoft, 20,
               FontFace::Body);
    }

    // Champ de saisie : compteur, texte (2 dernieres lignes) et curseur clignotant.
    const int n = static_cast<int>(chat_draft_.size());
    c.text(chatui::kDraftX + chatui::kDraftW - 26, chatui::kDraftY + 12, strprintf(t(Str::KeyCount), n), colors::kMuted, 13,
           FontFace::Body, TextAlign::Right);
    if (n == 0) {
        c.text(chatui::kDraftTextX, chatui::kDraftTextY + 3, t(Str::ChatPlaceholder), colors::kDim, 22, FontFace::Body);
    } else {
        const auto lines = ui::wrap_px(c, chat_draft_, chatui::kDraftW - 60, 22, FontFace::Body, 400);
        const std::size_t first = lines.size() > 2 ? lines.size() - 2 : 0;
        int last_x = chatui::kDraftTextX;
        int last_y = chatui::kDraftTextY;
        for (std::size_t i = first; i < lines.size(); ++i) {
            const int row = static_cast<int>(i - first);
            const int y = chatui::kDraftTextY + row * chatui::kDraftLineH;
            c.text(chatui::kDraftTextX, y, lines[i], colors::kText, 22, FontFace::Body);
            last_x = chatui::kDraftTextX + c.text_width(lines[i], 22, FontFace::Body);
            last_y = y;
        }
        const bool blink = (now_ms_ % 900ull) < 450ull;
        c.fill_round_rect(last_x + 3, last_y + 2, 3, 24, 1, colors::kCyan, blink ? 0.95f : 0.22f);
    }

    // Focus du clavier virtuel.
    if (kb_row_ < 3) {
        const int kx = chatui::kKeyX0 + kb_col_ * (chatui::kKeyW + chatui::kKeyGapX);
        const int ky = chatui::kKeyY0 + kb_row_ * (chatui::kKeyH + chatui::kKeyGapY);
        ui::draw_focus_ring(c, kx, ky, chatui::kKeyW, chatui::kKeyH, 16, now_ms_, colors::kCyan, 1.0f);
        c.fill_round_rect_grad(kx + 1, ky + 1, chatui::kKeyW - 2, chatui::kKeyH - 2, 15, colors::rgb(0x67E8F9),
                               colors::rgb(0x22D3EE), 0.96f);
        c.text(kx + chatui::kKeyW / 2, ky + (chatui::kKeyH - 28) / 2 - 1, kKeyboardRows[kb_layout_][kb_row_][kb_col_],
               colors::kInk, 28, FontFace::Body, TextAlign::Center);
    } else if (kb_col_ >= 0 && kb_col_ < 4) {
        const uint32_t col = kb_col_ == 3 ? colors::kCyan : (kb_col_ == 2 ? colors::kAmber : colors::kCyanSoft);
        ui::draw_focus_ring(c, chatui::kActionX[kb_col_], chatui::kActionY, chatui::kActionW[kb_col_], chatui::kActionH, 22,
                            now_ms_, col, 1.0f);
        if (kb_col_ == 3) {
            c.fill_round_rect(chatui::kActionX[3] + 2, chatui::kActionY + 2, chatui::kActionW[3] - 4, chatui::kActionH - 4, 20,
                              colors::kWhite, 0.12f);
        }
    }
    if (chat_waiting_) {
        c.fill_round_rect(chatui::kActionX[3], chatui::kActionY, chatui::kActionW[3], chatui::kActionH, 22, colors::kBgDeep,
                          0.45f);
    }

    // Confirmation d'une action demandee par Orbi : Croix execute, Rond refuse.
    if (chat_action_.kind != ActionKind::None) {
        const std::string desc = action_description(chat_action_);
        const std::string warn = action_warning(chat_action_);
        c.fill_rect_alpha(0, 0, kW, kH, colors::kBgDeep, 0.66f);
        ui::draw_glass_panel(c, 430, 270, 1060, 470, 32, false);
        c.radial_glow(526.0f, 372.0f, 84.0f, colors::kCyan, 0.16f);
        c.fill_circle(526.0f, 372.0f, 38.0f, colors::kCyan, 0.14f);
        c.stroke_circle(526.0f, 372.0f, 38.0f, 1.8f, colors::kCyan, 0.55f);
        ui::draw_icon(c, ui::Icon::Sparkles, 526.0f, 372.0f, 34.0f, colors::kCyanSoft, 0.98f);
        c.text(590, 322, t(Str::ActAsk), colors::kCyanSoft, 15, FontFace::Display);
        const auto lines = ui::wrap_px(c, desc, 820, 30, FontFace::Body, 3);
        int y = 350;
        for (const std::string& line : lines) {
            c.text(590, y, line, colors::kText, 30, FontFace::Body);
            y += 40;
        }
        if (!warn.empty()) {
            const int wy = y + 12;
            c.fill_round_rect(590, wy, 820, 48, 14, colors::kAmber, 0.10f);
            c.stroke_round_rect(590, wy, 820, 48, 14, 1.4f, colors::kAmber, 0.45f);
            ui::draw_icon(c, ui::Icon::Alert, 618.0f, static_cast<float>(wy + 24), 20.0f, colors::kAmber, 0.95f);
            c.text(640, wy + 11, warn, colors::kAmber, 20, FontFace::Body);
        }
        c.fill_rect_alpha(470, 648, 980, 1, colors::kBorder, 0.45f);
        ui::draw_hint(c, 500, 678, ui::PadGlyph::Cross, t(Str::ActRun), colors::kCyan, 24);
        ui::draw_hint(c, 800, 678, ui::PadGlyph::Circle, t(Str::ActRefuse), colors::kRed, 24);
        c.text(1450, 684, t(Str::ActUsbHint), colors::kMuted, 15, FontFace::Body, TextAlign::Right);
        dyn_toast(c);
        return;
    }
    dyn_toast(c);
}

void App::dyn_confirm(Canvas& c) {
    if (confirm_focus_ == 0) {
        ui::draw_focus_ring(c, 616, 610, 320, 76, 24, now_ms_, colors::kCyan, 1.0f);
    } else {
        ui::draw_focus_ring(c, 956, 610, 348, 76, 24, now_ms_, colors::kRed, 1.0f);
    }
    dyn_toast(c);
}

void App::dyn_activity(Canvas& c) {
    const Json* events = store_.activity_events();
    const int total = events != nullptr ? static_cast<int>(events->items().size()) : 0;
    const int max_scroll = std::max(0, total - 6);
    if (activity_scroll_ < 0) {
        activity_scroll_ = 0;
    }
    if (activity_scroll_ > max_scroll) {
        activity_scroll_ = max_scroll;
    }

    if (total == 0 || events == nullptr) {
        ui::draw_icon(c, ui::Icon::Activity, 656.0f, 500.0f, 46.0f, colors::kDim, 0.6f);
        c.text(656, 556, t(Str::ActivityEmpty), colors::kMuted, 24, FontFace::Body, TextAlign::Center);
        dyn_toast(c);
        return;
    }

    for (int i = 0; i < 6; ++i) {
        const int idx = total - 1 - activity_scroll_ - i;
        if (idx < 0) {
            break;
        }
        const Json& ev = events->items()[static_cast<std::size_t>(idx)];
        std::string kind;
        std::string at;
        std::string outcome;
        int status = 0;
        bool has_status = false;
        int latency = 0;
        bool has_latency = false;
        int boot_count = 0;
        std::string boot_id;
        int docs = 0;
        bool ok = false;
        bool has_ok = false;
        std::string language;
        if (const Json* v = ev.find("kind"); v != nullptr && v->is_string()) {
            kind = v->as_string();
        }
        if (const Json* v = ev.find("at"); v != nullptr && v->is_string()) {
            at = v->as_string();
        }
        if (const Json* v = ev.find("outcome"); v != nullptr && v->is_string()) {
            outcome = v->as_string();
        }
        if (const Json* v = ev.find("status_code"); v != nullptr && v->is_number()) {
            status = static_cast<int>(v->as_int(0));
            has_status = true;
        }
        if (const Json* v = ev.find("latency_ms"); v != nullptr && v->is_number()) {
            latency = static_cast<int>(v->as_int(0));
            has_latency = true;
        }
        if (const Json* v = ev.find("boot_count"); v != nullptr && v->is_number()) {
            boot_count = static_cast<int>(v->as_int(0));
        }
        if (const Json* v = ev.find("boot_id"); v != nullptr && v->is_string()) {
            boot_id = v->as_string();
        }
        if (const Json* v = ev.find("documents"); v != nullptr && v->is_number()) {
            docs = static_cast<int>(v->as_int(0));
        }
        if (const Json* v = ev.find("ok"); v != nullptr && v->is_bool()) {
            ok = v->as_bool(false);
            has_ok = true;
        }
        if (const Json* v = ev.find("language"); v != nullptr && v->is_string()) {
            language = v->as_string();
        }

        ui::Icon icon = ui::Icon::Info;
        uint32_t accent = colors::kMuted;
        std::string detail;
        if (kind == "probe_boot") {
            icon = ui::Icon::Bolt;
            accent = colors::kCyan;
            detail = strprintf(t(Str::EvtBootDetail), boot_count, shorten(boot_id, 10).c_str());
        } else if (kind == "probe_roundtrip") {
            icon = ui::Icon::Database;
            accent = ok ? colors::kGreen : colors::kRed;
            detail = strprintf(t(Str::EvtRoundtripDetail), docs, Store::kDocumentCount, ok ? t(Str::WordOk) : t(Str::WordFail));
        } else if (kind == "probe_https") {
            icon = ui::Icon::Shield;
            accent = outcome_color(outcome);
            const std::string st = has_status ? ("HTTP " + std::to_string(status)) : std::string(t(Str::ResultNone));
            const std::string lbl = outcome_label(lang_, outcome);
            if (has_latency) {
                detail = strprintf(t(Str::EvtHttpsDetail), st.c_str(), lbl.c_str(), latency);
            } else {
                detail = strprintf(t(Str::EvtHttpsShort), st.c_str(), lbl.c_str());
            }
            (void)has_ok;
        } else if (kind == "api_key_updated") {
            icon = ui::Icon::Key;
            accent = colors::kGreen;
            detail = t(Str::EvtKeyUpdatedDetail);
        } else if (kind == "api_key_deleted") {
            icon = ui::Icon::Trash;
            accent = colors::kRed;
            detail = t(Str::EvtKeyDeletedDetail);
        } else if (kind == "language_changed") {
            icon = ui::Icon::Globe;
            accent = colors::kViolet;
            detail = strprintf(t(Str::EvtLangDetail), language.empty() ? "--" : language.c_str());
        } else {
            detail = t(Str::EvtOther);
        }

        const int x = 116;
        const int y = 300 + i * 92;
        c.fill_round_rect_grad(x, y, 1080, 82, 20, colors::rgb(0x13223E), colors::rgb(0x0C1830), 0.76f);
        c.stroke_round_rect(x, y, 1080, 82, 20, 1.4f, colors::kBorder, 0.65f);
        c.fill_round_rect(x + 12, y + 18, 5, 46, 2, accent, 0.9f);
        c.fill_circle(static_cast<float>(x + 52), static_cast<float>(y + 41), 19.0f, accent, 0.14f);
        c.stroke_circle(static_cast<float>(x + 52), static_cast<float>(y + 41), 19.0f, 1.4f, accent, 0.45f);
        ui::draw_icon(c, icon, static_cast<float>(x + 52), static_cast<float>(y + 41), 21.0f, accent, 0.96f);
        c.text(x + 86, y + 12, event_kind_label(lang_, kind), colors::kText, 22, FontFace::Body);
        c.text(x + 86, y + 44, shorten(detail, 72), colors::kMuted, 17, FontFace::Body);
        const std::string time = at.size() >= 19 ? at.substr(11, 8) : std::string("--:--:--");
        const std::string date = at.size() >= 10 ? at.substr(0, 10) : std::string("----");
        c.text(x + 1052, y + 14, time + " UTC", colors::kCyanSoft, 18, FontFace::Body, TextAlign::Right);
        c.text(x + 1052, y + 46, date, colors::kDim, 15, FontFace::Body, TextAlign::Right);
    }
    dyn_toast(c);
}

void App::dyn_system(Canvas& c) {
    // Carte Manette (valeurs en direct).
    const std::string value = pad_connected_ ? t(Str::SysPadVal) : t(Str::SysPadOff);
    c.text(208, 690, value, pad_connected_ ? colors::kText : colors::kAmber, 22, FontFace::Body);
    std::string buttons = t(Str::DiagPadNone);
    if (pad_connected_ && !pad_text_.empty()) {
        buttons = pad_text_ + " (0x" + hex_u32(last_mask_) + ")";
    }
    c.text(208, 736, std::string(t(Str::SysButtons)) + " : " + buttons, colors::kMuted, 17, FontFace::Body);
    dyn_toast(c);
}

void App::dyn_waiting(Canvas& c) {
    const uint64_t now = platform_.now_ms();
    const uint64_t elapsed = now >= wait_started_ms_ ? now - wait_started_ms_ : 0;
    const float sec = static_cast<float>(elapsed) / 1000.0f;
    const float scx = 350.0f;
    const float scy = 566.0f;

    // Scanner anime.
    const float ang = std::fmod(sec * 115.0f, 360.0f);
    c.radial_glow(scx, scy, 150.0f, colors::kCyan, 0.10f + 0.05f * std::sin(sec * 3.0f));
    c.ring_arc(scx, scy, 142.0f, 5.5f, ang, ang + 100.0f, colors::kCyan, 0.92f);
    c.ring_arc(scx, scy, 142.0f, 5.5f, ang + 180.0f, ang + 228.0f, colors::kViolet, 0.78f);
    c.ring_arc(scx, scy, 116.0f, 2.0f, -ang * 0.7f, -ang * 0.7f + 70.0f, colors::kCyanSoft, 0.45f);
    const float rad = ang * kPi / 180.0f;
    const float ox = scx + std::cos(rad) * 142.0f;
    const float oy = scy + std::sin(rad) * 142.0f;
    c.radial_glow(ox, oy, 24.0f, colors::kCyanSoft, 0.5f);
    c.fill_circle(ox, oy, 6.0f, colors::kCyanSoft, 0.98f);
    const float pulse = 0.5f + 0.5f * std::sin(sec * 3.4f);
    c.stroke_circle(scx, scy, 64.0f + pulse * 8.0f, 2.2f, colors::kCyan, 0.25f);

    // Temps ecoule + statut.
    c.text(572, 454, strprintf("%.1f s", sec), colors::kCyanSoft, 62, FontFace::Body);
    c.text(572, 548, strprintf(t(Str::WaitTiming), static_cast<double>(sec), kHttpsTimeoutMs / 1000, kWaitLimitMs / 1000),
           colors::kMuted, 18, FontFace::Body);
    c.radial_glow(584.0f, 622.0f, 22.0f, colors::kCyan, 0.22f + 0.18f * pulse);
    c.fill_circle(584.0f, 622.0f, 4.5f, colors::kCyanSoft, 0.70f + 0.30f * pulse);

    dyn_mascot(c, MascotMood::Thinking, mascot_line(), colors::kCyan, false, 1.06f);
    dyn_toast(c);
}

void App::dyn_result(Canvas& c) {
    const std::string outcome = has_result_ ? result_.outcome : std::string("internal_error");
    const uint32_t ocol = outcome_color(outcome);

    // Anneau lumineux autour du statut.
    const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(now_ms_ % 1800ull) / 1800.0f * 2.0f * kPi);
    c.radial_glow(204.0f, 322.0f, 108.0f, ocol, 0.14f + 0.08f * pulse);
    c.ring_arc(204.0f, 322.0f, 78.0f, 8.0f, -90.0f, 270.0f, ocol, 0.95f);
    if (outcome == "ok") {
        ui::draw_sparkle(c, 136.0f, 244.0f, 7.0f * (0.8f + 0.3f * pulse), colors::kCyanSoft, 0.80f);
        ui::draw_sparkle(c, 282.0f, 250.0f, 6.0f * (1.1f - 0.3f * pulse), colors::kAmber, 0.75f);
        ui::draw_sparkle(c, 130.0f, 390.0f, 5.0f, colors::kPink, 0.65f);
    }

    const MascotMood mood = wanted_mood();
    const uint32_t accent = mood == MascotMood::Waving ? colors::kCyan : ocol;
    dyn_mascot(c, mood, mascot_line(), accent, mood == MascotMood::Happy || mood == MascotMood::Waving, 1.06f);
    dyn_toast(c);
}

void App::dyn_menu(Canvas& c) {
    if (menu_index_ < 0 || menu_index_ >= 10) {
        return;
    }
    const MenuEntry& tile = kMenuEntries[menu_index_];
    const int col = menu_index_ % 5;
    const int row = menu_index_ / 5;
    const int x = 200 + col * 308;
    const int y = 292 + row * 314;
    const int w = 288;
    const int h = 294;
    c.fill_round_rect(x, y, w, h, 26, tile.accent, 0.07f + 0.04f * (0.5f + 0.5f * std::sin(static_cast<float>(now_ms_ % 1600ull) / 1600.0f * 2.0f * kPi)));
    ui::draw_focus_ring(c, x, y, w, h, 26, now_ms_, tile.accent, 1.0f);
    dyn_toast(c);
}

}  // namespace apollon
