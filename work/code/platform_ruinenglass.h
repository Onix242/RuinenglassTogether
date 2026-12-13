#if !defined(RUINENGLASS_PLATFORM_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "ruinenglass_types.h"

#ifdef __cplusplus
CExternStart
#endif

// NOTE: Force NVIDIA and AMD to avoid using iGPU
__declspec(dllexport) unsigned long NvOptimusEnablement = 0x00000001;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;

// STUDY: Fake type for things to be passed around typed, and good
// compile-time checking, instead of void.
#pragma pack(push, 1)
struct bitmap_id
{
    u32 Value;
};

struct sound_id
{
    u32 Value;
};

struct font_id
{
    u32 Value;
};
#pragma pack(pop)

/*
  NOTE: Services that the platform layer provides to the game.
*/
#if BUILD_INTERNAL
/*
  IMPORTANT:

  These are not for doing anything in the shipping game - they
  are blocking and the write does not protect against lost data!

  Writing to a critical file, don't want to overwrite the old file
  because it can fail - and only partially overwrite (which can
  corrupt the file). Instead, write to a different file with a
  rolling buffer scheme. A and B file on alternating runs of the
  game, or temp file and delete the old file and rename it in its
  place. Rename would have to fail.
*/

typedef struct debug_read_file_result
{
    u32 ContentsSize;
    void *Contents;
} debug_read_file_result;

typedef struct debug_executing_process
{
    u64 OSHandle;
} debug_executing_process;

typedef struct debug_process_state
{
    b32 StartedSuccessfully;
    b32 IsRunning;
    s32 ReturnCode;
} debug_process_state;

typedef struct debug_platform_memory_stats
{
    umm BlockCount;
    umm TotalSize; // NOTE: Doesn't technically include the header
    umm TotalUsed;
} debug_platform_memory_stats;

#define DEBUG_PLATFORM_FREE_FILE_MEMORY(name) void name(void *Memory)
typedef DEBUG_PLATFORM_FREE_FILE_MEMORY(debug_platform_free_file_memory);

#define DEBUG_PLATFORM_READ_ENTIRE_FILE(name) debug_read_file_result name(char *Filename)
typedef DEBUG_PLATFORM_READ_ENTIRE_FILE(debug_platform_read_entire_file);

#define DEBUG_PLATFORM_WRITE_ENTIRE_FILE(name) b32 name(char *Filename, u32 MemorySize, void *Memory)
typedef DEBUG_PLATFORM_WRITE_ENTIRE_FILE(debug_platform_write_entire_file);

#define DEBUG_PLATFORM_EXECUTE_SYSTEM_COMMAND(name) debug_executing_process name(char *Path, char *Command, char *CommandLine)
typedef DEBUG_PLATFORM_EXECUTE_SYSTEM_COMMAND(debug_platform_execute_system_command);

// TODO: Formal release mechanism here?
#define DEBUG_PLATFORM_GET_PROCESS_STATE(name) debug_process_state name(debug_executing_process Process)
typedef DEBUG_PLATFORM_GET_PROCESS_STATE(debug_platform_get_process_state);

#define DEBUG_PLATFORM_GET_MEMORY_STATS(name) debug_platform_memory_stats name(void)
typedef DEBUG_PLATFORM_GET_MEMORY_STATS(debug_platform_get_memory_stats);

extern struct game_memory *DebugGlobalMemory;

#endif

// NOTE: People who'll access a primitive of some kind will not do so
// concurrently and serialise at one point.

/*
  NOTE: Services that the game provides to the platform layer.
  (May expand to sound on separate thread etc...)
*/

// Takes - timing, controller/keyboard input, bitmap buffer to use, sound buffer to use.

#define BITMAP_BYTES_PER_PIXEL 4

// NOTE: GPU's are good at unaligned format, no need to manually add padding!
// STUDY: Textured vertices are provided to us by the system! We're writing to it!
typedef struct textured_vertex
{
    v4 P;
    v2 UV; // COULDDO: If textured coord will be 0-1 all of the time, you may not need to include it! They could just be inferred!
    u32 Colour; // NOTE: Packed RGBA in memory order (ABGR in little-endian)
} textured_vertex;
typedef struct game_render_commands
{
    v2s Dim;

    // STUDY: Instead of storing an index as if it were an array of
    // same-size structs, you can just store a byte index that says
    // where the struct starts, and that handles everything. It's
    // basically the same as just using pointers, only you don't need
    // 64-bits to store it, use 32 as to know everything is based off
    // the same base pointer in memory.
    u32 MaxPushBufferSize;
    u8 *PushBufferBase; // NOTE: Bottom up push buffer data
    u8 *PushBufferDataAt;

    u32 MaxVertexCount; // NOTE: Just to check, but otherwise no purpose
    u32 VertexCount; // NOTE: If multiple people open vertex at the same time

    // COULDDO: HmH 371 - 2:19:46, If we wanted to write quads directly, it should be
    // easy because the render_group writes directly into this
    // address! In Win32, we could change to allocate memory direct to
    // driver/hardware-backed buffer in the future
    textured_vertex *VertexArray;
    struct loaded_bitmap **QuadBitmaps;
    struct loaded_bitmap *WhiteBitmap; // COULDDO: If you put creating a blank bitmap in the asset system, it might get paged out, let OpenGL do it!

    v4 ClearColour; // STUDY: This colour is not in linear space, in srgb space directly. Does OpenGL convert for me or should I convert to linear/square this?

    u32 MaxRenderTargetIndex;
} game_render_commands;

