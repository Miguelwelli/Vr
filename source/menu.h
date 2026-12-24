#pragma once
#include <stdint.h>
#include <orbis/Pad.h>

/* item ids */
enum {
    MENU_HEARTS = 0,
    MENU_FULL_HP,
    MENU_GOD,
    MENU_SUPER_INF,
    MENU_FULL_SUPER,
    MENU_GOLD_INF,
    MENU_WEAPON,
    MENU_STATUS,
    MENU_COUNT
};

#define MENU_HEARTS_MIN 1
#define MENU_HEARTS_MAX 9

void menu_init(void);
void menu_shutdown(void);

/* call from the PadReadState/PadRead hooks (combo detection + input while
 * open). Returns 1 when the game must see an all-zero pad state. */
int menu_handle_buttons(const OrbisPadData *data);

/* suppress game input while the menu is open */
int menu_suppress(void);

int menu_is_open(void);
int menu_status_open(void);

void menu_on_select(void);          /* CROSS */
void menu_on_move(int dir);         /* LEFT/RIGHT: -1/+1 */
void menu_tick(void);               /* status refresh (notify fallback) */

int menu_get_sel(void);
int menu_get_hearts(void);
int menu_get_weapon_idx(void);
const char *menu_item_label(int idx);
