/* Unit tests for vh_maplogic.c: what belongs on a map square, and which
 * part of the screen a change to it touches */

#include <stdlib.h>
#include <string.h>

#include "vtest.h"
#include "vh_maplogic.h"
#include "vh_util.h"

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
    T_HERO,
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
    f.explosion_tile = f.mon_tile = f.hero_tile = T_NONE;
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


/* For a square in a cloud of gas the game shows the cloud and not who
 * stands in it, the hero included: she vanished after killing a fog
 * cloud from inside, which leaves her in its vapour.  She is drawn in
 * the cloud. */
static void test_hero_in_cloud(void)
{
    vh_square old = blank();
    vh_square_facts f = floor_in_view();
    vh_square_change c;

    /* she was carried here inside the fog cloud: the monster layer still
     * has nothing, or the fog cloud */
    old.back = T_ROOM;
    old.attr = ATTR_PET;

    /* harmless vapour */
    f.glyph_is_back = 0;
    f.cmap_class = VH_CMAP_CLOUD;
    f.hero_tile = T_HERO;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_NONE, T_NONE, T_NONE, T_HERO, T_CLOUD);
    CHECK_INT(c.sq.attr, 0);

    old.mon = T_NEWT;
    c = decide(&f, &old);
    CHECK_INT(c.sq.mon, T_HERO);

    /* poison gas */
    f.cmap_class = VH_CMAP_POISONCLOUD;
    c = decide(&f, &old);
    CHECK_SQUARE(c.sq, T_ROOM, T_NONE, T_NONE, T_NONE, T_HERO, T_CLOUD);

    /* a cloud square she does not stand on: whoever was drawn there is
     * hidden by vapour, and stays under poison gas as before */
    f.hero_tile = T_NONE;
    c = decide(&f, &old);
    CHECK_INT(c.sq.mon, T_NEWT);
    f.cmap_class = VH_CMAP_CLOUD;
    c = decide(&f, &old);
    CHECK_INT(c.sq.mon, T_NONE);
    CHECK_INT(c.sq.effect, T_CLOUD);

    /* on the Plane of Air the cloud is the ground, not something she is in;
     * the game shows her own glyph there and this is not asked */
    f = floor_in_view();
    f.cmap_class = VH_CMAP_CLOUD;
    f.hero_tile = T_HERO;
    c = decide(&f, &old);
    CHECK_INT(c.sq.effect, T_NONE);
    CHECK_INT(c.sq.mon, T_NONE);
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


/*
 * Drawing the level
 */

#define MW 12
#define MH 9

/* tiles of the test styles: style * 100 + piece, so that a check says
 * which style and which piece it got */
#define WALL_TILE(style, side) (1000 + (style) * 10 + (side))   /* side: 0 w, 1 n, 2 e, 3 s */
#define EDGE_TILE(i) (2000 + (i))
#define FLOOR_TILE(style, piece) (3000 + (style) * 100 + (piece))

enum { T_OFF_MAP = 50, T_HIGHLIGHT };

static struct walls wallstyles[V_WALL_STYLE_MAX];
static struct fedges edgestyles[V_FLOOR_EDGE_MAX];
static struct fstyles floortable[V_FLOOR_STYLE_MAX];
static int floorpieces[V_FLOOR_STYLE_MAX][16];

static vh_mapview map;
static vh_level_info info;
static vh_level_tiles ltiles;

/* a level of ordinary rooms where nothing is known yet */
static void fresh_level(void)
{
    int x, y, i, j;

    for (i = 0; i < V_WALL_STYLE_MAX; i++)
    {
        wallstyles[i].west = WALL_TILE(i, 0);
        wallstyles[i].north = WALL_TILE(i, 1);
        wallstyles[i].east = WALL_TILE(i, 2);
        wallstyles[i].south = WALL_TILE(i, 3);
    }
    for (i = 0; i < 12; i++)
        edgestyles[0].dir[i] = EDGE_TILE(i);
    for (i = 0; i < V_FLOOR_STYLE_MAX; i++)
    {
        /* patterns of 2 by 2, carpets and murals of 3 by 2 */
        floortable[i].x = 2;
        floortable[i].y = 2;
        floortable[i].array = floorpieces[i];
        for (j = 0; j < 16; j++)
            floorpieces[i][j] = FLOOR_TILE(i, j);
    }
    floortable[V_FLOOR_CARPET].x = 3;

    vh_mapview_alloc(&map, MW, MH);
    vh_mapview_reset(&map, T_UNMAPPED, 0);
    /* lit, unless a test says otherwise */
    for (y = 0; y < MH; y++)
        for (x = 0; x < MW; x++)
            map.dark[y][x] = VH_SQUARE_LIT;

    info.rogue = 0;
    info.mines = 0;
    info.nroom = 6;
    info.dlevel = 3;

    ltiles.walls = wallstyles;
    ltiles.edges = edgestyles;
    ltiles.floors = floortable;
    ltiles.unmapped = T_UNMAPPED;
    ltiles.floor_unseen = T_FLOOR_UNSEEN;
    ltiles.off_map = T_OFF_MAP;
    ltiles.highlight = T_HIGHLIGHT;
}

static void done_level(void)
{
    vh_mapview_free(&map);
}

/* fill a rectangle of the back layer, and of the room numbers if room is not -1 */
static void fill(int x0, int y0, int x1, int y1, int back, int room)
{
    int x, y;

    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++)
        {
            map.back[y][x] = back;
            if (room >= 0)
                map.room[y][x] = room;
        }
}


static void test_room_index(void)
{
    fresh_level();
    map.room[4][5] = 2;

    CHECK_INT(vh_room_index(&info, &map, 5, 4), 2);
    /* outside the rooms: a number that is the same all over the level */
    CHECK_INT(vh_room_index(&info, &map, 6, 4), 3 + 6);

    /* the Mines are one big cave, whatever "rooms" the level has */
    info.mines = 1;
    CHECK_INT(vh_room_index(&info, &map, 5, 4), 3 + 6);

    /* a maze */
    info.mines = 0;
    info.nroom = 0;
    CHECK_INT(vh_room_index(&info, &map, 5, 4), 3);
    done_level();
}


