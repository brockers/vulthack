/* Copyright (c) Jaakko Peltonen, 2000          */
/* Copyright (c) Daniel Thaler, 2006            */
/* NetHack may be freely redistributed.  See license for details. */

#ifndef _vultures_main_h
#define _vultures_main_h


#include "hack.h"

extern struct window_procs vultures_procs;

/* set by the game while it shows a list of carried items in order to offer
 * things to do with the one picked: 1, or 2 if it is the full inventory */
extern int vultures_item_actions;


extern void win_vultures_init(int);

/* external declarations */
extern void vultures_init_nhwindows(int *, char **);
extern void vultures_get_nh_event(void);
extern void vultures_exit_nhwindows(const char *);
extern void vultures_suspend_nhwindows(const char *);
extern void vultures_resume_nhwindows(void);
extern winid vultures_create_nhwindow(int);
extern void vultures_clear_nhwindow(winid);
extern void vultures_display_nhwindow(winid, boolean);
extern void vultures_dismiss_nhwindow(winid);
extern void vultures_destroy_nhwindow(winid);
extern void vultures_curs(winid,int,int);
extern void vultures_putstr(winid, int, const char *);
extern void vultures_display_file(const char *, boolean);
extern void vultures_start_menu(winid, unsigned long);
extern void vultures_add_menu(winid, const glyph_info *, const ANY_P *,
			char, char, int, int, const char *, unsigned int);
extern struct window * vultures_add_menu_item(winid, int, const ANY_P *,
			char, char, int, const char *, boolean);
extern void vultures_end_menu(winid, const char *);
extern int vultures_select_menu(winid, int, MENU_ITEM_P **);
extern char vultures_message_menu(char,int,const char *);
extern void vultures_update_inventory(int);
extern win_request_info * vultures_ctrl_nhwindow(winid, int, win_request_info *);
extern char * vultures_getmsghistory(boolean);
extern void vultures_putmsghistory(const char *, boolean);
extern void vultures_mark_synch(void);
extern void vultures_wait_synch(void);
#ifdef CLIPPING
extern void vultures_cliparound(int, int);
#endif
#ifdef POSITIONBAR
extern void vultures_update_positionbar(char *);
#endif
extern void vultures_raw_print(const char *);
extern void vultures_raw_print_bold(const char *);
extern int vultures_nhgetch(void);
extern int vultures_nh_poskey(coordxy *, coordxy *, int *);
extern void vultures_nhbell(void);
extern int vultures_doprev_message(void);
extern char vultures_yn_function(const char *, const char *, char);
extern void vultures_getlin(const char *,char *);
extern int vultures_get_ext_cmd(void);
extern void vultures_number_pad(int);
extern void vultures_delay_output(void);
extern void vultures_outrip(winid, int, time_t);
extern void vultures_preference_update(const char *);
#ifdef CHANGE_COLOR
extern void vultures_change_color(int color,long rgb,int reverse);
#ifdef MACOS9
extern void vultures_change_background(int white_or_black);
extern short set_vultures_font_name(winid, char *);
#endif
extern char * vultures_get_color_string(void);
#endif


extern void vultures_bail(const char *mesg);


/* true while the game is asking for a map position (look, travel, teleport):
 * the game keeps the cursor's column, never 0, in gg.getposx for that long */
#define vultures_whatis_active (gg.getposx != 0)

#endif /* _vultures_main_h */
