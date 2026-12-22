/* Unit tests for vh_maplogic.c: what belongs on a map square, and which
 * part of the screen a change to it touches */

#include <string.h>

#include "vtest.h"
#include "vh_maplogic.h"

/* tile numbers for the tests; the real ones come from the game's tables */
enum {
    T_NONE = -1000,
    T_UNMAPPED = 1,
    T_FLOOR_UNSEEN,
    T_ROOM,
    T_CORRIDOR,
    T_CLOUD,
    T_HERO_UNSEEN,
    T_INVISIBLE,
    T_BRIDGE_WEST,
    T_BRIDGE_NORTH,

    T_NEWT = 100,
    T_DOG,
    T_WARNING,
    T_APPLE,
    T_DAGGER,
    T_BEARTRAP,
    T_FOUNTAIN,
    T_DOOR,
    T_BEAM,
    T_BOOM,
    T_FLASH,
    T_WATER,
    T_WALL
};

#define ATTR_PET 0x10u

static const vh_square_tiles tiles = {
    T_NONE, T_UNMAPPED, T_FLOOR_UNSEEN, T_ROOM, T_CORRIDOR, T_CLOUD,
    T_HERO_UNSEEN, T_INVISIBLE, T_BRIDGE_WEST, T_BRIDGE_NORTH
};

/* a square nothing is known about */
static vh_square blank(void)
{
    vh_square sq;

    sq.back = T_UNMAPPED;
    sq.furniture = sq.trap = sq.obj = sq.mon = sq.effect = T_NONE;
    sq.dark = VH_SQUARE_DARK;
    sq.attr = 0;
    return sq;
}

/* a lit room floor in view with nothing on it, the glyph being the floor */
static vh_square_facts floor_in_view(void)
{
    vh_square_facts f;

    memset(&f, 0, sizeof f);
    f.visible = 1;
    f.kind = VH_GLYPH_OTHER;
    f.cmap_class = VH_CMAP_OTHER;
    f.has_cmap = 1;
    f.cmap_tile = T_ROOM;
    f.back_tile = T_ROOM;
    f.glyph_is_back = 1;
    f.explosion_tile = f.mon_tile = T_NONE;
    f.floor_obj_tile = f.glyph_obj_tile = f.seen_trap_tile = T_NONE;
    f.is_room = 1;
    f.seen = 1;
    f.waslit = 1;
    f.bridge_under_tile = T_NONE;
    return f;
}

/* the same square when the hero has left the room */
static vh_square_facts floor_remembered(void)
{
    vh_square_facts f = floor_in_view();

    f.visible = 0;
    return f;
}

static vh_square_change decide(const vh_square_facts *f, const vh_square *old)
{
    vh_square_change c;

    memset(&c, 0x55, sizeof c);
    vh_square_decide(f, &tiles, old, &c);
    return c;
}

#define CHECK_SQUARE(sq, b, fu, t, o, m, e) \
    do { \
        CHECK_INT((sq).back, b); \
        CHECK_INT((sq).furniture, fu); \
        CHECK_INT((sq).trap, t); \
        CHECK_INT((sq).obj, o); \
        CHECK_INT((sq).mon, m); \
        CHECK_INT((sq).effect, e); \
    } while (0)


static void test_floor_in_view(void)
{
    vh_square old = blank();
    vh_square_facts f = floor_in_view();
    vh_square_change c = decide(&f, &old);

    CHECK_SQUARE(c.sq, T_ROOM, T_NONE, T_NONE, T_NONE, T_NONE, T_NONE);
    CHECK_INT(c.sq.dark, VH_SQUARE_LIT);
    /* it was dark before: redraw even where no tile changed */
    CHECK_INT(c.force, 1);
    CHECK_INT(c.set_west, 0);
    CHECK_INT(c.set_north, 0);

    /* shown again, nothing changes and nothing is forced */
    old = c.sq;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_NONE, T_NONE, T_NONE, T_NONE, T_NONE);
    CHECK_INT(c.force, 0);
}