static void test_wall_style(void)
{
    int room;
    static const int by_room[4] = { V_WALL_STUCCO, V_WALL_BRICK, V_WALL_VINE_COVERED, V_WALL_MARBLE };

    fresh_level();

    /* corridors and caves */
    CHECK_INT(vh_wall_style(&info, &ltiles, &map, V_TILE_FLOOR_ROUGH, 4, 4, 5, 4), V_WALL_ROUGH);
    CHECK_INT(vh_wall_style(&info, &ltiles, &map, V_TILE_FLOOR_ROUGH_LIT, 4, 4, 5, 4), V_WALL_ROUGH);

    /* a room's walls go by the room, so that each room has one look; a
     * floor that is known to be there but not seen counts as room floor */
    for (room = 4; room < 8; room++)
    {
        map.room[4][5] = room;
        /* wall at 0,0: the plain brick of the brick rooms */
        CHECK_INT(vh_wall_style(&info, &ltiles, &map, V_TILE_FLOOR_COBBLESTONE, 0, 0, 5, 4),
                  by_room[room % 4]);
        CHECK_INT(vh_wall_style(&info, &ltiles, &map, T_FLOOR_UNSEEN, 0, 0, 5, 4),
                  by_room[room % 4]);
    }

    /* brick walls vary with the place of the wall: banners, paintings, ... */
    map.room[4][5] = 1;
    CHECK_INT(vh_wall_style(&info, &ltiles, &map, V_TILE_FLOOR_COBBLESTONE, 1, 0, 5, 4), V_WALL_BRICK_BANNER);
    CHECK_INT(vh_wall_style(&info, &ltiles, &map, V_TILE_FLOOR_COBBLESTONE, 0, 2, 5, 4), V_WALL_BRICK_PAINTING);
    CHECK_INT(vh_wall_style(&info, &ltiles, &map, V_TILE_FLOOR_COBBLESTONE, 1, 1, 5, 4), V_WALL_BRICK_POCKET);
    CHECK_INT(vh_wall_style(&info, &ltiles, &map, V_TILE_FLOOR_COBBLESTONE, 4, 0, 5, 4), V_WALL_BRICK_PILLAR);
    CHECK_INT(vh_wall_style(&info, &ltiles, &map, V_TILE_FLOOR_COBBLESTONE, 2, 1, 5, 4), V_WALL_BRICK);

    /* water, lava, anything else */
    CHECK_INT(vh_wall_style(&info, &ltiles, &map, V_TILE_FLOOR_WATER, 4, 4, 5, 4), V_WALL_BRICK);
    CHECK_INT(vh_wall_style(&info, &ltiles, &map, T_WATER, 4, 4, 5, 4), V_WALL_BRICK);

    /* the Rogue level has one look */
    info.rogue = 1;
    CHECK_INT(vh_wall_style(&info, &ltiles, &map, V_TILE_FLOOR_COBBLESTONE, 4, 4, 5, 4), V_WALL_LIGHT);
    CHECK_INT(vh_wall_style(&info, &ltiles, &map, V_TILE_FLOOR_ROUGH, 4, 4, 5, 4), V_WALL_LIGHT);
    done_level();
}


static void test_floor_style(void)
{
    int room;
    static const int by_room[4] = { V_FLOOR_CERAMIC, V_FLOOR_COBBLESTONE, V_FLOOR_MOSS_COVERED, V_FLOOR_MARBLE };

    fresh_level();

    for (room = 4; room < 8; room++)
    {
        map.room[4][5] = room;
        CHECK_INT(vh_floor_style(&info, &map, V_TILE_FLOOR_COBBLESTONE, 5, 4), by_room[room % 4]);
    }

    CHECK_INT(vh_floor_style(&info, &map, V_TILE_FLOOR_ROUGH, 5, 4), V_FLOOR_ROUGH);
    CHECK_INT(vh_floor_style(&info, &map, V_TILE_FLOOR_ROUGH_LIT, 5, 4), V_FLOOR_ROUGH_LIT);
    CHECK_INT(vh_floor_style(&info, &map, V_TILE_FLOOR_WATER, 5, 4), V_FLOOR_WATER);
    CHECK_INT(vh_floor_style(&info, &map, V_TILE_FLOOR_ICE, 5, 4), V_FLOOR_ICE);
    CHECK_INT(vh_floor_style(&info, &map, V_TILE_FLOOR_LAVA, 5, 4), V_FLOOR_LAVA);
    CHECK_INT(vh_floor_style(&info, &map, V_TILE_FLOOR_AIR, 5, 4), V_FLOOR_AIR);
    CHECK_INT(vh_floor_style(&info, &map, V_TILE_FLOOR_DARK, 5, 4), V_FLOOR_DARK);

    info.rogue = 1;
    CHECK_INT(vh_floor_style(&info, &map, V_TILE_FLOOR_COBBLESTONE, 5, 4), V_FLOOR_DARK);
    CHECK_INT(vh_floor_style(&info, &map, V_TILE_FLOOR_WATER, 5, 4), V_FLOOR_DARK);
    done_level();
}


static void test_floor_tile(void)
{
    fresh_level();
    map.room[4][5] = map.room[4][6] = map.room[5][5] = map.room[5][6] = 3;   /* marble */

    /* the pattern repeats over the floor: 2 by 2 pieces here */
    CHECK_INT(vh_floor_tile(&info, &ltiles, &map, V_TILE_FLOOR_COBBLESTONE, 6, 4), FLOOR_TILE(V_FLOOR_MARBLE, 0));
    CHECK_INT(vh_floor_tile(&info, &ltiles, &map, V_TILE_FLOOR_COBBLESTONE, 5, 4), FLOOR_TILE(V_FLOOR_MARBLE, 1));
    CHECK_INT(vh_floor_tile(&info, &ltiles, &map, V_TILE_FLOOR_COBBLESTONE, 6, 5), FLOOR_TILE(V_FLOOR_MARBLE, 2));
    CHECK_INT(vh_floor_tile(&info, &ltiles, &map, V_TILE_FLOOR_COBBLESTONE, 5, 5), FLOOR_TILE(V_FLOOR_MARBLE, 3));
    CHECK_INT(vh_floor_tile(&info, &ltiles, &map, V_TILE_FLOOR_WATER, 5, 5), FLOOR_TILE(V_FLOOR_WATER, 3));

    /* a carpet: its own piece for each square, on room floor only */
    map.deco[5][5] = ((V_FLOOR_CARPET + 1) << 4) + 4;
    CHECK_INT(vh_floor_tile(&info, &ltiles, &map, V_TILE_FLOOR_COBBLESTONE, 5, 5), FLOOR_TILE(V_FLOOR_CARPET, 4));
    CHECK_INT(vh_floor_tile(&info, &ltiles, &map, V_TILE_FLOOR_WATER, 5, 5), FLOOR_TILE(V_FLOOR_WATER, 3));
    done_level();
}


