/* Cuphead game integration: pattern scan, code caves, feature toggles. */
#pragma once

#include <stdint.h>

/* Initialize against the game image: locate hook sites, carve cave, install hooks.
 * Returns 0 on success (partial success possible - individual features may be off). */
int game_init(uint64_t module_base);

/* Restore every patch we installed (called on plugin unload). */
void game_shutdown(void);

/* --- status shown in the menu ---------------------------------------- */
typedef struct game_status {
    int cave_ok;      /* capture/god/super cave installed      */
    int hp_site_ok;   /* damage site located                   */
    int super_site_ok;/* super store site located              */
    int gold_ok;      /* gold patch available                  */
    int obj_valid;    /* player object captured & sane         */
    int loadout_found;/* weapon loadout pointer found          */
    int hp_var;       /* detected HP cheat variant (-1 none)   */
    int sup_var;      /* detected super cheat variant (-1 none)*/
    int weapon_mode;  /* 0 = simple(0..4), 1 = hashed enum     */
    uint32_t weapon_raw; /* current raw weapon value           */
    int weapon_idx;   /* current weapon index (-1 unknown)     */
    char version[8];  /* game version string                   */
} game_status_t;

void game_get_status(game_status_t *st);

/* --- features (all fail-closed: return -1 when not available) --------- */
int game_set_hearts(int hearts);   /* write maxHP + curHP (1..9)      */
int game_full_heal(void);          /* curHP = maxHP                   */
int game_set_god(int on);          /* invincibility flag in cave      */
int game_set_super_inf(int on);    /* infinite super flag in cave     */
int game_full_super(void);         /* super = 50.0                    */
int game_set_gold_inf(int on);     /* expect-gated static patch       */
int game_set_weapon(int idx);      /* idx 0..4 -> loadout weapon      */
int game_get_weapon(int *idx_out, uint32_t *raw_out);

const char *game_weapon_name(int idx);
