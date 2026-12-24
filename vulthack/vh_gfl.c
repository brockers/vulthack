/* Copyright (c) Jaakko Peltonen, 2000				  */
/* Copyright (c) Daniel Thaler, 2006				  */
/* NetHack may be freely redistributed.  See license for details. */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#if defined(__GNUC__)
#include <unistd.h>
#endif

#include <SDL3/SDL.h>

#include "png.h"

#include "vh_gfl.h"
#include "vh_gen.h"
#include "vh_opt.h"
#include "vh_win.h"
#include "vh_sdl.h"


#define PNG_BYTES_TO_CHECK 4

struct readbuff {char *buff; unsigned int len;};

static void vh_png_read_callback(png_structp png_ptr, png_bytep area, png_size_t size)
{
    unsigned int readlen;
    struct readbuff *readfrom = (struct readbuff *)png_get_io_ptr(png_ptr);
    readlen = (readfrom->len > size) ? size : readfrom->len;
    memcpy(area, readfrom->buff, readlen);
    size = readlen;
    readfrom->len -= readlen;
    readfrom->buff += readlen;
}

/*--------------------------------------------------------------------------
truecolor png image loader (backend)
takes a buffer containing raw image data and returns an SDL_Surface
srcbuf       : [in]  buffer containing a complete image file
buflen       : [in]  length of the input buffer
--------------------------------------------------------------------------*/
SDL_Surface *vh_load_surface(char *srcbuf, unsigned int buflen)
{
    png_structp png_ptr;
    png_infop info_ptr;
    png_uint_32 width, height;
    int bit_depth, color_type, row;
    png_bytep * row_pointers = NULL;
    SDL_Surface *img, *convert;
    struct readbuff readfrom;

    /* vh_load_surface converts everything to screen format for faster blitting
    * so we can't continue if we don't have a screen yet */
    if (!vh_screen)
        return NULL;

    /* no NULL pointers, please */
    if (!srcbuf)
        return NULL;

    if (buflen < PNG_BYTES_TO_CHECK)
        return NULL;

    img = NULL;

    /* memory region must contain a png file */
    if (png_sig_cmp((unsigned char *)srcbuf, 0, PNG_BYTES_TO_CHECK))
        return NULL;

    /* Create the PNG loading context structure */
    png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png_ptr)
        return NULL;

    /* Allocate/initialize the memory for image information.  REQUIRED. */
    info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr)
        goto out;

    /* Set up error handling */
    if (setjmp(png_jmpbuf(png_ptr)))
        goto out;

    readfrom.buff = (char *)srcbuf;
    readfrom.len = buflen;

    png_set_read_fn(png_ptr, &readfrom, vh_png_read_callback);

    /* Read PNG header info */
    png_read_info(png_ptr, info_ptr);
    png_get_IHDR(png_ptr, info_ptr, &width, &height, &bit_depth,
                 &color_type, NULL, NULL, NULL);

    /* reduce 16 bit per channel to 8 bit per channel */
    png_set_strip_16(png_ptr);

    /* expand 1,2,4 bit grayscale to 8 bit grayscale; expand paletted images to rgb,
     * expand tRNS to true alpha channel */
    png_set_expand(png_ptr);

    /* expand grayscale to full rgb */
    png_set_gray_to_rgb(png_ptr);

    /* add an opaque alpha channel to anything that doesn't have one yet */
    if (png_get_color_type(png_ptr, info_ptr) == PNG_COLOR_TYPE_RGB ||
      png_get_color_type(png_ptr, info_ptr) == PNG_COLOR_TYPE_GRAY)
      png_set_add_alpha(png_ptr, 0xff, PNG_FILLER_AFTER);

    /* the bytes of a pixel are red, green, blue, alpha, as libpng gives them */
    img = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32);
    if (!img)
        goto out;

    /* Create the array of pointers to image data */
    row_pointers = malloc(sizeof(png_bytep) * height);
    if (!row_pointers)
    {
        SDL_DestroySurface(img);
        img = NULL;
        goto out;
    }

    for (row = 0; row < (int)height; row++)
        row_pointers[row] = (png_bytep)(Uint8 *)img->pixels + row * img->pitch;

    /* read the image */
    png_read_image(png_ptr, row_pointers);

out:
    png_destroy_read_struct(&png_ptr, info_ptr ? &info_ptr : NULL, NULL);

    if (row_pointers)
        free(row_pointers);

    if (!img)
        return NULL;

    /* everything the interface draws with has this one format */
    convert = SDL_ConvertSurface(img, SDL_PIXELFORMAT_ARGB8888);

    SDL_DestroySurface(img);
    img = convert;

    return img;
}



