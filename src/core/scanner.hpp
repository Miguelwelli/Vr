#pragma once

#include <cstddef>
#include <cstdint>

#include "core/memory_ranges.hpp"

// Busca um padrao de bytes estilo IDA em [base, base+size).
// Exemplo: "48 8D 0D ? ? ? ? 48 8B 14 FA"
// Retorna o endereco absoluto do match ou 0.
uintptr_t ScanPattern(uintptr_t base, size_t size, const char* pattern);

// Resolve um deslocamento RIP-relativo de 32 bits dentro de uma instrucao:
//   alvo = endereco_da_instrucao + insn_len + *(int32*)(insn + disp_offset)
uintptr_t ResolveRipRelative(uintptr_t insn_addr, int32_t disp_offset, int32_t insn_len);
int32_t   ReadI32(uintptr_t addr);
