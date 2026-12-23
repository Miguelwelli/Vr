// Testes de host (PC/Linux): logica pura do plugin, sem PS4.
//   make host-test
// Cobrem: busca por padroes, resolucao RIP, validacao da tabela de
// natives (incl. rejeicao de candidatos invalidos sem crash), invoker
// (hash presente/ausente) e a maquina de navegacao do menu.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "core/elf_segments.hpp"
#include "core/native_table.hpp"
#include "core/scanner.hpp"
#include "menu/menu_logic.hpp"
#include "natives/invoker.hpp"

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond, msg)                                                        \
    do {                                                                        \
        ++g_checks;                                                             \
        if (!(cond)) {                                                          \
            ++g_failures;                                                       \
            std::printf("FAIL [%s:%d] %s\n", __FILE__, __LINE__, msg);          \
        }                                                                       \
    } while (0)

// Buffers sinteticos que fingem os segmentos do eboot.bin.
alignas(16) static uint8_t g_text[0x2000];
alignas(16) static uint8_t g_data[0x40000];
alignas(16) static uint8_t g_fake_code[0x100];

static RangeSet TightRanges() {
    RangeSet ranges;
    ranges.Add(reinterpret_cast<uintptr_t>(g_text), sizeof(g_text), true);
    ranges.Add(reinterpret_cast<uintptr_t>(g_data), sizeof(g_data), false);
    return ranges;
}

static uintptr_t FakeHandlerAddr(int n) {
    // Dentro do buffer .text sintetico (0x2000 bytes).
    return reinterpret_cast<uintptr_t>(g_text) + 0x100 + static_cast<uintptr_t>(n % 256) * 16;
}

static void WriteNode(uintptr_t addr, uint64_t next, uint32_t count,
                      const uint64_t* hashes, const uintptr_t* handlers) {
    auto* node = reinterpret_cast<ScrNativeRegistration*>(addr);
    std::memset(node, 0, sizeof(*node));
    node->next_registration = next;
    node->num_entries = count;
    for (uint32_t i = 0; i < count && i < 7; ++i) {
        node->hashes[i] = hashes[i];
        node->handlers[i] = reinterpret_cast<NativeHandlerFn>(handlers[i]);
    }
}

// Tabela no inicio de g_data (256 buckets) + pool de nos logo depois.
static uintptr_t BuildSyntheticTable(int entries_per_node) {
    std::memset(g_data, 0, sizeof(g_data));
    uintptr_t* buckets = reinterpret_cast<uintptr_t*>(g_data);
    uintptr_t pool = reinterpret_cast<uintptr_t>(g_data) + 256 * sizeof(uintptr_t);
    const uintptr_t pool_end = reinterpret_cast<uintptr_t>(g_data) + sizeof(g_data);

    for (int b = 0; b < 256; ++b) {
        uint64_t hashes[7]{};
        uintptr_t handlers[7]{};
        for (int e = 0; e < entries_per_node; ++e) {
            hashes[e]   = (static_cast<uint64_t>(b + 1) << 56) | static_cast<uint64_t>(b);
            handlers[e] = FakeHandlerAddr(b * 7 + e);
        }
        if (pool + sizeof(ScrNativeRegistration) > pool_end) break;
        WriteNode(pool, 0, static_cast<uint32_t>(entries_per_node), hashes, handlers);
        buckets[b] = pool;
        pool += sizeof(ScrNativeRegistration);
    }
    return reinterpret_cast<uintptr_t>(g_data);
}

