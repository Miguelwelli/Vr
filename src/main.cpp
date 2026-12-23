// ---------------------------------------------------------------------------
// VR Menu -- GoldHEN plugin for GTA V PS4 version 1.00
//
// Loaded by GoldHEN's plugin loader into the GTA V process
// (CUSA00411 EU / CUSA00419 US). Finds the game's native registration
// table, hooks the IS_PLAYER_ONLINE native handler (the classic 1.00
// per-frame script tick point), and runs the on-screen menu from there.
//
// IMPORTANT (GoldHEN plugin rules): module_start/module_stop are no-ops.
// All real work happens in plugin_load, which GoldHEN calls after the
// module is mapped -- creating threads inside module_start crashes the
// host title on some firmwares.
// ---------------------------------------------------------------------------

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include <orbis/libkernel.h>

#include "GoldHEN.h"
#include "Detour.h"
#include "Utilities.h" // VM_PROT_ALL

#include "invoker.hpp"
#include "natives.hpp"
#include "menu.hpp"
#include "notify.hpp"

#define PLUGIN_NAME "vr_menu"
#define PLUGIN_DESC "Menu in-game (mods) para GTA V 1.00/1.05 - Story Mode"
#define PLUGIN_AUTH "Vr"
#define PLUGIN_VERSION_HEX 0x00010301 // 1.3.1

extern "C" {
__attribute__((visibility("default"))) const char* g_pluginName = PLUGIN_NAME;
__attribute__((visibility("default"))) const char* g_pluginDesc = PLUGIN_DESC;
__attribute__((visibility("default"))) const char* g_pluginAuth = PLUGIN_AUTH;
__attribute__((visibility("default"))) uint32_t g_pluginVersion = PLUGIN_VERSION_HEX;
}

// Defined here, declared in invoker.hpp.
namespace Invoker {
uint64_t g_ebootBase = 0;
uint64_t g_tableAddr = 0;
uint64_t g_cacheHashes[192];
Handler g_cacheFns[192];
int g_cacheCount = 0;
int g_era = 0; // 0 classico, 1 mascarado (1.57) -- definido pelo InitWorker
uint64_t g_maskHashes[16384];
Handler g_maskFns[16384];
uint32_t g_maskCount = 0;
bool g_maskUsable = false;
} // namespace Invoker

extern volatile bool g_requestUnload; // defined in menu.cpp

// ---------------------------------------------------------------------------
// Diagnostic file log: /data/GoldHEN/vr_menu.log (appended at every stage).
// Lets us tell apart "loader never called us" from "we ran but failed later"
// even when on-screen notifications are not visible.
// ---------------------------------------------------------------------------
static void LogText(const char* text) {
    // Kernel syscalls only (same mechanism GoldHEN's loader uses to write
    // plugins.ini: O_CREAT|O_WRONLY|O_APPEND on FreeBSD/Orbis). Deliberately
    // NO stdio: fopen/errno/TLS from a not-yet-initialized module context
    // crashed GTA V at launch in v1.2.3.
    int fd = sceKernelOpen("/data/GoldHEN/vr_menu.log", 0x200 | 0x001 | 0x008, 0777);
    if (fd < 0) return;
    sceKernelWrite(fd, text, std::strlen(text));
    sceKernelWrite(fd, "\n", 1);
    sceKernelClose(fd);
}

static void LogFmt(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    LogText(buf);
}

