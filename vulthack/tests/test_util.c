/* Unit tests for vh_util.c: map squares and pixels, rectangles,
 * menu letters, stopping travel, menu columns, labels of the naming and loot menus */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <setjmp.h>
#include <stdint.h>
#include "vtest.h"
#include "vh_util.h"

#define WIN_W 1680
#define WIN_H 1050

static point pt(int x, int y)
{
    point p;

    p.x = x;
    p.y = y;
    return p;
}


static void test_view_centre_is_window_centre(void)
{
    point px = vh_map_to_px(pt(40, 10), WIN_W, WIN_H, 40, 10);
    point sq;

    CHECK_INT(px.x, WIN_W / 2);
    CHECK_INT(px.y, WIN_H / 2);

    sq = vh_px_to_map(pt(WIN_W / 2, WIN_H / 2), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 40);
    CHECK_INT(sq.y, 10);
}


/* the map is isometric: a step east goes right and down on the screen, a
 * step south goes left and down */
static void test_neighbours(void)
{
    point centre = vh_map_to_px(pt(40, 10), WIN_W, WIN_H, 40, 10);
    point east = vh_map_to_px(pt(41, 10), WIN_W, WIN_H, 40, 10);
    point south = vh_map_to_px(pt(40, 11), WIN_W, WIN_H, 40, 10);
    point southeast = vh_map_to_px(pt(41, 11), WIN_W, WIN_H, 40, 10);

    CHECK_INT(east.x - centre.x, V_MAP_XMOD);
    CHECK_INT(east.y - centre.y, V_MAP_YMOD);
    CHECK_INT(south.x - centre.x, -V_MAP_XMOD);
    CHECK_INT(south.y - centre.y, V_MAP_YMOD);
    CHECK_INT(southeast.x - centre.x, 0);
    CHECK_INT(southeast.y - centre.y, 2 * V_MAP_YMOD);
}


/* a click on the middle of any square that is on the screen finds that
 * square again, wherever the view is centred */
static void test_round_trip(void)
{
    static const int views[][2] = { {40, 10}, {1, 1}, {79, 20}, {5, 18}, {70, 3} };
    unsigned v;
    int x, y, bad = 0, tried = 0;

    for (v = 0; v < sizeof(views) / sizeof(views[0]); v++)
        for (x = 1; x < 80; x++)
            for (y = 0; y < 21; y++)
            {
                point px = vh_map_to_px(pt(x, y), WIN_W, WIN_H, views[v][0], views[v][1]);
                point sq;

                /* map_to_px pins squares that are off the top or the left
                 * to the edge; those do not come back */
                if (px.x <= 0 || px.y <= 0 || px.x >= WIN_W || px.y >= WIN_H)
                    continue;

                sq = vh_px_to_map(px, WIN_W, WIN_H, views[v][0], views[v][1]);
                tried++;
                if (sq.x != x || sq.y != y)
                    bad++;
            }

    CHECK(tried > 1000);
    CHECK_INT(bad, 0);
}


/* a square is a diamond 2*XMOD wide and 2*YMOD high: points just inside
 * its corners belong to it, points just outside to its neighbours */
static void test_diamond_edges(void)
{
    point c = vh_map_to_px(pt(40, 10), WIN_W, WIN_H, 40, 10);
    point sq;

    sq = vh_px_to_map(pt(c.x + V_MAP_XMOD - 2, c.y), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 40);
    CHECK_INT(sq.y, 10);
    sq = vh_px_to_map(pt(c.x - V_MAP_XMOD + 2, c.y), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 40);
    CHECK_INT(sq.y, 10);
    sq = vh_px_to_map(pt(c.x, c.y - V_MAP_YMOD + 1), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 40);
    CHECK_INT(sq.y, 10);
    sq = vh_px_to_map(pt(c.x, c.y + V_MAP_YMOD - 1), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 40);
    CHECK_INT(sq.y, 10);

    /* past the right corner is the square to the north-east on screen,
     * which is one east and one north on the map */
    sq = vh_px_to_map(pt(c.x + V_MAP_XMOD + 2, c.y), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 41);
    CHECK_INT(sq.y, 9);
    /* straight down the screen is one east and one south */
    sq = vh_px_to_map(pt(c.x, c.y + V_MAP_YMOD + 1), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 41);
    CHECK_INT(sq.y, 11);
}


static void test_offscreen_squares_are_pinned(void)
{
    /* far to the north-west of the view: above the top of the window */
    point px = vh_map_to_px(pt(1, 1), 800, 600, 60, 18);

    CHECK_INT(px.y, 0);
    CHECK(px.x >= 0);

    /* far to the south-west: off the left */
    px = vh_map_to_px(pt(1, 20), 800, 600, 40, 1);
    CHECK_INT(px.x, 0);
}


static void test_square_is_central(void)
{
    /* the centre of the view is the centre of the screen */
    CHECK_INT(vh_square_is_central(40, 10, 40, 10, 800, 600), 1);
    /* one step away is still well inside the middle half */
    CHECK_INT(vh_square_is_central(41, 10, 40, 10, 800, 600), 1);

    /* east by n squares moves n*56 right and n*22 down.  On 800x600 the
     * middle half is x 200..599 and y 150..449 */
    CHECK_INT(vh_square_is_central(43, 10, 40, 10, 800, 600), 1);   /* x 568 */
    CHECK_INT(vh_square_is_central(44, 10, 40, 10, 800, 600), 0);   /* x 624 */
    CHECK_INT(vh_square_is_central(37, 10, 40, 10, 800, 600), 1);   /* x 232 */
    CHECK_INT(vh_square_is_central(36, 10, 40, 10, 800, 600), 0);   /* x 176 */

    /* south-east by n squares moves n*44 straight down */
    CHECK_INT(vh_square_is_central(43, 13, 40, 10, 800, 600), 1);   /* y 432 */
    CHECK_INT(vh_square_is_central(44, 14, 40, 10, 800, 600), 0);   /* y 476 */
    CHECK_INT(vh_square_is_central(37, 7, 40, 10, 800, 600), 1);    /* y 168 */
    CHECK_INT(vh_square_is_central(36, 6, 40, 10, 800, 600), 0);    /* y 124 */

    /* a bigger screen has a bigger middle */
    CHECK_INT(vh_square_is_central(44, 10, 40, 10, 1680, 1050), 1);
}


static void test_rects_overlap(void)
{
    CHECK_INT(vh_rects_overlap(0, 0, 10, 10, 5, 5, 10, 10), 1);
    CHECK_INT(vh_rects_overlap(5, 5, 10, 10, 0, 0, 10, 10), 1);
    /* one inside the other, either way round */
    CHECK_INT(vh_rects_overlap(0, 0, 100, 100, 40, 40, 5, 5), 1);
    CHECK_INT(vh_rects_overlap(40, 40, 5, 5, 0, 0, 100, 100), 1);
    /* a cross: neither holds a corner of the other */
    CHECK_INT(vh_rects_overlap(0, 40, 100, 10, 40, 0, 10, 100), 1);
    /* apart */
    CHECK_INT(vh_rects_overlap(0, 0, 10, 10, 20, 0, 10, 10), 0);
    CHECK_INT(vh_rects_overlap(0, 0, 10, 10, 0, 20, 10, 10), 0);
    /* sharing an edge or a corner is not overlapping */
    CHECK_INT(vh_rects_overlap(0, 0, 10, 10, 10, 0, 10, 10), 0);
    CHECK_INT(vh_rects_overlap(0, 0, 10, 10, 0, 10, 10, 10), 0);
    CHECK_INT(vh_rects_overlap(0, 0, 10, 10, 10, 10, 10, 10), 0);
    /* one pixel in */
    CHECK_INT(vh_rects_overlap(0, 0, 10, 10, 9, 9, 10, 10), 1);
    /* an empty rectangle overlaps nothing */
    CHECK_INT(vh_rects_overlap(0, 0, 10, 10, 5, 5, 0, 0), 0);
    CHECK_INT(vh_rects_overlap(5, 5, 0, 10, 0, 0, 10, 10), 0);
}


static void test_rect_intersect(void)
{
    vh_rect r = { -1, -1, -1, -1 };

    CHECK_INT(vh_rect_intersect(0, 0, 100, 50, 60, 20, 100, 100, &r), 1);
    CHECK_INT(r.x, 60);
    CHECK_INT(r.y, 20);
    CHECK_INT(r.w, 40);
    CHECK_INT(r.h, 30);

    /* one inside the other */
    CHECK_INT(vh_rect_intersect(10, 10, 5, 5, 0, 0, 100, 100, &r), 1);
    CHECK_INT(r.x, 10);
    CHECK_INT(r.w, 5);

    /* apart, and only touching: nothing, and *out is left alone */
    r.x = 77;
    CHECK_INT(vh_rect_intersect(0, 0, 10, 10, 20, 0, 10, 10, &r), 0);
    CHECK_INT(vh_rect_intersect(0, 0, 10, 10, 10, 0, 10, 10, &r), 0);
    CHECK_INT(vh_rect_intersect(0, 0, 10, 10, 0, 10, 10, 10, &r), 0);
    CHECK_INT(r.x, 77);
}


