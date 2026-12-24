/* NetHack may be freely redistributed.  See license for details. */

#ifndef _vh_maplogic_h_
#define _vh_maplogic_h_

#include <stdint.h>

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

/*
 * Tiles that stand for a kind of floor or wall.  Which picture is drawn
 * for them depends on the room and the place (vh_floor_tile,
 * vh_square_walls).
 */
enum special_tiles {
/* make sure all these are negative to prevent clashes with normal tile numbers */
    V_TILE_NONE = -1000,
    V_TILE_WALL_GENERIC,
    V_TILE_FLOOR_COBBLESTONE,
    V_TILE_FLOOR_ROUGH,
    V_TILE_FLOOR_WATER,
    V_TILE_FLOOR_ICE,
    V_TILE_FLOOR_LAVA,
    V_TILE_FLOOR_ROUGH_LIT,
    V_TILE_FLOOR_AIR,
    V_TILE_FLOOR_DARK
};


/* a floor style: a pattern of x by y tiles that repeats across the floor */
struct fstyles {
    int x;
    int y;
    int * array;
};

struct walls {
    int north;
    int east;
    int south;
    int west;
};

struct fedges {
    int dir[12];
};


enum floorstyles {
    V_FLOOR_COBBLESTONE,
    V_FLOOR_ROUGH,
    V_FLOOR_CERAMIC,
    V_FLOOR_LAVA,
    V_FLOOR_WATER,
    V_FLOOR_ICE,
    V_FLOOR_MURAL,
    V_FLOOR_MURAL2,
    V_FLOOR_CARPET,
    V_FLOOR_MOSS_COVERED,
    V_FLOOR_MARBLE,
    V_FLOOR_ROUGH_LIT,
    V_FLOOR_AIR,
    V_FLOOR_DARK,
    V_FLOOR_STYLE_MAX
};

enum flooredges {
    V_FLOOR_EDGE_COBBLESTONE,
    V_FLOOR_EDGE_MAX
};

enum wallstyles {
    V_WALL_BRICK,
    V_WALL_BRICK_BANNER,
    V_WALL_BRICK_PAINTING,
    V_WALL_BRICK_POCKET,
    V_WALL_BRICK_PILLAR,
    V_WALL_MARBLE,
    V_WALL_VINE_COVERED,
    V_WALL_STUCCO,
    V_WALL_ROUGH,
    V_WALL_DARK,
    V_WALL_LIGHT,
    V_WALL_STYLE_MAX
};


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
    int hero_tile;       /* the hero's own tile if she stands here in view
                          * and can see herself, or none */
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


/*
 * Drawing the level.  vh_draw_level in vh_map.c goes over the squares in
 * view twice, floors first and what stands on them second, and asks here
 * which tiles to draw for each square, in which order.
 */

/* the map's layers, each indexed [y][x]; column 0 is not part of the map */
typedef struct {
    int width, height;
    int **back, **furniture, **trap, **obj, **mon, **effect;
    unsigned int **attr;     /* special attributes of the monster */
    char **dark;             /* VH_SQUARE_LIT ... */
    char **room;             /* number of the room the square is in, 0: none */
    unsigned char **deco;    /* carpets and murals: style + 1 in the high
                              * four bits, position in it in the low four */
    struct walls **wall;     /* the wall tiles worked out for each square */
    struct fedges **edge;    /* and the floor edges */
    int **glyph;             /* the game's glyph of the square */
    char **minimap;          /* what the minimap shows now, enum vh_minimap_sym */
} vh_mapview;

extern int vh_mapview_alloc(vh_mapview *map, int width, int height);
extern void vh_mapview_reset(const vh_mapview *map, int unmapped, int glyph);
extern void vh_mapview_free(vh_mapview *map);

/* The part of the map window that has to be drawn again: from (tl_x, tl_y)
 * to (br_x, br_y).  Changed squares add their rectangles to it. */
typedef struct {
    int tl_x, tl_y, br_x, br_y;
} vh_cliprect;

extern void vh_clip_reset(vh_cliprect *clip);
extern void vh_clip_add(vh_cliprect *clip, int tl_x, int tl_y, int br_x, int br_y);
extern int vh_clip_for_draw(vh_cliprect *clip, int win_x, int win_y,
                            int win_w, int win_h, int everything);

