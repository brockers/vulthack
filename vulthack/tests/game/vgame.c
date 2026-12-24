/*
 * Harness for tests that need the game; see vgame.h.
 *
 * This stands in for two things.  For main() in sys/unix/unixmain.c: the
 * same steps up to newgame(), and then the tests are run in place of the
 * game's loop.  And for the window port: one that shows nothing, answers
 * every question at once, and hands the glyphs the core prints to the
 * interface's own vh_print_glyph, so that the interface's picture of the
 * map is filled as it is in the game.
 *
 * SDL is linked in, because the interface's files are, but it is never
 * started: no window, no renderer, no sound.  The interface draws into
 * vh_screen, which here is a plain surface in memory that nobody shows.
 */

#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include <SDL3/SDL.h>

#include "hack.h"
#include "dlb.h"

#include "vh_types.h"
#include "vh_gra.h"
#include "vh_gen.h"
#include "vh_win.h"
#include "vh_map.h"
#include "vh_main.h"
#include "vh_sdl.h"
#include "vh_tile.h"
#include "vh_opt.h"

#include "vgame.h"

#define VGAME_LEVEL_FILE "vgame_level.lua"
#define VGAME_HOME "vgame-home"
#define VGAME_SEED 20261224UL

/* what the core has printed on the map */
static int vgame_glyphs[ROWNO][COLNO];
static int vgame_glyphs_printed;

/* what the core has said */
static char vgame_msgbuf[16384];
static size_t vgame_msglen;

/* the game finding fault with itself ("impossible", "Program in disorder",
 * "panic"): how often, and what it said, with the line before it, which is
 * where the core says what is wrong */
static int vgame_bugs;
static char vgame_bugbuf[2048];
static char vgame_lastmsg[BUFSZ];

static char vgame_next_yn;
static char vgame_next_line[BUFSZ];
static int vgame_have_line;

static int vgame_started;


/*****************************************************************************
 * the window port
 *****************************************************************************/

static void vgame_say(const char *str)
{
    size_t len;

    if (!str)
        return;

    if (strstr(str, "Program in disorder") || strstr(str, "impossible")
        || strstr(str, "panic")) {
        size_t used = strlen(vgame_bugbuf);

        vgame_bugs++;
        snprintf(vgame_bugbuf + used, sizeof vgame_bugbuf - used,
                 "  %s\n  %s\n", vgame_lastmsg, str);
    }
    snprintf(vgame_lastmsg, sizeof vgame_lastmsg, "%s", str);

    len = strlen(str);
    if (vgame_msglen + len + 2 > sizeof vgame_msgbuf)
        return; /* full: a test that reads messages clears them first */
    memcpy(vgame_msgbuf + vgame_msglen, str, len);
    vgame_msglen += len;
    vgame_msgbuf[vgame_msglen++] = '\n';
    vgame_msgbuf[vgame_msglen] = '\0';
}

static void vgame_glyphs_clear(void)
{
    int x, y;

    for (y = 0; y < ROWNO; y++)
        for (x = 0; x < COLNO; x++)
            vgame_glyphs[y][x] = NO_GLYPH;
    vgame_glyphs_printed = 0;
}

static void vgame_init_nhwindows(int *argcp UNUSED, char **argv UNUSED) { }
static void vgame_player_selection(void) { }
static void vgame_askname(void) { }

/* the interface's own: it ends a travel that has gone wrong */
static void vgame_get_nh_event(void)
{
    if (vgame_started)
        vh_get_nh_event();
}

static void vgame_exit_nhwindows(const char *str) { vgame_say(str); }
static void vgame_suspend_nhwindows(const char *str UNUSED) { }
static void vgame_resume_nhwindows(void) { }

/* the map is window 0, as it is in the interface, where it is the root of
 * the window tree */
static winid vgame_create_nhwindow(int type)
{
    static winid next = 1;

    return (type == NHW_MAP) ? 0 : next++;
}

static void vgame_clear_nhwindow(winid window)
{
    if (window == WIN_MAP && vgame_started) {
        vgame_glyphs_clear();
        vh_clear_map();
    }
}

static void vgame_display_nhwindow(winid window UNUSED, boolean blocking UNUSED) { }
static void vgame_destroy_nhwindow(winid window UNUSED) { }
static void vgame_curs(winid window UNUSED, int x UNUSED, int y UNUSED) { }

