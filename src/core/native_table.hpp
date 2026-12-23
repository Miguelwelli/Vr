#pragma once

#include <cstddef>
#include <cstdint>

#include "core/memory_ranges.hpp"

// Tabela de registro de natives do RAGE (scrNativeRegistrationTable):
// um vetor de 256 buckets; o bucket e (hash & 0xFF). Cada bucket aponta
// para uma lista ligada de nos scrNativeRegistration, cada um com ate
// 7 pares (hash -> handler). Layout x86_64 classico do GTA V ate ~1.48;
// o GTA V 1.05 usa este formato simples (sem ofuscacao XOR).
//
// IMPORTANTE (seguranca): nenhum endereco vindo do binario do jogo e
// dereferenciado sem antes passar por MemoryAccess::CanRead/CanExecute.
// Na versao com RangeSet, "passar" = estar dentro dos segmentos de um
// buffer conhecido; no console, Platform usa
// sceKernelQueryMemoryProtection (os nos ficam no heap do jogo).

using NativeHandlerFn = void (*)(void* scrNativeCallContext);

struct ScrNativeRegistration {
    uint64_t          next_registration; // ponteiro p/ proximo no (0 = fim)
    NativeHandlerFn   handlers[7];
    uint32_t          num_entries;
    uint32_t          reserved;
    uint64_t          hashes[7];
};
static_assert(sizeof(ScrNativeRegistration) == 128, "layout scrNativeRegistration inesperado");
static_assert(offsetof(ScrNativeRegistration, handlers) == 8, "offset handlers");
static_assert(offsetof(ScrNativeRegistration, num_entries) == 64, "offset num_entries");
static_assert(offsetof(ScrNativeRegistration, hashes) == 72, "offset hashes");

struct TableStats {
    int buckets_checked = 0;
    int buckets_non_null = 0;
    int valid_nodes = 0;
    int invalid_nodes = 0;
    int valid_entries = 0;

    // Tabela real do GTA V tem milhares de natives. Exigimos uma fracao
    // alta disso para aceitar um candidato encontrado por varredura.
    bool Acceptable() const {
        return invalid_nodes == 0 && buckets_non_null >= 100 &&
               valid_nodes >= 100 && valid_entries >= 700;
    }
};

// --- versoes com MemoryAccess (usadas no console) ---

// Valida um unico no. Retorna o numero de entries validas ou -1 se o no
// for invalido (fora dos intervalos, handler nao-executavel, hash cujo
// byte baixo nao bate com o bucket, etc).
int ValidateRegistrationNode(uintptr_t node_addr, int bucket_index, const MemoryAccess& mem);

// Inspeciona (sem encontrar handler) a tabela inteira em table_addr
// (256 ponteiros). Preenche stats sem nunca ler memoria nao mapeada.
TableStats InspectNativeTable(uintptr_t table_addr, const MemoryAccess& mem);

// Sonda rapida para varredura de candidatos: verifica apenas os 32
// primeiros buckets. Retorna true se ha nos validos suficientes e
// nenhum invalido - sinal forte o bastante para InspectNativeTable.
bool ProbeNativeTable(uintptr_t table_addr, const MemoryAccess& mem);

// Estrutura "fraca" de tabela: so' forma (buckets nao-nulos, nos
// legiveis com num_entries em [1,7] e cadeia sana), sem conferir
// hash-vs-bucket nem handler executavel. Localiza a tabela em builds
// onde hashes/handlers sao ofuscados/randomizados (caminho de
// diagnostico); a validacao estrita continua decidindo o uso.
struct WeakTableStats {
    int buckets_non_null = 0;
    int nodes_ok = 0;
    int nodes_bad = 0;
    int entries_est = 0;
    bool Plausible() const {
        return buckets_non_null >= 200 && nodes_ok >= 200 &&
               nodes_bad * 10 <= nodes_ok + nodes_bad;
    }
};

WeakTableStats InspectNativeTableWeak(uintptr_t table_addr, const MemoryAccess& mem);

// Caca direta a estrutura da tabela nos segmentos do modulo
// (passo 8 com pre-filtro barato). Retorna o endereco da primeira
// estrutura plausivel ou 0. Se best_addr_out/best_stats_out forem
// passados, recebem o melhor candidato fraco visto (diagnostico).
uintptr_t HuntWeakNativeTable(const RangeSet& ranges, const MemoryAccess& mem,
                              uintptr_t* best_addr_out = nullptr,
                              WeakTableStats* best_stats_out = nullptr);

