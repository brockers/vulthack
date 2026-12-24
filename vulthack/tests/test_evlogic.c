/* Unit tests for vh_evlogic.c: what keys and clicks mean to the main
 * screen, the dialogs, the menus and the lists of items */

#include <stdlib.h>
#include <string.h>

#include "vtest.h"
#include "vh_evlogic.h"
#include "vh_win_event.h"

#define RTYPE 7

static struct window *root;

/* start every test from nothing */
static struct window * fresh(void)
{
    vh_eventstack_destroy();
    vh_wintree_destroy();
    root = vh_wintree_create_root();
    return vh_wintree_add(root);
}

static void done(void)
{
    struct window *win, *child;

    /* two levels are all these tests make */
    while ((win = root->first_child))
    {
        while ((child = win->first_child))
        {
            vh_wintree_unlink(child);
            free(child);
        }
        vh_wintree_unlink(win);
        free(win);
    }
    vh_wintree_destroy();
    vh_eventstack_destroy();
}

static struct window * child(struct window *parent, int type, int accel)
{
    struct window *win = vh_wintree_add(parent);

    win->v_type = type;
    win->accelerator = accel;
    win->visible = 1;
    win->pd.count = -1;
    return win;
}

static vh_keysym ks(int sym, int mod, int unicode)
{
    vh_keysym k;

    k.sym = sym;
    k.mod = mod;
    k.unicode = unicode;
    return k;
}

/* a key that types a character */
static vh_keysym ch(int c)
{
    return ks(c >= 'A' && c <= 'Z' ? c + 32 : c, 0, c);
}

/* the next answer queued for the game, or -1 */
static int next_queued(void)
{
    vh_event *ev = vh_eventstack_get();

    return ev ? ev->num : -1;
}


/************************************************************
 * the main screen
 ************************************************************/

static void test_toolbar_buttons(void)
{
    int key, answer;

    CHECK_INT(vh_toolbar_button(V_HOTSPOT_BUTTON_INVENTORY, &key, &answer), VH_TOOLBAR_KEY);
    CHECK_INT(key, 'i');
    CHECK_INT(answer, 0);

    /* looking asks whether to pick a square: yes */
    CHECK_INT(vh_toolbar_button(V_HOTSPOT_BUTTON_LOOK, &key, &answer), VH_TOOLBAR_KEY);
    CHECK_INT(key, '/');
    CHECK_INT(answer, 'y');

    CHECK_INT(vh_toolbar_button(V_HOTSPOT_BUTTON_EXTENDED, &key, &answer), VH_TOOLBAR_KEY);
    CHECK_INT(key, '#');
    CHECK_INT(vh_toolbar_button(V_HOTSPOT_BUTTON_SPELLBOOK, &key, &answer), VH_TOOLBAR_KEY);
    CHECK_INT(key, 'Z');
    CHECK_INT(vh_toolbar_button(V_HOTSPOT_BUTTON_DISCOVERIES, &key, &answer), VH_TOOLBAR_KEY);
    CHECK_INT(key, '\\');
    CHECK_INT(vh_toolbar_button(V_HOTSPOT_BUTTON_OPTIONS, &key, &answer), VH_TOOLBAR_KEY);
    CHECK_INT(key, 'O');
    CHECK_INT(vh_toolbar_button(V_HOTSPOT_BUTTON_HELP, &key, &answer), VH_TOOLBAR_KEY);
    CHECK_INT(key, '?');

    CHECK_INT(vh_toolbar_button(V_HOTSPOT_BUTTON_MAP, &key, &answer), VH_TOOLBAR_MAP);
    CHECK_INT(key, 0);
    CHECK_INT(vh_toolbar_button(V_HOTSPOT_BUTTON_MESSAGES, &key, &answer), VH_TOOLBAR_MESSAGES);
    CHECK_INT(vh_toolbar_button(V_HOTSPOT_BUTTON_IFOPTIONS, &key, &answer), VH_TOOLBAR_IFOPTIONS);

    CHECK_INT(vh_toolbar_button(V_WIN_MINIMAP, &key, &answer), VH_TOOLBAR_NOTHING);
    CHECK_INT(vh_toolbar_button(0, &key, &answer), VH_TOOLBAR_NOTHING);
}


static void test_level_keys(void)
{
    vh_keysym k;
    int macro;

    k = ks(VHK_TAB, 0, '\t');
    CHECK_INT(vh_level_key(&k, &macro), VH_LEVEL_MAP);

    k = ks(VHK_F1, 0, 0);
    CHECK_INT(vh_level_key(&k, &macro), VH_LEVEL_MACRO);
    CHECK_INT(macro, 0);
    k = ks(VHK_F6, 0, 0);
    CHECK_INT(vh_level_key(&k, &macro), VH_LEVEL_MACRO);
    CHECK_INT(macro, 5);
    /* F11 and F12 are not macros */
    k = ks(VHK_F11, 0, 0);
    CHECK_INT(vh_level_key(&k, &macro), VH_LEVEL_PASS);
    CHECK_INT(macro, -1);

    /* o and p belong to the game unless both ctrl and shift are held */
    k = ks(VHK_o, 0, 'o');
    CHECK_INT(vh_level_key(&k, &macro), VH_LEVEL_PASS);
    k = ks(VHK_o, VHKMOD_LSHIFT, 'O');
    CHECK_INT(vh_level_key(&k, &macro), VH_LEVEL_PASS);
    k = ks(VHK_o, VHKMOD_LCTRL, 'o');
    CHECK_INT(vh_level_key(&k, &macro), VH_LEVEL_PASS);
    k = ks(VHK_o, VHKMOD_RCTRL | VHKMOD_LSHIFT, 'O');
    CHECK_INT(vh_level_key(&k, &macro), VH_LEVEL_IFOPTIONS);
    k = ks(VHK_p, VHKMOD_LCTRL | VHKMOD_RSHIFT, 'P');
    CHECK_INT(vh_level_key(&k, &macro), VH_LEVEL_MESSAGES);
    k = ks(VHK_p, VHKMOD_LCTRL, 'p');
    CHECK_INT(vh_level_key(&k, &macro), VH_LEVEL_PASS);

    k = ch('h');
    CHECK_INT(vh_level_key(&k, &macro), VH_LEVEL_PASS);
    k = ks(VHK_LSHIFT, VHKMOD_LSHIFT, 0);
    CHECK_INT(vh_level_key(&k, &macro), VH_LEVEL_PASS);
}


/* the game gets the keys of a macro in the order they were written */
static void test_macro_play(void)
{
    vh_event *ev;

    fresh();

    CHECK_INT(vh_macro_play("n20s", RTYPE), 'n');
    ev = vh_eventstack_get();
    CHECK(ev != NULL);
    if (ev)
    {
        CHECK_INT(ev->num, '2');
        CHECK_INT(ev->rtype, RTYPE);
    }
    CHECK_INT(next_queued(), '0');
    CHECK_INT(next_queued(), 's');
    CHECK_INT(next_queued(), -1);

    /* one key: nothing is queued */
    CHECK_INT(vh_macro_play("s", RTYPE), 's');
    CHECK_INT(next_queued(), -1);

    done();
}


static void test_edge_scroll(void)
{
    int x = 40, y = 10;

    /* up on the screen is less of both; a short rest is one square */
    vh_edge_scroll(V_HOTSPOT_SCROLL_UP, 0, &x, &y, 80, 21);
    CHECK_INT(x, 39);
    CHECK_INT(y, 9);
    vh_edge_scroll(V_HOTSPOT_SCROLL_DOWN, 499, &x, &y, 80, 21);
    CHECK_INT(x, 40);
    CHECK_INT(y, 10);
    vh_edge_scroll(V_HOTSPOT_SCROLL_LEFT, 0, &x, &y, 80, 21);
    CHECK_INT(x, 39);
    CHECK_INT(y, 11);
    vh_edge_scroll(V_HOTSPOT_SCROLL_RIGHT, 0, &x, &y, 80, 21);
    CHECK_INT(x, 40);
    CHECK_INT(y, 10);
    vh_edge_scroll(V_HOTSPOT_SCROLL_UPLEFT, 0, &x, &y, 80, 21);
    CHECK_INT(x, 39);
    CHECK_INT(y, 10);
    vh_edge_scroll(V_HOTSPOT_SCROLL_DOWNRIGHT, 0, &x, &y, 80, 21);
    CHECK_INT(x, 40);
    vh_edge_scroll(V_HOTSPOT_SCROLL_UPRIGHT, 0, &x, &y, 80, 21);
    CHECK_INT(y, 9);
    vh_edge_scroll(V_HOTSPOT_SCROLL_DOWNLEFT, 0, &x, &y, 80, 21);
    CHECK_INT(y, 10);

    /* the longer the mouse rests, the faster */
    vh_edge_scroll(V_HOTSPOT_SCROLL_DOWNRIGHT, 1600, &x, &y, 80, 21);
    CHECK_INT(x, 44);
    CHECK_INT(y, 10);

    /* and never off the map */
    vh_edge_scroll(V_HOTSPOT_SCROLL_DOWN, 60000, &x, &y, 80, 21);
    CHECK_INT(x, 80);
    CHECK_INT(y, 21);
    vh_edge_scroll(V_HOTSPOT_SCROLL_UP, 60000, &x, &y, 80, 21);
    CHECK_INT(x, 0);
    CHECK_INT(y, 0);

    /* something else under the mouse: the view stays */
    x = 40; y = 10;
    vh_edge_scroll(V_WIN_MINIMAP, 1600, &x, &y, 80, 21);
    CHECK_INT(x, 40);
    CHECK_INT(y, 10);
}


