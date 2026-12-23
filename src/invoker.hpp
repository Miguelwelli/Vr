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

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <type_traits>

extern "C" int32_t sceKernelQueryMemoryProtection(void* addr, void** start,
                                                  void** end, int32_t* prot);

namespace Invoker {

struct Vector3 {
    float x, padX;
    float y, padY;
    float z, padZ;
};

struct Vector4 {
    float x, y, z, w;
};

// Layout padrao do contexto de chamada de natives (RAGE scrNativeCallContext,
// identico de 1.00 ate 1.57): vetores de script sao PONTEIROS e o resultado
// vetorial volta em tempVectors[dataCount++] (m_ResultVectors @64).
struct NativeCallContext {
    uint64_t*  returnValue;   // @0  aponta para args[]
    uint32_t   argCount;      // @8
    uint32_t   _pad0;         // @12
    uint64_t*  argValues;     // @16 aponta para args[]
    uint32_t   dataCount;     // @24 (contador de resultados vetoriais)
    uint32_t   _pad1;         // @28
    Vector3*   argVectors[4]; // @32 ponteiros para vetores de script
    Vector4    tempVectors[4]; // @64 resultados vetoriais temporarios
    uint64_t   args[32];      // @128

    Vector3 m_vecOut{};       // destino de argVectors[0] em retornos Vector3

