/* NetHack may be freely redistributed.  See license for details. */

/*
 * What belongs on a map square, and which part of the screen a change to
 * it touches.  See vh_maplogic.h.  Nothing here may use SDL or the game.
 */

#include <stdlib.h>
#include <string.h>

#include "vh_maplogic.h"
#include "vh_util.h"


/* The floor under something that is shown on a square the hero knows
 * nothing about: if the place is not solid stone there must be a floor,
 * but she has not seen which. */
static void vh_square_floor_guess(const vh_square_facts *f, const vh_square_tiles *t,
                                  vh_square *sq)
{
    if (sq->back == t->unmapped && !f->is_stone)
        sq->back = t->floor_unseen;
}


/* furniture and floor from the dungeon feature that is really there */
static void vh_square_from_back(const vh_square_facts *f, const vh_square_tiles *t,
                                vh_square *sq)
{
    if (f->is_furniture)
    {
        /* furniture is only found in rooms */
        sq->furniture = f->back_tile;
        sq->back = t->room_floor;
    }
    else if (f->is_tall)
    {
        sq->furniture = f->back_tile;
        sq->back = t->corridor_floor;
    }
    else
    {
        sq->furniture = t->none;
        sq->back = f->back_tile;
    }
}


/* a square the hero sees with her eyes */
static void vh_square_in_view(const vh_square_facts *f, const vh_square_tiles *t,
                              vh_square *sq)
{
    /* special effects happen during the player's turn and lie on top of
     * everything else */
    if (f->kind == VH_GLYPH_ZAP)
        sq->effect = f->cmap_tile;
    else if (f->kind == VH_GLYPH_EXPLOSION)
        sq->effect = f->explosion_tile;
    else if (f->cmap_class == VH_CMAP_EFFECT)
        sq->effect = f->cmap_tile;
    else if (f->cmap_class == VH_CMAP_POISONCLOUD)
        sq->effect = t->cloud;

    /* The game shows one glyph for a square, and there may be a monster,
     * an object, a trap and a floor on it.  The glyph is relied on for
     * the monster, which nothing covers; the rest is looked up. */
    if (f->hero_unseen)
    {
        /* the game shows no glyph for a hero who cannot see herself */
        sq->mon = t->hero_unseen;
        sq->attr = 0;   /* she is not her own pet */
    }
    else if (f->kind == VH_GLYPH_MONSTER || f->kind == VH_GLYPH_WARNING)
    {
        sq->mon = f->mon_tile;
        sq->attr = f->attr;
    }
    else if (f->kind == VH_GLYPH_INVISIBLE)
    {
        sq->mon = t->invisible_mon;
        sq->attr = f->attr;
    }
    else if (f->hero_tile != t->none &&
             (f->cmap_class == VH_CMAP_POISONCLOUD ||
              (f->cmap_class == VH_CMAP_CLOUD && !f->glyph_is_back)))
    {
        /* For a square in a cloud of gas the game shows the cloud, and
         * not the hero who stands in it.  She is drawn all the same,
         * with the cloud on top. */
        sq->mon = f->hero_tile;
        sq->attr = 0;
    }
    else if (sq->effect == t->none)
        /* an effect may hide a monster for a moment: keep it then */
        sq->mon = t->none;

    /* an object lying here; a thrown or kicked one is only in the glyph */
    sq->obj = (f->floor_obj_tile != t->none) ? f->floor_obj_tile : f->glyph_obj_tile;

    sq->trap = f->seen_trap_tile;

    /* Furniture is kept apart from floors and walls, so that it can
     * stand on any kind of floor. */
    if (f->cmap_class == VH_CMAP_ROOM_FEATURE)
    {
        /* the feature, or a mimic pretending to be it */
        sq->furniture = f->cmap_tile;
        sq->back = t->room_floor;
    }
    else if (f->is_furniture)
    {
        sq->furniture = f->back_tile;
        sq->back = t->room_floor;
    }
    else if (f->cmap_class == VH_CMAP_DOORWAY)
    {
        sq->furniture = f->cmap_tile;
        sq->back = t->corridor_floor;
    }
    else if (f->is_tall)
    {
        sq->furniture = f->back_tile;
        sq->back = t->corridor_floor;
    }
    else
    {
        sq->furniture = t->none;
        sq->back = f->back_tile;
        if (sq->effect == t->none && f->cmap_class == VH_CMAP_CLOUD && !f->glyph_is_back)
            sq->effect = t->cloud;
    }

    /* what she sees is not dark */
    sq->dark = VH_SQUARE_LIT;
}


/* a square the hero does not see: it is shown from memory or by some
 * magic, or a saved game is being restored */
