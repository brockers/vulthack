/* Unit tests for vh_layout.c: where the parts of a menu, a dialog and a
 * context menu go.  Text has a made-up size here: 8 pixels a character and
 * 16 high in the small font, 12 and 24 in the large one. */

#include <stdlib.h>
#include <string.h>

#include "vtest.h"
#include "vh_layout.h"
#include "vh_util.h"

enum { F_SMALL, F_LARGE };

static struct window *root;
static vh_layout_env env;
static int created, destroyed;

static int fake_width(int font, const char *str)
{
    return str ? (int)strlen(str) * (font == F_LARGE ? 12 : 8) : 0;
}

static int fake_line(int font)
{
    return font == F_LARGE ? 24 : 16;
}

static int fake_height(int font, const char *str)
{
    return str ? fake_line(font) : 0;
}

static struct window *fake_create(struct window *parent, int wintype)
{
    struct window *win = vh_wintree_add(parent);

    win->v_type = wintype;
    win->visible = 1;
    created++;
    return win;
}

static void fake_destroy(struct window *win)
{
    vh_wintree_unlink(win);
    free(win->caption);
    free(win);
    destroyed++;
}

/* a child of the given type and caption */
static struct window *add(struct window *parent, int type, const char *caption)
{
    struct window *win = vh_wintree_add(parent);

    win->v_type = type;
    win->visible = 1;
    win->caption = caption ? strdup(caption) : NULL;
    /* the entries of a menu scroll, its buttons do not */
    win->scrollable = (type == V_WINTYPE_OPTION || type == V_WINTYPE_TEXT);
    return win;
}

/* a menu window on a screen of the given size */
static struct window *fresh(int screen_w, int screen_h, const char *caption)
{
    struct window *win;

    vh_wintree_destroy();
    root = vh_wintree_create_root();
    root->w = screen_w;
    root->h = screen_h;

    env.text_width = fake_width;
    env.text_height = fake_height;
    env.line_height = fake_line;
    env.font_menu = F_SMALL;
    env.font_headline = F_LARGE;
    env.font_button = F_LARGE;
    env.border_left = 10;
    env.border_top = 12;
    env.border_right = 14;
    env.border_bottom = 16;
    env.radio_w = 20;
    env.checkbox_w = 22;
    env.scrollbar_w = 18;
    env.create = fake_create;
    env.destroy = fake_destroy;
    created = destroyed = 0;

    win = vh_wintree_add(root);
    win->v_type = V_WINTYPE_MAIN;
    win->caption = caption ? strdup(caption) : NULL;
    return win;
}

static void done(void)
{
    struct window *win, *child;

    while ((win = root->first_child))
    {
        while ((child = win->first_child))
        {
            vh_wintree_unlink(child);
            free(child->caption);
            free(child);
        }
        vh_wintree_unlink(win);
        free(win->caption);
        free(win);
    }
    vh_wintree_destroy();
}

static int count_children(struct window *win, int type)
{
    struct window *child;
    int n = 0;

    for (child = win->first_child; child; child = child->sib_next)
        if (type < 0 || (int)child->v_type == type)
            n++;
    return n;
}


/************************************************************
 * the width of an entry
 ************************************************************/

static void test_item_width_plain(void)
{
    struct window *win = fresh(800, 600, NULL);
    struct window *text = add(win, V_WINTYPE_TEXT, "hello");
    struct window *option = add(win, V_WINTYPE_OPTION, "hello");
    struct window *bare = add(win, V_WINTYPE_TEXT, NULL);
    int cols[VH_MENU_TABCOLS] = { 0 };

    CHECK_INT(vh_menuitem_width(&env, text, cols), 40);

    /* a choice has its box in front, 4 pixels from the text */
    win->select_how = VH_SELECT_ONE;
    CHECK_INT(vh_menuitem_width(&env, option, cols), 40 + 24);
    win->select_how = VH_SELECT_NONE;
    CHECK_INT(vh_menuitem_width(&env, option, cols), 40 + 24);
    win->select_how = VH_SELECT_ANY;
    CHECK_INT(vh_menuitem_width(&env, option, cols), 40 + 26);
    /* a line of text has none, whatever the menu is for */
    CHECK_INT(vh_menuitem_width(&env, text, cols), 40);

    CHECK_INT(vh_menuitem_width(&env, bare, cols), 0);
    CHECK_INT(cols[0], 0);
    done();
}