static void test_invalid_list(void)
{
    int x1, y1, x2, y2;

    vh_invalid_reset();
    CHECK_INT(vh_invalid_count(), 0);
    CHECK_INT(vh_invalid_overlaps(0, 0, 1000, 1000), 0);
    CHECK_INT(vh_invalid_bounds(&x1, &y1, &x2, &y2), 0);

    vh_invalid_add(100, 100, 50, 40);
    CHECK_INT(vh_invalid_count(), 1);
    CHECK_INT(vh_invalid_rects()[0].x, 100);
    CHECK_INT(vh_invalid_rects()[0].h, 40);

    /* the same again, and one inside it, add nothing */
    vh_invalid_add(100, 100, 50, 40);
    CHECK_INT(vh_invalid_count(), 1);
    vh_invalid_add(110, 110, 10, 10);
    vh_invalid_add(100, 100, 50, 10);
    CHECK_INT(vh_invalid_count(), 1);

    /* one beside it is added */
    vh_invalid_add(300, 20, 10, 10);
    CHECK_INT(vh_invalid_count(), 2);

    /* one that holds a known one takes its place */
    vh_invalid_add(90, 90, 100, 100);
    CHECK_INT(vh_invalid_count(), 2);
    CHECK_INT(vh_invalid_rects()[0].x, 90);
    CHECK_INT(vh_invalid_rects()[0].w, 100);
    CHECK_INT(vh_invalid_rects()[1].x, 300);

    CHECK_INT(vh_invalid_overlaps(0, 0, 95, 95), 1);
    CHECK_INT(vh_invalid_overlaps(305, 25, 100, 100), 1);
    CHECK_INT(vh_invalid_overlaps(0, 0, 90, 90), 0);
    CHECK_INT(vh_invalid_overlaps(200, 100, 50, 50), 0);

    /* the rectangle around them all */
    CHECK_INT(vh_invalid_bounds(&x1, &y1, &x2, &y2), 1);
    CHECK_INT(x1, 90);
    CHECK_INT(y1, 20);
    CHECK_INT(x2, 310);
    CHECK_INT(y2, 190);

    vh_invalid_reset();
    CHECK_INT(vh_invalid_count(), 0);
    CHECK_PTR(vh_invalid_rects(), NULL);
    CHECK_INT(vh_invalid_overlaps(0, 0, 1000, 1000), 0);
}


static void test_invalid_many(void)
{
    int i, x1, y1, x2, y2;

    /* more than one block of the list */
    vh_invalid_reset();
    for (i = 0; i < 100; i++)
        vh_invalid_add(i * 20, i * 10, 5, 5);
    CHECK_INT(vh_invalid_count(), 100);
    CHECK_INT(vh_invalid_rects()[99].x, 1980);
    CHECK_INT(vh_invalid_bounds(&x1, &y1, &x2, &y2), 1);
    CHECK_INT(x1, 0);
    CHECK_INT(y1, 0);
    CHECK_INT(x2, 1985);
    CHECK_INT(y2, 995);

    /* left of and above the screen's corner counts as well; one without
     * a size does not */
    vh_invalid_reset();
    vh_invalid_add(5000, 5000, 0, 10);
    CHECK_INT(vh_invalid_bounds(&x1, &y1, &x2, &y2), 0);
    vh_invalid_add(-30, -20, 10, 10);
    CHECK_INT(vh_invalid_bounds(&x1, &y1, &x2, &y2), 1);
    CHECK_INT(x1, -30);
    CHECK_INT(y1, -20);
    CHECK_INT(x2, -20);
    CHECK_INT(y2, -10);

    vh_invalid_reset();
}


static void test_menu_accelerators(void)
{
    char used[128] = "";
    int i;

    CHECK_INT(vh_find_menu_accelerator(used), 'a');
    CHECK_INT(vh_find_menu_accelerator(used), 'b');
    CHECK_STR(used, "ab");

    /* letters the game has taken are passed over */
    strcpy(used, "acd");
    CHECK_INT(vh_find_menu_accelerator(used), 'b');
    CHECK_INT(vh_find_menu_accelerator(used), 'e');
    CHECK_STR(used, "acdbe");

    /* capitals follow the small letters, the space comes last, and then
     * there are none left */
    used[0] = '\0';
    for (i = 0; i < 26; i++)
        CHECK_INT(vh_find_menu_accelerator(used), 'a' + i);
    for (i = 0; i < 26; i++)
        CHECK_INT(vh_find_menu_accelerator(used), 'A' + i);
    CHECK_INT(vh_find_menu_accelerator(used), ' ');
    CHECK_INT(vh_find_menu_accelerator(used), -1);
    CHECK_INT(strlen(used), 53);
    CHECK_INT(vh_find_menu_accelerator(used), -1);
    CHECK_INT(strlen(used), 53);
}


static vh_travel_watch fresh_watch(void)
{
    vh_travel_watch watch;

    vh_travel_watch_reset(&watch);
    return watch;
}


/* walking on, to a new square every turn, is left alone */
static void test_travel_goes_on(void)
{
    vh_travel_watch watch = fresh_watch();
    int x;

    for (x = 10; x < 30; x++)
        CHECK_INT(vh_travel_should_stop(&watch, 1, 0, x, 5), 0);
}


/* so is a hero who does not move: she is not going back and forth */
static void test_travel_standing_still(void)
{
    vh_travel_watch watch = fresh_watch();
    int turn;

    for (turn = 0; turn < 5; turn++)
        CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 10, 5), 0);
}


/* a key or a click on the way stops the travel on that turn, and the next
 * travel is not held against it */
static void test_travel_stop_requested(void)
{
    vh_travel_watch watch = fresh_watch();

    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 10, 5), 0);
    CHECK_INT(vh_travel_should_stop(&watch, 1, 1, 11, 5), 1);
    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 10, 5), 0);
    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 11, 5), 0);
}


/* back on the square of two turns ago: the travel goes back and forth */
static void test_travel_back_and_forth(void)
{
    vh_travel_watch watch = fresh_watch();

    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 10, 5), 0);
    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 11, 5), 0);
    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 10, 5), 1);

    /* the same along a column */
    watch = fresh_watch();
    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 10, 5), 0);
    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 10, 6), 0);
    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 10, 5), 1);
}


/* nothing is stopped when the hero is not travelling, even on request, and
 * squares from an earlier travel do not count for the next one */
static void test_travel_not_travelling(void)
{
    vh_travel_watch watch = fresh_watch();

    CHECK_INT(vh_travel_should_stop(&watch, 0, 1, 10, 5), 0);

    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 10, 5), 0);
    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 11, 5), 0);
    CHECK_INT(vh_travel_should_stop(&watch, 0, 0, 12, 5), 0);
    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 10, 5), 0);
}


/* the end of a travel is told once, when the game asks for a command again */
static void test_travel_finished(void)
{
    vh_travel_watch watch = fresh_watch();

    /* no travel, nothing to tell */
    CHECK_INT(vh_travel_finished(&watch, 0), 0);

    /* asked for, under way, arrived */
    vh_travel_watch_begin(&watch);
    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 10, 5), 0);
    CHECK_INT(vh_travel_finished(&watch, 1), 0);
    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 11, 5), 0);
    CHECK_INT(vh_travel_should_stop(&watch, 0, 0, 12, 5), 0);
    CHECK_INT(vh_travel_finished(&watch, 0), 1);
    CHECK_INT(vh_travel_finished(&watch, 0), 0);

    /* asked for and over without a turn taken: there was no way there */
    vh_travel_watch_begin(&watch);
    CHECK_INT(vh_travel_finished(&watch, 0), 1);
    CHECK_INT(vh_travel_finished(&watch, 0), 0);

    /* started with the game's own travel command, not by a click */
    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 10, 5), 0);
    CHECK_INT(vh_travel_finished(&watch, 0), 1);

    /* stopped by a key on the way */
    CHECK_INT(vh_travel_should_stop(&watch, 1, 0, 10, 5), 0);
    CHECK_INT(vh_travel_should_stop(&watch, 1, 1, 11, 5), 1);
    CHECK_INT(vh_travel_finished(&watch, 0), 1);
    CHECK_INT(vh_travel_finished(&watch, 0), 0);

    /* a reset forgets a travel that was asked for */
    vh_travel_watch_begin(&watch);
    vh_travel_watch_reset(&watch);
    CHECK_INT(vh_travel_finished(&watch, 0), 0);
}


#define ROW 20                              /* height of a test line */
#define STEP (ROW + V_MENU_ENTRY_SPACING)   /* from one line to the next */
#define GAP 24

/* count lines, each ROW tall and w wide, all of them choices */
static void fill_entries(vh_menu_entry *e, int count, int w)
{
    int i;

    for (i = 0; i < count; i++)
    {
        e[i].w = w;
        e[i].h = ROW;
        e[i].is_text = 0;
        e[i].is_footer = 0;
        e[i].x = e[i].y = -1;
    }
}


