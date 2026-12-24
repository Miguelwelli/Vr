#include "menu.h"
#include "game.h"
#include "draw.h"
#include <plugin_common.h>

static int s_open;
static int s_status;
static int s_sel;

static int s_hearts = 3;            /* current target hearts 1..9 */
static int s_god, s_super_inf, s_gold;
static int s_weapon = 0;
static uint64_t s_last_status_ms;
static int s_prev_combo;

static const char *s_items[MENU_COUNT] = {
    "VIDAS +1",
    "VIDA CHEIA",
    "GOD MODE",
    "SUPER INFINITO",
    "SUPER CHEIO",
    "OURO INFINITO",
    "ARMA",
    "STATUS"
};

void menu_init(void)
{
    s_open = 0;
    s_status = 0;
    s_sel = 0;
    s_hearts = 3;
    s_god = s_super_inf = s_gold = 0;
    s_weapon = 0;
    s_last_status_ms = 0;
    s_prev_combo = 0;
}

void menu_shutdown(void)
{
    s_open = 0;
    s_status = 0;
}

int menu_is_open(void)     { return s_open; }
int menu_status_open(void) { return s_status; }
int menu_get_sel(void)     { return s_sel; }
int menu_get_hearts(void)  { return s_hearts; }
int menu_get_weapon_idx(void) { return s_weapon; }

const char *menu_item_label(int idx)
{
    if (idx < 0 || idx >= MENU_COUNT)
        return "";
    return s_items[idx];
}

static int combo_pressed(const OrbisPadData *d)
{
    return (d->buttons & ORBIS_PAD_BUTTON_L3) && (d->buttons & ORBIS_PAD_BUTTON_R3);
}

void menu_open(void)
{
    s_open = 1;
    final_printf("menu OPEN (overlay=%d)\n", draw_available());
    NotifyStatic(TEX_ICON_SYSTEM, "CUPHEAD MOD: menu aberto (L3+R3 fecha)");
    if (!draw_available())
        NotifyStatic(TEX_ICON_SYSTEM, "Overlay indisponivel - use notificacoes");
}

void menu_close(void)
{
    s_open = 0;
    s_status = 0;
    final_printf("menu CLOSE\n");
}

int menu_suppress(void)
{
    return s_open;
}

int menu_handle_buttons(const OrbisPadData *d)
{
    /* combo toggles the menu (edge-detected) */
    int combo = combo_pressed(d);
    int edge = combo && !s_prev_combo;
    s_prev_combo = combo;
    if (edge) {
        if (s_open)
            menu_close();
        else
            menu_open();
        return s_open;
    }

    if (!s_open)
        return 0;

    /* selection movement */
    if (d->buttons & ORBIS_PAD_BUTTON_DOWN) {
        s_sel = (s_sel + 1) % MENU_COUNT;
        NotifyStatic(TEX_ICON_SYSTEM, s_items[s_sel]);
        return 1;
    }
    if (d->buttons & ORBIS_PAD_BUTTON_UP) {
        s_sel = (s_sel + MENU_COUNT - 1) % MENU_COUNT;
        NotifyStatic(TEX_ICON_SYSTEM, s_items[s_sel]);
        return 1;
    }

    /* value movement (hearts / weapon) */
    if (d->buttons & ORBIS_PAD_BUTTON_RIGHT) {
        menu_on_move(+1);
        return 1;
    }
    if (d->buttons & ORBIS_PAD_BUTTON_LEFT) {
        menu_on_move(-1);
        return 1;
    }

    /* select / toggle */
    if (d->buttons & ORBIS_PAD_BUTTON_CROSS) {
        menu_on_select();
        return 1;
    }
    return 1;
}

void menu_on_move(int dir)
{
    if (s_sel == MENU_HEARTS) {
        s_hearts += dir;
        if (s_hearts < MENU_HEARTS_MIN) s_hearts = MENU_HEARTS_MIN;
        if (s_hearts > MENU_HEARTS_MAX) s_hearts = MENU_HEARTS_MAX;
        char msg[48];
        snprintf(msg, sizeof(msg), "VIDAS: %d  (aperte X para aplicar)", s_hearts);
        NotifyStatic(TEX_ICON_SYSTEM, msg);
        if (game_set_hearts(s_hearts) != 0)
            NotifyStatic(TEX_ICON_SYSTEM, "VIDAS: jogo nao localizado");
        return;
    }
    if (s_sel == MENU_WEAPON) {
        s_weapon = (s_weapon + dir + 5) % 5;
        char msg[48];
        snprintf(msg, sizeof(msg), "ARMA: %s", game_weapon_name(s_weapon));
        NotifyStatic(TEX_ICON_SYSTEM, msg);
        if (game_set_weapon(s_weapon) != 0)
            NotifyStatic(TEX_ICON_SYSTEM, "ARMA: loadout nao encontrado");
        return;
    }
    NotifyStatic(TEX_ICON_SYSTEM, s_items[s_sel]);
}