/* a monster is taken from the glyph; what lies under it is looked up */
static void test_monster_on_things(void)
{
    vh_square old = blank();
    vh_square_facts f = floor_in_view();
    vh_square_change c;

    f.kind = VH_GLYPH_MONSTER;
    f.has_cmap = 0;
    f.cmap_class = VH_CMAP_NONE;
    f.glyph_is_back = 0;
    f.mon_tile = T_DOG;
    f.attr = ATTR_PET;
    f.floor_obj_tile = T_APPLE;
    f.seen_trap_tile = T_BEARTRAP;

    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_NONE, T_BEARTRAP, T_APPLE, T_DOG, T_NONE);
    CHECK_INT(c.sq.attr, ATTR_PET);

    /* the monster leaves: the glyph is the apple now */
    old = c.sq;
    f.kind = VH_GLYPH_OBJECT;
    f.mon_tile = T_NONE;
    f.attr = 0;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_NONE, T_BEARTRAP, T_APPLE, T_NONE, T_NONE);
}


static void test_monster_kinds_in_view(void)
{
    vh_square old = blank();
    vh_square_facts f = floor_in_view();
    vh_square_change c;

    f.kind = VH_GLYPH_INVISIBLE;
    f.attr = 3;
    c = decide(&f, &old);
    CHECK_INT(c.sq.mon, T_INVISIBLE);
    CHECK_INT(c.sq.attr, 3);

    f.kind = VH_GLYPH_WARNING;
    f.mon_tile = T_WARNING;
    f.attr = 0;
    c = decide(&f, &old);
    CHECK_INT(c.sq.mon, T_WARNING);

    /* a hero who cannot see herself is drawn all the same, and what the
     * glyph shows instead of her (the apple she stands on) is no monster */
    old.attr = ATTR_PET;
    f.kind = VH_GLYPH_OBJECT;
    f.floor_obj_tile = T_APPLE;
    f.hero_unseen = 1;
    c = decide(&f, &old);
    CHECK_INT(c.sq.mon, T_HERO_UNSEEN);
    CHECK_INT(c.sq.obj, T_APPLE);
    CHECK_INT(c.sq.attr, 0);
}


/* a thrown or kicked object is only in the glyph; one that lies there wins */
static void test_objects_in_view(void)
{
    vh_square old = blank();
    vh_square_facts f = floor_in_view();
    vh_square_change c;

    f.kind = VH_GLYPH_OBJECT;
    f.glyph_obj_tile = T_DAGGER;
    c = decide(&f, &old);
    CHECK_INT(c.sq.obj, T_DAGGER);

    f.floor_obj_tile = T_APPLE;
    c = decide(&f, &old);
    CHECK_INT(c.sq.obj, T_APPLE);

    /* gone again */
    old = c.sq;
    f = floor_in_view();
    c = decide(&f, &old);
    CHECK_INT(c.sq.obj, T_NONE);
}


static void test_furniture_in_view(void)
{
    vh_square old = blank();
    vh_square_facts f = floor_in_view();
    vh_square_change c;

    /* a fountain: on room floor, whatever the glyph on top of it is */
    f.is_room = 0;
    f.is_furniture = 1;
    f.back_tile = T_FOUNTAIN;
    f.kind = VH_GLYPH_MONSTER;
    f.cmap_class = VH_CMAP_NONE;
    f.has_cmap = 0;
    f.mon_tile = T_NEWT;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_FOUNTAIN, T_NONE, T_NONE, T_NEWT, T_NONE);

    /* a door: on corridor floor */
    f = floor_in_view();
    f.is_room = 0;
    f.is_tall = 1;
    f.back_tile = T_DOOR;
    f.cmap_tile = T_DOOR;
    f.cmap_class = VH_CMAP_DOORWAY;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_CORRIDOR, T_DOOR, T_NONE, T_NONE, T_NONE, T_NONE);

    /* a mimic that pretends to be a fountain or a door, on plain floor */
    f = floor_in_view();
    f.glyph_is_back = 0;
    f.cmap_class = VH_CMAP_ROOM_FEATURE;
    f.cmap_tile = T_FOUNTAIN;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_FOUNTAIN, T_NONE, T_NONE, T_NONE, T_NONE);

    f.cmap_class = VH_CMAP_DOORWAY;
    f.cmap_tile = T_DOOR;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_CORRIDOR, T_DOOR, T_NONE, T_NONE, T_NONE, T_NONE);

    /* and the furniture goes when the mimic is found out */
    old = c.sq;
    f = floor_in_view();
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_NONE, T_NONE, T_NONE, T_NONE, T_NONE);
}