/* a wall shows a face to each side that has floor, in that floor's style */
static void test_square_walls(void)
{
    struct walls *w;

    fresh_level();
    fill(4, 3, 4, 5, V_TILE_WALL_GENERIC, -1);         /* a wall from north to south */
    fill(5, 3, 7, 5, V_TILE_FLOOR_COBBLESTONE, 2);     /* a vine-covered room east of it */
    fill(1, 4, 3, 4, V_TILE_FLOOR_ROUGH, -1);          /* a corridor that ends at it */

    w = &map.wall[4][4];
    vh_square_walls(&info, &ltiles, &map, 4, 4, 1);
    CHECK_INT(w->west, WALL_TILE(V_WALL_ROUGH, 0));
    CHECK_INT(w->east, WALL_TILE(V_WALL_VINE_COVERED, 2));
    /* more wall to the north and south: no face */
    CHECK_INT(w->north, V_TILE_NONE);
    CHECK_INT(w->south, V_TILE_NONE);

    /* the end of the wall has unmapped rock beyond it: no face either */
    w = &map.wall[3][4];
    vh_square_walls(&info, &ltiles, &map, 4, 3, 1);
    CHECK_INT(w->north, V_TILE_NONE);
    CHECK_INT(w->west, V_TILE_NONE);
    CHECK_INT(w->east, WALL_TILE(V_WALL_VINE_COVERED, 2));

    /* the corridor is filled in: the face goes */
    map.back[4][3] = T_UNMAPPED;
    vh_square_walls(&info, &ltiles, &map, 4, 4, 1);
    CHECK_INT(map.wall[4][4].west, V_TILE_NONE);
    CHECK_INT(map.wall[4][4].east, WALL_TILE(V_WALL_VINE_COVERED, 2));

    /* a wall the hero has not seen is left as it was */
    map.wall[5][4].north = 77;
    vh_square_walls(&info, &ltiles, &map, 4, 5, 0);
    CHECK_INT(map.wall[5][4].north, 77);
    CHECK_INT(map.wall[5][4].east, V_TILE_NONE);

    /* rock above a room, seen from the south side */
    vh_square_walls(&info, &ltiles, &map, 6, 2, 1);
    CHECK_INT(map.wall[2][6].south, WALL_TILE(V_WALL_VINE_COVERED, 3));
    vh_square_walls(&info, &ltiles, &map, 6, 6, 1);
    CHECK_INT(map.wall[6][6].north, WALL_TILE(V_WALL_VINE_COVERED, 1));
    done_level();
}


/* nothing is looked up beyond the map */
static void test_square_walls_rim(void)
{
    fresh_level();
    fill(0, 0, MW - 1, MH - 1, V_TILE_FLOOR_ROUGH, -1);

    vh_square_walls(&info, &ltiles, &map, 0, 0, 1);
    CHECK_INT(map.wall[0][0].west, V_TILE_NONE);
    CHECK_INT(map.wall[0][0].north, V_TILE_NONE);
    CHECK_INT(map.wall[0][0].east, WALL_TILE(V_WALL_ROUGH, 2));
    CHECK_INT(map.wall[0][0].south, WALL_TILE(V_WALL_ROUGH, 3));

    vh_square_walls(&info, &ltiles, &map, MW - 1, MH - 1, 1);
    CHECK_INT(map.wall[MH - 1][MW - 1].west, WALL_TILE(V_WALL_ROUGH, 0));
    CHECK_INT(map.wall[MH - 1][MW - 1].north, WALL_TILE(V_WALL_ROUGH, 1));
    CHECK_INT(map.wall[MH - 1][MW - 1].east, V_TILE_NONE);
    CHECK_INT(map.wall[MH - 1][MW - 1].south, V_TILE_NONE);
    done_level();
}


#define CHECK_EDGES(x, y, ...) \
    do { \
        static const int want[12] = { __VA_ARGS__ }; \
        int e; \
        for (e = 0; e < 12; e++) \
            CHECK_INT(map.edge[y][x].dir[e], want[e] ? EDGE_TILE(e) : V_TILE_NONE); \
    } while (0)

static void test_square_edges(void)
{
    fresh_level();
    fill(2, 2, 8, 6, V_TILE_FLOOR_COBBLESTONE, 1);

    /* a pool of one square: four sides and the four corners between them */
    map.back[4][5] = V_TILE_FLOOR_WATER;
    vh_square_edges(&ltiles, &map, 5, 4);
    CHECK_EDGES(5, 4,  1,1,1,1,  1,1,1,1,  0,0,0,0);

    /* water to the east: no edge on that side, nor the corners beside it */
    map.back[4][6] = V_TILE_FLOOR_WATER;
    vh_square_edges(&ltiles, &map, 5, 4);
    CHECK_EDGES(5, 4,  1,1,0,1,  1,1,0,0,  0,0,0,0);

    /* ice is frozen water: no edge between the two, either way round */
    map.back[4][6] = V_TILE_FLOOR_ICE;
    vh_square_edges(&ltiles, &map, 5, 4);
    CHECK_EDGES(5, 4,  1,1,0,1,  1,1,0,0,  0,0,0,0);
    vh_square_edges(&ltiles, &map, 6, 4);
    CHECK_EDGES(6, 4,  0,1,1,1,  0,0,1,1,  0,0,0,0);

    /* the middle of a lake has none, and old ones are cleared */
    fill(2, 2, 8, 6, V_TILE_FLOOR_WATER, -1);
    vh_square_edges(&ltiles, &map, 5, 4);
    CHECK_EDGES(5, 4,  0,0,0,0,  0,0,0,0,  0,0,0,0);

    /* only the square diagonally across is land: an outward corner.
     * 8: south-west, 9: north-west, 10: north-east, 11: south-east */
    map.back[5][4] = V_TILE_FLOOR_COBBLESTONE;
    vh_square_edges(&ltiles, &map, 5, 4);
    CHECK_EDGES(5, 4,  0,0,0,0,  0,0,0,0,  1,0,0,0);
    map.back[3][6] = V_TILE_FLOOR_COBBLESTONE;
    vh_square_edges(&ltiles, &map, 5, 4);
    CHECK_EDGES(5, 4,  0,0,0,0,  0,0,0,0,  1,0,1,0);
    done_level();
}


/* Every other kind of floor gets an edge.  The old code told water next
 * to ice by the sum of the two tile numbers, which lava next to a
 * corridor floor happens to share. */
static void test_square_edges_lava(void)
{
    fresh_level();
    fill(2, 2, 8, 6, V_TILE_FLOOR_ROUGH, -1);
    map.back[4][5] = V_TILE_FLOOR_LAVA;
    vh_square_edges(&ltiles, &map, 5, 4);
    CHECK_EDGES(5, 4,  1,1,1,1,  1,1,1,1,  0,0,0,0);

    fill(2, 2, 8, 6, V_TILE_WALL_GENERIC, -1);
    map.back[4][5] = V_TILE_FLOOR_AIR;
    vh_square_edges(&ltiles, &map, 5, 4);
    CHECK_EDGES(5, 4,  1,1,1,1,  1,1,1,1,  0,0,0,0);
    done_level();
}


/* at the rim of the map nothing outside it is looked at */
static void test_square_edges_rim(void)
{
    fresh_level();
    fill(0, 0, MW - 1, MH - 1, V_TILE_FLOOR_WATER, -1);
    map.back[MH - 2][MW - 2] = V_TILE_FLOOR_COBBLESTONE;
    map.back[1][1] = V_TILE_FLOOR_COBBLESTONE;

    /* row 0 and column 0 get none at all */
    vh_square_edges(&ltiles, &map, 0, 1);
    CHECK_EDGES(0, 1,  0,0,0,0,  0,0,0,0,  0,0,0,0);
    vh_square_edges(&ltiles, &map, 1, 0);
    CHECK_EDGES(1, 0,  0,0,0,0,  0,0,0,0,  0,0,0,0);

    /* the last row and column: straight pieces, no outward corners */
    vh_square_edges(&ltiles, &map, MW - 1, MH - 2);
    CHECK_EDGES(MW - 1, MH - 2,  1,0,0,0,  0,0,0,0,  0,0,0,0);
    vh_square_edges(&ltiles, &map, MW - 2, MH - 1);
    CHECK_EDGES(MW - 2, MH - 1,  0,1,0,0,  0,0,0,0,  0,0,0,0);
    vh_square_edges(&ltiles, &map, MW - 1, MH - 1);
    CHECK_EDGES(MW - 1, MH - 1,  0,0,0,0,  0,0,0,0,  0,0,0,0);
    done_level();
}


