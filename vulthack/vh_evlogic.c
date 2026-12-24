/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Daniel Thaler, 2006, 2008                        */

/*
 * What an input event means to each kind of window; see vh_evlogic.h.
 *
 * This file must not call SDL or the game: it handles keys, positions and
 * struct window as data.  It is built into the game and also into the unit
 * tests in tests/.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "vh_evlogic.h"
#include "vh_win_event.h"
#include "vh_maplogic.h"


/************************************************************
 * the main screen
 ************************************************************/

/* A button of one of the toolbars was clicked.  For VH_TOOLBAR_KEY, *key
 * is the command for the game, and *answer is the answer to the question
 * that command will ask, or 0. */
int vh_toolbar_button(int menu_id, int *key, int *answer)
{
    *key = 0;
    *answer = 0;

    switch (menu_id)
    {
        case V_HOTSPOT_BUTTON_LOOK:
            /* "/", and yes, pick a square on the map */
            *key = '/';
            *answer = 'y';
            return VH_TOOLBAR_KEY;

        case V_HOTSPOT_BUTTON_EXTENDED:    *key = '#';  return VH_TOOLBAR_KEY;
        case V_HOTSPOT_BUTTON_SPELLBOOK:   *key = 'Z';  return VH_TOOLBAR_KEY;
        case V_HOTSPOT_BUTTON_INVENTORY:   *key = 'i';  return VH_TOOLBAR_KEY;
        case V_HOTSPOT_BUTTON_DISCOVERIES: *key = '\\'; return VH_TOOLBAR_KEY;
        case V_HOTSPOT_BUTTON_OPTIONS:     *key = 'O';  return VH_TOOLBAR_KEY;
        case V_HOTSPOT_BUTTON_HELP:        *key = '?';  return VH_TOOLBAR_KEY;

        case V_HOTSPOT_BUTTON_MAP:         return VH_TOOLBAR_MAP;
        case V_HOTSPOT_BUTTON_MESSAGES:    return VH_TOOLBAR_MESSAGES;
        case V_HOTSPOT_BUTTON_IFOPTIONS:   return VH_TOOLBAR_IFOPTIONS;

        default: return VH_TOOLBAR_NOTHING;
    }
}


/* A key was pressed on the main screen.  A few keys belong to the
 * interface; for VH_LEVEL_MACRO, *macro is which of the six (0 to 5). */
int vh_level_key(const vh_keysym *keysym, int *macro)
{
    int both = (keysym->mod & VHKMOD_SHIFT) && (keysym->mod & VHKMOD_CTRL);

    *macro = -1;

    switch (keysym->sym)
    {
        case VHK_TAB:
            return VH_LEVEL_MAP;

        case VHK_F1: case VHK_F2: case VHK_F3:
        case VHK_F4: case VHK_F5: case VHK_F6:
            *macro = keysym->sym - VHK_F1;
            return VH_LEVEL_MACRO;

        /* ctrl+shift+o opens the interface options */
        case VHK_o:
            return both ? VH_LEVEL_IFOPTIONS : VH_LEVEL_PASS;

        /* ctrl+shift+p shows the message log */
        case VHK_p:
            return both ? VH_LEVEL_MESSAGES : VH_LEVEL_PASS;

        default:
            return VH_LEVEL_PASS;
    }
}


/* Play a macro: returns its first key, for the game to have now, and puts
 * the rest on the event stack so that the game gets them in order. */
int vh_macro_play(const char *macro, int rtype)
{
    int i;

    for (i = (int) strlen(macro) - 1; i > 0; i--)
        vh_eventstack_add(macro[i], -1, -1, rtype);

    return macro[0];
}


/* The mouse has rested for hover_ms on one of the hotspots along the edges
 * of the map: move the view that way, the faster the longer it rests, and
 * keep it on the map (0 to max_x, 0 to max_y). */
void vh_edge_scroll(int hotspot, int hover_ms, int *view_x, int *view_y,
                    int max_x, int max_y)
{
    int increment = (hover_ms / 500) + 1;

    /* up on the screen is towards the map's corner (0,0): both less */
    switch (hotspot)
    {
        case V_HOTSPOT_SCROLL_UPLEFT:
            *view_x -= increment; break;
        case V_HOTSPOT_SCROLL_UP:
            *view_x -= increment; *view_y -= increment; break;
        case V_HOTSPOT_SCROLL_UPRIGHT:
            *view_y -= increment; break;
        case V_HOTSPOT_SCROLL_LEFT:
            *view_x -= increment; *view_y += increment; break;
        case V_HOTSPOT_SCROLL_RIGHT:
            *view_x += increment; *view_y -= increment; break;
        case V_HOTSPOT_SCROLL_DOWNLEFT:
            *view_y += increment; break;
        case V_HOTSPOT_SCROLL_DOWN:
            *view_x += increment; *view_y += increment; break;
        case V_HOTSPOT_SCROLL_DOWNRIGHT:
            *view_x += increment; break;
        default: break;
    }

    if (*view_x < 0) *view_x = 0;
    if (*view_y < 0) *view_y = 0;
    if (*view_x > max_x) *view_x = max_x;
    if (*view_y > max_y) *view_y = max_y;
}


