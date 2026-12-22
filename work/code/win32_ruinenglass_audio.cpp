/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// RESOURCE(martins): https://gist.github.com/mmozeiko/5a5b168e61aff4c1eaec0381da62808f#file-win32_wasapi-h
// TODO: Implement proper audio code (better threading)

// TODO(chowie): This is really not a good way to use WASAPI, make a
// thread-queue first before multithreading this! Make a guard thread
// that flushes on framedrop?
// RESOURCE(nickav): https://hero.handmade.network/forums/code-discussion/t/8433-correct_implementation_of_wasapi
// RESOURCE(nickav): https://gist.github.com/nickav/8be2ded8a8363d5993b2f4e5aa601bd3

// RESOURCE(martins): https://gist.github.com/mmozeiko/38c64bb65855d783645c
// NOTE(chowie): Thank you Martins for providing introductory code!
internal void
Win32InitWASAPI(win32_sound_function_table Table, win32_sound_output *SoundOutput, f32 GameUpdateHz)
{
    // TODO(chowie): Abstract the audio api architecture?
    // TODO(chowie): Output HRESULT to be able to be inspected in watch window!
    // TODO(chowie): Test that FAILED = !SUCCEEDED
  //

  //
    if(FAILED(Table.CoInitializeEx(0, COINIT_SPEED_OVER_MEMORY)))
    {
        Assert(!"Error");
    }

    IMMDeviceEnumerator *Enumerator;
    if(FAILED(Table.CoCreateInstance(__uuidof(MMDeviceEnumerator), 0, CLSCTX_ALL, IID_PPV_ARGS(&Enumerator))))
    {
        Assert(!"Error");
    }

    IMMDevice *Device;
    if(FAILED(Enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &Device)))
    {
        Assert(!"Error");
    }
    if(FAILED(Device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, 0, (LPVOID*)&GlobalSoundClient)))
    {
        Assert(!"Error");
    }

    GlobalSoundClient->GetMixFormat(&mixFormat);
    SoundOutput->FramesOfAudioLatency = 1;
    SoundOutput->SamplesPerSecond = (s32)mixFormat->nSamplesPerSec;
    SoundOutput->BytesPerSample = sizeof(s16)*2;
    SoundOutput->SecondaryBufferSize = SoundOutput->SamplesPerSecond*SoundOutput->BytesPerSample;
    SoundOutput->LatencySampleCount = SoundOutput->FramesOfAudioLatency*(u32)(SoundOutput->SamplesPerSecond / GameUpdateHz); // NOTE(chowie): Number of samples that can be played without updating with new info
  
    // STUDY(chowie): I reckon this duplicates the two sound buffers [LEFT RIGHT], compared to DSound.
    WAVEFORMATEXTENSIBLE WaveFormat = {};
    WaveFormat.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
    WaveFormat.Format.nChannels = 2; // COULDDO: Explore multi-channel audio?
    WaveFormat.Format.nSamplesPerSec = (DWORD)SoundOutput->SamplesPerSecond;
    WaveFormat.Format.wBitsPerSample = 16; // NOTE(chowie): Really means how many bits per half a sample
    WaveFormat.Format.nBlockAlign = (WORD)((WaveFormat.Format.nChannels * WaveFormat.Format.wBitsPerSample) / 8); // NOTE(chowie): Interleaved bytes [LEFT RIGHT], "s16 for each channel (2) / 8 (in bytes)", just equals 4!
    WaveFormat.Format.nAvgBytesPerSec = WaveFormat.Format.nSamplesPerSec * WaveFormat.Format.nBlockAlign;
    WaveFormat.Format.cbSize = sizeof(WaveFormat);
    WaveFormat.Samples.wValidBitsPerSample = 16;
    WaveFormat.dwChannelMask = KSAUDIO_SPEAKER_STEREO;
    WaveFormat.SubFormat = KSDATAFORMAT_SUBTYPE_PCM;

    REFERENCE_TIME BufferDuration = 10000000ULL * SoundOutput->SecondaryBufferSize / SoundOutput->SamplesPerSecond; // NOTE(martins): Buffer size in 100 nanoseconds
    if(FAILED(GlobalSoundClient->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_NOPERSIST, BufferDuration, 0, &WaveFormat.Format, 0)))
    {
        Assert(!"Error");
    }

    if(FAILED(GlobalSoundClient->GetService(IID_PPV_ARGS(&GlobalSoundRenderClient))))
    {
        Assert(!"Error");
    }

    UINT32 SoundFrameCount;
    if(FAILED(GlobalSoundClient->GetBufferSize(&SoundFrameCount)))
    {
        Assert(!"Error");
    }

    // STUDY(by martins): Check if we got what we requested (better would to pass this value back as real buffer size)
    Assert(SoundOutput->SecondaryBufferSize <= (s32)SoundFrameCount);
}

internal void
Win32FillSoundBuffer(win32_sound_output *SoundOutput, u32 SamplesToWrite,
                     game_sound_output_buffer *SourceBuffer)
{
    BYTE *SoundBufferData;
    if(SUCCEEDED(GlobalSoundRenderClient->GetBuffer((UINT32)SamplesToWrite, &SoundBufferData)))
    {
        s16 *SourceSample = SourceBuffer->Samples;
        s16 *DestSample = (s16 *)SoundBufferData;
        forN(u32, SampleIndex, SamplesToWrite)
        {
            *DestSample++ = *SourceSample++;
            *DestSample++ = *SourceSample++;
            ++SoundOutput->RunningSampleIndex; // COULDDO(chowie): Record debug audio timing with this?
        }

        GlobalSoundRenderClient->ReleaseBuffer((UINT32)SamplesToWrite, 0);
    }
}

