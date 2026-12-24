// Cuphead in-game cheat menu plugin (CUSA20469 / CUSA20499)
// Menu: vidas +1, vida cheia, god mode, super infinito, super cheio,
// ouro infinito, selecao de armas, status. Abre com L3 + R3.
//
// Hook pattern based on GoldHEN_Plugins_Repository (force_30_fps,
// gamepad_helper, frame_logger) - MIT.

#include <Common.h>
#include <orbis/Pad.h>
#include <orbis/VideoOut.h>
#include "plugin_common.h"
#include "menu.h"
#include "draw.h"
#include "game.h"

attr_public const char *g_pluginName = "cuphead_prx";
attr_public const char *g_pluginDesc = "Cuphead in-game cheat menu";
attr_public const char *g_pluginAuth = "Miguelwelli";
attr_public u32 g_pluginVersion = 0x00000100; // 1.00

HOOK_INIT(scePadReadState);
HOOK_INIT(scePadRead);
HOOK_INIT(sceVideoOutRegisterBuffers);
HOOK_INIT(sceVideoOutSubmitFlip);

/* ------------------------------------------------------------------ */
/* video out: capture framebuffers, draw the overlay on flip           */
/* ------------------------------------------------------------------ */
s32 sceVideoOutRegisterBuffers_hook(s32 handle, s32 idx, void * const *bufs,
                                    s32 n, const OrbisVideoOutBufferAttribute *attr)
{
    s32 ret = HOOK_CONTINUE(sceVideoOutRegisterBuffers,
                            s32 (*)(s32, s32, void * const *, s32,
                                    const OrbisVideoOutBufferAttribute *),
                            handle, idx, bufs, n, attr);
    if (ret >= 0)
        draw_on_register(bufs, n, attr, handle);
    return ret;
}

s32 sceVideoOutSubmitFlip_hook(s32 handle, s32 idx, u32 flip, s64 arg)
{
    menu_tick();
    if (menu_is_open())
        draw_on_submit(handle, idx);
    return HOOK_CONTINUE(sceVideoOutSubmitFlip,
                         s32 (*)(s32, s32, u32, s64),
                         handle, idx, flip, arg);
}

/* ------------------------------------------------------------------ */
/* pad: menu input + input suppression while the menu is open          */
/* ------------------------------------------------------------------ */
static void suppress(OrbisPadData *d)
{
    d->buttons = 0;
    d->leftStick.x = d->leftStick.y = 0x80;
    d->rightStick.x = d->rightStick.y = 0x80;
    d->analogButtons.l2 = d->analogButtons.r2 = 0;
}

s32 scePadReadState_hook(s32 handle, OrbisPadData *data)
{
    static int s_logged;
    s32 ret = HOOK_CONTINUE(scePadReadState,
                            s32 (*)(s32, OrbisPadData *),
                            handle, data);
    if (!s_logged) {
        s_logged = 1;
        final_printf("pad hook active (ReadState handle=%d)\n", handle);
    }
    if (ret != 0 || !data)
        return ret;
    menu_handle_buttons(data);
    if (menu_suppress())
        suppress(data);
    return ret;
}

s32 scePadRead_hook(s32 handle, OrbisPadData *data, s32 count)
{
    s32 ret = HOOK_CONTINUE(scePadRead,
                            s32 (*)(s32, OrbisPadData *, s32),
                            handle, data, count);
    if (ret <= 0 || !data)
        return ret;
    /* newest state last */
    menu_handle_buttons(&data[ret - 1]);
    if (menu_suppress()) {
        for (s32 i = 0; i < ret; i++)
            suppress(&data[i]);
    }
    return ret;
}

/* ------------------------------------------------------------------ */
/* plugin entry points                                                 */
/* ------------------------------------------------------------------ */
static void preload_lib(const char *name)
{
    char module[256];
    int h = -1;
    snprintf(module, sizeof(module), "/%s/common/lib/%s",
             sceKernelGetFsSandboxRandomWord(), name);
    sys_dynlib_load_prx(module, &h);
}

s32 attr_public plugin_load(s32 argc, const char *argv[])
{
    final_printf("=== cuphead_prx plugin_load START ===\n");
    final_printf("[GoldHEN] <%s\\Ver.0x%08x> %s\n",
                 g_pluginName, g_pluginVersion, __func__);
    final_printf("[GoldHEN] Plugin Author(s): %s\n", g_pluginAuth);
    boot_ver();

    menu_init();

    /* the plugin imports these; make sure they are loaded before hooking */
    preload_lib("libScePad.sprx");
    preload_lib("libSceVideoOut.sprx");

    struct proc_info procInfo;
    if (sys_sdk_proc_info(&procInfo) == 0) {
        print_proc_info();
    } else {
        final_printf("sys_sdk_proc_info FAILED\n");
    }

    if (game_init(procInfo.base_address) != 0)
        final_printf("game_init failed - features will be unavailable\n");

    HOOK32(scePadReadState);
    HOOK32(scePadRead);
    HOOK32(sceVideoOutRegisterBuffers);
    HOOK32(sceVideoOutSubmitFlip);

    final_printf("=== cuphead_prx plugin_load OK (all hooks installed) ===\n");

    NotifyStatic(TEX_ICON_SYSTEM,
                 "Cuphead MOD carregado! Aperte L3 + R3 para abrir o menu");
    return 0;
}

s32 attr_public plugin_unload(s32 argc, const char *argv[])
{
    final_printf("[GoldHEN] <%s\\Ver.0x%08x> %s\n",
                 g_pluginName, g_pluginVersion, __func__);
    game_shutdown();
    menu_shutdown();
    UNHOOK(scePadReadState);
    UNHOOK(scePadRead);
    UNHOOK(sceVideoOutRegisterBuffers);
    UNHOOK(sceVideoOutSubmitFlip);
    return 0;
}

s32 attr_module_hidden module_start(s64 argc, const void *args)
{
    return 0;
}

s32 attr_module_hidden module_stop(s64 argc, const void *args)
{
    return 0;
}
