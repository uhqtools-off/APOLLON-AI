// Boite a outils graphique : fond, barre superieure, dock, panneaux, icones et glyphes manette.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/canvas.hpp"
#include "core/i18n.hpp"

namespace apollon {
namespace ui {

enum class Icon {
    Orbit,
    Sparkles,
    Activity,
    Terminal,
    Settings,
    Key,
    Globe,
    Database,
    Shield,
    Clock,
    Check,
    Alert,
    Lock,
    Trash,
    Edit,
    Menu,
    Cpu,
    Play,
    Bolt,
    Info,
    Folder,
    Book
};

enum class PadGlyph { Cross, Circle, Square, Triangle, Options };

// Indices du dock.
inline constexpr int kDockAssistant = 0;
inline constexpr int kDockActivity = 1;
inline constexpr int kDockSystem = 2;
inline constexpr int kDockSettings = 3;

void draw_icon(Canvas& c, Icon icon, float cx, float cy, float size, uint32_t color, float alpha = 1.0f);
void draw_pad_glyph(Canvas& c, PadGlyph glyph, float cx, float cy, float radius, uint32_t color,
                    float alpha = 1.0f);

// Decoupe un texte selon la largeur reelle en pixels (repli "..." si trop de lignes).
std::vector<std::string> wrap_px(const Canvas& c, const std::string& text, int max_width, int size,
                                 FontFace face = FontFace::Body, int max_lines = 3);

uint64_t wall_minute();

// Fond d'ecran complet (degrade, nebuleuses, etoiles, grille en perspective).
void draw_wallpaper(Canvas& c);

// Barre superieure (logo, pastilles d'etat, horloge UTC, langue).
void draw_top_bar(Canvas& c, Lang lang, uint64_t minute, bool tls_debug = false);

// Dock flottant en bas + libelle de l'application active + aides de coins.
void draw_dock(Canvas& c, Lang lang, int active_dock);

// Panneau en verre (ombre, degrade, bord, coins lumineux).
void draw_glass_panel(Canvas& c, int x, int y, int w, int h, int radius, bool accent = false);

// Anneau de focus anime autour d'un element.
void draw_focus_ring(Canvas& c, int x, int y, int w, int h, int radius, uint64_t now_ms, uint32_t color,
                     float alpha = 1.0f);

// Icone + bouton de manette dans une pastille (aide visuelle).
void draw_hint(Canvas& c, int x, int y, PadGlyph glyph, const std::string& text, uint32_t color, int size = 20);

// Pastille arrondie simple.
void draw_pill(Canvas& c, int x, int y, int w, int h, uint32_t fill, float fill_alpha, uint32_t border,
               float border_alpha, const std::string& text, uint32_t text_color, int text_size,
               FontFace face = FontFace::Body, TextAlign align = TextAlign::Center);

// Petites etoiles a quatre branches (decor / mascotte).
void draw_sparkle(Canvas& c, float cx, float cy, float size, uint32_t color, float alpha = 1.0f);

}  // namespace ui
}  // namespace apollon
