#pragma once
// ---------------------------------------------------------------------------
// GTA V (PS4) 1.00 native invoker
//
// The PS4 build of GTA V 1.00 uses the *classic* (unobfuscated) RAGE native
// registration table: 256 buckets, each a linked list of registrations with
// 7 handler slots + 7 hashes. This is the same layout used by the PC/Xbox
// builds of that era -- it only became XOR-obfuscated in later updates.
//
//   NativeTableAddress (no-ASLR) = 0x3644A28
//   -> RVA inside eboot.bin     = 0x3644A28 - 0x400000 = 0x3244A28
//
// The hash values below are the GTA V 1.00 hashes (NativeDB "1.00" era).
// Unlike later patches (1.27+), 1.00 hashes were *not* re-randomised, so the
// well-known hashes work as-is on both CUSA00411 (EU) and CUSA00419 (US).
// ---------------------------------------------------------------------------

#include <cstdint>
#include <cstring>
#include <type_traits>
#include <type_traits>

namespace Invoker {

struct Vector3 {
    float x, padX;
    float y, padY;
    float z, padZ;
};

struct Vector4 {
    float x, y, z, w;
};

// Layout of the RAGE script native call context on PS4 1.00.
struct NativeCallContext {
    uint64_t*  returnValue;   // points at args[] on entry
    uint32_t   argCount;
    uint32_t   _pad0;
    uint64_t*  argValues;     // points at args[] on entry
    uint32_t   vectorCount;
    uint32_t   _pad1;
    Vector3*   argVectors[4];
    Vector4    tempVectors[4];
    uint64_t   args[32];

    NativeCallContext() : returnValue(args), argCount(0), _pad0(0),
                          argValues(args), vectorCount(0), _pad1(0) {
        std::memset(args, 0, sizeof(args));
        std::memset(argVectors, 0, sizeof(argVectors));
        std::memset(tempVectors, 0, sizeof(tempVectors));
    }

    template <typename T>
    void Push(T value) {
        if (argCount >= 32) return;
        std::memcpy(&args[argCount], &value, sizeof(T) <= 8 ? sizeof(T) : 8);
        ++argCount;
    }

    template <typename T>
    T GetResult() const {
        T result{};
        std::memcpy(&result, args, sizeof(T) <= sizeof(args) ? sizeof(T) : sizeof(args));
        return result;
    }
};

using Handler = void (*)(NativeCallContext*);

// Classic scrNativeRegistration node (PS4 1.00, unobfuscated).
struct Registration {
    Registration* next;
    Handler       handlers[7];
    uint64_t      numEntries;
    uint64_t      hashes[7];
};

// RVA of scrNativeRegistrationTable inside the 1.00 eboot.bin.
constexpr uint64_t kNativeTableRva = 0x3244A28ULL; // 0x3644A28 - 0x400000
constexpr uint64_t kNoAslrBase     = 0x400000ULL;

extern uint64_t g_ebootBase;      // runtime base from sys_sdk_proc_info()
extern uint64_t g_cacheHashes[192];
extern Handler  g_cacheFns[192];
extern int      g_cacheCount;

inline Registration** Table() {
    return reinterpret_cast<Registration**>(g_ebootBase + kNativeTableRva);
}

inline bool PtrLooksValid(uint64_t v) {
    if (!v) return false;
    // eboot.bin sits in the low user range right above its runtime base.
    return v >= g_ebootBase && v < g_ebootBase + 0x10000000ULL;
}

// Bounded lookup: walks bucket `hash & 0xFF` following `next` links.
// Refuses absurd node counts so a wrong table address fails cleanly
// instead of wandering off into garbage memory.
inline Handler GetHandler(uint64_t hash) {
    if (!g_ebootBase) return nullptr;

    for (int i = 0; i < g_cacheCount; ++i) {
        if (g_cacheHashes[i] == hash) return g_cacheFns[i];
    }

    Registration* node = Table()[hash & 0xFF];
    for (int depth = 0; node && depth < 1024; ++depth) {
        if (!PtrLooksValid(reinterpret_cast<uint64_t>(node))) return nullptr;
        const uint64_t count = node->numEntries;
        if (count == 0 || count > 7) return nullptr;
        for (uint64_t i = 0; i < count; ++i) {
            if (node->hashes[i] == hash) {
                Handler fn = node->handlers[i];
                if (!PtrLooksValid(reinterpret_cast<uint64_t>(fn))) return nullptr;
                if (g_cacheCount < 192) {
                    g_cacheHashes[g_cacheCount] = hash;
                    g_cacheFns[g_cacheCount] = fn;
                    ++g_cacheCount;
                }
                return fn;
            }
        }
        node = node->next;
    }
    return nullptr;
}

// Find the registration slot for a hash (used by the table-swap fallback
// hook in main.cpp if the code detour cannot be applied).
inline Registration* FindSlot(uint64_t hash, uint64_t* outIndex) {
    if (!g_ebootBase) return nullptr;
    Registration* node = Table()[hash & 0xFF];
    for (int depth = 0; node && depth < 1024; ++depth) {
        if (!PtrLooksValid(reinterpret_cast<uint64_t>(node))) return nullptr;
        const uint64_t count = node->numEntries;
        if (count == 0 || count > 7) return nullptr;
        for (uint64_t i = 0; i < count; ++i) {
            if (node->hashes[i] == hash) {
                *outIndex = i;
                return node;
            }
        }
        node = node->next;
    }
    return nullptr;
}

template <typename R, typename... Args>
inline R Invoke(uint64_t hash, Args... args) {
    NativeCallContext ctx;
    (ctx.Push(args), ...);
    Handler fn = GetHandler(hash);
    if (fn) fn(&ctx);
    if constexpr (!std::is_same_v<R, void>) {
        return ctx.GetResult<R>();
    }
}

// Jenkins one-at-a-time (the game's GET_HASH_KEY). Used only as a fallback
// sanity check; model names are normally hashed by the game itself.
inline uint32_t Joaat(const char* str) {
    uint32_t hash = 0;
    while (*str) {
        char c = *str++;
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
        hash += static_cast<uint8_t>(c);
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }
    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);
    return hash;
}

} // namespace Invoker
