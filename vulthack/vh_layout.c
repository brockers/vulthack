/* NetHack may be freely redistributed.  See license for details. */

/*
 * Where the parts of a menu, a dialog or a context menu go.  See
 * vh_layout.h.  Nothing here needs SDL or the game.
 */

#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "vh_layout.h"
#include "vh_util.h"


/* the width of the box in front of a choice, with the space after it */
static int vh_menuitem_box_width(const vh_layout_env *env, struct window *item)
{
    if (item->v_type != V_WINTYPE_OPTION || !item->parent)
        return 0;

    switch (item->parent->select_how)
    {
        case VH_SELECT_NONE:
        case VH_SELECT_ONE:
            return env->radio_w + 4;

        case VH_SELECT_ANY:
            return env->checkbox_w + 4;
    }

    return 0;
}


/* The width of a menu item.  A caption with tabs in it has a part for each
 * of several columns: colwidths is widened to hold the parts of this item,
 * and the width is that of the columns so far and the last part. */
int vh_menuitem_width(const vh_layout_env *env, struct window *item,
                      int colwidths[VH_MENU_TABCOLS])
{
    int width, i, thiscol, btnwidth;
    size_t len;
    const char *sep, *start;
    char buf[256];

    if (!item->caption)
        return 0;

    btnwidth = vh_menuitem_box_width(env, item);

    if (!strchr(item->caption, '\t'))
        return env->text_width(env->font_menu, item->caption) + btnwidth;

    width = 0;
    i = 0;
    start = item->caption;
    sep = strchr(start, '\t');

    /* for each part but the last */
    while (sep && i < VH_MENU_TABCOLS - 1)
    {
        len = sep - start;
        if (len > sizeof(buf) - 1)
            len = sizeof(buf) - 1;
        memcpy(buf, start, len);

        /* without the spaces at its end */
        while (len > 0 && isspace((unsigned char)buf[len - 1]))
            len--;
        buf[len] = '\0';

        thiscol = env->text_width(env->font_menu, buf) + 5;

        if (i == 0)
            thiscol += btnwidth;

        /* widen the column to fit, if necessary */
        if (thiscol > colwidths[i])
            colwidths[i] = thiscol;

        width += colwidths[i] + 20;
        start = sep + 1;
        sep = strchr(start, '\t');
        i++;
    }
    width += env->text_width(env->font_menu, start);

    return width;
}


/* Give each part of a caption with tabs, after the first, a text window
 * of its own at the start of its column.  The caption is cut off at its
 * first tab. */
static void vh_menu_split_columns(const vh_layout_env *env, struct window *win,
                                  struct window *item,
                                  const int colstart[VH_MENU_TABCOLS])
{
    struct window *coltxt;
    char *start, *sep;
    size_t len;
    int i = 1;

    start = strchr(item->caption, '\t');
    if (!start)
        return;

    *start++ = '\0';

    while (start)
    {
        /* the last column takes all that is left */
        sep = (i < VH_MENU_TABCOLS - 1) ? strchr(start, '\t') : NULL;
        len = sep ? (size_t)(sep - start) : strlen(start);

        coltxt = env->create(win, V_WINTYPE_TEXT);
        if (!coltxt)
            return;

        coltxt->caption = malloc(len + 1);
        if (coltxt->caption)
        {
            memcpy(coltxt->caption, start, len);
            coltxt->caption[len] = '\0';
        }
        coltxt->w = 1;
        coltxt->h = item->h;
        coltxt->x = colstart[i] + item->x;
        coltxt->y = item->y;
        coltxt->scrollable = 1;

        start = sep ? sep + 1 : NULL;
        i++;
    }
}


/* Arrange the entries and buttons of a menu or a dialog, and give the
 * window its size and its place in the middle of its parent.
 *
 * The entries go below each other under the title, the buttons side by
 * side below them.  A list of choices that is too long for the screen goes
 * into several columns; if those do not fit either, or it is a text, it
 * gets a scrollbar. */
