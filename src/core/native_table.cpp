#include "core/native_table.hpp"

#include <cstdlib>
#include <cstring>

namespace {

constexpr int kBucketCount = 256;
constexpr int kMaxEntriesPerNode = 7;
constexpr int kMaxChainDepth = 64;

bool NodeAddressSane(uintptr_t node_addr, const MemoryAccess& mem) {
    if (node_addr == 0) return false;
    if (node_addr % alignof(void*) != 0) return false;
    return mem.CanRead(node_addr, sizeof(ScrNativeRegistration));
}

const ScrNativeRegistration* NodeAt(uintptr_t node_addr) {
    return reinterpret_cast<const ScrNativeRegistration*>(node_addr);
}

bool TableReadable(uintptr_t table_addr, const MemoryAccess& mem) {
    return table_addr != 0 && mem.CanRead(table_addr, sizeof(uintptr_t) * kBucketCount);
}

// Sonda rapida: valida as heads dos `bucket_count` primeiros buckets.
bool ProbeBuckets(uintptr_t table_addr, const MemoryAccess& mem, int bucket_count,
                  int& valid_nodes_out, int& invalid_nodes_out) {
    valid_nodes_out = 0;
    invalid_nodes_out = 0;
    if (!TableReadable(table_addr, mem)) return false;

    const uintptr_t* buckets = reinterpret_cast<const uintptr_t*>(table_addr);
    for (int b = 0; b < bucket_count; ++b) {
        const uintptr_t head = buckets[b];
        if (head == 0) continue;
        if (ValidateRegistrationNode(head, b, mem) >= 0) {
            ++valid_nodes_out;
        } else {
            ++invalid_nodes_out;
            return false; // primeiro invalido ja reprova - sonda rapida
        }
    }
    return valid_nodes_out > 0;
}

} // namespace

int ValidateRegistrationNode(uintptr_t node_addr, int bucket_index, const MemoryAccess& mem) {
    if (bucket_index < 0 || bucket_index >= kBucketCount) return -1;
    if (!NodeAddressSane(node_addr, mem)) return -1;

    const ScrNativeRegistration* node = NodeAt(node_addr);

    // O campo e um uint64 no jogo (numEntries); usamos o valor inteiro
    // quando ele cabe em 32 bits, senao mascaramos o byte baixo como
    // alguns builds fazem. A prova forte sao hashes+handlers abaixo.
    const uint64_t raw_count = node->num_entries | (static_cast<uint64_t>(node->reserved) << 32);
    const uint32_t count = raw_count <= 0xFFu ? static_cast<uint32_t>(raw_count)
                                              : (node->num_entries & 0xFFu);
    if (count == 0 || count > static_cast<uint32_t>(kMaxEntriesPerNode)) return -1;

    const uintptr_t next = static_cast<uintptr_t>(node->next_registration);
    if (next != 0 && !NodeAddressSane(next, mem)) return -1;

    for (uint32_t i = 0; i < count; ++i) {
        const uint64_t hash = node->hashes[i];
        // Assinatura forte: hash pertence ao bucket (hash & 0xFF).
        if (static_cast<int>(hash & 0xFFu) != bucket_index) return -1;
        const uintptr_t handler = reinterpret_cast<uintptr_t>(node->handlers[i]);
        if (handler == 0 || !mem.CanExecute(handler)) return -1;
    }
    return static_cast<int>(count);
}

TableStats InspectNativeTable(uintptr_t table_addr, const MemoryAccess& mem) {
    TableStats stats;
    if (!TableReadable(table_addr, mem)) {
        stats.invalid_nodes = 1; // reprova sem tocar na memoria
        return stats;
    }

    const uintptr_t* buckets = reinterpret_cast<const uintptr_t*>(table_addr);

    for (int b = 0; b < kBucketCount; ++b) {
        ++stats.buckets_checked;
        uintptr_t node_addr = buckets[b];
        if (node_addr == 0) continue;
        ++stats.buckets_non_null;

        // Segue a cadeia com limite de profundidade (protege contra ciclo).
        for (int depth = 0; depth < kMaxChainDepth && node_addr != 0; ++depth) {
            const int entries = ValidateRegistrationNode(node_addr, b, mem);
            if (entries < 0) {
                ++stats.invalid_nodes;
                break; // nao segue cadeia a partir de um no invalido
            }
            ++stats.valid_nodes;
            stats.valid_entries += entries;
            node_addr = static_cast<uintptr_t>(NodeAt(node_addr)->next_registration);
        }
        if (node_addr != 0) {
            ++stats.invalid_nodes; // cadeia longa demais / ciclo
        }
    }
    return stats;
}

