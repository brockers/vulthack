/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Daniel Thaler, 2006                              */

/*
 * The part of option handling that is plain logic: default values, reading
 * vultures.conf into vultures_opts, and bringing what was read into range.
 *
 * This file must not use SDL or the game.  It is built into the game and
 * also, on its own, into the unit tests in tests/.
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#include "vultures_opt.h"


struct vultures_optstruct vultures_opts;


/* is the option name that ends before optend exactly this name? */
static int key_is(const char *line, const char *optend, const char *name)
{
    size_t len = optend - line;

    return len == strlen(name) && !strncmp(line, name, len);
}


/* the values that hold when no config file says otherwise */
void vultures_opts_set_defaults(void)
{
    int i;

    vultures_opts.wall_opacity = 1.0;
    vultures_opts.wall_style = V_WALL_DISPLAY_STYLE_FULL;
    vultures_opts.width = 800;
    vultures_opts.height = 600;
    vultures_opts.fullscreen = 0;
    vultures_opts.play_music = 0;
    vultures_opts.play_effects = 0;
    vultures_opts.show_helptb = 1;
    vultures_opts.show_actiontb = 1;
    vultures_opts.show_minimap = 1;
    vultures_opts.use_standard_inventory = 0;
    vultures_opts.use_standard_object_menus = 0;
    vultures_opts.messagelines = 3;
    vultures_opts.no_key_translation = 0;
    vultures_opts.highlight_cursor_square = 1;
    vultures_opts.debug = 0;

    strcpy(vultures_opts.macro[0], "n100.");
    strcpy(vultures_opts.macro[1], "n20s");
    for (i = 2; i < 6; i++)
        vultures_opts.macro[i][0] = '\0';
}


/* bring values that a config file may have set wrongly into range */
void vultures_opts_sanitize(void)
{
    if (vultures_opts.wall_opacity > 1.0 || vultures_opts.wall_opacity < 0)
    {
        fprintf(stderr, "WARNING: detected an invalid value for wall_opacity. Set 1.0 instead.\n");
        vultures_opts.wall_opacity = 1.0;
    }

    /* minimum window size: the map + inventory windows need at least this much space */
    if (vultures_opts.width < 640)
        vultures_opts.width = 640;
    if (vultures_opts.height < 510)
        vultures_opts.height = 510;
}


/* read vultures.conf and set up all options */
void vultures_read_main_config(FILE * fp)
{
    char *optend, *param;
    char configline[1024];
    int macronum = 0, len;

    while (fgets(configline, sizeof(configline), fp))
    {
        if (configline[0] == '%')
            continue;

        optend = strchr(configline, '=');
        if (!optend)
            continue;

        param = optend+1;

        /* remove spaces from the end of the option name */
        while (optend > configline && isspace((unsigned char)*(optend-1)))
            optend--;

        /* a line without an option name sets nothing */
        if (optend == configline)
            continue;

        /* remove spaces from the start of the parameter */
        while (isspace((unsigned char)*param))
            param++;

        if (key_is(configline, optend, "screen_xsize"))
            vultures_opts.width = atoi(param);
        else if (key_is(configline, optend, "screen_ysize"))
            vultures_opts.height = atoi(param);
        else if (key_is(configline, optend, "wall_style"))
        {
            if (!strncmp(param, "full", 4))
                vultures_opts.wall_style = V_WALL_DISPLAY_STYLE_FULL;
            else if (!strncmp(param, "half_height", 11))
                vultures_opts.wall_style = V_WALL_DISPLAY_STYLE_HALF_HEIGHT;
        }
        else if (key_is(configline, optend, "wall_opacity"))
            vultures_opts.wall_opacity = atof(param);
        else if (key_is(configline, optend, "recenter_after_movement"))
            vultures_opts.recenter = atoi(param);
        else if (key_is(configline, optend, "play_music"))
            vultures_opts.play_music = atoi(param);
        else if (key_is(configline, optend, "play_effects"))
            vultures_opts.play_effects = atoi(param);
        else if (key_is(configline, optend, "fullscreen"))
            vultures_opts.fullscreen = atoi(param);
        else if (key_is(configline, optend, "show_helpbar"))
            vultures_opts.show_helptb = atoi(param);
        else if (key_is(configline, optend, "show_actionbar"))
            vultures_opts.show_actiontb = atoi(param);
        else if (key_is(configline, optend, "show_minimap"))
            vultures_opts.show_minimap = atoi(param);
        else if (key_is(configline, optend, "use_standard_inventory"))
            vultures_opts.use_standard_inventory = atoi(param);
        else if (key_is(configline, optend, "use_standard_objmenus"))
            vultures_opts.use_standard_object_menus = atoi(param);
        else if (key_is(configline, optend, "messagelines"))
            vultures_opts.messagelines = atoi(param);
        else if (key_is(configline, optend, "no_key_translation"))
            vultures_opts.no_key_translation = atoi(param);
        else if (key_is(configline, optend, "highlight_cursor_square"))
            vultures_opts.highlight_cursor_square = atoi(param);
        else if (key_is(configline, optend, "debug"))
            vultures_opts.debug = atoi(param);
        else if (!strncmp(configline, "macro", 5))
        {
            macronum = atoi(configline+5);
            if (macronum > 0 && macronum < 7)
            {
                strncpy(vultures_opts.macro[macronum-1], param, 9);
                vultures_opts.macro[macronum-1][9] = '\0';

                len = strlen(vultures_opts.macro[macronum-1]);
                while (len >= 0 && (isspace((unsigned char)vultures_opts.macro[macronum-1][len]) ||
                       vultures_opts.macro[macronum-1][len] == '\0'))
                       vultures_opts.macro[macronum-1][len--] = '\0';
            }
        }
    }
}


/* the directory that holds a user's own config files, with a trailing
 * separator; the caller frees it */
char * vultures_get_userdir(void)
{
    char *userdir;
    userdir = malloc(512);
#ifdef WIN32
    const char *base = getenv("APPDATA");
#else
    const char *base = getenv("HOME");
#endif
    
#ifdef WIN32
    /* %appdir% = X:\Documents and Settings\<username>\Application Data */
    snprintf(userdir, 512, "%s\\Vultures\\", base ? base : ".");
#else
    /* everywhere else we use the user's homedir (/home/<name>/) */
    snprintf(userdir, 512, "%s/.vultures/", base ? base : ".");
#endif

    return userdir;
}