void vh_menu_layout(const vh_layout_env *env, struct window *win)
{
    struct window *winelem, *tmp;
    int i;

    int btncount = 0, btn_maxwidth = 0, btn_totalwidth = 0;
    int need_scrollbar = 0, enlarge_buttons = 0;
    int elem_maxwidth = 0, multicol_width = 0, content_width;
    int saved_scrollpos = 0;
    int pos_x = 0;

    int height = 0, maxheight;
    int width = 0;
    int offset_left = env->border_left;
    int offset_top = env->border_top;
    int colwidths[VH_MENU_TABCOLS] = {0, 0, 0, 0, 0, 0, 0, 0};
    int colstart[VH_MENU_TABCOLS] = {0, 0, 0, 0, 0, 0, 0, 0};


    if (win->caption)
    {
        offset_top += 2 * env->text_height(env->font_headline, win->caption);
        width = env->text_width(env->font_headline, win->caption);
    }

    /* the list may fill the screen, less the title, buttons and borders
     * (see the end of this function) and some space around the window */
    maxheight = win->parent->h - 2 * V_MENU_MARGIN - offset_top -
                (15 + env->line_height(env->font_menu)) -
                env->border_bottom;

    winelem = win->first_child;
    while (winelem)
    {
        if (winelem->v_type == V_WINTYPE_SCROLLBAR)
        {
            saved_scrollpos = winelem->pd.scrollpos;
            tmp = winelem;
            winelem = winelem->sib_next;
            env->destroy(tmp);
            continue;
        }

        winelem->w = vh_menuitem_width(env, winelem, colwidths);
        winelem->h = env->text_height(env->font_menu, winelem->caption);

        switch (winelem->v_type)
        {
            case V_WINTYPE_OPTION:
            case V_WINTYPE_TEXT:
                if (!win->content_is_text)
                    winelem->h += 10;

                winelem->x = offset_left;
                winelem->y = height + offset_top;

                height += winelem->h + 4;
                elem_maxwidth = (elem_maxwidth > winelem->w) ? elem_maxwidth : winelem->w;

                break;

            /* count buttons and calculate widths; dont assign positions yet */
            case V_WINTYPE_BUTTON:
                btncount++;

                winelem->w += 14;
                winelem->h += 10;

                btn_maxwidth = (btn_maxwidth > winelem->w) ? btn_maxwidth : winelem->w;
                btn_totalwidth += winelem->w + 10;

                break;

            default: break;
        }

        if (height > maxheight)
            need_scrollbar = 1;

        winelem = winelem->sib_next;
    }


    /* add up the widths of all the columns and determine the starting position of each column */
    for (i = 1; i < VH_MENU_TABCOLS; i++)
    {
        colstart[i] = colstart[i-1] + colwidths[i-1];
        if (colstart[i] != colstart[i-1])
            colstart[i] += 16;
    }
    i = colstart[VH_MENU_TABCOLS - 1] + colwidths[VH_MENU_TABCOLS - 1];
    elem_maxwidth = (elem_maxwidth > i) ? elem_maxwidth : i;
    elem_maxwidth += 5;

    /* a list of choices that is too long for the screen goes into several
     * columns side by side; it is only scrolled if those do not fit either */
    if (need_scrollbar && !win->content_is_text)
    {
        vh_menu_entry *entries;
        vh_menu_columns cols;
        int count = 0;

        for (winelem = win->first_child; winelem; winelem = winelem->sib_next)
            if (winelem->scrollable)
                count++;

        /* without the memory for it the list is scrolled */
        entries = malloc((count ? count : 1) * sizeof(vh_menu_entry));
        if (entries)
        {
            i = 0;
            for (winelem = win->first_child; winelem; winelem = winelem->sib_next)
                if (winelem->scrollable)
                {
                    entries[i].w = winelem->w;
                    entries[i].h = winelem->h;
                    entries[i].is_text = (winelem->v_type != V_WINTYPE_OPTION);
                    entries[i].is_footer = winelem->is_footer;
                    entries[i].x = winelem->x;
                    entries[i].y = winelem->y;
                    i++;
                }

            if (vh_menu_layout_columns(entries, count,
                        colstart[VH_MENU_TABCOLS - 1] + colwidths[VH_MENU_TABCOLS - 1],
                        win->parent->w - 2 * V_MENU_MARGIN - offset_left -
                            env->border_right,
                        maxheight, V_MENU_COLUMN_GAP, offset_left, offset_top, &cols))
            {
                height = cols.height;
                elem_maxwidth = cols.colwidth;
                multicol_width = cols.width;
                need_scrollbar = 0;
            }

            i = 0;
            for (winelem = win->first_child; winelem; winelem = winelem->sib_next)
                if (winelem->scrollable)
                {
                    winelem->x = entries[i].x;
                    winelem->y = entries[i].y;
                    i++;
                }

            free(entries);
        }
    }

    /* no need for spacing after the last button */
    btn_totalwidth -= 10;

    if (multicol_width)
        width = (width > multicol_width) ? width : multicol_width;
    else
    {
        width = (width > elem_maxwidth) ? width : elem_maxwidth;
        elem_maxwidth = width;
    }

    if (width < btn_totalwidth)
        width = btn_totalwidth;

    /* the space the entries have, without a scrollbar */
    content_width = width;

    /* add the scrollbar */
    if (need_scrollbar)
    {
        winelem = env->create(win, V_WINTYPE_SCROLLBAR);
        if (winelem)
        {
            winelem->w = env->scrollbar_w;
            winelem->h = maxheight;
            winelem->x = offset_left + width + 5;
            winelem->y = offset_top;
            winelem->pd.scrollpos = saved_scrollpos;

            width += winelem->w + 5;
        }
        height = maxheight;
    }

    /* if the menu elements are large enough, we enlarge all the
     * buttons to be equally wide */
    if (width >= (btn_maxwidth + 10) * btncount - 10)
    {
        enlarge_buttons = 1;
        btn_totalwidth = (btn_maxwidth + 10) * btncount - 10;
    }

    /* Assign positions to all the buttons.  The windows made here for the
     * parts of a caption are added at the end of the list of children, so
     * this loop comes to them as well: they are plain text. */
    pos_x = (width - btn_totalwidth) / 2;
    winelem = win->first_child;
    while (winelem)
    {
        if (winelem->v_type == V_WINTYPE_BUTTON)
        {
            if (enlarge_buttons)
                winelem->w = btn_maxwidth;

            winelem->x = pos_x + offset_left;
            pos_x += winelem->w + 10;
            winelem->y = height + offset_top + 1;
        }
        else if (winelem->is_footer)
            /* an entry for the menu as a whole: centred, at its own width */
            winelem->x = vh_centred(offset_left, content_width, winelem->w);
        else if (winelem->v_type == V_WINTYPE_OPTION)
            winelem->w = elem_maxwidth;

        if (winelem->caption && winelem->scrollable)
            vh_menu_split_columns(env, win, winelem, colstart);

        winelem = winelem->sib_next;
    }

    height += 15 + env->line_height(env->font_menu);

    win->h = height + offset_top + env->border_bottom;
    win->w = width + offset_left + env->border_right;

    win->x = (win->parent->w - win->w) / 2;
    win->y = (win->parent->h - win->h) / 2;
}


