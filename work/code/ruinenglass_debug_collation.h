#if !defined(RUINENGLASS_DEBUG_COLLATION_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#define DEBUG_FRAME_COUNT 256
#define DEBUG_MAX_VARIABLE_STACK_DEPTH 64

enum debug_variable_to_text_flag
{
    DEBUGVarToText_AddDebugUI = BitSet(0),
    DEBUGVarToText_AddName = BitSet(1),
    DEBUGVarToText_FloatSuffix = BitSet(2),
    DEBUGVarToText_LineFeedEnd = BitSet(3),
    DEBUGVarToText_NullTerminator = BitSet(4),
    DEBUGVarToText_Colon = BitSet(5),
    DEBUGVarToText_PrettyBools = BitSet(6),
    DEBUGVarToText_ShowEntireGUID = BitSet(7),
    DEBUGVarToText_AddValue = BitSet(8),
};

struct debug_tree;

struct debug_view_inline_block
{
    v2 Dim;
};

struct debug_view_profile_graph
{
    debug_view_inline_block Block;
    char *GUID;
};

struct debug_view_arena_graph
{
    debug_view_inline_block Block;
};

struct debug_view_collapsible
{
    b32 ExpandedAlways;
    b32 ExpandedAltView;
};

enum debug_view_type
{
    DebugViewType_Unknown,

    DebugViewType_Basic,
    DebugViewType_InlineBlock,
    DebugViewType_Collapsible,
};

struct debug_view
{
    debug_id ID;
    debug_view *NextInHashInternal; // TODO: Double check this is internally chained

    enum32(debug_view_type) Type;
    union
    {
        debug_view_inline_block InlineBlock;
        debug_view_collapsible Collapsible;
        debug_view_profile_graph ProfileGraph;
        debug_view_arena_graph ArenaGraph;
    };
};

// NOTE: If the profile nodes are on a frame, it can be freed the
// whole set of profile nodes along with the frame easily.
struct debug_profile_node
{
    // NOTE: Events gets flushed all at the same time, and storedevent
    // stores next chain to walk to same call site.
    struct debug_element *Element;
    struct debug_stored_event *FirstChild;
    struct debug_stored_event *NextSameParent;

    u64 Duration; // NOTE: Total duration in clocks
    u64 DurationOfChildren; // NOTE: Can get total duration without children by subtraction
    u64 ParentRelativeClock; // NOTE: Rather than begin/end
    u32 Reserved;
    u16 ThreadOrdinal;
    u16 CoreIndex;
};

// TODO: Turn into union
struct debug_stored_event
{
    union
    {
        debug_stored_event *Next;
        debug_stored_event *NextFree;
    };

    u32 FrameIndex;

    union
    {
        debug_event Event; // NOTE: Store event info = data values
        debug_profile_node ProfileNode; // NOTE: Store profile values
    };
    // NOTE: The matching block would whose parent it was in the
    // middle of that collation in EndBlock, but we would not know at
    // any other time. We won't know that info at drawing; it only
    // comes implicit of walking the array of events because we saw
    // the opens in order of the threads (and close in order too).

    // TODO: To do this a little more efficiently by doing a giant
    // stream out where we write the events forever and seek the event
    // backwards. But would probably would want to produce these
    // intermediate structures. Otherwise, it would take too much
    // processing power. You only want to collate the new ones from
    // this frame and cannot afford to look at the giant array buffers
    // all of the time to figure out what you are trying to draw.
};

struct debug_element_frame
{
    // TODO: Probably want a doubly linked-list here, walk them in
    // whatever order. Or like a tree to build them fancily.
    debug_stored_event *OldestEvent;
    debug_stored_event *MostRecentEvent;
};

struct debug_element
{
    char *OriginalGUID; // NOTE: Can never be printed! Might point into unloaded DLL.
    char *GUID;
    char *Name;
    u32 FileNameCount;
    u32 LineNumber;

    debug_type Type;

    b32 ValueWasEdited;

    // STUDY: Instead of a dynamically sized free-list to alwats
    // inspect to easily view the past/forward events within a
    // certain size, and scrub them for a time-frame. Scrubs for
    // chaining with the FrameIndex there too.
    debug_element_frame Frames[DEBUG_FRAME_COUNT];

    debug_element *NextInHashInternal; // TODO: Double check this is internally chained
};
internal char *GetName(debug_element *Element) {char *Result = Element->Name; return(Result);}

struct debug_variable_link
{
    debug_variable_link *Next;
    debug_variable_link *Prev;

    // STUDY: Pretend pairs are the above
    debug_variable_link *FirstChild;
    debug_variable_link *LastChild;

    char *Name;
    debug_element *Element;
};
internal debug_variable_link *
GetSentinel(debug_variable_link *From)
{
    // STUDY: A fake link for doubly-linked list to work
    debug_variable_link *Result = (debug_variable_link *)(&From->FirstChild);
    return(Result);
}
internal b32
HasChildren(debug_variable_link *Link)
{
    b32 Result = (Link->FirstChild != GetSentinel(Link));
    return(Result);
}

