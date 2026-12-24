#include "core/input.hpp"

#include "core/text.hpp"

namespace apollon {

uint32_t ButtonTracker::pressed(uint32_t mask) {
    const uint32_t rising = mask & ~prev_;
    prev_ = mask;
    return rising;
}

std::string button_names(uint32_t mask) {
    struct Named {
        uint32_t bit;
        const char* name;
    };
    static const Named kNames[] = {
        {kPadCross, "Croix"},     {kPadCircle, "Rond"},   {kPadSquare, "Carre"},
        {kPadTriangle, "Triangle"}, {kPadOptions, "Options"}, {kPadUp, "Haut"},
        {kPadDown, "Bas"},        {kPadLeft, "Gauche"},   {kPadRight, "Droite"},
        {kPadL1, "L1"},           {kPadR1, "R1"},
    };
    std::string out;
    uint32_t known = 0;
    for (const Named& n : kNames) {
        if ((mask & n.bit) != 0) {
            if (!out.empty()) {
                out += "+";
            }
            out += n.name;
            known |= n.bit;
        }
    }
    const uint32_t rest = mask & ~known;
    if (rest != 0) {
        if (!out.empty()) {
            out += "+";
        }
        out += "0x" + hex_u32(rest);
    }
    return out;
}

}  // namespace apollon