static void test_edge_hotspot_resize(void)
{
    struct window *spot = fresh();

    spot->x = spot->y = 5;
    spot->w = spot->h = 20;

    spot->menu_id = V_HOTSPOT_SCROLL_DOWNRIGHT;
    vh_edge_hotspot_resize(spot, 800, 600);
    CHECK_INT(spot->x, 780);
    CHECK_INT(spot->y, 580);
    CHECK_INT(spot->w, 20);
    CHECK_INT(spot->h, 20);

    spot->menu_id = V_HOTSPOT_SCROLL_DOWN;
    vh_edge_hotspot_resize(spot, 1000, 700);
    CHECK_INT(spot->y, 680);
    CHECK_INT(spot->w, 960);

    spot->menu_id = V_HOTSPOT_SCROLL_RIGHT;
    vh_edge_hotspot_resize(spot, 1000, 700);
    CHECK_INT(spot->x, 980);
    CHECK_INT(spot->h, 660);

    /* the corner at the top left stays where it is */
    spot->x = spot->y = 0;
    spot->w = spot->h = 20;
    spot->menu_id = V_HOTSPOT_SCROLL_UPLEFT;
    vh_edge_hotspot_resize(spot, 1000, 700);
    CHECK_INT(spot->x, 0);
    CHECK_INT(spot->y, 0);
    CHECK_INT(spot->w, 20);
    CHECK_INT(spot->h, 20);

    done();
}


static point at(int x, int y)
{
    point p;

    p.x = x;
    p.y = y;
    return p;
}

/* symbols of 7 by 14, the first at (39, 91) in the window */
static point parchment(int x, int y)
{
    return vh_parchment_to_map(at(x, y), 100, 50, 7, 14, 80, 21);
}

static void test_parchment_to_map(void)
{
    point p;

    /* column 0 is never used */
    p = parchment(100 + 39, 50 + 91);
    CHECK_INT(p.x, -1);
    CHECK_INT(p.y, -1);

    p = parchment(100 + 39 + 7, 50 + 91);
    CHECK_INT(p.x, 1);
    CHECK_INT(p.y, 0);

    p = parchment(100 + 39 + 7*10 + 6, 50 + 91 + 14*3 + 13);
    CHECK_INT(p.x, 10);
    CHECK_INT(p.y, 3);

    /* the last square, and one past it each way */
    p = parchment(100 + 39 + 7*79, 50 + 91 + 14*20);
    CHECK_INT(p.x, 79);
    CHECK_INT(p.y, 20);
    p = parchment(100 + 39 + 7*80, 50 + 91 + 14*20);
    CHECK_INT(p.x, -1);
    p = parchment(100 + 39 + 7*79, 50 + 91 + 14*21);
    CHECK_INT(p.x, -1);

    /* just above the first row is not the first row */
    p = parchment(100 + 39 + 7*10, 50 + 91 - 1);
    CHECK_INT(p.x, -1);
    CHECK_INT(p.y, -1);
    p = parchment(0, 0);
    CHECK_INT(p.x, -1);
}


static void test_minimap_to_map(void)
{
    point p;

    /* the map's square (x, y) is drawn at (2x - 2y, x + y) from (46, 6) */
    CHECK_INT(vh_minimap_to_map(at(46 + 2*40 - 2*10, 6 + 40 + 10), 0, 0, 1, 80, 21, &p), 1);
    CHECK_INT(p.x, 40);
    CHECK_INT(p.y, 10);

    CHECK_INT(vh_minimap_to_map(at(300 + 46 + 2*5, 20 + 6 + 5), 300, 20, 1, 80, 21, &p), 1);
    CHECK_INT(p.x, 5);
    CHECK_INT(p.y, 0);

    /* beside the map */
    CHECK_INT(vh_minimap_to_map(at(46, 6), 0, 0, 1, 80, 21, &p), 0);
    CHECK_INT(vh_minimap_to_map(at(46 - 2*30, 6 + 30), 0, 0, 1, 80, 21, &p), 0);
    CHECK_INT(vh_minimap_to_map(at(46 + 2*90, 6 + 90), 0, 0, 1, 80, 21, &p), 0);

    /* the last column and row are on the map, the ones after them are not */
    CHECK_INT(vh_minimap_to_map(at(46 + 2*79 - 2*20, 6 + 79 + 20), 0, 0, 1, 80, 21, &p), 1);
    CHECK_INT(p.x, 79);
    CHECK_INT(p.y, 20);
    CHECK_INT(vh_minimap_to_map(at(46 + 2*80 - 2*10, 6 + 80 + 10), 0, 0, 1, 80, 21, &p), 0);
    CHECK_INT(vh_minimap_to_map(at(46 + 2*40 - 2*21, 6 + 40 + 21), 0, 0, 1, 80, 21, &p), 0);

    /* shown at twice the size: every pixel of a square's block of 4 by 2
     * (twice the step to the next square) is that square */
    CHECK_INT(vh_minimap_to_map(at(2*(46 + 2*40 - 2*10), 2*(6 + 40 + 10)), 0, 0, 2, 80, 21, &p), 1);
    CHECK_INT(p.x, 40);
    CHECK_INT(p.y, 10);
    CHECK_INT(vh_minimap_to_map(at(2*(46 + 2*40 - 2*10) + 1, 2*(6 + 40 + 10) + 1), 0, 0, 2, 80, 21, &p), 1);
    CHECK_INT(p.x, 40);
    CHECK_INT(p.y, 10);
    CHECK_INT(vh_minimap_to_map(at(500 + 3*(46 + 2*79 - 2*20), 9 + 3*(6 + 79 + 20)), 500, 9, 3, 80, 21, &p), 1);
    CHECK_INT(p.x, 79);
    CHECK_INT(p.y, 20);
    /* the place that is square (40, 10) at the plain size is another one */
    CHECK_INT(vh_minimap_to_map(at(46 + 2*40 - 2*10, 6 + 40 + 10), 0, 0, 2, 80, 21, &p), 1);
    CHECK(p.x != 40);
    /* a scale that makes no sense counts as 1 */
    CHECK_INT(vh_minimap_to_map(at(46 + 2*40 - 2*10, 6 + 40 + 10), 0, 0, 0, 80, 21, &p), 1);
    CHECK_INT(p.x, 40);
}


/************************************************************
 * dialogs
 ************************************************************/

static void test_choices_keys(void)
{
    struct window *dialog = fresh();
    struct window *yes = child(dialog, V_WINTYPE_BUTTON, 'y');
    struct window *no = child(dialog, V_WINTYPE_BUTTON, 'n');
    vh_keysym k;

    child(dialog, V_WINTYPE_TEXT, 0);

    k = ch('y');
    CHECK_INT(vh_choices_key(dialog, &k), 'y');
    k = ch('n');
    CHECK_INT(vh_choices_key(dialog, &k), 'n');
    k = ch('x');
    CHECK_INT(vh_choices_key(dialog, &k), 0);
    /* capitals are other keys */
    k = ch('Y');
    CHECK_INT(vh_choices_key(dialog, &k), 0);

    /* shift on its own is no answer, though the text has "no key" too */
    k = ks(VHK_LSHIFT, VHKMOD_LSHIFT, 0);
    CHECK_INT(vh_choices_key(dialog, &k), 0);
    k = ks(VHK_F1, 0, 0);
    CHECK_INT(vh_choices_key(dialog, &k), 0);

    /* return: the default, if there is one */
    k = ks(VHK_RETURN, 0, '\r');
    CHECK_INT(vh_choices_key(dialog, &k), 0);
    no->is_default = 1;
    CHECK_INT(vh_choices_key(dialog, &k), 'n');
    k = ks(VHK_KP_ENTER, 0, 0);
    CHECK_INT(vh_choices_key(dialog, &k), 'n');
    CHECK_PTR(vh_find_default_button(dialog), no);

    /* escape: "no", or "quit" where that is offered */
    k = ks(VHK_ESCAPE, 0, '\033');
    CHECK_INT(vh_choices_key(dialog, &k), 'n');
    child(dialog, V_WINTYPE_BUTTON, 'q');
    CHECK_INT(vh_choices_key(dialog, &k), 'q');

    /* neither: escape is no answer */
    yes->accelerator = 'a';
    no->accelerator = 'b';
    dialog->last_child->accelerator = 'c';
    CHECK_INT(vh_choices_key(dialog, &k), 0);

    done();
}


