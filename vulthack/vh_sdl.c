/* Copyright (c) Jaakko Peltonen, 2000				  */
/* NetHack may be freely redistributed.  See license for details. */

/*-------------------------------------------------------------------
 vh_sdl.c : SDL API calls for Vulthack windowing system.
 Requires SDL 3.
-------------------------------------------------------------------*/

#include <stdio.h>
#include <stdlib.h>
#ifndef WIN32
#include <unistd.h>
#endif
#include <stdarg.h>
#include <SDL3/SDL.h>
#include "vh_gen.h"
#include "vh_gfl.h"
#include "vh_win.h"
#include "vh_sdl.h"
#include "vh_main.h"
#include "vh_sound.h"
#include "vh_mou.h"
#include "vh_opt.h"
#include "vh_tile.h"
#include "vh_map.h"
#include "vh_util.h"


/*
 * How the picture gets to the display:
 *
 * The interface draws into vh_screen, a surface in memory that has the
 * size of the game's screen (the width and height options).  That is
 * copied into a texture of the same size, which the renderer scales to
 * the window, keeping its proportions.  So the window can be any size,
 * maximized or fullscreen, and the game's screen stays what it was: a
 * larger window shows a larger picture, not more of the map.
 *
 * Mouse positions are converted back to positions on the game's screen
 * before anything else sees them.
 */

static int have_mouse_focus = 1;

static SDL_Window *vh_window = NULL;
static SDL_Renderer *vh_renderer = NULL;
static SDL_Texture *vh_texture = NULL;

/* Graphics objects */
SDL_Surface *vh_screen;             /* Graphics surface */


static void vh_handle_global_event(vh_input * event);
static void vh_handle_quit(void);
static void vh_present(void);


/* convert a key press so that nethack can use it */
int vh_convertkey(vh_keysym * keysym)
{
    int numpad = 0;
    int ch = vh_convert_key(keysym, &numpad);

    /* make sure the keypad and arrow keys work no matter which options are set */
    if (numpad)
        return vh_numpad_to_hjkl(numpad, keysym->mod & VHKMOD_SHIFT);

    return ch;
}


/* is the mouse pointer over the game's window? */
int vh_mouse_in_window(void)
{
    return have_mouse_focus;
}


int vh_left_shift_held(void)
{
    return (SDL_GetModState() & SDL_KMOD_LSHIFT) != 0;
}