/* The squares the drawing goes over cover the window.  (They are a
 * triangle that also takes in a good many squares beyond its top right
 * corner, where nothing is seen; that costs time and is left as it was.) */
static void test_view_range(void)
{
    static const int sizes[][2] = { {1200, 860}, {800, 600}, {540, 510}, {1920, 1080}, {1201, 861} };
    unsigned int s;
    int rows, diff, sum, i, j, px, py, missing;

    for (s = 0; s < sizeof sizes / sizeof sizes[0]; s++)
    {
        int w = sizes[s][0], h = sizes[s][1];

        vh_level_view_range(w, h, &rows, &diff, &sum);

        /* every square whose middle is in the window is gone over */
        missing = 0;
        for (i = -60; i <= 60; i++)
            for (j = -60; j <= 60; j++)
            {
                px = w / 2 + V_MAP_XMOD * (j - i);
                py = h / 2 + V_MAP_YMOD * (j + i);
                if (px < 0 || px >= w || py < 0 || py >= h)
                    continue;
                if (i < -rows || i > rows || j < diff + i || j + i > sum)
                    missing++;
            }
        CHECK_INT(missing, 0);
    }
}


#define CHECK_OP(op, t, s, p) \
    do { \
        CHECK_INT((op).tile, t); \
        CHECK_INT((op).shade, s); \
        CHECK_INT((op).pet, p); \
    } while (0)

static void test_floor_pass(void)
{
    vh_draw_op ops[VH_MAX_SQUARE_OPS];
    int n;

    fresh_level();
    fill(2, 2, 8, 6, V_TILE_FLOOR_COBBLESTONE, 3);   /* marble */

    /* beyond the map, and column 0 which is not part of it */
    n = vh_level_floor_pass(&info, &ltiles, &map, -1, 4, 0, -1, -1, ops);
    CHECK_INT(n, 1);
    CHECK_OP(ops[0], T_OFF_MAP, VH_SQUARE_LIT, 0);
    CHECK_INT(vh_level_floor_pass(&info, &ltiles, &map, 0, 4, 0, -1, -1, ops), 1);
    CHECK_INT(ops[0].tile, T_OFF_MAP);
    CHECK_INT(vh_level_floor_pass(&info, &ltiles, &map, MW, 4, 0, -1, -1, ops), 1);
    CHECK_INT(ops[0].tile, T_OFF_MAP);
    CHECK_INT(vh_level_floor_pass(&info, &ltiles, &map, 4, MH, 0, -1, -1, ops), 1);
    CHECK_INT(ops[0].tile, T_OFF_MAP);
    CHECK_INT(vh_level_floor_pass(&info, &ltiles, &map, 4, -1, 0, -1, -1, ops), 1);
    CHECK_INT(ops[0].tile, T_OFF_MAP);

    /* a floor: its piece of the pattern, as dark as the square */
    map.dark[4][5] = VH_SQUARE_DARK;
    n = vh_level_floor_pass(&info, &ltiles, &map, 5, 4, 1, -1, -1, ops);
    CHECK_INT(n, 1);
    CHECK_OP(ops[0], FLOOR_TILE(V_FLOOR_MARBLE, 1), VH_SQUARE_DARK, 0);

    /* under the pointer: the frame on top, not shaded */
    n = vh_level_floor_pass(&info, &ltiles, &map, 5, 4, 1, 5, 4, ops);
    CHECK_INT(n, 2);
    CHECK_OP(ops[1], T_HIGHLIGHT, VH_SQUARE_LIT, 0);
    CHECK_INT(vh_level_floor_pass(&info, &ltiles, &map, 5, 4, 1, 5, 5, ops), 1);

    /* a pool: floor, frame, then its edges */
    map.back[4][5] = V_TILE_FLOOR_WATER;
    n = vh_level_floor_pass(&info, &ltiles, &map, 5, 4, 1, 5, 4, ops);
    CHECK_INT(n, 10);
    CHECK_OP(ops[0], FLOOR_TILE(V_FLOOR_WATER, 1), VH_SQUARE_DARK, 0);
    CHECK_OP(ops[1], T_HIGHLIGHT, VH_SQUARE_LIT, 0);
    CHECK_OP(ops[2], EDGE_TILE(0), VH_SQUARE_LIT, 0);
    CHECK_OP(ops[9], EDGE_TILE(7), VH_SQUARE_LIT, 0);

    /* the pool dries out: the edges must go */
    map.back[4][5] = V_TILE_FLOOR_COBBLESTONE;
    CHECK_INT(vh_level_floor_pass(&info, &ltiles, &map, 5, 4, 1, -1, -1, ops), 1);
    CHECK_INT(map.edge[4][5].dir[0], V_TILE_NONE);

    /* a tile that is not a kind of floor is drawn as it is, unshaded */
    map.back[4][5] = T_WALL;
    n = vh_level_floor_pass(&info, &ltiles, &map, 5, 4, 1, -1, -1, ops);
    CHECK_INT(n, 1);
    CHECK_OP(ops[0], T_WALL, VH_SQUARE_LIT, 0);
    done_level();
}


/* walls and unmapped squares draw as unmapped ground, with nothing on it,
 * and get their faces worked out for the second pass */
static void test_floor_pass_walls(void)
{
    vh_draw_op ops[VH_MAX_SQUARE_OPS];
    int n;

    fresh_level();
    fill(2, 2, 8, 6, V_TILE_FLOOR_ROUGH, -1);
    map.back[4][5] = V_TILE_WALL_GENERIC;

    n = vh_level_floor_pass(&info, &ltiles, &map, 5, 4, 1, 5, 4, ops);
    CHECK_INT(n, 1);
    CHECK_OP(ops[0], T_UNMAPPED, VH_SQUARE_LIT, 0);
    CHECK_INT(map.wall[4][5].west, WALL_TILE(V_WALL_ROUGH, 0));
    CHECK_INT(map.wall[4][5].south, WALL_TILE(V_WALL_ROUGH, 3));

    /* unmapped rock beside the floor has faces too */
    n = vh_level_floor_pass(&info, &ltiles, &map, 9, 4, 1, -1, -1, ops);
    CHECK_INT(n, 1);
    CHECK_INT(ops[0].tile, T_UNMAPPED);
    CHECK_INT(map.wall[4][9].west, WALL_TILE(V_WALL_ROUGH, 0));
    CHECK_INT(map.wall[4][9].east, V_TILE_NONE);

    /* not seen: none are worked out */
    vh_level_floor_pass(&info, &ltiles, &map, 9, 5, 0, -1, -1, ops);
    CHECK_INT(map.wall[5][9].west, V_TILE_NONE);

    /* the wall is dug away, or was a secret door: its faces go */
    map.back[4][5] = V_TILE_FLOOR_ROUGH;
    vh_level_floor_pass(&info, &ltiles, &map, 5, 4, 1, -1, -1, ops);
    CHECK_INT(map.wall[4][5].west, V_TILE_NONE);
    CHECK_INT(map.wall[4][5].south, V_TILE_NONE);

    /* a square with nothing in the back layer */
    map.back[4][5] = V_TILE_NONE;
    n = vh_level_floor_pass(&info, &ltiles, &map, 5, 4, 1, -1, -1, ops);
    CHECK_INT(n, 1);
    CHECK_INT(ops[0].tile, T_UNMAPPED);
    done_level();
}


