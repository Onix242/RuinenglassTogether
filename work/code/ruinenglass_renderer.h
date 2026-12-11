#if !defined(RUINENGLASS_RENDERER_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

/* NOTE:

   1) Everywhere outside the renderer, Y _always_ goes upwards, X to the right.

   2) All bitmaps including the render target as assumed to be bottom-up
      (meaning the first row pointer points to bottom-most row when viewed on screen).

   3) Mandatory that that all inputs to the renderer are in world
      coordinates ("metres"), NOT pixels. If for some reason something
      absolutely has to be specified in pixels that will be explicitly
      marked in the API (should occur exceedingly sparingly).

   4) Z is a special coordinate because it is broken up into discrete slices,
      and the renderer actually understands these slices (potientially). Renderer
      will not be Z-agnostic (Z-slices for sorting purposes). Z slices controls the
      _scaling_ of things, whereas Z offset inside a slice are what control Y offsetting.

   5) All colour values specified to the renderer as V4s are in non-premultipled alpha

 */

// COULDDO: Renderer will eventually be simplified to bitmaps and
// particle system, or just one thing of changing textures per entity
// or not. Is the only difference between particles and quads.

// NOTE: render_group_entry is a "compact discriminated union"
enum render_group_entry_type
{
    // NOTE: Prepend type name with enum to make identifier
    RenderGroupEntryType_render_entry_textured_quads,

    // NOTE: Composite ops
    RenderGroupEntryType_render_entry_blend_render_target,
};
struct render_group_entry_header
{
    u16 Type; // COULDDO: Remove this type field?
#if BUILD_SLOW
    u32 DebugTag;
#endif
};

//    render_entry_cliprect *Next; // COULDDO: Strip them out with a copy/linearise
// COULDDO: Simplify cliprect by combining into textured_quads
struct render_setup // COULDDO: Call this render hook or camera-centric
{
    rect2i ClipRect;
    u32 RenderTargetIndex;
    m4x4 Proj;
    v3 CameraP;
    v3 FogDirection;
    v3 FogColour; // NOTE: Alpha is modified only in the shader
    f32 FogStartDistance;
    f32 FogEndDistance;
};

// NOTE: UV coord is packed into vertex - if not altering 0-1 UV, don't need to call this
// STUDY: Instead of having individual textured quads, we have two
// separate array (SOA). Bulk vertex buffer from platform layer for
// the frame flip.
struct render_entry_textured_quads
{
    render_setup Setup;
    u32 QuadCount;
    u32 VertexArrayOffset; // NOTE: 4 Vertices per quad
};

struct render_entry_blend_render_target
{
    u32 SourceTargetIndex;
    f32 Alpha;
};

struct object_xform // TODO: Remove this, was only useful for 2D pipeline
{
    // NOTE: Upright is the bias between floors
    b32 Upright;
    v3 OffsetP;
    f32 Scale;
};

struct camera_xform
{
    b32 Orthographic;
    f32 FocalLength; // NOTE: How far away from monitor
    v3 CameraP; // NOTE: Offset in relation to ground etc.
};

enum camera_xform_flag
{
    Camera_IsOrtho = BitSet(0),
    Camera_IsDebug = BitSet(1), // NOTE: Sets game camera or debug camera
};

struct render_xform
{
    m4x3 Delta;
    m4x4_inv Proj; // IMPORTANT: Combines both world camera transform + projection matrix
};

struct render_group
{
    struct game_assets *Assets;

    v2 ScreenDim;

#if BUILD_SLOW
    u32 DebugTag;
#endif

    render_setup LastSetup;
    render_xform GameXForm; // STUDY: XForm = Transform
    render_xform DebugXForm;

    game_render_commands *Commands;

    render_entry_textured_quads *CurrentQuads;
};

struct used_bitmap_dim
{
    v3 BasisP;
    v2 Size;
    v2 Align;
    v3 P;
};

internal object_xform
DefaultUprightXform(void)
{
    object_xform Result = {};
    Result.Upright = true;
    Result.Scale = 1.0f;

    return(Result);
}

internal object_xform
DefaultFlatXform(void)
{
    object_xform Result = {};
    Result.Scale = 1.0f;

    return(Result);
}

// NOTE: This is only for test
/*
struct render_entry_coordinate_system
{
    // NOTE: Homogenous Affine transform (transform center scaling and
    // rotation, hence why it's not linear)
    v2 Origin;
    // NOTE: Homogenous Linear tranform
    // {
    v2 XAxis;
    v2 YAxis;
    // }
    // NOTE: Don't need projection stuff [0, 0, 1]
    v4 Colour;
    loaded_bitmap *Texture;
    loaded_bitmap *NormalMap;

    // NOTE: Pixels in chunk
    //f32 PixelsToMeters; // TODO: Need to store for lighting

    environment_map *Top;
    environment_map *Middle;
    environment_map *Bottom;
};
*/

/*
// NOTE: Handle buffers that is written to, cannot simply remove pitch!
struct writable_bitmap
{
    s32 Pitch;
};
*/

struct environment_map
{
    loaded_bitmap LOD[4]; // NOTE: Level Of Detail
    f32 Pz;
};

inline void PushSetup(render_group *Group, render_setup *NewSetup);

// STUDY: Restore clip rects
struct transient_clip_rect
{
    transient_clip_rect(render_group *RenderGroupInit, rect2i NewClipRect)
    {
        RenderGroup = RenderGroupInit; // STUDY: Can't copy out-of-scope so must copy for no reason

        render_setup NewSetup = RenderGroup->LastSetup;
        OldClipRect = NewSetup.ClipRect;
        NewSetup.ClipRect = NewClipRect;
        PushSetup(RenderGroup, &NewSetup);
    }

    // STUDY: Option for no override
    transient_clip_rect(render_group *RenderGroupInit)
    {
        RenderGroup = RenderGroupInit; // STUDY: Can't copy out-of-scope so must copy for no reason
        OldClipRect = RenderGroup->LastSetup.ClipRect;
    }

    ~transient_clip_rect(void)
    {
        render_setup NewSetup = RenderGroup->LastSetup;
        NewSetup.ClipRect = OldClipRect;
        PushSetup(RenderGroup, &NewSetup);
    }

    render_group *RenderGroup;
    rect2i OldClipRect;
};

//
//
//

// IMPORTANT: STUDY: The crucial aspect of multithreading programming
// is that we don't know where to put back the results. HmH 324 39m
// "concurrency is one thing but flow control is really the harder
// thing".
struct texture_op_allocate
{
    v2s Dim;
    void *Data;
    void **ResultHandle;
};
// STUDY: Deallocation is easier because it's not going to talk to us
// anymore. You don't need to know that you even need to do it!
struct texture_op_deallocate
{
    void *Handle;
};
// STUDY: Deferred textures. It can be platform generic, where the
// bitmap renderer could still process them, but would throw them
// away. We could also make it part of a regular stream and pass it
// along.
struct texture_op
{
    texture_op *Next;
    b32 IsAllocate;
    union
    {
        texture_op_allocate Allocate;
        texture_op_deallocate Deallocate;
    };
};

struct camera_params
{
    f32 FocalLength;
};
internal camera_params
GetStandardCameraParams(u32 WidthInPixels, f32 FocalLength)
{
    camera_params Result;

    Result.FocalLength = FocalLength; // NOTE: Changes how much contraction there's for the perspective

    return(Result);
}

#define RUINENGLASS_RENDERER_H
#endif