static void test_item_width_columns(void)
{
    struct window *win = fresh(800, 600, NULL);
    struct window *one = add(win, V_WINTYPE_OPTION, "ab  \tcdef\tgh");
    struct window *two = add(win, V_WINTYPE_OPTION, "a\tb\tc");
    int cols[VH_MENU_TABCOLS] = { 0 };

    win->select_how = VH_SELECT_ANY;

    /* each part but the last makes its column wide enough for it and 5
     * pixels; the first holds the box too; spaces at the end do not count */
    CHECK_INT(vh_menuitem_width(&env, one, cols), (47 + 20) + (37 + 20) + 16);
    CHECK_INT(cols[0], 16 + 5 + 26);
    CHECK_INT(cols[1], 32 + 5);
    CHECK_INT(cols[2], 0);

    /* a narrower entry leaves the columns as wide as they are */
    CHECK_INT(vh_menuitem_width(&env, two, cols), (47 + 20) + (37 + 20) + 8);
    CHECK_INT(cols[0], 47);
    CHECK_INT(cols[1], 37);
    /* the caption is not changed */
    CHECK_STR(one->caption, "ab  \tcdef\tgh");
    done();
}


static void test_item_width_odd_columns(void)
{
    struct window *win = fresh(800, 600, NULL);
    struct window *empty = add(win, V_WINTYPE_TEXT, "\tx");
    struct window *blank = add(win, V_WINTYPE_TEXT, "   \tx");
    struct window *huge, *many;
    char longpart[400];
    int cols[VH_MENU_TABCOLS] = { 0 };

    /* nothing, and only spaces, before the first tab */
    CHECK_INT(vh_menuitem_width(&env, empty, cols), 5 + 20 + 8);
    CHECK_INT(cols[0], 5);
    CHECK_INT(vh_menuitem_width(&env, blank, cols), 5 + 20 + 8);

    /* a part longer than the 255 characters that are measured */
    memset(longpart, 'm', 300);
    strcpy(longpart + 300, "\tz");
    huge = add(win, V_WINTYPE_TEXT, longpart);
    memset(cols, 0, sizeof cols);
    CHECK_INT(vh_menuitem_width(&env, huge, cols), 255*8 + 5 + 20 + 8);
    CHECK_INT(cols[0], 255*8 + 5);

    /* more tabs than columns: the last part is all that is left */
    many = add(win, V_WINTYPE_TEXT, "a\tb\tc\td\te\tf\tg\th\ti\tj");
    memset(cols, 0, sizeof cols);
    CHECK_INT(vh_menuitem_width(&env, many, cols), 7 * (13 + 20) + 5 * 8);
    CHECK_INT(cols[6], 13);
    CHECK_INT(cols[7], 0);
    done();
}


/************************************************************
 * menus and dialogs
 ************************************************************/

static void test_dialog(void)
{
    struct window *win = fresh(800, 600, "Really?");
    struct window *yes = add(win, V_WINTYPE_BUTTON, "yes");
    struct window *no = add(win, V_WINTYPE_BUTTON, "no");

    vh_menu_layout(&env, win);

    /* the title, 84 wide, is wider than the two buttons and their gap */
    CHECK_INT(win->w, 10 + 84 + 14);
    /* frame, two lines for the title, a line and 15 pixels for buttons */
    CHECK_INT(win->h, 12 + 48 + (15 + 16) + 16);
    /* in the middle of the screen */
    CHECK_INT(win->x, (800 - 108) / 2);
    CHECK_INT(win->y, (600 - 107) / 2);

    /* the buttons: text and 14 wide, a line and 10 high, 10 apart, the
     * two of them in the middle */
    CHECK_INT(yes->w, 24 + 14);
    CHECK_INT(no->w, 16 + 14);
    CHECK_INT(yes->h, 26);
    CHECK_INT(no->h, 26);
    CHECK_INT(yes->x, 10 + 3);
    CHECK_INT(no->x, 10 + 3 + 38 + 10);
    CHECK_INT(yes->y, 12 + 48 + 1);
    CHECK_INT(no->y, 12 + 48 + 1);

    CHECK_INT(created, 0);
    CHECK_INT(destroyed, 0);
    done();
}


static void test_dialog_wide(void)
{
    struct window *win = fresh(800, 600, "Really really?");
    struct window *yes = add(win, V_WINTYPE_BUTTON, "yes");
    struct window *no = add(win, V_WINTYPE_BUTTON, "no");

    vh_menu_layout(&env, win);

    /* with room for it, all buttons are as wide as the widest */
    CHECK_INT(win->w, 10 + 168 + 14);
    CHECK_INT(yes->w, 38);
    CHECK_INT(no->w, 38);
    CHECK_INT(yes->x, 10 + (168 - 86) / 2);
    CHECK_INT(no->x, 10 + (168 - 86) / 2 + 48);
    done();
}


