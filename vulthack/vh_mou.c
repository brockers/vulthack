/* Copyright (c) Daniel Thaler, 2006				  */
/* NetHack may be freely redistributed.  See license for details. */

#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "vh_types.h"
#include "vh_mou.h"
#include "vh_win.h"
#include "vh_gra.h"
#include "vh_sdl.h"
#include "vh_txt.h"
#include "vh_tile.h"


static struct {
    point cur, prev;
    SDL_Surface *background;
    int cursor, prevcursor;
} vh_mouse = {{0, 0}, {0, 0}, NULL, 0, 0};


static struct {
    point cur;
    SDL_Surface *background, *tip;
    char * text;
    int valid;
    SDL_Rect refresh;
} vh_tooltip = {{0, 0}, NULL, NULL, NULL, 0, {0,0,0,0}};

static Uint32 tooltipcolor;


static void vh_mouse_get_bg(void);
static void vh_mouse_get_tt_bg(void);



void vh_mouse_init(void)
{
    vh_mouse.prevcursor = CURTILEOFFSET;
    vh_mouse.cursor = CURTILEOFFSET;

    /* slightly transparent off-white */
    tooltipcolor = SDL_MapRGBA(vh_px_format, NULL, 0xff, 0xff, 0xf0, 0xd0);
}



void vh_mouse_destroy(void)
{
    if (vh_mouse.background)
        SDL_DestroySurface(vh_mouse.background);

    if (vh_tooltip.text)
        free(vh_tooltip.text);

    if (vh_tooltip.tip)
        SDL_DestroySurface(vh_tooltip.tip);

    if (vh_tooltip.background)
        SDL_DestroySurface(vh_tooltip.background);
}



void vh_set_mcursor(int cursornum)
{
    vh_tile * prevcursor;

    if (cursornum < 0 || cursornum >= V_CURSOR_MAX)
        return;

    vh_mouse.prevcursor = vh_mouse.cursor;
    vh_mouse.cursor = (CURTILEOFFSET + cursornum);

    prevcursor = vh_get_tile(vh_mouse.prevcursor);

    /* refresh region of previous cursor */
    if (vh_mouse.cursor != vh_mouse.prevcursor)
        vh_refresh_region(vh_mouse.cur.x + prevcursor->xmod,
                           vh_mouse.cur.y + prevcursor->ymod,
                           vh_mouse.cur.x + prevcursor->xmod +
                                                  prevcursor->graphic->w,
                           vh_mouse.cur.y + prevcursor->ymod +
                                                  prevcursor->graphic->h);
}



point vh_get_mouse_pos(void)
{
    return vh_mouse.cur;
}


point vh_get_mouse_prev_pos(void)
{
    return vh_mouse.prev;
}


void vh_set_mouse_pos(int x, int y)
{
    vh_mouse.prev = vh_mouse.cur;
    vh_mouse.cur.x = x;
    vh_mouse.cur.y = y;
}


void vh_mouse_draw(void)
{
    int new_x, new_y;
    vh_tile *cursor;

    vh_mouse_get_bg();

    cursor = vh_get_tile(vh_mouse.cursor);

    new_x = vh_mouse.cur.x + cursor->xmod;
    new_y = vh_mouse.cur.y + cursor->ymod;

    /* draw the mouse */
    vh_put_tile(vh_mouse.cur.x, vh_mouse.cur.y, vh_mouse.cursor);


    /* draw a new tooltip, if necessary */
    if (vh_tooltip.valid && vh_tooltip.tip)
    {
        if (vh_tooltip.cur.x == -1)
        {
            if (new_x + vh_tooltip.tip->w > vh_screen->w)
                vh_tooltip.cur.x = vh_screen->w - vh_tooltip.tip->w;
            else if (new_x + cursor->xmod < 0)
                vh_tooltip.cur.x = 0;
            else
                vh_tooltip.cur.x = new_x;

            if (new_y + cursor->graphic->h + vh_tooltip.tip->h > vh_screen->h)
                vh_tooltip.cur.y = vh_screen->h - vh_tooltip.tip->h;
            else if (new_y + cursor->ymod < 0)
                vh_tooltip.cur.y = 0;
            else
                vh_tooltip.cur.y = new_y + cursor->graphic->h;
        }

        vh_mouse_get_tt_bg();

        vh_put_img(vh_tooltip.cur.x,vh_tooltip.cur.y,vh_tooltip.tip);
        vh_refresh_region(vh_tooltip.cur.x, vh_tooltip.cur.y,
                           vh_tooltip.cur.x + vh_tooltip.tip->w,
                           vh_tooltip.cur.y + vh_tooltip.tip->h);
    }
}