/* lines that fit stay in one column, one below the other */
static void test_flow_one_column(void)
{
    vh_menu_entry e[5];
    int i, used;

    fill_entries(e, 5, 100);
    CHECK_INT(vh_menu_flow(e, 5, 5 * STEP, 130, 7, 50, &used), 1);
    CHECK_INT(used, 5 * STEP);
    for (i = 0; i < 5; i++)
    {
        CHECK_INT(e[i].x, 7);
        CHECK_INT(e[i].y, 50 + i * STEP);
    }
}


/* a line that does not fit starts the next column, at the top */
static void test_flow_breaks(void)
{
    vh_menu_entry e[7];
    int used;

    fill_entries(e, 7, 100);
    CHECK_INT(vh_menu_flow(e, 7, 3 * STEP, 130, 7, 50, &used), 3);
    CHECK_INT(used, 3 * STEP);

    CHECK_INT(e[2].x, 7);
    CHECK_INT(e[2].y, 50 + 2 * STEP);
    CHECK_INT(e[3].x, 7 + 130);
    CHECK_INT(e[3].y, 50);
    CHECK_INT(e[6].x, 7 + 2 * 130);
    CHECK_INT(e[6].y, 50);
}


/* a heading goes to the next column together with the line under it */
static void test_flow_heading_not_left_behind(void)
{
    vh_menu_entry e[6];
    int used;

    fill_entries(e, 6, 100);
    e[2].is_text = 1;
    CHECK_INT(vh_menu_flow(e, 6, 3 * STEP, 130, 0, 0, &used), 3);
    CHECK_INT(e[1].x, 0);
    CHECK_INT(e[2].x, 130);
    CHECK_INT(e[2].y, 0);
    CHECK_INT(e[3].x, 130);
    CHECK_INT(e[3].y, STEP);

    /* text on the very last line has nothing under it to wait for */
    fill_entries(e, 6, 100);
    e[5].is_text = 1;
    CHECK_INT(vh_menu_flow(e, 6, 3 * STEP, 130, 0, 0, &used), 2);
    CHECK_INT(e[5].x, 130);
    CHECK_INT(e[5].y, 2 * STEP);
}


/* a line taller than the column still gets a place, and nothing loops */
static void test_flow_oversized_line(void)
{
    vh_menu_entry e[3];
    int used;

    fill_entries(e, 3, 100);
    e[1].h = 500;
    CHECK_INT(vh_menu_flow(e, 3, 2 * STEP, 130, 0, 0, &used), 3);
    CHECK_INT(e[0].x, 0);
    CHECK_INT(e[1].x, 130);
    CHECK_INT(e[1].y, 0);
    CHECK_INT(e[2].x, 260);
    CHECK_INT(used, 500 + V_MENU_ENTRY_SPACING);

    CHECK_INT(vh_menu_flow(e, 0, 100, 130, 0, 0, &used), 1);
    CHECK_INT(used, 0);
}


/* as few columns as fit, and about equally long: ten lines with room for
 * six in a column become five and five, not six and four */
static void test_columns_fewest_and_even(void)
{
    vh_menu_entry e[10];
    vh_menu_columns cols;

    fill_entries(e, 10, 100);
    CHECK_INT(vh_menu_layout_columns(e, 10, 0, 1000, 6 * STEP + 10, GAP, 7, 50, &cols), 1);
    CHECK_INT(cols.columns, 2);
    CHECK_INT(cols.colwidth, 105);
    CHECK_INT(cols.width, 2 * 105 + GAP);
    CHECK_INT(cols.height, 5 * STEP);

    CHECK_INT(e[4].x, 7);
    CHECK_INT(e[4].y, 50 + 4 * STEP);
    CHECK_INT(e[5].x, 7 + 105 + GAP);
    CHECK_INT(e[5].y, 50);
    CHECK_INT(e[9].y, 50 + 4 * STEP);
}


/* an odd number: the columns differ by one line at most */
static void test_columns_uneven_count(void)
{
    vh_menu_entry e[11];
    vh_menu_columns cols;

    fill_entries(e, 11, 100);
    CHECK_INT(vh_menu_layout_columns(e, 11, 0, 1000, 4 * STEP + 2, GAP, 0, 0, &cols), 1);
    CHECK_INT(cols.columns, 3);
    CHECK_INT(cols.height, 4 * STEP);
    CHECK_INT(e[3].x, 0);
    CHECK_INT(e[4].x, 105 + GAP);
    CHECK_INT(e[8].x, 2 * (105 + GAP));
    CHECK_INT(e[10].y, 2 * STEP);
}


/* the columns are as wide as the widest line, or as the caller's minimum */
static void test_columns_width(void)
{
    vh_menu_entry e[10];
    vh_menu_columns cols;

    fill_entries(e, 10, 100);
    e[7].w = 180;
    CHECK_INT(vh_menu_layout_columns(e, 10, 0, 1000, 6 * STEP, GAP, 0, 0, &cols), 1);
    CHECK_INT(cols.colwidth, 185);
    CHECK_INT(e[5].x, 185 + GAP);

    /* a heading among the choices counts, too */
    fill_entries(e, 10, 100);
    e[3].w = 150;
    e[3].is_text = 1;
    CHECK_INT(vh_menu_layout_columns(e, 10, 0, 1000, 6 * STEP, GAP, 0, 0, &cols), 1);
    CHECK_INT(cols.colwidth, 155);

    fill_entries(e, 10, 100);
    CHECK_INT(vh_menu_layout_columns(e, 10, 300, 1000, 6 * STEP, GAP, 0, 0, &cols), 1);
    CHECK_INT(cols.colwidth, 305);
    CHECK_INT(cols.width, 2 * 305 + GAP);
}


/* exactly enough room across is enough; one pixel less is not, and then
 * everything is in one column for scrolling */
static void test_columns_do_not_fit(void)
{
    vh_menu_entry e[10];
    vh_menu_columns cols;
    int i;

    fill_entries(e, 10, 100);
    CHECK_INT(vh_menu_layout_columns(e, 10, 0, 2 * 105 + GAP, 6 * STEP, GAP, 7, 50, &cols), 1);
    CHECK_INT(cols.columns, 2);

    fill_entries(e, 10, 100);
    CHECK_INT(vh_menu_layout_columns(e, 10, 0, 2 * 105 + GAP - 1, 6 * STEP, GAP, 7, 50, &cols), 0);
    CHECK_INT(cols.columns, 0);
    CHECK_INT(cols.height, 10 * STEP);
    for (i = 0; i < 10; i++)
    {
        CHECK_INT(e[i].x, 7);
        CHECK_INT(e[i].y, 50 + i * STEP);
    }
}


/* a long line of text at the start stays above the columns and does not
 * make them wider */
static void test_columns_introduction(void)
{
    vh_menu_entry e[11];
    vh_menu_columns cols;

    fill_entries(e, 11, 100);
    e[0].w = 400;
    e[0].is_text = 1;
    CHECK_INT(vh_menu_layout_columns(e, 11, 0, 1000, 7 * STEP, GAP, 7, 50, &cols), 1);
    CHECK_INT(cols.columns, 2);
    CHECK_INT(cols.colwidth, 105);
    /* wider than the two columns, so it sets the width */
    CHECK_INT(cols.width, 405);
    CHECK_INT(cols.height, 6 * STEP);

    CHECK_INT(e[0].x, 7);
    CHECK_INT(e[0].y, 50);
    CHECK_INT(e[1].x, 7);
    CHECK_INT(e[1].y, 50 + STEP);
    CHECK_INT(e[6].x, 7 + 105 + GAP);
    CHECK_INT(e[6].y, 50 + STEP);

    /* a short first line is a heading of the first column, not an introduction */
    fill_entries(e, 11, 100);
    e[0].w = 60;
    e[0].is_text = 1;
    CHECK_INT(vh_menu_layout_columns(e, 11, 0, 1000, 7 * STEP, GAP, 7, 50, &cols), 1);
    CHECK_INT(cols.width, 2 * 105 + GAP);
    CHECK_INT(e[1].y, 50 + STEP);
    CHECK_INT(e[6].y, 50);
}


/* if the introduction alone fills the height, there are no columns */
static void test_columns_introduction_too_tall(void)
{
    vh_menu_entry e[6];
    vh_menu_columns cols;

    fill_entries(e, 6, 100);
    e[0].w = e[1].w = 400;
    e[0].is_text = e[1].is_text = 1;
    CHECK_INT(vh_menu_layout_columns(e, 6, 0, 5000, 2 * STEP, GAP, 0, 0, &cols), 0);
    CHECK_INT(e[5].x, 0);
    CHECK_INT(e[5].y, 5 * STEP);
}


/* an entry for the menu as a whole stays out of the columns: it goes
 * below them, with the blank line before it */