typedef struct game_sound_output_buffer
{
    s32 SamplesPerSecond;
    s32 SampleCount;

    // IMPORTANT: Samples must be padded to be a multiple of 4 samples!
    s16 *Samples;
} game_sound_output_buffer;

typedef struct game_button_state
{
    s32 HalfTransitionCount;
    // NOTE: Same idea as lifting up! And went down!
    b32 EndedDown;
} game_button_state;

typedef struct game_controller_input
{
    b32 IsConnected;
    b32 IsAnalog;    
    v2 StickAverage;

    FIELD_ARRAY(game_button_state,
    {
        game_button_state MoveUp;
        game_button_state MoveDown;
        game_button_state MoveLeft;
        game_button_state MoveRight;

        game_button_state ActionUp;
        game_button_state ActionDown;
        game_button_state ActionLeft;
        game_button_state ActionRight;

        game_button_state LeftShoulder;
        game_button_state RightShoulder;

        game_button_state Back;
        game_button_state Start;
    });
} game_controller_input;

enum game_input_mouse_button
{
    PlatformMouseButton_Left,
    PlatformMouseButton_Middle,
    PlatformMouseButton_Right,
    PlatformMouseButton_Extended0,
    PlatformMouseButton_Extended1,

    PlatformMouseButton_Count,
};

// NOTE: Useful for mouse control buttons input mapping to not toggle
// between states
internal b32
WentDown(game_button_state State)
{
    // NOTE: Had to down to up and up to down twice
    b32 Result = ((State.HalfTransitionCount > 1) ||
                  ((State.HalfTransitionCount == 1) && (State.EndedDown)));
    return(Result);
}

internal b32
IsDown(game_button_state State)
{
    b32 Result = (State.EndedDown);
    return(Result);
}

#define MAX_CONTROLLER_COUNT 5
typedef struct game_input
{
    // STUDY: Passed as input since time is passing (the elapsed
    // interval); what do you have to record to replay a user's
    // session -> keyboard mouse and time. The wall clock is an input
    // device!
    f32 dtForFrame;

    game_controller_input Controllers[MAX_CONTROLLER_COUNT];

    // NOTE: Signals back to platform layer
    b32 QuitRequested;

    // NOTE: For debugging only
    game_button_state MouseButtons[PlatformMouseButton_Count];
    v3 Mouse;
    b32 ShiftDown, AltDown, ControlDown;
} game_input;

internal game_controller_input *
GetController(game_input *Input, int unsigned ControllerIndex)
{
    Assert(ControllerIndex < Len(Input->Controllers));

    game_controller_input *Result = &Input->Controllers[ControllerIndex];
    return(Result);
}

typedef struct platform_file_handle
{
    b32 NoErrors;
    // NOTE: Store to platform specific portion to force the error
    // check and file count to always exist and be correct when null'd
    void *Platform;
} platform_file_handle;

typedef struct platform_file_group
{
    u32 FileCount;
    // NOTE: Store to platform specific portion to force the error
    // check and file count to always exist and be correct when null'd
    void *Platform;
} platform_file_group;

typedef enum platform_file_type
{
    PlatformFileType_AssetFile,
    PlatformFileType_SavedGameFile,

    PlatformFileType_Count,
} platform_file_type;

enum platform_memory_block_flags
{
    PlatformMemory_NotRestored = BitSet(0),
    // NOTE: Per arena for now, but likely turn on at runtime.
    // NOTE: Never want to run for users, but ideal for developing
    PlatformMemory_OverflowCheck = BitSet(1),
    PlatformMemory_UnderflowCheck = BitSet(2),
};
typedef struct platform_memory_block
{
    u64 Flags;
    u64 Size;
    u8 *Base;
    umm Used;
    platform_memory_block *ArenaPrev;
} platform_memory_block;

#define PLATFORM_GET_ALL_FILES_OF_TYPE_BEGIN(name) platform_file_group name(platform_file_type Type)
typedef PLATFORM_GET_ALL_FILES_OF_TYPE_BEGIN(platform_get_all_files_of_type_begin);

#define PLATFORM_GET_ALL_FILES_OF_TYPE_END(name) void name(platform_file_group *FileGroup)
typedef PLATFORM_GET_ALL_FILES_OF_TYPE_END(platform_get_all_files_of_type_end);

#define PLATFORM_OPEN_FILE(name) platform_file_handle name(platform_file_group *FileGroup)
typedef PLATFORM_OPEN_FILE(platform_open_next_file);

