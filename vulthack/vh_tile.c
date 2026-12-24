/* Copyright (c) Daniel Thaler, 2006, 2008                        */
/* NetHack may be freely redistributed.  See license for details. */

#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "hack.h"

#if !defined WIN32
    #include <sys/mman.h>
#endif

#include "vh_types.h"
#include "vh_tile.h"
#include "vh_util.h"
#include "vh_gra.h"
#include "vh_gfl.h"
#include "vh_map.h"
#include "vh_gen.h"
#include "vh_opt.h"
#include "vh_tileconfig.h"


#define TILEARRAYLEN (GAMETILECOUNT*3)

#define TILECACHE_MAXAGE 4

typedef struct {
    vh_tile *tile;
    int age;
} vh_tilecache_entry;


/* main tile arrays */
static vh_tilecache_entry *vh_tilecache;

/* semi-transparent black areas used to shade floortiles */
static SDL_Surface * vh_ftshade1;
static SDL_Surface * vh_ftshade2;

static struct gametiles *vh_gametiles;

static vh_tile *vh_make_alpha_player_tile(int monnum, double op_scale);
static inline vh_tile * vh_shade_tile(vh_tile *orig, int shadelevel);
static inline void vh_set_tile_alpha(vh_tile *tile, double opacity);



inline static void vh_free_tile(vh_tile *tile)
{
    SDL_DestroySurface(tile->graphic);
    free(tile);
}


/* flip the tile arrays and unload all tiles that were not used for 2 turns */
void vh_tilecache_discard(void)
{
    int i;
    for (i = 0; i < TILEARRAYLEN; i++)
    {
        if (vh_tilecache[i].tile)
            vh_free_tile(vh_tilecache[i].tile);
        vh_tilecache[i].tile = NULL;
        vh_tilecache[i].age = 0;
    }
}

void vh_tilecache_age(void)
{
    int i;
    for (i = 0; i < TILEARRAYLEN; i++)
    {
        vh_tilecache[i].age++;
        if (vh_tilecache[i].tile && vh_tilecache[i].age > TILECACHE_MAXAGE)
        {
            vh_free_tile(vh_tilecache[i].tile);
            vh_tilecache[i].tile = NULL;
        }
    }
}

void vh_tilecache_add(vh_tile *tile, int tile_id)
{
    if (vh_tilecache[tile_id].tile && vh_tilecache[tile_id].tile != tile)
        vh_free_tile(vh_tilecache[tile_id].tile);

    vh_tilecache[tile_id].tile = tile;
    vh_tilecache[tile_id].age = 0;
}


vh_tile *vh_tilecache_get(int tile_id)
{
    vh_tilecache[tile_id].age = 0;
    if (vh_tilecache[tile_id].tile)
        return vh_tilecache[tile_id].tile;
    return NULL;
}


void vh_put_tile_shaded(int x, int y, int tile_id, int shadelevel)
{
    vh_tile * tile = NULL;

    if (tile_id < 0)
        return;

    tile = vh_get_tile_shaded(tile_id, shadelevel);

    if (tile != NULL)
        vh_put_img(x + tile->xmod, y + tile->ymod, tile->graphic);
}


/* vh_get_tile is responsible for tile "administration"
 * if the tile is already loaded it will return a pointer to it
 * otherwise it loads the tile, stores the pointer and returns it */
vh_tile * vh_get_tile_shaded(int tile_id, int shadelevel)
{
    vh_tile *tile;
    int shaded_id = tile_id + shadelevel * GAMETILECOUNT;

    if (tile_id < 0)
        return NULL;

    /* modifiying the tile_id: must come first */
    /* if we have an object, we manipulate the tile id to give shuffled objects */
    if (TILE_IS_OBJECT(tile_id))
        tile_id = objects[tile_id].oc_descr_idx;
    else if (TILE_IS_OBJICON(tile_id))
        tile_id = objects[tile_id - ICOTILEOFFSET].oc_descr_idx + ICOTILEOFFSET;

    /* if the tile is merely a pointer to another tile we modify the tile_id */
    if (vh_gametiles[tile_id].ptr != -1)
        tile_id = vh_gametiles[tile_id].ptr;


    /* specialized load functions: second */
    /* if you are invisible you have the V_TILE_PLAYER_INVIS. here we give that tile a meaning */
    if (tile_id == V_MISC_PLAYER_INVIS)
        tile = vh_make_alpha_player_tile(u.umonnum, canseeself() ? 0.6 : 0.35);

    else
        /* if shadelevel == 0 then shaded_id == tile_id */
        tile = vh_tilecache_get(shaded_id);

    if (!tile) /* never true if tile_id == V_MISC_PLAYER_INVIS */
    {
        if (shadelevel > 0)
        {
            tile = vh_get_tile_shaded(tile_id, 0);
            tile = vh_shade_tile(tile, shadelevel);
        }
        else
            tile = vh_load_tile(tile_id);
    }

    vh_tilecache_add(tile, shaded_id);

    return tile;
}