/* the message window's lines are kept; the status lines and the text of
 * other windows are not */
static void vgame_putstr(winid window, int attr UNUSED, const char *str)
{
    if (window == WIN_MESSAGE || window == WIN_ERR)
        vgame_say(str);
}

static void vgame_display_file(const char *name UNUSED, boolean complain UNUSED) { }
static void vgame_start_menu(winid window UNUSED, unsigned long mbehavior UNUSED) { }

static void vgame_add_menu(winid window UNUSED, const glyph_info *glyphinfo UNUSED,
                           const ANY_P *identifier UNUSED, char ch UNUSED,
                           char gch UNUSED, int attr UNUSED, int clr UNUSED,
                           const char *str UNUSED, unsigned int itemflags UNUSED) { }

static void vgame_end_menu(winid window UNUSED, const char *prompt UNUSED) { }

/* nothing is ever picked from a menu */
static int vgame_select_menu(winid window UNUSED, int how UNUSED, MENU_ITEM_P **selected)
{
    *selected = NULL;
    return 0;
}

static void vgame_mark_synch(void) { }
static void vgame_wait_synch(void) { }
#ifdef CLIPPING
static void vgame_cliparound(int x UNUSED, int y UNUSED) { }
#endif
#ifdef POSITIONBAR
static void vgame_update_positionbar(char *features UNUSED) { }
#endif

static void vgame_print_glyph(winid window, coordxy x, coordxy y,
                              const glyph_info *glyphinfo,
                              const glyph_info *bkglyphinfo)
{
    if (window != WIN_MAP || !isok(x, y))
        return;

    vgame_glyphs[y][x] = glyphinfo->glyph;
    vgame_glyphs_printed++;

    if (vgame_started)
        vh_print_glyph(window, x, y, glyphinfo, bkglyphinfo);
}

static void vgame_raw_print(const char *str)
{
    vgame_say(str);
    /* before the game is up, this is how it says why it will not start */
    if (!vgame_started && str && *str)
        fprintf(stderr, "vgame: %s\n", str);
}

/* The tests do not run the game's loop, so the core should not be waiting
 * for keys; if some prompt does, it gets escape, and a prompt that will
 * not take that for an answer ends the run instead of hanging it. */
static int vgame_no_key(void)
{
    static int asked;

    if (++asked > 10000) {
        fprintf(stderr, "vgame: the game keeps asking for a key\n");
        exit(3);
    }
    return '\033';
}

static int vgame_nhgetch(void) { return vgame_no_key(); }

static int vgame_nh_poskey(coordxy *x UNUSED, coordxy *y UNUSED, int *mod UNUSED)
{
    return vgame_no_key();
}

static void vgame_nhbell(void) { }
static int vgame_doprev_message(void) { return 0; }

static char vgame_yn_function(const char *question, const char *choices UNUSED, char def)
{
    char c = vgame_next_yn ? vgame_next_yn : def ? def : 'y';

    vgame_next_yn = '\0';
    vgame_say(question);
    return c;
}

static void vgame_getlin(const char *question, char *input)
{
    vgame_say(question);
    if (vgame_have_line)
        strcpy(input, vgame_next_line); /* both are BUFSZ long */
    else
        strcpy(input, "\033");
    vgame_have_line = 0;
}

static int vgame_get_ext_cmd(void) { return -1; }
static void vgame_number_pad(int state UNUSED) { }
static void vgame_delay_output(void) { }
#ifdef CHANGE_COLOR
static void vgame_change_color(int color UNUSED, long rgb UNUSED, int reverse UNUSED) { }
static char *vgame_get_color_string(void) { return (char *) 0; }
#endif
static void vgame_outrip(winid window UNUSED, int how UNUSED, time_t when UNUSED) { }
static void vgame_update_inventory(int arg UNUSED) { }

static win_request_info *vgame_ctrl_nhwindow(winid window UNUSED, int request UNUSED,
                                             win_request_info *wri UNUSED)
{
    return (win_request_info *) 0;
}

/* It says it is the Vulthack port (WPID), so that code which asks which
 * port is running behaves as it does in the game. */
