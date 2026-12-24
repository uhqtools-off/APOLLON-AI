#include "platform/ps4_keyboard.hpp"

#include <cstring>
#include <orbis/Keyboard.h>
#include <orbis/Sysmodule.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>

#include "core/text.hpp"

namespace apollon {

namespace {
constexpr int kMaxKeys = 32;

// Espace et ASCII imprimable acceptes ; accents courants replies en ASCII (meme rendu que l'interface).
bool append_key_char(std::string& out, int32_t cp) {
    if (cp < 0 || cp > 0x10FFFF) {
        return false;
    }
    if (cp == ' ') {
        out.push_back(' ');
        return true;
    }
    if (cp >= 0x21 && cp <= 0x7E) {
        out.push_back(static_cast<char>(cp));
        return true;
    }
    if (cp > 0x7E) {
        const char folded = fold_codepoint_ascii(static_cast<unsigned int>(cp));
        if (folded != '\0' && static_cast<unsigned char>(folded) >= 0x20u) {
            out.push_back(folded);
            return true;
        }
    }
    return false;
}
}  // namespace

Ps4Keyboard::Ps4Keyboard(Log& log) : log_(log) {}

Ps4Keyboard::~Ps4Keyboard() {
    shutdown();
}

void Ps4Keyboard::close_handle() {
    if (handle_ >= 0) {
        sceKeyboardClose(handle_);
        log_.printf("APOLLON clavier: fermeture du handle %d", handle_);
        handle_ = -1;
    }
    prev_count_ = 0;
    read_errors_ = 0;
    backspace_down_prev_ = false;
    backspace_next_repeat_ms_ = 0;
}

void Ps4Keyboard::shutdown() {
    close_handle();
}

void Ps4Keyboard::ensure_ready(uint64_t now_ms) {
    if (handle_ >= 0) {
        return;
    }
    if (last_attempt_ms_ != 0 && now_ms >= last_attempt_ms_ && now_ms - last_attempt_ms_ < 3000) {
        return;
    }
    last_attempt_ms_ = now_ms;

    // Chargement paresseux : seulement quand le joueur ouvre l'editeur de cle ou l'assistant IA.
    if (!load_tried_) {
        load_tried_ = true;
        const int32_t mod = sceSysmoduleLoadModule(ORBIS_SYSMODULE_KEYBOARD);
        log_.printf("APOLLON clavier: sceSysmoduleLoadModule(KEYBOARD) rc=0x%08X", static_cast<unsigned>(mod));
        if (mod != 0) {
            const uint32_t mod2 = sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_KEYBOARD);
            log_.printf("APOLLON clavier: sceSysmoduleLoadModuleInternal(KEYBOARD) rc=0x%08X", static_cast<unsigned>(mod2));
        }
    }
    if (!init_ok_) {
        ++init_attempts_;
        const int32_t rc_init = sceKeyboardInit();
        init_ok_ = (rc_init == 0);
        if (init_attempts_ <= 2 || init_attempts_ % 20 == 0) {
            log_.printf("APOLLON clavier: sceKeyboardInit rc=0x%08X (tentative #%d)", static_cast<unsigned>(rc_init),
                        init_attempts_);
        }
    }
    if (!init_ok_) {
        if (!fail_logged_) {
            log_.line("APOLLON clavier: initialisation impossible, clavier USB inactif");
            fail_logged_ = true;
        }
        return;
    }

    int32_t user = -1;
    const int32_t rc_fg = sceUserServiceGetForegroundUser(&user);
    if (rc_fg < 0 || user < 0) {
        int32_t initial = -1;
        const int32_t rc_in = sceUserServiceGetInitialUser(&initial);
        if (rc_in >= 0 && initial >= 0) {
            user = initial;
        }
    }
    if (user < 0) {
        user = 0xFF;
    }
    ++open_attempts_;
    const int32_t handle = sceKeyboardOpen(user, 0, 0, nullptr);
    if (handle >= 0) {
        handle_ = handle;
        read_errors_ = 0;
        prev_count_ = 0;
        fail_logged_ = false;
        first_key_logged_ = false;
        log_.printf("APOLLON clavier: pret (handle=%d, user=%d)", handle_, user);
    } else {
        if (open_attempts_ <= 2 || open_attempts_ % 20 == 0) {
            log_.printf("APOLLON clavier: sceKeyboardOpen(user=%d) handle=%d (tentative #%d)", user, handle,
                        open_attempts_);
        }
        if (!fail_logged_) {
            log_.line("APOLLON clavier: aucun clavier USB detecte (le clavier virtuel reste actif)");
            fail_logged_ = true;
        }
    }
}

