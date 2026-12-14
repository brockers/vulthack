/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Daniel Thaler, 2006                              */

#ifndef _vultures_wintree_h_
#define _vultures_wintree_h_

/*
 * Bookkeeping for the interface's windows: the table that maps window ids
 * to windows, the tree the windows form, and the stack of answers that are
 * queued for the game.  None of this draws anything.
 */

#include "vultures_types.h"

#define V_EVENTSTACK_SIZE 32

typedef struct event {
    int x, y;
    int num;
    int rtype;
} vultures_event;

/* the window table and the tree */
extern struct window * vultures_wintree_create_root(void);
extern struct window * vultures_wintree_add(struct window * parent);
extern void vultures_wintree_unlink(struct window * win);
extern void vultures_wintree_destroy(void);
extern int vultures_wintree_count(void);
extern struct window * vultures_get_window(int winid);
extern struct window * vultures_walk_winlist(struct window * win, int * descend);
extern struct window * vultures_get_window_from_point(struct window * topwin, point mouse);

/* the event stack */
extern void vultures_eventstack_add(int num, int x, int y, int rtype);
extern vultures_event * vultures_eventstack_get(void);
extern void vultures_eventstack_destroy(void);

#endif