/* clicks on the arrows of the direction dialog.  They lie as the squares
 * of the map do, 56 across and 22 down from one to the next, and stand for
 * the keys of the keypad as it lies on the screen: 8 is up. */
static void test_direction_from_click(void)
{
    /* the middle is "here" */
    CHECK_INT(vh_direction_from_click(0, 0, 400, 300), '.');
    CHECK_INT(vh_direction_from_click(10, -5, 400, 300), '.');

    /* the four that are straight up, down, left and right on the screen */
    CHECK_INT(vh_direction_from_click(0, -44, 400, 300), '8');
    CHECK_INT(vh_direction_from_click(0, 44, 400, 300), '2');
    CHECK_INT(vh_direction_from_click(-112, 0, 400, 300), '4');
    CHECK_INT(vh_direction_from_click(112, 0, 400, 300), '6');

    /* and the four between them */
    CHECK_INT(vh_direction_from_click(56, -22, 400, 300), '9');
    CHECK_INT(vh_direction_from_click(56, 22, 400, 300), '3');
    CHECK_INT(vh_direction_from_click(-56, 22, 400, 300), '1');
    CHECK_INT(vh_direction_from_click(-56, -22, 400, 300), '7');

    /* the stairs are in two corners of the picture */
    CHECK_INT(vh_direction_from_click(150, 100, 400, 300), '>');
    CHECK_INT(vh_direction_from_click(-150, -100, 400, 300), '<');

    /* the other two corners are nothing */
    CHECK_INT(vh_direction_from_click(190, -140, 400, 300), 0);
    CHECK_INT(vh_direction_from_click(-190, 140, 400, 300), 0);
}


static void test_anykey(void)
{
    struct window *dialog = fresh();
    vh_keysym k;
    int count = 0;
    char answer = 0;

    child(dialog, V_WINTYPE_TEXT, 0);
    child(dialog, V_WINTYPE_BUTTON, '*');

    /* a key is the answer */
    k = ch('d');
    CHECK_INT(vh_anykey_key(dialog, &k, 'd', &count, RTYPE, &answer), VH_ANYKEY_ANSWER);
    CHECK_INT(answer, 'd');
    CHECK_INT(next_queued(), -1);

    /* so is the key of a button, converted or not */
    k = ch('*');
    CHECK_INT(vh_anykey_key(dialog, &k, 0, &count, RTYPE, &answer), VH_ANYKEY_ANSWER);
    CHECK_INT(answer, '*');

    /* shift and function keys are nothing, though the text has "no key" */
    k = ks(VHK_LSHIFT, VHKMOD_LSHIFT, 0);
    CHECK_INT(vh_anykey_key(dialog, &k, 0, &count, RTYPE, &answer), VH_ANYKEY_NOTHING);

    k = ks(VHK_ESCAPE, 0, '\033');
    CHECK_INT(vh_anykey_key(dialog, &k, '\033', &count, RTYPE, &answer), VH_ANYKEY_ANSWER);
    CHECK_INT(answer, '\033');

    /* digits are a count */
    k = ch('2');
    CHECK_INT(vh_anykey_key(dialog, &k, '2', &count, RTYPE, &answer), VH_ANYKEY_COUNT);
    k = ch('0');
    CHECK_INT(vh_anykey_key(dialog, &k, '0', &count, RTYPE, &answer), VH_ANYKEY_COUNT);
    k = ch('7');
    CHECK_INT(vh_anykey_key(dialog, &k, '7', &count, RTYPE, &answer), VH_ANYKEY_COUNT);
    CHECK_INT(count, 207);

    k = ks(VHK_BACKSPACE, 0, '\b');
    CHECK_INT(vh_anykey_key(dialog, &k, '\b', &count, RTYPE, &answer), VH_ANYKEY_COUNT);
    CHECK_INT(count, 20);

    /* then a key: the game gets the count and the key, in order */
    k = ch('s');
    CHECK_INT(vh_anykey_key(dialog, &k, 's', &count, RTYPE, &answer), VH_ANYKEY_ANSWER);
    CHECK_INT(answer, '2');
    CHECK_INT(next_queued(), '0');
    CHECK_INT(next_queued(), 's');
    CHECK_INT(next_queued(), -1);

    /* the count does not grow without end */
    count = 123456;
    k = ch('9');
    CHECK_INT(vh_anykey_key(dialog, &k, '9', &count, RTYPE, &answer), VH_ANYKEY_COUNT);
    CHECK_INT(count, 123456);

    /* backspace on no count leaves none */
    count = 0;
    k = ks(VHK_BACKSPACE, 0, '\b');
    CHECK_INT(vh_anykey_key(dialog, &k, '\b', &count, RTYPE, &answer), VH_ANYKEY_COUNT);
    CHECK_INT(count, 0);

    done();
}


static void test_messagebox_keys(void)
{
    CHECK(vh_messagebox_key_closes(VHK_RETURN));
    CHECK(vh_messagebox_key_closes(VHK_KP_ENTER));
    CHECK(vh_messagebox_key_closes(VHK_ESCAPE));
    CHECK(vh_messagebox_key_closes(VHK_SPACE));
    CHECK(!vh_messagebox_key_closes('y'));
    CHECK(!vh_messagebox_key_closes(VHK_LSHIFT));
    CHECK(!vh_messagebox_key_closes(VHK_UP));
}


static void test_input_keys(void)
{
    char text[8] = "";
    vh_keysym k;

    k = ch('a');
    CHECK_INT(vh_input_key(text, sizeof text, &k, 1), VH_INPUT_CHANGED);
    k = ch('B');
    CHECK_INT(vh_input_key(text, sizeof text, &k, 1), VH_INPUT_CHANGED);
    k = ch(' ');
    CHECK_INT(vh_input_key(text, sizeof text, &k, 1), VH_INPUT_CHANGED);
    k = ks(VHK_KP5, 0, '5');
    CHECK_INT(vh_input_key(text, sizeof text, &k, 1), VH_INPUT_CHANGED);
    CHECK_STR(text, "aB 5");

    /* keys that type nothing */
    k = ks(VHK_LSHIFT, VHKMOD_LSHIFT, 0);
    CHECK_INT(vh_input_key(text, sizeof text, &k, 1), VH_INPUT_UNCHANGED);
    k = ks(VHK_UP, 0, 0);
    CHECK_INT(vh_input_key(text, sizeof text, &k, 1), VH_INPUT_UNCHANGED);
    k = ks(VHK_TAB, 0, '\t');
    CHECK_INT(vh_input_key(text, sizeof text, &k, 1), VH_INPUT_UNCHANGED);
    k = ks(VHK_OTHER, 0, 0xe9);
    CHECK_INT(vh_input_key(text, sizeof text, &k, 1), VH_INPUT_UNCHANGED);
    CHECK_STR(text, "aB 5");

    /* the field is full on the screen */
    k = ch('c');
    CHECK_INT(vh_input_key(text, sizeof text, &k, 0), VH_INPUT_UNCHANGED);
    CHECK_STR(text, "aB 5");

    k = ks(VHK_BACKSPACE, 0, '\b');
    CHECK_INT(vh_input_key(text, sizeof text, &k, 1), VH_INPUT_CHANGED);
    CHECK_STR(text, "aB ");

    /* the buffer is full: seven characters and the end */
    k = ch('x');
    while (vh_input_key(text, sizeof text, &k, 1) == VH_INPUT_CHANGED)
        ;
    CHECK_STR(text, "aB xxxx");

    k = ks(VHK_RETURN, 0, '\r');
    CHECK_INT(vh_input_key(text, sizeof text, &k, 1), VH_INPUT_DONE);
    k = ks(VHK_KP_ENTER, 0, 0);
    CHECK_INT(vh_input_key(text, sizeof text, &k, 1), VH_INPUT_DONE);
    k = ks(VHK_ESCAPE, 0, '\033');
    CHECK_INT(vh_input_key(text, sizeof text, &k, 1), VH_INPUT_CANCEL);
    CHECK_STR(text, "aB xxxx");

    /* backspace on nothing */
    text[0] = '\0';
    k = ks(VHK_BACKSPACE, 0, '\b');
    CHECK_INT(vh_input_key(text, sizeof text, &k, 1), VH_INPUT_UNCHANGED);
}


