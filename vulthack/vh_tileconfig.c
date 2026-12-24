/* Copyright (c) Daniel Thaler, 2008                              */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"

#include "vh_types.h"
#include "vh_tile.h"
#include "vh_tileconfig.h"
#include "vh_util.h"
#include "vh_gen.h"
#include "vh_opt.h"


typedef struct {
    char *filename;
    int ptr_type, ptr_num;
    int hs_x, hs_y;
    int is_set; /* the config has an entry for this tile */
} tmp_tile;


char ** tilenames[NUM_TILETYPES];
int tmp_wallstyles[V_WALL_STYLE_MAX][8];
int tmp_flooredges[V_FLOOR_EDGE_MAX][12];
tmp_tile * tmp_gametiles[NUM_TILETYPES];
tmp_tile deftiles[NUM_TILETYPES];

/* things that get used by vulthack later */
struct walls walls_full[V_WALL_STYLE_MAX];
struct walls walls_half[V_WALL_STYLE_MAX];
struct fedges flooredges[V_FLOOR_EDGE_MAX];
struct fstyles floorstyles[V_FLOOR_STYLE_MAX];
int vh_typecount[NUM_TILETYPES];
int glassgems[CLR_MAX];

/* names for the various tiletypes */
static const char *typenames[NUM_TILETYPES] = {
    [TT_OBJECT] = "object",
    [TT_OBJICON] = "objicon",
    [TT_MONSTER] = "monster",
    [TT_STATUE] = "statue",
    [TT_FIGURINE] = "figurine",
    [TT_MISC] = "misc",
    [TT_EXPL] = "explosion",
    [TT_EDGE] = "edge",
    [TT_FLOOR] = "floor",
    [TT_WALL] = "wall",
    [TT_CURSOR] = "cursor"
};

/* names for various types of tiles need to be given explicitly */

static const char * floorstylenames[V_FLOOR_STYLE_MAX] = {
    [V_FLOOR_COBBLESTONE] = "COBBLESTONE",
    [V_FLOOR_ROUGH] = "ROUGH",
    [V_FLOOR_CERAMIC] = "CERAMIC",
    [V_FLOOR_LAVA] = "LAVA",
    [V_FLOOR_WATER] = "WATER",
    [V_FLOOR_ICE] = "ICE",
    [V_FLOOR_MURAL] = "MURAL",
    [V_FLOOR_MURAL2] = "MURAL2",
    [V_FLOOR_CARPET] = "CARPET",
    [V_FLOOR_MOSS_COVERED] = "MOSS_COVERED",
    [V_FLOOR_MARBLE] = "MARBLE",
    [V_FLOOR_ROUGH_LIT] = "ROUGH_LIT",
    [V_FLOOR_AIR] = "AIR",
    [V_FLOOR_DARK] = "DARK"
};

static const char * wallstylenames[V_WALL_STYLE_MAX] = {
    [V_WALL_BRICK] = "BRICK",
    [V_WALL_BRICK_BANNER] = "BRICK_BANNER",
    [V_WALL_BRICK_PAINTING] = "BRICK_PAINTING",
    [V_WALL_BRICK_POCKET] = "BRICK_POCKET",
    [V_WALL_BRICK_PILLAR] = "BRICK_PILLAR",
    [V_WALL_MARBLE] = "MARBLE",
    [V_WALL_VINE_COVERED] = "VINE_COVERED",
    [V_WALL_STUCCO] = "STUCCO",
    [V_WALL_ROUGH] = "ROUGH",
    [V_WALL_DARK] = "DARK",
    [V_WALL_LIGHT] = "LIGHT"
};

static const char * edgestylenames[V_FLOOR_EDGE_MAX] = {
    [V_FLOOR_EDGE_COBBLESTONE] = "COBBLESTONE"
};

/* the enum for the misc tiles starts at MISCTILEOFFSET so that the enumerated
 * names can be used diretly in the code; here however this means we need to
 * subtract MISCTILEOFFSET everywhere to get usable array indices */
