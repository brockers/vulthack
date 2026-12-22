/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Jaakko Peltonen, 2000				  */

#include <unistd.h>
#include <string.h>
#include <errno.h>

#include "vh_win.h"
#include "vh_map.h"
#include "vh_gra.h"
#include "vh_gen.h"
#include "vh_sdl.h"
#include "vh_gfl.h"
#include "vh_txt.h"
#include "vh_init.h"
#include "vh_main.h"
#include "vh_sound.h"
#include "vh_mou.h"
#include "vh_tile.h"
#include "vh_opt.h"


/*----------------------------
 * constants
 *---------------------------- */

/* why is this here? It should ALWAYS be defined by unistd.h */
#ifndef R_OK
#  define R_OK 4
#endif


/*----------------------------
 * pre-declared functions
 *---------------------------- */
static void trimright(char *buf);
static void vh_show_intro(const char *introscript_name);


/*----------------------------
 * function implementaions
 *---------------------------- */

static void trimright(char *buf)
{
    int i;

    i = strlen(buf) - 1;
    while (i >= 0 && (buf[i] == ' ' || buf[i] == '\n' || buf[i] == '\r'))
        i--;
    buf[i + 1] = '\0';
}


void vh_show_logo_screen(void)
{
    vh_input event;
    SDL_Surface *logo;

    vh_play_event_sound("nhfe_music_main_title");

    if (iflags.wc_splash_screen)
    {
        logo = vh_load_graphic(NULL, V_FILENAME_NETHACK_LOGO);
        if (logo != NULL)
        {
            /* TODO Stretch this image fullscreen */
            vh_put_img((vh_screen->w - logo->w) / 2, (vh_screen->h - logo->h) / 2, logo);

            vh_put_text_shadow( V_FONT_INTRO, vh_version_id() ,vh_screen,
                    (vh_screen->w - vh_text_length( V_FONT_INTRO, vh_version_id() )) / 2,
                    (vh_screen->h - logo->h) / 2 + logo->h - ( vh_text_height( V_FONT_INTRO, vh_version_id()) ),
                    V_COLOR_INTRO_TEXT, V_COLOR_BACKGROUND);

            vh_fade_in(0.5);

            vh_wait_input(&event, 0);

            vh_fade_out(0.2);

            SDL_DestroySurface(logo);
        }
    }

    vh_refresh();
}



void vh_player_selection(void)
{
    SDL_Surface *logo;
    char *filename;

    SDL_FillSurfaceRect(vh_screen, NULL, CLR32_BLACK);
    logo = vh_load_graphic(NULL, V_FILENAME_CHARACTER_GENERATION);
    if (logo != NULL)
    {
        vh_put_img((vh_screen->w - logo->w) / 2, (vh_screen->h - logo->h) / 2, logo);
        SDL_DestroySurface(logo);
    }

    vh_fade_in(0.2);

    /* the core asks for role, race, gender and alignment with ordinary
     * menus; it returns 0 if the player chose to quit there */
    if (!genl_player_setup(0))
        vh_bail(NULL);

    /* Success! Show introduction. */
    vh_fade_out(0.2);

    filename = vh_make_filename(V_CONFIG_DIRECTORY, NULL, V_FILENAME_INTRO_SCRIPT);

    if (flags.legacy)
        vh_show_intro(filename);

    free(filename);
}



void vh_askname(void)
{
    int done;
    char inputbuffer[256];

    done = vh_get_input(-1, vh_screen->h - 170,
                         "What is your name?", inputbuffer);
    if (!done)
        /* Player pressed ESC during the name query, so quit the game */
        vh_bail(NULL);

    strncpy(svp.plname, inputbuffer, PL_NSIZ - 1);
    svp.plname[PL_NSIZ - 1] = '\0';
    (void) mungspaces(svp.plname);

    /* do not fade out if user didn't enter anything, we will come back here */
    if (svp.plname[0])
        vh_fade_out(0.2);
}



