// GTAV Menu 1.05 - plugin GoldHEN para PS4 (firmware 13.52 / GoldHEN 2.4b)
//
// Fluxo:
//   plugin_load (GoldHEN) -> thread de init
//     -> espera o boot do jogo -> confirma titulo/versao -> localiza a
//        NativeRegistrationTable por padroes e CHECA cada candidato
//        (fail-safe: sem tabela valida, nenhum hook e instalado)
//     -> resolve IS_PLAYER_ONLINE e instala o gancho por-frame
//        (detour x64 verificado; senao, troca do handler na tabela)
//   A cada chamada do script a essa native (varias por frame):
//     chama a original, e uma vez por frame roda Features + MenuUI
//     desenhando com natives (contexto de script = renderiza na tela).
//
// module_start/module_stop ficam vazios de proposito: quem chama o
// plugin e o loader do GoldHEN atraves de plugin_load/plugin_unload
// (padrao oficial do GoldHEN_Plugins_Repository).

#include <cstdint>
#include <cstdlib>
#include <cstring>

#include <Common.h>
#include <GoldHEN.h>
#include <orbis/libkernel.h>

#include "config.hpp"
#include "core/native_table.hpp"
#include "core/scanner.hpp"
#include "menu/features.hpp"
#include "menu/menu_ui.hpp"
#include "natives/invoker.hpp"
#include "natives/natives.hpp"
#include "ps4/platform.hpp"

#define PLUGIN_EXPORT __attribute__((visibility("default")))

extern "C" {

PLUGIN_EXPORT const char* g_pluginName    = Config::kPluginName;
PLUGIN_EXPORT const char* g_pluginDesc    = Config::kPluginDesc;
PLUGIN_EXPORT const char* g_pluginAuth    = Config::kPluginAuthor;
PLUGIN_EXPORT uint32_t    g_pluginVersion = Config::kPluginVerHex;

} // extern "C"