static char *miscnames[MISCTILECOUNT] = {
    [V_MISC_PLAYER_INVIS - MISCTILEOFFSET] = "", /* make it impossible to assign a tile to V_MISC_PLAYER_INVIS */
    [V_MISC_FLOOR_NOT_VISIBLE - MISCTILEOFFSET] = "FLOOR_NOT_VISIBLE",
    [V_MISC_DOOR_WOOD_BROKEN - MISCTILEOFFSET] = "DOOR_WOOD_BROKEN",
    [V_MISC_HDOOR_WOOD_CLOSED - MISCTILEOFFSET] = "HDOOR_WOOD_CLOSED",
    [V_MISC_VDOOR_WOOD_CLOSED - MISCTILEOFFSET] = "VDOOR_WOOD_CLOSED",
    [V_MISC_VDOOR_WOOD_OPEN - MISCTILEOFFSET] = "VDOOR_WOOD_OPEN",
    [V_MISC_HDOOR_WOOD_OPEN - MISCTILEOFFSET] = "HDOOR_WOOD_OPEN",
    [V_MISC_TRAP_BEAR - MISCTILEOFFSET] = "TRAP_BEAR",
    [V_MISC_GRAVE - MISCTILEOFFSET] = "GRAVE",
    [V_MISC_ALTAR - MISCTILEOFFSET] = "ALTAR",
    [V_MISC_FOUNTAIN - MISCTILEOFFSET] = "FOUNTAIN",
    [V_MISC_STAIRS_UP - MISCTILEOFFSET] = "STAIRS_UP",
    [V_MISC_STAIRS_DOWN - MISCTILEOFFSET] = "STAIRS_DOWN",
    [V_MISC_SINK - MISCTILEOFFSET] = "SINK",
    [V_MISC_GAS_TRAP - MISCTILEOFFSET] = "GAS_TRAP",
    [V_MISC_TRAP_PIT - MISCTILEOFFSET] = "TRAP_PIT",
    [V_MISC_TRAP_POLYMORPH - MISCTILEOFFSET] = "TRAP_POLYMORPH",
    [V_MISC_TREE - MISCTILEOFFSET] = "TREE",
    [V_MISC_TRAP_MAGIC - MISCTILEOFFSET] = "TRAP_MAGIC",
    [V_MISC_TRAP_DOOR - MISCTILEOFFSET] = "TRAP_DOOR",
    [V_MISC_TRAP_WATER - MISCTILEOFFSET] = "TRAP_WATER",
    [V_MISC_TRAP_TELEPORTER - MISCTILEOFFSET] = "TRAP_TELEPORTER",
    [V_MISC_UNMAPPED_AREA - MISCTILEOFFSET] = "UNMAPPED_AREA",
    [V_MISC_HILITE_PET - MISCTILEOFFSET] = "HILITE_PET",
    [V_MISC_BARS - MISCTILEOFFSET] = "BARS",
    [V_MISC_THRONE - MISCTILEOFFSET] = "THRONE",
    [V_MISC_TRAP_ANTI_MAGIC - MISCTILEOFFSET] = "TRAP_ANTI_MAGIC",
    [V_MISC_TRAP_ARROW - MISCTILEOFFSET] = "TRAP_ARROW",
    [V_MISC_TRAP_FIRE - MISCTILEOFFSET] = "TRAP_FIRE",
    [V_MISC_ROLLING_BOULDER_TRAP - MISCTILEOFFSET] = "ROLLING_BOULDER_TRAP",
    [V_MISC_TRAP_SLEEPGAS - MISCTILEOFFSET] = "TRAP_SLEEPGAS",
    [V_MISC_ZAP_SLANT_RIGHT - MISCTILEOFFSET] = "ZAP_SLANT_RIGHT",
    [V_MISC_ZAP_SLANT_LEFT - MISCTILEOFFSET] = "ZAP_SLANT_LEFT",
    [V_MISC_ZAP_HORIZONTAL - MISCTILEOFFSET] = "ZAP_HORIZONTAL",
    [V_MISC_ZAP_VERTICAL - MISCTILEOFFSET] = "ZAP_VERTICAL",
    [V_MISC_LADDER_UP - MISCTILEOFFSET] = "LADDER_UP",
    [V_MISC_LADDER_DOWN - MISCTILEOFFSET] = "LADDER_DOWN",
    [V_MISC_RESIST_SPELL_1 - MISCTILEOFFSET] = "RESIST_SPELL_1",
    [V_MISC_RESIST_SPELL_2 - MISCTILEOFFSET] = "RESIST_SPELL_2",
    [V_MISC_RESIST_SPELL_3 - MISCTILEOFFSET] = "RESIST_SPELL_3",
    [V_MISC_RESIST_SPELL_4 - MISCTILEOFFSET] = "RESIST_SPELL_4",
    [V_MISC_WEB_TRAP - MISCTILEOFFSET] = "WEB_TRAP",
    [V_MISC_DART_TRAP - MISCTILEOFFSET] = "DART_TRAP",
    [V_MISC_FALLING_ROCK_TRAP - MISCTILEOFFSET] = "FALLING_ROCK_TRAP",
    [V_MISC_SQUEAKY_BOARD - MISCTILEOFFSET] = "SQUEAKY_BOARD",
    [V_MISC_MAGIC_PORTAL - MISCTILEOFFSET] = "MAGIC_PORTAL",
    [V_MISC_SPIKED_PIT - MISCTILEOFFSET] = "SPIKED_PIT",
    [V_MISC_HOLE - MISCTILEOFFSET] = "HOLE",
    [V_MISC_LEVEL_TELEPORTER - MISCTILEOFFSET] = "LEVEL_TELEPORTER",
    [V_MISC_MAGIC_TRAP - MISCTILEOFFSET] = "MAGIC_TRAP",
    [V_MISC_DIGBEAM - MISCTILEOFFSET] = "DIGBEAM",
    [V_MISC_FLASHBEAM - MISCTILEOFFSET] = "FLASHBEAM",
    [V_MISC_BOOMLEFT - MISCTILEOFFSET] = "BOOMLEFT",
    [V_MISC_BOOMRIGHT - MISCTILEOFFSET] = "BOOMRIGHT",
    [V_MISC_HCDBRIDGE - MISCTILEOFFSET] = "HCDBRIDGE",
    [V_MISC_VCDBRIDGE - MISCTILEOFFSET] = "VCDBRIDGE",
    [V_MISC_VODBRIDGE - MISCTILEOFFSET] = "VODBRIDGE",
    [V_MISC_HODBRIDGE - MISCTILEOFFSET] = "HODBRIDGE",
    [V_MISC_CLOUD - MISCTILEOFFSET] = "CLOUD",
    [V_MISC_OFF_MAP - MISCTILEOFFSET] = "OFF_MAP",
    [V_MISC_FLOOR_HIGHLIGHT - MISCTILEOFFSET] = "FLOOR_HIGHLIGHT",
    [V_MISC_LAND_MINE - MISCTILEOFFSET] = "LAND_MINE",
    [V_MISC_LAWFUL_PRIEST - MISCTILEOFFSET] = "LAWFUL_PRIEST",
    [V_MISC_CHAOTIC_PRIEST - MISCTILEOFFSET] = "CHAOTIC_PRIEST",
    [V_MISC_NEUTRAL_PRIEST - MISCTILEOFFSET] = "NEUTRAL_PRIEST",
    [V_MISC_UNALIGNED_PRIEST - MISCTILEOFFSET] = "UNALIGNED_PRIEST",
#if defined(REINCARNATION)
    [V_MISC_ROGUE_LEVEL_A - MISCTILEOFFSET] = "ROGUE_LEVEL_A",
    [V_MISC_ROGUE_LEVEL_B - MISCTILEOFFSET] = "ROGUE_LEVEL_B",
    [V_MISC_ROGUE_LEVEL_C - MISCTILEOFFSET] = "ROGUE_LEVEL_C",
    [V_MISC_ROGUE_LEVEL_D - MISCTILEOFFSET] = "ROGUE_LEVEL_D",
    [V_MISC_ROGUE_LEVEL_E - MISCTILEOFFSET] = "ROGUE_LEVEL_E",
    [V_MISC_ROGUE_LEVEL_F - MISCTILEOFFSET] = "ROGUE_LEVEL_F",
    [V_MISC_ROGUE_LEVEL_G - MISCTILEOFFSET] = "ROGUE_LEVEL_G",
    [V_MISC_ROGUE_LEVEL_H - MISCTILEOFFSET] = "ROGUE_LEVEL_H",
    [V_MISC_ROGUE_LEVEL_I - MISCTILEOFFSET] = "ROGUE_LEVEL_I",
    [V_MISC_ROGUE_LEVEL_J - MISCTILEOFFSET] = "ROGUE_LEVEL_J",
    [V_MISC_ROGUE_LEVEL_K - MISCTILEOFFSET] = "ROGUE_LEVEL_K",
    [V_MISC_ROGUE_LEVEL_L - MISCTILEOFFSET] = "ROGUE_LEVEL_L",
    [V_MISC_ROGUE_LEVEL_M - MISCTILEOFFSET] = "ROGUE_LEVEL_M",
    [V_MISC_ROGUE_LEVEL_N - MISCTILEOFFSET] = "ROGUE_LEVEL_N",
    [V_MISC_ROGUE_LEVEL_O - MISCTILEOFFSET] = "ROGUE_LEVEL_O",
    [V_MISC_ROGUE_LEVEL_P - MISCTILEOFFSET] = "ROGUE_LEVEL_P",
    [V_MISC_ROGUE_LEVEL_Q - MISCTILEOFFSET] = "ROGUE_LEVEL_Q",
    [V_MISC_ROGUE_LEVEL_R - MISCTILEOFFSET] = "ROGUE_LEVEL_R",
    [V_MISC_ROGUE_LEVEL_S - MISCTILEOFFSET] = "ROGUE_LEVEL_S",
    [V_MISC_ROGUE_LEVEL_T - MISCTILEOFFSET] = "ROGUE_LEVEL_T",
    [V_MISC_ROGUE_LEVEL_U - MISCTILEOFFSET] = "ROGUE_LEVEL_U",
    [V_MISC_ROGUE_LEVEL_V - MISCTILEOFFSET] = "ROGUE_LEVEL_V",
    [V_MISC_ROGUE_LEVEL_W - MISCTILEOFFSET] = "ROGUE_LEVEL_W",
    [V_MISC_ROGUE_LEVEL_X - MISCTILEOFFSET] = "ROGUE_LEVEL_X",
    [V_MISC_ROGUE_LEVEL_Y - MISCTILEOFFSET] = "ROGUE_LEVEL_Y",
    [V_MISC_ROGUE_LEVEL_Z - MISCTILEOFFSET] = "ROGUE_LEVEL_Z",
#endif
    [V_MISC_ENGULF_FIRE_VORTEX - MISCTILEOFFSET] = "ENGULF_FIRE_VORTEX",
    [V_MISC_ENGULF_FOG_CLOUD - MISCTILEOFFSET] = "ENGULF_FOG_CLOUD",
    [V_MISC_ENGULF_AIR_ELEMENTAL - MISCTILEOFFSET] = "ENGULF_AIR_ELEMENTAL",
    [V_MISC_ENGULF_STEAM_VORTEX - MISCTILEOFFSET] = "ENGULF_STEAM_VORTEX",
    [V_MISC_ENGULF_PURPLE_WORM - MISCTILEOFFSET] = "ENGULF_PURPLE_WORM",
    [V_MISC_ENGULF_JUIBLEX - MISCTILEOFFSET] = "ENGULF_JUIBLEX",
    [V_MISC_ENGULF_OCHRE_JELLY - MISCTILEOFFSET] = "ENGULF_OCHRE_JELLY",
    [V_MISC_ENGULF_LURKER_ABOVE - MISCTILEOFFSET] = "ENGULF_LURKER_ABOVE",
    [V_MISC_ENGULF_TRAPPER - MISCTILEOFFSET] = "ENGULF_TRAPPER",
    [V_MISC_ENGULF_DUST_VORTEX - MISCTILEOFFSET] = "ENGULF_DUST_VORTEX",
    [V_MISC_ENGULF_ICE_VORTEX - MISCTILEOFFSET] = "ENGULF_ICE_VORTEX",
    [V_MISC_ENGULF_ENERGY_VORTEX - MISCTILEOFFSET] = "ENGULF_ENERGY_VORTEX",
    [V_MISC_WARNLEV_1 - MISCTILEOFFSET] = "WARNLEV_1",
    [V_MISC_WARNLEV_2 - MISCTILEOFFSET] = "WARNLEV_2",
    [V_MISC_WARNLEV_3 - MISCTILEOFFSET] = "WARNLEV_3",
    [V_MISC_WARNLEV_4 - MISCTILEOFFSET] = "WARNLEV_4",
    [V_MISC_WARNLEV_5 - MISCTILEOFFSET] = "WARNLEV_5",
    [V_MISC_WARNLEV_6 - MISCTILEOFFSET] = "WARNLEV_6",
    [V_MISC_INVISIBLE_MONSTER - MISCTILEOFFSET] = "INVISIBLE_MONSTER",
    [V_MISC_STINKING_CLOUD - MISCTILEOFFSET] = "STINKING_CLOUD",
    [V_MISC_TOILET - MISCTILEOFFSET] = "TOILET",
    [V_MISC_CAVEWOMAN - MISCTILEOFFSET] = "CAVEWOMAN",
    [V_MISC_PRIESTESS - MISCTILEOFFSET] = "PRIESTESS",
    [V_MISC_SUCCUBUS - MISCTILEOFFSET] = "SUCCUBUS"
};

