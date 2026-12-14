/* Unit tests for vultures_util.c: map squares and pixels, rectangles,
 * menu letters */

#include <string.h>

#include "vtest.h"
#include "vultures_util.h"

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
    point px = vultures_map_to_px(pt(40, 10), WIN_W, WIN_H, 40, 10);
    point sq;

    CHECK_INT(px.x, WIN_W / 2);
    CHECK_INT(px.y, WIN_H / 2);

    sq = vultures_px_to_map(pt(WIN_W / 2, WIN_H / 2), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 40);
    CHECK_INT(sq.y, 10);
}


/* the map is isometric: a step east goes right and down on the screen, a
 * step south goes left and down */
static void test_neighbours(void)
{
    point centre = vultures_map_to_px(pt(40, 10), WIN_W, WIN_H, 40, 10);
    point east = vultures_map_to_px(pt(41, 10), WIN_W, WIN_H, 40, 10);
    point south = vultures_map_to_px(pt(40, 11), WIN_W, WIN_H, 40, 10);
    point southeast = vultures_map_to_px(pt(41, 11), WIN_W, WIN_H, 40, 10);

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
                point px = vultures_map_to_px(pt(x, y), WIN_W, WIN_H, views[v][0], views[v][1]);
                point sq;

                /* map_to_px pins squares that are off the top or the left
                 * to the edge; those do not come back */
                if (px.x <= 0 || px.y <= 0 || px.x >= WIN_W || px.y >= WIN_H)
                    continue;

                sq = vultures_px_to_map(px, WIN_W, WIN_H, views[v][0], views[v][1]);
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
    point c = vultures_map_to_px(pt(40, 10), WIN_W, WIN_H, 40, 10);
    point sq;

    sq = vultures_px_to_map(pt(c.x + V_MAP_XMOD - 2, c.y), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 40);
    CHECK_INT(sq.y, 10);
    sq = vultures_px_to_map(pt(c.x - V_MAP_XMOD + 2, c.y), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 40);
    CHECK_INT(sq.y, 10);
    sq = vultures_px_to_map(pt(c.x, c.y - V_MAP_YMOD + 1), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 40);
    CHECK_INT(sq.y, 10);
    sq = vultures_px_to_map(pt(c.x, c.y + V_MAP_YMOD - 1), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 40);
    CHECK_INT(sq.y, 10);

    /* past the right corner is the square to the north-east on screen,
     * which is one east and one north on the map */
    sq = vultures_px_to_map(pt(c.x + V_MAP_XMOD + 2, c.y), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 41);
    CHECK_INT(sq.y, 9);
    /* straight down the screen is one east and one south */
    sq = vultures_px_to_map(pt(c.x, c.y + V_MAP_YMOD + 1), WIN_W, WIN_H, 40, 10);
    CHECK_INT(sq.x, 41);
    CHECK_INT(sq.y, 11);
}


static void test_offscreen_squares_are_pinned(void)
{
    /* far to the north-west of the view: above the top of the window */
    point px = vultures_map_to_px(pt(1, 1), 800, 600, 60, 18);

    CHECK_INT(px.y, 0);
    CHECK(px.x >= 0);

    /* far to the south-west: off the left */
    px = vultures_map_to_px(pt(1, 20), 800, 600, 40, 1);
    CHECK_INT(px.x, 0);
}