KeyboardInput Ps4Keyboard::read() {
    KeyboardInput out;
    const uint64_t now_ms = sceKernelGetProcessTime() / 1000ull;
    ensure_ready(now_ms);
    if (handle_ < 0) {
        return out;
    }

    OrbisKeyboardData data;
    std::memset(&data, 0, sizeof(data));
    const int32_t rc = sceKeyboardReadState(handle_, &data);
    if (rc < 0) {
        ++read_errors_;
        if (read_errors_ <= 3 || read_errors_ % 120 == 0) {
            log_.printf("APOLLON clavier: sceKeyboardReadState ECHEC rc=0x%08X (erreur #%d)", static_cast<unsigned>(rc),
                        read_errors_);
        }
        if (read_errors_ >= 10) {
            log_.printf("APOLLON clavier: fermeture du handle %d apres %d erreurs, nouvelle tentative dans 3 s", handle_,
                        read_errors_);
            close_handle();
            last_attempt_ms_ = now_ms;
        }
        return out;
    }
    read_errors_ = 0;

    int count = data.nkeys;
    if (count < 0) {
        count = 0;
    }
    if (count > kMaxKeys) {
        count = kMaxKeys;
    }
    uint16_t current[kMaxKeys] = {};
    int n = 0;
    for (int i = 0; i < count; ++i) {
        const uint16_t kc = data.keycodes[i];
        if (kc == 0) {
            break;
        }
        bool dup = false;
        for (int j = 0; j < n; ++j) {
            if (current[j] == kc) {
                dup = true;
                break;
            }
        }
        if (!dup) {
            current[n++] = kc;
        }
    }

    // Fronts montants : une touche maintenue ne produit qu'un seul evenement.
    for (int i = 0; i < n; ++i) {
        const uint16_t kc = current[i];
        bool was_down = false;
        for (int j = 0; j < prev_count_; ++j) {
            if (prev_keys_[j] == kc) {
                was_down = true;
                break;
            }
        }
        if (was_down) {
            continue;
        }
        if (kc == ORBIS_KEYBOARD_KEY_ESCAPE) {
            out.cancel = true;
            continue;
        }
        if (kc == ORBIS_KEYBOARD_KEY_BACKSPACE) {
            ++out.backspaces;
            continue;
        }
        if (kc == ORBIS_KEYBOARD_KEY_RETURN) {
            out.submit = true;
            continue;
        }
        OrbisKeyboardKey2Char k2c;
        std::memset(&k2c, 0, sizeof(k2c));
        const int32_t rc_map = sceKeyboardGetKey2Char(handle_, false, static_cast<int32_t>(data.locks),
                                                      static_cast<int32_t>(data.mods), static_cast<int32_t>(kc), &k2c);
        if (rc_map < 0 || k2c.ok == 0) {
            continue;
        }
        const int ch = k2c.keycode;
        if (ch == ORBIS_KEYBOARD_CHAR_BACKSPACE) {
            ++out.backspaces;
        } else if (ch == ORBIS_KEYBOARD_CHAR_RETURN || ch == '\r') {
            out.submit = true;
        } else {
            append_key_char(out.text, ch);
        }
    }

    // Retour arriere maintenu : repetition apres 420 ms, puis toutes les 55 ms.
    bool backspace_down = false;
    for (int i = 0; i < n; ++i) {
        if (current[i] == ORBIS_KEYBOARD_KEY_BACKSPACE) {
            backspace_down = true;
            break;
        }
    }
    if (backspace_down) {
        if (!backspace_down_prev_) {
            backspace_next_repeat_ms_ = now_ms + 420;
        } else if (now_ms >= backspace_next_repeat_ms_) {
            ++out.backspaces;
            backspace_next_repeat_ms_ = now_ms + 55;
        }
    } else {
        backspace_next_repeat_ms_ = 0;
    }
    backspace_down_prev_ = backspace_down;

    prev_count_ = n;
    for (int i = 0; i < n; ++i) {
        prev_keys_[i] = current[i];
    }

    if (!first_key_logged_ && (!out.text.empty() || out.backspaces > 0 || out.submit || out.cancel)) {
        first_key_logged_ = true;
        log_.printf("APOLLON clavier: premiere touche recue (texte=%d, retours=%d)", static_cast<int>(out.text.size()),
                    out.backspaces);
    }
    return out;
}

}  // namespace apollon
