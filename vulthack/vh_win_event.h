/* Copyright (c) Daniel Thaler, 2006				  */
/* NetHack may be freely redistributed.  See license for details. */


#ifndef _vh_win_event_h_
#define _vh_win_event_h_


enum hotspots {
    V_HOTSPOT_NONE = 0,
    /* child windows of the map */
    V_HOTSPOT_SCROLL_UPLEFT,
    V_HOTSPOT_SCROLL_UP,
    V_HOTSPOT_SCROLL_UPRIGHT,
    V_HOTSPOT_SCROLL_LEFT,
    V_HOTSPOT_SCROLL_RIGHT,
    V_HOTSPOT_SCROLL_DOWNLEFT,
    V_HOTSPOT_SCROLL_DOWN,
    V_HOTSPOT_SCROLL_DOWNRIGHT,
    V_WIN_MINIMAP,
    V_WIN_STATUSBAR,
    V_WIN_TOOLBAR1,
    V_WIN_TOOLBAR2,
    V_WIN_ENHANCE,

    /* child windows of the statusbar */
    V_HOTSPOT_BUTTON_LOOK,
    V_HOTSPOT_BUTTON_EXTENDED,
    V_HOTSPOT_BUTTON_MAP,
    V_HOTSPOT_BUTTON_SPELLBOOK,
    V_HOTSPOT_BUTTON_INVENTORY,
    V_HOTSPOT_BUTTON_DISCOVERIES,
    V_HOTSPOT_BUTTON_MESSAGES,
    V_HOTSPOT_BUTTON_OPTIONS,
    V_HOTSPOT_BUTTON_IFOPTIONS,
    V_HOTSPOT_BUTTON_HELP,

    V_MENU_ACCEPT,
    V_MENU_CANCEL = -1,

    V_INV_NEXTPAGE,
    V_INV_PREVPAGE,
    V_INV_CLOSE,
    V_MENU_CONTEXT,     /* accepted with a right click on an item */
    V_MENU_DETAILS      /* the "?" button: not a result, it swaps short and long texts */
};


/* pass-through event handler for the root window: passes stuff to _eventh_level */
extern int vh_eventh_null(struct window* handler, struct window* target,
                                void* result, vh_input* event);

/* main window elements */
extern int vh_eventh_messages(struct window* handler, struct window* target,
                                    void* result, vh_input* event);
extern int vh_eventh_status(struct window* handler, struct window* target,
                                  void* result, vh_input* event);
extern int vh_eventh_toolbar(struct window* handler, struct window* target,
                                   void* result, vh_input* event);
extern int vh_eventh_enhance(struct window* handler, struct window* target,
                                   void* result, vh_input* event);
extern int vh_eventh_level(struct window* handler, struct window* target,
                                 void* result, vh_input* event);

/* map display */
extern int vh_eventh_map(struct window* handler, struct window* target,
                               void* result, vh_input* event);
extern int vh_eventh_minimap(struct window* handler, struct window* target,
                                   void* result, vh_input* event);

/* handlers for the dialogs created by vh_yn_function */
extern int vh_eventh_query_choices(struct window* handler, struct window* target,
                                         void* result, vh_input* event);
extern int vh_eventh_query_direction(struct window* handler, struct window* target,
                                           void* result, vh_input* event);
extern int vh_eventh_query_anykey(struct window* handler, struct window* target,
                                         void* result, vh_input* event);

/* more basic dialog types */
extern int vh_eventh_messagebox(struct window* handler, struct window* target,
                                      void* result, vh_input* event);
extern int vh_eventh_menu(struct window* handler, struct window* target,
                                void* result, vh_input* event);
extern int vh_eventh_input(struct window* handler, struct window* target,
                                 void* result, vh_input* event);
/* scroll a list of items to the given column */
extern void vh_update_invscroll(struct window * win, int newpos);

extern int vh_eventh_dropdown(struct window* handler, struct window* target,
                                    void* result, vh_input* event);

/* the button event handler is responsible for the "pressed button" effect */
extern int vh_eventh_button(struct window* handler, struct window* target,
                                  void* result, vh_input* event);

extern int vh_eventh_inventory(struct window* handler, struct window* target,
                                     void* result, vh_input* event);
extern int vh_eventh_objwin(struct window* handler, struct window* target,
                                     void* result, vh_input* event);
extern int vh_eventh_objitem(struct window* handler, struct window* target,
                                     void* result, vh_input* event);

#endif

