/* Cuphead (CUSA20469 / CUSA20499) game integration.
 *
 * Address model (same as GoldHEN game_patch / cheat repository):
 *   runtime_addr = module_base + image_relative_offset
 *
 * Sites are first tried at their known image-relative offsets for Cuphead 01.01,
 * then located by exact byte pattern so other builds keep working when the code
 * is unchanged. Every write is expect-gated: we only patch when the original
 * bytes are exactly where we expect them, so a wrong build fails closed.
 *
 * Cheat bytes/offsets credit: GoldHEN/GoldHEN_Cheat_Repository (cheats by Saso).
 */
#include "game.h"
#include "plugin_common.h"
#include <Common.h>

/* ------------------------------------------------------------------ */
/* minimal ELF structures (the PS4 keeps the ELF header in memory)      */
/* ------------------------------------------------------------------ */
typedef struct {
    unsigned char e_ident[16];
    uint16_t e_type, e_machine;
    uint32_t e_version;
    uint64_t e_entry, e_phoff, e_shoff;
    uint32_t e_flags;
    uint16_t e_ehsize, e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx;
} elf64_ehdr;

typedef struct {
    uint32_t p_type, p_flags;
    uint64_t p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_align;
} elf64_phdr;

#define PT_LOAD 1
#define PF_X    1
#define PF_W    2

/* ------------------------------------------------------------------ */
/* known Cuphead 01.01 image-relative offsets                           */
/* ------------------------------------------------------------------ */
#define OFF_SITE_HP     0x806D180BULL /* sub r12d,r11d; mov [r14+0x6C],r12d (8) */
#define OFF_SITE_SUPER  0x8073460CULL /* vmovss [rax+0x74],xmm0 (5)             */
#define OFF_SITE_GOLD   0x806CEE94ULL /* sub eax,ecx; mov [r14+0x10],eax (6)    */
#define OFF_CAVE_GOLD   0x1583C80ULL  /* published gold cave (16 bytes)         */

static const uint8_t ORIG_HP[8]    = { 0x44, 0x0F, 0x49, 0xE3, 0x45, 0x89, 0x66, 0x6C };
static const uint8_t ORIG_SUPER[5] = { 0xC5, 0xFA, 0x11, 0x40, 0x74 };
static const uint8_t ORIG_GOLD[6]  = { 0x29, 0xC8, 0x41, 0x89, 0x46, 0x10 };
static const uint8_t ON_GOLD_SITE[6] = { 0xE9, 0xE7, 0x4D, 0xEB, 0x80, 0x90 };
static const uint8_t ON_GOLD_CAVE[16] = {
    0x29, 0xC8, 0xB8, 0x32, 0x00, 0x00, 0x00, 0x41,
    0x89, 0x46, 0x10, 0xE9, 0x0A, 0xB2, 0x14, 0x7F
};

/* regions used by the published cheats - never place our cave over them */
static const uint64_t FORBIDDEN_CAVES[] = {
    0x1583AA0ULL, 0x1583B00ULL, 0x1583C10ULL, 0x1583C80ULL
};
#define FORBIDDEN_PAD 0x100ULL

/* weapon enum values (Cuphead Weapon, from the public decompile; verified at runtime) */
static const uint32_t WEAPON_HASH[5] = {
    1456773641u, /* level_weapon_peashot    */
    1456773649u, /* level_weapon_spreadshot */
    1466416941u, /* level_weapon_charge     */
    1466518900u, /* level_weapon_boomerang  (Roundabout) */
    1467024095u  /* level_weapon_bouncer    (Lobber)      */
};
static const char *WEAPON_NAMES[5] = {
    "Peashooter", "Spread", "Charge", "Roundabout", "Lobber"
};

/* One cave block found as a zero run in an executable segment:
 *
 *   +0  : uint64 captured player object
 *   +8  : uint8  flags (bit0 = god, bit1 = infinite super)
 *   +16 : HP code      (39 bytes)
 *   +55 : super code   (40 bytes)
 *   total 95 bytes, we require a 112-byte zero run
 *
 * The cave writes to its own data block at runtime, so install() marks the
 * cave page RWX with sceKernelMprotect (same trick the GoldHEN SDK detours
 * use when patching code pages).
 */
