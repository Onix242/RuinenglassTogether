/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "ruinenglass_audio.h"

internal playing_sound *
PlaySound(audio_state *AudioState, sound_id SoundID)
{
    TIMED_FUNCTION();

    if(!AudioState->FirstFreePlayingSound)
    {
        AudioState->FirstFreePlayingSound = PushStruct(AudioState->PermArena, playing_sound);
        AudioState->FirstFreePlayingSound->Next = 0;
    }

    playing_sound *PlayingSound = AudioState->FirstFreePlayingSound;
    AudioState->FirstFreePlayingSound = PlayingSound->Next;

    PlayingSound->SamplesPlayed = 0;
    // TODO: Should these default to 0.5f/0.5f for centered?
    PlayingSound->CurrentVolume = PlayingSound->TargetVolume = V2(1.0f, 1.0f);
    PlayingSound->dCurrentVolume = V2(0, 0);
    PlayingSound->ID = SoundID;
    PlayingSound->dSample = 1.0f;

    PlayingSound->Next = AudioState->FirstPlayingSound;
    AudioState->FirstPlayingSound = PlayingSound;

    return(PlayingSound);
}

internal void
ChangeVolume(audio_state *AudioState, playing_sound *Sound, f32 FadeDurationInSeconds, v2 Volume)
{
    if(Sound)
    {
        if(FadeDurationInSeconds <= 0.0f)
        {
            Sound->CurrentVolume = Sound->TargetVolume = Volume;
        }
        else
        {
            f32 OneOverFade = 1.0f / FadeDurationInSeconds;
            Sound->TargetVolume = Volume;
            Sound->dCurrentVolume = OneOverFade*(Sound->TargetVolume - Sound->CurrentVolume);
        }
    }
}

internal void
ChangePitch(audio_state *AudioState, playing_sound *Sound, f32 dSample)
{
    if(Sound)
    {
        Sound->dSample = dSample;
    }
}

