/*
 * Harness for tests that need the game: the NetHack core is linked in and
 * started with a window port that shows nothing and asks nothing, and the
 * interface's map and tile tables are set up without opening a window.
 *
 *   int main(int argc, char **argv)
 *   {
 *       vgame_start(argc, argv);
 *       RUN(test_something);
 *       return vgame_end(vtest_done());
 *   }
 *
 * A test builds its level with vgame_level() and then calls the interface
 * (vh_map.c and friends) or looks at what the core printed.
 *
 * Built and run by gametest.sh beside this file ("make gametest").
 */
#ifndef VGAME_H
#define VGAME_H

/* the size of the screen the interface believes it has */
#define VGAME_SCREEN_W 1200
#define VGAME_SCREEN_H 860

/* Start a new game in wizard mode: a female human Valkyrie without a pet
 * on the first level, which is the same one in every run.  Ends the program if that fails. */
extern void vgame_start(int argc, char **argv);

/* Give up the game's lock and level files; returns status for main(). */
extern int vgame_end(int status);

/* Replace the level with the one this des-file Lua text describes, as
 * #wizloaddes does, seed the random numbers, and show it.  Returns 0 if the text did not load; the
 * level is then in no state to be used until another one is loaded. */
extern int vgame_level(const char *lua);

/* Seed the game's random numbers.  vgame_start() and vgame_level() do
 * this with the same seed every time, so the hero is the same in every
 * run and what follows a level goes the same way; a test that wants other
 * dice calls this afterwards. */
extern void vgame_seed(unsigned long seed);

/* Show the level as it is now (after a test changed it behind the core's
 * back): vision is worked out again and every square printed. */
extern void vgame_redraw(void);

/* Put the hero on a square of the level, without a turn passing, and show
 * the level. */
extern void vgame_hero(int x, int y);

/* Let the game's loop go round once: it runs the next command that is
 * queued (cmdq_add_ec, cmdq_add_key), or goes on with one that takes
 * several moves, such as travel.  With nothing queued the game asks for a
 * key and gets escape, which does nothing. */
extern void vgame_step(void);

/* Give the game one key as its next command and let the loop go round. */
extern void vgame_key(int key);

/* The glyph the core last printed for a square of the map window, or
 * NO_GLYPH if it has printed none since it last cleared the map, which
 * vgame_level() and vgame_redraw() make it do. */
extern int vgame_glyph(int x, int y);

/* How often the core has printed a glyph since it last cleared the map. */
extern int vgame_glyph_count(void);

/* The lines the core has put in the message window since the last vgame_messages_clear(),
 * one to a line. */
extern const char *vgame_messages(void);
extern void vgame_messages_clear(void);

/* How often the game has found fault with itself ("impossible", "Program
 * in disorder", "panic") since this was last called.  A test that expects
 * such a report collects it with this; one that nobody collects makes
 * vgame_end() fail the run. */
extern int vgame_bug_reports(void);

/* The answer the next yes/no question gets (default: the question's own
 * default, or 'y' if it has none), and the text the next line prompt gets
 * (default: escape).  Both go back to the default after one use. */
extern void vgame_answer_yn(char c);
extern void vgame_answer_line(const char *text);

#endif
