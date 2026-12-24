// Manette PS4 : ouverture robuste, relecture tolerante, boutons lus meme si connected == 0.
#pragma once

#include <cstdint>

#include "app/app.hpp"
#include "core/log.hpp"

namespace apollon {

class Ps4Pad {
public:
    explicit Ps4Pad(Log& log);
    ~Ps4Pad();
    Ps4Pad(const Ps4Pad&) = delete;
    Ps4Pad& operator=(const Ps4Pad&) = delete;

    PadReading read();
    void shutdown();
    bool opened() const { return handle_ >= 0; }
    int32_t handle() const { return handle_; }
    int32_t user() const { return preferred_user_; }

private:
    void init_once();
    void open_handle();

    Log& log_;
    bool inited_ = false;
    bool first_read_ = true;
    int32_t handle_ = -1;
    int32_t preferred_user_ = 0xFF;
    uint64_t last_open_attempt_ms_ = 0;
    int read_errors_ = 0;
};

}  // namespace apollon