static void test_upper_pass(void)
{
    vh_draw_op ops[VH_MAX_SQUARE_OPS];
    int n;

    fresh_level();
    fill(2, 2, 8, 6, V_TILE_FLOOR_COBBLESTONE, 1);

    /* an empty floor: nothing */
    CHECK_INT(vh_level_upper_pass(&ltiles, &map, 5, 4, ATTR_PET, ops), 0);

    /* everything at once, bottom first */
    map.furniture[4][5] = T_FOUNTAIN;
    map.trap[4][5] = T_BEARTRAP;
    map.obj[4][5] = T_APPLE;
    map.mon[4][5] = T_DOG;
    map.effect[4][5] = T_BEAM;
    map.dark[4][5] = VH_SQUARE_DARK;
    n = vh_level_upper_pass(&ltiles, &map, 5, 4, ATTR_PET, ops);
    CHECK_INT(n, 5);
    CHECK_OP(ops[0], T_FOUNTAIN, VH_SQUARE_LIT, 0);
    CHECK_OP(ops[1], T_BEARTRAP, VH_SQUARE_LIT, 0);
    CHECK_OP(ops[2], T_APPLE, VH_SQUARE_LIT, 0);
    CHECK_OP(ops[3], T_DOG, VH_SQUARE_LIT, 0);
    CHECK_OP(ops[4], T_BEAM, VH_SQUARE_LIT, 0);

    /* the pet is marked, if that is wanted */
    map.attr[4][5] = ATTR_PET | 1;
    vh_level_upper_pass(&ltiles, &map, 5, 4, ATTR_PET, ops);
    CHECK_OP(ops[3], T_DOG, VH_SQUARE_LIT, 1);
    vh_level_upper_pass(&ltiles, &map, 5, 4, 0, ops);
    CHECK_OP(ops[3], T_DOG, VH_SQUARE_LIT, 0);

    /* off the map */
    CHECK_INT(vh_level_upper_pass(&ltiles, &map, 0, 4, ATTR_PET, ops), 0);
    CHECK_INT(vh_level_upper_pass(&ltiles, &map, MW, 4, ATTR_PET, ops), 0);
    CHECK_INT(vh_level_upper_pass(&ltiles, &map, 5, -1, ATTR_PET, ops), 0);
    CHECK_INT(vh_level_upper_pass(&ltiles, &map, 5, MH, ATTR_PET, ops), 0);
    done_level();
}


/* the faces of a wall that look away come before what stands on the
 * square, those that look at the viewer after; each is as dark as the
 * floor it looks onto */
static void test_upper_pass_walls(void)
{
    vh_draw_op ops[VH_MAX_SQUARE_OPS];
    int n;

    fresh_level();
    map.wall[4][5].west = 901;
    map.wall[4][5].north = 902;
    map.wall[4][5].east = 903;
    map.wall[4][5].south = 904;
    map.dark[4][4] = 1;
    map.dark[3][5] = 2;
    map.dark[4][6] = 0;
    map.dark[5][5] = 1;

    n = vh_level_upper_pass(&ltiles, &map, 5, 4, 0, ops);
    CHECK_INT(n, 4);
    CHECK_OP(ops[0], 901, 1, 0);
    CHECK_OP(ops[1], 902, 2, 0);
    CHECK_OP(ops[2], 904, 1, 0);
    CHECK_OP(ops[3], 903, 0, 0);

    /* nothing but an object is drawn on a square that is not mapped: one
     * that was detected, say.  The monster layer is not, nor an effect */
    map.mon[4][5] = T_NEWT;
    map.effect[4][5] = T_BEAM;
    CHECK_INT(vh_level_upper_pass(&ltiles, &map, 5, 4, 0, ops), 4);
    map.obj[4][5] = T_APPLE;
    n = vh_level_upper_pass(&ltiles, &map, 5, 4, 0, ops);
    CHECK_INT(n, 7);
    CHECK_INT(ops[2].tile, T_APPLE);
    CHECK_INT(ops[3].tile, T_NEWT);
    CHECK_INT(ops[4].tile, T_BEAM);
    CHECK_INT(ops[5].tile, 904);

    /* at the rim there is no floor beyond to take the darkness from, and
     * the face is left out: columns 1 and the last, rows 1 and the last.
     * (Row 0 has floor in row -1 no more than row 1 has; the old code
     * left the north face out from row 1 on, and so does this.) */
    map.wall[1][1] = map.wall[4][5];
    n = vh_level_upper_pass(&ltiles, &map, 1, 1, 0, ops);
    CHECK_INT(n, 2);
    CHECK_INT(ops[0].tile, 904);
    CHECK_INT(ops[1].tile, 903);

    map.wall[MH - 1][MW - 1] = map.wall[4][5];
    n = vh_level_upper_pass(&ltiles, &map, MW - 1, MH - 1, 0, ops);
    CHECK_INT(n, 2);
    CHECK_INT(ops[0].tile, 901);
    CHECK_INT(ops[1].tile, 902);
    done_level();
}


/************************************************************
 * the map's layers and the part of them to draw again
 ************************************************************/

