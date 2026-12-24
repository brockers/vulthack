/*
 * Tests of the map code in vh_map.c that reads the game: the tile chosen
 * for what is on a square, what a click on a square does, and the keys and
 * queued commands that carry it out.  Where it can be done, the test goes
 * on to give the game what the interface produced and checks that the
 * game did what the click meant.
 */

#include <SDL3/SDL.h>

#include "hack.h"
#include "func_tab.h"

#include "vh_types.h"
#include "vh_win.h"
#include "vh_wintree.h"
#include "vh_map.h"
#include "vh_maplogic.h"
#include "vh_main.h"
#include "vh_sdl.h"
#include "vh_tile.h"

#include "vtest.h"
#include "vgame.h"

/* keys as vh_map.c makes them */
#define CTRL(c) (0x1f & (c))
#define META(c) (0x80 | (c))

/* what vh_perform_map_action returns when it has queued the command
 * itself: a redraw, which gets the game back to its loop */
#define CMD_REDRAW CTRL('r')

/* One lit room that fills the map, the hero at 40,10.  Without a des.map,
 * the level script counts columns from 0: x is one less than the column
 * the thing ends up in.  The comments give where things end up. */
static const char level_things[] =
    "des.level_flags('noflip');\n"
    "des.level_init({ style = 'solidfill', fg = '.', lit = true });\n"
    "des.teleport_region({ region = {40,10,40,10}, region_islev = true, dir = 'both' });\n"
    /* a newt at 42,8 that stays there */
    "des.monster({ id = 'newt', x = 41, y = 8, peaceful = 1, asleep = 1, paralyzed = 127 });\n"
    /* an apple at 39,10, next to the hero */
    "des.object({ id = 'apple', x = 38, y = 10, buc = 'uncursed' });\n"
    /* a chest at 40,7 */
    "des.object({ id = 'chest', x = 39, y = 7, locked = false, trapped = false,"
    " contents = function() end });\n"
    /* a boulder at 41,11, next to the hero */
    "des.object({ id = 'boulder', x = 40, y = 11 });\n"
    /* a statue of a newt at 45,7 and a bag of holding at 47,7 */
    "des.object({ id = 'statue', montype = 'newt', x = 44, y = 7,"
    " contents = function() end });\n"
    "des.object({ id = 'bag of holding', x = 46, y = 7 });\n"
    /* a fountain at 45,10, stairs down at 35,10 */
    "des.feature('fountain', 44, 10);\n"
    "des.stair('down', 34, 10);\n"
    /* a pit the hero knows of at 31,10 and one she does not at 31,12 */
    "des.trap({ type = 'pit', x = 30, y = 10, seen = true });\n"
    "des.trap({ type = 'pit', x = 30, y = 12, seen = false });\n";

/* A lit room in solid rock: floor from 31,6 to 35,8, a door in the east
 * wall at 36,7 and one in the south wall at 33,9, the hero at 33,7. */
static const char level_walls[] =
    "des.level_flags('noflip');\n"
    "des.level_init({ style = 'solidfill', fg = ' ' });\n"
    "des.map({ x = 30, y = 5, map = [[\n"
    "-------\n"
    "|.....|\n"
    "|.....+\n"
    "|.....|\n"
    "---+---\n"
    "]] });\n"
    "des.region(selection.area(00,00,06,04), 'lit');\n"
    "des.door('closed', 06, 02);\n"
    "des.door('closed', 03, 04);\n"
    "des.teleport_region({ region = {03,02,03,02}, dir = 'both' });\n";

/* the big room with nothing in it, the hero at 20,5 */
static const char level_empty[] =
    "des.level_flags('noflip');\n"
    "des.level_init({ style = 'solidfill', fg = '.', lit = true });\n"
    "des.teleport_region({ region = {20,5,20,5}, region_islev = true, dir = 'both' });\n";


static point at(int x, int y)
{
    point p;

    p.x = x;
    p.y = y;
    return p;
}

/* the first stairway of the level that goes this way, or NULL */
static stairway *find_stairs(boolean up)
{
    stairway *s;

    for (s = gs.stairs; s; s = s->next)
        if (!s->isladder && (s->up != 0) == (up != 0))
            return s;
    return NULL;
}

