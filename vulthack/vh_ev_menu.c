/* Copyright (c) Daniel Thaler, 2006, 2008                        */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * Event handlers: menus.
 *
 * The handlers do what an event calls for; what that is, they ask
 * vh_evlogic.c, which is unit tested.
 */

#include <ctype.h>

#include <SDL3/SDL.h>

#include "vh_win.h"
#include "vh_win_event.h"
#include "vh_evlogic.h"
#include "vh_sdl.h"
#include "vh_map.h"
#include "vh_mou.h"
#include "vh_txt.h"
#include "vh_main.h"
#include "vh_gfl.h"
#include "vh_opt.h"
#include "vh_gen.h"
#include "vh_tile.h"



/* vh_evlogic.c has the keys that work a menu under names of its own, so
 * that it can be built without the game */
#if VH_MENUKEY_FIRST_PAGE != MENU_FIRST_PAGE || \
    VH_MENUKEY_LAST_PAGE != MENU_LAST_PAGE || \
    VH_MENUKEY_NEXT_PAGE != MENU_NEXT_PAGE || \
    VH_MENUKEY_PREVIOUS_PAGE != MENU_PREVIOUS_PAGE || \
    VH_MENUKEY_SELECT_ALL != MENU_SELECT_ALL || \
    VH_MENUKEY_UNSELECT_ALL != MENU_UNSELECT_ALL || \
    VH_MENUKEY_INVERT_ALL != MENU_INVERT_ALL || \
    VH_MENUKEY_SELECT_PAGE != MENU_SELECT_PAGE || \
    VH_MENUKEY_UNSELECT_PAGE != MENU_UNSELECT_PAGE || \
    VH_MENUKEY_INVERT_PAGE != MENU_INVERT_PAGE || \
    VH_MENUKEY_SEARCH != MENU_SEARCH || \
    VH_PICK_ONE != PICK_ONE
#error "vh_evlogic.h and the game disagree about the menu keys"
#endif


/* scroll to a position; depending on scrolltype this is either
 * a direction (+- 1 line), a page number, or a vertical pixel offset */
static int vh_scrollto(struct window * win, int scrolltype, int scrolldir)
{
    /* the list starts below the border and the title */
    int offset = vh_winelem.border_top->h;

    if (win->caption)
        offset += 2 * vh_text_height(V_FONT_HEADLINE, win->caption);

    /* this can be called for menus without a scrollbar if a scrolling
     * hotkey is pressed or the mousewheel is used over the window */
    if (!vh_menu_scroll(win, offset, vh_get_lineheight(V_FONT_MENU),
                        scrolltype, scrolldir))
        return V_EVENT_HANDLED_NOREDRAW;

    win->need_redraw = 1;

    return V_EVENT_HANDLED_REDRAW;
}


int vh_menu_mousescroll(struct window* handler, struct window* target, int is_drag)
{
    point mouse = vh_get_mouse_pos();
    int scrollarea_top = target->abs_y + vh_winelem.scrollbutton_up->h;
    int scrollarea_bottom = target->abs_y + target->h - vh_winelem.scrollbutton_down->h;
    int scrollpos;

    switch (vh_scrollbar_click(mouse.y, scrollarea_top, scrollarea_bottom,
                               vh_winelem.scroll_indicator->h,
                               target->pd.scrollpos, &scrollpos))
    {
        /* click on the scroll-up button */
        case VH_SCROLLBAR_UP:
            if (!is_drag)
                return vh_scrollto(handler, V_SCROLL_LINE_REL, -1);
            break;

        /* click on the scroll-down button */
        case VH_SCROLLBAR_DOWN:
            if (!is_drag)
                return vh_scrollto(handler, V_SCROLL_LINE_REL, 1);
            break;

        /* click on the scrollbar above or below the indicator */
        case VH_SCROLLBAR_JUMP:
            target->pd.scrollpos = scrollpos;
            handler->need_redraw = 1;
            return V_EVENT_HANDLED_REDRAW;

        default:
            break;
    }

    return V_EVENT_HANDLED_NOREDRAW;
}


/* "?": show the long texts of the entries in place of the short ones, or
 * the short ones again */
static int vh_menu_toggle_texts(struct window * menu)
{
    /* the menu changes its size: off the screen with it first */
    vh_hide_window(menu);

    vh_menu_swap_texts(menu);

    vh_layout_menu(menu);
    menu->abs_x = menu->parent->abs_x + menu->x;
    menu->abs_y = menu->parent->abs_y + menu->y;

    menu->visible = 1;
    menu->need_redraw = 1;

    return V_EVENT_HANDLED_REDRAW;
}


/* an entry was picked, by a click or by its key */
static int vh_menu_pick(struct window * handler, struct window * target, void * result)
{
    vh_select_option(handler, target, handler->pd.count ? handler->pd.count : -1);
    handler->pd.count = 0;
    if (handler->select_how == PICK_ONE)
    {
        *(int*)result = V_MENU_ACCEPT;
        return V_EVENT_HANDLED_FINAL;
    }

    handler->need_redraw = 1;
    return V_EVENT_HANDLED_REDRAW;
}


