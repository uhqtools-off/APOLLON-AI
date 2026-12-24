#include "platform/ps4_pad.hpp"

#include <cstring>
#include <orbis/Pad.h>
#include <orbis/Sysmodule.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>

#include "core/text.hpp"

namespace apollon {

Ps4Pad::Ps4Pad(Log& log) : log_(log) {}

Ps4Pad::~Ps4Pad() {
    shutdown();
}

void Ps4Pad::shutdown() {
    if (handle_ >= 0) {
        scePadClose(handle_);
        log_.printf("APOLLON pad: fermeture du handle %d", handle_);
        handle_ = -1;
    }
}

void Ps4Pad::open_handle() {
    last_open_attempt_ms_ = sceKernelGetProcessTime() / 1000ull;
    int32_t handle = scePadOpen(preferred_user_, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
    log_.printf("APOLLON pad: scePadOpen(user=%d, standard, 0) handle=%d", preferred_user_, handle);
    if (handle < 0 && preferred_user_ != 0xFF) {
        handle = scePadOpen(0xFF, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr);
        log_.printf("APOLLON pad: scePadOpen(user=0xFF, repli) handle=%d", handle);
    }
    if (handle < 0) {
        const int32_t existing = scePadGetHandle(preferred_user_, ORBIS_PAD_PORT_TYPE_STANDARD, 0);
        log_.printf("APOLLON pad: scePadGetHandle(user=%d) handle=%d", preferred_user_, existing);
        if (existing >= 0) {
            handle = existing;
        }
    }
    if (handle >= 0 && handle != handle_) {
        if (handle_ >= 0) {
            scePadClose(handle_);
        }
        handle_ = handle;
        read_errors_ = 0;
        first_read_ = true;
        log_.printf("APOLLON pad: handle %d ouvert (user=%d)", handle_, preferred_user_);
    }
}

void Ps4Pad::init_once() {
    inited_ = true;
    const uint32_t m_pad = sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_PAD);
    const uint32_t m_user = sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_USER_SERVICE);
    log_.printf("APOLLON pad: modules PAD=0x%08X USER_SERVICE=0x%08X", m_pad, m_user);

    const int32_t rc_init = scePadInit();
    log_.printf("APOLLON pad: scePadInit rc=0x%08X", static_cast<unsigned>(rc_init));

    OrbisUserServiceInitializeParams params;
    std::memset(&params, 0, sizeof(params));
    params.priority = ORBIS_KERNEL_PRIO_FIFO_HIGHEST;
    const int32_t rc_user = sceUserServiceInitialize(&params);
    log_.printf("APOLLON pad: sceUserServiceInitialize rc=0x%08X", static_cast<unsigned>(rc_user));

    int32_t user = -1;
    const int32_t rc_fg = sceUserServiceGetForegroundUser(&user);
    log_.printf("APOLLON pad: sceUserServiceGetForegroundUser rc=0x%08X user=%d", static_cast<unsigned>(rc_fg), user);
    if (rc_fg < 0 || user < 0) {
        int32_t initial = -1;
        const int32_t rc_in = sceUserServiceGetInitialUser(&initial);
        log_.printf("APOLLON pad: sceUserServiceGetInitialUser rc=0x%08X user=%d", static_cast<unsigned>(rc_in), initial);
        if (rc_in >= 0 && initial >= 0) {
            user = initial;
        }
    }
    if (user < 0) {
        user = 0xFF;
        log_.line("APOLLON pad: aucun utilisateur actif, repli sur user=0xFF");
    }
    preferred_user_ = user;
    open_handle();
}

PadReading Ps4Pad::read() {
    if (!inited_) {
        init_once();
    }
    if (handle_ < 0) {
        const uint64_t now_ms = sceKernelGetProcessTime() / 1000ull;
        if (now_ms >= last_open_attempt_ms_ && now_ms - last_open_attempt_ms_ >= 2000) {
            open_handle();
        }
        if (handle_ < 0) {
            PadReading none;
            none.connected = false;
            none.buttons = 0;
            none.rc = -1;
            return none;
        }
    }

    OrbisPadData data;
    std::memset(&data, 0, sizeof(data));
    const int32_t rc = scePadReadState(handle_, &data);
    if (rc < 0) {
        ++read_errors_;
        if (read_errors_ <= 3 || read_errors_ % 120 == 0) {
            log_.printf("APOLLON pad: scePadReadState ECHEC rc=0x%08X (erreur #%d)", static_cast<unsigned>(rc),
                        read_errors_);
        }
        if (read_errors_ >= 10) {
            log_.printf("APOLLON pad: fermeture du handle %d apres %d erreurs, nouvelle tentative dans 2 s", handle_,
                        read_errors_);
            scePadClose(handle_);
            handle_ = -1;
            read_errors_ = 0;
            last_open_attempt_ms_ = sceKernelGetProcessTime() / 1000ull;
        }
        PadReading failed;
        failed.connected = false;
        failed.buttons = 0;
        failed.rc = rc;
        return failed;
    }
    read_errors_ = 0;
    if (first_read_) {
        first_read_ = false;
        log_.printf("APOLLON pad: premiere lecture OK (connected=%d, boutons=0x%s)", data.connected != 0 ? 1 : 0,
                    hex_u32(data.buttons).c_str());
    }

    // Point cle : les boutons sont lus MEME si data.connected vaut 0.
    // L'ancienne version renvoyait 0 des que connected == 0, d'ou les appuis ignores.
    PadReading out;
    out.buttons = data.buttons;
    out.connected = (data.connected != 0) || (data.buttons != 0);
    out.rc = 0;
    return out;
}

}  // namespace apollon