static void vh_square_out_of_view(const vh_square_facts *f, const vh_square_tiles *t,
                                  vh_square *sq)
{
    /* a monster that is seen here is shown again explicitly */
    sq->mon = t->none;

    switch (f->kind)
    {
        case VH_GLYPH_MONSTER:
            sq->mon = f->mon_tile;
            sq->attr = f->attr;
            /* seen by telepathy where nothing is explored */
            vh_square_floor_guess(f, t, sq);
            break;

        case VH_GLYPH_INVISIBLE:
            sq->mon = t->invisible_mon;
            sq->attr = f->attr;
            break;

        case VH_GLYPH_WARNING:
            sq->mon = f->mon_tile;
            vh_square_floor_guess(f, t, sq);
            break;

        case VH_GLYPH_OBJECT:
            sq->obj = f->glyph_obj_tile;
            vh_square_floor_guess(f, t, sq);
            break;

        case VH_GLYPH_TRAP:
            /* traps are not seen by magic: this is a level being loaded */
            sq->trap = f->cmap_tile;
            if (sq->back == t->unmapped)
                sq->back = t->floor_unseen;
            break;

        default:
            if (!f->has_cmap)
                break;

            /* the game shows the dungeon itself, so nothing lies here */
            sq->obj = t->none;
            sq->trap = t->none;

            /* the place may be furniture while a dark room shows stone */
            if (f->is_furniture && f->cmap_class != VH_CMAP_STONE)
            {
                sq->furniture = f->cmap_tile;
                sq->back = t->room_floor;
            }
            else if (f->is_tall && f->cmap_class != VH_CMAP_STONE)
            {
                sq->furniture = f->back_tile;
                sq->back = t->corridor_floor;
            }
            else
            {
                sq->furniture = t->none;
                sq->back = f->cmap_tile;
            }
            break;
    }

    /* after a restore there are glyphs for objects, traps and so on
     * whose floor the hero knows although she does not see it now */
    if (f->seen && sq->back == t->floor_unseen)
        vh_square_from_back(f, t, sq);

    /* unlit room floor */
    if ((!f->waslit && sq->back == t->room_floor) ||
        (f->is_room && sq->back == t->unmapped && f->seen))
    {
        sq->back = t->room_floor;
        sq->dark = VH_SQUARE_DARK;
    }
    else
        sq->dark = VH_SQUARE_REMEMBERED;
}


/* Work out what is on a square from what the game says about it (facts)
 * and what was on it before (old).  Layers that the facts say nothing
 * about keep what they had. */
void vh_square_decide(const vh_square_facts *facts, const vh_square_tiles *tiles,
                      const vh_square *old, vh_square_change *change)
{
    vh_square *sq = &change->sq;

    *sq = *old;

    /* an effect lasts until the square is next shown: a beam must not
     * stay on the screen when the flash that came with it blinds the hero */
    sq->effect = tiles->none;

    if (facts->visible)
        vh_square_in_view(facts, tiles, sq);
    else
        vh_square_out_of_view(facts, tiles, sq);

    change->force = (sq->dark != old->dark);

    /* A lowered drawbridge is drawn from the doorway at its end, so that
     * it does not begin in the middle of the moat; the square it spans
     * shows what is under it. */
    change->set_west = change->set_north = 0;
    change->under_tile = tiles->none;

    if (facts->bridge_west)
    {
        sq->furniture = tiles->bridge_west;
        change->set_west = facts->bridge_under_known;
    }

    if (facts->bridge_north)
    {
        sq->furniture = tiles->bridge_north;
        change->set_north = facts->bridge_under_known;
    }

    if (change->set_west || change->set_north)
        change->under_tile = facts->bridge_under_tile;
}


static void vh_box_union(const vh_tile_box *box, int *tl_x, int *tl_y, int *br_x, int *br_y)
{
    if (!box || !box->present)
        return;

    if (box->xmod < *tl_x) *tl_x = box->xmod;
    if (box->ymod < *tl_y) *tl_y = box->ymod;
    if (box->xmod + box->w > *br_x) *br_x = box->xmod + box->w;
    if (box->ymod + box->h > *br_y) *br_y = box->ymod + box->h;
}


/* One layer of the square that is drawn at pixel_x, pixel_y has changed
 * from oldtile to newtile: which part of the screen has to be redrawn?
 * Returns 0, and leaves the rectangle alone, if the square is too far
 * outside the screen to matter.  The rectangle covers both tiles and the
 * square's own point; it may reach beyond the screen. */