bool ProbeNativeTable(uintptr_t table_addr, const MemoryAccess& mem) {
    int valid = 0;
    int invalid = 0;
    if (!ProbeBuckets(table_addr, mem, 32, valid, invalid)) return false;
    // Tabela real: praticamente todos os 32 primeiros buckets tem nos.
    return valid >= 8 && invalid == 0;
}

NativeHandlerFn FindNativeHandler(uintptr_t table_addr, const MemoryAccess& mem, uint64_t hash) {
    uintptr_t node_addr = 0;
    int index = 0;
    NativeHandlerFn handler = nullptr;
    return FindNativeSlot(table_addr, mem, hash, &node_addr, &index, &handler) ? handler : nullptr;
}

bool FindNativeSlot(uintptr_t table_addr, const MemoryAccess& mem, uint64_t hash,
                    uintptr_t* node_addr_out, int* index_out,
                    NativeHandlerFn* handler_out) {
    if (!TableReadable(table_addr, mem)) return false;

    const int bucket = static_cast<int>(hash & 0xFFu);
    const uintptr_t* buckets = reinterpret_cast<const uintptr_t*>(table_addr);

    uintptr_t node_addr = buckets[bucket];
    for (int depth = 0; depth < 512 && node_addr != 0; ++depth) {
        if (ValidateRegistrationNode(node_addr, bucket, mem) < 0) return false;
        const ScrNativeRegistration* node = NodeAt(node_addr);
        const uint64_t raw_count = node->num_entries | (static_cast<uint64_t>(node->reserved) << 32);
        const uint32_t count = raw_count <= 0xFFu ? static_cast<uint32_t>(raw_count)
                                                  : (node->num_entries & 0xFFu);
        for (uint32_t i = 0; i < count && i < static_cast<uint32_t>(kMaxEntriesPerNode); ++i) {
            if (node->hashes[i] == hash) {
                if (node_addr_out) *node_addr_out = node_addr;
                if (index_out) *index_out = static_cast<int>(i);
                if (handler_out) *handler_out = node->handlers[i];
                return true;
            }
        }
        node_addr = static_cast<uintptr_t>(node->next_registration);
    }
    return false;
}

namespace {

uint32_t NodeEntryCount(const ScrNativeRegistration* node) {
    const uint64_t raw = node->num_entries | (static_cast<uint64_t>(node->reserved) << 32);
    return raw <= 0xFFu ? static_cast<uint32_t>(raw) : (node->num_entries & 0xFFu);
}

bool NodeWeakOk(uintptr_t node_addr, const MemoryAccess& mem, uint32_t* count_out) {
    if (!NodeAddressSane(node_addr, mem)) return false;
    const ScrNativeRegistration* node = NodeAt(node_addr);
    const uint32_t count = NodeEntryCount(node);
    if (count == 0 || count > static_cast<uint32_t>(kMaxEntriesPerNode)) return false;
    const uintptr_t next = static_cast<uintptr_t>(node->next_registration);
    if (next != 0 && !NodeAddressSane(next, mem)) return false;
    if (count_out) *count_out = count;
    return true;
}

void NoteBest(uintptr_t cand, const WeakTableStats& st,
              uintptr_t* best_addr, WeakTableStats* best_stats) {
    if (!best_addr || !best_stats) return;
    if (*best_addr == 0 || st.nodes_ok > best_stats->nodes_ok ||
        (st.nodes_ok == best_stats->nodes_ok &&
         st.buckets_non_null > best_stats->buckets_non_null)) {
        *best_addr = cand;
        *best_stats = st;
    }
}

} // namespace

WeakTableStats InspectNativeTableWeak(uintptr_t table_addr, const MemoryAccess& mem) {
    WeakTableStats stats;
    if (!TableReadable(table_addr, mem)) return stats;

    const uintptr_t* buckets = reinterpret_cast<const uintptr_t*>(table_addr);
    for (int b = 0; b < kBucketCount; ++b) {
        uintptr_t node_addr = buckets[b];
        if (node_addr == 0) continue;
        ++stats.buckets_non_null;
        for (int depth = 0; depth < kMaxChainDepth && node_addr != 0; ++depth) {
            uint32_t count = 0;
            if (!NodeWeakOk(node_addr, mem, &count)) {
                ++stats.nodes_bad;
                break;
            }
            ++stats.nodes_ok;
            stats.entries_est += static_cast<int>(count);
            node_addr = static_cast<uintptr_t>(NodeAt(node_addr)->next_registration);
        }
        if (node_addr != 0) ++stats.nodes_bad; // cadeia longa demais / ciclo
    }
    return stats;
}

