/* Copyright (c) Daniel Thaler, 2006, 2008                        */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * Event handlers: the main screen, that is the status bar, the toolbars,
 * the message area, the map, the parchment map and the minimap.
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


#define META(c) (0x80 | (c))


static void vh_toggle_map(void);


/************************************************************
 * main elements
 ************************************************************/

int vh_eventh_status(struct window* handler, struct window* target,
                           void* result, vh_input* event)
{
    if (event->type == VH_MOUSEMOTION)
        vh_set_mcursor(V_CURSOR_NORMAL);
    else if (event->type == VH_VIDEORESIZE)
        /* x coordinate does not change */
        handler->y = handler->parent->h - (handler->h + 6);

    return V_EVENT_HANDLED_NOREDRAW;
}


/* handles events for either of the two toolbars */
int vh_eventh_toolbar(struct window* handler, struct window* target,
                           void* result, vh_input* event)
{
    int key, answer;

    switch (event->type)
    {
        /* mousemotion sets the correct cursor */
        case VH_MOUSEMOTION:
            vh_set_mcursor(V_CURSOR_NORMAL);
            break;

        /* timer: draw tooltips */
        case VH_TIMEREVENT:
            if (event->user.code > HOVERTIMEOUT)
                if (target != handler  && target->caption)
                    vh_mouse_set_tooltip(target->caption);
            break;

        /* click events */
        case VH_MOUSEBUTTONUP:
            /* throw away uninterseting clicks */
            if (event->button.button != VH_BUTTON_LEFT ||
                target == handler || !target->menu_id)
                break;

            /* one of the buttons was clicked */
            switch (vh_toolbar_button(target->menu_id, &key, &answer))
            {
                case VH_TOOLBAR_KEY:
                    if (answer)
                        vh_eventstack_add(answer, -1, -1, V_RESPOND_CHARACTER);
                    ((vh_event*)result)->num = key;
                    return V_EVENT_HANDLED_FINAL;

                case VH_TOOLBAR_MAP:
                    vh_toggle_map();
                    return V_EVENT_HANDLED_REDRAW;

                case VH_TOOLBAR_MESSAGES:
                    vh_messages_view();
                    break;

                case VH_TOOLBAR_IFOPTIONS:
                    vh_iface_opts();
                    break;

                default:
                    break;
            }
            break;


        case VH_VIDEORESIZE:
            handler->x = handler->parent->w - (handler->w + 6);
            if (handler->menu_id == V_WIN_TOOLBAR1)
                handler->y = handler->parent->h - (handler->h*2 + 8);
            else
                handler->y = handler->parent->h - (handler->h + 6);
            break;

        default: break;
    }
    return V_EVENT_HANDLED_NOREDRAW;
}


/* this event handler makes the message window completely "transparent"
 * to all mouse events, by passeing them down to eventh_level */
int vh_eventh_messages(struct window* handler, struct window* target,
                             void* result, vh_input* event)
{
    point mouse;
    struct window *map, *new_target;

    if (event->type == VH_VIDEORESIZE)
        return V_EVENT_HANDLED_NOREDRAW;

    map = vh_get_window(0);
    mouse = vh_get_mouse_pos();
    new_target = vh_get_window_from_point(map, mouse);

    return vh_eventh_level(map, new_target, result, event);
}



/* the enhance "window" is the golden + above the character stats */
int vh_eventh_enhance(struct window* handler, struct window* target,
                             void* result, vh_input* event)
{
    struct window *win;

    /* change the mouse cursor to indicate that this window is clickable */
    if (event->type == VH_MOUSEMOTION)
        vh_set_mcursor(V_CURSOR_NORMAL);

    /* respond to clicks */
    else if (event->type == VH_MOUSEBUTTONUP && event->button.button == VH_BUTTON_LEFT)
    {
        ((vh_event*)result)->num = META('e');
        return V_EVENT_HANDLED_FINAL;
    }

    else if (event->type == VH_VIDEORESIZE)
    {
        /* this relies on the fact that the enhance window is created
         * immediately after the status window */
        win = handler->sib_prev;

        /* x coordinate does not change */
        handler->y = win->y - handler->h;
    }

    /* show a tooltip */
    else if (event->type == VH_TIMEREVENT && event->user.code > HOVERTIMEOUT)
        vh_mouse_set_tooltip("Enhance a skill");

    return V_EVENT_HANDLED_NOREDRAW;
}


