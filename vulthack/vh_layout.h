/* NetHack may be freely redistributed.  See license for details. */

#ifndef _vh_layout_h_
#define _vh_layout_h_

/*
 * Where the parts of a menu, a dialog or a context menu go, and how large
 * the window is.  This needs neither SDL nor the game: the widths of the
 * texts, the sizes of the window's decorations and the way to make and
 * remove a child window are handed in (vh_layout_env), by vh_win.c for the
 * game and by tests/test_layout.c with fixed numbers.
 */

#include "vh_types.h"
#include "vh_wintree.h"

/* space kept free around a menu that is as large as the screen allows */
#define V_MENU_MARGIN  20
/* space between the columns of a menu that is too long for a single one */
#define V_MENU_COLUMN_GAP  24

/* a menu's entries can have up to this many parts, separated by tabs,
 * which are lined up in columns */
#define VH_MENU_TABCOLS 8

/* how many of a menu's entries may be chosen; the values are NetHack's
 * PICK_NONE, PICK_ONE and PICK_ANY */
#define VH_SELECT_NONE 0
#define VH_SELECT_ONE  1
#define VH_SELECT_ANY  2

typedef struct {
    /* the size of a text in a font; height is that of all its lines */
    int (*text_width)(int font, const char *str);
    int (*text_height)(int font, const char *str);
    int (*line_height)(int font);

    int font_menu, font_headline, font_button;

    /* the window frame */
    int border_left, border_top, border_right, border_bottom;
    /* the box in front of a choice, and the scrollbar */
    int radio_w, checkbox_w, scrollbar_w;

    /* make a child window of the given V_WINTYPE_, and remove one */
    struct window *(*create)(struct window *parent, int wintype);
    void (*destroy)(struct window *win);
} vh_layout_env;

extern int vh_menuitem_width(const vh_layout_env *env, struct window *item,
                             int colwidths[VH_MENU_TABCOLS]);
extern void vh_menu_layout(const vh_layout_env *env, struct window *win);
extern void vh_dropdown_layout(const vh_layout_env *env, struct window *win,
                               point mouse);

#endif
