/*
 * Tests of the tile configuration (vh_tileconfig.c): that the file the
 * game ships with gives every object, monster and map symbol of this game
 * a picture that can be loaded, and that a configuration is read as it is
 * written: names, redirections, defaults and the styles of walls, floors
 * and floor edges.
 */

#include <SDL3/SDL.h>

#include "hack.h"

#include "vh_types.h"
#include "vh_win.h"
#include "vh_map.h"
#include "vh_maplogic.h"
#include "vh_gen.h"
#include "vh_tile.h"
#include "vh_tileconfig.h"

#include "vtest.h"
#include "vgame.h"

#define TEST_CONF "vgame_tiles.conf"

extern int glassgems[CLR_MAX];


/*****************************************************************************
 * helpers
 *****************************************************************************/

/* the tile a tile number is drawn with: itself, or the one it points to */
static int resolved(int tile_id)
{
    const struct gametiles *tiles = vh_tile_entry(tile_id);

    if (tiles && !tiles->filename && tiles->ptr != -1)
        return tiles->ptr;
    return tile_id;
}

/* Is there a picture for this tile number, and can it be loaded?  Says
 * what is wrong if not; `what` and `n` name the tile for the reader. */
static int tile_loads(int tile_id, const char *what, int n)
{
    const struct gametiles *tiles = vh_tile_entry(tile_id), *target;
    vh_tile *tile;
    int id = resolved(tile_id);

    if (!tiles) {
        printf("    %s %d: tile %d is not in the configuration\n", what, n, tile_id);
        return 0;
    }
    target = vh_tile_entry(id);
    if (!target) {
        printf("    %s %d: points to tile %d, which does not exist\n", what, n, id);
        return 0;
    }
    if (!target->filename) {
        printf("    %s %d: %s\n", what, n,
               id == tile_id ? "has neither a file nor a redirection"
                             : "points to a tile that has no file of its own");
        return 0;
    }
    tile = vh_load_tile(id);
    if (!tile || !tile->graphic) {
        printf("    %s %d: \"%s\" cannot be loaded\n", what, n, target->filename);
        free(tile);
        return 0;
    }
    SDL_DestroySurface(tile->graphic);
    free(tile);
    return 1;
}

/* how many of the tiles first .. first+count-1 have no loadable picture */
static int count_bad(int first, int count, const char *what)
{
    int i, bad = 0;

    for (i = 0; i < count; i++)
        if (!tile_loads(first + i, what, i))
            bad++;
    return bad;
}

/* how many lines the configuration read last had that were not in order */
static int last_errors;

/* read a configuration from text; the caller frees the result with
 * free_tiles() while the counts of this configuration still hold */
static struct gametiles *parse_text(const char *text)
{
    struct gametiles *tiles = NULL;
    FILE *fp = fopen(TEST_CONF, "w");

    if (!fp)
        return NULL;
    fputs(text, fp);
    fclose(fp);

    fp = fopen(TEST_CONF, "r");
    if (!fp)
        return NULL;
    last_errors = vh_parse_tileconf(fp, &tiles);
    fclose(fp);
    remove(TEST_CONF);
    return tiles;
}

/* read the configuration the game ships with */
static struct gametiles *parse_shipped(void)
{
    struct gametiles *tiles = NULL;
    char *name = vh_make_filename(V_CONFIG_DIRECTORY, NULL, "vulthack_tiles.conf");
    FILE *fp = fopen(name, "r");

    free(name);
    if (!fp)
        return NULL;
    last_errors = vh_parse_tileconf(fp, &tiles);
    fclose(fp);
    return tiles;
}

static void free_tiles(struct gametiles *tiles)
{
    int i;

    if (!tiles)
        return;
    for (i = 0; i < GAMETILECOUNT; i++)
        free(tiles[i].filename);
    free(tiles);
}

static int same_name(const char *a, const char *b)
{
    return (!a && !b) || (a && b && !strcmp(a, b));
}


/*****************************************************************************
 * the configuration the game ships with
 *****************************************************************************/

static void test_shipped_objects(void)
{
    CHECK_INT(count_bad(OBJTILEOFFSET, NUM_OBJECTS, "object"), 0);
    CHECK_INT(count_bad(ICOTILEOFFSET, NUM_OBJECTS, "objicon"), 0);
}

static void test_shipped_monsters(void)
{
    CHECK_INT(count_bad(MONTILEOFFSET, NUMMONS, "monster"), 0);
    CHECK_INT(count_bad(STATILEOFFSET, NUMMONS, "statue"), 0);
    CHECK_INT(count_bad(FIGTILEOFFSET, NUMMONS, "figurine"), 0);
}

