#if !defined(RUINENGLASS_WORLD_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

/* STUDY: Handling tri-state for long-term ids
  0 - No reference
  1 - Reference to something in sim range
  2 - Reference to something out of sim range

  Normally below would be the simple case if we didn't support out of
  core-sized worlds:
  0 - No reference
  1 - Reference to something
*/

// TODO: It seems like we have store ChunkX/Y/Z with each entity
// because even though the sim region gather doesn't need it at first,
// and we could get by without it, entity references pull in
// references without going through their world_chunk, thus still need
// to know the chunk X,Y,Z.
introspect(category:"world") struct world_p
{
    v3s Chunk;
    v3 Offset_; // NOTE: Offset from chunk center
};

// TODO: Could make tile chunks and make multiple chunks for X/Y/Z
// NOTE: Stores entities within a block
struct world_entity_block
{
    u32 EntityCount;
    u32 LowEntityIndex[16];
    world_entity_block *Next;

    u32 EntityDataSize; // NOTE: How much of the 64k we have actually used
    u8 EntityData[U16Max]; // NOTE: 64k bytes of data
};

struct world_chunk
{
    v3s Chunk;

    // NOTE: Querying is more important than world building, no pointer
    // Every 16 insertion and mostly in world building time
    // STUDY: To fill and move block, this must be a pointer to tell
    // where the last one was, or you have to keep a second
    // pointer. You could instead mix this with the hash, walk and
    // pull from hash. But that's not preferable.
    world_entity_block *FirstBlock;
    world_chunk *NextInHashExternal; // NOTE: External Chaining
};

// IMPORTANT: What's stored in the world is persistent data
// NOTE: Queries by chunk to decompress
struct world
{
    ticket_mutex ChangeTicket;

    // NOTE: How high something is until the next floor
    v3 ChunkDimInMeters;
    random_series GameEntropy; // TODO: STUDY: Different entropy effects/game may not need to be separate, just for now

    world_entity_block *FirstFree;

    // TODO: WorldChunkHash should probably switch to pointers if tile
    // entity blocks continue to be stored en mass directly in tile
    // chunk. Check for performance as a pointer
    // NOTE: At the moment, this must be a power of two
    // NOTE: Don't want the first lookup to be a pointer
    world_chunk *ChunkHash[4096];

    memory_arena *Arena;

    world_chunk *FirstFreeChunk;
    world_entity_block *FirstFreeBlock;
};

#define RUINENGLASS_WORLD_H
#endif
