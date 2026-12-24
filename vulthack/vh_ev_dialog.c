/* Copyright (c) Daniel Thaler, 2006, 2008                        */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * Event handlers: dialogs, that is questions with a few answers, the
 * direction dialog, message boxes, text fields, dropdowns and buttons.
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



/************************************************************
 * handlers for the dialogs created by vh_yn_function
 ************************************************************/

int vh_eventh_query_choices(struct window* handler, struct window* target,
                                  void* result, vh_input* event)
{
    int answer;

    if (event->type == VH_MOUSEMOTION)
        vh_set_mcursor(V_CURSOR_NORMAL);

    else if (event->type == VH_MOUSEBUTTONUP && event->button.button == VH_BUTTON_LEFT)
    {
        if (target->accelerator)
        {
            *(char*)result = (char)target->accelerator;
            return V_EVENT_HANDLED_FINAL;
        }
    }

    else if (event->type == VH_KEYDOWN)
    {
        answer = vh_choices_key(handler, &event->key.keysym);
        if (answer)
        {
            *(char*)result = (char)answer;
            return V_EVENT_HANDLED_FINAL;
        }
    }
    else if (event->type == VH_VIDEORESIZE)
    {
        handler->x = (handler->parent->w - handler->w) / 2;
        handler->y = (handler->parent->h - handler->h) / 2;
        return V_EVENT_HANDLED_NOREDRAW;
    }

    return V_EVENT_HANDLED_NOREDRAW;
}


/* direction selection dialog event handler */
int vh_eventh_query_direction(struct window* handler, struct window* target,
                                    void* result, vh_input* event)
{
    point mouse;
    char choice = 0;

    /* mouse motion events are merely used to set the correct cursor */
    if (event->type == VH_MOUSEMOTION)
        vh_set_mcursor(V_CURSOR_NORMAL);

    /* any key is accepted as a valid choice */
    else if (event->type == VH_KEYDOWN)
    {
        if (event->key.keysym.sym == VHK_ESCAPE)
            choice = -1;
        else
            choice = vh_convertkey(&event->key.keysym);
    }

    /* mouse click events: only left clicks on the arrow grid are accepted */
    else if (event->type == VH_MOUSEBUTTONUP && event->button.button == VH_BUTTON_LEFT)
    {
        if (target == handler->first_child)
        {
            /* get the click coordinates and normalize them to the center of the arrow grid */
            mouse = vh_get_mouse_pos();
            mouse.x -= (target->abs_x + target->w/2);
            mouse.y -= (target->abs_y + target->h/2);

            /* translate the click position to a direction, or the stairs */
            choice = vh_direction_from_click(mouse.x, mouse.y, target->w, target->h);
            if (choice && choice != '<' && choice != '>')
                choice = vh_numpad_to_hjkl(choice, 0);
        }
    }
    else if (event->type == VH_VIDEORESIZE)
    {
        handler->x = (handler->parent->w - handler->w) / 2;
        handler->y = (handler->parent->h - handler->h) / 2;
        return V_EVENT_HANDLED_NOREDRAW;
    }

    if (choice)
    {
        if (!vh_winid_map)
            choice = vh_translate_key(choice);
        *(char*)result = choice;
        return V_EVENT_HANDLED_FINAL;
    }

    return V_EVENT_HANDLED_NOREDRAW;
}



int vh_eventh_query_anykey(struct window* handler, struct window* target,
                                 void* result, vh_input* event)
{
    char answer = 0;
    struct window *caption = handler->first_child;

    if (event->type == VH_MOUSEMOTION)
        vh_set_mcursor(V_CURSOR_NORMAL);

    else if (event->type == VH_MOUSEBUTTONUP && target->accelerator && event->button.button == VH_BUTTON_LEFT)
    {
        *(char*)result = target->accelerator;
        return V_EVENT_HANDLED_FINAL;
    }
    else if (event->type == VH_KEYDOWN)
    {
        switch (vh_anykey_key(handler, &event->key.keysym,
                              vh_convertkey(&event->key.keysym),
                              &handler->pd.count, V_RESPOND_ANY, &answer))
        {
            case VH_ANYKEY_ANSWER:
                *(char*)result = answer;
                return V_EVENT_HANDLED_FINAL;

            case VH_ANYKEY_COUNT:
                if (handler->pd.count > 0)
                    snprintf(caption->caption, V_ANYKEY_CAPTION_SIZE,
                             "Count: %d", handler->pd.count);
                else
                    snprintf(caption->caption, V_ANYKEY_CAPTION_SIZE, "(press any key)");
                caption->need_redraw = 1;
                return V_EVENT_HANDLED_REDRAW;

            default:
                return V_EVENT_HANDLED_NOREDRAW;
        }
    }
    else if (event->type == VH_VIDEORESIZE)
    {
        handler->x = (handler->parent->w - handler->w) / 2;
        handler->y = (handler->parent->h - handler->h) / 2;
        return V_EVENT_HANDLED_NOREDRAW;
    }
    
    return V_EVENT_HANDLED_NOREDRAW;
}



