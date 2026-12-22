/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Daniel Thaler, 2006                              */

#ifndef _vh_wintree_h_
#define _vh_wintree_h_

/*
 * Bookkeeping for the interface's windows: the table that maps window ids
 * to windows, the tree the windows form, and the stack of answers that are
 * queued for the game.  None of this draws anything.
 */

#include "vh_types.h"

#define V_EVENTSTACK_SIZE 32

typedef struct event {
    int x, y;
    int num;
    int rtype;
} vh_event;

/* the window table and the tree */
extern struct window * vh_wintree_create_root(void);
extern struct window * vh_wintree_add(struct window * parent);
extern void vh_wintree_unlink(struct window * win);
extern void vh_wintree_destroy(void);
extern int vh_wintree_count(void);
extern struct window * vh_get_window(int winid);
extern struct window * vh_walk_winlist(struct window * win, int * descend);
extern struct window * vh_get_window_from_point(struct window * topwin, point mouse);
extern struct window * vh_accel_to_win(struct window * parent, char accel);

/* the event stack */
extern void vh_eventstack_add(int num, int x, int y, int rtype);
extern vh_event * vh_eventstack_get(void);
extern void vh_eventstack_destroy(void);

#endif
