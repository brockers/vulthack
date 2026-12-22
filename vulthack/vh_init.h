/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Jaakko Peltonen, 2000 */

#ifndef _vh_init_h_
#define _vh_init_h_


/* exported functions */
extern void          vh_show_logo_screen(void);
extern void          vh_show_ending(struct window * win);
extern int           vh_init_graphics(void);
extern void          vh_destroy_graphics(void);

extern void vh_askname(void);
extern void vh_player_selection(void);

#endif
