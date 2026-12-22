#include "core/elf_segments.hpp"

#include <cstring>

namespace {

uint16_t ReadU16(const uint8_t* p) { uint16_t v = 0; std::memcpy(&v, p, sizeof(v)); return v; }
uint32_t ReadU32(const uint8_t* p) { uint32_t v = 0; std::memcpy(&v, p, sizeof(v)); return v; }
uint64_t ReadU64(const uint8_t* p) { uint64_t v = 0; std::memcpy(&v, p, sizeof(v)); return v; }

constexpr uint32_t kPtLoad = 1;
constexpr uint32_t kPfX    = 0x1;

} // namespace

int ParseElfLoadSegments(const uint8_t* data, size_t size, uintptr_t base, RangeSet& out) {
    // ELF64 header: 64 bytes. e_phoff@32, e_phentsize@54, e_phnum@56.
    if (!data || size < 64 || base == 0) return 0;
    if (!(data[0] == 0x7F && data[1] == 'E' && data[2] == 'L' && data[3] == 'F')) return 0;
    if (data[4] != 2) return 0; // ELFCLASS64

    const uint64_t phoff     = ReadU64(data + 32);
    const uint16_t phentsize = ReadU16(data + 54);
    const uint16_t phnum     = ReadU16(data + 56);

    if (phoff == 0 || phentsize < 56 || phnum == 0 || phnum > 64) return 0;
    if (phoff + static_cast<uint64_t>(phnum) * phentsize > size) return 0;

    const int before = out.count;
    for (uint16_t i = 0; i < phnum; ++i) {
        const uint8_t* ph = data + phoff + static_cast<uint64_t>(i) * phentsize;
        if (ReadU32(ph + 0) != kPtLoad) continue;          // p_type
        const uint32_t flags = ReadU32(ph + 4);            // p_flags
        const uint64_t vaddr = ReadU64(ph + 16);           // p_vaddr
        const uint64_t memsz = ReadU64(ph + 40);           // p_memsz
        if (memsz == 0 || memsz > 0x20000000ULL) continue; // sanity (512 MiB max)
        out.Add(base + static_cast<uintptr_t>(vaddr),
                static_cast<size_t>(memsz),
                (flags & kPfX) != 0);
    }
    return out.count - before;
}