static struct window_procs vgame_procs = {
    WPID(vulthack),
    WC_COLOR | WC_HILITE_PET | WC_TILED_MAP | WC_MOUSE_SUPPORT,
    0L,
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    vgame_init_nhwindows,
    vgame_player_selection,
    vgame_askname,
    vgame_get_nh_event,
    vgame_exit_nhwindows,
    vgame_suspend_nhwindows,
    vgame_resume_nhwindows,
    vgame_create_nhwindow,
    vgame_clear_nhwindow,
    vgame_display_nhwindow,
    vgame_destroy_nhwindow,
    vgame_curs,
    vgame_putstr,
    genl_putmixed,
    vgame_display_file,
    vgame_start_menu,
    vgame_add_menu,
    vgame_end_menu,
    vgame_select_menu,
    genl_message_menu,
    vgame_mark_synch,
    vgame_wait_synch,
#ifdef CLIPPING
    vgame_cliparound,
#endif
#ifdef POSITIONBAR
    vgame_update_positionbar,
#endif
    vgame_print_glyph,
    vgame_raw_print,
    vgame_raw_print,
    vgame_nhgetch,
    vgame_nh_poskey,
    vgame_nhbell,
    vgame_doprev_message,
    vgame_yn_function,
    vgame_getlin,
    vgame_get_ext_cmd,
    vgame_number_pad,
    vgame_delay_output,
#ifdef CHANGE_COLOR
    vgame_change_color,
#ifdef MACOS9
    0, 0,
#endif
    vgame_get_color_string,
#endif
    vgame_outrip,
    genl_preference_update,
    genl_getmsghistory,
    genl_putmsghistory,
    genl_status_init,
    genl_status_finish,
    genl_status_enablefield,
    genl_status_update,
    genl_can_suspend_no,
    vgame_update_inventory,
    vgame_ctrl_nhwindow
};


/*****************************************************************************
 * starting and ending the game
 *****************************************************************************/

/* The core seeds its random numbers from the system and has no way to be
 * told a seed.  The function that sets one is local to rnd.c, but this
 * build makes the core's local functions global (NOSTATICFN, for
 * backtraces), so it can be reached.  Without that the tests still run,
 * with different dice each time. */
#ifdef NOSTATICFN
extern void set_random(unsigned long, int (*)(int));
#endif

void vgame_seed(unsigned long seed)
{
#ifdef NOSTATICFN
    set_random(seed, rn2);
    set_random(seed + 1, rn2_on_display_rng);
#else
    (void) seed;
#endif
}

static void vgame_die(const char *why)
{
    fprintf(stderr, "vgame: %s\n", why);
    exit(2);
}

/* the parts of the interface that the map code needs: its options, a
 * screen to measure against, the map's layers, the tile configuration and
 * the window the map is drawn in */
static void vgame_start_interface(void)
{
    vh_init_gamepath();
    vh_read_options();
    vh_opts.play_music = 0;
    vh_opts.play_effects = 0;

    /* as vh_init_graphics does; it needs no display */
    vh_px_format = SDL_GetPixelFormatDetails(SDL_PIXELFORMAT_ARGB8888);

    vh_screen = vh_new_surface(VGAME_SCREEN_W, VGAME_SCREEN_H, 0);
    if (!vh_screen)
        vgame_die("no memory for the screen");

    if (!vh_init_map())
        vgame_die("the interface's map did not start (are its graphics installed here?)");
    vh_load_gametiles();
    vh_create_root_window();

    iflags.menu_tab_sep = 1;
    iflags.wc_hilite_pet = 1;
    iflags.perm_invent = FALSE;
    iflags.window_inited = TRUE;
}

