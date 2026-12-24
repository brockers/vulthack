/* Tests of vh_gfl.c: writing a picture to a PNG file and reading it back.
 *
 * These need the game linked in only because vh_gfl.c does; they use SDL's
 * surfaces in memory and no display. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <SDL3/SDL.h>

#include "hack.h"

#include "vh_types.h"
#include "vh_win.h"
#include "vh_gra.h"
#include "vh_gfl.h"

#include "vtest.h"
#include "vgame.h"

#define W 5
#define H 3

/* a file name in the test's own home directory */
static char *home_file(const char *name)
{
    static char path[1024];

    snprintf(path, sizeof path, "%s/%s", getenv("HOME"), name);
    return path;
}


/* a small picture in which every pixel is different */
static SDL_Surface *picture(void)
{
    SDL_Surface *img = vh_new_surface(W, H, 1);
    int x, y;

    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++)
            SDL_WriteSurfacePixel(img, x, y, 10 + 40 * x, 20 + 70 * y, 200 - 30 * x,
                                  (x == 0) ? 0 : 255 - 20 * y);
    return img;
}


/* read a PNG file the way the game reads its graphics */
static SDL_Surface *read_png(const char *path)
{
    FILE *fp = fopen(path, "rb");
    SDL_Surface *img;
    char *data;
    long size;

    if (!fp)
        return NULL;

    fseek(fp, 0, SEEK_END);
    size = ftell(fp);
    rewind(fp);
    data = malloc(size);
    if (fread(data, size, 1, fp) != 1)
        size = 0;
    fclose(fp);

    img = size ? vh_load_surface(data, size) : NULL;
    free(data);
    return img;
}


static void check_same(SDL_Surface *got, SDL_Surface *want, int with_alpha)
{
    int x, y, differ = 0;
    Uint8 r, g, b, a, wr, wg, wb, wa;

    CHECK(got != NULL);
    if (!got)
        return;

    CHECK_INT(got->w, W);
    CHECK_INT(got->h, H);
    if (got->w != W || got->h != H)
        return;

    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++)
        {
            SDL_ReadSurfacePixel(got, x, y, &r, &g, &b, &a);
            SDL_ReadSurfacePixel(want, x, y, &wr, &wg, &wb, &wa);
            if (r != wr || g != wg || b != wb)
                differ++;
            /* without its alpha, a picture is opaque */
            if (a != (with_alpha ? wa : 255))
                differ++;
        }
    CHECK_INT(differ, 0);
}


static void test_save_and_read_back(void)
{
    SDL_Surface *img = picture(), *back;
    char *path = home_file("vgt-picture.png");

    (void) unlink(path);
    CHECK_INT(vh_save_png(img, path, 0), 1);
    back = read_png(path);
    check_same(back, img, 0);
    SDL_DestroySurface(back);

    /* with the alpha of each pixel; the file is written over */
    CHECK_INT(vh_save_png(img, path, 1), 1);
    back = read_png(path);
    check_same(back, img, 1);
    SDL_DestroySurface(back);

    (void) unlink(path);
    SDL_DestroySurface(img);
}


/* a screenshot goes into the game's directory, which a player of an
 * installed game cannot write to: that is reported, and used to crash */
static void test_save_where_it_cannot_be_written(void)
{
    SDL_Surface *img = picture();
    char *path = home_file("vgt-no-such-directory/picture.png");
    struct stat st;

    CHECK_INT(vh_save_png(img, path, 0), 0);
    CHECK(stat(path, &st) != 0);

    /* the name of a directory */
    CHECK_INT(vh_save_png(img, getenv("HOME"), 0), 0);

    SDL_DestroySurface(img);
}


int main(int argc, char **argv)
{
    vgame_start(argc, argv);

    RUN(test_save_and_read_back);
    RUN(test_save_where_it_cannot_be_written);

    return vgame_end(vtest_done());
}