#define CAVE_DATA   0ULL
#define CAVE_HP     16ULL
#define HP_LEN      39ULL
#define CAVE_SUPER  (CAVE_HP + HP_LEN)   /* 55 */
#define SUPER_LEN   40ULL
#define CAVE_TOTAL  (CAVE_SUPER + SUPER_LEN) /* 95 */
#define CAVE_NEED   112ULL

/* ------------------------------------------------------------------ */
/* state                                                               */
/* ------------------------------------------------------------------ */
static uint64_t g_base;             /* runtime image base                */
static uint64_t g_extent;           /* image extent from ELF phdrs       */
static uint64_t g_exec_lo, g_exec_hi;
static int      g_have_elf;
static uint64_t g_site_hp, g_site_super;
static int      g_hp_ok, g_super_ok, g_gold_ok, g_cave_ok;
static int      g_gold_on;
static uint64_t g_cave;             /* image-rel of our cave (code+data) */
static char     g_version[8];

/* weapon candidates (loadout objects) */
static uint64_t g_loadout[4];
static int      g_loadout_n;
static int      g_weapon_mode;      /* 0 simple, 1 hashed, -1 unknown    */

/* ------------------------------------------------------------------ */
/* memory helpers                                                      */
/* ------------------------------------------------------------------ */
/* Kernel-mediated read: safe even for unmapped addresses. */
static int mem_read(uint64_t addr, void *buf, uint64_t n)
{
    struct proc_rw rw;
    uint64_t sentinel = 0xDEADBEEFDEADBEEFULL;
    memset(buf, 0, (size_t)n);
    if (n >= 8)
        memcpy(buf, &sentinel, 8);
    rw.address = addr;
    rw.data = buf;
    rw.length = n;
    rw.write_flags = 0;
    if (sys_sdk_proc_rw(&rw) != 0)
        return -1;
    if (n >= 8) {
        uint64_t v;
        memcpy(&v, buf, 8);
        if (v == sentinel)
            return -1;
    }
    return 0;
}

static int mem_write(uint64_t addr, const void *buf, uint64_t n)
{
    struct proc_rw rw;
    rw.address = addr;
    rw.data = (void *)buf;
    rw.length = n;
    rw.write_flags = 1;
    if (sys_sdk_proc_rw(&rw) != 0)
        return -1;
    {
        uint8_t tmp[64];
        uint64_t m = n > sizeof(tmp) ? sizeof(tmp) : n;
        if (mem_read(addr, tmp, m) != 0)
            return -1;
        if (memcmp(tmp, buf, (size_t)m) != 0)
            return -1;
    }
    return 0;
}

/* trusted read inside the game image (direct when ELF bounds are known) */
static int img_read(uint64_t imgrel, void *buf, uint64_t n)
{
    if (!g_base)
        return -1;
    if (!g_have_elf)
        return mem_read(g_base + imgrel, buf, n);
    if (imgrel + n > g_extent)
        return -1;
    memcpy(buf, (const void *)(g_base + imgrel), (size_t)n);
    return 0;
}

static int img_write(uint64_t imgrel, const void *buf, uint64_t n)
{
    if (!g_base)
        return -1;
    if (g_have_elf && imgrel + n > g_extent)
        return -1;
    return mem_write(g_base + imgrel, buf, n);
}

/* ------------------------------------------------------------------ */
/* scanning                                                            */
/* ------------------------------------------------------------------ */
static uint64_t find_bytes(uint64_t lo, uint64_t hi, const uint8_t *pat, uint64_t n)
{
    if (!g_base || hi < lo || hi > g_extent || lo + n > hi)
        return 0;
    const uint8_t *hay = (const uint8_t *)(g_base + lo);
    uint64_t end = hi - n;
    for (uint64_t i = lo; i <= end; i++) {
        if (hay[i - lo] == pat[0] && memcmp(hay + (i - lo), pat, (size_t)n) == 0)
            return i;
    }
    return 0;
}

static uint64_t locate_site(uint64_t known, const uint8_t *orig, uint64_t n)
{
    if (known) {
        uint8_t cur[16];
        if (mem_read(g_base + known, cur, n) == 0 && memcmp(cur, orig, (size_t)n) == 0)
            return known;
    }
    if (!g_have_elf)
        return 0;
    uint64_t hit = find_bytes(g_exec_lo, g_exec_hi, orig, n);
    if (hit)
        return hit;
    return find_bytes(0, g_extent, orig, n);
}