/* the map window has a new size: put a hotspot back along its edge.  The
 * hotspots are 20 wide, and the corners are 20 by 20. */
void vh_edge_hotspot_resize(struct window *hotspot, int map_w, int map_h)
{
    switch (hotspot->menu_id)
    {
        /* case V_HOTSPOT_SCROLL_UPLEFT: never needs updating on resize */

        case V_HOTSPOT_SCROLL_UP:
            hotspot->w = map_w - 40;
            break;

        case V_HOTSPOT_SCROLL_UPRIGHT:
            hotspot->x = map_w - 20;
            break;

        case V_HOTSPOT_SCROLL_LEFT:
            hotspot->h = map_h - 40;
            break;

        case V_HOTSPOT_SCROLL_RIGHT:
            hotspot->h = map_h - 40;
            hotspot->x = map_w - 20;
            break;

        case V_HOTSPOT_SCROLL_DOWNLEFT:
            hotspot->y = map_h - 20;
            break;

        case V_HOTSPOT_SCROLL_DOWN:
            hotspot->y = map_h - 20;
            hotspot->w = map_w - 40;
            break;

        case V_HOTSPOT_SCROLL_DOWNRIGHT:
            hotspot->x = map_w - 20;
            hotspot->y = map_h - 20;
            break;

        default: break;
    }
}


/* The map square under the mouse on the parchment map, whose window is at
 * (abs_x, abs_y) and which shows each square as a symbol of symbol_w by
 * symbol_h pixels.  (-1,-1) if the mouse is not on a square. */
point vh_parchment_to_map(point mouse, int abs_x, int abs_y,
                          int symbol_w, int symbol_h, int map_w, int map_h)
{
    point mappos;
    int px = mouse.x - abs_x - 39;
    int py = mouse.y - abs_y - 91;

    mappos.x = px / symbol_w;
    mappos.y = py / symbol_h;

    /* column 0 of the map is never used */
    if (px < 0 || py < 0 ||
        mappos.x < 1 || mappos.x >= map_w ||
        mappos.y < 0 || mappos.y >= map_h)
    {
        mappos.x = -1;
        mappos.y = -1;
    }

    return mappos;
}


/* The map square under the mouse on the minimap, whose window is at
 * (abs_x, abs_y) and shown enlarged by scale.  Returns 0 if the mouse is
 * beside the map. */
int vh_minimap_to_map(point mouse, int abs_x, int abs_y, int scale,
                      int map_w, int map_h, point *mappos)
{
    int offs_x, offs_y;

    if (scale < 1)
        scale = 1;

    offs_x = mouse.x - abs_x - scale * VH_MINIMAP_X0;
    offs_y = mouse.y - abs_y - scale * VH_MINIMAP_Y0;

    mappos->x = ( offs_x + 2*offs_y)/(4 * scale);
    mappos->y = (-offs_x + 2*offs_y)/(4 * scale);

    return !(mappos->x < 1 || mappos->x >= map_w ||
             mappos->y < 0 || mappos->y >= map_h);
}


/************************************************************
 * dialogs
 ************************************************************/

/* find the default button */
struct window *vh_find_default_button(struct window *parent)
{
    struct window *child;

    for (child = parent->first_child; child; child = child->sib_next)
        if (child->is_default && child->v_type == V_WINTYPE_BUTTON)
            return child;

    return NULL;
}


/* A key was pressed in a dialog that offers a few answers, each a button
 * with a key.  Returns the answer, or 0 if the key is not one. */
int vh_choices_key(struct window *dialog, const vh_keysym *keysym)
{
    struct window *button;

    switch (keysym->sym)
    {
        case VHK_KP_ENTER:
        case VHK_RETURN:
            button = vh_find_default_button(dialog);
            return button ? (char) button->accelerator : 0;

        /* escape is "quit" where that is offered, or else "no" */
        case VHK_ESCAPE:
            if (vh_accel_to_win(dialog, 'q'))
                return 'q';
            if (vh_accel_to_win(dialog, 'n'))
                return 'n';
            return 0;

        default:
            if (keysym->unicode && vh_accel_to_win(dialog, (char) keysym->unicode))
                return (char) keysym->unicode;
            return 0;
    }
}