int vh_square_dirty_rect(int layer, int pixel_x, int pixel_y,
                         int screen_w, int screen_h,
                         const vh_tile_box *oldtile, const vh_tile_box *newtile,
                         int *tl_x, int *tl_y, int *br_x, int *br_y)
{
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;

    if (pixel_x < -VH_CLIPMARGIN || pixel_y < -VH_CLIPMARGIN ||
        pixel_x > screen_w + VH_CLIPMARGIN || pixel_y > screen_h + VH_CLIPMARGIN)
        return 0;

    if (layer == VH_LAYER_BACK)
    {
        /* floor tiles are placeholders until the level is drawn, when
         * walls may be added to them: allow for a wall's height */
        x0 = -56;
        y0 = -100;
        x1 = 56;
        y1 = 22;
    }
    else
    {
        vh_box_union(oldtile, &x0, &y0, &x1, &y1);
        vh_box_union(newtile, &x0, &y0, &x1, &y1);

        if (layer == VH_LAYER_MON)
            /* the heart drawn above a pet */
            y0 -= 10;
    }

    *tl_x = pixel_x + x0;
    *tl_y = pixel_y + y0;
    *br_x = pixel_x + x1;
    *br_y = pixel_y + y1;
    return 1;
}



/*
 * Drawing the level
 */

/* The number of the room a square is in.  It only serves to pick a look
 * for the room, so where there are no rooms any number will do as long as
 * it is always the same one: the depth gives maze levels some variety. */
int vh_room_index(const vh_level_info *info, const vh_mapview *map, int x, int y)
{
    int rindex;

    if (info->nroom == 0)
        return info->dlevel;

    /* the Mines would be a patchwork otherwise */
    if (info->mines)
        return info->dlevel + info->nroom;

    rindex = map->room[y][x];
    if (!rindex)
        return info->dlevel + info->nroom;

    return rindex;
}


/* The style (enum wallstyles) of the side of the wall at wallx, wally that
 * faces the floor of kind floortype at floorx, floory. */
int vh_wall_style(const vh_level_info *info, const vh_level_tiles *tiles,
                  const vh_mapview *map, int floortype,
                  int wallx, int wally, int floorx, int floory)
{
    if (info->rogue)
        return V_WALL_LIGHT;

    if (floortype == V_TILE_FLOOR_ROUGH || floortype == V_TILE_FLOOR_ROUGH_LIT)
        return V_WALL_ROUGH;

    if (floortype == tiles->floor_unseen || floortype == V_TILE_FLOOR_COBBLESTONE)
    {
        switch (vh_room_index(info, map, floorx, floory) % 4)
        {
            case 0: return V_WALL_STUCCO;
            /* brick walls get a banner, a painting, ... here and there */
            case 1: return V_WALL_BRICK + ((wally*wallx + wally + wallx) % 5);
            case 2: return V_WALL_VINE_COVERED;
            case 3: return V_WALL_MARBLE;
        }
    }

    return V_WALL_BRICK;
}


/* the style (enum floorstyles) of a floor of kind floortype at x, y */
int vh_floor_style(const vh_level_info *info, const vh_mapview *map,
                   int floortype, int x, int y)
{
    if (info->rogue)
        return V_FLOOR_DARK;

    switch (floortype)
    {
        case V_TILE_FLOOR_ROUGH:     return V_FLOOR_ROUGH;
        case V_TILE_FLOOR_ROUGH_LIT: return V_FLOOR_ROUGH_LIT;
        case V_TILE_FLOOR_COBBLESTONE:
            switch (vh_room_index(info, map, x, y) % 4)
            {
                case 0: return V_FLOOR_CERAMIC;
                case 1: return V_FLOOR_COBBLESTONE;
                case 2: return V_FLOOR_MOSS_COVERED;
                case 3: return V_FLOOR_MARBLE;
            }
            return V_FLOOR_COBBLESTONE;
        case V_TILE_FLOOR_WATER:     return V_FLOOR_WATER;
        case V_TILE_FLOOR_ICE:       return V_FLOOR_ICE;
        case V_TILE_FLOOR_AIR:       return V_FLOOR_AIR;
        case V_TILE_FLOOR_LAVA:      return V_FLOOR_LAVA;
        case V_TILE_FLOOR_DARK:      return V_FLOOR_DARK;
        default:                     return V_FLOOR_COBBLESTONE;
    }
}


/* The tile to draw for a floor of kind tile (V_TILE_FLOOR_...) at x, y: a
 * piece of the carpet or mural that lies there, or else the piece of the
 * floor style's pattern that falls on this square. */
int vh_floor_tile(const vh_level_info *info, const vh_level_tiles *tiles,
                  const vh_mapview *map, int tile, int x, int y)
{
    const struct fstyles *style;
    unsigned char deco = map->deco[y][x];

    if (deco && tile == V_TILE_FLOOR_COBBLESTONE)
        return tiles->floors[(deco >> 4) - 1].array[deco & 0x0F];

    style = &tiles->floors[vh_floor_style(info, map, tile, x, y)];
    return style->array[style->x * (y % style->y) + (x % style->x)];
}