static int in_forbidden(uint64_t start, uint64_t len)
{
    for (unsigned i = 0; i < sizeof(FORBIDDEN_CAVES) / sizeof(FORBIDDEN_CAVES[0]); i++) {
        uint64_t f = FORBIDDEN_CAVES[i];
        if (start < f + FORBIDDEN_PAD && f < start + len + FORBIDDEN_PAD)
            return 1;
    }
    return 0;
}

/* CAVE_NEED consecutive zero bytes inside an executable segment */
static uint64_t find_cave(void)
{
    if (!g_have_elf)
        return 0;
    uint64_t run = 0;
    for (uint64_t a = g_exec_lo; a + CAVE_NEED <= g_exec_hi; a++) {
        uint8_t b = *(const uint8_t *)(g_base + a);
        if (b != 0) {
            run = 0;
            continue;
        }
        run++;
        if (run >= CAVE_NEED) {
            uint64_t start = a + 1 - CAVE_NEED;
            if (!in_forbidden(start, CAVE_NEED))
                return start;
            run = 0;
        }
    }
    return 0;
}

/* rip-relative displacement must fit in int32 */
static int rip_ok(uint64_t target, uint64_t end)
{
    int64_t d = (int64_t)target - (int64_t)end;
    return d >= -0x80000000LL && d <= 0x7FFFFFFFLL;
}

/* ------------------------------------------------------------------ */
/* cave building                                                       */
/* ------------------------------------------------------------------ */
static void put_i32(uint8_t *p, int32_t v) { memcpy(p, &v, 4); }

/* rip-relative displacement: target imgrel - end-of-instruction imgrel */
static int32_t rip(uint64_t target, uint64_t end)
{
    return (int32_t)((int64_t)target - (int64_t)end);
}

static void build_cave(uint8_t *out, uint64_t D, uint64_t site_hp, uint64_t site_super)
{
    memset(out, 0, CAVE_NEED);

    /* ---- HP code @ +16 (39 bytes) ---- */
    uint8_t *hp = out + CAVE_HP;
    /* mov qword [rip+rel], r14 -> D+CAVE_DATA+0, instr ends at CAVE_HP+7 */
    hp[0] = 0x4C; hp[1] = 0x89; hp[2] = 0x3D;
    put_i32(hp + 3, rip(D + CAVE_DATA + 0, D + CAVE_HP + 7));
    /* test byte [rip+rel], 1 -> flags, ends at CAVE_HP+14 */
    hp[7] = 0xF6; hp[8] = 0x05;
    put_i32(hp + 9, rip(D + CAVE_DATA + 8, D + CAVE_HP + 14));
    hp[13] = 0x01;
    /* jnz restore (restore @ 29, next = 16) */
    hp[14] = 0x75; hp[15] = 0x0D;
    /* original damage instructions */
    memcpy(hp + 16, ORIG_HP, 8);
    /* jmp site_hp+8, instr ends at CAVE_HP+29 */
    hp[24] = 0xE9;
    put_i32(hp + 25, rip(site_hp + 8, D + CAVE_HP + 29));
    /* restore: mov r12d,[r14+0x68]; mov [r14+0x6C],r12d */
    hp[29] = 0x45; hp[30] = 0x8B; hp[31] = 0x66; hp[32] = 0x68;
    hp[33] = 0x45; hp[34] = 0x89; hp[35] = 0x66; hp[36] = 0x6C;
    /* jmp back to +24 (next = 39) : 24 - 39 = -15 */
    hp[37] = 0xEB; hp[38] = (uint8_t)(int8_t)-15;

    /* ---- super code @ +55 (40 bytes) ---- */
    uint8_t *sp = out + CAVE_SUPER;
    /* mov qword [rip+rel], rax -> D+CAVE_DATA+0, ends at CAVE_SUPER+7 */
    sp[0] = 0x48; sp[1] = 0x89; sp[2] = 0x05;
    put_i32(sp + 3, rip(D + CAVE_DATA + 0, D + CAVE_SUPER + 7));
    /* test byte [rip+rel], 2 -> flags, ends at CAVE_SUPER+14 */
    sp[7] = 0xF6; sp[8] = 0x05;
    put_i32(sp + 9, rip(D + CAVE_DATA + 8, D + CAVE_SUPER + 14));
    sp[13] = 0x02;
    /* jnz force (force @ 26, next = 16) : +10 */
    sp[14] = 0x75; sp[15] = 0x0A;
    /* original store */
    memcpy(sp + 16, ORIG_SUPER, 5);
    /* jmp site_super+5, instr ends at CAVE_SUPER+26 */
    sp[21] = 0xE9;
    put_i32(sp + 22, rip(site_super + 5, D + CAVE_SUPER + 26));
    /* force: mov dword [rax+0x74], 50.0f (0x42480000) */
    sp[26] = 0xC7; sp[27] = 0x40; sp[28] = 0x74;
    sp[29] = 0x00; sp[30] = 0x00; sp[31] = 0x48; sp[32] = 0x42;
    /* movss xmm0, [rax+0x74] (keep xmm0 in sync) */
    sp[33] = 0xC5; sp[34] = 0xFA; sp[35] = 0x10; sp[36] = 0x40; sp[37] = 0x74;
    /* jmp back to +21 (next = 40) : 21 - 40 = -19 */
    sp[38] = 0xEB; sp[39] = (uint8_t)(int8_t)-19;
}