namespace {

volatile bool g_running = false;
volatile int g_pluginLoaded = 0; // double-load guard: if the plugin is listed
                                 // in both [default] and a title section, the
                                 // loader may call plugin_load twice.
volatile bool g_hookInstalled = false;
volatile bool g_hookIsSwap = false;

Detour g_tickDetour{};
Invoker::Handler g_origTickHandler = nullptr;
Invoker::Registration* g_swapNode = nullptr;
uint64_t g_swapIndex = 0;

uint64_t g_initThread = 0;
char g_titleId[16] = {0};
char g_gameVersion[8] = {0};

volatile int g_tickBusy = 0;

void GameTickHook(Invoker::NativeCallContext* ctx) {
    // Always run the original native first so the game scripts that
    // called IS_PLAYER_ONLINE get their normal result.
    if (g_origTickHandler) g_origTickHandler(ctx);

    static bool s_firstTick = false;
    if (!s_firstTick) { s_firstTick = true; LogText("tick: first hook call"); }

    if (!g_running || !g_hookInstalled) return;

    // The menu tick touches shared menu state; never run it re-entrantly
    // (a native we call could itself trigger script activity).
    if (__atomic_exchange_n(&g_tickBusy, 1, __ATOMIC_ACQUIRE)) return;

    if (g_requestUnload) {
        g_requestUnload = false;
        if (g_hookIsSwap && g_swapNode) {
            g_swapNode->handlers[g_swapIndex] = g_origTickHandler;
        } else {
            Detour_RestoreFunction(&g_tickDetour);
        }
        g_hookInstalled = false;
        g_origTickHandler = nullptr;
        __atomic_store_n(&g_tickBusy, 0, __ATOMIC_RELEASE);
        NotifyText("VR Menu: plugin desativado (hook removido).");
        return;
    }

    // IS_PLAYER_ONLINE fires many times per frame; run the menu
    // only on frame boundaries.
    static int s_lastFrame = -1;
    int frame = Natives::GET_FRAME_COUNT();
    if (frame == s_lastFrame) {
        __atomic_store_n(&g_tickBusy, 0, __ATOMIC_RELEASE);
        return;
    }
    s_lastFrame = frame;

    MenuUi::Tick();
    static bool s_firstTickDone = false;
    if (!s_firstTickDone) { s_firstTickDone = true; LogText("tick: first menu tick returned OK"); }
    __atomic_store_n(&g_tickBusy, 0, __ATOMIC_RELEASE);
}

bool InstallHook(Invoker::Handler tickHandler, bool allowSwap, uint64_t tickHash) {
    // Primary method: GoldHEN detour on the native handler function.
    Detour_Construct(&g_tickDetour, DetourMode_x64);
    LogFmt("hook: detouring handler at %p", reinterpret_cast<void*>(tickHandler));
    void* stub = Detour_DetourFunction(&g_tickDetour,
                                       reinterpret_cast<uint64_t>(tickHandler),
                                       reinterpret_cast<void*>(&GameTickHook));
    const uint8_t* head = reinterpret_cast<const uint8_t*>(tickHandler);
    if (stub && head[0] == 0xFF && head[1] == 0x25) { // jmp qword [rip+..] escrito?
        g_origTickHandler = reinterpret_cast<Invoker::Handler>(stub);
        g_hookInstalled = true;
        g_hookIsSwap = false;
        LogText("hook: installed via detour");
        std::printf("[%s] tick hook installed via detour at %p\n",
                    PLUGIN_NAME, reinterpret_cast<void*>(tickHandler));
        return true;
    }

    if (!allowSwap) return false; // perfil mascarado: hook so via detour

    // Fallback: swap the handler pointer inside the registration table.
    uint64_t idx = 0;
    Invoker::Registration* node =
        Invoker::FindSlot(tickHash, &idx);
    if (!node || !node->handlers[idx]) {
        std::printf("[%s] tick hook: IS_PLAYER_ONLINE slot not found\n", PLUGIN_NAME);
        return false;
    }
    g_swapNode = node;
    g_swapIndex = idx;
    g_origTickHandler = node->handlers[idx];
    // Registration nodes live in writable game memory, but make the
    // page writable first in case this build maps them read-only.
    uint64_t page = reinterpret_cast<uint64_t>(&node->handlers[idx]) & ~0xFFFULL;
    sceKernelMprotect(reinterpret_cast<void*>(page), 0x1000, VM_PROT_ALL);
    node->handlers[idx] = &GameTickHook;
    if (node->handlers[idx] != &GameTickHook) {
        std::printf("[%s] tick hook: table swap nao pegou\n", PLUGIN_NAME);
        return false;
    }
    g_hookInstalled = true;
    g_hookIsSwap = true;
    LogText("hook: installed via table swap");
    std::printf("[%s] tick hook installed via table swap\n", PLUGIN_NAME);
    return true;
}

void* InitWorker(void*) {
    // Apos o boot do jogo, tenta os dois perfis a cada 2s por ~1 minuto:
    // classico (1.00/1.05/1.55) e mascarado (1.57). O registro de natives
    // so esta completo depois que o jogo termina de registrar tudo.
    LogText("init: worker started (waiting for game boot)");
    sceKernelUsleep(3 * 1000 * 1000);

    int mode = 0; // 1 = classico (qualquer era), 2 = mascarado (1.57)
    Invoker::Handler tickHandler = nullptr;
    uint64_t tickHash = Natives::H_IS_PLAYER_ONLINE;
    for (int attempt = 0; attempt < 30 && g_running; ++attempt) {
        int tableOk = Invoker::ProbeTable();
        LogFmt("init: classic probe attempt %d -> ok=%d table=0x%llx", attempt,
               tableOk, (unsigned long long)Invoker::g_tableAddr);
        if (tableOk) {
            tickHandler = Invoker::GetHandler(Natives::H_IS_PLAYER_ONLINE);
            Invoker::Handler hashKey = Invoker::GetHandler(Natives::H_GET_HASH_KEY);
            Invoker::Handler frameCount = Invoker::GetHandler(Natives::H_GET_FRAME_COUNT);
            if (tickHandler && hashKey && frameCount) { mode = 1; break; }
            tickHandler = nullptr;
        }
        if (!mode) {
            // Eras classicas com hashes randomizados (1.37): candidatos por
            // build encadeados dos crossmaps publicos; a validacao decide.
            static const struct { const uint64_t* probes; int era; const char* label; } kCands[] = {
                {Invoker::kProbesB393, 2, "b393"},
                {Invoker::kProbesB463, 3, "b463"},
                {Invoker::kProbesB505, 4, "b505"},
            };
            for (const auto& c : kCands) {
                if (Invoker::TryEraClassic(c.probes)) {
                    tickHandler = Invoker::GetHandler(c.probes[1]);
                    Invoker::Handler hk = Invoker::GetHandler(c.probes[0]);
                    Invoker::Handler fc = Invoker::GetHandler(c.probes[2]);
                    LogFmt("init: era candidate %s table=0x%llx handlers=%d/%d/%d",
                           c.label, (unsigned long long)Invoker::g_tableAddr,
                           tickHandler ? 1 : 0, hk ? 1 : 0, fc ? 1 : 0);
                    if (tickHandler && hk && fc) {
                        Invoker::g_era = c.era;
                        tickHash = c.probes[1];
                        mode = 1;
                        break;
                    }
                    tickHandler = nullptr;
                }
            }
        }
        if (Invoker::MaskedHookSignatureOk()) {
            bool ok = Invoker::BuildMaskedTable();
            LogFmt("init: masked attempt %d sig=OK usable=%d count=%u", attempt,
                   ok ? 1 : 0, Invoker::g_maskCount);
            if (ok) {
                Invoker::g_era = 1;
                mode = 2;
                break;
            }
        } else {
            LogFmt("init: masked attempt %d sig=MISS (nao e o eboot 1.57)", attempt);
        }
        sceKernelUsleep(2 * 1000 * 1000);
    }

    if (!mode) {
        std::printf("[%s] native table probes failed (base=%p title=%s v%s)\n",
                    PLUGIN_NAME, reinterpret_cast<void*>(Invoker::g_ebootBase),
                    g_titleId, g_gameVersion);
        LogFmt("init: FAILED all profiles (title=%s version=%s)", g_titleId,
               g_gameVersion);
        if (g_running) {
            uint64_t structural = Invoker::ScanStructural();
            LogFmt("init: probes failed, structural candidate=0x%llx",
                   (unsigned long long)structural);
            if (structural) {
                std::printf("[%s] structural table candidate at %p\n", PLUGIN_NAME,
                            reinterpret_cast<void*>(structural));
                NotifyFmt("%s: tabela achada, mas hashes diferentes\n"
                          "(%s v%s). Build nao suportada ainda.",
                          PLUGIN_NAME, g_titleId, g_gameVersion);
            } else {
                NotifyFmt("%s: tabela de natives nao encontrada.\n"
                          "Titulo %s versao %s.", PLUGIN_NAME, g_titleId, g_gameVersion);
            }
        }
        return nullptr;
    }

    LogFmt("init: profile selected = %s era=%d", mode == 2 ? "masked-1.57" : "classic",
           Invoker::g_era);

    bool hookOk = false;
    if (mode == 1) {
        std::printf("[%s] native table at %p (eboot base %p)\n", PLUGIN_NAME,
                    reinterpret_cast<void*>(Invoker::g_tableAddr),
                    reinterpret_cast<void*>(Invoker::g_ebootBase));
        hookOk = InstallHook(tickHandler, true, tickHash);
    } else {
        hookOk = InstallHook(
            reinterpret_cast<Invoker::Handler>(Invoker::g_ebootBase +
                                               Invoker::kHookRva157),
            false, 0);
    }
    if (!hookOk) {
        LogText("init: HOOK INSTALL FAILED");
        NotifyText("VR Menu: falha ao instalar o hook do menu.");
        return nullptr;
    }

    LogText("init: hook installed, menu ready");
    NotifyText("VR Menu carregado! No GTA V aperte Direita + Quadrado.");
    return nullptr;
}

bool IsTargetTitle(const char* titleId) {
    return std::strncmp(titleId, "CUSA00411", 9) == 0 ||
           std::strncmp(titleId, "CUSA00419", 9) == 0 ||
           std::strncmp(titleId, "CUSA00880", 9) == 0;
}

} // namespace

