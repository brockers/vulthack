/* Unit tests for vh_optparse.c: defaults, vulthack.conf, range checks */

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>

#include "vtest.h"
#include "vh_opt.h"
#include "vh_util.h"

/* run text through the config reader as if it were a file */
static void read_conf(const char *text)
{
    FILE *fp = tmpfile();

    if (!fp)
    {
        perror("tmpfile");
        exit(2);
    }
    fputs(text, fp);
    rewind(fp);
    vh_read_main_config(fp);
    fclose(fp);
}


static void test_defaults(void)
{
    memset(&vh_opts, 0x55, sizeof(vh_opts));
    vh_opts_set_defaults();

    CHECK_INT(vh_opts.width, 1280);
    CHECK_INT(vh_opts.height, 960);
    CHECK_INT(vh_opts.fullscreen, 0);
    CHECK_INT(vh_opts.recenter, 0);
    CHECK_INT(vh_opts.play_music, 0);
    CHECK_INT(vh_opts.play_effects, 0);
    CHECK_INT(vh_opts.wall_style, V_WALL_DISPLAY_STYLE_FULL);
    CHECK(vh_opts.wall_opacity == 1.0);
    CHECK_INT(vh_opts.show_helptb, 1);
    CHECK_INT(vh_opts.show_actiontb, 1);
    CHECK_INT(vh_opts.show_minimap, 1);
    CHECK_INT(vh_opts.use_standard_inventory, 0);
    CHECK_INT(vh_opts.use_standard_object_menus, 0);
    CHECK_INT(vh_opts.messagelines, 3);
    CHECK_INT(vh_opts.no_key_translation, 0);
    CHECK_INT(vh_opts.highlight_cursor_square, 1);
    CHECK_INT(vh_opts.debug, 0);
    CHECK_STR(vh_opts.macro[0], "n100.");
    CHECK_STR(vh_opts.macro[1], "n20s");
    CHECK_STR(vh_opts.macro[2], "");
    CHECK_STR(vh_opts.macro[5], "");
}


/* every option the reader knows, each set to something other than its default */
static void test_every_option(void)
{
    vh_opts_set_defaults();
    vh_opts.recenter = 0;
    read_conf(
        "screen_xsize=1680\n"
        "screen_ysize=1050\n"
        "fullscreen=1\n"
        "play_music=1\n"
        "play_effects=1\n"
        "wall_style=half_height\n"
        "wall_opacity=0.5\n"
        "recenter_after_movement=1\n"
        "show_helpbar=0\n"
        "show_actionbar=0\n"
        "show_minimap=0\n"
        "use_standard_inventory=1\n"
        "use_standard_objmenus=1\n"
        "messagelines=5\n"
        "no_key_translation=1\n"
        "highlight_cursor_square=0\n"
        "debug=1\n"
        "macro1=abc\n"
        "macro6=xyz\n");

    CHECK_INT(vh_opts.width, 1680);
    CHECK_INT(vh_opts.height, 1050);
    CHECK_INT(vh_opts.fullscreen, 1);
    CHECK_INT(vh_opts.play_music, 1);
    CHECK_INT(vh_opts.play_effects, 1);
    CHECK_INT(vh_opts.wall_style, V_WALL_DISPLAY_STYLE_HALF_HEIGHT);
    CHECK(vh_opts.wall_opacity == 0.5);
    CHECK_INT(vh_opts.recenter, 1);
    CHECK_INT(vh_opts.show_helptb, 0);
    CHECK_INT(vh_opts.show_actiontb, 0);
    CHECK_INT(vh_opts.show_minimap, 0);
    CHECK_INT(vh_opts.use_standard_inventory, 1);
    CHECK_INT(vh_opts.use_standard_object_menus, 1);
    CHECK_INT(vh_opts.messagelines, 5);
    CHECK_INT(vh_opts.no_key_translation, 1);
    CHECK_INT(vh_opts.highlight_cursor_square, 0);
    CHECK_INT(vh_opts.debug, 1);
    CHECK_STR(vh_opts.macro[0], "abc");
    CHECK_STR(vh_opts.macro[1], "n20s");
    CHECK_STR(vh_opts.macro[5], "xyz");
}


static void test_wall_style(void)
{
    vh_opts_set_defaults();
    read_conf("wall_style=half_height\n");
    CHECK_INT(vh_opts.wall_style, V_WALL_DISPLAY_STYLE_HALF_HEIGHT);
    read_conf("wall_style=full\n");
    CHECK_INT(vh_opts.wall_style, V_WALL_DISPLAY_STYLE_FULL);

    /* a style that does not exist leaves the setting alone */
    read_conf("wall_style=half_height\nwall_style=sideways\n");
    CHECK_INT(vh_opts.wall_style, V_WALL_DISPLAY_STYLE_HALF_HEIGHT);
}


static void test_spaces_and_comments(void)
{
    vh_opts_set_defaults();
    read_conf(
        "% screen_xsize=1111\n"
        "screen_xsize = 1024\n"
        "screen_ysize\t=\t768\n"
        "\n"
        "a line with no equals sign\n"
        "messagelines=4");                  /* no newline at the end of the file */

    CHECK_INT(vh_opts.width, 1024);
    CHECK_INT(vh_opts.height, 768);
    CHECK_INT(vh_opts.messagelines, 4);
}


/* an option name has to be given in full: "s=5" once set the screen width,
 * and "=5" set it too, after reading the byte before the line */
static void test_names_must_match_exactly(void)
{
    vh_opts_set_defaults();
    read_conf(
        "=5\n"
        " =6\n"
        "s=7\n"
        "screen=8\n"
        "screen_xsizes=9\n"
        "debu=1\n"
        "unknown_option=1\n");

    CHECK_INT(vh_opts.width, 1280);
    CHECK_INT(vh_opts.height, 960);
    CHECK_INT(vh_opts.debug, 0);
}


/* the same option twice: the later line wins, which is how a user's file
 * overrides the system-wide one */