char *cursornames[V_CURSOR_MAX] = {
    [V_CURSOR_NORMAL] = "NORMAL",
    [V_CURSOR_SCROLLRIGHT] = "SCROLLRIGHT",
    [V_CURSOR_SCROLLLEFT] = "SCROLLLEFT",
    [V_CURSOR_SCROLLUP] = "SCROLLUP",
    [V_CURSOR_SCROLLDOWN] = "SCROLLDOWN",
    [V_CURSOR_SCROLLUPLEFT] = "SCROLLUPLEFT",
    [V_CURSOR_SCROLLUPRIGHT] = "SCROLLUPRIGHT",
    [V_CURSOR_SCROLLDOWNLEFT] = "SCROLLDOWNLEFT",
    [V_CURSOR_SCROLLDOWNRIGHT] = "SCROLLDOWNRIGHT",
    [V_CURSOR_TARGET_GREEN] = "TARGET_GREEN",
    [V_CURSOR_TARGET_RED] = "TARGET_RED",
    [V_CURSOR_TARGET_INVALID] = "TARGET_INVALID",
    [V_CURSOR_TARGET_HELP] = "TARGET_HELP",
    [V_CURSOR_HOURGLASS] = "HOURGLASS",
    [V_CURSOR_OPENDOOR] = "OPENDOOR",
    [V_CURSOR_STAIRS] = "STAIRS",
    [V_CURSOR_GOBLET] = "GOBLET"
};