static void test_mapview_reset(void)
{
    vh_mapview m;
    int x, y, i;

    CHECK_INT(vh_mapview_alloc(&m, 7, 4), 1);
    CHECK_INT(m.width, 7);
    CHECK_INT(m.height, 4);

    /* what a level left behind */
    m.back[3][6] = 55; m.furniture[3][6] = 56; m.trap[3][6] = 57;
    m.obj[3][6] = 58; m.mon[3][6] = 59; m.effect[3][6] = 60;
    m.attr[3][6] = 8; m.dark[3][6] = VH_SQUARE_LIT; m.room[3][6] = 3;
    m.deco[3][6] = 0x21; m.wall[3][6].east = 61; m.edge[3][6].dir[11] = 62;
    m.glyph[3][6] = 63; m.minimap[3][6] = VH_MM_PET;

    vh_mapview_reset(&m, 900, 77);

    for (y = 0; y < 4; y++)
        for (x = 0; x < 7; x++)
        {
            CHECK_INT(m.back[y][x], 900);
            CHECK_INT(m.furniture[y][x], V_TILE_NONE);
            CHECK_INT(m.trap[y][x], V_TILE_NONE);
            CHECK_INT(m.obj[y][x], V_TILE_NONE);
            CHECK_INT(m.mon[y][x], V_TILE_NONE);
            CHECK_INT(m.effect[y][x], V_TILE_NONE);
            CHECK_INT(m.attr[y][x], 0);
            CHECK_INT(m.dark[y][x], VH_SQUARE_DARK);
            CHECK_INT(m.room[y][x], 0);
            CHECK_INT(m.deco[y][x], 0);
            CHECK_INT(m.wall[y][x].west, V_TILE_NONE);
            CHECK_INT(m.wall[y][x].north, V_TILE_NONE);
            CHECK_INT(m.wall[y][x].east, V_TILE_NONE);
            CHECK_INT(m.wall[y][x].south, V_TILE_NONE);
            for (i = 0; i < 12; i++)
                CHECK_INT(m.edge[y][x].dir[i], V_TILE_NONE);
            CHECK_INT(m.glyph[y][x], 77);
            CHECK_INT(m.minimap[y][x], VH_MM_NONE);
        }

    vh_mapview_free(&m);
    CHECK_PTR(m.back, NULL);
    CHECK_INT(m.height, 0);
    /* freeing twice, or what was never made, is harmless */
    vh_mapview_free(&m);
}


static void test_clip(void)
{
    vh_cliprect c;

    /* nothing collected: nothing that is on the screen */
    vh_clip_reset(&c);
    CHECK(c.tl_x >= 4000 && c.tl_y >= 4000);
    CHECK_INT(c.br_x, 0);
    CHECK_INT(c.br_y, 0);

    /* it grows to hold what is added, and never shrinks */
    vh_clip_add(&c, 100, 200, 150, 260);
    CHECK_INT(c.tl_x, 100);
    CHECK_INT(c.tl_y, 200);
    CHECK_INT(c.br_x, 150);
    CHECK_INT(c.br_y, 260);
    vh_clip_add(&c, 120, 50, 300, 210);
    CHECK_INT(c.tl_x, 100);
    CHECK_INT(c.tl_y, 50);
    CHECK_INT(c.br_x, 300);
    CHECK_INT(c.br_y, 260);
    vh_clip_add(&c, 110, 60, 120, 70);
    CHECK_INT(c.tl_x, 100);
    CHECK_INT(c.br_y, 260);

    vh_clip_reset(&c);
    CHECK_INT(c.br_x, 0);
}


static void test_clip_for_draw(void)
{
    vh_cliprect c;

    /* the view moved: all of the window, whatever was collected */
    vh_clip_reset(&c);
    vh_clip_add(&c, 100, 100, 120, 120);
    CHECK_INT(vh_clip_for_draw(&c, 10, 20, 800, 600, 1), 1);
    CHECK_INT(c.tl_x, 10);
    CHECK_INT(c.tl_y, 20);
    CHECK_INT(c.br_x, 810);
    CHECK_INT(c.br_y, 620);

    /* otherwise what was collected, which is widened to the window for
     * now (TODO.md) */
    vh_clip_reset(&c);
    vh_clip_add(&c, 100, 100, 120, 120);
    CHECK_INT(vh_clip_for_draw(&c, 0, 0, 800, 600, 0), 1);
    CHECK_INT(c.tl_x, 0);
    CHECK_INT(c.tl_y, 0);
    CHECK_INT(c.br_x, 799);
    CHECK_INT(c.br_y, 599);

    /* what reaches beyond the window stays */
    vh_clip_reset(&c);
    vh_clip_add(&c, -50, -60, 900, 700);
    CHECK_INT(vh_clip_for_draw(&c, 0, 0, 800, 600, 0), 1);
    CHECK_INT(c.tl_x, -50);
    CHECK_INT(c.tl_y, -60);
    CHECK_INT(c.br_x, 900);
    CHECK_INT(c.br_y, 700);

    /* a window without a size has nothing to draw */
    vh_clip_reset(&c);
    CHECK_INT(vh_clip_for_draw(&c, 0, 0, 0, 0, 1), 0);
}


/************************************************************
 * rooms, carpets and murals
 ************************************************************/

#define DECO(style, piece) ((((style) + 1) << 4) + (piece))

/* the number of squares with a decoration on them */
static int deco_count(void)
{
    int x, y, n = 0;

    for (y = 0; y < MH; y++)
        for (x = 0; x < MW; x++)
            if (map.deco[y][x])
                n++;
    return n;
}

/* rooms on the heap, so that a read past the last one is caught */
static vh_room *make_rooms(const vh_room *from, int n)
{
    vh_room *rooms = malloc(n * sizeof(vh_room));

    memcpy(rooms, from, n * sizeof(vh_room));
    return rooms;
}


static void test_decorate_numbers_rooms(void)
{
    static const vh_room two[2] = { { 1, 1, 4, 3 }, { 6, 2, 10, 7 } };
    vh_room *rooms = make_rooms(two, 2);
    int x, y;

    fresh_level();
    /* left over from the level before */
    map.room[0][0] = 7;
    map.room[8][11] = 7;
    map.deco[8][11] = DECO(V_FLOOR_MURAL, 1);

    vh_level_decorate(&ltiles, &map, rooms, 2, 0, 1);

    for (y = 0; y < MH; y++)
        for (x = 0; x < MW; x++)
        {
            int want = 0;
            if (x >= 1 && x <= 4 && y >= 1 && y <= 3)
                want = 1;
            if (x >= 6 && x <= 10 && y >= 2 && y <= 7)
                want = 2;
            CHECK_INT(map.room[y][x], want);
        }
    CHECK_INT(deco_count(), 0);

    /* a level without rooms: what the last level had is cleared too */
    map.deco[4][4] = DECO(V_FLOOR_CARPET, 0);
    vh_level_decorate(&ltiles, &map, rooms, 0, 10, 1);
    CHECK_INT(map.room[2][2], 0);
    CHECK_INT(map.room[5][8], 0);
    CHECK_INT(deco_count(), 0);

    free(rooms);
    done_level();
}


static void test_decorate_centres(void)
{
    static const vh_room one[1] = { { 1, 1, 7, 5 } };
    vh_room *rooms = make_rooms(one, 1);
    int j, k;

    fresh_level();
    vh_level_decorate(&ltiles, &map, rooms, 1, 1, 1);

    /* the first room gets a carpet, here 3 by 2, in the middle of its
     * 7 by 5 squares */
    CHECK_INT(deco_count(), 6);
    for (j = 0; j < 2; j++)
        for (k = 0; k < 3; k++)
            CHECK_INT(map.deco[2 + j][3 + k], DECO(V_FLOOR_CARPET, j*3 + k));

    /* a second one goes below the first, and no third fits */
    vh_level_decorate(&ltiles, &map, rooms, 1, 2, 1);
    CHECK_INT(deco_count(), 12);
    for (j = 0; j < 4; j++)
        for (k = 0; k < 3; k++)
            CHECK_INT(map.deco[1 + j][3 + k], DECO(V_FLOOR_CARPET, (j % 2)*3 + k));

    vh_level_decorate(&ltiles, &map, rooms, 1, 10, 1);
    CHECK_INT(deco_count(), 12);
    CHECK_INT(map.deco[1][3], DECO(V_FLOOR_CARPET, 0));
    CHECK_INT(map.deco[5][3], 0);

    /* not on the Rogue level or in the Mines, but the room is numbered */
    vh_level_decorate(&ltiles, &map, rooms, 1, 10, 0);
    CHECK_INT(deco_count(), 0);
    CHECK_INT(map.room[3][4], 1);

    free(rooms);
    done_level();
}


