/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Daniel Thaler, 2006                              */

/*
 * The part of option handling that is plain logic: default values, reading
 * vulthack.conf into vh_opts, and bringing what was read into range.
 *
 * This file must not use SDL or the game.  It is built into the game and
 * also, on its own, into the unit tests in tests/.
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "vh_opt.h"


struct vh_optstruct vh_opts;


/* is the option name that ends before optend exactly this name? */
static int key_is(const char *line, const char *optend, const char *name)
{
    size_t len = optend - line;

    return len == strlen(name) && !strncmp(line, name, len);
}


/* the values that hold when no config file says otherwise */
void vh_opts_set_defaults(void)
{
    int i;

    vh_opts.wall_opacity = 1.0;
    vh_opts.wall_style = V_WALL_DISPLAY_STYLE_FULL;
    /* the size of the game's screen for someone who has not chosen one;
     * the window can be made smaller or larger, which scales the picture */
    vh_opts.width = 1280;
    vh_opts.height = 960;
    vh_opts.fullscreen = 0;
    vh_opts.play_music = 0;
    vh_opts.play_effects = 0;
    vh_opts.show_helptb = 1;
    vh_opts.show_actiontb = 1;
    vh_opts.show_minimap = 1;
    vh_opts.use_standard_inventory = 0;
    vh_opts.use_standard_object_menus = 0;
    vh_opts.messagelines = 3;
    vh_opts.no_key_translation = 0;
    vh_opts.highlight_cursor_square = 1;
    vh_opts.debug = 0;

    strcpy(vh_opts.macro[0], "n100.");
    strcpy(vh_opts.macro[1], "n20s");
    for (i = 2; i < 6; i++)
        vh_opts.macro[i][0] = '\0';
}


/* bring values that a config file may have set wrongly into range */
void vh_opts_sanitize(void)
{
    if (vh_opts.wall_opacity > 1.0 || vh_opts.wall_opacity < 0)
    {
        fprintf(stderr, "WARNING: detected an invalid value for wall_opacity. Set 1.0 instead.\n");
        vh_opts.wall_opacity = 1.0;
    }

    /* minimum window size: the map + inventory windows need at least this much space */
    if (vh_opts.width < 640)
        vh_opts.width = 640;
    if (vh_opts.height < 510)
        vh_opts.height = 510;
}


/* read vulthack.conf and set up all options */
void vh_read_main_config(FILE * fp)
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
            vh_opts.width = atoi(param);
        else if (key_is(configline, optend, "screen_ysize"))
            vh_opts.height = atoi(param);
        else if (key_is(configline, optend, "wall_style"))
        {
            if (!strncmp(param, "full", 4))
                vh_opts.wall_style = V_WALL_DISPLAY_STYLE_FULL;
            else if (!strncmp(param, "half_height", 11))
                vh_opts.wall_style = V_WALL_DISPLAY_STYLE_HALF_HEIGHT;
        }
        else if (key_is(configline, optend, "wall_opacity"))
            vh_opts.wall_opacity = atof(param);
        else if (key_is(configline, optend, "recenter_after_movement"))
            vh_opts.recenter = atoi(param);
        else if (key_is(configline, optend, "play_music"))
            vh_opts.play_music = atoi(param);
        else if (key_is(configline, optend, "play_effects"))
            vh_opts.play_effects = atoi(param);
        else if (key_is(configline, optend, "fullscreen"))
            vh_opts.fullscreen = atoi(param);
        else if (key_is(configline, optend, "show_helpbar"))
            vh_opts.show_helptb = atoi(param);
        else if (key_is(configline, optend, "show_actionbar"))
            vh_opts.show_actiontb = atoi(param);
        else if (key_is(configline, optend, "show_minimap"))
            vh_opts.show_minimap = atoi(param);
        else if (key_is(configline, optend, "use_standard_inventory"))
            vh_opts.use_standard_inventory = atoi(param);
        else if (key_is(configline, optend, "use_standard_objmenus"))
            vh_opts.use_standard_object_menus = atoi(param);
        else if (key_is(configline, optend, "messagelines"))
            vh_opts.messagelines = atoi(param);
        else if (key_is(configline, optend, "no_key_translation"))
            vh_opts.no_key_translation = atoi(param);
        else if (key_is(configline, optend, "highlight_cursor_square"))
            vh_opts.highlight_cursor_square = atoi(param);
        else if (key_is(configline, optend, "debug"))
            vh_opts.debug = atoi(param);
        else if (!strncmp(configline, "macro", 5))
        {
            macronum = atoi(configline+5);
            if (macronum > 0 && macronum < 7)
            {
                strncpy(vh_opts.macro[macronum-1], param, 9);
                vh_opts.macro[macronum-1][9] = '\0';

                len = strlen(vh_opts.macro[macronum-1]);
                while (len >= 0 && (isspace((unsigned char)vh_opts.macro[macronum-1][len]) ||
                       vh_opts.macro[macronum-1][len] == '\0'))
                       vh_opts.macro[macronum-1][len--] = '\0';
            }
        }
    }
}