/* A click in the direction dialog, at (dx, dy) from the centre of its
 * picture of arrows, which is w by h.  Returns the direction as a digit
 * of the keypad, '.' for the middle, '<' or '>' for the stairs in two of
 * the corners, or 0 for a click on none of them. */
int vh_direction_from_click(int dx, int dy, int w, int h)
{
    static const char dirkeys[3][3] = {{'8', '9', '6'},
                                       {'7', '.', '3'},
                                       {'4', '1', '2'}};
    int dir_x, dir_y;
    int choice = 0;

    /* the arrows lie as the squares of the map do around the hero */
    dir_x = V_MAP_YMOD * dx + V_MAP_XMOD * dy + V_MAP_XMOD * V_MAP_YMOD;
    dir_x = dir_x / (2 * V_MAP_XMOD * V_MAP_YMOD) - (dir_x < 0);
    dir_y = -V_MAP_YMOD * dx + V_MAP_XMOD * dy + V_MAP_XMOD * V_MAP_YMOD;
    dir_y = dir_y / (2 * V_MAP_XMOD * V_MAP_YMOD) - (dir_y < 0);

    if (dir_y >= -1 && dir_y <= 1 && dir_x >= -1 && dir_x <= 1)
        choice = dirkeys[dir_y + 1][dir_x + 1];

    if (dir_x >= 2 && dx < w / 2 && dy < h / 2)
        choice = '>';

    if (dir_x <= -2 && dx > -w / 2 && dy > -h / 2)
        choice = '<';

    return choice;
}


/* A key was pressed in the dialog that takes any key and, before it, a
 * count.  converted is what the key gives the game (vh_convertkey), or 0.
 * Digits build up *count.  When the answer is a key with a count, the
 * answer is the count's first digit and the rest, and the key, go on the
 * event stack. */
int vh_anykey_key(struct window *dialog, const vh_keysym *keysym,
                  int converted, int *count, int rtype, char *answer)
{
    char buffer[16];
    int i;

    switch (keysym->sym)
    {
        case VHK_ESCAPE:
            *answer = '\033';
            return VH_ANYKEY_ANSWER;

        case VHK_BACKSPACE:
            *count = *count / 10;
            return VH_ANYKEY_COUNT;

        default: break;
    }

    /* was it the key of one of the buttons? */
    if (keysym->unicode && vh_accel_to_win(dialog, keysym->unicode))
    {
        *answer = keysym->unicode;
        return VH_ANYKEY_ANSWER;
    }

    if (!converted)
        /* a function key, or shift on its own */
        return VH_ANYKEY_NOTHING;

    if (isdigit(converted))
    {
        if (*count < 100000)
            *count = *count * 10 + (converted - '0');
        return VH_ANYKEY_COUNT;
    }

    if (*count)
    {
        memset(buffer, 0, sizeof buffer);
        snprintf(buffer, sizeof buffer, "%d", *count);
        vh_eventstack_add(converted, -1, -1, rtype);
        for (i = sizeof buffer - 1; i > 0; i--)
            if (buffer[i])
                vh_eventstack_add(buffer[i], -1, -1, rtype);

        converted = buffer[0];
    }

    *answer = converted;
    return VH_ANYKEY_ANSWER;
}


/* does this key close a box that only shows a message? */
int vh_messagebox_key_closes(int sym)
{
    return sym == VHK_RETURN || sym == VHK_KP_ENTER ||
           sym == VHK_ESCAPE || sym == VHK_SPACE;
}


/* A key was pressed in a text field whose text has room for size
 * characters with the end.  fits says whether the field is wide enough
 * for one more character. */
int vh_input_key(char *text, size_t size, const vh_keysym *keysym, int fits)
{
    size_t len = strlen(text);

    switch (keysym->sym)
    {
        case VHK_KP_ENTER:
        case VHK_RETURN:
            return VH_INPUT_DONE;

        case VHK_ESCAPE:
            return VH_INPUT_CANCEL;

        case VHK_BACKSPACE:
            if (len == 0)
                return VH_INPUT_UNCHANGED;
            text[len - 1] = '\0';
            return VH_INPUT_CHANGED;

        default:
            if (len + 1 >= size || !fits ||
                keysym->unicode <= 0 || keysym->unicode > 0x7e ||
                !isprint(keysym->unicode))
                return VH_INPUT_UNCHANGED;
            text[len] = (char) keysym->unicode;
            text[len + 1] = '\0';
            return VH_INPUT_CHANGED;
    }
}


/* A key was pressed in a dropdown.  An entry can have a key of its own;
 * any other key closes the dropdown, but not shift and its like, which are
 * the start of a capital letter. */