static void test_shipped_explosions_and_cursors(void)
{
    CHECK_INT(count_bad(EXPTILEOFFSET, EXPL_MAX * 9, "explosion"), 0);
    CHECK_INT(count_bad(CURTILEOFFSET, V_CURSOR_MAX, "cursor"), 0);
}

static void test_shipped_misc(void)
{
    const struct gametiles *tiles;
    int i, bad = 0;

    /* the invisible hero has no picture of her own and must not point
     * anywhere: she is drawn from her visible one */
    tiles = vh_tile_entry(V_MISC_PLAYER_INVIS);
    CHECK(tiles != NULL);
    if (tiles) {
        CHECK_PTR(tiles->filename, NULL);
        CHECK_INT(tiles->ptr, -1);
    }

    for (i = V_MISC_PLAYER_INVIS + 1; i < V_MISC_MAX; i++)
        if (!tile_loads(i, "misc", i - MISCTILEOFFSET))
            bad++;
    CHECK_INT(bad, 0);
}

static void test_shipped_floors_walls_edges(void)
{
    CHECK(EDGETILECOUNT > 0);
    CHECK(FLOTILECOUNT > 0);
    CHECK(WALTILECOUNT > 0);
    CHECK_INT(count_bad(EDGETILEOFFSET, EDGETILECOUNT, "edge"), 0);
    CHECK_INT(count_bad(FLOTILEOFFSET, FLOTILECOUNT, "floor"), 0);
    CHECK_INT(count_bad(WALTILEOFFSET, WALTILECOUNT, "wall"), 0);
}

/* nothing points to a tile that itself only points on: the interface
 * follows one redirection, not a chain */
static void test_shipped_no_redirection_chains(void)
{
    const struct gametiles *tiles, *target;
    int i, chains = 0, outside = 0;

    for (i = 0; i < GAMETILECOUNT; i++) {
        tiles = vh_tile_entry(i);
        if (!tiles || tiles->filename || tiles->ptr == -1)
            continue;
        target = vh_tile_entry(tiles->ptr);
        if (!target)
            outside++;
        else if (!target->filename) {
            chains++;
            printf("    tile %d points to tile %d, which has no file\n", i, tiles->ptr);
        }
    }
    CHECK_INT(outside, 0);
    CHECK_INT(chains, 0);
}

static void test_shipped_styles(void)
{
    int i, j, bad = 0;

    for (i = 0; i < V_WALL_STYLE_MAX; i++) {
        const struct walls *w[2];

        w[0] = &walls_full[i];
        w[1] = &walls_half[i];
        for (j = 0; j < 2; j++)
            if (!TILE_IS_WALL(w[j]->west) || !TILE_IS_WALL(w[j]->north) ||
                !TILE_IS_WALL(w[j]->south) || !TILE_IS_WALL(w[j]->east)) {
                printf("    wall style %d (%s) has a tile that is not a wall\n",
                       i, j ? "half" : "full");
                bad++;
            }
    }
    CHECK_INT(bad, 0);

    bad = 0;
    for (i = 0; i < V_FLOOR_EDGE_MAX; i++)
        for (j = 0; j < 12; j++)
            if (flooredges[i].dir[j] < EDGETILEOFFSET ||
                flooredges[i].dir[j] >= EDGETILEOFFSET + EDGETILECOUNT) {
                printf("    edge style %d, edge %d is not an edge tile\n", i, j);
                bad++;
            }
    CHECK_INT(bad, 0);

    bad = 0;
    for (i = 0; i < V_FLOOR_STYLE_MAX; i++) {
        if (floorstyles[i].x < 1 || floorstyles[i].y < 1 || !floorstyles[i].array) {
            printf("    floor style %d has no pattern\n", i);
            bad++;
            continue;
        }
        for (j = 0; j < floorstyles[i].x * floorstyles[i].y; j++)
            if (!TILE_IS_FLOOR(floorstyles[i].array[j])) {
                printf("    floor style %d, tile %d is not a floor tile\n", i, j);
                bad++;
            }
    }
    CHECK_INT(bad, 0);
}

/* every dungeon symbol the core can print has a tile: one of the special
 * numbers that stand for "a wall" or "a floor of this kind", or a picture */