static void vh_show_intro(const char *introscript_name)
{
  FILE   * f;
  int      i, j;
  int      nScenes;
  int    * subtitle_rows;
  char *** subtitles;
  char  ** scene_images;
  char     tempbuffer[1024];
  int      lineno;
  int      lineheight = vh_get_lineheight(V_FONT_INTRO);
  SDL_Rect textrect = {0, 0, vh_screen->w, 0};
  vh_input event;
  SDL_Surface *image=NULL;
  
  nScenes = 0;
  scene_images = NULL;
  subtitle_rows = NULL;
  subtitles = NULL;

  vh_play_event_sound("nhfe_music_introduction");
  
  f = fopen(introscript_name, "rb");
  if (f == NULL)
  {
    vh_write_log(V_LOG_NOTE, NULL, 0, "intro script %s not found\n", introscript_name);
  } else
  {
    lineno = 1;
    while (fgets(tempbuffer, 1024, f))
    {
      if (tempbuffer[0] == '%') /* Start of new scene */
      {
        trimright(&tempbuffer[1]);
        i = strlen(&tempbuffer[1]);
        if (i > 0)
        {
          char *dot;
          
          nScenes++;
          scene_images = (char **)realloc(scene_images, nScenes*sizeof(char *));
          scene_images[nScenes-1] = malloc((i + 1) * sizeof(*tempbuffer));
          if (!scene_images[nScenes - 1])
          {
            OOM(1);
          }
          strcpy(scene_images[nScenes - 1], tempbuffer + 1);
          dot = strrchr(scene_images[nScenes - 1], '.');
          if (dot != NULL)
          {
            if (strcmp(dot, ".png") == 0)
            {
              *dot = '\0';
            } else
            {
              vh_write_log(V_LOG_NOTE, NULL, 0, "scene image %s not png?", scene_images[nScenes - 1]);
            }
          }
          subtitle_rows = (int *)realloc(subtitle_rows, nScenes * sizeof(int));

          subtitle_rows[nScenes - 1] = 0;
          subtitles = (char ***)realloc(subtitles, nScenes * sizeof(char **));

          subtitles[nScenes - 1] = NULL;
        }
      }
      else /* New subtitle line for latest scene */
      {
        if (nScenes > 0)
        {
          subtitle_rows[nScenes - 1]++;
          subtitles[nScenes - 1] = (char **)realloc(subtitles[nScenes - 1],
            subtitle_rows[nScenes - 1] * sizeof(char *));

          /* Remove extra whitespace from line */
          trimright(tempbuffer);
          i = 0;
          while (tempbuffer[i] == ' ')
            i++;
          trimright(&tempbuffer[i]);
          /* Copy line to subtitle array */
          subtitles[nScenes - 1][subtitle_rows[nScenes - 1] - 1] = malloc(strlen(tempbuffer + i) + 1);
          if (!subtitles[nScenes - 1][subtitle_rows[nScenes - 1] - 1])
          {
            OOM(1);
          }
          strcpy(subtitles[nScenes - 1][subtitle_rows[nScenes - 1] - 1], tempbuffer + i);
          /* DEBUG printf("%s", subtitles[nScenes-1][subtitle_rows[nScenes-1]-1]); DEBUG */
        } else
        {
          vh_write_log(V_LOG_NOTE, NULL, 0, "subtitle without a preceding scene in line %d of intro script %s\n",
            lineno, introscript_name);
        }
      }
    }
    fclose(f);

    if (nScenes == 0)
    {
      vh_write_log(V_LOG_NOTE, NULL, 0, "no scenes found in intro script %s\n", introscript_name);
    } else
    {

      /*
       * Show each scene of the introduction in four steps:
       * - Erase previous image, load and fade in new image
       * - Print the subtitles
       * - Wait out a set delay
       * - Erase subtitles, Fade out 
       */
      vh_set_draw_region(0, 0, vh_screen->w - 1, vh_screen->h - 1);
      for (i = 0; i < nScenes; i++)
      {
        /* If we are starting, or the previous image was different, fade in the current image */
        if ((i <= 0) || (strcmp(scene_images[i], scene_images[i - 1]) != 0))
        {
          if (image)
            SDL_DestroySurface(image);

          image = vh_load_graphic(NULL, scene_images[i]);
          SDL_FillSurfaceRect(vh_screen, NULL, CLR32_BLACK);
          if (image != NULL)
            vh_put_img((vh_screen->w - image->w) / 2, (vh_screen->h - image->h) / 6, image);
          vh_fade_in(0.2);
        }
        /* Show subtitles */
        for (j = 0; j < subtitle_rows[i] && image != NULL; j++)
        {

          vh_put_text(V_FONT_INTRO, subtitles[i][j], vh_screen,
                            (vh_screen->w - vh_text_length(V_FONT_INTRO, subtitles[i][j])) / 2,
                            2 * (vh_screen->h - image->h) / 6 + image->h + lineheight * j,
                            V_COLOR_INTRO_TEXT);
        }
        vh_refresh_region(0, image->h, vh_screen->w, vh_screen->h);

        /* Wait until scene is over or player pressed a key */
        /* FIXME: should make the timeout depend on amount of text */
        vh_wait_input(&event, 5000);
        if (event.type != VH_TIMEREVENT)
            i = nScenes;

        /* Erase subtitles */

        if (image != NULL)
        {
            textrect.y = (vh_screen->h - image->h) / 6 + image->h;
            textrect.h = vh_screen->h - textrect.y;
            SDL_FillSurfaceRect(vh_screen, &textrect, CLR32_BLACK);
            vh_refresh_region(0, image->h, vh_screen->w, vh_screen->h);
        }
    
        /* If we are at the end, or the next image is different, fade out the current image */
        if ((i >= nScenes - 1) || (strcmp(scene_images[i], scene_images[i + 1]) != 0))
          vh_fade_out(0.2);
      }
      
      /* Clean up */
      for (i = 0; i < nScenes; i++)
      {
        free(scene_images[i]);
        for (j = 0; j < subtitle_rows[i]; j++)
          free(subtitles[i][j]);
        if (subtitles[i] != NULL)
          free(subtitles[i]);
      }
      if (subtitle_rows != NULL)
        free(subtitle_rows);
      if (scene_images != NULL)
        free(scene_images);
    }
  }

  if (image)
    SDL_DestroySurface(image);
}



