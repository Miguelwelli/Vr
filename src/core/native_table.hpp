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
// IMPORTANTE (seguranca): nenhum endereco vindo do binario e dereferenciado
// sem antes ser conferido contra os RangeSet de modulos conhecidos.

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

// Valida um unico no. Retorna o numero de entries validas ou -1 se o no
// for invalido (fora dos intervalos, handler fora do texto, hash cujo
// byte baixo nao bate com o bucket, etc).
int ValidateRegistrationNode(uintptr_t node_addr, int bucket_index, const RangeSet& ranges);

// Inspeciona (sem encontrar handler) a tabela inteira em table_addr
// (256 ponteiros). Preenche stats. Nenhuma leitura fora de `ranges`
// e feita: candidato invalido apenas gera invalid_nodes.
TableStats InspectNativeTable(uintptr_t table_addr, const RangeSet& ranges);

// Sonda rapida para varredura de candidatos: verifica apenas os 32
// primeiros buckets. Retorna true se ha nos validos suficientes e
// nenhum invalido - sinal forte o bastante para rodar InspectNativeTable.
bool ProbeNativeTable(uintptr_t table_addr, const RangeSet& ranges);

// Procura o handler de um hash seguindo a cadeia do bucket correto,
// com todas as mesmas verificacoes de intervalo. Retorna nullptr se
// nao achar (ou se a tabela parecer corrompida naquele ponto).
NativeHandlerFn FindNativeHandler(uintptr_t table_addr, const RangeSet& ranges, uint64_t hash);
