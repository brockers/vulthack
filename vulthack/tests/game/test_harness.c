/*
 * Tests of the harness itself: the game starts, a level can be put in
 * place, and what the core prints reaches both the harness and the
 * interface's picture of the map.
 */

#include <SDL3/SDL.h>

#include "hack.h"

#include "vh_types.h"
#include "vh_win.h"
#include "vh_map.h"
#include "vh_maplogic.h"
#include "vh_tile.h"

#include "vtest.h"
#include "vgame.h"

/* one lit room that fills the map, the hero at 40,10.  Without a des.map,
 * des.monster and des.object count columns from 0: x is one less than the
 * column the thing ends up in. */
static const char level_room[] =
    "des.level_flags('noflip');\n"
    "des.level_init({ style = 'solidfill', fg = '.', lit = true });\n"
    "des.teleport_region({ region = {40,10,40,10}, region_islev = true, dir = 'both' });\n"
    /* a newt at 42,12 that stays there */
    "des.monster({ id = 'newt', x = 41, y = 12, peaceful = 1, asleep = 1, paralyzed = 127 });\n"
    /* an apple at 39,10 */
    "des.object({ id = 'apple', x = 38, y = 10, buc = 'uncursed' });\n";

/* the same room with nothing in it and the hero somewhere else */
static const char level_empty[] =
    "des.level_flags('noflip');\n"
    "des.level_init({ style = 'solidfill', fg = '.', lit = true });\n"
    "des.teleport_region({ region = {20,5,20,5}, region_islev = true, dir = 'both' });\n";


static void test_game_started(void)
{
    struct monst *mtmp;

    CHECK(wizard);
    CHECK_STR(gu.urole.name.m, "Valkyrie");
    CHECK(flags.female);
    CHECK_INT(u.uz.dlevel, 1);
    CHECK(u.uhp > 0);
    CHECK(isok(u.ux, u.uy));
    /* no pet was asked for */
    for (mtmp = fmon; mtmp; mtmp = mtmp->nmon)
        CHECK(!mtmp->mtame);
}

static void test_level_loads(void)
{
    struct monst *mtmp;
    struct obj *otmp;

    CHECK(vgame_level(level_room));

    CHECK_INT(u.ux, 40);
    CHECK_INT(u.uy, 10);
    CHECK(levl[30][5].typ == ROOM);
    CHECK(levl[78][19].typ == ROOM);
    CHECK(levl[30][5].lit);

    mtmp = m_at(42, 12);
    CHECK(mtmp != NULL);
    if (mtmp)
        CHECK_INT(monsndx(mtmp->data), PM_NEWT);

    otmp = sobj_at(APPLE, 39, 10);
    CHECK(otmp != NULL);
}

static void test_glyphs_are_recorded(void)
{
    int g;

    CHECK(vgame_level(level_room));
    CHECK(vgame_glyph_count() > 0);

    /* the hero */
    g = vgame_glyph(40, 10);
    CHECK(glyph_is_monster(g));

    /* the newt */
    g = vgame_glyph(42, 12);
    CHECK(glyph_is_monster(g));
    if (glyph_is_monster(g))
        CHECK_INT(glyph_to_mon(g), PM_NEWT);

    /* the apple */
    g = vgame_glyph(39, 10);
    CHECK(glyph_is_object(g));
    if (glyph_is_object(g))
        CHECK_INT(glyph_to_obj(g), APPLE);

    /* floor */
    g = vgame_glyph(41, 10);
    CHECK(glyph_is_cmap(g));
    if (glyph_is_cmap(g))
        CHECK_INT(glyph_to_cmap(g), S_room);

    /* outside the map */
    CHECK_INT(vgame_glyph(-1, 0), NO_GLYPH);
    CHECK_INT(vgame_glyph(0, ROWNO), NO_GLYPH);
}