static void TestScanner() {
    std::memset(g_fake_code, 0, sizeof(g_fake_code));
    const uint8_t seq[] = { 0x48, 0x8D, 0x0D, 0x11, 0x22, 0x33, 0x44, 0x48, 0x8B, 0x14, 0xFA };
    std::memcpy(g_fake_code + 0x40, seq, sizeof(seq));
    const uintptr_t base = reinterpret_cast<uintptr_t>(g_fake_code);

    CHECK(ScanPattern(base, sizeof(g_fake_code), "48 8D 0D ? ? ? ? 48 8B 14 FA") == base + 0x40,
          "pattern match com wildcards");
    CHECK(ScanPattern(base, sizeof(g_fake_code), "48 8D 0D ?? ?? ?? ?? 48") == base + 0x40,
          "pattern match com ??");
    CHECK(ScanPattern(base, sizeof(g_fake_code), "DE AD BE EF") == 0, "pattern ausente retorna 0");
    CHECK(ScanPattern(base + 0x40, 4, "48 8D") == base + 0x40, "padrao curto no limite funciona");
    CHECK(ScanPattern(base, 4, "48 8D") == 0, "padrao fora da janela nao casa");
    CHECK(ScanPattern(base, sizeof(g_fake_code), nullptr) == 0, "padrao nulo seguro");
    CHECK(ScanPattern(base, sizeof(g_fake_code), "ZZ") == 0, "padrao invalido seguro");

    // ScanPatternFrom: itera matches seguintes (2a ocorrencia em 0x80).
    std::memcpy(g_fake_code + 0x80, seq, sizeof(seq));
    CHECK(ScanPatternFrom(base, sizeof(g_fake_code), "48 8D 0D", 0) == base + 0x40,
          "ScanPatternFrom acha o primeiro");
    CHECK(ScanPatternFrom(base, sizeof(g_fake_code), "48 8D 0D", 0x41) == base + 0x80,
          "ScanPatternFrom acha o segundo");
    CHECK(ScanPatternFrom(base, sizeof(g_fake_code), "48 8D 0D", 0x81) == 0,
          "ScanPatternFrom esgotado retorna 0");
    CHECK(ScanPatternFrom(base, sizeof(g_fake_code), "48 8D", 0x1000) == 0,
          "ScanPatternFrom offset alem do fim seguro");

    // RIP: instrucao em base+0x40, disp=0x44332211, len 7 -> alvo = addr+7+disp
    const uintptr_t insn = base + 0x40;
    const uintptr_t expect = insn + 7 + 0x44332211u;
    CHECK(ResolveRipRelative(insn, 3, 7) == expect, "ResolveRipRelative lea");
    CHECK(ResolveRipRelative(0, 3, 7) == 0, "ResolveRipRelative nulo seguro");
}

static void TestNativeTableValidation() {
    const RangeSet ranges = TightRanges();
    const uintptr_t table = BuildSyntheticTable(3);
    const uintptr_t* buckets = reinterpret_cast<const uintptr_t*>(table);

    CHECK(ValidateRegistrationNode(buckets[10], 10, ranges) == 3, "no valido aceito");
    CHECK(ValidateRegistrationNode(buckets[10], 11, ranges) == -1, "bucket errado rejeitado");
    CHECK(ValidateRegistrationNode(0, 0, ranges) == -1, "no nulo rejeitado");
    CHECK(ValidateRegistrationNode(0xDEADBEEF, 0, ranges) == -1, "no fora dos ranges rejeitado sem crash");

    const TableStats stats = InspectNativeTable(table, ranges);
    CHECK(stats.buckets_non_null == 256, "todos os buckets nao-nulos");
    CHECK(stats.valid_nodes == 256, "256 nos validos");
    CHECK(stats.valid_entries == 256 * 3, "768 entries validas");
    CHECK(stats.invalid_nodes == 0, "nenhum invalido na tabela sintetica boa");
    CHECK(stats.Acceptable(), "tabela sintetica boa e aceitavel");

    CHECK(ProbeNativeTable(table, ranges), "sonda aceita tabela boa");

    // Tabela corrompida: ponteiros doidos nao podem derrubar o processo.
    alignas(16) static uint8_t garbage[256 * sizeof(uintptr_t)];
    for (size_t i = 0; i < 256 * sizeof(uintptr_t); i += sizeof(uintptr_t)) {
        std::memcpy(garbage + i, "\xEF\xBE\xAD\xDE\x00\x00\x00\x00", 8);
    }
    RangeSet garbage_ranges = TightRanges();
    garbage_ranges.Add(reinterpret_cast<uintptr_t>(garbage), sizeof(garbage), false);
    CHECK(!ProbeNativeTable(reinterpret_cast<uintptr_t>(garbage), garbage_ranges),
          "sonda rejeita tabela lixo sem crash");
    const TableStats bad = InspectNativeTable(reinterpret_cast<uintptr_t>(garbage), garbage_ranges);
    CHECK(!bad.Acceptable() && bad.invalid_nodes > 0, "inspecao reprova lixo");

    // Handler fora do segmento executavel reprova o no.
    const uintptr_t node_addr = reinterpret_cast<uintptr_t>(g_data) + 256 * sizeof(uintptr_t);
    const uint64_t hash = 0xABCULL; // byte baixo 0xBC = 188
    const uintptr_t bad_handler = reinterpret_cast<uintptr_t>(g_data); // segmento de dados
    WriteNode(node_addr, 0, 1, &hash, &bad_handler);
    CHECK(ValidateRegistrationNode(node_addr, 188, ranges) == -1, "handler fora do .text rejeitado");

    // FindNativeHandler: achou / nao achou / nao crasha em tabela ruim.
    const uintptr_t good_table = BuildSyntheticTable(2);
    const uint64_t wanted = (8ULL << 56) | 7ULL; // bucket 7, hash ((7+1)<<56)|7 da tabela sintetica
    CHECK(FindNativeHandler(good_table, ranges, wanted) != nullptr, "handler encontrado por hash");
    CHECK(FindNativeHandler(good_table, ranges, 0x12345678ULL) == nullptr, "hash ausente retorna nulo");
    CHECK(FindNativeHandler(0, ranges, wanted) == nullptr, "tabela nula segura");
    CHECK(FindNativeHandler(good_table, RangeSet{}, wanted) == nullptr, "sem ranges retorna nulo");

    // FindNativeSlot (fallback que troca o handler na tabela)
    uintptr_t slot_node = 0;
    int slot_index = -1;
    NativeHandlerFn slot_handler = nullptr;
    CHECK(FindNativeSlot(good_table, ranges, wanted, &slot_node, &slot_index, &slot_handler),
          "slot encontrado");
    CHECK(slot_handler == FindNativeHandler(good_table, ranges, wanted), "slot: mesmo handler");
    CHECK(slot_index == 0, "slot: primeiro indice com o hash");
    const uintptr_t expect_slot = slot_node + offsetof(ScrNativeRegistration, handlers) +
                                  static_cast<uintptr_t>(slot_index) * sizeof(NativeHandlerFn);
    CHECK(*reinterpret_cast<NativeHandlerFn*>(expect_slot) == slot_handler, "slot: endereco bate");
    CHECK(!FindNativeSlot(good_table, ranges, 0x9999999999999999ULL, &slot_node, &slot_index, &slot_handler),
          "slot ausente retorna falso");
}

