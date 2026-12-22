/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Daniel Thaler, 2006                              */

/*
 * Bookkeeping for the interface's windows; see vh_wintree.h.
 *
 * This file must not call SDL or the game: it only handles struct window as
 * data.  It is built into the game and also, on its own, into the unit
 * tests in tests/.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vh_wintree.h"

#define V_WINTABLE_STEP 16

/* the window with id n is vh_windows[n]; the root window has id 0 */
static struct window ** vh_windows = NULL;
static int windowcount_cur = 0;
static int windowcount_max = 0;

static vh_event * vh_eventstack = NULL;
static int vh_eventstack_top = -1;


/******************************
 * the window table and the tree
 ******************************/

/* make the window table and the root window, which gets id 0.  The root
 * window comes back zeroed; the caller fills it in. Returns NULL if there
 * is a root window already or no memory for one. */
struct window * vh_wintree_create_root(void)
{
    struct window * root;

    if (vh_windows)
        return NULL;

    vh_windows = calloc(V_WINTABLE_STEP, sizeof(struct window*));
    root = calloc(1, sizeof(struct window));
    if (!vh_windows || !root)
    {
        free(vh_windows);
        free(root);
        vh_windows = NULL;
        return NULL;
    }

    windowcount_max = V_WINTABLE_STEP;
    windowcount_cur = 1;
    vh_windows[0] = root;

    return root;
}


/* make a new window as the last child of parent (of the root window, if
 * parent is NULL) and give it the lowest free id.  The window comes back
 * zeroed apart from its id and its links.  Returns NULL if there is no root
 * window yet or no memory. */
struct window * vh_wintree_add(struct window * parent)
{
    int winid = 1;
    struct window * newwin;
    struct window ** newtable;

    if (!vh_windows)
        return NULL;

    /* if necessary make space in the table */
    if (windowcount_cur == windowcount_max)
    {
        newtable = realloc(vh_windows,
                        (windowcount_max + V_WINTABLE_STEP) * sizeof(struct window*));
        if (!newtable)
            return NULL;

        vh_windows = newtable;
        memset(&vh_windows[windowcount_max], 0, V_WINTABLE_STEP * sizeof(struct window*));

        /* no need to search through the first windowcount_max ids, they're all taken */
        winid = windowcount_max;
        windowcount_max += V_WINTABLE_STEP;
    }

    if (!parent)
        parent = vh_windows[0];

    /* find an id for the new window */
    while (winid < windowcount_max && vh_windows[winid])
        winid++;

    /* cannot happen: the table has more slots than windows */
    if (winid == windowcount_max)
        return NULL;

    newwin = calloc(1, sizeof(struct window));
    if (!newwin)
        return NULL;

    vh_windows[winid] = newwin;
    windowcount_cur++;

    newwin->id = winid;
    newwin->parent = parent;

    /* add it to the parent's list of children */
    newwin->sib_prev = parent->last_child;
    if (parent->first_child)
        parent->last_child->sib_next = newwin;
    else
        parent->first_child = newwin;
    parent->last_child = newwin;

    return newwin;
}


/* take a window out of the table and out of the tree.  Its children stay
 * attached to it, and it is not freed. */
void vh_wintree_unlink(struct window * win)
{
    /* remove from the id table */
    if (win->id >= 0 && win->id < windowcount_max && vh_windows[win->id] == win)
    {
        vh_windows[win->id] = NULL;
        windowcount_cur--;
    }

    /* the root window has no parent */
    if (win->parent)
    {
        /* a list remembers the row that was toggled last; it must not go
         * on pointing at one that is about to be freed */
        if (win->parent->pd.ow_lasttoggled == win)
            win->parent->pd.ow_lasttoggled = NULL;

        if (win->parent->first_child == win)
            win->parent->first_child = win->sib_next;

        if (win->parent->last_child == win)
            win->parent->last_child = win->sib_prev;
    }

    /* remove from the linked list of siblings */
    if (win->sib_prev)
        win->sib_prev->sib_next = win->sib_next;

    if (win->sib_next)
        win->sib_next->sib_prev = win->sib_prev;

    win->parent = win->sib_prev = win->sib_next = NULL;
}