static void test_map_symbols(void)
{
    int cmap, tile, bad = 0;

    for (cmap = S_stone; cmap < S_sw_tl; cmap++) {
        /* shown while a position is being picked; not a thing on the map */
        if (cmap == S_goodpos)
            continue;

        tile = vh_cmap_to_tile(cmap);
        if (tile >= V_TILE_WALL_GENERIC && tile <= V_TILE_FLOOR_DARK)
            continue;

        /* a symbol that was left out of the table gets tile 0, which is
         * the strange object */
        if (tile == OBJECT_TO_VTILE(STRANGE_OBJECT) || tile == V_TILE_NONE) {
            printf("    map symbol %d (%s) has no tile\n", cmap, defsyms[cmap].explanation);
            bad++;
        } else if (!tile_loads(tile, "map symbol", cmap))
            bad++;
    }
    CHECK_INT(bad, 0);

    CHECK_INT(vh_cmap_to_tile(S_fountain), V_MISC_FOUNTAIN);
    CHECK_INT(vh_cmap_to_tile(S_room), V_TILE_FLOOR_COBBLESTONE);
    CHECK_INT(vh_cmap_to_tile(MAXPCHARS), V_TILE_NONE);
    CHECK_INT(vh_cmap_to_tile(-1), V_TILE_NONE);
    CHECK_INT(vh_cmap_to_tile(MAXPCHARS + 1), V_TILE_NONE);
}

/* the file can be read again (the game does that when its window is made
 * anew) and says the same thing */
static void test_shipped_reads_the_same_twice(void)
{
    struct gametiles *again = parse_shipped();
    const struct gametiles *tiles;
    int i, differ = 0;

    CHECK(again != NULL);
    if (!again)
        return;

    for (i = 0; i < GAMETILECOUNT; i++) {
        tiles = vh_tile_entry(i);
        if (!tiles || !same_name(tiles->filename, again[i].filename) ||
            tiles->ptr != again[i].ptr || tiles->hs_x != again[i].hs_x ||
            tiles->hs_y != again[i].hs_y)
            differ++;
    }
    CHECK_INT(differ, 0);
    free_tiles(again);
}


/*****************************************************************************
 * reading a configuration
 *****************************************************************************/

/* Everything a small configuration needs, then the lines under test.  The
 * shipped file is read again afterwards (restore), because reading sets
 * the tables the rest of the interface uses. */
static const char conf_base[] =
    "# a comment\n"
    "object.default => object.STRANGE_OBJECT\n"
    "object.STRANGE_OBJECT = \"t/strange.png\" -11 -15\n"
    "monster.default => object.APPLE\n"
    "edge.E1 = \"t/e1.png\" 0 0\n"
    "floor.F1 = \"t/f1.png\" 1 2\n"
    "floor.F2 = \"t/f2.png\" 3 4\n"
    "wall.W1 = \"t/w1.png\" 0 0\n"
    "wall.W2 = \"t/w2.png\" 0 0\n";

static struct gametiles *parse_with(const char *lines)
{
    char text[4096];

    snprintf(text, sizeof text, "%s%s", conf_base, lines);
    return parse_text(text);
}

static void restore(struct gametiles *tiles)
{
    free_tiles(tiles);
    free_tiles(parse_shipped());
}

static void test_tile_lines(void)
{
    struct gametiles *tiles = parse_with(
        "object.APPLE = \"t/apple.png\" 3 -4\n"
        "object.ORANGE => object.APPLE\n"
        "objicon.APPLE = \"t/apple_icon.png\" +5 6\n"
        "statue.PM_NEWT = \"t/newt_statue.png\" 0 0\n"
        "figurine.PM_NEWT => monster.PM_NEWT\n"
        "monster.PM_NEWT = \"t/newt.png\" 7 8\n"
        "misc.FOUNTAIN = \"t/fountain.png\" 9 10\n"
        "cursor.GOBLET = \"t/goblet.png\" 0 0\n"
        "explosion.FIERY_5 = \"t/boom.png\" 0 0\n");

    CHECK(tiles != NULL);
    if (!tiles)
        return;

    /* a file with its two offsets */
    CHECK_STR(tiles[OBJECT_TO_VTILE(APPLE)].filename, "t/apple.png");
    CHECK_INT(tiles[OBJECT_TO_VTILE(APPLE)].ptr, -1);
    CHECK_INT(tiles[OBJECT_TO_VTILE(APPLE)].hs_x, 3);
    CHECK_INT(tiles[OBJECT_TO_VTILE(APPLE)].hs_y, -4);

    /* a redirection */
    CHECK_PTR(tiles[OBJECT_TO_VTILE(ORANGE)].filename, NULL);
    CHECK_INT(tiles[OBJECT_TO_VTILE(ORANGE)].ptr, OBJECT_TO_VTILE(APPLE));

    /* each type has its own tiles under the same names */
    CHECK_STR(tiles[OBJICON_TO_VTILE(APPLE)].filename, "t/apple_icon.png");
    CHECK_INT(tiles[OBJICON_TO_VTILE(APPLE)].hs_x, 5);
    CHECK_STR(tiles[MONSTER_TO_VTILE(PM_NEWT)].filename, "t/newt.png");
    CHECK_STR(tiles[STATUE_TO_VTILE(PM_NEWT)].filename, "t/newt_statue.png");

    /* a redirection into another type, to a tile named further down */
    CHECK_PTR(tiles[FIGURINE_TO_VTILE(PM_NEWT)].filename, NULL);
    CHECK_INT(tiles[FIGURINE_TO_VTILE(PM_NEWT)].ptr, MONSTER_TO_VTILE(PM_NEWT));

    CHECK_STR(tiles[V_MISC_FOUNTAIN].filename, "t/fountain.png");
    CHECK_INT(tiles[V_MISC_FOUNTAIN].hs_y, 10);
    CHECK_STR(tiles[CURTILEOFFSET + V_CURSOR_GOBLET].filename, "t/goblet.png");
    /* explosions: seven kinds of nine tiles each, FIERY the sixth */
    CHECK_STR(tiles[EXPTILEOFFSET + 5 * 9 + 4].filename, "t/boom.png");

    /* floors, walls and edges are numbered as the file names them */
    CHECK_INT(EDGETILECOUNT, 1);
    CHECK_INT(FLOTILECOUNT, 2);
    CHECK_INT(WALTILECOUNT, 2);
    CHECK_STR(tiles[EDGETILEOFFSET].filename, "t/e1.png");
    CHECK_STR(tiles[FLOTILEOFFSET + 1].filename, "t/f2.png");
    CHECK_INT(tiles[FLOTILEOFFSET + 1].hs_x, 3);
    CHECK_STR(tiles[WALTILEOFFSET + 1].filename, "t/w2.png");

    restore(tiles);
}