static int install_cave(void)
{
    uint8_t buf[CAVE_NEED];
    g_cave = find_cave();
    if (!g_cave) {
        final_printf("cave: no zero run found\n");
        return -1;
    }
    /* verify every rip-relative displacement fits in 32 bits */
    if (!rip_ok(g_cave + CAVE_DATA + 0, g_cave + CAVE_HP + 7) ||
        !rip_ok(g_cave + CAVE_DATA + 8, g_cave + CAVE_HP + 14) ||
        !rip_ok(g_site_hp + 8, g_cave + CAVE_HP + 29) ||
        !rip_ok(g_cave + CAVE_DATA + 0, g_cave + CAVE_SUPER + 7) ||
        !rip_ok(g_cave + CAVE_DATA + 8, g_cave + CAVE_SUPER + 14) ||
        !rip_ok(g_site_super + 5, g_cave + CAVE_SUPER + 26)) {
        final_printf("cave: displacement out of range\n");
        g_cave = 0;
        return -1;
    }
    build_cave(buf, g_cave, g_site_hp, g_site_super);
    if (img_write(g_cave, buf, CAVE_TOTAL) != 0) {
        final_printf("cave: write failed\n");
        g_cave = 0;
        return -1;
    }
    /* the cave stores to its own data block at runtime: page must be RWX */
    {
        uint64_t start = (g_base + g_cave) & ~0xFFFULL;
        uint64_t end = (g_base + g_cave + CAVE_TOTAL + 0xFFFULL) & ~0xFFFULL;
        if (sceKernelMprotect((const void *)start, (size_t)(end - start),
                              VM_PROT_ALL) != 0) {
            final_printf("cave: mprotect failed, rolling back\n");
            uint8_t z[CAVE_NEED];
            memset(z, 0, sizeof(z));
            img_write(g_cave, z, CAVE_TOTAL);
            g_cave = 0;
            return -1;
        }
    }
    /* patch the damage site: jmp cave (+16) */
    uint8_t patch[8];
    memset(patch, 0x90, sizeof(patch));
    patch[0] = 0xE9;
    put_i32(patch + 1, rip(g_cave + CAVE_HP, g_site_hp + 5));
    if (img_write(g_site_hp, patch, 8) != 0) {
        final_printf("cave: site hp patch failed\n");
        return -1;
    }
    /* patch the super site: jmp cave (+55), exactly 5 bytes */
    uint8_t patch5[5];
    patch5[0] = 0xE9;
    put_i32(patch5 + 1, rip(g_cave + CAVE_SUPER, g_site_super + 5));
    if (img_write(g_site_super, patch5, 5) != 0) {
        final_printf("cave: site super patch failed\n");
        return -1;
    }
    final_printf("cave installed at imgrel 0x%lx (hp@0x%lx super@0x%lx)\n",
                 g_cave, g_site_hp, g_site_super);
    return 0;
}

