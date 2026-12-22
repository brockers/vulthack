/* Copyright (c) Daniel Thaler, 2006				  */
/* NetHack may be freely redistributed.  See license for details. */

#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#include "vh_win.h"
#include "vh_opt.h"
#include "vh_sound.h"
#include "vh_gen.h"
#include "vh_main.h"
#include "vh_map.h"
#include "vh_tile.h"
#include "vh_win_event.h"
#include "vh_sdl.h"


enum interface_opts_menu_ids {
    V_IOMID_RECENTER = 1,
    V_IOMID_PLAY_MUSIC,
    V_IOMID_PLAY_EFFECTS,
    V_IOMID_WALL_STYLE,
    V_IOMID_WALL_OPACITY,
    V_IOMID_WIDTH,
    V_IOMID_HEIGHT,
    V_IOMID_FULLSCREEN,
    V_IOMID_HELPTB,
    V_IOMID_ACTIONTB,
    V_IOMID_MINIMAP,
    V_IOMID_USESTANDARDINVENTORY,
    V_IOMID_USESTANDARDOBJMENUS,
    V_IOMID_MESSAGELINES,
    V_IOMID_KEYROTATION,
    V_IOMID_HIGHLIGHT_CURSOR_SQUARE,
    V_IOMID_DEBUG,
    V_IOMID_MACROS = 99
};



void vh_read_sound_config(FILE * fp)
{
    char configline[1024];
    char *tok, *tok2;
    int soundtype;

    while (fgets(configline, sizeof(configline), fp))
    {
        if ((configline[0] == '%') || (configline[0] == '\0') ||
            (configline[0] == 10) || (configline[0] == 13))
            /* comment or empty line */
            continue;


        /* Check for sound type */

        soundtype = -1;
        if ((tok = strstr(configline, "],SND,[")) != NULL) /* sound found */
            soundtype = V_EVENT_SOUND_TYPE_SND;
        else if ((tok = strstr(configline, "],MUS,[")) != NULL) /* music found */      
            soundtype = V_EVENT_SOUND_TYPE_MUS;
        else if ((tok = strstr(configline, "],RSNG,[")) != NULL) /* Random song file found */
            soundtype = V_EVENT_SOUND_TYPE_RANDOM_SONG;
        else if ((tok = strstr(configline, "],CDAU,[")) != NULL) /* CD audio track found */
            soundtype = V_EVENT_SOUND_TYPE_CD_AUDIO;
        else if ((tok = strstr(configline, "],NONE,[")) != NULL) /* NONE placeholder found */
            soundtype = V_EVENT_SOUND_TYPE_NONE;
        else
            /* invalid sound type */
            continue;


        vh_n_event_sounds++;
        vh_event_sounds = realloc(vh_event_sounds,
                                vh_n_event_sounds * sizeof(vh_event_sound *));
        vh_event_sounds[vh_n_event_sounds-1] = malloc(sizeof(vh_event_sound));
        (vh_event_sounds[vh_n_event_sounds-1])->filename = 
                                                    malloc(V_MAX_FILENAME_LENGTH*sizeof(char));

        (vh_event_sounds[vh_n_event_sounds-1])->searchpattern = 
                                                    malloc(V_MAX_FILENAME_LENGTH*sizeof(char));
        memcpy((vh_event_sounds[vh_n_event_sounds-1])->searchpattern,
                configline+1, tok-configline-1);
        (vh_event_sounds[vh_n_event_sounds-1])->searchpattern[tok-configline-1] = '\0';

        /* Check for a background music event */
        if (!strcmp((vh_event_sounds[vh_n_event_sounds-1])->searchpattern,
                    "nhfe_music_background"))
        {
            vh_n_background_songs++;
            free((vh_event_sounds[vh_n_event_sounds-1])->searchpattern);
            (vh_event_sounds[vh_n_event_sounds-1])->searchpattern =
                                                    malloc(strlen("nhfe_music_background")+4);
            sprintf((vh_event_sounds[vh_n_event_sounds-1])->searchpattern,
                                    "nhfe_music_background%03d", vh_n_background_songs-1);
        }

        if (soundtype == V_EVENT_SOUND_TYPE_SND ||
            soundtype == V_EVENT_SOUND_TYPE_MUS)
            tok = tok + 7;
        else
            tok = tok + 8;

        tok2 = strstr(tok, "]");
        memcpy((vh_event_sounds[vh_n_event_sounds-1])->filename, tok, tok2-tok);
        (vh_event_sounds[vh_n_event_sounds-1])->filename[tok2-tok] = '\0';

        (vh_event_sounds[vh_n_event_sounds-1])->soundtype = soundtype;


        /* If this isn't a CD track, add path to sounds subdirectory before filename */
        if (soundtype != V_EVENT_SOUND_TYPE_CD_AUDIO)
        {
            char *tmp = vh_event_sounds[vh_n_event_sounds-1]->filename;
            vh_event_sounds[vh_n_event_sounds-1]->filename =
                    vh_make_filename(soundtype == V_EVENT_SOUND_TYPE_SND ? 
                                                        V_SOUND_DIRECTORY : V_MUSIC_DIRECTORY,
                                                        NULL, tmp);
            free(tmp);
        }

    } /* while (fgets(...)) */
}



