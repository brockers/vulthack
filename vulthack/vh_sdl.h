/* Copyright (c) Jaakko Peltonen, 2001				  */
/* NetHack may be freely redistributed.  See license for details. */

/*-------------------------------------------------------------------
 vh_sdl.h : SDL API calls for Vulthack windowing system.
 Requires SDL 3.
-------------------------------------------------------------------*/

#ifndef _vh_sdl_h_
#define _vh_sdl_h_

#include <SDL3/SDL.h>
#include "vh_gra.h"
#include "vh_input.h"


/* low-level event handling */
extern void vh_wait_event(vh_input * event, int wait_timeout);
extern int vh_poll_event(vh_input * event);
extern void vh_wait_input(vh_input * event, int wait_timeout);
extern void vh_wait_key(vh_input * event);

/* Graphics initialization and closing */
extern void vh_enter_graphics_mode(void);
extern void vh_exit_graphics_mode(void);

/* Display updaters */
extern void vh_refresh(void);
extern void vh_refresh_region(int, int, int, int);

/* Miscellaneous */
extern int vh_convertkey(vh_keysym * keysym);
extern int vh_mouse_in_window(void);
extern int vh_left_shift_held(void);
extern void vh_set_screensize(void);


extern SDL_Surface *vh_screen;

#endif
