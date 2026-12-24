// Canevas 1920x1080 (XRGB, bit 31 a 1) : rendu vectoriel lisse, texte antialiase, icones.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/font.hpp"

namespace apollon {

namespace colors {
inline constexpr uint32_t kMark = 0x80000000u;
inline constexpr uint32_t kBlack = 0x80000000u | 0x000000u;
inline constexpr uint32_t kWhite = 0x80000000u | 0xFFFFFFu;
inline constexpr uint32_t kBg = 0x80000000u | 0x050816u;
inline constexpr uint32_t kBgDeep = 0x80000000u | 0x030510u;
inline constexpr uint32_t kBgBottom = 0x80000000u | 0x0A142Cu;
inline constexpr uint32_t kPanel = 0x80000000u | 0x101B33u;
inline constexpr uint32_t kPanelLight = 0x80000000u | 0x172744u;
inline constexpr uint32_t kBorder = 0x80000000u | 0x2B3E63u;
inline constexpr uint32_t kText = 0x80000000u | 0xF2F6FFu;
inline constexpr uint32_t kMuted = 0x80000000u | 0x9AAECFu;
inline constexpr uint32_t kDim = 0x80000000u | 0x667A9Eu;
inline constexpr uint32_t kCyan = 0x80000000u | 0x22D3EEu;
inline constexpr uint32_t kCyanSoft = 0x80000000u | 0x7DE9FAu;
inline constexpr uint32_t kBlue = 0x80000000u | 0x5B9DFFu;
inline constexpr uint32_t kViolet = 0x80000000u | 0xA78BFAu;
inline constexpr uint32_t kGreen = 0x80000000u | 0x34D399u;
inline constexpr uint32_t kAmber = 0x80000000u | 0xFBBF24u;
inline constexpr uint32_t kRed = 0x80000000u | 0xFB7185u;
inline constexpr uint32_t kPink = 0x80000000u | 0xF472B6u;
inline constexpr uint32_t kInk = 0x80000000u | 0x061021u;

inline uint32_t rgb(uint32_t hex) { return 0x80000000u | (hex & 0xFFFFFFu); }
}  // namespace colors

enum class TextAlign { Left, Center, Right };

class Canvas {
public:
    static constexpr int kWidth = 1920;
    static constexpr int kHeight = 1080;

    Canvas();
    ~Canvas();
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;

    // Associe le canevas au tampon de pixels (1920x1080 mots de 32 bits).
    void reset(uint32_t* pixels);
    bool valid() const { return pixels_ != nullptr; }
    const uint32_t* pixels() const { return pixels_; }

    // Trace de texte optionnelle (utilisee par les tests d'interface).
    void set_text_trace(std::vector<std::string>* trace) { trace_ = trace; }

    void blit(const uint32_t* src);
    void clear(uint32_t color);

    // Remplissages.
    void fill_rect(int x, int y, int w, int h, uint32_t color);
    void fill_rect_alpha(int x, int y, int w, int h, uint32_t color, float alpha);
    void fill_vgrad(int x, int y, int w, int h, uint32_t top, uint32_t bottom, float alpha = 1.0f);
    void fill_round_rect(int x, int y, int w, int h, int radius, uint32_t color, float alpha = 1.0f);
    void fill_round_rect_grad(int x, int y, int w, int h, int radius, uint32_t top, uint32_t bottom,
                              float alpha = 1.0f);
    void stroke_round_rect(int x, int y, int w, int h, int radius, float width, uint32_t color,
                           float alpha = 1.0f);

    // Formes lisses.
    void fill_circle(float cx, float cy, float r, uint32_t color, float alpha = 1.0f);
    void stroke_circle(float cx, float cy, float r, float width, uint32_t color, float alpha = 1.0f);
    void fill_ellipse(float cx, float cy, float rx, float ry, uint32_t color, float alpha = 1.0f);
    void stroke_ellipse(float cx, float cy, float rx, float ry, float width, uint32_t color,
                        float alpha = 1.0f);
    void ring_arc(float cx, float cy, float r, float width, float a0, float a1, uint32_t color,
                  float alpha = 1.0f);
    void line(float x0, float y0, float x1, float y1, float width, uint32_t color, float alpha = 1.0f);
    void radial_glow(float cx, float cy, float radius, uint32_t color, float strength);

    // Texte vectoriel antialiase. y = haut de la ligne (la ligne de base est a y + 0.78 * size).
    int text(int x, int y, const std::string& utf8, uint32_t color, int size, FontFace face = FontFace::Body,
             TextAlign align = TextAlign::Left, float alpha = 1.0f);
    int text_width(const std::string& utf8, int size, FontFace face = FontFace::Body) const;

private:
    void blend_pixel(int x, int y, uint32_t color, float a);
    void fill_span_alpha(int x0, int x1, int y, uint32_t color, float alpha);
    const GlyphBitmap* glyph(char ch, FontFace face, int px);

    struct GlyphCacheEntry {
        uint32_t key = 0;
        GlyphBitmap bitmap;
    };

    uint32_t* pixels_ = nullptr;
    std::vector<std::string>* trace_ = nullptr;
    std::vector<GlyphCacheEntry> glyphs_;
    int traced_glyphs_ = 0;
};

}  // namespace apollon