static int vh_handle_map_click(void* result, int button, point mappos)
{
    int retval, action_id = 0;

    /* if vh_whatis_active is set, we want a location (for look or teleport) */
    if (vh_whatis_active)
    {
        ((vh_event*)result)->num = 0;
        ((vh_event*)result)->x = mappos.x;
        ((vh_event*)result)->y = mappos.y;
        return V_EVENT_HANDLED_FINAL;
    }

    /* else  */
    /* right click: try to resolve the click on the map to a default action */
    if (button == VH_BUTTON_LEFT)
        action_id = vh_get_map_action(mappos);
    /* left click: allow the user to choose from a context menu */
    else if (button == VH_BUTTON_RIGHT)
        action_id = vh_get_map_contextmenu(mappos);

    /* if an action was chosen, return it and leave the event loop */
    if (action_id)
    {
        retval = vh_perform_map_action(action_id, mappos);
        if (retval)
        {
            ((vh_event*)result)->num = retval;
            return V_EVENT_HANDLED_FINAL;
        }
    }

    return V_EVENT_HANDLED_NOREDRAW;
}


int vh_eventh_level(struct window* handler, struct window* target,
                          void* result, vh_input* event)
{
    int translated_key, key;
    int macronum;
    point mouse, mappos;
    char * ttext;

    mouse = vh_get_mouse_pos();
    mappos = vh_mouse_to_map(mouse);

    switch (event->type)
    {
        case VH_MOUSEBUTTONUP:
            return vh_handle_map_click(result, event->button.button, mappos);
            break;

        /* keyboard events */
        case VH_KEYDOWN:
            switch (vh_level_key(&event->key.keysym, &macronum))
            {
                case VH_LEVEL_MAP:
                    vh_toggle_map();
                    return V_EVENT_HANDLED_REDRAW;

                /* F1- F6 trigger macros */
                case VH_LEVEL_MACRO:
                    if (!vh_opts.macro[macronum][0])
                        break;

                    ((vh_event*)result)->num =
                        vh_macro_play(vh_opts.macro[macronum], V_RESPOND_ANY);
                    return V_EVENT_HANDLED_FINAL;

                case VH_LEVEL_IFOPTIONS:
                    vh_iface_opts();
                    return V_EVENT_HANDLED_REDRAW;

                case VH_LEVEL_MESSAGES:
                    vh_messages_view();
                    return V_EVENT_HANDLED_REDRAW;

                default:
                    break;
            }

            /* all other keys are converted and passed to the core */
            key = vh_convertkey(&event->key.keysym);

            if (!key)
                return V_EVENT_HANDLED_NOREDRAW;

            if (vh_winid_map && isdigit(key))
                translated_key = key;
            else
                translated_key = vh_translate_key(key);

            if (translated_key)
            {
                ((vh_event*)result)->num = translated_key;
                return V_EVENT_HANDLED_FINAL;
            }
            return V_EVENT_HANDLED_NOREDRAW;


        case VH_MOUSEMOTION:
            if (target != handler && target->menu_id)
            {
                /* show a map scroll cursor if the mouse is in the edge zone */
                switch (target->menu_id)
                {
                    case V_HOTSPOT_SCROLL_UPLEFT:
                        vh_set_mcursor(V_CURSOR_SCROLLUPLEFT); break;
                    case V_HOTSPOT_SCROLL_UP:
                        vh_set_mcursor(V_CURSOR_SCROLLUP); break;
                    case V_HOTSPOT_SCROLL_UPRIGHT:
                        vh_set_mcursor(V_CURSOR_SCROLLUPRIGHT); break;
                    case V_HOTSPOT_SCROLL_LEFT:
                        vh_set_mcursor(V_CURSOR_SCROLLLEFT); break;
                    case V_HOTSPOT_SCROLL_RIGHT:
                        vh_set_mcursor(V_CURSOR_SCROLLRIGHT); break;
                    case V_HOTSPOT_SCROLL_DOWNLEFT:
                        vh_set_mcursor(V_CURSOR_SCROLLDOWNLEFT); break;
                    case V_HOTSPOT_SCROLL_DOWN:
                        vh_set_mcursor(V_CURSOR_SCROLLDOWN); break;
                    case V_HOTSPOT_SCROLL_DOWNRIGHT:
                        vh_set_mcursor(V_CURSOR_SCROLLDOWNRIGHT); break;
                    default:
                        vh_set_mcursor(vh_get_map_cursor(mappos));
                }
            }
            else
                /* select a cursor for the current position */
                vh_set_mcursor(vh_get_map_cursor(mappos));

            /* if the highlight option is on, store the map position of the mouse
             * and refresh the current and previous positions */
            if (vh_opts.highlight_cursor_square && 
                (vh_map_highlight.x != mappos.x || vh_map_highlight.y != mappos.y))
            {
                mouse = vh_map_to_mouse(vh_map_highlight);
                vh_add_to_clipregion(mouse.x - V_MAP_XMOD, mouse.y - V_MAP_YMOD,
                                           mouse.x + V_MAP_XMOD, mouse.y + V_MAP_YMOD);
                mouse = vh_map_to_mouse(mappos);
                vh_add_to_clipregion(mouse.x - V_MAP_XMOD, mouse.y - V_MAP_YMOD,
                                           mouse.x + V_MAP_XMOD, mouse.y + V_MAP_YMOD);

                vh_map_highlight = mappos;
                handler->need_redraw = 1;
                return V_EVENT_HANDLED_REDRAW;
            }

            break;

        case VH_TIMEREVENT:
            /* hovering on a border: scroll, but only if the pointer really is
             * over our window; before it first moves, or after it has left,
             * it is reported as resting in a corner */
            if (target != handler && target->menu_id && vh_mouse_seen &&
                vh_mouse_in_window())
            {
                vh_edge_scroll(target->menu_id, event->user.code,
                               &vh_view_x, &vh_view_y, V_MAP_WIDTH, V_MAP_HEIGHT);

                handler->need_redraw = 1;
                return V_EVENT_HANDLED_REDRAW;
            }

            /* hovering over the map: display a tooltip */
            if (event->user.code < HOVERTIMEOUT)
                break;

            if (target != handler && target->caption)
            {
                vh_mouse_set_tooltip(target->caption);
            }
            else
            {
                ttext = vh_map_square_description(mappos, 1);
                if(ttext && ttext[0])
                    vh_mouse_set_tooltip(ttext);
                free(ttext);
            }
            break;

        case VH_VIDEORESIZE:
            if (handler == target)
            {
                handler->w = event->resize.w;
                handler->h = event->resize.h;
            }
            else
                vh_edge_hotspot_resize(target, handler->w, handler->h);
            break;

        default:
            break;
    }

    return V_EVENT_HANDLED_NOREDRAW;
}