static void test_columns_footer(void)
{
    vh_menu_entry e[12];
    vh_menu_columns cols;

    fill_entries(e, 12, 100);
    e[10].w = 0;
    e[10].is_text = 1;
    e[11].w = 80;
    e[11].is_footer = 1;
    CHECK_INT(vh_menu_layout_columns(e, 12, 0, 1000, 8 * STEP, GAP, 7, 50, &cols), 1);
    CHECK_INT(cols.columns, 2);
    /* five and five, then the blank line and the footer */
    CHECK_INT(cols.height, 7 * STEP);
    CHECK_INT(cols.width, 2 * 105 + GAP);
    CHECK_INT(e[4].y, 50 + 4 * STEP);
    CHECK_INT(e[5].x, 7 + 105 + GAP);
    CHECK_INT(e[9].y, 50 + 4 * STEP);
    CHECK_INT(e[10].x, 7);
    CHECK_INT(e[10].y, 50 + 5 * STEP);
    CHECK_INT(e[11].x, 7);
    CHECK_INT(e[11].y, 50 + 6 * STEP);

    /* without the mark it is one more line of the second column */
    fill_entries(e, 12, 100);
    CHECK_INT(vh_menu_layout_columns(e, 12, 0, 1000, 8 * STEP, GAP, 7, 50, &cols), 1);
    CHECK_INT(cols.height, 6 * STEP);
    CHECK_INT(e[11].x, 7 + 105 + GAP);
}


/* a footer that is wider than the columns sets the width, but not the
 * width of a column */
static void test_columns_wide_footer(void)
{
    vh_menu_entry e[11];
    vh_menu_columns cols;

    fill_entries(e, 11, 100);
    e[10].w = 400;
    e[10].is_footer = 1;
    CHECK_INT(vh_menu_layout_columns(e, 11, 0, 1000, 7 * STEP, GAP, 0, 0, &cols), 1);
    CHECK_INT(cols.columns, 2);
    CHECK_INT(cols.colwidth, 105);
    CHECK_INT(cols.width, 405);

    /* the footer needs its height: with room for six lines, five and five
     * plus the footer still fit, with room for five they do not */
    fill_entries(e, 11, 100);
    e[10].is_footer = 1;
    CHECK_INT(vh_menu_layout_columns(e, 11, 0, 2 * 105 + GAP, 6 * STEP, GAP, 0, 0, &cols), 1);
    fill_entries(e, 11, 100);
    e[10].is_footer = 1;
    CHECK_INT(vh_menu_layout_columns(e, 11, 0, 2 * 105 + GAP, 5 * STEP, GAP, 0, 0, &cols), 0);
    /* then it is the last line of the one column */
    CHECK_INT(e[10].x, 0);
    CHECK_INT(e[10].y, 10 * STEP);
}


static void test_centred(void)
{
    CHECK_INT(vh_centred(10, 200, 100), 60);
    CHECK_INT(vh_centred(10, 200, 200), 10);
    CHECK_INT(vh_centred(10, 201, 100), 60);
    /* too wide: it starts at the left, not outside */
    CHECK_INT(vh_centred(10, 200, 300), 10);
}


static void test_category_menu_labels(void)
{
    CHECK_STR(vh_category_menu_label('X'), "Unknown B/C/U");
    CHECK_STR(vh_category_menu_label('A'), "Auto-select");

    /* the others keep the game's own text */
    CHECK_PTR(vh_category_menu_label('B'), NULL);
    CHECK_PTR(vh_category_menu_label('a'), NULL);
    CHECK_PTR(vh_category_menu_label(0), NULL);
}


/* a short and a long text travel in one string and come apart again */
static void test_menu_text_round_trip(void)
{
    char buf[80];
    const char *str;

    str = vh_menu_text(buf, sizeof buf, "Monster", "a monster");
    CHECK_PTR(str, buf);
    CHECK_INT(vh_menu_text_short_len(str), 7);
    CHECK(strncmp(str, "Monster", 7) == 0);
    CHECK_STR(vh_menu_text_long(str), "a monster");
}


/* no short text, or one that says the same: just the one text */
static void test_menu_text_single(void)
{
    char buf[80];

    CHECK_STR(vh_menu_text(buf, sizeof buf, NULL, "All types"), "All types");
    CHECK_PTR(vh_menu_text_long(buf), NULL);
    CHECK_INT(vh_menu_text_short_len(buf), 9);

    CHECK_STR(vh_menu_text(buf, sizeof buf, "", "All types"), "All types");
    CHECK_STR(vh_menu_text(buf, sizeof buf, "Drop", "Drop"), "Drop");
    CHECK_PTR(vh_menu_text_long(buf), NULL);

    CHECK_STR(vh_menu_text(buf, sizeof buf, NULL, NULL), "");
    CHECK_STR(vh_menu_text(buf, sizeof buf, "Look", NULL), "Look\001");
    CHECK_PTR(vh_menu_text_long(buf), NULL);
    CHECK_INT(vh_menu_text_short_len(buf), 4);

    /* text from the game without a separator is all short text */
    CHECK_INT(vh_menu_text_short_len("a - a +1 spear"), 14);
    CHECK_PTR(vh_menu_text_long("a - a +1 spear"), NULL);
    CHECK_INT(vh_menu_text_short_len(""), 0);
    CHECK_INT(vh_menu_text_short_len(NULL), 0);
    CHECK_PTR(vh_menu_text_long(NULL), NULL);
}


/* text that does not fit is cut off inside the buffer */
static void test_menu_text_too_long(void)
{
    char buf[12];

    memset(buf, 'x', sizeof buf);
    vh_menu_text(buf, 10, "Stash", "stash one item");
    CHECK_INT(strlen(buf), 9);
    CHECK_INT(buf[10], 'x');
    CHECK_INT(vh_menu_text_short_len(buf), 5);
    CHECK_STR(vh_menu_text_long(buf), "sta");

    /* no room for any of the long text: only the short one */
    memset(buf, 'x', sizeof buf);
    vh_menu_text(buf, 7, "Stash", "stash one item");
    CHECK_STR(buf, "Stash");
    CHECK_INT(buf[7], 'x');

    memset(buf, 'x', sizeof buf);
    vh_menu_text(buf, 4, "Stash", "stash one item");
    CHECK_STR(buf, "Sta");
    vh_menu_text(buf, 4, NULL, "stash one item");
    CHECK_STR(buf, "sta");
    CHECK_INT(buf[4], 'x');

    vh_menu_text(buf, 0, "Stash", "stash one item");
    CHECK_STR(buf, "sta");
}


/* the extended command menu: a command's name is the short text, the
 * game's "name [what it does]" the long one */
static void test_extcmd_menu_text(void)
{
    char buf[128];

    vh_extcmd_menu_text(buf, sizeof buf, "pray [pray to the gods for help]        ");
    CHECK_INT(vh_menu_text_short_len(buf), 4);
    CHECK(strncmp(buf, "pray", 4) == 0);
    CHECK_STR(vh_menu_text_long(buf), "pray [pray to the gods for help]");

    vh_extcmd_menu_text(buf, sizeof buf, "? [list all extended commands]");
    CHECK_INT(vh_menu_text_short_len(buf), 1);
    CHECK_STR(vh_menu_text_long(buf), "? [list all extended commands]");

    /* a description with brackets of its own */
    vh_extcmd_menu_text(buf, sizeof buf, "wizmap [map the level [wizard]]");
    CHECK_INT(vh_menu_text_short_len(buf), 6);
    CHECK_STR(vh_menu_text_long(buf), "wizmap [map the level [wizard]]");

    /* several commands under one letter: one text, without the padding */
    CHECK_STR(vh_extcmd_menu_text(buf, sizeof buf, "offer or overview         "),
              "offer or overview");
    CHECK_STR(vh_extcmd_menu_text(buf, sizeof buf, "or tip or turn"), "or tip or turn");

    /* not "name [description]" */
    CHECK_STR(vh_extcmd_menu_text(buf, sizeof buf, " [odd]"), " [odd]");
    CHECK_STR(vh_extcmd_menu_text(buf, sizeof buf, "odd [unfinished"), "odd [unfinished");
    CHECK_STR(vh_extcmd_menu_text(buf, sizeof buf, ""), "");
    CHECK_STR(vh_extcmd_menu_text(buf, sizeof buf, "    "), "");
    CHECK_STR(vh_extcmd_menu_text(buf, sizeof buf, NULL), "");
}


/* every key in keys has a label of one word, and no two share one */
static void check_labels(const char *(*label_of)(int), const char *keys)
{
    const char *label, *other;
    size_t i, j;

    for (i = 0; i < strlen(keys); i++)
    {
        label = label_of(keys[i]);
        CHECK(label != NULL);
        if (!label)
            continue;
        CHECK(strlen(label) > 0);
        CHECK(strchr(label, ' ') == NULL);

        for (j = i + 1; j < strlen(keys); j++)
        {
            other = label_of(keys[j]);
            CHECK(other == NULL || strcmp(label, other) != 0);
        }
    }
}


static void test_name_menu_labels(void)
{
    check_labels(vh_name_menu_label, "miofda");

    CHECK_STR(vh_name_menu_label('m'), "Monster");
    CHECK_STR(vh_name_menu_label('a'), "Level");
    /* 'q' is how the game says "nothing chosen" */
    CHECK_PTR(vh_name_menu_label('q'), NULL);
    CHECK_PTR(vh_name_menu_label(0), NULL);
}