extern int line_number; /* the lexer's */

static void init_objnames();
static void init_monnames();
static void init_explnames();


/* parse the configuration file and prepare the data arrays needed by the rest of vulthack 
 * This function is the only one that should be called from outside */
/* a floor decoration names its piece of a style in four bits */
#define V_FLOOR_DEFAULT_PIECES 16

/* how many lines of the file being read were not in order, and the first */
static int tileconf_errors, tileconf_error_line;

extern int vh_tileconf_pending_eol;


/* The parser and the functions below report a line that is not in order
 * here.  The line is left out and reading goes on: a mistake in one line
 * costs that tile or style, not the game. */
void yyerror(const char *str)
{
    if (!tileconf_errors)
        tileconf_error_line = line_number;
    tileconf_errors++;

    fprintf(stderr, "vulthack_tiles.conf, line %d: %s\n", line_number, str);
    vh_write_log(V_LOG_ERROR, NULL, 0, "Tile config: line %d: %s\n", line_number, str);
}


int vh_tileconf_error_line(void)
{
    return tileconf_error_line;
}


int vh_parse_tileconf(FILE *fp, struct gametiles **gt_ptr)
{
    int i, j, tilenum, loadnum;
    int typeoffset[NUM_TILETYPES];
    vh_tile *tile;
    char messagebuf[512];
    struct gametiles * gametiles;
    char floor_defaulted[V_FLOOR_STYLE_MAX];

    /* init the names for all types of tiles except walls, floors and edges, where the names are dynamic */
    init_objnames(); /* init TT_OBJECT and TT_OBJICON */
    init_monnames(); /* init TT_MONSTER, TT_STATUE and TT_FIGURINE */
    init_explnames();/* TT_EXPL */

    /* nothing is kept from a file read earlier */
    tileconf_errors = 0;
    tileconf_error_line = 0;
    memset(tmp_wallstyles, 0, sizeof(tmp_wallstyles));
    memset(tmp_flooredges, 0, sizeof(tmp_flooredges));
    for (i = 0; i < V_FLOOR_STYLE_MAX; i++)
    {
        free(floorstyles[i].array);
        floorstyles[i].array = NULL;
        floorstyles[i].x = floorstyles[i].y = 0;
    }

    vh_typecount[TT_MISC] = MISCTILECOUNT;
    tilenames[TT_MISC] = miscnames;
    vh_typecount[TT_CURSOR] = V_CURSOR_MAX;
    tilenames[TT_CURSOR] = cursornames;

    vh_typecount[TT_WALL] = 0;
    tilenames[TT_WALL] = NULL; /* grows as the config names tiles */
    vh_typecount[TT_FLOOR] = 0;
    tilenames[TT_FLOOR] = NULL; /* grows as the config names tiles */
    vh_typecount[TT_EDGE] = 0;
    tilenames[TT_EDGE] = NULL; /* grows as the config names tiles */

    for (i = 0; i < NUM_TILETYPES; i++)
    {
        tmp_gametiles[i] = vh_xcalloc(vh_typecount[i], sizeof(tmp_tile));
    }

    /* tell the lexer about the input file and start the parser; the file
     * may be read more than once, and errors name the line */
    line_number = 1;
    vh_tileconf_pending_eol = 0;
    yyrestart(fp);
    yyparse();

    /* a floor style that the file does not give, or gives wrongly, is one
     * tile: the first floor tile.  The map divides by a style's size. */
    for (i = 0; i < V_FLOOR_STYLE_MAX; i++)
        if (!floorstyles[i].array)
        {
            vh_write_log(V_LOG_NOTE, NULL, 0, "Tile config: no floor style %s, using the first floor tile\n",
                               floorstylenames[i]);
            /* room for every piece a carpet or mural may be asked for */
            floorstyles[i].x = floorstyles[i].y = 1;
            floorstyles[i].array = vh_xcalloc(V_FLOOR_DEFAULT_PIECES, sizeof(int));
            floor_defaulted[i] = 1;
        }
        else
            floor_defaulted[i] = 0;

    /* the config has now been read and we know how many tiles of each type
     * there are, so offsets into the final tile array can be computed */
    typeoffset[0] = 0;
    for (i = 1; i < NUM_TILETYPES; i++)
        typeoffset[i] = typeoffset[i-1] + vh_typecount[i-1];


    *gt_ptr = vh_xcalloc(GAMETILECOUNT, sizeof(struct gametiles));
    gametiles = *gt_ptr;

    /* build gametiles from the info in tmp_gametiles */
    for (i = 0; i < NUM_TILETYPES; i++)
    {
        for (j = 0; j < vh_typecount[i]; j++)
        {
            tilenum = typeoffset[i] + j;

            /* use given tile */
            if (tmp_gametiles[i][j].filename && tmp_gametiles[i][j].ptr_type == -1 && tmp_gametiles[i][j].ptr_num == -1)
            {
                gametiles[tilenum].filename = vh_xstrdup(tmp_gametiles[i][j].filename);
                gametiles[tilenum].ptr = -1;
                gametiles[tilenum].hs_x = tmp_gametiles[i][j].hs_x;
                gametiles[tilenum].hs_y = tmp_gametiles[i][j].hs_y;
            }
            /* redirect to another tile */
            else if (tmp_gametiles[i][j].is_set && !tmp_gametiles[i][j].filename)
            {
                gametiles[tilenum].filename = NULL;
                gametiles[tilenum].ptr = typeoffset[tmp_gametiles[i][j].ptr_type] + tmp_gametiles[i][j].ptr_num;
                gametiles[tilenum].hs_x = 0;
                gametiles[tilenum].hs_y = 0;
            }
            /* use default tile */
            else
            {
                /* statues and figurines of most monsters have always used the default */
                if (i == TT_OBJECT || i == TT_OBJICON || i == TT_MONSTER || vh_opts.debug)
                    vh_write_log(V_LOG_NOTE, NULL, 0, "Tile config: no tile for %s.%s, using the default\n",
                                       typenames[i], tilenames[i][j]);
                gametiles[tilenum].ptr = typeoffset[deftiles[i].ptr_type] + deftiles[i].ptr_num;
                gametiles[tilenum].hs_x = deftiles[i].hs_x;
                gametiles[tilenum].hs_y = deftiles[i].hs_y;
            }
        }
    }


    /* A tile may point to one that itself points on ("gold dragon scale
     * mail looks like the yellow one, which looks like scale mail").  The
     * rest of the interface follows one pointer only, so every tile is
     * made to point at the tile that has the picture.  This needs all of
     * gametiles, because a tile may point to one further down. */
    for (i = 0; i < NUM_TILETYPES; i++)
    {
        for (j = 0; j < vh_typecount[i]; j++)
        {
            int hops = 0, target;

            tilenum = typeoffset[i] + j;
            if (gametiles[tilenum].filename || gametiles[tilenum].ptr == -1)
                continue;

            target = gametiles[tilenum].ptr;
            while (!gametiles[target].filename && gametiles[target].ptr != -1 &&
                   hops++ < GAMETILECOUNT)
                target = gametiles[target].ptr;

            if (gametiles[target].filename)
                gametiles[tilenum].ptr = target;
            else
                /* tiles that point at each other in a circle, or at one
                 * that has nothing */
                vh_write_log(V_LOG_NOTE, NULL, 0, "Tile config: %s.%s points to no picture\n",
                                   typenames[i], tilenames[i][j]);
        }
    }


    if (vh_opts.debug)
    {
        /* validate all the tiles. this must be done in a separate loop as there may be
        * forward references which won't work until gametiles is fully initialized */
        for (i = 0; i < NUM_TILETYPES; i++)
        {
            for (j = 0; j < vh_typecount[i]; j++)
            {
                tilenum = typeoffset[i] + j;
                loadnum = tilenum;
                if (!gametiles[tilenum].filename && gametiles[tilenum].ptr != -1)
                    loadnum = gametiles[tilenum].ptr;

                tile = vh_load_tile(loadnum);
                if (!tile)
                {
                    if (gametiles[tilenum].filename)
                        snprintf(messagebuf, sizeof(messagebuf), "%s.%s: \"%s\" cannot be loaded",
                                typenames[i], tilenames[i][j], gametiles[tilenum].filename);
                    else
                        snprintf(messagebuf, sizeof(messagebuf), "%s.%s: invalid redirection",
                                typenames[i], tilenames[i][j]);

                    if (iflags.window_inited == TRUE)
                        pline("%s", messagebuf);
                    else
                        printf("Tile config: %s\n", messagebuf);

                    vh_write_log(V_LOG_NOTE, __FILE__, __LINE__, "Tile config: %s\n", messagebuf);
                }
                else
                {
                    SDL_DestroySurface(tile->graphic);
                    free(tile);
                }
            }
        }
    }

    /* special fixup for V_MISC_PLAYER_INVIS: it does not have a tile image,
     * nor should it redirect as it is handled specially */
    gametiles[V_MISC_PLAYER_INVIS].ptr = -1;


    /* free tilenames etc */
    for (i = 0; i < NUM_TILETYPES; i++)
    {
        for (j = 0; j < vh_typecount[i]; j++)
        {
            if (i != TT_MISC && i != TT_CURSOR)
            {
                if (tilenames[i][j])
                    free(tilenames[i][j]);
                tilenames[i][j] = NULL;
            }

            if (tmp_gametiles[i][j].filename)
                free(tmp_gametiles[i][j].filename);
            tmp_gametiles[i][j].filename = NULL;
        }
        free(tmp_gametiles[i]);
    }

    free(tilenames[TT_OBJECT]);
    free(tilenames[TT_MONSTER]);
    free(tilenames[TT_EXPL]);
    free(tilenames[TT_WALL]);
    free(tilenames[TT_FLOOR]);
    free(tilenames[TT_EDGE]);


    /* build wall arrays */
    for (i = 0; i < V_WALL_STYLE_MAX; i++)
    {
        walls_full[i].west = tmp_wallstyles[i][0] + typeoffset[TT_WALL];
        walls_full[i].north = tmp_wallstyles[i][1] + typeoffset[TT_WALL];
        walls_full[i].south = tmp_wallstyles[i][2] + typeoffset[TT_WALL];
        walls_full[i].east = tmp_wallstyles[i][3] + typeoffset[TT_WALL];

        walls_half[i].west = tmp_wallstyles[i][4] + typeoffset[TT_WALL];
        walls_half[i].north = tmp_wallstyles[i][5] + typeoffset[TT_WALL];
        walls_half[i].south = tmp_wallstyles[i][6] + typeoffset[TT_WALL];
        walls_half[i].east = tmp_wallstyles[i][7] + typeoffset[TT_WALL];
    }


    for (i = 0; i < V_FLOOR_EDGE_MAX; i++)
        for (j = 0; j < 12; j++)
            flooredges[i].dir[j] = tmp_flooredges[i][j] + typeoffset[TT_EDGE];


    for (i = 0; i < V_FLOOR_STYLE_MAX; i++)
    {
        int pieces = floor_defaulted[i] ? V_FLOOR_DEFAULT_PIECES
                                        : floorstyles[i].x * floorstyles[i].y;

        for (j = 0; j < pieces; j++)
            floorstyles[i].array[j] = floorstyles[i].array[j] + typeoffset[TT_FLOOR];
    }

    return tileconf_errors;
}


