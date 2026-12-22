/* Copyright (c) Jaakko Peltonen, 2000				  */
/* Copyright (c) Daniel Thaler, 2006				  */
/* NetHack may be freely redistributed.  See license for details. */

#include <stdlib.h>
#include <string.h>

#include "vh_sdl.h"
#include "vh_gra.h"


Uint32 CLR32_BLACK;
Uint32 CLR32_BLACK_A30;
Uint32 CLR32_BLACK_A50;
Uint32 CLR32_BLACK_A70;
Uint32 CLR32_GREEN;
Uint32 CLR32_YELLOW;
Uint32 CLR32_ORANGE;
Uint32 CLR32_RED;
Uint32 CLR32_GRAY20;
Uint32 CLR32_GRAY70;
Uint32 CLR32_GRAY77;
Uint32 CLR32_PURPLE44;
Uint32 CLR32_LIGHTPINK;
Uint32 CLR32_LIGHTGREEN;
Uint32 CLR32_BROWN;
Uint32 CLR32_WHITE;
Uint32 CLR32_BLESS_BLUE;
Uint32 CLR32_CURSE_RED;
Uint32 CLR32_GOLD_SHADE;


const SDL_PixelFormatDetails * vh_px_format = NULL;


/* A new surface of the interface's one pixel format, all transparent black:
 * with an alpha channel, or (alpha == 0) without, as the screen is. */
SDL_Surface *vh_new_surface(int width, int height, int alpha)
{
    SDL_Surface *surface = SDL_CreateSurface(width, height,
            alpha ? SDL_PIXELFORMAT_ARGB8888 : SDL_PIXELFORMAT_XRGB8888);

    if (surface)
        SDL_ClearSurface(surface, 0, 0, 0, 0);

    return surface;
}


/* Copy src onto dst, as SDL_BlitSurface does, with one difference: where
 * src is blended onto a surface that has an alpha channel of its own, dst
 * keeps its alpha.  (SDL would add src's to it.)  The interface relies on
 * that: shading a tile must not make its transparent parts show up, and
 * text on a translucent tooltip must not be more solid than the rest.
 *
 * dstrect, if given, is set to the part of dst that was drawn on. */
void vh_blit(SDL_Surface *src, const SDL_Rect *srcrect, SDL_Surface *dst, SDL_Rect *dstrect)
{
    SDL_BlendMode mode = SDL_BLENDMODE_NONE;
    SDL_Rect area, clip;
    Uint8 *saved = NULL;
    int x, y;

    area.x = dstrect ? dstrect->x : 0;
    area.y = dstrect ? dstrect->y : 0;
    area.w = srcrect ? srcrect->w : src->w;
    area.h = srcrect ? srcrect->h : src->h;
    SDL_GetSurfaceClipRect(dst, &clip);
    if (!SDL_GetRectIntersection(&area, &clip, &area))
        area.w = area.h = 0;

    SDL_GetSurfaceBlendMode(src, &mode);
    if (mode == SDL_BLENDMODE_BLEND && SDL_ISPIXELFORMAT_ALPHA(dst->format) &&
        area.w > 0 && area.h > 0)
        saved = malloc((size_t) area.w * area.h);

    if (saved)
        for (y = 0; y < area.h; y++)
        {
            Uint32 *row = (Uint32 *) ((Uint8 *) dst->pixels + (area.y + y) * dst->pitch) + area.x;
            for (x = 0; x < area.w; x++)
                saved[y * area.w + x] = (row[x] & vh_px_format->Amask) >> vh_px_format->Ashift;
        }

    SDL_BlitSurface(src, srcrect, dst, dstrect);

    if (saved)
    {
        for (y = 0; y < area.h; y++)
        {
            Uint32 *row = (Uint32 *) ((Uint8 *) dst->pixels + (area.y + y) * dst->pitch) + area.x;
            for (x = 0; x < area.w; x++)
                row[x] = (row[x] & ~vh_px_format->Amask) |
                         ((Uint32) saved[y * area.w + x] << vh_px_format->Ashift);
        }
        free(saved);
    }

    if (dstrect)
        *dstrect = area;
}


