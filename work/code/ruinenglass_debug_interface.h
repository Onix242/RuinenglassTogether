#if !defined(RUINENGLASS_DEBUG_INTERFACE_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

struct debug_table;
#define DEBUG_GAME_FRAME_END(name) void name(game_memory *Memory, game_input *Input, game_render_commands *RenderCommands)
typedef DEBUG_GAME_FRAME_END(debug_game_frame_end);

// STUDY: Two pointers is weird, you can almost generate a unique id
// with enough space, sometimes it can be up to four. What if things
// only exist in a for loop, pile thing stuff, for loop identification
// and integer in another system.
struct debug_id
{
    void *Value[2];
};

#if BUILD_INTERNAL
enum debug_type
{
    DebugType_Unknown,
    DebugType_FrameMarker,
    DebugType_BeginBlock,
    DebugType_EndBlock,
    
    DebugType_OpenDataBlock,
    DebugType_CloseDataBlock,

    // NOTE: Style written for macros
    DebugType_b32,
    DebugType_f32,
    DebugType_u32,
    DebugType_s32,
    DebugType_v2,
    DebugType_v3,
    DebugType_v4,
    DebugType_rect2,
    DebugType_rect3,
    DebugType_bitmap_id,
    DebugType_sound_id,
    DebugType_font_id,
    DebugType_memory_arena_p,

    // NOTE: Overview Profiler
    DebugType_ThreadIntervalGraph,
    DebugType_FrameBarGraph,
    //DebugType_CounterFunctionList,
    DebugType_LastFrameInfo,
    DebugType_DebugMemoryInfo,
    DebugType_FrameSlider,
    DebugType_TopClocksList,

    DebugType_ArenaOccupancy,
};
typedef struct memory_arena *memory_arena_p;
struct debug_event
{
    u64 Clock;
    char *GUID;
    u16 ThreadID;
    u16 CoreIndex;
    enum8(debug_type) Type;
    char *Name;
    union
    {
        debug_id DebugID;
        debug_event *Value_debug_event;

        b32 Value_b32;
        s32 Value_s32;
        u32 Value_u32;
        f32 Value_f32;
        v2 Value_v2;
        v3 Value_v3;
        v4 Value_v4;
        rect2 Value_rect2;
        rect3 Value_rect3;
        bitmap_id Value_bitmap_id;
        sound_id Value_sound_id;
        font_id Value_font_id;
        memory_arena_p Value_memory_arena_p;
    };
};

struct debug_table
{
    debug_event EditEvent;
    v2 MouseP;
    u32 RecordIncrement; // STUDY: Would not work with multiple threads, but we care about not doing the recording.

    // TODO: No attempt is currently made to ensure the final debug
    // records being written to the event array actually complete their
    // output prior to swap of the even array index.
    u32 CurrentEventArrayIndex;
    // TODO: This could be u32 Atomic now since one bit is required
    // for the 1-bit that's being used...
    u64 volatile EventArrayIndex_EventIndex;
    // NOTE: Stationary buffers to remove overhead in streaming debug
    // events to increase the traffic, so that there's no more
    // cost. Ping-pong buffers; collate one, write to the other.
    debug_event Events[2][16*65536];
};

// NOTE: Would rather constant direction than pointer indirection
extern debug_table *GlobalDebugTable;

// NOTE: To prevent the case of stacking a debug variable on the same
// line. Concatenated string is created at compile time, when it gets
// created it will be put into string table of the executable. Because
// it is a unique string. Hashing the string would be the string since
// you would have add all of them together - can use a pointer to a
// string.
#define UniqueFileCounterString__(A, B, C, D) A "|" #B "|" #C // "|" #D
#define UniqueFileCounterString_(A, B, C, D) UniqueFileCounterString__(A, B, C, D)
#define DEBUG_NAME(Name) UniqueFileCounterString_(__FILE__, __LINE__, __COUNTER__, Name)

#define DEBUGSetEventRecording(Enabled) (GlobalDebugTable->RecordIncrement = (Enabled) ? 1 : 0)

// NOTE: STUDY: Interesting enough this was an inline functions,
// translation unit was incorrect for handmade.optimized.cpp.
// This function was not being inlined at all! A define
// should force it to be inlined.

// NOTE: Of the variable things that changes clock, core, thread
/*
  NOTE: Actually works! Can this be switched later?
  If so, then add "Event->CoreIndex"
  int unsigned Foo;
  __rdtscp(&Foo);
  if(Foo != 0)
  {
  *((char *)0) = 0;
  }
*/

// NOTE: Name is recorded seaparately now to work around the function
// that GCC/Clang don't define __FUNCTION__ as a constant string, so
// it can't be compile-time welded into along with the File/Line/Counter.
#define RecordDebugEvent(EventType, GUIDInit, NameInit)                 \
    u64 ArrayIndex_EventIndex = AtomicAddU64(&GlobalDebugTable->EventArrayIndex_EventIndex, GlobalDebugTable->RecordIncrement); \
    u32 EventIndex = ArrayIndex_EventIndex & 0xFFFFFFFF;                \
    Assert(EventIndex < Len(GlobalDebugTable->Events[0]));       \
    debug_event *Event = GlobalDebugTable->Events[ArrayIndex_EventIndex >> 32] + EventIndex; \
    Event->Clock = __rdtsc();                                           \
    Event->Type = (u8)EventType;                                        \
    Event->CoreIndex = 0;                                               \
    Event->ThreadID = (u16)GetThreadID();                               \
    Event->GUID = GUIDInit;                                             \
    Event->Name = NameInit;