/************************************************************
 * basic dialog handlers
 ************************************************************/

int vh_eventh_messagebox(struct window* handler, struct window* target,
                         void* result, vh_input* event)
{
    if (event->type == VH_MOUSEMOTION)
        vh_set_mcursor(V_CURSOR_NORMAL);

    else if (event->type == VH_MOUSEBUTTONUP && 
             target->menu_id == 1 &&
             event->button.button == VH_BUTTON_LEFT)
        return V_EVENT_HANDLED_FINAL;

    else if(event->type == VH_KEYDOWN)
    {
        if (vh_messagebox_key_closes(event->key.keysym.sym))
            return V_EVENT_HANDLED_FINAL;
    }
    else if (event->type == VH_VIDEORESIZE)
    {
        handler->x = (handler->parent->w - handler->w) / 2;
        handler->y = (handler->parent->h - handler->h) / 2;
        return V_EVENT_HANDLED_NOREDRAW;
    }
    return V_EVENT_HANDLED_NOREDRAW;
}


/* event handler for input boxes */
int vh_eventh_input(struct window* handler, struct window* target,
                          void* result, vh_input* event)
{
    struct window * field = handler->first_child; /* input boxes have only one child, so this works */

    /* it's a menu, so it uses the normal cursor */
    if (event->type == VH_MOUSEMOTION)
        vh_set_mcursor(V_CURSOR_NORMAL);

    /* other than that we only care about keyboard events */
    else if (event->type == VH_KEYDOWN)
    {
        /* the text has a buffer of that size, and must fit in the field */
        switch (vh_input_key(field->caption, V_INPUT_SIZE, &event->key.keysym,
                             vh_text_length(V_FONT_MENU, field->caption) < field->w - 10))
        {
            case VH_INPUT_DONE:
                *(int*)result = 1;
                return V_EVENT_HANDLED_FINAL;

            case VH_INPUT_CANCEL:
                *(int*)result = 0;
                return V_EVENT_HANDLED_FINAL;

            case VH_INPUT_CHANGED:
                field->need_redraw = 1;
                /* fall through */

            default:
                /* only the child needs to be redrawn */
                return V_EVENT_HANDLED_REDRAW;
        }
    }
    else if (event->type == VH_VIDEORESIZE)
    {
        handler->x = (handler->parent->w - handler->w) / 2;
        handler->y = (handler->parent->h - handler->h) / 2;
        return V_EVENT_HANDLED_NOREDRAW;
    }

    return V_EVENT_HANDLED_NOREDRAW;
}



int vh_eventh_dropdown(struct window* handler, struct window* target,
                             void* result, vh_input* event)
{
    int id;

    /* mousemotion: set the cursor */
    if (event->type == VH_MOUSEMOTION)
    {
        vh_set_mcursor(V_CURSOR_NORMAL);
        return V_EVENT_HANDLED_NOREDRAW;
    }

    /* clicks: return id of clicked button */
    else if (event->type == VH_MOUSEBUTTONUP && event->button.button == VH_BUTTON_LEFT)
    {
        if (handler != target && target->menu_id)
        {
            *(int*)result = target->menu_id;
            return V_EVENT_HANDLED_FINAL;
        }
    }

    else if (event->type == VH_KEYDOWN)
    {
        /* entries can have a key of their own; shift on its own is the
         * start of a capital letter; other keys cancel */
        switch (vh_dropdown_key(handler, &event->key.keysym, &id))
        {
            case VH_DROPDOWN_IGNORE:
                return V_EVENT_HANDLED_NOREDRAW;

            case VH_DROPDOWN_PICK:
                *(int*)result = id;
                return V_EVENT_HANDLED_FINAL;

            default:
                break;
        }
    }

    /* other keypresses or clicks outside the menu cancel it */
    if (event->type == VH_KEYDOWN || event->type == VH_MOUSEBUTTONUP  || event->type == VH_VIDEORESIZE)
    {
        *(int*)result = 0;
        return V_EVENT_HANDLED_FINAL;
    }

    return V_EVENT_HANDLED_NOREDRAW;
}



/************************************************************
 * button handler
 ************************************************************/

int vh_eventh_button(struct window* handler, struct window* target,
                           void* result, vh_input* event)
{
    if (handler == target && event->type == VH_MOUSEBUTTONDOWN && event->button.button == VH_BUTTON_LEFT)
    {
        target->selected = 1;
        target->need_redraw = 1;
    }
    else if (event->type == VH_MOUSEBUTTONUP || event->type == VH_MOUSEMOVEOUT)
    {
        if (target->selected)
            target->need_redraw = 1;
        target->selected = 0;
    }
    else if (event->type == VH_TIMEREVENT)
        /* no need to send these to our parent... */
        return V_EVENT_HANDLED_NOREDRAW;

    if (target->need_redraw)
        return V_EVENT_UNHANDLED_REDRAW;

    return V_EVENT_UNHANDLED;
}