static void test_dialog_no_title(void)
{
    struct window *win = fresh(800, 600, NULL);
    struct window *ok = add(win, V_WINTYPE_BUTTON, "Continue");

    vh_menu_layout(&env, win);

    /* the button decides the width */
    CHECK_INT(ok->w, 64 + 14);
    CHECK_INT(win->w, 10 + 78 + 14);
    CHECK_INT(ok->x, 10);
    CHECK_INT(ok->y, 12 + 1);
    CHECK_INT(win->h, 12 + 31 + 16);
    done();
}


static void test_menu_choices(void)
{
    struct window *win = fresh(800, 600, "Fruit");
    struct window *a = add(win, V_WINTYPE_OPTION, "apple");
    struct window *b = add(win, V_WINTYPE_OPTION, "kiwi");
    struct window *c = add(win, V_WINTYPE_OPTION, "banana");
    struct window *foot = add(win, V_WINTYPE_TEXT, "ok");

    win->select_how = VH_SELECT_ONE;
    foot->is_footer = 1;

    vh_menu_layout(&env, win);

    /* one below the other, a line and 10 high, 4 apart */
    CHECK_INT(a->x, 10);
    CHECK_INT(a->y, 60);
    CHECK_INT(b->y, 90);
    CHECK_INT(c->y, 120);
    CHECK_INT(foot->y, 150);
    CHECK_INT(a->h, 26);

    /* all as wide as the widest, "banana" with its box, and 5 */
    CHECK_INT(a->w, 48 + 24 + 5);
    CHECK_INT(b->w, 77);
    CHECK_INT(c->w, 77);

    /* an entry for the menu as a whole keeps its width, in the middle */
    CHECK_INT(foot->w, 16);
    CHECK_INT(foot->x, vh_centred(10, 77, 16));

    CHECK_INT(win->w, 10 + 77 + 14);
    CHECK_INT(win->h, 60 + 4 * 30 + 31 + 16);
    CHECK_INT(count_children(win, V_WINTYPE_SCROLLBAR), 0);
    done();
}


static void test_menu_text(void)
{
    struct window *win = fresh(800, 600, NULL);
    struct window *a = add(win, V_WINTYPE_TEXT, "It was a dark");
    struct window *b = add(win, V_WINTYPE_TEXT, "and stormy night.");

    win->content_is_text = 1;
    vh_menu_layout(&env, win);

    /* the lines of a text are a line high, without the 10 of a choice */
    CHECK_INT(a->h, 16);
    CHECK_INT(a->y, 12);
    CHECK_INT(b->y, 12 + 20);
    CHECK_INT(win->w, 10 + 17*8 + 5 + 14);
    CHECK_INT(win->h, 12 + 40 + 31 + 16);
    done();
}


static void test_menu_columns(void)
{
    struct window *win = fresh(800, 600, NULL);
    struct window *one = add(win, V_WINTYPE_OPTION, "a\tbb\tccc");
    struct window *two = add(win, V_WINTYPE_OPTION, "dddd\te\tf");
    struct window *part;

    win->select_how = VH_SELECT_ANY;
    vh_menu_layout(&env, win);

    /* the captions keep their first part; the others are texts of their
     * own, each at the start of its column, 16 after the one before */
    CHECK_STR(one->caption, "a");
    CHECK_STR(two->caption, "dddd");
    CHECK_INT(count_children(win, -1), 6);
    CHECK_INT(created, 4);

    part = two->sib_next;
    CHECK_INT(part->v_type, V_WINTYPE_TEXT);
    CHECK_STR(part->caption, "bb");
    CHECK_INT(part->x, 10 + 63 + 16);
    CHECK_INT(part->y, one->y);
    CHECK_INT(part->h, one->h);
    CHECK_INT(part->scrollable, 1);

    part = part->sib_next;
    CHECK_STR(part->caption, "ccc");
    CHECK_INT(part->x, 10 + 79 + 21 + 16);
    CHECK_INT(part->y, one->y);

    part = part->sib_next;
    CHECK_STR(part->caption, "e");
    CHECK_INT(part->x, 10 + 79);
    CHECK_INT(part->y, two->y);

    part = part->sib_next;
    CHECK_STR(part->caption, "f");
    CHECK_INT(part->x, 10 + 116);
    CHECK_PTR(part->sib_next, NULL);

    /* wide enough for the widest entry: its columns and its last part */
    CHECK_INT(one->w, (63 + 20) + (21 + 20) + 8 + 5);
    CHECK_INT(win->w, 10 + 137 + 14);
    done();
}