namespace {

volatile bool g_running          = false;
volatile bool g_unhook_requested = false;
volatile int  g_loaded_flag      = 0; // guarda contra plugin_load duplicado
volatile int  g_tick_busy        = 0; // guarda anti-reentrancia do tick

enum class HookKind { None, Detour, TableSwap };
HookKind        g_hook_kind       = HookKind::None;
Detour          g_detour{};
bool            g_detour_built    = false;
NativeHandlerFn g_original_tick   = nullptr;
uintptr_t       g_swap_slot_addr  = 0;
NativeHandlerFn g_swap_original   = nullptr;
int             g_last_frame      = -1;

bool LoadFlag(volatile bool& flag) { return __atomic_load_n(&flag, __ATOMIC_ACQUIRE); }
void StoreFlag(volatile bool& flag, bool value) { __atomic_store_n(&flag, value, __ATOMIC_RELEASE); }

// Libera g_tick_busy na saida (qualquer return) do GameTickHook.
struct TickBusyGuard {
    bool acquired;
    explicit TickBusyGuard(bool a) : acquired(a) {}
    ~TickBusyGuard() {
        if (acquired) __atomic_store_n(&g_tick_busy, 0, __ATOMIC_RELEASE);
    }
    TickBusyGuard(const TickBusyGuard&) = delete;
    TickBusyGuard& operator=(const TickBusyGuard&) = delete;
};

// Restaura o comportamento original do jogo, conforme o modo do gancho.
// destroy_detour=true tambem libera o trampolim (so fora do hook).
void RestoreHook(bool destroy_detour) {
    if (g_hook_kind == HookKind::Detour && g_detour_built) {
        if (destroy_detour) {
            Detour_Destroy(&g_detour);
            g_detour_built = false;
        } else {
            Detour_RestoreFunction(&g_detour);
        }
    } else if (g_hook_kind == HookKind::TableSwap && g_swap_slot_addr != 0) {
        if (Platform::MakeWritable(g_swap_slot_addr, sizeof(NativeHandlerFn))) {
            *reinterpret_cast<NativeHandlerFn*>(g_swap_slot_addr) = g_swap_original;
        }
    }
    g_hook_kind       = HookKind::None;
    g_original_tick   = nullptr;
    g_swap_slot_addr  = 0;
    g_swap_original   = nullptr;
}

// ---------------- gancho por-frame ----------------

void GameTickHook(void* ctx) {
    if (g_original_tick) g_original_tick(ctx);

    // Um unico thread roda o menu por vez (scripts chamam a native de
    // varios threads; natives chamadas daqui nao devem se sobrepor).
    if (__atomic_exchange_n(&g_tick_busy, 1, __ATOMIC_ACQUIRE)) return;
    TickBusyGuard guard(true);

    if (LoadFlag(g_unhook_requested)) {
        RestoreHook(false); // nao libera trampolim com o hook na pilha
        StoreFlag(g_unhook_requested, false);
        Platform::Notify("%s descarregado com seguranca.", Config::kPluginName);
        Platform::Log("unhook via menu concluido");
        return;
    }

    if (!LoadFlag(g_running)) return;

    // IS_PLAYER_ONLINE e chamado varias vezes por frame pelos scripts;
    // o menu roda uma unica vez por frame.
    const int frame = MISC::GET_FRAME_COUNT();
    if (frame == g_last_frame) return;
    g_last_frame = frame;

    Features::Tick();
    MenuUI::Tick();
}

// ---------------- descoberta da tabela ----------------

bool IsTargetTitle(const char* title_id) {
    if (!title_id || !*title_id) return false;
    for (const char* target : Config::kTargetTitles) {
        if (std::strncmp(title_id, target, 9) == 0) return true;
    }
    return false;
}

// 105 / 137 / 138 / 0 conforme a string de versao detectada.
// ATENCAO: pacotes de update na cena gravam a versao como "13.37" /
// "13.38" (provado em log de console) - por isso os matches "3.38"
// e "3.37" abaixo (e nao so' "01.38"/"1.38").
int ParseVersion100x(const char* version) {
    if (!version || !*version) return 0;
    if (std::strstr(version, "3.38") || std::strstr(version, "1.38")) return 138;
    if (std::strstr(version, "3.37") || std::strstr(version, "1.37")) return 137;
    if (std::strstr(version, "01.05") || std::strstr(version, "1.05")) return 105;
    return 0;
}

// Versoes com suporte completo (crossmap ou day-1). As demais sao
// tentadas mesmo assim, com aviso no log - a validacao decide.
bool VersionSupported(const char* version) {
    if (!version || !*version) return true; // desconhecida: validacao decide
    const int p = ParseVersion100x(version);
    return p == 105 || p == 138;
}

bool ContainsInNonExecutableRange(const RangeSet& ranges, uintptr_t addr, size_t len) {
    for (int i = 0; i < ranges.count; ++i) {
        if (!ranges.ranges[i].executable && ranges.ranges[i].Contains(addr, len)) return true;
    }
    return false;
}

bool TableHasCriticalNatives(uintptr_t table, const MemoryAccess& mem) {
    static constexpr uint64_t kCritical[] = {
        Config::kTickNativeHash,                    // IS_PLAYER_ONLINE
        0xFC8202EFC642E6F2ULL,                      // GET_FRAME_COUNT
        0xD80958FC74E988A6ULL,                      // PLAYER_PED_ID
        0x4F8644AF03D0E0D6ULL,                      // PLAYER_ID
        0x3A618A217E5154F0ULL,                      // DRAW_RECT
        0x66E0276CC5F6B9DAULL,                      // SET_TEXT_FONT
        0x07C837F9A01C34C9ULL,                      // SET_TEXT_SCALE
        0xBE6B23FFA53FB442ULL,                      // SET_TEXT_COLOUR
        0x25FBB336DF1804CBULL,                      // BEGIN_TEXT_COMMAND_DISPLAY_TEXT
        0x6C188BE134E074AAULL,                      // ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME
        0xCD015E5BB0D96A57ULL,                      // END_TEXT_COMMAND_DISPLAY_TEXT
        0x580417101DDB492FULL,                      // IS_CONTROL_JUST_PRESSED
        0xFE99B66D079CF6BCULL,                      // DISABLE_CONTROL_ACTION
    };
    for (uint64_t hash : kCritical) {
        // Builds randomizadas (1.37+): procurar pelo hash ATUAL da
        // build detectada (crossmap), nao pelo day-1.
        const uint64_t current = Natives::Invoker::TranslateForLookup(hash);
        if (!FindNativeHandler(table, mem, current)) return false;
    }
    return true;
}

int CountResolvedNatives(uintptr_t table, const MemoryAccess& mem) {
    static constexpr uint64_t kExtended[] = {
        0x239528EACDC3E7DEULL, 0x39FF19C64EF7DA5BULL, 0xB302540597885499ULL, 0xAA5F02DB48D704B9ULL,
        0x6DB47AA77FD94E09ULL, 0xA91C6F0FF7D16A13ULL, 0xA6F312FCCE9C1DFEULL, 0x57FFF03E423A4C0BULL,
        0xFF1BED81BFDC0FE0ULL, 0xB128377056A54E2AULL, 0xCEA04D83135264CCULL, 0x8FE22675A5A45817ULL,
        0xB282DC6EBD803C75ULL, 0x183DADC6AA953186ULL, 0x3EDCB0505123623BULL, 0xA66C71C98D5F2CFBULL,
        0x11879CDD803D30F4ULL, 0xCE07B9F7817AADA3ULL, 0x997ABD671D25CA0BULL, 0x9A9112A0FE9A4713ULL,
        0x3FEF770D40960D5AULL, 0x06843DA7060A026BULL, 0xE83D4F9BA2A38914ULL, 0xAF35D0D2583051B0ULL,
        0x115722B1B9C14C1CULL, 0x963D27A58DF860ACULL, 0x98A4EB5D89A0C952ULL, 0x35B9E0803292B641ULL,
        0x19AAC8F07BFEC53EULL, 0x67C540AA08E4A6F5ULL, 0xED712CA327900C8AULL, 0x47C3B5848C3E45D8ULL,
        0x1D408577D440E81EULL, 0x740E14FAD5842351ULL, 0x767FBC2AC802EF3DULL, 0xB3271D7AB655B441ULL,
        0x34616828CD07F1A1ULL, 0x6C4D0409BA1A2BC2ULL, 0x1BEDE233E6CD2A1FULL, 0xA6DB27D19ECBB7DAULL,
        0xFA7C7F0AADF25D09ULL, 0xC906A7DAB05C8D2BULL, 0x2975C866E6713290ULL, 0x7239B21A38F536BAULL,
    };
    int found = 0;
    for (uint64_t hash : kExtended) {
        if (FindNativeHandler(table, mem, Natives::Invoker::TranslateForLookup(hash))) ++found;
    }
    return found;
}

// Diagnostico de build com hashes randomizados (crossmap pendente):
// tabela estruturalmente valida, mas hashes criticos day-1 ausentes.
bool g_saw_salted_candidate = false;
bool g_last_candidate_salted = false; // o ultimo candidato era tabela real com hashes salted?
bool g_saw_weak_candidate = false;    // alguma caca achou estrutura de tabela (mas nao validou)?

void LogSaltedSample(uintptr_t table, const MemoryAccess& mem) {
    static bool logged = false;
    if (logged) return;
    logged = true;
    Platform::Log("build com hashes nao-day-1? amostra da tabela:");
    int shown = 0;
    for (int b = 0; b < 256 && shown < 16; ++b) {
        uintptr_t node_addr = reinterpret_cast<const uintptr_t*>(table)[b];
        while (node_addr != 0 && shown < 16) {
            if (!mem.CanRead(node_addr, sizeof(ScrNativeRegistration))) break;
            const ScrNativeRegistration* node =
                reinterpret_cast<const ScrNativeRegistration*>(node_addr);
            for (int i = 0; i < 7 && shown < 16; ++i) {
                if (node->hashes[i] != 0) {
                    Platform::Log("  bucket %d hash[%d]=0x%llX handler=0x%llX", b, i,
                                  static_cast<unsigned long long>(node->hashes[i]),
                                  static_cast<unsigned long long>(
                                      reinterpret_cast<uintptr_t>(node->handlers[i])));
                    ++shown;
                }
            }
            node_addr = node->next_registration;
        }
    }
}

bool CandidateIsUsable(uintptr_t table, const MemoryAccess& mem, const char* origin) {
    g_last_candidate_salted = false;
    if (table == 0 || !mem.CanRead(table, sizeof(uintptr_t) * 256)) {
        Platform::Log("candidato (%s) 0x%llX nao-legivel - ignorado",
                      origin, static_cast<unsigned long long>(table));
        return false;
    }
    const TableStats stats = InspectNativeTable(table, mem);
    Platform::Log("candidato (%s) tabela=0x%llX buckets=%d nos=%d invalidos=%d natives=%d aceitavel=%d",
                  origin, static_cast<unsigned long long>(table),
                  stats.buckets_non_null, stats.valid_nodes, stats.invalid_nodes,
                  stats.valid_entries, stats.Acceptable() ? 1 : 0);
    if (!stats.Acceptable()) {
        if (stats.buckets_non_null >= 100) {
            const TableDiagnosis diag = DiagnoseNativeTable(table, mem);
            Platform::Log("  diag (%s): nos=%d countInv=%d nextInv=%d hashForaBucket=%d handlerInv=%d ilegiveis=%d",
                          origin, diag.nodes_seen, diag.bad_count, diag.bad_next,
                          diag.bad_hash, diag.bad_handler, diag.bad_unreadable);
        }
        return false;
    }
    if (!TableHasCriticalNatives(table, mem)) {
        g_saw_salted_candidate = true;
        g_last_candidate_salted = true;
        LogSaltedSample(table, mem);
        return false;
    }
    return true;
}

int CmpU64(const void* a, const void* b) {
    const uint64_t x = *static_cast<const uint64_t*>(a);
    const uint64_t y = *static_cast<const uint64_t*>(b);
    return x < y ? -1 : (x > y ? 1 : 0);
}

// Vetor simples de ponteiros (malloc/realloc/qsort da libc; sem
// dependencia de containers C++ no toolchain do PS4).
struct PtrVec {
    uintptr_t* data = nullptr;
    size_t     count = 0;
    size_t     cap = 0;
    ~PtrVec() { std::free(data); }
    bool Push(uintptr_t v) {
        if (count == cap) {
            const size_t ncap = cap ? cap * 2 : 1024;
            uintptr_t* nd = static_cast<uintptr_t*>(
                std::realloc(data, ncap * sizeof(uintptr_t)));
            if (!nd) return false;
            data = nd;
            cap = ncap;
        }
        data[count++] = v;
        return true;
    }
    void SortUnique() {
        if (count == 0) return;
        std::qsort(data, count, sizeof(uintptr_t), &CmpU64);
        size_t w = 1;
        for (size_t r = 1; r < count; ++r) {
            if (data[r] != data[w - 1]) data[w++] = data[r];
        }
        count = w;
    }
};

// Testa um candidato localizado pela estrutura fraca: valida no
// estrito, diagnostica o motivo da rejeicao e guarda amostra no log.
bool TryWeakCandidate(uintptr_t cand, const MemoryAccess& mem, const char* origin) {
    g_saw_weak_candidate = true;
    Platform::Log("estrutura de tabela (%s) em 0x%llX", origin,
                  static_cast<unsigned long long>(cand));
    if (CandidateIsUsable(cand, mem, origin)) return true;
    if (g_last_candidate_salted) return false; // diagnostico salted ja logado
    const TableDiagnosis diag = DiagnoseNativeTable(cand, mem);
    Platform::Log("  diag (%s): buckets=%d nos=%d countInv=%d nextInv=%d hashForaBucket=%d handlerInv=%d ilegiveis=%d",
                  origin, diag.buckets_non_null, diag.nodes_seen, diag.bad_count,
                  diag.bad_next, diag.bad_hash, diag.bad_handler, diag.bad_unreadable);
    uintptr_t tick_handler = 0;
    if (FindHandlerLenient(cand, mem, Config::kTickNativeHash, &tick_handler)) {
        Platform::Log("  tick lenient (%s): IS_PLAYER_ONLINE handler=0x%llX (tabela real; validacao estrita falhou)",
                      origin, static_cast<unsigned long long>(tick_handler));
    }
    LogSaltedSample(cand, mem);
    return false;
}

uintptr_t FindNativeTable(const RangeSet& ranges, const MemoryAccess& mem) {
    const MemoryRange* text = ranges.FirstExecutable();
    if (!text) return 0;
    const size_t table_bytes = sizeof(uintptr_t) * 256;

    // 1) Padroes conhecidos: TODOS os matches de cada padrao sao
    //    testados (os padroes frouxos casam falsos positivos antes do
    //    match verdadeiro; antes, so' o primeiro match era testado).
    for (const auto& pat : Config::kTablePatterns) {
        size_t offset = 0;
        int hits = 0;
        while (hits < 32) {
            const uintptr_t hit = ScanPatternFrom(text->base, text->size, pat.pattern, offset);
            if (hit == 0) break;
            ++hits;
            offset = static_cast<size_t>(hit - text->base) + 1;
            const uintptr_t cand = ResolveRipRelative(hit, pat.disp_offset, pat.insn_len);
            if (hits == 1) {
                Platform::Log("padrao %s casou em 0x%llX -> candidato 0x%llX",
                              pat.label, static_cast<unsigned long long>(hit),
                              static_cast<unsigned long long>(cand));
            }
            if (CandidateIsUsable(cand, mem, pat.label)) return cand;
            if (g_saw_salted_candidate) return 0; // tabela real com hashes salted
        }
        if (hits == 0) {
            Platform::Log("padrao %s nao encontrado no .text", pat.label);
        }
    }

    // 2) Varredura completa de referencias a dados no .text:
    //    LEA/MOV RIP-relativos (REX.W 8D/8B, mod=00 rm=101) e MOVABS
    //    reg,imm64 (REX.W/WB B8+rd) com alvo dentro do modulo.
    //    Coleta -> ordena -> deduplica -> testa direto (sonda estrita)
    //    e indireto (alvo e' variavel ponteiro p/ os buckets).
    Platform::Log("padroes falharam; coletando referencias RIP/movabs no .text (0x%llX bytes)...",
                  static_cast<unsigned long long>(text->size));
    PtrVec targets;
    const uint8_t* code = reinterpret_cast<const uint8_t*>(text->base);
    const size_t scan_size = text->size >= 10 ? text->size - 10 : 0;
    for (size_t i = 0; i < scan_size; ++i) {
        const uint8_t b0 = code[i];
        if (b0 != 0x48 && b0 != 0x4C && b0 != 0x49) continue;
        const uint8_t b1 = code[i + 1];
        if ((b0 == 0x48 || b0 == 0x4C) && (b1 == 0x8D || b1 == 0x8B)) {
            if ((code[i + 2] & 0xC7) != 0x05) continue; // mod=00, rm=101
            const uintptr_t cand = ResolveRipRelative(text->base + i, 3, 7);
            if (cand >= 0x10000ull && cand < (1ull << 47)) targets.Push(cand);
        } else if ((b0 == 0x48 || b0 == 0x49) && (b1 & 0xF8) == 0xB8) {
            uint64_t imm = 0;
            std::memcpy(&imm, code + i + 2, sizeof(imm));
            const uintptr_t cand = static_cast<uintptr_t>(imm);
            if (cand >= 0x10000ull && cand < (1ull << 47)) targets.Push(cand);
        }
    }
    targets.SortUnique();
    Platform::Log("referencias unicas a dados: %llu",
                  static_cast<unsigned long long>(targets.count));

    for (size_t ti = 0; ti < targets.count; ++ti) {
        const uintptr_t cand = targets.data[ti];
        if ((cand % 8) != 0) continue;
        if (!ContainsInNonExecutableRange(ranges, cand, table_bytes) &&
            !mem.CanWrite(cand, table_bytes)) {
            continue;
        }
        if (!ProbeNativeTable(cand, mem)) continue;
        Platform::Log("varredura: candidato promissor 0x%llX",
                      static_cast<unsigned long long>(cand));
        if (CandidateIsUsable(cand, mem, "varredura-lea")) return cand;
        if (g_saw_salted_candidate) return 0;
    }

    PtrVec indirect;
    for (size_t ti = 0; ti < targets.count; ++ti) {
        const uintptr_t cand = targets.data[ti];
        if ((cand % 8) != 0) continue;
        if (!mem.CanRead(cand, sizeof(uintptr_t))) continue;
        const uintptr_t ptr = *reinterpret_cast<const uintptr_t*>(cand);
        if (ptr != 0 && ptr != cand && (ptr % 8) == 0 &&
            ptr >= 0x10000ull && ptr < (1ull << 47)) {
            indirect.Push(ptr);
        }
    }
    indirect.SortUnique();
    for (size_t ii = 0; ii < indirect.count; ++ii) {
        const uintptr_t cand = indirect.data[ii];
        if (!TableQuickWeakOk(cand, mem)) continue;
        if (!InspectNativeTableWeak(cand, mem).Plausible()) continue;
        if (TryWeakCandidate(cand, mem, "varredura-indireta")) return cand;
        if (g_saw_salted_candidate) return 0; // tabela real, hashes desconhecidos
    }

    // 3) Caca direta a estrutura nos segmentos (builds 1.37+: a
    //    geracao por LEA pode nao casar nada, ou o acesso e' indireto).
    uintptr_t best_addr = 0;
    WeakTableStats best_stats;
    const uintptr_t weak = HuntWeakNativeTable(ranges, mem, &best_addr, &best_stats);
    if (weak != 0 && TryWeakCandidate(weak, mem, "varredura-fraca")) return weak;
    if (g_saw_salted_candidate) return 0;
    if (weak == 0 && best_addr != 0) {
        Platform::Log("melhor candidato fraco (direta): 0x%llX buckets=%d nos_ok=%d nos_bad=%d entries~%d",
                      static_cast<unsigned long long>(best_addr), best_stats.buckets_non_null,
                      best_stats.nodes_ok, best_stats.nodes_bad, best_stats.entries_est);
    }

    // 4) Caca indireta: ponteiros nos segmentos apontando para o
    //    array de buckets (heap/BSS fora dos tamanhos reportados).
    best_addr = 0;
    best_stats = WeakTableStats{};
    const uintptr_t indirect_table = HuntIndirectNativeTable(ranges, mem, &best_addr, &best_stats);
    if (indirect_table != 0 && TryWeakCandidate(indirect_table, mem, "caca-indireta")) {
        return indirect_table;
    }
    if (indirect_table == 0 && best_addr != 0) {
        Platform::Log("melhor candidato fraco (indireta): 0x%llX buckets=%d nos_ok=%d nos_bad=%d entries~%d",
                      static_cast<unsigned long long>(best_addr), best_stats.buckets_non_null,
                      best_stats.nodes_ok, best_stats.nodes_bad, best_stats.entries_est);
    }

    Platform::Log("nenhuma tabela de natives valida encontrada");
    return 0;
}

// ---------------- instalacao do gancho ----------------

bool InstallHook(uintptr_t table, const MemoryAccess& mem, NativeHandlerFn tick_handler) {
    // Metodo 1: detour x64 no handler (com verificacao dos bytes escritos).
    Detour_Construct(&g_detour, DetourMode_x64);
    g_detour_built = true;
    void* stub = Detour_DetourFunction(&g_detour, reinterpret_cast<uint64_t>(tick_handler),
                                       reinterpret_cast<void*>(&GameTickHook));
    const uint8_t* head = reinterpret_cast<const uint8_t*>(tick_handler);
    if (stub && head[0] == 0xFF && head[1] == 0x25) { // jmp qword [rip+..] foi escrito
        g_original_tick = reinterpret_cast<NativeHandlerFn>(stub);
        g_hook_kind     = HookKind::Detour;
        Platform::Log("gancho instalado via detour em 0x%llX",
                      static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(tick_handler)));
        return true;
    }
    Platform::Log("detour nao verificado (stub=%p bytes=%02X %02X); tentando troca na tabela...",
                  stub, head[0], head[1]);
    Detour_Destroy(&g_detour);
    g_detour_built = false;

