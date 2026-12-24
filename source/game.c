/* Cuphead game integration (CUSA20469 01.01, CUSA20499 01.04/01.05).
 *
 * Address model (same as GoldHEN game_patch / cheat repository):
 *   runtime_addr = module_base + image_relative_offset
 *
 * Robustness rules:
 *  - every direct read stays INSIDE a PT_LOAD segment (PS4 images have
 *    multi-GB holes between segments; linear scans across them fault);
 *  - everything else goes through sys_sdk_proc_rw (kernel, never faults);
 *  - sites are matched against known original bytes (expect-gate) and
 *    patched per detected cheat variant; unknown builds fail closed.
 *
 * Cheat bytes/offsets credit: GoldHEN/GoldHEN_Cheat_Repository
 * (01.01 by Saso, 01.04/01.05 by Celogamez).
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

/* ------------------------------------------------------------------ */
/* cheat variants                                                      */
/* ------------------------------------------------------------------ */

/* HP site: sub/cmov + mov [r14+cur], r12d  (8 bytes) */
struct hp_variant {
    uint64_t known;      /* image-relative known address (fast path)  */
    uint8_t orig[8];     /* original site bytes (expect-gate)         */
    uint8_t restore[8];  /* mov r12d,[r14+max]; mov [r14+cur],r12d    */
    int max_off, cur_off;
    const char *name;
};
static const struct hp_variant HP_VARS[] = {
    { 0x806D180BULL,
      { 0x44, 0x0F, 0x49, 0xE3, 0x45, 0x89, 0x66, 0x6C },
      { 0x45, 0x8B, 0x66, 0x68, 0x45, 0x89, 0x66, 0x6C },
      0x68, 0x6C, "01.01" },
    { 0x80931C8BULL,
      { 0x44, 0x0F, 0x49, 0xE3, 0x45, 0x89, 0x66, 0x74 },
      { 0x45, 0x8B, 0x66, 0x70, 0x45, 0x89, 0x66, 0x74 },
      0x70, 0x74, "01.05" },
};
#define HP_N ((int)(sizeof(HP_VARS) / sizeof(HP_VARS[0])))

/* Super site: vmovss [reg+field], xmm0 */
struct sup_variant {
    uint64_t known;
    uint8_t orig[8];
    int orig_len;
    int reg;             /* 0 = rax, 1 = rbx */
    uint8_t field;
    const char *name;
};
static const struct sup_variant SUP_VARS[] = {
    { 0x8073460CULL, { 0xC5, 0xFA, 0x11, 0x40, 0x74 }, 5, 0, 0x74, "01.01" },
    { 0x80A70CFCULL, { 0xC5, 0xFA, 0x11, 0x80, 0x98, 0x00, 0x00, 0x00 }, 8, 0, 0x98, "01.04" },
    { 0x809317F0ULL, { 0xC5, 0xFA, 0x11, 0x83, 0x98, 0x00, 0x00, 0x00 }, 8, 1, 0x98, "01.05" },
};
#define SUP_N ((int)(sizeof(SUP_VARS) / sizeof(SUP_VARS[0])))

/* Gold: static published patches (site -> jump to published cave) */
struct gold_variant {
    uint64_t site;
    uint8_t orig[10], on[10];
    int len;
    uint64_t cave;
    uint8_t cave_bytes[24];
    int cave_len;
    const char *name;
};
static const struct gold_variant GOLD_VARS[] = {
    { 0x806CEE94ULL,
      { 0x29, 0xC8, 0x41, 0x89, 0x46, 0x10 },
      { 0xE9, 0xE7, 0x4D, 0xEB, 0x80, 0x90 }, 6,
      0x1583C80ULL,
      { 0x29, 0xC8, 0xB8, 0x32, 0x00, 0x00, 0x00, 0x41, 0x89, 0x46, 0x10,
        0xE9, 0x0A, 0xB2, 0x14, 0x7F }, 16, "01.01" },
    { 0x80990D3AULL,
      { 0x29, 0xC8, 0x41, 0x89, 0x46, 0x10 },
      { 0xE9, 0xD1, 0xF1, 0x2C, 0xFF, 0x90 }, 6,
      0x7FC5FF10ULL,
      { 0x29, 0xC8, 0x41, 0xC6, 0x46, 0x10, 0x3C, 0xE9, 0x24, 0x0E, 0xD3, 0x00 },
      12, "01.04" },
    { 0x8056F72FULL,
      { 0x0F, 0x84, 0x97, 0x03, 0x00, 0x00, 0x48, 0x63, 0x58, 0x10 },
      { 0xE9, 0xAC, 0x81, 0x01, 0x81, 0x90, 0x90, 0x90, 0x90, 0x90 }, 10,
      0x15878E0ULL,
      { 0x0F, 0x84, 0xE0, 0x81, 0xFE, 0x7E, 0xC7, 0x40, 0x10, 0x3C, 0x00, 0x00,
        0x00, 0x48, 0x63, 0x58, 0x10, 0xE9, 0x43, 0x7E, 0xFE, 0x7E }, 22, "01.05" },
};
#define GOLD_N ((int)(sizeof(GOLD_VARS) / sizeof(GOLD_VARS[0])))