/* is this a floor of some kind, that a wall beside it shows a face to? */
static int vh_back_is_open(const vh_level_tiles *tiles, int back)
{
    return back != V_TILE_WALL_GENERIC && back != tiles->unmapped;
}


static void vh_walls_clear(struct walls *wall)
{
    wall->west = wall->north = wall->east = wall->south = V_TILE_NONE;
}


static void vh_edges_clear(struct fedges *edge)
{
    int i;

    for (i = 0; i < 12; i++)
        edge->dir[i] = V_TILE_NONE;
}


/* Work out the faces of the wall (or solid rock) at x, y: it shows one to
 * every side on which there is floor, in the style of that floor's room.
 * A wall the hero has not seen keeps the faces it had. */
void vh_square_walls(const vh_level_info *info, const vh_level_tiles *tiles,
                     const vh_mapview *map, int x, int y, int seen)
{
    struct walls *wall = &map->wall[y][x];
    int style;

    if (!seen)
        return;

    vh_walls_clear(wall);

    if (x > 0 && vh_back_is_open(tiles, map->back[y][x - 1]))
    {
        style = vh_wall_style(info, tiles, map, map->back[y][x - 1], x, y, x - 1, y);
        wall->west = tiles->walls[style].west;
    }

    if (y > 0 && vh_back_is_open(tiles, map->back[y - 1][x]))
    {
        style = vh_wall_style(info, tiles, map, map->back[y - 1][x], x, y, x, y - 1);
        wall->north = tiles->walls[style].north;
    }

    if (x < map->width - 1 && vh_back_is_open(tiles, map->back[y][x + 1]))
    {
        style = vh_wall_style(info, tiles, map, map->back[y][x + 1], x, y, x + 1, y);
        wall->east = tiles->walls[style].east;
    }

    if (y < map->height - 1 && vh_back_is_open(tiles, map->back[y + 1][x]))
    {
        style = vh_wall_style(info, tiles, map, map->back[y + 1][x], x, y, x, y + 1);
        wall->south = tiles->walls[style].south;
    }
}


/* is there an edge between a floor of kind tile and its neighbour? */
static int vh_edge_between(int tile, int other)
{
    if (tile == other)
        return 0;

    /* ice is frozen water: no border between the two */
    if ((tile == V_TILE_FLOOR_WATER && other == V_TILE_FLOOR_ICE) ||
        (tile == V_TILE_FLOOR_ICE && other == V_TILE_FLOOR_WATER))
        return 0;

    return 1;
}


/* Work out the edges of the water, ice, lava or air at x, y: a straight
 * piece on every side where something else begins (0-3: west, north,
 * east, south), a corner piece where two of those meet (4-7), and one
 * where only the square diagonally across is something else (8-11).
 * Nothing is looked up beyond the rim of the map, nor from row 0 or
 * column 0. */
void vh_square_edges(const vh_level_tiles *tiles, const vh_mapview *map, int x, int y)
{
    static const int s_dx[4] = { -1, 0, 1, 0 }, s_dy[4] = { 0, -1, 0, 1 };
    static const int d_dx[4] = { -1, -1, 1, 1 }, d_dy[4] = { 1, -1, -1, 1 };
    const struct fedges *style = &tiles->edges[V_FLOOR_EDGE_COBBLESTONE];
    struct fedges *edge = &map->edge[y][x];
    int tile = map->back[y][x];
    int i;

    int inside = (x > 0 && y > 0 && x < map->width - 1 && y < map->height - 1);

    vh_edges_clear(edge);

    if (x <= 0 || y <= 0)
        return;

    for (i = 0; i < 4; i++)
        if (x + s_dx[i] < map->width && y + s_dy[i] < map->height &&
            vh_edge_between(tile, map->back[y + s_dy[i]][x + s_dx[i]]))
            edge->dir[i] = style->dir[i];

    for (i = 4; i < 8; i++)
        if (edge->dir[(i + 3) % 4] != V_TILE_NONE && edge->dir[i % 4] != V_TILE_NONE)
            edge->dir[i] = style->dir[i];

    for (i = 8; i < 12; i++)
        if (edge->dir[(i + 3) % 4] == V_TILE_NONE && edge->dir[i % 4] == V_TILE_NONE &&
            inside &&
            vh_edge_between(tile, map->back[y + d_dy[i % 4]][x + d_dx[i % 4]]))
            edge->dir[i] = style->dir[i];
}


/* Which squares does a map window of this size show?  The view is a
 * diamond of squares around the one in its middle.  With i and j the
 * distance in rows and columns from that square, the squares to draw are
 *     for (i = -rows; i <= rows; i++)
 *         for (j = diff + i; j + i <= sum; j++)
 * which covers the window and a margin for tall tiles just outside it.
 * It is a triangle, not the window's shape: it also takes in squares
 * beyond the top right corner that are not seen. */
