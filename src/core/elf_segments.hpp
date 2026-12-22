#pragma once

#include <cstddef>
#include <cstdint>

#include "core/memory_ranges.hpp"

// Parser minimo de um ELF64 em memoria (cabecalho + program headers
// PT_LOAD) - usado para obter os segmentos do eboot.bin a partir do
// endereco base do processo principal.
//
// Por que nao usar apenas sceKernelGetModuleInfo(0)? Num plugin PRX o
// handle 0 pode ser o proprio plugin; o base correto do jogo vem de
// sys_sdk_proc_info (proc_info.base_address). Estrategias em
// Platform::GetMainModuleRanges: sceKernelGetModuleInfoFromAddr(base),
// este parser, e por ultimo GetModuleInfo(0).
//
// Retorna quantos segmentos foram adicionados a `out` (0 se invalido).
int ParseElfLoadSegments(const uint8_t* data, size_t size, uintptr_t base, RangeSet& out);