    // Metodo 2: troca o handler dentro do no da tabela.
    uintptr_t node_addr = 0;
    int index = 0;
    NativeHandlerFn original = nullptr;
    if (!FindNativeSlot(table, mem, Config::kTickNativeHash, &node_addr, &index, &original)) {
        Platform::Log("fallback: slot de IS_PLAYER_ONLINE nao encontrado");
        return false;
    }
    const uintptr_t slot_addr = node_addr +
        offsetof(ScrNativeRegistration, handlers) +
        static_cast<uintptr_t>(index) * sizeof(NativeHandlerFn);
    if (!Platform::MakeWritable(slot_addr, sizeof(NativeHandlerFn))) {
        Platform::Log("fallback: mprotect do slot 0x%llX falhou",
                      static_cast<unsigned long long>(slot_addr));
        return false;
    }
    *reinterpret_cast<NativeHandlerFn*>(slot_addr) = &GameTickHook;
    if (*reinterpret_cast<NativeHandlerFn*>(slot_addr) != &GameTickHook) {
        Platform::Log("fallback: escrita no slot nao pegou");
        return false;
    }
    g_original_tick   = original;
    g_swap_original   = original;
    g_swap_slot_addr  = slot_addr;
    g_hook_kind       = HookKind::TableSwap;
    Platform::Log("gancho instalado via troca na tabela (slot=0x%llX)",
                  static_cast<unsigned long long>(slot_addr));
    return true;
}