/* event handler for scrollable menus */
int vh_eventh_menu(struct window* handler, struct window* target,
                         void* result, vh_input* event)
{
    struct window * winelem;
    point mouse, oldpos;
    int key, cmd;
    char str_to_find[V_INPUT_SIZE];

    /* menus use the normal cursor */
    if (event->type == VH_MOUSEMOTION)
    {
        vh_set_mcursor(V_CURSOR_NORMAL);

        if (event->motion.left_down)
        {
            mouse = vh_get_mouse_pos();
            oldpos.x = mouse.x + event->motion.xrel;
            oldpos.y = mouse.y + event->motion.yrel;
            winelem = vh_get_window_from_point(handler, oldpos);

            if (target->v_type == V_WINTYPE_SCROLLBAR && winelem == target)
                return vh_menu_mousescroll(handler, target, 1);

        }
    }

    /* handle clicks and wheel events */
    else if (event->type == VH_MOUSEBUTTONUP)
    {
        /* wheel up/down: scroll by one line */
        if (event->button.button == VH_BUTTON_WHEELUP)
            return vh_scrollto(handler, V_SCROLL_LINE_REL, -1);

        if (event->button.button == VH_BUTTON_WHEELDOWN)
            return vh_scrollto(handler, V_SCROLL_LINE_REL, 1);


        if (target == handler)
            /* clicks on the menu window itself are not interesting */
            return V_EVENT_HANDLED_NOREDRAW;


        /* click on an option / checkbox */
        if (target->v_type == V_WINTYPE_OPTION)
            return vh_menu_pick(handler, target, result);

        /* a click on the "?" button */
        else if (target->v_type == V_WINTYPE_BUTTON && target->menu_id == V_MENU_DETAILS)
            return vh_menu_toggle_texts(handler);

        /* a click on a button */
        else if (target->v_type == V_WINTYPE_BUTTON && target->menu_id)
        {
            *(int*)result = target->menu_id;
            return V_EVENT_HANDLED_FINAL;
        }


        /* a click on the scrollbar */
        else if (target->v_type == V_WINTYPE_SCROLLBAR)
            return vh_menu_mousescroll(handler, target, 0);

    }


    /* handle keyboard events */
    else if (event->type == VH_KEYDOWN)
    {
        handler->need_redraw = 1;

        cmd = vh_menu_key(handler, &event->key.keysym, &key);
        switch (cmd)
        {
            case VH_MENU_ACCEPT:
                *(int*)result = V_MENU_ACCEPT;
                return V_EVENT_HANDLED_FINAL;

            case VH_MENU_CLOSE:
                *(int*)result = (handler->content_is_text) ? V_MENU_ACCEPT : V_MENU_CANCEL;
                return V_EVENT_HANDLED_FINAL;

            case VH_MENU_LINE_DOWN:
                return vh_scrollto(handler, V_SCROLL_LINE_REL, 1);

            case VH_MENU_LINE_UP:
                return vh_scrollto(handler, V_SCROLL_LINE_REL, -1);

            case VH_MENU_PAGE_UP:
                return vh_scrollto(handler, V_SCROLL_PAGE_REL, -1);

            case VH_MENU_PAGE_DOWN:
                return vh_scrollto(handler, V_SCROLL_PAGE_REL, 1);

            case VH_MENU_FIRST_PAGE:
                return vh_scrollto(handler, V_SCROLL_PAGE_ABS, 0);

            case VH_MENU_LAST_PAGE:
                return vh_scrollto(handler, V_SCROLL_PAGE_ABS, 9999);

            /* the count for the entry that is picked next */
            case VH_MENU_COUNT_BACKSPACE:
                handler->pd.count = handler->pd.count / 10;
                break;

            case VH_MENU_DIGIT:
                handler->pd.count = handler->pd.count * 10 + (key - '0');
                break;

            case VH_MENU_DETAILS:
                return vh_menu_toggle_texts(handler);

            case VH_MENU_SELECT_ALL:
            case VH_MENU_UNSELECT_ALL:
            case VH_MENU_INVERT_ALL:
            case VH_MENU_SELECT_PAGE:
            case VH_MENU_UNSELECT_PAGE:
            case VH_MENU_INVERT_PAGE:
                vh_select_many(handler, V_WINTYPE_OPTION, cmd);
                handler->need_redraw = 1;
                return V_EVENT_HANDLED_REDRAW;

            case VH_MENU_SEARCH:
                str_to_find[0] = '\0';
                /* Escape leaves the menu where it is */
                if (vh_menu_search(handler,
                                   vh_get_input(-1, -1, "What are you looking for?",
                                                str_to_find, sizeof(str_to_find)),
                                   str_to_find, 1, &winelem) && winelem)
                    vh_scrollto(handler, V_SCROLL_PIXEL_ABS, winelem->y);
                handler->need_redraw = 1;
                return V_EVENT_HANDLED_REDRAW;

            /* the key of an entry */
            case VH_MENU_PICK:
                target = vh_accel_to_win(handler, key);
                if (!target)
                    break;

                /* if the selected element isn't visible bring it into view */
                if (handler->select_how != PICK_ONE && !target->visible)
                    vh_scrollto(handler, V_SCROLL_PIXEL_ABS, target->y);

                return vh_menu_pick(handler, target, result);

            default:
                break;
        }
    }
    else if (event->type == VH_VIDEORESIZE)
    {
        vh_layout_menu(handler);
        return V_EVENT_HANDLED_NOREDRAW;
    }

    return V_EVENT_HANDLED_NOREDRAW;
}
