/*
 * A stand-in for <SDL.h>, for the unit tests only.
 *
 * The files under test never call SDL; they only meet its types inside
 * struct window.  These declarations let them compile where SDL's headers
 * are not installed, and make sure a test cannot call SDL by accident.
 */
#ifndef VULTURES_TEST_SDL_STUB_H
#define VULTURES_TEST_SDL_STUB_H

#include <stdint.h>

typedef uint32_t Uint32;
typedef struct SDL_Surface SDL_Surface;
typedef union SDL_Event SDL_Event;

#endif