static void PutU16(uint8_t* p, uint16_t v) { std::memcpy(p, &v, sizeof(v)); }
static void PutU32(uint8_t* p, uint32_t v) { std::memcpy(p, &v, sizeof(v)); }
static void PutU64(uint8_t* p, uint64_t v) { std::memcpy(p, &v, sizeof(v)); }

alignas(16) static uint8_t g_heap[0x40000];

static void TestHuntIndirect() {
    // Tabela de buckets FORA dos ranges do modulo (heap simulado),
    // com variavel ponteiro dentro de g_data apontando para ela.
    std::memset(g_text, 0, sizeof(g_text));
    std::memset(g_data, 0, sizeof(g_data));
    std::memset(g_heap, 0, sizeof(g_heap));
    uintptr_t* buckets = reinterpret_cast<uintptr_t*>(g_heap);
    uintptr_t pool = reinterpret_cast<uintptr_t>(g_heap) + 256 * sizeof(uintptr_t);
    for (int b = 0; b < 256; ++b) {
        uint64_t hash = (static_cast<uint64_t>(b + 1) << 56) | static_cast<uint64_t>(b);
        uintptr_t handler = FakeHandlerAddr(b);
        WriteNode(pool, 0, 1, &hash, &handler);
        buckets[b] = pool;
        pool += sizeof(ScrNativeRegistration);
    }
    const uintptr_t heap_table = reinterpret_cast<uintptr_t>(g_heap);
    *reinterpret_cast<uintptr_t*>(g_data + 0x100) = heap_table; // variavel global -> buckets

    const RangeSet mod_ranges = TightRanges(); // so' texto+dados do "modulo"
    RangeMemoryAccess mem;
    mem.ranges = mod_ranges;
    mem.ranges.Add(heap_table, sizeof(g_heap), false); // heap so' visivel via MemoryAccess

    CHECK(TableQuickWeakOk(heap_table, mem), "quick-weak aceita tabela do heap");
    CHECK(!TableQuickWeakOk(reinterpret_cast<uintptr_t>(g_data) + 0x1000, mem),
          "quick-weak rejeita area zerada");
    CHECK(HuntWeakNativeTable(mod_ranges, mem) == 0,
          "caca direta nao ve buckets fora dos ranges do modulo");
    CHECK(HuntIndirectNativeTable(mod_ranges, mem) == heap_table,
          "caca indireta segue a variavel ponteiro global");

    const WeakTableStats weak = InspectNativeTableWeak(heap_table, mem);
    CHECK(weak.Plausible() && weak.buckets_non_null == 256,
          "inspecao fraca ve a tabela do heap");

    const TableDiagnosis diag = DiagnoseNativeTable(heap_table, mem);
    CHECK(diag.buckets_non_null == 256 && diag.nodes_seen == 256 && diag.bad_count == 0 &&
              diag.bad_hash == 0 && diag.bad_handler == 0,
          "diagnostico limpo na tabela boa");

    // Melhor candidato reportado pelas cacas (diagnostico).
    uintptr_t best_addr = 0;
    WeakTableStats best_stats;
    CHECK(HuntIndirectNativeTable(mod_ranges, mem, &best_addr, &best_stats) == heap_table &&
              best_addr == heap_table && best_stats.Plausible(),
          "caca indireta reporta o melhor candidato");
    best_addr = 0;
    CHECK(HuntWeakNativeTable(mod_ranges, mem, &best_addr, &best_stats) == 0 && best_addr == 0,
          "caca direta sem candidato reporta melhor=0");

    // Busca leniente: acha entry bom num no cujo outro entry e' invalido,
    // enquanto a validacao estrita reprova o no inteiro.
    {
        const uintptr_t node9 = buckets[9];
        auto* nd = reinterpret_cast<ScrNativeRegistration*>(node9);
        const uint64_t wanted_hash = (0xAAULL << 56) | 9ULL; // byte baixo 9
        nd->num_entries = 2;
        nd->handlers[0] = reinterpret_cast<NativeHandlerFn>(
            reinterpret_cast<uintptr_t>(g_data)); // handler fora do .text
        nd->hashes[1] = wanted_hash;
        nd->handlers[1] = reinterpret_cast<NativeHandlerFn>(FakeHandlerAddr(3));
        CHECK(ValidateRegistrationNode(node9, 9, mem) == -1,
              "estrita rejeita no com entry ruim");
        uintptr_t found = 0;
        CHECK(FindHandlerLenient(heap_table, mem, wanted_hash, &found) &&
                  found == FakeHandlerAddr(3),
              "leniente acha entry bom no mesmo no");
        CHECK(!FindHandlerLenient(heap_table, mem, 0xDEAD000000000009ULL, &found),
              "leniente rejeita hash ausente");
    }
}