int vh_dropdown_key(struct window *menu, const vh_keysym *keysym, int *id)
{
    struct window *button;

    *id = 0;

    if (vh_key_is_modifier(keysym->sym))
        return VH_DROPDOWN_IGNORE;

    for (button = menu->first_child; button; button = button->sib_next)
    {
        if (button->accelerator &&
            keysym->unicode == (unsigned char) button->accelerator)
        {
            *id = button->menu_id;
            return VH_DROPDOWN_PICK;
        }
    }

    return VH_DROPDOWN_CANCEL;
}


/************************************************************
 * menus and lists of items
 ************************************************************/

/* the menu command a character stands for, if the menu itself has no
 * entry with that key */
static int vh_menu_char_command(int key)
{
    switch (key)
    {
        case VH_MENUKEY_PREVIOUS_PAGE: return VH_MENU_PAGE_UP;
        case VH_MENUKEY_NEXT_PAGE:     return VH_MENU_PAGE_DOWN;
        case VH_MENUKEY_FIRST_PAGE:    return VH_MENU_FIRST_PAGE;
        case VH_MENUKEY_LAST_PAGE:     return VH_MENU_LAST_PAGE;
        case VH_MENUKEY_SELECT_ALL:    return VH_MENU_SELECT_ALL;
        case VH_MENUKEY_UNSELECT_ALL:  return VH_MENU_UNSELECT_ALL;
        case VH_MENUKEY_INVERT_ALL:    return VH_MENU_INVERT_ALL;
        case VH_MENUKEY_SELECT_PAGE:   return VH_MENU_SELECT_PAGE;
        case VH_MENUKEY_UNSELECT_PAGE: return VH_MENU_UNSELECT_PAGE;
        case VH_MENUKEY_INVERT_PAGE:   return VH_MENU_INVERT_PAGE;
        case VH_MENUKEY_SEARCH:        return VH_MENU_SEARCH;
        default:                       return VH_MENU_NOTHING;
    }
}


static int vh_menu_cmd_is_selection(int cmd)
{
    return cmd >= VH_MENU_SELECT_ALL && cmd <= VH_MENU_INVERT_PAGE;
}


/* A key was pressed in a menu.  *key is set for VH_MENU_DIGIT and
 * VH_MENU_PICK.
 *
 * A key that picks an entry of this menu is not a menu command: ':' is
 * "Look" in the loot menu, not a search.  A digit is always part of a
 * count. */
int vh_menu_key(struct window *menu, const vh_keysym *keysym, int *key)
{
    int cmd;

    *key = keysym->unicode;

    switch (keysym->sym)
    {
        case VHK_RETURN:
        case VHK_KP_ENTER:
            return VH_MENU_ACCEPT;

        case VHK_SPACE:
        case VHK_ESCAPE:
            return VH_MENU_CLOSE;

        case VHK_PAGEUP:   return VH_MENU_PAGE_UP;
        case VHK_PAGEDOWN: return VH_MENU_PAGE_DOWN;
        case VHK_HOME:     return VH_MENU_FIRST_PAGE;
        case VHK_END:      return VH_MENU_LAST_PAGE;

        case VHK_KP2:
        case VHK_DOWN:
            return VH_MENU_LINE_DOWN;

        case VHK_KP8:
        case VHK_UP:
            return VH_MENU_LINE_UP;

        case VHK_BACKSPACE:
            return VH_MENU_COUNT_BACKSPACE;

        default: break;
    }

    if (!*key)
        /* a function key, or shift on its own */
        return VH_MENU_NOTHING;

    if (*key >= '0' && *key <= '9')
        return VH_MENU_DIGIT;

    if (vh_accel_to_win(menu, *key))
        return VH_MENU_PICK;

    if (*key == '?' && vh_menu_has_long_texts(menu))
        return VH_MENU_DETAILS;

    cmd = vh_menu_char_command(*key);

    /* there is nothing to select several of where one is picked */
    if (vh_menu_cmd_is_selection(cmd) && menu->select_how == VH_PICK_ONE)
        return VH_MENU_NOTHING;

    return cmd;
}


/* The same for a list of items, which is laid out in columns and scrolls
 * sideways: VH_MENU_LINE_UP and VH_MENU_PAGE_UP both mean one column back.
 * The count belongs to the item that was toggled last, so a digit counts
 * only when there is such an item; otherwise it can be an entry's key.
 * '-' is "bare hands" in the list of things to wield, not "unselect all". */