extern "C" __attribute__((visibility("default")))
int32_t plugin_load(int32_t argc, const char* argv[]) {
    (void)argc; (void)argv;
    LogText("plugin_load: entered");
    NotifyText("VR Menu v1.3.1: plugin_load chamado!");
    std::printf("[GoldHEN] %s <%s\\Ver.0x%08x> %s\n", g_pluginName, PLUGIN_NAME,
                (unsigned)g_pluginVersion, __func__);
    std::printf("[GoldHEN] Plugin Author(s): %s\n", PLUGIN_AUTH);

    struct proc_info info{};
    int procRet = sys_sdk_proc_info(&info);
    if (procRet != 0) {
        std::printf("[%s] sys_sdk_proc_info failed\n", PLUGIN_NAME);
        LogFmt("plugin_load: sys_sdk_proc_info failed ret=%d", procRet);
        return 0;
    }
    std::snprintf(g_titleId, sizeof(g_titleId), "%s", info.titleid);
    std::snprintf(g_gameVersion, sizeof(g_gameVersion), "%s", info.version);
    std::printf("[%s] pid=%d title=%s version=%s base=0x%llx\n", PLUGIN_NAME,
                info.pid, info.titleid, info.version,
                (unsigned long long)info.base_address);
    LogFmt("plugin_load: pid=%d title=%s version=%s base=0x%llx",
           info.pid, info.titleid, info.version,
           (unsigned long long)info.base_address);

    int notifyRet = NotifyFmt("%s: plugin carregado (%s v%s). Procurando tabela...",
              PLUGIN_NAME, info.titleid, info.version);
    LogFmt("plugin_load: notification ret=%d", notifyRet);

    if (!IsTargetTitle(info.titleid)) {
        // plugins.ini should scope this plugin to GTA V only; if it was
        // loaded everywhere by mistake, stay inert in other titles.
        std::printf("[%s] not GTA V (%s) -- inert\n", PLUGIN_NAME, info.titleid);
        LogFmt("plugin_load: not GTA V (title=%s) -- inert", info.titleid);
        return 0;
    }
    if (!info.base_address) {
        std::printf("[%s] no base address -- inert\n", PLUGIN_NAME);
        LogText("plugin_load: no base address -- inert");
        return 0;
    }

    if (__atomic_exchange_n(&g_pluginLoaded, 1, __ATOMIC_ACQUIRE)) {
        std::printf("[%s] plugin_load called again -- already loaded, ignoring\n",
                    PLUGIN_NAME);
        LogText("plugin_load: duplicate call ignored");
        return 0;
    }

    Invoker::g_ebootBase = info.base_address;
    g_running = true;
    g_requestUnload = false;

    int threadRet = scePthreadCreate(&g_initThread, nullptr, &InitWorker, nullptr,
                                     "vr_menu_init");
    if (threadRet != 0) {
        std::printf("[%s] failed to create init thread\n", PLUGIN_NAME);
        LogFmt("plugin_load: scePthreadCreate failed ret=%d", threadRet);
        g_running = false;
        NotifyText("VR Menu: falha ao criar a thread inicial.");
    } else {
        LogText("plugin_load: init thread created");
    }
    return 0;
}

