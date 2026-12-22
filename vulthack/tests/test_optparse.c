/* Unit tests for vh_optparse.c: defaults, vulthack.conf, range checks */

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>

#include "vtest.h"
#include "vh_opt.h"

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
#ifndef WIN32
    RUN(test_userdir);
    RUN(test_make_dirs);
#endif
    return vtest_done();
}