static void test_later_lines_win(void)
{
    vh_opts_set_defaults();
    read_conf("screen_xsize=1024\nfullscreen=1\n");
    read_conf("screen_xsize=1280\n");

    CHECK_INT(vh_opts.width, 1280);
    CHECK_INT(vh_opts.fullscreen, 1);
}


static void test_macros(void)
{
    vh_opts_set_defaults();
    read_conf(
        "macro1=n100.\n"
        "macro2=  spaced  \n"
        "macro3=123456789toolong\n"
        "macro4=\n"
        "macro0=zero\n"
        "macro7=seven\n"
        "macro=none\n");

    CHECK_STR(vh_opts.macro[0], "n100.");
    /* spaces around the text go, spaces inside it stay */
    read_conf("macro5=a b \n");
    CHECK_STR(vh_opts.macro[4], "a b");
    CHECK_STR(vh_opts.macro[1], "spaced");
    /* a macro holds nine characters */
    CHECK_STR(vh_opts.macro[2], "123456789");
    CHECK_STR(vh_opts.macro[3], "");
    /* there are macros 1 to 6 only */
    CHECK_STR(vh_opts.macro[5], "");
}


static void test_sanitize(void)
{
    vh_opts_set_defaults();
    read_conf("screen_xsize=320\nscreen_ysize=200\nwall_opacity=7\n");
    vh_opts_sanitize();
    CHECK_INT(vh_opts.width, 640);
    CHECK_INT(vh_opts.height, 510);
    CHECK(vh_opts.wall_opacity == 1.0);

    read_conf("wall_opacity=-0.1\n");
    vh_opts_sanitize();
    CHECK(vh_opts.wall_opacity == 1.0);

    /* not a number */
    read_conf("wall_opacity=nan\n");
    vh_opts_sanitize();
    CHECK(vh_opts.wall_opacity == 1.0);

    /* one short of the smallest window the interface can lay out */
    read_conf("screen_xsize=639\nscreen_ysize=509\n");
    vh_opts_sanitize();
    CHECK_INT(vh_opts.width, 640);
    CHECK_INT(vh_opts.height, 510);

    /* values that are in range are left alone, the limits included */
    read_conf("screen_xsize=640\nscreen_ysize=510\nwall_opacity=0\n");
    vh_opts_sanitize();
    CHECK_INT(vh_opts.width, 640);
    CHECK_INT(vh_opts.height, 510);
    CHECK(vh_opts.wall_opacity == 0.0);

    read_conf("screen_xsize=1680\nscreen_ysize=1050\nwall_opacity=0.25\n");
    vh_opts_sanitize();
    CHECK_INT(vh_opts.width, 1680);
    CHECK_INT(vh_opts.height, 1050);
    CHECK(vh_opts.wall_opacity == 0.25);
}


/* a line longer than the reader's buffer must not overrun anything, and the
 * lines after it must still be read */
static void test_long_line(void)
{
    static char text[5000];

    memset(text, 'x', 4000);
    strcpy(text + 4000, "\nscreen_xsize=1024\n");

    vh_opts_set_defaults();
    read_conf(text);
    CHECK_INT(vh_opts.width, 1024);
}


#ifndef WIN32
/* a player's own options are kept where the XDG base directory
 * specification puts configuration files */
static void test_userdir(void)
{
    char *dir;

    unsetenv("XDG_CONFIG_HOME");
    setenv("HOME", "/home/somebody", 1);
    dir = vh_get_userdir();
    CHECK_STR(dir, "/home/somebody/.config/vulthack/");
    free(dir);

    /* the player has put configuration files elsewhere */
    setenv("XDG_CONFIG_HOME", "/elsewhere/conf", 1);
    dir = vh_get_userdir();
    CHECK_STR(dir, "/elsewhere/conf/vulthack/");
    free(dir);

    /* empty, or not an absolute path: the specification says to ignore it */
    setenv("XDG_CONFIG_HOME", "", 1);
    dir = vh_get_userdir();
    CHECK_STR(dir, "/home/somebody/.config/vulthack/");
    free(dir);

    setenv("XDG_CONFIG_HOME", "relative/conf", 1);
    dir = vh_get_userdir();
    CHECK_STR(dir, "/home/somebody/.config/vulthack/");
    free(dir);

    unsetenv("XDG_CONFIG_HOME");
    unsetenv("HOME");
    dir = vh_get_userdir();
    CHECK_STR(dir, "./.config/vulthack/");
    free(dir);
}


/* the directory is made along with any missing ones above it */
static void test_make_dirs(void)
{
    char base[] = "/tmp/vh_test_dirs_XXXXXX";
    char path[256];
    struct stat st;
    mode_t oldmask;
    FILE *fp;


    CHECK(mkdtemp(base) != NULL);

    /* NetHack starts with a umask that takes the search permission off
     * everything it creates; the directories must be usable all the same */
    oldmask = umask(0117);
    snprintf(path, sizeof path, "%s/.config/vulthack/", base);
    CHECK_INT(vh_make_dirs(path), 1);
    umask(oldmask);
    CHECK_INT(stat(path, &st), 0);
    CHECK(S_ISDIR(st.st_mode));
    /* for the player alone, as configuration directories are */
    CHECK_INT(st.st_mode & 0777, 0700);

    /* a file can be written in it */
    snprintf(path, sizeof path, "%s/.config/vulthack/vulthack.conf", base);
    fp = fopen(path, "w");
    CHECK(fp != NULL);
    if (fp)
        fclose(fp);
    snprintf(path, sizeof path, "%s/.config/vulthack/", base);

    /* there already: nothing to do, and not an error */
    CHECK_INT(vh_make_dirs(path), 1);

    /* something in the way that is not a directory */
    snprintf(path, sizeof path, "%s/file", base);
    fclose(fopen(path, "w"));
    snprintf(path, sizeof path, "%s/file/below/", base);
    CHECK_INT(vh_make_dirs(path), 0);

    snprintf(path, sizeof path, "rm -rf '%s'", base);
    CHECK_INT(system(path), 0);
}
#endif


/* one line of vulthack_sounds.conf */
static int sound(const char *line, char *pattern, char *file)
{
    return vh_parse_sound_line(line, pattern, 32, file, 32);
}