/* beams and the like lie on top, do not remove the monster under them,
 * and are gone the next time the square is shown */
static void test_effects(void)
{
    vh_square old = blank();
    vh_square_facts f = floor_in_view();
    vh_square_change c;

    old.back = T_ROOM;
    old.dark = VH_SQUARE_LIT;
    old.mon = T_NEWT;

    f.glyph_is_back = 0;
    f.kind = VH_GLYPH_ZAP;
    f.cmap_tile = T_BEAM;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_NONE, T_NONE, T_NONE, T_NEWT, T_BEAM);

    f.kind = VH_GLYPH_EXPLOSION;
    f.explosion_tile = T_BOOM;
    c = decide(&f, &old);
    CHECK_INT(c.sq.effect, T_BOOM);
    CHECK_INT(c.sq.mon, T_NEWT);

    f.kind = VH_GLYPH_OTHER;
    f.cmap_class = VH_CMAP_EFFECT;
    f.cmap_tile = T_FLASH;
    c = decide(&f, &old);
    CHECK_INT(c.sq.effect, T_FLASH);

    f.cmap_class = VH_CMAP_POISONCLOUD;
    c = decide(&f, &old);
    CHECK_INT(c.sq.effect, T_CLOUD);

    /* a cloud over a floor is an effect; the cloud of the Plane of Air,
     * which is what is really there, is the floor itself */
    f.cmap_class = VH_CMAP_CLOUD;
    c = decide(&f, &old);
    CHECK_INT(c.sq.effect, T_CLOUD);
    f.glyph_is_back = 1;
    c = decide(&f, &old);
    CHECK_INT(c.sq.effect, T_NONE);

    /* the beam has passed: the glyph is the newt again, then the floor */
    old = c.sq;
    old.effect = T_BEAM;
    f = floor_in_view();
    f.kind = VH_GLYPH_MONSTER;
    f.mon_tile = T_NEWT;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_NONE, T_NONE, T_NONE, T_NEWT, T_NONE);

    old = c.sq;
    f = floor_in_view();
    c = decide(&f, &old);
    CHECK_INT(c.sq.mon, T_NONE);

    /* blinded by the flash: the beam must not stay on the screen */
    old.effect = T_BEAM;
    f = floor_remembered();
    c = decide(&f, &old);
    CHECK_INT(c.sq.effect, T_NONE);
}


/* leaving a room: the floor is remembered, and what stood on it that the
 * glyph no longer shows stays as it was */
static void test_remembered(void)
{
    vh_square old = blank();
    vh_square_facts f = floor_remembered();
    vh_square_change c;

    old.back = T_ROOM;
    old.dark = VH_SQUARE_LIT;
    old.mon = T_NEWT;

    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_NONE, T_NONE, T_NONE, T_NONE, T_NONE);
    CHECK_INT(c.sq.dark, VH_SQUARE_REMEMBERED);
    CHECK_INT(c.force, 1);

    /* an unlit room is drawn dark */
    f.waslit = 0;
    c = decide(&f, &old);
    CHECK_INT(c.sq.back, T_ROOM);
    CHECK_INT(c.sq.dark, VH_SQUARE_DARK);

    /* a remembered object: the floor under it stays */
    f = floor_remembered();
    f.kind = VH_GLYPH_OBJECT;
    f.has_cmap = 0;
    f.cmap_class = VH_CMAP_NONE;
    f.glyph_obj_tile = T_APPLE;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_NONE, T_NONE, T_APPLE, T_NONE, T_NONE);

    /* and when the game shows the floor again, the object is gone */
    old = c.sq;
    f = floor_remembered();
    c = decide(&f, &old);
    CHECK_INT(c.sq.obj, T_NONE);

    /* remembered furniture */
    f = floor_remembered();
    f.is_room = 0;
    f.is_furniture = 1;
    f.cmap_class = VH_CMAP_ROOM_FEATURE;
    f.cmap_tile = T_FOUNTAIN;
    f.back_tile = T_FOUNTAIN;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_FOUNTAIN, T_NONE, T_NONE, T_NONE, T_NONE);

    /* a door */
    f = floor_remembered();
    f.is_room = 0;
    f.is_tall = 1;
    f.cmap_class = VH_CMAP_DOORWAY;
    f.cmap_tile = T_DOOR;
    f.back_tile = T_DOOR;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_CORRIDOR, T_DOOR, T_NONE, T_NONE, T_NONE, T_NONE);

    /* furniture in a dark room, which the game shows as stone, is not
     * drawn; a wall is just its tile */
    f = floor_remembered();
    f.is_room = 0;
    f.is_furniture = 1;
    f.cmap_class = VH_CMAP_STONE;
    f.cmap_tile = T_UNMAPPED;
    f.back_tile = T_FOUNTAIN;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_UNMAPPED, T_NONE, T_NONE, T_NONE, T_NONE, T_NONE);

    f = floor_remembered();
    f.is_room = 0;
    f.cmap_tile = T_WALL;
    f.back_tile = T_WALL;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_WALL, T_NONE, T_NONE, T_NONE, T_NONE, T_NONE);
}