/* forget the commands and answers that a test left waiting */
static void forget_queued(void)
{
    cmdq_clear(CQ_CANNED);
    while (vh_eventstack_get())
        ;
}


/*****************************************************************************
 * the tile chosen for what is on a square
 *****************************************************************************/

static void test_monster_tiles(void)
{
    const vh_mapview *map = vh_map_layers();

    CHECK(vgame_level(level_things));

    CHECK_INT(map->mon[8][42], MONSTER_TO_VTILE(PM_NEWT));
    CHECK_INT(map->mon[10][40], MONSTER_TO_VTILE(u.umonnum));
    CHECK_INT(map->mon[10][41], V_TILE_NONE);

    /* a monster leaves the other layers of its square alone */
    CHECK_INT(map->obj[8][42], V_TILE_NONE);
    CHECK_INT(map->back[8][42], map->back[8][43]);
}

static void test_object_tiles(void)
{
    const vh_mapview *map = vh_map_layers();

    CHECK(vgame_level(level_things));

    CHECK_INT(map->obj[10][39], OBJECT_TO_VTILE(APPLE));
    CHECK_INT(map->obj[7][40], OBJECT_TO_VTILE(CHEST));
    CHECK_INT(map->obj[11][41], OBJECT_TO_VTILE(BOULDER));
    CHECK_INT(map->obj[10][41], V_TILE_NONE);

    /* a statue is shown as the monster it is of */
    CHECK_INT(map->obj[7][45], STATUE_TO_VTILE(PM_NEWT));

    /* the floor under an object is still floor */
    CHECK_INT(map->back[10][39], map->back[10][38]);
    CHECK_INT(map->mon[10][39], V_TILE_NONE);
}

static void test_unidentified_object_tile(void)
{
    const vh_mapview *map = vh_map_layers();
    boolean known = objects[BAG_OF_HOLDING].oc_name_known;

    /* a bag that has not been identified must not give itself away */
    objects[BAG_OF_HOLDING].oc_name_known = 0;
    CHECK(vgame_level(level_things));
    CHECK_INT(map->obj[7][47], OBJECT_TO_VTILE(SACK));

    objects[BAG_OF_HOLDING].oc_name_known = 1;
    vgame_redraw();
    CHECK_INT(map->obj[7][47], OBJECT_TO_VTILE(BAG_OF_HOLDING));

    objects[BAG_OF_HOLDING].oc_name_known = known;
}

static void test_furniture_tiles(void)
{
    const vh_mapview *map = vh_map_layers();
    stairway *down;

    CHECK(vgame_level(level_things));

    CHECK_INT(map->furniture[10][45], V_MISC_FOUNTAIN);
    CHECK_INT(map->furniture[10][35], V_MISC_STAIRS_DOWN);
    CHECK_INT(map->furniture[10][41], V_TILE_NONE);

    down = find_stairs(FALSE);
    CHECK(down != NULL);
    if (down) {
        CHECK_INT(down->sx, 35);
        CHECK_INT(down->sy, 10);
    }
}

static void test_trap_tiles(void)
{
    const vh_mapview *map = vh_map_layers();
    struct trap *hidden;

    CHECK(vgame_level(level_things));

    /* only the trap she knows of is shown */
    CHECK(map->trap[10][31] != V_TILE_NONE);
    CHECK_INT(map->trap[12][31], V_TILE_NONE);
    CHECK_INT(map->trap[10][41], V_TILE_NONE);

    hidden = t_at(31, 12);
    CHECK(hidden != NULL);
    if (hidden) {
        hidden->tseen = 1;
        vgame_redraw();
        CHECK_INT(map->trap[12][31], map->trap[10][31]);
    }
}

static void test_door_tiles(void)
{
    const vh_mapview *map = vh_map_layers();

    CHECK(vgame_level(level_walls));
    CHECK_INT(u.ux, 33);
    CHECK_INT(u.uy, 7);

    /* a door in a wall that runs north-south, and one in a wall that runs
     * east-west */
    CHECK_INT(map->furniture[7][36], V_MISC_VDOOR_WOOD_CLOSED);
    CHECK_INT(map->furniture[9][33], V_MISC_HDOOR_WOOD_CLOSED);

    levl[36][7].doormask = D_ISOPEN;
    levl[33][9].doormask = D_ISOPEN;
    vgame_redraw();
    CHECK_INT(map->furniture[7][36], V_MISC_VDOOR_WOOD_OPEN);
    CHECK_INT(map->furniture[9][33], V_MISC_HDOOR_WOOD_OPEN);
}

