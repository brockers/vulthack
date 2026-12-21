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



void vultures_travel_watch_reset(vultures_travel_watch *watch)
{
    watch->last[0].x = watch->last[0].y = -1;
    watch->last[1].x = watch->last[1].y = -1;
}


/* Called once a turn with the hero's position: does travelling have to be
 * stopped?  It does if the player asked for that, or if the hero is back
 * where she stood two turns ago after having been somewhere else, which
 * means that the travel algorithm goes back and forth between two squares.
 * The caller then has to stop the travel in the game. */
int vultures_travel_should_stop(vultures_travel_watch *watch, int travelling,
                                int stop_requested, int x, int y)
{
    if (!travelling)
    {
        vultures_travel_watch_reset(watch);
        return 0;
    }

    if (stop_requested ||
        ((watch->last[1].x != watch->last[0].x || watch->last[1].y != watch->last[0].y) &&
         watch->last[1].x == x && watch->last[1].y == y))
    {
        vultures_travel_watch_reset(watch);
        return 1;
    }

    watch->last[1] = watch->last[0];
    watch->last[0].x = x;
    watch->last[0].y = y;
    return 0;
}



/* Put the lines of a menu into columns that are at most colheight tall, and
 * return how many columns that takes.  used_height is set to the height of
 * the tallest one.  colstep is the distance from one column to the next,
 * left and top are where the first column starts. */
int vultures_menu_flow(vultures_menu_entry *entries, int count, int colheight,
                       int colstep, int left, int top, int *used_height)
{
    int i, columns = 1, y = 0, needed;

    *used_height = 0;

    for (i = 0; i < count; i++)
    {
        /* a heading must not be left behind at the bottom of a column */
        needed = entries[i].h + V_MENU_ENTRY_SPACING;
        if (entries[i].is_text && i + 1 < count)
            needed += entries[i+1].h + V_MENU_ENTRY_SPACING;

        if (y > 0 && y + needed > colheight)
        {
            columns++;
            y = 0;
        }

        entries[i].x = left + (columns - 1) * colstep;
        entries[i].y = top + y;

        y += entries[i].h + V_MENU_ENTRY_SPACING;
        if (y > *used_height)
            *used_height = y;
    }

    return columns;
}


/* Lay out a menu that is too long for one column of maxheight in several
 * columns side by side, gap apart, within maxwidth.  It uses as few columns
 * as possible and makes them about equally long.  A column is at least
 * min_colwidth wide.
 *
 * Lines of text at the start that are wider than every choice are an
 * introduction: they stay above the columns, where they have the whole
 * width.
 *
 * Returns 1 and describes the layout in result if the columns fit.  If not,
 * returns 0 with the lines in a single column, to be scrolled. */
int vultures_menu_layout_columns(vultures_menu_entry *entries, int count,
                                 int min_colwidth, int maxwidth, int maxheight,
                                 int gap, int left, int top,
                                 vultures_menu_columns *result)
{
    int i, first, colstep, columns, maxcolumns, colheight, limit;
    int option_width = min_colwidth;
    int intro_width = 0, intro_height = 0, total = 0;

    for (i = 0; i < count; i++)
        if (!entries[i].is_text && entries[i].w > option_width)
            option_width = entries[i].w;

    for (first = 0;
         first < count && entries[first].is_text && entries[first].w > option_width;
         first++)
    {
        if (entries[first].w > intro_width)
            intro_width = entries[first].w;
        intro_height += entries[first].h + V_MENU_ENTRY_SPACING;
    }

    /* other lines of text among the choices need to fit in a column, too */
    for (i = first; i < count; i++)
    {
        if (entries[i].w > option_width)
            option_width = entries[i].w;
        total += entries[i].h + V_MENU_ENTRY_SPACING;
    }

    /* 5 pixels of room to the right of the widest line */
    colstep = option_width + 5 + gap;
    maxcolumns = (maxwidth + gap) / colstep;
    limit = maxheight - intro_height;

    columns = vultures_menu_flow(entries + first, count - first, limit, colstep,
                                 left, top + intro_height, &colheight);

    if (limit <= 0 || columns > maxcolumns)
    {
        vultures_menu_flow(entries, count, intro_height + total + 1, colstep,
                           left, top, &colheight);
        result->columns = 0;
        result->colwidth = option_width + 5;
        result->width = result->colwidth;
        result->height = colheight;
        return 0;
    }

    /* the introduction, one line below the other */
    vultures_menu_flow(entries, first, intro_height + 1, colstep, left, top, &i);

    /* find the lowest height that needs no more columns than that, so
     * that they all end up about equally long */
    for (i = total / columns; i < limit; i += 4)
        if (vultures_menu_flow(entries + first, count - first, i, colstep,
                               left, top + intro_height, &colheight) <= columns)
            break;
    if (i >= limit)
        vultures_menu_flow(entries + first, count - first, limit, colstep,
                           left, top + intro_height, &colheight);

    result->columns = columns;
    result->colwidth = option_width + 5;
    result->width = columns * colstep - gap;
    if (result->width < intro_width + 5)
        result->width = intro_width + 5;
    result->height = intro_height + colheight;
    return 1;
}