/* the keys are the game's own for these choices (lootchars in pickup.c) */
static void test_loot_menu_labels(void)
{
    check_labels(vh_loot_menu_label, ":oibrsnq");

    CHECK_STR(vh_loot_menu_label(':'), "Look");
    CHECK_STR(vh_loot_menu_label('r'), "Reversed");
    CHECK_STR(vh_loot_menu_label('q'), "Quit");

    /* '_' fills the unused first place of the game's list of keys */
    CHECK_PTR(vh_loot_menu_label('_'), NULL);
    CHECK_PTR(vh_loot_menu_label(0), NULL);
}


/* a window is never laid out smaller than the interface can use */
static void test_clamp_window_size(void)
{
    int w = 800, h = 600;

    CHECK_INT(vh_clamp_window_size(&w, &h), 0);
    CHECK_INT(w, 800);
    CHECK_INT(h, 600);

    w = V_MIN_WINDOW_WIDTH; h = V_MIN_WINDOW_HEIGHT;
    CHECK_INT(vh_clamp_window_size(&w, &h), 0);

    w = 300; h = 600;
    CHECK_INT(vh_clamp_window_size(&w, &h), 1);
    CHECK_INT(w, V_MIN_WINDOW_WIDTH);
    CHECK_INT(h, 600);

    w = 800; h = 100;
    CHECK_INT(vh_clamp_window_size(&w, &h), 1);
    CHECK_INT(w, 800);
    CHECK_INT(h, V_MIN_WINDOW_HEIGHT);

    w = 1; h = 1;
    CHECK_INT(vh_clamp_window_size(&w, &h), 1);
    CHECK_INT(w, V_MIN_WINDOW_WIDTH);
    CHECK_INT(h, V_MIN_WINDOW_HEIGHT);
}


static int key(int sym, int mod, int unicode, int *numpad)
{
    vh_keysym k;

    k.sym = sym;
    k.mod = mod;
    k.unicode = unicode;
    return vh_convert_key(&k, numpad);
}


/* what a key press gives NetHack */
static void test_convert_key(void)
{
    int np;

    /* plain characters, as the keyboard layout gives them */
    CHECK_INT(key('a', 0, 'a', &np), 'a');
    CHECK_INT(np, 0);
    CHECK_INT(key('a', VHKMOD_LSHIFT, 'A', &np), 'A');
    CHECK_INT(key('a', VHKMOD_RSHIFT, 'a', &np), 'A');
    CHECK_INT(key(VHK_OTHER, VHKMOD_LSHIFT, '#', &np), '#');
    CHECK_INT(key(VHK_OTHER, 0, ';', &np), ';');
    CHECK_INT(key(VHK_SPACE, 0, ' ', &np), ' ');
    CHECK_INT(key(VHK_OTHER, 0, '5', &np), '5');

    /* ctrl and alt */
    CHECK_INT(key('d', VHKMOD_LCTRL, 'd', &np), 4);
    CHECK_INT(key('d', VHKMOD_RCTRL | VHKMOD_LSHIFT, 'D', &np), 4);
    CHECK_INT(key('p', VHKMOD_LCTRL, 'p', &np), 16);
    CHECK_INT(key(VHK_OTHER, VHKMOD_LCTRL, '[', &np), 27);
    CHECK_INT(key('e', VHKMOD_ALT, 'e', &np), 0x80 | 'e');
    /* alt with shift is a command of its own: M-o offers, M-O is the overview */
    CHECK_INT(key('e', VHKMOD_ALT | VHKMOD_LSHIFT, 'E', &np), 0x80 | 'E');
    CHECK_INT(key('o', VHKMOD_ALT, 'o', &np), 0x80 | 'o');
    CHECK_INT(key('o', VHKMOD_ALT | VHKMOD_RSHIFT, 'O', &np), 0x80 | 'O');
    CHECK_INT(key('o', VHKMOD_ALT | VHKMOD_RSHIFT, 'o', &np), 0x80 | 'O');
    /* ctrl wins over alt, and has no capitals */
    CHECK_INT(key('d', VHKMOD_LCTRL | VHKMOD_ALT | VHKMOD_LSHIFT, 'D', &np), 4);

    /* never a shell, never suspend */
    CHECK_INT(key(VHK_OTHER, VHKMOD_LSHIFT, '!', &np), 0);
    CHECK_INT(key('z', VHKMOD_LCTRL, 'z', &np), 0);
    CHECK_INT(key('z', 0, 'z', &np), 'z');

    /* keys with a name */
    CHECK_INT(key(VHK_RETURN, 0, '\r', &np), '\n');
    CHECK_INT(key(VHK_KP_ENTER, 0, 0, &np), '\n');
    CHECK_INT(key(VHK_ESCAPE, 0, '\033', &np), '\033');
    CHECK_INT(key(VHK_BACKSPACE, 0, '\b', &np), '\b');
    CHECK_INT(key(VHK_TAB, 0, '\t', &np), '\t');

    /* directions: the caller translates the keypad digit */
    CHECK_INT(key(VHK_UP, 0, 0, &np), 0);
    CHECK_INT(np, '8');
    CHECK_INT(key(VHK_KP8, 0, '8', &np), 0);
    CHECK_INT(np, '8');
    CHECK_INT(key(VHK_DOWN, 0, 0, &np), 0);
    CHECK_INT(np, '2');
    CHECK_INT(key(VHK_LEFT, 0, 0, &np), 0);
    CHECK_INT(np, '4');
    CHECK_INT(key(VHK_RIGHT, 0, 0, &np), 0);
    CHECK_INT(np, '6');
    CHECK_INT(key(VHK_KP7, 0, 0, &np), 0);
    CHECK_INT(np, '7');
    CHECK_INT(key(VHK_KP9, 0, 0, &np), 0);
    CHECK_INT(np, '9');
    CHECK_INT(key(VHK_KP1, 0, 0, &np), 0);
    CHECK_INT(np, '1');
    CHECK_INT(key(VHK_KP3, 0, 0, &np), 0);
    CHECK_INT(np, '3');

    /* the keys of the keypad that are not a direction, with or without
     * the character filled in */
    CHECK_INT(key(VHK_KP5, 0, 0, &np), '5');
    CHECK_INT(np, 0);
    CHECK_INT(key(VHK_KP5, 0, '5', &np), '5');
    CHECK_INT(key(VHK_KP0, 0, 0, &np), '0');
    CHECK_INT(key(VHK_KP_PLUS, 0, 0, &np), '+');
    CHECK_INT(key(VHK_KP_MINUS, 0, 0, &np), '-');
    CHECK_INT(key(VHK_KP_MULTIPLY, 0, 0, &np), '*');
    CHECK_INT(key(VHK_KP_DIVIDE, 0, 0, &np), '/');
    CHECK_INT(key(VHK_KP_PERIOD, 0, 0, &np), '.');

    /* keys that give nothing */
    CHECK_INT(key(VHK_F1, 0, 0, &np), 0);
    CHECK_INT(np, 0);
    CHECK_INT(key(VHK_LSHIFT, VHKMOD_LSHIFT, 0, &np), 0);
    CHECK_INT(key(VHK_LALT, VHKMOD_ALT, 0, &np), 0);
    CHECK_INT(key(VHK_OTHER, 0, 0xe9, &np), 0);
    CHECK_INT(key(VHK_OTHER, 0, 0x7f, &np), 0);
}


/* the characters of the keypad, for text fields and counts */
static void test_keypad_char(void)
{
    CHECK_INT(vh_keypad_char(VHK_KP0), '0');
    CHECK_INT(vh_keypad_char(VHK_KP1), '1');
    CHECK_INT(vh_keypad_char(VHK_KP2), '2');
    CHECK_INT(vh_keypad_char(VHK_KP3), '3');
    CHECK_INT(vh_keypad_char(VHK_KP4), '4');
    CHECK_INT(vh_keypad_char(VHK_KP5), '5');
    CHECK_INT(vh_keypad_char(VHK_KP6), '6');
    CHECK_INT(vh_keypad_char(VHK_KP7), '7');
    CHECK_INT(vh_keypad_char(VHK_KP8), '8');
    CHECK_INT(vh_keypad_char(VHK_KP9), '9');
    CHECK_INT(vh_keypad_char(VHK_KP_PERIOD), '.');
    CHECK_INT(vh_keypad_char(VHK_KP_ENTER), 0);
    CHECK_INT(vh_keypad_char(VHK_UP), 0);
    CHECK_INT(vh_keypad_char('5'), 0);
    CHECK_INT(vh_keypad_char(VHK_OTHER), 0);
}


/* shift and its like type nothing: a menu that any key closes must let
 * them pass, or no capital letter can be typed in it */