void vh_level_view_range(int win_w, int win_h, int *rows, int *diff, int *sum)
{
    int cx = win_w / 2, cy = win_h / 2;
    int tr_x, tr_y;

    /* the square in the top right corner */
    tr_x = (-V_MAP_YMOD * (cx + 50) + V_MAP_XMOD * (cy + 50) +
            V_MAP_XMOD * V_MAP_YMOD) / (2 * V_MAP_XMOD * V_MAP_YMOD);
    tr_y = (V_MAP_YMOD * (cx + 50) + V_MAP_XMOD * (cy + 50) +
            V_MAP_XMOD * V_MAP_YMOD) / (2 * V_MAP_XMOD * V_MAP_YMOD);

    *rows = tr_y;
    /* without the +-1 small corners within the viewport are not drawn */
    *diff = tr_x - tr_y - 1;
    *sum = tr_x + tr_y + 1;
}


static int vh_op_add(vh_draw_op *ops, int n, int tile, int shade, int pet)
{
    /* there is no picture for a negative tile */
    if (tile < 0)
        return n;

    ops[n].tile = tile;
    ops[n].shade = shade;
    ops[n].pet = pet;
    return n + 1;
}


/* First pass over the squares in view: the floor.  Puts the tiles to draw
 * on the square x, y into ops, bottom one first, and returns how many
 * (at most VH_MAX_SQUARE_OPS).  It also works out the square's walls and
 * floor edges, which stay in the map for the second pass.  seen: the hero
 * has seen the place.  highlight_x, highlight_y: the square to put a
 * frame around, -1 for none. */
int vh_level_floor_pass(const vh_level_info *info, const vh_level_tiles *tiles,
                        const vh_mapview *map, int x, int y, int seen,
                        int highlight_x, int highlight_y, vh_draw_op *ops)
{
    int back, tile, shade = VH_SQUARE_LIT, i, n = 0;

    if (x < 1 || x >= map->width || y < 0 || y >= map->height)
        return vh_op_add(ops, n, tiles->off_map, VH_SQUARE_LIT, 0);

    back = map->back[y][x];

    /* Walls are cleared wherever none are set: after amnesia, or when a
     * secret door is found, a square that had them has them no longer. */
    if (back == V_TILE_WALL_GENERIC || back == tiles->unmapped)
        vh_square_walls(info, tiles, map, x, y, seen);
    else
        vh_walls_clear(&map->wall[y][x]);

    /* The same for edges: a pool that a fireball dries out is a pit, and
     * must not keep the pool's edges. */
    if (back == V_TILE_FLOOR_WATER || back == V_TILE_FLOOR_ICE ||
        back == V_TILE_FLOOR_LAVA || back == V_TILE_FLOOR_AIR)
        vh_square_edges(tiles, map, x, y);
    else
        vh_edges_clear(&map->edge[y][x]);

    tile = back;
    if (tile >= V_TILE_FLOOR_COBBLESTONE && tile <= V_TILE_FLOOR_DARK)
    {
        tile = vh_floor_tile(info, tiles, map, tile, x, y);
        shade = map->dark[y][x];
    }
    else if (tile == V_TILE_NONE || tile == V_TILE_WALL_GENERIC)
        tile = tiles->unmapped;

    n = vh_op_add(ops, n, tile, shade, 0);

    /* nothing lies on what is not mapped */
    if (tile == tiles->unmapped)
        return n;

    if (x == highlight_x && y == highlight_y)
        n = vh_op_add(ops, n, tiles->highlight, VH_SQUARE_LIT, 0);

    for (i = 0; i < 12; i++)
        n = vh_op_add(ops, n, map->edge[y][x].dir[i], VH_SQUARE_LIT, 0);

    return n;
}


/* Second pass: what stands on the floor.  The faces of a wall that look
 * away from the viewer come first, then furniture, trap, object, monster
 * and effect, then the faces that look towards the viewer.  A wall face
 * is as dark as the floor it looks onto.  pet_attr: the attribute bit of
 * a pet that is to be marked, 0 to mark none.  Returns the number of
 * tiles put into ops, as vh_level_floor_pass does. */