static void test_dropdown_keys(void)
{
    struct window *menu = fresh();
    struct window *apply = child(menu, V_WINTYPE_BUTTON, 'a');
    struct window *puton = child(menu, V_WINTYPE_BUTTON, 'P');
    vh_keysym k;
    int id;

    apply->menu_id = 11;
    puton->menu_id = 22;
    /* an entry without a key */
    child(menu, V_WINTYPE_BUTTON, 0)->menu_id = 33;

    k = ch('a');
    CHECK_INT(vh_dropdown_key(menu, &k, &id), VH_DROPDOWN_PICK);
    CHECK_INT(id, 11);

    /* a capital: shift goes down first, and must not close the dropdown */
    k = ks(VHK_LSHIFT, VHKMOD_LSHIFT, 0);
    CHECK_INT(vh_dropdown_key(menu, &k, &id), VH_DROPDOWN_IGNORE);
    k = ks('p', VHKMOD_LSHIFT, 'P');
    CHECK_INT(vh_dropdown_key(menu, &k, &id), VH_DROPDOWN_PICK);
    CHECK_INT(id, 22);

    k = ks(VHK_RCTRL, VHKMOD_RCTRL, 0);
    CHECK_INT(vh_dropdown_key(menu, &k, &id), VH_DROPDOWN_IGNORE);

    /* other keys close it, and so do keys that type nothing */
    k = ch('p');
    CHECK_INT(vh_dropdown_key(menu, &k, &id), VH_DROPDOWN_CANCEL);
    CHECK_INT(id, 0);
    k = ks(VHK_ESCAPE, 0, '\033');
    CHECK_INT(vh_dropdown_key(menu, &k, &id), VH_DROPDOWN_CANCEL);
    k = ks(VHK_F1, 0, 0);
    CHECK_INT(vh_dropdown_key(menu, &k, &id), VH_DROPDOWN_CANCEL);

    done();
}


/************************************************************
 * menus
 ************************************************************/

static int menu_key(struct window *menu, vh_keysym k, int *key)
{
    return vh_menu_key(menu, &k, key);
}

static void test_menu_keys(void)
{
    struct window *menu = fresh();
    int key;

    menu->select_how = 2;
    child(menu, V_WINTYPE_OPTION, 'a');
    child(menu, V_WINTYPE_OPTION, 'b');

    CHECK_INT(menu_key(menu, ks(VHK_RETURN, 0, '\r'), &key), VH_MENU_ACCEPT);
    CHECK_INT(menu_key(menu, ks(VHK_KP_ENTER, 0, 0), &key), VH_MENU_ACCEPT);
    CHECK_INT(menu_key(menu, ks(VHK_ESCAPE, 0, '\033'), &key), VH_MENU_CLOSE);
    CHECK_INT(menu_key(menu, ks(VHK_SPACE, 0, ' '), &key), VH_MENU_CLOSE);

    CHECK_INT(menu_key(menu, ks(VHK_UP, 0, 0), &key), VH_MENU_LINE_UP);
    CHECK_INT(menu_key(menu, ks(VHK_KP8, 0, '8'), &key), VH_MENU_LINE_UP);
    CHECK_INT(menu_key(menu, ks(VHK_DOWN, 0, 0), &key), VH_MENU_LINE_DOWN);
    CHECK_INT(menu_key(menu, ks(VHK_KP2, 0, '2'), &key), VH_MENU_LINE_DOWN);
    CHECK_INT(menu_key(menu, ks(VHK_PAGEUP, 0, 0), &key), VH_MENU_PAGE_UP);
    CHECK_INT(menu_key(menu, ks(VHK_PAGEDOWN, 0, 0), &key), VH_MENU_PAGE_DOWN);
    CHECK_INT(menu_key(menu, ks(VHK_HOME, 0, 0), &key), VH_MENU_FIRST_PAGE);
    CHECK_INT(menu_key(menu, ks(VHK_END, 0, 0), &key), VH_MENU_LAST_PAGE);

    /* the same as characters */
    CHECK_INT(menu_key(menu, ch('<'), &key), VH_MENU_PAGE_UP);
    CHECK_INT(menu_key(menu, ch('>'), &key), VH_MENU_PAGE_DOWN);
    CHECK_INT(menu_key(menu, ch('^'), &key), VH_MENU_FIRST_PAGE);
    CHECK_INT(menu_key(menu, ch('|'), &key), VH_MENU_LAST_PAGE);

    CHECK_INT(menu_key(menu, ch('.'), &key), VH_MENU_SELECT_ALL);
    CHECK_INT(menu_key(menu, ch('-'), &key), VH_MENU_UNSELECT_ALL);
    CHECK_INT(menu_key(menu, ch('@'), &key), VH_MENU_INVERT_ALL);
    CHECK_INT(menu_key(menu, ch(','), &key), VH_MENU_SELECT_PAGE);
    CHECK_INT(menu_key(menu, ch('\\'), &key), VH_MENU_UNSELECT_PAGE);
    CHECK_INT(menu_key(menu, ch('~'), &key), VH_MENU_INVERT_PAGE);
    CHECK_INT(menu_key(menu, ch(':'), &key), VH_MENU_SEARCH);

    CHECK_INT(menu_key(menu, ks(VHK_BACKSPACE, 0, '\b'), &key), VH_MENU_COUNT_BACKSPACE);
    CHECK_INT(menu_key(menu, ch('7'), &key), VH_MENU_DIGIT);
    CHECK_INT(key, '7');
    CHECK_INT(menu_key(menu, ks(VHK_KP5, 0, '5'), &key), VH_MENU_DIGIT);
    CHECK_INT(key, '5');

    CHECK_INT(menu_key(menu, ch('b'), &key), VH_MENU_PICK);
    CHECK_INT(key, 'b');

    /* keys that are nothing here */
    CHECK_INT(menu_key(menu, ch('z'), &key), VH_MENU_NOTHING);
    CHECK_INT(menu_key(menu, ch('B'), &key), VH_MENU_NOTHING);
    CHECK_INT(menu_key(menu, ks(VHK_LSHIFT, VHKMOD_LSHIFT, 0), &key), VH_MENU_NOTHING);
    CHECK_INT(menu_key(menu, ks(VHK_F1, 0, 0), &key), VH_MENU_NOTHING);
    CHECK_INT(menu_key(menu, ks(VHK_LEFT, 0, 0), &key), VH_MENU_NOTHING);
    /* "?" where no entry has a long text */
    CHECK_INT(menu_key(menu, ch('?'), &key), VH_MENU_NOTHING);

    done();
}


/* a key that picks an entry of the menu is not a menu command */
static void test_menu_entry_keys_win(void)
{
    struct window *menu = fresh();
    struct window *look;
    int key;

    menu->select_how = 2;
    look = child(menu, V_WINTYPE_OPTION, ':');
    child(menu, V_WINTYPE_OPTION, '-');
    child(menu, V_WINTYPE_OPTION, '?');
    look->alt_caption = "look inside";

    CHECK_INT(menu_key(menu, ch(':'), &key), VH_MENU_PICK);
    CHECK_INT(key, ':');
    CHECK_INT(menu_key(menu, ch('-'), &key), VH_MENU_PICK);
    CHECK_INT(menu_key(menu, ch('?'), &key), VH_MENU_PICK);
    /* the others are still commands */
    CHECK_INT(menu_key(menu, ch('.'), &key), VH_MENU_SELECT_ALL);

    /* without an entry on "?", it swaps the texts */
    menu->last_child->accelerator = 'x';
    CHECK_INT(menu_key(menu, ch('?'), &key), VH_MENU_DETAILS);

    /* but a digit is a count even if an entry has it for a key */
    menu->last_child->accelerator = '3';
    CHECK_INT(menu_key(menu, ch('3'), &key), VH_MENU_DIGIT);

    look->alt_caption = NULL;
    done();
}


/* where one is picked, there is nothing to select all of */
static void test_menu_pick_one_has_no_select_all(void)
{
    struct window *menu = fresh();
    int key;

    menu->select_how = VH_PICK_ONE;
    child(menu, V_WINTYPE_OPTION, 'a');

    CHECK_INT(menu_key(menu, ch('.'), &key), VH_MENU_NOTHING);
    CHECK_INT(menu_key(menu, ch('-'), &key), VH_MENU_NOTHING);
    CHECK_INT(menu_key(menu, ch('@'), &key), VH_MENU_NOTHING);
    CHECK_INT(menu_key(menu, ch(','), &key), VH_MENU_NOTHING);
    CHECK_INT(menu_key(menu, ch('\\'), &key), VH_MENU_NOTHING);
    CHECK_INT(menu_key(menu, ch('~'), &key), VH_MENU_NOTHING);
    /* the rest works as ever */
    CHECK_INT(menu_key(menu, ch(':'), &key), VH_MENU_SEARCH);
    CHECK_INT(menu_key(menu, ch('>'), &key), VH_MENU_PAGE_DOWN);
    CHECK_INT(menu_key(menu, ch('a'), &key), VH_MENU_PICK);

    CHECK_INT(vh_select_many(menu, V_WINTYPE_OPTION, VH_MENU_SELECT_ALL), 0);
    CHECK_INT(menu->first_child->selected, 0);

    done();
}