/* SDL's name for a key -> ours */
static int vh_key_from_sdl(SDL_Keycode key)
{
    switch (key)
    {
        case SDLK_BACKSPACE:   return VHK_BACKSPACE;
        case SDLK_TAB:         return VHK_TAB;
        case SDLK_RETURN:      return VHK_RETURN;
        case SDLK_ESCAPE:      return VHK_ESCAPE;
        case SDLK_SPACE:       return VHK_SPACE;
        case SDLK_UP:          return VHK_UP;
        case SDLK_DOWN:        return VHK_DOWN;
        case SDLK_LEFT:        return VHK_LEFT;
        case SDLK_RIGHT:       return VHK_RIGHT;
        case SDLK_HOME:        return VHK_HOME;
        case SDLK_END:         return VHK_END;
        case SDLK_PAGEUP:      return VHK_PAGEUP;
        case SDLK_PAGEDOWN:    return VHK_PAGEDOWN;
        case SDLK_KP_1:        return VHK_KP1;
        case SDLK_KP_2:        return VHK_KP2;
        case SDLK_KP_3:        return VHK_KP3;
        case SDLK_KP_4:        return VHK_KP4;
        case SDLK_KP_6:        return VHK_KP6;
        case SDLK_KP_7:        return VHK_KP7;
        case SDLK_KP_8:        return VHK_KP8;
        case SDLK_KP_9:        return VHK_KP9;
        case SDLK_KP_0:        return VHK_KP0;
        case SDLK_KP_5:        return VHK_KP5;
        case SDLK_KP_PLUS:     return VHK_KP_PLUS;
        case SDLK_KP_MINUS:    return VHK_KP_MINUS;
        case SDLK_KP_MULTIPLY: return VHK_KP_MULTIPLY;
        case SDLK_KP_DIVIDE:   return VHK_KP_DIVIDE;
        case SDLK_KP_PERIOD:   return VHK_KP_PERIOD;
        case SDLK_KP_ENTER:    return VHK_KP_ENTER;
        case SDLK_F1:          return VHK_F1;
        case SDLK_F2:          return VHK_F2;
        case SDLK_F3:          return VHK_F3;
        case SDLK_F4:          return VHK_F4;
        case SDLK_F5:          return VHK_F5;
        case SDLK_F6:          return VHK_F6;
        case SDLK_F11:         return VHK_F11;
        case SDLK_F12:         return VHK_F12;
        case SDLK_NUMLOCKCLEAR: return VHK_NUMLOCK;
        case SDLK_CAPSLOCK:    return VHK_CAPSLOCK;
        case SDLK_LSHIFT:      return VHK_LSHIFT;
        case SDLK_RSHIFT:      return VHK_RSHIFT;
        case SDLK_LCTRL:       return VHK_LCTRL;
        case SDLK_RCTRL:       return VHK_RCTRL;
        case SDLK_LALT:        return VHK_LALT;
        case SDLK_RALT:        return VHK_RALT;
        case SDLK_LGUI:        return VHK_LGUI;
        case SDLK_RGUI:        return VHK_RGUI;
        case SDLK_MODE:        return VHK_MODE;
        case SDLK_PRINTSCREEN: return VHK_PRINT;
        case SDLK_SYSREQ:      return VHK_SYSREQ;
        case SDLK_APPLICATION: return VHK_COMPOSE;
        default: break;
    }

    /* a key that makes a character is known by that character */
    if (key >= 0x20 && key < 0x7f)
        return (int) key;

    return VHK_OTHER;
}


static void vh_keysym_from_sdl(const SDL_KeyboardEvent *in, vh_keysym *out)
{
    SDL_Keycode ch;

    out->sym = vh_key_from_sdl(in->key);

    out->mod = 0;
    if (in->mod & SDL_KMOD_LSHIFT) out->mod |= VHKMOD_LSHIFT;
    if (in->mod & SDL_KMOD_RSHIFT) out->mod |= VHKMOD_RSHIFT;
    if (in->mod & SDL_KMOD_LCTRL)  out->mod |= VHKMOD_LCTRL;
    if (in->mod & SDL_KMOD_RCTRL)  out->mod |= VHKMOD_RCTRL;
    if (in->mod & SDL_KMOD_ALT)    out->mod |= VHKMOD_ALT;

    /* the character this key gives in the keyboard's layout, with shift,
     * caps lock and the like applied, but not ctrl or alt */
    ch = SDL_GetKeyFromScancode(in->scancode,
            in->mod & ~(SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI), false);

    out->unicode = 0;
    if (ch == SDLK_RETURN || ch == SDLK_TAB || ch == SDLK_BACKSPACE ||
        ch == SDLK_ESCAPE || (ch >= 0x20 && ch < 0x7f))
        out->unicode = (int) ch;
    else
        /* SDL has names of their own for the keys of the keypad */
        out->unicode = vh_keypad_char(out->sym);
}


/* a position in the window -> one on the game's screen */
static int vh_clip(float pos, int size)
{
    int p = (int) pos;

    if (p < 0)
        return 0;
    if (p >= size)
        return size - 1;
    return p;
}


/* Turn an event from SDL into one of ours.  What only concerns the window
 * itself is dealt with here, and leaves the event's type VH_NOEVENT. */
