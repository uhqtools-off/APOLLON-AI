// Rendu PS4 : SceVideoOut, memoire directe, double tampon, evenement de flip.
#pragma once

#include <cstdint>
#include <sys/types.h>

#include "core/canvas.hpp"
#include "core/log.hpp"

namespace apollon {

class Ps4Video {
public:
    explicit Ps4Video(Log& log);
    ~Ps4Video();
    Ps4Video(const Ps4Video&) = delete;
    Ps4Video& operator=(const Ps4Video&) = delete;

    bool open();
    void close();
    bool opened() const { return opened_; }

    // Canevas associe au tampon arriere courant (nullptr si non ouvert).
    Canvas* begin();
    // Affiche le tampon courant et attend la synchro (100 ms max).
    bool flip();

private:
    Log& log_;
    bool opened_ = false;
    bool buffers_registered_ = false;
    int32_t video_handle_ = -1;
    uint64_t equeue_ = 0;
    void* buffers_ = nullptr;
    off_t direct_off_ = 0;
    size_t direct_size_ = 0;
    uint32_t active_ = 0;
    uint32_t frame_count_ = 0;
    int flip_errors_ = 0;
    int wait_errors_ = 0;
    Canvas canvas_;
};

}  // namespace apollon