/* ------------------------------------------------------------------ */
/* captured object / flags                                             */
/* ------------------------------------------------------------------ */
static int get_flags(uint8_t *f)
{
    if (!g_cave)
        return -1;
    return mem_read(g_base + g_cave + CAVE_DATA + 8, f, 1) == 0 ? 0 : -1;
}

static int set_flag(int bit, int on)
{
    if (!g_cave)
        return -1;
    uint8_t f = 0;
    if (get_flags(&f) != 0)
        return -1;
    if (on)
        f |= (uint8_t)(1u << bit);
    else
        f &= (uint8_t)~(1u << bit);
    return mem_write(g_base + g_cave + CAVE_DATA + 8, &f, 1);
}

static uint64_t captured_obj(void)
{
    uint64_t p = 0;
    if (!g_cave)
        return 0;
    if (mem_read(g_base + g_cave + CAVE_DATA, &p, 8) != 0)
        return 0;
    return p;
}

/* PlayerStatsManager sanity: maxHP(0x68) 1..9, curHP(0x6C) 0..max,
 * super float(0x74) within 0..60. */
static int valid_obj(uint64_t p)
{
    if (!p || (p & 7))
        return 0;
    uint8_t b[16];
    if (mem_read(p + 0x60, b, 16) != 0)
        return 0;
    uint32_t mx, cu;
    memcpy(&mx, b + 8, 4);   /* p+0x68 */
    memcpy(&cu, b + 12, 4);  /* p+0x6C */
    if (mx < 1 || mx > 9)
        return 0;
    if (cu > 9 || cu > mx + 4)
        return 0;
    uint8_t s[8];
    if (mem_read(p + 0x70, s, 8) != 0)
        return 0;
    float sp;
    memcpy(&sp, s + 4, 4);   /* p+0x74 */
    if (!(sp >= 0.0f && sp <= 60.0f))
        return 0;
    return 1;
}

static uint64_t need_obj(void)
{
    uint64_t p = captured_obj();
    if (!valid_obj(p))
        return 0;
    return p;
}

/* ------------------------------------------------------------------ */
/* ELF info                                                            */
/* ------------------------------------------------------------------ */
static void parse_elf(void)
{
    g_have_elf = 0;
    g_extent = 0;
    g_exec_lo = g_exec_hi = 0;
    if (memcmp((const void *)g_base, "\x7F""ELF", 4) != 0) {
        final_printf("no ELF header at image base\n");
        return;
    }
    elf64_ehdr eh;
    memcpy(&eh, (const void *)g_base, sizeof(eh));
    if (eh.e_phoff == 0 || eh.e_phnum == 0 || eh.e_phnum > 512)
        return;
    uint64_t min_v = ~0ULL, max_end = 0;
    uint64_t x_lo = ~0ULL, x_hi = 0;
    for (int i = 0; i < eh.e_phnum; i++) {
        elf64_phdr ph;
        memcpy(&ph, (const void *)(g_base + eh.e_phoff + (uint64_t)i * eh.e_phentsize), sizeof(ph));
        if (ph.p_type != PT_LOAD || ph.p_memsz == 0)
            continue;
        if (ph.p_vaddr < min_v)
            min_v = ph.p_vaddr;
        if (ph.p_vaddr + ph.p_memsz > max_end)
            max_end = ph.p_vaddr + ph.p_memsz;
        if (ph.p_flags & PF_X) {
            if (ph.p_vaddr < x_lo)
                x_lo = ph.p_vaddr;
            if (ph.p_vaddr + ph.p_memsz > x_hi)
                x_hi = ph.p_vaddr + ph.p_memsz;
        }
    }
    if (min_v == ~0ULL || max_end <= min_v)
        return;
    /* image-relative offsets are relative to the FIRST load segment's vaddr,
     * which is what "module_base" points at. */
    uint64_t seg0_v = min_v;
    g_extent = max_end - seg0_v;
    if (x_lo != ~0ULL) {
        g_exec_lo = x_lo - seg0_v;
        g_exec_hi = x_hi - seg0_v;
    } else {
        g_exec_lo = 0;
        g_exec_hi = g_extent;
    }
    g_have_elf = 1;
    final_printf("elf: extent=0x%lx exec=[0x%lx,0x%lx)\n",
                 g_extent, g_exec_lo, g_exec_hi);
}

