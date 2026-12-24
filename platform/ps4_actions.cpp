#include "platform/ps4_actions.hpp"

#include <cstring>

#include <orbis/Pad.h>
#include <orbis/ScreenShot.h>
#include <orbis/SystemService.h>
#include <orbis/Sysmodule.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>

#include "core/text.hpp"
#include "core/version.hpp"
#include "platform/ps4_system.hpp"

// Fonctions presentes dans les stubs OpenOrbis mais absentes des en-tetes publics.
extern "C" int32_t sceLncUtilInitialize(void);
extern "C" int32_t sceLncUtilSetAppFocus(int32_t app_id, int32_t flag);
extern "C" int32_t sceSystemServiceRequestPowerOff(void);
extern "C" int32_t sceSystemServiceRequestReboot(void);

namespace apollon {

namespace {

std::size_t bounded_len(const char* s, std::size_t max) {
    std::size_t n = 0;
    while (n < max && s[n] != '\0') {
        ++n;
    }
    return n;
}

std::string rc_hex(int32_t rc) {
    return std::string("code 0x") + hex_u32(static_cast<uint32_t>(rc));
}

bool action_capture(std::string* detail, Log& log) {
    const int32_t mod = sceSysmoduleLoadModule(ORBIS_SYSMODULE_SCREEN_SHOT);
    const int32_t en = sceScreenShotEnable();
    log.printf("APOLLON action PS4: CAPTURE module=0x%08X enable=0x%08X", static_cast<unsigned>(mod),
               static_cast<unsigned>(en));
    if (en < 0) {
        if (detail != nullptr) {
            *detail = rc_hex(en);
        }
        return false;
    }
    sceScreenShotCapture();
    return true;
}

bool action_notif(const std::string& text, std::string* detail, Log& log) {
    OrbisNotificationRequest req;
    std::memset(&req, 0, sizeof(req));
    req.type = NotificationRequest;
    req.useIconImageUri = 0;
    const std::size_t n = text.size() < sizeof(req.message) - 1 ? text.size() : sizeof(req.message) - 1;
    std::memcpy(req.message, text.data(), n);
    req.message[n] = '\0';
    const int32_t rc = sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
    log.printf("APOLLON action PS4: NOTIF taille=%d rc=0x%08X", static_cast<int>(n), static_cast<unsigned>(rc));
    if (rc < 0) {
        if (detail != nullptr) {
            *detail = rc_hex(rc);
        }
        return false;
    }
    return true;
}

bool action_manette(const std::string& hex, int32_t pad_handle, std::string* detail, Log& log) {
    if (pad_handle < 0) {
        if (detail != nullptr) {
            *detail = "manette non detectee";
        }
        log.line("APOLLON action PS4: MANETTE refusee (manette non detectee)");
        return false;
    }
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    if (!parse_hex_color(hex, &r, &g, &b)) {
        if (detail != nullptr) {
            *detail = "couleur invalide";
        }
        return false;
    }
    OrbisPadColor color;
    std::memset(&color, 0, sizeof(color));
    color.r = r;
    color.g = g;
    color.b = b;
    color.a = 0xFF;
    const int32_t rc = scePadSetLightBar(pad_handle, &color);
    log.printf("APOLLON action PS4: MANETTE couleur=%s rc=0x%08X", hex.c_str(), static_cast<unsigned>(rc));
    if (rc < 0) {
        if (detail != nullptr) {
            *detail = rc_hex(rc);
        }
        return false;
    }
    return true;
}

const char* system_lang_code(int32_t lang) {
    switch (lang) {
        case ORBIS_SYSTEM_PARAM_LANG_JAPANESE:
            return "ja";
        case ORBIS_SYSTEM_PARAM_LANG_ENGLISH_US:
        case ORBIS_SYSTEM_PARAM_LANG_ENGLISH_GB:
            return "en";
        case ORBIS_SYSTEM_PARAM_LANG_FRENCH:
        case ORBIS_SYSTEM_PARAM_LANG_FRENCH_CA:
            return "fr";
        case ORBIS_SYSTEM_PARAM_LANG_SPANISH:
        case ORBIS_SYSTEM_PARAM_LANG_SPANISH_LA:
            return "es";
        case ORBIS_SYSTEM_PARAM_LANG_GERMAN:
            return "de";
        case ORBIS_SYSTEM_PARAM_LANG_ITALIAN:
            return "it";
        case ORBIS_SYSTEM_PARAM_LANG_DUTCH:
            return "nl";
        case ORBIS_SYSTEM_PARAM_LANG_PORTUGUESE_PT:
        case ORBIS_SYSTEM_PARAM_LANG_PORTUGUESE_BR:
            return "pt";
        case ORBIS_SYSTEM_PARAM_LANG_RUSSIAN:
            return "ru";
        case ORBIS_SYSTEM_PARAM_LANG_KOREAN:
            return "ko";
        case ORBIS_SYSTEM_PARAM_LANG_POLISH:
            return "pl";
        case ORBIS_SYSTEM_PARAM_LANG_TURKISH:
            return "tr";
        case ORBIS_SYSTEM_PARAM_LANG_ARABIC:
            return "ar";
        default:
            return "?";
    }
}

bool action_infos(std::string* detail, Log& log) {
    std::string out;

    OrbisKernelSwVersion ver;
    std::memset(&ver, 0, sizeof(ver));
    ver.Size = sizeof(ver);
    const int32_t vrc = sceKernelGetSystemSwVersion(&ver);
    log.printf("APOLLON action PS4: INFOS rc_ver=0x%08X", static_cast<unsigned>(vrc));
    if (vrc < 0) {
        if (detail != nullptr) {
            *detail = rc_hex(vrc);
        }
        return false;
    }
    const std::size_t vn = bounded_len(ver.VersionString, sizeof(ver.VersionString));
    const std::string vs = trim(fold_to_ascii(std::string(ver.VersionString, vn)));
    out = "fw=" + (vs.empty() ? ("0x" + hex_u32(ver.Version)) : vs);

    char name[64];
    std::memset(name, 0, sizeof(name));
    if (sceSystemServiceParamGetString(ORBIS_SYSTEM_SERVICE_PARAM_ID_SYSTEM_NAME, name, sizeof(name)) >= 0) {
        const std::string n = trim(fold_to_ascii(std::string(name)));
        if (!n.empty()) {
            if (!out.empty()) {
                out += " ";
            }
            out += "name=" + n;
        }
    }

    int32_t syslang = -1;
    if (sceSystemServiceParamGetInt(ORBIS_SYSTEM_SERVICE_PARAM_ID_LANG, &syslang) >= 0 && syslang >= 0) {
        if (!out.empty()) {
            out += " ";
        }
        out += std::string("lang=") + system_lang_code(syslang);
    }

    int32_t user = -1;
    if (sceUserServiceGetForegroundUser(&user) < 0 || user < 0) {
        if (sceUserServiceGetInitialUser(&user) < 0) {
            user = -1;
        }
    }
    if (user >= 0) {
        char uname[64];
        std::memset(uname, 0, sizeof(uname));
        if (sceUserServiceGetUserName(user, uname, sizeof(uname) - 1) >= 0) {
            const std::string u = trim(fold_to_ascii(std::string(uname)));
            if (!u.empty()) {
                if (!out.empty()) {
                    out += " ";
                }
                out += "user=" + u;
            }
        }
    }

    if (!out.empty()) {
        out += " ";
    }
    out += std::string("app=") + kProgramVersion;
    if (detail != nullptr) {
        *detail = shorten(out, 220);
    }
    return true;
}

bool action_lancer(const std::string& tid, std::string* detail, Log& log) {
    static bool lnc_ready = false;
    if (!lnc_ready) {
        const int32_t irc = sceLncUtilInitialize();
        log.printf("APOLLON action PS4: LANCER init LncUtil rc=0x%08X", static_cast<unsigned>(irc));
        if (irc < 0) {
            if (detail != nullptr) {
                *detail = rc_hex(irc);
            }
            return false;
        }
        lnc_ready = true;
    }

    int32_t user = -1;
    if (sceUserServiceGetForegroundUser(&user) < 0 || user < 0) {
        int32_t initial = -1;
        if (sceUserServiceGetInitialUser(&initial) >= 0) {
            user = initial;
        }
    }

    LncAppParam param;
    std::memset(&param, 0, sizeof(param));
    param.size = sizeof(LncAppParam);
    param.user_id = user >= 0 ? static_cast<uint32_t>(user) : 0xFFu;
    param.app_opt = 0;
    param.crash_report = 0;
    param.LaunchAppCheck_flag = LaunchApp_None;

    const int32_t rc = sceLncUtilLaunchApp(tid.c_str(), nullptr, &param);
    log.printf("APOLLON action PS4: LANCER %s user=%d rc=0x%08X", tid.c_str(), user, static_cast<unsigned>(rc));
    if (rc < 0) {
        if (detail != nullptr) {
            *detail = rc_hex(rc);
        }
        return false;
    }
    if (rc > 0) {
        const int32_t frc = sceLncUtilSetAppFocus(rc, 0);
        log.printf("APOLLON action PS4: LANCER focus app_id=%d rc=0x%08X", rc, static_cast<unsigned>(frc));
    }
    return true;
}

bool action_power(ActionKind kind, std::string* detail, Log& log) {
    const bool off = kind == ActionKind::Extinction;
    const int32_t rc = off ? sceSystemServiceRequestPowerOff() : sceSystemServiceRequestReboot();
    log.printf("APOLLON action PS4: %s rc=0x%08X", off ? "EXTINCTION" : "REDEMARRAGE", static_cast<unsigned>(rc));
    if (rc < 0) {
        if (detail != nullptr) {
            *detail = rc_hex(rc);
        }
        return false;
    }
    return true;
}

}  // namespace

bool ps4_run_action(ActionKind kind, const std::string& arg, int32_t pad_handle, Log& log, std::string* detail) {
    if (detail != nullptr) {
        detail->clear();
    }
    switch (kind) {
        case ActionKind::Capture:
            return action_capture(detail, log);
        case ActionKind::Infos:
            return action_infos(detail, log);
        case ActionKind::Notif:
            return action_notif(arg, detail, log);
        case ActionKind::Manette:
            return action_manette(arg, pad_handle, detail, log);
        case ActionKind::Lancer:
            return action_lancer(arg, detail, log);
        case ActionKind::Accueil:
            log.line("APOLLON action PS4: ACCUEIL retour au menu PS4");
            exit_to_menu();
            break;  // exit_to_menu() ne revient pas
        case ActionKind::Extinction:
        case ActionKind::Redemarrage:
            return action_power(kind, detail, log);
        default:
            if (detail != nullptr) {
                *detail = "action non systeme";
            }
            return false;
    }
}

}  // namespace apollon