/* things shown where the hero has explored nothing */
static void test_unexplored(void)
{
    vh_square old = blank();
    vh_square_facts f = floor_remembered();
    vh_square_change c;

    /* a monster seen by telepathy stands on some floor */
    f.seen = 0;
    f.kind = VH_GLYPH_MONSTER;
    f.has_cmap = 0;
    f.cmap_class = VH_CMAP_NONE;
    f.mon_tile = T_NEWT;
    f.attr = 5;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_FLOOR_UNSEEN, T_NONE, T_NONE, T_NONE, T_NEWT, T_NONE);
    CHECK_INT(c.sq.attr, 5);
    CHECK_INT(c.sq.dark, VH_SQUARE_REMEMBERED);

    /* unless it is in solid stone: a xorn */
    f.is_room = 0;
    f.is_stone = 1;
    c = decide(&f, &old);
    CHECK_INT(c.sq.back, T_UNMAPPED);
    CHECK_INT(c.sq.mon, T_NEWT);

    /* the same for a warning and for a detected object */
    f = floor_remembered();
    f.seen = 0;
    f.kind = VH_GLYPH_WARNING;
    f.mon_tile = T_WARNING;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_FLOOR_UNSEEN, T_NONE, T_NONE, T_NONE, T_WARNING, T_NONE);

    f.kind = VH_GLYPH_OBJECT;
    f.mon_tile = T_NONE;
    f.glyph_obj_tile = T_DAGGER;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_FLOOR_UNSEEN, T_NONE, T_NONE, T_DAGGER, T_NONE, T_NONE);

    /* an invisible monster's mark says nothing about the floor */
    f.kind = VH_GLYPH_INVISIBLE;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_UNMAPPED, T_NONE, T_NONE, T_NONE, T_INVISIBLE, T_NONE);

    /* a trap */
    f.kind = VH_GLYPH_TRAP;
    f.cmap_tile = T_BEARTRAP;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_FLOOR_UNSEEN, T_NONE, T_BEARTRAP, T_NONE, T_NONE, T_NONE);
}


