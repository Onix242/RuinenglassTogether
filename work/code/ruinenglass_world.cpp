/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "ruinenglass_world.h"

// TODO: Think about what the real safe margin is
#define TILE_CHUNK_SAFE_MARGIN (INT32_MAX/64)
#define TILES_PER_CHUNK 8

// #define TILE_CHUNK_UNINITIALISED INT32_MAX
// 
// internal world_p
// NullP(void)
// {
//     world_p Result = {};
//     Result.Chunk.x = TILE_CHUNK_UNINITIALISED;
// 
//     return(Result);
// }
// 
// internal b32
// IsValid(world_p P)
// {
//     b32 Result = (P.Chunk.x != TILE_CHUNK_UNINITIALISED);
//     return(Result);
// }

internal b32
IsCannonical(f32 ChunkDim, f32 TileRel)
{
    // TODO: Fix floating point math, so that this can be exact?
    f32 Epsilon = 0.01f;
    b32 Result = ((TileRel >= -(0.5f*ChunkDim + Epsilon)) &&
                  (TileRel <= (0.5f*ChunkDim + Epsilon)));

    return(Result);
}

internal b32
IsCannonical(world *World, v3 Offset)
{
    b32 Result = (IsCannonical(World->ChunkDimInMeters.x, Offset.x) &&
                  IsCannonical(World->ChunkDimInMeters.y, Offset.y) &&
                  IsCannonical(World->ChunkDimInMeters.z, Offset.z));

    return(Result);
}

internal b32
AreInSameChunk(world *World, world_p *A, world_p *B)
{
    Assert(IsCannonical(World, A->Offset_));
    Assert(IsCannonical(World, B->Offset_));

    b32 Result = ((A->Chunk.x == B->Chunk.x) &&
                  (A->Chunk.y == B->Chunk.y) &&
                  (A->Chunk.z == B->Chunk.z));

    return(Result);
}

// STUDY: Clearing to 0 is convenient. But wanting to have an
// initialiser becomes constructor-esque.
internal void
ClearWorldEntityBlock(world_entity_block *Block)
{
    Block->EntityCount = 0;
    Block->Next = 0;
    Block->EntityDataSize = 0;
}

// STUDY: Get it out of the hash chain? The person who's pointing
// to it. We don't have a previous pointer. Would need a loop to implement.
// IMPORTANT: STUDY: Split GetWorldChunk into multiple entry
// points. Both uses its logic, but does different things on the
// outset. Removing the world chunk requires removing the
// "in-pointer", return to where its pointer would have been.
internal world_chunk **
GetWorldChunkInternal(world *World, v3s Chunk)
{
    // NOTE: Outer-most tile cannot be occupied, never ask for one!
    Assert(Chunk.x > -TILE_CHUNK_SAFE_MARGIN);
    Assert(Chunk.y > -TILE_CHUNK_SAFE_MARGIN);
    Assert(Chunk.z > -TILE_CHUNK_SAFE_MARGIN);
    Assert(Chunk.x < TILE_CHUNK_SAFE_MARGIN);
    Assert(Chunk.y < TILE_CHUNK_SAFE_MARGIN);
    Assert(Chunk.z < TILE_CHUNK_SAFE_MARGIN);

    u32 HashValue = MullerHash(Chunk);
    // NOTE: A wrapping number that fits in the array size
    u32 HashSlot = HashValue & (Len(World->ChunkHash) - 1);

    // NOTE: Hash table with an extenal linked list is called
    // "external chaining".
    // STUDY: To get the in-pointer, look at the & and the deferenced
    // version. Always return in-pointer, as its always valid!
    // STUDY: This is slightly different to what was, adds to end than beginning
    world_chunk **HashChunk = &World->ChunkHash[HashSlot];
    while(*HashChunk &&
          !((Chunk.x == (*HashChunk)->Chunk.x) && // NOTE: Hash table unmatching criteria
            (Chunk.y == (*HashChunk)->Chunk.y) &&
            (Chunk.z == (*HashChunk)->Chunk.z)))
    {
        HashChunk = &(*HashChunk)->NextInHashExternal;
    }

    return(HashChunk);
}

