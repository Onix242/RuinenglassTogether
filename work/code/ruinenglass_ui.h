#if !defined(RUINENGLASS_UI_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow & Matthew Pham $
   $Notice: $
   ======================================================================== */

// TODO: Ideally separate from debug + UI
struct debug_state;

enum debug_text_op
{
    DEBUGTextOp_DrawText,
    DEBUGTextOp_SizeText,
};

// NOTE: Right here you could replace this with a callback, this would
// be a typedef. Prefer enums over callbacks most of the time!
enum debug_interaction_type
{
    DebugInteraction_None,

    DebugInteraction_NOP,

    DebugInteraction_AutoModifyVariable,

    DebugInteraction_ToggleValue,
    DebugInteraction_DragValue,
    DebugInteraction_TearValue, // TODO: Should really be called TearTree

    DebugInteraction_Resize,
    DebugInteraction_Move,

    DebugInteraction_Select,

    DebugInteraction_ToggleExpansion,

    DebugInteraction_SetU32, // STUDY: Setting type event to change on the fly
    DebugInteraction_SetPointer,
};

struct debug_interaction
{
    debug_id ID;
    enum32(debug_interaction_type) Type;

    // NOTE: Want to store multiple parameters of an interaction,
    // both Element and Type to set the element to
    void *Target;
    union
    {
        void *Generic;
        void *Pointer;
        u32 U32;
        debug_tree *Tree;
        debug_variable_link *Link;
        debug_type DebugType;
        v2 *P;
        debug_element *Element;
    };
};

struct layout
{
    debug_state *DebugState;
    v2 MouseP;
    v2 BaseCorner; // STUDY: Could also be left margin

    u32 Depth; // TODO: Better way of processing depth as without margin originally it would have been automatic

    v2 At;
    f32 LineAdvance;
    f32 NextYDelta;
    f32 SpacingX;
    f32 SpacingY;

    u32 NoLineFeed;
    b32 LineInitialised; // STUDY: Latch for new ln, no need for getter/setters. It also allows cold-setting the depth.
};

struct layout_element
{
    // NOTE: Storage;
    layout *Layout;
    b32 Interactive;
    v2 *Dim;
    v2 *Size;
    debug_interaction Interaction;

    // NOTE: Out;
    rect2 Bounds;
};

#define RUINENGLASS_UI_H
#endif