void vh_mouse_refresh(void)
{
    int old_x, old_y, new_x, new_y;
    vh_tile *cursor, *prevcursor;

    cursor = vh_get_tile(vh_mouse.cursor);
    prevcursor = vh_get_tile(vh_mouse.prevcursor);

    old_x = vh_mouse.prev.x + prevcursor->xmod;
    old_y = vh_mouse.prev.y + prevcursor->ymod;
    new_x = vh_mouse.cur.x + cursor->xmod;
    new_y = vh_mouse.cur.y + cursor->ymod;

    vh_refresh_region(old_x-1, old_y-1, old_x + prevcursor->graphic->w,
                            old_y + prevcursor->graphic->h);
    if (old_x != new_x || old_y != new_y)
        vh_refresh_region(new_x-1, new_y-1, new_x + cursor->graphic->w,
                                new_y + cursor->graphic->h);

    /* refresh the position of the previous tooltip */
    if (vh_tooltip.refresh.x != -1)
    {
        vh_refresh_region(vh_tooltip.refresh.x, vh_tooltip.refresh.y,
                           vh_tooltip.refresh.x + vh_tooltip.refresh.w,
                           vh_tooltip.refresh.y + vh_tooltip.refresh.h);
        vh_tooltip.refresh.x = -1;
    }
}



void vh_mouse_restore_bg()
{
    vh_tile * cursor;

    if (vh_tooltip.background)
    {
        vh_put_img(vh_tooltip.cur.x, vh_tooltip.cur.y, vh_tooltip.background);
        SDL_DestroySurface(vh_tooltip.background);
        vh_tooltip.background = NULL;

        /* remember where to refresh later */
        vh_tooltip.refresh.x = vh_tooltip.cur.x;
        vh_tooltip.refresh.y = vh_tooltip.cur.y;
        vh_tooltip.refresh.w = vh_tooltip.tip->w;
        vh_tooltip.refresh.h = vh_tooltip.tip->h;
    }

    if (vh_mouse.background)
    {
        cursor = vh_get_tile(vh_mouse.cursor);

        vh_put_img(vh_mouse.cur.x + cursor->xmod,
                    vh_mouse.cur.y + cursor->ymod,
                    vh_mouse.background);
        SDL_DestroySurface(vh_mouse.background);
        vh_mouse.background = NULL;
    }
}



static void vh_mouse_get_bg(void)
{
    vh_tile * cursor;

    if (vh_mouse.background)
        SDL_DestroySurface(vh_mouse.background);

    cursor = vh_get_tile(vh_mouse.cursor);

    vh_mouse.background = 
        vh_get_img(vh_mouse.cur.x + cursor->xmod,
                    vh_mouse.cur.y + cursor->ymod,
                    vh_mouse.cur.x + cursor->xmod + cursor->graphic->w,
                    vh_mouse.cur.y + cursor->ymod + cursor->graphic->h);
}


static void vh_mouse_get_tt_bg(void)
{
    if (vh_tooltip.tip && vh_tooltip.valid)
    {
        if (vh_tooltip.background)
            SDL_DestroySurface(vh_tooltip.background);

        vh_tooltip.background = vh_get_img(vh_tooltip.cur.x, vh_tooltip.cur.y,
                                                vh_tooltip.cur.x + vh_tooltip.tip->w,
                                                vh_tooltip.cur.y + vh_tooltip.tip->h);
    }
}



void vh_mouse_invalidate_tooltip(int force)
{
    vh_tile * cursor = vh_get_tile(vh_mouse.cursor);

    /* invalidate only for "significant" movement. (significant == more than 4 px ...) */
    if (force ||
        abs(vh_mouse.cur.x - (vh_tooltip.cur.x -
                                    cursor->xmod)) > 4 ||
        abs(vh_mouse.cur.y - (vh_tooltip.cur.y -
                                    cursor->ymod - cursor->graphic->h)) > 4)
    {
        vh_tooltip.valid = 0;
        vh_tooltip.cur.x = -1;
        vh_tooltip.cur.x = -1;
    }
}



void vh_mouse_set_tooltip(char * str)
{
    int length, height;

    if (str && (!vh_tooltip.text || strcmp(str, vh_tooltip.text) != 0))
    {
        free(vh_tooltip.text);
        vh_tooltip.text = vh_xstrdup(str);

        if (vh_tooltip.background)
            SDL_DestroySurface(vh_tooltip.background);
        vh_tooltip.background = NULL;

        if (vh_tooltip.tip)
            SDL_DestroySurface(vh_tooltip.tip);
        length = vh_text_length(V_FONT_TOOLTIP, str) + 6;
        height = vh_text_height(V_FONT_TOOLTIP, str) + 6;

        vh_tooltip.tip = vh_new_surface(length, height, 1);

        SDL_FillSurfaceRect(vh_tooltip.tip, NULL, tooltipcolor);
        vh_rect_surface(vh_tooltip.tip, 0, 0, length-1, height-1, V_COLOR_BACKGROUND);
        vh_put_text(V_FONT_TOOLTIP, str, vh_tooltip.tip,
                          3, 3, V_COLOR_BACKGROUND);
    }

    if (vh_tooltip.tip)
        vh_tooltip.valid = 1;
    else
        vh_tooltip.valid = 0;

}