#define FADESTEPS_PER_SEC 20

static void dofade(double n_secs, SDL_Surface * blendimg)
{
    unsigned int cur_clock, end_clock, start_clock, sleeptime, elapsed;

    /* calculate how many individual blends we want to do */
    int n_steps = FADESTEPS_PER_SEC * n_secs;
    SDL_SetSurfaceBlendMode(blendimg, SDL_BLENDMODE_BLEND);
    SDL_SetSurfaceAlphaMod(blendimg, (SDL_ALPHA_OPAQUE / n_steps));

    start_clock = cur_clock = SDL_GetTicks();
    end_clock = start_clock + (n_secs * 1000);
    while (cur_clock < end_clock)
    {
        /* blitting the image onto the screen repeatedly
         * will slowly add up to full brightness, while
         * drawing over the screen with semi-transparent
         * darkness repeatedly gives us a fade-out effect*/
        vh_blit(blendimg, NULL, vh_screen, NULL);
        vh_refresh();

        elapsed = SDL_GetTicks() - cur_clock;
        sleeptime = ((1000/FADESTEPS_PER_SEC) > elapsed) ? ((1000/FADESTEPS_PER_SEC) - elapsed) : 0;
        SDL_Delay(sleeptime);
        cur_clock = SDL_GetTicks();
    }

    /* ensure that the screen is fully faded in */
    SDL_SetSurfaceAlphaMod(blendimg, SDL_ALPHA_OPAQUE);
    SDL_SetSurfaceBlendMode(blendimg, SDL_BLENDMODE_NONE);
    vh_blit(blendimg, NULL, vh_screen, NULL);
    vh_refresh();
}


void vh_fade_out(double n_secs)
{
    /* create a screen sized pure black surface without an alpha channel */
    SDL_Surface * img = vh_new_surface(vh_screen->w, vh_screen->h, 0);
    SDL_FillSurfaceRect(img, NULL, 0);

    /* blend the blackness with the existing image */
    dofade(n_secs, img);

    SDL_DestroySurface(img);
}


void vh_fade_in(double n_secs)
{
    /* create a copy of the screen without an alpha-channel (ie an alpha mask == 0) */
    SDL_Surface * img = vh_new_surface(vh_screen->w, vh_screen->h, 0);
    vh_blit(vh_screen, NULL, img, NULL);

    /* set the screen to all-black and display that */
    SDL_FillSurfaceRect(vh_screen, NULL, CLR32_BLACK);
    vh_refresh();

    dofade(n_secs, img);

    SDL_DestroySurface(img);
}


/*--------------------------------------------------------------------------
 Basic graphics plotting
--------------------------------------------------------------------------*/
void vh_set_draw_region
(
  int _drx1, int _dry1,
  int _drx2, int _dry2
)
{
    SDL_Rect rect;

    rect.x = _drx1;
    rect.y = _dry1;
    rect.w = _drx2+1-_drx1;
    rect.h = _dry2+1-_dry1;
    SDL_SetSurfaceClipRect( vh_screen, &rect );
}



/* draws an unfilled rectangle onto the given surface;
 * this function may blow up if given invalid coordinates */
void vh_rect_surface
(
    SDL_Surface *surface,
    int x1, int y1,
    int x2, int y2,
    Uint32 color
)
{
    int i,j; 
    Uint32 *screen;

    if (SDL_MUSTLOCK(surface)) SDL_LockSurface(surface);
    screen = surface->pixels;

    for (i = x1; i <= x2; i++)
    {
        screen[y1*surface->w+i] = color;
        screen[y2*surface->w+i] = color;
    }
    for (j = y1; j <= y2; j++)
    {
        screen[j*surface->w+x1] = color;
        screen[j*surface->w+x2] = color;
    }

    if (SDL_MUSTLOCK(surface)) SDL_UnlockSurface(surface);
}


/* draws a filled rectangle onto the given surface;
 * this function blows up if given invalid coordinates */