int vh_level_upper_pass(const vh_level_tiles *tiles, const vh_mapview *map,
                        int x, int y, unsigned int pet_attr, vh_draw_op *ops)
{
    const struct walls *wall;
    int n = 0;

    if (x < 1 || x >= map->width || y < 0 || y >= map->height)
        return 0;

    wall = &map->wall[y][x];

    if (x > 1)
        n = vh_op_add(ops, n, wall->west, map->dark[y][x - 1], 0);
    if (y > 1)
        n = vh_op_add(ops, n, wall->north, map->dark[y - 1][x], 0);

    /* an object may be shown where nothing else is known */
    if (map->back[y][x] != tiles->unmapped || map->obj[y][x] != V_TILE_NONE)
    {
        n = vh_op_add(ops, n, map->furniture[y][x], VH_SQUARE_LIT, 0);
        n = vh_op_add(ops, n, map->trap[y][x], VH_SQUARE_LIT, 0);
        n = vh_op_add(ops, n, map->obj[y][x], VH_SQUARE_LIT, 0);
        n = vh_op_add(ops, n, map->mon[y][x], VH_SQUARE_LIT,
                      (map->attr[y][x] & pet_attr) != 0);
        n = vh_op_add(ops, n, map->effect[y][x], VH_SQUARE_LIT, 0);
    }

    if (y < map->height - 1)
        n = vh_op_add(ops, n, wall->south, map->dark[y + 1][x], 0);
    if (x < map->width - 1)
        n = vh_op_add(ops, n, wall->east, map->dark[y][x + 1], 0);

    return n;
}


/************************************************************
 * the map's layers and the part of them to draw again
 ************************************************************/

static void *vh_grid_alloc(int width, int height, size_t size)
{
    void **rows = calloc(height, sizeof(void *));
    int y;

    if (!rows)
        return NULL;

    for (y = 0; y < height; y++)
        if (!(rows[y] = calloc(width, size)))
        {
            while (y-- > 0)
                free(rows[y]);
            free(rows);
            return NULL;
        }

    return rows;
}


static void vh_grid_free(void *grid, int height)
{
    void **rows = grid;
    int y;

    if (!rows)
        return;
    for (y = 0; y < height; y++)
        free(rows[y]);
    free(rows);
}


/* Make the layers of a map of the given size.  They are zeroed; call
 * vh_mapview_reset to make them a level nothing is known of.  Returns 0,
 * with nothing allocated, if there is not enough memory. */
int vh_mapview_alloc(vh_mapview *map, int width, int height)
{
    memset(map, 0, sizeof(*map));
    map->width = width;
    map->height = height;

    map->back = vh_grid_alloc(width, height, sizeof(int));
    map->furniture = vh_grid_alloc(width, height, sizeof(int));
    map->trap = vh_grid_alloc(width, height, sizeof(int));
    map->obj = vh_grid_alloc(width, height, sizeof(int));
    map->mon = vh_grid_alloc(width, height, sizeof(int));
    map->effect = vh_grid_alloc(width, height, sizeof(int));
    map->attr = vh_grid_alloc(width, height, sizeof(unsigned int));
    map->dark = vh_grid_alloc(width, height, sizeof(char));
    map->room = vh_grid_alloc(width, height, sizeof(char));
    map->deco = vh_grid_alloc(width, height, sizeof(unsigned char));
    map->wall = vh_grid_alloc(width, height, sizeof(struct walls));
    map->edge = vh_grid_alloc(width, height, sizeof(struct fedges));
    map->glyph = vh_grid_alloc(width, height, sizeof(int));
    map->minimap = vh_grid_alloc(width, height, sizeof(char));

    if (!map->back || !map->furniture || !map->trap || !map->obj ||
        !map->mon || !map->effect || !map->attr || !map->dark ||
        !map->room || !map->deco || !map->wall || !map->edge ||
        !map->glyph || !map->minimap)
    {
        vh_mapview_free(map);
        return 0;
    }

    return 1;
}


/* Make the map one of a level nothing is known of: every square is
 * unmapped, dark and empty, in no room, with the given glyph. */
void vh_mapview_reset(const vh_mapview *map, int unmapped, int glyph)
{
    int x, y;

    for (y = 0; y < map->height; y++)
        for (x = 0; x < map->width; x++)
        {
            map->back[y][x] = unmapped;
            map->furniture[y][x] = V_TILE_NONE;
            map->trap[y][x] = V_TILE_NONE;
            map->obj[y][x] = V_TILE_NONE;
            map->mon[y][x] = V_TILE_NONE;
            map->effect[y][x] = V_TILE_NONE;
            map->attr[y][x] = 0;
            map->dark[y][x] = VH_SQUARE_DARK;
            map->room[y][x] = 0;
            map->deco[y][x] = 0;
            vh_walls_clear(&map->wall[y][x]);
            vh_edges_clear(&map->edge[y][x]);
            map->glyph[y][x] = glyph;
            map->minimap[y][x] = VH_MM_NONE;
        }
}


void vh_mapview_free(vh_mapview *map)
{
    vh_grid_free(map->back, map->height);
    vh_grid_free(map->furniture, map->height);
    vh_grid_free(map->trap, map->height);
    vh_grid_free(map->obj, map->height);
    vh_grid_free(map->mon, map->height);
    vh_grid_free(map->effect, map->height);
    vh_grid_free(map->attr, map->height);
    vh_grid_free(map->dark, map->height);
    vh_grid_free(map->room, map->height);
    vh_grid_free(map->deco, map->height);
    vh_grid_free(map->wall, map->height);
    vh_grid_free(map->edge, map->height);
    vh_grid_free(map->glyph, map->height);
    vh_grid_free(map->minimap, map->height);
    memset(map, 0, sizeof(*map));
}