static void test_menu_scrolls(void)
{
    struct window *win = fresh(800, 200, NULL);
    struct window *bar, *line = NULL;
    int i;

    win->content_is_text = 1;
    for (i = 0; i < 10; i++)
        line = add(win, V_WINTYPE_TEXT, "line");

    vh_menu_layout(&env, win);

    /* ten lines need 200 pixels, and 101 fit: the screen less the space
     * around the window, the frame and the line for buttons */
    CHECK_INT(count_children(win, V_WINTYPE_SCROLLBAR), 1);
    bar = win->last_child;
    CHECK_INT(bar->v_type, V_WINTYPE_SCROLLBAR);
    CHECK_INT(bar->h, 200 - 40 - 12 - 31 - 16);
    CHECK_INT(bar->w, 18);
    CHECK_INT(bar->x, 10 + 37 + 5);
    CHECK_INT(bar->y, 12);

    CHECK_INT(win->w, 10 + 37 + 5 + 18 + 14);
    CHECK_INT(win->h, 12 + 101 + 31 + 16);
    /* the lines stay where they are; drawing moves and hides them */
    CHECK_INT(line->y, 12 + 9 * 20);

    /* laid out again, it has one scrollbar still, where it was */
    bar->pd.scrollpos = 7;
    vh_menu_layout(&env, win);
    CHECK_INT(count_children(win, V_WINTYPE_SCROLLBAR), 1);
    CHECK_INT(count_children(win, -1), 11);
    CHECK_INT(destroyed, 1);
    CHECK_INT(win->last_child->pd.scrollpos, 7);
    CHECK_INT(win->w, 10 + 37 + 5 + 18 + 14);
    done();
}


static void test_menu_side_by_side(void)
{
    struct window *win = fresh(800, 200, NULL);
    struct window *child;
    int i, columns = 0, last_x = -1;

    win->select_how = VH_SELECT_ONE;
    for (i = 0; i < 10; i++)
        add(win, V_WINTYPE_OPTION, "choice");

    vh_menu_layout(&env, win);

    /* a list of choices that is too long goes into columns instead */
    CHECK_INT(count_children(win, V_WINTYPE_SCROLLBAR), 0);
    for (child = win->first_child; child; child = child->sib_next)
    {
        if (child->x != last_x)
            columns++;
        last_x = child->x;
        CHECK(child->y >= 12);
        CHECK(child->y + child->h <= 12 + 101);
        CHECK(child->x + child->w <= win->w - 14);
    }
    CHECK(columns > 1);
    CHECK(win->w <= 800 - 40);
    CHECK(win->h <= 200 - 40);
    done();
}


/************************************************************
 * context menus
 ************************************************************/

static point at(int x, int y)
{
    point p;

    p.x = x;
    p.y = y;
    return p;
}

static void test_dropdown(void)
{
    struct window *win = fresh(800, 600, NULL);
    struct window *look = add(win, V_WINTYPE_BUTTON, "Look");
    struct window *kick = add(win, V_WINTYPE_BUTTON, "Kick it");

    root->abs_x = 5;
    root->abs_y = 7;

    vh_dropdown_layout(&env, win, at(100, 120));

    /* below each other, a line and 10 high, 2 apart, all as wide as the
     * widest: its text and 11 */
    CHECK_INT(look->x, 3);
    CHECK_INT(look->y, 3);
    CHECK_INT(kick->y, 3 + 34 + 2);
    CHECK_INT(look->h, 34);
    CHECK_INT(look->w, 84 + 11);
    CHECK_INT(kick->w, 84 + 11);
    CHECK_INT(win->w, 95 + 6);
    CHECK_INT(win->h, 3 + 36 + 36 + 2);

    /* at the mouse */
    CHECK_INT(win->x, 100);
    CHECK_INT(win->y, 120);
    CHECK_INT(win->abs_x, 105);
    CHECK_INT(win->abs_y, 127);

    /* near the right and the bottom edge it is moved to stay on screen */
    vh_dropdown_layout(&env, win, at(790, 120));
    CHECK_INT(win->x, 800 - 101);
    CHECK_INT(win->y, 120);
    vh_dropdown_layout(&env, win, at(100, 590));
    CHECK_INT(win->x, 100);
    CHECK_INT(win->y, 600 - 77);
    done();
}


static void test_dropdown_empty(void)
{
    struct window *win = fresh(800, 600, NULL);

    vh_dropdown_layout(&env, win, at(10, 10));
    CHECK_INT(win->w, 6);
    CHECK_INT(win->h, 5);
    CHECK_INT(win->x, 10);
    done();
}


int main(void)
{
    RUN(test_item_width_plain);
    RUN(test_item_width_columns);
    RUN(test_item_width_odd_columns);

    RUN(test_dialog);
    RUN(test_dialog_wide);
    RUN(test_dialog_no_title);
    RUN(test_menu_choices);
    RUN(test_menu_text);
    RUN(test_menu_columns);
    RUN(test_menu_scrolls);
    RUN(test_menu_side_by_side);

    RUN(test_dropdown);
    RUN(test_dropdown_empty);

    return vtest_done();
}
