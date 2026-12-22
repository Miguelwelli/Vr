#pragma once

#include <cstddef>
#include <cstdint>

// Intervalo de memoria mapeado (segmento de um modulo ou regiao sintetica
// em testes de host). Toda leitura de ponteiros vindos do binario do jogo
// passa por estas verificacoes antes de dereferenciar.
struct MemoryRange {
    uintptr_t base = 0;
    size_t    size = 0;
    bool      executable = false;

    bool IsValid() const { return base != 0 && size != 0; }

    // [addr, addr+len) precisa estar inteiramente dentro do intervalo.
    bool Contains(uintptr_t addr, size_t len = 1) const {
        if (!IsValid() || addr < base) return false;
        const uintptr_t offset = addr - base;
        return offset <= size && len <= size - offset;
    }
    uintptr_t End() const { return base + size; }
};

struct RangeSet {
    static constexpr int kMaxRanges = 8;

    MemoryRange ranges[kMaxRanges]{};
    int         count = 0;

    void Add(uintptr_t base, size_t size, bool executable) {
        if (count < kMaxRanges && base != 0 && size != 0) {
            ranges[count++] = MemoryRange{base, size, executable};
        }
    }

    bool Contains(uintptr_t addr, size_t len = 1) const {
        for (int i = 0; i < count; ++i) {
            if (ranges[i].Contains(addr, len)) return true;
        }
        return false;
    }

    bool ContainsExecutable(uintptr_t addr) const {
        for (int i = 0; i < count; ++i) {
            if (ranges[i].executable && ranges[i].Contains(addr, 1)) return true;
        }
        return false;
    }

    // Primeiro intervalo executavel (segmento .text do modulo principal).
    const MemoryRange* FirstExecutable() const {
        for (int i = 0; i < count; ++i) {
            if (ranges[i].executable) return &ranges[i];
        }
        return nullptr;
    }
};

// ---------------------------------------------------------------------------
// Abstracao de "posso ler/escrever/executar neste endereco sem crashar?".
//
// Essencial no PS4: os nos da scrNativeRegistrationTable do GTA V ficam
// no HEAP do jogo (fora dos segmentos do eboot), entao conferir apenas
// os intervalos do modulo rejeitaria a tabela real. No console, a
// implementacao (Platform) usa sceKernelQueryMemoryProtection para
// confirmar o mapeamento antes de qualquer dereferencia; em testes de
// host, RangeMemoryAccess confere contra buffers sinteticos.
// ---------------------------------------------------------------------------
class MemoryAccess {
public:
    virtual ~MemoryAccess() = default;
    virtual bool CanRead(uintptr_t addr, size_t len) const = 0;
    virtual bool CanWrite(uintptr_t addr, size_t len) const { return CanRead(addr, len); }
    virtual bool CanExecute(uintptr_t addr) const = 0;
};

class RangeMemoryAccess final : public MemoryAccess {
public:
    RangeSet ranges;

    bool CanRead(uintptr_t addr, size_t len) const override {
        return ranges.Contains(addr, len);
    }
    bool CanWrite(uintptr_t addr, size_t len) const override {
        for (int i = 0; i < ranges.count; ++i) {
            if (!ranges.ranges[i].executable && ranges.ranges[i].Contains(addr, len)) return true;
        }
        return false;
    }
    bool CanExecute(uintptr_t addr) const override {
        return ranges.ContainsExecutable(addr);
    }
};
