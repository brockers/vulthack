/* Unit tests for vultures_optparse.c: defaults, vultures.conf, range checks */

#include <stdlib.h>
#include <string.h>

#include "vtest.h"
#include "vultures_opt.h"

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
    vultures_read_main_config(fp);
    fclose(fp);
}


static void test_defaults(void)
{
    memset(&vultures_opts, 0x55, sizeof(vultures_opts));
    vultures_opts_set_defaults();

    CHECK_INT(vultures_opts.width, 800);
    CHECK_INT(vultures_opts.height, 600);
    CHECK_INT(vultures_opts.fullscreen, 0);
    CHECK_INT(vultures_opts.play_music, 0);
    CHECK_INT(vultures_opts.play_effects, 0);
    CHECK_INT(vultures_opts.wall_style, V_WALL_DISPLAY_STYLE_FULL);
    CHECK(vultures_opts.wall_opacity == 1.0);
    CHECK_INT(vultures_opts.show_helptb, 1);
    CHECK_INT(vultures_opts.show_actiontb, 1);
    CHECK_INT(vultures_opts.show_minimap, 1);
    CHECK_INT(vultures_opts.use_standard_inventory, 0);
    CHECK_INT(vultures_opts.use_standard_object_menus, 0);
    CHECK_INT(vultures_opts.messagelines, 3);
    CHECK_INT(vultures_opts.no_key_translation, 0);
    CHECK_INT(vultures_opts.highlight_cursor_square, 1);
    CHECK_INT(vultures_opts.debug, 0);
    CHECK_STR(vultures_opts.macro[0], "n100.");
    CHECK_STR(vultures_opts.macro[1], "n20s");
    CHECK_STR(vultures_opts.macro[2], "");
    CHECK_STR(vultures_opts.macro[5], "");
}


/* every option the reader knows, each set to something other than its default */
static void test_every_option(void)
{
    vultures_opts_set_defaults();
    vultures_opts.recenter = 0;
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

    CHECK_INT(vultures_opts.width, 1680);
    CHECK_INT(vultures_opts.height, 1050);
    CHECK_INT(vultures_opts.fullscreen, 1);
    CHECK_INT(vultures_opts.play_music, 1);
    CHECK_INT(vultures_opts.play_effects, 1);
    CHECK_INT(vultures_opts.wall_style, V_WALL_DISPLAY_STYLE_HALF_HEIGHT);
    CHECK(vultures_opts.wall_opacity == 0.5);
    CHECK_INT(vultures_opts.recenter, 1);
    CHECK_INT(vultures_opts.show_helptb, 0);
    CHECK_INT(vultures_opts.show_actiontb, 0);
    CHECK_INT(vultures_opts.show_minimap, 0);
    CHECK_INT(vultures_opts.use_standard_inventory, 1);
    CHECK_INT(vultures_opts.use_standard_object_menus, 1);
    CHECK_INT(vultures_opts.messagelines, 5);
    CHECK_INT(vultures_opts.no_key_translation, 1);
    CHECK_INT(vultures_opts.highlight_cursor_square, 0);
    CHECK_INT(vultures_opts.debug, 1);
    CHECK_STR(vultures_opts.macro[0], "abc");
    CHECK_STR(vultures_opts.macro[1], "n20s");
    CHECK_STR(vultures_opts.macro[5], "xyz");
}


static void test_wall_style(void)
{
    vultures_opts_set_defaults();
    read_conf("wall_style=half_height\n");
    CHECK_INT(vultures_opts.wall_style, V_WALL_DISPLAY_STYLE_HALF_HEIGHT);
    read_conf("wall_style=full\n");
    CHECK_INT(vultures_opts.wall_style, V_WALL_DISPLAY_STYLE_FULL);

    /* a style that does not exist leaves the setting alone */
    read_conf("wall_style=half_height\nwall_style=sideways\n");
    CHECK_INT(vultures_opts.wall_style, V_WALL_DISPLAY_STYLE_HALF_HEIGHT);
}


static void test_spaces_and_comments(void)
{
    vultures_opts_set_defaults();
    read_conf(
        "% screen_xsize=1111\n"
        "screen_xsize = 1024\n"
        "screen_ysize\t=\t768\n"
        "\n"
        "a line with no equals sign\n"
        "messagelines=4");                  /* no newline at the end of the file */

    CHECK_INT(vultures_opts.width, 1024);
    CHECK_INT(vultures_opts.height, 768);
    CHECK_INT(vultures_opts.messagelines, 4);
}