/*-------------------------------------
truecolor image loader (front end)
loads the given file into a buffer and calls vh_load_surface
subdir:  [in] subdirectory in which to look
name:    [in] filename of the image
---------------------------------------*/
SDL_Surface *vh_load_graphic(const char *subdir, const char *name)
{
    SDL_Surface *image;
    size_t namesize = strlen(name) + sizeof(".png");
    char * namebuf = vh_xmalloc(namesize);
    long fsize;
    char * filename;
    FILE * fp;
    char * srcbuf;

    snprintf(namebuf, namesize, "%s.png", name);
    filename = vh_make_filename(V_GRAPHICS_DIRECTORY, subdir, namebuf);
    free(namebuf);

    fp = fopen(filename, "rb");
    free(filename);
    if (!fp)
    	return NULL;

    /* obtain file size. */
    fseek(fp , 0 , SEEK_END);
    fsize = ftell(fp);
    rewind(fp);

    /* an empty file, or one whose size cannot be had, is no picture */
    if (fsize <= 0)
    {
        fclose(fp);
        return NULL;
    }

    srcbuf = vh_xmalloc(fsize);
    if (fread(srcbuf, fsize, 1, fp) != 1)
    {
        free(srcbuf);
        fclose(fp);
        return NULL;
    }
    fclose(fp);

    image = vh_load_surface(srcbuf, fsize);

    free(srcbuf);

    return image;
}



/*--------------------------------------------
Save the contents of the surface to a png file
--------------------------------------------*/
int vh_save_png(SDL_Surface * surface, char* filename, int with_alpha)
{
    png_structp png_ptr;
    png_infop info_ptr;
    FILE * fp;
    int saved = 0;
    unsigned int i, j, *in_pixels = surface->pixels;
    unsigned char *output = vh_xcalloc((size_t) surface->w * surface->h, with_alpha ? 4 : 3);
    png_byte ** image = vh_xcalloc(surface->h, sizeof(png_byte*));

    /* strip out alpha bytes if neccessary and reorder the image bytes to RGB */
    for (j = 0; j < surface->h; j++)
    {
        image[j] = output;
        for (i = 0; i < surface->w; i++)
        {
            *output++ = (((*in_pixels) & vh_px_format->Rmask) >> vh_px_format->Rshift);       /* red   */
            *output++ = (((*in_pixels) & vh_px_format->Gmask) >> vh_px_format->Gshift);       /* green */
            *output++ = (((*in_pixels) & vh_px_format->Bmask) >> vh_px_format->Bshift);     /* blue  */
            if ( with_alpha )
                *output++ = (((*in_pixels) & vh_px_format->Amask) >> vh_px_format->Ashift); /* alpha */
            in_pixels++;
        }
    }

    /* open the file */
    if (!(fp = fopen(filename, "wb")))
        goto cleanup;

    /* create png image data structures */
    png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    info_ptr = png_create_info_struct(png_ptr);
    if (setjmp(png_jmpbuf(png_ptr)))
        goto cleanup;

    /* write the image */
    png_init_io(png_ptr, fp);
    png_set_IHDR(png_ptr, info_ptr, surface->w, surface->h, 8, with_alpha ? PNG_COLOR_TYPE_RGBA : PNG_COLOR_TYPE_RGB,
                PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_BASE, PNG_FILTER_TYPE_BASE);
    png_set_rows(png_ptr, info_ptr, image);
    png_write_png(png_ptr, info_ptr, 0, NULL);
    png_destroy_write_struct(&png_ptr, &info_ptr);
    saved = 1;

cleanup: /* <- */
    /* the file may not have been opened: the directory is not ours to
     * write to, say */
    if (fp && fclose(fp) != 0)
        saved = 0;
    free(image[0]);
    free(image);

    return saved;
}


/*-------------------------------------
Save the contents of the screen (ie.
back buffer) into a PNG file.
---------------------------------------*/
void vh_save_screenshot(void)
{
    char msg[1200];
    char *dir, *filename;
    int made, saved = 0;

    /* where it goes and what it is called is decided in vh_optparse.c.
     * The file is the player's: written as the player, not with the
     * rights the game may have been installed with. */
    vh_player_files_begin();

    dir = vh_screenshot_dir();
    made = vh_make_dirs(dir);
    filename = made ? vh_screenshot_file(dir) : NULL;
    if (filename)
        saved = vh_save_png(vh_screen, filename, 0);

    vh_player_files_end();

    if (saved)
        snprintf(msg, sizeof(msg), "Screenshot saved as %s.", filename);
    else if (made && !filename)
        snprintf(msg, sizeof(msg), "Too many screenshots already saved in %s.", dir);
    else
        snprintf(msg, sizeof(msg), "Could not save a screenshot in %s.", dir);

    if (vh_windows_inited)
        vh_messagebox(msg);
    else
        vh_messages_add(msg);

    free(filename);
    free(dir);
}