static void vh_translate_event(SDL_Event *in, vh_input *out)
{
    static vh_wheel vh_wheel_state;
    int steps;

    memset(out, 0, sizeof(*out));
    out->type = VH_NOEVENT;

    /* positions come in as positions in the window */
    if (vh_renderer)
        SDL_ConvertEventToRenderCoordinates(vh_renderer, in);

    switch (in->type)
    {
        case SDL_EVENT_QUIT:
            vh_handle_quit();
            break;

        case SDL_EVENT_WINDOW_EXPOSED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            vh_present();
            break;

        case SDL_EVENT_WINDOW_MOUSE_ENTER:
            have_mouse_focus = 1;
            break;

        case SDL_EVENT_WINDOW_MOUSE_LEAVE:
            have_mouse_focus = 0;
            break;

        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            out->type = (in->type == SDL_EVENT_KEY_DOWN) ? VH_KEYDOWN : VH_KEYUP;
            vh_keysym_from_sdl(&in->key, &out->key.keysym);
            break;

        case SDL_EVENT_MOUSE_MOTION:
            out->type = VH_MOUSEMOTION;
            out->motion.x = vh_clip(in->motion.x, vh_screen->w);
            out->motion.y = vh_clip(in->motion.y, vh_screen->h);
            out->motion.xrel = (int) in->motion.xrel;
            out->motion.yrel = (int) in->motion.yrel;
            out->motion.left_down = (in->motion.state & SDL_BUTTON_LMASK) != 0;
            break;

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            out->button.button =
                (in->button.button == SDL_BUTTON_LEFT)   ? VH_BUTTON_LEFT :
                (in->button.button == SDL_BUTTON_RIGHT)  ? VH_BUTTON_RIGHT :
                (in->button.button == SDL_BUTTON_MIDDLE) ? VH_BUTTON_MIDDLE :
                                                           VH_BUTTON_NONE;
            if (out->button.button == VH_BUTTON_NONE)
                break;
            out->type = (in->type == SDL_EVENT_MOUSE_BUTTON_DOWN) ?
                            VH_MOUSEBUTTONDOWN : VH_MOUSEBUTTONUP;
            out->button.x = vh_clip(in->button.x, vh_screen->w);
            out->button.y = vh_clip(in->button.y, vh_screen->h);
            break;

        case SDL_EVENT_MOUSE_WHEEL:
            /* a turn of the wheel by one notch is a click of a button of
             * its own; touchpads and fine wheels report a notch in parts */
            steps = vh_wheel_steps(&vh_wheel_state, in->wheel.y);
            if (steps == 0)
                break;
            out->type = VH_MOUSEBUTTONUP;
            out->button.button = (steps > 0) ? VH_BUTTON_WHEELUP : VH_BUTTON_WHEELDOWN;
            out->button.x = vh_clip(in->wheel.mouse_x, vh_screen->w);
            out->button.y = vh_clip(in->wheel.mouse_y, vh_screen->h);
            break;

        case SDL_EVENT_USER:
            out->type = VH_TIMEREVENT;
            out->user.data1 = in->user.data1;
            break;

        default:
            break;
    }
}


/* Get the next event.  Mouse movements that have piled up are skipped: only
 * the last of them counts.  Returns 0 if there is none (and wait is 0). */
static int vh_next_event(vh_input * event, int wait)
{
    SDL_Event in, polled;
    int have = 0;

    while (SDL_PollEvent(&polled))
    {
        in = polled;
        have = 1;
        if (in.type != SDL_EVENT_MOUSE_MOTION)
            break;
    }

    if (!have)
    {
        if (!wait || !SDL_WaitEvent(&in))
        {
            event->type = VH_NOEVENT;
            return 0;
        }
    }

    vh_translate_event(&in, event);
    vh_handle_global_event(event);

    return 1;
}


static Uint32 vh_timer_callback(void *param, SDL_TimerID id, Uint32 interval)
{
    SDL_Event event;

    (void) id;

    SDL_zero(event);
    event.type = SDL_EVENT_USER;
    event.user.data1 = param;

    SDL_PushEvent(&event);

    return interval;
}


