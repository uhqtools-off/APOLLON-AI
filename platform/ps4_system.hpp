// Services systeme PS4 : horloge, pauses, entropie, dialogue systeme, sortie vers le menu.
#pragma once

#include <cstdint>
#include <string>

namespace apollon {

uint64_t monotonic_ms();
void sleep_ms(int ms);
uint64_t entropy_seed();

// Dialogue systeme (OK) : utilise seulement en cas d'erreur ou de code de sortie non nul.
void show_dialog(const std::string& message);

// Quitte l'application et revient au menu PS4 (ne revient jamais).
[[noreturn]] void exit_to_menu();

}  // namespace apollon