void vh_show_ending(struct window * win)
{
    int lines;
    point textpos;
    SDL_Surface *image;
    vh_input event;        /* we don't do anything with this, it's only here for _wait_input */
    struct window * subwin;


    if (!flags.tombstone)
    {
        subwin = win->first_child;
        while (subwin)
        {
            printf("%s\n", subwin->caption);
            subwin = subwin->sib_next;
        }

        printf("\n\n");
        return;
    }

    /* make sure the screen is cleared */
    SDL_FillSurfaceRect(vh_screen, NULL, CLR32_BLACK);

    switch (win->pd.ending_type-1)
    {
        case QUIT:
            image = vh_load_graphic(NULL, V_FILENAME_ENDING_QUIT);
            vh_play_event_sound("nhfe_music_end_quit");
            break;

        case ASCENDED:
            image = vh_load_graphic(NULL, V_FILENAME_ENDING_ASCENDED);
            vh_play_event_sound("nhfe_music_end_ascended");
            break;

        case ESCAPED:
            image = vh_load_graphic(NULL, V_FILENAME_ENDING_ESCAPED);
            vh_play_event_sound("nhfe_music_end_ascended");
            break;

        case PANICKED:
            image = NULL;
            break;

        default:
            image = vh_load_graphic(NULL, V_FILENAME_ENDING_DIED);
            vh_play_event_sound("nhfe_music_end_died");
    }

    if (image != NULL)
    {
        vh_put_img((vh_screen->w - image->w) / 2, (vh_screen->h - image->h) / 2, image);
        SDL_DestroySurface(image);
        vh_fade_in(0.5);
    }

    /* Count n. of rows to display */
    lines = 0;

    subwin = win->first_child;
    while (subwin)
    {
        lines++;
        subwin = subwin->sib_next;
    }

    /* Add prompt line */
    lines++;

    /* Display the rows */
    textpos.y = vh_screen->h - (lines+1) * vh_get_lineheight(V_FONT_INTRO);
    subwin = win->first_child;
    while (subwin)
    {
        textpos.x = (vh_screen->w - vh_text_length(V_FONT_INTRO, subwin->caption))/2;
        vh_put_text_shadow(V_FONT_INTRO, subwin->caption, vh_screen, textpos.x,
                                 textpos.y, V_COLOR_INTRO_TEXT, V_COLOR_BACKGROUND);
        textpos.y += vh_get_lineheight(V_FONT_INTRO);
        subwin = subwin->sib_next;
    }

    textpos.x = (vh_screen->w - vh_text_length(V_FONT_INTRO, "(press any key)"))/2;
    vh_put_text_shadow(V_FONT_INTRO, "(press any key)", vh_screen, textpos.x,
                             textpos.y, V_COLOR_INTRO_TEXT, V_COLOR_BACKGROUND);

    vh_refresh();

    /* display for 60 secs or until we get a keypress */
    vh_wait_input(&event, 60000);

    vh_fade_out(0.5);  
}



