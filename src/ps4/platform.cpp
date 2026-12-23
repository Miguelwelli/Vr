#include "ps4/platform.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include <Common.h> // GoldHEN Plugins SDK: Detour, GoldHEN, Utilities
#include <orbis/libkernel.h>

#include "config.hpp"
#include "core/elf_segments.hpp"

namespace Platform {

namespace {
OrbisPthread g_thread = 0;
QueryMemoryAccess g_queryAccess;

RangeSet RangesFromSegmentList(const void* seg_array, uint32_t count, uint32_t seg_size) {
    RangeSet ranges;
    const uint8_t* segs = static_cast<const uint8_t*>(seg_array);
    for (uint32_t i = 0; i < count && i < 4; ++i) {
        // OrbisKernelModuleSegmentInfo { void* address; uint32_t size; int32_t prot; }
        void* addr = nullptr;
        uint32_t size = 0;
        int32_t prot = 0;
        std::memcpy(&addr, segs + i * seg_size + 0, sizeof(addr));
        std::memcpy(&size, segs + i * seg_size + 8, sizeof(size));
        std::memcpy(&prot, segs + i * seg_size + 12, sizeof(prot));
        const bool exec = (prot & VM_PROT_EXECUTE) != 0;
        ranges.Add(reinterpret_cast<uintptr_t>(addr), size, exec);
    }
    return ranges;
}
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

RangeSet GetMainModuleRanges(uint64_t proc_base) {
    const uintptr_t base = static_cast<uintptr_t>(proc_base);

    // 1) Modulo que contem o endereco base do processo principal.
    if (base != 0) {
        OrbisKernelModuleInfoEx info_ex;
        std::memset(&info_ex, 0, sizeof(info_ex));
        info_ex.size = sizeof(info_ex);
        if (sceKernelGetModuleInfoFromAddr(reinterpret_cast<void*>(base), 0, &info_ex) == 0) {
            RangeSet ranges = RangesFromSegmentList(info_ex.segmentInfo, info_ex.segmentCount,
                                                    sizeof(OrbisKernelModuleSegmentInfo));
            if (ranges.ContainsExecutable(base)) {
                // Junta os PT_LOAD do ELF: p_memsz inclui a BSS alem do
                // tamanho de arquivo que o module-info reporta - a
                // tabela pode morar nessa cauda (causa provavel de
                // "tabela nao encontrada" em builds mais novas).
                alignas(8) uint8_t header_copy[0x1000]{};
                std::memcpy(header_copy, reinterpret_cast<const uint8_t*>(base),
                            sizeof(header_copy));
                RangeSet elf_ranges;
                if (ParseElfLoadSegments(header_copy, sizeof(header_copy), base, elf_ranges) > 0) {
                    for (int i = 0; i < elf_ranges.count; ++i) {
                        const MemoryRange& er = elf_ranges.ranges[i];
                        bool dup = false;
                        for (int j = 0; j < ranges.count; ++j) {
                            if (ranges.ranges[j].base == er.base &&
                                ranges.ranges[j].size == er.size &&
                                ranges.ranges[j].executable == er.executable) {
                                dup = true;
                                break;
                            }
                        }
                        if (!dup) ranges.Add(er.base, er.size, er.executable);
                    }
                }
                return ranges;
            }
        }

        // 2) Program headers PT_LOAD do ELF em memoria (base do GoldHEN).
        alignas(8) uint8_t header_copy[0x1000]{};
        const uint8_t* elf = reinterpret_cast<const uint8_t*>(base);
        std::memcpy(header_copy, elf, sizeof(header_copy));
        RangeSet elf_ranges;
        if (ParseElfLoadSegments(header_copy, sizeof(header_copy), base, elf_ranges) > 0 &&
            elf_ranges.ContainsExecutable(base)) {
            return elf_ranges;
        }
    }

    // 3) Fallback: handle 0 (comportamento classico em executaveis).
    OrbisKernelModuleInfo info;
    std::memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    if (sceKernelGetModuleInfo(0, &info) != 0) return RangeSet{};
    RangeSet ranges = RangesFromSegmentList(info.segmentInfo, info.segmentCount,
                                            sizeof(OrbisKernelModuleSegmentInfo));
    if (base == 0 || ranges.ContainsExecutable(base)) return ranges;

    // Ultimo recurso: mesmo que handle 0 seja outro modulo, devolve o que
    // o parser ELF achou (re-lido aqui para nao perder o resultado).
    if (base != 0) {
        alignas(8) uint8_t header_copy[0x1000]{};
        std::memcpy(header_copy, reinterpret_cast<const uint8_t*>(base), sizeof(header_copy));
        RangeSet elf_ranges;
        if (ParseElfLoadSegments(header_copy, sizeof(header_copy), base, elf_ranges) > 0) {
            return elf_ranges;
        }
    }
    return ranges;
}

void QueryMemoryAccess::SetRanges(const RangeSet& ranges) { ranges_ = ranges; }

bool QueryMemoryAccess::QueryCheck(uintptr_t addr, size_t len, int32_t needed_prot) const {
    if (addr < 0x10000ULL || addr >= (1ULL << 47)) return false;
    if (len == 0 || addr + len < addr) return false;

    void* start = nullptr;
    void* end = nullptr;
    int32_t prot = 0;
    if (sceKernelQueryMemoryProtection(reinterpret_cast<void*>(addr), &start, &end, &prot) != 0) {
        return false;
    }
    const uintptr_t map_start = reinterpret_cast<uintptr_t>(start);
    const uintptr_t map_end   = reinterpret_cast<uintptr_t>(end);
    return map_start <= addr && addr + len <= map_end && (prot & needed_prot) == needed_prot;
}

bool QueryMemoryAccess::CanRead(uintptr_t addr, size_t len) const {
    if (ranges_.Contains(addr, len)) return true;
    return QueryCheck(addr, len, VM_PROT_READ);
}

bool QueryMemoryAccess::CanWrite(uintptr_t addr, size_t len) const {
    return QueryCheck(addr, len, VM_PROT_WRITE);
}

bool QueryMemoryAccess::CanExecute(uintptr_t addr) const {
    if (ranges_.ContainsExecutable(addr)) return true;
    return QueryCheck(addr, 1, VM_PROT_EXECUTE);
}

const MemoryAccess* GetQueryMemoryAccess(const RangeSet& ranges) {
    g_queryAccess.SetRanges(ranges);
    return &g_queryAccess;
}

bool MakeWritable(uintptr_t addr, size_t len) {
    // Paginas do Orbis OS tem 16 KiB; alinha para baixo com margem.
    constexpr uintptr_t kPageMask = ~static_cast<uintptr_t>(0x3FFF);
    const uintptr_t page = addr & kPageMask;
    const size_t aligned_len = static_cast<size_t>(((addr - page) + len + 0x3FFF) & kPageMask);
    return sceKernelMprotect(reinterpret_cast<void*>(page), aligned_len, VM_PROT_ALL) == 0;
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