#define FRAME_MARKER(SecondsElapsedInit)                                \
    {                                                                   \
        RecordDebugEvent(DebugType_FrameMarker, DEBUG_NAME("FrameMarker"), "FrameMarker"); \
        Event->Value_f32 = SecondsElapsedInit;                          \
    }

// NOTE: Number gets expanded by number with paste operator macro; requires two layers down
#define TIMED_BLOCK__(GUID, Name) timed_block TimedBlock_##Number(GUID, Name);
#define TIMED_BLOCK_(GUID, Name) TIMED_BLOCK__(GUID, Name);
#define TIMED_BLOCK(Name) TIMED_BLOCK_(DEBUG_NAME(Name), Name)
#define TIMED_FUNCTION(...) TIMED_BLOCK_(DEBUG_NAME(__FUNCTION__), (char *)__FUNCTION__)

#define BEGIN_BLOCK_(GUID, Name) { RecordDebugEvent(DebugType_BeginBlock, GUID, Name); }
#define END_BLOCK_(GUID, Name) { RecordDebugEvent(DebugType_EndBlock, GUID, Name); }

// NOTE: Manual blocks requires both the start and end blocks to be named for nesting!
#define BEGIN_BLOCK(Name) BEGIN_BLOCK_(DEBUG_NAME(Name), Name);
#define END_BLOCK() END_BLOCK_(DEBUG_NAME("END_BLOCK_"), "END_BLOCK_");

struct timed_block
{
    timed_block(char *GUID, char *Name)
    {
        BEGIN_BLOCK_(GUID, Name);
        // TODO: Record the hitcount value here?
    }

    ~timed_block()
    {
        END_BLOCK(); // NOTE: Closing can refer back to opening to know what it's GUID would have been
    }
};

// NOTE: For platform layer access
extern debug_event *DEBUGGlobalEditEvent;

// IMPORTANT: Ignored here is just to figure out the type of an overloaded function!
// NOTE: Now these can be transient values if needed - inside a
// simulation entity -> can pick up an edit directly into that (it
// does not even exist when the debug system is processing the user
// interface).
// NOTE: Although a bit pointer chasery, it's fine because it is a
// hard reference once getting the GUID
#define DEBUGValueSetEventData_(type)                                   \
internal void                                                             \
DEBUGValueSetEventData(debug_event *Event, type Ignored, void *Value)   \
{                                                                       \
    Event->Type = DebugType_##type;                                     \
    if(GlobalDebugTable->EditEvent.GUID == Event->GUID)                 \
    {                                                                   \
        *(type *)Value = GlobalDebugTable->EditEvent.Value_##type;      \
    }                                                                   \
                                                                        \
    Event->Value_##type = *(type *)Value;                               \
}

DEBUGValueSetEventData_(f32);
DEBUGValueSetEventData_(u32);
DEBUGValueSetEventData_(s32);
DEBUGValueSetEventData_(v2);
DEBUGValueSetEventData_(v3);
DEBUGValueSetEventData_(v4);
DEBUGValueSetEventData_(rect2);
DEBUGValueSetEventData_(rect3);
DEBUGValueSetEventData_(bitmap_id);
DEBUGValueSetEventData_(sound_id);
DEBUGValueSetEventData_(font_id);
DEBUGValueSetEventData_(memory_arena_p);

struct debug_data_block
{
    debug_data_block(char *GUID, char *Name, u32 HitCountInit = 1)
    {
        RecordDebugEvent(DebugType_OpenDataBlock, GUID, Name);
        //Event->DebugID = ID;
    }

    ~debug_data_block()
    {
        RecordDebugEvent(DebugType_CloseDataBlock, DEBUG_NAME("End Data Block"), "End Data Block");
    }
};

// NOTE: This is a change to not deshadow the nesting data blocks
#define DEBUG_DATA_BLOCK__(GUID, Name, Number) debug_data_block DataBlock__##Number(GUID, Name)
#define DEBUG_DATA_BLOCK_(GUID, Name, Number) DEBUG_DATA_BLOCK__(GUID, Name, Number)
#define DEBUG_DATA_BLOCK(Name) DEBUG_DATA_BLOCK_(DEBUG_NAME(Name), Name, __COUNTER__)
//#define DEBUG_DATA_BLOCK(Name) debug_data_block DataBlock__(DEBUG_NAME(Name), Name)

#define DEBUG_BEGIN_DATA_BLOCK(Name) RecordDebugEvent(DebugType_OpenDataBlock, DEBUG_NAME(Name), Name)
#define DEBUG_END_DATA_BLOCK(Name) RecordDebugEvent(DebugType_CloseDataBlock, DEBUG_NAME("End Data Block"), "End Data Block")