static void test_unseen_squares(void)
{
    const vh_mapview *map = vh_map_layers();

    CHECK(vgame_level(level_walls));

    /* rock she has never seen, far from the room */
    CHECK_INT(map->back[15][10], V_MISC_UNMAPPED_AREA);
    CHECK_INT(map->mon[15][10], V_TILE_NONE);
    CHECK_INT(map->obj[15][10], V_TILE_NONE);

    /* the floor of the room is not that */
    CHECK(map->back[7][34] != V_MISC_UNMAPPED_AREA);
    CHECK(map->back[7][34] != V_TILE_NONE);
}


/*****************************************************************************
 * drawing the level
 *****************************************************************************/

static void test_draw_level_sets_walls(void)
{
    const vh_mapview *map = vh_map_layers();
    struct window *win = vh_get_window(0);
    Uint32 *pixels;
    int x, y, drawn = 0;

    CHECK(vgame_level(level_walls));
    vh_view_x = u.ux;
    vh_view_y = u.uy;
    SDL_FillSurfaceRect(vh_screen, NULL, 0xff000000);

    CHECK(win != NULL);
    if (!win)
        return;
    CHECK_INT(vh_draw_level(win), 1);

    /* the west wall shows a face to the room, east of it, and to nowhere
     * else */
    CHECK(map->wall[7][30].east != V_TILE_NONE);
    CHECK_INT(map->wall[7][30].west, V_TILE_NONE);
    CHECK_INT(map->wall[7][30].north, V_TILE_NONE);
    CHECK_INT(map->wall[7][30].south, V_TILE_NONE);

    /* the north wall to the south, the east wall to the west, the south
     * wall to the north */
    CHECK(map->wall[5][33].south != V_TILE_NONE);
    CHECK_INT(map->wall[5][33].north, V_TILE_NONE);
    CHECK(map->wall[6][36].west != V_TILE_NONE);
    CHECK_INT(map->wall[6][36].east, V_TILE_NONE);
    CHECK(map->wall[9][32].north != V_TILE_NONE);
    CHECK_INT(map->wall[9][32].south, V_TILE_NONE);

    /* floor in the middle of the room has no wall faces */
    CHECK_INT(map->wall[7][33].north, V_TILE_NONE);
    CHECK_INT(map->wall[7][33].east, V_TILE_NONE);
    CHECK_INT(map->wall[7][33].south, V_TILE_NONE);
    CHECK_INT(map->wall[7][33].west, V_TILE_NONE);

    /* and something was painted around the middle of the screen, where
     * the hero stands */
    for (y = vh_screen->h / 2 - 20; y < vh_screen->h / 2 + 20; y++) {
        pixels = (Uint32 *) ((Uint8 *) vh_screen->pixels + y * vh_screen->pitch);
        for (x = vh_screen->w / 2 - 20; x < vh_screen->w / 2 + 20; x++)
            if ((pixels[x] & 0x00ffffff) != 0)
                drawn++;
    }
    CHECK(drawn > 0);
}


/*****************************************************************************
 * what a click on a square does
 *****************************************************************************/

static void test_action_by_distance(void)
{
    CHECK(vgame_level(level_things));

    /* two or more squares away: travel, whatever is there */
    CHECK_INT(vh_get_map_action(at(60, 10)), V_ACTION_TRAVEL);
    CHECK_INT(vh_get_map_action(at(42, 10)), V_ACTION_TRAVEL);
    CHECK_INT(vh_get_map_action(at(42, 8)), V_ACTION_TRAVEL);    /* the newt */
    CHECK_INT(vh_get_map_action(at(45, 10)), V_ACTION_TRAVEL);   /* the fountain */

    /* Next to her, on a square with nothing on it: travel as well.  The
     * code means to do that only where an object lies ("to suppress the
     * messagebox listing the objects") and to step otherwise, but it asks
     * whether the object layer is non-zero, and an empty one holds
     * V_TILE_NONE, which is not zero.  This is how it has always played;
     * the test records it. */
    CHECK_INT(vh_get_map_action(at(41, 10)), V_ACTION_TRAVEL);
    CHECK_INT(vh_get_map_action(at(39, 9)), V_ACTION_TRAVEL);

    /* her own square: search */
    CHECK_INT(vh_get_map_action(at(40, 10)), V_ACTION_SEARCH);

    /* not a square of the map */
    CHECK_INT(vh_get_map_action(at(0, 10)), 0);
    CHECK_INT(vh_get_map_action(at(-1, 10)), 0);
    CHECK_INT(vh_get_map_action(at(COLNO, 10)), 0);
    CHECK_INT(vh_get_map_action(at(40, -1)), 0);
    CHECK_INT(vh_get_map_action(at(40, ROWNO)), 0);
}

