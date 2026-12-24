// Cuphead in-game cheat menu plugin (CUSA20469 / CUSA20499)
// Menu: vidas +1, vida cheia, god mode, super infinito, super cheio,
// ouro infinito, selecao de armas, status. Abre com L3 + R3.
//
// Hook pattern based on GoldHEN_Plugins_Repository (force_30_fps,
// gamepad_helper, frame_logger) - MIT.
//
// Robustness notes:
//  - pad functions are resolved with sys_dynlib_dlsym (aio_fix pattern)
//    AFTER preloading libScePad.sprx: the PRX carries no libScePad import,
//    so the loader can never fail on it.
//  - game_init (memory scans + patches) is DEFERRED to the first pad/video
//    callback, when the game image is certainly up; every log line is also
//    appended to /data/GoldHEN/cuphead_prx.log (fallback /tmp/...).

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

/* pad functions resolved at runtime (no link-time dependency) */
static int (*pScePadReadState)(int32_t handle, OrbisPadData *data);
static int (*pScePadRead)(int32_t handle, OrbisPadData *data, int32_t count);
static int s_pad_ok;

/* game_init runs once, on the first pad/video callback */
static int s_game_tried;
static void ensure_game_init(void);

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
    ensure_game_init();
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
    ensure_game_init();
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
    ensure_game_init();
    /* newest state last */
    menu_handle_buttons(&data[ret - 1]);
    if (menu_suppress()) {
        for (s32 i = 0; i < ret; i++)
            suppress(&data[i]);
    }
    return ret;
}

/* ------------------------------------------------------------------ */
/* deferred game init                                                   */
/* ------------------------------------------------------------------ */
static void ensure_game_init(void)
{
    if (s_game_tried)
        return;
    s_game_tried = 1;

    uint64_t base = 0;
    struct proc_info procInfo;
    memset(&procInfo, 0, sizeof(procInfo));
    if (sys_sdk_proc_info(&procInfo) == 0) {
        print_proc_info();
        base = procInfo.base_address;
    } else {
        final_printf("sys_sdk_proc_info FAILED\n");
    }

    if (game_init(base) == 0) {
        final_printf("game_init OK\n");
        NotifyStatic(TEX_ICON_SYSTEM,
                     "Cuphead MOD pronto! Aperte L3 + R3 para abrir o menu");
    } else {
        final_printf("game_init FAILED - recursos indisponiveis\n");
        NotifyStatic(TEX_ICON_SYSTEM,
                     "Cuphead MOD: jogo nao localizado (veja o log)");
    }
}

/* ------------------------------------------------------------------ */
/* plugin entry points                                                 */
/* ------------------------------------------------------------------ */
static int preload_lib(const char *name)
{
    int h = -1;
    /* bare name first (aio_fix pattern) */
    if (sys_dynlib_load_prx(name, &h) == 0) {
        final_printf("preload %s ok (id=%d)\n", name, h);
        return h;
    }
    const char *word = sceKernelGetFsSandboxRandomWord();
    if (word && word[0]) {
        char module[256];
        snprintf(module, sizeof(module), "/%s/common/lib/%s", word, name);
        if (sys_dynlib_load_prx(module, &h) == 0) {
            final_printf("preload %s ok via sandbox (id=%d)\n", name, h);
            return h;
        }
    }
    final_printf("preload %s FAILED\n", name);
    return -1;
}

s32 attr_public plugin_load(s32 argc, const char *argv[])
{
    final_printf("=== cuphead_prx plugin_load START ===\n");
    final_printf("[GoldHEN] <%s\\Ver.0x%08x> %s\n",
                 g_pluginName, g_pluginVersion, __func__);
    final_printf("[GoldHEN] Plugin Author(s): %s\n", g_pluginAuth);
    boot_ver();

    menu_init();

    /* resolve pad functions BEFORE hooking (no link-time pad imports) */
    int hp = preload_lib("libScePad.sprx");
    if (hp >= 0) {
        int e1 = sys_dynlib_dlsym(hp, "scePadReadState", &pScePadReadState);
        int e2 = sys_dynlib_dlsym(hp, "scePadRead", &pScePadRead);
        s_pad_ok = (e1 == 0 && e2 == 0 && pScePadReadState && pScePadRead);
        final_printf("pad dlsym: state=%d read=%d ok=%d\n", e1, e2, s_pad_ok);
    }

    /* libSceVideoOut is a link dependency (same as force_30_fps);
     * preload it anyway so hooking happens against a loaded module */
    preload_lib("libSceVideoOut.sprx");

    /* video out hooks (link-time symbols, proven pattern) */
    HOOK32(sceVideoOutRegisterBuffers);
    HOOK32(sceVideoOutSubmitFlip);

    /* pad hooks via resolved pointers */
    if (s_pad_ok) {
        Detour_Construct(&Detour_scePadReadState, DetourMode_x32);
        Detour_DetourFunction(&Detour_scePadReadState,
                              (uint64_t)pScePadReadState,
                              (void *)scePadReadState_hook);
        Detour_Construct(&Detour_scePadRead, DetourMode_x32);
        Detour_DetourFunction(&Detour_scePadRead,
                              (uint64_t)pScePadRead,
                              (void *)scePadRead_hook);
        final_printf("pad hooks installed\n");
    } else {
        final_printf("pad hooks NOT installed (dlsym failed)\n");
    }

    final_printf("=== cuphead_prx plugin_load OK ===\n");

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
    if (s_pad_ok) {
        Detour_Destroy(&Detour_scePadReadState);
        Detour_Destroy(&Detour_scePadRead);
    }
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