static void test_defaults(void)
{
    struct gametiles *tiles = parse_with(
        "object.APPLE = \"t/apple.png\" 0 0\n"
        "monster.PM_NEWT => object.STRANGE_OBJECT\n"
        "monster.PM_JACKAL = \"t/jackal.png\" 0 0\n");

    CHECK(tiles != NULL);
    if (!tiles)
        return;

    /* a tile the file does not mention gets its type's default */
    CHECK_PTR(tiles[OBJECT_TO_VTILE(ORANGE)].filename, NULL);
    CHECK_INT(tiles[OBJECT_TO_VTILE(ORANGE)].ptr, OBJECT_TO_VTILE(STRANGE_OBJECT));
    CHECK_PTR(tiles[MONSTER_TO_VTILE(PM_FOX)].filename, NULL);
    CHECK_INT(tiles[MONSTER_TO_VTILE(PM_FOX)].ptr, OBJECT_TO_VTILE(APPLE));

    /* A redirection to the first tile of the first type is tile number 0
     * of type number 0, which is also what an entry that was never set
     * holds.  It must be taken for what it is, not for "no entry": the
     * newt points to the strange object, not to the monsters' default. */
    CHECK_INT(OBJECT_TO_VTILE(STRANGE_OBJECT), 0);
    CHECK_PTR(tiles[MONSTER_TO_VTILE(PM_NEWT)].filename, NULL);
    CHECK_INT(tiles[MONSTER_TO_VTILE(PM_NEWT)].ptr, OBJECT_TO_VTILE(STRANGE_OBJECT));

    CHECK_STR(tiles[MONSTER_TO_VTILE(PM_JACKAL)].filename, "t/jackal.png");

    restore(tiles);
}

/* a tile may point to one that points on; it ends up pointing at the one
 * with the picture, because the interface follows one pointer only */
static void test_redirection_chains(void)
{
    struct gametiles *tiles = parse_with(
        /* down the file and up it, and across types */
        "object.ORANGE => object.PEAR\n"
        "object.PEAR => object.APPLE\n"
        "object.APPLE = \"t/apple.png\" 0 0\n"
        "object.BANANA => object.ORANGE\n"
        "monster.PM_NEWT => object.BANANA\n"
        /* two that point at each other have no picture to end at */
        "object.MELON => object.CARROT\n"
        "object.CARROT => object.MELON\n");

    CHECK(tiles != NULL);
    if (!tiles)
        return;

    CHECK_INT(tiles[OBJECT_TO_VTILE(PEAR)].ptr, OBJECT_TO_VTILE(APPLE));
    CHECK_INT(tiles[OBJECT_TO_VTILE(ORANGE)].ptr, OBJECT_TO_VTILE(APPLE));
    CHECK_INT(tiles[OBJECT_TO_VTILE(BANANA)].ptr, OBJECT_TO_VTILE(APPLE));
    CHECK_INT(tiles[MONSTER_TO_VTILE(PM_NEWT)].ptr, OBJECT_TO_VTILE(APPLE));
    CHECK_PTR(tiles[OBJECT_TO_VTILE(ORANGE)].filename, NULL);

    /* the default of a type is followed in the same way: monsters default
     * to the apple, which has the picture */
    CHECK_INT(tiles[MONSTER_TO_VTILE(PM_FOX)].ptr, OBJECT_TO_VTILE(APPLE));

    /* the circle is left as it was written, and reading it ends */
    CHECK_PTR(tiles[OBJECT_TO_VTILE(MELON)].filename, NULL);
    CHECK_INT(tiles[OBJECT_TO_VTILE(MELON)].ptr, OBJECT_TO_VTILE(CARROT));
    CHECK_INT(tiles[OBJECT_TO_VTILE(CARROT)].ptr, OBJECT_TO_VTILE(MELON));

    restore(tiles);
}