/* a restored game shows objects on squares whose floor the hero knows */
static void test_restore(void)
{
    vh_square old = blank();
    vh_square_facts f = floor_remembered();
    vh_square_change c;

    f.kind = VH_GLYPH_OBJECT;
    f.has_cmap = 0;
    f.cmap_class = VH_CMAP_NONE;
    f.glyph_obj_tile = T_APPLE;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_NONE, T_NONE, T_APPLE, T_NONE, T_NONE);
    CHECK_INT(c.sq.dark, VH_SQUARE_REMEMBERED);

    /* in an unlit room */
    f.waslit = 0;
    c = decide(&f, &old);
    CHECK_INT(c.sq.back, T_ROOM);
    CHECK_INT(c.sq.dark, VH_SQUARE_DARK);

    /* on a fountain, in a doorway */
    f = floor_remembered();
    f.kind = VH_GLYPH_OBJECT;
    f.glyph_obj_tile = T_APPLE;
    f.is_room = 0;
    f.is_furniture = 1;
    f.back_tile = T_FOUNTAIN;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_FOUNTAIN, T_NONE, T_APPLE, T_NONE, T_NONE);

    f.is_furniture = 0;
    f.is_tall = 1;
    f.back_tile = T_DOOR;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_CORRIDOR, T_DOOR, T_NONE, T_APPLE, T_NONE, T_NONE);

    /* room floor seen once that the game shows as stone: dark floor */
    f = floor_remembered();
    f.cmap_class = VH_CMAP_STONE;
    f.cmap_tile = T_UNMAPPED;
    c = decide(&f, &old);
    CHECK_INT(c.sq.back, T_ROOM);
    CHECK_INT(c.sq.dark, VH_SQUARE_DARK);
}


static void test_drawbridge(void)
{
    vh_square old = blank();
    vh_square_facts f = floor_in_view();
    vh_square_change c;

    f.is_room = 0;
    f.is_tall = 1;
    f.back_tile = T_DOOR;
    f.cmap_tile = T_DOOR;
    f.cmap_class = VH_CMAP_DOORWAY;

    f.bridge_west = 1;
    f.bridge_under_known = 1;
    f.bridge_under_tile = T_WATER;
    c = decide(&f, &old);
    CHECK_INT(c.sq.furniture, T_BRIDGE_WEST);
    CHECK_INT(c.sq.back, T_CORRIDOR);
    CHECK_INT(c.set_west, 1);
    CHECK_INT(c.set_north, 0);
    CHECK_INT(c.under_tile, T_WATER);

    f.bridge_west = 0;
    f.bridge_north = 1;
    c = decide(&f, &old);
    CHECK_INT(c.sq.furniture, T_BRIDGE_NORTH);
    CHECK_INT(c.set_west, 0);
    CHECK_INT(c.set_north, 1);
    CHECK_INT(c.under_tile, T_WATER);

    /* what is under it is not known: the bridge is drawn, the square it
     * spans is left alone */
    f.bridge_under_known = 0;
    c = decide(&f, &old);
    CHECK_INT(c.sq.furniture, T_BRIDGE_NORTH);
    CHECK_INT(c.set_north, 0);

    /* the same out of view */
    f.visible = 0;
    f.bridge_under_known = 1;
    c = decide(&f, &old);
    CHECK_INT(c.sq.furniture, T_BRIDGE_NORTH);
    CHECK_INT(c.set_north, 1);
}


#define SCREEN_W 1200
#define SCREEN_H 860

static void test_dirty_rect_tiles(void)
{
    vh_tile_box small = { 1, -20, -30, 40, 35 };   /* -20..20, -30..5 */
    vh_tile_box tall = { 1, -40, -90, 70, 95 };    /* -40..30, -90..5 */
    vh_tile_box none = { 0, 0, 0, 0, 0 };
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;

    /* a tile appears */
    CHECK_INT(vh_square_dirty_rect(VH_LAYER_OTHER, 600, 400, SCREEN_W, SCREEN_H,
                                   &none, &small, &x0, &y0, &x1, &y1), 1);
    CHECK_INT(x0, 580); CHECK_INT(y0, 370); CHECK_INT(x1, 620); CHECK_INT(y1, 405);

    /* a tile goes away: what it covered has to be redrawn */
    CHECK_INT(vh_square_dirty_rect(VH_LAYER_OTHER, 600, 400, SCREEN_W, SCREEN_H,
                                   &tall, &none, &x0, &y0, &x1, &y1), 1);
    CHECK_INT(x0, 560); CHECK_INT(y0, 310); CHECK_INT(x1, 630); CHECK_INT(y1, 405);

    /* one tile replaces another: both */
    CHECK_INT(vh_square_dirty_rect(VH_LAYER_OTHER, 600, 400, SCREEN_W, SCREEN_H,
                                   &tall, &small, &x0, &y0, &x1, &y1), 1);
    CHECK_INT(x0, 560); CHECK_INT(y0, 310); CHECK_INT(x1, 630); CHECK_INT(y1, 405);

    /* nothing to nothing: the square's own point */
    CHECK_INT(vh_square_dirty_rect(VH_LAYER_OTHER, 600, 400, SCREEN_W, SCREEN_H,
                                   &none, NULL, &x0, &y0, &x1, &y1), 1);
    CHECK_INT(x0, 600); CHECK_INT(y0, 400); CHECK_INT(x1, 600); CHECK_INT(y1, 400);

    /* a monster: room for the heart above a pet */
    CHECK_INT(vh_square_dirty_rect(VH_LAYER_MON, 600, 400, SCREEN_W, SCREEN_H,
                                   &none, &small, &x0, &y0, &x1, &y1), 1);
    CHECK_INT(x0, 580); CHECK_INT(y0, 360); CHECK_INT(x1, 620); CHECK_INT(y1, 405);
}