int vh_objwin_key(struct window *list, const vh_keysym *keysym, int *key)
{
    struct window *last = list->pd.ow_lasttoggled;
    int cmd;

    *key = keysym->unicode;

    switch (keysym->sym)
    {
        case VHK_RETURN:
        case VHK_KP_ENTER:
            return VH_MENU_ACCEPT;

        case VHK_SPACE:
        case VHK_ESCAPE:
            return VH_MENU_CLOSE;

        case VHK_HOME:     return VH_MENU_FIRST_PAGE;
        case VHK_END:      return VH_MENU_LAST_PAGE;

        case VHK_PAGEDOWN:
        case VHK_KP2:
        case VHK_DOWN:
        case VHK_RIGHT:
            return VH_MENU_LINE_DOWN;

        case VHK_PAGEUP:
        case VHK_KP8:
        case VHK_UP:
        case VHK_LEFT:
            return VH_MENU_LINE_UP;

        case VHK_BACKSPACE:
            return VH_MENU_COUNT_BACKSPACE;

        default: break;
    }

    if (!*key)
        return VH_MENU_NOTHING;

    if (vh_accel_to_win(list, *key))
    {
        if (*key >= '0' && *key <= '9' && last && last->pd.count < 1000000)
            return VH_MENU_DIGIT;
        return VH_MENU_PICK;
    }

    cmd = vh_menu_char_command(*key);

    if (vh_menu_cmd_is_selection(cmd) && list->select_how == VH_PICK_ONE)
        return VH_MENU_NOTHING;

    if (cmd == VH_MENU_NOTHING &&
        *key >= '0' && *key <= '9' && last && last->pd.count < 1000000)
        return VH_MENU_DIGIT;

    return cmd;
}


/* does this menu have entries with a long text besides the short one? */
int vh_menu_has_long_texts(struct window *menu)
{
    struct window *winelem;

    for (winelem = menu->first_child; winelem; winelem = winelem->sib_next)
        if (winelem->alt_caption)
            return 1;

    return 0;
}


/* show the long texts of the entries in place of the short ones, or the
 * short ones again */
void vh_menu_swap_texts(struct window *menu)
{
    struct window *winelem;
    char *tmp;

    for (winelem = menu->first_child; winelem; winelem = winelem->sib_next)
        if (winelem->alt_caption)
        {
            tmp = winelem->caption;
            winelem->caption = winelem->alt_caption;
            winelem->alt_caption = tmp;
        }

    menu->long_texts = !menu->long_texts;
}


/* An entry was picked.  Where one is picked, the others are let go; where
 * any number are, the entry changes sides.  count is how many of it are
 * wanted, or -1 for all. */
void vh_select_option(struct window *menu, struct window *target, int count)
{
    struct window *winelem;

    if (menu->select_how == VH_PICK_ONE)
    {
        /* unselect everything else */
        for (winelem = menu->first_child; winelem; winelem = winelem->sib_next)
        {
            winelem->selected = 0;
            winelem->pd.count = -1;
        }
        target->selected = 1;
    }
    else
        target->selected = !target->selected;

    if (target->selected)
        target->pd.count = count;
}


/* Select, unselect or invert all entries (windows of item_type) of a menu,
 * or those on the page that is showing.  cmd is one of the six
 * VH_MENU_*SELECT* and VH_MENU_INVERT_* commands.  Returns 0, and does
 * nothing, where only one can be picked. */
int vh_select_many(struct window *menu, int item_type, int cmd)
{
    struct window *winelem;
    int page = (cmd == VH_MENU_SELECT_PAGE || cmd == VH_MENU_UNSELECT_PAGE ||
                cmd == VH_MENU_INVERT_PAGE);

    if (!vh_menu_cmd_is_selection(cmd) || menu->select_how == VH_PICK_ONE)
        return 0;

    for (winelem = menu->first_child; winelem; winelem = winelem->sib_next)
    {
        if ((int) winelem->v_type != item_type || (page && !winelem->visible))
            continue;

        if (cmd == VH_MENU_INVERT_ALL || cmd == VH_MENU_INVERT_PAGE)
            winelem->selected = !winelem->selected;
        else
            winelem->selected = (cmd == VH_MENU_SELECT_ALL ||
                                 cmd == VH_MENU_SELECT_PAGE);
        winelem->pd.count = -1;
    }

    return 1;
}


/* the first entry of a menu whose text contains this text; with
 * scrollable_only, the first that scrolls with the list */
struct window *vh_find_caption(struct window *menu, const char *text,
                               int scrollable_only)
{
    struct window *winelem;

    for (winelem = menu->first_child; winelem; winelem = winelem->sib_next)
        if (winelem->caption && strstr(winelem->caption, text) &&
            (winelem->scrollable || !scrollable_only))
            return winelem;

    return NULL;
}


