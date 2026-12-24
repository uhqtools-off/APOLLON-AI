// Tables partagees entre la logique (app.cpp) et le rendu (screens.cpp) :
// disposition du clavier virtuel et metadonnees des 10 applications du menu.
#pragma once

#include <cstdint>

#include "app/ui.hpp"
#include "core/i18n.hpp"

namespace apollon {

// 3 modes (minuscules, majuscules, chiffres/symboles) x 3 rangees x 10 touches.
inline constexpr const char* kKeyboardRows[3][3][10] = {
    {
        {"a", "b", "c", "d", "e", "f", "g", "h", "i", "j"},
        {"k", "l", "m", "n", "o", "p", "q", "r", "s", "t"},
        {"u", "v", "w", "x", "y", "z", "_", "-", ".", "/"},
    },
    {
        {"A", "B", "C", "D", "E", "F", "G", "H", "I", "J"},
        {"K", "L", "M", "N", "O", "P", "Q", "R", "S", "T"},
        {"U", "V", "W", "X", "Y", "Z", "_", "-", ".", "/"},
    },
    {
        {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"},
        {"!", "@", "#", "$", "%", "^", "&", "*", "(", ")"},
        {"+", "=", "[", "]", "{", "}", ":", ";", "?", "~"},
    },
};

inline constexpr int kKeyboardLayoutCount = 3;

// Disposition suivante : minuscules -> majuscules -> chiffres/symboles -> minuscules.
inline constexpr int next_keyboard_layout(int layout) {
    return (layout + 1) % kKeyboardLayoutCount;
}

// Libelle du bouton de mode : annonce la disposition suivante (ABC, 123 ou abc).
inline Str keyboard_layout_button_label(int layout) {
    return layout == 0 ? Str::KbLetters : (layout == 1 ? Str::KbDigits : Str::KbLower);
}

// Disposition de l'ecran Assistant IA (partagee entre app.cpp et screens.cpp).
namespace chatui {
inline constexpr int kConvX = 104;
inline constexpr int kConvY = 236;
inline constexpr int kConvW = 868;
inline constexpr int kConvH = 468;
inline constexpr int kInnerX = 130;
inline constexpr int kInnerY = 258;
inline constexpr int kInnerW = 816;
inline constexpr int kInnerH = 420;
inline constexpr int kLineH = 30;
inline constexpr int kMaxVisibleLines = 14;  // kInnerH / kLineH
inline constexpr int kDraftX = 104;
inline constexpr int kDraftY = 720;
inline constexpr int kDraftW = 868;
inline constexpr int kDraftH = 108;
inline constexpr int kDraftTextX = 138;
inline constexpr int kDraftTextY = 754;
inline constexpr int kDraftLineH = 29;
inline constexpr int kKbX = 988;
inline constexpr int kKbY = 236;
inline constexpr int kKbW = 828;
inline constexpr int kKbH = 592;
inline constexpr int kKeyX0 = 1010;
inline constexpr int kKeyY0 = 282;
inline constexpr int kKeyW = 72;
inline constexpr int kKeyH = 90;
inline constexpr int kKeyGapX = 7;
inline constexpr int kKeyGapY = 16;
inline constexpr int kActionY = 662;
inline constexpr int kActionH = 82;
inline constexpr int kActionX[4] = {1010, 1162, 1374, 1581};
inline constexpr int kActionW[4] = {140, 200, 195, 212};
inline constexpr int kMaxChars = 1000;
}  // namespace chatui

enum class MenuTarget { None, Home, System, Activity, Settings, Chat };

struct MenuEntry {
    ui::Icon icon;
    uint32_t accent;
    Str name;
    Str desc;
    MenuTarget target;
    bool live;
};

inline constexpr MenuEntry kMenuEntries[10] = {
    {ui::Icon::Sparkles, colors::kCyan, Str::AppAssistant, Str::DescAssistant, MenuTarget::Chat, true},
    {ui::Icon::Cpu, colors::kViolet, Str::AppAgent, Str::DescAgent, MenuTarget::None, false},
    {ui::Icon::Folder, colors::kBlue, Str::AppFiles, Str::DescFiles, MenuTarget::None, false},
    {ui::Icon::Terminal, colors::kCyanSoft, Str::AppConsole, Str::DescConsole, MenuTarget::System, true},
    {ui::Icon::Database, colors::kPink, Str::AppMemory, Str::DescMemory, MenuTarget::None, false},
    {ui::Icon::Activity, colors::kBlue, Str::AppActivity, Str::DescActivity, MenuTarget::Activity, true},
    {ui::Icon::Bolt, colors::kAmber, Str::AppPlugins, Str::DescPlugins, MenuTarget::None, false},
    {ui::Icon::Globe, colors::kCyan, Str::AppWeb, Str::DescWeb, MenuTarget::None, false},
    {ui::Icon::Book, colors::kGreen, Str::AppAcademy, Str::DescAcademy, MenuTarget::None, false},
    {ui::Icon::Settings, colors::kCyanSoft, Str::AppSettings, Str::DescSettings, MenuTarget::Settings, true},
};

}  // namespace apollon