/************************************************************
 * map handlers
 ************************************************************/

/* event handler for the map (ie the symbolic representation on the parchment) */
int vh_eventh_map(struct window* handler, struct window* target,
                        void* result, vh_input* event)
{
    point mouse, mappos;
    char * ttext;

    mouse = vh_get_mouse_pos();
    mappos = vh_parchment_to_map(mouse, handler->abs_x, handler->abs_y,
                                 VH_MAP_SYMBOL_WIDTH, VH_MAP_SYMBOL_HEIGHT,
                                 V_MAP_WIDTH, V_MAP_HEIGHT);

    switch (event->type)
    {
        case VH_MOUSEBUTTONUP:
            /* handler != target if the user clicked on the X in the upper right corner */
            if (handler != target && target->menu_id == 1)
            {
                vh_toggle_map();
                vh_mouse_invalidate_tooltip(1);
                return V_EVENT_HANDLED_REDRAW;
            }

            /* only handle clicks on valid map locations */
            if (mappos.x != -1)
                return vh_handle_map_click(result, event->button.button, mappos);

            break;

        case VH_TIMEREVENT:
            if (event->user.code < HOVERTIMEOUT)
                return V_EVENT_HANDLED_NOREDRAW;

            /* draw the tooltip for the close button */
            if (handler != target && target->menu_id == 1)
                vh_mouse_set_tooltip(target->caption);
            /* draw a tooltip for the map location */
            else if (mappos.x != -1)
            {
                ttext = vh_map_square_description(mappos, 1);
                if(ttext && ttext[0])
                    vh_mouse_set_tooltip(ttext);
                free(ttext);
            }

            break;

        case VH_MOUSEMOTION:
            vh_set_mcursor(V_CURSOR_NORMAL);
            break;

        case VH_VIDEORESIZE:
            handler->x = (handler->parent->w - handler->w) / 2;
            handler->y = (handler->parent->h - handler->h) / 2;
            break;
    }

    return V_EVENT_HANDLED_NOREDRAW;
}



