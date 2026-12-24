/* Copyright (c) Jaakko Peltonen, 2000				  */
/* NetHack may be freely redistributed.  See license for details. */

#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>


#include "vh_win.h"
#include "vh_gen.h"
#include "vh_sound.h"
#include "vh_opt.h"

/*******************************************************************/


/* the table of event sounds is in vh_optparse.c */
int vh_sound_inited = 0;


/* Sound effects objects */
vh_cached_sound * vh_cached_sounds;
int                  vh_oldest_cached_sound = 0;

/* Music objects */
static MIX_Mixer *vh_mixer = NULL;
static MIX_Track *vh_music_track = NULL;
static MIX_Audio *vh_current_music = NULL;

/*******************************************************************/

static void vh_play_song(const char * midifilename);

static void vh_play_sound(const char * wavefilename);
static int vh_is_music_playing(void);

/*******************************************************************/


void vh_init_sound(void)
{
    int i;

    if (vh_sound_inited)
        return;

    if (!MIX_Init())
    {
        /* init failed */
        vh_opts.play_effects = 0;
        vh_opts.play_music = 0;
        vh_sound_inited = 0;
        return;
    }

    /* the system's default output, in whatever format it prefers */
    vh_mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if (!vh_mixer)
    {
        vh_write_log(V_LOG_NOTE, __FILE__, __LINE__, "No sound: %s\n", SDL_GetError());
        MIX_Quit();
        vh_opts.play_effects = 0;
        vh_opts.play_music = 0;
        vh_sound_inited = 0;
        return;
    }

    /* one track for music; sound effects each get one while they play */
    vh_music_track = MIX_CreateTrack(vh_mixer);

    /* Create the sound cache */
    vh_cached_sounds = vh_xcalloc(V_MAX_CACHED_SOUNDS, sizeof(vh_cached_sound));
    for (i = 0; i < V_MAX_CACHED_SOUNDS; i++)
    {
        vh_cached_sounds[i].chunk = NULL;
        vh_cached_sounds[i].filename = NULL;
    }

    vh_sound_inited = 1;
}



/* tries to play a sound matching the given str */
void vh_play_event_sound(const char * str)
{
    /* which sound that is, is decided in vh_optparse.c */
    const vh_event_sound *sound = vh_event_sound_find(str);

    if (!sound)
        return;

    switch (sound->soundtype)
    {
        case V_EVENT_SOUND_TYPE_SND:
            vh_play_sound(sound->filename);
            break;

        case V_EVENT_SOUND_TYPE_MUS:
            vh_play_song(sound->filename);
            break;

        case V_EVENT_SOUND_TYPE_CD_AUDIO:
            /* music from a CD: no longer supported */
            break;

        case V_EVENT_SOUND_TYPE_RANDOM_SONG:
            vh_play_ambient_sound(1);
            break;
    }
}


void vh_play_ambient_sound(int force_play)
{
    int k;
    char tempbuffer[256];

    if ((!force_play) && (vh_is_music_playing()))
        return;

    if (force_play)
        vh_stop_music();

    /* a sound configuration need not have any */
    if (vh_n_background_songs <= 0)
        return;

    k = (rand() >> 4) % vh_n_background_songs;

    vh_background_song_name(tempbuffer, sizeof(tempbuffer), k);
    vh_play_event_sound(tempbuffer);
}


static void vh_play_song(const char * midifilename)
{
    if (!vh_opts.play_music || !vh_music_track)
        return;

    vh_stop_music();

    vh_current_music = MIX_LoadAudio(vh_mixer, midifilename, false);
    if (!vh_current_music)
    {
        vh_write_log(V_LOG_NOTE, __FILE__, __LINE__, "Could not load %s: %s\n",
                     midifilename, SDL_GetError());
        return;
    }

    MIX_SetTrackAudio(vh_music_track, vh_current_music);
    MIX_PlayTrack(vh_music_track, 0);
}



static void vh_play_sound(const char * wavefilename)
{
    int i;
    int sound_exists;
    MIX_Audio *chunk = NULL;

    if (!vh_opts.play_effects || !vh_mixer) return;

    /* Check if the sound exists in the sound cache */
    sound_exists = 0;
    for (i = 0; i < V_MAX_CACHED_SOUNDS; i++)
        if ((vh_cached_sounds[i].filename) &&
            (strcmp(wavefilename, vh_cached_sounds[i].filename) == 0))
        {
            sound_exists = 1;
            chunk = vh_cached_sounds[i].chunk;
            break;
        }

    if (!sound_exists)
    {
        i = vh_oldest_cached_sound;

        if (vh_cached_sounds[i].filename)
            free(vh_cached_sounds[i].filename);

        if (vh_cached_sounds[i].chunk)
            MIX_DestroyAudio(vh_cached_sounds[i].chunk);

        vh_cached_sounds[i].filename = vh_xstrdup(wavefilename);

        vh_cached_sounds[i].chunk = MIX_LoadAudio(vh_mixer, wavefilename, true);
        chunk = vh_cached_sounds[i].chunk;

        vh_oldest_cached_sound++;
        if (vh_oldest_cached_sound >= V_MAX_CACHED_SOUNDS)
            vh_oldest_cached_sound = 0;
    }

    /* Play sound */
    vh_write_log(V_LOG_DEBUG, __FILE__, __LINE__, "Playing file %s\n", wavefilename);
    if (chunk)
        MIX_PlayAudio(vh_mixer, chunk);
}


void vh_stop_music(void)
{
    if (vh_music_track)
    {
        MIX_StopTrack(vh_music_track, 0);
        MIX_SetTrackAudio(vh_music_track, NULL);
    }

    if (vh_current_music)
        MIX_DestroyAudio(vh_current_music);
    vh_current_music = NULL;
}



static int vh_is_music_playing(void)
{
    return vh_music_track && MIX_TrackPlaying(vh_music_track);
}