/* the names the file uses for the game's objects and monsters */
static void test_names(void)
{
    struct gametiles *tiles = parse_with(
        "object.WAN_DIGGING = \"t/wand.png\" 0 0\n"
        "object.RIN_ADORNMENT = \"t/ring.png\" 0 0\n"
        "object.POT_WATER = \"t/potion.png\" 0 0\n"
        "object.SPE_DIG = \"t/book.png\" 0 0\n"
        "object.SCR_MAIL = \"t/scroll.png\" 0 0\n"
        "object.AMULET_OF_YENDOR = \"t/amulet.png\" 0 0\n"
        "object.FAKE_AMULET_OF_YENDOR = \"t/fake.png\" 0 0\n"
        "object.GEM_BLUE_GLASS = \"t/glass.png\" 0 0\n"
        "object.SLIME_MOLD = \"t/mold.png\" 0 0\n"
        "object.T_SHIRT = \"t/shirt.png\" 0 0\n"
        "object.LONG_SWORD = \"t/sword.png\" 0 0\n"
        "monster.PM_WERERAT = \"t/rat.png\" 0 0\n"
        "monster.PM_HUMAN_WERERAT = \"t/ratman.png\" 0 0\n"
        "monster.PM_LONG_WORM = \"t/worm.png\" 0 0\n"
        /* names from other games are passed over */
        "object.NO_SUCH_THING = \"t/none.png\" 0 0\n"
        "monster.PM_NO_SUCH_BEAST => object.NO_SUCH_THING\n"
        "object.APPLE => object.NO_SUCH_THING\n");

    CHECK(tiles != NULL);
    if (!tiles)
        return;

    CHECK_STR(tiles[OBJECT_TO_VTILE(WAN_DIGGING)].filename, "t/wand.png");
    CHECK_STR(tiles[OBJECT_TO_VTILE(RIN_ADORNMENT)].filename, "t/ring.png");
    CHECK_STR(tiles[OBJECT_TO_VTILE(POT_WATER)].filename, "t/potion.png");
    CHECK_STR(tiles[OBJECT_TO_VTILE(SPE_DIG)].filename, "t/book.png");
    CHECK_STR(tiles[OBJECT_TO_VTILE(SCR_MAIL)].filename, "t/scroll.png");
    CHECK_STR(tiles[OBJECT_TO_VTILE(AMULET_OF_YENDOR)].filename, "t/amulet.png");
    CHECK_STR(tiles[OBJECT_TO_VTILE(FAKE_AMULET_OF_YENDOR)].filename, "t/fake.png");
    CHECK_STR(tiles[OBJECT_TO_VTILE(SLIME_MOLD)].filename, "t/mold.png");
    /* characters that cannot be in a name become underscores */
    CHECK_STR(tiles[OBJECT_TO_VTILE(T_SHIRT)].filename, "t/shirt.png");
    CHECK_STR(tiles[OBJECT_TO_VTILE(LONG_SWORD)].filename, "t/sword.png");

    /* worthless glass is named by its colour */
    CHECK(glassgems[CLR_BLUE] > 0);
    CHECK_STR(tiles[OBJECT_TO_VTILE(glassgems[CLR_BLUE])].filename, "t/glass.png");

    /* a lycanthrope has two monsters of one name: the animal, and the
     * human it is at other times */
    CHECK_STR(tiles[MONSTER_TO_VTILE(PM_WERERAT)].filename, "t/rat.png");
    CHECK_STR(tiles[MONSTER_TO_VTILE(PM_HUMAN_WERERAT)].filename, "t/ratman.png");
    CHECK_STR(tiles[MONSTER_TO_VTILE(PM_LONG_WORM)].filename, "t/worm.png");

    /* a redirection to something this game does not have is dropped, and
     * the tile gets the default */
    CHECK_PTR(tiles[OBJECT_TO_VTILE(APPLE)].filename, NULL);
    CHECK_INT(tiles[OBJECT_TO_VTILE(APPLE)].ptr, OBJECT_TO_VTILE(STRANGE_OBJECT));

    restore(tiles);
}