static void test_interface_map_is_filled(void)
{
    const vh_mapview *map = vh_map_layers();

    CHECK(vgame_level(level_room));

    /* the interface remembers the glyph the core printed */
    CHECK_INT(map->glyph[12][42], vgame_glyph(42, 12));
    CHECK_INT(map->glyph[10][39], vgame_glyph(39, 10));

    /* and has chosen tiles: a monster here, an object there, floor
     * everywhere */
    CHECK(map->mon[12][42] != V_TILE_NONE);
    CHECK(map->obj[10][39] != V_TILE_NONE);
    CHECK_INT(map->mon[10][41], V_TILE_NONE);
    CHECK_INT(map->obj[10][41], V_TILE_NONE);
    CHECK(map->back[10][41] != V_MISC_UNMAPPED_AREA);
    CHECK(map->back[10][41] != V_TILE_NONE);

    /* the tile of the apple is the one the interface has for apples */
    CHECK_INT(map->obj[10][39], vh_object_to_tile(APPLE, 39, 10, NULL));
}

static void test_new_level_replaces_old(void)
{
    const vh_mapview *map = vh_map_layers();

    CHECK(vgame_level(level_room));
    CHECK(vgame_level(level_empty));

    CHECK_INT(u.ux, 20);
    CHECK_INT(u.uy, 5);
    CHECK_PTR(m_at(42, 12), NULL);
    CHECK_PTR(sobj_at(APPLE, 39, 10), NULL);

    CHECK(glyph_is_cmap(vgame_glyph(42, 12)));
    CHECK_INT(map->mon[12][42], V_TILE_NONE);
    CHECK_INT(map->obj[10][39], V_TILE_NONE);
}

static void test_redraw_shows_changes(void)
{
    const vh_mapview *map = vh_map_layers();
    struct obj *otmp;

    CHECK(vgame_level(level_empty));
    CHECK_INT(map->obj[5][22], V_TILE_NONE);

    otmp = mksobj_at(APPLE, 22, 5, FALSE, FALSE);
    CHECK(otmp != NULL);
    vgame_redraw();

    CHECK(glyph_is_object(vgame_glyph(22, 5)));
    CHECK(map->obj[5][22] != V_TILE_NONE);
}

static void test_bad_level_is_reported(void)
{
    CHECK_INT(vgame_bug_reports(), 0);
    CHECK(!vgame_level("this is not lua\n"));
    /* the core calls that a bug of its own; it was expected */
    CHECK(vgame_bug_reports() > 0);
    /* and the next good one still loads */
    CHECK(vgame_level(level_empty));
    CHECK_INT(u.ux, 20);
}

static void test_messages(void)
{
    vgame_messages_clear();
    CHECK_STR(vgame_messages(), "");

    pline("The harness hears %d thing.", 1);
    CHECK_STR(vgame_messages(), "The harness hears 1 thing.\n");

    vgame_messages_clear();
    CHECK_STR(vgame_messages(), "");
}

static void test_questions(void)
{
    char buf[BUFSZ];

    /* the default answer, or yes */
    CHECK_INT(yn_function("Really?", "yn", 'n', TRUE), 'n');
    CHECK_INT(yn_function("Really?", "yn", '\0', TRUE), 'y');

    /* an answer given beforehand is used once */
    vgame_answer_yn('y');
    CHECK_INT(yn_function("Really?", "yn", 'n', TRUE), 'y');
    CHECK_INT(yn_function("Really?", "yn", 'n', TRUE), 'n');

    getlin("Name?", buf);
    CHECK_STR(buf, "\033");
    vgame_answer_line("Fido");
    getlin("Name?", buf);
    CHECK_STR(buf, "Fido");
    getlin("Name?", buf);
    CHECK_STR(buf, "\033");
}

int main(int argc, char **argv)
{
    vgame_start(argc, argv);

    RUN(test_game_started);
    RUN(test_level_loads);
    RUN(test_glyphs_are_recorded);
    RUN(test_interface_map_is_filled);
    RUN(test_new_level_replaces_old);
    RUN(test_redraw_shows_changes);
    RUN(test_bad_level_is_reported);
    RUN(test_messages);
    RUN(test_questions);

    return vgame_end(vtest_done());
}