#define PLATFORM_READ_DATA_FROM_FILE(name) void name(platform_file_handle *Source, u64 Offset, u64 Size, void *Dest)
typedef PLATFORM_READ_DATA_FROM_FILE(platform_read_data_from_file);

#define PLATFORM_FILE_ERROR(name) void name(platform_file_handle *Handle, char *Message)
typedef PLATFORM_FILE_ERROR(platform_file_error);

// NOTE: Not a struct to be compatible with C, and no roundtrip to platform!
#define PlatformNoFileErrors(Handle) ((Handle)->NoErrors)

struct platform_work_queue;
#define PLATFORM_WORK_QUEUE_CALLBACK(name) void name(platform_work_queue *Queue, void *Data)
typedef PLATFORM_WORK_QUEUE_CALLBACK(platform_work_queue_callback);

#define PLATFORM_ALLOCATE_MEMORY(name) platform_memory_block *name(memory_index Size, u64 Flags)
typedef PLATFORM_ALLOCATE_MEMORY(platform_allocate_memory);

#define PLATFORM_DEALLOCATE_MEMORY(name) void name(platform_memory_block *Block)
typedef PLATFORM_DEALLOCATE_MEMORY(platform_deallocate_memory);

typedef void platform_add_entry(platform_work_queue *Queue, platform_work_queue_callback *Callback, void *Data);
typedef void platform_complete_all_work(platform_work_queue *Queue);

struct platform_texture_op_queue
{
    ticket_mutex Mutex;
    struct texture_op *First;
    texture_op *Last;
    texture_op *FirstFree;
};

struct loaded_bitmap
{
    void *Memory;
    v2 AlignPercentage;
    f32 WidthOverHeight;
    v2s Dim;
    s32 Pitch; // TODO: Get rid of pitch!
    void *TextureHandle;
};

typedef struct platform_api
{
    platform_add_entry *AddEntry;
    platform_complete_all_work *CompleteAllWork;

    platform_get_all_files_of_type_begin *GetAllFilesOfTypeBegin;
    platform_get_all_files_of_type_end *GetAllFilesOfTypeEnd;
    platform_open_next_file *OpenNextFile;
    platform_read_data_from_file *ReadDataFromFile;
    platform_file_error *FileError;

    platform_allocate_memory *AllocateMemory;
    platform_deallocate_memory *DeallocateMemory;

#if BUILD_INTERNAL
    debug_platform_free_file_memory *DEBUGFreeFileMemory;
    debug_platform_read_entire_file *DEBUGReadEntireFile;
    debug_platform_write_entire_file *DEBUGWriteEntireFile;
    debug_platform_execute_system_command *DEBUGExecuteSystemCommand;
    debug_platform_get_process_state *DEBUGGetProcessState;
    debug_platform_get_memory_stats *DEBUGGetMemoryStats;
#endif
} platform_api;

// NOTE: Always wants to be visible in the dll, externally linkable?
extern platform_api Platform;

typedef struct game_memory
{
//    u64 PermanentStorageSize;
//    void *PermanentStorage; // NOTE: REQUIRED to be cleared to zero at startup 

    struct game_state *GameState;
    struct tran_state *TranState;

#if BUILD_INTERNAL
    struct debug_table *DebugTable;
    struct debug_state *DebugState; // NOTE: Pointer to say is valid, it's initialised.
#endif

    platform_work_queue *HighPriorityQueue;
    platform_work_queue *LowPriorityQueue;
    platform_texture_op_queue TextureOpQueue;

    b32 ExecutableReloaded;
    // NOTE: Custom dispatch as if a visible V-table
    platform_api PlatformAPI;
} game_memory;

// NOTE: XInputGetState
#define GAME_UPDATE_AND_RENDER(name) void name(game_memory *Memory, game_input *Input, game_render_commands *RenderCommands)
typedef GAME_UPDATE_AND_RENDER(game_update_and_render);

// NOTE: At the moment, this has to be a very fast function. It cannot
// be more than a millisecond or so.
// TODO: Reduce the pressure on this function's performance by
// measuring it or asking about it etc...
#define GAME_GET_SOUND_SAMPLES(name) void name(game_memory *Memory, game_sound_output_buffer *SoundBuffer)
typedef GAME_GET_SOUND_SAMPLES(game_get_sound_samples);

#include "ruinenglass_debug_interface.h"

// STUDY: If so many people are waiting/stalling, you might as well
// not have it multithreaded at all
internal void
BeginTicketMutex(ticket_mutex *Mutex)
{
    TIMED_FUNCTION();
    u64 Ticket = AtomicAddU64(&Mutex->Ticket, 1); // NOTE: Could've used atomicincrement here
    while(Ticket != Mutex->Serving) { _mm_pause(); } // STUDY: Presumably, it might make things work a bit better, and gets rid of a potential pipeline stall during a spinlock
}

// STUDY: We don't never need to know what our ticket was since the
// mutexes are fully locked.
internal void
EndTicketMutex(ticket_mutex *Mutex)
{
    AtomicAddU64(&Mutex->Serving, 1);
}

#define RUINENGLASS_PLATFORM_H
#endif