/* an option name has to be given in full: "s=5" once set the screen width,
 * and "=5" set it too, after reading the byte before the line */
static void test_names_must_match_exactly(void)
{
    vultures_opts_set_defaults();
    read_conf(
        "=5\n"
        " =6\n"
        "s=7\n"
        "screen=8\n"
        "screen_xsizes=9\n"
        "debu=1\n"
        "unknown_option=1\n");

    CHECK_INT(vultures_opts.width, 800);
    CHECK_INT(vultures_opts.height, 600);
    CHECK_INT(vultures_opts.debug, 0);
}


/* the same option twice: the later line wins, which is how a user's file
 * overrides the system-wide one */
static void test_later_lines_win(void)
{
    vultures_opts_set_defaults();
    read_conf("screen_xsize=1024\nfullscreen=1\n");
    read_conf("screen_xsize=1280\n");

    CHECK_INT(vultures_opts.width, 1280);
    CHECK_INT(vultures_opts.fullscreen, 1);
}


static void test_macros(void)
{
    vultures_opts_set_defaults();
    read_conf(
        "macro1=n100.\n"
        "macro2=  spaced  \n"
        "macro3=123456789toolong\n"
        "macro4=\n"
        "macro0=zero\n"
        "macro7=seven\n"
        "macro=none\n");

    CHECK_STR(vultures_opts.macro[0], "n100.");
    /* spaces around the text go, spaces inside it stay */
    read_conf("macro5=a b \n");
    CHECK_STR(vultures_opts.macro[4], "a b");
    CHECK_STR(vultures_opts.macro[1], "spaced");
    /* a macro holds nine characters */
    CHECK_STR(vultures_opts.macro[2], "123456789");
    CHECK_STR(vultures_opts.macro[3], "");
    /* there are macros 1 to 6 only */
    CHECK_STR(vultures_opts.macro[5], "");
}


static void test_sanitize(void)
{
    vultures_opts_set_defaults();
    read_conf("screen_xsize=320\nscreen_ysize=200\nwall_opacity=7\n");
    vultures_opts_sanitize();
    CHECK_INT(vultures_opts.width, 640);
    CHECK_INT(vultures_opts.height, 510);
    CHECK(vultures_opts.wall_opacity == 1.0);

    read_conf("wall_opacity=-0.1\n");
    vultures_opts_sanitize();
    CHECK(vultures_opts.wall_opacity == 1.0);

    /* one short of the smallest window the interface can lay out */
    read_conf("screen_xsize=639\nscreen_ysize=509\n");
    vultures_opts_sanitize();
    CHECK_INT(vultures_opts.width, 640);
    CHECK_INT(vultures_opts.height, 510);

    /* values that are in range are left alone, the limits included */
    read_conf("screen_xsize=640\nscreen_ysize=510\nwall_opacity=0\n");
    vultures_opts_sanitize();
    CHECK_INT(vultures_opts.width, 640);
    CHECK_INT(vultures_opts.height, 510);
    CHECK(vultures_opts.wall_opacity == 0.0);

    read_conf("screen_xsize=1680\nscreen_ysize=1050\nwall_opacity=0.25\n");
    vultures_opts_sanitize();
    CHECK_INT(vultures_opts.width, 1680);
    CHECK_INT(vultures_opts.height, 1050);
    CHECK(vultures_opts.wall_opacity == 0.25);
}


/* a line longer than the reader's buffer must not overrun anything, and the
 * lines after it must still be read */
static void test_long_line(void)
{
    static char text[5000];

    memset(text, 'x', 4000);
    strcpy(text + 4000, "\nscreen_xsize=1024\n");

    vultures_opts_set_defaults();
    read_conf(text);
    CHECK_INT(vultures_opts.width, 1024);
}


#ifndef WIN32
static void test_userdir(void)
{
    char *dir;

    setenv("HOME", "/home/somebody", 1);
    dir = vultures_get_userdir();
    CHECK_STR(dir, "/home/somebody/.vultures/");
    free(dir);

    unsetenv("HOME");
    dir = vultures_get_userdir();
    CHECK_STR(dir, "./.vultures/");
    free(dir);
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
#ifndef WIN32
    RUN(test_userdir);
#endif
    return vtest_done();
}