/* regions used by the published cheats - never place our cave over them */
static const uint64_t FORBIDDEN_CAVES[] = {
    /* 01.01 */
    0x1583AA0ULL, 0x1583B00ULL, 0x1583C10ULL, 0x1583C80ULL,
    /* 01.04 */
    0x7FC5FE80ULL, 0x7FC5FEB0ULL, 0x7FC5FF10ULL, 0x7FC5FF50ULL,
    /* 01.05 */
    0x1587770ULL, 0x15878E0ULL, 0x1587A50ULL, 0x1587DB0ULL,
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

/* cave layout (fixed slots; only present variants get code):
 *   +0  : uint64 captured player object
 *   +8  : uint8  flags (bit0 = god, bit1 = infinite super)
 *   +16 : HP code      (39 bytes, orig always 8)
 *   +55 : super code   (35 + orig_len bytes: 40 or 43)
 *   total <= 98 bytes, we require a 128-byte zero run
 */
#define CAVE_DATA   0ULL
#define CAVE_HP     16ULL
#define HP_LEN      39ULL
#define CAVE_SUPER  (CAVE_HP + HP_LEN)   /* 55 */
#define SUP_MAX_LEN 43ULL
#define CAVE_TOTAL  (CAVE_SUPER + SUP_MAX_LEN) /* 98 */
#define CAVE_NEED   128ULL

/* ------------------------------------------------------------------ */
/* state                                                               */
/* ------------------------------------------------------------------ */
static uint64_t g_base;             /* runtime image base                */
static uint64_t g_extent;           /* image extent from ELF phdrs       */
static int      g_have_elf;
static struct {
    uint64_t lo, hi;                /* image-relative PT_LOAD range      */
    uint32_t flags;
} g_segs[16];
static int g_nseg;

static int      g_hp_idx = -1;      /* detected HP variant (-1 = none)   */
static int      g_sup_idx = -1;     /* detected super variant            */
static uint64_t g_site_hp, g_site_super;
static int      g_hp_ok, g_super_ok, g_gold_ok, g_cave_ok;
static int      g_gold_idx = -1;    /* detected gold variant             */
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

/* image-relative address inside a known PT_LOAD segment? */
static int in_seg(uint64_t imgrel, uint64_t n)
{
    for (int i = 0; i < g_nseg; i++)
        if (imgrel >= g_segs[i].lo && imgrel + n <= g_segs[i].hi)
            return 1;
    return 0;
}

/* Read inside the game image: direct only inside a mapped segment,
 * kernel read otherwise (holes, no-ELF case) - never faults. */
static int img_read(uint64_t imgrel, void *buf, uint64_t n)
{
    if (!g_base)
        return -1;
    if (g_have_elf && in_seg(imgrel, n)) {
        memcpy(buf, (const void *)(g_base + imgrel), (size_t)n);
        return 0;
    }
    return mem_read(g_base + imgrel, buf, n);
}

static int img_write(uint64_t imgrel, const void *buf, uint64_t n)
{
    if (!g_base)
        return -1;
    return mem_write(g_base + imgrel, buf, n);
}

/* ------------------------------------------------------------------ */
/* scanning (always within a single segment)                           */
/* ------------------------------------------------------------------ */
static uint64_t find_bytes(uint64_t lo, uint64_t hi, const uint8_t *pat, uint64_t n)
{
    if (!g_base || hi < lo || lo + n > hi)
        return 0;
    const uint8_t *hay = (const uint8_t *)(g_base + lo);
    uint64_t end = hi - n;
    for (uint64_t i = lo; i <= end; i++) {
        if (hay[i - lo] == pat[0] && memcmp(hay + (i - lo), pat, (size_t)n) == 0)
            return i;
    }
    return 0;
}

/* Find orig bytes: known offset first (kernel check), then per-segment
 * scan (exec segments first). Never walks across segment holes. */
static int find_site(const uint8_t *orig, uint64_t n, uint64_t known, uint64_t *out)
{
    if (known) {
        uint8_t cur[16];
        if (mem_read(g_base + known, cur, n) == 0 && memcmp(cur, orig, (size_t)n) == 0) {
            *out = known;
            return 1;
        }
    }
    if (!g_have_elf)
        return 0;
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < g_nseg; i++) {
            if (pass == 0 && !(g_segs[i].flags & PF_X))
                continue;
            uint64_t hit = find_bytes(g_segs[i].lo, g_segs[i].hi, orig, n);
            if (hit) {
                *out = hit;
                return 1;
            }
        }
    }
    return 0;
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