struct debug_tree
{
    v2 UIP;
    debug_variable_link *Group;

    debug_tree *Next;
    debug_tree *Prev;
};

// NOTE: Inspect variables as running application as
// necessary. Multiple trees can inspect the same information in
// different ways.

struct render_group;
struct game_assets;
struct loaded_bitmap;
struct loaded_font;
struct hha_font;

struct debug_counter_snapshot
{
    u32 HitCount;
    u64 CycleCount;
};

struct debug_counter_state
{
    char *FileName;
    char *BlockName;

    u32 LineNumber;
};

struct debug_frame
{
    // IMPORTANT: This actually gets freed as a set in FreeFrame!
    u64 BeginClock;
    u64 EndClock;
    f32 WallSecondsElapsed;

    f32 FrameBarScale;

    u32 FrameIndex;

    u32 StoredEventCount;
    u32 ProfileBlockCount;
    u32 DataBlockCount;

    debug_stored_event *RootProfileNode; // NOTE: For whole time of the frame
};

struct open_debug_block
{
    union
    {
        open_debug_block *Parent;
        open_debug_block *NextFree;
    };

    u32 StartingFrameIndex;
    debug_element *Element;
    u64 BeginClock;
    debug_stored_event *Node;
    // NOTE: We don't care about the order!

    // NOTE: Only for data blocks!
    debug_variable_link *Group;
};

struct debug_thread
{
    union
    {
        debug_thread *Next;
        debug_thread *NextFree;
    };

    u32 ID;
    u32 LaneIndex;
    open_debug_block *FirstOpenCodeBlock;
    open_debug_block *FirstOpenDataBlock;
};

#include "ruinenglass_ui.h"
// NOTE: Capture everything on frame; update frequency ~4 seconds!
struct debug_state
{
    memory_arena DebugArena;
    memory_arena PerFrameArena;

    render_group RenderGroup;
    rect2i DefaultClipRect;
    loaded_font *DebugFont;
    hha_font *DebugFontInfo;

    // TODO: Remove all of these
    object_xform TooltipXform;
    object_xform TextXform;
    object_xform ShadowXform;
    object_xform UIXform;
    object_xform BackingXform;

    v2 MenuP;
    b32 MenuActive;

    u32 SelectedIDCount;
    debug_id SelectedID[64];

    // NOTE: Getting data about state over time, small since it has to
    // be iterated all of the time when freeing memory. 
    debug_element *ElementHash[1024];
    // NOTE: UI Status
    debug_view *ViewHash[4096];
    debug_variable_link *RootGroup;
    debug_variable_link *ProfileGroup;
    debug_tree TreeSentinel;

    v2 LastMouseP;
    b32 AltUI;
    // NOTE: Let the caller suggest the interaction that should be
    // performed. Quite strange!
    debug_interaction Interaction; // NOTE: User pulls the trigger; 3 tiers
    debug_interaction HotInteraction; // NOTE: Last confirmed being hot at the time
    debug_interaction NextHotInteraction; // NOTE: Hit tesing pass -> e.g. mouse over
    b32 Paused;

    f32 LeftEdge;
    f32 RightEdge;
    f32 FontScale;
    font_id FontID;

    layout MouseTextLayout;
    u32 TotalFrameCount;

    u32 ViewingFrameOrdinal;
    // STUDY: Splitting updating pointers addresses instead of multiple pointers/arrays
    u32 MostRecentFrameOrdinal; // NOTE: Starts at 0. Frame that has finished collating
    u32 CollationFrameOrdinal; // NOTE: Starts at 1. Collation frame is the one being filled.
    u32 OldestFrameOrdinal; // NOTE: Starts at 0. Frame that's actually free
    debug_frame Frames[DEBUG_FRAME_COUNT];

    debug_element *RootProfileElement;

    u32 FrameBarLaneCount;
    debug_thread *FirstThread;
    debug_thread *FirstFreeThread;
    open_debug_block *FirstFreeBlock;

    // NOTE: Per-frame storage management.
    debug_stored_event *FirstFreeStoredEvent;

    u32 RootInfoSize;
    char *RootInfo;

    u32 TooltipCount;
    char TooltipText[16][256];
};

struct debug_stat
{
    f64 Min;
    f64 Max;
    f64 Sum;
    f64 Avg;
    u32 Count;
};

internal debug_variable_link *CloneVariableLink(debug_state *DebugState, debug_variable_link *DestGroup, debug_variable_link *Source);
internal debug_variable_link *CloneVariableLink(debug_state *DebugState, debug_variable_link *Source);
internal debug_variable_link *CreateVariableLink(debug_state *DebugState, u32 NameLength, char *Name);

internal b32
DebugIDsAreEqual(debug_id A, debug_id B)
{
    b32 Result = ((A.Value[0] == B.Value[0]) &&
                  (A.Value[1] == B.Value[1]));

    return(Result);
}

enum debug_element_add_op
{
    DebugElement_AddToGroup = BitSet(0),
    DebugElement_CreateHierarchy = BitSet(1),
};

#define RUINENGLASS_DEBUG_COLLATION_H
#endif