/* what the choice of styles needs to know about the level */
typedef struct {
    int rogue;               /* the Rogue tribute level */
    int mines;               /* in the Gnomish Mines */
    int nroom;               /* number of rooms; 0 on a maze level */
    int dlevel;              /* depth */
} vh_level_info;

/* the style tables and the tiles the level drawing names itself */
typedef struct {
    const struct walls *walls;    /* indexed by enum wallstyles */
    const struct fedges *edges;   /* indexed by enum flooredges */
    const struct fstyles *floors; /* indexed by enum floorstyles */
    int unmapped;
    int floor_unseen;
    int off_map;             /* drawn beyond the edge of the map */
    int highlight;           /* the frame around the square under the pointer */
} vh_level_tiles;

/* one tile to draw on a square */
typedef struct {
    int tile;
    int shade;               /* VH_SQUARE_LIT ... */
    int pet;                 /* a monster that is the hero's pet */
} vh_draw_op;

/* the most tiles one pass draws on a square */
#define VH_MAX_SQUARE_OPS 16

extern int vh_room_index(const vh_level_info *info, const vh_mapview *map, int x, int y);
extern int vh_wall_style(const vh_level_info *info, const vh_level_tiles *tiles,
                         const vh_mapview *map, int floortype,
                         int wallx, int wally, int floorx, int floory);
extern int vh_floor_style(const vh_level_info *info, const vh_mapview *map,
                          int floortype, int x, int y);
extern int vh_floor_tile(const vh_level_info *info, const vh_level_tiles *tiles,
                         const vh_mapview *map, int tile, int x, int y);
extern void vh_square_walls(const vh_level_info *info, const vh_level_tiles *tiles,
                            const vh_mapview *map, int x, int y, int seen);
extern void vh_square_edges(const vh_level_tiles *tiles, const vh_mapview *map,
                            int x, int y);

extern void vh_level_view_range(int win_w, int win_h, int *rows, int *diff, int *sum);
extern int vh_level_floor_pass(const vh_level_info *info, const vh_level_tiles *tiles,
                               const vh_mapview *map, int x, int y, int seen,
                               int highlight_x, int highlight_y, vh_draw_op *ops);
extern int vh_level_upper_pass(const vh_level_tiles *tiles, const vh_mapview *map,
                               int x, int y, unsigned int pet_attr, vh_draw_op *ops);

/* a room of the level: its corners, both included */
typedef struct {
    int lx, ly, hx, hy;
} vh_room;

extern void vh_level_decorate(const vh_level_tiles *tiles, const vh_mapview *map,
                              const vh_room *rooms, int nroom,
                              int num_decors, int decorate);


/* ---- the minimap ---- */

/* what a square is shown as on the minimap */
enum vh_minimap_sym {
    VH_MM_NONE,
    VH_MM_FLOOR,
    VH_MM_STAIRS,
    VH_MM_DOOR,
    VH_MM_YOU,
    VH_MM_PET,
    VH_MM_MONSTER,
    VH_MM_MAX
};

/* the tiles the minimap tells apart */
#define VH_MM_STAIR_TILES 2
#define VH_MM_DOOR_TILES 8
typedef struct {
    int unmapped;
    int stairs[VH_MM_STAIR_TILES];
    int doors[VH_MM_DOOR_TILES];     /* doors and drawbridges */
    int portal;                      /* the trap shown like stairs */
    unsigned int pet_attr;           /* the attribute bit of a pet */
} vh_minimap_tiles;

/* Square (x, y) of the map is drawn at (2x - 2y, x + y) from this point of
 * the minimap's window, as a symbol three pixels wide and two high. */
#define VH_MINIMAP_X0 46
#define VH_MINIMAP_Y0 6

extern int vh_minimap_sym(const vh_minimap_tiles *tiles, const vh_mapview *map,
                          int x, int y, int hero_x, int hero_y);
extern void vh_minimap_pos(int x, int y, int *px, int *py);

/* The minimap is drawn at one size and shown enlarged by a whole factor
 * that depends on the width of the game's screen. */
extern int vh_minimap_scale(int screen_w, int picture_w);
extern void vh_scale_pixels(const uint32_t *src, int src_w, int src_h, int src_pitch,
                            uint32_t *dst, int dst_pitch, int scale);

#endif
