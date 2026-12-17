#if !defined(RUINENGLASS_WORLD_MODE_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// COULDDO(chowie): Add back robust pairwise collision rules (for physics)
// struct pairwise_collision_rule
// {
//     b32 CanCollide;
//     u32 IDA;
//     u32 IDB;
//     pairwise_collision_rule *NextInHash;
// };
// internal void AddCollisionRule(game_mode_world *WorldMode, u32 StorageIndexA, u32 StorageIndexB, b32 ShouldCollide);
// internal void ClearCollisionRulesFor(game_mode_world *WorldMode, u32 StorageIndex);

// TODO: Use type!
enum game_camera_type
{
    CameraType_None,
    CameraType_Debug,
    CameraType_Player,
    CameraType_Map,
    CameraType_Repligram,
};
struct game_camera
{
    entity_id FollowingEntityIndex;
    world_p P; // NOTE: Where camera is at
    world_p SimCenter;
    f32 OffsetZ;

    world_p TargetP; // NOTE: Where camera is trying to look at
    f32 TargetOffsetZ;

    entity_id InSpecial;
    f32 tInSpecial;

    v3 Controls;
};

struct particle_cache;
struct world_mode
{
    world *World;

    game_camera MapCamera; // COULDDO: Should we allow split-screen? You would duplicate camera struct per player!

    v3 StandardRoomDim;
    f32 TypicalFloorHeight;

    sim_region *CreationRegion;
    u32 LastUsedEntityStorageIndex; // TODO: Worry about this about wrapping - free list for IDs?

    random_series FXEntropy; // NOTE: This is entropy that does not effect gameplay
    particle_cache *ParticleCache;

    v3 LastMouseP;

    b32 UseRepligramCamera;
    // TODO: Switch to using game_camera?
    f32 TargetDolly; // = f32 TargetOffsetZ;
    f32 ScrollZ; // NOTE: Independent for each camera, (separate scroll option, -1 or 1)
    v3 DebugCameraControls;
};

struct world_sim
{
    sim_region *SimRegion;
    temporary_memory SimMemory;
};

struct world_sim_work
{
    world_p SimCenterP;
    rect3 SimBounds;
    world_mode *WorldMode;
    f32 dt;
    game_state *GameState;
};

internal void InitWorld(game_state *GameState, tran_state *TranState);

#define RUINENGLASS_WORLD_MODE_H
#endif
