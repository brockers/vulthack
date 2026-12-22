/* NetHack may be freely redistributed.  See license for details. */

/*
 * What belongs on a map square, and which part of the screen a change to
 * it touches.  See vh_maplogic.h.  Nothing here may use SDL or the game.
 */

#include "vh_maplogic.h"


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