internal void DEBUGEditEventData(char *GUID, debug_event *Event);

#define GET_DEBUG_MOUSE_P() GlobalDebugTable->MouseP
#define SET_DEBUG_MOUSE_P(P) GlobalDebugTable->MouseP = (P)

#define DEBUG_VALUE(Value)                                              \
    {                                                                   \
        RecordDebugEvent(DebugType_Unknown, DEBUG_NAME(#Value), #Value); \
        DEBUGValueSetEventData(Event, Value, (void *)&(Value));         \
    }

// STUDY: I think that this treated as an edge case specifically since
// b32's _are_ s32's. Thus, you cannot create a new seteventdata().
// NOTE: Type has to be set after, else it may overwrite the type field
#define DEBUG_B32(Value)                                                \
    {                                                                   \
        RecordDebugEvent(DebugType_Unknown, DEBUG_NAME(#Value), #Value); \
        DEBUGValueSetEventData(Event, (s32)0, (void *)&Value);          \
        Event->Type = DebugType_b32;                                    \
    }

// NOTE: Not a debug name to not duplicate across reloads
// NOTE: Pass an empty string = show us the whole thing, passing a
// specific function = show that function down.
#define DEBUG_UI_ELEMENT(Type, Name)                             \
    {                                                            \
        RecordDebugEvent(Type, #Name, #Name);                    \
    }

#define DEBUG_BEGIN_ARRAY(...)
#define DEBUG_END_ARRAY(...)

internal debug_id DEBUG_POINTER_ID(void *Pointer)
{
    debug_id ID = {Pointer};

    return(ID);
}

#define DEBUG_UI_ENABLED 1

internal void DEBUG_HIT(debug_id ID, f32 ZValue);
internal b32 DEBUG_HIGHLIGHTED(debug_id ID, v4 *Colour);
internal b32 DEBUG_REQUESTED(debug_id ID);

internal void
DebugList(memory_arena *ModeArena, memory_arena *AudioArena, memory_arena *TranArena)
{    
    {
        DEBUG_DATA_BLOCK("Renderer");
        DEBUG_B32(Global_Renderer_TestWeirdDrawBufferSize);
        {
            DEBUG_DATA_BLOCK("Camera");
            DEBUG_B32(Global_Renderer_Camera_UseDebug);
            DEBUG_VALUE(Global_Renderer_Camera_DebugDistance);
            DEBUG_B32(Global_Renderer_Camera_RoomBased);
        }
    }

    {
        DEBUG_DATA_BLOCK("AI/Familiar");
        DEBUG_B32(Global_AI_Familiar_FollowsHero);
    }

    {
        DEBUG_DATA_BLOCK("Particles");
        DEBUG_B32(Global_Particles_Test);
        DEBUG_B32(Global_Particles_ShowGrid);
    }

    {
        DEBUG_DATA_BLOCK("Simulation");
        DEBUG_VALUE(Global_Timestep_Percentage);
        DEBUG_B32(Global_Simulation_UseSpaceOutlines);
        DEBUG_B32(Global_Simulation_ControllerRumble);
    }

    {
        DEBUG_DATA_BLOCK("Profile");
        DEBUG_UI_ELEMENT(DebugType_FrameSlider, FrameSlider);
        DEBUG_UI_ELEMENT(DebugType_LastFrameInfo, LastFrame);
        DEBUG_UI_ELEMENT(DebugType_DebugMemoryInfo, DebugMemory);
        DEBUG_UI_ELEMENT(DebugType_TopClocksList, GameUpdateAndRender);
    }

    {
        DEBUG_DATA_BLOCK("Memory");
        DEBUG_VALUE(ModeArena);
        DEBUG_VALUE(AudioArena);
        DEBUG_VALUE(TranArena);
    }
}

#else

#define TIMED_BLOCK(...)
#define TIMED_FUNCTION(...) 
#define BEGIN_BLOCK(...)
#define END_BLOCK(...)
#define FRAME_MARKER(...)

internal debug_id DEBUG_POINTER_ID(void *Pointer) {debug_id NullID = {}; return(NullID);}

#define GET_DEBUG_MOUSE_P(...)
#define SET_DEBUG_MOUSE_P(...)

// NOTE: C++ supports variatic macros to not have to change out the
// compiled out macros, everytime you change the parameters.
#define DEBUG_DATA_BLOCK(...)
#define DEBUG_VALUE(...)
#define DEBUG_BEGIN_ARRAY(...)
#define DEBUG_END_ARRAY(...)
#define DEBUG_UI_ENABLED 0
#define DEBUG_HIT(...)
#define DEBUG_HIGHLIGHTED(...) 0
#define DEBUG_REQUESTED(...) 0
#define DEBUG_BEGIN_DATA_BLOCK(...) 0
#define DEBUG_END_DATA_BLOCK(...) 0
#define DEBUG_B32(...) 0
#define DEBUGSetEventRecording(...)

#endif

#define RUINENGLASS_DEBUG_INTERFACE_H
#endif
