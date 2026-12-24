#include "core/canvas.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>

#include "core/text.hpp"
#include "core/trace.hpp"

namespace apollon {

namespace {

inline float clamp01(float v) {
    if (v < 0.0f) {
        return 0.0f;
    }
    if (v > 1.0f) {
        return 1.0f;
    }
    return v;
}

inline uint32_t lerp_color(uint32_t a, uint32_t b, float t) {
    const float ia = 1.0f - t;
    const int r = static_cast<int>(((a >> 16) & 0xFFu) * ia + ((b >> 16) & 0xFFu) * t + 0.5f);
    const int g = static_cast<int>(((a >> 8) & 0xFFu) * ia + ((b >> 8) & 0xFFu) * t + 0.5f);
    const int bl = static_cast<int>((a & 0xFFu) * ia + (b & 0xFFu) * t + 0.5f);
    return colors::kMark | (static_cast<uint32_t>(r) << 16) | (static_cast<uint32_t>(g) << 8) |
           static_cast<uint32_t>(bl);
}

inline uint32_t blend_rgb(uint32_t dst, uint32_t src, float a) {
    if (a <= 0.0f) {
        return dst;
    }
    if (a >= 1.0f) {
        return colors::kMark | (src & 0xFFFFFFu);
    }
    const int sr = static_cast<int>((src >> 16) & 0xFFu);
    const int sg = static_cast<int>((src >> 8) & 0xFFu);
    const int sb = static_cast<int>(src & 0xFFu);
    const int dr = static_cast<int>((dst >> 16) & 0xFFu);
    const int dg = static_cast<int>((dst >> 8) & 0xFFu);
    const int db = static_cast<int>(dst & 0xFFu);
    const int r = dr + static_cast<int>((sr - dr) * a);
    const int g = dg + static_cast<int>((sg - dg) * a);
    const int b = db + static_cast<int>((sb - db) * a);
    return colors::kMark | (static_cast<uint32_t>(r & 0xFF) << 16) | (static_cast<uint32_t>(g & 0xFF) << 8) |
           static_cast<uint32_t>(b & 0xFF);
}

inline float dist_segment(float px, float py, float ax, float ay, float bx, float by) {
    const float vx = bx - ax;
    const float vy = by - ay;
    const float wx = px - ax;
    const float wy = py - ay;
    const float len2 = vx * vx + vy * vy;
    float t = 0.0f;
    if (len2 > 1e-9f) {
        t = (wx * vx + wy * vy) / len2;
        t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    }
    const float dx = px - (ax + vx * t);
    const float dy = py - (ay + vy * t);
    return std::sqrt(dx * dx + dy * dy);
}

constexpr int kMaxGlyphSize = 240;
constexpr float kPi = 3.14159265358979323846f;

}  // namespace

Canvas::Canvas() = default;
Canvas::~Canvas() = default;

void Canvas::reset(uint32_t* pixels) {
    pixels_ = pixels;
}

void Canvas::blend_pixel(int x, int y, uint32_t color, float a) {
    if (pixels_ == nullptr || a <= 0.0f || x < 0 || y < 0 || x >= kWidth || y >= kHeight) {
        return;
    }
    const std::size_t idx = static_cast<std::size_t>(y) * static_cast<std::size_t>(kWidth) +
                            static_cast<std::size_t>(x);
    pixels_[idx] = blend_rgb(pixels_[idx], color, a);
}

void Canvas::fill_span_alpha(int x0, int x1, int y, uint32_t color, float alpha) {
    if (pixels_ == nullptr || y < 0 || y >= kHeight) {
        return;
    }
    if (x0 < 0) {
        x0 = 0;
    }
    if (x1 > kWidth) {
        x1 = kWidth;
    }
    if (x0 >= x1 || alpha <= 0.0f) {
        return;
    }
    uint32_t* row = pixels_ + static_cast<std::size_t>(y) * static_cast<std::size_t>(kWidth);
    if (alpha >= 0.999f) {
        const uint32_t opaque = colors::kMark | (color & 0xFFFFFFu);
        for (int x = x0; x < x1; ++x) {
            row[x] = opaque;
        }
        return;
    }
    for (int x = x0; x < x1; ++x) {
        row[x] = blend_rgb(row[x], color, alpha);
    }
}

void Canvas::blit(const uint32_t* src) {
    if (pixels_ == nullptr || src == nullptr) {
        return;
    }
    std::memcpy(pixels_, src, static_cast<std::size_t>(kWidth) * static_cast<std::size_t>(kHeight) * sizeof(uint32_t));
}

void Canvas::clear(uint32_t color) {
    if (pixels_ == nullptr) {
        return;
    }
    const uint32_t opaque = colors::kMark | (color & 0xFFFFFFu);
    std::fill(pixels_, pixels_ + static_cast<std::size_t>(kWidth) * static_cast<std::size_t>(kHeight), opaque);
}

void Canvas::fill_rect(int x, int y, int w, int h, uint32_t color) {
    if (pixels_ == nullptr || w <= 0 || h <= 0) {
        return;
    }
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > kWidth ? kWidth : x + w;
    int y1 = y + h > kHeight ? kHeight : y + h;
    const uint32_t opaque = colors::kMark | (color & 0xFFFFFFu);
    for (int py = y0; py < y1; ++py) {
        uint32_t* row = pixels_ + static_cast<std::size_t>(py) * static_cast<std::size_t>(kWidth);
        for (int px = x0; px < x1; ++px) {
            row[px] = opaque;
        }
    }
}

void Canvas::fill_rect_alpha(int x, int y, int w, int h, uint32_t color, float alpha) {
    if (pixels_ == nullptr || w <= 0 || h <= 0 || alpha <= 0.0f) {
        return;
    }
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > kWidth ? kWidth : x + w;
    int y1 = y + h > kHeight ? kHeight : y + h;
    for (int py = y0; py < y1; ++py) {
        fill_span_alpha(x0, x1, py, color, alpha);
    }
}

void Canvas::fill_vgrad(int x, int y, int w, int h, uint32_t top, uint32_t bottom, float alpha) {
    if (pixels_ == nullptr || w <= 0 || h <= 0 || alpha <= 0.0f) {
        return;
    }
    int x0 = x < 0 ? 0 : x;
    int x1 = x + w > kWidth ? kWidth : x + w;
    int y0 = y < 0 ? 0 : y;
    int y1 = y + h > kHeight ? kHeight : y + h;
    for (int py = y0; py < y1; ++py) {
        const float t = static_cast<float>(py - y + 0.5f) / static_cast<float>(h);
        const uint32_t c = lerp_color(top, bottom, t);
        fill_span_alpha(x0, x1, py, c, alpha);
    }
}

void Canvas::fill_round_rect(int x, int y, int w, int h, int radius, uint32_t color, float alpha) {
    fill_round_rect_grad(x, y, w, h, radius, color, color, alpha);
}

void Canvas::fill_round_rect_grad(int x, int y, int w, int h, int radius, uint32_t top, uint32_t bottom,
                                  float alpha) {
    if (pixels_ == nullptr || w <= 0 || h <= 0 || alpha <= 0.0f) {
        return;
    }
    int r = radius;
    if (r < 0) {
        r = 0;
    }
    if (r > w / 2) {
        r = w / 2;
    }
    if (r > h / 2) {
        r = h / 2;
    }
    const int y0 = y < 0 ? 0 : y;
    const int y1 = y + h > kHeight ? kHeight : y + h;
    const float rf = static_cast<float>(r);
    for (int py = y0; py < y1; ++py) {
        const float cy = static_cast<float>(py) + 0.5f;
        float inset = 0.0f;
        if (r > 0) {
            float d = 0.0f;
            if (cy < static_cast<float>(y + r)) {
                d = static_cast<float>(y + r) - cy;
            } else if (cy > static_cast<float>(y + h - r)) {
                d = cy - static_cast<float>(y + h - r);
            }
            if (d > 0.0f) {
                if (d > rf) {
                    continue;
                }
                inset = rf - std::sqrt(std::max(0.0f, rf * rf - d * d));
            }
        }
        const float xl = static_cast<float>(x) + inset;
        const float xr = static_cast<float>(x + w) - inset;
        if (xr <= xl) {
            continue;
        }
        const float t = static_cast<float>(py - y) / static_cast<float>(h);
        const uint32_t c = lerp_color(top, bottom, t);
        const int ix0 = static_cast<int>(std::floor(xl));
        const int ix1 = static_cast<int>(std::floor(xr));
        for (int px = ix0; px <= ix1; ++px) {
            if (px < 0 || px >= kWidth) {
                continue;
            }
            const float l = std::max(xl, static_cast<float>(px));
            const float rr = std::min(xr, static_cast<float>(px + 1));
            const float cov = rr - l;
            if (cov <= 0.0f) {
                continue;
            }
            blend_pixel(px, py, c, alpha * cov);
        }
    }
}

void Canvas::stroke_round_rect(int x, int y, int w, int h, int radius, float width, uint32_t color, float alpha) {
    if (w <= 0 || h <= 0) {
        return;
    }
    int r = radius;
    if (r < 0) {
        r = 0;
    }
    if (r > w / 2) {
        r = w / 2;
    }
    if (r > h / 2) {
        r = h / 2;
    }
    const float fx = static_cast<float>(x);
    const float fy = static_cast<float>(y);
    const float fw = static_cast<float>(w);
    const float fh = static_cast<float>(h);
    const float rf = static_cast<float>(r);
    // Cotes droites.
    line(fx + rf, fy, fx + fw - rf, fy, width, color, alpha);
    line(fx + rf, fy + fh, fx + fw - rf, fy + fh, width, color, alpha);
    line(fx, fy + rf, fx, fy + fh - rf, width, color, alpha);
    line(fx + fw, fy + rf, fx + fw, fy + fh - rf, width, color, alpha);
    if (r <= 0) {
        return;
    }
    // Coins : arcs de 90 degres.
    auto corner = [&](float cx, float cy, float a0) {
        const int n = std::max(4, r / 2);
        float px = cx + rf * std::cos(a0 * kPi / 180.0f);
        float py = cy + rf * std::sin(a0 * kPi / 180.0f);
        for (int i = 1; i <= n; ++i) {
            const float a = (a0 + 90.0f * static_cast<float>(i) / static_cast<float>(n)) * kPi / 180.0f;
            const float nx = cx + rf * std::cos(a);
            const float ny = cy + rf * std::sin(a);
            line(px, py, nx, ny, width, color, alpha);
            px = nx;
            py = ny;
        }
    };
    corner(fx + rf, fy + rf, 180.0f);
    corner(fx + fw - rf, fy + rf, 270.0f);
    corner(fx + fw - rf, fy + fh - rf, 0.0f);
    corner(fx + rf, fy + fh - rf, 90.0f);
}

void Canvas::fill_circle(float cx, float cy, float r, uint32_t color, float alpha) {
    fill_ellipse(cx, cy, r, r, color, alpha);
}

void Canvas::stroke_circle(float cx, float cy, float r, float width, uint32_t color, float alpha) {
    stroke_ellipse(cx, cy, r, r, width, color, alpha);
}

void Canvas::fill_ellipse(float cx, float cy, float rx, float ry, uint32_t color, float alpha) {
    if (pixels_ == nullptr || rx <= 0.0f || ry <= 0.0f || alpha <= 0.0f) {
        return;
    }
    const int x0 = std::max(0, static_cast<int>(std::floor(cx - rx - 1.5f)));
    const int x1 = std::min(kWidth - 1, static_cast<int>(std::ceil(cx + rx + 1.5f)));
    const int y0 = std::max(0, static_cast<int>(std::floor(cy - ry - 1.5f)));
    const int y1 = std::min(kHeight - 1, static_cast<int>(std::ceil(cy + ry + 1.5f)));
    const float min_r = std::min(rx, ry);
    for (int py = y0; py <= y1; ++py) {
        const float dy = (static_cast<float>(py) + 0.5f - cy) / ry;
        for (int px = x0; px <= x1; ++px) {
            const float dx = (static_cast<float>(px) + 0.5f - cx) / rx;
            const float f = std::sqrt(dx * dx + dy * dy);
            const float cov = clamp01(0.5f + (1.0f - f) * min_r);
            if (cov > 0.0f) {
                blend_pixel(px, py, color, alpha * cov);
            }
        }
    }
}

void Canvas::stroke_ellipse(float cx, float cy, float rx, float ry, float width, uint32_t color, float alpha) {
    if (pixels_ == nullptr || rx <= 0.0f || ry <= 0.0f || width <= 0.0f || alpha <= 0.0f) {
        return;
    }
    const float half = width * 0.5f;
    const int x0 = std::max(0, static_cast<int>(std::floor(cx - rx - half - 2.0f)));
    const int x1 = std::min(kWidth - 1, static_cast<int>(std::ceil(cx + rx + half + 2.0f)));
    const int y0 = std::max(0, static_cast<int>(std::floor(cy - ry - half - 2.0f)));
    const int y1 = std::min(kHeight - 1, static_cast<int>(std::ceil(cy + ry + half + 2.0f)));
    const float min_r = std::min(rx, ry);
    for (int py = y0; py <= y1; ++py) {
        const float dy = (static_cast<float>(py) + 0.5f - cy) / ry;
        for (int px = x0; px <= x1; ++px) {
            const float dx = (static_cast<float>(px) + 0.5f - cx) / rx;
            const float f = std::sqrt(dx * dx + dy * dy);
            const float sd = std::fabs((f - 1.0f) * min_r) - half;
            const float cov = clamp01(0.5f - sd);
            if (cov > 0.0f) {
                blend_pixel(px, py, color, alpha * cov);
            }
        }
    }
}

void Canvas::ring_arc(float cx, float cy, float r, float width, float a0, float a1, uint32_t color, float alpha) {
    if (pixels_ == nullptr || r <= 0.0f || width <= 0.0f || alpha <= 0.0f) {
        return;
    }
    const float half = width * 0.5f;
    const int x0 = std::max(0, static_cast<int>(std::floor(cx - r - half - 2.0f)));
    const int x1 = std::min(kWidth - 1, static_cast<int>(std::ceil(cx + r + half + 2.0f)));
    const int y0 = std::max(0, static_cast<int>(std::floor(cy - r - half - 2.0f)));
    const int y1 = std::min(kHeight - 1, static_cast<int>(std::ceil(cy + r + half + 2.0f)));
    const float sweep = a1 - a0;
    const float dir = sweep >= 0.0f ? 1.0f : -1.0f;
    const float abs_sweep = std::fabs(sweep);
    const bool full = abs_sweep >= 359.5f;
    const float margin = std::atan2(half + 1.0f, std::max(1.0f, r)) * 180.0f / kPi;
    for (int py = y0; py <= y1; ++py) {
        const float dy = static_cast<float>(py) + 0.5f - cy;
        for (int px = x0; px <= x1; ++px) {
            const float dx = static_cast<float>(px) + 0.5f - cx;
            const float d = std::sqrt(dx * dx + dy * dy);
            const float sd = std::fabs(d - r) - half;
            if (sd >= 0.5f) {
                continue;
            }
            if (!full) {
                float ang = std::atan2(dy, dx) * 180.0f / kPi;
                float rel = (ang - a0) * dir;
                while (rel < 0.0f) {
                    rel += 360.0f;
                }
                while (rel >= 360.0f) {
                    rel -= 360.0f;
                }
                if (rel > abs_sweep + margin) {
                    continue;
                }
            }
            const float cov = clamp01(0.5f - sd);
            if (cov > 0.0f) {
                blend_pixel(px, py, color, alpha * cov);
            }
        }
    }
}

void Canvas::line(float x0, float y0, float x1, float y1, float width, uint32_t color, float alpha) {
    if (pixels_ == nullptr || width <= 0.0f || alpha <= 0.0f) {
        return;
    }
    const float half = width * 0.5f;
    const float pad = half + 2.0f;
    const int bx0 = std::max(0, static_cast<int>(std::floor(std::min(x0, x1) - pad)));
    const int bx1 = std::min(kWidth - 1, static_cast<int>(std::ceil(std::max(x0, x1) + pad)));
    const int by0 = std::max(0, static_cast<int>(std::floor(std::min(y0, y1) - pad)));
    const int by1 = std::min(kHeight - 1, static_cast<int>(std::ceil(std::max(y0, y1) + pad)));
    for (int py = by0; py <= by1; ++py) {
        const float fy = static_cast<float>(py) + 0.5f;
        for (int px = bx0; px <= bx1; ++px) {
            const float fx = static_cast<float>(px) + 0.5f;
            const float d = dist_segment(fx, fy, x0, y0, x1, y1);
            const float cov = clamp01(half + 0.5f - d);
            if (cov > 0.0f) {
                blend_pixel(px, py, color, alpha * cov);
            }
        }
    }
}

void Canvas::radial_glow(float cx, float cy, float radius, uint32_t color, float strength) {
    if (pixels_ == nullptr || radius <= 0.0f || strength <= 0.0f) {
        return;
    }
    const int x0 = std::max(0, static_cast<int>(std::floor(cx - radius)));
    const int x1 = std::min(kWidth - 1, static_cast<int>(std::ceil(cx + radius)));
    const int y0 = std::max(0, static_cast<int>(std::floor(cy - radius)));
    const int y1 = std::min(kHeight - 1, static_cast<int>(std::ceil(cy + radius)));
    const float r2 = radius * radius;
    for (int py = y0; py <= y1; ++py) {
        const float dy = static_cast<float>(py) + 0.5f - cy;
        for (int px = x0; px <= x1; ++px) {
            const float dx = static_cast<float>(px) + 0.5f - cx;
            const float d2 = dx * dx + dy * dy;
            if (d2 >= r2) {
                continue;
            }
            const float t = 1.0f - std::sqrt(d2) / radius;
            const float a = strength * t * t;
            if (a > 0.001f) {
                blend_pixel(px, py, color, a);
            }
        }
    }
}

const GlyphBitmap* Canvas::glyph(char ch, FontFace face, int px) {
    if (px < 6) {
        px = 6;
    }
    if (px > kMaxGlyphSize) {
        px = kMaxGlyphSize;
    }
    const unsigned char c = static_cast<unsigned char>(ch);
    const uint32_t key = (static_cast<uint32_t>(face) << 24) | (static_cast<uint32_t>(px) << 8) | c;
    for (const GlyphCacheEntry& entry : glyphs_) {
        if (entry.key == key) {
            return &entry.bitmap;
        }
    }
    const bool traced = traced_glyphs_ < 6;
    if (traced) {
        trace::mark_int("glyph:begin:px", px);
    }
    GlyphBitmap bmp;
    const bool ok = rasterize_glyph(ch, face, px, &bmp);
    if (traced) {
        ++traced_glyphs_;
        trace::mark("glyph:end");
    }
    if (!ok) {
        return nullptr;
    }
    GlyphCacheEntry entry;
    entry.key = key;
    entry.bitmap = std::move(bmp);
    glyphs_.push_back(std::move(entry));
    return &glyphs_.back().bitmap;
}

int Canvas::text_width(const std::string& utf8, int size, FontFace face) const {
    if (size < 6) {
        size = 6;
    }
    if (size > kMaxGlyphSize) {
        size = kMaxGlyphSize;
    }
    const std::size_t nl = utf8.find_first_of("\r\n");
    const std::string line = nl == std::string::npos ? utf8 : utf8.substr(0, nl);
    const std::string folded = fold_to_ascii(line);
    int width = 0;
    for (char ch : folded) {
        width += glyph_advance(ch, face, size);
    }
    return width;
}

int Canvas::text(int x, int y, const std::string& utf8, uint32_t color, int size, FontFace face, TextAlign align,
                 float alpha) {
    if (trace_ != nullptr) {
        trace_->push_back(utf8);
    }
    if (pixels_ == nullptr || size <= 0 || alpha <= 0.0f) {
        return x;
    }
    if (size < 6) {
        size = 6;
    }
    if (size > kMaxGlyphSize) {
        size = kMaxGlyphSize;
    }
    const std::size_t nl = utf8.find_first_of("\r\n");
    const std::string line = nl == std::string::npos ? utf8 : utf8.substr(0, nl);
    const std::string folded = fold_to_ascii(line);
    const int total = text_width(line, size, face);
    int pen = x;
    if (align == TextAlign::Center) {
        pen -= total / 2;
    } else if (align == TextAlign::Right) {
        pen -= total;
    }
    const int baseline = y + static_cast<int>(static_cast<float>(size) * 0.78f + 0.5f);
    for (char ch : folded) {
        if (ch == ' ') {
            pen += glyph_advance(' ', face, size);
            continue;
        }
        const int adv = glyph_advance(ch, face, size);
        const GlyphBitmap* bmp = glyph(ch, face, size);
        if (bmp != nullptr && !bmp->alpha.empty()) {
            const int gx = pen + bmp->left;
            const int gy = baseline + bmp->top;
            const int bw = bmp->width;
            const int bh = bmp->height;
            for (int iy = 0; iy < bh; ++iy) {
                const int py = gy + iy;
                if (py < 0 || py >= kHeight) {
                    continue;
                }
                const uint8_t* row = bmp->alpha.data() + static_cast<std::size_t>(iy) * static_cast<std::size_t>(bw);
                for (int ix = 0; ix < bw; ++ix) {
                    const uint8_t m = row[ix];
                    if (m == 0) {
                        continue;
                    }
                    const int px = gx + ix;
                    if (px < 0 || px >= kWidth) {
                        continue;
                    }
                    const std::size_t idx = static_cast<std::size_t>(py) * static_cast<std::size_t>(kWidth) +
                                            static_cast<std::size_t>(px);
                    pixels_[idx] = blend_rgb(pixels_[idx], color, alpha * (static_cast<float>(m) / 255.0f));
                }
            }
        }
        pen += adv;
    }
    return pen;
}

}  // namespace apollon
