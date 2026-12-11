#if !defined(RUINENGLASS_AUDIO_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

struct playing_sound
{
    v2 CurrentVolume; // NOTE: Includes channels
    v2 dCurrentVolume; // NOTE: Includes channels
    v2 TargetVolume; // NOTE: Get to volume at that pointer

    f32 dSample;

    sound_id ID;
    // NOTE: Like a playcursor, as to not play them again when copying
    // into output buffer! Queue these things ahead of time requires a
    // negative number.
    f32 SamplesPlayed;
    playing_sound *Next;
};

struct audio_state
{
    memory_arena *PermArena;
    playing_sound *FirstPlayingSound;
    playing_sound *FirstFreePlayingSound;

    v2 MasterVolume;
};

#define RUINENGLASS_AUDIO_H
#endif