/* CAVE_NEED consecutive zero bytes inside one executable segment */
static uint64_t find_cave(void)
{
    if (!g_have_elf)
        return 0;
    for (int s = 0; s < g_nseg; s++) {
        if (!(g_segs[s].flags & PF_X))
            continue;
        uint64_t run = 0;
        for (uint64_t a = g_segs[s].lo; a < g_segs[s].hi; a++) {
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
    }
    return 0;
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

static int rip_ok(uint64_t target, uint64_t end)
{
    int64_t d = (int64_t)target - (int64_t)end;
    return d >= -0x80000000LL && d <= 0x7FFFFFFFLL;
}

static void build_cave(uint8_t *out, uint64_t D,
                       const struct hp_variant *hp,
                       const struct sup_variant *sup,
                       uint64_t site_hp, uint64_t site_sup)
{
    memset(out, 0, CAVE_NEED);

    /* ---- HP code @ +16 (39 bytes) ---- */
    if (hp) {
        uint8_t *b = out + CAVE_HP;
        /* mov qword [rip+rel], r14 -> D+CAVE_DATA+0, instr ends at +7 */
        b[0] = 0x4C; b[1] = 0x89; b[2] = 0x3D;
        put_i32(b + 3, rip(D + CAVE_DATA + 0, D + CAVE_HP + 7));
        /* test byte [rip+rel], 1 -> flags, ends at +14 */
        b[7] = 0xF6; b[8] = 0x05;
        put_i32(b + 9, rip(D + CAVE_DATA + 8, D + CAVE_HP + 14));
        b[13] = 0x01;
        /* jnz restore (restore @ 29, next = 16) */
        b[14] = 0x75; b[15] = 0x0D;
        /* original damage instructions */
        memcpy(b + 16, hp->orig, 8);
        /* jmp site+8, instr ends at 29 */
        b[24] = 0xE9;
        put_i32(b + 25, rip(site_hp + 8, D + CAVE_HP + 29));
        /* restore: mov r12d,[r14+max]; mov [r14+cur],r12d */
        memcpy(b + 29, hp->restore, 8);
        /* jmp back to +24 (next = 39) : 24 - 39 = -15 */
        b[37] = 0xEB; b[38] = (uint8_t)(int8_t)-15;
    }

    /* ---- super code @ +55 (35 + orig_len bytes) ---- */
    if (sup) {
        uint8_t *b = out + CAVE_SUPER;
        int L = sup->orig_len;
        uint8_t modrm = sup->reg ? 0x43 : 0x40;      /* [reg+disp8]  */
        uint8_t ripreg = sup->reg ? 0x1D : 0x05;     /* mov [rip],reg */
        int force = 16 + L + 5;

        /* mov qword [rip+rel], reg -> D+CAVE_DATA+0, ends at +7 */
        b[0] = 0x48; b[1] = 0x89; b[2] = ripreg;
        put_i32(b + 3, rip(D + CAVE_DATA + 0, D + CAVE_SUPER + 7));
        /* test byte [rip+rel], 2 -> flags, ends at +14 */
        b[7] = 0xF6; b[8] = 0x05;
        put_i32(b + 9, rip(D + CAVE_DATA + 8, D + CAVE_SUPER + 14));
        b[13] = 0x02;
        /* jnz force (next = 16) */
        b[14] = 0x75; b[15] = (uint8_t)(force - 16);
        /* original store */
        memcpy(b + 16, sup->orig, (size_t)L);
        /* jmp site+L, instr ends at force */
        b[16 + L] = 0xE9;
        put_i32(b + 17 + L, rip(site_sup + (uint64_t)L, D + CAVE_SUPER + (uint64_t)force));
        /* force: mov dword [reg+field], 50.0f (0x42480000) */
        b[force] = 0xC7; b[force + 1] = modrm; b[force + 2] = sup->field;
        b[force + 3] = 0x00; b[force + 4] = 0x00; b[force + 5] = 0x48; b[force + 6] = 0x42;
        /* movss xmm0, [reg+field] (keep xmm0 in sync) */
        b[force + 7] = 0xC5; b[force + 8] = 0xFA; b[force + 9] = 0x10;
        b[force + 10] = modrm; b[force + 11] = sup->field;
        /* jmp back to 16+L (next = force+14) : (16+L) - (force+14) = -19 */
        b[force + 12] = 0xEB; b[force + 13] = (uint8_t)(int8_t)-19;
    }
}

static int install_cave(void)
{
    const struct hp_variant *hp = (g_hp_idx >= 0) ? &HP_VARS[g_hp_idx] : 0;
    const struct sup_variant *sup = (g_sup_idx >= 0) ? &SUP_VARS[g_sup_idx] : 0;
    if (!hp && !sup)
        return -1;

    uint8_t buf[CAVE_NEED];
    g_cave = find_cave();
    if (!g_cave) {
        final_printf("cave: no zero run found\n");
        return -1;
    }

    /* verify every rip-relative displacement fits in 32 bits */
    if (!rip_ok(g_cave + CAVE_DATA + 0, g_cave + CAVE_HP + 7) ||
        !rip_ok(g_cave + CAVE_DATA + 8, g_cave + CAVE_HP + 14) ||
        (hp && !rip_ok(g_site_hp + 8, g_cave + CAVE_HP + 29)) ||
        !rip_ok(g_cave + CAVE_DATA + 0, g_cave + CAVE_SUPER + 7) ||
        !rip_ok(g_cave + CAVE_DATA + 8, g_cave + CAVE_SUPER + 14) ||
        (sup && !rip_ok(g_site_super + (uint64_t)sup->orig_len,
                        g_cave + CAVE_SUPER + 16 + (uint64_t)sup->orig_len + 5))) {
        final_printf("cave: displacement out of range\n");
        g_cave = 0;
        return -1;
    }

    build_cave(buf, g_cave, hp, sup, g_site_hp, g_site_super);

    uint64_t used = hp || sup ? (CAVE_SUPER + (sup ? (35ULL + (uint64_t)sup->orig_len) : 0ULL)) : 0;
    if (!hp)
        used = CAVE_SUPER; /* super slot only */
    if (img_write(g_cave, buf, used) != 0) {
        final_printf("cave: write failed\n");
        g_cave = 0;
        return -1;
    }

    /* the cave stores to its own data block at runtime: page must be RWX */
    {
        uint64_t start = (g_base + g_cave) & ~0xFFFULL;
        uint64_t end = (g_base + g_cave + used + 0xFFFULL) & ~0xFFFULL;
        if (sceKernelMprotect((const void *)start, (size_t)(end - start),
                              VM_PROT_ALL) != 0) {
            final_printf("cave: mprotect failed, rolling back\n");
            uint8_t z[CAVE_NEED];
            memset(z, 0, sizeof(z));
            img_write(g_cave, z, used);
            g_cave = 0;
            return -1;
        }
    }

    if (hp) {
        uint8_t patch[8];
        memset(patch, 0x90, sizeof(patch));
        patch[0] = 0xE9;
        put_i32(patch + 1, rip(g_cave + CAVE_HP, g_site_hp + 5));
        if (img_write(g_site_hp, patch, 8) != 0) {
            final_printf("cave: hp site patch failed\n");
            return -1;
        }
    }
    if (sup) {
        uint8_t patch[10];
        int L = sup->orig_len;
        memset(patch, 0x90, sizeof(patch));
        patch[0] = 0xE9;
        put_i32(patch + 1, rip(g_cave + CAVE_SUPER, g_site_super + 5));
        if (img_write(g_site_super, patch, (uint64_t)L) != 0) {
            final_printf("cave: super site patch failed\n");
            return -1;
        }
    }

    final_printf("cave installed at 0x%lx (hp=%s super=%s)\n", g_cave,
                 hp ? hp->name : "off", sup ? sup->name : "off");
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

/* PlayerStatsManager sanity using the fields of the DETECTED variants:
 * hp: maxHP 1..9, curHP <= max+4; super: f32 within 0..60.
 * At least one check must be available, else fail closed. */
static int valid_obj(uint64_t p)
{
    if (!p || (p & 7))
        return 0;
    int checks = 0;

    if (g_hp_idx >= 0) {
        const struct hp_variant *hp = &HP_VARS[g_hp_idx];
        uint8_t b[8];
        if (mem_read(p + (uint64_t)hp->max_off, b, 8) != 0)
            return 0;
        uint32_t mx, cu;
        memcpy(&mx, b, 4);
        memcpy(&cu, b + 4, 4);
        if (mx < 1 || mx > 9)
            return 0;
        if (cu > 9 || cu > mx + 4)
            return 0;
        checks++;
    }

    if (g_sup_idx >= 0) {
        const struct sup_variant *sv = &SUP_VARS[g_sup_idx];
        uint8_t s[8];
        if (mem_read(p + sv->field, s, 8) != 0)
            return 0;
        float sp;
        memcpy(&sp, s, 4);
        if (!(sp >= 0.0f && sp <= 60.0f))
            return 0;
        checks++;
    }

    return checks > 0;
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
    g_nseg = 0;
    if (memcmp((const void *)g_base, "\x7F""ELF", 4) != 0) {
        final_printf("no ELF header at image base\n");
        return;
    }
    elf64_ehdr eh;
    memcpy(&eh, (const void *)g_base, sizeof(eh));
    if (eh.e_phoff == 0 || eh.e_phnum == 0 || eh.e_phnum > 512)
        return;
    uint64_t min_v = ~0ULL, max_end = 0;
    for (int i = 0; i < eh.e_phnum && g_nseg < 16; i++) {
        elf64_phdr ph;
        memcpy(&ph, (const void *)(g_base + eh.e_phoff + (uint64_t)i * eh.e_phentsize), sizeof(ph));
        if (ph.p_type != PT_LOAD || ph.p_memsz == 0)
            continue;
        if (ph.p_vaddr < min_v)
            min_v = ph.p_vaddr;
        if (ph.p_vaddr + ph.p_memsz > max_end)
            max_end = ph.p_vaddr + ph.p_memsz;
        g_segs[g_nseg].lo = ph.p_vaddr;
        g_segs[g_nseg].hi = ph.p_vaddr + ph.p_memsz;
        g_segs[g_nseg].flags = ph.p_flags;
        g_nseg++;
    }
    if (min_v == ~0ULL || max_end <= min_v)
        return;
    /* image-relative offsets are relative to the FIRST load segment's vaddr */
    for (int i = 0; i < g_nseg; i++) {
        g_segs[i].lo -= min_v;
        g_segs[i].hi -= min_v;
    }
    g_extent = max_end - min_v;
    g_have_elf = 1;
    final_printf("elf: extent=0x%lx segments=%d\n", g_extent, g_nseg);
    for (int i = 0; i < g_nseg; i++)
        final_printf("  seg[%d] 0x%lx-0x%lx flags=%x\n", i,
                     g_segs[i].lo, g_segs[i].hi, g_segs[i].flags);
}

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

/* Resolve a trustworthy image base (proc_info first, module list fallback,
 * every candidate verified with a kernel read). */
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

/* ------------------------------------------------------------------ */
/* init / shutdown                                                     */
/* ------------------------------------------------------------------ */
int game_init(uint64_t module_base)
{
    g_hp_idx = g_sup_idx = g_gold_idx = -1;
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

    /* HP site: first variant whose original bytes are found */
    for (int i = 0; i < HP_N; i++) {
        uint64_t site = 0;
        if (find_site(HP_VARS[i].orig, 8, HP_VARS[i].known, &site)) {
            g_hp_idx = i;
            g_site_hp = site;
            g_hp_ok = 1;
            final_printf("hp site: variant %s @0x%lx\n", HP_VARS[i].name, site);
            break;
        }
    }
    if (!g_hp_ok)
        final_printf("hp site: not found (HP features off)\n");

    /* super site */
    for (int i = 0; i < SUP_N; i++) {
        uint64_t site = 0;
        if (find_site(SUP_VARS[i].orig, (uint64_t)SUP_VARS[i].orig_len,
                      SUP_VARS[i].known, &site)) {
            g_sup_idx = i;
            g_site_super = site;
            g_super_ok = 1;
            final_printf("super site: variant %s @0x%lx\n", SUP_VARS[i].name, site);
            break;
        }
    }
    if (!g_super_ok)
        final_printf("super site: not found (super features off)\n");

    if (g_hp_ok || g_super_ok) {
        if (install_cave() == 0)
            g_cave_ok = 1;
    } else {
        final_printf("cave skipped (no sites)\n");
    }

    /* gold: published patches, expect-gated, static offsets only */
    for (int i = 0; i < GOLD_N; i++) {
        const struct gold_variant *g = &GOLD_VARS[i];
        uint8_t cur[24];
        int site_ok = img_read(g->site, cur, (uint64_t)g->len) == 0 &&
                      memcmp(cur, g->orig, (size_t)g->len) == 0;
        int cave_ok = img_read(g->cave, cur, (uint64_t)g->cave_len) == 0;
        if (cave_ok) {
            for (int j = 0; j < g->cave_len; j++)
                if (cur[j]) { cave_ok = 0; break; }
        }
        if (site_ok && cave_ok) {
            g_gold_idx = i;
            g_gold_ok = 1;
            final_printf("gold patch: variant %s ready\n", g->name);
            break;
        }
    }
    if (!g_gold_ok)
        final_printf("gold patch: no variant matches this build\n");

    return 0;
}

void game_shutdown(void)
{
    if (!g_base)
        return;
    /* restore sites */
    if (g_hp_ok && g_site_hp)
        img_write(g_site_hp, HP_VARS[g_hp_idx].orig, 8);
    if (g_super_ok && g_site_super)
        img_write(g_site_super, SUP_VARS[g_sup_idx].orig,
                  (uint64_t)SUP_VARS[g_sup_idx].orig_len);
    if (g_cave) {
        uint8_t z[CAVE_NEED];
        memset(z, 0, sizeof(z));
        img_write(g_cave, z, CAVE_NEED);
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
    st->hp_var = g_hp_idx;
    st->sup_var = g_sup_idx;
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
    if (g_hp_idx < 0)
        return -1;
    if (hearts < 1) hearts = 1;
    if (hearts > 9) hearts = 9;
    uint64_t p = need_obj();
    if (!p)
        return -1;
    const struct hp_variant *hp = &HP_VARS[g_hp_idx];
    uint32_t v = (uint32_t)hearts;
    if (mem_write(p + (uint64_t)hp->max_off, &v, 4) != 0)
        return -1;
    if (mem_write(p + (uint64_t)hp->cur_off, &v, 4) != 0)
        return -1;
    return 0;
}

int game_full_heal(void)
{
    if (g_hp_idx < 0)
        return -1;
    uint64_t p = need_obj();
    if (!p)
        return -1;
    const struct hp_variant *hp = &HP_VARS[g_hp_idx];
    uint32_t mx = 0;
    if (mem_read(p + (uint64_t)hp->max_off, &mx, 4) != 0)
        return -1;
    return mem_write(p + (uint64_t)hp->cur_off, &mx, 4);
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
    if (g_sup_idx < 0)
        return -1;
    uint64_t p = need_obj();
    if (!p)
        return -1;
    float v = 50.0f;
    return mem_write(p + SUP_VARS[g_sup_idx].field, &v, 4);
}

int game_set_gold_inf(int on)
{
    if (!g_gold_ok || g_gold_idx < 0)
        return -1;
    const struct gold_variant *g = &GOLD_VARS[g_gold_idx];
    uint8_t cur[24];

    if (on) {
        if (g_gold_on)
            return 0;
        if (img_read(g->site, cur, (uint64_t)g->len) != 0 ||
            memcmp(cur, g->orig, (size_t)g->len) != 0)
            return -1;
        if (img_read(g->cave, cur, (uint64_t)g->cave_len) != 0)
            return -1;
        for (int j = 0; j < g->cave_len; j++)
            if (cur[j])
                return -1;
        if (img_write(g->cave, g->cave_bytes, (uint64_t)g->cave_len) != 0)
            return -1;
        if (img_write(g->site, g->on, (uint64_t)g->len) != 0) {
            uint8_t z[24];
            memset(z, 0, sizeof(z));
            img_write(g->cave, z, (uint64_t)g->cave_len);
            return -1;
        }
        g_gold_on = 1;
        return 0;
    } else {
        if (!g_gold_on)
            return 0;
        if (img_write(g->site, g->orig, (uint64_t)g->len) != 0)
            return -1;
        uint8_t z[24];
        memset(z, 0, sizeof(z));
        img_write(g->cave, z, (uint64_t)g->cave_len);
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