static void vh_init_colors()
{
    int i;
    Uint32 color;

    /* set up the colors used in the game; every surface that has an alpha
     * channel has this format, and the screen has it without the alpha */
    vh_px_format = SDL_GetPixelFormatDetails(SDL_PIXELFORMAT_ARGB8888);

    /* Set message shading */
    for (i = 0; i < V_MAX_MESSAGE_COLORS; i++)
    {
        color = 255 - (i * 11);
        vh_message_colors[i] = SDL_MapRGB(vh_px_format, NULL, color, color, color);
    }

    CLR32_BLACK      = SDL_MapRGBA(vh_px_format, NULL, 0,0,0, 0xff);
    CLR32_BLACK_A30  = SDL_MapRGBA(vh_px_format, NULL, 0,0,0, 0x50);
    CLR32_BLACK_A50  = SDL_MapRGBA(vh_px_format, NULL, 0,0,0, 0x80);
    CLR32_BLACK_A70  = SDL_MapRGBA(vh_px_format, NULL, 0,0,0, 0xB0);
    CLR32_GREEN      = SDL_MapRGBA(vh_px_format, NULL, 0x57, 0xff, 0x57, 0xff);
    CLR32_YELLOW     = SDL_MapRGBA(vh_px_format, NULL, 0xff, 0xff, 0x57, 0xff);
    CLR32_ORANGE     = SDL_MapRGBA(vh_px_format, NULL, 0xff, 0xc7, 0x3b, 0xff);
    CLR32_RED        = SDL_MapRGBA(vh_px_format, NULL, 0xff, 0x23, 0x07, 0xff);
    CLR32_GRAY20     = SDL_MapRGBA(vh_px_format, NULL, 0xb7, 0xab, 0xab, 0xff);
    CLR32_GRAY70     = SDL_MapRGBA(vh_px_format, NULL, 0x53, 0x53, 0x53, 0xff);
    CLR32_GRAY77     = SDL_MapRGBA(vh_px_format, NULL, 0x43, 0x3b, 0x3b, 0xff);
    CLR32_PURPLE44   = SDL_MapRGBA(vh_px_format, NULL, 0x4f, 0x43, 0x6f, 0xff);
    CLR32_LIGHTPINK  = SDL_MapRGBA(vh_px_format, NULL, 0xcf, 0xbb, 0xd3, 0xff);
    CLR32_LIGHTGREEN = SDL_MapRGBA(vh_px_format, NULL, 0xaa, 0xff, 0xcc, 0xff);
    CLR32_BROWN      = SDL_MapRGBA(vh_px_format, NULL, 0x9b, 0x6f, 0x57, 0xff);
    CLR32_WHITE      = SDL_MapRGBA(vh_px_format, NULL, 0xff, 0xff, 0xff, 0xff);
    CLR32_BLESS_BLUE = SDL_MapRGBA(vh_px_format, NULL, 0x96, 0xdc, 0xfe, 0x60);
    CLR32_CURSE_RED  = SDL_MapRGBA(vh_px_format, NULL, 0x60, 0x00, 0x00, 0x50);
    CLR32_GOLD_SHADE = SDL_MapRGBA(vh_px_format, NULL, 0xf0, 0xe0, 0x57, 0x40);

    /* Set warning colors */
    vh_warn_colors[V_WARN_NONE] = V_COLOR_TEXT;
    vh_warn_colors[V_WARN_NORMAL] = CLR32_GREEN;
    vh_warn_colors[V_WARN_MORE] = CLR32_YELLOW;
    vh_warn_colors[V_WARN_ALERT] = CLR32_ORANGE;
    vh_warn_colors[V_WARN_CRITICAL] = CLR32_RED;
}


