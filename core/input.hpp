// Lecture des boutons manette : detection des fronts montants (appui).
#pragma once

#include <cstdint>
#include <string>

namespace apollon {

inline constexpr uint32_t kPadCross = 0x4000u;
inline constexpr uint32_t kPadCircle = 0x2000u;
inline constexpr uint32_t kPadSquare = 0x8000u;
inline constexpr uint32_t kPadTriangle = 0x1000u;
inline constexpr uint32_t kPadUp = 0x0010u;
inline constexpr uint32_t kPadRight = 0x0020u;
inline constexpr uint32_t kPadDown = 0x0040u;
inline constexpr uint32_t kPadLeft = 0x0080u;
inline constexpr uint32_t kPadOptions = 0x0008u;
inline constexpr uint32_t kPadL1 = 0x0400u;
inline constexpr uint32_t kPadR1 = 0x0800u;

// Un bouton "presse" = bit present maintenant et absent au tour precedent.
class ButtonTracker {
public:
    uint32_t pressed(uint32_t mask);
    uint32_t held() const { return prev_; }
    void reset() { prev_ = 0; }

private:
    uint32_t prev_ = 0;
};

// "Croix", "Rond", "Croix+Rond", "" si aucun bouton connu.
std::string button_names(uint32_t mask);

}  // namespace apollon