void vh_fill_rect_surface
(
    SDL_Surface *surface,
    int x1, int y1,
    int x2, int y2,
    Uint32 color
)
{
    SDL_Rect dstrect, srcrect;

    dstrect.x = x1;
    dstrect.y = y1;
    dstrect.w = x2+1-x1;
    dstrect.h = y2+1-y1;

    srcrect.x = 0;
    srcrect.y = 0;
    srcrect.w = dstrect.w;
    srcrect.h = dstrect.h;

    /* to get alpha-blending with our rect-filling we create a temp surface, fill that
     * and then let vh_blit do the blending for us */
    SDL_Surface * tmp_surface = vh_new_surface(srcrect.w, srcrect.h, 1);

    SDL_FillSurfaceRect(tmp_surface, &srcrect, color);
    
    vh_blit(tmp_surface, &srcrect, surface, &dstrect);
    SDL_DestroySurface(tmp_surface);
}


void vh_draw_raised_frame(int x1, int y1, int x2, int y2)
{
    /* bottom edge */
    vh_line(x1 + 1, y2, x2,     y2,     CLR32_GRAY70);
    /* top edge */
    vh_line(x1,     y1, x2 - 1, y1,     CLR32_GRAY20);
    /* right edge */
    vh_line(x2,     y1, x2,     y2,     CLR32_GRAY77);
    /* left edge */
    vh_line(x1,     y1, x1,     y2 - 1, CLR32_GRAY20);
}


void vh_draw_lowered_frame(int x1, int y1, int x2, int y2)
{
    /* top edge */
    vh_line(x1,     y1,     x2 - 1, y1,     CLR32_GRAY70);
    /* left edge */
    vh_line(x1,     y1 + 1, x1,     y2 - 1, CLR32_GRAY77);
    /* bottom edge */
    vh_line(x1 + 1, y2,     x2,     y2,     CLR32_GRAY20);
    /* right edge */
    vh_line(x2,     y1 + 1, x2,     y2,     CLR32_GRAY20);
}

/*--------------------------------------------------------------------------
 Bitmap handling
--------------------------------------------------------------------------*/
SDL_Surface *vh_get_img_src
(
    int x1, int y1,
    int x2, int y2,
    SDL_Surface *img_source
)
{
    SDL_Surface *toSurface;
    int i;
    unsigned char * srcpixels = (unsigned char*)img_source->pixels;


    /* the same kind of surface as the source: the screen has no alpha */
    toSurface = vh_new_surface(x2+1-x1, y2+1-y1, SDL_ISPIXELFORMAT_ALPHA(img_source->format));

    /* we might have been passed coordinates that are outside the source which will blow up our memcpy */
    int leftoffset = (x1 < 0) ? -x1 : 0;
    int rightoffset = (x2 >= img_source->w) ? (x2 - img_source->w + 1) : 0;
    int topoffset = (y1 < 0) ? -y1: 0;
    int bottomoffset = (y2 >= img_source->h) ? (y2 - img_source->h + 1) : 0;

    int destwidth = x2+1-x1-leftoffset-rightoffset;
    int destheight = y2+1-y1-topoffset-bottomoffset;
    if (destwidth <= 0 || destheight <= 0)
        return toSurface;

    /* Blitting would be a mistake here, because we need to preserve
     * the alpha channel, which blitting does not do */
    for (i = topoffset; i < (y2+1-y1-bottomoffset); i++)
        memcpy((unsigned char *) toSurface->pixels + toSurface->pitch*i + (leftoffset * 4),
               &srcpixels[(i+y1)*img_source->pitch + (x1 + leftoffset)*4],
               destwidth*4);

    return toSurface;
}



void vh_put_img
(
    int x, int y,
    SDL_Surface *a
)
{
    if (!a)
        return;

    SDL_Rect toRect;

    toRect.x = x;
    toRect.y = y;
    toRect.w = a->w;
    toRect.h = a->h;

    vh_blit( a, NULL, vh_screen, &toRect);
}

