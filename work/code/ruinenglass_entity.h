#if !defined(RUINENGLASS_ENTITY_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

struct entity;

struct entity_id
{
    u32 Value; // NOTE: Non-modifiable
};
internal b32
IsEqual(entity_id A, entity_id B)
{
    b32 Result = (A.Value == B.Value);
    return(Result);
}
internal void
Clear(entity_id *A)
{
    A->Value = 0;
}

#define HIT_POINT_SUB_COUNT 4
struct hit_point
{
    // TODO: Bake down into one variable
    u8 Flags;
    u8 FilledAmount;
};

// TODO: Switch back to union?
struct entity_reference
{
    entity *Ptr;
    entity_id Index; // STUDY: Use if making a decision if anything is there
};
internal b32
ReferencesAreEqual(entity_reference A, entity_reference B)
{
    b32 Result = ((A.Ptr == B.Ptr) &&
                  (A.Index.Value == B.Index.Value));
    return(Result);
}

// TODO: Switch back to union?
struct traversable_reference
{
    entity_reference Entity;
    u32 Index;
};
internal b32
IsEqual(traversable_reference A, traversable_reference B)
{
    // STUDY: If the comparison was of a union, you would only have to
    // compare one. We'll compare whatever would be larger, but we can
    // compare the whole thing.
    b32 Result = (ReferencesAreEqual(A.Entity, B.Entity) &&
                  (A.Index == B.Index));

    return(Result);
}

// TODO: Switch rooms from being brains to entity flags instead
// NOTE: Flag is something that gets persisted
enum entity_flags
{
    EntityFlag_Collides = BitSet(0),
    EntityFlag_Deleted = BitSet(1),
    EntityFlag_Active = BitSet(2),
//    EntityFlag_Traversable = BitSet(4), // TODO: Might be interesting for optimisation, but the point should be enough

    // NOTE: Debug flag. Was BitSet(31) but is signed
    // Unsigned is BitSet(30)
};

struct entity_traversable_point
{
    v3 P;
    // STUDY: Don't need to pack the entity_reference, entities know
    // what they are standing on; just pack the entity ptr
    entity *Occupier;
};

// TODO: This may not scale that well?
struct move_spec
{
    b32 UnitMaxAccelVector;
    f32 Speed; // m/s^2, we are multiplying by seconds to get the meters out
    f32 Drag;
};

// STUDY: You could decide to do, like an immobile mode, but really
// would a tree move at all it was planted and _didn't have a head_?
enum entity_movement_mode
{
    MovementMode_Planted,
    MovementMode_Hopping,
    MovementMode_Floating, // NOTE: Could be the same as planted since you are talking about a point displacement

    MovementMode_AngleOffset,
    MovementMode_AngleAttackSwipe,
};
enum entity_visible_piece_flag
{
    PieceMove_AxesDeform = BitSet(0),
    PieceMove_BobOffset = BitSet(1),
    PieceType_Cube = BitSet(2),
};
struct entity_visible_piece
{
    enum32(asset_type_id) AssetType;
    v2 Dim;
    v3 Offset;
    v4 Colour;
    enum32(entity_visible_piece_flag) Flags;
};

// TODO(chowie): I think all entities should have a basis vector?
// NOTE(chowie): Constant = bones doesn't change value from prev keyframe
enum xform_constant_flags
{
    Translation_Constant = BitSet(1),
    Orientation_Constant = BitSet(2),
    Scale_Constant       = BitSet(3), // NOTE(chowie): Scale may not exist
};

struct basis
{
    v3 XAxis; /* YAxis and ZAxis == Perp(XAxis) */
    v3 Offset;
    f32 Zoom;
};

enum camera_behaviour
{
    Camera_Inspect = BitSet(0),
    Camera_Offset = BitSet(1),
    Camera_ViewPlayer = BitSet(2),
    Camera_GeneralVelocityConstraint = BitSet(3),
    Camera_DirectionalVelocityConstraint = BitSet(4),
};
// STUDY: d is the derivative, in this case the first.
// dd is the second etc...
introspect(category:"regular butter") struct entity
{
    //
    // NOTE: Things we've thought about
    //

    // NOTE: These are only for the sim region
    entity_id ID; // NOTE: Only for hash lookups

    brain_slot BrainSlot; // NOTE: These are the 'entity types'
    brain_id   BrainID;
    
    enum32(camera_behaviour) CameraBehaviour;
    f32 CameraMinVelocity;
    f32 CameraMaxVelocity;
    f32 CameraMinTime;
    v3 CameraOffset;
    v3 CameraVelocityDirection;

    //
    // NOTE: Everything below is not worked out yet
    //

    enum32(entity_flags) Flags;

    // STUDY: Acceleration doesn't persist frame-to-frame, only blocks
    // being positioned to. ddP is thus only a temporary accumulator,
    // forces to objects.
    v3 P;
    v3 dP;
    v3 ddP; // NOTE: This is an accumulator! Do not pack this

    f32 DistanceLimit;

    rect3 CollisionVolume;

    // NOTE: Almost like an entity type, but allows to vary the size
    // of things more and be more crazy - compression later!

    f32 FacingDirection;
    f32 tBob;
    f32 dtBob;
    f32 ddtBob; // NOTE: This is an accumulator! Do not pack this

    // NOTE: This is for "stairs"
    s32 dAbsTileZ;

    // TODO: Should hitpoint themselves be entities?
    u32 HitPointMax;
    hit_point HitPoint[16];

    // NOTE: Only for stairwells!
    v2 WalkableDim;
    f32 WalkableHeight;

    enum32(entity_movement_mode) MovementMode;
    f32 tMovement;
    traversable_reference Occupying;
    traversable_reference CameFrom;
    traversable_reference AutoBoostTo;

    v3 AngleBase;
    f32 AngleCurrent;
    f32 AngleStart;
    f32 AngleTarget;
    f32 AngleCurrentDistance;
    f32 AngleBaseDistance;
    f32 AngleSwipeDistance;

    v2 XAxis;
    v2 YAxis;

    v2 FloorDisplace;

    u32 TraversableCount;
    entity_traversable_point Traversables[16];

    u32 PieceCount;
    entity_visible_piece Pieces[4]; // NOTE: 0 is the most "on top" piece, N is the "on bottom"

    // COULDDO: Generation index so we know how "up to date" the entity is.
};

// #define InvalidP V3(100000.0f, 100000.0f, 100000.0f);

internal b32 
IsSet(entity *Entity, u32 Flag)
{
    b32 Result = Entity->Flags & Flag;
    return(Result);
}

internal b32
IsDeleted(entity *Entity)
{
    b32 Result = IsSet(Entity, EntityFlag_Deleted);
    return(Result);
}

internal void
AddFlags(entity *Entity, u32 Flag)
{
    Entity->Flags |= Flag;
}

internal v3
GetEntityGroundPoint(entity *Entity, v3 ForEntityP)
{
    v3 Result = ForEntityP;
    return(Result);
}

internal v3
GetEntityGroundPoint(entity *Entity)
{
    v3 Result = GetEntityGroundPoint(Entity, Entity->P);
    return(Result);
}

internal f32
GetStairGround(entity *Entity, v3 AtGroundPoint)
{
    rect2 RegionRect = AddDiameterTo(Entity->P.xy, Entity->WalkableDim);
    v2 Bary = Clamp01(GetBarycentric(RegionRect, AtGroundPoint.xy));
    f32 Result = Entity->P.z + Bary.y*Entity->WalkableHeight;

    return(Result);
}

#define RUINENGLASS_ENTITY_H
#endif
