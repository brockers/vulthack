/* Copyright (c) Jaakko Peltonen, 2000          */
/* Copyright (c) Daniel Thaler, 2006            */
/* NetHack may be freely redistributed.  See license for details. */

#ifndef _vh_main_h
#define _vh_main_h


#include "hack.h"

extern struct window_procs vh_procs;

/* set by the game while it shows a list of carried items in order to offer
 * things to do with the one picked: 1, or 2 if it is the full inventory */
extern int vh_item_actions;


extern void win_vh_init(int);

/* external declarations */
extern void vh_init_nhwindows(int *, char **);
extern void vh_get_nh_event(void);
extern void vh_travel_begun(void);
extern void vh_exit_nhwindows(const char *);
extern void vh_suspend_nhwindows(const char *);
extern void vh_resume_nhwindows(void);
extern winid vh_create_nhwindow(int);
extern void vh_clear_nhwindow(winid);
extern void vh_display_nhwindow(winid, boolean);
extern void vh_dismiss_nhwindow(winid);
extern void vh_destroy_nhwindow(winid);
extern void vh_curs(winid,int,int);
extern void vh_putstr(winid, int, const char *);
extern void vh_display_file(const char *, boolean);
extern void vh_start_menu(winid, unsigned long);
extern void vh_add_menu(winid, const glyph_info *, const ANY_P *,
			char, char, int, int, const char *, unsigned int);
extern struct window * vh_add_menu_item(winid, int, const ANY_P *,
			char, char, int, const char *, boolean);
extern void vh_end_menu(winid, const char *);
extern int vh_select_menu(winid, int, MENU_ITEM_P **);
extern char vh_message_menu(char,int,const char *);
extern void vh_update_inventory(int);
extern win_request_info * vh_ctrl_nhwindow(winid, int, win_request_info *);
extern char * vh_getmsghistory(boolean);
extern void vh_putmsghistory(const char *, boolean);
extern void vh_mark_synch(void);
extern void vh_wait_synch(void);
#ifdef CLIPPING
extern void vh_cliparound(int, int);
#endif
#ifdef POSITIONBAR
extern void vh_update_positionbar(char *);
#endif
extern void vh_raw_print(const char *);
extern void vh_raw_print_bold(const char *);
extern int vh_nhgetch(void);
extern int vh_nh_poskey(coordxy *, coordxy *, int *);
extern void vh_nhbell(void);
extern int vh_doprev_message(void);
extern char vh_yn_function(const char *, const char *, char);
extern void vh_getlin(const char *,char *);
extern int vh_get_ext_cmd(void);
extern void vh_number_pad(int);
extern void vh_delay_output(void);
extern void vh_outrip(winid, int, time_t);
extern void vh_preference_update(const char *);
#ifdef CHANGE_COLOR
extern void vh_change_color(int color,long rgb,int reverse);
#ifdef MACOS9
extern void vh_change_background(int white_or_black);
extern short set_vh_font_name(winid, char *);
#endif
extern char * vh_get_color_string(void);
#endif


extern void vh_bail(const char *mesg);


/* true while the game is asking for a map position (look, travel, teleport):
 * the game keeps the cursor's column, never 0, in gg.getposx for that long */
#define vh_whatis_active (gg.getposx != 0)

#endif /* _vh_main_h */
