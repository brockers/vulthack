/* Copyright (c) Daniel Thaler, 2006   */
/* NetHack may be freely redistributed under the Nethack General Public License
 * See nethack/dat/license for details */

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "vh_txt.h"
#include "vh_gra.h"
#include "vh_gen.h"
#include "vh_win.h"

#define VH_MAX_FONTS  2

/* the rest of vulthack gets these defines indirectly from nethack code.
 * but I'd prefer not to pull all that in here */
#define TRUE 1
#define FALSE 0

static struct vh_font {
             TTF_Font * fontptr;
             char lineheight;
} * vh_fonts = NULL;


/* load a font from a ttf file with the given fontindex and pointsize as font font_id */
int vh_load_font (int font_id, const char * ttf_filename, int fontindex, int pointsize)
{
    TTF_Font * newfont;
    if(!TTF_WasInit())
    {
        if (!TTF_Init())
            return FALSE;

        if (!vh_fonts)
            vh_fonts = calloc(VH_MAX_FONTS, sizeof(struct vh_font));
    }

    /* font_id should always be passed as a #define, which is always <  VH_MAX_FONTS */
    if (font_id >= VH_MAX_FONTS)
        return FALSE;

    {
        SDL_PropertiesID props = SDL_CreateProperties();

        SDL_SetStringProperty(props, TTF_PROP_FONT_CREATE_FILENAME_STRING, ttf_filename);
        SDL_SetFloatProperty(props, TTF_PROP_FONT_CREATE_SIZE_FLOAT, pointsize);
        SDL_SetNumberProperty(props, TTF_PROP_FONT_CREATE_FACE_NUMBER, fontindex);
        newfont = TTF_OpenFontWithProperties(props);
        SDL_DestroyProperties(props);
    }

    if (!newfont)
        return FALSE;

    if (vh_fonts[font_id].fontptr)
        TTF_CloseFont(vh_fonts[font_id].fontptr);

    vh_fonts[font_id].fontptr = newfont;
    vh_fonts[font_id].lineheight = TTF_GetFontAscent(newfont) + 2;

    return TRUE;
}



int vh_put_text (int font_id, const char *str, SDL_Surface *dest, int x, int y, Uint32 color)
{
    SDL_Surface * textsurface;
    SDL_Color fontcolor;
    SDL_Rect dstrect;
    char * cleaned_str;
    int len, i;

    if (font_id >= VH_MAX_FONTS || (!vh_fonts[font_id].fontptr) || !str)
        return FALSE;

    /* sanitize the input string of unprintable characters */
    len = strlen(str);
    cleaned_str = malloc(len+1);
    strcpy(cleaned_str, str);
    for (i = 0; i < len; i++)
        if (!isprint(cleaned_str[i]))
            cleaned_str[i] = ' ';


    /* extract components from the 32-bit color value */
    fontcolor.r = (color & vh_px_format->Rmask) >> vh_px_format->Rshift;
    fontcolor.g = (color & vh_px_format->Gmask) >> vh_px_format->Gshift;
    fontcolor.b = (color & vh_px_format->Bmask) >> vh_px_format->Bshift;
    fontcolor.a = SDL_ALPHA_OPAQUE;

    textsurface = TTF_RenderText_Blended(vh_fonts[font_id].fontptr, cleaned_str, 0, fontcolor);
    if (!textsurface)
    {
        free(cleaned_str);
        return FALSE;
    }

    free(cleaned_str);

    dstrect.x = x;
    dstrect.y = y - 1;
    dstrect.w = textsurface->w;
    dstrect.h = textsurface->h;

    vh_blit(textsurface, NULL, dest, &dstrect);
    SDL_DestroySurface(textsurface);
    
    return TRUE;
}



int vh_put_text_shadow (int font_id, const char *str, SDL_Surface *dest,
                              int x, int y, Uint32 textcolor, Uint32 shadowcolor)
{
    /* draw the shadow first */
    vh_put_text(font_id, str, dest, x+1, y+1, shadowcolor);
    /* we only truly care that the actual text got drawn, so only retrun that status */
    return vh_put_text(font_id, str, dest, x, y, textcolor);
}


/* draw text over multiple lines if it's length exceeds maxlen */
void vh_put_text_multiline(int font_id, const char *str, SDL_Surface *dest,
                                int x, int y, Uint32 color, Uint32 shadowcolor, int maxlen)
{
    char *str_copy;
    int lastfit, txtlen, lineno, text_height, endpos, startpos;

    lineno = 0;
    lastfit = 0;
    startpos = endpos = 0;
    text_height = vh_text_height(font_id, str);

    /* lastfit is true when the last segment has been fit onto the surface (drawn) */
    while (!lastfit)
    {
        lastfit = 1;

        startpos = startpos + endpos;
        str_copy = strdup(str + startpos);
        endpos = strlen(str_copy) - 1;

        txtlen = vh_text_length(font_id, str_copy);

        /* split word off the end of the string until it is short enough to fit */
        while (txtlen > maxlen)
        {
            /* a piece will be split off the end, so this is not the last piece */
            lastfit = 0;

            /* find a suitable place to split */
            while (endpos && !isspace(str_copy[endpos]))
                endpos--;

            /* prevent infinite loops if a long word doesn't fit */
            if (endpos == 0)
            {
                endpos = strlen(str_copy) - 1;
                lastfit = 1;
                break;
            }

            /* truncate the text */
            str_copy[endpos++] = '\0';
            txtlen = vh_text_length(font_id, str_copy);
        }
        vh_put_text_shadow(font_id, str_copy, dest, x, y + lineno * text_height, color, shadowcolor);

        free(str_copy);
        lineno++;
    }
}



int vh_text_length (int font_id, const char *str)
{
    int width = 0, height = 0;

    if (!vh_fonts[font_id].fontptr || !str)
        return 0;

    TTF_GetStringSize(vh_fonts[font_id].fontptr, str, 0, &width, &height);

    return width;
}



int vh_text_height (int font_id, const char *str)
{
    int width = 0, height = 0;

    if (!vh_fonts[font_id].fontptr || !str)
        return 0;

    TTF_GetStringSize(vh_fonts[font_id].fontptr, str, 0, &width, &height);

    return height;
}



int vh_get_lineheight(int font_id)
{
    if (font_id < VH_MAX_FONTS && vh_fonts[font_id].fontptr)
        return vh_fonts[font_id].lineheight;
    return 0;
}



void vh_free_fonts()
{
    int font_id;

    for (font_id = 0; font_id < VH_MAX_FONTS; font_id++)
    {
        if (vh_fonts[font_id].fontptr)
            TTF_CloseFont(vh_fonts[font_id].fontptr);
        vh_fonts[font_id].fontptr = NULL;
    }

    free(vh_fonts);
    vh_fonts = NULL;

    TTF_Quit();
}