internal void
OutputPlayingSounds(audio_state *AudioState,
                    game_sound_output_buffer *SoundBuffer, game_assets *Assets,
                    memory_arena *TempArena)
{    
    TIMED_FUNCTION();

    temporary_memory MixerMemory = BeginTemporaryMemory(TempArena);

    Assert((SoundBuffer->SampleCount & 3) == 0);
    u32 ChunkCount = SoundBuffer->SampleCount / 4;

    // TODO: Should this be cleared? Is it faster?
    // NOTE: Could have been an array too!
    __m128 *RealChannel0 = PushArray(TempArena, __m128, ChunkCount, AlignNoClear(16));
    __m128 *RealChannel1 = PushArray(TempArena, __m128, ChunkCount, AlignNoClear(16));

    f32 SecondsPerSample = 1.0f / (f32)SoundBuffer->SamplesPerSecond;
#define AudioStateOutputChannelCount 2

    __m128 One = _mm_set1_ps(1.0f);
    __m128 Zero = _mm_set1_ps(0.0f);

    // NOTE: Clear out the mixer channels
    {
        __m128 *Dest0 = RealChannel0;
        __m128 *Dest1 = RealChannel1;
        forN(u32, SampleIndex, ChunkCount)
        {
            _mm_store_ps((float *)Dest0++, Zero);
            _mm_store_ps((float *)Dest1++, Zero);
        }
    }

    // NOTE: Sum all sounds NOTE: Before pointer was to the playing
    // sound, now pointer that points to the location that points to
    // the playing sound. The slot, the place that holds the pointer!
    for(playing_sound **PlayingSoundPtr = &AudioState->FirstPlayingSound;
        *PlayingSoundPtr;
        )
    {
        // NOTE: Snap Next pointer earlier to protect against having
        // freed screw up iteration.
        playing_sound *PlayingSound = *PlayingSoundPtr;
        b32 SoundFinished = false;

        u32 TotalChunksToMix = ChunkCount;
        __m128 *Dest0 = RealChannel0;
        __m128 *Dest1 = RealChannel1;

        while(TotalChunksToMix && !SoundFinished)
        {
            loaded_sound *LoadedSound = GetSound(Assets, PlayingSound->ID);
            if(LoadedSound)
            {
                sound_id NextSoundInChain = GetNextSoundInChain(Assets, PlayingSound->ID, SoundFinished);
                //sound_id *LoopSoundID = &PlayingSound->ID;
                PrefetchSound(Assets, NextSoundInChain);

                v2 Volume = PlayingSound->CurrentVolume;
                v2 dVolume = SecondsPerSample*PlayingSound->dCurrentVolume;
                v2 dVolumeChunk = 4.0f*dVolume;
                // TODO: Accuracy of samples played in calcs in 1.9f version!
                f32 dSample = PlayingSound->dSample;
                f32 dSampleChunk = 4.0f*dSample;

                // STUDY: Volume per sample sin/cos in the middle isn't ideal for constant power panning
                // NOTE: Channel 0
                __m128 MasterVolume0 = _mm_set1_ps(AudioState->MasterVolume.E[0]);
                __m128 Volume0 = _mm_setr_ps(Volume.E[0] + 0.0f*dVolume.E[0],
                                             Volume.E[0] + 1.0f*dVolume.E[0],
                                             Volume.E[0] + 2.0f*dVolume.E[0],
                                             Volume.E[0] + 3.0f*dVolume.E[0]);
                __m128 dVolume0 = _mm_set1_ps(dVolume.E[0]);
                __m128 dVolumeChunk0 = _mm_set1_ps(dVolumeChunk.E[0]);

                // NOTE: Channel 1
                __m128 MasterVolume1 = _mm_set1_ps(AudioState->MasterVolume.E[1]);
                __m128 Volume1 = _mm_setr_ps(Volume.E[1] + 0.0f*dVolume.E[1],
                                             Volume.E[1] + 1.0f*dVolume.E[1],
                                             Volume.E[1] + 2.0f*dVolume.E[1],
                                             Volume.E[1] + 3.0f*dVolume.E[1]);
                __m128 dVolume1 = _mm_set1_ps(dVolume.E[1]);
                __m128 dVolumeChunk1 = _mm_set1_ps(dVolumeChunk.E[1]);

                Assert(PlayingSound->SamplesPlayed >= 0.0f);

                u32 ChunksToMix = TotalChunksToMix;
                f32 RealChunksRemainingInSound = 
                    (LoadedSound->SampleCount - RoundF32ToS32(PlayingSound->SamplesPlayed)) / dSampleChunk;
                u32 ChunksRemainingInSound = RoundF32ToS32(RealChunksRemainingInSound);
                // NOTE: Stopping early if we don't have enough
                // samples in the input buffer. Remember that to exit
                // appropriately.
                if(ChunksToMix > ChunksRemainingInSound)
                {
                    ChunksToMix = ChunksRemainingInSound;
                }

                // NOTE: Does not run on sample clock, it has its own dvolume!
                u32 VolumeEndsAt[AudioStateOutputChannelCount] = {};
                foreach(u32, ChannelIndex, VolumeEndsAt)
                {
                    if(dVolumeChunk.E[ChannelIndex] != 0.0f)
                    {
                        f32 DeltaVolume = (PlayingSound->TargetVolume.E[ChannelIndex] -
                                              Volume.E[ChannelIndex]);
                        u32 VolumeChunkCount = (u32)((DeltaVolume / dVolumeChunk.E[ChannelIndex]) + 0.5f);
                        if(ChunksToMix > VolumeChunkCount)
                        {
                            ChunksToMix = VolumeChunkCount;
                            VolumeEndsAt[ChannelIndex] = VolumeChunkCount;
                        }
                    }
                }

                // TODO: Handle stereo!
                f32 BeginSamplePosition = PlayingSound->SamplesPlayed;
                f32 EndSamplePosition = BeginSamplePosition + ChunksToMix*dSampleChunk;
                f32 LoopIndexC = (EndSamplePosition - BeginSamplePosition) / (f32)ChunksToMix;
                forN(u32, LoopIndex, ChunksToMix)
                {
                    // NOTE: Acculumating sample position was too inaccurate
                    f32 SamplePosition = BeginSamplePosition + LoopIndexC*(f32)LoopIndex;
                    // TODO: Move volume up here to explicit.
#if 1
                    // NOTE: Sequential sample moving by dSample does
                    // not mean we are moving by a whole sample at a
                    // time and could be more than one sample at time;
                    // sequentially where we are sampling from.
                    __m128 SamplePos = _mm_setr_ps(SamplePosition + 0.0f*dSample,
                                                   SamplePosition + 1.0f*dSample,
                                                   SamplePosition + 2.0f*dSample,
                                                   SamplePosition + 3.0f*dSample);
                    // NOTE: Positive numbers only!
                    __m128i SampleIndex = _mm_cvttps_epi32(SamplePos);
                    __m128 Frac = _mm_sub_ps(SamplePos, _mm_cvtepi32_ps(SampleIndex));

                    __m128 SampleValueF = _mm_setr_ps(LoadedSound->Samples[0][((s32 *)&SampleIndex)[0]],
                                                      LoadedSound->Samples[0][((s32 *)&SampleIndex)[1]],
                                                      LoadedSound->Samples[0][((s32 *)&SampleIndex)[2]],
                                                      LoadedSound->Samples[0][((s32 *)&SampleIndex)[3]]);
                    __m128 SampleValueC = _mm_setr_ps(LoadedSound->Samples[0][((s32 *)&SampleIndex)[0] + 1],
                                                      LoadedSound->Samples[0][((s32 *)&SampleIndex)[1] + 1],
                                                      LoadedSound->Samples[0][((s32 *)&SampleIndex)[2] + 1],
                                                      LoadedSound->Samples[0][((s32 *)&SampleIndex)[3] + 1]);

                    __m128 SampleValue = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(One, Frac), SampleValueF),
                                                    _mm_mul_ps(Frac, SampleValueC));
#else
                    __m128 SampleValue = _mm_setr_ps(LoadedSound->Samples[0][RoundF32ToS32(SamplePosition + 0.0f*dSample)],
                                                     LoadedSound->Samples[0][RoundF32ToS32(SamplePosition + 1.0f*dSample)],
                                                     LoadedSound->Samples[0][RoundF32ToS32(SamplePosition + 2.0f*dSample)],
                                                     LoadedSound->Samples[0][RoundF32ToS32(SamplePosition + 3.0f*dSample)]);
#endif

                    __m128 D0 = _mm_load_ps((float *)&Dest0[0]);
                    __m128 D1 = _mm_load_ps((float *)&Dest1[0]);

                    // NOTE: Multiply accumulate
                    D0 = _mm_add_ps(D0, _mm_mul_ps(_mm_mul_ps(MasterVolume0, Volume0), SampleValue));
                    D1 = _mm_add_ps(D1, _mm_mul_ps(_mm_mul_ps(MasterVolume1, Volume1), SampleValue));

                    _mm_store_ps((float *)&Dest0[0], D0);
                    _mm_store_ps((float *)&Dest1[0], D1);

                    ++Dest0;
                    ++Dest1;
                    Volume0 = _mm_add_ps(Volume0, dVolumeChunk0);
                    Volume1 = _mm_add_ps(Volume1, dVolumeChunk1);
                }

                PlayingSound->CurrentVolume.E[0] = ((f32 *)&Volume0)[0];
                PlayingSound->CurrentVolume.E[1] = ((f32 *)&Volume1)[1];
                foreach(u32, ChannelIndex, VolumeEndsAt)
                {
                    // NOTE: Check to stop any voluming ramping
                    if(ChunksToMix == VolumeEndsAt[ChannelIndex])
                    {
                        PlayingSound->CurrentVolume.E[ChannelIndex] =
                            PlayingSound->TargetVolume.E[ChannelIndex];
                        PlayingSound->dCurrentVolume.E[ChannelIndex] = 0.0f;
                    }
                }

                PlayingSound->SamplesPlayed = EndSamplePosition;
                Assert(TotalChunksToMix >= ChunksToMix);
                TotalChunksToMix -= ChunksToMix;

                if(ChunksToMix == ChunksRemainingInSound)
                {
                    if(IsValid(NextSoundInChain))
                    {
                        PlayingSound->ID = NextSoundInChain;
                        // NOTE: If it does not end at a sample
                        // boundary with a pitch-bend, otherwise would
                        // have been 0.
                        Assert(PlayingSound->SamplesPlayed >= LoadedSound->SampleCount);
                        PlayingSound->SamplesPlayed -= (f32)LoadedSound->SampleCount;
                        if(PlayingSound->SamplesPlayed < 0)
                        {
                            PlayingSound->SamplesPlayed = 0.0f;
                        }
                    }
                    else
                    {
                        SoundFinished = true;
                        //PlayingSound->ID = *LoopSoundID;
                    }
                }
            }
            else
            {
                // NOTE: Since we missed samples here, delay it until it is loaded.
                LoadSound(Assets, PlayingSound->ID);
                break;
            }
        }

        if(SoundFinished)
        {
            // NOTE: Were tracking who was pointing to this, now point
            // to whatever is pointing after. Replace pointer that we
            // were tracking with the next person. Already advances
            // the list
            *PlayingSoundPtr = PlayingSound->Next;
            // NOTE: Move to the free list.
            PlayingSound->Next = AudioState->FirstFreePlayingSound;
            AudioState->FirstFreePlayingSound = PlayingSound;
        }
        else
        {
            // NOTE: Previously was remembering who it pointed to,
            // whatever the thing that we are talking about, we just
            // needs its next pointer.
            PlayingSoundPtr = &PlayingSound->Next;
        }
        // NOTE: Continue on knowing that now the thing that is looked
        // at is already the next person in the list.
    }

    // NOTE: Convert to 16-bit
    {
        __m128 *Source0 = RealChannel0;
        __m128 *Source1 = RealChannel1;

        __m128i *SampleOut = (__m128i *)SoundBuffer->Samples;
        forN(u32, SampleIndex, ChunkCount)
        {
            __m128 S0 = _mm_load_ps((float *)Source0++);
            __m128 S1 = _mm_load_ps((float *)Source1++);

            __m128i L = _mm_cvtps_epi32(S0);
            __m128i R = _mm_cvtps_epi32(S1);

            /*
              NOTE: Structured input test
            L = _mm_setr_epi32(0xA0, 0xA1, 0xA2, 0xA3);
            R = _mm_setr_epi32(0xB0, 0xB1, 0xB2, 0xB3);
            */

            __m128i LR0 = _mm_unpacklo_epi32(L, R);
            __m128i LR1 = _mm_unpackhi_epi32(L, R);

            __m128i S01 = _mm_packs_epi32(LR0, LR1);

            *SampleOut++ = S01;
        }
    }

    EndTemporaryMemory(MixerMemory);
}

internal void
InitialiseAudioState(audio_state *AudioState, memory_arena *PermArena)
{
    AudioState->PermArena = PermArena;
    AudioState->FirstPlayingSound = 0;
    AudioState->FirstFreePlayingSound = 0;

    AudioState->MasterVolume = V2(1.0f, 1.0f);
}

