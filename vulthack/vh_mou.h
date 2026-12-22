/* Copyright (c) Daniel Thaler, 2006                              */
/* NetHack may be freely redistributed.  See license for details. */

#ifndef _vh_mou_h_
#define _vh_mou_h_

extern void vh_mouse_init(void);
extern void vh_mouse_destroy(void);

extern void vh_set_mcursor(int cursornum);
extern point vh_get_mouse_pos(void);
extern point vh_get_mouse_prev_pos(void);
extern void vh_set_mouse_pos(int x, int y);

extern void vh_mouse_draw(void);
extern void vh_mouse_refresh(void);
extern void vh_mouse_restore_bg();

/* tooltip handling functions */
extern void vh_mouse_invalidate_tooltip(int force);
extern void vh_mouse_set_tooltip(char * str);


#endif