static void test_sound_line(void)
{
    char pat[32], file[32];

    CHECK_INT(sound("[You hit],SND,[hit.wav]\n", pat, file), V_EVENT_SOUND_TYPE_SND);
    CHECK_STR(pat, "You hit");
    CHECK_STR(file, "hit.wav");

    CHECK_INT(sound("[nhfe_music_main_title],MUS,[title.ogg]", pat, file),
              V_EVENT_SOUND_TYPE_MUS);
    CHECK_STR(pat, "nhfe_music_main_title");
    CHECK_STR(file, "title.ogg");

    CHECK_INT(sound("[a],RSNG,[b]\r\n", pat, file), V_EVENT_SOUND_TYPE_RANDOM_SONG);
    CHECK_INT(sound("[a],CDAU,[3]\n", pat, file), V_EVENT_SOUND_TYPE_CD_AUDIO);
    CHECK_STR(file, "3");
    CHECK_INT(sound("[a],NONE,[]\n", pat, file), V_EVENT_SOUND_TYPE_NONE);
    CHECK_STR(pat, "a");
    CHECK_STR(file, "");

    /* the text of a message can have brackets and commas of its own */
    CHECK_INT(sound("[a [b], c],SND,[d.wav] % loud\n", pat, file), V_EVENT_SOUND_TYPE_SND);
    CHECK_STR(pat, "a [b], c");
    CHECK_STR(file, "d.wav");

    /* comments and empty lines */
    CHECK_INT(sound("% [a],SND,[b]\n", pat, file), -1);
    CHECK_INT(sound("\n", pat, file), -1);
    CHECK_INT(sound("\r\n", pat, file), -1);
    CHECK_INT(sound("", pat, file), -1);
    CHECK_INT(sound("[a],OGG,[b]\n", pat, file), -1);
}


/* lines that are not in order are skipped, and nothing is written past
 * the ends of pattern and file: the sanitizers watch for that */
static void test_sound_line_malformed(void)
{
    char pat[32], file[32];
    char line[128];

    /* starts with the mark: there is no text before it */
    CHECK_INT(sound("],SND,[file.wav]\n", pat, file), -1);
    /* no closing bracket */
    CHECK_INT(sound("[x],SND,[file.wav\n", pat, file), -1);
    CHECK_INT(sound("[x],SND,[", pat, file), -1);
    CHECK_INT(sound("[x],RSNG,[", pat, file), -1);
    /* no opening bracket */
    CHECK_INT(sound("x],SND,[file.wav]\n", pat, file), -1);

    /* the longest that fit ... */
    memset(line, 0, sizeof line);
    line[0] = '[';
    memset(line + 1, 'p', 31);
    strcat(line, "],SND,[f]");
    CHECK_INT(sound(line, pat, file), V_EVENT_SOUND_TYPE_SND);
    CHECK_INT(strlen(pat), 31);

    strcpy(line, "[p],SND,[");
    memset(line + strlen(line), 'f', 31);
    strcat(line, "]");
    CHECK_INT(sound(line, pat, file), V_EVENT_SOUND_TYPE_SND);
    CHECK_INT(strlen(file), 31);

    /* ... and one more than that */
    memset(line, 0, sizeof line);
    line[0] = '[';
    memset(line + 1, 'p', 32);
    strcat(line, "],SND,[f]");
    CHECK_INT(sound(line, pat, file), -1);

    strcpy(line, "[p],SND,[");
    memset(line + strlen(line), 'f', 32);
    strcat(line, "]");
    CHECK_INT(sound(line, pat, file), -1);
}


/* every line of the file the game comes with that names a sound is read */
static void test_sound_shipped_config(void)
{
    FILE *fp = fopen("../gamedata/config/vulthack_sounds.conf", "r");
    char line[1024], pat[1024], file[1024];
    int sounds = 0, read = 0;

    CHECK(fp != NULL);
    if (!fp)
        return;

    while (fgets(line, sizeof line, fp))
    {
        if (strstr(line, "],SND,[") || strstr(line, "],MUS,[") ||
            strstr(line, "],RSNG,[") || strstr(line, "],CDAU,[") ||
            strstr(line, "],NONE,["))
        {
            if (line[0] != '%')
                sounds++;
        }
        if (vh_parse_sound_line(line, pat, sizeof pat, file, sizeof file) >= 0)
            read++;
    }
    fclose(fp);

    CHECK(sounds > 0);
    CHECK_INT(read, sounds);
}



/* ---- writing the options ---- */

/* write the options as the game does and read them back */
static void write_and_read(void)
{
    FILE *fp = tmpfile();

    if (!fp)
    {
        perror("tmpfile");
        exit(2);
    }
    vh_write_main_config(fp);
    rewind(fp);

    /* as at the start of the game: the defaults, then the file */
    vh_opts_set_defaults();
    vh_read_main_config(fp);
    vh_opts_sanitize();
    fclose(fp);
}