static void test_select_option(void)
{
    struct window *menu = fresh();
    struct window *a = child(menu, V_WINTYPE_OPTION, 'a');
    struct window *b = child(menu, V_WINTYPE_OPTION, 'b');

    /* any number: an entry changes sides */
    menu->select_how = 2;
    vh_select_option(menu, a, -1);
    vh_select_option(menu, b, 3);
    CHECK_INT(a->selected, 1);
    CHECK_INT(a->pd.count, -1);
    CHECK_INT(b->selected, 1);
    CHECK_INT(b->pd.count, 3);
    vh_select_option(menu, a, -1);
    CHECK_INT(a->selected, 0);
    CHECK_INT(b->selected, 1);

    /* one: the others are let go */
    menu->select_how = VH_PICK_ONE;
    vh_select_option(menu, a, 5);
    CHECK_INT(a->selected, 1);
    CHECK_INT(a->pd.count, 5);
    CHECK_INT(b->selected, 0);
    CHECK_INT(b->pd.count, -1);
    /* and picking it again does not let it go */
    vh_select_option(menu, a, -1);
    CHECK_INT(a->selected, 1);

    done();
}


static void test_select_many(void)
{
    struct window *menu = fresh();
    struct window *a = child(menu, V_WINTYPE_OPTION, 'a');
    struct window *text = child(menu, V_WINTYPE_TEXT, 0);
    struct window *b = child(menu, V_WINTYPE_OPTION, 'b');
    struct window *c = child(menu, V_WINTYPE_OPTION, 'c');

    menu->select_how = 2;
    c->visible = 0;     /* on another page */
    a->pd.count = 4;

    CHECK_INT(vh_select_many(menu, V_WINTYPE_OPTION, VH_MENU_SELECT_ALL), 1);
    CHECK_INT(a->selected, 1);
    CHECK_INT(a->pd.count, -1);
    CHECK_INT(b->selected, 1);
    CHECK_INT(c->selected, 1);
    /* only entries: a line of text is not selected */
    CHECK_INT(text->selected, 0);

    vh_select_many(menu, V_WINTYPE_OPTION, VH_MENU_UNSELECT_PAGE);
    CHECK_INT(a->selected, 0);
    CHECK_INT(b->selected, 0);
    CHECK_INT(c->selected, 1);

    vh_select_many(menu, V_WINTYPE_OPTION, VH_MENU_INVERT_ALL);
    CHECK_INT(a->selected, 1);
    CHECK_INT(b->selected, 1);
    CHECK_INT(c->selected, 0);

    vh_select_many(menu, V_WINTYPE_OPTION, VH_MENU_INVERT_PAGE);
    CHECK_INT(a->selected, 0);
    CHECK_INT(b->selected, 0);
    CHECK_INT(c->selected, 0);

    vh_select_many(menu, V_WINTYPE_OPTION, VH_MENU_SELECT_PAGE);
    CHECK_INT(a->selected, 1);
    CHECK_INT(b->selected, 1);
    CHECK_INT(c->selected, 0);

    vh_select_many(menu, V_WINTYPE_OPTION, VH_MENU_UNSELECT_ALL);
    CHECK_INT(a->selected, 0);
    CHECK_INT(b->selected, 0);

    /* not a selection command */
    CHECK_INT(vh_select_many(menu, V_WINTYPE_OPTION, VH_MENU_SEARCH), 0);
    CHECK_INT(a->selected, 0);

    done();
}


static void test_long_texts(void)
{
    struct window *menu = fresh();
    struct window *a = child(menu, V_WINTYPE_OPTION, 'a');
    struct window *b = child(menu, V_WINTYPE_OPTION, 'b');
    char shorta[] = "Item", longa[] = "an item of the inventory", onlyb[] = "Quit";

    a->caption = shorta;
    b->caption = onlyb;
    CHECK_INT(vh_menu_has_long_texts(menu), 0);

    a->alt_caption = longa;
    CHECK_INT(vh_menu_has_long_texts(menu), 1);

    vh_menu_swap_texts(menu);
    CHECK_STR(a->caption, "an item of the inventory");
    CHECK_STR(a->alt_caption, "Item");
    CHECK_STR(b->caption, "Quit");
    CHECK_INT(menu->long_texts, 1);

    vh_menu_swap_texts(menu);
    CHECK_STR(a->caption, "Item");
    CHECK_INT(menu->long_texts, 0);

    a->caption = a->alt_caption = b->caption = NULL;
    done();
}


static void test_find_caption(void)
{
    struct window *menu = fresh();
    struct window *title = child(menu, V_WINTYPE_TEXT, 0);
    struct window *a = child(menu, V_WINTYPE_OPTION, 'a');
    struct window *b = child(menu, V_WINTYPE_OPTION, 'b');
    char t[] = "Pick a sword", ca[] = "long sword", cb[] = "short sword";

    child(menu, V_WINTYPE_SCROLLBAR, 0);
    title->caption = t;
    a->caption = ca;
    b->caption = cb;
    a->scrollable = b->scrollable = 1;

    /* the title does not scroll: a menu's search passes it by */
    CHECK_PTR(vh_find_caption(menu, "sword", 1), a);
    CHECK_PTR(vh_find_caption(menu, "sword", 0), title);
    CHECK_PTR(vh_find_caption(menu, "short", 1), b);
    CHECK_PTR(vh_find_caption(menu, "axe", 1), NULL);
    /* nothing typed finds the first */
    CHECK_PTR(vh_find_caption(menu, "", 1), a);

    title->caption = a->caption = b->caption = NULL;
    done();
}


/* "What are you looking for?": Enter searches, Escape does not, whatever
 * had been typed by then */
static void test_menu_search(void)
{
    struct window *menu = fresh();
    struct window *title = child(menu, V_WINTYPE_TEXT, 0);
    struct window *a = child(menu, V_WINTYPE_OPTION, 'a');
    struct window *b = child(menu, V_WINTYPE_OPTION, 'b');
    struct window *found;
    char t[] = "Pick a sword", ca[] = "long sword", cb[] = "short sword";

    title->caption = t;
    a->caption = ca;
    b->caption = cb;
    a->scrollable = b->scrollable = 1;

    found = title;
    CHECK_INT(vh_menu_search(menu, 1, "short", 1, &found), 1);
    CHECK_PTR(found, b);

    /* searched, and nothing of the kind is there */
    found = title;
    CHECK_INT(vh_menu_search(menu, 1, "axe", 1, &found), 1);
    CHECK_PTR(found, NULL);

    /* a list of items has no title that the search passes by */
    CHECK_INT(vh_menu_search(menu, 1, "sword", 0, &found), 1);
    CHECK_PTR(found, title);

    /* dismissed with something typed */
    found = title;
    CHECK_INT(vh_menu_search(menu, 0, "short", 1, &found), 0);
    CHECK_PTR(found, NULL);
    /* and with nothing typed, which would find the first entry */
    found = title;
    CHECK_INT(vh_menu_search(menu, 0, "", 1, &found), 0);
    CHECK_PTR(found, NULL);

    title->caption = a->caption = b->caption = NULL;
    done();
}


/* a track from 100 to 300 with an indicator of 20: it moves over 180 */
static void test_scrollbar_click(void)
{
    int pos;

    CHECK_INT(vh_scrollbar_click(100, 100, 300, 20, 0, &pos), VH_SCROLLBAR_UP);
    CHECK_INT(vh_scrollbar_click(90, 100, 300, 20, 4096, &pos), VH_SCROLLBAR_UP);
    CHECK_INT(pos, 4096);
    CHECK_INT(vh_scrollbar_click(300, 100, 300, 20, 0, &pos), VH_SCROLLBAR_DOWN);
    CHECK_INT(vh_scrollbar_click(310, 100, 300, 20, 0, &pos), VH_SCROLLBAR_DOWN);

    /* the indicator is at the middle: from 190 to 210 */
    CHECK_INT(vh_scrollbar_click(200, 100, 300, 20, 4096, &pos), VH_SCROLLBAR_INDICATOR);
    CHECK_INT(pos, 4096);

    /* above it: the indicator's top goes to the click */
    CHECK_INT(vh_scrollbar_click(145, 100, 300, 20, 4096, &pos), VH_SCROLLBAR_JUMP);
    CHECK_INT(pos, 2048);

    /* below it: its bottom does */
    CHECK_INT(vh_scrollbar_click(255, 100, 300, 20, 4096, &pos), VH_SCROLLBAR_JUMP);
    CHECK_INT(pos, 6144);
    CHECK_INT(vh_scrollbar_click(299, 100, 300, 20, 0, &pos), VH_SCROLLBAR_JUMP);
    CHECK(pos > 8000 && pos <= VH_SCROLLPOS_MAX);

    /* a bar with no room for its indicator to move */
    CHECK_INT(vh_scrollbar_click(110, 100, 120, 20, 0, &pos), VH_SCROLLBAR_INDICATOR);
    CHECK_INT(pos, 0);
}