static void test_dirty_rect_back(void)
{
    vh_tile_box tall = { 1, -40, -90, 70, 95 };
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;

    /* a floor: its diamond and the height of a wall, whatever the tiles */
    CHECK_INT(vh_square_dirty_rect(VH_LAYER_BACK, 600, 400, SCREEN_W, SCREEN_H,
                                   &tall, NULL, &x0, &y0, &x1, &y1), 1);
    CHECK_INT(x0, 544); CHECK_INT(y0, 300); CHECK_INT(x1, 656); CHECK_INT(y1, 422);
}


static void test_dirty_rect_off_screen(void)
{
    vh_tile_box small = { 1, -20, -30, 40, 35 };
    int x0 = 7, y0 = 7, x1 = 7, y1 = 7;

    /* just outside the screen still counts: a tall tile reaches in */
    CHECK_INT(vh_square_dirty_rect(VH_LAYER_OTHER, -VH_CLIPMARGIN, 400, SCREEN_W, SCREEN_H,
                                   NULL, &small, &x0, &y0, &x1, &y1), 1);
    CHECK_INT(x0, -VH_CLIPMARGIN - 20);
    CHECK_INT(vh_square_dirty_rect(VH_LAYER_OTHER, SCREEN_W + VH_CLIPMARGIN, SCREEN_H + VH_CLIPMARGIN,
                                   SCREEN_W, SCREEN_H, NULL, &small, &x0, &y0, &x1, &y1), 1);

    /* further out does not, and the rectangle is left alone */
    x0 = y0 = x1 = y1 = 7;
    CHECK_INT(vh_square_dirty_rect(VH_LAYER_OTHER, -VH_CLIPMARGIN - 1, 400, SCREEN_W, SCREEN_H,
                                   NULL, &small, &x0, &y0, &x1, &y1), 0);
    CHECK_INT(vh_square_dirty_rect(VH_LAYER_OTHER, 600, -VH_CLIPMARGIN - 1, SCREEN_W, SCREEN_H,
                                   NULL, &small, &x0, &y0, &x1, &y1), 0);
    CHECK_INT(vh_square_dirty_rect(VH_LAYER_BACK, SCREEN_W + VH_CLIPMARGIN + 1, 400, SCREEN_W, SCREEN_H,
                                   NULL, &small, &x0, &y0, &x1, &y1), 0);
    CHECK_INT(vh_square_dirty_rect(VH_LAYER_MON, 600, SCREEN_H + VH_CLIPMARGIN + 1, SCREEN_W, SCREEN_H,
                                   NULL, &small, &x0, &y0, &x1, &y1), 0);
    CHECK_INT(x0, 7); CHECK_INT(y0, 7); CHECK_INT(x1, 7); CHECK_INT(y1, 7);
}


int main(void)
{
    RUN(test_floor_in_view);
    RUN(test_monster_on_things);
    RUN(test_monster_kinds_in_view);
    RUN(test_objects_in_view);
    RUN(test_furniture_in_view);
    RUN(test_effects);
    RUN(test_remembered);
    RUN(test_unexplored);
    RUN(test_restore);
    RUN(test_drawbridge);
    RUN(test_dirty_rect_tiles);
    RUN(test_dirty_rect_back);
    RUN(test_dirty_rect_off_screen);

    return vtest_done();
}
