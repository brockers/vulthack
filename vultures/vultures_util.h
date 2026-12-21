/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Jaakko Peltonen, 2000                            */
/* Copyright (c) Daniel Thaler, 2005                              */

#ifndef _vultures_util_h_
#define _vultures_util_h_

/*
 * Calculations that need neither SDL nor the game: where a map square is
 * on the screen, whether rectangles overlap, which menu letter is free,
 * whether travelling has to be stopped, how a long menu goes into columns.
 */

#include <stddef.h>

#include "vultures_types.h"

/*
 * Tile drawing: pixel coordinate difference from a square to
 * the one next to it in the map. Because of isometry,
 * this is not the same as the width/height of a tile!
 */
#define V_MAP_XMOD 56
#define V_MAP_YMOD 22

extern point vultures_px_to_map(point px, int win_w, int win_h, int view_x, int view_y);
extern point vultures_map_to_px(point mappos, int win_w, int win_h, int view_x, int view_y);
extern int vultures_square_is_central(int map_x, int map_y, int view_x, int view_y,
                                      int screen_w, int screen_h);
extern int vultures_rects_overlap(int ax, int ay, int aw, int ah,
                                  int bx, int by, int bw, int bh);
extern int vultures_find_menu_accelerator(char *used_accelerators);

/* A menu entry can have two texts: a short one that is shown, and a long
 * one that the menu shows instead while its "?" is on.  The game hands
 * both over in one string, with this character between them. */
#define V_MENU_LONG_SEP '\001'

extern char *vultures_menu_text(char *buf, size_t size, const char *label, const char *txt);
extern size_t vultures_menu_text_short_len(const char *str);
extern const char *vultures_menu_text_long(const char *str);
extern char *vultures_extcmd_menu_text(char *buf, size_t size, const char *entry);

extern const char *vultures_name_menu_label(int key);
extern const char *vultures_loot_menu_label(int key);
extern const char *vultures_category_menu_label(int key);
extern int vultures_centred(int left, int width, int w);

/* one line of a menu: a choice, or a line of text such as a heading */
typedef struct {
    int w, h;       /* size, set by the caller */
    int is_text;    /* not a choice */
    int is_footer;  /* for the menu as a whole: goes below the columns */
    int x, y;       /* position, set by the layout functions */
} vultures_menu_entry;

/* what vultures_menu_layout_columns worked out */
typedef struct {
    int columns;    /* how many columns; 0 if they do not fit */
    int colwidth;   /* width of one column */
    int width;      /* width of all of it */
    int height;     /* height of all of it */
} vultures_menu_columns;

/* vertical space between two lines of a menu */
#define V_MENU_ENTRY_SPACING 4

extern int vultures_menu_flow(vultures_menu_entry *entries, int count, int colheight,
                              int colstep, int left, int top, int *used_height);
extern int vultures_menu_layout_columns(vultures_menu_entry *entries, int count,
                                        int min_colwidth, int maxwidth, int maxheight,
                                        int gap, int left, int top,
                                        vultures_menu_columns *result);

/* where the hero stood on the last two turns of travelling */
typedef struct {
    point last[2];
} vultures_travel_watch;

extern void vultures_travel_watch_reset(vultures_travel_watch *watch);
extern int vultures_travel_should_stop(vultures_travel_watch *watch, int travelling,
                                       int stop_requested, int x, int y);

#endif