static void test_key_is_modifier(void)
{
    CHECK(vh_key_is_modifier(VHK_LSHIFT));
    CHECK(vh_key_is_modifier(VHK_RSHIFT));
    CHECK(vh_key_is_modifier(VHK_LCTRL));
    CHECK(vh_key_is_modifier(VHK_RCTRL));
    CHECK(vh_key_is_modifier(VHK_LALT));
    CHECK(vh_key_is_modifier(VHK_RALT));
    CHECK(vh_key_is_modifier(VHK_LGUI));
    CHECK(vh_key_is_modifier(VHK_RGUI));
    CHECK(vh_key_is_modifier(VHK_MODE));
    CHECK(vh_key_is_modifier(VHK_NUMLOCK));
    CHECK(vh_key_is_modifier(VHK_CAPSLOCK));
    CHECK(vh_key_is_modifier(VHK_COMPOSE));

    CHECK(!vh_key_is_modifier('P'));
    CHECK(!vh_key_is_modifier('p'));
    CHECK(!vh_key_is_modifier(VHK_ESCAPE));
    CHECK(!vh_key_is_modifier(VHK_RETURN));
    CHECK(!vh_key_is_modifier(VHK_UP));
    CHECK(!vh_key_is_modifier(VHK_KP5));
    CHECK(!vh_key_is_modifier(VHK_F1));
    CHECK(!vh_key_is_modifier(VHK_F12));
    CHECK(!vh_key_is_modifier(VHK_OTHER));
    CHECK(!vh_key_is_modifier(VHK_UNKNOWN));
}


/* a wheel with notches: one event, one step */
static void test_wheel_notches(void)
{
    vh_wheel w = { 0 };

    CHECK_INT(vh_wheel_steps(&w, 1.0f), 1);
    CHECK_INT(vh_wheel_steps(&w, 1.0f), 1);
    CHECK_INT(vh_wheel_steps(&w, -1.0f), -1);
    CHECK_INT(vh_wheel_steps(&w, 3.0f), 3);
    CHECK_INT(vh_wheel_steps(&w, 0.0f), 0);
}


/* a touchpad: many small parts make up a step */
static void test_wheel_parts(void)
{
    vh_wheel w = { 0 };
    int i, steps = 0;

    /* thirty events of a tenth are three steps, not thirty */
    for (i = 0; i < 30; i++)
        steps += vh_wheel_steps(&w, 0.1f);
    CHECK_INT(steps, 3);

    steps = 0;
    for (i = 0; i < 8; i++)
        steps += vh_wheel_steps(&w, -0.25f);
    CHECK_INT(steps, -2);

    /* what is left over counts towards the next step */
    w.rest = 0;
    CHECK_INT(vh_wheel_steps(&w, 0.75f), 0);
    CHECK_INT(vh_wheel_steps(&w, 0.75f), 1);
    CHECK_INT(vh_wheel_steps(&w, 0.5f), 1);
    CHECK_INT(vh_wheel_steps(&w, 2.5f), 2);
    CHECK_INT(vh_wheel_steps(&w, 0.5f), 1);
}


/* turning back does not have to undo what was left over first */
static void test_wheel_turns_back(void)
{
    vh_wheel w = { 0 };

    CHECK_INT(vh_wheel_steps(&w, 0.9f), 0);
    CHECK_INT(vh_wheel_steps(&w, -0.5f), 0);
    CHECK_INT(vh_wheel_steps(&w, -0.5f), -1);
    CHECK_INT(vh_wheel_steps(&w, 0.5f), 0);
    CHECK_INT(vh_wheel_steps(&w, 0.5f), 1);
}


/* the variables that make SDL load a library */
static void test_env_names_library(void)
{
    CHECK(vh_env_names_library("SDL3_DYNAMIC_API"));
    CHECK(vh_env_names_library("SDL3_DYNAMIC_API=/home/me/x.so"));
    CHECK(vh_env_names_library("SDL_DYNAMIC_API"));
    CHECK(vh_env_names_library("SDL_OPENGL_LIBRARY"));
    CHECK(vh_env_names_library("SDL_EGL_LIBRARY=/home/me/x.so"));
    CHECK(vh_env_names_library("SDL_VULKAN_LIBRARY"));

    CHECK(!vh_env_names_library("SDL_VIDEODRIVER"));
    CHECK(!vh_env_names_library("SDL_VIDEODRIVER=x_LIBRARY"));
    CHECK(!vh_env_names_library("SDL_AUDIODRIVER=SDL3_DYNAMIC_API"));
    CHECK(!vh_env_names_library("HOME=/home/SDL3_DYNAMIC_API"));
    CHECK(!vh_env_names_library("MY_LIBRARY"));
    CHECK(!vh_env_names_library("XSDL3_DYNAMIC_API"));
    CHECK(!vh_env_names_library("SDL"));
    CHECK(!vh_env_names_library(""));
}


static void test_env_drop_libraries(void)
{
    setenv("SDL3_DYNAMIC_API", "/tmp/x.so", 1);
    setenv("SDL_EGL_LIBRARY", "/tmp/y.so", 1);
    setenv("SDL_VIDEODRIVER", "wayland", 1);
    setenv("VTEST_KEEP", "SDL3_DYNAMIC_API", 1);

    CHECK_INT(vh_env_drop_libraries(), 2);
    CHECK_PTR(getenv("SDL3_DYNAMIC_API"), NULL);
    CHECK_PTR(getenv("SDL_EGL_LIBRARY"), NULL);
    CHECK_STR(getenv("SDL_VIDEODRIVER"), "wayland");
    CHECK_STR(getenv("VTEST_KEEP"), "SDL3_DYNAMIC_API");

    /* nothing left to drop */
    CHECK_INT(vh_env_drop_libraries(), 0);

    unsetenv("SDL_VIDEODRIVER");
    unsetenv("VTEST_KEEP");
}


static void slurp(const char *path, char *buf, size_t size)
{
    FILE *fp = fopen(path, "r");
    size_t n = fp ? fread(buf, 1, size - 1, fp) : 0;

    buf[n] = '\0';
    if (fp)
        fclose(fp);
}

static void spit(const char *path, const char *text)
{
    FILE *fp = fopen(path, "w");

    if (!fp)
    {
        perror(path);
        exit(2);
    }
    fputs(text, fp);
    fclose(fp);
}


/* the player's config file is written only if it is a plain file of its own */
static void test_fopen_nofollow(void)
{
    char dir[] = "/tmp/vtest-util-XXXXXX";
    char conf[64], victim[64], link_[64], buf[64];
    FILE *fp;

    if (!mkdtemp(dir))
    {
        perror("mkdtemp");
        exit(2);
    }
    snprintf(conf, sizeof conf, "%s/conf", dir);
    snprintf(victim, sizeof victim, "%s/record", dir);
    snprintf(link_, sizeof link_, "%s/link", dir);

    /* a file that is not there is made */
    fp = vh_fopen_nofollow(conf);
    CHECK(fp != NULL);
    if (fp)
    {
        fputs("first, and long\n", fp);
        fclose(fp);
    }
    slurp(conf, buf, sizeof buf);
    CHECK_STR(buf, "first, and long\n");

    /* one that is there is emptied first */
    fp = vh_fopen_nofollow(conf);
    CHECK(fp != NULL);
    if (fp)
    {
        fputs("second\n", fp);
        fclose(fp);
    }
    slurp(conf, buf, sizeof buf);
    CHECK_STR(buf, "second\n");

    /* a symbolic link to another file: refused, and the file is as it was */
    spit(victim, "the scores\n");
    CHECK_INT(symlink(victim, link_), 0);
    fp = vh_fopen_nofollow(link_);
    CHECK_PTR(fp, NULL);
    if (fp)
        fclose(fp);
    slurp(victim, buf, sizeof buf);
    CHECK_STR(buf, "the scores\n");
    unlink(link_);

    /* a link to nothing: no file is made where it points */
    CHECK_INT(unlink(victim), 0);
    CHECK_INT(symlink(victim, link_), 0);
    fp = vh_fopen_nofollow(link_);
    CHECK_PTR(fp, NULL);
    if (fp)
        fclose(fp);
    CHECK_INT(access(victim, F_OK), -1);
    unlink(link_);

    /* a second name of another file: refused, too */
    spit(victim, "the scores\n");
    CHECK_INT(link(victim, link_), 0);
    fp = vh_fopen_nofollow(link_);
    CHECK_PTR(fp, NULL);
    if (fp)
        fclose(fp);
    slurp(victim, buf, sizeof buf);
    CHECK_STR(buf, "the scores\n");
    unlink(link_);

    /* and a directory */
    fp = vh_fopen_nofollow(dir);
    CHECK_PTR(fp, NULL);
    if (fp)
        fclose(fp);

    unlink(victim);
    unlink(conf);
    rmdir(dir);
}



/* ---- memory and strings ---- */

static jmp_buf nomem_jump;
static const char *nomem_file;
static int nomem_line, nomem_calls;

static void nomem_handler(const char *file, int line)
{
    nomem_file = file;
    nomem_line = line;
    nomem_calls++;
    longjmp(nomem_jump, 1);
}


