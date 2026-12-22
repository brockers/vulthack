/* NetHack may be freely redistributed.  See license for details. */

/*
 * The interface's own input events.  vh_sdl.c turns what the SDL library
 * reports into these, and nothing else in the interface sees an SDL event,
 * so the code that reacts to input needs neither SDL's event types nor
 * SDL itself to be compiled and tested.
 */

#ifndef _vh_input_h_
#define _vh_input_h_

enum vh_event_type {
    VH_NOEVENT = 0,
    VH_KEYDOWN,
    VH_KEYUP,
    VH_MOUSEMOTION,
    VH_MOUSEBUTTONDOWN,
    VH_MOUSEBUTTONUP,
    VH_TIMEREVENT,      /* every so often while waiting; user.code may hold a time */
    VH_MOUSEMOVEOUT,    /* the mouse left the window an event went to */
    VH_VIDEORESIZE      /* the game's screen has a new size, in resize */
};

/* keys: the ones that make a character have its code */
enum vh_key {
    VHK_UNKNOWN   = 0,
    VHK_BACKSPACE = '\b',
    VHK_TAB       = '\t',
    VHK_RETURN    = '\r',
    VHK_ESCAPE    = '\033',
    VHK_SPACE     = ' ',
    VHK_o         = 'o',
    VHK_p         = 'p',

    VHK_UP = 0x100, VHK_DOWN, VHK_LEFT, VHK_RIGHT,
    VHK_HOME, VHK_END, VHK_PAGEUP, VHK_PAGEDOWN,
    VHK_KP1, VHK_KP2, VHK_KP3, VHK_KP4, VHK_KP6, VHK_KP7, VHK_KP8, VHK_KP9,
    VHK_KP0, VHK_KP5,
    VHK_KP_PLUS, VHK_KP_MINUS, VHK_KP_MULTIPLY, VHK_KP_DIVIDE, VHK_KP_PERIOD,
    VHK_KP_ENTER,
    VHK_F1, VHK_F2, VHK_F3, VHK_F4, VHK_F5, VHK_F6, VHK_F11, VHK_F12,
    /* keys that are held or switched, not typed: vh_key_is_modifier() */
    VHK_NUMLOCK, VHK_CAPSLOCK, VHK_LSHIFT, VHK_RSHIFT, VHK_LCTRL, VHK_RCTRL,
    VHK_LALT, VHK_RALT, VHK_LGUI, VHK_RGUI, VHK_MODE,
    VHK_PRINT, VHK_SYSREQ, VHK_COMPOSE,
    VHK_OTHER           /* a key with no name here; see unicode */
};

/* modifier keys held down, in keysym.mod */
#define VHKMOD_LSHIFT 0x01
#define VHKMOD_RSHIFT 0x02
#define VHKMOD_SHIFT  (VHKMOD_LSHIFT | VHKMOD_RSHIFT)
#define VHKMOD_LCTRL  0x04
#define VHKMOD_RCTRL  0x08
#define VHKMOD_CTRL   (VHKMOD_LCTRL | VHKMOD_RCTRL)
#define VHKMOD_ALT    0x10

/* mouse buttons; a turn of the wheel arrives as a press and release */
enum vh_button {
    VH_BUTTON_NONE = 0,
    VH_BUTTON_LEFT,
    VH_BUTTON_MIDDLE,
    VH_BUTTON_RIGHT,
    VH_BUTTON_WHEELUP,
    VH_BUTTON_WHEELDOWN
};

typedef struct {
    int sym;        /* enum vh_key */
    int mod;        /* VHKMOD_* */
    int unicode;    /* the character the key gives with shift and the
                     * keyboard layout applied, or 0; ctrl and alt are not
                     * applied */
} vh_keysym;

typedef struct vh_input {
    int type;       /* enum vh_event_type */
    struct { vh_keysym keysym; } key;
    struct { int button; int x, y; } button;
    struct {
        int x, y;
        int xrel, yrel;
        int left_down;  /* the left button is held */
    } motion;
    struct { int code; void *data1; } user;
    struct { int w, h; } resize;
} vh_input;

#endif