/* every option the player can change comes back as it was set */
static void test_write_round_trip(void)
{
    struct vh_optstruct want;

    vh_opts_set_defaults();
    vh_opts.width = 1680;
    vh_opts.height = 1050;
    vh_opts.fullscreen = 1;
    vh_opts.play_music = 1;
    vh_opts.play_effects = 1;
    vh_opts.wall_style = V_WALL_DISPLAY_STYLE_HALF_HEIGHT;
    vh_opts.wall_opacity = 0.5;
    vh_opts.recenter = 1;
    vh_opts.show_helptb = 0;
    vh_opts.show_actiontb = 0;
    vh_opts.show_minimap = 0;
    vh_opts.use_standard_inventory = 1;
    vh_opts.use_standard_object_menus = 1;
    vh_opts.messagelines = 7;
    vh_opts.no_key_translation = 1;
    vh_opts.highlight_cursor_square = 0;
    vh_opts.debug = 1;
    strcpy(vh_opts.macro[0], "abc");
    strcpy(vh_opts.macro[1], "n5s");
    strcpy(vh_opts.macro[2], "#pray");
    strcpy(vh_opts.macro[3], "123456789");
    strcpy(vh_opts.macro[4], "i");
    strcpy(vh_opts.macro[5], "Z a .");
    strcpy(vh_opts.screenshot_dir, "/home/me/My Pictures/NetHack");
    want = vh_opts;

    write_and_read();

    CHECK_STR(vh_opts.screenshot_dir, "/home/me/My Pictures/NetHack");

    CHECK_INT(vh_opts.width, want.width);
    CHECK_INT(vh_opts.height, want.height);
    CHECK_INT(vh_opts.fullscreen, want.fullscreen);
    CHECK_INT(vh_opts.play_music, want.play_music);
    CHECK_INT(vh_opts.play_effects, want.play_effects);
    CHECK_INT(vh_opts.wall_style, want.wall_style);
    CHECK(vh_opts.wall_opacity == want.wall_opacity);
    CHECK_INT(vh_opts.recenter, want.recenter);
    CHECK_INT(vh_opts.show_helptb, want.show_helptb);
    CHECK_INT(vh_opts.show_actiontb, want.show_actiontb);
    CHECK_INT(vh_opts.show_minimap, want.show_minimap);
    CHECK_INT(vh_opts.use_standard_inventory, want.use_standard_inventory);
    CHECK_INT(vh_opts.use_standard_object_menus, want.use_standard_object_menus);
    CHECK_INT(vh_opts.messagelines, want.messagelines);
    CHECK_INT(vh_opts.no_key_translation, want.no_key_translation);
    CHECK_INT(vh_opts.highlight_cursor_square, want.highlight_cursor_square);
    CHECK_INT(vh_opts.debug, want.debug);
    CHECK_STR(vh_opts.macro[0], "abc");
    CHECK_STR(vh_opts.macro[1], "n5s");
    CHECK_STR(vh_opts.macro[2], "#pray");
    CHECK_STR(vh_opts.macro[3], "123456789");
    CHECK_STR(vh_opts.macro[4], "i");
    CHECK_STR(vh_opts.macro[5], "Z a .");
}


static int same_options(const struct vh_optstruct *a, const struct vh_optstruct *b)
{
    int i;

    for (i = 0; i < 6; i++)
        if (strcmp(a->macro[i], b->macro[i]))
            return 0;

    if (strcmp(a->screenshot_dir, b->screenshot_dir))
        return 0;

    return a->recenter == b->recenter && a->play_music == b->play_music &&
           a->play_effects == b->play_effects && a->wall_style == b->wall_style &&
           a->height == b->height && a->width == b->width &&
           a->fullscreen == b->fullscreen && a->show_helptb == b->show_helptb &&
           a->show_actiontb == b->show_actiontb && a->show_minimap == b->show_minimap &&
           a->messagelines == b->messagelines &&
           a->no_key_translation == b->no_key_translation &&
           a->use_standard_inventory == b->use_standard_inventory &&
           a->use_standard_object_menus == b->use_standard_object_menus &&
           a->highlight_cursor_square == b->highlight_cursor_square &&
           a->debug == b->debug && a->wall_opacity == b->wall_opacity;
}


/* the opposite of each on/off option, and the defaults themselves */
static void test_write_round_trip_defaults(void)
{
    struct vh_optstruct want;

    vh_opts_set_defaults();
    want = vh_opts;
    write_and_read();
    CHECK(same_options(&vh_opts, &want));
    want.debug = !want.debug;
    CHECK(!same_options(&vh_opts, &want));

    vh_opts_set_defaults();
    vh_opts.wall_style = V_WALL_DISPLAY_STYLE_FULL;
    vh_opts.wall_opacity = 0.0;
    vh_opts.recenter = 0;
    vh_opts.show_helptb = 1;
    vh_opts.highlight_cursor_square = 1;
    write_and_read();
    CHECK_INT(vh_opts.wall_style, V_WALL_DISPLAY_STYLE_FULL);
    CHECK(vh_opts.wall_opacity == 0.0);
    CHECK_INT(vh_opts.recenter, 0);
    CHECK_INT(vh_opts.show_helptb, 1);
    CHECK_INT(vh_opts.highlight_cursor_square, 1);
}


/* F1 and F2 have macros to start with; a player who empties one does not
 * get it back at the next start */
static void test_write_emptied_macro(void)
{
    vh_opts_set_defaults();
    CHECK_STR(vh_opts.macro[0], "n100.");
    vh_opts.macro[0][0] = '\0';
    strcpy(vh_opts.macro[3], "s");

    write_and_read();

    CHECK_STR(vh_opts.macro[0], "");
    CHECK_STR(vh_opts.macro[1], "n20s");
    CHECK_STR(vh_opts.macro[2], "");
    CHECK_STR(vh_opts.macro[3], "s");
}


/* ---- the table of sounds ---- */

static const char *found(const char *said)
{
    const vh_event_sound *sound = vh_event_sound_find(said);

    return sound ? sound->filename : "(none)";
}


static void test_sound_table(void)
{
    vh_event_sounds_clear();
    CHECK_INT(vh_n_event_sounds, 0);
    CHECK_STR(found("You hit the newt."), "(none)");

    vh_event_sound_add(V_EVENT_SOUND_TYPE_SND, "You hit", "/game/sound/hit.wav");
    vh_event_sound_add(V_EVENT_SOUND_TYPE_SND, "You kill", "/game/sound/kill.wav");
    vh_event_sound_add(V_EVENT_SOUND_TYPE_MUS, "nhfe_music_main_title", "/game/music/title.ogg");
    vh_event_sound_add(V_EVENT_SOUND_TYPE_SND, "newt", "/game/sound/newt.wav");
    CHECK_INT(vh_n_event_sounds, 4);
    CHECK_INT(vh_n_background_songs, 0);

    /* the pattern is somewhere in what the game said */
    CHECK_STR(found("You kill the jackal!"), "/game/sound/kill.wav");
    CHECK_STR(found("Suddenly, You kill it."), "/game/sound/kill.wav");
    CHECK_STR(found("nhfe_music_main_title"), "/game/music/title.ogg");
    CHECK_INT(vh_event_sound_find("nhfe_music_main_title")->soundtype, V_EVENT_SOUND_TYPE_MUS);

    /* two patterns match: the one that is first in the file */
    CHECK_STR(found("You hit the newt."), "/game/sound/hit.wav");
    CHECK_STR(found("The newt bites!"), "/game/sound/newt.wav");

    /* capitals count */
    CHECK_STR(found("you hit it"), "(none)");
    CHECK_STR(found("You miss the jackal."), "(none)");
    CHECK_STR(found(""), "(none)");
    CHECK_PTR(vh_event_sound_find(NULL), NULL);

    vh_event_sounds_clear();
    CHECK_INT(vh_n_event_sounds, 0);
    CHECK_PTR(vh_event_sounds, NULL);
    CHECK_STR(found("You hit the newt."), "(none)");
}


