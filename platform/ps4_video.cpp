#include "platform/ps4_video.hpp"

#include <cstring>
#include <orbis/VideoOut.h>
#include <orbis/libkernel.h>

namespace apollon {

namespace {
constexpr size_t kFrameBytes = static_cast<size_t>(Canvas::kWidth) * static_cast<size_t>(Canvas::kHeight) * 4u;
constexpr size_t kAlign = 0x200000u;
// 2 tampons arrondis au multiple de 2 Mio : 8 294 400 -> 10 485 760 -> 16 777 216 octets.
constexpr size_t kAllocBytes = 2u * ((kFrameBytes + kAlign - 1u) / kAlign * kAlign);
constexpr uint32_t kPixelFormat = 0x80000000u;  // A8B8G8R8 direct, bit 31 a 1.
}  // namespace

Ps4Video::Ps4Video(Log& log) : log_(log) {}

Ps4Video::~Ps4Video() {
    close();
}

bool Ps4Video::open() {
    if (opened_) {
        return true;
    }
    video_handle_ = sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN, ORBIS_VIDEO_OUT_BUS_MAIN, 0, nullptr);
    log_.printf("APOLLON render: sceVideoOutOpen handle=%d (%s)", video_handle_, video_handle_ >= 0 ? "OK" : "ECHEC");
    if (video_handle_ < 0) {
        video_handle_ = -1;
        return false;
    }

    int32_t rc = sceKernelCreateEqueue(&equeue_, "apollon-flip");
    log_.printf("APOLLON render: sceKernelCreateEqueue rc=0x%08X", static_cast<unsigned>(rc));
    if (rc < 0) {
        equeue_ = 0;
        close();
        return false;
    }
    rc = sceVideoOutAddFlipEvent(equeue_, video_handle_, nullptr);
    log_.printf("APOLLON render: sceVideoOutAddFlipEvent rc=0x%08X", static_cast<unsigned>(rc));
    if (rc < 0) {
        close();
        return false;
    }

    off_t phys = 0;
    rc = sceKernelAllocateDirectMemory(0, static_cast<off_t>(sceKernelGetDirectMemorySize()), kAllocBytes, kAlign, 3,
                                       &phys);
    log_.printf("APOLLON render: sceKernelAllocateDirectMemory taille=%zu align=0x%zX rc=0x%08X", kAllocBytes, kAlign,
                static_cast<unsigned>(rc));
    if (rc < 0) {
        close();
        return false;
    }
    direct_off_ = phys;
    direct_size_ = kAllocBytes;

    void* mapped = nullptr;
    rc = sceKernelMapDirectMemory(&mapped, kAllocBytes, 0x33, 0, phys, kAlign);
    log_.printf("APOLLON render: sceKernelMapDirectMemory rc=0x%08X", static_cast<unsigned>(rc));
    if (rc < 0 || mapped == nullptr) {
        close();
        return false;
    }
    buffers_ = mapped;

    OrbisVideoOutBufferAttribute attr;
    std::memset(&attr, 0, sizeof(attr));
    sceVideoOutSetBufferAttribute(&attr, kPixelFormat, 1, 0, Canvas::kWidth, Canvas::kHeight, Canvas::kWidth);
    void* addresses[2];
    addresses[0] = buffers_;
    addresses[1] = static_cast<uint8_t*>(buffers_) + kFrameBytes;
    rc = sceVideoOutRegisterBuffers(video_handle_, 0, addresses, 2, &attr);
    log_.printf("APOLLON render: sceVideoOutRegisterBuffers format=0x%08X %dx%d pitch=%d rc=0x%08X", kPixelFormat,
                Canvas::kWidth, Canvas::kHeight, Canvas::kWidth, static_cast<unsigned>(rc));
    if (rc < 0) {
        close();
        return false;
    }
    buffers_registered_ = true;

    rc = sceVideoOutSetFlipRate(video_handle_, ORBIS_VIDEO_OUT_FLIP_60HZ);
    log_.printf("APOLLON render: sceVideoOutSetFlipRate rc=0x%08X", static_cast<unsigned>(rc));

    active_ = 0;
    frame_count_ = 0;
    flip_errors_ = 0;
    wait_errors_ = 0;
    canvas_.reset(static_cast<uint32_t*>(buffers_));
    opened_ = true;
    log_.printf("APOLLON render: rendu pret (memoire directe %zu o, 2 tampons, %dx%d)", kAllocBytes, Canvas::kWidth,
                Canvas::kHeight);
    return true;
}

void Ps4Video::close() {
    if (buffers_registered_ && video_handle_ >= 0) {
        sceVideoOutUnregisterBuffers(video_handle_, 0);
        buffers_registered_ = false;
    }
    if (video_handle_ >= 0) {
        sceVideoOutClose(video_handle_);
        video_handle_ = -1;
    }
    if (equeue_ != 0) {
        sceKernelDeleteEqueue(equeue_);
        equeue_ = 0;
    }
    if (direct_size_ != 0) {
        sceKernelReleaseDirectMemory(direct_off_, direct_size_);
        direct_off_ = 0;
        direct_size_ = 0;
    }
    buffers_ = nullptr;
    canvas_.reset(nullptr);
    opened_ = false;
}

Canvas* Ps4Video::begin() {
    if (!opened_) {
        return nullptr;
    }
    return &canvas_;
}

bool Ps4Video::flip() {
    if (!opened_) {
        return false;
    }
    ++frame_count_;
    const int32_t rc = sceVideoOutSubmitFlip(video_handle_, static_cast<int32_t>(active_), ORBIS_VIDEO_OUT_FLIP_VSYNC,
                                             static_cast<int64_t>(frame_count_));
    bool ok = rc >= 0;
    if (!ok) {
        ++flip_errors_;
        if (flip_errors_ <= 3 || flip_errors_ % 120 == 0) {
            log_.printf("APOLLON render: sceVideoOutSubmitFlip ECHEC rc=0x%08X (erreur #%d, image #%u)",
                        static_cast<unsigned>(rc), flip_errors_, frame_count_);
        }
    }

    // Attendre l'evenement de flip (100 ms max), puis verifier le statut sans bloquer.
    OrbisKernelEvent evt;
    std::memset(&evt, 0, sizeof(evt));
    int32_t count = 0;
    OrbisKernelUseconds usec = 100000;
    const int32_t wait_rc = sceKernelWaitEqueue(equeue_, &evt, 1, &count, &usec);
    if (wait_rc != 0 && ok) {
        ++wait_errors_;
        if (wait_errors_ <= 3 || wait_errors_ % 120 == 0) {
            log_.printf("APOLLON render: attente du flip sans evenement rc=0x%08X (image #%u)",
                        static_cast<unsigned>(wait_rc), frame_count_);
        }
        OrbisVideoOutFlipStatus status;
        std::memset(&status, 0, sizeof(status));
        for (int i = 0; i < 40; ++i) {
            if (sceVideoOutGetFlipStatus(video_handle_, &status) < 0) {
                break;
            }
            if (status.flipArg >= static_cast<int64_t>(frame_count_)) {
                break;
            }
            usec = 1000;
            sceKernelWaitEqueue(equeue_, &evt, 1, &count, &usec);
        }
    }

    // Le tampon soumis est affiche : le prochain dessin va dans l'autre tampon.
    active_ ^= 1u;
    canvas_.reset(reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(buffers_) + static_cast<size_t>(active_) * kFrameBytes));
    return ok;
}

}  // namespace apollon