static void test_styles(void)
{
    struct gametiles *tiles = parse_with(
        "wall.W3 = \"t/w3.png\" 0 0\n"
        "WALLSTYLE(\"BRICK\") = (W1 W2 W3 W1) \\\n"
        "                     (W2 W2 W1 W3)\n"
        "EDGESTYLE(\"COBBLESTONE\") = (E1 E1 E1 E1 E1 E1 E1 E1 E1 E1 E1 E1)\n"
        "FLOORSTYLE(\"COBBLESTONE\") = (2 1 (F2 F1))\n"
        "FLOORSTYLE(\"ROUGH\") = (1 3 (F1) (F2) (F1))\n");
    int j;

    CHECK(tiles != NULL);
    if (!tiles)
        return;

    /* west, north, south, east; first the full walls, then the half ones */
    CHECK_INT(walls_full[V_WALL_BRICK].west, WALTILEOFFSET + 0);
    CHECK_INT(walls_full[V_WALL_BRICK].north, WALTILEOFFSET + 1);
    CHECK_INT(walls_full[V_WALL_BRICK].south, WALTILEOFFSET + 2);
    CHECK_INT(walls_full[V_WALL_BRICK].east, WALTILEOFFSET + 0);
    CHECK_INT(walls_half[V_WALL_BRICK].west, WALTILEOFFSET + 1);
    CHECK_INT(walls_half[V_WALL_BRICK].north, WALTILEOFFSET + 1);
    CHECK_INT(walls_half[V_WALL_BRICK].south, WALTILEOFFSET + 0);
    CHECK_INT(walls_half[V_WALL_BRICK].east, WALTILEOFFSET + 2);

    for (j = 0; j < 12; j++)
        CHECK_INT(flooredges[V_FLOOR_EDGE_COBBLESTONE].dir[j], EDGETILEOFFSET);

    /* a pattern of so many tiles across and so many down, row by row */
    CHECK_INT(floorstyles[V_FLOOR_COBBLESTONE].x, 2);
    CHECK_INT(floorstyles[V_FLOOR_COBBLESTONE].y, 1);
    CHECK_INT(floorstyles[V_FLOOR_COBBLESTONE].array[0], FLOTILEOFFSET + 1);
    CHECK_INT(floorstyles[V_FLOOR_COBBLESTONE].array[1], FLOTILEOFFSET + 0);
    CHECK_INT(floorstyles[V_FLOOR_ROUGH].x, 1);
    CHECK_INT(floorstyles[V_FLOOR_ROUGH].y, 3);
    CHECK_INT(floorstyles[V_FLOOR_ROUGH].array[0], FLOTILEOFFSET + 0);
    CHECK_INT(floorstyles[V_FLOOR_ROUGH].array[1], FLOTILEOFFSET + 1);
    CHECK_INT(floorstyles[V_FLOOR_ROUGH].array[2], FLOTILEOFFSET + 0);

    restore(tiles);
}


/*****************************************************************************
 * lines that are not in order
 *****************************************************************************/

/* the first line that parse_with() adds to its nine */
#define FIRST_LINE 10

static void test_shipped_has_no_errors(void)
{
    free_tiles(parse_shipped());
    CHECK_INT(last_errors, 0);
    CHECK_INT(vh_tileconf_error_line(), 0);
}

/* a line that is not in order is reported and left out; the lines before
 * and after it count.  This used to end the game. */
static void test_bad_lines_are_left_out(void)
{
    struct gametiles *tiles = parse_with(
        "object.APPLE = \"t/apple.png\" 0 0\n"
        "this is not a line\n"
        "object.ORANGE = \"t/orange.png\" 0 0\n"
        "object.PEAR = \"t/pear.png\" 0\n"          /* an offset is missing */
        "nosuch.THING = \"t/thing.png\" 0 0\n"      /* no such type of tile */
        "object.MELON => nosuch.THING\n"
        "object.BANANA = t/banana.png 1 2\n"        /* no quotes */
        "object.CARROT = \"t/carrot.png\" 1 2\n");

    CHECK(tiles != NULL);
    if (!tiles)
        return;

    CHECK_INT(last_errors, 5);
    CHECK_INT(vh_tileconf_error_line(), FIRST_LINE + 1);

    CHECK_STR(tiles[OBJECT_TO_VTILE(APPLE)].filename, "t/apple.png");
    CHECK_STR(tiles[OBJECT_TO_VTILE(ORANGE)].filename, "t/orange.png");
    CHECK_STR(tiles[OBJECT_TO_VTILE(CARROT)].filename, "t/carrot.png");
    CHECK_INT(tiles[OBJECT_TO_VTILE(CARROT)].hs_x, 1);

    /* what the bad lines were about has the default */
    CHECK_PTR(tiles[OBJECT_TO_VTILE(PEAR)].filename, NULL);
    CHECK_INT(tiles[OBJECT_TO_VTILE(PEAR)].ptr, OBJECT_TO_VTILE(STRANGE_OBJECT));
    CHECK_PTR(tiles[OBJECT_TO_VTILE(MELON)].filename, NULL);
    CHECK_INT(tiles[OBJECT_TO_VTILE(MELON)].ptr, OBJECT_TO_VTILE(STRANGE_OBJECT));
    CHECK_PTR(tiles[OBJECT_TO_VTILE(BANANA)].filename, NULL);

    /* the next file starts with a clean slate */
    free_tiles(tiles);
    tiles = parse_with("object.APPLE = \"t/apple.png\" 0 0\n");
    CHECK_INT(last_errors, 0);
    CHECK_INT(vh_tileconf_error_line(), 0);

    restore(tiles);
}

