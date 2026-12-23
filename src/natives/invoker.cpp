#include "natives/invoker.hpp"
#include "natives/crossmap137.hpp"
#include "natives/crossmap138.hpp"

namespace Natives {

uintptr_t            Invoker::g_table = 0;
RangeSet             Invoker::g_ranges;
RangeMemoryAccess    Invoker::g_rangeAccess;
const MemoryAccess*  Invoker::g_mem = nullptr;
uint64_t             Invoker::g_cacheHashes[Invoker::kCacheSize]{};
NativeHandlerFn      Invoker::g_cacheHandlers[Invoker::kCacheSize]{};
int                    Invoker::g_cacheCount = 0;
int                    Invoker::g_version100x = 0;

bool Invoker::Initialize(uintptr_t table_addr, const RangeSet& ranges) {
    g_ranges = ranges;
    g_rangeAccess.ranges = ranges;
    return Initialize(table_addr, &g_rangeAccess);
}

bool Invoker::Initialize(uintptr_t table_addr, const MemoryAccess* mem) {
    if (table_addr == 0 || mem == nullptr) return false;
    g_table = table_addr;
    g_mem = mem;
    g_cacheCount = 0; // handlers dependem da tabela: recomeca o cache
    return true;
}

bool Invoker::IsReady() { return g_table != 0; }

uintptr_t Invoker::TableAddress() { return g_table; }

void Invoker::SetDetectedVersion(int version100x) { g_version100x = version100x; }

uint64_t Invoker::TranslateHash(uint64_t hash) {
    // 01.05 (e versao desconhecida): hashes day-1 direto na tabela.
    // 01.38: crossmap real (PliskinDev) - a Rockstar randomiza por
    // titulo. IS_PLAYER_ONLINE nao esta no mapa porque e' nativo de
    // sistema (hash invariante entre builds): identidade esta certa.
    // 01.37: crossmap ainda vazio (sem dump publico confirmado).
    if (g_version100x == 138) return Crossmap138Translate(hash);
    if (g_version100x == 137) return Crossmap137Translate(hash);
    return hash;
}

NativeHandlerFn Invoker::GetHandler(uint64_t hash) {
    if (g_table == 0 || hash == 0 || g_mem == nullptr) return nullptr;
    hash = TranslateHash(hash);

    for (int i = 0; i < g_cacheCount; ++i) {
        if (g_cacheHashes[i] == hash) return g_cacheHandlers[i];
    }

    NativeHandlerFn handler = FindNativeHandler(g_table, *g_mem, hash);
    if (handler && g_cacheCount < kCacheSize) {
        g_cacheHashes[g_cacheCount] = hash;
        g_cacheHandlers[g_cacheCount] = handler;
        ++g_cacheCount;
    }
    return handler;
}

} // namespace Natives