/* vh_load_tile is the actual tile loader
 * it returns a pointer to the tile; the caller is expected to free it */
/* what the tile configuration says about a tile, for reading; NULL for a
 * number that is no tile */
const struct gametiles *vh_tile_entry(int tile_id)
{
    if (!vh_gametiles || tile_id < 0 || tile_id >= GAMETILECOUNT)
        return NULL;
    return &vh_gametiles[tile_id];
}


vh_tile * vh_load_tile(int tile_id)
{
    vh_tile * newtile;
    char * data;
    FILE *fp;
    long fsize;

    /* if data_len is 0 the tile doesn't have a graphic */
    if (!vh_gametiles[tile_id].filename)
        return NULL;

    fp = fopen(vh_gametiles[tile_id].filename, "rb");
    if (!fp)
        return NULL;

    /* obtain file size. */
    fseek(fp, 0, SEEK_END);
    fsize = ftell(fp);
    rewind(fp);

    /* an empty file, or one whose size cannot be had, is no picture */
    if (fsize <= 0)
    {
        fclose(fp);
        return NULL;
    }

    /* load the tile */
    data = vh_xmalloc(fsize);
    if (fread(data, fsize, 1, fp) != 1)
    {
        free(data);
        fclose(fp);
        return NULL;
    }

    newtile = vh_xmalloc(sizeof(vh_tile));

    newtile->graphic = vh_load_surface(data, fsize);
    newtile->xmod = vh_gametiles[tile_id].hs_x;
    newtile->ymod = vh_gametiles[tile_id].hs_y;

    free(data);
    fclose(fp);

    if (TILE_IS_WALL(tile_id))
        vh_set_tile_alpha(newtile, vh_opts.wall_opacity);

    return newtile;
}


/* darken a tile; the amount of darkening is determined by the tile_id */
static inline vh_tile * vh_shade_tile(vh_tile *orig, int shadelevel)
{
    SDL_Surface * blend = (shadelevel == 1) ? vh_ftshade1 : vh_ftshade2;
    vh_tile *tile = vh_xmalloc(sizeof(vh_tile));

    tile->xmod = orig->xmod;
    tile->ymod = orig->ymod;
    tile->graphic = vh_get_img_src(0,0, orig->graphic->w-1, orig->graphic->h-1, orig->graphic);
    vh_blit(blend, NULL, tile->graphic, NULL);

    return tile;
}



void vh_put_tilehighlight(int x, int y, int tile_id)
{
    vh_tile *tile;
    unsigned int *srcdata, *destdata, alpha;
    SDL_Surface *highlight;
    const SDL_PixelFormatDetails *pxf;
    int i, j;

    if (tile_id < 0)
        return;

    /* get the base tile */
    tile = vh_get_tile_shaded(tile_id, 0);

    pxf = vh_px_format;

    highlight = vh_new_surface(tile->graphic->w, tile->graphic->h, 1);

    srcdata = tile->graphic->pixels;
    destdata = highlight->pixels;

    for (i = 0; i < highlight->h; i++)
    {
        for (j = 0; j < highlight->w; j++)
        {
            alpha = (srcdata[i * highlight->w + j] & pxf->Amask) >> pxf->Ashift;
            /*respect src transparency, but cap it at 50% */
            alpha = (alpha < 0x80) ? alpha : 0x80;

            if (srcdata[i * highlight->w + j] & ~(pxf->Amask))
            {
                destdata[i * highlight->w + j] |= alpha << pxf->Ashift;
                destdata[i * highlight->w + j] |= 0x20 << pxf->Rshift;
                destdata[i * highlight->w + j] |= 0x80 << pxf->Gshift;
                destdata[i * highlight->w + j] |= 0xff << pxf->Bshift;
            }
        }
    }

    /* draw the highlight */
    vh_put_img(x + tile->xmod, y + tile->ymod, highlight);

    /* free the highlight. no caching, as this shouldn't be a hot path */
    SDL_DestroySurface(highlight);
}