/* the following functions are called by the parser */

int vh_get_tiletype_from_name(char* name)
{
    int i;
    for (i = 0; i < NUM_TILETYPES; i++)
        if (strcmp(name, typenames[i]) == 0)
            return i;

    yyerror("invalid tile type");
    return -1;
}


int vh_get_wallstyle_from_name(char *name)
{
    int i;
    for (i = 0; i < V_WALL_STYLE_MAX; i++)
        if (strcmp(name, wallstylenames[i]) == 0)
            return i;

    yyerror("invalid wall style name");
    return -1;
}


int vh_get_edgestyle_from_name(char *name)
{
    int i;
    for (i = 0; i < V_FLOOR_EDGE_MAX; i++)
        if (strcmp(name, edgestylenames[i]) == 0)
            return i;

    yyerror("invalid edge style name");
    return -1;
}


int vh_get_floorstyle_from_name(char *name)
{
    int i;
    for (i = 0; i < V_FLOOR_STYLE_MAX; i++)
        if (strcmp(name, floorstylenames[i]) == 0)
            return i;

    yyerror("invalid floor style name");
    return -1;
}


int vh_get_tile_index(int type, char * name, int allow_expand)
{
    int i, index;

    if (type < 0 || type >= NUM_TILETYPES)
    {
        yyerror("invalid tile type");
        return -1;
    }

    index = -1;
    for (i = 0; i < vh_typecount[type]; i++)
        if (strcmp(name, tilenames[type][i]) == 0)
            index = i;

    if (index == -1) {
        if ((type == TT_WALL || type == TT_FLOOR || type == TT_EDGE) && allow_expand)
        {
            index = vh_typecount[type];

            vh_typecount[type]++;
            tilenames[type] = vh_xrealloc(tilenames[type], vh_typecount[type], sizeof(char*));
            tmp_gametiles[type] = vh_xrealloc(tmp_gametiles[type], vh_typecount[type], sizeof(tmp_tile));
            memset(&tmp_gametiles[type][index], 0, sizeof(tmp_tile));

            tilenames[type][index] = vh_xstrdup(name);
        }
        else if (vh_opts.debug)
            /* expected: the config still has entries from Slash'EM and from
             * older versions of NetHack */
            vh_write_log(V_LOG_NOTE, NULL, 0, "Tile config: %s.%s is not something this game has\n",
                               typenames[type], name);
    }

    return index;
}