static void test_action_next_to_things(void)
{
    CHECK(vgame_level(level_things));

    /* an object next to her: travel there, which does not list what lies
     * there; but a boulder is stepped into, because travel will not push */
    CHECK_INT(vh_get_map_action(at(39, 10)), V_ACTION_TRAVEL);
    CHECK_INT(vh_get_map_action(at(41, 11)), V_ACTION_MOVE_HERE);

    /* a monster next to her: step into it */
    vgame_hero(41, 8);
    CHECK_INT(vh_get_map_action(at(42, 8)), V_ACTION_MOVE_HERE);
}

static void test_action_on_own_square(void)
{
    stairway *up;

    CHECK(vgame_level(level_things));

    vgame_hero(39, 10);
    CHECK_INT(vh_get_map_action(at(39, 10)), V_ACTION_PICK_UP);

    vgame_hero(40, 7);
    CHECK_INT(vh_get_map_action(at(40, 7)), V_ACTION_LOOT);

    vgame_hero(45, 10);
    CHECK_INT(vh_get_map_action(at(45, 10)), V_ACTION_DRINK);

    vgame_hero(35, 10);
    CHECK_INT(vh_get_map_action(at(35, 10)), V_ACTION_GO_DOWN);

    /* the level script's finishing touches put stairs up somewhere */
    up = find_stairs(TRUE);
    if (up) {
        vgame_hero(up->sx, up->sy);
        CHECK_INT(vh_get_map_action(at(up->sx, up->sy)), V_ACTION_GO_UP);
    }

    /* next to those things, a click is like one on any other square */
    vgame_hero(44, 10);
    CHECK_INT(vh_get_map_action(at(45, 10)), V_ACTION_TRAVEL);
    vgame_hero(36, 10);
    CHECK_INT(vh_get_map_action(at(35, 10)), V_ACTION_TRAVEL);
}

static void test_action_doors(void)
{
    CHECK(vgame_level(level_walls));

    /* from the middle of the room both doors are too far */
    CHECK_INT(vh_get_map_action(at(36, 7)), V_ACTION_TRAVEL);

    vgame_hero(35, 7);
    CHECK_INT(vh_get_map_action(at(36, 7)), V_ACTION_OPEN_DOOR);
    vgame_hero(33, 8);
    CHECK_INT(vh_get_map_action(at(33, 9)), V_ACTION_OPEN_DOOR);

    /* an open door is like any other square */
    levl[33][9].doormask = D_ISOPEN;
    vgame_redraw();
    CHECK_INT(vh_get_map_action(at(33, 9)), V_ACTION_TRAVEL);
}

static void test_cursor(void)
{
    stairway *down;

    CHECK(vgame_level(level_things));

    CHECK_INT(vh_get_map_cursor(at(50, 10)), V_CURSOR_TARGET_GREEN);
    CHECK_INT(vh_get_map_cursor(at(42, 8)), V_CURSOR_TARGET_RED);   /* newt */
    CHECK_INT(vh_get_map_cursor(at(39, 10)), V_CURSOR_TARGET_RED);  /* apple */
    CHECK_INT(vh_get_map_cursor(at(45, 10)), V_CURSOR_GOBLET);
    /* her own square is not a monster to attack */
    CHECK_INT(vh_get_map_cursor(at(40, 10)), V_CURSOR_TARGET_GREEN);

    down = find_stairs(FALSE);
    if (down)
        CHECK_INT(vh_get_map_cursor(at(down->sx, down->sy)), V_CURSOR_STAIRS);

    CHECK_INT(vh_get_map_cursor(at(0, 10)), V_CURSOR_TARGET_INVALID);
    CHECK_INT(vh_get_map_cursor(at(40, ROWNO)), V_CURSOR_TARGET_INVALID);

    CHECK(vgame_level(level_walls));
    CHECK_INT(vh_get_map_cursor(at(36, 7)), V_CURSOR_OPENDOOR);
    CHECK_INT(vh_get_map_cursor(at(33, 9)), V_CURSOR_OPENDOOR);
}