/* A menu of a title and ten lines of 20, the first at 50, in a view of
 * 100: five lines show, and with the line of space at the end the list is
 * 220 tall, so it scrolls over 120. */
#define OFFSET 50
#define LINE 20
#define VIEW 100
#define NLINES 10

static struct window *lines[NLINES];
static struct window *bar;

static struct window * scroll_menu(void)
{
    struct window *menu = fresh();
    int i;

    child(menu, V_WINTYPE_TEXT, 0);     /* the title */
    for (i = 0; i < NLINES; i++)
    {
        lines[i] = child(menu, V_WINTYPE_OPTION, 'a' + i);
        lines[i]->scrollable = 1;
        lines[i]->y = OFFSET + i * LINE;
        lines[i]->h = LINE;
    }
    bar = child(menu, V_WINTYPE_SCROLLBAR, 0);
    bar->h = VIEW;

    return menu;
}

/* what drawing the menu does: show the lines from this one on */
static void show_from(int first)
{
    int i;

    for (i = 0; i < NLINES; i++)
        lines[i]->visible = (i >= first && i < first + VIEW / LINE);
}

/* the scroll position that puts this line at the top */
static int pos_of(int line)
{
    return line * LINE * 8192.0 / (NLINES * LINE + LINE - VIEW);
}

static void test_menu_scroll_lines(void)
{
    struct window *menu = scroll_menu();

    show_from(0);
    CHECK_INT(vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_LINE_REL, 1), 1);
    CHECK_INT(bar->pd.scrollpos, pos_of(1));

    /* at the top, one line back stays at the top */
    CHECK_INT(vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_LINE_REL, -1), 1);
    CHECK_INT(bar->pd.scrollpos, 0);

    show_from(3);
    vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_LINE_REL, -1);
    CHECK_INT(bar->pd.scrollpos, pos_of(2));
    vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_LINE_REL, 1);
    CHECK_INT(bar->pd.scrollpos, pos_of(4));

    /* at the end, one line on stays at the end */
    show_from(6);
    vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_LINE_REL, 1);
    CHECK_INT(bar->pd.scrollpos, pos_of(6));
    CHECK_INT(bar->pd.scrollpos, 8192);

    done();
}

static void test_menu_scroll_pages(void)
{
    struct window *menu = scroll_menu();

    /* a page on: the line after the last one that shows comes to the top */
    show_from(0);
    CHECK_INT(vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_PAGE_REL, 1), 1);
    CHECK_INT(bar->pd.scrollpos, pos_of(5));

    /* and no further than the end */
    show_from(5);
    vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_PAGE_REL, 1);
    CHECK_INT(bar->pd.scrollpos, pos_of(6));

    /* a page back from there, and from near the top */
    show_from(6);
    vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_PAGE_REL, -1);
    CHECK_INT(bar->pd.scrollpos, pos_of(1));
    show_from(2);
    vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_PAGE_REL, -1);
    CHECK_INT(bar->pd.scrollpos, 0);

    /* the first page and the last */
    vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_PAGE_ABS, 9999);
    CHECK_INT(bar->pd.scrollpos, pos_of(6));
    vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_PAGE_ABS, 0);
    CHECK_INT(bar->pd.scrollpos, 0);
    vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_PAGE_ABS, 1);
    CHECK_INT(bar->pd.scrollpos, pos_of(5));

    done();
}

static void test_menu_scroll_to_entry(void)
{
    struct window *menu = scroll_menu();

    /* an entry that was found or picked comes to the top ... */
    show_from(0);
    CHECK_INT(vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_PIXEL_ABS, lines[4]->y), 1);
    CHECK_INT(bar->pd.scrollpos, pos_of(4));
    vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_PIXEL_ABS, lines[0]->y);
    CHECK_INT(bar->pd.scrollpos, 0);

    /* ... or as near to it as the end of the list allows */
    vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_PIXEL_ABS, lines[9]->y);
    CHECK_INT(bar->pd.scrollpos, pos_of(6));

    done();
}

/* menus that have nothing to scroll are left alone */
static void test_menu_scroll_nothing_to_scroll(void)
{
    struct window *menu = scroll_menu();
    int type;

    /* no scrollbar */
    vh_wintree_unlink(bar);
    show_from(0);
    for (type = V_SCROLL_LINE_REL; type <= V_SCROLL_PIXEL_ABS; type++)
        CHECK_INT(vh_menu_scroll(menu, OFFSET, LINE, type, 1), 0);
    free(bar);

    /* a scrollbar, but all of the list shows */
    bar = child(menu, V_WINTYPE_SCROLLBAR, 0);
    bar->h = 1000;
    bar->pd.scrollpos = 0;
    for (type = V_SCROLL_LINE_REL; type <= V_SCROLL_PIXEL_ABS; type++)
        CHECK_INT(vh_menu_scroll(menu, OFFSET, LINE, type, 1), 0);
    CHECK_INT(bar->pd.scrollpos, 0);

    /* nothing shows: there is no line to go on from */
    bar->h = VIEW;
    show_from(100);
    CHECK_INT(vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_LINE_REL, 1), 0);
    CHECK_INT(vh_menu_scroll(menu, OFFSET, LINE, V_SCROLL_PAGE_REL, -1), 0);

    done();
}


/************************************************************
 * lists of items
 ************************************************************/

#define NITEMS 7

static struct window *items[NITEMS];
static struct window *prevbtn, *nextbtn;

/* a list of a heading and six items, three rows to a column, so three
 * columns, of which two show; the buttons come first, as nothing says the
 * rows do */
static struct window * item_list(void)
{
    struct window *list = fresh();
    int i;

    prevbtn = child(list, V_WINTYPE_BUTTON, 0);
    prevbtn->menu_id = V_INV_PREVPAGE;
    nextbtn = child(list, V_WINTYPE_BUTTON, 0);
    nextbtn->menu_id = V_INV_NEXTPAGE;

    items[0] = child(list, V_WINTYPE_OBJITEMHEADER, 0);
    for (i = 1; i < NITEMS; i++)
        items[i] = child(list, V_WINTYPE_OBJITEM, 'a' + i - 1);

    list->select_how = 2;
    list->pd.ow_vrows = 3;
    list->pd.ow_vcols = 2;
    list->pd.ow_ncols = 3;

    return list;
}

static void test_objwin_scroll(void)
{
    struct window *list = item_list();

    vh_objwin_scroll(list, 0, 10, 40);
    CHECK_INT(list->pd.ow_firstcol, 0);
    CHECK_INT(items[0]->x, 10);
    CHECK_INT(items[0]->y, 40);
    CHECK_INT(items[2]->x, 10);
    CHECK_INT(items[2]->y, 40 + 2 * V_LISTITEM_HEIGHT);
    CHECK_INT(items[3]->x, 10 + V_LISTITEM_WIDTH + 4);
    CHECK_INT(items[3]->y, 40);
    CHECK_INT(items[5]->visible, 1);
    CHECK_INT(items[6]->visible, 0);
    CHECK_INT(prevbtn->visible, 0);
    CHECK_INT(nextbtn->visible, 1);

    vh_objwin_scroll(list, 1, 10, 40);
    CHECK_INT(list->pd.ow_firstcol, 1);
    CHECK_INT(items[0]->visible, 0);
    CHECK_INT(items[3]->visible, 1);
    CHECK_INT(items[3]->x, 10);
    CHECK_INT(items[6]->visible, 1);
    CHECK_INT(items[6]->x, 10 + V_LISTITEM_WIDTH + 4);
    CHECK_INT(items[6]->y, 40);
    CHECK_INT(prevbtn->visible, 1);
    CHECK_INT(nextbtn->visible, 0);

    /* no further than the last column, nor before the first */
    vh_objwin_scroll(list, 999999, 10, 40);
    CHECK_INT(list->pd.ow_firstcol, 1);
    vh_objwin_scroll(list, -1, 10, 40);
    CHECK_INT(list->pd.ow_firstcol, 0);
    CHECK_INT(items[0]->visible, 1);

    done();
}