void vh_wait_event(vh_input * event, int wait_timeout)
{
    int done = 0;
    SDL_TimerID sleeptimer = 0;

    if (wait_timeout > 0)
        sleeptimer = SDL_AddTimer(wait_timeout, vh_timer_callback, NULL);

    while (!done)
    {
        if (!vh_next_event(event, 1))
            continue;

        if (event->type == VH_KEYDOWN ||
            event->type == VH_MOUSEBUTTONDOWN ||
            event->type == VH_MOUSEBUTTONUP ||
            /* send timer events only while the mouse is in the window */
            (event->type == VH_TIMEREVENT && have_mouse_focus) ||
            event->type == VH_MOUSEMOTION)
            done = 1;
    }

    if (sleeptimer)
        SDL_RemoveTimer(sleeptimer);
}



int vh_poll_event(vh_input * event)
{
    for (;;)
    {
        if (!vh_next_event(event, 0))
            /* no events queued */
            return 0;

        if (event->type == VH_KEYDOWN ||
            event->type == VH_MOUSEBUTTONDOWN ||
            event->type == VH_MOUSEBUTTONUP ||
            event->type == VH_MOUSEMOTION)
            /* an interesting event, leave the loop */
            return 1;

        /* else: an uninteresting event, like those handled in vh_handle_global_event */
    }
}


/* wait for an input event, but stop waiting after wait_timeout milliseconds */
void vh_wait_input(vh_input * event, int wait_timeout)
{
    int done = 0;
    SDL_TimerID sleeptimer = 0;

    if (wait_timeout > 0)
        sleeptimer = SDL_AddTimer(wait_timeout, vh_timer_callback, NULL);

    /* loop until we have an interesting event */
    while (!done)
    {
        if (!vh_next_event(event, 1))
            continue;

        if (event->type == VH_KEYDOWN ||
            event->type == VH_MOUSEBUTTONUP ||
            event->type == VH_TIMEREVENT)
            done = 1;
    }

    if (sleeptimer)
        SDL_RemoveTimer(sleeptimer);
}




void vh_wait_key(vh_input * event)
{
    int done = 0;

    while (!done)
    {
        if (!vh_next_event(event, 1))
            continue;

        if (event->type == VH_KEYDOWN)
            done = 1;
    }
}



static void vh_sdl_error(const char *file, int line, const char *what)
{
	vh_write_log(V_LOG_ERROR, file, line, "%s: %s\n", what, SDL_GetError());
}


/* Every change of the game's screen size, or to and from fullscreen, goes
 * through here.  Returns the new screen, or NULL. */
static SDL_Surface *vh_set_video_mode(int width, int height, int fullscreen)
{
    SDL_Surface *screen;
    SDL_Texture *texture;

    if (!vh_window)
    {
        if (!SDL_CreateWindowAndRenderer(vh_version_id(), width, height,
                SDL_WINDOW_RESIZABLE | (fullscreen ? SDL_WINDOW_FULLSCREEN : 0),
                &vh_window, &vh_renderer))
        {
            vh_sdl_error(__FILE__, __LINE__, "Could not create the window");
            return NULL;
        }
    }
    else
    {
        SDL_SetWindowFullscreen(vh_window, fullscreen != 0);

        /* a window gets the size of the new screen; the player can make it
         * larger or smaller afterwards */
        if (!fullscreen && (!vh_screen || vh_screen->w != width || vh_screen->h != height))
            SDL_SetWindowSize(vh_window, width, height);
    }

    if (vh_screen && vh_texture && vh_screen->w == width && vh_screen->h == height)
        return vh_screen;

    screen = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_XRGB8888);
    texture = SDL_CreateTexture(vh_renderer, SDL_PIXELFORMAT_XRGB8888,
                                SDL_TEXTUREACCESS_STREAMING, width, height);
    if (!screen || !texture)
    {
        vh_sdl_error(__FILE__, __LINE__, "Could not create the screen");
        if (screen) SDL_DestroySurface(screen);
        if (texture) SDL_DestroyTexture(texture);
        return NULL;
    }

    if (vh_screen) SDL_DestroySurface(vh_screen);
    if (vh_texture) SDL_DestroyTexture(vh_texture);
    vh_screen = screen;
    vh_texture = texture;

    SDL_SetSurfaceBlendMode(vh_screen, SDL_BLENDMODE_NONE);
    SDL_SetTextureBlendMode(vh_texture, SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(vh_texture, SDL_SCALEMODE_LINEAR);

    /* the picture is scaled to the window, keeping its proportions */
    SDL_SetRenderLogicalPresentation(vh_renderer, width, height,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);

    return vh_screen;
}