/* the songs for the background all have one pattern in the file; each
 * gets a number, so that one of them can be picked */
static void test_sound_background_songs(void)
{
    char name[64];

    vh_event_sounds_clear();
    vh_event_sound_add(V_EVENT_SOUND_TYPE_MUS, "nhfe_music_background", "/game/music/a.ogg");
    vh_event_sound_add(V_EVENT_SOUND_TYPE_SND, "You hit", "/game/sound/hit.wav");
    vh_event_sound_add(V_EVENT_SOUND_TYPE_MUS, "nhfe_music_background", "/game/music/b.ogg");
    vh_event_sound_add(V_EVENT_SOUND_TYPE_MUS, "nhfe_music_background", "/game/music/c.ogg");

    CHECK_INT(vh_n_event_sounds, 4);
    CHECK_INT(vh_n_background_songs, 3);

    vh_background_song_name(name, sizeof name, 0);
    CHECK_STR(name, "nhfe_music_background000");
    CHECK_STR(found(name), "/game/music/a.ogg");
    vh_background_song_name(name, sizeof name, 1);
    CHECK_STR(found(name), "/game/music/b.ogg");
    vh_background_song_name(name, sizeof name, 2);
    CHECK_STR(found(name), "/game/music/c.ogg");
    vh_background_song_name(name, sizeof name, 3);
    CHECK_STR(found(name), "(none)");

    /* a buffer that is too small is ended */
    memset(name, 'x', sizeof name);
    vh_background_song_name(name, 8, 2);
    CHECK_STR(name, "nhfe_mu");

    /* the count starts again with the table */
    vh_event_sounds_clear();
    CHECK_INT(vh_n_background_songs, 0);
    vh_event_sound_add(V_EVENT_SOUND_TYPE_MUS, "nhfe_music_background", "/game/music/d.ogg");
    CHECK_STR(found("nhfe_music_background000"), "/game/music/d.ogg");

    vh_event_sounds_clear();
}


static void read_sounds(const char *text, const char *gamedir)
{
    FILE *fp = tmpfile();

    if (!fp)
    {
        perror("tmpfile");
        exit(2);
    }
    fputs(text, fp);
    rewind(fp);
    vh_read_sound_config(fp, gamedir);
    fclose(fp);
}


static void test_sound_config(void)
{
    vh_event_sounds_clear();
    read_sounds(
        "% the sounds\n"
        "\n"
        "[You hit],SND,[hit.wav]\n"
        "[nhfe_music_main_title],MUS,[title.ogg]\n"
        "this line is nothing\n"
        "[nhfe_music_background],MUS,[one.ogg]\n"
        "[nhfe_music_background],MUS,[two.ogg]\n"
        "[You die],RSNG,[]\n"
        "[cd],CDAU,[3]\n",
        "/usr/games/lib/vulthack");

    CHECK_INT(vh_n_event_sounds, 6);
    CHECK_INT(vh_n_background_songs, 2);

    /* effects are in one directory of the game's, music in another */
    CHECK_STR(found("You hit the newt."), "/usr/games/lib/vulthack/sound/hit.wav");
    CHECK_INT(vh_event_sound_find("You hit")->soundtype, V_EVENT_SOUND_TYPE_SND);
    CHECK_STR(found("nhfe_music_main_title"), "/usr/games/lib/vulthack/music/title.ogg");
    CHECK_STR(found("nhfe_music_background001"), "/usr/games/lib/vulthack/music/two.ogg");
    CHECK_INT(vh_event_sound_find("You die...")->soundtype, V_EVENT_SOUND_TYPE_RANDOM_SONG);
    /* a track of a CD is not a file */
    CHECK_STR(found("cd"), "3");

    /* the player's own file comes after the game's: its sounds are added,
     * and where both match, the game's is played */
    read_sounds("[You hit],SND,[mine.wav]\n[You miss],SND,[miss.wav]\n", "/game/");
    CHECK_INT(vh_n_event_sounds, 8);
    CHECK_STR(found("You hit the newt."), "/usr/games/lib/vulthack/sound/hit.wav");
    CHECK_STR(found("You miss the newt."), "/game/sound/miss.wav");

    vh_event_sounds_clear();
}


/* a file name as long as a line allows, in a directory with a long name */
static void test_sound_config_long_names(void)
{
    char line[1100], dir[600];
    const vh_event_sound *sound;

    memset(dir, 'd', sizeof dir - 1);
    dir[0] = '/';
    dir[sizeof dir - 1] = '\0';

    strcpy(line, "[boom],SND,[");
    memset(line + 12, 'f', 900);
    strcpy(line + 912, "]\n");

    vh_event_sounds_clear();
    read_sounds(line, dir);
    CHECK_INT(vh_n_event_sounds, 1);

    sound = vh_event_sound_find("boom");
    CHECK(sound != NULL);
    if (sound)
    {
        /* the directory, "/sound/" and the name: nothing is cut off */
        CHECK_INT(strlen(sound->filename), 599 + 7 + 900);
        CHECK(!strncmp(sound->filename, dir, 599));
        CHECK(!strncmp(sound->filename + 599, "/sound/ffff", 11));
    }

    vh_event_sounds_clear();
}


