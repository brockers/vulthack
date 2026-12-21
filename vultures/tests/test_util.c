/* Unit tests for vultures_util.c: map squares and pixels, rectangles,
 * menu letters, stopping travel, menu columns */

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


static vultures_travel_watch fresh_watch(void)
{
    vultures_travel_watch watch;

    vultures_travel_watch_reset(&watch);
    return watch;
}


/* walking on, to a new square every turn, is left alone */
static void test_travel_goes_on(void)
{
    vultures_travel_watch watch = fresh_watch();
    int x;

    for (x = 10; x < 30; x++)
        CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, x, 5), 0);
}


/* so is a hero who does not move: she is not going back and forth */
static void test_travel_standing_still(void)
{
    vultures_travel_watch watch = fresh_watch();
    int turn;

    for (turn = 0; turn < 5; turn++)
        CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, 10, 5), 0);
}


/* a key or a click on the way stops the travel on that turn, and the next
 * travel is not held against it */
static void test_travel_stop_requested(void)
{
    vultures_travel_watch watch = fresh_watch();

    CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, 10, 5), 0);
    CHECK_INT(vultures_travel_should_stop(&watch, 1, 1, 11, 5), 1);
    CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, 10, 5), 0);
    CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, 11, 5), 0);
}


/* back on the square of two turns ago: the travel goes back and forth */
static void test_travel_back_and_forth(void)
{
    vultures_travel_watch watch = fresh_watch();

    CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, 10, 5), 0);
    CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, 11, 5), 0);
    CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, 10, 5), 1);

    /* the same along a column */
    watch = fresh_watch();
    CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, 10, 5), 0);
    CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, 10, 6), 0);
    CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, 10, 5), 1);
}


/* nothing is stopped when the hero is not travelling, even on request, and
 * squares from an earlier travel do not count for the next one */
static void test_travel_not_travelling(void)
{
    vultures_travel_watch watch = fresh_watch();

    CHECK_INT(vultures_travel_should_stop(&watch, 0, 1, 10, 5), 0);

    CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, 10, 5), 0);
    CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, 11, 5), 0);
    CHECK_INT(vultures_travel_should_stop(&watch, 0, 0, 12, 5), 0);
    CHECK_INT(vultures_travel_should_stop(&watch, 1, 0, 10, 5), 0);
}


#define ROW 20                              /* height of a test line */
#define STEP (ROW + V_MENU_ENTRY_SPACING)   /* from one line to the next */
#define GAP 24

/* count lines, each ROW tall and w wide, all of them choices */
static void fill_entries(vultures_menu_entry *e, int count, int w)
{
    int i;

    for (i = 0; i < count; i++)
    {
        e[i].w = w;
        e[i].h = ROW;
        e[i].is_text = 0;
        e[i].x = e[i].y = -1;
    }
}


/* lines that fit stay in one column, one below the other */
static void test_flow_one_column(void)
{
    vultures_menu_entry e[5];
    int i, used;

    fill_entries(e, 5, 100);
    CHECK_INT(vultures_menu_flow(e, 5, 5 * STEP, 130, 7, 50, &used), 1);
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
    vultures_menu_entry e[7];
    int used;

    fill_entries(e, 7, 100);
    CHECK_INT(vultures_menu_flow(e, 7, 3 * STEP, 130, 7, 50, &used), 3);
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
    vultures_menu_entry e[6];
    int used;

    fill_entries(e, 6, 100);
    e[2].is_text = 1;
    CHECK_INT(vultures_menu_flow(e, 6, 3 * STEP, 130, 0, 0, &used), 3);
    CHECK_INT(e[1].x, 0);
    CHECK_INT(e[2].x, 130);
    CHECK_INT(e[2].y, 0);
    CHECK_INT(e[3].x, 130);
    CHECK_INT(e[3].y, STEP);

    /* text on the very last line has nothing under it to wait for */
    fill_entries(e, 6, 100);
    e[5].is_text = 1;
    CHECK_INT(vultures_menu_flow(e, 6, 3 * STEP, 130, 0, 0, &used), 2);
    CHECK_INT(e[5].x, 130);
    CHECK_INT(e[5].y, 2 * STEP);
}