/*****************************************************************************
 * carrying an action out
 *****************************************************************************/

static void test_plain_keys(void)
{
    CHECK(vgame_level(level_empty));

    CHECK_INT(vh_perform_map_action(V_ACTION_PICK_UP, at(20, 5)), ',');
    CHECK_INT(vh_perform_map_action(V_ACTION_GO_DOWN, at(20, 5)), '>');
    CHECK_INT(vh_perform_map_action(V_ACTION_GO_UP, at(20, 5)), '<');
    CHECK_INT(vh_perform_map_action(V_ACTION_DRINK, at(20, 5)), 'q');
    CHECK_INT(vh_perform_map_action(V_ACTION_SEARCH, at(20, 5)), 's');
    CHECK_INT(vh_perform_map_action(V_ACTION_LOOT, at(20, 5)), META('l'));
    CHECK_INT(vh_perform_map_action(V_ACTION_NONE, at(20, 5)), 0);
    CHECK_INT(vh_perform_map_action(9999, at(20, 5)), 0);

    /* none of those leaves anything waiting */
    CHECK_PTR(cmdq_peek(CQ_CANNED), NULL);
    CHECK_PTR(vh_eventstack_get(), NULL);
}

/* the step to each of the eight squares around her takes her there, and
 * so does the travel that a click on such a square gives */
static void test_step_goes_to_clicked_square(void)
{
    int dx, dy, key, action;

    CHECK(vgame_level(level_empty));

    for (dy = -1; dy <= 1; dy++)
        for (dx = -1; dx <= 1; dx++) {
            if (!dx && !dy)
                continue;

            vgame_hero(20, 5);
            key = vh_perform_map_action(V_ACTION_MOVE_HERE, at(20 + dx, 5 + dy));
            CHECK(key != 0);
            vgame_key(key);
            CHECK_INT(u.ux, 20 + dx);
            CHECK_INT(u.uy, 5 + dy);

            vgame_hero(20, 5);
            action = vh_get_map_action(at(20 + dx, 5 + dy));
            key = vh_perform_map_action(action, at(20 + dx, 5 + dy));
            vgame_key(key);
            CHECK_INT(u.ux, 20 + dx);
            CHECK_INT(u.uy, 5 + dy);
            forget_queued();
        }

    /* a square that is not next to her has no step */
    vgame_hero(20, 5);
    CHECK_INT(vh_perform_map_action(V_ACTION_MOVE_HERE, at(22, 5)), 0);
    CHECK_INT(vh_perform_map_action(V_ACTION_MOVE_HERE, at(20, 5)), '.');
}

static void test_travel_gets_there(void)
{
    struct _cmd_queue *queued;
    int i;

    CHECK(vgame_level(level_empty));
    forget_queued();

    CHECK_INT(vh_get_map_action(at(31, 9)), V_ACTION_TRAVEL);
    CHECK_INT(vh_perform_map_action(V_ACTION_TRAVEL, at(31, 9)), CMD_REDRAW);

    /* the destination is named and the game's travel command is queued */
    CHECK_INT(iflags.travelcc.x, 31);
    CHECK_INT(iflags.travelcc.y, 9);
    CHECK_INT(u.tx, 31);
    CHECK_INT(u.ty, 9);
    queued = cmdq_peek(CQ_CANNED);
    CHECK(queued != NULL);
    if (queued) {
        CHECK_INT(queued->typ, CMDQ_EXTCMD);
        CHECK(queued->ec_entry != NULL && queued->ec_entry->ef_funct == dotravel_target);
        CHECK_PTR(queued->next, NULL);
    }

    /* the game runs it and she arrives */
    for (i = 0; i < 60 && (u.ux != 31 || u.uy != 9); i++)
        vgame_step();
    CHECK_INT(u.ux, 31);
    CHECK_INT(u.uy, 9);
    CHECK_PTR(cmdq_peek(CQ_CANNED), NULL);
}