uintptr_t HuntWeakNativeTable(const RangeSet& ranges, const MemoryAccess& mem,
                              uintptr_t* best_addr_out, WeakTableStats* best_stats_out) {
    if (best_addr_out) *best_addr_out = 0;
    if (best_stats_out) *best_stats_out = WeakTableStats{};
    // Builds novas (1.37+): a geracao de candidatos por LEA/MOV pode
    // nao casar nada e a validacao estrita reprova tudo se
    // hashes/handlers forem ofuscados. Aqui cacamos a ESTRUTURA
    // (256 ponteiros p/ nos com num_entries plausivel) direto nos
    // segmentos - independe de codificacao de instrucoes.
    for (int pass = 0; pass < 2; ++pass) {
        for (int r = 0; r < ranges.count; ++r) {
            const MemoryRange& range = ranges.ranges[r];
            if (range.size < sizeof(uintptr_t) * 256) continue;
            if (pass == 0 && range.executable) continue;  // dados primeiro
            if (pass == 1 && !range.executable) continue;
            const uintptr_t* words = reinterpret_cast<const uintptr_t*>(range.base);
            const size_t slots = range.size / sizeof(uintptr_t) - 256;
            for (size_t s = 0; s < slots; ++s) {
                // Pre-filtro: pelo menos 6 dos 8 primeiros buckets sao
                // ponteiros plausiveis (admite bucket vazio no meio da
                // sequencia durante o boot/populacao da tabela).
                int plausible = 0;
                for (int b = 0; b < 8; ++b) {
                    const uintptr_t p = words[s + b];
                    if (p != 0 && (p % 8) == 0 && p >= 0x10000ull && p < (1ull << 47)) {
                        ++plausible;
                    }
                }
                if (plausible < 6) continue;
                const uintptr_t cand = range.base + s * sizeof(uintptr_t);
                if (!mem.CanRead(cand, sizeof(uintptr_t) * 256)) continue;
                const WeakTableStats st = InspectNativeTableWeak(cand, mem);
                NoteBest(cand, st, best_addr_out, best_stats_out);
                if (st.Plausible()) return cand;
            }
        }
    }
    return 0;
}

namespace {

int CmpUintptr(const void* a, const void* b) {
    const uintptr_t x = *static_cast<const uintptr_t*>(a);
    const uintptr_t y = *static_cast<const uintptr_t*>(b);
    return x < y ? -1 : (x > y ? 1 : 0);
}

bool PointerPlausible(uintptr_t p) {
    return p != 0 && (p % sizeof(uintptr_t)) == 0 && p >= 0x10000ull && p < (1ull << 47);
}

} // namespace

bool TableQuickWeakOk(uintptr_t table_addr, const MemoryAccess& mem) {
    if (!TableReadable(table_addr, mem)) return false;
    const uintptr_t* buckets = reinterpret_cast<const uintptr_t*>(table_addr);
    int ok = 0;
    for (int b = 0; b < 8; ++b) {
        if (buckets[b] != 0 && NodeWeakOk(buckets[b], mem, nullptr)) ++ok;
    }
    return ok >= 6;
}

