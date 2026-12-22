#if !defined(WIN32_RUINENGLASS_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#define WIN32_STATE_FILE_NAME_COUNT MAX_PATH 

// NOTE(chowie): Sound functions are always loaded unlike game_functions!
struct win32_dll_functions
{
    string *Names;
    void **Signatures;
};

struct dll_path
{
    char FileName[WIN32_STATE_FILE_NAME_COUNT];
};
struct win32_dll_path
{
    FIELD_ARRAY(dll_path,
    {
        dll_path Game;
        dll_path Temp;
        dll_path Lock;
    });
};
global string Win32DLLNames[] =
{
    CONST_STRING("platform_ruinenglass.dll"),
    CONST_STRING("platform_ruinenglass_temp.dll"),
    CONST_STRING("lock.tmp"),
};

struct win32_game_code
{
    HMODULE DLL;
    FILETIME DLLLastWriteTime; // NOTE: To track when we load it to free it later
    win32_dll_path Path;
    win32_dll_functions Function;

    b32 IsValid;
};

// NOTE(chowie): All callbacks can be null! Must check before
// calling, or check the IsValid in Win32LoadedGameCode
struct win32_game_function_table
{
    game_update_and_render *UpdateAndRender;
    game_get_sound_samples *GetSoundSamples;
    debug_game_frame_end *DEBUGFrameEnd;
};
// COULDDO(chowie): Introspection to automatically expand here? Removing
// the need to double-up calling function names!
global string Win32GameFunctionTableNames[] =
{
    CONST_STRING("GameUpdateAndRender"),
    CONST_STRING("GameGetSoundSamples"),
    CONST_STRING("DEBUGGameFrameEnd"),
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
    enum64(win32_memory_block_flag) LoopingFlags;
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
    s32 SamplesPerSecond;
    u32 RunningSampleIndex;
    s32 BytesPerSample;
    DWORD SecondaryBufferSize;
    u32 LatencySampleCount;
    s32 FramesOfAudioLatency;
    // COULDDO: BytesPerSecond field would make for easier computation
    // COULDDO: Should RunningSampleIndex be in bytes?
};

#define CO_INITIALIZE_EX(name) HRESULT WINAPI name(LPVOID pvReserved, DWORD dwCoInit)
typedef CO_INITIALIZE_EX(co_initalize_ex);

#define CO_CREATE_INSTANCE(name) HRESULT WINAPI name(REFCLSID rclsid, LPUNKNOWN pUnkOuter, DWORD dwClsContext, REFIID riid, LPVOID *ppv)
typedef CO_CREATE_INSTANCE(co_create_instance);

struct win32_sound_function_table
{
    // IMPORTANT(chowie): All callbacks can be null! Must check before
    // calling, or check the IsValid in Win32LoadedGameCode
    co_initalize_ex *CoInitializeEx;
    co_create_instance *CoCreateInstance;
};
// TODO(chowie): Introspection to automatically expand here? Removing
// the need to double-up calling function names!
global string Win32SoundFunctionTableNames[] =
{
    CONST_STRING("CoInitializeEx"),
    CONST_STRING("CoCreateInstance"),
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

// RESOURCE: https://kodi.wiki/view/Windows_audio_APIs
// STUDY(chowie): WASAPI is COM! Stepping over the func looks though a jump table
internal void
Win32LoadWASAPI(win32_dll_functions *Function)
{
    HMODULE WASAPILibrary = LoadLibraryA("ole32.dll");
    if(WASAPILibrary)
    {
        foreach(u32, FunctionIndex, Win32SoundFunctionTableNames)
        {
            // TODO(chowie): Check for failure?
            Function->Signatures[FunctionIndex] = GetProcAddress(WASAPILibrary, (char *)Function->Names[FunctionIndex].Data);
        }

        // TODO(chowie): Logging/Diagnostic
    }
    else
    {
        OutputDebugStringA("Ole32 failed to load. Sound will not play!\n");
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

internal void
LockCursorToCenter(HWND Window)
{
    RECT ClientRect;
    GetClientRect(Window, &ClientRect);

    // NOTE: Clips cursor to window (needs ClipCursor(0) after)
    // {
    POINT TopLeft = { ClientRect.left, ClientRect.top };
    POINT BottomRight = { ClientRect.right, ClientRect.bottom };
    ClientToScreen(Window, &TopLeft);
    ClientToScreen(Window, &BottomRight);

    RECT ScreenRect = { TopLeft.x, TopLeft.y, BottomRight.x, BottomRight.y };
    ClipCursor(&ScreenRect);
    // }

    // NOTE: Calculate center in screen coordinates, snaps cursor
    v2s Center = V2S(TopLeft.x + (ClientRect.right  - ClientRect.left) / 2,
                     TopLeft.y + (ClientRect.bottom - ClientRect.top) / 2);
    SetCursorPos(Center.x, Center.y);
}

//
//
//

#define WIN32_RUINENGLASS_H
#endif
