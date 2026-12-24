/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Jaakko Peltonen, 2000                            */
/* Copyright (c) Daniel Thaler, 2005                              */

/*
 * Calculations that need neither SDL nor the game; see vh_util.h.
 * This file is built into the game and also, on its own, into the unit
 * tests in tests/.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <errno.h>
#ifndef WIN32
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#endif

#include "vh_util.h"


/* the map square under a pixel of a map window that is win_w by win_h
 * pixels and shows the square (view_x, view_y) at its centre.  The answer
 * may lie outside the map. */
point vh_px_to_map(point px, int win_w, int win_h, int view_x, int view_y)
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
point vh_map_to_px(point mappos, int win_w, int win_h, int view_x, int view_y)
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
int vh_square_is_central(int map_x, int map_y, int view_x, int view_y,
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
int vh_rects_overlap(int ax, int ay, int aw, int ah,
                           int bx, int by, int bw, int bh)
{
    int x1 = (ax > bx) ? ax : bx;
    int y1 = (ay > by) ? ay : by;
    int x2 = (ax + aw < bx + bw) ? ax + aw : bx + bw;
    int y2 = (ay + ah < by + bh) ? ay + ah : by + bh;

    return x1 < x2 && y1 < y2;
}


/* The area two rectangles share, in *out.  Returns 0 if there is none;
 * touching edges do not count. */
int vh_rect_intersect(int ax, int ay, int aw, int ah,
                      int bx, int by, int bw, int bh, vh_rect *out)
{
    int x1 = (ax > bx) ? ax : bx;
    int y1 = (ay > by) ? ay : by;
    int x2 = (ax + aw < bx + bw) ? ax + aw : bx + bw;
    int y2 = (ay + ah < by + bh) ? ay + ah : by + bh;

    if (x1 >= x2 || y1 >= y2)
        return 0;

    out->x = x1;
    out->y = y1;
    out->w = x2 - x1;
    out->h = y2 - y1;
    return 1;
}


/************************************************************
 * The invalid rectangles: the parts of the screen that were drawn on and
 * have to be shown again.  Drawing adds to the list; the refresh shows
 * the rectangle around all of them and empties it.
 ************************************************************/

static vh_rect *vh_invrects = NULL;
static int vh_invrects_num = 0;
static int vh_invrects_max = 0;

/* is the first rectangle inside the second, or the same? */
static int vh_rect_within(int ax, int ay, int aw, int ah, const vh_rect *b)
{
    return ax >= b->x && ay >= b->y &&
           ax + aw <= b->x + b->w && ay + ah <= b->y + b->h;
}


void vh_invalid_add(int x, int y, int w, int h)
{
    vh_rect r, *grown;
    int i;

    r.x = x;
    r.y = y;
    r.w = w;
    r.h = h;

    for (i = 0; i < vh_invrects_num; i++)
    {
        /* inside one that is known already: nothing to add */
        if (vh_rect_within(x, y, w, h, &vh_invrects[i]))
            return;

        /* a known one is inside the new one: the new one takes its place */
        if (vh_rect_within(vh_invrects[i].x, vh_invrects[i].y,
                           vh_invrects[i].w, vh_invrects[i].h, &r))
            break;
    }

    if (i >= vh_invrects_max)
    {
        grown = realloc(vh_invrects, (vh_invrects_max + 16) * sizeof(vh_rect));
        if (!grown)
        {
            /* out of memory: make the last one cover the new one as well */
            if (vh_invrects_num > 0)
            {
                vh_rect *last = &vh_invrects[vh_invrects_num - 1];
                int x2 = (last->x + last->w > x + w) ? last->x + last->w : x + w;
                int y2 = (last->y + last->h > y + h) ? last->y + last->h : y + h;

                last->x = (last->x < x) ? last->x : x;
                last->y = (last->y < y) ? last->y : y;
                last->w = x2 - last->x;
                last->h = y2 - last->y;
            }
            return;
        }
        vh_invrects = grown;
        vh_invrects_max += 16;
    }

    if (i == vh_invrects_num)
        vh_invrects_num++;

    vh_invrects[i] = r;
}


int vh_invalid_count(void)
{
    return vh_invrects_num;
}


/* the list, vh_invalid_count() long; it is valid until the next add or reset */
const vh_rect *vh_invalid_rects(void)
{
    return vh_invrects;
}


/* does the rectangle share any area with an invalid one? */
int vh_invalid_overlaps(int x, int y, int w, int h)
{
    int i;

    for (i = 0; i < vh_invrects_num; i++)
        if (vh_rects_overlap(x, y, w, h, vh_invrects[i].x, vh_invrects[i].y,
                             vh_invrects[i].w, vh_invrects[i].h))
            return 1;

    return 0;
}


/* The rectangle around all invalid ones, from (x1, y1) up to but not
 * including (x2, y2).  Returns 0 if there is nothing to show. */
int vh_invalid_bounds(int *x1, int *y1, int *x2, int *y2)
{
    int i, found = 0;

    for (i = 0; i < vh_invrects_num; i++)
    {
        const vh_rect *r = &vh_invrects[i];

        if (r->w <= 0 || r->h <= 0)
            continue;

        if (!found || r->x < *x1)
            *x1 = r->x;
        if (!found || r->y < *y1)
            *y1 = r->y;
        if (!found || r->x + r->w > *x2)
            *x2 = r->x + r->w;
        if (!found || r->y + r->h > *y2)
            *y2 = r->y + r->h;
        found = 1;
    }

    return found;
}


/* forget all invalid rectangles */
void vh_invalid_reset(void)
{
    free(vh_invrects);
    vh_invrects = NULL;
    vh_invrects_num = 0;
    vh_invrects_max = 0;
}


/* pick the first of a-z, A-Z and the space that is not in used_accelerators, add
 * it to that string (which must have room for it) and return it; -1 if
 * they are all taken */
int vh_find_menu_accelerator(char *used_accelerators)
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



/* forget the squares of the travel that is over */
static void vh_travel_watch_forget(vh_travel_watch *watch)
{
    watch->last[0].x = watch->last[0].y = -1;
    watch->last[1].x = watch->last[1].y = -1;
}


void vh_travel_watch_reset(vh_travel_watch *watch)
{
    vh_travel_watch_forget(watch);
    watch->started = 0;
}


/* A travel was asked for.  It may be over before the game has taken a
 * single turn (no way there), so this is noted when it is asked for and
 * not only when the hero is seen travelling. */
void vh_travel_watch_begin(vh_travel_watch *watch)
{
    watch->started = 1;
}


/* Called when the game wants the next command: has a travel come to its
 * end since this was last asked?  That is said once for each travel,
 * whether the hero got there, was stopped or never set off. */
int vh_travel_finished(vh_travel_watch *watch, int travelling)
{
    if (!watch->started || travelling)
        return 0;

    watch->started = 0;
    return 1;
}


/* Called once a turn with the hero's position: does travelling have to be
 * stopped?  It does if the player asked for that, or if the hero is back
 * where she stood two turns ago after having been somewhere else, which
 * means that the travel algorithm goes back and forth between two squares.
 * The caller then has to stop the travel in the game. */
int vh_travel_should_stop(vh_travel_watch *watch, int travelling,
                                int stop_requested, int x, int y)
{
    if (!travelling)
    {
        vh_travel_watch_forget(watch);
        return 0;
    }

    watch->started = 1;

    if (stop_requested ||
        ((watch->last[1].x != watch->last[0].x || watch->last[1].y != watch->last[0].y) &&
         watch->last[1].x == x && watch->last[1].y == y))
    {
        vh_travel_watch_forget(watch);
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
int vh_menu_flow(vh_menu_entry *entries, int count, int colheight,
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
 * Entries at the end that are marked is_footer are for the menu as a whole:
 * they go below the columns, with any lines of text right before them.
 * Their x is left; the caller centres them once it knows the final width.
 *
 * Returns 1 and describes the layout in result if the columns fit.  If not,
 * returns 0 with the lines in a single column, to be scrolled. */
int vh_menu_layout_columns(vh_menu_entry *entries, int count,
                                 int min_colwidth, int maxwidth, int maxheight,
                                 int gap, int left, int top,
                                 vh_menu_columns *result)
{
    int i, first, last, colstep, columns, maxcolumns, colheight, limit;
    int option_width = min_colwidth;
    int intro_width = 0, intro_height = 0, total = 0;
    int footer_width = 0, footer_height = 0;

    /* the footer: 'last' is where it starts */
    for (last = count; last > 0 && entries[last-1].is_footer; last--)
        ;
    if (last < count)
        while (last > 0 && entries[last-1].is_text)
            last--;
    for (i = last; i < count; i++)
    {
        if (entries[i].w > footer_width)
            footer_width = entries[i].w;
        footer_height += entries[i].h + V_MENU_ENTRY_SPACING;
    }

    for (i = 0; i < last; i++)
        if (!entries[i].is_text && entries[i].w > option_width)
            option_width = entries[i].w;

    for (first = 0;
         first < last && entries[first].is_text && entries[first].w > option_width;
         first++)
    {
        if (entries[first].w > intro_width)
            intro_width = entries[first].w;
        intro_height += entries[first].h + V_MENU_ENTRY_SPACING;
    }

    /* other lines of text among the choices need to fit in a column, too */
    for (i = first; i < last; i++)
    {
        if (entries[i].w > option_width)
            option_width = entries[i].w;
        total += entries[i].h + V_MENU_ENTRY_SPACING;
    }

    /* 5 pixels of room to the right of the widest line */
    colstep = option_width + 5 + gap;
    maxcolumns = (maxwidth + gap) / colstep;
    limit = maxheight - intro_height - footer_height;

    columns = vh_menu_flow(entries + first, last - first, limit, colstep,
                                 left, top + intro_height, &colheight);

    if (limit <= 0 || columns > maxcolumns)
    {
        vh_menu_flow(entries, count,
                           intro_height + total + footer_height + 1, colstep,
                           left, top, &colheight);
        result->columns = 0;
        result->colwidth = option_width + 5;
        if (result->colwidth < footer_width + 5)
            result->colwidth = footer_width + 5;
        result->width = result->colwidth;
        result->height = colheight;
        return 0;
    }

    /* the introduction, one line below the other */
    vh_menu_flow(entries, first, intro_height + 1, colstep, left, top, &i);

    /* find the lowest height that needs no more columns than that, so
     * that they all end up about equally long */
    for (i = total / columns; i < limit; i += 4)
        if (vh_menu_flow(entries + first, last - first, i, colstep,
                               left, top + intro_height, &colheight) <= columns)
            break;
    if (i >= limit)
        vh_menu_flow(entries + first, last - first, limit, colstep,
                           left, top + intro_height, &colheight);

    /* the footer, one line below the other, under the columns */
    vh_menu_flow(entries + last, count - last, footer_height + 1, colstep,
                       left, top + intro_height + colheight, &i);

    result->columns = columns;
    result->colwidth = option_width + 5;
    result->width = columns * colstep - gap;
    if (result->width < intro_width + 5)
        result->width = intro_width + 5;
    if (result->width < footer_width + 5)
        result->width = footer_width + 5;
    result->height = intro_height + colheight + footer_height;
    return 1;
}



/* Put the short text label and the long text txt of a menu entry into buf
 * as one string for add_menu, and return buf.  Without a label, or with one
 * that says the same, that is just txt.  Text that does not fit is cut off. */
char *vh_menu_text(char *buf, size_t size, const char *label, const char *txt)
{
    size_t len;

    if (!size)
        return buf;
    if (!txt)
        txt = "";

    if (!label || !*label || !strcmp(label, txt))
    {
        strncpy(buf, txt, size - 1);
        buf[size - 1] = '\0';
        return buf;
    }

    strncpy(buf, label, size - 1);
    buf[size - 1] = '\0';
    len = strlen(buf);

    /* room for the separator and at least one character of the long text */
    if (len + 2 < size)
    {
        buf[len++] = V_MENU_LONG_SEP;
        strncpy(buf + len, txt, size - 1 - len);
        buf[size - 1] = '\0';
    }

    return buf;
}


/* how long the short text at the start of such a string is */
size_t vh_menu_text_short_len(const char *str)
{
    const char *sep = str ? strchr(str, V_MENU_LONG_SEP) : NULL;

    if (!str)
        return 0;
    return sep ? (size_t) (sep - str) : strlen(str);
}


/* the long text in such a string, or NULL if it has none */
const char *vh_menu_text_long(const char *str)
{
    const char *sep = str ? strchr(str, V_MENU_LONG_SEP) : NULL;

    return (sep && sep[1]) ? sep + 1 : NULL;
}


/* The text of an entry of the extended command menu, for add_menu, in buf.
 * The game writes a single command as "name [what it does]", padded with
 * spaces: that becomes the name as the short text and "name [what it
 * does]" as the long one.  Anything else, such as "offer or overview",
 * stays as it is, without the padding. */
char *vh_extcmd_menu_text(char *buf, size_t size, const char *entry)
{
    char name[64], whole[256];
    const char *desc;
    size_t len;

    if (!entry)
        entry = "";

    len = strlen(entry);
    while (len > 0 && entry[len-1] == ' ')
        len--;
    if (len >= sizeof whole)
        len = sizeof whole - 1;
    memcpy(whole, entry, len);
    whole[len] = '\0';

    desc = strstr(whole, " [");
    if (!desc || desc == whole || whole[len-1] != ']' ||
        (size_t) (desc - whole) >= sizeof name)
        return vh_menu_text(buf, size, NULL, whole);

    memcpy(name, whole, desc - whole);
    name[desc - whole] = '\0';

    return vh_menu_text(buf, size, name, whole);
}


/* The one-word choices of the "What do you want to name?" menu, by the key
 * the game knows each choice by; NULL for a key that has none.  The game's
 * own descriptions are whole phrases, which is a lot to read every time;
 * the menu shows them while its "?" is on. */
const char *vh_name_menu_label(int key)
{
    switch (key)
    {
        case 'm': return "Monster";
        case 'i': return "Item";
        case 'o': return "Type";
        case 'f': return "Floor";
        case 'd': return "Discovery";
        case 'a': return "Level";
        default:  return NULL;
    }
}



/* The same for the "Do what with the chest?" menu.  The words are the ones
 * the game uses itself where it asks this without a menu
 * (explain_container_prompt in pickup.c). */
const char *vh_loot_menu_label(int key)
{
    switch (key)
    {
        case ':': return "Look";
        case 'o': return "Out";
        case 'i': return "In";
        case 'b': return "Both";
        case 'r': return "Reversed";
        case 's': return "Stash";
        case 'n': return "Next";
        case 'q': return "Quit";
        default:  return NULL;
    }
}



/* where something w wide starts when it is centred in a space that is
 * width wide and starts at left; at left if it does not fit */
int vh_centred(int left, int width, int w)
{
    if (w >= width)
        return left;
    return left + (width - w) / 2;
}


/* Shorter texts for two entries of the "what type of objects?" menu, by the
 * key the game knows each by; NULL for those that keep the game's text.
 * 'A' ("Auto-select every relevant item") is the footer of that menu. */
const char *vh_category_menu_label(int key)
{
    switch (key)
    {
        case 'A': return "Auto-select";
        case 'X': return "Unknown B/C/U";
        default:  return NULL;
    }
}


/* Raise a window size to the smallest one the interface can use.
 * Returns 1 if it had to be changed. */
int vh_clamp_window_size(int *width, int *height)
{
    int changed = 0;

    if (*width < V_MIN_WINDOW_WIDTH) {
        *width = V_MIN_WINDOW_WIDTH;
        changed = 1;
    }
    if (*height < V_MIN_WINDOW_HEIGHT) {
        *height = V_MIN_WINDOW_HEIGHT;
        changed = 1;
    }

    return changed;
}


/* Turn a key press into the character NetHack is to get, or 0 for none.
 *
 * The keypad and the arrow keys mean a direction whatever the options
 * say; which character that is depends on the game's number_pad option,
 * so for those this returns 0 and sets *numpad to the keypad digit
 * ('1' to '9') for the caller to translate.  *numpad is 0 otherwise. */
int vh_convert_key(const vh_keysym *keysym, int *numpad)
{
    int shift = keysym->mod & VHKMOD_SHIFT;
    int ctrl = keysym->mod & VHKMOD_CTRL;
    int alt = keysym->mod & VHKMOD_ALT;
    int ch = keysym->unicode;

    *numpad = 0;

    /* '!' would start a shell */
    if (ch == '!')
        return 0;

    /* and ctrl+z would suspend the game */
    if (ctrl && (ch == 'z' || ch == 'Z'))
        return 0;

    /* ctrl+D is ctrl+d.  Not so with alt: the game has M-o and M-O, and
     * they are different commands */
    if (ch >= 'A' && ch <= 'Z' && ctrl)
        ch += 'a' - 'A';

    if (ctrl && ch >= 'a' && ch < 'z')
        return ch - ('a' - 1);

    /* ctrl+[ is escape, and so on */
    if (ctrl && ch >= '[' && ch <= '_')
        return ch & 0x1f;

    if (alt && ch >= 'a' && ch <= 'z')
        return 0x80 | (shift ? ch + ('A' - 'a') : ch);

    if (alt && ch >= 'A' && ch <= 'Z')
        return 0x80 | ch;

    if (ch >= 'a' && ch <= 'z') {
        if (shift)
            ch += 'A' - 'a';
        return ch;
    }

    switch (keysym->sym) {
        case VHK_BACKSPACE: return '\b';
        case VHK_KP_ENTER:
        case VHK_RETURN: return '\n';
        case VHK_ESCAPE: return '\033';
        case VHK_TAB: return '\t';

        case VHK_KP8: case VHK_UP:    *numpad = '8'; return 0;
        case VHK_KP2: case VHK_DOWN:  *numpad = '2'; return 0;
        case VHK_KP4: case VHK_LEFT:  *numpad = '4'; return 0;
        case VHK_KP6: case VHK_RIGHT: *numpad = '6'; return 0;
        case VHK_KP7: *numpad = '7'; return 0;
        case VHK_KP9: *numpad = '9'; return 0;
        case VHK_KP1: *numpad = '1'; return 0;
        case VHK_KP3: *numpad = '3'; return 0;

        default: break;
    }

    /* the rest of the keypad: its 5 and 0, and the signs */
    if (!ch)
        ch = vh_keypad_char(keysym->sym);

    /* high-bit characters are not useable */
    if (ch > 0 && ch < 0x7e)
        return ch;

    return 0;
}


/* Is this a key that is held down or switched on for the sake of other
 * keys, such as shift, and so types nothing itself?  The keys that take a
 * picture of the screen count as well: they are not an answer to anything
 * either. */
int vh_key_is_modifier(int sym)
{
    return sym >= VHK_NUMLOCK && sym <= VHK_COMPOSE;
}


/* the character a key of the keypad stands for, or 0 for any other key */
int vh_keypad_char(int sym)
{
    switch (sym)
    {
        case VHK_KP0: return '0';
        case VHK_KP1: return '1';
        case VHK_KP2: return '2';
        case VHK_KP3: return '3';
        case VHK_KP4: return '4';
        case VHK_KP5: return '5';
        case VHK_KP6: return '6';
        case VHK_KP7: return '7';
        case VHK_KP8: return '8';
        case VHK_KP9: return '9';
        case VHK_KP_PLUS:     return '+';
        case VHK_KP_MINUS:    return '-';
        case VHK_KP_MULTIPLY: return '*';
        case VHK_KP_DIVIDE:   return '/';
        case VHK_KP_PERIOD:   return '.';
        default: return 0;
    }
}


/* The mouse wheel was turned by amount, where 1 is one notch; a touchpad
 * or a fine wheel reports many small parts of a notch instead.  Returns how
 * many whole notches that makes together with what was left over before:
 * above 0 for up, below for down, and mostly 0 for a small amount.  What is
 * left over now is kept in *wheel for the next call, unless the direction
 * changes: then it is forgotten. */
int vh_wheel_steps(vh_wheel *wheel, float amount)
{
    int steps;

    if (amount == 0)
        return 0;

    if ((amount > 0) != (wheel->rest > 0))
        wheel->rest = 0;

    wheel->rest += amount;

    /* ten times a tenth is to be a whole, whatever the rounding says */
    steps = (int) (wheel->rest + (wheel->rest > 0 ? 0.001f : -0.001f));
    wheel->rest -= steps;

    return steps;
}


/* Does the environment variable of this name tell SDL which library to
 * load?  SDL3_DYNAMIC_API replaces all of SDL by the library it names; the
 * others (SDL_OPENGL_LIBRARY, SDL_EGL_LIBRARY, SDL_VULKAN_LIBRARY, ...) name
 * a library for one purpose.  name ends at its end or at a '='. */
int vh_env_names_library(const char *name)
{
    size_t len = strcspn(name, "=");
    static const char api[] = "DYNAMIC_API";
    static const char lib[] = "_LIBRARY";
    size_t i;

    if (len < 3 || strncmp(name, "SDL", 3) != 0)
        return 0;

    if (len >= sizeof lib - 1 &&
        !strncmp(name + len - (sizeof lib - 1), lib, sizeof lib - 1))
        return 1;

    for (i = 3; i + sizeof api - 1 <= len; i++)
        if (!strncmp(name + i, api, sizeof api - 1))
            return 1;

    return 0;
}


#ifndef WIN32
extern char **environ;

/* take every such variable out of the environment; returns how many */
int vh_env_drop_libraries(void)
{
    char name[256];
    int dropped = 0;
    int i;

    for (i = 0; environ && environ[i]; i++)
    {
        size_t len = strcspn(environ[i], "=");

        if (len == 0 || len >= sizeof name || !vh_env_names_library(environ[i]))
            continue;

        memcpy(name, environ[i], len);
        name[len] = '\0';
        if (unsetenv(name) != 0)
            continue;

        /* the list has changed under us: start again */
        dropped++;
        i = -1;
    }

    return dropped;
}
#endif


/* Open a file of the player's own for writing, emptied, as fopen(path, "w")
 * does, but only if it is an ordinary file with one name: not through a
 * symbolic link, which could lead to a file the player may not write but
 * the game may, and not a second name of such a file.  Returns NULL if it
 * will not or cannot; errno says why. */
FILE *vh_fopen_nofollow(const char *path)
{
#ifdef WIN32
    return fopen(path, "wb");
#else
    struct stat st;
    FILE *fp;
    int fd = open(path, O_WRONLY | O_CREAT | O_NOFOLLOW, 0666);

    if (fd < 0)
        return NULL;

    /* look before emptying it */
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_nlink != 1)
    {
        close(fd);
        errno = EPERM;
        return NULL;
    }

    if (ftruncate(fd, 0) != 0 || !(fp = fdopen(fd, "w")))
    {
        int err = errno;

        close(fd);
        errno = err;
        return NULL;
    }

    return fp;
#endif
}


/************************************************************
 * memory and strings
 ************************************************************/

static vh_nomem_fn vh_nomem_handler;


/* what to do when there is no memory; it is not to return */
void vh_set_nomem_handler(vh_nomem_fn handler)
{
    vh_nomem_handler = handler;
}


static void vh_nomem(const char *file, int line)
{
    if (vh_nomem_handler)
        vh_nomem_handler(file, line);

    /* no handler, or one that came back: there is nothing to go on with */
    fprintf(stderr, "%s:%d: out of memory\n", file, line);
    abort();
}


/* count * size bytes, filled with zeros if zeroed */
void *vh_alloc_at(size_t count, size_t size, int zeroed, const char *file, int line)
{
    void *mem;

    if (size && count > SIZE_MAX / size)
        vh_nomem(file, line);

    /* asking for nothing may give NULL, which is not a failure: ask for a
     * byte, so that NULL never comes back from here */
    if (!count || !size)
        count = size = 1;

    mem = zeroed ? calloc(count, size) : malloc(count * size);
    if (!mem)
        vh_nomem(file, line);

    return mem;
}


/* make ptr hold count * size bytes; ptr may be NULL */
void *vh_realloc_at(void *ptr, size_t count, size_t size, const char *file, int line)
{
    void *mem;

    if (size && count > SIZE_MAX / size)
        vh_nomem(file, line);

    if (!count || !size)
        count = size = 1;

    mem = realloc(ptr, count * size);
    if (!mem)
        vh_nomem(file, line);

    return mem;
}


/* a copy of str, or NULL for NULL */
char *vh_strdup_at(const char *str, const char *file, int line)
{
    size_t size;
    char *copy;

    if (!str)
        return NULL;

    size = strlen(str) + 1;
    copy = vh_alloc_at(1, size, 0, file, line);
    memcpy(copy, str, size);

    return copy;
}


size_t vh_strlcpy(char *dst, const char *src, size_t size)
{
    size_t len = strlen(src);

    if (size)
    {
        size_t n = (len < size) ? len : size - 1;

        memcpy(dst, src, n);
        dst[n] = '\0';
    }

    return len;
}


size_t vh_strlcat(char *dst, const char *src, size_t size)
{
    size_t used = 0;

    /* not strlen: dst may be unterminated within size */
    while (used < size && dst[used])
        used++;

    if (used == size)
        return size + strlen(src);

    return used + vh_strlcpy(dst + used, src, size - used);
}


/* add a part of a path and the separator after it */
static void vh_path_add(char *path, size_t size, const char *part)
{
    size_t len;

    vh_strlcat(path, part, size);
    len = strlen(path);
    if (len && path[len - 1] != '/')
        vh_strlcat(path, "/", size);
}


char *vh_join_path(const char *base, const char *subdir1, const char *subdir2,
                   const char *name)
{
    /* each part and a separator, and the end */
    size_t size = strlen(base) + 1 +
                  (subdir1 ? strlen(subdir1) + 1 : 0) +
                  (subdir2 ? strlen(subdir2) + 1 : 0) +
                  strlen(name) + 1;
    char *path = vh_xmalloc(size);

    path[0] = '\0';
    vh_path_add(path, size, base);
    if (subdir1)
        vh_path_add(path, size, subdir1);
    if (subdir2)
        vh_path_add(path, size, subdir2);
    vh_strlcat(path, name, size);

    return path;
}


/************************************************************
 * movement keys on the tilted map
 ************************************************************/

/* The map is drawn turned by 45 degrees, so "up" on the screen is not
 * north.  This turns a movement key into the one that moves the hero the
 * way the key points on the screen.  num_pad says whether the digits or
 * the letters move; last_key is this function's memory between calls. */
int vh_rotate_key(int key, int num_pad, int no_rotation, int *last_key)
{
    static const char num_rotated[9] = {'2', '3', '6', '1', '5', '9', '4', '7', '8'};
    static const char letters[] = "bjnh.lyku";
    static const char letters_rotated[9] = {'j', 'n', 'l', 'b', '.', 'u', 'h', 'y', 'k'};
    int is_digit = (key >= '0' && key <= '9');
    int is_upper, lower, i;

    /* the digits after "n" are a count, not a direction */
    if (*last_key == 'n' && is_digit)
        return key;

    *last_key = key;

    if (no_rotation || key == '.')
        return key;

    if (num_pad)
    {
        /* 0 is not a direction */
        if (key >= '1' && key <= '9')
            return num_rotated[key - '1'];
    }
    else
    {
        /* bit 5 is the difference between a capital and a small letter */
        is_upper = !(key & (1 << 5));
        lower = key | (1 << 5);

        /* not strchr: it depends on the locale and can take ',' for '.' */
        for (i = 0; letters[i]; i++)
            if (letters[i] == lower)
                return letters_rotated[i] & ~(is_upper << 5);
    }

    return key;
}


/* a digit of the keypad as the letter that moves the same way, for games
 * that move with letters (num_pad off); with shift, the capital letter,
 * which runs */
int vh_keypad_to_letter(int key, int shift, int num_pad)
{
    static const char letter[9] = {'B', 'J', 'N', 'H', '.', 'L', 'Y', 'K', 'U'};

    /* 0 is not a direction */
    if (key < '1' || key > '9' || num_pad)
        return key;

    /* setting bit 5 makes the small letter */
    return letter[key - '1'] | (!shift << 5);
}


/************************************************************
 * the messages the game has shown
 ************************************************************/

/* A ring of the last V_MESSAGEBUF_SIZE messages and the turn each came
 * on.  "top" is the newest; "cur" is the one the message area shows as
 * its last line, which is older than top while the player looks back. */
static char **vh_messages_buf = NULL;
static int *vh_messages_ages = NULL;
static int vh_messages_cur, vh_messages_top;


static int vh_messages_wrap(int index)
{
    index %= V_MESSAGEBUF_SIZE;
    return (index < 0) ? index + V_MESSAGEBUF_SIZE : index;
}


/* take in a message; it becomes the one that is shown */
void vh_messages_put(const char *str, int turn)
{
    if (!str)
        return;

    if (!vh_messages_buf)
    {
        vh_messages_buf = vh_xcalloc(V_MESSAGEBUF_SIZE, sizeof(char *));
        vh_messages_ages = vh_xcalloc(V_MESSAGEBUF_SIZE, sizeof(int));
        vh_messages_top = -1;
    }

    vh_messages_top = vh_messages_wrap(vh_messages_top + 1);
    vh_messages_cur = vh_messages_top;

    /* gone round: the oldest one makes way */
    free(vh_messages_buf[vh_messages_top]);

    vh_messages_buf[vh_messages_top] = vh_xstrdup(str);
    vh_messages_ages[vh_messages_top] = turn;
}


/* show the message that is "first" messages before the newest */
void vh_messages_setshown(int first)
{
    vh_messages_cur = vh_messages_wrap(vh_messages_top - first);
}


int vh_messages_getshown(void)
{
    return vh_messages_wrap(vh_messages_top - vh_messages_cur);
}


/* the message that is offset messages before the one shown (after it, for
 * a negative offset) and the turn it came on, or NULL if there is none */
char *vh_messages_get(int offset, int *age)
{
    int msg_id;

    if (age)
        *age = 0;

    if (!vh_messages_buf || offset >= V_MESSAGEBUF_SIZE || offset <= -V_MESSAGEBUF_SIZE)
        return NULL;

    msg_id = vh_messages_wrap(vh_messages_cur - offset);
    if (!vh_messages_buf[msg_id])
        return NULL;

    if (age)
        *age = vh_messages_ages[msg_id];

    return vh_messages_buf[msg_id];
}


/* every message, oldest first: init starts over, NULL marks the end */
char *vh_messages_oldest(int init)
{
    static int remaining = 0;
    int msg_id;

    if (!vh_messages_buf)
        return NULL;

    if (init)
        remaining = V_MESSAGEBUF_SIZE;

    while (remaining > 0)
    {
        remaining--;
        msg_id = vh_messages_wrap(vh_messages_top - remaining);
        if (vh_messages_buf[msg_id])
            return vh_messages_buf[msg_id];
    }

    return NULL;
}


void vh_messages_destroy(void)
{
    int i;

    if (!vh_messages_buf)
        return;

    for (i = 0; i < V_MESSAGEBUF_SIZE; i++)
        free(vh_messages_buf[i]);

    free(vh_messages_buf);
    free(vh_messages_ages);
    vh_messages_buf = NULL;
    vh_messages_ages = NULL;
    vh_messages_cur = vh_messages_top = 0;
}
