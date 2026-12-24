/* Copyright (c) Daniel Thaler, 2006, 2008                        */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * Event handlers: lists of items, the inventory among them.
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


#define CTRL(c) (0x1f & (c))


/************************************************************
 * inventory handler
 ************************************************************/

/* scroll a list of items to the given column */
void vh_update_invscroll(struct window * win, int newpos)
{
    /* the rows start below the border and the title */
    int leftoffset = vh_winelem.border_left->w;
    int topoffset = vh_winelem.border_top->h;

    topoffset += vh_get_lineheight(V_FONT_HEADLINE)*2 + 2;

    vh_objwin_scroll(win, newpos, leftoffset, topoffset);
}


/* a right click on an item of a list that is only shown: offer the things
 * that can be done with it, and have the game do the one that is chosen */
static int vh_inventory_context_menu(struct window * target)
{
    int action = 0, key = 0;
    int actions[V_INVACTION_COUNT];
    int i, n;
    struct window * menu;
    struct obj * invobj = target->pd.obj;
    vh_invitem item;

    item.worn = invobj->owornmask != 0;
    item.is_potion = invobj->oclass == POTION_CLASS;
    item.is_wand = invobj->oclass == WAND_CLASS;
    item.is_ring = invobj->oclass == RING_CLASS;
    item.is_amulet = invobj->oclass == AMULET_CLASS;
    item.is_armor = invobj->oclass == ARMOR_CLASS;
    item.name_known = objects[invobj->otyp].oc_name_known != 0;

    menu = vh_create_window_internal(0, NULL, V_WINTYPE_DROPDOWN);

    n = vh_invactions(&item, actions);
    for (i = 0; i < n; i++)
        vh_create_button(menu, vh_invaction_label(actions[i]), actions[i]);

    vh_layout_dropdown(menu);

    vh_event_dispatcher(&action, V_RESPOND_INT, menu);

    vh_destroy_window_internal(menu);

    if (!action)
        return V_EVENT_HANDLED_NOREDRAW;

    /* the list is opened again when the game has done it */
    vh_eventstack_add('i', -1, -1, V_RESPOND_POSKEY);

    switch (action)
    {
        case V_INVACTION_REMOVE:
            /* hand the core the command and the item it is for, the way
             * its own item menu does: worn things are taken off, and
             * what is merely held is let go by wielding nothing.  The
             * core runs what we queue when it next wants a command. */
            if (invobj->owornmask & (W_ARMOR | W_ACCESSORY))
            {
                cmdq_add_ec(CQ_CANNED, ia_dotakeoff);
                cmdq_add_key(CQ_CANNED, invobj->invlet);
            }
            else if (invobj == uwep)
            {
                cmdq_add_ec(CQ_CANNED, dowield);
                cmdq_add_key(CQ_CANNED, '-');
            }
            return V_EVENT_HANDLED_FINAL;

        case V_INVACTION_NAME:
            /* the naming command offers a menu of things to name; queue
             * it with the choice already made ('o', a type of object)
             * and the item it then asks for */
            cmdq_add_ec(CQ_CANNED, docallcmd);
            cmdq_add_key(CQ_CANNED, 'o');
            cmdq_add_key(CQ_CANNED, invobj->invlet);
            return V_EVENT_HANDLED_FINAL;

        default:
            /* a command of one key, which then asks for the item */
            key = vh_invaction_key(action);
            vh_eventstack_add(target->menu_id, -1, -1, V_RESPOND_CHARACTER);
            vh_eventstack_add(key, -1, -1, V_RESPOND_POSKEY);
            return V_EVENT_HANDLED_FINAL;
    }
}


int vh_eventh_inventory(struct window* handler, struct window* target,
                              void* result, vh_input* event)
{
    point mouse;

    switch (event->type)
    {
        case VH_MOUSEMOTION:
            vh_set_mcursor(V_CURSOR_NORMAL);
            break;

        case VH_MOUSEBUTTONUP:
            mouse = vh_get_mouse_pos();
            /* close the window if the user clicks outside it */
            if (handler == target && (mouse.x < handler->abs_x || mouse.y < handler->abs_y ||
                                      mouse.x > handler->abs_x + handler->w ||
                                      mouse.y > handler->abs_y + handler->h))
                return V_EVENT_HANDLED_FINAL;

            /* left clicks on object items do nothing */
            if (event->button.button == VH_BUTTON_LEFT &&
                     target != handler && target->v_type == V_WINTYPE_OBJITEM)
                return V_EVENT_HANDLED_NOREDRAW;

            /* right clicks on object items open a context menu */
            else if (event->button.button == VH_BUTTON_RIGHT && target->v_type == V_WINTYPE_OBJITEM)
                return vh_inventory_context_menu(target);

            /* other functions are outsourced... */
            else
                return vh_eventh_objwin(handler, target, result, event);


        case VH_KEYDOWN:
            switch (vh_inventory_key(&event->key.keysym))
            {
                case VH_INVENTORY_LIST:
                    return vh_eventh_objwin(handler, target, result, event);

                case VH_INVENTORY_CLOSE:
                    return V_EVENT_HANDLED_FINAL;

                default:
                    return V_EVENT_HANDLED_NOREDRAW;
            }

        case VH_VIDEORESIZE:
            return vh_eventh_objwin(handler, target, result, event);
    }

    return V_EVENT_HANDLED_NOREDRAW;
}



