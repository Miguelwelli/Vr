#pragma once

#include <cstdint>

#include "core/memory_ranges.hpp"

// Unica camada que conhece APIs do PS4/GoldHEN (OpenOrbis + SDK).
// O resto do plugin e C++ puro e testavel no host.
namespace Platform {

struct ProcessInfo {
    char      title_id[16] = {};
    char      version[8] = {};
    char      name[40] = {};
    uint64_t  base_address = 0;
    bool      ok = false;
};

// Via GoldHEN SDK (sys_sdk_proc_info): title id, versao do app, base.
ProcessInfo GetProcessInfo();

// Segmentos do modulo principal (eboot.bin) via sceKernelGetModuleInfo(0).
RangeSet GetMainModuleRanges();

void Notify(const char* fmt, ...);

// Log em /data/GoldHEN/gtav_menu105.log (sceKernelOpen/Write - NUNCA
// fopen/fprintf de stdio, que e instavel dentro do processo do jogo).
void Log(const char* fmt, ...);

void SleepMs(uint32_t ms);

bool CreateInitThread(void* (*entry)(void*), const char* name);

} // namespace Platform