void vh_read_options(void)
{
    FILE *fp;
    char *filename;
    char *userdir = vh_get_userdir();
    
    /* start from the defaults, in case the config files leave something out */
    vh_opts_set_defaults();

    /* Read interface options */
    
    /* main config file */
    filename = vh_make_filename(V_CONFIG_DIRECTORY, NULL, V_FILENAME_OPTIONS);
    fp = fopen(filename, "rb");

    if (fp)
    {
        vh_read_main_config(fp);
        fclose(fp);
    }
    else
        printf("Could nor open %s: %s\n", filename, strerror(errno));

    free(filename);

    /* user's config file */
    filename = malloc(512);
    snprintf(filename, 512, "%s%s", userdir, V_FILENAME_OPTIONS);
    fp = fopen(filename, "rb");

    if (fp)
    {
        vh_read_main_config(fp);
        fclose(fp);
    }

    free(filename);


    vh_opts_sanitize();


    /* Read event sounds options */
    vh_event_sounds = NULL;
    vh_n_event_sounds = 0;

    filename = vh_make_filename(V_CONFIG_DIRECTORY, NULL, V_FILENAME_SOUNDS_CONFIG);
    fp = fopen(filename, "rb");

    if (fp)
    {
        vh_read_sound_config(fp);
        fclose(fp);
    }

    free(filename);


    /* user's sound config file */
    filename = malloc(512);
    snprintf(filename, 512, "%s%s", userdir, V_FILENAME_SOUNDS_CONFIG);
    fp = fopen(filename, "rb");

    if (fp)
    {
        vh_read_sound_config(fp);
        fclose(fp);
    }

    free(filename);

    free(userdir);
}


void vh_write_userconfig(void)
{
    char *filename, *dir;
    int i;
    FILE *fp;

    dir = vh_get_userdir();

    /* make the directory if it is not there, and ~/.config above it */
    if (!vh_make_dirs(dir))
    {
        printf("Could not create %s: %s\n", dir, strerror(errno));
        free(dir);
        return;
    }

    filename = malloc(512);
    snprintf(filename, 512, "%s%s", dir, V_FILENAME_OPTIONS);
    free(dir);
    
    fp = fopen(filename, "wb");
    if (fp)
    {
        fprintf(fp, "screen_xsize=%d\n", vh_opts.width);
        fprintf(fp, "screen_ysize=%d\n", vh_opts.height);
        fprintf(fp, "fullscreen=%d\n",   vh_opts.fullscreen);
        fprintf(fp, "play_music=%d\n",   vh_opts.play_music);
        fprintf(fp, "play_effects=%d\n", vh_opts.play_effects);
        fprintf(fp, "wall_style=%s\n",   vh_opts.wall_style == V_WALL_DISPLAY_STYLE_FULL ?
                                         "full" : "half_height");
        fprintf(fp, "wall_opacity=%1.1f\n", vh_opts.wall_opacity);
        fprintf(fp, "recenter_after_movement=%d\n", vh_opts.recenter);
        fprintf(fp, "show_helpbar=%d\n", vh_opts.show_helptb);
        fprintf(fp, "show_actionbar=%d\n", vh_opts.show_actiontb);
        fprintf(fp, "show_minimap=%d\n", vh_opts.show_minimap);
        fprintf(fp, "use_standard_inventory=%d\n", vh_opts.use_standard_inventory);
        fprintf(fp, "use_standard_objmenus=%d\n", vh_opts.use_standard_object_menus);
        fprintf(fp, "messagelines=%d\n", vh_opts.messagelines);
        fprintf(fp, "no_key_translation=%d\n", vh_opts.no_key_translation);
        fprintf(fp, "highlight_cursor_square=%d\n", vh_opts.highlight_cursor_square);
        fprintf(fp, "debug=%d\n", vh_opts.debug);

        for (i = 0; i < 6; i++)
            if (vh_opts.macro[i][0] != '\0')
                fprintf(fp, "macro%d=%s\n", i+1, vh_opts.macro[i]);

        fprintf(fp, "\n");
        fclose(fp);
    }
    else
        printf("Could not open %s for writing: %s\n", filename, strerror(errno));

    free(filename);
}