int vh_eventh_minimap(struct window* handler, struct window* target,
                           void* result, vh_input* event)
{
    point mappos;

    if (event->type == VH_VIDEORESIZE)
    {
        handler->x = handler->parent->w - (handler->w + 6);
        return V_EVENT_HANDLED_NOREDRAW;
    }

    /* translate the mouse position to a map coordinate */
    if (!vh_minimap_to_map(vh_get_mouse_pos(), handler->abs_x, handler->abs_y,
                           handler->image ? handler->w / handler->image->w : 1,
                           V_MAP_WIDTH, V_MAP_HEIGHT, &mappos))
        return V_EVENT_UNHANDLED;


    if (event->type == VH_MOUSEMOTION)
        vh_set_mcursor(V_CURSOR_NORMAL);

    /* limited mouse event handling, due to the fact that the minimap
     * is too small for precise targeting */
    else if (event->type == VH_MOUSEBUTTONUP)
    {
        /* left button: direct selection of a location (for very imprecise teleport) */
        if (event->button.button == VH_BUTTON_LEFT)
        {
            if (vh_whatis_active)
            {
                ((vh_event*)result)->num = 0;
                ((vh_event*)result)->x = mappos.x;
                ((vh_event*)result)->y = mappos.y;
                return V_EVENT_HANDLED_FINAL;
            }

            ((vh_event*)result)->num = vh_perform_map_action(V_ACTION_TRAVEL, mappos);
            return V_EVENT_HANDLED_FINAL;
        }
        /* right button: travel to location */
        else if(event->button.button == VH_BUTTON_RIGHT)
        {
            vh_view_x = mappos.x;
            vh_view_y = mappos.y;
            vh_get_window(0)->need_redraw = 1;
            return V_EVENT_HANDLED_REDRAW;
        }
    }

    return V_EVENT_HANDLED_NOREDRAW;
}



/* show or hide the parchment map */
static void vh_toggle_map(void)
{
    static struct window * map = NULL;
    struct window * txt;

    if (!map)
    {
        map = vh_create_window_internal(0, NULL, V_WINTYPE_CUSTOM);

        map->autobg = 1;
        map->need_redraw = 1;
        map->draw = vh_draw_map;
        map->event_handler = vh_eventh_map;
        map->w = 640;
        map->h = 480;
        map->x = (map->parent->w - map->w) / 2;
        map->y = (map->parent->h - map->h) / 2;

        /* Load map parchment */
        map->image = vh_load_graphic(NULL, V_FILENAME_MAP_PARCHMENT);

        vh_winid_map = map->id;

        txt = vh_create_window_internal(0, map, V_WINTYPE_TEXT);
        txt->x = map->w/2;
        txt->y = 48;
        txt->caption = malloc(128);
        txt->caption[0] = 0;

        vh_create_hotspot(598, 11, 28, 24, 1, map, "Close map");
        map->last_child->abs_x = map->last_child->x + map->x;
        map->last_child->abs_y = map->last_child->y + map->y;
    }
    else
    {
        vh_destroy_window_internal(map);
        map = NULL;
        vh_winid_map = 0;
    }
}

