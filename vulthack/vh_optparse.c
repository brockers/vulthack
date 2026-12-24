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
#include <unistd.h>

#include "vh_opt.h"
#include "vh_util.h"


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
    vh_opts.recenter = 0;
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

    vh_strlcpy(vh_opts.macro[0], "n100.", sizeof(vh_opts.macro[0]));
    vh_strlcpy(vh_opts.macro[1], "n20s", sizeof(vh_opts.macro[1]));
    for (i = 2; i < 6; i++)
        vh_opts.macro[i][0] = '\0';

    vh_opts.screenshot_dir[0] = '\0';
}


/* bring values that a config file may have set wrongly into range */
void vh_opts_sanitize(void)
{
    /* written this way round, it also catches what is not a number */
    if (!(vh_opts.wall_opacity >= 0 && vh_opts.wall_opacity <= 1.0))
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
        else if (key_is(configline, optend, "screenshot_dir"))
        {
            /* the rest of the line, which may have spaces in it, without
             * the end of the line */
            vh_strlcpy(vh_opts.screenshot_dir, param, sizeof(vh_opts.screenshot_dir));
            len = strlen(vh_opts.screenshot_dir);
            while (len > 0 && isspace((unsigned char)vh_opts.screenshot_dir[len-1]))
                vh_opts.screenshot_dir[--len] = '\0';
        }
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


/************************************************************
 * the interface options menu
 ************************************************************/

static const char *yes_no(int value)
{
    return value ? "yes" : "no";
}


/* the id of the menu's line number index, counted from 0; 0 after the last */
int vh_iface_opt_id(int index)
{
    static const int ids[] = {
        V_IOMID_RECENTER, V_IOMID_PLAY_MUSIC, V_IOMID_PLAY_EFFECTS,
        V_IOMID_WALL_STYLE, V_IOMID_WALL_OPACITY, V_IOMID_WIDTH, V_IOMID_HEIGHT,
        V_IOMID_FULLSCREEN, V_IOMID_HELPTB, V_IOMID_ACTIONTB, V_IOMID_MINIMAP,
        V_IOMID_USESTANDARDINVENTORY, V_IOMID_USESTANDARDOBJMENUS,
        V_IOMID_MESSAGELINES, V_IOMID_KEYROTATION,
        V_IOMID_HIGHLIGHT_CURSOR_SQUARE, V_IOMID_DEBUG,
        V_IOMID_MACROS, V_IOMID_MACROS + 1, V_IOMID_MACROS + 2,
        V_IOMID_MACROS + 3, V_IOMID_MACROS + 4, V_IOMID_MACROS + 5
    };

    if (index < 0 || index >= (int)(sizeof ids / sizeof ids[0]))
        return 0;

    return ids[index];
}


/* what the menu says for an option: its name, a tab, and its value in
 * brackets.  Returns 0, and an empty text, for an id that is no option. */
int vh_iface_opt_label(int id, char *buf, size_t size)
{
    const char *name = NULL;
    int flag = 0;

    if (size)
        buf[0] = '\0';

    switch (id)
    {
        case V_IOMID_RECENTER:
            name = "Recenter after movement"; flag = vh_opts.recenter; break;
        case V_IOMID_PLAY_MUSIC:
            name = "Play music"; flag = vh_opts.play_music; break;
        case V_IOMID_PLAY_EFFECTS:
            name = "Play effects"; flag = vh_opts.play_effects; break;
        case V_IOMID_FULLSCREEN:
            name = "Fullscreen mode"; flag = vh_opts.fullscreen; break;
        case V_IOMID_HELPTB:
            name = "Show helpbar"; flag = vh_opts.show_helptb; break;
        case V_IOMID_ACTIONTB:
            name = "Show actionbar"; flag = vh_opts.show_actiontb; break;
        case V_IOMID_MINIMAP:
            name = "Show minimap"; flag = vh_opts.show_minimap; break;
        case V_IOMID_USESTANDARDINVENTORY:
            name = "Use plain inventory"; flag = vh_opts.use_standard_inventory; break;
        case V_IOMID_USESTANDARDOBJMENUS:
            name = "Use plain object menus"; flag = vh_opts.use_standard_object_menus; break;
        case V_IOMID_KEYROTATION:
            name = "Disable key rotation"; flag = vh_opts.no_key_translation; break;
        case V_IOMID_HIGHLIGHT_CURSOR_SQUARE:
            name = "Highlight under the cursor"; flag = vh_opts.highlight_cursor_square; break;
        case V_IOMID_DEBUG:
            name = "Run-time debugging"; flag = vh_opts.debug; break;

        case V_IOMID_WALL_STYLE:
            snprintf(buf, size, "Wall style\t[%s]",
                     (vh_opts.wall_style == V_WALL_DISPLAY_STYLE_FULL) ? "full" : "half-height");
            return 1;
        case V_IOMID_WALL_OPACITY:
            snprintf(buf, size, "Wall opacity\t[%01.1f]", vh_opts.wall_opacity);
            return 1;
        case V_IOMID_WIDTH:
            snprintf(buf, size, "Width\t[%d]", vh_opts.width);
            return 1;
        case V_IOMID_HEIGHT:
            snprintf(buf, size, "Height\t[%d]", vh_opts.height);
            return 1;
        case V_IOMID_MESSAGELINES:
            snprintf(buf, size, "Message lines\t[%d]", vh_opts.messagelines);
            return 1;

        default:
            if (id < V_IOMID_MACROS || id >= V_IOMID_MACROS + 6)
                return 0;
            snprintf(buf, size, "F%d macro\t[%s]", id - V_IOMID_MACROS + 1,
                     vh_opts.macro[id - V_IOMID_MACROS]);
            return 1;
    }

    snprintf(buf, size, "%s\t[%s]", name, yes_no(flag));
    return 1;
}


/* set an option that takes a value from what the player typed for it; a
 * value that will not do becomes one that does.  Returns 0 for an option
 * that takes no text. */
int vh_iface_opt_set_text(int id, const char *text)
{
    switch (id)
    {
        case V_IOMID_WALL_OPACITY:
            vh_opts.wall_opacity = atof(text);
            /* written this way round, it also catches what is not a number */
            if (!(vh_opts.wall_opacity >= 0 && vh_opts.wall_opacity <= 1.0))
                vh_opts.wall_opacity = 1.0;
            return 1;

        case V_IOMID_WIDTH:
            vh_opts.width = atoi(text);
            if (vh_opts.width < 640)
                vh_opts.width = 640;
            return 1;

        case V_IOMID_HEIGHT:
            vh_opts.height = atoi(text);
            if (vh_opts.height < 510)
                vh_opts.height = 510;
            return 1;

        case V_IOMID_MESSAGELINES:
            vh_opts.messagelines = atoi(text);
            if (vh_opts.messagelines < 1 || vh_opts.messagelines > 10)
                vh_opts.messagelines = 3;
            return 1;

        default:
            if (id < V_IOMID_MACROS || id >= V_IOMID_MACROS + 6)
                return 0;
            /* as much of it as a macro holds */
            vh_strlcpy(vh_opts.macro[id - V_IOMID_MACROS], text,
                       sizeof(vh_opts.macro[0]));
            return 1;
    }
}


/* write the options as a config file that vh_read_main_config reads back */
void vh_write_main_config(FILE * fp)
{
    int i;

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
    fprintf(fp, "screenshot_dir=%s\n", vh_opts.screenshot_dir);

    /* an empty one is written too: F1 and F2 have macros by default,
     * which a player may have emptied */
    for (i = 0; i < 6; i++)
        fprintf(fp, "macro%d=%s\n", i+1, vh_opts.macro[i]);

    fprintf(fp, "\n");
}


/* the directory that holds a user's own config files, with a trailing
 * separator; the caller frees it */
char * vh_get_userdir(void)
{
#ifdef WIN32
    const char *base = getenv("APPDATA");
    size_t size = strlen(base ? base : ".") + sizeof("\\Vulthack\\");
    char *userdir = vh_xmalloc(size);

    /* %appdir% = X:\Documents and Settings\<username>\Application Data */
    snprintf(userdir, size, "%s\\Vulthack\\", base ? base : ".");
    return userdir;
#else
    /* where the XDG base directory specification puts configuration files:
     * $XDG_CONFIG_HOME if that is set to an absolute path, else ~/.config */
    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");

    if (xdg && xdg[0] == '/')
        return vh_join_path(xdg, "vulthack", NULL, "");

    return vh_join_path(home ? home : ".", ".config", "vulthack", "");
#endif
}


#ifndef WIN32
static int vh_is_directory(const char *path)
{
    struct stat st;

    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}
#endif


/* The directory that screenshots go into; the caller frees it.  It is the
 * one the screenshot_dir option names: an absolute path, or one in the
 * player's home directory ("~/shots" and "shots" are the same).  Without
 * the option it is ~/Pictures if there is such a directory, and else the
 * directory of the player's config files.  The game's own directory is
 * not the player's to write to. */
char * vh_screenshot_dir(void)
{
#ifdef WIN32
    return vh_get_userdir();
#else
    const char *home = getenv("HOME");
    const char *dir = vh_opts.screenshot_dir;
    char *path;

    if (!home || !home[0])
        home = ".";

    if (dir[0] == '/')
        return vh_xstrdup(dir);

    if (dir[0])
    {
        if (dir[0] == '~' && (dir[1] == '/' || dir[1] == '\0'))
            dir++;
        while (dir[0] == '/')
            dir++;
        return vh_join_path(home, NULL, NULL, dir);
    }

    path = vh_join_path(home, NULL, NULL, "Pictures");
    if (vh_is_directory(path))
        return path;
    free(path);

    return vh_get_userdir();
#endif
}


/* the name for a new screenshot in dir: the first of vulthack-000.png to
 * vulthack-999.png that is not there yet.  The caller frees it; NULL if
 * all of them are taken. */
char * vh_screenshot_file(const char *dir)
{
    char name[32];
    char *path;
    int i;

    for (i = 0; i < 1000; i++)
    {
        snprintf(name, sizeof(name), "vulthack-%03d.png", i);
        path = vh_join_path(dir, NULL, NULL, name);
        if (access(path, F_OK) != 0)
            return path;
        free(path);
    }

    return NULL;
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


/************************************************************
 * the sounds of vulthack_sounds.conf
 ************************************************************/

vh_event_sound ** vh_event_sounds;
int vh_n_event_sounds;
int vh_n_background_songs;


/* the pattern that the background song with this number is found by */
void vh_background_song_name(char *buf, size_t size, int number)
{
    snprintf(buf, size, "%s%03d", V_BACKGROUND_SONG, number);
}


/* add a sound to the end of the table.  A background song gets its number
 * into the pattern, so that one of them can be asked for. */
void vh_event_sound_add(int soundtype, const char *pattern, const char *filename)
{
    vh_event_sound *sound = vh_xmalloc(sizeof(vh_event_sound));

    sound->soundtype = soundtype;
    sound->filename = vh_xstrdup(filename);

    if (!strcmp(pattern, V_BACKGROUND_SONG))
    {
        size_t size = strlen(V_BACKGROUND_SONG) + 16;

        sound->searchpattern = vh_xmalloc(size);
        vh_background_song_name(sound->searchpattern, size, vh_n_background_songs);
        vh_n_background_songs++;
    }
    else
        sound->searchpattern = vh_xstrdup(pattern);

    vh_event_sounds = vh_xrealloc(vh_event_sounds, vh_n_event_sounds + 1,
                                  sizeof(vh_event_sound *));
    vh_event_sounds[vh_n_event_sounds++] = sound;
}


/* the sound for something the game said: the first in the table whose
 * pattern is part of it, or NULL */
const vh_event_sound * vh_event_sound_find(const char *str)
{
    int i;

    if (!str)
        return NULL;

    for (i = 0; i < vh_n_event_sounds; i++)
        if (strstr(str, vh_event_sounds[i]->searchpattern))
            return vh_event_sounds[i];

    return NULL;
}


void vh_event_sounds_clear(void)
{
    int i;

    for (i = 0; i < vh_n_event_sounds; i++)
    {
        free(vh_event_sounds[i]->searchpattern);
        free(vh_event_sounds[i]->filename);
        free(vh_event_sounds[i]);
    }

    free(vh_event_sounds);
    vh_event_sounds = NULL;
    vh_n_event_sounds = 0;
    vh_n_background_songs = 0;
}


/* add the sounds of a vulthack_sounds.conf to the table; their files are
 * in the sound and music directories of gamedir */
void vh_read_sound_config(FILE * fp, const char *gamedir)
{
    char configline[1024];
    char pattern[1024];
    char name[1024];
    char *filename;
    int soundtype;

    while (fgets(configline, sizeof(configline), fp))
    {
        /* comments, empty lines and lines that are not in order are skipped */
        soundtype = vh_parse_sound_line(configline, pattern, sizeof pattern,
                                        name, sizeof name);
        if (soundtype < 0)
            continue;

        /* a track of a CD is a number and not a file */
        if (soundtype == V_EVENT_SOUND_TYPE_CD_AUDIO)
            vh_event_sound_add(soundtype, pattern, name);
        else
        {
            filename = vh_join_path(gamedir, soundtype == V_EVENT_SOUND_TYPE_SND ?
                                    V_SOUND_DIRECTORY : V_MUSIC_DIRECTORY, NULL, name);
            vh_event_sound_add(soundtype, pattern, filename);
            free(filename);
        }
    }
}