int vh_init_graphics(void)
{
    int all_ok = TRUE;
    SDL_Surface *image;
    char * fullname;
    int font_loaded = 0;


    vh_write_log(V_LOG_DEBUG, __FILE__, __LINE__, "Initializing filenames\n");
    vh_init_gamepath();


    /* Read options file */
    vh_write_log(V_LOG_DEBUG, __FILE__, __LINE__, "Reading Vulthack options\n");
    vh_read_options();


    /* Enter graphics mode */
    vh_write_log(V_LOG_DEBUG, __FILE__, __LINE__, "Enter graphics mode\n");
    vh_enter_graphics_mode();


    vh_write_log(V_LOG_DEBUG, __FILE__, __LINE__, "Initializing screen buffer\n");


    vh_init_colors();

    /* Load fonts */
    vh_write_log(V_LOG_DEBUG, __FILE__, __LINE__, "Initializing fonts\n");

    /* try custom font first */
    if (iflags.wc_font_text)
    {
        if (access(iflags.wc_font_text, R_OK) == 0)
        {
            font_loaded = 1;
            font_loaded &= vh_load_font(V_FONT_SMALL, iflags.wc_font_text, 0, 12);
            font_loaded &= vh_load_font(V_FONT_LARGE, iflags.wc_font_text, 0, 14);
        }
        else
            printf("Could not access %s: %s\n", iflags.wc_font_text, strerror(errno));
    }

    if (!font_loaded) /* fallback to default font */
    {
        font_loaded = 1;
        /* add the path to the filename */
        fullname = vh_make_filename(V_FONTS_DIRECTORY, NULL, V_FILENAME_FONT);

        font_loaded &= vh_load_font(V_FONT_SMALL, fullname, 0, 12);
        font_loaded &= vh_load_font(V_FONT_LARGE, fullname, 0, 14);

        free(fullname);
    }

    all_ok &= font_loaded;

    /* Load window style graphics */
    image = vh_load_graphic(NULL, V_FILENAME_WINDOW_STYLE);
    if (image == NULL)
        all_ok = FALSE;
    else
    {
        vh_winelem.corner_tl = vh_get_img_src(1, 1, 23, 23, image);
        vh_winelem.border_top = vh_get_img_src(27, 1, 57, 23, image);
        vh_winelem.corner_tr = vh_get_img_src(61, 1, 84, 23, image);
        vh_winelem.border_left = vh_get_img_src(1, 27, 23, 54, image);
        vh_winelem.center = vh_get_img_src(141, 1, 238, 168, image);
        vh_winelem.border_right = vh_get_img_src(61, 27, 84, 54, image);
        vh_winelem.corner_bl = vh_get_img_src(1, 58, 23, 82, image);
        vh_winelem.border_bottom = vh_get_img_src(27, 58, 57, 82, image);
        vh_winelem.corner_br = vh_get_img_src(61, 58, 84, 82, image);
        vh_winelem.checkbox_off = vh_get_img_src(1, 107, 17, 123, image);
        vh_winelem.checkbox_on = vh_get_img_src(21, 107, 37, 123, image);
        vh_winelem.checkbox_count = vh_get_img_src(21, 127, 37, 143, image);
        vh_winelem.radiobutton_off = vh_get_img_src(41, 107, 57, 123, image);
        vh_winelem.radiobutton_on = vh_get_img_src(61, 107, 77, 123, image);
        vh_winelem.scrollbar = vh_get_img_src(81, 107, 97, 123, image);
        vh_winelem.scrollbutton_down = vh_get_img_src(101, 107, 117, 123, image);
        vh_winelem.scrollbutton_up = vh_get_img_src(121, 107, 137, 123, image);
        vh_winelem.scroll_indicator = vh_get_img_src(1, 127, 17, 154, image);
        vh_winelem.direction_arrows = vh_get_img_src(242, 1, 576, 134, image);
        vh_winelem.invarrow_left = vh_get_img_src(1, 158, 67, 174, image);
        vh_winelem.invarrow_right = vh_get_img_src(1, 178, 67, 194, image);
        vh_winelem.closebutton = vh_get_img_src(41, 127, 59, 145, image);
        SDL_DestroySurface(image);
    }

    /* Initialize the isometric tiles */
    all_ok &= vh_init_map();  /* Initialize tile bitmaps */

    vh_load_gametiles();


    /* make sure the cursor is not NULL when we try to draw for the first time */
    vh_mouse_init();

    vh_write_log(V_LOG_DEBUG, __FILE__, __LINE__, "Vulthack window system ready.\n");

    vh_set_draw_region(0, 0, vh_screen->w, vh_screen->h);
    SDL_FillSurfaceRect(vh_screen, NULL, CLR32_BLACK);

    return all_ok;
}