int vh_load_gametiles(void)
{
    char * filename;
    FILE * fp;
    int errors;

    /* load gametiles.bin */
    filename = vh_make_filename(V_CONFIG_DIRECTORY, NULL, "vulthack_tiles.conf");
    fp = fopen(filename, "rb");
    free(filename);
    if (!fp)
    {
        printf("FATAL: Could not read tile configuration (vulthack_tiles.conf) file: %s", strerror(errno));
        exit(1);
    }

    /* lines that are not in order have been reported one by one and left
     * out; the game goes on with the rest */
    errors = vh_parse_tileconf(fp, &vh_gametiles);
    if (errors)
        fprintf(stderr, "vulthack_tiles.conf: %d line%s left out\n", errors,
                errors == 1 ? "" : "s");

    fclose(fp);

    /* initialize the two tile arrays. must happen after reading the config file,
     * as GAMETILECOUNT and TILEARRAYLEN are not know before */
    vh_tilecache = vh_xcalloc(TILEARRAYLEN, sizeof(vh_tilecache_entry));


    /* create the surfaces used to shade floor tiles */
    vh_ftshade1 = vh_new_surface(112, 100, 1);
    vh_ftshade2 = vh_new_surface(112, 100, 1);
    SDL_FillSurfaceRect(vh_ftshade1, NULL, CLR32_BLACK_A30);
    SDL_FillSurfaceRect(vh_ftshade2, NULL, CLR32_BLACK_A70);

    return 1;
}


void vh_unload_gametiles(void)
{
    int i;

    vh_tilecache_discard();
    free(vh_tilecache);

    SDL_DestroySurface(vh_ftshade1);
    SDL_DestroySurface(vh_ftshade2);

    for (i = 0; i < GAMETILECOUNT; i++)
    {
        if (vh_gametiles[i].filename)
            free(vh_gametiles[i].filename);
    }
    free(vh_gametiles);
}



static vh_tile *vh_make_alpha_player_tile(int monnum, double op_scale)
{
    static int tilenum = -1;
    static double lastscale = 0;
    vh_tile *montile;
    vh_tile *tile = NULL;

    tile = vh_tilecache_get(V_MISC_PLAYER_INVIS);

    /* monnum may change if player polymorphs... */
    if (monnum != tilenum || lastscale != op_scale || !tile)
    {
        lastscale = op_scale;

        montile = vh_get_tile(MONSTER_TO_VTILE(monnum));
        tile = vh_xmalloc(sizeof(*tile));

        /* set tile->graphic to be an exact copy of montile->graphic */
        tile->graphic = vh_get_img_src(0, 0, montile->graphic->w-1,
                                 montile->graphic->h-1, montile->graphic);
        tile->xmod = montile->xmod;
        tile->ymod = montile->ymod;

        vh_set_tile_alpha(tile, op_scale);

        tilenum = monnum;
    }

    return tile;
}

/* makes a tile (partially) transparent */
static inline void vh_set_tile_alpha(vh_tile *tile, double opacity)
{
    unsigned char * rawdata;
    int x, y;

    /* scale opacity of every pixel. This works nicely, because
     * complete transparency has a numeric value of 0, so it will remain unchanged,
     * while all other pixels transparency will depend on their current transparency */
    rawdata = tile->graphic->pixels;
    for (y = 0; y < tile->graphic->h; y++)
        for (x = 0; x < tile->graphic->pitch; x += 4)
            /* multiply the alpha component by the opacity */
            rawdata[y*tile->graphic->pitch+x+3] *= opacity;
}




