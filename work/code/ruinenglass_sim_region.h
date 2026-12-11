#if !defined(RUINENGLASS_SIM_REGION_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// COULDDO: Look at the handmade hero forums, I believe this can be unioned!
struct entity_hash
{
    entity *Ptr;
};

struct brain_hash
{
    brain *Ptr;
};

introspect(category:"regular butter") struct sim_region
{
    // TODO: Need a hash table here to map stored entities indices to sim entities

    world *World;

    world_p Origin;
    rect3 Bounds;
    rect3 UpdatableBounds;

    u32 MaxEntityCount;
    u32 EntityCount;
    entity *Entities;

    u32 MaxBrainCount;
    u32 BrainCount;
    brain *Brains;

    // TODO: In the future make these a prime number since mod are
    // cheap.
    // TODO: Might as well store entities directly in there, but you
    // might lose a bit more for testing for cache. entity_hash could
    // just be entity.
    // TODO: Do I really want a hash for this?
    // NOTE: Must be a power of two
    // STUDY: These hashes do have an upfront cost (the clearing) if
    // done every frame. Prevents the max number from being
    // arbitrary. But can implement incremental clearing.
    entity_hash EntityHashInternal[4096];
    brain_hash BrainHashInternal[256];

    // STUDY: Bitfields to avoid clearing out the whole entity hash
    u64 EntityHashOccupancy[4096/64];
    u64 BrainHashOccupancy[256/64];

    // NOTE: If hits max cap, there's a chance the game can run
    // fine. Now you might say there's a quiet bug waiting to happen,
    // well that's for now.
    entity NullEntity;
};

struct test_wall
{
    f32 X;
    v2 Rel;
    v2 Delta;
    f32 MinY;
    f32 MaxY;
    v3 Normal;
};

internal entity_hash *GetHashFromID(sim_region *SimRegion, entity_id ID);

#define RUINENGLASS_SIM_REGION_H
#endif
