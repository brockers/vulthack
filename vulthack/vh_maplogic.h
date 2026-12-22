/* NetHack may be freely redistributed.  See license for details. */

#ifndef _vh_maplogic_h_
#define _vh_maplogic_h_

/*
 * What belongs on a map square, and which part of the screen a change to
 * it touches.  This needs neither SDL nor the game: vh_map.c asks the
 * game about a square, hands the answers over as a vh_square_facts, and
 * stores and draws what comes back.
 *
 * Tiles are plain numbers here.  The few that the decisions name
 * themselves come in a vh_square_tiles, so that this file does not need
 * the game's tables to know their numbers.
 */

/* what the glyph the game shows for a square is a picture of */
enum vh_glyph_kind {
    VH_GLYPH_OTHER,      /* part of the dungeon, or nothing */
    VH_GLYPH_MONSTER,
    VH_GLYPH_INVISIBLE,  /* the mark of a remembered unseen monster */
    VH_GLYPH_WARNING,
    VH_GLYPH_OBJECT,
    VH_GLYPH_TRAP,
    VH_GLYPH_ZAP,        /* the beam of a wand or spell */
    VH_GLYPH_EXPLOSION
};

/* the dungeon symbol a glyph stands for, as far as the decisions care */
enum vh_cmap_class {
    VH_CMAP_NONE,          /* the glyph is not a dungeon symbol */
    VH_CMAP_STONE,         /* solid stone, unexplored, blank */
    VH_CMAP_ROOM_FEATURE,  /* stairs, ladders, altar, grave, throne, sink, fountain */
    VH_CMAP_DOORWAY,       /* doors, iron bars, trees */
    VH_CMAP_EFFECT,        /* dig beam, camera flash, boomerang, resisted spell */
    VH_CMAP_POISONCLOUD,
    VH_CMAP_CLOUD,
    VH_CMAP_OTHER
};

/* the tiles the decisions name themselves */
typedef struct {
    int none;            /* nothing in this layer */
    int unmapped;        /* a square the hero knows nothing about */
    int floor_unseen;    /* a floor she knows is there but has not seen */
    int room_floor;
    int corridor_floor;
    int cloud;
    int hero_unseen;     /* the hero, when she cannot see herself */
    int invisible_mon;
    int bridge_west;     /* the end of a lowered drawbridge that lies to the west */
    int bridge_north;    /* the same, to the north */
} vh_square_tiles;

/* what the game says about a square */
typedef struct {
    int visible;         /* the hero sees the square with her eyes */
    int kind;            /* enum vh_glyph_kind of the glyph shown */
    int cmap_class;      /* enum vh_cmap_class of the glyph shown */
    int has_cmap;        /* the glyph stands for some dungeon symbol */
    int cmap_tile;       /* the tile of that symbol */
    int back_tile;       /* the tile of the dungeon feature that is really there */
    int glyph_is_back;   /* the glyph shown is that feature */
    int explosion_tile;  /* for VH_GLYPH_EXPLOSION */
    int mon_tile;        /* for VH_GLYPH_MONSTER and VH_GLYPH_WARNING */
    unsigned int attr;   /* special attributes of the glyph (pet, ...) */
    int hero_unseen;     /* the hero stands here and cannot see herself */
    int floor_obj_tile;  /* the top object lying here in view, or none */
    int glyph_obj_tile;  /* for VH_GLYPH_OBJECT */
    int seen_trap_tile;  /* a trap here that is known and in view, or none */

    int is_furniture;    /* the place is a fountain, an altar, stairs, ... */
    int is_tall;         /* a door, a raised drawbridge, iron bars or a tree:
                          * drawn with the furniture because of its height */
    int is_stone;        /* the place is solid stone */
    int is_room;         /* the place is room floor */
    int seen;            /* the hero has seen the place from some side */
    int waslit;          /* it was lit when she last saw it */

    int bridge_west;     /* a doorway, with a lowered drawbridge she has seen to the west */
    int bridge_north;    /* the same, to the north */
    int bridge_under_known; /* the game says what is under the bridge */
    int bridge_under_tile;  /* the tile of that: water, lava, ice or floor */
} vh_square_facts;

/* how dark a square is drawn */
enum {
    VH_SQUARE_LIT = 0,        /* in view */
    VH_SQUARE_REMEMBERED = 1,
    VH_SQUARE_DARK = 2        /* an unlit room floor, or never seen */
};

/* what is on a square: one tile for each layer */
typedef struct {
    int back;            /* floor, wall, water, ... */
    int furniture;
    int trap;
    int obj;
    int mon;
    int effect;          /* beams, explosions, clouds: on top of everything */
    int dark;            /* VH_SQUARE_LIT ... */
    unsigned int attr;   /* special attributes of the monster */
} vh_square;

/* what vh_square_decide worked out */
typedef struct {
    vh_square sq;
    int force;           /* the light changed: redraw even where the tiles did not */
    int set_west;        /* the back layer of the square to the west becomes under_tile */
    int set_north;       /* the same for the square to the north */
    int under_tile;
} vh_square_change;

extern void vh_square_decide(const vh_square_facts *facts,
                             const vh_square_tiles *tiles,
                             const vh_square *old, vh_square_change *change);


/* where a tile is drawn relative to its square, and how large it is */
typedef struct {
    int present;         /* 0: there is no tile */
    int xmod, ymod;
    int w, h;
} vh_tile_box;

enum vh_map_layer {
    VH_LAYER_BACK,
    VH_LAYER_MON,
    VH_LAYER_OTHER
};

/* how far outside the screen a square may be and still be redrawn */
#define VH_CLIPMARGIN 200

extern int vh_square_dirty_rect(int layer, int pixel_x, int pixel_y,
                                int screen_w, int screen_h,
                                const vh_tile_box *oldtile, const vh_tile_box *newtile,
                                int *tl_x, int *tl_y, int *br_x, int *br_y);

#endif