void vh_add_tile(int tiletype, char *tilename, char *filename, int xoffset, int yoffset)
{
    int tilenum;

    /* an unknown type of tile has been reported */
    if (tiletype < 0)
        return;

    tilenum = vh_get_tile_index(tiletype, tilename, 1);
    if (tilenum == -1)
        return;

    tmp_gametiles[tiletype][tilenum].filename = vh_xstrdup(filename);
    tmp_gametiles[tiletype][tilenum].ptr_type = -1;
    tmp_gametiles[tiletype][tilenum].ptr_num = -1;
    tmp_gametiles[tiletype][tilenum].hs_x = xoffset;
    tmp_gametiles[tiletype][tilenum].hs_y = yoffset;
    tmp_gametiles[tiletype][tilenum].is_set = 1;
}


void vh_redirect_tile(int tiletype, char *tilename, int redir_tiletype, char *redir_tilename)
{
    int src, dst;

    /* an unknown type of tile has been reported */
    if (tiletype < 0 || redir_tiletype < 0)
        return;

    dst = vh_get_tile_index(redir_tiletype, redir_tilename, 1);
    if (dst == -1)
        return;

    if (strcmp("default", tilename) == 0)
    {
        deftiles[tiletype].filename = NULL;
        deftiles[tiletype].ptr_type = redir_tiletype;
        deftiles[tiletype].ptr_num = dst;
        deftiles[tiletype].hs_x = 0;
        deftiles[tiletype].hs_y = 0;
    }
    else
    {
        src = vh_get_tile_index(tiletype, tilename, 1);
        if (src == -1)
            return;

        tmp_gametiles[tiletype][src].filename = NULL;
        tmp_gametiles[tiletype][src].ptr_type = redir_tiletype;
        tmp_gametiles[tiletype][src].ptr_num = dst;
        tmp_gametiles[tiletype][src].hs_x = 0;
        tmp_gametiles[tiletype][src].hs_y = 0;
        tmp_gametiles[tiletype][src].is_set = 1;
    }
}


