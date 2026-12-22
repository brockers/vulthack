/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c)Daniel Thaler, 2006 */

#ifndef _vh_opt_h_
#define _vh_opt_h_

#include <stdio.h>



/* Wall display styles (game option) */
enum vh_wall_display_styles {
    V_WALL_DISPLAY_STYLE_FULL,
    V_WALL_DISPLAY_STYLE_HALF_HEIGHT,
};


/* this is only a struct to keep config options together;
 * hopefully this will prevent them from being defined all over the place  */
struct vh_optstruct {
    int recenter;
    int play_music;
    int play_effects;
    int wall_style;
    int height;
    int width;
    int fullscreen;
    int show_helptb;
    int show_actiontb;
    int show_minimap;
    int messagelines;
    int no_key_translation;
    int use_standard_inventory;
    int use_standard_object_menus;
    int highlight_cursor_square;
    int debug;
    char macro[6][10];
    double wall_opacity;
};


extern struct vh_optstruct vh_opts;


/* Event sound types */
enum vh_event_sound {
    V_EVENT_SOUND_TYPE_NONE = 0,
    V_EVENT_SOUND_TYPE_SND,
    V_EVENT_SOUND_TYPE_MUS,
    V_EVENT_SOUND_TYPE_RANDOM_SONG,
    V_EVENT_SOUND_TYPE_CD_AUDIO,
};


/* vh_optparse.c: no SDL, no game; unit tested in tests/ */
extern void vh_opts_set_defaults(void);
extern void vh_opts_sanitize(void);
extern void vh_read_main_config(FILE * fp);
extern char * vh_get_userdir(void);
extern int vh_make_dirs(const char *path);
extern int vh_parse_sound_line(const char *line, char *pattern, size_t patsize,
                               char *file, size_t filesize);

/* vh_opt.c */
extern void vh_read_options(void);
extern int vh_iface_opts(void);
extern void vh_write_userconfig(void);

#endif
