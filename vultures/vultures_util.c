/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Jaakko Peltonen, 2000                            */
/* Copyright (c) Daniel Thaler, 2005                              */

/*
 * Calculations that need neither SDL nor the game; see vultures_util.h.
 * This file is built into the game and also, on its own, into the unit
 * tests in tests/.
 */

#include <string.h>

#include "vultures_util.h"


/* the map square under a pixel of a map window that is win_w by win_h
 * pixels and shows the square (view_x, view_y) at its centre.  The answer
 * may lie outside the map. */
point vultures_px_to_map(point px, int win_w, int win_h, int view_x, int view_y)
{
    point mappos, px_offset;

    px_offset.x = px.x - (win_w / 2) + (view_x - view_y) * V_MAP_XMOD;
    px_offset.y = px.y - (win_h / 2) + (view_x + view_y) * V_MAP_YMOD;

    mappos.x = ( V_MAP_YMOD * px_offset.x + V_MAP_XMOD * px_offset.y +
             V_MAP_XMOD*V_MAP_YMOD)/(2*V_MAP_XMOD*V_MAP_YMOD);
    mappos.y = (-V_MAP_YMOD * px_offset.x + V_MAP_XMOD * px_offset.y +
             V_MAP_XMOD*V_MAP_YMOD)/(2*V_MAP_XMOD*V_MAP_YMOD);

    return mappos;
}


/* the pixel at the centre of a map square, in the same window; a square
 * that is off the top or the left is reported at the window's edge */
point vultures_map_to_px(point mappos, int win_w, int win_h, int view_x, int view_y)
{
    point px;

    px.x = win_w / 2 + V_MAP_XMOD*(mappos.x - mappos.y + view_y - view_x);
    px.y = win_h / 2 + V_MAP_YMOD*(mappos.x + mappos.y - view_y - view_x);

    if (px.x < 0) px.x = 0;
    if (px.y < 0) px.y = 0;

    return px;
}


/* is a map square drawn in the middle half of the screen, both across and
 * down?  A hero who is there does not need the map recentred. */
int vultures_square_is_central(int map_x, int map_y, int view_x, int view_y,
                               int screen_w, int screen_h)
{
    int screen_x, screen_y;

    map_x -= view_x;
    map_y -= view_y;
    screen_x = screen_w/2 + V_MAP_XMOD*(map_x - map_y);
    screen_y = screen_h/2 + V_MAP_YMOD*(map_x + map_y);

    return (screen_x >= screen_w/4) && (screen_x < screen_w * 3 / 4) &&
           (screen_y >= screen_h/4) && (screen_y < screen_h * 3 / 4);
}


/* do two rectangles share any area?  Touching edges do not count. */
int vultures_rects_overlap(int ax, int ay, int aw, int ah,
                           int bx, int by, int bw, int bh)
{
    int x1 = (ax > bx) ? ax : bx;
    int y1 = (ay > by) ? ay : by;
    int x2 = (ax + aw < bx + bw) ? ax + aw : bx + bw;
    int y2 = (ay + ah < by + bh) ? ay + ah : by + bh;

    return x1 < x2 && y1 < y2;
}


/* pick the first of a-z, A-Z and the space that is not in used_accelerators, add
 * it to that string (which must have room for it) and return it; -1 if
 * they are all taken */
int vultures_find_menu_accelerator(char *used_accelerators)
{
    char acc_found;
    int cur_accelerator;
    size_t i, j;
    static const char acclist[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ ";

    /* Find an unused accelerator */
    acc_found = 0;
    cur_accelerator = 0;

    for (i = 0; i < strlen(acclist); i++)
    {
        cur_accelerator = acclist[i];

        acc_found = 1;
        for (j = 0; used_accelerators[j] != '\0'; j++)
            if (used_accelerators[j] == cur_accelerator)
                acc_found = 0;
        if (acc_found)
            break;
    }

    if (acc_found)
    {
        j = strlen(used_accelerators);
        used_accelerators[j] = cur_accelerator;
        used_accelerators[j+1] = '\0';
        return cur_accelerator;
    }

    return -1;
}