/* every sound of the shipped file gets into the table */
static void test_sound_shipped_table(void)
{
    FILE *fp = fopen("../gamedata/config/vulthack_sounds.conf", "r");
    char name[64];
    int i;

    CHECK(fp != NULL);
    if (!fp)
        return;

    vh_event_sounds_clear();
    vh_read_sound_config(fp, "/game");
    fclose(fp);

    CHECK(vh_n_event_sounds > 0);
    for (i = 0; i < vh_n_event_sounds; i++)
    {
        CHECK(vh_event_sounds[i]->searchpattern[0] != '\0');
        if (vh_event_sounds[i]->soundtype == V_EVENT_SOUND_TYPE_SND)
            CHECK(!strncmp(vh_event_sounds[i]->filename, "/game/sound/", 12));
        else if (vh_event_sounds[i]->soundtype == V_EVENT_SOUND_TYPE_MUS)
            CHECK(!strncmp(vh_event_sounds[i]->filename, "/game/music/", 12));
    }

    /* each song for the background can be found by its number */
    for (i = 0; i < vh_n_background_songs; i++)
    {
        vh_background_song_name(name, sizeof name, i);
        CHECK(vh_event_sound_find(name) != NULL);
    }

    vh_event_sounds_clear();
}


/* ---- the interface options menu ---- */

static const char *label(int id)
{
    static char buf[64];

    vh_iface_opt_label(id, buf, sizeof buf);
    return buf;
}


static void test_iface_opt_labels(void)
{
    char small[12];

    vh_opts_set_defaults();
    vh_opts.recenter = 1;

    CHECK_STR(label(V_IOMID_RECENTER), "Recenter after movement\t[yes]");
    CHECK_STR(label(V_IOMID_PLAY_MUSIC), "Play music\t[no]");
    CHECK_STR(label(V_IOMID_PLAY_EFFECTS), "Play effects\t[no]");
    CHECK_STR(label(V_IOMID_WALL_STYLE), "Wall style\t[full]");
    CHECK_STR(label(V_IOMID_WALL_OPACITY), "Wall opacity\t[1.0]");
    CHECK_STR(label(V_IOMID_WIDTH), "Width\t[1280]");
    CHECK_STR(label(V_IOMID_HEIGHT), "Height\t[960]");
    CHECK_STR(label(V_IOMID_FULLSCREEN), "Fullscreen mode\t[no]");
    CHECK_STR(label(V_IOMID_HELPTB), "Show helpbar\t[yes]");
    CHECK_STR(label(V_IOMID_ACTIONTB), "Show actionbar\t[yes]");
    CHECK_STR(label(V_IOMID_MINIMAP), "Show minimap\t[yes]");
    CHECK_STR(label(V_IOMID_USESTANDARDINVENTORY), "Use plain inventory\t[no]");
    CHECK_STR(label(V_IOMID_USESTANDARDOBJMENUS), "Use plain object menus\t[no]");
    CHECK_STR(label(V_IOMID_MESSAGELINES), "Message lines\t[3]");
    CHECK_STR(label(V_IOMID_KEYROTATION), "Disable key rotation\t[no]");
    CHECK_STR(label(V_IOMID_HIGHLIGHT_CURSOR_SQUARE), "Highlight under the cursor\t[yes]");
    CHECK_STR(label(V_IOMID_DEBUG), "Run-time debugging\t[no]");
    CHECK_STR(label(V_IOMID_MACROS), "F1 macro\t[n100.]");
    CHECK_STR(label(V_IOMID_MACROS + 1), "F2 macro\t[n20s]");
    CHECK_STR(label(V_IOMID_MACROS + 5), "F6 macro\t[]");

    /* the other value of each */
    vh_opts.recenter = 0;
    vh_opts.play_music = 1;
    vh_opts.wall_style = V_WALL_DISPLAY_STYLE_HALF_HEIGHT;
    vh_opts.wall_opacity = 0.25;
    vh_opts.debug = 1;
    CHECK_STR(label(V_IOMID_RECENTER), "Recenter after movement\t[no]");
    CHECK_STR(label(V_IOMID_PLAY_MUSIC), "Play music\t[yes]");
    CHECK_STR(label(V_IOMID_WALL_STYLE), "Wall style\t[half-height]");
    CHECK_STR(label(V_IOMID_WALL_OPACITY), "Wall opacity\t[0.2]");
    CHECK_STR(label(V_IOMID_DEBUG), "Run-time debugging\t[yes]");

    /* not an option: there are six macros */
    CHECK_INT(vh_iface_opt_label(0, small, sizeof small), 0);
    CHECK_STR(small, "");
    CHECK_INT(vh_iface_opt_label(V_IOMID_MACROS + 6, small, sizeof small), 0);
    CHECK_INT(vh_iface_opt_label(V_IOMID_MACROS - 1, small, sizeof small), 0);
    CHECK_INT(vh_iface_opt_label(-5, small, sizeof small), 0);

    /* a buffer that is too small is ended */
    memset(small, 'x', sizeof small);
    CHECK_INT(vh_iface_opt_label(V_IOMID_RECENTER, small, sizeof small), 1);
    CHECK_STR(small, "Recenter af");
}


/* every line of the menu is an option with a text, and each comes once */
static void test_iface_opt_ids(void)
{
    char buf[64];
    int seen[V_IOMID_MACROS + 6];
    int i, id, count = 0;

    memset(seen, 0, sizeof seen);
    for (i = 0; (id = vh_iface_opt_id(i)) != 0; i++)
    {
        CHECK(id > 0 && id < V_IOMID_MACROS + 6);
        if (id > 0 && id < V_IOMID_MACROS + 6)
        {
            CHECK_INT(seen[id], 0);
            seen[id] = 1;
        }
        CHECK_INT(vh_iface_opt_label(id, buf, sizeof buf), 1);
        CHECK(strchr(buf, '\t') != NULL);
        count++;
    }

    /* 17 options and 6 macros */
    CHECK_INT(count, 23);
    CHECK_INT(vh_iface_opt_id(0), V_IOMID_RECENTER);
    CHECK_INT(vh_iface_opt_id(22), V_IOMID_MACROS + 5);
    CHECK_INT(vh_iface_opt_id(23), 0);
    CHECK_INT(vh_iface_opt_id(-1), 0);
    CHECK_INT(vh_iface_opt_id(1000), 0);
}