/* free the root window and the table.  The caller destroys the other
 * windows first; the table forgets any that are left. */
void vh_wintree_destroy(void)
{
    if (!vh_windows)
        return;

    free(vh_windows[0]);
    free(vh_windows);
    vh_windows = NULL;
    windowcount_cur = 0;
    windowcount_max = 0;
}


/* the number of windows, the root window included */
int vh_wintree_count(void)
{
    return windowcount_cur;
}


/* the window with this id, or NULL.  There are no windows at all while the
 * logo is shown, and none again once the interface has shut down. */
struct window * vh_get_window(int winid)
{
    if (winid < 0 || winid >= windowcount_max)
        return NULL;

    return vh_windows[winid];
}


/* step through a tree of windows, parents before their children.  Start
 * with *descend = 1; clearing it before a call skips the children of win.
 * The walk is over when it arrives back at the window it started from. */
struct window * vh_walk_winlist(struct window * win, int * descend)
{
    /* 1) try to descend to child */
    if (*descend && win->first_child)
        return win->first_child;

    /* 2) try sibling*/
    if (win->sib_next)
    {
        *descend = 1;
        return win->sib_next;
    }

    /* 3) ascend to parent and set *descend = 0 to prevent infinite loops */
    *descend = 0;
    return win->parent;
}


/* find the window under the mouse, starting from topwin */
struct window * vh_get_window_from_point(struct window * topwin, point mouse)
{
    struct window *winptr, *nextwin;

    winptr = topwin;

    /* as each child window is completely contained by its parent we can descend
     * into every child window that is under the cursor until no further descent
     * is possible. The child lists are traversed in reverse because newer child
     * windows are considered to be on top if child windows overlap */
    while (winptr->last_child)
    {
        nextwin = winptr->last_child;

        while (nextwin && (nextwin->abs_x > mouse.x || nextwin->abs_y > mouse.y ||
                          (nextwin->abs_x + nextwin->w) < mouse.x ||
                          (nextwin->abs_y + nextwin->h) < mouse.y || !nextwin->visible))
            nextwin = nextwin->sib_prev;

        if (nextwin)
            winptr = nextwin;
        else return winptr;
    }
    return winptr;
}


/* the child of a window that has this key ("accelerator"), or NULL */
struct window * vh_accel_to_win(struct window * parent, char accel)
{
    struct window * child;

    for (child = parent->first_child; child; child = child->sib_next)
        if (child->accelerator == accel)
            return child;

    return NULL;
}


/******************************
 * the event stack
 ******************************/

/* push an event onto the eventstack; the last one pushed is the first one
 * the game gets */
void vh_eventstack_add(int num, int x, int y, int rtype)
{
    if (!vh_eventstack)
    {
        vh_eventstack = malloc(V_EVENTSTACK_SIZE * sizeof(vh_event));
        if (!vh_eventstack)
            return;
        vh_eventstack_top = -1;
    }

    vh_eventstack_top++;
    if (vh_eventstack_top >= V_EVENTSTACK_SIZE)
    {
        printf("WARNING: eventstack full.\n");
        vh_eventstack_top = V_EVENTSTACK_SIZE - 1;
        return;
    }

    vh_eventstack[vh_eventstack_top].num = num;
    vh_eventstack[vh_eventstack_top].x = x;
    vh_eventstack[vh_eventstack_top].y = y;
    vh_eventstack[vh_eventstack_top].rtype = rtype;
}


/* pop an event off the eventstack; NULL if it is empty.  The event is only
 * good until the next one is pushed. */
vh_event * vh_eventstack_get(void)
{
    if (!vh_eventstack)
        return NULL;

    /* stack empty? */
    if (vh_eventstack_top >= V_EVENTSTACK_SIZE || vh_eventstack_top < 0)
        return NULL;

    vh_eventstack_top--;

    return &vh_eventstack[vh_eventstack_top+1];
}


void vh_eventstack_destroy(void)
{
    free(vh_eventstack);
    vh_eventstack = NULL;
    vh_eventstack_top = -1;
}
