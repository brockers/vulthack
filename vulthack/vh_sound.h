/* NetHack may be freely redistributed.  See license for details. */
/* Copyright (c) Jaakko Peltonen, 2000				  */
/* Copyright (c) Daniel Thaler, 2006				  */

#ifndef _vh_sound_h_
#define _vh_sound_h_

#include <SDL3_mixer/SDL_mixer.h>


#define V_MAX_CACHED_SOUNDS 40


/* Event sound types */
enum vh_event_sound {
    V_EVENT_SOUND_TYPE_NONE = 0,
    V_EVENT_SOUND_TYPE_SND,
    V_EVENT_SOUND_TYPE_MUS,
    V_EVENT_SOUND_TYPE_RANDOM_SONG,
    V_EVENT_SOUND_TYPE_CD_AUDIO,
};


typedef struct {
    char * searchpattern;
    int soundtype;
    char * filename;
} vh_event_sound;


typedef struct {
    MIX_Audio *chunk;
    char * filename;
} vh_cached_sound;


extern void vh_init_sound(void);
extern void vh_play_ambient_sound(int force_play);
extern void vh_play_event_sound(const char *);
extern void vh_stop_music(void);


extern vh_cached_sound * vh_cached_sounds;
extern vh_event_sound ** vh_event_sounds;
extern int vh_n_event_sounds;
extern int vh_n_background_songs;


#endif