/* The player was asked what to look for in a menu.  answered says whether
 * the question was answered (Enter) or dismissed (Escape); text is what
 * was typed until then.  Returns whether to search at all, and in *found
 * the entry to go to, NULL if there is none.  A dismissed question
 * searches for nothing, whatever was typed. */
int vh_menu_search(struct window *menu, int answered, const char *text,
                   int scrollable_only, struct window **found)
{
    *found = NULL;

    if (!answered)
        return 0;

    *found = vh_find_caption(menu, text, scrollable_only);
    return 1;
}


/* A click on a scrollbar at the height mouse_y.  The bar's track runs from
 * top to bottom, between the two buttons; its indicator is indicator_h
 * tall and stands at scrollpos (0 to VH_SCROLLPOS_MAX).  For a click
 * beside the indicator, *newpos is the position to scroll to. */
int vh_scrollbar_click(int mouse_y, int top, int bottom, int indicator_h,
                       int scrollpos, int *newpos)
{
    int range = bottom - top - indicator_h;
    int indicator_y = (range * scrollpos) / (double) VH_SCROLLPOS_MAX;

    *newpos = scrollpos;

    if (mouse_y <= top)
        return VH_SCROLLBAR_UP;

    if (mouse_y >= bottom)
        return VH_SCROLLBAR_DOWN;

    if (range <= 0)
        return VH_SCROLLBAR_INDICATOR;

    /* above the indicator */
    if (mouse_y <= top + indicator_y)
    {
        *newpos = (mouse_y - top) * (double) VH_SCROLLPOS_MAX / range;
        return VH_SCROLLBAR_JUMP;
    }

    /* below it */
    if (mouse_y >= top + indicator_h + indicator_y)
    {
        *newpos = (mouse_y - top - indicator_h) * (double) VH_SCROLLPOS_MAX / range;
        return VH_SCROLLBAR_JUMP;
    }

    return VH_SCROLLBAR_INDICATOR;
}


/* Scroll a menu.  Depending on scrolltype, scrolldir is a direction (one
 * line or one page back if below 0, forward otherwise), a page number, or
 * a vertical pixel offset.  offset is where the list starts in the menu's
 * window, below the border and the title, and lineheight is the height of
 * a line of the menu's font.
 *
 * The menu's scrollbar gets the new position; the entries are moved when
 * the menu is drawn.  Returns 0, and does nothing, if the menu has no
 * scrollbar: this is called for those too, if a scrolling key is pressed
 * or the mouse wheel is turned over them. */
int vh_menu_scroll(struct window *win, int offset, int lineheight,
                   int scrolltype, int scrolldir)
{
    struct window *child, *firstvisible, *scrollbar;
    int height = 0;
    int scroll_top, viewheight;

    scroll_top = offset;

    firstvisible = NULL;
    scrollbar = NULL;

    /* find the first visible child (menu item or text item),
     * the maximum menu height and the menu's scrollbar */
    for (child = win->first_child; child; child = child->sib_next)
    {
        if (child->scrollable)
        {
            if (child->visible && !firstvisible)
                firstvisible = child;

            height = (height > (child->y + child->h)) ? height : (child->y + child->h);
        }

        if (child->v_type == V_WINTYPE_SCROLLBAR)
            scrollbar = child;
    }

    if (!scrollbar)
        return 0;

    height += lineheight;
    height -= offset;

    /* the scrollbar is exactly as tall as the visible part of the list */
    viewheight = scrollbar->h;

    /* nothing to scroll: all of it shows */
    if (height <= viewheight)
        return 0;

    switch (scrolltype)
    {
        case V_SCROLL_LINE_REL:
            if (!firstvisible)
                return 0;

            if (scrolldir < 0)
            {
                if (firstvisible->sib_prev && firstvisible->sib_prev->scrollable)
                    scroll_top = firstvisible->sib_prev->y;
            }
            else
            {
                if (firstvisible->sib_next && firstvisible->sib_next->scrollable &&
                    (firstvisible->y-offset < height - viewheight))
                    scroll_top = firstvisible->sib_next->y;
                else
                    scroll_top = firstvisible->y;
            }
            break;

        case V_SCROLL_PAGE_REL:
            if (!firstvisible)
                return 0;

            child = firstvisible;
            if (scrolldir < 0)
            {
                /* back to the line that is a view's height above, or to
                 * the first line */
                while (child->sib_prev && child->sib_prev->scrollable &&
                       child->y > (firstvisible->y - viewheight))
                    child = child->sib_prev;

                /* gone too far by part of a line: the one after it */
                if (child->y < (firstvisible->y - viewheight) && child != firstvisible)
                    child = child->sib_next;

                scroll_top = child->y;
            }
            else
            {
                while (child->sib_next && child->scrollable &&
                       child->y < (firstvisible->y + viewheight) &&
                       (child->y-offset < height - viewheight))
                    child = child->sib_next;

                if (child->y > (firstvisible->y + viewheight) && child->sib_prev)
                    scroll_top = child->sib_prev->y;
                else
                    scroll_top = child->y;
            }
            break;

        case V_SCROLL_PAGE_ABS:
        case V_SCROLL_PIXEL_ABS:
            scroll_top = viewheight * scrolldir;

            if (scrolltype == V_SCROLL_PIXEL_ABS)
                scroll_top = scrolldir - offset;

            /* find the first menuitem */
            child = win->first_child;
            while (child->sib_next && !child->scrollable)
                child = child->sib_next;

            while (child->sib_next && ((child->y - offset) < scroll_top) &&
                   child->scrollable && (child->y-offset < height - viewheight))
                child = child->sib_next;

            if (child->y - offset > scroll_top && child->sib_prev)
                child = child->sib_prev;

            scroll_top = child->y;
            break;

        default:
            return 0;
    }

    scrollbar->pd.scrollpos = ((scroll_top - offset) * (double) VH_SCROLLPOS_MAX /
                               (height - viewheight));

    return 1;
}