/* nothing to draw again */
void vh_clip_reset(vh_cliprect *clip)
{
    clip->tl_x = 999999;
    clip->tl_y = 999999;
    clip->br_x = 0;
    clip->br_y = 0;
}


/* make the rectangle cover this one too */
void vh_clip_add(vh_cliprect *clip, int tl_x, int tl_y, int br_x, int br_y)
{
    if (tl_x < clip->tl_x)
        clip->tl_x = tl_x;
    if (tl_y < clip->tl_y)
        clip->tl_y = tl_y;
    if (br_x > clip->br_x)
        clip->br_x = br_x;
    if (br_y > clip->br_y)
        clip->br_y = br_y;
}


/* The rectangle to draw in when the map window, at (win_x, win_y), is
 * drawn.  With everything set (the view moved, or the hero is engulfed)
 * that is the window.  Otherwise it is what was collected, which is
 * widened to the window as well: see TODO.md, the walls of a square depend
 * on its neighbours.  Returns 0 if it is beside the window. */
int vh_clip_for_draw(vh_cliprect *clip, int win_x, int win_y,
                     int win_w, int win_h, int everything)
{
    if (everything)
    {
        clip->tl_x = win_x;
        clip->tl_y = win_y;
        clip->br_x = win_x + win_w;
        clip->br_y = win_y + win_h;
    }
    else
        vh_clip_add(clip, 0, 0, win_x + win_w - 1, win_y + win_h - 1);

    return clip->tl_x < win_x + win_w && clip->tl_y < win_y + win_h;
}


/************************************************************
 * rooms, carpets and murals
 ************************************************************/

/* is the room a rectangle that lies on the map? */
static int vh_room_on_map(const vh_mapview *map, const vh_room *r)
{
    return r->lx >= 0 && r->ly >= 0 && r->lx <= r->hx && r->ly <= r->hy &&
           r->hx < map->width && r->hy < map->height;
}


/* Put a decoration of the given style into the room, below the ones that
 * are there already.  Returns 0 if it does not fit. */
static int vh_room_add_deco(const vh_level_tiles *tiles, const vh_mapview *map,
                            const vh_room *r, int style)
{
    int width = tiles->floors[style].x;
    int height = tiles->floors[style].y;
    int ly = r->ly;
    int old, j, k;

    while (ly <= r->hy && (old = map->deco[ly][r->lx] >> 4) != 0)
    {
        if (tiles->floors[old - 1].y < 1)
            return 0;
        ly += tiles->floors[old - 1].y;
    }

    if (width < 1 || height < 1 ||
        r->hx - r->lx + 1 < width || r->hy - ly + 1 < height)
        return 0;

    for (j = 0; j < height; j++)
        for (k = 0; k < width; k++)
            map->deco[ly + j][r->lx + k] = ((style + 1) << 4) + (j*width + k);

    return 1;
}


/* move the decorations, which were put into the room's top left corner,
 * to its middle */
static void vh_room_centre_deco(const vh_mapview *map, const vh_room *r)
{
    int width = 0, height = 0;
    int xoffset, yoffset, j, k;

    while (r->lx + width <= r->hx && map->deco[r->ly][r->lx + width] != 0)
        width++;
    while (r->ly + height <= r->hy && map->deco[r->ly + height][r->lx] != 0)
        height++;

    if (!width || !height)
        return;

    xoffset = (int)((r->lx + r->hx + 1)/2.0 - width/2.0);
    yoffset = (int)((r->ly + r->hy + 1)/2.0 - height/2.0);

    /* from the far corner backwards, as the two places may overlap */
    for (j = height - 1; j >= 0; j--)
        for (k = width - 1; k >= 0; k--)
            map->deco[yoffset + j][xoffset + k] = map->deco[r->ly + j][r->lx + k];

    for (j = r->ly; j < yoffset; j++)
        memset(&map->deco[j][r->lx], 0, r->hx - r->lx + 1);

    for (j = r->ly; j <= r->hy; j++)
        memset(&map->deco[j][r->lx], 0, xoffset - r->lx);
}


/* Number the squares of the level's rooms (map->room: room + 1, 0 outside)
 * and lay out up to num_decors carpets and murals in them (map->deco).
 * With decorate 0 the rooms are only numbered: decorations look wrong on
 * the Rogue level and in the Mines.
 *
 * Decorations go to every fifth room, and after each time round the list
 * one room further on if the number of rooms is a multiple of five.  Rooms
 * are sorted from left to right, so this spreads the decorations over the
 * level, and the same level always gets the same ones. */
