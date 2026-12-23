#pragma once

#include <cstdint>
#include <cstring>
#include <type_traits>

#include "core/memory_ranges.hpp"
#include "core/native_table.hpp"

// ---------------------------------------------------------------------------
// Chamador de natives do GTA V (RAGE scrNativeCallContext).
//
// O layout abaixo reproduz o ABI esperado pelos handlers de native do
// GTA V PS4: ponteiro de retorno, contagem de argumentos, ponteiro p/
// argumentos (slots de 8 bytes), contagem de dados e o espaco de vetores.
// Cada chamada monta um contexto na stack e invoca o handler resolvido
// pelo hash na NativeRegistrationTable.
//
// Seguranca: se a tabela nao estiver inicializada ou o hash nao existir
// nesta versao do jogo, Invoke() simplesmente nao chama nada e retorna
// zero - nunca dereferencia ponteiro nulo/invalido.
// ---------------------------------------------------------------------------

namespace Natives {

struct Vector3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};

// Vector3 retornado por natives do RAGE vem com padding de 8 bytes
// por componente (thunk de retorno por referencia empacotada).
struct PaddedVector3 {
    float x;    uint32_t _pad0;
    float y;    uint32_t _pad1;
    float z;    uint32_t _pad2;
    Vector3 ToVec3() const { return Vector3{x, y, z}; }
};

// Buffer de saida de 16 bytes usado por natives como
// GET_PED_LAST_WEAPON_IMPACT_COORD (escreve xyzw).
struct Vector3Out {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 0.0f;
};

using Void    = void;
using Any     = uint32_t;
using Hash    = uint32_t;
using Entity  = int32_t;
using Player  = int32_t;
using Ped     = Entity;
using Vehicle = Entity;
using Object  = Entity;
using Cam     = int32_t;
using Blip    = int32_t;
using Pickup  = int32_t;

class ScrNativeCallContext {
protected:
    void*    m_pReturn;
    uint32_t m_nArgCount;
    void*    m_pArgs;
    uint32_t m_nDataCount;
    alignas(uintptr_t) uint8_t m_vectorSpace[192];

public:
    template <typename T>
    T GetArgument(int idx) const {
        const intptr_t* args = reinterpret_cast<const intptr_t*>(m_pArgs);
        return *reinterpret_cast<const T*>(&args[idx]);
    }
    template <typename T>
    void SetResult(int idx, T value) {
        intptr_t* ret = reinterpret_cast<intptr_t*>(m_pReturn);
        *reinterpret_cast<T*>(&ret[idx]) = value;
    }
    uint32_t GetArgumentCount() const { return m_nArgCount; }
};

class NativeContext : public ScrNativeCallContext {
private:
    static constexpr uint32_t kMaxParams = 32;
    static constexpr uint32_t kSlotSize  = 8;
    alignas(uintptr_t) uint8_t m_stack[kMaxParams * kSlotSize]{};

public:
    NativeContext() {
        m_pArgs      = m_stack;
        m_pReturn    = m_stack;
        m_nArgCount  = 0;
        m_nDataCount = 0;
    }

    template <typename T>
    void Push(T value) {
        static_assert(sizeof(T) <= kSlotSize, "native argument maior que 8 bytes");
        if (m_nArgCount >= kMaxParams) return;
        uint64_t slot = 0;
        std::memcpy(&slot, &value, sizeof(T));
        std::memcpy(m_stack + (m_nArgCount * kSlotSize), &slot, kSlotSize);
        ++m_nArgCount;
    }

    template <typename T>
    T GetResult() const {
        T result{};
        std::memcpy(&result, m_stack, sizeof(T));
        return result;
    }
};

class Invoker {
public:
    static bool          Initialize(uintptr_t table_addr, const RangeSet& ranges);
    // Versao para o console: a sonda de memoria e a de
    // sceKernelQueryMemoryProtection (nos da tabela ficam no heap).
    static bool          Initialize(uintptr_t table_addr, const MemoryAccess* mem);
    static bool          IsReady();
    static uintptr_t     TableAddress();
    static NativeHandlerFn GetHandler(uint64_t hash);
    // Versao do jogo detectada (105, 137 ou 0): habilita a traducao
    // de hashes day-1 -> atuais via crossmap da build (so' 1.37+).
    static void SetDetectedVersion(int version100x);
    // day-1 -> hash atual da build detectada (uso do gate de checks).
    static uint64_t TranslateForLookup(uint64_t hash) { return TranslateHash(hash); }
    static int DetectedVersion() { return g_version100x; }

    template <typename R, typename... Args>
    static R Invoke(uint64_t hash, Args... args) {
        NativeContext ctx;
        (ctx.Push(args), ...);

        NativeHandlerFn handler = GetHandler(hash);
        if (!handler) {
            // Native inexistente nesta versao: devolve zero explicito.
            // (Sem isto, GetResult leria o primeiro argumento como se
            // fosse o retorno - ex.: um Entity id viraria "true".)
            if constexpr (!std::is_void_v<R>) {
                return R{};
            }
        } else {
            handler(&ctx);
            if constexpr (!std::is_void_v<R>) {
                return ctx.GetResult<R>();
            }
        }
    }

private:
    static uintptr_t        g_table;   // definido em invoker.cpp
    static RangeSet         g_ranges;
    static RangeMemoryAccess g_rangeAccess;
    static const MemoryAccess* g_mem;
    // Cache hash -> handler (enderecos nao mudam depois do registro;
    // evita revalidar a cadeia da tabela a cada chamada de native).
    static constexpr int kCacheSize = 192;
    static uint64_t          g_cacheHashes[kCacheSize];
    static NativeHandlerFn   g_cacheHandlers[kCacheSize];
    static int               g_cacheCount;
    static int               g_version100x; // 105, 137 ou 0 (desconhecida)
    static uint64_t TranslateHash(uint64_t hash);
};

// Jenkins one-at-a-time (joaat) - hash de strings como modelos/armas.
inline uint32_t Joaat(const char* str) {
    uint32_t hash = 0;
    while (*str) {
        char c = *str++;
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        hash += static_cast<uint32_t>(static_cast<unsigned char>(c));
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }
    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);
    return hash;
}

} // namespace Natives