/* a line taller than the column still gets a place, and nothing loops */
static void test_flow_oversized_line(void)
{
    vultures_menu_entry e[3];
    int used;

    fill_entries(e, 3, 100);
    e[1].h = 500;
    CHECK_INT(vultures_menu_flow(e, 3, 2 * STEP, 130, 0, 0, &used), 3);
    CHECK_INT(e[0].x, 0);
    CHECK_INT(e[1].x, 130);
    CHECK_INT(e[1].y, 0);
    CHECK_INT(e[2].x, 260);
    CHECK_INT(used, 500 + V_MENU_ENTRY_SPACING);

    CHECK_INT(vultures_menu_flow(e, 0, 100, 130, 0, 0, &used), 1);
    CHECK_INT(used, 0);
}


/* as few columns as fit, and about equally long: ten lines with room for
 * six in a column become five and five, not six and four */
static void test_columns_fewest_and_even(void)
{
    vultures_menu_entry e[10];
    vultures_menu_columns cols;

    fill_entries(e, 10, 100);
    CHECK_INT(vultures_menu_layout_columns(e, 10, 0, 1000, 6 * STEP + 10, GAP, 7, 50, &cols), 1);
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
    vultures_menu_entry e[11];
    vultures_menu_columns cols;

    fill_entries(e, 11, 100);
    CHECK_INT(vultures_menu_layout_columns(e, 11, 0, 1000, 4 * STEP + 2, GAP, 0, 0, &cols), 1);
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
    vultures_menu_entry e[10];
    vultures_menu_columns cols;

    fill_entries(e, 10, 100);
    e[7].w = 180;
    CHECK_INT(vultures_menu_layout_columns(e, 10, 0, 1000, 6 * STEP, GAP, 0, 0, &cols), 1);
    CHECK_INT(cols.colwidth, 185);
    CHECK_INT(e[5].x, 185 + GAP);

    /* a heading among the choices counts, too */
    fill_entries(e, 10, 100);
    e[3].w = 150;
    e[3].is_text = 1;
    CHECK_INT(vultures_menu_layout_columns(e, 10, 0, 1000, 6 * STEP, GAP, 0, 0, &cols), 1);
    CHECK_INT(cols.colwidth, 155);

    fill_entries(e, 10, 100);
    CHECK_INT(vultures_menu_layout_columns(e, 10, 300, 1000, 6 * STEP, GAP, 0, 0, &cols), 1);
    CHECK_INT(cols.colwidth, 305);
    CHECK_INT(cols.width, 2 * 305 + GAP);
}


/* exactly enough room across is enough; one pixel less is not, and then
 * everything is in one column for scrolling */
static void test_columns_do_not_fit(void)
{
    vultures_menu_entry e[10];
    vultures_menu_columns cols;
    int i;

    fill_entries(e, 10, 100);
    CHECK_INT(vultures_menu_layout_columns(e, 10, 0, 2 * 105 + GAP, 6 * STEP, GAP, 7, 50, &cols), 1);
    CHECK_INT(cols.columns, 2);

    fill_entries(e, 10, 100);
    CHECK_INT(vultures_menu_layout_columns(e, 10, 0, 2 * 105 + GAP - 1, 6 * STEP, GAP, 7, 50, &cols), 0);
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
    vultures_menu_entry e[11];
    vultures_menu_columns cols;

    fill_entries(e, 11, 100);
    e[0].w = 400;
    e[0].is_text = 1;
    CHECK_INT(vultures_menu_layout_columns(e, 11, 0, 1000, 7 * STEP, GAP, 7, 50, &cols), 1);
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
    CHECK_INT(vultures_menu_layout_columns(e, 11, 0, 1000, 7 * STEP, GAP, 7, 50, &cols), 1);
    CHECK_INT(cols.width, 2 * 105 + GAP);
    CHECK_INT(e[1].y, 50 + STEP);
    CHECK_INT(e[6].y, 50);
}


/* if the introduction alone fills the height, there are no columns */
static void test_columns_introduction_too_tall(void)
{
    vultures_menu_entry e[6];
    vultures_menu_columns cols;

    fill_entries(e, 6, 100);
    e[0].w = e[1].w = 400;
    e[0].is_text = e[1].is_text = 1;
    CHECK_INT(vultures_menu_layout_columns(e, 6, 0, 5000, 2 * STEP, GAP, 0, 0, &cols), 0);
    CHECK_INT(e[5].x, 0);
    CHECK_INT(e[5].y, 5 * STEP);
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
    RUN(test_travel_goes_on);
    RUN(test_travel_standing_still);
    RUN(test_travel_stop_requested);
    RUN(test_travel_back_and_forth);
    RUN(test_travel_not_travelling);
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
    return vtest_done();
}