static void test_objwin_column(void)
{
    struct window *list = item_list();

    /* the buttons before the rows do not count */
    CHECK_INT(vh_objwin_column(list, items[0]), 0);
    CHECK_INT(vh_objwin_column(list, items[2]), 0);
    CHECK_INT(vh_objwin_column(list, items[3]), 1);
    CHECK_INT(vh_objwin_column(list, items[5]), 1);
    CHECK_INT(vh_objwin_column(list, items[6]), 2);
    CHECK_INT(vh_objwin_column(list, prevbtn), 0);
    CHECK_INT(vh_objwin_column(list, root), 0);

    done();
}

static void test_objwin_toggled(void)
{
    struct window *list = item_list();

    vh_objwin_set_toggled(list, items[2]);
    CHECK_PTR(list->pd.ow_lasttoggled, items[2]);
    CHECK_INT(items[2]->last_toggled, 1);

    vh_objwin_set_toggled(list, items[4]);
    CHECK_PTR(list->pd.ow_lasttoggled, items[4]);
    CHECK_INT(items[2]->last_toggled, 0);
    CHECK_INT(items[4]->last_toggled, 1);

    /* a search that finds nothing */
    vh_objwin_set_toggled(list, NULL);
    CHECK_PTR(list->pd.ow_lasttoggled, NULL);
    CHECK_INT(items[4]->last_toggled, 0);

    done();
}

static void test_objwin_select_range(void)
{
    struct window *list = item_list();
    int i;

    /* down the list: from the one toggled last to the one clicked */
    vh_objwin_set_toggled(list, items[2]);
    vh_objwin_select_range(list, items[4]);
    CHECK_INT(items[1]->selected, 0);
    CHECK_INT(items[2]->selected, 1);
    CHECK_INT(items[3]->selected, 1);
    CHECK_INT(items[4]->selected, 1);
    CHECK_INT(items[5]->selected, 0);
    CHECK_INT(items[3]->pd.count, -1);

    /* and up it */
    for (i = 0; i < NITEMS; i++)
        items[i]->selected = 0;
    vh_objwin_set_toggled(list, items[6]);
    vh_objwin_select_range(list, items[5]);
    CHECK_INT(items[4]->selected, 0);
    CHECK_INT(items[5]->selected, 1);
    CHECK_INT(items[6]->selected, 1);

    /* a heading in between is not an item */
    for (i = 0; i < NITEMS; i++)
        items[i]->selected = 0;
    items[3]->v_type = V_WINTYPE_OBJITEMHEADER;
    vh_objwin_set_toggled(list, items[2]);
    vh_objwin_select_range(list, items[4]);
    CHECK_INT(items[2]->selected, 1);
    CHECK_INT(items[3]->selected, 0);
    CHECK_INT(items[4]->selected, 1);
    items[3]->v_type = V_WINTYPE_OBJITEM;

    /* the same row twice is that row, not the rest of the list */
    for (i = 0; i < NITEMS; i++)
        items[i]->selected = 0;
    vh_objwin_set_toggled(list, items[2]);
    vh_objwin_select_range(list, items[2]);
    CHECK_INT(items[2]->selected, 1);
    CHECK_INT(items[3]->selected, 0);
    CHECK_INT(items[6]->selected, 0);

    /* nothing toggled yet: nothing to select from */
    for (i = 0; i < NITEMS; i++)
        items[i]->selected = 0;
    vh_objwin_set_toggled(list, NULL);
    vh_objwin_select_range(list, items[4]);
    CHECK_INT(items[4]->selected, 0);

    done();
}

static void test_objwin_count(void)
{
    struct window *list = item_list();

    /* no item toggled: there is nothing to count */
    CHECK_INT(vh_objwin_count_digit(list, '5'), 0);
    vh_objwin_count_backspace(list);

    vh_objwin_set_toggled(list, items[1]);
    CHECK_INT(items[1]->pd.count, -1);
    CHECK_INT(vh_objwin_count_digit(list, '1'), 1);
    CHECK_INT(items[1]->pd.count, 1);
    CHECK_INT(vh_objwin_count_digit(list, '2'), 1);
    CHECK_INT(items[1]->pd.count, 12);
    vh_objwin_count_backspace(list);
    CHECK_INT(items[1]->pd.count, 1);

    CHECK_INT(vh_objwin_count_digit(list, 'x'), 0);
    CHECK_INT(items[1]->pd.count, 1);

    /* long enough */
    items[1]->pd.count = 1000000;
    CHECK_INT(vh_objwin_count_digit(list, '9'), 0);
    CHECK_INT(items[1]->pd.count, 1000000);

    done();
}

static int objwin_key(struct window *list, vh_keysym k, int *key)
{
    return vh_objwin_key(list, &k, key);
}

static void test_objwin_keys(void)
{
    struct window *list = item_list();
    int key;

    CHECK_INT(objwin_key(list, ks(VHK_RETURN, 0, '\r'), &key), VH_MENU_ACCEPT);
    CHECK_INT(objwin_key(list, ks(VHK_ESCAPE, 0, '\033'), &key), VH_MENU_CLOSE);
    CHECK_INT(objwin_key(list, ks(VHK_SPACE, 0, ' '), &key), VH_MENU_CLOSE);

    /* the list goes sideways: every key that scrolls moves a column */
    CHECK_INT(objwin_key(list, ks(VHK_RIGHT, 0, 0), &key), VH_MENU_LINE_DOWN);
    CHECK_INT(objwin_key(list, ks(VHK_DOWN, 0, 0), &key), VH_MENU_LINE_DOWN);
    CHECK_INT(objwin_key(list, ks(VHK_KP2, 0, '2'), &key), VH_MENU_LINE_DOWN);
    CHECK_INT(objwin_key(list, ks(VHK_PAGEDOWN, 0, 0), &key), VH_MENU_LINE_DOWN);
    CHECK_INT(objwin_key(list, ks(VHK_LEFT, 0, 0), &key), VH_MENU_LINE_UP);
    CHECK_INT(objwin_key(list, ks(VHK_UP, 0, 0), &key), VH_MENU_LINE_UP);
    CHECK_INT(objwin_key(list, ks(VHK_KP8, 0, '8'), &key), VH_MENU_LINE_UP);
    CHECK_INT(objwin_key(list, ks(VHK_PAGEUP, 0, 0), &key), VH_MENU_LINE_UP);
    CHECK_INT(objwin_key(list, ks(VHK_HOME, 0, 0), &key), VH_MENU_FIRST_PAGE);
    CHECK_INT(objwin_key(list, ks(VHK_END, 0, 0), &key), VH_MENU_LAST_PAGE);
    CHECK_INT(objwin_key(list, ch('<'), &key), VH_MENU_PAGE_UP);
    CHECK_INT(objwin_key(list, ch('>'), &key), VH_MENU_PAGE_DOWN);

    CHECK_INT(objwin_key(list, ch('.'), &key), VH_MENU_SELECT_ALL);
    CHECK_INT(objwin_key(list, ch('~'), &key), VH_MENU_INVERT_PAGE);
    CHECK_INT(objwin_key(list, ch(':'), &key), VH_MENU_SEARCH);
    CHECK_INT(objwin_key(list, ks(VHK_BACKSPACE, 0, '\b'), &key), VH_MENU_COUNT_BACKSPACE);

    CHECK_INT(objwin_key(list, ch('c'), &key), VH_MENU_PICK);
    CHECK_INT(key, 'c');
    CHECK_INT(objwin_key(list, ch('z'), &key), VH_MENU_NOTHING);
    CHECK_INT(objwin_key(list, ks(VHK_LSHIFT, VHKMOD_LSHIFT, 0), &key), VH_MENU_NOTHING);
    /* the long texts are a thing of menus */
    CHECK_INT(objwin_key(list, ch('?'), &key), VH_MENU_NOTHING);

    /* a digit counts only once an item is toggled */
    CHECK_INT(objwin_key(list, ch('4'), &key), VH_MENU_NOTHING);
    vh_objwin_set_toggled(list, items[1]);
    CHECK_INT(objwin_key(list, ch('4'), &key), VH_MENU_DIGIT);
    CHECK_INT(key, '4');
    items[1]->pd.count = 1000000;
    CHECK_INT(objwin_key(list, ch('4'), &key), VH_MENU_NOTHING);

    done();
}

/* "-" is "bare hands" in the list of things to wield */
static void test_objwin_entry_keys_win(void)
{
    struct window *list = item_list();
    int key;

    list->select_how = VH_PICK_ONE;
    items[1]->accelerator = '-';
    items[2]->accelerator = '3';

    CHECK_INT(objwin_key(list, ch('-'), &key), VH_MENU_PICK);
    CHECK_INT(key, '-');
    /* nothing to select all of where one is picked */
    CHECK_INT(objwin_key(list, ch('.'), &key), VH_MENU_NOTHING);

    /* a digit that is an item's key picks it while nothing takes a count */
    CHECK_INT(objwin_key(list, ch('3'), &key), VH_MENU_PICK);
    vh_objwin_set_toggled(list, items[4]);
    CHECK_INT(objwin_key(list, ch('3'), &key), VH_MENU_DIGIT);

    done();
}


