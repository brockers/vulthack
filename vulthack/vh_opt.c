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





/* The player's own files are read and written as the player.  An
 * installation for several players runs with the group that owns the score
 * file and the saved games, and the player chooses where their config
 * directory is: with the group's rights, a link there would get the game to
 * read or overwrite a file the player may not touch. */
static gid_t vh_drop_group(void)
{
    gid_t game_group = getegid();

    if (game_group != getgid() && setegid(getgid()) != 0)
        /* we cannot become the player: do not go on as the group */
        vh_bail("Could not give up the game's group");

    return game_group;
}


static void vh_restore_group(gid_t game_group)
{
    if (game_group != getegid() && setegid(game_group) != 0)
        vh_bail("Could not take up the game's group again");
}


/* Around reading or writing a file of the player's from another part of
 * the interface: as the player, and then as the game again. */
static gid_t vh_player_files_group;

void vh_player_files_begin(void)
{
    vh_player_files_group = vh_drop_group();
}


void vh_player_files_end(void)
{
    vh_restore_group(vh_player_files_group);
}


void vh_read_options(void)
{
    FILE *fp;
    char *filename;
    char *userdir = vh_get_userdir();
    gid_t game_group;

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
    filename = vh_join_path(userdir, NULL, NULL, V_FILENAME_OPTIONS);
    game_group = vh_drop_group();
    fp = fopen(filename, "rb");
    vh_restore_group(game_group);

    if (fp)
    {
        vh_read_main_config(fp);
        fclose(fp);
    }

    free(filename);


    vh_opts_sanitize();


    /* Read event sounds options */
    vh_event_sounds_clear();

    filename = vh_make_filename(V_CONFIG_DIRECTORY, NULL, V_FILENAME_SOUNDS_CONFIG);
    fp = fopen(filename, "rb");

    if (fp)
    {
        vh_read_sound_config(fp, vh_game_path);
        fclose(fp);
    }

    free(filename);


    /* user's sound config file */
    filename = vh_join_path(userdir, NULL, NULL, V_FILENAME_SOUNDS_CONFIG);
    game_group = vh_drop_group();
    fp = fopen(filename, "rb");
    vh_restore_group(game_group);

    if (fp)
    {
        vh_read_sound_config(fp, vh_game_path);
        fclose(fp);
    }

    free(filename);

    free(userdir);
}


void vh_write_userconfig(void)
{
    char *filename, *dir;
    FILE *fp;

    gid_t game_group = vh_drop_group();

    dir = vh_get_userdir();

    /* make the directory if it is not there, and ~/.config above it */
    if (!vh_make_dirs(dir))
    {
        printf("Could not create %s: %s\n", dir, strerror(errno));
        free(dir);
        vh_restore_group(game_group);
        return;
    }

    filename = vh_join_path(dir, NULL, NULL, V_FILENAME_OPTIONS);
    free(dir);

    fp = vh_fopen_nofollow(filename);
    vh_restore_group(game_group);
    if (fp)
    {
        vh_write_main_config(fp);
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
    char str[V_INPUT_SIZE];

    /* create a menu window */
    winid = vh_create_nhwindow(NHW_MENU);
    vh_start_menu(winid, MENU_BEHAVE_STANDARD);
    
    /* what each line says is decided in vh_optparse.c */
    for (i = 0; (any.a_int = vh_iface_opt_id(i)) != 0; i++)
    {
        vh_iface_opt_label(any.a_int, str, sizeof(str));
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
                if (vh_get_input(-1, -1, "New wall opacity", str, sizeof(str)))
                    vh_iface_opt_set_text(V_IOMID_WALL_OPACITY, str);
                /* flush tile arrays to ensure the new transparency gets used */
                vh_tilecache_discard();
                /* force redraw */
                vh_map_force_redraw();
                vh_display_nhwindow(WIN_MAP, 0);
                break;

            case V_IOMID_WIDTH:
                if (vh_get_input(-1, -1, "New width", str, sizeof(str)))
                    vh_iface_opt_set_text(V_IOMID_WIDTH, str);
                size_changed = 1;
                break;

            case V_IOMID_HEIGHT:
                if (vh_get_input(-1, -1, "New height", str, sizeof(str)))
                    vh_iface_opt_set_text(V_IOMID_HEIGHT, str);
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
                if (vh_get_input(-1, -1, "Number of lines in the message area", str, sizeof(str)))
                    vh_iface_opt_set_text(V_IOMID_MESSAGELINES, str);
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
                if (selected[i].item.a_int >= V_IOMID_MACROS && selected[i].item.a_int < (V_IOMID_MACROS+6))
                {
                    if (vh_get_input(-1, -1, "New macro", str, sizeof(str)))
                        vh_iface_opt_set_text(selected[i].item.a_int, str);
                }
        }
    }

    /* if the screen size was changed, the actual resize happens here, rather
     * separately for width and height with 2 modechanges */
    if (size_changed)
        vh_set_screensize();

    vh_write_userconfig();

    return 0;
}


