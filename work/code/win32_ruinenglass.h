#if !defined(WIN32_RUINENGLASS_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

struct win32_game_code
{
    HMODULE GameCodeDLL;
    // NOTE: To track when we load it to free it later
    FILETIME DLLLastWriteTime;
    // IMPORTANT: Either of callbacks can be 0
    // Must check before calling
    game_update_and_render *UpdateAndRender;
    game_get_sound_samples *GetSoundSamples;
    debug_game_frame_end *DEBUGFrameEnd;

    b32 IsValid;
};

enum win32_memory_block_flag
{
    Win32Mem_AllocatedDuringLooping = BitSet(0),
    Win32Mem_FreedDuringLooping = BitSet(1),
};
// STUDY: We know the base pointer is the memory block; we don't need
// it here, optimise the dynamic arena the same way?
// STUDY: For memory allocation, CASEY generally doesn't like violate
// what the general conception of a page to the system. Memory APIs
// can know if trying to allocate at page granularity, they
// can. Returns base pointers at the beginning in release mode, debug
// mode skews pages to catch overruns or skew them and mem protect the
// previous page to catch underruns in randomised settings. Any data
// to add, adds on a page off the end of that block - to not change
// what a person might be doing when lining them up to a memory page.
struct win32_memory_block
{
    platform_memory_block Block; // STUDY: Must be here, casting without arithmetic if put at the bottom of struct
    // NOTE: Never touched by the arena; arena could only touch them with an accidental overwrite
    win32_memory_block *Prev;
    win32_memory_block *Next;
    u64 LoopingFlags;
};

// STUDY: Keep reading in until you have a base pointer of 0, then you
// know the next thing you need is the input stream. Base pointer size
// -> block, repeats. Until you see a size of 0, the null
// terminator. Stop reading in memory blocks, start reading input
struct win32_saved_memory_block
{
    u64 Base;
    u64 Size;
};
#define WIN32_STATE_FILE_NAME_COUNT MAX_PATH 
struct win32_state
{
    // NOTE: To touch the memory ring, you must take the memory mutex.
    ticket_mutex MemoryMutex;
    win32_memory_block MemorySentinel;

    HANDLE RecordingHandle;
    int InputRecordingIndex;

    HANDLE PlayBackHandle;
    int InputPlayingIndex;
    
    char EXEFileName[WIN32_STATE_FILE_NAME_COUNT];
    string OnePastLastEXEFileNameSlash;
};

struct platform_work_queue_entry
{
    platform_work_queue_callback *Callback;
    void *Data;
};

// NOTE: Platform layer structured so game will never see this
struct platform_work_queue
{
    u32 volatile CompletionGoal;
    u32 volatile CompletionCount;

    u32 volatile NextEntryToWrite;
    u32 volatile NextEntryToRead;
    HANDLE SemaphoreHandle;

    platform_work_queue_entry Entries[256];
};

struct win32_thread_startup
{
    platform_work_queue *Queue;
};

//
// Audio
//

struct win32_sound_output
{
    // NOTE: Sound test
    int SamplesPerSecond;
    u32 RunningSampleIndex;
    int BytesPerSample;
    DWORD SecondaryBufferSize;
    DWORD SafetyBytes;
    // TODO: BytesPerSecond field would make for easier computation
    // TODO: Should RunningSampleIndex be in bytes?
};

struct win32_debug_time_marker
{
    DWORD OutputPlayCursor;
    DWORD OutputWriteCursor;
    DWORD OutputLocation;
    DWORD OutputByteCount;
    DWORD ExpectedFlipPlayCursor;
    
    DWORD FlipPlayCursor;
    DWORD FlipWriteCursor;
};

//
// Late bindings (manually calls GetProcAddress)
//

#define X_INPUT_GET_STATE(name) DWORD WINAPI name(DWORD dwUserIndex, XINPUT_STATE *pState)
typedef X_INPUT_GET_STATE(x_input_get_state);
X_INPUT_GET_STATE(XInputGetStateStub)
{
    return(ERROR_DEVICE_NOT_CONNECTED);
}
global x_input_get_state *XInputGetState_ = XInputGetStateStub;
#define XInputGetState XInputGetState_

#define X_INPUT_SET_STATE(name) DWORD WINAPI name(DWORD dwUserIndex, XINPUT_VIBRATION *pVibration)
typedef X_INPUT_SET_STATE(x_input_set_state);
X_INPUT_SET_STATE(XInputSetStateStub)
{
    return(ERROR_DEVICE_NOT_CONNECTED);
}
global x_input_set_state *XInputSetState_ = XInputSetStateStub;
#define XInputSetState XInputSetState_

#define DIRECT_SOUND_CREATE(name) HRESULT WINAPI name(LPCGUID pcGuidDevice, LPDIRECTSOUND *ppDS, LPUNKNOWN pUnkOuter)
typedef DIRECT_SOUND_CREATE(direct_sound_create);

//
// Load DLL
//

internal void
Win32LoadXInput(void)
{
    // NOTE: Test this on Windows 8
    HMODULE XInputLibrary = LoadLibraryA("xinput1_4.dll");
    if(!XInputLibrary)
    {
        // TODO: Diagnostic
        XInputLibrary = LoadLibraryA("xinput9_1_0.dll");
    }

    if(!XInputLibrary)
    {
        // TODO: Diagnostic
        XInputLibrary = LoadLibraryA("xinput1_3.dll");
    }
    
    if(XInputLibrary)
    {
        XInputGetState = (x_input_get_state *)GetProcAddress(XInputLibrary, "XInputGetState");
        if(!XInputGetState) {XInputGetState = XInputGetStateStub;}

        XInputSetState = (x_input_set_state *)GetProcAddress(XInputLibrary, "XInputSetState");
        if(!XInputSetState) {XInputSetState = XInputSetStateStub;}

        // TODO: Diagnostic
    }
    else
    {
        // TODO: Diagnostic
    }
}