uintptr_t HuntIndirectNativeTable(const RangeSet& ranges, const MemoryAccess& mem,
                                  uintptr_t* best_addr_out, WeakTableStats* best_stats_out) {
    if (best_addr_out) *best_addr_out = 0;
    if (best_stats_out) *best_stats_out = WeakTableStats{};
    // Builds onde o array de buckets fica no heap (ou em BSS fora dos
    // tamanhos de segmento reportados): quem aponta para ele e' uma
    // variavel global nos segmentos do modulo. Coletamos todos os
    // valores-ponteiro dos segmentos (dados primeiro), removemos
    // duplicados e testamos cada um como possivel array de buckets.
    // (malloc/qsort da libc - sem dependencia de containers C++.)
    for (int pass = 0; pass < 2; ++pass) {
        uintptr_t* values = nullptr;
        size_t count = 0, cap = 0;
        bool oom = false;
        for (int r = 0; r < ranges.count && !oom; ++r) {
            const MemoryRange& range = ranges.ranges[r];
            if (pass == 0 && range.executable) continue;
            if (pass == 1 && !range.executable) continue;
            const uintptr_t* words = reinterpret_cast<const uintptr_t*>(range.base);
            const size_t slots = range.size / sizeof(uintptr_t);
            for (size_t i = 0; i < slots; ++i) {
                const uintptr_t v = words[i];
                if (!PointerPlausible(v)) continue;
                if (count == cap) {
                    const size_t ncap = cap ? cap * 2 : 4096;
                    uintptr_t* nd = static_cast<uintptr_t*>(
                        std::realloc(values, ncap * sizeof(uintptr_t)));
                    if (!nd) { oom = true; break; }
                    values = nd;
                    cap = ncap;
                }
                values[count++] = v;
            }
        }
        if (count == 0 || oom) {
            std::free(values);
            continue;
        }
        std::qsort(values, count, sizeof(uintptr_t), &CmpUintptr);
        size_t uniq = 1;
        for (size_t i = 1; i < count; ++i) {
            if (values[i] != values[uniq - 1]) values[uniq++] = values[i];
        }
        count = uniq;
        for (size_t i = 0; i < count; ++i) {
            const uintptr_t cand = values[i];
            if (!TableQuickWeakOk(cand, mem)) continue;
            const WeakTableStats st = InspectNativeTableWeak(cand, mem);
            NoteBest(cand, st, best_addr_out, best_stats_out);
            if (st.Plausible()) {
                std::free(values);
                return cand;
            }
        }
        std::free(values);
    }
    return 0;
}

TableDiagnosis DiagnoseNativeTable(uintptr_t table_addr, const MemoryAccess& mem) {
    TableDiagnosis diag;
    if (!TableReadable(table_addr, mem)) return diag;

    const uintptr_t* buckets = reinterpret_cast<const uintptr_t*>(table_addr);
    for (int b = 0; b < kBucketCount; ++b) {
        uintptr_t node_addr = buckets[b];
        if (node_addr == 0) continue;
        ++diag.buckets_non_null;
        for (int depth = 0; depth < kMaxChainDepth && node_addr != 0; ++depth) {
            ++diag.nodes_seen;
            if (!NodeAddressSane(node_addr, mem)) {
                ++diag.bad_unreadable;
                break;
            }
            const ScrNativeRegistration* node = NodeAt(node_addr);
            const uint32_t count = NodeEntryCount(node);
            if (count == 0 || count > static_cast<uint32_t>(kMaxEntriesPerNode)) {
                ++diag.bad_count;
                break;
            }
            const uintptr_t next = static_cast<uintptr_t>(node->next_registration);
            if (next != 0 && !NodeAddressSane(next, mem)) {
                ++diag.bad_next;
                break;
            }
            bool bad = false;
            for (uint32_t i = 0; i < count; ++i) {
                if (static_cast<int>(node->hashes[i] & 0xFFu) != b) {
                    ++diag.bad_hash;
                    bad = true;
                    break;
                }
                const uintptr_t handler = reinterpret_cast<uintptr_t>(node->handlers[i]);
                if (handler == 0 || !mem.CanExecute(handler)) {
                    ++diag.bad_handler;
                    bad = true;
                    break;
                }
            }
            if (bad) break;
            node_addr = next;
        }
    }
    return diag;
}

bool FindHandlerLenient(uintptr_t table_addr, const MemoryAccess& mem, uint64_t hash,
                        uintptr_t* handler_out) {
    if (!TableReadable(table_addr, mem)) return false;
    const int bucket = static_cast<int>(hash & 0xFFu);
    const uintptr_t* buckets = reinterpret_cast<const uintptr_t*>(table_addr);
    uintptr_t node_addr = buckets[bucket];
    for (int depth = 0; depth < 512 && node_addr != 0; ++depth) {
        if (!NodeAddressSane(node_addr, mem)) return false;
        const ScrNativeRegistration* node = NodeAt(node_addr);
        const uint32_t count = NodeEntryCount(node);
        if (count == 0 || count > static_cast<uint32_t>(kMaxEntriesPerNode)) return false;
        for (uint32_t i = 0; i < count; ++i) {
            if (node->hashes[i] == hash) {
                const uintptr_t handler = reinterpret_cast<uintptr_t>(node->handlers[i]);
                if (handler != 0 && mem.CanExecute(handler)) {
                    if (handler_out) *handler_out = handler;
                    return true;
                }
                return false;
            }
        }
        const uintptr_t next = static_cast<uintptr_t>(node->next_registration);
        if (next != 0 && !NodeAddressSane(next, mem)) return false;
        node_addr = next;
    }
    return false;
}