/* the report names the line the mistake is on */
static void test_error_line(void)
{
    struct gametiles *tiles;

    /* noticed at the end of the line */
    tiles = parse_with("\n# a comment\n\nobject.PEAR =\nobject.APPLE = \"t/a.png\" 0 0\n");
    CHECK_INT(last_errors, 1);
    CHECK_INT(vh_tileconf_error_line(), FIRST_LINE + 3);
    free_tiles(tiles);

    /* noticed in the middle of it */
    tiles = parse_with("object.APPLE = \"t/a.png\" 0 0\nobject.PEAR = = =\n\n\n");
    CHECK_INT(last_errors, 1);
    CHECK_INT(vh_tileconf_error_line(), FIRST_LINE + 1);
    free_tiles(tiles);

    /* a line that goes on in the next: where it ends */
    tiles = parse_with(
        "WALLSTYLE(\"BRICK\") = (W1 W2 W1 W2) \\\n"
        "                     (W2 W2 W1 NOPE)\n"
        "object.APPLE = \"t/a.png\" 0 0\n");
    CHECK_INT(last_errors, 1);
    CHECK_INT(vh_tileconf_error_line(), FIRST_LINE + 1);
    if (tiles)
        CHECK_STR(tiles[OBJECT_TO_VTILE(APPLE)].filename, "t/a.png");
    free_tiles(tiles);

    /* the last line, without an end */
    tiles = parse_with("object.APPLE = \"t/a.png\" 0 0\nobject.PEAR =");
    CHECK(last_errors >= 1);
    CHECK_INT(vh_tileconf_error_line(), FIRST_LINE + 1);
    if (tiles)
        CHECK_STR(tiles[OBJECT_TO_VTILE(APPLE)].filename, "t/a.png");

    restore(tiles);
}

/* a style that is not in order is left out, and the game has something to
 * draw with all the same */