/* ------------------------------------------------------------------ */
/* init / shutdown                                                     */
/* ------------------------------------------------------------------ */
/* Kernel-mediated ELF probe: never faults, even on a bad address. */
static int k_is_elf(uint64_t addr)
{
    uint8_t m[4];
    if (!addr)
        return 0;
    if (mem_read(addr, m, 4) != 0)
        return 0;
    return memcmp(m, "\x7F""ELF", 4) == 0;
}

/* Resolve a trustworthy image base: prefer the caller's candidate
 * (proc_info.base_address), fall back to the module list (game_patch /
 * apollo-ps4 pattern: first module = eboot). Every candidate is verified
 * with a kernel read before anything dereferences it. */
static uint64_t find_base(uint64_t prefer)
{
    if (k_is_elf(prefer)) {
        final_printf("base candidate 0x%lx ok\n", prefer);
        return prefer;
    }
    final_printf("base candidate 0x%lx rejected, trying module list\n", prefer);

    OrbisKernelModule handles[256];
    size_t n = 0;
    if (sceKernelGetModuleList(handles, sizeof(handles), &n) != 0) {
        final_printf("sceKernelGetModuleList failed\n");
        return 0;
    }
    final_printf("numModules: %lu\n", (unsigned long)n);

    uint64_t first_elf = 0;
    for (size_t i = 0; i < n && i < 256; i++) {
        OrbisKernelModuleInfo mi;
        memset(&mi, 0, sizeof(mi));
        mi.size = sizeof(mi);
        if (sceKernelGetModuleInfo(handles[i], &mi) != 0)
            continue;
        uint64_t b = (uint64_t)(uintptr_t)mi.segmentInfo[0].address;
        final_printf("module[%d] %s base=0x%lx\n", (int)i, mi.name, b);
        if (strcmp(mi.name, "eboot.bin") == 0 && k_is_elf(b))
            return b;
        if (!first_elf && k_is_elf(b))
            first_elf = b;
    }
    if (first_elf) {
        final_printf("using first ELF module base 0x%lx\n", first_elf);
        return first_elf;
    }
    final_printf("no valid image base found\n");
    return 0;
}

int game_init(uint64_t module_base)
{
    g_hp_ok = g_super_ok = g_gold_ok = g_cave_ok = 0;
    g_gold_on = 0;
    g_site_hp = g_site_super = 0;
    g_cave = 0;
    g_loadout_n = 0;
    g_weapon_mode = -1;
    g_base = 0;
    memset(g_version, 0, sizeof(g_version));

    struct proc_info pi;
    if (sys_sdk_proc_info(&pi) == 0) {
        strncpy(g_version, pi.version, sizeof(g_version) - 1);
        final_printf("game: %s ver %s\n", pi.titleid, pi.version);
    }

    g_base = find_base(module_base);
    if (!g_base) {
        final_printf("game_init: no valid image base\n");
        return -1;
    }

    parse_elf();
    if (!g_have_elf) {
        /* no ELF header: still able to check known offsets (kernel reads),
         * but no pattern scan and no cave. */
        final_printf("game: no ELF info, static offsets only\n");
    }

    g_site_hp = locate_site(OFF_SITE_HP, ORIG_HP, 8);
    g_site_super = locate_site(OFF_SITE_SUPER, ORIG_SUPER, 5);
    g_hp_ok = g_site_hp != 0;
    g_super_ok = g_site_super != 0;
    final_printf("sites: hp=0x%lx super=0x%lx\n", g_site_hp, g_site_super);

    if (g_hp_ok && g_super_ok) {
        if (install_cave() == 0)
            g_cave_ok = 1;
    } else {
        final_printf("cave skipped (missing sites)\n");
    }

    /* gold: published patch, expect-gated, static offsets only */
    {
        uint8_t cur[16];
        int site_ok = img_read(OFF_SITE_GOLD, cur, 6) == 0 && memcmp(cur, ORIG_GOLD, 6) == 0;
        int cave_ok = img_read(OFF_CAVE_GOLD, cur, 16) == 0;
        if (cave_ok) {
            for (int i = 0; i < 16; i++)
                if (cur[i]) { cave_ok = 0; break; }
        }
        g_gold_ok = site_ok && cave_ok;
        final_printf("gold patch: %s (site=%d cave=%d)\n",
                     g_gold_ok ? "available" : "unavailable", site_ok, cave_ok);
    }

    return 0;
}