static void test_alloc(void)
{
    char *mem, *copy;
    int *numbers;
    int i, all_zero = 1;

    /* nothing is still something: NULL never comes back */
    mem = vh_xmalloc(0);
    CHECK(mem != NULL);
    free(mem);
    mem = vh_xcalloc(0, 8);
    CHECK(mem != NULL);
    free(mem);
    mem = vh_xrealloc(NULL, 0, 8);
    CHECK(mem != NULL);
    free(mem);

    mem = vh_xcalloc(100, 3);
    for (i = 0; i < 300; i++)
        if (mem[i])
            all_zero = 0;
    CHECK(all_zero);
    free(mem);

    /* growing keeps what was there; NULL grows from nothing */
    numbers = vh_xrealloc(NULL, 2, sizeof(int));
    numbers[0] = 11;
    numbers[1] = 22;
    numbers = vh_xrealloc(numbers, 2000, sizeof(int));
    numbers[1999] = 33;
    CHECK_INT(numbers[0], 11);
    CHECK_INT(numbers[1], 22);
    free(numbers);

    copy = vh_xstrdup("a potion of healing");
    CHECK_STR(copy, "a potion of healing");
    free(copy);
    copy = vh_xstrdup("");
    CHECK_STR(copy, "");
    free(copy);
    CHECK_PTR(vh_xstrdup(NULL), NULL);
}


/* a size that cannot be had ends in the handler, not in a NULL or in a
 * block that is smaller than was asked for */
static void test_alloc_no_memory(void)
{
    volatile int came_back = 0;
    char *volatile kept = vh_xstrdup("kept");

    vh_set_nomem_handler(nomem_handler);
    nomem_calls = 0;

    if (!setjmp(nomem_jump))
    {
        /* count * size wraps round to 16 */
        (void) vh_xcalloc(SIZE_MAX / 2 + 9, 2);
        came_back = 1;
    }
    CHECK_INT(came_back, 0);
    CHECK_INT(nomem_calls, 1);
    CHECK(nomem_file && strstr(nomem_file, "test_util.c"));
    CHECK(nomem_line > 0);

    if (!setjmp(nomem_jump))
    {
        (void) vh_xrealloc(kept, SIZE_MAX / 4 + 2, 4);
        came_back = 1;
    }
    CHECK_INT(came_back, 0);
    CHECK_INT(nomem_calls, 2);
    /* what was to grow is still there */
    CHECK_STR(kept, "kept");

    free(kept);
    vh_set_nomem_handler(NULL);
}


static void test_strlcpy(void)
{
    char buf[8];

    memset(buf, 'x', sizeof buf);
    CHECK_INT(vh_strlcpy(buf, "sword", sizeof buf), 5);
    CHECK_STR(buf, "sword");

    /* exactly as much as fits */
    CHECK_INT(vh_strlcpy(buf, "1234567", sizeof buf), 7);
    CHECK_STR(buf, "1234567");

    /* too long: cut off and ended, and the result says so */
    memset(buf, 'x', sizeof buf);
    CHECK_INT(vh_strlcpy(buf, "12345678", sizeof buf), 8);
    CHECK_STR(buf, "1234567");
    CHECK_INT(vh_strlcpy(buf, "a very long name indeed", sizeof buf), 23);
    CHECK_STR(buf, "a very ");

    CHECK_INT(vh_strlcpy(buf, "", sizeof buf), 0);
    CHECK_STR(buf, "");

    /* room for the end only, and for nothing at all */
    buf[0] = 'x';
    CHECK_INT(vh_strlcpy(buf, "abc", 1), 3);
    CHECK_STR(buf, "");
    buf[0] = 'x';
    CHECK_INT(vh_strlcpy(buf, "abc", 0), 3);
    CHECK_INT(buf[0], 'x');
}


static void test_strlcat(void)
{
    char buf[8];

    buf[0] = '\0';
    CHECK_INT(vh_strlcat(buf, "ab", sizeof buf), 2);
    CHECK_INT(vh_strlcat(buf, "cd", sizeof buf), 4);
    CHECK_STR(buf, "abcd");

    /* exactly as much as fits */
    CHECK_INT(vh_strlcat(buf, "efg", sizeof buf), 7);
    CHECK_STR(buf, "abcdefg");

    /* full: nothing is added */
    CHECK_INT(vh_strlcat(buf, "h", sizeof buf), 8);
    CHECK_STR(buf, "abcdefg");

    /* too long: cut off and ended */
    vh_strlcpy(buf, "abcd", sizeof buf);
    CHECK_INT(vh_strlcat(buf, "efghij", sizeof buf), 10);
    CHECK_STR(buf, "abcdefg");

    /* a destination without an end is left alone */
    memset(buf, 'x', sizeof buf);
    CHECK_INT(vh_strlcat(buf, "abc", sizeof buf), 11);
    CHECK_INT(buf[7], 'x');

    CHECK_INT(vh_strlcat(buf, "abc", 0), 3);
}


static void check_path(const char *base, const char *sub1, const char *sub2,
                       const char *name, const char *want)
{
    char *path = vh_join_path(base, sub1, sub2, name);

    CHECK_STR(path, want);
    free(path);
}


static void test_join_path(void)
{
    check_path("/usr/games/lib/vulthack", "config", NULL, "vulthack.conf",
               "/usr/games/lib/vulthack/config/vulthack.conf");
    check_path("/game", "graphics", "tiles", "floor.png", "/game/graphics/tiles/floor.png");
    check_path("/game", NULL, "tiles", "floor.png", "/game/tiles/floor.png");
    check_path("/game", NULL, NULL, "scree000.png", "/game/scree000.png");

    /* a separator that is there already is not doubled */
    check_path("/game/", "sound/", NULL, "hit.wav", "/game/sound/hit.wav");
    check_path("/", "config", NULL, "x", "/config/x");

    /* no directory to start from: a name from where the game runs */
    check_path("", "config", NULL, "x", "config/x");
    check_path("", NULL, NULL, "x", "x");
    check_path("/game", "", NULL, "x", "/game/x");
    check_path("/game", "music", NULL, "", "/game/music/");
}


/* ---- movement keys ---- */

static int rotated(int key, int num_pad)
{
    int last = 0;

    return vh_rotate_key(key, num_pad, 0, &last);
}


/* each key moves the hero the way it points on the screen, where the map
 * is turned by 45 degrees: "l", to the right, is the game's "u", north-east */
static void test_rotate_key_letters(void)
{
    static const char keys[] = "hjklyubn";
    static const char want[] = "bnyuhkjl";
    int i, last = 0;

    for (i = 0; keys[i]; i++)
    {
        CHECK_INT(rotated(keys[i], 0), want[i]);
        /* the capitals run, the same way */
        CHECK_INT(rotated(keys[i] - 'a' + 'A', 0), want[i] - 'a' + 'A');
    }

    /* everything else is as typed */
    CHECK_INT(rotated('.', 0), '.');
    CHECK_INT(rotated(',', 0), ',');
    CHECK_INT(rotated('s', 0), 's');
    CHECK_INT(rotated('i', 0), 'i');
    CHECK_INT(rotated('<', 0), '<');
    CHECK_INT(rotated('\033', 0), '\033');
    CHECK_INT(rotated('\n', 0), '\n');
    CHECK_INT(rotated(0, 0), 0);
    /* ^N is '.' without bit 5 */
    CHECK_INT(rotated('N' & 0x1f, 0), 'N' & 0x1f);
    /* control and meta keys of the movement letters */
    CHECK_INT(rotated('H' & 0x1f, 0), 'H' & 0x1f);
    CHECK_INT(rotated('j' | 0x80, 0), 'j' | 0x80);
    CHECK_INT(rotated(1000, 0), 1000);
    CHECK_INT(rotated(-1, 0), -1);

    /* the digits are counts here */
    for (i = '0'; i <= '9'; i++)
        CHECK_INT(rotated(i, 0), i);

    /* the option that turns all of this off */
    CHECK_INT(vh_rotate_key('l', 0, 1, &last), 'l');
    CHECK_INT(vh_rotate_key('8', 1, 1, &last), '8');
}


static void test_rotate_key_number_pad(void)
{
    static const char keys[] = "123456789";
    static const char want[] = "236159478";
    int i;

    for (i = 0; keys[i]; i++)
        CHECK_INT(rotated(keys[i], 1), want[i]);

    /* 0 is not a direction: it used to be looked up before the start of
     * the table */
    CHECK_INT(rotated('0', 1), '0');

    /* the letters are commands here */
    CHECK_INT(rotated('h', 1), 'h');
    CHECK_INT(rotated('L', 1), 'L');
    CHECK_INT(rotated('.', 1), '.');
}


/* with the number pad, "n" starts a count: n20s searches twenty times */
static void test_rotate_key_count(void)
{
    int last = 0;

    CHECK_INT(vh_rotate_key('n', 1, 0, &last), 'n');
    CHECK_INT(vh_rotate_key('2', 1, 0, &last), '2');
    CHECK_INT(vh_rotate_key('0', 1, 0, &last), '0');
    CHECK_INT(vh_rotate_key('s', 1, 0, &last), 's');
    /* the count is over: a direction again */
    CHECK_INT(vh_rotate_key('2', 1, 0, &last), '3');
    CHECK_INT(vh_rotate_key('8', 1, 0, &last), '7');
}