static int inventory_key(vh_keysym k)
{
    return vh_inventory_key(&k);
}

static void test_inventory_keys(void)
{
    /* keys that scroll or search */
    CHECK_INT(inventory_key(ks(VHK_RIGHT, 0, 0)), VH_INVENTORY_LIST);
    CHECK_INT(inventory_key(ks(VHK_LEFT, 0, 0)), VH_INVENTORY_LIST);
    CHECK_INT(inventory_key(ks(VHK_PAGEDOWN, 0, 0)), VH_INVENTORY_LIST);
    CHECK_INT(inventory_key(ks(VHK_HOME, 0, 0)), VH_INVENTORY_LIST);
    CHECK_INT(inventory_key(ks(VHK_KP8, 0, '8')), VH_INVENTORY_LIST);
    CHECK_INT(inventory_key(ch('>')), VH_INVENTORY_LIST);
    CHECK_INT(inventory_key(ch('<')), VH_INVENTORY_LIST);
    CHECK_INT(inventory_key(ch('^')), VH_INVENTORY_LIST);
    CHECK_INT(inventory_key(ch('|')), VH_INVENTORY_LIST);
    CHECK_INT(inventory_key(ch(':')), VH_INVENTORY_LIST);

    /* any other key that types something closes the list */
    CHECK_INT(inventory_key(ch('a')), VH_INVENTORY_CLOSE);
    CHECK_INT(inventory_key(ch(' ')), VH_INVENTORY_CLOSE);
    CHECK_INT(inventory_key(ks(VHK_ESCAPE, 0, '\033')), VH_INVENTORY_CLOSE);
    CHECK_INT(inventory_key(ks(VHK_RETURN, 0, '\r')), VH_INVENTORY_CLOSE);
    CHECK_INT(inventory_key(ch('.')), VH_INVENTORY_CLOSE);

    /* shift on its own does not */
    CHECK_INT(inventory_key(ks(VHK_LSHIFT, VHKMOD_LSHIFT, 0)), VH_INVENTORY_NOTHING);
    CHECK_INT(inventory_key(ks(VHK_F1, 0, 0)), VH_INVENTORY_NOTHING);
}


/* is this action among the ones offered? */
static int offers(const vh_invitem *item, int action)
{
    int actions[V_INVACTION_COUNT];
    int i, n = vh_invactions(item, actions);

    for (i = 0; i < n; i++)
        if (actions[i] == action)
            return 1;
    return 0;
}

static void test_invactions(void)
{
    vh_invitem item;
    int actions[V_INVACTION_COUNT];
    int n;

    /* an apple, known */
    memset(&item, 0, sizeof item);
    item.name_known = 1;
    n = vh_invactions(&item, actions);
    CHECK_INT(n, 7);
    CHECK_INT(actions[0], V_INVACTION_APPLY);
    CHECK_INT(actions[1], V_INVACTION_EAT);
    CHECK_INT(actions[2], V_INVACTION_READ);
    CHECK_INT(actions[3], V_INVACTION_WEAR);
    CHECK_INT(actions[4], V_INVACTION_PUT_ON);
    CHECK_INT(actions[5], V_INVACTION_WIELD);
    CHECK_INT(actions[6], V_INVACTION_DROP);

    /* a potion nobody knows */
    memset(&item, 0, sizeof item);
    item.is_potion = 1;
    CHECK(offers(&item, V_INVACTION_DRINK));
    CHECK(offers(&item, V_INVACTION_NAME));
    CHECK(!offers(&item, V_INVACTION_ZAP));
    CHECK(!offers(&item, V_INVACTION_REMOVE));

    /* a wand is zapped, not worn */
    memset(&item, 0, sizeof item);
    item.is_wand = 1;
    item.name_known = 1;
    CHECK(offers(&item, V_INVACTION_ZAP));
    CHECK(!offers(&item, V_INVACTION_WEAR));
    CHECK(!offers(&item, V_INVACTION_PUT_ON));
    CHECK(!offers(&item, V_INVACTION_NAME));

    /* rings and amulets are put on, armour is worn */
    memset(&item, 0, sizeof item);
    item.is_ring = 1;
    CHECK(offers(&item, V_INVACTION_PUT_ON));
    CHECK(!offers(&item, V_INVACTION_WEAR));
    item.is_ring = 0;
    item.is_amulet = 1;
    CHECK(offers(&item, V_INVACTION_PUT_ON));
    CHECK(!offers(&item, V_INVACTION_WEAR));
    item.is_amulet = 0;
    item.is_armor = 1;
    CHECK(offers(&item, V_INVACTION_WEAR));
    CHECK(!offers(&item, V_INVACTION_PUT_ON));

    /* what is worn can be removed, and not dropped, eaten or worn again */
    item.worn = 1;
    CHECK(offers(&item, V_INVACTION_REMOVE));
    CHECK(!offers(&item, V_INVACTION_DROP));
    CHECK(!offers(&item, V_INVACTION_EAT));
    CHECK(!offers(&item, V_INVACTION_WEAR));
    CHECK(offers(&item, V_INVACTION_APPLY));
    CHECK(offers(&item, V_INVACTION_WIELD));

    /* the most there can be fits */
    memset(&item, 0, sizeof item);
    item.is_potion = item.is_wand = 1;
    CHECK(vh_invactions(&item, actions) < V_INVACTION_COUNT);
}

static void test_invaction_labels_and_keys(void)
{
    int action;

    /* every action has a label, and the labels differ */
    for (action = V_INVACTION_APPLY; action < V_INVACTION_COUNT; action++)
    {
        CHECK(vh_invaction_label(action) != NULL);
        if (action > V_INVACTION_APPLY && vh_invaction_label(action))
            CHECK(strcmp(vh_invaction_label(action), vh_invaction_label(action - 1)) != 0);
    }
    CHECK_PTR(vh_invaction_label(0), NULL);
    CHECK_PTR(vh_invaction_label(V_INVACTION_COUNT), NULL);

    CHECK_INT(vh_invaction_key(V_INVACTION_APPLY), 'a');
    CHECK_INT(vh_invaction_key(V_INVACTION_DRINK), 'q');
    CHECK_INT(vh_invaction_key(V_INVACTION_EAT), 'e');
    CHECK_INT(vh_invaction_key(V_INVACTION_READ), 'r');
    CHECK_INT(vh_invaction_key(V_INVACTION_ZAP), 'z');
    CHECK_INT(vh_invaction_key(V_INVACTION_WEAR), 'W');
    CHECK_INT(vh_invaction_key(V_INVACTION_PUT_ON), 'P');
    CHECK_INT(vh_invaction_key(V_INVACTION_WIELD), 'w');
    CHECK_INT(vh_invaction_key(V_INVACTION_DROP), 'd');
    /* these two are not a single key */
    CHECK_INT(vh_invaction_key(V_INVACTION_REMOVE), 0);
    CHECK_INT(vh_invaction_key(V_INVACTION_NAME), 0);
}


int main(void)
{
    RUN(test_toolbar_buttons);
    RUN(test_level_keys);
    RUN(test_macro_play);
    RUN(test_edge_scroll);
    RUN(test_edge_hotspot_resize);
    RUN(test_parchment_to_map);
    RUN(test_minimap_to_map);
    RUN(test_choices_keys);
    RUN(test_direction_from_click);
    RUN(test_anykey);
    RUN(test_messagebox_keys);
    RUN(test_input_keys);
    RUN(test_dropdown_keys);
    RUN(test_menu_keys);
    RUN(test_menu_entry_keys_win);
    RUN(test_menu_pick_one_has_no_select_all);
    RUN(test_select_option);
    RUN(test_select_many);
    RUN(test_long_texts);
    RUN(test_find_caption);
    RUN(test_menu_search);
    RUN(test_scrollbar_click);
    RUN(test_menu_scroll_lines);
    RUN(test_menu_scroll_pages);
    RUN(test_menu_scroll_to_entry);
    RUN(test_menu_scroll_nothing_to_scroll);
    RUN(test_objwin_scroll);
    RUN(test_objwin_column);
    RUN(test_objwin_toggled);
    RUN(test_objwin_select_range);
    RUN(test_objwin_count);
    RUN(test_objwin_keys);
    RUN(test_objwin_entry_keys_win);
    RUN(test_inventory_keys);
    RUN(test_invactions);
    RUN(test_invaction_labels_and_keys);
    return vtest_done();
}