/* Arrange the buttons of a context menu below each other, all as wide as
 * the widest, and put the menu at the mouse, moved up or left as far as it
 * takes to stay inside its parent. */
void vh_dropdown_layout(const vh_layout_env *env, struct window *win, point mouse)
{
    struct window *button;
    int lineheight;
    int btn_maxwidth = 0;

    win->h = 3;
    lineheight = env->line_height(env->font_button);

    /* calculate the height and find the widest button */
    for (button = win->first_child; button; button = button->sib_next)
    {
        button->h = lineheight + 10;
        button->y = win->h;
        button->x = 3;
        win->h += button->h + 2;

        button->w = env->text_width(env->font_button, button->caption) + 11;
        btn_maxwidth = (btn_maxwidth > button->w) ? btn_maxwidth : button->w;
    }
    win->h += 2;

    for (button = win->first_child; button; button = button->sib_next)
        button->w = btn_maxwidth;

    win->w = btn_maxwidth + 6;

    if (mouse.x < win->parent->w - win->w)
        win->x = mouse.x;
    else
        win->x = win->parent->w - win->w;

    if (mouse.y < win->parent->h - win->h)
        win->y = mouse.y;
    else
        win->y = win->parent->h - win->h;

    win->abs_x = win->x + win->parent->abs_x;
    win->abs_y = win->y + win->parent->abs_y;
}