static void test_keypad_to_letter(void)
{
    static const char keys[] = "123456789";
    static const char want[] = "bjnh.lyku";
    int i;

    for (i = 0; keys[i]; i++)
    {
        CHECK_INT(vh_keypad_to_letter(keys[i], 0, 0), want[i]);
        /* with the number pad the digits move by themselves */
        CHECK_INT(vh_keypad_to_letter(keys[i], 0, 1), keys[i]);
        CHECK_INT(vh_keypad_to_letter(keys[i], 1, 1), keys[i]);
    }

    /* shift runs */
    CHECK_INT(vh_keypad_to_letter('4', 1, 0), 'H');
    CHECK_INT(vh_keypad_to_letter('9', 1, 0), 'U');
    CHECK_INT(vh_keypad_to_letter('5', 1, 0), '.');

    /* 0 is not a direction */
    CHECK_INT(vh_keypad_to_letter('0', 0, 0), '0');
    CHECK_INT(vh_keypad_to_letter('0', 1, 0), '0');

    CHECK_INT(vh_keypad_to_letter('h', 0, 0), 'h');
    CHECK_INT(vh_keypad_to_letter('.', 0, 0), '.');
    CHECK_INT(vh_keypad_to_letter(0, 0, 0), 0);
    CHECK_INT(vh_keypad_to_letter(1000, 0, 0), 1000);
}


/* ---- the message history ---- */

static const char *message(int offset)
{
    int age;
    const char *msg = vh_messages_get(offset, &age);

    return msg ? msg : "(none)";
}


static int message_turn(int offset)
{
    int age = -1;

    vh_messages_get(offset, &age);
    return age;
}


static void test_messages(void)
{
    vh_messages_destroy();

    /* nothing yet */
    CHECK_STR(message(0), "(none)");
    CHECK_INT(message_turn(0), 0);
    CHECK_INT(vh_messages_getshown(), 0);
    CHECK_PTR(vh_messages_oldest(1), NULL);

    vh_messages_put("You see here a dagger.", 7);
    vh_messages_put("You hit the newt.", 8);
    vh_messages_put("You kill the newt!", 9);
    vh_messages_put(NULL, 10);

    CHECK_STR(message(0), "You kill the newt!");
    CHECK_INT(message_turn(0), 9);
    CHECK_STR(message(1), "You hit the newt.");
    CHECK_INT(message_turn(1), 8);
    CHECK_STR(message(2), "You see here a dagger.");
    CHECK_STR(message(3), "(none)");
    CHECK_INT(message_turn(3), 0);

    /* the turn is not asked for */
    CHECK_STR(vh_messages_get(1, NULL), "You hit the newt.");

    vh_messages_destroy();
}


/* looking back: the message area shows an older one as its last */
static void test_messages_shown(void)
{
    vh_messages_destroy();

    /* before there is any message */
    vh_messages_setshown(1);
    CHECK_STR(message(0), "(none)");
    vh_messages_setshown(0);

    vh_messages_put("one", 1);
    vh_messages_put("two", 2);
    vh_messages_put("three", 3);

    vh_messages_setshown(1);
    CHECK_INT(vh_messages_getshown(), 1);
    CHECK_STR(message(0), "two");
    CHECK_STR(message(1), "one");
    /* a negative offset is newer than what is shown */
    CHECK_STR(message(-1), "three");
    CHECK_STR(message(-2), "(none)");

    vh_messages_setshown(2);
    CHECK_INT(vh_messages_getshown(), 2);
    CHECK_STR(message(0), "one");
    CHECK_STR(message(-vh_messages_getshown()), "three");

    /* a new message is shown at once */
    vh_messages_put("four", 4);
    CHECK_INT(vh_messages_getshown(), 0);
    CHECK_STR(message(0), "four");

    vh_messages_destroy();
}


static void test_messages_oldest_first(void)
{
    vh_messages_destroy();

    vh_messages_put("one", 1);
    vh_messages_put("two", 2);
    vh_messages_put("three", 3);

    CHECK_STR(vh_messages_oldest(1), "one");
    CHECK_STR(vh_messages_oldest(0), "two");
    CHECK_STR(vh_messages_oldest(0), "three");
    CHECK_PTR(vh_messages_oldest(0), NULL);
    CHECK_PTR(vh_messages_oldest(0), NULL);

    /* and again from the start; looking back does not change the order */
    vh_messages_setshown(2);
    CHECK_STR(vh_messages_oldest(1), "one");
    CHECK_STR(vh_messages_oldest(0), "two");

    vh_messages_destroy();
}


/* more messages than are kept: the oldest make way */
static void test_messages_full(void)
{
    char text[32];
    int i;

    vh_messages_destroy();

    for (i = 0; i < V_MESSAGEBUF_SIZE + 5; i++)
    {
        snprintf(text, sizeof text, "message %d", i);
        vh_messages_put(text, i);
    }

    snprintf(text, sizeof text, "message %d", V_MESSAGEBUF_SIZE + 4);
    CHECK_STR(message(0), text);
    CHECK_INT(message_turn(0), V_MESSAGEBUF_SIZE + 4);

    /* the oldest that is left */
    CHECK_STR(message(V_MESSAGEBUF_SIZE - 1), "message 5");
    CHECK_STR(vh_messages_oldest(1), "message 5");
    CHECK_STR(vh_messages_oldest(0), "message 6");

    /* no further back than that, whatever is asked for */
    CHECK_STR(message(V_MESSAGEBUF_SIZE), "(none)");
    CHECK_STR(message(V_MESSAGEBUF_SIZE * 3), "(none)");
    CHECK_STR(message(-V_MESSAGEBUF_SIZE), "(none)");
    CHECK_STR(message(-V_MESSAGEBUF_SIZE * 3), "(none)");

    /* looking back further than there are messages comes round again */
    vh_messages_setshown(V_MESSAGEBUF_SIZE + 1);
    CHECK_INT(vh_messages_getshown(), 1);
    vh_messages_setshown(-1);
    CHECK_INT(vh_messages_getshown(), V_MESSAGEBUF_SIZE - 1);

    vh_messages_destroy();
}


/* the history is thrown away when a game ends, and the next game in the
 * same run starts a new one */
static void test_messages_start_again(void)
{
    vh_messages_destroy();
    vh_messages_put("the old game", 100);
    vh_messages_destroy();
    vh_messages_destroy();

    CHECK_STR(message(0), "(none)");
    CHECK_PTR(vh_messages_oldest(1), NULL);

    vh_messages_put("the new game", 1);
    CHECK_STR(message(0), "the new game");
    CHECK_STR(message(1), "(none)");
    CHECK_STR(vh_messages_oldest(1), "the new game");
    CHECK_PTR(vh_messages_oldest(0), NULL);

    vh_messages_destroy();
}

int main(void)
{
    RUN(test_view_centre_is_window_centre);
    RUN(test_neighbours);
    RUN(test_round_trip);
    RUN(test_diamond_edges);
    RUN(test_offscreen_squares_are_pinned);
    RUN(test_square_is_central);
    RUN(test_rects_overlap);
    RUN(test_rect_intersect);
    RUN(test_invalid_list);
    RUN(test_invalid_many);
    RUN(test_menu_accelerators);
    RUN(test_travel_goes_on);
    RUN(test_travel_standing_still);
    RUN(test_travel_stop_requested);
    RUN(test_travel_back_and_forth);
    RUN(test_travel_not_travelling);
    RUN(test_travel_finished);
    RUN(test_flow_one_column);
    RUN(test_flow_breaks);
    RUN(test_flow_heading_not_left_behind);
    RUN(test_flow_oversized_line);
    RUN(test_columns_fewest_and_even);
    RUN(test_columns_uneven_count);
    RUN(test_columns_width);
    RUN(test_columns_do_not_fit);
    RUN(test_columns_introduction);
    RUN(test_columns_introduction_too_tall);
    RUN(test_columns_footer);
    RUN(test_columns_wide_footer);
    RUN(test_centred);
    RUN(test_clamp_window_size);
    RUN(test_convert_key);
    RUN(test_keypad_char);
    RUN(test_key_is_modifier);
    RUN(test_wheel_notches);
    RUN(test_wheel_parts);
    RUN(test_wheel_turns_back);
    RUN(test_env_names_library);
    RUN(test_env_drop_libraries);
    RUN(test_fopen_nofollow);
    RUN(test_category_menu_labels);
    RUN(test_menu_text_round_trip);
    RUN(test_menu_text_single);
    RUN(test_menu_text_too_long);
    RUN(test_extcmd_menu_text);
    RUN(test_name_menu_labels);
    RUN(test_loot_menu_labels);
    RUN(test_alloc);
    RUN(test_alloc_no_memory);
    RUN(test_strlcpy);
    RUN(test_strlcat);
    RUN(test_join_path);
    RUN(test_rotate_key_letters);
    RUN(test_rotate_key_number_pad);
    RUN(test_rotate_key_count);
    RUN(test_keypad_to_letter);
    RUN(test_messages);
    RUN(test_messages_shown);
    RUN(test_messages_oldest_first);
    RUN(test_messages_full);
    RUN(test_messages_start_again);
    return vtest_done();
}
