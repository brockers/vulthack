/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Jaakko Peltonen, 2000                            */
/* Copyright (c) Daniel Thaler, 2005                              */

#ifndef _vultures_util_h_
#define _vultures_util_h_

/*
 * Calculations that need neither SDL nor the game: where a map square is
 * on the screen, whether rectangles overlap, which menu letter is free.
 */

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

#endif
