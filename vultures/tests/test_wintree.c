/* Unit tests for vultures_wintree.c: window ids, the window tree, finding
 * the window under a point, and the event stack */

#include <stdlib.h>

#include "vtest.h"
#include "vultures_wintree.h"

/* start every test from nothing */
static struct window * fresh_root(void)
{
    vultures_wintree_destroy();
    return vultures_wintree_create_root();
}

/* what the interface does to destroy a window: children first */
static void destroy(struct window *win)
{
    vultures_wintree_unlink(win);
    while (win->first_child)
        destroy(win->first_child);
    free(win);
}

static void destroy_all(void)
{
    struct window *root = vultures_get_window(0);

    while (root && root->first_child)
        destroy(root->first_child);
    vultures_wintree_destroy();
}

static struct window * add_at(struct window *parent, int x, int y, int w, int h)
{
    struct window *win = vultures_wintree_add(parent);

    win->abs_x = x;
    win->abs_y = y;
    win->w = w;
    win->h = h;
    win->visible = 1;
    return win;
}


/* the title screen bug: a resize arrived before there were any windows */
static void test_lookup_without_windows(void)
{
    vultures_wintree_destroy();

    CHECK_PTR(vultures_get_window(0), NULL);
    CHECK_PTR(vultures_get_window(1), NULL);
    CHECK_PTR(vultures_get_window(-1), NULL);
    CHECK_PTR(vultures_get_window(1000000), NULL);
    CHECK_INT(vultures_wintree_count(), 0);

    /* no root window, so nothing to add to */
    CHECK_PTR(vultures_wintree_add(NULL), NULL);

    /* destroying nothing is harmless */
    vultures_wintree_destroy();
}


static void test_root(void)
{
    struct window *root = fresh_root();

    CHECK(root != NULL);
    CHECK_PTR(vultures_get_window(0), root);
    CHECK_INT(root->id, 0);
    CHECK_PTR(root->parent, NULL);
    CHECK_PTR(root->first_child, NULL);
    CHECK_INT(vultures_wintree_count(), 1);

    /* there is only ever one root window */
    CHECK_PTR(vultures_wintree_create_root(), NULL);
    CHECK_PTR(vultures_get_window(0), root);

    CHECK_PTR(vultures_get_window(-1), NULL);
    CHECK_PTR(vultures_get_window(1), NULL);
    CHECK_PTR(vultures_get_window(16), NULL);
    CHECK_PTR(vultures_get_window(17), NULL);

    destroy_all();
    CHECK_PTR(vultures_get_window(0), NULL);
    CHECK_INT(vultures_wintree_count(), 0);
}


static void test_children_are_linked_in_order(void)
{
    struct window *root = fresh_root();
    struct window *a = vultures_wintree_add(NULL);     /* NULL means the root window */
    struct window *b = vultures_wintree_add(root);
    struct window *c = vultures_wintree_add(root);
    struct window *b1 = vultures_wintree_add(b);

    CHECK_INT(a->id, 1);
    CHECK_INT(b->id, 2);
    CHECK_INT(c->id, 3);
    CHECK_INT(b1->id, 4);
    CHECK_PTR(vultures_get_window(2), b);
    CHECK_INT(vultures_wintree_count(), 5);

    CHECK_PTR(a->parent, root);
    CHECK_PTR(b1->parent, b);
    CHECK_PTR(root->first_child, a);
    CHECK_PTR(root->last_child, c);
    CHECK_PTR(a->sib_prev, NULL);
    CHECK_PTR(a->sib_next, b);
    CHECK_PTR(b->sib_prev, a);
    CHECK_PTR(b->sib_next, c);
    CHECK_PTR(c->sib_next, NULL);
    CHECK_PTR(b->first_child, b1);
    CHECK_PTR(b->last_child, b1);

    destroy_all();
}


static void test_unlink(void)
{
    struct window *root = fresh_root();
    struct window *a = vultures_wintree_add(root);
    struct window *b = vultures_wintree_add(root);
    struct window *c = vultures_wintree_add(root);

    struct window *d = vultures_wintree_add(root);

    /* the last of several */
    vultures_wintree_unlink(d);
    CHECK_PTR(root->first_child, a);
    CHECK_PTR(root->last_child, c);
    CHECK_PTR(c->sib_next, NULL);
    CHECK_PTR(d->parent, NULL);
    CHECK_PTR(d->sib_prev, NULL);
    free(d);

    /* from the middle */
    vultures_wintree_unlink(b);
    CHECK_PTR(vultures_get_window(2), NULL);
    CHECK_INT(vultures_wintree_count(), 3);
    CHECK_PTR(a->sib_next, c);
    CHECK_PTR(c->sib_prev, a);
    CHECK_PTR(root->first_child, a);
    CHECK_PTR(root->last_child, c);
    free(b);

    /* the first one */
    vultures_wintree_unlink(a);
    CHECK_PTR(root->first_child, c);
    CHECK_PTR(root->last_child, c);
    CHECK_PTR(c->sib_prev, NULL);
    free(a);

    /* the only one */
    vultures_wintree_unlink(c);
    CHECK_PTR(root->first_child, NULL);
    CHECK_PTR(root->last_child, NULL);
    CHECK_INT(vultures_wintree_count(), 1);

    /* unlinking twice must not count the window out twice */
    vultures_wintree_unlink(c);
    CHECK_INT(vultures_wintree_count(), 1);
    free(c);

    destroy_all();
}