void menu_on_select(void)
{
    int ok;
    char msg[64];

    switch (s_sel) {
    case MENU_HEARTS:
        ok = game_set_hearts(s_hearts);
        snprintf(msg, sizeof(msg), ok == 0 ? "VIDAS: %d aplicadas" : "VIDAS: indisponivel",
                     s_hearts);
        NotifyStatic(TEX_ICON_SYSTEM, msg);
        break;
    case MENU_FULL_HP:
        ok = game_full_heal();
        NotifyStatic(TEX_ICON_SYSTEM, ok == 0 ? "VIDA CHEIA: ok" : "VIDA CHEIA: indisponivel");
        break;
    case MENU_GOD:
        s_god = !s_god;
        ok = game_set_god(s_god);
        if (ok != 0) s_god = 0;
        NotifyStatic(TEX_ICON_SYSTEM,
                     s_god ? "GOD: ligado (dano zerado)"
                           : (ok == 0 ? "GOD: desligado" : "GOD: indisponivel"));
        break;
    case MENU_SUPER_INF:
        s_super_inf = !s_super_inf;
        ok = game_set_super_inf(s_super_inf);
        if (ok != 0) s_super_inf = 0;
        NotifyStatic(TEX_ICON_SYSTEM,
                     s_super_inf ? "SUPER INFINITO: ligado"
                                 : (ok == 0 ? "SUPER INFINITO: desligado"
                                            : "SUPER INFINITO: indisponivel"));
        break;
    case MENU_FULL_SUPER:
        ok = game_full_super();
        NotifyStatic(TEX_ICON_SYSTEM, ok == 0 ? "SUPER CHEIO: ok" : "SUPER CHEIO: indisponivel");
        break;
    case MENU_GOLD_INF:
        s_gold = !s_gold;
        ok = game_set_gold_inf(s_gold);
        if (ok != 0) s_gold = 0;
        NotifyStatic(TEX_ICON_SYSTEM,
                     s_gold ? "OURO INFINITO: ligado"
                            : (ok == 0 ? "OURO INFINITO: desligado"
                                       : "OURO INFINITO: indisponivel"));
        break;
    case MENU_WEAPON:
        ok = game_set_weapon(s_weapon);
        snprintf(msg, sizeof(msg), ok == 0 ? "ARMA: %s equipada" : "ARMA: loadout nao encontrado",
                     game_weapon_name(s_weapon));
        NotifyStatic(TEX_ICON_SYSTEM, msg);
        break;
    case MENU_STATUS:
        s_status = !s_status;
        s_last_status_ms = 0; /* refresh immediately */
        if (!s_status)
            NotifyStatic(TEX_ICON_SYSTEM, "STATUS: fechado");
        break;
    default:
        break;
    }
}

void menu_tick(void)
{
    if (!s_open || !s_status)
        return;
    uint64_t now = get_time_ms();
    if (draw_available())
        return; /* rendered by the flip hook */
    /* notification fallback: refresh every 1.5 s */
    if (s_last_status_ms && now - s_last_status_ms < 1500)
        return;
    s_last_status_ms = now;
    game_status_t st;
    game_get_status(&st);
    char msg[160];
    snprintf(msg, sizeof(msg),
                 "VER %s | cave:%s hp:%s sup:%s ouro:%s obj:%s load:%s arma:%s",
                 st.version[0] ? st.version : "?",
                 st.cave_ok ? "OK" : "off", st.hp_site_ok ? "OK" : "off",
                 st.super_site_ok ? "OK" : "off", st.gold_ok ? "OK" : "off",
                 st.obj_valid ? "OK" : "off", st.loadout_found ? "OK" : "off",
                 st.weapon_idx >= 0 ? game_weapon_name(st.weapon_idx) : "?");
    NotifyStatic(TEX_ICON_SYSTEM, msg);
}