// ---------------- thread de inicializacao ----------------

void* InitWorker(void*) {
    Platform::SleepMs(Config::kInitDelayMs);
    if (!LoadFlag(g_running)) return nullptr;

    const Platform::ProcessInfo proc = Platform::GetProcessInfo();
    const RangeSet ranges = Platform::GetMainModuleRanges(proc.base_address);

    Platform::Log("init: titulo=%s versao=%s base=0x%llX ok=%d ranges=%d",
                  proc.title_id, proc.version,
                  static_cast<unsigned long long>(proc.base_address),
                  proc.ok ? 1 : 0, ranges.count);
    for (int i = 0; i < ranges.count; ++i) {
        Platform::Log("init: segmento %d base=0x%llX tamanho=0x%llX exec=%d", i,
                      static_cast<unsigned long long>(ranges.ranges[i].base),
                      static_cast<unsigned long long>(ranges.ranges[i].size),
                      ranges.ranges[i].executable ? 1 : 0);
    }

    if (proc.ok && proc.title_id[0] != '\0' && !IsTargetTitle(proc.title_id)) {
        Platform::Log("titulo %s nao suportado - encerrando sem hook", proc.title_id);
        return nullptr;
    }
    if (proc.ok && !VersionSupported(proc.version)) {
        // Fora das versoes testadas: tenta mesmo assim - a varredura e
        // a validacao completa de hashes (com crossmap por versao)
        // decidem se esta build serve, sem instalar nada as cegas.
        Platform::Log("versao %s nao consta nas testadas (01.05/01.38) - tentando; validacao decide",
                      proc.version);
    }

    const int version100x = proc.ok ? ParseVersion100x(proc.version) : 0;
    Natives::Invoker::SetDetectedVersion(version100x);
    Platform::Log("versao do jogo: %s (100x=%d)", proc.version, version100x);

    const MemoryAccess* mem = Platform::GetQueryMemoryAccess(ranges);

    uintptr_t table = 0;
    for (int attempt = 0; attempt < Config::kMaxInitAttempts && LoadFlag(g_running); ++attempt) {
        table = FindNativeTable(ranges, *mem);
        if (table != 0) break;
        if (g_saw_salted_candidate) {
            // Tabela real localizada, mas os hashes desta build nao
            // sao conhecidos: repetir a varredura nao muda isso.
            Platform::Log("tabela localizada, hashes desconhecidos nesta build - encerrando buscas");
            break;
        }
        if (g_saw_weak_candidate && attempt >= 1) {
            Platform::Log("estrutura de tabela localizada mas nao validada em 2 tentativas - encerrando buscas (ver diag/melhor candidato no log)");
            break;
        }
        Platform::Log("tentativa %d/%d: tabela ainda nao valida, aguardando...",
                      attempt + 1, Config::kMaxInitAttempts);
        Platform::SleepMs(Config::kRetryDelayMs);
    }
    if (table == 0) {
        if (g_saw_salted_candidate) {
            Platform::Log("tabela valida, hashes nao-day-1: crossmap desta build necessario");
            Platform::Notify("%s: tabela encontrada, mas os hashes desta versao\nnao sao reconhecidos ainda. Veja gtav_menu105.log.",
                             Config::kPluginName);
        } else if (g_saw_weak_candidate) {
            Platform::Log("tabela localizada mas nao validada: ver linhas diag/melhor candidato/tick lenient no log");
            Platform::Notify("%s: tabela localizada, mas nao validada.\nVeja as linhas diag no gtav_menu105.log.",
                             Config::kPluginName);
        } else {
            Platform::Notify("%s: nao localizei a tabela de natives.\nVeja gtav_menu105.log no GoldHEN.",
                             Config::kPluginName);
        }
        return nullptr;
    }

    if (!Natives::Invoker::Initialize(table, mem)) {
        Platform::Log("falha ao inicializar o invoker");
        return nullptr;
    }

    NativeHandlerFn tick_handler = nullptr;
    for (int attempt = 0; attempt < 40 && LoadFlag(g_running); ++attempt) {
        tick_handler = Natives::Invoker::GetHandler(Config::kTickNativeHash);
        if (tick_handler) break;
        Platform::SleepMs(500);
    }
    if (!tick_handler) {
        Platform::Log("handler de IS_PLAYER_ONLINE nao resolvido");
        Platform::Notify("%s: native de tick nao encontrada (versao?).", Config::kPluginName);
        return nullptr;
    }

    if (!InstallHook(table, *mem, tick_handler)) {
        Platform::Log("falha ao instalar o gancho (detour e troca falharam)");
        Platform::Notify("%s: falha ao instalar o gancho do menu.", Config::kPluginName);
        return nullptr;
    }

    Features::PluginInfo info{};
    std::strncpy(info.title_id, proc.title_id, sizeof(info.title_id) - 1);
    std::strncpy(info.game_version, proc.version, sizeof(info.game_version) - 1);
    info.native_table = table;
    info.natives_found = CountResolvedNatives(table, *mem);
    Features::SetPluginInfo(info);

    Platform::Log("menu ativo: tabela=0x%llX tick=0x%llX natives=%d",
                  static_cast<unsigned long long>(table),
                  static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(tick_handler)),
                  info.natives_found);
    Platform::Notify("%s v%s carregado (%s %s) [%s]!\n%s",
                     Config::kPluginName, Config::kPluginVersionStr,
                     proc.title_id[0] ? proc.title_id : "GTA V",
                     proc.version[0] ? proc.version : "01.05/01.38",
                     Config::kBuildTag, Config::kOpenHint);
    return nullptr;
}