void vh_destroy_graphics(void)
{
    int i;

    vh_destroy_map();

    /* free tilearrays, related data */
    vh_unload_gametiles();

    /* clean up fonts */
    vh_free_fonts();

    /* unload mouse & tooltip backgrounds, tooltip text and tootltip surface */
    vh_mouse_destroy();

    /* clear and free the message buffer */
    vh_messages_destroy();
    
    vh_eventstack_destroy();

    /* free window elements */
    SDL_DestroySurface(vh_winelem.corner_tl);
    SDL_DestroySurface(vh_winelem.border_top);
    SDL_DestroySurface(vh_winelem.corner_tr);
    SDL_DestroySurface(vh_winelem.border_left);
    SDL_DestroySurface(vh_winelem.center);
    SDL_DestroySurface(vh_winelem.border_right);
    SDL_DestroySurface(vh_winelem.corner_bl);
    SDL_DestroySurface(vh_winelem.border_bottom);
    SDL_DestroySurface(vh_winelem.corner_br);
    SDL_DestroySurface(vh_winelem.checkbox_off);
    SDL_DestroySurface(vh_winelem.checkbox_on);
    SDL_DestroySurface(vh_winelem.checkbox_count);
    SDL_DestroySurface(vh_winelem.radiobutton_off);
    SDL_DestroySurface(vh_winelem.radiobutton_on);
    SDL_DestroySurface(vh_winelem.scrollbar);
    SDL_DestroySurface(vh_winelem.scrollbutton_down);
    SDL_DestroySurface(vh_winelem.scrollbutton_up);
    SDL_DestroySurface(vh_winelem.scroll_indicator);
    SDL_DestroySurface(vh_winelem.direction_arrows);
    SDL_DestroySurface(vh_winelem.invarrow_left);
    SDL_DestroySurface(vh_winelem.invarrow_right);
    SDL_DestroySurface(vh_winelem.closebutton);

    /* free sound descriptions */
    for (i = 0; i < vh_n_event_sounds; i++)
    {
        free (vh_event_sounds[i]->searchpattern);
        free (vh_event_sounds[i]->filename);
        free (vh_event_sounds[i]);
    }
    free (vh_event_sounds);

    /* the pixel format belongs to SDL */
    vh_px_format = NULL;
}