// STUDY: X,Y,Z is ID. They don't care how big the chunk is.
internal world_chunk *
GetWorldChunk(world *World, v3s Chunk, memory_arena *Arena = 0)
{
    world_chunk **ChunkPtr = GetWorldChunkInternal(World, Chunk);
    world_chunk *Result = *ChunkPtr;
    if(!Result && Arena)
    {
        if(!World->FirstFreeChunk)
        {
            // NOTE: Found no chunk
            // STUDY: Must init other data, we don't want to clear to 0
            // cause that's a lot of memory to clear if it doesn't have to.
            World->FirstFreeChunk = PushStruct(Arena, world_chunk, NoClear());
            World->FirstFreeChunk->NextInHashExternal = 0;
        }

        Result = World->FirstFreeChunk;
        World->FirstFreeChunk = Result->NextInHashExternal;

        Result->FirstBlock = 0;
        Result->Chunk = Chunk;

        // STUDY: Check the slot of any in-pointer
        Result->NextInHashExternal = *ChunkPtr;
        *ChunkPtr = Result; // NOTE: Push on to singly-linked list as they get pushed onto the hash
    }

    return(Result);
}

internal world_chunk *
RemoveWorldChunk(world *World, v3s Chunk)
{
    TIMED_FUNCTION();

    BeginTicketMutex(&World->ChangeTicket);

    world_chunk **ChunkPtr = GetWorldChunkInternal(World, Chunk);
    world_chunk *Result = *ChunkPtr;
    if(Result)
    {
        // STUDY: Take in slot, leap-frog to what we actually have, removing from the list
        *ChunkPtr = Result->NextInHashExternal;
    }

    EndTicketMutex(&World->ChangeTicket);

    return(Result);
}

// TODO: Clean up this memory if we were to unwind this structure!
// NOTE: This is for restarting a game - memory is guaranteed the first time
internal world *
CreateWorld(v3 ChunkDimInMeters, memory_arena *ParentArena)
{
    world *World = PushStruct(ParentArena, world);

    World->ChunkDimInMeters = ChunkDimInMeters;
    World->FirstFree = 0;
    World->Arena = ParentArena;

    random_series PCG;
    RandomSeed(&PCG, 1234);
    World->GameEntropy = PCG;

    return(World);
}

// TODO: Make a version that does all 3 axis & keep for 1 axis
// STUDY: Rounds to nearest tile from 0.5f. To then add however many
// tiles that was to wherever the tile is. Add the relative amount and
// subtract how much it went.
// _____________________
// |   0.5   ||         |
// |    *---->--------->
// |         ||         |
// ---------------------
//           >0.5      >1.0
// We would like to add .5, then divide. If it was .5, it would round
// to 1. Then do a standard truncation towards 0.
internal void
RecanonicaliseCoord(f32 ChunkDim, s32 *Tile, f32 *TileRel)
{
    // NOTE: Strided-lookup
    // TODO: Do something that does not use the divide/multiply method
    // for canonicalising, it can end up rounding back on to the tile
    // you just came from.

    // NOTE: Wrapping is not allowed, so all coordinares are assumed
    // to be in the safe margin!
    // TODO: Assert that we are nowhere near the edges of the world

    // STUDY: Rounding after a divide means our chunks are centered. Of
    // where our canonicalise of our position. Center point that needs
    // to expand!
    s32 Offset = RoundF32ToS32(*TileRel / ChunkDim); // NOTE: Negative offset after round, ChunkDim +tive, TileRel -tive
    *Tile += Offset; // NOTE: Delta is treated, here Bottom-left corner of a tile, tile-relative
    *TileRel -= (f32)Offset*ChunkDim;

    /*
      NOTE: Tile-relative position, hopes to be 0 and the tile-side in
      pixels could offset so it is outside of that range.  However,
      far that offset implies we would have to go to get to the
      correct tiles. Compute offset into tile index to be on the
      correct tiles. Reset tile-relative offset so that it is within
      the correct tile we are on by subtracting the offset from the
      tile-relative position - already moves so much tiles over and
      can subtract that many tiles worth of pixels.
    */

    Assert(IsCannonical(ChunkDim, *TileRel));
}