/* Travel does not push a boulder.  The shortest way to 43,13 is through
 * the one at 41,11, with nothing behind it to stop it rolling; the game
 * tries that way, will not push while travelling, and gives up. */
static void test_travel_does_not_push_boulders(void)
{
    int i;

    CHECK(vgame_level(level_things));
    forget_queued();

    CHECK_INT(vh_perform_map_action(V_ACTION_TRAVEL, at(43, 13)), CMD_REDRAW);
    for (i = 0; i < 60 && (u.ux != 43 || u.uy != 13); i++)
        vgame_step();

    CHECK(sobj_at(BOULDER, 41, 11) != NULL);
    CHECK(u.ux != 41 || u.uy != 11);
    CHECK_PTR(cmdq_peek(CQ_CANNED), NULL);

    /* a way that does not lead through it is taken */
    CHECK(vgame_level(level_things));
    CHECK_INT(vh_perform_map_action(V_ACTION_TRAVEL, at(46, 13)), CMD_REDRAW);
    for (i = 0; i < 60 && (u.ux != 46 || u.uy != 13); i++)
        vgame_step();
    CHECK_INT(u.ux, 46);
    CHECK_INT(u.uy, 13);
    CHECK(sobj_at(BOULDER, 41, 11) != NULL);
}

/* the step that a click on a boulder gives does push it */
static void test_step_pushes_boulder(void)
{
    int key;

    CHECK(vgame_level(level_things));
    forget_queued();

    /* from the west, so that it rolls east, where nothing is in its way */
    vgame_hero(40, 11);
    CHECK_INT(vh_get_map_action(at(41, 11)), V_ACTION_MOVE_HERE);
    key = vh_perform_map_action(V_ACTION_MOVE_HERE, at(41, 11));
    vgame_key(key);

    CHECK_INT(u.ux, 41);
    CHECK_INT(u.uy, 11);
    CHECK_PTR(sobj_at(BOULDER, 41, 11), NULL);
    CHECK(sobj_at(BOULDER, 42, 11) != NULL);
}

static void test_pick_up(void)
{
    int key;

    CHECK(vgame_level(level_things));
    forget_queued();
    CHECK_PTR(carrying(APPLE), NULL);

    vgame_hero(39, 10);
    CHECK_INT(vh_get_map_action(at(39, 10)), V_ACTION_PICK_UP);
    key = vh_perform_map_action(V_ACTION_PICK_UP, at(39, 10));
    vgame_key(key);

    CHECK_PTR(sobj_at(APPLE, 39, 10), NULL);
    CHECK(carrying(APPLE) != NULL);
    if (carrying(APPLE))
        useupall(carrying(APPLE));
}

/* the commands that ask for a direction have it waiting for them */
static void test_direction_is_queued(void)
{
    vh_event *ev;

    CHECK(vgame_level(level_walls));
    forget_queued();
    vgame_hero(35, 7);

    CHECK_INT(vh_perform_map_action(V_ACTION_OPEN_DOOR, at(36, 7)), 'o');
    ev = vh_eventstack_get();
    CHECK(ev != NULL);
    if (ev) {
        CHECK_INT(ev->num, 'l');
        CHECK_INT(ev->rtype, V_RESPOND_CHARACTER);
    }
    CHECK_PTR(vh_eventstack_get(), NULL);

    CHECK_INT(vh_perform_map_action(V_ACTION_CLOSE_DOOR, at(36, 7)), 'c');
    ev = vh_eventstack_get();
    CHECK(ev != NULL);
    if (ev)
        CHECK_INT(ev->num, 'l');

    CHECK_INT(vh_perform_map_action(V_ACTION_KICK, at(35, 8)), CTRL('d'));
    ev = vh_eventstack_get();
    CHECK(ev != NULL);
    if (ev)
        CHECK_INT(ev->num, 'j');

    CHECK_INT(vh_perform_map_action(V_ACTION_CHAT, at(34, 6)), META('c'));
    ev = vh_eventstack_get();
    CHECK(ev != NULL);
    if (ev) {
        CHECK_INT(ev->num, 'y');
        CHECK_INT(ev->rtype, V_RESPOND_CHARACTER);
    }

    CHECK_INT(vh_perform_map_action(V_ACTION_FIGHT, at(34, 7)), 'F');
    ev = vh_eventstack_get();
    CHECK(ev != NULL);
    if (ev) {
        CHECK_INT(ev->num, 'h');
        CHECK_INT(ev->rtype, V_RESPOND_POSKEY);
    }
}

