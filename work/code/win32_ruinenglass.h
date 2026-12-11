#if !defined(WIN32_RUINENGLASS_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

struct win32_offscreen_buffer
{
    // Pixels are always 32-bit wide, Memory Order BB GG RR xx, Register Order RR GG BB xx
    BITMAPINFO Info;
    void *Memory;
    v2s Dim;
    s32 Pitch;
};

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

enum win32_fader_state
{
    Win32Fade_FadingIn,
    Win32Fade_WaitingForShow,
    Win32Fade_Inactive,
    Win32Fade_FadingGame,
    Win32Fade_FadingOut,
    Win32Fade_WaitingForClose,
};
struct win32_fader
{
    HWND Window;
    f32 Alpha;
    win32_fader_state State;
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
    char *OnePastLastEXEFileNameSlash;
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
// NOTE: These are called late bindings e.g. DirectSound and XInput (manually calls GetProcAddress)
//

// NOTE: XInputGetState
#define X_INPUT_GET_STATE(name) DWORD WINAPI name(DWORD dwUserIndex, XINPUT_STATE *pState)
typedef X_INPUT_GET_STATE(x_input_get_state);
X_INPUT_GET_STATE(XInputGetStateStub)
{
    return(ERROR_DEVICE_NOT_CONNECTED);
}
global x_input_get_state *XInputGetState_ = XInputGetStateStub;
#define XInputGetState XInputGetState_

// NOTE: XInputSetState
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

#define WIN32_RUINENGLASS_H
#endif