static void test_square_is_central(void)
{
    /* the centre of the view is the centre of the screen */
    CHECK_INT(vultures_square_is_central(40, 10, 40, 10, 800, 600), 1);
    /* one step away is still well inside the middle half */
    CHECK_INT(vultures_square_is_central(41, 10, 40, 10, 800, 600), 1);

    /* east by n squares moves n*56 right and n*22 down.  On 800x600 the
     * middle half is x 200..599 and y 150..449 */
    CHECK_INT(vultures_square_is_central(43, 10, 40, 10, 800, 600), 1);   /* x 568 */
    CHECK_INT(vultures_square_is_central(44, 10, 40, 10, 800, 600), 0);   /* x 624 */
    CHECK_INT(vultures_square_is_central(37, 10, 40, 10, 800, 600), 1);   /* x 232 */
    CHECK_INT(vultures_square_is_central(36, 10, 40, 10, 800, 600), 0);   /* x 176 */

    /* south-east by n squares moves n*44 straight down */
    CHECK_INT(vultures_square_is_central(43, 13, 40, 10, 800, 600), 1);   /* y 432 */
    CHECK_INT(vultures_square_is_central(44, 14, 40, 10, 800, 600), 0);   /* y 476 */
    CHECK_INT(vultures_square_is_central(37, 7, 40, 10, 800, 600), 1);    /* y 168 */
    CHECK_INT(vultures_square_is_central(36, 6, 40, 10, 800, 600), 0);    /* y 124 */

    /* a bigger screen has a bigger middle */
    CHECK_INT(vultures_square_is_central(44, 10, 40, 10, 1680, 1050), 1);
}


static void test_rects_overlap(void)
{
    CHECK_INT(vultures_rects_overlap(0, 0, 10, 10, 5, 5, 10, 10), 1);
    CHECK_INT(vultures_rects_overlap(5, 5, 10, 10, 0, 0, 10, 10), 1);
    /* one inside the other, either way round */
    CHECK_INT(vultures_rects_overlap(0, 0, 100, 100, 40, 40, 5, 5), 1);
    CHECK_INT(vultures_rects_overlap(40, 40, 5, 5, 0, 0, 100, 100), 1);
    /* a cross: neither holds a corner of the other */
    CHECK_INT(vultures_rects_overlap(0, 40, 100, 10, 40, 0, 10, 100), 1);
    /* apart */
    CHECK_INT(vultures_rects_overlap(0, 0, 10, 10, 20, 0, 10, 10), 0);
    CHECK_INT(vultures_rects_overlap(0, 0, 10, 10, 0, 20, 10, 10), 0);
    /* sharing an edge or a corner is not overlapping */
    CHECK_INT(vultures_rects_overlap(0, 0, 10, 10, 10, 0, 10, 10), 0);
    CHECK_INT(vultures_rects_overlap(0, 0, 10, 10, 0, 10, 10, 10), 0);
    CHECK_INT(vultures_rects_overlap(0, 0, 10, 10, 10, 10, 10, 10), 0);
    /* one pixel in */
    CHECK_INT(vultures_rects_overlap(0, 0, 10, 10, 9, 9, 10, 10), 1);
    /* an empty rectangle overlaps nothing */
    CHECK_INT(vultures_rects_overlap(0, 0, 10, 10, 5, 5, 0, 0), 0);
    CHECK_INT(vultures_rects_overlap(5, 5, 0, 10, 0, 0, 10, 10), 0);
}


static void test_menu_accelerators(void)
{
    char used[128] = "";
    int i;

    CHECK_INT(vultures_find_menu_accelerator(used), 'a');
    CHECK_INT(vultures_find_menu_accelerator(used), 'b');
    CHECK_STR(used, "ab");

    /* letters the game has taken are passed over */
    strcpy(used, "acd");
    CHECK_INT(vultures_find_menu_accelerator(used), 'b');
    CHECK_INT(vultures_find_menu_accelerator(used), 'e');
    CHECK_STR(used, "acdbe");

    /* capitals follow the small letters, the space comes last, and then
     * there are none left */
    used[0] = '\0';
    for (i = 0; i < 26; i++)
        CHECK_INT(vultures_find_menu_accelerator(used), 'a' + i);
    for (i = 0; i < 26; i++)
        CHECK_INT(vultures_find_menu_accelerator(used), 'A' + i);
    CHECK_INT(vultures_find_menu_accelerator(used), ' ');
    CHECK_INT(vultures_find_menu_accelerator(used), -1);
    CHECK_INT(strlen(used), 53);
    CHECK_INT(vultures_find_menu_accelerator(used), -1);
    CHECK_INT(strlen(used), 53);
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
    RUN(test_menu_accelerators);
    return vtest_done();
}