// Teste rapido: pelo menos 6 dos 8 primeiros buckets apontam para
// nos "fracos" plausiveis (legiveis, num_entries em [1,7]). Serve de
// pre-filtro barato antes da inspecao fraca completa.
bool TableQuickWeakOk(uintptr_t table_addr, const MemoryAccess& mem);

// Caca indireta: varre os qwords dos segmentos do modulo atras de
// ponteiros para arrays de buckets (variavel global ponteiro p/
// tabela, ou array alocado no heap do jogo). Retorna o endereco do
// array de buckets da primeira estrutura plausivel ou 0. Reporta o
// melhor candidato fraco nos params opcionais (diagnostico).
uintptr_t HuntIndirectNativeTable(const RangeSet& ranges, const MemoryAccess& mem,
                                  uintptr_t* best_addr_out = nullptr,
                                  WeakTableStats* best_stats_out = nullptr);

// Busca leniente de handler (diagnostico): segue a cadeia do bucket
// aceitando nos apenas com leitura/contagem/proximo sanos, ignorando
// a validacao dos OUTROS entries do no. Se o hash procurado existir
// com handler executavel, prova que a tabela e' real mesmo quando a
// validacao estrita reprova o conjunto.
bool FindHandlerLenient(uintptr_t table_addr, const MemoryAccess& mem, uint64_t hash,
                        uintptr_t* handler_out);

// Diagnostico detalhado de um candidato: conta nos por classe de
// falha (contagem invalida, proximo ilegivel, hash fora do bucket,
// handler nao-executavel). Usado so' para log quando a validacao
// estrita reprova um candidato estruturalmente parecido.
struct TableDiagnosis {
    int buckets_non_null = 0;
    int nodes_seen = 0;
    int bad_count = 0;
    int bad_next = 0;
    int bad_hash = 0;
    int bad_handler = 0;
    int bad_unreadable = 0;
};

TableDiagnosis DiagnoseNativeTable(uintptr_t table_addr, const MemoryAccess& mem);

// Procura o handler de um hash seguindo a cadeia do bucket correto,
// com todas as mesmas verificacoes de seguranca.
NativeHandlerFn FindNativeHandler(uintptr_t table_addr, const MemoryAccess& mem, uint64_t hash);

// Como FindNativeHandler, mas tambem devolve onde o handler esta
// gravado (endereco do slot) - usado pelo fallback de hook que troca
// o ponteiro na tabela em vez de fazer detour no codigo.
bool FindNativeSlot(uintptr_t table_addr, const MemoryAccess& mem, uint64_t hash,
                    uintptr_t* node_addr_out, int* index_out,
                    NativeHandlerFn* handler_out);

// --- atalhos com RangeSet (testes de host / buffers conhecidos) ---

inline int ValidateRegistrationNode(uintptr_t node_addr, int bucket_index, const RangeSet& ranges) {
    RangeMemoryAccess mem;
    mem.ranges = ranges;
    return ValidateRegistrationNode(node_addr, bucket_index, mem);
}
inline TableStats InspectNativeTable(uintptr_t table_addr, const RangeSet& ranges) {
    RangeMemoryAccess mem;
    mem.ranges = ranges;
    return InspectNativeTable(table_addr, mem);
}
inline bool ProbeNativeTable(uintptr_t table_addr, const RangeSet& ranges) {
    RangeMemoryAccess mem;
    mem.ranges = ranges;
    return ProbeNativeTable(table_addr, mem);
}
inline NativeHandlerFn FindNativeHandler(uintptr_t table_addr, const RangeSet& ranges, uint64_t hash) {
    RangeMemoryAccess mem;
    mem.ranges = ranges;
    return FindNativeHandler(table_addr, mem, hash);
}
inline bool FindNativeSlot(uintptr_t table_addr, const RangeSet& ranges, uint64_t hash,
                           uintptr_t* node_addr_out, int* index_out,
                           NativeHandlerFn* handler_out) {
    RangeMemoryAccess mem;
    mem.ranges = ranges;
    return FindNativeSlot(table_addr, mem, hash, node_addr_out, index_out, handler_out);
}
