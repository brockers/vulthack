/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Jaakko Peltonen, 2000                            */
/* Copyright (c) Daniel Thaler, 2005                              */

#ifndef _vh_util_h_
#define _vh_util_h_

/*
 * Calculations that need neither SDL nor the game: where a map square is
 * on the screen, whether rectangles overlap, which menu letter is free,
 * whether travelling has to be stopped, how a long menu goes into columns.
 */

#include <stddef.h>
#include <stdio.h>

#include "vh_types.h"
#include "vh_input.h"

/*
 * Tile drawing: pixel coordinate difference from a square to
 * the one next to it in the map. Because of isometry,
 * this is not the same as the width/height of a tile!
 */
#define V_MAP_XMOD 56
#define V_MAP_YMOD 22

extern point vh_px_to_map(point px, int win_w, int win_h, int view_x, int view_y);
extern point vh_map_to_px(point mappos, int win_w, int win_h, int view_x, int view_y);
extern int vh_square_is_central(int map_x, int map_y, int view_x, int view_y,
                                      int screen_w, int screen_h);
extern int vh_rects_overlap(int ax, int ay, int aw, int ah,
                                  int bx, int by, int bw, int bh);

/* ---- the parts of the screen that need to be shown again ---- */

typedef struct {
    int x, y, w, h;
} vh_rect;

extern int vh_rect_intersect(int ax, int ay, int aw, int ah,
                             int bx, int by, int bw, int bh, vh_rect *out);
extern void vh_invalid_add(int x, int y, int w, int h);
extern int vh_invalid_count(void);
extern const vh_rect *vh_invalid_rects(void);
extern int vh_invalid_overlaps(int x, int y, int w, int h);
extern int vh_invalid_bounds(int *x1, int *y1, int *x2, int *y2);
extern void vh_invalid_reset(void);
extern int vh_find_menu_accelerator(char *used_accelerators);

/* A menu entry can have two texts: a short one that is shown, and a long
 * one that the menu shows instead while its "?" is on.  The game hands
 * both over in one string, with this character between them. */
#define V_MENU_LONG_SEP '\001'

extern char *vh_menu_text(char *buf, size_t size, const char *label, const char *txt);
extern size_t vh_menu_text_short_len(const char *str);
extern const char *vh_menu_text_long(const char *str);
extern char *vh_extcmd_menu_text(char *buf, size_t size, const char *entry);

extern const char *vh_name_menu_label(int key);
extern const char *vh_loot_menu_label(int key);
extern const char *vh_category_menu_label(int key);
extern int vh_centred(int left, int width, int w);

/* one line of a menu: a choice, or a line of text such as a heading */
typedef struct {
    int w, h;       /* size, set by the caller */
    int is_text;    /* not a choice */
    int is_footer;  /* for the menu as a whole: goes below the columns */
    int x, y;       /* position, set by the layout functions */
} vh_menu_entry;

/* what vh_menu_layout_columns worked out */
typedef struct {
    int columns;    /* how many columns; 0 if they do not fit */
    int colwidth;   /* width of one column */
    int width;      /* width of all of it */
    int height;     /* height of all of it */
} vh_menu_columns;

/* vertical space between two lines of a menu */
#define V_MENU_ENTRY_SPACING 4

extern int vh_menu_flow(vh_menu_entry *entries, int count, int colheight,
                              int colstep, int left, int top, int *used_height);
extern int vh_menu_layout_columns(vh_menu_entry *entries, int count,
                                        int min_colwidth, int maxwidth, int maxheight,
                                        int gap, int left, int top,
                                        vh_menu_columns *result);

/* where the hero stood on the last two turns of travelling, and whether a
 * travel was started that has not been reported as finished yet */
typedef struct {
    point last[2];
    int started;
} vh_travel_watch;

extern void vh_travel_watch_reset(vh_travel_watch *watch);
extern void vh_travel_watch_begin(vh_travel_watch *watch);
extern int vh_travel_finished(vh_travel_watch *watch, int travelling);
extern int vh_travel_should_stop(vh_travel_watch *watch, int travelling,
                                       int stop_requested, int x, int y);

/* the smallest window the interface can lay itself out in */
#define V_MIN_WINDOW_WIDTH  540
#define V_MIN_WINDOW_HEIGHT 510

extern int vh_clamp_window_size(int *width, int *height);
extern int vh_convert_key(const vh_keysym *keysym, int *numpad);
extern int vh_key_is_modifier(int sym);
extern int vh_keypad_char(int sym);

/* the part of a notch the mouse wheel has been turned and not yet used */
typedef struct {
    float rest;
} vh_wheel;

extern int vh_wheel_steps(vh_wheel *wheel, float amount);

/* ---- memory and strings ---- */

/* Memory that is always there: when the system has none left, these end
 * the game through the handler (the game's puts a line in the log and
 * closes the window first) and do not return NULL.  The count and size
 * are multiplied with a check for overflow. */
typedef void (*vh_nomem_fn)(const char *file, int line);

extern void vh_set_nomem_handler(vh_nomem_fn handler);
extern void *vh_alloc_at(size_t count, size_t size, int zeroed,
                         const char *file, int line);
extern void *vh_realloc_at(void *ptr, size_t count, size_t size,
                           const char *file, int line);
extern char *vh_strdup_at(const char *str, const char *file, int line);

#define vh_xmalloc(size) vh_alloc_at(1, (size), 0, __FILE__, __LINE__)
#define vh_xcalloc(count, size) vh_alloc_at((count), (size), 1, __FILE__, __LINE__)
#define vh_xrealloc(ptr, count, size) \
    vh_realloc_at((ptr), (count), (size), __FILE__, __LINE__)
#define vh_xstrdup(str) vh_strdup_at((str), __FILE__, __LINE__)

/* copy or append as much of src as fits into dst, which holds size bytes,
 * and always end it; the result is the length the whole text would have
 * had, so "result >= size" says that some of it was left out */
extern size_t vh_strlcpy(char *dst, const char *src, size_t size);
extern size_t vh_strlcat(char *dst, const char *src, size_t size);

/* base/subdir1/subdir2/name, where either subdir may be NULL; the caller
 * frees it */
extern char *vh_join_path(const char *base, const char *subdir1,
                          const char *subdir2, const char *name);

/* ---- movement keys on the tilted map ---- */

extern int vh_rotate_key(int key, int num_pad, int no_rotation, int *last_key);
extern int vh_keypad_to_letter(int key, int shift, int num_pad);

/* ---- the messages the game has shown ---- */

/* how many are kept */
#define V_MESSAGEBUF_SIZE 512

extern void vh_messages_put(const char *str, int turn);
extern char *vh_messages_get(int offset, int *age);
extern void vh_messages_setshown(int first);
extern int vh_messages_getshown(void);
extern char *vh_messages_oldest(int init);
extern void vh_messages_destroy(void);

extern int vh_env_names_library(const char *name);
#ifndef WIN32
extern int vh_env_drop_libraries(void);
#endif
extern FILE *vh_fopen_nofollow(const char *path);

#endif