static void TestElfSegments() {
    std::memset(g_fake_code, 0, sizeof(g_fake_code));
    uint8_t* elf = g_fake_code;
    elf[0] = 0x7F; elf[1] = 'E'; elf[2] = 'L'; elf[3] = 'F'; elf[4] = 2; // ELFCLASS64
    PutU64(elf + 32, 64);   // e_phoff
    PutU16(elf + 54, 56);   // e_phentsize
    PutU16(elf + 56, 2);    // e_phnum

    uint8_t* ph0 = elf + 64;        // PT_LOAD R+X (texto)
    PutU32(ph0 + 0, 1); PutU32(ph0 + 4, 5); PutU64(ph0 + 16, 0); PutU64(ph0 + 40, 0x1000);
    uint8_t* ph1 = elf + 64 + 56;   // PT_LOAD RW (dados)
    PutU32(ph1 + 0, 1); PutU32(ph1 + 4, 6); PutU64(ph1 + 16, 0x1000); PutU64(ph1 + 40, 0x2000);

    const uintptr_t base = 0x400000;
    RangeSet ranges;
    const int added = ParseElfLoadSegments(elf, sizeof(g_fake_code), base, ranges);
    CHECK(added == 2 && ranges.count == 2, "ELF: 2 segmentos PT_LOAD");
    CHECK(ranges.ranges[0].executable && ranges.ranges[0].base == base && ranges.ranges[0].size == 0x1000,
          "ELF: texto executavel na base");
    CHECK(!ranges.ranges[1].executable && ranges.ranges[1].base == base + 0x1000 && ranges.ranges[1].size == 0x2000,
          "ELF: dados nao-executavel apos o texto");
    CHECK(ranges.ContainsExecutable(base), "ELF: base esta no segmento executavel");

    RangeSet bad;
    CHECK(ParseElfLoadSegments(elf, 32, base, bad) == 0, "ELF truncado rejeitado");
    uint8_t save = elf[1];
    elf[1] = 'X';
    CHECK(ParseElfLoadSegments(elf, sizeof(g_fake_code), base, bad) == 0, "ELF magic errada rejeitada");
    elf[1] = save;
}

static int g_captured_arg = 0;
static void FakeNative(void* ctx_raw) {
    auto* ctx = reinterpret_cast<Natives::ScrNativeCallContext*>(ctx_raw);
    g_captured_arg = ctx->GetArgument<int>(0);
    ctx->SetResult<int>(0, 42);
}

