/* Copyright (c) Jaakko Peltonen, 2000				  */
/* Copyright (c) Daniel Thaler, 2006				  */
/* NetHack may be freely redistributed.  See license for details. */

#ifndef _vh_gra_h_
#define _vh_gra_h_

#include <SDL3/SDL.h>
#include "vh_types.h"

#define vh_rect(x1,y1,x2,y2,cindex)      vh_rect_surface(vh_screen,x1,y1,x2,y2,cindex)
#define vh_fill_rect(x1,y1,x2,y2,cindex) vh_fill_rect_surface(vh_screen,x1,y1,x2,y2,cindex)
#define vh_line(x1,y1,x2,y2,cindex)      vh_rect_surface(vh_screen,x1,y1,x2,y2,cindex)
#define vh_get_img(x1,y1,x2,y2)          vh_get_img_src(x1,y1,x2,y2,vh_screen)

extern void vh_fade_out(double);
extern void vh_fade_in(double);
extern void vh_set_draw_region(int, int, int, int);
extern void vh_rect_surface(SDL_Surface *,int, int, int, int, Uint32);
extern void vh_fill_rect_surface(SDL_Surface *,int, int, int, int, Uint32);
extern SDL_Surface *vh_get_img_src(int, int, int, int, SDL_Surface *);
extern void vh_put_img(int, int, SDL_Surface *);
extern void vh_draw_raised_frame(int x1, int y1, int x2, int y2);
extern void vh_draw_lowered_frame(int x1, int y1, int x2, int y2);

extern const SDL_PixelFormatDetails * vh_px_format;
extern SDL_Surface *vh_new_surface(int width, int height, int alpha);
extern void vh_blit(SDL_Surface *src, const SDL_Rect *srcrect, SDL_Surface *dst, SDL_Rect *dstrect);


#define DEF_AMASK 0xff000000

extern Uint32 CLR32_BLACK;
extern Uint32 CLR32_BLACK_A30;
extern Uint32 CLR32_BLACK_A50;
extern Uint32 CLR32_BLACK_A70;
extern Uint32 CLR32_GREEN;
extern Uint32 CLR32_YELLOW;
extern Uint32 CLR32_ORANGE;
extern Uint32 CLR32_RED;
extern Uint32 CLR32_GRAY20;
extern Uint32 CLR32_GRAY70;
extern Uint32 CLR32_GRAY77;
extern Uint32 CLR32_PURPLE44;
extern Uint32 CLR32_LIGHTPINK;
extern Uint32 CLR32_LIGHTGREEN;
extern Uint32 CLR32_BROWN;
extern Uint32 CLR32_WHITE;
extern Uint32 CLR32_BLESS_BLUE;
extern Uint32 CLR32_CURSE_RED;
extern Uint32 CLR32_GOLD_SHADE;

#endif /* _vh_gra_h_ */