static void test_ids_are_reused(void)
{
    struct window *root = fresh_root();
    struct window *a = vultures_wintree_add(root);
    struct window *b = vultures_wintree_add(root);
    struct window *c = vultures_wintree_add(root);
    struct window *again;

    (void)a;
    (void)c;
    destroy(b);
    again = vultures_wintree_add(root);
    CHECK_INT(again->id, 2);
    CHECK_PTR(vultures_get_window(2), again);

    /* it is the newest child all the same */
    CHECK_PTR(root->last_child, again);

    destroy_all();
}


/* the table starts with room for 16 windows and has to grow without losing
 * or renumbering any of them */
static void test_table_grows(void)
{
    struct window *root = fresh_root();
    struct window *wins[100];
    int i;

    for (i = 1; i < 100; i++)
    {
        wins[i] = vultures_wintree_add(root);
        CHECK(wins[i] != NULL);
        if (!wins[i])
            return;
        CHECK_INT(wins[i]->id, i);
    }

    CHECK_INT(vultures_wintree_count(), 100);
    CHECK_PTR(vultures_get_window(0), root);
    for (i = 1; i < 100; i++)
        CHECK_PTR(vultures_get_window(i), wins[i]);
    CHECK_PTR(vultures_get_window(100), NULL);
    CHECK_PTR(vultures_get_window(5000), NULL);

    /* free a low id and a high one; the low one is handed out first */
    destroy(wins[70]);
    destroy(wins[7]);
    CHECK_INT(vultures_wintree_add(root)->id, 7);
    CHECK_INT(vultures_wintree_add(root)->id, 70);
    CHECK_INT(vultures_wintree_add(root)->id, 100);

    destroy_all();
}


static void test_destroying_a_parent_takes_its_children(void)
{
    struct window *root = fresh_root();
    struct window *a = vultures_wintree_add(root);
    struct window *a1 = vultures_wintree_add(a);
    struct window *a2 = vultures_wintree_add(a);
    struct window *a1x = vultures_wintree_add(a1);
    struct window *b = vultures_wintree_add(root);

    (void)a2;
    (void)a1x;
    CHECK_INT(vultures_wintree_count(), 6);
    destroy(a);
    CHECK_INT(vultures_wintree_count(), 2);
    CHECK_PTR(root->first_child, b);
    CHECK_PTR(root->last_child, b);
    CHECK_PTR(vultures_get_window(1), NULL);
    CHECK_PTR(vultures_get_window(2), NULL);
    CHECK_PTR(vultures_get_window(5), b);

    destroy_all();
}


/* the drawing code walks the whole tree like this */
static void test_walk_visits_every_window_once(void)
{
    struct window *root = fresh_root();
    struct window *a = vultures_wintree_add(root);
    struct window *a1 = vultures_wintree_add(a);
    struct window *a2 = vultures_wintree_add(a);
    struct window *b = vultures_wintree_add(root);
    struct window *b1 = vultures_wintree_add(b);
    struct window *expected[5];
    struct window *cur = root;
    int descend = 1, seen = 0;

    expected[0] = a; expected[1] = a1; expected[2] = a2; expected[3] = b; expected[4] = b1;

    for (;;)
    {
        cur = vultures_walk_winlist(cur, &descend);
        if (cur == root || !cur || seen > 20)
            break;
        /* on the way back up, parents come by a second time */
        if (!descend)
            continue;
        if (seen < 5)
            CHECK_PTR(cur, expected[seen]);
        seen++;
    }
    CHECK_PTR(cur, root);
    CHECK_INT(seen, 5);

    destroy_all();
}


/* clearing descend skips a window's children, as for a hidden window */
static void test_walk_can_skip_children(void)
{
    struct window *root = fresh_root();
    struct window *a = vultures_wintree_add(root);
    struct window *a1 = vultures_wintree_add(a);
    struct window *b = vultures_wintree_add(root);
    struct window *cur;
    int descend = 1;

    (void)a1;
    cur = vultures_walk_winlist(root, &descend);
    CHECK_PTR(cur, a);
    descend = 0;
    cur = vultures_walk_winlist(cur, &descend);
    CHECK_PTR(cur, b);
    CHECK_INT(descend, 1);

    destroy_all();
}