static void TestInvoker() {
    // Antes de Initialize: tudo vira no-op que devolve zero.
    CHECK(!Natives::Invoker::IsReady(), "invoker inicia nao-pronto");
    CHECK(Natives::Invoker::Invoke<int>(0xD80958FC74E988A6ULL) == 0, "invoke sem tabela devolve 0");

    // Tabela sintetica com um handler REAL (FakeNative). Para o teste de
    // chamada usamos ranges permissivos; a validacao estrita ja foi
    // coberta acima com ranges apertados.
    std::memset(g_data, 0, sizeof(g_data));
    uintptr_t* buckets = reinterpret_cast<uintptr_t*>(g_data);
    const uintptr_t node = reinterpret_cast<uintptr_t>(g_data) + 256 * sizeof(uintptr_t);
    const uint64_t hash = 0xD80958FC74E988A6ULL; // PLAYER_PED_ID, bucket 0xA6
    const uintptr_t handler = reinterpret_cast<uintptr_t>(&FakeNative);
    WriteNode(node, 0, 1, &hash, &handler);
    buckets[0xA6] = node;

    RangeSet permissive;
    permissive.Add(0x10000, 0x7FFFF0000000ULL, true); // cobre todo o espaco do host p/ o teste
    const uintptr_t table = reinterpret_cast<uintptr_t>(g_data);
    CHECK(Natives::Invoker::Initialize(table, permissive), "invoker inicializa");
    CHECK(Natives::Invoker::GetHandler(hash) == reinterpret_cast<NativeHandlerFn>(&FakeNative),
          "GetHandler resolve hash");
    CHECK(Natives::Invoker::Invoke<int>(hash, 7) == 42, "Invoke retorna resultado da native");
    CHECK(g_captured_arg == 7, "argumento chega a native");
    CHECK(Natives::Invoker::Invoke<int>(0x1111111111111111ULL, 1) == 0, "hash ausente devolve 0 sem crash");
    Natives::Invoker::Invoke<void>(hash, 3);
    CHECK(g_captured_arg == 3, "invoke void entrega argumento");
}

static void TestMenuLogic() {
    MenuLogicState st;
    CHECK(!st.IsOpen() && st.current == SubmenuId::Closed, "menu inicia fechado");

    st.OpenRoot();
    CHECK(st.IsOpen() && st.current == SubmenuId::Main && st.option_index == 0, "OpenRoot vai ao principal");

    st.OpenSubmenu(SubmenuId::Self);
    CHECK(st.current == SubmenuId::Self && st.history_depth == 1, "OpenSubmenu empilha volta");

    st.MoveDown(5);
    st.MoveDown(5);
    CHECK(st.option_index == 2, "MoveDown avanca");
    st.MoveUp(5);
    CHECK(st.option_index == 1, "MoveUp volta");
    st.MoveUp(5);
    st.MoveUp(5);
    CHECK(st.option_index == 4, "MoveUp faz wrap para o fim");
    st.MoveDown(5);
    CHECK(st.option_index == 0, "MoveDown faz wrap para o inicio");

    st.ClampToCount(3);
    st.option_index = 9;
    st.ClampToCount(3);
    CHECK(st.option_index == 2, "Clamp limita ao total");
    st.ClampToCount(0);
    CHECK(st.option_index == 0, "Clamp com zero zera");

    st.GoBack();
    CHECK(st.current == SubmenuId::Main && st.option_index == 0, "GoBack retorna ao principal");
    st.GoBack();
    CHECK(st.current == SubmenuId::Closed, "GoBack do principal fecha");

    st.OpenRoot();
    st.keybind_index = 2;
    CHECK(st.keybind_index == 2, "keybind persistente no estado");
}

static void TestJoaat() {
    CHECK(Natives::Joaat("") == 0u, "joaat vazio");
    CHECK(Natives::Joaat("adder") == 0xB779A091u, "joaat adder (hash de modelo conhecido)");
    CHECK(Natives::Joaat("WEAPON_UNARMED") == Natives::Joaat("weapon_unarmed"), "joaat ignora caixa");
}

int main() {
    TestScanner();
    TestElfSegments();
    TestNativeTableValidation();
    TestHuntIndirect();
    TestInvoker();
    TestMenuLogic();
    TestJoaat();

    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    if (g_failures == 0) {
        std::printf("ALL HOST TESTS PASSED\n");
        return 0;
    }
    return 1;
}
