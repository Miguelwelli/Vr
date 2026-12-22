#include "core/native_table.hpp"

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