void vh_setup_wallstyle(int style_id, char * full_w, char * full_n, char * full_s, char * full_e,
                                   char * half_w, char * half_n, char * half_s, char * half_e)
{
    char *names[8] = { full_w, full_n, full_s, full_e, half_w, half_n, half_s, half_e };
    int tiles[8];
    int i;

    /* an unknown style has been reported */
    if (style_id < 0)
        return;

    for (i = 0; i < 8; i++)
    {
        tiles[i] = vh_get_tile_index(TT_WALL, names[i], 0);
        if (tiles[i] == -1)
        {
            /* the style stays as it was */
            yyerror("all given walltiles must be defined");
            return;
        }
    }

    memcpy(tmp_wallstyles[style_id], tiles, sizeof(tiles));
}


void vh_setup_edgestyle(int style_id, char *edge01, char *edge02, char *edge03, char *edge04,
                                   char *edge05, char *edge06, char *edge07, char *edge08,
                                   char *edge09, char *edge10, char *edge11, char *edge12)
{
    char *names[12] = { edge01, edge02, edge03, edge04, edge05, edge06,
                        edge07, edge08, edge09, edge10, edge11, edge12 };
    int tiles[12];
    int i;

    /* an unknown style has been reported */
    if (style_id < 0)
        return;

    for (i = 0; i < 12; i++)
    {
        tiles[i] = vh_get_tile_index(TT_EDGE, names[i], 0);
        if (tiles[i] == -1)
        {
            /* the style stays as it was */
            yyerror("all given edge tiles must be defined");
            return;
        }
    }

    memcpy(tmp_flooredges[style_id], tiles, sizeof(tiles));
}


void vh_setup_floorstyle(int style_id, int x, int y, int *tilearray)
{
    /* given twice: the later one counts */
    free(floorstyles[style_id].array);

    floorstyles[style_id].x = x;
    floorstyles[style_id].y = y;
    floorstyles[style_id].array = tilearray;
}