/* the key and the direction that a click on a door gives open it */
static void test_open_door_opens_it(void)
{
    vh_event *ev;
    int key, dir = 0, i;

    CHECK(vgame_level(level_walls));
    forget_queued();
    vgame_hero(35, 7);
    CHECK((levl[36][7].doormask & D_CLOSED) != 0);

    /* a door can resist; try a few times */
    for (i = 0; i < 30 && !(levl[36][7].doormask & D_ISOPEN); i++) {
        key = vh_perform_map_action(vh_get_map_action(at(36, 7)), at(36, 7));
        ev = vh_eventstack_get();
        if (ev)
            dir = ev->num;
        cmdq_add_key(CQ_CANNED, (char) key);
        cmdq_add_key(CQ_CANNED, (char) dir);
        vgame_step();
        forget_queued();
    }
    CHECK((levl[36][7].doormask & D_ISOPEN) != 0);
    CHECK_INT(u.ux, 35);
}

static void test_whats_this(void)
{
    vh_event *ev;

    CHECK(vgame_level(level_things));
    forget_queued();

    /* the quick look, and the square it will ask for */
    CHECK_INT(vh_perform_map_action(V_ACTION_WHATS_THIS, at(42, 8)), ';');
    ev = vh_eventstack_get();
    CHECK(ev != NULL);
    if (ev) {
        CHECK_INT(ev->x, 42);
        CHECK_INT(ev->y, 8);
        CHECK_INT(ev->num, 0);
        CHECK_INT(ev->rtype, V_RESPOND_POSKEY);
    }
    CHECK_PTR(vh_eventstack_get(), NULL);
    CHECK_PTR(cmdq_peek(CQ_CANNED), NULL);
}

static void test_name_monster(void)
{
    struct _cmd_queue *queued;
    vh_event *ev;

    CHECK(vgame_level(level_things));
    forget_queued();

    CHECK_INT(vh_perform_map_action(V_ACTION_NAMEMON, at(42, 8)), CMD_REDRAW);

    /* the naming command, then its menu choice 'm' for a monster */
    queued = cmdq_peek(CQ_CANNED);
    CHECK(queued != NULL);
    if (queued) {
        CHECK_INT(queued->typ, CMDQ_EXTCMD);
        CHECK(queued->ec_entry != NULL && queued->ec_entry->ef_funct == docallcmd);
        CHECK(queued->next != NULL);
        if (queued->next) {
            CHECK_INT(queued->next->typ, CMDQ_KEY);
            CHECK_INT(queued->next->key, 'm');
            CHECK_PTR(queued->next->next, NULL);
        }
    }

    /* and the square it will then ask for */
    ev = vh_eventstack_get();
    CHECK(ev != NULL);
    if (ev) {
        CHECK_INT(ev->x, 42);
        CHECK_INT(ev->y, 8);
        CHECK_INT(ev->rtype, V_RESPOND_POSKEY);
    }

    forget_queued();
}

int main(int argc, char **argv)
{
    vgame_start(argc, argv);

    RUN(test_monster_tiles);
    RUN(test_object_tiles);
    RUN(test_unidentified_object_tile);
    RUN(test_furniture_tiles);
    RUN(test_trap_tiles);
    RUN(test_door_tiles);
    RUN(test_unseen_squares);

    RUN(test_draw_level_sets_walls);

    RUN(test_action_by_distance);
    RUN(test_action_next_to_things);
    RUN(test_action_on_own_square);
    RUN(test_action_doors);
    RUN(test_cursor);

    RUN(test_plain_keys);
    RUN(test_step_goes_to_clicked_square);
    RUN(test_travel_gets_there);
    RUN(test_travel_does_not_push_boulders);
    RUN(test_step_pushes_boulder);
    RUN(test_pick_up);
    RUN(test_direction_is_queued);
    RUN(test_open_door_opens_it);
    RUN(test_whats_this);
    RUN(test_name_monster);

    return vgame_end(vtest_done());
}