static void test_window_from_point(void)
{
    struct window *root = fresh_root();
    struct window *left, *right, *button, *hidden, *over;
    point p;

    root->w = 800;
    root->h = 600;
    left = add_at(root, 100, 100, 200, 200);
    button = add_at(left, 150, 150, 50, 20);
    right = add_at(root, 500, 100, 200, 200);

    /* nothing but the root window here */
    p.x = 10; p.y = 10;
    CHECK_PTR(vultures_get_window_from_point(root, p), root);

    p.x = 110; p.y = 110;
    CHECK_PTR(vultures_get_window_from_point(root, p), left);

    /* the deepest window under the point is the one */
    p.x = 160; p.y = 160;
    CHECK_PTR(vultures_get_window_from_point(root, p), button);

    p.x = 600; p.y = 200;
    CHECK_PTR(vultures_get_window_from_point(root, p), right);

    /* a window's edges belong to it, on all four sides */
    p.x = 100; p.y = 100;
    CHECK_PTR(vultures_get_window_from_point(root, p), left);
    p.x = 300; p.y = 300;
    CHECK_PTR(vultures_get_window_from_point(root, p), left);
    p.x = 301; p.y = 300;
    CHECK_PTR(vultures_get_window_from_point(root, p), root);
    p.x = 99; p.y = 100;
    CHECK_PTR(vultures_get_window_from_point(root, p), root);

    /* a hidden window is not found, and neither is what lies in it */
    hidden = add_at(root, 0, 400, 100, 100);
    add_at(hidden, 10, 410, 20, 20);
    hidden->visible = 0;
    p.x = 15; p.y = 415;
    CHECK_PTR(vultures_get_window_from_point(root, p), root);

    /* where windows overlap, the newer one is on top */
    over = add_at(root, 250, 250, 100, 100);
    p.x = 260; p.y = 260;
    CHECK_PTR(vultures_get_window_from_point(root, p), over);

    /* the search can start below the root window */
    p.x = 160; p.y = 160;
    CHECK_PTR(vultures_get_window_from_point(left, p), button);
    p.x = 600; p.y = 200;
    CHECK_PTR(vultures_get_window_from_point(left, p), left);

    destroy_all();
}


static void test_eventstack_is_last_in_first_out(void)
{
    vultures_event *ev;

    vultures_eventstack_destroy();
    CHECK_PTR(vultures_eventstack_get(), NULL);

    /* how a click on the map is queued: the position, then the key that is
     * to be answered first */
    vultures_eventstack_add(0, 12, 7, 3);
    vultures_eventstack_add('y', -1, -1, 1);

    ev = vultures_eventstack_get();
    CHECK(ev != NULL);
    if (ev)
    {
        CHECK_INT(ev->num, 'y');
        CHECK_INT(ev->x, -1);
        CHECK_INT(ev->y, -1);
        CHECK_INT(ev->rtype, 1);
    }

    ev = vultures_eventstack_get();
    CHECK(ev != NULL);
    if (ev)
    {
        CHECK_INT(ev->num, 0);
        CHECK_INT(ev->x, 12);
        CHECK_INT(ev->y, 7);
        CHECK_INT(ev->rtype, 3);
    }

    CHECK_PTR(vultures_eventstack_get(), NULL);
    CHECK_PTR(vultures_eventstack_get(), NULL);

    vultures_eventstack_destroy();
}


/* the stack holds V_EVENTSTACK_SIZE events; more are dropped (with a
 * warning on stdout) and the ones that are there survive */
static void test_eventstack_overflow(void)
{
    vultures_event *ev;
    int i;

    vultures_eventstack_destroy();
    for (i = 0; i < V_EVENTSTACK_SIZE + 5; i++)
        vultures_eventstack_add(i, 0, 0, 0);

    for (i = V_EVENTSTACK_SIZE - 1; i >= 0; i--)
    {
        ev = vultures_eventstack_get();
        CHECK(ev != NULL);
        if (ev)
            CHECK_INT(ev->num, i);
    }
    CHECK_PTR(vultures_eventstack_get(), NULL);

    /* and it works again afterwards */
    vultures_eventstack_add(42, 1, 2, 3);
    ev = vultures_eventstack_get();
    CHECK(ev != NULL);
    if (ev)
        CHECK_INT(ev->num, 42);

    vultures_eventstack_destroy();
    CHECK_PTR(vultures_eventstack_get(), NULL);
}


int main(void)
{
    RUN(test_lookup_without_windows);
    RUN(test_root);
    RUN(test_children_are_linked_in_order);
    RUN(test_unlink);
    RUN(test_ids_are_reused);
    RUN(test_table_grows);
    RUN(test_destroying_a_parent_takes_its_children);
    RUN(test_walk_visits_every_window_once);
    RUN(test_walk_can_skip_children);
    RUN(test_window_from_point);
    RUN(test_eventstack_is_last_in_first_out);
    RUN(test_eventstack_overflow);
    return vtest_done();
}