static void test_decorate_small_rooms(void)
{
    /* too narrow for a carpet; just big enough; off the map; inside out */
    static const vh_room small[1] = { { 1, 1, 2, 5 } };
    static const vh_room exact[1] = { { 9, 7, 11, 8 } };
    static const vh_room bad[2] = { { 9, 7, 12, 9 }, { 5, 5, -1, 5 } };
    vh_room *rooms;

    fresh_level();

    rooms = make_rooms(small, 1);
    vh_level_decorate(&ltiles, &map, rooms, 1, 10, 1);
    CHECK_INT(deco_count(), 0);
    free(rooms);

    rooms = make_rooms(exact, 1);
    vh_level_decorate(&ltiles, &map, rooms, 1, 10, 1);
    CHECK_INT(deco_count(), 6);
    CHECK_INT(map.deco[7][9], DECO(V_FLOOR_CARPET, 0));
    CHECK_INT(map.deco[8][11], DECO(V_FLOOR_CARPET, 5));
    free(rooms);

    rooms = make_rooms(bad, 2);
    vh_level_decorate(&ltiles, &map, rooms, 2, 10, 1);
    CHECK_INT(deco_count(), 0);
    CHECK_INT(map.room[7][9], 0);
    CHECK_INT(map.room[5][5], 0);
    free(rooms);

    done_level();
}


static void test_decorate_spreads(void)
{
    /* each room fits exactly one decoration of its style */
    static const vh_room five[5] = {
        { 1, 0, 3, 1 }, { 5, 0, 6, 1 }, { 8, 0, 9, 1 },
        { 1, 3, 3, 4 }, { 5, 3, 6, 4 }
    };
    vh_room *rooms = make_rooms(five, 5);

    fresh_level();

    /* three rooms: the first, then five further on round the list */
    vh_level_decorate(&ltiles, &map, rooms, 3, 2, 1);
    CHECK_INT(map.deco[0][1], DECO(V_FLOOR_CARPET, 0));
    CHECK_INT(map.deco[0][5], 0);
    CHECK_INT(map.deco[0][8], DECO(V_FLOOR_MURAL2, 0));
    vh_level_decorate(&ltiles, &map, rooms, 3, 3, 1);
    CHECK_INT(map.deco[0][5], DECO(V_FLOOR_MURAL, 0));
    CHECK_INT(map.deco[1][6], DECO(V_FLOOR_MURAL, 3));

    /* five rooms: a step of five would come back to the same room, so
     * it is one further on each time, and never past the last room */
    vh_level_decorate(&ltiles, &map, rooms, 5, 5, 1);
    CHECK_INT(map.deco[0][1], DECO(V_FLOOR_CARPET, 0));
    CHECK_INT(map.deco[0][5], DECO(V_FLOOR_MURAL, 0));
    CHECK_INT(map.deco[0][8], DECO(V_FLOOR_MURAL2, 0));
    CHECK_INT(map.deco[3][1], DECO(V_FLOOR_CARPET, 0));
    CHECK_INT(map.deco[3][5], DECO(V_FLOOR_MURAL, 0));
    CHECK_INT(deco_count(), 6 + 4 + 4 + 6 + 4);

    /* more decorations than fit change nothing */
    vh_level_decorate(&ltiles, &map, rooms, 5, 40, 1);
    CHECK_INT(deco_count(), 6 + 4 + 4 + 6 + 4);

    free(rooms);
    done_level();
}


/************************************************************
 * the minimap
 ************************************************************/

enum { T_STAIR_UP = 1001, T_STAIR_DOWN, T_DOOR0, T_PORTAL = 1020, T_ALTAR, T_PIT };
#define PET 0x08

static vh_minimap_tiles mtiles;

static void fresh_minimap(void)
{
    int i;

    fresh_level();
    mtiles.unmapped = T_UNMAPPED;
    mtiles.stairs[0] = T_STAIR_UP;
    mtiles.stairs[1] = T_STAIR_DOWN;
    for (i = 0; i < VH_MM_DOOR_TILES; i++)
        mtiles.doors[i] = T_DOOR0 + i;
    mtiles.portal = T_PORTAL;
    mtiles.pet_attr = PET;
}

#define MM(x, y) vh_minimap_sym(&mtiles, &map, x, y, 2, 2)

static void test_minimap_ground(void)
{
    int i;

    fresh_minimap();

    /* nothing known, and solid rock */
    map.back[4][5] = T_UNMAPPED;
    CHECK_INT(MM(5, 4), VH_MM_NONE);
    map.back[4][5] = V_TILE_WALL_GENERIC;
    CHECK_INT(MM(5, 4), VH_MM_NONE);

    /* anything else is somewhere to walk */
    map.back[4][5] = V_TILE_FLOOR_COBBLESTONE;
    CHECK_INT(MM(5, 4), VH_MM_FLOOR);
    map.back[4][5] = V_TILE_FLOOR_WATER;
    CHECK_INT(MM(5, 4), VH_MM_FLOOR);

    /* stairs, doors and drawbridges, whatever is under them */
    map.furniture[4][5] = T_STAIR_UP;
    CHECK_INT(MM(5, 4), VH_MM_STAIRS);
    map.furniture[4][5] = T_STAIR_DOWN;
    CHECK_INT(MM(5, 4), VH_MM_STAIRS);
    for (i = 0; i < VH_MM_DOOR_TILES; i++)
    {
        map.furniture[4][5] = T_DOOR0 + i;
        CHECK_INT(MM(5, 4), VH_MM_DOOR);
    }
    map.back[4][5] = V_TILE_WALL_GENERIC;
    CHECK_INT(MM(5, 4), VH_MM_DOOR);

    /* other furniture does not show */
    map.furniture[4][5] = T_ALTAR;
    CHECK_INT(MM(5, 4), VH_MM_NONE);
    map.back[4][5] = V_TILE_FLOOR_COBBLESTONE;
    CHECK_INT(MM(5, 4), VH_MM_FLOOR);

    /* a magic portal is shown like stairs, other traps are not shown */
    map.trap[4][5] = T_PIT;
    CHECK_INT(MM(5, 4), VH_MM_FLOOR);
    map.trap[4][5] = T_PORTAL;
    CHECK_INT(MM(5, 4), VH_MM_STAIRS);
    map.furniture[4][5] = T_DOOR0;
    CHECK_INT(MM(5, 4), VH_MM_STAIRS);
    done_level();
}