    NativeCallContext() : returnValue(args), argCount(0), _pad0(0),
                          argValues(args), dataCount(0), _pad1(0),
                          argVectors{}, tempVectors{}, args{} {
        std::memset(args, 0, sizeof(args));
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

static_assert(offsetof(NativeCallContext, argValues) == 16, "ABI argValues");
static_assert(offsetof(NativeCallContext, dataCount) == 24, "ABI dataCount");
static_assert(offsetof(NativeCallContext, argVectors) == 32, "ABI argVectors");
static_assert(offsetof(NativeCallContext, tempVectors) == 64, "ABI tempVectors");
static_assert(offsetof(NativeCallContext, args) == 128, "ABI args");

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
extern uint64_t g_tableAddr;      // scrNativeRegistrationTable resolvida (0 = usar RVA fixo)
extern uint64_t g_cacheHashes[192];
extern Handler  g_cacheFns[192];
extern int      g_cacheCount;

// --- perfil (definido em runtime pelo InitWorker) ---------------------------
extern int      g_era;            // 0 = classico (1.00/1.05/1.55), 1 = mascarado (1.57)
extern uint64_t g_maskHashes[16384]; // mapa hash->handler do walk mascarado (1.57)
extern Handler  g_maskFns[16384];
extern uint32_t g_maskCount;
extern bool     g_maskUsable;

inline Registration** Table() {
    const uint64_t addr = g_tableAddr ? g_tableAddr : (g_ebootBase + kNativeTableRva);
    return reinterpret_cast<Registration**>(addr);
}

inline bool PtrLooksValid(uint64_t v) {
    // Canonical low-half user address, 8-byte aligned. NOTE: registration
    // nodes live on the game's heap, NOT inside the eboot image, so no
    // range check against the module base is valid here -- and a plain
    // dereference of an unmapped address would crash the game. Callers
    // that are about to dereference must go through IsMappedReadable().
    return v >= 0x10000ULL && v < (1ULL << 47) && (v & 7) == 0;
}

inline bool QueryProt(uint64_t v, int32_t* outProt) {
    void* start = nullptr;
    void* end = nullptr;
    int32_t prot = 0;
    if (sceKernelQueryMemoryProtection(reinterpret_cast<void*>(v), &start,
                                       &end, &prot) != 0) {
        return false;
    }
    if (reinterpret_cast<uint64_t>(start) > v ||
        reinterpret_cast<uint64_t>(end) <= v) {
        return false;
    }
    *outProt = prot;
    return true;
}

inline bool IsMappedReadable(uint64_t v) {
    if (!PtrLooksValid(v)) return false;
    int32_t prot = 0;
    return QueryProt(v, &prot) && (prot & 0x1) != 0; // VM_PROT_READ
}

inline bool IsMappedExecutable(uint64_t v) {
    if (v < 0x10000ULL || v >= (1ULL << 47)) return false;
    int32_t prot = 0;
    return QueryProt(v, &prot) && (prot & 0x4) != 0; // VM_PROT_EXECUTE
}


// --- descoberta da tabela ---------------------------------------------------
// Builds 1.00 e 1.05 do PS4 usam o mesmo formato classico e (ate prova em
// contrario) os mesmos hashes da era 1.00, mas o RVA da tabela muda entre
// builds. Em vez de depender de um unico RVA, validamos a tabela com hashes
// conhecidos e, se o RVA padrao nao validar, varremos a imagem do eboot
// procurando um array de 256 buckets que contenha esses hashes.
constexpr uint64_t kProbeGetHashKey     = 0xD24D37CC275948CCULL;
constexpr uint64_t kProbeIsPlayerOnline = 0xF25D331DC2627BBCULL;
constexpr uint64_t kProbeGetFrameCount  = 0xFC8202EFC642E6F2ULL;
constexpr uint64_t kProbePlayerPedId    = 0xD80958FC74E988A6ULL;
constexpr uint64_t kProbeDrawRect       = 0x3A618A217E5154F0ULL;
constexpr uint64_t kProbes[] = {kProbeGetHashKey, kProbeIsPlayerOnline,
                                kProbeGetFrameCount, kProbePlayerPedId,
                                kProbeDrawRect};

inline Handler FindInTable(uint64_t tableAddr, uint64_t hash) {
    if (!tableAddr) return nullptr;
    Registration** buckets = reinterpret_cast<Registration**>(tableAddr);
    Registration* node = buckets[hash & 0xFF];
    for (int depth = 0; node && depth < 1024; ++depth) {
        if (!IsMappedReadable(reinterpret_cast<uint64_t>(node))) return nullptr;
        const uint64_t count = node->numEntries;
        if (count == 0 || count > 7) return nullptr;
        for (uint64_t i = 0; i < count; ++i) {
            if (node->hashes[i] == hash) {
                Handler fn = node->handlers[i];
                if (!IsMappedExecutable(reinterpret_cast<uint64_t>(fn))) return nullptr;
                return fn;
            }
        }
        node = node->next;
    }
    return nullptr;
}

// Quantos hashes de sonda esta tabela contem (0..5).
inline int ValidateTableAt(uint64_t tableAddr) {
    int found = 0;
    for (uint64_t h : kProbes) {
        if (FindInTable(tableAddr, h)) ++found;
    }
    return found;
}

// Tamanho mapeado do eboot, lido do ELF header em g_ebootBase (phdrs PT_LOAD).
inline uint64_t ModuleSpan() {
    const uint64_t base = g_ebootBase;
    if (!base) return 0;
    const uint32_t magic = *reinterpret_cast<const uint32_t*>(base);
    if (magic != 0x464C457FULL) return 0x4000000ULL; // fallback de 64 MiB
    const uint64_t phoff = *reinterpret_cast<const uint64_t*>(base + 32);
    const uint16_t phentsize = *reinterpret_cast<const uint16_t*>(base + 54);
    uint16_t phnum = *reinterpret_cast<const uint16_t*>(base + 56);
    if (phnum == 0 || phnum > 64 || phentsize < 56) return 0x4000000ULL;
    if (phnum == 0xFFFF) { // PN_XNUM: real count tambem pode estar no section header 0; fallback seguro
        return 0x4000000ULL;
    }
    uint64_t end = 0;
    for (uint16_t i = 0; i < phnum; ++i) {
        const uint64_t ph = base + phoff + (uint64_t)i * phentsize;
        const uint32_t type = *reinterpret_cast<const uint32_t*>(ph);
        if (type != 1) continue; // PT_LOAD
        const uint64_t vaddr = *reinterpret_cast<const uint64_t*>(ph + 16);
        const uint64_t memsz = *reinterpret_cast<const uint64_t*>(ph + 40);
        if (vaddr + memsz > end) end = vaddr + memsz;
    }
    if (end == 0 || end > 0x10000000ULL) return 0x4000000ULL;
    return (end + 0xFFF) & ~0xFFFULL;
}

// Segmentos PT_LOAD do eboot (lidos do ELF header), para a varredura.
struct Segment {
    uint64_t begin, end;
    uint32_t flags;
};

inline int ModuleSegments(Segment* out, int maxSegs) {
    const uint64_t base = g_ebootBase;
    if (!base) return 0;
    const uint32_t magic = *reinterpret_cast<const uint32_t*>(base);
    if (magic != 0x464C457FULL) {
        out[0] = {base, base + 0x4000000ULL, 7};
        return 1;
    }
    const uint64_t phoff = *reinterpret_cast<const uint64_t*>(base + 32);
    const uint16_t phentsize = *reinterpret_cast<const uint16_t*>(base + 54);
    const uint16_t phnum = *reinterpret_cast<const uint16_t*>(base + 56);
    if (phnum == 0 || phnum >= 0xFFFF || phentsize < 56) {
        out[0] = {base, base + 0x4000000ULL, 7};
        return 1;
    }
    // O eboot Orbis usa vaddr absoluto (0x400000 + offset) em vez de 0-based.
    // Normalizamos pelo menor vaddr PT_LOAD para valer nos dois casos.
    uint64_t minVaddr = ~0ULL;
    for (uint16_t i = 0; i < phnum; ++i) {
        const uint64_t ph = base + phoff + (uint64_t)i * phentsize;
        if (*reinterpret_cast<const uint32_t*>(ph) != 1) continue; // PT_LOAD
        const uint64_t vaddr = *reinterpret_cast<const uint64_t*>(ph + 16);
        if (vaddr < minVaddr) minVaddr = vaddr;
    }
    if (minVaddr == ~0ULL) minVaddr = 0;

    int n = 0;
    for (uint16_t i = 0; i < phnum && n < maxSegs; ++i) {
        const uint64_t ph = base + phoff + (uint64_t)i * phentsize;
        if (*reinterpret_cast<const uint32_t*>(ph) != 1) continue; // PT_LOAD
        const uint32_t flags = *reinterpret_cast<const uint32_t*>(ph + 4);
        const uint64_t vaddr = *reinterpret_cast<const uint64_t*>(ph + 16);
        const uint64_t memsz = *reinterpret_cast<const uint64_t*>(ph + 40);
        if (!memsz) continue;
        const uint64_t off = vaddr - minVaddr;
        out[n++] = {base + off, base + off + memsz, flags};
    }
    if (n == 0) {
        out[0] = {base, base + 0x4000000ULL, 7};
        return 1;
    }
    return n;
}

// Varre os segmentos gravaveis procurando o array de 256 ponteiros da tabela.
// A tabela fica em .data/.bss do eboot; os nos ficam no heap do jogo, por
// isso cada ponteiro so e dereferenciado depois de confirmar o mapeamento.
inline uint64_t ScanForTable() {
    if (!g_ebootBase) return 0;
    Segment segs[16];
    const int nseg = ModuleSegments(segs, 16);
    const uint64_t bucket = kProbeIsPlayerOnline & 0xFF;
    for (int s = 0; s < nseg; ++s) {
        if (!(segs[s].flags & 2)) continue; // PF_W: so segmentos gravaveis
        const uint64_t begin = segs[s].begin;
        const uint64_t end = segs[s].end;
        if (end <= begin || end - begin > 0x20000000ULL) continue;
        for (uint64_t cand = begin; cand + 256 * 8 <= end; cand += 8) {
            // Nunca ler pagina nao mapeada: segmento mal calculado em
            // outra build nao pode derrubar o jogo (CE-34878-0).
            if ((cand & 0xFFFULL) == 0 && !IsMappedReadable(cand)) {
                cand += 0x1000ULL - 8; // proxima pagina (loop soma 8)
                continue;
            }
            Registration** buckets = reinterpret_cast<Registration**>(cand);
            Registration* node = buckets[bucket];
            const uint64_t na = reinterpret_cast<uint64_t>(node);
            if (!PtrLooksValid(na)) continue;
            if (!IsMappedReadable(na)) continue;
            const uint64_t count = node->numEntries;
            if (count == 0 || count > 7) continue;
            bool has = false;
            for (uint64_t i = 0; i < count; ++i) {
                if (node->hashes[i] == kProbeIsPlayerOnline) { has = true; break; }
            }
            if (!has) continue;
            if (ValidateTableAt(cand) >= 3) return cand;
        }
    }
    return 0;
}

// Resolve a tabela: RVA padrao (1.00) se validar, senao scan (1.05 etc.).
inline uint64_t ResolveTable() {
    if (g_tableAddr) return g_tableAddr;
    const uint64_t known = g_ebootBase + kNativeTableRva;
    if (ValidateTableAt(known) >= 3) {
        g_tableAddr = known;
        return known;
    }
    const uint64_t found = ScanForTable();
    g_tableAddr = found ? found : known;
    return g_tableAddr;
}

// 1 se uma tabela com os hashes conhecidos foi localizada (g_tableAddr
// atualizado); 0 caso contrario. Pode ser chamada em loop pelo init.
inline int ProbeTable() {
    if (g_tableAddr && ValidateTableAt(g_tableAddr) >= 3) return 1;
    g_tableAddr = 0;
    const uint64_t known = g_ebootBase + kNativeTableRva;
    if (ValidateTableAt(known) >= 3) {
        g_tableAddr = known;
        return 1;
    }
    const uint64_t found = ScanForTable();
    if (found) {
        g_tableAddr = found;
        return 1;
    }
    return 0;
}

// --- deteccao estrutural ----------------------------------------------------
// Se os hashes de sonda nao aparecem, ainda da pra saber se EXISTE uma
// tabela de 256 buckets neste processo (nos legiveis, contagens 1..7,
// handlers executaveis em quase todos os buckets amostrados). Isso separa
// "tabela nao achada" de "tabela achada, mas hashes trocados (salting)".
inline int StructuralScore(uint64_t tableAddr) {
    if (!tableAddr) return 0;
    Registration** buckets = reinterpret_cast<Registration**>(tableAddr);
    int score = 0;
    for (int b = 0; b < 256; b += 16) {
        Registration* node = buckets[b];
        if (!IsMappedReadable(reinterpret_cast<uint64_t>(node))) continue;
        const uint64_t count = node->numEntries;
        if (count == 0 || count > 7) continue;
        bool anyExec = false;
        for (uint64_t i = 0; i < count; ++i) {
            if (IsMappedExecutable(reinterpret_cast<uint64_t>(node->handlers[i]))) {
                anyExec = true;
                break;
            }
        }
        if (anyExec) ++score;
    }
    return score; // maximo 16
}

inline uint64_t ScanStructural() {
    if (!g_ebootBase) return 0;
    Segment segs[16];
    const int nseg = ModuleSegments(segs, 16);
    uint64_t bestAddr = 0;
    int bestScore = 0;
    for (int s = 0; s < nseg; ++s) {
        if (!(segs[s].flags & 2)) continue; // PF_W
        const uint64_t begin = segs[s].begin;
        const uint64_t end = segs[s].end;
        if (end <= begin || end - begin > 0x20000000ULL) continue;
        for (uint64_t cand = begin; cand + 256 * 8 <= end; cand += 8) {
            if ((cand & 0xFFFULL) == 0 && !IsMappedReadable(cand)) {
                cand += 0x1000ULL - 8; // proxima pagina (loop soma 8)
                continue;
            }
            Registration** buckets = reinterpret_cast<Registration**>(cand);
            Registration* node = buckets[0];
            const uint64_t na = reinterpret_cast<uint64_t>(node);
            if (!PtrLooksValid(na)) continue;
            if (!IsMappedReadable(na)) continue;
            const uint64_t count = node->numEntries;
            if (count == 0 || count > 7) continue;
            bool anyExec = false;
            for (uint64_t i = 0; i < count; ++i) {
                if (IsMappedExecutable(reinterpret_cast<uint64_t>(node->handlers[i]))) {
                    anyExec = true;
                    break;
                }
            }
            if (!anyExec) continue;
            const int score = StructuralScore(cand);
            if (score > bestScore) {
                bestScore = score;
                bestAddr = cand;
                if (bestScore >= 14) return bestAddr;
            }
        }
    }
    return bestScore >= 10 ? bestAddr : 0;
}

// Bounded lookup: walks bucket `hash & 0xFF` following `next` links.
// Refuses absurd node counts so a wrong table address fails cleanly
// instead of wandering off into garbage memory.
inline Handler FindMasked(uint64_t hash);

inline Handler GetHandler(uint64_t hash) {
    if (!g_ebootBase) return nullptr;
    if (g_era == 1) return FindMasked(hash);

    for (int i = 0; i < g_cacheCount; ++i) {
        if (g_cacheHashes[i] == hash) return g_cacheFns[i];
    }

    const uint64_t addr = g_tableAddr ? g_tableAddr : (g_ebootBase + kNativeTableRva);
    Handler fn = FindInTable(addr, hash);
    if (fn && g_cacheCount < 192) {
        g_cacheHashes[g_cacheCount] = hash;
        g_cacheFns[g_cacheCount] = fn;
        ++g_cacheCount;
    }
    return fn;
}

// Find the registration slot for a hash (used by the table-swap fallback
// hook in main.cpp if the code detour cannot be applied).
inline Registration* FindSlot(uint64_t hash, uint64_t* outIndex) {
    if (!g_ebootBase) return nullptr;
    Registration* node = Table()[hash & 0xFF];
    for (int depth = 0; node && depth < 1024; ++depth) {
        if (!IsMappedReadable(reinterpret_cast<uint64_t>(node))) return nullptr;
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
inline R CallHandler(Handler fn, Args... args) {
    NativeCallContext ctx;
    if constexpr (std::is_same_v<R, Vector3>) {
        ctx.argVectors[0] = &ctx.m_vecOut;
        ctx.dataCount = 1;
    }
    (ctx.Push(args), ...);
    if (fn) fn(&ctx);
    if constexpr (std::is_same_v<R, Vector3>) {
        return Vector3{ctx.tempVectors[0].x, 0.0f, ctx.tempVectors[0].y, 0.0f,
                       ctx.tempVectors[0].z, 0.0f};
    } else if constexpr (!std::is_same_v<R, void>) {
        return ctx.GetResult<R>();
    }
}

template <typename R, typename... Args>
inline R Invoke(uint64_t hash, Args... args) {
    return CallHandler<R>(GetHandler(hash), args...);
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


// --- perfil mascarado (GTA V 1.57, CUSA00411) -------------------------------
// A partir da 1.57 o registro de natives e mascarado com XOR e so existe no
// processo rodando. Esquema de mascara (derivado de scrCommandHash::Insert):
//   noh: +0x00/+0x04 next ^ (nodeKey ^ (u32)noh)
//        +0x08 nodeKey
//        +0x10 handlers (texto claro, 8 bytes cada)
//        +0x48 count = campoA ^ campoB(+0x4C) ^ (u32)(noh+0x48)
//        entradas @+0x54 stride 0x10: hashLo = campo ^ entryKey ^ (u32)&campo,
//                                     hashHi = campo ^ entryKey ^ (u32)&entrada,
//                                     entryKey @ entrada+8
// Cabecas de bucket (tab + 8*b) sao ponteiros em claro.
constexpr uint64_t kMaskedTableRva   = 0x3E0F910ULL; // g_scrCommandHashTable (1.57)
constexpr uint64_t kHookRva157       = 0xAA9310ULL;  // GET_PLAYER_PED (hook de frame)
constexpr uint64_t kRvaGetHashKey157 = 0x9F6DE0ULL;
constexpr uint64_t kEbootTextSize157 = 0x2ECC000ULL;
constexpr uint64_t kHashGetHashKey157 = 0x70E57E9927B6BA58ULL;
// Prologo de GET_PLAYER_PED (15B cobrem o patch de 14B do detour; nenhum e
// RIP-relative, entao o stub do GoldHEN pode realoca-lo sem quebra).
constexpr uint8_t kHookPrologue157[14] = {0x55, 0x48, 0x89, 0xE5, 0x53, 0x50,
                                          0x48, 0x89, 0xFB, 0x48, 0x8B, 0x43,
                                          0x10, 0x8B};

inline bool MaskedHookSignatureOk() {
    if (!g_ebootBase) return false;
    const uint64_t at = g_ebootBase + kHookRva157;
    if (!IsMappedReadable(at)) return false;
    return std::memcmp(reinterpret_cast<const void*>(at), kHookPrologue157,
                       sizeof(kHookPrologue157)) == 0;
}

inline void MaskInsert(uint64_t hash, Handler fn) {
    if (!hash || g_maskCount >= 8192) return;
    uint32_t i = static_cast<uint32_t>(hash ^ (hash >> 32)) & 16383u;
    for (;;) {
        if (g_maskHashes[i] == 0) {
            g_maskHashes[i] = hash;
            g_maskFns[i] = fn;
            ++g_maskCount;
            return;
        }
        if (g_maskHashes[i] == hash) {
            g_maskFns[i] = fn;
            return;
        }
        i = (i + 1) & 16383u;
    }
}

inline Handler FindMasked(uint64_t hash) {
    if (!hash || !g_maskCount) return nullptr;
    uint32_t i = static_cast<uint32_t>(hash ^ (hash >> 32)) & 16383u;
    for (uint32_t probes = 0; probes < 16384; ++probes) {
        if (g_maskHashes[i] == 0) return nullptr;
        if (g_maskHashes[i] == hash) return g_maskFns[i];
        i = (i + 1) & 16383u;
    }
    return nullptr;
}

// Constroi o mapa hash->handler caminhando o registro mascarado e prova o
// resultado chamando GET_HASH_KEY("vrproof") e conferindo o joaat. Retorna
// true somente se a prova passar.
inline bool BuildMaskedTable() {
    g_maskCount = 0;
    g_maskUsable = false;
    std::memset(g_maskHashes, 0, sizeof(g_maskHashes));
    std::memset(g_maskFns, 0, sizeof(g_maskFns));
    if (!g_ebootBase) return false;
    const uint64_t table = g_ebootBase + kMaskedTableRva;
    if (!IsMappedReadable(table) || !IsMappedReadable(table + 2040)) return false;
    const uint64_t codeLo = g_ebootBase;
    const uint64_t codeHi = g_ebootBase + kEbootTextSize157;
    uint32_t rejected = 0;
    for (uint32_t b = 0; b < 256; ++b) {
        uint64_t node = *reinterpret_cast<const uint64_t*>(table + 8ull * b);
        for (uint32_t chain = 0; node && chain < 256; ++chain) {
            if (!IsMappedReadable(node)) break;
            const uint32_t nodeKey = *reinterpret_cast<const uint32_t*>(node + 0x08);
            const uint32_t ca = *reinterpret_cast<const uint32_t*>(node + 0x48);
            const uint32_t cb = *reinterpret_cast<const uint32_t*>(node + 0x4C);
            const uint32_t count = ca ^ cb ^ static_cast<uint32_t>(node + 0x48);
            if (count > 7) break;
            for (uint32_t i = 0; i < count; ++i) {
                const uint64_t field = node + 0x54 + 16ull * i;
                const uint32_t ekey = *reinterpret_cast<const uint32_t*>(field + 8);
                const uint32_t lo = *reinterpret_cast<const uint32_t*>(field) ^ ekey ^
                                    static_cast<uint32_t>(field);
                const uint32_t hi = *reinterpret_cast<const uint32_t*>(field + 4) ^ ekey ^
                                    static_cast<uint32_t>(field);
                const uint64_t hash = (static_cast<uint64_t>(hi) << 32) | lo;
                Handler fn = *reinterpret_cast<Handler*>(node + 0x10 + 8ull * i);
                const uint64_t fp = reinterpret_cast<uint64_t>(fn);
                if (fp < codeLo || fp >= codeHi || !IsMappedExecutable(fp)) {
                    ++rejected;
                    continue;
                }
                MaskInsert(hash, fn);
            }
            const uint32_t xmask = nodeKey ^ static_cast<uint32_t>(node);
            const uint32_t nlo = *reinterpret_cast<const uint32_t*>(node + 0x00) ^ xmask;
            const uint32_t nhi = *reinterpret_cast<const uint32_t*>(node + 0x04) ^ xmask;
            node = (static_cast<uint64_t>(nhi) << 32) | nlo;
        }
    }
    Handler gh = FindMasked(kHashGetHashKey157);
    if (!gh) return false;
    NativeCallContext ctx;
    ctx.Push("vrproof");
    gh(&ctx);
    const uint32_t got = ctx.GetResult<uint32_t>();
    g_maskUsable = (got == Joaat("vrproof"));
    return g_maskUsable;
}


// --- perfis classicos alternativos (hashes randomizados por build) ---------
inline constexpr uint64_t kProbesB393[5] = {0x398F092142D37E17ULL, 0x0AF1D13FCD3E5065ULL, 0xD313E4EFACD47B38ULL, 0x9F92518438215DD0ULL, 0x2C21286870CDCF47ULL};
inline constexpr uint64_t kProbesB463[5] = {0xB793F1A0B6CC4AE1ULL, 0x1162FE3C5A637040ULL, 0xA152BE858C442B26ULL, 0xA16EC202D9D35357ULL, 0x7EEA32490EAB9FA4ULL};
inline constexpr uint64_t kProbesB505[5] = {0x8DAF7A748E41AD46ULL, 0x98465343DD18A1F7ULL, 0x5CE96B2C9C8B727FULL, 0x81873881071CD9FEULL, 0x0AD1CA312687609DULL};

static const uint8_t kPatLookupBytes[] = {0x48, 0x8D, 0x0D, 0, 0, 0, 0, 0x48, 0x8B, 0x14, 0xFA, 0xE8, 0, 0, 0, 0, 0x48, 0x85, 0xC0, 0x75, 0x0A};
static const uint8_t kPatLookupMask[] = {1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1};
static const uint8_t kPatInitBytes[] = {0x55, 0x48, 0x89, 0xE5, 0x41, 0x56, 0x53, 0x4C, 0x8D, 0x35, 0, 0, 0, 0, 0x49, 0x8B, 0x9E, 0x30, 0x05, 0x00, 0x00};
static const uint8_t kPatInitMask[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1};

inline int ValidateTableAtEra(uint64_t tableAddr, const uint64_t* probes) {
    int found = 0;
    for (int i = 0; i < 5; ++i) {
        if (FindInTable(tableAddr, probes[i])) ++found;
    }
    return found;
}

// Localiza a tabela por padroes LEA RIP-relativos genericos do RAGE
// (lookup-generico e init), validando cada alvo com as probes da era.
inline bool LocateTableByPattern(const uint64_t* probes, uint64_t* outTable) {
    struct Pat { const uint8_t* bytes; const uint8_t* mask; uint32_t len; int32_t dispOff; uint32_t insnLen; };
    static const Pat kPats[] = {
        {kPatLookupBytes, kPatLookupMask, 21, 3, 7},
        {kPatInitBytes, kPatInitMask, 21, 10, 14},
    };
    if (!g_ebootBase) return false;
    Segment segs[16];
    const int nseg = ModuleSegments(segs, 16);
    for (const Pat& pat : kPats) {
        for (int si = 0; si < nseg; ++si) {
            if (!(segs[si].flags & 1)) continue; // PF_X
            const uint64_t begin = segs[si].begin;
            const uint64_t end = segs[si].end;
            if (end <= begin || end - begin > 0x20000000ULL) continue;
            for (uint64_t p = begin; p + pat.len <= end; ++p) {
                const uint8_t* at = reinterpret_cast<const uint8_t*>(p);
                if (at[0] != pat.bytes[0]) continue;
                bool match = true;
                for (uint32_t i = 1; i < pat.len; ++i) {
                    if (pat.mask[i] && at[i] != pat.bytes[i]) { match = false; break; }
                }
                if (!match) continue;
                const int32_t disp = *reinterpret_cast<const int32_t*>(p + pat.dispOff);
                const uint64_t target = p + pat.insnLen + static_cast<uint64_t>(
                    static_cast<int64_t>(disp));
                if (ValidateTableAtEra(target, probes) >= 3) {
                    *outTable = target;
                    return true;
                }
            }
        }
    }
    return false;
}

// Varredura classica parametrizada (probes de uma era especifica).
inline uint64_t ScanForTableWith(uint64_t isoHash, const uint64_t* probes) {
    if (!g_ebootBase) return 0;
    Segment segs[16];
    const int nseg = ModuleSegments(segs, 16);
    const uint64_t bucket = isoHash & 0xFF;
    for (int si = 0; si < nseg; ++si) {
        if (!(segs[si].flags & 2)) continue; // PF_W
        const uint64_t begin = segs[si].begin;
        const uint64_t end = segs[si].end;
        if (end <= begin || end - begin > 0x20000000ULL) continue;
        for (uint64_t cand = begin; cand + 256 * 8 <= end; cand += 8) {
            if ((cand & 0xFFFULL) == 0 && !IsMappedReadable(cand)) {
                cand += 0x1000ULL - 8;
                continue;
            }
            Registration** buckets = reinterpret_cast<Registration**>(cand);
            Registration* node = buckets[bucket];
            const uint64_t na = reinterpret_cast<uint64_t>(node);
            if (!PtrLooksValid(na)) continue;
            if (!IsMappedReadable(na)) continue;
            const uint64_t count = node->numEntries;
            if (count == 0 || count > 7) continue;
            bool has = false;
            for (uint64_t i = 0; i < count; ++i) {
                if (node->hashes[i] == isoHash) { has = true; break; }
            }
            if (!has) continue;
            if (ValidateTableAtEra(cand, probes) >= 3) return cand;
        }
    }
    return 0;
}

// Tenta localizar+validar a tabela para um conjunto de probes de era.
inline bool TryEraClassic(const uint64_t* probes) {
    uint64_t t = 0;
    if (LocateTableByPattern(probes, &t)) {
        g_tableAddr = t;
        return true;
    }
    t = ScanForTableWith(probes[1], probes);
    if (t) {
        g_tableAddr = t;
        return true;
    }
    return false;
}

} // namespace Invoker