int vh_eventh_objwin(struct window* handler, struct window* target,
                              void* result, vh_input* event)
{
    struct window * winelem;
    char str_to_find[V_INPUT_SIZE];
    int key, cmd;

    switch (event->type)
    {
        case VH_MOUSEMOTION:
            vh_set_mcursor(V_CURSOR_NORMAL);
            break;

        case VH_MOUSEBUTTONUP:
            if (event->button.button == VH_BUTTON_WHEELUP)
            {
                if (handler->pd.ow_firstcol > 0)
                {
                    /* scroll inventory backwards */
                    vh_update_invscroll(handler, handler->pd.ow_firstcol - 1);
                    handler->need_redraw = 1;
                    return V_EVENT_HANDLED_REDRAW;
                }
                return V_EVENT_HANDLED_NOREDRAW;
            }

            else if (event->button.button == VH_BUTTON_WHEELDOWN)
            {
                if (handler->pd.ow_firstcol + handler->pd.ow_vcols < handler->pd.ow_ncols)
                {
                    /* scroll inventory forwards */
                    vh_update_invscroll(handler, handler->pd.ow_firstcol + 1);
                    handler->need_redraw = 1;
                    return V_EVENT_HANDLED_REDRAW;
                }
                return V_EVENT_HANDLED_NOREDRAW;
            }

            else if (event->button.button == VH_BUTTON_LEFT)
            {
                if (handler == target)
                    break;

                if (target->v_type == V_WINTYPE_BUTTON)
                {
                    switch (target->menu_id)
                    {
                        case V_MENU_ACCEPT:
                        case V_MENU_CANCEL:
                        case V_INV_CLOSE:
                            *(int*)result = target->menu_id;
                            return V_EVENT_HANDLED_FINAL;

                        case V_INV_PREVPAGE:
                            vh_update_invscroll(handler, handler->pd.ow_firstcol - 1);
                            handler->need_redraw = 1;
                            return V_EVENT_HANDLED_REDRAW;

                        case V_INV_NEXTPAGE:
                            vh_update_invscroll(handler, handler->pd.ow_firstcol + 1);
                            handler->need_redraw = 1;
                            return V_EVENT_HANDLED_REDRAW;

                    }
                }

                /* with shift: select the items from the one toggled last to
                 * the one clicked */
                if (target->v_type == V_WINTYPE_OBJITEM && vh_left_shift_held() &&
                    handler->select_how != PICK_ONE && handler->pd.ow_lasttoggled)
                {
                    vh_objwin_select_range(handler, target);
                    vh_objwin_set_toggled(handler, target);

                    handler->need_redraw = 1;
                    return V_EVENT_HANDLED_REDRAW;
                }
                else if (target->v_type == V_WINTYPE_OBJITEM)
                {
                    vh_select_option(handler, target, -1);
                    vh_objwin_set_toggled(handler, target);

                    if (handler->select_how == PICK_ONE)
                    {
                        *(int*)result = V_MENU_ACCEPT;
                        return V_EVENT_HANDLED_FINAL;
                    }

                    handler->need_redraw = 1;
                    return V_EVENT_HANDLED_REDRAW;
                }
            }

            /* a right click on an item of a pick-one list picks it, like a
             * left click.  The inventory is such a list: the game answers a
             * pick with its menu of things to do with the item */
            else if (event->button.button == VH_BUTTON_RIGHT &&
                     handler != target && target->v_type == V_WINTYPE_OBJITEM &&
                     handler->select_how == PICK_ONE)
            {
                vh_select_option(handler, target, -1);
                *(int*)result = V_MENU_CONTEXT;
                return V_EVENT_HANDLED_FINAL;
            }
            break;

        case VH_KEYDOWN:
            handler->need_redraw = 1;

            cmd = vh_objwin_key(handler, &event->key.keysym, &key);
            switch (cmd)
            {
                case VH_MENU_ACCEPT:
                    *(int*)result = V_MENU_ACCEPT;
                    return V_EVENT_HANDLED_FINAL;

                case VH_MENU_CLOSE:
                    *(int*)result = (handler->content_is_text) ? V_MENU_ACCEPT : V_MENU_CANCEL;
                    return V_EVENT_HANDLED_FINAL;

                /* the list scrolls by columns */
                case VH_MENU_LINE_DOWN:
                case VH_MENU_PAGE_DOWN:
                    vh_update_invscroll(handler, handler->pd.ow_firstcol + 1);
                    return V_EVENT_HANDLED_REDRAW;

                case VH_MENU_LINE_UP:
                case VH_MENU_PAGE_UP:
                    vh_update_invscroll(handler, handler->pd.ow_firstcol - 1);
                    return V_EVENT_HANDLED_REDRAW;

                case VH_MENU_FIRST_PAGE:
                    vh_update_invscroll(handler, 0);
                    return V_EVENT_HANDLED_REDRAW;

                case VH_MENU_LAST_PAGE:
                    vh_update_invscroll(handler, 999999);
                    return V_EVENT_HANDLED_REDRAW;

                /* the count of the item toggled last */
                case VH_MENU_COUNT_BACKSPACE:
                    vh_objwin_count_backspace(handler);
                    return V_EVENT_HANDLED_REDRAW;

                case VH_MENU_DIGIT:
                    vh_objwin_count_digit(handler, key);
                    return V_EVENT_HANDLED_REDRAW;

                case VH_MENU_SELECT_ALL:
                case VH_MENU_UNSELECT_ALL:
                case VH_MENU_INVERT_ALL:
                case VH_MENU_SELECT_PAGE:
                case VH_MENU_UNSELECT_PAGE:
                case VH_MENU_INVERT_PAGE:
                    vh_select_many(handler, V_WINTYPE_OBJITEM, cmd);
                    return V_EVENT_HANDLED_REDRAW;

                case VH_MENU_SEARCH:
                    str_to_find[0] = '\0';
                    /* Escape leaves the list as it is */
                    if (vh_menu_search(handler,
                                       vh_get_input(-1, -1, "What are you looking for?",
                                                    str_to_find, sizeof(str_to_find)),
                                       str_to_find, 0, &winelem))
                    {
                        if (winelem)
                            vh_update_invscroll(handler, vh_objwin_column(handler, winelem));

                        /* what was found, if anything, takes a count now */
                        vh_objwin_set_toggled(handler, winelem);
                    }
                    return V_EVENT_HANDLED_REDRAW;

                /* the key of an item */
                case VH_MENU_PICK:
                    target = vh_accel_to_win(handler, key);
                    if (!target)
                        break;

                    vh_select_option(handler, target, -1);
                    handler->pd.count = 0;
                    if (handler->select_how == PICK_ONE)
                    {
                        *(int*)result = V_MENU_ACCEPT;
                        return V_EVENT_HANDLED_FINAL;
                    }

                    vh_objwin_set_toggled(handler, target);

                    /* if the selected element isn't visible bring it into view */
                    if (!target->visible)
                        vh_update_invscroll(handler, vh_objwin_column(handler, target));

                    return V_EVENT_HANDLED_REDRAW;

                default:
                    break;
            }
            break;

        case VH_VIDEORESIZE:
            if (handler->visible)
            {
                /* hide_window takes care of the background */
                vh_hide_window(handler);

                /* resize */
                vh_layout_itemwin(handler);

                /* redraw */
                handler->visible = 1;
                handler->need_redraw = 1;
            }
            return V_EVENT_HANDLED_NOREDRAW;
    }

    return V_EVENT_HANDLED_NOREDRAW;
}



int vh_eventh_objitem(struct window* handler, struct window* target,
                              void* result, vh_input* event)
{
    int prevhover = 0;

    switch (event->type)
    {
        case VH_MOUSEMOTION:
            vh_set_mcursor(V_CURSOR_NORMAL);

            prevhover = handler->hover;
            handler->hover = 1;

            if (handler->hover != prevhover)
            {
                handler->need_redraw = 1;
                return V_EVENT_HANDLED_REDRAW;
            }
            return V_EVENT_HANDLED_NOREDRAW;

        case VH_MOUSEMOVEOUT:
            prevhover = handler->hover;
            handler->hover = 0;

            if (handler->hover != prevhover)
            {
                handler->need_redraw = 1;
                return V_EVENT_HANDLED_REDRAW;
            }
            return V_EVENT_HANDLED_NOREDRAW;

        case VH_MOUSEBUTTONUP:
            if ((event->button.button == VH_BUTTON_WHEELUP)||
                (event->button.button == VH_BUTTON_WHEELDOWN))
                handler->hover = 0;
            return V_EVENT_UNHANDLED;
    }

    return V_EVENT_UNHANDLED;
}