static void test_minimap_creatures(void)
{
    fresh_minimap();
    map.back[4][5] = V_TILE_FLOOR_COBBLESTONE;
    map.furniture[4][5] = T_STAIR_DOWN;
    map.trap[4][5] = T_PORTAL;

    /* a monster hides what it stands on */
    map.mon[4][5] = 500;
    CHECK_INT(MM(5, 4), VH_MM_MONSTER);
    map.attr[4][5] = PET | 0x01;
    CHECK_INT(MM(5, 4), VH_MM_PET);
    map.attr[4][5] = 0x01;
    CHECK_INT(MM(5, 4), VH_MM_MONSTER);

    /* a monster remembered where nothing else is known */
    map.back[6][7] = T_UNMAPPED;
    map.mon[6][7] = 500;
    CHECK_INT(MM(7, 6), VH_MM_MONSTER);

    /* the hero wins over everything, also when her own tile is not on
     * the square (unseen, or covered by a gas cloud) */
    map.back[2][2] = T_UNMAPPED;
    CHECK_INT(MM(2, 2), VH_MM_YOU);
    map.mon[2][2] = 500;
    map.attr[2][2] = PET;
    map.furniture[2][2] = T_STAIR_UP;
    CHECK_INT(MM(2, 2), VH_MM_YOU);
    /* only on her square */
    map.back[2][3] = V_TILE_FLOOR_COBBLESTONE;
    map.back[3][2] = V_TILE_FLOOR_COBBLESTONE;
    CHECK_INT(MM(3, 2), VH_MM_FLOOR);
    CHECK_INT(MM(2, 3), VH_MM_FLOOR);
    done_level();
}


static void test_minimap_rim(void)
{
    fresh_minimap();
    fill(0, 0, MW - 1, MH - 1, V_TILE_FLOOR_COBBLESTONE, -1);

    /* column 0 is not part of the map */
    CHECK_INT(MM(0, 4), VH_MM_NONE);
    CHECK_INT(vh_minimap_sym(&mtiles, &map, 0, 4, 0, 4), VH_MM_NONE);
    CHECK_INT(MM(1, 0), VH_MM_FLOOR);
    CHECK_INT(MM(MW - 1, MH - 1), VH_MM_FLOOR);
    CHECK_INT(MM(MW, 4), VH_MM_NONE);
    CHECK_INT(MM(5, MH), VH_MM_NONE);
    CHECK_INT(MM(5, -1), VH_MM_NONE);
    done_level();
}


static void test_minimap_pos(void)
{
    int px, py;

    vh_minimap_pos(0, 0, &px, &py);
    CHECK_INT(px, VH_MINIMAP_X0);
    CHECK_INT(py, VH_MINIMAP_Y0);
    /* one square east is two pixels right and one down, one south two left
     * and one down */
    vh_minimap_pos(1, 0, &px, &py);
    CHECK_INT(px, 48);
    CHECK_INT(py, 7);
    vh_minimap_pos(1, 1, &px, &py);
    CHECK_INT(px, 46);
    CHECK_INT(py, 8);
    /* the corners of a NetHack map stay right of and below the window's
     * frame of six pixels: the symbol is drawn from px to px + 2 */
    vh_minimap_pos(1, 20, &px, &py);
    CHECK_INT(px, 8);
    vh_minimap_pos(79, 0, &px, &py);
    CHECK_INT(px, 204);
    vh_minimap_pos(79, 20, &px, &py);
    CHECK_INT(py, 105);
}


static void test_minimap_scale(void)
{
    /* the plain size on the screens the picture of 213 pixels was made
     * for, and as long as twice the size would be more than 36% */
    CHECK_INT(vh_minimap_scale(640, 213), 1);
    CHECK_INT(vh_minimap_scale(800, 213), 1);
    CHECK_INT(vh_minimap_scale(1024, 213), 1);
    CHECK_INT(vh_minimap_scale(1183, 213), 1);
    CHECK_INT(vh_minimap_scale(1184, 213), 2);
    CHECK_INT(vh_minimap_scale(1200, 213), 2);
    CHECK_INT(vh_minimap_scale(1280, 213), 2);
    CHECK_INT(vh_minimap_scale(1600, 213), 2);
    CHECK_INT(vh_minimap_scale(1920, 213), 3);
    CHECK_INT(vh_minimap_scale(2560, 213), 4);
    /* a smaller picture is enlarged sooner */
    CHECK_INT(vh_minimap_scale(800, 100), 2);
    CHECK_INT(vh_minimap_scale(0, 213), 1);
    CHECK_INT(vh_minimap_scale(-5, 213), 1);
    CHECK_INT(vh_minimap_scale(1280, 0), 1);
}


static void test_scale_pixels(void)
{
    /* two rows of three pixels, each row followed by padding */
    static const uint32_t src[2][4] = {
        { 0x11, 0x22, 0x33, 0xdead },
        { 0x44, 0x55, 0x66, 0xdead }
    };
    uint32_t dst[6][10];
    uint32_t same[2][4];
    int x, y;

    memset(dst, 0xee, sizeof dst);
    vh_scale_pixels(&src[0][0], 3, 2, sizeof src[0], &dst[0][0], sizeof dst[0], 3);

    for (y = 0; y < 6; y++)
    {
        for (x = 0; x < 9; x++)
            CHECK_INT(dst[y][x], src[y / 3][x / 3]);
        /* the padding is not written to */
        CHECK_INT(dst[y][9], 0xeeeeeeee);
    }

    /* a scale of 1 is a copy */
    memset(same, 0, sizeof same);
    vh_scale_pixels(&src[0][0], 3, 2, sizeof src[0], &same[0][0], sizeof same[0], 1);
    CHECK_INT(same[0][0], 0x11);
    CHECK_INT(same[1][2], 0x66);
    CHECK_INT(same[0][3], 0);
}


int main(void)
{
    RUN(test_floor_in_view);
    RUN(test_monster_on_things);
    RUN(test_monster_kinds_in_view);
    RUN(test_hero_in_cloud);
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

    RUN(test_room_index);
    RUN(test_wall_style);
    RUN(test_floor_style);
    RUN(test_floor_tile);
    RUN(test_square_walls);
    RUN(test_square_walls_rim);
    RUN(test_square_edges);
    RUN(test_square_edges_lava);
    RUN(test_square_edges_rim);
    RUN(test_view_range);
    RUN(test_floor_pass);
    RUN(test_floor_pass_walls);
    RUN(test_upper_pass);
    RUN(test_upper_pass_walls);

    RUN(test_mapview_reset);
    RUN(test_clip);
    RUN(test_clip_for_draw);

    RUN(test_decorate_numbers_rooms);
    RUN(test_decorate_centres);
    RUN(test_decorate_small_rooms);
    RUN(test_decorate_spreads);

    RUN(test_minimap_ground);
    RUN(test_minimap_creatures);
    RUN(test_minimap_rim);
    RUN(test_minimap_pos);
    RUN(test_minimap_scale);
    RUN(test_scale_pixels);

    return vtest_done();
}