void vh_level_decorate(const vh_level_tiles *tiles, const vh_mapview *map,
                       const vh_room *rooms, int nroom,
                       int num_decors, int decorate)
{
    static const int styles[3] = { V_FLOOR_CARPET, V_FLOOR_MURAL, V_FLOOR_MURAL2 };
    int i, j, roomno, wrapadd;

    for (j = 0; j < map->height; j++)
    {
        memset(map->room[j], 0, map->width);
        memset(map->deco[j], 0, map->width);
    }

    for (i = 0; i < nroom; i++)
        if (vh_room_on_map(map, &rooms[i]))
            for (j = rooms[i].ly; j <= rooms[i].hy; j++)
                memset(&map->room[j][rooms[i].lx], i + 1,
                       rooms[i].hx - rooms[i].lx + 1);

    if (nroom < 1 || !decorate)
        return;

    roomno = 0;
    wrapadd = (nroom % 5) ? 0 : 1;

    for (i = 0; i < num_decors; i++)
    {
        if (vh_room_on_map(map, &rooms[roomno]))
            vh_room_add_deco(tiles, map, &rooms[roomno], styles[roomno % 3]);

        roomno += 5;
        if (roomno >= nroom)
            roomno = (roomno % nroom + wrapadd) % nroom;
    }

    for (i = 0; i < nroom; i++)
        if (vh_room_on_map(map, &rooms[i]))
            vh_room_centre_deco(map, &rooms[i]);
}


/************************************************************
 * the minimap
 ************************************************************/

static int vh_tile_in(int tile, const int *list, int n)
{
    int i;

    for (i = 0; i < n; i++)
        if (list[i] == tile)
            return 1;
    return 0;
}


/* What square (x, y) is shown as on the minimap.  The later of these wins:
 * floor, stairs or door, magic portal, monster or pet, the hero. */
int vh_minimap_sym(const vh_minimap_tiles *tiles, const vh_mapview *map,
                   int x, int y, int hero_x, int hero_y)
{
    int sym, back, furniture;

    if (x < 1 || x >= map->width || y < 0 || y >= map->height)
        return VH_MM_NONE;

    back = map->back[y][x];
    furniture = map->furniture[y][x];

    sym = (back == V_TILE_WALL_GENERIC || back == tiles->unmapped)
          ? VH_MM_NONE : VH_MM_FLOOR;

    if (vh_tile_in(furniture, tiles->stairs, VH_MM_STAIR_TILES))
        sym = VH_MM_STAIRS;
    else if (vh_tile_in(furniture, tiles->doors, VH_MM_DOOR_TILES))
        sym = VH_MM_DOOR;

    if (map->trap[y][x] == tiles->portal)
        sym = VH_MM_STAIRS;

    if (map->mon[y][x] != V_TILE_NONE)
        sym = (map->attr[y][x] & tiles->pet_attr) ? VH_MM_PET : VH_MM_MONSTER;

    if (x == hero_x && y == hero_y)
        sym = VH_MM_YOU;

    return sym;
}


/* The top left corner, in the minimap's window, of the symbol of square
 * (x, y).  vh_minimap_to_map in vh_evlogic.c is the way back. */
void vh_minimap_pos(int x, int y, int *px, int *py)
{
    *px = VH_MINIMAP_X0 + 2*x - 2*y;
    *py = VH_MINIMAP_Y0 + x + y;
}


/* How much the minimap is enlarged: by the largest whole factor at which
 * it takes up no more than 36% of the screen's width.  Its picture, 213
 * pixels wide, was made for a screen 640 to 800 pixels wide, of which it
 * took a quarter to a third. */
int vh_minimap_scale(int screen_w, int picture_w)
{
    int scale;

    if (picture_w < 1 || screen_w < 1)
        return 1;

    scale = (screen_w * 36 / 100) / picture_w;

    return (scale < 1) ? 1 : scale;
}


/* Copy a picture of 32-bit pixels, each pixel becoming a square of scale
 * by scale pixels.  The pitches are in bytes; dst must hold src_w * scale
 * by src_h * scale pixels. */
void vh_scale_pixels(const uint32_t *src, int src_w, int src_h, int src_pitch,
                     uint32_t *dst, int dst_pitch, int scale)
{
    int x, y, i, j;

    for (y = 0; y < src_h; y++)
    {
        const uint32_t *from = (const uint32_t *)((const char *)src + y * src_pitch);

        for (j = 0; j < scale; j++)
        {
            uint32_t *to = (uint32_t *)((char *)dst + (y * scale + j) * dst_pitch);

            for (x = 0; x < src_w; x++)
                for (i = 0; i < scale; i++)
                    *to++ = from[x];
        }
    }
}
