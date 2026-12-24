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
    /* where screenshots go; empty for the usual place (vh_screenshot_dir) */
    char screenshot_dir[1024];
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


/* where the files that vulthack_sounds.conf names are */
#define V_SOUND_DIRECTORY    "sound"
#define V_MUSIC_DIRECTORY    "music"

/* a sound to play when the game says something that contains the pattern */
typedef struct {
    char * searchpattern;
    int soundtype;
    char * filename;
} vh_event_sound;

/* the pattern of the songs to play in the background; each gets a number */
#define V_BACKGROUND_SONG "nhfe_music_background"

extern vh_event_sound ** vh_event_sounds;
extern int vh_n_event_sounds;
extern int vh_n_background_songs;

/* the lines of the interface options menu */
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

/* vh_optparse.c: no SDL, no game; unit tested in tests/ */
extern int vh_iface_opt_id(int index);
extern int vh_iface_opt_label(int id, char *buf, size_t size);
extern int vh_iface_opt_set_text(int id, const char *text);
extern void vh_write_main_config(FILE * fp);
extern char * vh_screenshot_dir(void);
extern char * vh_screenshot_file(const char *dir);
extern void vh_event_sound_add(int soundtype, const char *pattern, const char *filename);
extern const vh_event_sound * vh_event_sound_find(const char *str);
extern void vh_event_sounds_clear(void);
extern void vh_background_song_name(char *buf, size_t size, int number);
extern void vh_read_sound_config(FILE * fp, const char *gamedir);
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
extern void vh_player_files_begin(void);
extern void vh_player_files_end(void);

#endif