/* is this child of a list of items one of its rows? */
static int vh_objwin_is_row(const struct window *winelem)
{
    return winelem->v_type == V_WINTYPE_OBJITEM ||
           winelem->v_type == V_WINTYPE_OBJITEMHEADER;
}


/* Show a list of items from column newpos on, or as near to that as there
 * are columns: place its rows, and show the buttons for the page before
 * and the page after only where there is one.  The rows start at
 * (left, top) in the list's window. */
void vh_objwin_scroll(struct window *win, int newpos, int left, int top)
{
    struct window *winelem;
    int itemcount = 0;
    int itemcol;

    if (newpos + win->pd.ow_vcols > win->pd.ow_ncols)
        newpos = win->pd.ow_ncols - win->pd.ow_vcols;
    if (newpos < 0)
        newpos = 0;

    win->pd.ow_firstcol = newpos;

    for (winelem = win->first_child; winelem; winelem = winelem->sib_next)
    {
        if (vh_objwin_is_row(winelem) && win->pd.ow_vrows > 0)
        {
            itemcol = (itemcount / win->pd.ow_vrows);

            winelem->x = (itemcol - newpos) * (V_LISTITEM_WIDTH + 4) + left;
            winelem->y = (itemcount % win->pd.ow_vrows) * V_LISTITEM_HEIGHT + top;

            winelem->visible = (itemcol >= newpos && itemcol < newpos + win->pd.ow_vcols);

            itemcount++;
        }

        if (winelem->v_type == V_WINTYPE_BUTTON)
        {
            if (winelem->menu_id == V_INV_PREVPAGE)
                winelem->visible = (newpos != 0);
            else if (winelem->menu_id == V_INV_NEXTPAGE)
                winelem->visible = (newpos + win->pd.ow_vcols < win->pd.ow_ncols);
        }
    }
}


/* the column of a list of items that this row is in; 0 if it is not one */
int vh_objwin_column(struct window *list, struct window *item)
{
    struct window *winelem;
    int itemcount = 0;

    if (list->pd.ow_vrows <= 0)
        return 0;

    for (winelem = list->first_child; winelem; winelem = winelem->sib_next)
    {
        if (winelem == item)
            return itemcount / list->pd.ow_vrows;
        if (vh_objwin_is_row(winelem))
            itemcount++;
    }

    return 0;
}


/* A list of items remembers the row that was toggled last: a count that
 * is typed belongs to it, and a click with shift selects from it to the
 * row clicked.  item may be NULL, for none. */
void vh_objwin_set_toggled(struct window *list, struct window *item)
{
    if (list->pd.ow_lasttoggled)
        list->pd.ow_lasttoggled->last_toggled = 0;

    list->pd.ow_lasttoggled = item;

    if (item)
        item->last_toggled = 1;
}


/* select the rows from the one toggled last to target, both included */
void vh_objwin_select_range(struct window *list, struct window *target)
{
    struct window *winelem;
    struct window *last = list->pd.ow_lasttoggled;
    int selectme = 0;

    if (!last)
        return;

    for (winelem = list->first_child; winelem; winelem = winelem->sib_next)
    {
        if (winelem == target || winelem == last)
        {
            /* whichever of the two comes first starts the range, and the
             * other ends it; if they are the same row, it is the range */
            selectme = !selectme && target != last;
            winelem->selected = 1;
            winelem->pd.count = -1;
        }

        if (selectme && winelem->v_type == V_WINTYPE_OBJITEM)
        {
            winelem->selected = 1;
            winelem->pd.count = -1;
        }
    }
}


