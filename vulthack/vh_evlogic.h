/* NetHack may be freely redistributed.  See license for details. */

#ifndef _vh_evlogic_h_
#define _vh_evlogic_h_

/*
 * What an input event means to each kind of window: which key does what
 * in a menu, which direction a click in the direction dialog stands for,
 * where a list scrolls to.  The event handlers in vh_ev_*.c ask here and
 * then do it: draw, open windows, talk to the game.
 *
 * Nothing here calls SDL or the game; windows are handled as data.  This
 * file is built into the game and also into the unit tests in tests/.
 */

#include <stddef.h>

#include "vh_types.h"
#include "vh_input.h"
#include "vh_wintree.h"
#include "vh_util.h"

/* The keys that work a menu and the ways of picking from one, as NetHack
 * has them (wintype.h); vh_ev_menu.c checks that they agree. */
#define VH_MENUKEY_FIRST_PAGE    '^'
#define VH_MENUKEY_LAST_PAGE     '|'
#define VH_MENUKEY_NEXT_PAGE     '>'
#define VH_MENUKEY_PREVIOUS_PAGE '<'
#define VH_MENUKEY_SELECT_ALL    '.'
#define VH_MENUKEY_UNSELECT_ALL  '-'
#define VH_MENUKEY_INVERT_ALL    '@'
#define VH_MENUKEY_SELECT_PAGE   ','
#define VH_MENUKEY_UNSELECT_PAGE '\\'
#define VH_MENUKEY_INVERT_PAGE   '~'
#define VH_MENUKEY_SEARCH        ':'

#define VH_PICK_ONE 1


/*
 * the main screen
 */

/* what a button of the toolbars does */
enum vh_toolbar_do {
    VH_TOOLBAR_NOTHING,
    VH_TOOLBAR_KEY,         /* hand a key to the game */
    VH_TOOLBAR_MAP,         /* show or hide the parchment map */
    VH_TOOLBAR_MESSAGES,    /* show the old messages */
    VH_TOOLBAR_IFOPTIONS    /* the interface's own options */
};

extern int vh_toolbar_button(int menu_id, int *key, int *answer);

/* what a key does on the main screen */
enum vh_level_do {
    VH_LEVEL_PASS,          /* convert it and hand it to the game */
    VH_LEVEL_MAP,
    VH_LEVEL_MACRO,
    VH_LEVEL_IFOPTIONS,
    VH_LEVEL_MESSAGES
};

extern int vh_level_key(const vh_keysym *keysym, int *macro);
extern int vh_macro_play(const char *macro, int rtype);

extern void vh_edge_scroll(int hotspot, int hover_ms, int *view_x, int *view_y,
                           int max_x, int max_y);
extern void vh_edge_hotspot_resize(struct window *hotspot, int map_w, int map_h);

extern point vh_parchment_to_map(point mouse, int abs_x, int abs_y,
                                 int symbol_w, int symbol_h, int map_w, int map_h);
extern int vh_minimap_to_map(point mouse, int abs_x, int abs_y, int scale,
                             int map_w, int map_h, point *mappos);


/*
 * dialogs
 */

extern struct window *vh_find_default_button(struct window *parent);
extern int vh_choices_key(struct window *dialog, const vh_keysym *keysym);
extern int vh_direction_from_click(int dx, int dy, int w, int h);

/* what a key does in the dialog that takes any key, with a count */
enum vh_anykey_do {
    VH_ANYKEY_NOTHING,
    VH_ANYKEY_COUNT,        /* the count has changed */
    VH_ANYKEY_ANSWER        /* *answer is the dialog's answer */
};

extern int vh_anykey_key(struct window *dialog, const vh_keysym *keysym,
                         int converted, int *count, int rtype, char *answer);

extern int vh_messagebox_key_closes(int sym);

/* what a key does in a text field */
enum vh_input_do {
    VH_INPUT_UNCHANGED,
    VH_INPUT_CHANGED,
    VH_INPUT_DONE,
    VH_INPUT_CANCEL
};

extern int vh_input_key(char *text, size_t size, const vh_keysym *keysym, int fits);

/* what a key does in a dropdown */
enum vh_dropdown_do {
    VH_DROPDOWN_IGNORE,     /* shift and the like: wait for the next key */
    VH_DROPDOWN_PICK,       /* *id is the entry's id */
    VH_DROPDOWN_CANCEL
};

