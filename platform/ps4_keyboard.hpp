// Clavier physique USB (SceKeyboard) : saisie directe de la cle API, majuscules via Maj ou Verr. Maj.
// Chargement paresseux : aucune API clavier n'est appelee au lancement de l'application.
#pragma once

#include <cstdint>

#include "app/app.hpp"
#include "core/log.hpp"

namespace apollon {

class Ps4Keyboard {
public:
    explicit Ps4Keyboard(Log& log);
    ~Ps4Keyboard();
    Ps4Keyboard(const Ps4Keyboard&) = delete;
    Ps4Keyboard& operator=(const Ps4Keyboard&) = delete;

    // Evenements nouveaux depuis l'appel precedent (touches fraichement pressees).
    KeyboardInput read();
    void shutdown();

private:
    void ensure_ready(uint64_t now_ms);
    void close_handle();

    Log& log_;
    bool load_tried_ = false;
    bool init_ok_ = false;
    int32_t handle_ = -1;
    uint64_t last_attempt_ms_ = 0;
    int read_errors_ = 0;
    int open_attempts_ = 0;
    int init_attempts_ = 0;
    bool fail_logged_ = false;
    bool first_key_logged_ = false;
    uint16_t prev_keys_[32] = {};
    int prev_count_ = 0;
    bool backspace_down_prev_ = false;
    uint64_t backspace_next_repeat_ms_ = 0;
};

}  // namespace apollon