static void init_objnames()
{
    int i;
    char *c, *nameptr;
    int unnamed_cnt[MAXOCLASSES];

    static const char *objclassnames[] = { 0,
            "Illegal objects", "Weapons", "Armor", "Rings", "Amulets",
            "Tools", "Comestibles", "Potions", "Scrolls", "Spellbooks",
            "Wands", "Coins", "Gems", "Boulders/Statues", "Iron balls",
            "Chains", "Venoms"
    };

    memset(unnamed_cnt, 0, MAXOCLASSES * sizeof(int));

    vh_typecount[TT_OBJECT] = OBJTILECOUNT;

    tilenames[TT_OBJECT] = vh_xcalloc(vh_typecount[TT_OBJECT], sizeof(char*));

    for (i = 0; i < NUM_OBJECTS; i++)
    {
        tilenames[TT_OBJECT][i] = vh_xmalloc(41 * sizeof(char)); /* makedefs uses max 30 chars + '\0' */
        tilenames[TT_OBJECT][i][0] = '\0';
        tilenames[TT_OBJECT][i][40] = '\0';

        if (!obj_descr[i].oc_name)
        {
            unnamed_cnt[(int)objects[i].oc_class]++;
            snprintf(tilenames[TT_OBJECT][i], 40, "%3.3s unnamed %d",
                     objclassnames[(int)objects[i].oc_class], unnamed_cnt[(int)objects[i].oc_class]);
        }
        else
        {
            nameptr = (char*)obj_descr[i].oc_name;

            /* the stand-ins for a whole class of objects, shown for things
             * that have not been seen well enough to tell what they are,
             * are named GENERIC_POTION and so on */
            if (!strncmp(nameptr, "generic ", 8))
                snprintf(tilenames[TT_OBJECT][i], 40, "%s", nameptr);
            else switch (objects[i].oc_class)
            {
                case WAND_CLASS:
                    snprintf(tilenames[TT_OBJECT][i], 40, "WAN_%s", nameptr); break;
                case RING_CLASS:
                    snprintf(tilenames[TT_OBJECT][i], 40, "RIN_%s", nameptr); break;
                case POTION_CLASS:
                    snprintf(tilenames[TT_OBJECT][i], 40, "POT_%s", nameptr); break;
                case SPBOOK_CLASS:
                    snprintf(tilenames[TT_OBJECT][i], 40, "SPE_%s", nameptr); break;
                case SCROLL_CLASS:
                    snprintf(tilenames[TT_OBJECT][i], 40, "SCR_%s", nameptr); break;
                case AMULET_CLASS:
                    if(objects[i].oc_material == PLASTIC)
                        snprintf(tilenames[TT_OBJECT][i], 40, "FAKE_AMULET_OF_YENDOR");
                    else
                        snprintf(tilenames[TT_OBJECT][i], 40, "%s", obj_descr[i].oc_name); break;
                case GEM_CLASS:
                    if (objects[i].oc_material == GLASS)
                    {
                        switch (objects[i].oc_color)
                        {
                            case CLR_WHITE:  snprintf(tilenames[TT_OBJECT][i], 40, "GEM_WHITE_GLASS"); break;
                            case CLR_BLUE:   snprintf(tilenames[TT_OBJECT][i], 40, "GEM_BLUE_GLASS");  break;
                            case CLR_RED:    snprintf(tilenames[TT_OBJECT][i], 40, "GEM_RED_GLASS");   break;
                            case CLR_BROWN:  snprintf(tilenames[TT_OBJECT][i], 40, "GEM_BROWN_GLASS"); break;
                            case CLR_ORANGE: snprintf(tilenames[TT_OBJECT][i], 40, "GEM_ORANGE_GLASS");break;
                            case CLR_YELLOW: snprintf(tilenames[TT_OBJECT][i], 40, "GEM_YELLOW_GLASS");break;
                            case CLR_BLACK:  snprintf(tilenames[TT_OBJECT][i], 40, "GEM_BLACK_GLASS"); break;
                            case CLR_GREEN:  snprintf(tilenames[TT_OBJECT][i], 40, "GEM_GREEN_GLASS"); break;
                            case CLR_MAGENTA:snprintf(tilenames[TT_OBJECT][i], 40, "GEM_VIOLET_GLASS");break;
                        }
                        glassgems[objects[i].oc_color] = i;
                    }
                    else
                        snprintf(tilenames[TT_OBJECT][i], 40, "%s", nameptr); break;
                    break;
                default:
                    snprintf(tilenames[TT_OBJECT][i], 40, "%s", nameptr); break;
            }
        }

        for (c = tilenames[TT_OBJECT][i]; *c; c++)
        {
            if (*c >= 'a' && *c <= 'z') *c -= (char)('a' - 'A');
            else if ((*c < 'A' || *c > 'Z') && !isdigit(*c)) *c = '_';
        }

    }

    /* fix up the slime mold as it's name varies and we can't count on it being called "slime mold" */
    free(tilenames[TT_OBJECT][SLIME_MOLD]);
    tilenames[TT_OBJECT][SLIME_MOLD] = vh_xstrdup("SLIME_MOLD");

    vh_typecount[TT_OBJICON] = vh_typecount[TT_OBJECT];
    tilenames[TT_OBJICON] = tilenames[TT_OBJECT];
}



static void init_monnames()
{
    char * c;
    int i;

    vh_typecount[TT_MONSTER] = MONTILECOUNT;

    tilenames[TT_MONSTER] = vh_xcalloc(vh_typecount[TT_MONSTER], sizeof(char*));

    for (i = 0; mons[i].mlet; i++)
    {
        tilenames[TT_MONSTER][i] = vh_xmalloc(64 * sizeof(char));
        if (mons[i].mlet == S_HUMAN && !strncmp(mons[i].pmnames[NEUTRAL], "were", 4))
            snprintf(tilenames[TT_MONSTER][i], 64, "PM_HUMAN_%s", mons[i].pmnames[NEUTRAL]);
        else
            snprintf(tilenames[TT_MONSTER][i], 64, "PM_%s", mons[i].pmnames[NEUTRAL]);

        for (c = tilenames[TT_MONSTER][i]; *c; c++)
        {
            if (*c >= 'a' && *c <= 'z') *c -= (char)('a' - 'A');
            else if (*c < 'A' || *c > 'Z') *c = '_';
        }
    }

    vh_typecount[TT_STATUE] = vh_typecount[TT_MONSTER];
    tilenames[TT_STATUE] = tilenames[TT_MONSTER];

    vh_typecount[TT_FIGURINE] = vh_typecount[TT_MONSTER];
    tilenames[TT_FIGURINE] = tilenames[TT_MONSTER];
}



static void init_explnames()
{
    int i, j;
    const char * explosion_names[] = {"DARK", "NOXIOUS", "MUDDY", "WET", "MAGICAL", "FIERY", "FROSTY"};

    vh_typecount[TT_EXPL] = EXPL_MAX * 9;

    tilenames[TT_EXPL] = vh_xcalloc(vh_typecount[TT_EXPL], sizeof(char*));

    for (i = 0; i < EXPL_MAX; i++)
    {
        for (j = 0; j < 9; j++)
        {
            tilenames[TT_EXPL][i*9+j] = vh_xmalloc(64 * sizeof(char));
            snprintf(tilenames[TT_EXPL][i*9+j], 64, "%s_%d", explosion_names[i], j+1);
        }
    }
}