extern "C" __attribute__((visibility("default")))
int32_t plugin_unload(int32_t argc, const char* argv[]) {
    (void)argc; (void)argv;
    std::printf("[GoldHEN] <%s\\Ver.0x%08x> %s\n", PLUGIN_NAME,
                (unsigned)g_pluginVersion, __func__);
    LogText("plugin_unload: called");
    g_running = false;
    __atomic_store_n(&g_pluginLoaded, 0, __ATOMIC_RELEASE);
    if (g_hookInstalled) {
        if (g_hookIsSwap && g_swapNode) {
            g_swapNode->handlers[g_swapIndex] = g_origTickHandler;
        } else if (!g_hookIsSwap) {
            Detour_RestoreFunction(&g_tickDetour);
        }
        g_hookInstalled = false;
        g_origTickHandler = nullptr;
    }
    std::printf("[GoldHEN] %s Plugin Ended.\n", PLUGIN_NAME);
    return 0;
}

// No-ops on purpose: GoldHEN calls plugin_load for the real work.
extern "C" __attribute__((weak, visibility("hidden")))
int32_t module_start(int64_t argc, const void* args) {
    (void)argc; (void)args;
    // No-op on purpose (GoldHEN template rule): calls made here run inside
    // LoadStartModule; stdio/TLS there crashed GTA V at launch in v1.2.3.
    return 0;
}

extern "C" __attribute__((weak, visibility("hidden")))
int32_t module_stop(int64_t argc, const void* args) {
    (void)argc; (void)args;
    return 0;
}