/* the directory that holds a user's own config files, with a trailing
 * separator; the caller frees it */
char * vh_get_userdir(void)
{
    char *userdir;
    userdir = malloc(512);
#ifdef WIN32
    const char *base = getenv("APPDATA");

    /* %appdir% = X:\Documents and Settings\<username>\Application Data */
    snprintf(userdir, 512, "%s\\Vulthack\\", base ? base : ".");
#else
    /* where the XDG base directory specification puts configuration files:
     * $XDG_CONFIG_HOME if that is set to an absolute path, else ~/.config */
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");

    if (xdg && xdg[0] == '/')
        snprintf(userdir, 512, "%s/vulthack/", xdg);
    else
        snprintf(userdir, 512, "%s/.config/vulthack/", home ? home : ".");
#endif

    return userdir;
}


/* Make the directory path, and any directory above it that is missing, as
 * "mkdir -p" does.  New directories are for the user alone.  Returns 1 if
 * the directory is there afterwards, 0 if not (errno says why). */
int vh_make_dirs(const char *path)
{
    char partial[512];
    struct stat statbuf;
    size_t i, len = strlen(path);

    if (len == 0 || len >= sizeof partial)
        return 0;

    for (i = 1; i <= len; i++)
    {
        /* at the end of each part of the path */
        if (path[i] != '/' && path[i] != '\0')
            continue;
        if (path[i-1] == '/')
            continue;

        memcpy(partial, path, i);
        partial[i] = '\0';

#ifdef WIN32
        if (mkdir(partial) == -1 && errno != EEXIST)
#else
        if (mkdir(partial, 0700) == 0)
        {
            /* the umask may have taken permissions away: NetHack's own
             * removes the search permission, and a directory without it
             * cannot be used */
            if (chmod(partial, 0700) == -1)
                return 0;
        }
        else if (errno != EEXIST)
#endif
            return 0;
    }

    return stat(path, &statbuf) == 0 && S_ISDIR(statbuf.st_mode);
}


/* Take apart one line of vulthack_sounds.conf:
 *
 *     [text of a message],SND,[file.wav]
 *
 * with SND, MUS, RSNG, CDAU or NONE in the middle.  The text goes to
 * pattern and the file's name to file, which hold patsize and filesize
 * characters.  Returns the sound type (V_EVENT_SOUND_TYPE_*), or -1 for a
 * line that is a comment, is empty, lacks one of the parts or has one
 * that is too long; pattern and file are then not to be used. */
int vh_parse_sound_line(const char *line, char *pattern, size_t patsize,
                        char *file, size_t filesize)
{
    static const struct {
        const char *mark;
        int type;
    } types[] = {
        { "],SND,[",  V_EVENT_SOUND_TYPE_SND },
        { "],MUS,[",  V_EVENT_SOUND_TYPE_MUS },
        { "],RSNG,[", V_EVENT_SOUND_TYPE_RANDOM_SONG },
        { "],CDAU,[", V_EVENT_SOUND_TYPE_CD_AUDIO },
        { "],NONE,[", V_EVENT_SOUND_TYPE_NONE }
    };
    const char *mark = NULL, *name, *end;
    size_t i, len;
    int type = -1;

    if (line[0] != '[')
        /* a comment, an empty line, or nothing we know */
        return -1;

    for (i = 0; i < sizeof types / sizeof types[0] && !mark; i++)
    {
        mark = strstr(line, types[i].mark);
        if (mark)
        {
            type = types[i].type;
            name = mark + strlen(types[i].mark);
        }
    }
    if (!mark)
        return -1;

    /* the text between the first '[' and the mark */
    len = mark - (line + 1);
    if (len >= patsize)
        return -1;
    memcpy(pattern, line + 1, len);
    pattern[len] = '\0';

    end = strchr(name, ']');
    if (!end)
        return -1;
    len = end - name;
    if (len >= filesize)
        return -1;
    memcpy(file, name, len);
    file[len] = '\0';

    return type;
}
