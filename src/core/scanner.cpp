#include "core/scanner.hpp"

#include <cstring>

namespace {

constexpr size_t kMaxPatternBytes = 64;

struct ParsedPattern {
    uint8_t bytes[kMaxPatternBytes]{};
    bool    mask[kMaxPatternBytes]{};
    size_t  length = 0;
};

int HexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

bool ParsePattern(const char* pattern, ParsedPattern& out) {
    out = ParsedPattern{};
    if (!pattern || !*pattern) return false;

    const char* p = pattern;
    while (*p && out.length < kMaxPatternBytes) {
        while (*p == ' ' || *p == '\t') ++p;
        if (!*p) break;

        if (*p == '?') {
            out.bytes[out.length] = 0;
            out.mask[out.length]  = false;
            ++out.length;
            ++p;
            if (*p == '?') ++p; // aceita "??" como um byte qualquer
        } else {
            const int hi = HexValue(p[0]);
            const int lo = (p[0] && p[1]) ? HexValue(p[1]) : -1;
            if (hi < 0 || lo < 0) return false;
            out.bytes[out.length] = static_cast<uint8_t>((hi << 4) | lo);
            out.mask[out.length]  = true;
            ++out.length;
            p += 2;
        }
    }
    return out.length > 0;
}

} // namespace

uintptr_t ScanPattern(uintptr_t base, size_t size, const char* pattern) {
    return ScanPatternFrom(base, size, pattern, 0);
}

uintptr_t ScanPatternFrom(uintptr_t base, size_t size, const char* pattern, size_t from_offset) {
    ParsedPattern parsed;
    if (base == 0 || size == 0 || !ParsePattern(pattern, parsed)) return 0;
    if (size < parsed.length || from_offset >= size) return 0;

    const uint8_t* data  = reinterpret_cast<const uint8_t*>(base);
    const size_t   limit = size - parsed.length;

    for (size_t i = from_offset; i <= limit; ++i) {
        bool match = true;
        for (size_t j = 0; j < parsed.length; ++j) {
            if (parsed.mask[j] && data[i + j] != parsed.bytes[j]) {
                match = false;
                break;
            }
        }
        if (match) return base + i;
    }
    return 0;
}

int32_t ReadI32(uintptr_t addr) {
    int32_t value = 0;
    std::memcpy(&value, reinterpret_cast<const void*>(addr), sizeof(value));
    return value;
}

uintptr_t ResolveRipRelative(uintptr_t insn_addr, int32_t disp_offset, int32_t insn_len) {
    if (insn_addr == 0) return 0;
    const int32_t disp = ReadI32(insn_addr + static_cast<uintptr_t>(disp_offset));
    return insn_addr + static_cast<uintptr_t>(insn_len) + static_cast<intptr_t>(disp);
}
