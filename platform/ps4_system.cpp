#include "platform/ps4_system.hpp"

#include <cstring>
#include <orbis/CommonDialog.h>
#include <orbis/MsgDialog.h>
#include <orbis/Sysmodule.h>
#include <orbis/SystemService.h>
#include <orbis/libkernel.h>

namespace apollon {

uint64_t monotonic_ms() {
    return sceKernelGetProcessTime() / 1000ull;
}

void sleep_ms(int ms) {
    if (ms > 0) {
        sceKernelUsleep(static_cast<uint32_t>(ms) * 1000u);
    }
}

uint64_t entropy_seed() {
    int local = 0;
    const uint64_t t = sceKernelGetProcessTime();
    const uint64_t addr = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&local));
    return (t * 0x9E3779B97F4A7C15ull) ^ (addr + 0xBF58476D1CE4E5B9ull);
}

void show_dialog(const std::string& message) {
    sceSysmoduleLoadModule(ORBIS_SYSMODULE_MESSAGE_DIALOG);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_COMMON_DIALOG);
    if (sceCommonDialogInitialize() < 0) {
        return;
    }
    if (sceMsgDialogInitialize() < 0) {
        return;
    }

    OrbisMsgDialogUserMessageParam user;
    std::memset(&user, 0, sizeof(user));
    user.buttonType = ORBIS_MSG_DIALOG_BUTTON_TYPE_OK;
    user.msg = message.c_str();

    // Magic number = constante + adresse du baseParam (modele de l'exemple dialogs OpenOrbis).
    OrbisMsgDialogParam param;
    std::memset(&param, 0, sizeof(param));
    param.baseParam.size = sizeof(OrbisCommonDialogBaseParam);
    param.baseParam.magic = static_cast<uint32_t>(ORBIS_COMMON_DIALOG_MAGIC_NUMBER +
                                                 static_cast<uint64_t>(reinterpret_cast<uintptr_t>(&param.baseParam)));
    param.size = sizeof(OrbisMsgDialogParam);
    param.mode = ORBIS_MSG_DIALOG_MODE_USER_MSG;
    param.userMsgParam = &user;

    if (sceMsgDialogOpen(&param) < 0) {
        sceMsgDialogTerminate();
        return;
    }
    while (sceMsgDialogUpdateStatus() != ORBIS_COMMON_DIALOG_STATUS_FINISHED) {
        sceKernelUsleep(10000);
    }
    sceMsgDialogClose();
    OrbisMsgDialogResult result;
    std::memset(&result, 0, sizeof(result));
    sceMsgDialogGetResult(&result);
    sceMsgDialogTerminate();
}

void exit_to_menu() {
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SYSTEM_SERVICE);
    sceSystemServiceLoadExec("EXIT", nullptr);
    for (;;) {
        sceKernelUsleep(1000000);
    }
}

}  // namespace apollon