// TODO: In the future, remove offset and keep the 3 indicies (only store in chunk)
// NOTE: Offset - a way of moving things around
internal world_p
MapIntoChunkSpace(world *World, world_p BaseP, v3 Offset)
{
    world_p Result = BaseP;

    // NOTE: Treat position as if it was updated
    Result.Offset_ += Offset;
    RecanonicaliseCoord(World->ChunkDimInMeters.x, &Result.Chunk.x, &Result.Offset_.x);
    RecanonicaliseCoord(World->ChunkDimInMeters.y, &Result.Chunk.y, &Result.Offset_.y);
    RecanonicaliseCoord(World->ChunkDimInMeters.z, &Result.Chunk.z, &Result.Offset_.z);

    return(Result);
}

// NOTE: Difference in tiles between the two positions (multiplied by
// however big the tiles are). With the delta between offsets.
internal v3
Subtract(world *World, world_p *A, world_p *B)
{
    v3 dTile = V3i(A->Chunk - B->Chunk);
    v3 Result = (World->ChunkDimInMeters*dTile) + (A->Offset_ - B->Offset_);
    return(Result);
}

internal b32
HasRoomFor(world_entity_block *Block, u32 Size)
{
    b32 Result = ((Block->EntityDataSize + Size) <= sizeof(Block->EntityData)); // STUDY: We always try to succeed in packing
    return(Result);
}

// TODO: We are block-copying for now!
internal void *
UseChunkSpace(world *World, u32 Size, world_chunk *Chunk)
{
    if(!Chunk->FirstBlock || !HasRoomFor(Chunk->FirstBlock, Size))
    {
        // NOTE: Make a new block, arena (secondary fallback) or free store
        // STUDY: Dequeue off freelist
        if(!World->FirstFreeBlock)
        {
            World->FirstFreeBlock = PushStruct(World->Arena, world_entity_block);
            World->FirstFreeBlock->Next = 0;
        }

        world_entity_block *NewBlock = World->FirstFreeBlock;
        World->FirstFreeBlock = NewBlock->Next; // STUDY: Always pops off the new freelist, must be one since we always allocate a new block

        ClearWorldEntityBlock(NewBlock);

        NewBlock->Next = Chunk->FirstBlock;
        Chunk->FirstBlock = NewBlock;

        /*
          STUDY: Compare the simplicity of above vs below for a linked-list
        world_entity_block *NewBlock = World->FirstFreeBlock;
        if(NewBlock)
        {
            World->FirstFreeBlock = NewBlock->Next;
        }
        else
        {
            // NOTE: Make a new block
            PushStruct(world_entity_block);
        }
        */
    }

    world_entity_block *Block = Chunk->FirstBlock;

    // STUDY: Verify that the space is successfully gotten
    Assert(HasRoomFor(Block, Size));
    u8 *Dest = (Block->EntityData + Block->EntityDataSize);
    Block->EntityDataSize += Size; // STUDY: Like pushing onto an arena
    ++Block->EntityCount;

    return(Dest);
}

// NOTE: Same as above, use when you need to find where you're going
// to pack it.
internal void *
UseChunkSpace(world *World, u32 Size, world_p At)
{
    TIMED_FUNCTION();

    BeginTicketMutex(&World->ChangeTicket);

    world_chunk *Chunk = GetWorldChunk(World, At.Chunk, World->Arena);
    Assert(Chunk);
    void *Result = UseChunkSpace(World, Size, Chunk);

    EndTicketMutex(&World->ChangeTicket);

    return(Result);
}

// TODO: Meta-programming could do a free list
internal void
AddToFreeList(world *World, world_chunk *Old, world_entity_block *FirstBlock, world_entity_block *LastBlock)
{
    TIMED_FUNCTION();

    BeginTicketMutex(&World->ChangeTicket);
    Old->NextInHashExternal = World->FirstFreeChunk;
    World->FirstFreeChunk = Old;

    if(FirstBlock)
    {
        Assert(LastBlock);
        LastBlock->Next = World->FirstFreeBlock;
        World->FirstFreeBlock = FirstBlock;
    }
    EndTicketMutex(&World->ChangeTicket);
}