void vh_set_screensize(void)
{
    vh_clamp_window_size(&vh_opts.width, &vh_opts.height);

    if (!vh_set_video_mode(vh_opts.width, vh_opts.height, vh_opts.fullscreen))
        return;

    vh_win_resize(vh_opts.width, vh_opts.height);
}


/* the window is being closed */
static void vh_handle_quit(void)
{
    static int quitting = 0;

    if (quitting)
        return;

    /* prevent recursive quit dialogs... */
    quitting++;

    /* exit gracefully */
    if (program_state.gameover)
    {
        /* assume the user really meant this, as the game is already over... */
        /* to make sure we still save bones, just set stop printing flag */
        program_state.stopprint++;
        /* and send keyboard input as if user pressed ESC */
        vh_eventstack_add('\033', -1, -1, V_RESPOND_POSKEY);
    }
    else if (!program_state.something_worth_saving)
    {
        /* User exited before the game started, e.g. during splash display */
        /* Just get out. */
        vh_bail(NULL);
    }
    else
    {
        switch (vh_yn_function("Save and quit?", "yn", 'n'))
        {
            case 'y':
                vh_eventstack_add('y', -1 , -1, V_RESPOND_CHARACTER);
                dosave();
                break;
            case 'n':
                vh_eventstack_add('\033', -1, -1, V_RESPOND_CHARACTER);
                break;
            default:
                break;
        }
    }
    quitting--;
}


/* redraw the map with or without the object highlight */
static void vh_redraw_highlight(void)
{
    /* set the max clipping rect */
    vh_map_force_redraw();

    vh_draw_windows(vh_get_window(0));

    /* the mouse got painted over, restore it */
    vh_mouse_draw();

    /* bring the buffer onto the screen */
    vh_refresh_window_region();

    /* make sure no after-images of the mouse are left over */
    vh_mouse_restore_bg();
}


/* what every event loop does with an event, whichever window is open */
static void vh_handle_global_event(vh_input * event)
{
    switch (event->type)
    {
        case VH_MOUSEMOTION:
            vh_set_mouse_pos(event->motion.x, event->motion.y);
            break;

        case VH_KEYDOWN:
            if (event->key.keysym.sym == VHK_RETURN && (event->key.keysym.mod & VHKMOD_ALT))
            {
                /* toggle fullscreen with alt + enter */
                vh_opts.fullscreen = !vh_opts.fullscreen;
                vh_set_screensize();
                vh_present();
                event->type = VH_NOEVENT; /* we don't want to leave the event loop for this */
                return;
            }
            else if(event->key.keysym.sym == VHK_SYSREQ ||
                    event->key.keysym.sym == VHK_PRINT ||
                    event->key.keysym.sym == VHK_F12)
            {
                vh_save_screenshot();
                event->type = VH_NOEVENT; /* we don't want to leave the event loop for this */
                return;
            }
            /* magic tileconfig reload key */
            else if (event->key.keysym.sym == VHK_F11 &&
                     (event->key.keysym.mod & VHKMOD_ALT) &&
                     (event->key.keysym.mod & VHKMOD_SHIFT))
            {
                vh_unload_gametiles();
                vh_load_gametiles();
                vh_map_force_redraw();
                vh_draw_windows(vh_get_window(0));
                pline("tileconfig reloaded!");
            }

            /* object highlight */
            if (vh_map_highlight_objects == 0 &&
                ((event->key.keysym.mod & VHKMOD_RCTRL) ||
                 event->key.keysym.sym == VHK_RCTRL))
            {
                vh_map_highlight_objects = 1;
                vh_redraw_highlight();
            }

            break;

        case VH_KEYUP:
            if (vh_map_highlight_objects == 1)
            {
                vh_map_highlight_objects = 0;
                vh_redraw_highlight();
            }
            break;

        default:
            break;
    }
}