/* display the interface options dialog */
int vh_iface_opts(void)
{
    struct window * win;
    int winid, num_selected, num_selected_sub, i;
    int size_changed = 0;
    anything any;
    menu_item *selected, *selected_sub;
    char * str;

    /* create a menu window */
    winid = vh_create_nhwindow(NHW_MENU);
    vh_start_menu(winid, MENU_BEHAVE_STANDARD);
    
    str = malloc(256);

    any.a_int = V_IOMID_RECENTER;
    sprintf(str, "Recenter after movement\t[%s]", vh_opts.recenter ? "yes" : "no");
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_PLAY_MUSIC;
    sprintf(str, "Play music\t[%s]", vh_opts.play_music ? "yes" : "no");
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_PLAY_EFFECTS;
    sprintf(str, "Play effects\t[%s]", vh_opts.play_effects ? "yes" : "no");
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_WALL_STYLE;
    sprintf(str, "Wall style\t[%s]", (vh_opts.wall_style == V_WALL_DISPLAY_STYLE_FULL) ?
                 "full" : "half-height");
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_WALL_OPACITY;
    sprintf(str, "Wall opacity\t[%01.1f]", vh_opts.wall_opacity);
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_WIDTH;
    sprintf(str, "Width\t[%d]", vh_opts.width);
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_HEIGHT;
    sprintf(str, "Height\t[%d]", vh_opts.height);
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_FULLSCREEN;
    sprintf(str, "Fullscreen mode\t[%s]", vh_opts.fullscreen ? "yes" : "no");
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_HELPTB;
    sprintf(str, "Show helpbar\t[%s]", vh_opts.show_helptb ? "yes" : "no");
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_ACTIONTB;
    sprintf(str, "Show actionbar\t[%s]", vh_opts.show_actiontb ? "yes" : "no");
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_MINIMAP;
    sprintf(str, "Show minimap\t[%s]", vh_opts.show_minimap ? "yes" : "no");
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_USESTANDARDINVENTORY;
    sprintf(str, "Use plain inventory\t[%s]", vh_opts.use_standard_inventory ? "yes" : "no");
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_USESTANDARDOBJMENUS;
    sprintf(str, "Use plain object menus\t[%s]", vh_opts.use_standard_object_menus ? "yes" : "no");
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_MESSAGELINES;
    sprintf(str, "Message lines\t[%d]", vh_opts.messagelines);
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_KEYROTATION;
    sprintf(str, "Disable key rotation\t[%s]", vh_opts.no_key_translation ? "yes" : "no");
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_HIGHLIGHT_CURSOR_SQUARE;
    sprintf(str, "Highlight under the cursor\t[%s]", vh_opts.highlight_cursor_square ? "yes" : "no");
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    any.a_int = V_IOMID_DEBUG;
    sprintf(str, "Run-time debugging\t[%s]", vh_opts.debug ? "yes" : "no");
    vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);

    for (i = 0; i < 6; i++)
    {
        any.a_int = V_IOMID_MACROS + i;
        sprintf(str, "F%d macro\t[%s]", i+1, vh_opts.macro[i]);
        vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, str, FALSE);
    }

    /* display the menu and get the user's selection */
    vh_end_menu(winid, "Interface options");
    num_selected = vh_select_menu(winid, PICK_ANY, &selected);
    vh_destroy_nhwindow(winid);

    /* toggle the selected options or get new values from the user */
    for (i = 0; i < num_selected; i++)
    {
        switch(selected[i].item.a_int)
        {
            case V_IOMID_RECENTER:
                vh_opts.recenter = !vh_opts.recenter;
                break;

            case V_IOMID_PLAY_MUSIC:
                vh_opts.play_music = !vh_opts.play_music;
                if (vh_opts.play_music)
                    vh_init_sound();
                else
                    vh_stop_music();
                break;

            case V_IOMID_PLAY_EFFECTS:
                vh_opts.play_effects = !vh_opts.play_effects;
                if (vh_opts.play_effects)
                    vh_init_sound();
                break;

            case V_IOMID_WALL_STYLE:
                winid = vh_create_nhwindow(NHW_MENU);
                vh_start_menu(winid, MENU_BEHAVE_STANDARD);

                any.a_int = V_WALL_DISPLAY_STYLE_FULL+1;
                vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, "full", FALSE);

                any.a_int = V_WALL_DISPLAY_STYLE_HALF_HEIGHT+1;
                vh_add_menu_item(winid, NO_GLYPH, &any, 0, 0, ATR_BOLD, "half-height", FALSE);

                vh_end_menu(winid, "Wall style");
                num_selected_sub = vh_select_menu(winid, PICK_ONE, &selected_sub);
                vh_destroy_nhwindow(winid);

                if (num_selected_sub < 1)
                    break;

                vh_opts.wall_style = selected_sub[0].item.a_int-1;
                switch (vh_opts.wall_style)
                {
                    case V_WALL_DISPLAY_STYLE_FULL:
                        walltiles = (struct walls*)walls_full; break;
                    case V_WALL_DISPLAY_STYLE_HALF_HEIGHT:
                        walltiles = (struct walls*)walls_half; break;
                }
                vh_map_force_redraw();
                vh_display_nhwindow(WIN_MAP, 0);
                break;

            case V_IOMID_WALL_OPACITY:
                if (vh_get_input(-1, -1, "New wall opacity", str))
                {
                    vh_opts.wall_opacity = atof(str);
                    if (vh_opts.wall_opacity > 1.0 || vh_opts.wall_opacity < 0)
                        vh_opts.wall_opacity = 1.0;
                }
                /* flush tile arrays to ensure the new transparency gets used */
                vh_tilecache_discard();
                /* force redraw */
                vh_map_force_redraw();
                vh_display_nhwindow(WIN_MAP, 0);
                break;

            case V_IOMID_WIDTH:
                if (vh_get_input(-1, -1, "New width", str))
                {
                    vh_opts.width = atoi(str);
                    if (vh_opts.width < 640)
                        vh_opts.width = 640;
                }
                size_changed = 1;
                break;

            case V_IOMID_HEIGHT:
                if (vh_get_input(-1, -1, "New height", str))
                {
                    vh_opts.height = atoi(str);
                    if (vh_opts.height < 510)
                        vh_opts.height = 510;
                }
                size_changed = 1;
                break;

            case V_IOMID_FULLSCREEN:
                vh_opts.fullscreen = !vh_opts.fullscreen;
                vh_set_screensize();
                break;

            case V_IOMID_HELPTB:
                vh_opts.show_helptb = !vh_opts.show_helptb;
                win = vh_get_window(0); /* map window */
                win = win->first_child;
                while (win)
                {
                    if (win->menu_id == V_WIN_TOOLBAR2)
                        win->visible = vh_opts.show_helptb;
                    win = win->sib_next;
                }
                vh_map_force_redraw();
                vh_display_nhwindow(WIN_MAP, 0);
                break;

            case V_IOMID_ACTIONTB:
                vh_opts.show_actiontb = !vh_opts.show_actiontb;
                win = vh_get_window(0); /* map window */
                win = win->first_child;
                while (win)
                {
                    if (win->menu_id == V_WIN_TOOLBAR1)
                        win->visible = vh_opts.show_actiontb;
                    win = win->sib_next;
                }
                vh_map_force_redraw();
                vh_display_nhwindow(WIN_MAP, 0);
                break;

            case V_IOMID_MINIMAP:
                vh_opts.show_minimap = !vh_opts.show_minimap;
                win = vh_get_window(0); /* map window */
                win = win->first_child;
                while (win)
                {
                    if (win->menu_id == V_WIN_MINIMAP)
                        win->visible = vh_opts.show_minimap;
                    win = win->sib_next;
                }
                vh_map_force_redraw();
                vh_display_nhwindow(WIN_MAP, 0);
                break;

            case V_IOMID_USESTANDARDINVENTORY:
                vh_opts.use_standard_inventory = ! vh_opts.use_standard_inventory;
                break;

            case V_IOMID_USESTANDARDOBJMENUS:
                vh_opts.use_standard_object_menus = ! vh_opts.use_standard_object_menus;
                break;

            case V_IOMID_MESSAGELINES:
                if (vh_get_input(-1, -1, "Number of lines in the message area", str))
                {
                    vh_opts.messagelines = atoi(str);
                    if (vh_opts.messagelines < 1 || vh_opts.messagelines > 10)
                        vh_opts.messagelines = 3;
                }
                break;

            case V_IOMID_KEYROTATION:
                vh_opts.no_key_translation = !vh_opts.no_key_translation;
                break;

            case V_IOMID_HIGHLIGHT_CURSOR_SQUARE:
                vh_opts.highlight_cursor_square = !vh_opts.highlight_cursor_square;
                break;

            case V_IOMID_DEBUG:
                vh_opts.debug = !vh_opts.debug;
                break;

            default:
                if (selected[i].item.a_int >= V_IOMID_MACROS && selected[i].item.a_int <= (V_IOMID_MACROS+6))
                {
                    if (vh_get_input(-1, -1, "New macro", str))
                    {
                        strncpy(vh_opts.macro[selected[i].item.a_int - V_IOMID_MACROS],str,9);
                        vh_opts.macro[selected[i].item.a_int - V_IOMID_MACROS][9] = '\0';
                    }
                }
        }
    }

    /* if the screen size was changed, the actual resize happens here, rather
     * separately for width and height with 2 modechanges */
    if (size_changed)
        vh_set_screensize();

    free(str);

    vh_write_userconfig();

    return 0;
}