internal void
Win32InitDSound(HWND Window, s32 SamplesPerSecond, s32 BufferSize)
{
    // NOTE: Load the library
    HMODULE DSoundLibrary = LoadLibraryA("dsound.dll");

    if(DSoundLibrary)
    {
        // NOTE: Get a DirectSound object - co-operative mode
        direct_sound_create *DirectSoundCreate = (direct_sound_create *)
            GetProcAddress(DSoundLibrary, "DirectSoundCreate");

        // TODO: Check DirectSound8 or 7 works on XP
        LPDIRECTSOUND DirectSound;
        if(DirectSoundCreate && SUCCEEDED(DirectSoundCreate(0, &DirectSound, 0)))
        {
            WAVEFORMATEX WaveFormat = {};
            WaveFormat.wFormatTag = WAVE_FORMAT_PCM;
            WaveFormat.nChannels = 2;
            WaveFormat.nSamplesPerSec = SamplesPerSecond;
            WaveFormat.wBitsPerSample = 16;
            WaveFormat.nBlockAlign = (WaveFormat.nChannels*WaveFormat.wBitsPerSample) / 8;
            WaveFormat.nAvgBytesPerSec = WaveFormat.nSamplesPerSec*WaveFormat.nBlockAlign;
            WaveFormat.cbSize = 0;
            
            if(SUCCEEDED(DirectSound->SetCooperativeLevel(Window, DSSCL_PRIORITY)))
            {
                DSBUFFERDESC BufferDescription = {};
                BufferDescription.dwSize = sizeof(BufferDescription);
                BufferDescription.dwFlags = DSBCAPS_PRIMARYBUFFER;
            
                // NOTE: "Create" a primary buffer
                LPDIRECTSOUNDBUFFER PrimaryBuffer;
                if(SUCCEEDED(DirectSound->CreateSoundBuffer(&BufferDescription, &PrimaryBuffer, 0)))
                {
                    HRESULT Error = PrimaryBuffer->SetFormat(&WaveFormat);
                    if(SUCCEEDED(Error))
                    {
                        // NOTE: Setting the format
                        OutputDebugStringA("Primary buffer was set.\n");
                    }
                    else
                    {
                        // TODO: Diagnostic
                    }
                }
                else
                {
                    // TODO: Diagnostic
                }
            }
            else
            {
                // TODO: Diagnostic
            }

            // TODO: DSBCAPS_GLOBALFOCUS?
            // TODO: DSBCAPS_GETCURRENTPOSITION2
            DSBUFFERDESC BufferDescription = {};
            BufferDescription.dwSize = sizeof(BufferDescription);
            BufferDescription.dwFlags = DSBCAPS_GETCURRENTPOSITION2;
#if BUILD_INTERNAL
            BufferDescription.dwFlags |= DSBCAPS_GLOBALFOCUS;
#endif
            BufferDescription.dwBufferBytes = BufferSize;
            BufferDescription.lpwfxFormat = &WaveFormat;
            HRESULT Error = DirectSound->CreateSoundBuffer(&BufferDescription, &GlobalSecondaryBuffer, 0);
            if(SUCCEEDED(Error))
            {
                OutputDebugStringA("Secondary buffer create successfully.\n");
            }
        }
        else
        {
            // TODO: Diagnostic
        }
    }
}

//
//
//

internal v2s
Win32GetWinDim(HWND Window)
{
    RECT ClientRect;
    GetClientRect(Window, &ClientRect);

    v2s Result =
    {
        ClientRect.right - ClientRect.left,
        ClientRect.bottom - ClientRect.top,
    };

    return(Result);
}

internal LARGE_INTEGER
Win32GetWallClock(void)
{
    LARGE_INTEGER Result;
    QueryPerformanceCounter(&Result);
    return(Result);
}

internal f32
Win32GetSecondsElapsed(LARGE_INTEGER Start, LARGE_INTEGER End)
{
    f32 Result = ((f32)(End.QuadPart - Start.QuadPart) / (f32)GlobalPerfCountFrequency);
    return(Result);
}

internal void
Win32ProcessKeyboardMessage(game_button_state *NewState, b32 IsDown)
{
    if(NewState->EndedDown != IsDown)
    {
        // NOTE: Because of switching windows / apps, industrial strength will be later
        NewState->EndedDown = IsDown;
        ++NewState->HalfTransitionCount;
    }
}

internal DWORD
GetWindowRefreshHz(HWND Window)
{
    HMONITOR Monitor = MonitorFromWindow(Window, MONITOR_DEFAULTTONEAREST);

    MONITORINFOEXW Info = {};
    Info.cbSize = sizeof(Info);
    if(!GetMonitorInfoW(Monitor, &Info))
    {
        return 0;
    }

    s32 Result = 0;
    DEVMODEW DevMode = {};
    DevMode.dmSize = sizeof(DevMode);
    if(EnumDisplaySettingsW(Info.szDevice, ENUM_CURRENT_SETTINGS, &DevMode))
    {
        Result = DevMode.dmDisplayFrequency;
    }

    return(Result);
}

//
//
//

#define WIN32_RUINENGLASS_H
#endif