/* what the player types for an option that takes a value */
static void test_iface_opt_set_text(void)
{
    struct vh_optstruct before;

    vh_opts_set_defaults();

    CHECK_INT(vh_iface_opt_set_text(V_IOMID_WALL_OPACITY, "0.5"), 1);
    CHECK(vh_opts.wall_opacity == 0.5);
    vh_iface_opt_set_text(V_IOMID_WALL_OPACITY, "0");
    CHECK(vh_opts.wall_opacity == 0.0);
    vh_iface_opt_set_text(V_IOMID_WALL_OPACITY, "1");
    CHECK(vh_opts.wall_opacity == 1.0);
    /* out of range, or not a number at all */
    vh_opts.wall_opacity = 0.5;
    vh_iface_opt_set_text(V_IOMID_WALL_OPACITY, "1.5");
    CHECK(vh_opts.wall_opacity == 1.0);
    vh_opts.wall_opacity = 0.5;
    vh_iface_opt_set_text(V_IOMID_WALL_OPACITY, "-0.1");
    CHECK(vh_opts.wall_opacity == 1.0);
    vh_opts.wall_opacity = 0.5;
    vh_iface_opt_set_text(V_IOMID_WALL_OPACITY, "nan");
    CHECK(vh_opts.wall_opacity == 1.0);
    vh_iface_opt_set_text(V_IOMID_WALL_OPACITY, "");
    CHECK(vh_opts.wall_opacity == 0.0);

    CHECK_INT(vh_iface_opt_set_text(V_IOMID_WIDTH, "1680"), 1);
    CHECK_INT(vh_opts.width, 1680);
    vh_iface_opt_set_text(V_IOMID_WIDTH, "100");
    CHECK_INT(vh_opts.width, 640);
    vh_iface_opt_set_text(V_IOMID_WIDTH, "wide");
    CHECK_INT(vh_opts.width, 640);
    vh_iface_opt_set_text(V_IOMID_WIDTH, "-1");
    CHECK_INT(vh_opts.width, 640);

    CHECK_INT(vh_iface_opt_set_text(V_IOMID_HEIGHT, "1050"), 1);
    CHECK_INT(vh_opts.height, 1050);
    vh_iface_opt_set_text(V_IOMID_HEIGHT, "");
    CHECK_INT(vh_opts.height, 510);

    CHECK_INT(vh_iface_opt_set_text(V_IOMID_MESSAGELINES, "10"), 1);
    CHECK_INT(vh_opts.messagelines, 10);
    vh_iface_opt_set_text(V_IOMID_MESSAGELINES, "1");
    CHECK_INT(vh_opts.messagelines, 1);
    vh_iface_opt_set_text(V_IOMID_MESSAGELINES, "11");
    CHECK_INT(vh_opts.messagelines, 3);
    vh_iface_opt_set_text(V_IOMID_MESSAGELINES, "0");
    CHECK_INT(vh_opts.messagelines, 3);
    vh_iface_opt_set_text(V_IOMID_MESSAGELINES, "many");
    CHECK_INT(vh_opts.messagelines, 3);

    /* an on/off option, and what is no option, take no text and change nothing */
    before = vh_opts;
    CHECK_INT(vh_iface_opt_set_text(V_IOMID_RECENTER, "1"), 0);
    CHECK_INT(vh_iface_opt_set_text(V_IOMID_DEBUG, "1"), 0);
    CHECK_INT(vh_iface_opt_set_text(0, "1"), 0);
    CHECK_INT(vh_iface_opt_set_text(V_IOMID_MACROS + 6, "zzz"), 0);
    CHECK_INT(vh_iface_opt_set_text(V_IOMID_MACROS - 1, "zzz"), 0);
    CHECK(same_options(&vh_opts, &before));
}


/* a macro holds nine keys; the text field takes far more */
static void test_iface_opt_macros(void)
{
    char typed[256];

    vh_opts_set_defaults();

    CHECK_INT(vh_iface_opt_set_text(V_IOMID_MACROS, "#pray"), 1);
    CHECK_STR(vh_opts.macro[0], "#pray");
    CHECK_INT(vh_iface_opt_set_text(V_IOMID_MACROS + 5, "123456789"), 1);
    CHECK_STR(vh_opts.macro[5], "123456789");

    /* too long: the first nine, and the macro after it is untouched */
    memset(typed, 'k', sizeof typed - 1);
    typed[sizeof typed - 1] = '\0';
    strcpy(vh_opts.macro[3], "next");
    vh_iface_opt_set_text(V_IOMID_MACROS + 2, typed);
    CHECK_STR(vh_opts.macro[2], "kkkkkkkkk");
    CHECK_STR(vh_opts.macro[3], "next");
    vh_iface_opt_set_text(V_IOMID_MACROS + 5, typed);
    CHECK_STR(vh_opts.macro[5], "kkkkkkkkk");

    /* emptied */
    vh_iface_opt_set_text(V_IOMID_MACROS + 1, "");
    CHECK_STR(vh_opts.macro[1], "");
    CHECK_STR(vh_opts.macro[0], "#pray");
}


/* ---- screenshots ---- */

static void test_screenshot_dir_option(void)
{
    char line[1400];

    vh_opts_set_defaults();
    CHECK_STR(vh_opts.screenshot_dir, "");

    read_conf("screenshot_dir=/home/me/shots\n");
    CHECK_STR(vh_opts.screenshot_dir, "/home/me/shots");

    /* spaces around it go, spaces in it stay */
    read_conf("screenshot_dir =   ~/My Pictures/NetHack  \r\n");
    CHECK_STR(vh_opts.screenshot_dir, "~/My Pictures/NetHack");

    /* the player's file can put it back to the usual place */
    read_conf("screenshot_dir=\n");
    CHECK_STR(vh_opts.screenshot_dir, "");

    /* a name that is longer than a line may be is cut off, not run over */
    strcpy(line, "screenshot_dir=/");
    memset(line + 16, 'd', 1300);
    strcpy(line + 1316, "\n");
    read_conf(line);
    CHECK(strlen(vh_opts.screenshot_dir) < sizeof(vh_opts.screenshot_dir));
    CHECK_INT(vh_opts.screenshot_dir[0], '/');
}