/* a digit was typed: it is part of the count of the row toggled last.
 * Returns 0 if there is no such row, or its count is long enough. */
int vh_objwin_count_digit(struct window *list, int digit)
{
    struct window *last = list->pd.ow_lasttoggled;

    if (!last || digit < '0' || digit > '9' || last->pd.count >= 1000000)
        return 0;

    /* -1 is "all of them" */
    if (last->pd.count == -1)
        last->pd.count = 0;
    last->pd.count = last->pd.count * 10 + (digit - '0');

    return 1;
}


void vh_objwin_count_backspace(struct window *list)
{
    struct window *last = list->pd.ow_lasttoggled;

    if (last)
        last->pd.count = last->pd.count / 10;
}


/* A key was pressed in a list that is only shown: the keys that scroll
 * the list or search it work the list, any other key that types
 * something closes it. */
int vh_inventory_key(const vh_keysym *keysym)
{
    switch (keysym->sym)
    {
        case VHK_HOME:
        case VHK_END:
        case VHK_PAGEDOWN:
        case VHK_KP2:
        case VHK_DOWN:
        case VHK_PAGEUP:
        case VHK_KP8:
        case VHK_UP:
        case VHK_LEFT:
        case VHK_RIGHT:
            return VH_INVENTORY_LIST;

        default: break;
    }

    switch (keysym->unicode)
    {
        case VH_MENUKEY_PREVIOUS_PAGE:
        case VH_MENUKEY_NEXT_PAGE:
        case VH_MENUKEY_FIRST_PAGE:
        case VH_MENUKEY_LAST_PAGE:
        case VH_MENUKEY_SEARCH:
            return VH_INVENTORY_LIST;

        case 0:
            return VH_INVENTORY_NOTHING;

        default:
            return VH_INVENTORY_CLOSE;
    }
}


/* The things to do with an item of the inventory, in the order they are
 * offered.  actions has room for V_INVACTION_COUNT; returns how many. */
int vh_invactions(const vh_invitem *item, int *actions)
{
    int n = 0;

    actions[n++] = V_INVACTION_APPLY;

    if (!item->worn)
    {
        /* if you can wear it there's no way you can eat or drink it */
        if (item->is_potion)
            actions[n++] = V_INVACTION_DRINK;
        actions[n++] = V_INVACTION_EAT;
    }

    actions[n++] = V_INVACTION_READ;

    if (item->is_wand)
        actions[n++] = V_INVACTION_ZAP;

    /* you could already be wearing it, then you can't wear it again */
    if (!item->worn && !item->is_wand)
    {
        if (!item->is_ring && !item->is_amulet)
            actions[n++] = V_INVACTION_WEAR;

        if (!item->is_armor)
            actions[n++] = V_INVACTION_PUT_ON;
    }

    actions[n++] = V_INVACTION_WIELD;

    if (item->worn)
        actions[n++] = V_INVACTION_REMOVE;
    else
        actions[n++] = V_INVACTION_DROP;

    if (!item->name_known)
        actions[n++] = V_INVACTION_NAME;

    return n;
}


const char *vh_invaction_label(int action)
{
    switch (action)
    {
        case V_INVACTION_APPLY:  return "Apply";
        case V_INVACTION_DRINK:  return "Drink";
        case V_INVACTION_EAT:    return "Eat";
        case V_INVACTION_READ:   return "Read";
        case V_INVACTION_ZAP:    return "Zap";
        case V_INVACTION_WEAR:   return "Wear";
        case V_INVACTION_PUT_ON: return "Put on";
        case V_INVACTION_WIELD:  return "Wield";
        case V_INVACTION_REMOVE: return "Remove";
        case V_INVACTION_DROP:   return "Drop";
        case V_INVACTION_NAME:   return "Name";
        default:                 return NULL;
    }
}


/* the game's command for one of these, where it is a single key that
 * then asks for the item; 0 for Remove and Name, which take more */
int vh_invaction_key(int action)
{
    switch (action)
    {
        case V_INVACTION_APPLY:  return 'a';
        case V_INVACTION_DRINK:  return 'q';
        case V_INVACTION_EAT:    return 'e';
        case V_INVACTION_READ:   return 'r';
        case V_INVACTION_ZAP:    return 'z';
        case V_INVACTION_WEAR:   return 'W';
        case V_INVACTION_PUT_ON: return 'P';
        case V_INVACTION_WIELD:  return 'w';
        case V_INVACTION_DROP:   return 'd';
        default:                 return 0;
    }
}
