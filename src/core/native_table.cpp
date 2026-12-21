#include "core/native_table.hpp"

#include <cstring>

namespace {

constexpr int kBucketCount = 256;
constexpr int kMaxEntriesPerNode = 7;
constexpr int kMaxChainDepth = 64;

bool NodeAddressSane(uintptr_t node_addr, const RangeSet& ranges) {
    if (node_addr == 0) return false;
    if (node_addr % alignof(void*) != 0) return false;
    return ranges.Contains(node_addr, sizeof(ScrNativeRegistration));
}

const ScrNativeRegistration* NodeAt(uintptr_t node_addr) {
    return reinterpret_cast<const ScrNativeRegistration*>(node_addr);
}

// Valida os `count` primeiros buckets (heads) - usado pela sonda rapida.
bool ProbeBuckets(uintptr_t table_addr, const RangeSet& ranges, int bucket_count,
                  int& valid_nodes_out, int& invalid_nodes_out) {
    valid_nodes_out = 0;
    invalid_nodes_out = 0;
    if (table_addr == 0 || !ranges.Contains(table_addr, sizeof(uintptr_t) * kBucketCount)) {
        return false;
    }
    const uintptr_t* buckets = reinterpret_cast<const uintptr_t*>(table_addr);
    for (int b = 0; b < bucket_count; ++b) {
        const uintptr_t head = buckets[b];
        if (head == 0) continue;
        if (ValidateRegistrationNode(head, b, ranges) >= 0) {
            ++valid_nodes_out;
        } else {
            ++invalid_nodes_out;
            return false; // primeiro invalido ja reprova - sonda rapida
        }
    }
    return valid_nodes_out > 0;
}

} // namespace

int ValidateRegistrationNode(uintptr_t node_addr, int bucket_index, const RangeSet& ranges) {
    if (bucket_index < 0 || bucket_index >= kBucketCount) return -1;
    if (!NodeAddressSane(node_addr, ranges)) return -1;

    const ScrNativeRegistration* node = NodeAt(node_addr);

    // Alguns builds gravam flags nos bytes altos; usamos o byte baixo.
    const uint32_t count = node->num_entries & 0xFFu;
    if (count == 0 || count > static_cast<uint32_t>(kMaxEntriesPerNode)) return -1;

    const uintptr_t next = static_cast<uintptr_t>(node->next_registration);
    if (next != 0 && !NodeAddressSane(next, ranges)) return -1;

    for (uint32_t i = 0; i < count; ++i) {
        const uint64_t hash = node->hashes[i];
        // Assinatura forte: hash pertence ao bucket (hash & 0xFF).
        if (static_cast<int>(hash & 0xFFu) != bucket_index) return -1;
        const uintptr_t handler = reinterpret_cast<uintptr_t>(node->handlers[i]);
        if (handler == 0 || !ranges.ContainsExecutable(handler)) return -1;
    }
    return static_cast<int>(count);
}

TableStats InspectNativeTable(uintptr_t table_addr, const RangeSet& ranges) {
    TableStats stats;
    if (table_addr == 0 || !ranges.Contains(table_addr, sizeof(uintptr_t) * kBucketCount)) {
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
            const int entries = ValidateRegistrationNode(node_addr, b, ranges);
            if (entries < 0) {
                ++stats.invalid_nodes;
                break; // nao segue cadeia a partir de um no invalido
            }
            ++stats.valid_nodes;
            stats.valid_entries += entries;
            node_addr = static_cast<uintptr_t>(NodeAt(node_addr)->next_registration);
        }
        if (node_addr != 0) {
            // Cadeia longa demais / ciclo: trata como invalido.
            ++stats.invalid_nodes;
        }
    }
    return stats;
}

bool ProbeNativeTable(uintptr_t table_addr, const RangeSet& ranges) {
    int valid = 0;
    int invalid = 0;
    if (!ProbeBuckets(table_addr, ranges, 32, valid, invalid)) return false;
    // Tabela real: praticamente todos os 32 primeiros buckets tem nos.
    return valid >= 8 && invalid == 0;
}

NativeHandlerFn FindNativeHandler(uintptr_t table_addr, const RangeSet& ranges, uint64_t hash) {
    if (table_addr == 0 || !ranges.Contains(table_addr, sizeof(uintptr_t) * kBucketCount)) {
        return nullptr;
    }
    const int bucket = static_cast<int>(hash & 0xFFu);
    const uintptr_t* buckets = reinterpret_cast<const uintptr_t*>(table_addr);

    uintptr_t node_addr = buckets[bucket];
    for (int depth = 0; depth < 512 && node_addr != 0; ++depth) {
        if (ValidateRegistrationNode(node_addr, bucket, ranges) < 0) return nullptr;
        const ScrNativeRegistration* node = NodeAt(node_addr);
        const uint32_t count = node->num_entries & 0xFFu;
        for (uint32_t i = 0; i < count && i < static_cast<uint32_t>(kMaxEntriesPerNode); ++i) {
            if (node->hashes[i] == hash) return node->handlers[i];
        }
        node_addr = static_cast<uintptr_t>(node->next_registration);
    }
    return nullptr;
}
