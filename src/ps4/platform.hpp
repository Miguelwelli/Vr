#pragma once

#include <cstdint>

#include "core/memory_ranges.hpp"

// Unica camada que conhece APIs do PS4/GoldHEN (OpenOrbis + SDK).
// O resto do plugin e C++ puro e testavel no host.
namespace Platform {

struct ProcessInfo {
    char      title_id[16] = {};
    char      version[8] = {};
    char      name[40] = {};
    uint64_t  base_address = 0;
    bool      ok = false;
};

// Via GoldHEN SDK (sys_sdk_proc_info): title id, versao do app, base.
ProcessInfo GetProcessInfo();

// Segmentos do modulo principal (eboot.bin). Estrategia:
//   1) sceKernelGetModuleInfoFromAddr(proc_base)
//   2) parser ELF dos PT_LOAD em proc_base
//   3) sceKernelGetModuleInfo(0) (fallback)
// proc_base vem de sys_sdk_proc_info (handle 0 num PRX pode ser o plugin).
RangeSet GetMainModuleRanges(uint64_t proc_base = 0);

// Sonda de memoria do console: confirma mapeamento/protecao via
// sceKernelQueryMemoryProtection antes de qualquer dereferencia
// (os nos da tabela de natives ficam no heap do jogo).
class QueryMemoryAccess final : public MemoryAccess {
public:
    void SetRanges(const RangeSet& ranges);
    bool CanRead(uintptr_t addr, size_t len) const override;
    bool CanWrite(uintptr_t addr, size_t len) const override;
    bool CanExecute(uintptr_t addr) const override;

private:
    bool QueryCheck(uintptr_t addr, size_t len, int32_t needed_prot) const;
    RangeSet ranges_;
};

// Singleton (uso unico no processo do jogo). Atualiza os ranges e
// devolve o ponteiro estavel para o Invoker.
const MemoryAccess* GetQueryMemoryAccess(const RangeSet& ranges);

// Torna [addr, addr+len) gravavel (mprotect alinhado em pagina de 16K).
bool MakeWritable(uintptr_t addr, size_t len);

void Notify(const char* fmt, ...);

// Log em /data/GoldHEN/gtav_menu105.log (sceKernelOpen/Write - NUNCA
// fopen/fprintf de stdio, que e instavel dentro do processo do jogo).
void Log(const char* fmt, ...);

void SleepMs(uint32_t ms);

bool CreateInitThread(void* (*entry)(void*), const char* name);

} // namespace Platform
