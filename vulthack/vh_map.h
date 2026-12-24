/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Jaakko Peltonen, 2000				  */
/* Copyright (c) Daniel Thaler, 2005				  */

#ifndef _vh_map_h_
#define _vh_map_h_

#include <SDL3/SDL.h>
#include "hack.h"
#include "vh_win.h"
#include "vh_util.h"
#include "vh_maplogic.h"

/* Map dimensions in glyphs */
#define V_MAP_WIDTH COLNO
#define V_MAP_HEIGHT ROWNO

/* V_MAP_XMOD and V_MAP_YMOD, the pixel step from one square to the next,
 * are in vh_util.h */

#define VH_MAP_SYMBOL_WIDTH   7
#define VH_MAP_SYMBOL_HEIGHT 14

#define V_MAX_MAP_SYMBOLS (40*58)

/*
 * colors used to draw the mini-map
 */
#define V_COLOR_MINI_CORRIDOR CLR32_PURPLE44
#define V_COLOR_MINI_STAIRS   CLR32_LIGHTPINK
#define V_COLOR_MINI_DOOR     CLR32_BROWN
#define V_COLOR_MINI_FLOOR    CLR32_PURPLE44
#define V_COLOR_MINI_YOU      CLR32_WHITE


/* VH_CLIPMARGIN is in vh_maplogic.h */

enum actions {
    V_ACTION_NONE,
    V_ACTION_TRAVEL,
    V_ACTION_MOVE_HERE,
    V_ACTION_LOOT,
    V_ACTION_PICK_UP,
    V_ACTION_GO_DOWN,
    V_ACTION_GO_UP,
    V_ACTION_DRINK,
    V_ACTION_KICK,
    V_ACTION_OPEN_DOOR,
    V_ACTION_SEARCH,

    V_ACTION_ENGRAVE,
    V_ACTION_LOOK_AROUND,
    V_ACTION_PAY_BILL,
    V_ACTION_OFFER,
    V_ACTION_PRAY,
    V_ACTION_REST,
    V_ACTION_SIT,
    V_ACTION_TURN_UNDEAD,
    V_ACTION_WIPE_FACE,
    V_ACTION_FORCE_LOCK,
    V_ACTION_UNTRAP,
    V_ACTION_CLOSE_DOOR,
    V_ACTION_WHATS_THIS,
    V_ACTION_MONSTER_ABILITY,
    V_ACTION_CHAT,
    V_ACTION_FIGHT,
    V_ACTION_NAMEMON
};



/* exported variables */
extern int vh_view_x, vh_view_y;     /* Center of displayed map area */
extern struct walls * walltiles;

extern int vh_map_draw_lastmove;
extern int vh_map_draw_msecs;
extern point vh_map_highlight;
extern int vh_map_highlight_objects;

/* exported functions */
extern char * vh_map_square_description(point target, int include_seen);
extern int vh_draw_level(struct window * win);
extern int vh_draw_map(struct window * win);
extern int vh_draw_minimap(struct window * win);
extern void vh_map_reset(void);
/* the map's layers, for reading: the tiles chosen for each square */
extern const vh_mapview *vh_map_layers(void);
/* the tile that stands for a dungeon symbol (S_room, S_fountain, ...) */
extern int vh_cmap_to_tile(int cmap);

/* how much text the title of the parchment map holds, with its end */
#define V_MAP_TITLE_SIZE 128
extern void vh_print_glyph(winid, coordxy, coordxy, const glyph_info *, const glyph_info *);
extern int vh_object_to_tile(int mon_id, int x, int y, struct obj *in_obj);
extern int vh_obfuscate_object(int obj_id);

extern point vh_mouse_to_map(point mouse);
extern point vh_map_to_mouse(point mappos);
extern int vh_get_map_action(point mappos);
extern int vh_get_map_contextmenu(point mappos);
extern int vh_perform_map_action(int action_id, point mappos);
extern int vh_get_map_cursor(point mappos);
extern void vh_map_force_redraw(void);

void vh_destroy_map(void);
extern int vh_init_map(void);
extern void vh_clear_map(void);

extern void vh_add_to_clipregion(int tl_x, int tl_y, int br_x, int br_y);

#endif