static void test_bad_styles(void)
{
    struct gametiles *tiles = parse_with(
        "WALLSTYLE(\"BRICK\") = (W2 W2 W1 W1) (W1 W2 W1 W2)\n"
        "WALLSTYLE(\"NOSUCH\") = (W1 W2 W1 W2) (W2 W2 W1 W1)\n"
        "WALLSTYLE(\"ROUGH\") = (W2 W2 W9 W2) (W2 W2 W2 W2)\n"
        "WALLSTYLE(\"DARK\") = (W2 W2 W2) (W2 W2 W2 W2)\n"
        "EDGESTYLE(\"NOSUCH\") = (E1 E1 E1 E1 E1 E1 E1 E1 E1 E1 E1 E1)\n"
        "EDGESTYLE(\"COBBLESTONE\") = (E1 E1 E1 E1 E1 E9 E1 E1 E1 E1 E1 E1)\n"
        "FLOORSTYLE(\"COBBLESTONE\") = (2 1 (F2 F1))\n"
        "FLOORSTYLE(\"NOSUCH\") = (1 1 (F1))\n"
        "FLOORSTYLE(\"ROUGH\") = (2 2 (F1 F2))\n"         /* a row short */
        "FLOORSTYLE(\"CERAMIC\") = (2 1 (F1))\n"          /* a tile short */
        "FLOORSTYLE(\"LAVA\") = (1 1 (F9))\n"             /* no such tile */
        "FLOORSTYLE(\"WATER\") = (2 1 (F1 F9))\n"
        "FLOORSTYLE(\"ICE\") = (0 0 (F1))\n"
        "FLOORSTYLE(\"MARBLE\") = (1 1 (F1))\n"
        "FLOORSTYLE(\"MARBLE\") = (1 2 (F2) (F1))\n"      /* given twice */
        "object.APPLE = \"t/apple.png\" 0 0\n");
    int i;

    CHECK(tiles != NULL);
    if (!tiles)
        return;

    CHECK_INT(last_errors, 11);
    CHECK_INT(vh_tileconf_error_line(), FIRST_LINE + 1);
    CHECK_STR(tiles[OBJECT_TO_VTILE(APPLE)].filename, "t/apple.png");

    /* the good ones are as written */
    CHECK_INT(walls_full[V_WALL_BRICK].west, WALTILEOFFSET + 1);
    CHECK_INT(walls_full[V_WALL_BRICK].south, WALTILEOFFSET + 0);
    CHECK_INT(walls_half[V_WALL_BRICK].north, WALTILEOFFSET + 1);
    CHECK_INT(floorstyles[V_FLOOR_COBBLESTONE].x, 2);
    CHECK_INT(floorstyles[V_FLOOR_COBBLESTONE].array[0], FLOTILEOFFSET + 1);
    CHECK_INT(floorstyles[V_FLOOR_MARBLE].x, 1);
    CHECK_INT(floorstyles[V_FLOOR_MARBLE].y, 2);
    CHECK_INT(floorstyles[V_FLOOR_MARBLE].array[0], FLOTILEOFFSET + 1);
    CHECK_INT(floorstyles[V_FLOOR_MARBLE].array[1], FLOTILEOFFSET + 0);

    /* a wall or edge style that was left out is the first tile of its
     * kind all round, none of it half written */
    CHECK_INT(walls_full[V_WALL_ROUGH].west, WALTILEOFFSET);
    CHECK_INT(walls_full[V_WALL_ROUGH].north, WALTILEOFFSET);
    CHECK_INT(walls_half[V_WALL_ROUGH].east, WALTILEOFFSET);
    CHECK_INT(walls_full[V_WALL_DARK].west, WALTILEOFFSET);
    for (i = 0; i < 12; i++)
        CHECK_INT(flooredges[V_FLOOR_EDGE_COBBLESTONE].dir[i], EDGETILEOFFSET);

    /* every floor style can be drawn with: the map divides by its size,
     * and a carpet asks for one of sixteen pieces */
    for (i = 0; i < V_FLOOR_STYLE_MAX; i++)
    {
        CHECK(floorstyles[i].x >= 1);
        CHECK(floorstyles[i].y >= 1);
        CHECK(floorstyles[i].array != NULL);
    }
    CHECK_INT(floorstyles[V_FLOOR_ROUGH].x, 1);
    CHECK_INT(floorstyles[V_FLOOR_ROUGH].y, 1);
    CHECK_INT(floorstyles[V_FLOOR_ROUGH].array[0], FLOTILEOFFSET);
    CHECK_INT(floorstyles[V_FLOOR_LAVA].array[0], FLOTILEOFFSET);
    CHECK_INT(floorstyles[V_FLOOR_ICE].array[0], FLOTILEOFFSET);
    /* one that the file does not mention at all */
    CHECK_INT(floorstyles[V_FLOOR_CARPET].array[0], FLOTILEOFFSET);
    CHECK_INT(floorstyles[V_FLOOR_CARPET].array[15], FLOTILEOFFSET);

    restore(tiles);
}

/* nothing of one file's styles is left in the next */
static void test_styles_start_again(void)
{
    struct gametiles *tiles = parse_with(
        "WALLSTYLE(\"ROUGH\") = (W2 W2 W2 W2) (W2 W2 W2 W2)\n"
        "FLOORSTYLE(\"ROUGH\") = (2 1 (F2 F2))\n");

    CHECK_INT(last_errors, 0);
    CHECK_INT(walls_full[V_WALL_ROUGH].west, WALTILEOFFSET + 1);
    CHECK_INT(floorstyles[V_FLOOR_ROUGH].x, 2);
    free_tiles(tiles);

    tiles = parse_with("object.APPLE = \"t/apple.png\" 0 0\n");
    CHECK_INT(last_errors, 0);
    CHECK_INT(walls_full[V_WALL_ROUGH].west, WALTILEOFFSET);
    CHECK_INT(floorstyles[V_FLOOR_ROUGH].x, 1);
    CHECK_INT(floorstyles[V_FLOOR_ROUGH].array[0], FLOTILEOFFSET);

    restore(tiles);
}

int main(int argc, char **argv)
{
    vgame_start(argc, argv);

    RUN(test_shipped_objects);
    RUN(test_shipped_monsters);
    RUN(test_shipped_explosions_and_cursors);
    RUN(test_shipped_misc);
    RUN(test_shipped_floors_walls_edges);
    RUN(test_shipped_no_redirection_chains);
    RUN(test_shipped_styles);
    RUN(test_map_symbols);
    RUN(test_shipped_reads_the_same_twice);

    RUN(test_tile_lines);
    RUN(test_defaults);
    RUN(test_redirection_chains);
    RUN(test_names);
    RUN(test_styles);
    RUN(test_shipped_has_no_errors);
    RUN(test_bad_lines_are_left_out);
    RUN(test_error_line);
    RUN(test_bad_styles);
    RUN(test_styles_start_again);

    /* the shipped configuration is in place again and whole */
    RUN(test_shipped_styles);
    RUN(test_shipped_reads_the_same_twice);

    return vgame_end(vtest_done());
}