extern int vh_dropdown_key(struct window *menu, const vh_keysym *keysym, int *id);


/*
 * menus and lists of items
 */

/* what a key does in a menu or in a list of items */
enum vh_menu_cmd {
    VH_MENU_NOTHING,
    VH_MENU_ACCEPT,
    VH_MENU_CLOSE,          /* space or escape */
    VH_MENU_LINE_UP,        /* in a list of items, one column back */
    VH_MENU_LINE_DOWN,
    VH_MENU_PAGE_UP,
    VH_MENU_PAGE_DOWN,
    VH_MENU_FIRST_PAGE,
    VH_MENU_LAST_PAGE,
    VH_MENU_SELECT_ALL,
    VH_MENU_UNSELECT_ALL,
    VH_MENU_INVERT_ALL,
    VH_MENU_SELECT_PAGE,
    VH_MENU_UNSELECT_PAGE,
    VH_MENU_INVERT_PAGE,
    VH_MENU_SEARCH,
    VH_MENU_COUNT_BACKSPACE,
    VH_MENU_DIGIT,          /* *key is the digit, for the count */
    VH_MENU_DETAILS,        /* swap the short texts and the long ones */
    VH_MENU_PICK            /* *key is the key of an entry */
};

extern int vh_menu_key(struct window *menu, const vh_keysym *keysym, int *key);
extern int vh_objwin_key(struct window *list, const vh_keysym *keysym, int *key);

extern int vh_menu_has_long_texts(struct window *menu);
extern void vh_menu_swap_texts(struct window *menu);

extern void vh_select_option(struct window *menu, struct window *target, int count);
extern int vh_select_many(struct window *menu, int item_type, int cmd);
extern struct window *vh_find_caption(struct window *menu, const char *text,
                                      int scrollable_only);
extern int vh_menu_search(struct window *menu, int answered, const char *text,
                          int scrollable_only, struct window **found);

/* where a click on a scrollbar landed */
enum vh_scrollbar_part {
    VH_SCROLLBAR_INDICATOR,
    VH_SCROLLBAR_UP,
    VH_SCROLLBAR_DOWN,
    VH_SCROLLBAR_JUMP       /* beside the indicator: *newpos is where to */
};

/* scroll positions run from 0 to this */
#define VH_SCROLLPOS_MAX 8192

extern int vh_scrollbar_click(int mouse_y, int top, int bottom, int indicator_h,
                              int scrollpos, int *newpos);

/* ways of saying where a menu is to scroll to */
enum vh_scrolltype {
    V_SCROLL_LINE_REL,
    V_SCROLL_PAGE_REL,
    V_SCROLL_PAGE_ABS,
    V_SCROLL_PIXEL_ABS
};

extern int vh_menu_scroll(struct window *win, int offset, int lineheight,
                          int scrolltype, int scrolldir);

/* lists of items */
extern void vh_objwin_scroll(struct window *win, int newpos, int left, int top);
extern int vh_objwin_column(struct window *list, struct window *item);
extern void vh_objwin_set_toggled(struct window *list, struct window *item);
extern void vh_objwin_select_range(struct window *list, struct window *target);
extern int vh_objwin_count_digit(struct window *list, int digit);
extern void vh_objwin_count_backspace(struct window *list);

/* what a key does in a list that is only shown: the inventory */
enum vh_inventory_do {
    VH_INVENTORY_NOTHING,
    VH_INVENTORY_LIST,      /* a key that works the list */
    VH_INVENTORY_CLOSE
};

extern int vh_inventory_key(const vh_keysym *keysym);

/* things to do with an item of the inventory */
enum invactions {
    V_INVACTION_APPLY = 1,
    V_INVACTION_DRINK,
    V_INVACTION_EAT,
    V_INVACTION_READ,
    V_INVACTION_ZAP,
    V_INVACTION_WEAR,
    V_INVACTION_PUT_ON,
    V_INVACTION_WIELD,
    V_INVACTION_REMOVE,
    V_INVACTION_DROP,
    V_INVACTION_NAME,
    V_INVACTION_COUNT
};

/* what the list of things to do depends on */
typedef struct {
    int worn;           /* worn or wielded */
    int is_potion, is_wand, is_ring, is_amulet, is_armor;
    int name_known;     /* its type is identified */
} vh_invitem;

extern int vh_invactions(const vh_invitem *item, int *actions);
extern const char *vh_invaction_label(int action);
extern int vh_invaction_key(int action);

#endif
