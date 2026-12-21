#include "ps4/platform.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include <Common.h> // GoldHEN Plugins SDK: Detour, GoldHEN, Utilities
#include <orbis/libkernel.h>

#include "config.hpp"

namespace Platform {

namespace {
OrbisPthread g_thread = 0;
} // namespace

ProcessInfo GetProcessInfo() {
    ProcessInfo out;
    struct proc_info info;
    std::memset(&info, 0, sizeof(info));
    if (sys_sdk_proc_info(&info) != 0) return out;

    std::strncpy(out.title_id, info.titleid, sizeof(out.title_id) - 1);
    std::strncpy(out.version, info.version, sizeof(out.version) - 1);
    std::strncpy(out.name, info.name, sizeof(out.name) - 1);
    out.base_address = info.base_address;
    out.ok = true;
    return out;
}

RangeSet GetMainModuleRanges() {
    RangeSet ranges;
    OrbisKernelModuleInfo info;
    std::memset(&info, 0, sizeof(info));
    info.size = sizeof(info);

    if (sceKernelGetModuleInfo(0, &info) != 0) return ranges;

    const uint32_t count = info.segmentCount;
    for (uint32_t i = 0; i < count && i < 4; ++i) {
        const bool exec = (info.segmentInfo[i].prot & VM_PROT_EXECUTE) != 0;
        ranges.Add(reinterpret_cast<uintptr_t>(info.segmentInfo[i].address),
                   info.segmentInfo[i].size, exec);
    }
    return ranges;
}

void Notify(const char* fmt, ...) {
    OrbisNotificationRequest req;
    std::memset(&req, 0, sizeof(req));
    req.type = NotificationRequest;
    req.targetId = -1;
    req.useIconImageUri = 1;

    va_list args;
    va_start(args, fmt);
    std::vsnprintf(req.message, sizeof(req.message) - 1, fmt, args);
    va_end(args);
    std::snprintf(req.iconUri, sizeof(req.iconUri), "cxml://psnotification/tex_icon_system");

    sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

void Log(const char* fmt, ...) {
    char buffer[640]{};
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buffer, sizeof(buffer) - 2, fmt, args);
    va_end(args);

    // Linha pronta em buffer: copia com uma unica chamada %s (evita o
    // problema conhecido de va_list longo via printf do SDK).
    std::printf("[GTAV105] %s\n", buffer);

    // FreeBSD (base do Orbis OS): O_WRONLY=0x0001 O_APPEND=0x0008 O_CREAT=0x0200
    const int fd = sceKernelOpen(Config::kLogPath, 0x0200 | 0x0008 | 0x0001, 0777);
    if (fd < 0) return;

    char line[768]{};
    std::snprintf(line, sizeof(line), "[GTAV105] %s\n", buffer);
    sceKernelWrite(fd, line, std::strlen(line));
    sceKernelClose(fd);
}

void SleepMs(uint32_t ms) {
    sceKernelUsleep(static_cast<uint32_t>(ms) * 1000u);
}

bool CreateInitThread(void* (*entry)(void*), const char* name) {
    return scePthreadCreate(&g_thread, nullptr, entry, nullptr, name) == 0;
}

} // namespace Platform