void vgame_start(int argc, char **argv)
{
    const char *dir;
    char home[1024];

    vgame_glyphs_clear();

    early_init(argc, argv);
    gh.hname = argv[0];
    svh.hackpid = getpid();

    /* in place of choose_windows(): this port is in nobody's list */
    windowprocs = vgame_procs;

    dir = getenv("HACKDIR");
    if (!dir)
        dir = HACKDIR;
    if (chdir(dir) != 0) {
        perror(dir);
        vgame_die("cannot change to the game's directory (HACKDIR)");
    }

    /* nobody's own options: a home directory with nothing in it */
    (void) mkdir(VGAME_HOME, 0700);
    (void) chmod(VGAME_HOME, 0700);
    if (!getcwd(home, sizeof home - sizeof VGAME_HOME - 1))
        vgame_die("the game's directory has too long a name");
    strcat(home, "/" VGAME_HOME);
    setenv("HOME", home, 1);
    unsetenv("NETHACKOPTIONS");
    unsetenv("XDG_CONFIG_HOME");
    (void) umask(0777 & ~FCMASK);

    initoptions();

    /* The same dice in every run, from the hero's strength on.  The core
     * would seed them anew from the system for every level it makes if it
     * thought the system's seed a strong one. */
    has_strong_rngseed = FALSE;
    vgame_seed(VGAME_SEED);

    u.uhp = 1; /* prevent RIP on early quits */

    vgame_start_interface();

    wizard = TRUE;
    discover = FALSE;
    set_playmode();
    if (!wizard)
        vgame_die("wizard mode is not allowed here (WIZARDS in sysconf)");
    plnamesuffix();
    gl.locknum = 0;

    flags.legacy = FALSE;
    gp.preferred_pet = 'n';

    dlb_init();
    vision_init();
    init_sound_disp_gamewindows();
    getlock();

    /* in place of player_selection() */
    flags.initrole = str2role("Valkyrie");
    flags.initrace = str2race("human");
    flags.initgend = str2gend("female");
    flags.initalign = str2align("neutral");

    vgame_started = 1;
    newgame();

    /* What the game's loop does before its first turn, as far as the
     * tests need it (moveloop_preamble in allmain.c is not exported).  The
     * loop itself is entered one step at a time, by vgame_step(). */
    u.umovement = NORMAL_SPEED;
    initrack();
    u.uz0.dlevel = u.uz.dlevel;
    svc.context.move = 0;
    program_state.in_moveloop = 1;

    vgame_messages_clear();
}

int vgame_end(int status)
{
    (void) remove(VGAME_LEVEL_FILE);
    clearlocks();

    if (vgame_bugs) {
        printf("FAIL the game reported %d bug(s) of its own that no test expected:\n%s",
               vgame_bugs, vgame_bugbuf);
        return 1;
    }
    return status;
}


/*****************************************************************************
 * for the tests
 *****************************************************************************/

void vgame_redraw(void)
{
    docrt();
    flush_screen(1);
}

int vgame_level(const char *lua)
{
    FILE *fp;
    boolean ok;

    fp = fopen(VGAME_LEVEL_FILE, "w");
    if (!fp) {
        perror(VGAME_LEVEL_FILE);
        return 0;
    }
    fputs(lua, fp);
    fclose(fp);

    /* as #wizloaddes does it, except that a level which did not load is
     * left alone: finishing a level with nothing on it makes the core read
     * outside the map (get_level_extends in mkmaze.c) */
    lspo_reset_level(NULL);
    ok = load_special(VGAME_LEVEL_FILE);
    if (!ok)
        return 0;
    lspo_finalize_level(NULL);

    /* the same dice after every level, whatever was done before */
    vgame_seed(VGAME_SEED);

    vh_map_reset();
    vgame_redraw();

    return 1;
}

void vgame_hero(int x, int y)
{
    u_on_newpos(x, y);
    vgame_redraw();
}

void vgame_step(void)
{
    moveloop_core();
    flush_screen(1);
}

void vgame_key(int key)
{
    cmdq_add_key(CQ_CANNED, (char) key);
    vgame_step();
}

int vgame_glyph(int x, int y)
{
    if (x < 0 || x >= COLNO || y < 0 || y >= ROWNO)
        return NO_GLYPH;
    return vgame_glyphs[y][x];
}

int vgame_glyph_count(void)
{
    return vgame_glyphs_printed;
}

const char *vgame_messages(void)
{
    return vgame_msgbuf;
}

void vgame_messages_clear(void)
{
    vgame_msglen = 0;
    vgame_msgbuf[0] = '\0';
}

int vgame_bug_reports(void)
{
    int n = vgame_bugs;

    vgame_bugs = 0;
    vgame_bugbuf[0] = '\0';
    return n;
}

void vgame_answer_yn(char c)
{
    vgame_next_yn = c;
}

void vgame_answer_line(const char *text)
{
    strncpy(vgame_next_line, text, sizeof vgame_next_line - 1);
    vgame_next_line[sizeof vgame_next_line - 1] = '\0';
    vgame_have_line = 1;
}