void ShutdownHook() {
    StoreFlag(g_running, false);
    RestoreHook(true);
}

} // namespace

namespace MenuUI {
void RequestPluginUnhook() {
    __atomic_store_n(&g_unhook_requested, true, __ATOMIC_RELEASE);
}
} // namespace MenuUI

extern "C" {

PLUGIN_EXPORT int32_t plugin_load(int32_t argc, const char* argv[]) {
    (void)argc;
    (void)argv;

    // O loader pode chamar plugin_load duas vezes se o .prx estiver em
    // [default] E na secao do titulo: inicializa uma vez so.
    if (__atomic_exchange_n(&g_loaded_flag, 1, __ATOMIC_ACQUIRE)) {
        Platform::Log("%s plugin_load duplicado ignorado", Config::kPluginName);
        return 0;
    }

    StoreFlag(g_running, true);
    StoreFlag(g_unhook_requested, false);
    g_last_frame = -1;

    Platform::Log("%s v%s [%s] plugin_load", Config::kPluginName, Config::kPluginVersionStr, Config::kBuildTag);
    Platform::Notify("%s v%s [%s]: plugin carregado.\nProcurando tabela de natives...",
                     Config::kPluginName, Config::kPluginVersionStr, Config::kBuildTag);

    if (!Platform::CreateInitThread(&InitWorker, "gtav_menu105")) {
        Platform::Log("falha ao criar a thread de init");
        __atomic_store_n(&g_loaded_flag, 0, __ATOMIC_RELEASE);
        return -1;
    }
    return 0;
}

PLUGIN_EXPORT int32_t plugin_unload(int32_t argc, const char* argv[]) {
    (void)argc;
    (void)argv;
    Platform::Log("%s plugin_unload", Config::kPluginName);
    ShutdownHook();
    __atomic_store_n(&g_loaded_flag, 0, __ATOMIC_RELEASE);
    return 0;
}

// Vazios de proposito (padrao oficial): o loader chama plugin_load.
__attribute__((visibility("hidden"))) int module_start(size_t argc, const void* args) {
    (void)argc;
    (void)args;
    return 0;
}

__attribute__((visibility("hidden"))) int module_stop(size_t argc, const void* args) {
    (void)argc;
    (void)args;
    return 0;
}

} // extern "C"