void game_shutdown(void)
{
    if (!g_base)
        return;
    /* restore sites */
    if (g_hp_ok && g_site_hp)
        img_write(g_site_hp, ORIG_HP, 8);
    if (g_super_ok && g_site_super)
        img_write(g_site_super, ORIG_SUPER, 5);
    if (g_cave) {
        uint8_t z[CAVE_NEED];
        memset(z, 0, sizeof(z));
        img_write(g_cave, z, CAVE_TOTAL);
        g_cave = 0;
    }
    if (g_gold_on)
        game_set_gold_inf(0);
    final_printf("game_shutdown done\n");
}

/* ------------------------------------------------------------------ */
/* status                                                              */
/* ------------------------------------------------------------------ */
void game_get_status(game_status_t *st)
{
    memset(st, 0, sizeof(*st));
    st->cave_ok = g_cave_ok;
    st->hp_site_ok = g_hp_ok;
    st->super_site_ok = g_super_ok;
    st->gold_ok = g_gold_ok;
    strncpy(st->version, g_version, sizeof(st->version) - 1);

    uint64_t p = captured_obj();
    st->obj_valid = valid_obj(p);

    if (g_loadout_n <= 0 && st->obj_valid)
        game_get_weapon(NULL, NULL); /* triggers discovery */

    st->loadout_found = g_loadout_n > 0;
    st->weapon_mode = g_weapon_mode;
    if (g_loadout_n > 0) {
        uint32_t raw = 0;
        mem_read(g_loadout[0] + 0x10, &raw, 4);
        st->weapon_raw = raw;
        if (g_weapon_mode == 1) {
            st->weapon_idx = -1;
            for (int i = 0; i < 5; i++)
                if (raw == WEAPON_HASH[i]) { st->weapon_idx = i; break; }
        } else {
            st->weapon_idx = (raw <= 4) ? (int)raw : -1;
        }
    } else {
        st->weapon_idx = -1;
    }
}

/* ------------------------------------------------------------------ */
/* features                                                            */
/* ------------------------------------------------------------------ */
int game_set_hearts(int hearts)
{
    if (hearts < 1) hearts = 1;
    if (hearts > 9) hearts = 9;
    uint64_t p = need_obj();
    if (!p)
        return -1;
    uint32_t v = (uint32_t)hearts;
    if (mem_write(p + 0x68, &v, 4) != 0)
        return -1;
    if (mem_write(p + 0x6C, &v, 4) != 0)
        return -1;
    return 0;
}

int game_full_heal(void)
{
    uint64_t p = need_obj();
    if (!p)
        return -1;
    uint8_t b[8];
    if (mem_read(p + 0x68, b, 8) != 0)
        return -1;
    uint32_t mx;
    memcpy(&mx, b, 4);
    return mem_write(p + 0x6C, b, 4) == 0 ? 0 : -1; /* cur = max (first 4 bytes) */
}

int game_set_god(int on)
{
    return set_flag(0, on);
}

int game_set_super_inf(int on)
{
    return set_flag(1, on);
}

int game_full_super(void)
{
    uint64_t p = need_obj();
    if (!p)
        return -1;
    float v = 50.0f;
    return mem_write(p + 0x74, &v, 4);
}

int game_set_gold_inf(int on)
{
    if (!g_gold_ok)
        return -1;
    uint8_t cur[16];
    if (on) {
        if (g_gold_on)
            return 0;
        if (img_read(OFF_SITE_GOLD, cur, 6) != 0 || memcmp(cur, ORIG_GOLD, 6) != 0)
            return -1;
        if (img_read(OFF_CAVE_GOLD, cur, 16) != 0)
            return -1;
        for (int i = 0; i < 16; i++)
            if (cur[i]) return -1;
        if (img_write(OFF_CAVE_GOLD, ON_GOLD_CAVE, 16) != 0)
            return -1;
        if (img_write(OFF_SITE_GOLD, ON_GOLD_SITE, 6) != 0) {
            uint8_t z[16];
            memset(z, 0, 16);
            img_write(OFF_CAVE_GOLD, z, 16);
            return -1;
        }
        g_gold_on = 1;
        return 0;
    } else {
        if (!g_gold_on)
            return 0;
        if (img_write(OFF_SITE_GOLD, ORIG_GOLD, 6) != 0)
            return -1;
        uint8_t z[16];
        memset(z, 0, 16);
        img_write(OFF_CAVE_GOLD, z, 16);
        g_gold_on = 0;
        return 0;
    }
}