/* the file the game ships with leaves the usual place in force */
static void test_screenshot_dir_shipped(void)
{
    FILE *fp = fopen("../gamedata/config/vulthack.conf", "r");

    CHECK(fp != NULL);
    if (!fp)
        return;

    vh_opts_set_defaults();
    strcpy(vh_opts.screenshot_dir, "/somewhere");
    vh_read_main_config(fp);
    fclose(fp);

    CHECK_STR(vh_opts.screenshot_dir, "");
    CHECK_INT(vh_opts.width, 1280);
}


#ifndef WIN32
static void check_shot_dir(const char *option, const char *want)
{
    char *dir;

    vh_strlcpy(vh_opts.screenshot_dir, option, sizeof(vh_opts.screenshot_dir));
    dir = vh_screenshot_dir();
    CHECK_STR(dir, want);
    free(dir);
}


static void test_screenshot_dir(void)
{
    char home[] = "/tmp/vh-test-shots-XXXXXX";
    char want[256], path[256];
    FILE *fp;

    if (!mkdtemp(home))
    {
        perror("mkdtemp");
        exit(2);
    }
    setenv("HOME", home, 1);
    unsetenv("XDG_CONFIG_HOME");
    vh_opts_set_defaults();

    /* no option and no ~/Pictures: with the player's config files */
    snprintf(want, sizeof want, "%s/.config/vulthack/", home);
    check_shot_dir("", want);

    /* something called Pictures that is not a directory */
    snprintf(path, sizeof path, "%s/Pictures", home);
    fp = fopen(path, "w");
    if (fp)
        fclose(fp);
    check_shot_dir("", want);
    unlink(path);

    /* ~/Pictures */
    mkdir(path, 0700);
    check_shot_dir("", path);

    /* the option wins: an absolute path as it is, which need not exist */
    check_shot_dir("/srv/shots", "/srv/shots");
    check_shot_dir("/srv/My Shots/", "/srv/My Shots/");

    /* anything else is in the home directory */
    snprintf(want, sizeof want, "%s/shots", home);
    check_shot_dir("~/shots", want);
    check_shot_dir("shots", want);
    check_shot_dir("~//shots", want);
    snprintf(want, sizeof want, "%s/", home);
    check_shot_dir("~", want);
    check_shot_dir("~/", want);
    /* another user's home is not looked up: a directory of that name */
    snprintf(want, sizeof want, "%s/~other/shots", home);
    check_shot_dir("~other/shots", want);

    /* no home directory: from where the game runs */
    unsetenv("HOME");
    check_shot_dir("shots", "./shots");
    setenv("HOME", home, 1);

    rmdir(path);
    rmdir(home);
    vh_opts_set_defaults();
}


static void test_screenshot_file(void)
{
    char dir[] = "/tmp/vh-test-shotfiles-XXXXXX";
    char path[256], want[256];
    char *name;
    FILE *fp;
    int i;

    if (!mkdtemp(dir))
    {
        perror("mkdtemp");
        exit(2);
    }

    /* the first */
    snprintf(want, sizeof want, "%s/vulthack-000.png", dir);
    name = vh_screenshot_file(dir);
    CHECK_STR(name ? name : "(none)", want);
    free(name);

    /* a name that is taken is passed by, and nothing is written over */
    for (i = 0; i < 3; i++)
    {
        snprintf(path, sizeof path, "%s/vulthack-%03d.png", dir, i);
        fp = fopen(path, "w");
        if (fp)
            fclose(fp);
    }
    snprintf(want, sizeof want, "%s/vulthack-003.png", dir);
    name = vh_screenshot_file(dir);
    CHECK_STR(name ? name : "(none)", want);
    free(name);

    /* one that was deleted is used again */
    snprintf(path, sizeof path, "%s/vulthack-001.png", dir);
    unlink(path);
    name = vh_screenshot_file(dir);
    CHECK_STR(name ? name : "(none)", path);
    free(name);

    /* a directory given with its separator */
    snprintf(want, sizeof want, "%s/", dir);
    name = vh_screenshot_file(want);
    CHECK_STR(name ? name : "(none)", path);
    free(name);

    /* all thousand are taken */
    for (i = 0; i < 1000; i++)
    {
        snprintf(path, sizeof path, "%s/vulthack-%03d.png", dir, i);
        fp = fopen(path, "w");
        if (fp)
            fclose(fp);
    }
    CHECK_PTR(vh_screenshot_file(dir), NULL);

    for (i = 0; i < 1000; i++)
    {
        snprintf(path, sizeof path, "%s/vulthack-%03d.png", dir, i);
        unlink(path);
    }
    rmdir(dir);
}
#endif

int main(void)
{
    RUN(test_defaults);
    RUN(test_every_option);
    RUN(test_wall_style);
    RUN(test_spaces_and_comments);
    RUN(test_names_must_match_exactly);
    RUN(test_later_lines_win);
    RUN(test_macros);
    RUN(test_sanitize);
    RUN(test_long_line);
    RUN(test_sound_line);
    RUN(test_sound_line_malformed);
    RUN(test_sound_shipped_config);
    RUN(test_sound_table);
    RUN(test_sound_background_songs);
    RUN(test_sound_config);
    RUN(test_sound_config_long_names);
    RUN(test_sound_shipped_table);
    RUN(test_write_round_trip);
    RUN(test_write_round_trip_defaults);
    RUN(test_write_emptied_macro);
    RUN(test_iface_opt_labels);
    RUN(test_iface_opt_ids);
    RUN(test_iface_opt_set_text);
    RUN(test_iface_opt_macros);
    RUN(test_screenshot_dir_option);
    RUN(test_screenshot_dir_shipped);
#ifndef WIN32
    RUN(test_screenshot_dir);
    RUN(test_screenshot_file);
    RUN(test_userdir);
    RUN(test_make_dirs);
#endif
    return vtest_done();
}