void vh_enter_graphics_mode()
{
#ifndef WIN32
    /* An installation for several players runs with the group that owns
     * the score file and the saved games.  SDL loads any library that
     * certain variables name, which would let a player run code of their
     * own with that group.  This is the first use of SDL, and SDL looks at
     * the variables at its first use. */
    if (getgid() != getegid() || getuid() != geteuid())
        vh_env_drop_libraries();
#endif

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        vh_sdl_error(__FILE__, __LINE__, "Could not initialize SDL");
        exit(1);
    }

    atexit(SDL_Quit);

    vh_clamp_window_size(&vh_opts.width, &vh_opts.height);
    vh_screen = vh_set_video_mode(vh_opts.width, vh_opts.height, vh_opts.fullscreen);

    /* no screen: maybe the configured size didn't work */
    if (!vh_screen) {
        vh_sdl_error(__FILE__, __LINE__, "Failed to set the configured screen size, trying to fall back to 800x600 windowed");
        vh_opts.width = 800;
        vh_opts.height = 600;
        vh_opts.fullscreen = 0;
        vh_screen = vh_set_video_mode(800, 600, 0);
    }

    /* still no screen: nothing more to be done */
    if (!vh_screen)
    {
        vh_sdl_error(__FILE__, __LINE__, "Could not initialize the screen");
        exit(1);
    }

    /* Don't show double cursor */
    SDL_HideCursor();

    if (vh_opts.play_effects || vh_opts.play_music)
        vh_init_sound();
}



void vh_exit_graphics_mode(void)
{
    SDL_ShowCursor();

    vh_stop_music();
    SDL_Quit();
}


/* show the texture in the window */
static void vh_present(void)
{
    if (!vh_renderer || !vh_texture)
        return;

    SDL_SetRenderDrawColor(vh_renderer, 0, 0, 0, 255);
    SDL_RenderClear(vh_renderer);
    SDL_RenderTexture(vh_renderer, vh_texture, NULL, NULL);
    SDL_RenderPresent(vh_renderer);
}


void vh_refresh_region
(
    int x1, int y1, 
    int x2, int y2 
)
{
    SDL_Rect rect;

    /* the screen can have changed size since the region was marked */
    x1 = (x1 >= vh_screen->w) ? vh_screen->w - 1 : x1;
    y1 = (y1 >= vh_screen->h) ? vh_screen->h - 1 : y1;

    /* Clip edges */
    rect.x = (x1 < 0) ? 0 : x1;
    rect.y = (y1 < 0) ? 0 : y1;
    rect.w = ((x2 >= vh_screen->w) ? vh_screen->w - 1 : x2) - rect.x + 1;
    rect.h = ((y2 >= vh_screen->h) ? vh_screen->h - 1 : y2) - rect.y + 1;

    if (rect.w <= 0 || rect.h <= 0)
        return;

    SDL_UpdateTexture(vh_texture, &rect,
                      (Uint8 *) vh_screen->pixels + rect.y * vh_screen->pitch + rect.x * 4,
                      vh_screen->pitch);
    vh_present();
}



void vh_refresh(void)
{
    SDL_UpdateTexture(vh_texture, NULL, vh_screen->pixels, vh_screen->pitch);
    vh_present();
}