/* ------------------------------------------------------------------ */
/* weapons: locate PlayerLoadout pointers on the stats object           */
/* ------------------------------------------------------------------ */
static int discover_loadout(void)
{
    g_loadout_n = 0;
    g_weapon_mode = -1;
    uint64_t p = captured_obj();
    if (!valid_obj(p))
        return -1;

    uint64_t simple[4];
    int n_simple = 0;

    for (uint64_t off = 0x10; off <= 0x140 && g_loadout_n < 4; off += 8) {
        uint64_t cand = 0;
        if (mem_read(p + off, &cand, 8) != 0)
            continue;
        if (cand < 0x10000ULL || cand > 0x7FFFFFFFFFFFULL || (cand & 7))
            continue;
        uint8_t w[8];
        if (mem_read(cand + 0x10, w, 8) != 0)
            continue;
        uint32_t w0, w1;
        memcpy(&w0, w, 4);
        memcpy(&w1, w + 4, 4);

        int hashed = 0;
        for (int i = 0; i < 5; i++)
            if (w0 == WEAPON_HASH[i]) { hashed = 1; break; }
        if (hashed) {
            /* secondaryWeapon must be a weapon hash or Weapon.None (int.Max) */
            int w1ok = (w1 == 0x7FFFFFFFu);
            for (int i = 0; i < 5 && !w1ok; i++)
                if (w1 == WEAPON_HASH[i]) w1ok = 1;
            if (!w1ok && !(w1 <= 4))
                continue; /* not a loadout-like pair */
            g_loadout[g_loadout_n++] = cand;
            g_weapon_mode = 1;
            continue;
        }
        if (w0 <= 4 && w1 <= 4 && n_simple < 4) {
            simple[n_simple++] = cand;
        }
    }

    if (g_loadout_n == 0 && n_simple > 0 && n_simple <= 2) {
        for (int i = 0; i < n_simple; i++)
            g_loadout[g_loadout_n++] = simple[i];
        g_weapon_mode = 0;
    } else if (g_loadout_n == 0 && n_simple > 2) {
        final_printf("loadout: %d ambiguous simple candidates, giving up\n", n_simple);
    }

    final_printf("loadout: %d candidate(s), mode %d\n", g_loadout_n, g_weapon_mode);
    return g_loadout_n > 0 ? 0 : -1;
}

int game_get_weapon(int *idx_out, uint32_t *raw_out)
{
    if (g_loadout_n <= 0) {
        if (discover_loadout() != 0) {
            if (idx_out) *idx_out = -1;
            if (raw_out) *raw_out = 0;
            return -1;
        }
    }
    uint32_t raw = 0;
    mem_read(g_loadout[0] + 0x10, &raw, 4);
    if (raw_out)
        *raw_out = raw;
    int idx = -1;
    if (g_weapon_mode == 1) {
        for (int i = 0; i < 5; i++)
            if (raw == WEAPON_HASH[i]) { idx = i; break; }
    } else if (raw <= 4) {
        idx = (int)raw;
    }
    if (idx_out)
        *idx_out = idx;
    return 0;
}

int game_set_weapon(int idx)
{
    if (idx < 0 || idx > 4)
        return -1;
    if (g_loadout_n <= 0 && discover_loadout() != 0)
        return -1;
    uint32_t val = (g_weapon_mode == 1) ? WEAPON_HASH[idx] : (uint32_t)idx;
    for (int i = 0; i < g_loadout_n; i++) {
        if (mem_write(g_loadout[i] + 0x10, &val, 4) != 0)
            return -1;
    }
    return 0;
}

const char *game_weapon_name(int idx)
{
    if (idx < 0 || idx > 4)
        return "?";
    return WEAPON_NAMES[idx];
}
