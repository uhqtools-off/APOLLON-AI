// Orbi, la mascotte robot d'Apollon : dessin vectoriel anime (yeux, antenne, bras, poses).
#pragma once

#include <cstdint>

#include "core/canvas.hpp"

namespace apollon {

enum class MascotMood { Idle, Happy, Thinking, Sad, Waving };

struct MascotState {
    uint64_t now_ms = 0;
    MascotMood mood = MascotMood::Idle;
    float scale = 1.0f;
    uint32_t accent = colors::kCyan;
    bool sparkle = false;
};

// Dessine Orbi centre sur (cx, cy) : cy est le centre du corps (la plateforme est ~150 px plus bas).
void draw_mascot(Canvas& c, float cx, float cy, const MascotState& state);

}  // namespace apollon
