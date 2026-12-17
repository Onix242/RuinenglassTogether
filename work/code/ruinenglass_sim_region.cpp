/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

internal entity_traversable_point *
GetTraversable(entity *Entity, u32 Index)
{
    entity_traversable_point *Result = 0;
    if(Entity)
    {
        Assert(Index < Entity->TraversableCount);
        Result = Entity->Traversables + Index;
    }

    return(Result);
}

// NOTE: Basically means IsValid();
// STUDY: Manual currying (function)
internal entity_traversable_point *
GetTraversable(traversable_reference Ref)
{
    entity_traversable_point *Result = 
        GetTraversable(Ref.Entity.Ptr, Ref.Index);
    return(Result);
}

internal entity_traversable_point
GetSimSpaceTraversable(entity *Entity, u32 Index)
{
    entity_traversable_point Result = {};
    if(Entity)
    {
        Result.P = Entity->P;

        entity_traversable_point *Point = GetTraversable(Entity, Index);
        if(Point)
        {
            // TODO: Point wants to be rotated?
            Result.P += Point->P;
            Result.Occupier = Point->Occupier; // STUDY: Pass by value func, to copy pointers
        }
    }

    return(Result);
}

// STUDY: Internal functions can be passed directly if the struct is small!
internal entity_traversable_point
GetSimSpaceTraversable(traversable_reference Ref)
{
    entity_traversable_point Result = 
        GetSimSpaceTraversable(Ref.Entity.Ptr, Ref.Index);
    return(Result);
}

internal void
MarkBit(u64 *Array, umm Index)
{
    umm OccIndex = Index / 64;
    umm BitIndex = Index % 64;
    Array[OccIndex] |= ((u64)1 << BitIndex); // STUDY: By default bitshift always assumes 32-bit, use ULL or cast with (u64)
}

internal b32
IsEmpty(u64 *Array, umm Index)
{
    umm OccIndex = Index / 64;
    umm BitIndex = Index % 64;
    b32 Result = !(Array[OccIndex] & ((u64)1 << BitIndex)); // STUDY: By default bitshift always assumes 32-bit, use ULL or cast with (u64)
    // NOTE: Alternatively write this as "Array[OccIndex] &= ~((u64)1 << BitIndex);"
    return(Result);
}

internal void
MarkOccupied(sim_region *SimRegion, entity_hash *Entry)
{
    umm Index = Entry - SimRegion->EntityHashInternal;
    MarkBit(SimRegion->EntityHashOccupancy, Index);
}

internal void
MarkOccupied(sim_region *SimRegion, brain_hash *Entry)
{
    umm Index = Entry - SimRegion->BrainHashInternal;
    MarkBit(SimRegion->BrainHashOccupancy, Index);
}

internal entity_hash *
GetHashFromID(sim_region *SimRegion, entity_id ID)
{
    Assert(ID.Value);

    entity_hash *Result = 0;

    // STUDY: Internally chained hash
    u32 HashValue = PCGHash(ID.Value);
    foreach(u32, Offset, SimRegion->EntityHashInternal)
    {
        u32 HashMask = (Len(SimRegion->EntityHashInternal) - 1);
        u32 HashIndex = ((HashValue + Offset) & HashMask);
        entity_hash *Entry = SimRegion->EntityHashInternal + HashIndex;
        if(IsEmpty(SimRegion->EntityHashOccupancy, HashIndex))
        {
            Result = Entry;
            Result->Ptr = 0;
            break;
        }
        else if(Entry->Ptr->ID.Value == ID.Value)
        {
            Result = Entry;
            break;
        }
    }
    Assert(Result);

    return(Result);
}

internal brain_hash *
GetHashFromID(sim_region *SimRegion, brain_id ID)
{
    Assert(ID.Value);

    brain_hash *Result = 0;

    // STUDY: Internally chained hash
    u32 HashValue = PCGHash(ID.Value);
    foreach(u32, Offset, SimRegion->BrainHashInternal)
    {
        u32 HashMask = (Len(SimRegion->BrainHashInternal) - 1);
        u32 HashIndex = ((HashValue + Offset) & HashMask);
        brain_hash *Entry = SimRegion->BrainHashInternal + HashIndex;
        if(IsEmpty(SimRegion->BrainHashOccupancy, HashIndex))
        {
            Result = Entry;
            Result->Ptr = 0;
            break;
        }
        else if(Entry->Ptr->ID.Value == ID.Value)
        {
            Result = Entry;
            break;
        }
    }
    Assert(Result);

    return(Result);
}

// NOTE: Seeing if the entity happen to exist in the set
internal entity *
GetEntityByID(sim_region *SimRegion, entity_id ID)
{
    entity_hash *Entry = GetHashFromID(SimRegion, ID);
    entity *Result = Entry ? Entry->Ptr : 0;
    return(Result);
}

// NOTE: If you don't find your pointer in the region, entity pointer
// is nulled. You cannot access it not within your sim region.
internal void
LoadEntityReference(sim_region *SimRegion, entity_reference *Ref)
{
    if(Ref->Index.Value)
    {
        Ref->Ptr = GetEntityByID(SimRegion, Ref->Index);
    }
}

internal void
LoadTraversableReference(sim_region *SimRegion, traversable_reference *Ref)
{
    LoadEntityReference(SimRegion, &Ref->Entity);
}

internal b32
EntityOverlapsRectangle(v3 P, rect3 EntityVolume, rect3 Rect)
{
    b32 Result = RectanglesIntersect(Offset(EntityVolume, P), Rect);
    return(Result);
}

internal b32
EntityOverlapsEntity(entity *A, entity *B)
{
    b32 Result = RectanglesIntersect(Offset(A->CollisionVolume, A->P),
                                      Offset(B->CollisionVolume, B->P));
    return(Result);
}

// STUDY: Compared to addentity, constantly tries to add brain
// multiple times, unlike the entities that are packed uniquely into
// some place in the world. Brains are created spontaneously when the
// patterns of entities are seen in the world. When we see an entity
// with a particular brain type + id, we are trying to create
// that. But there might be that brain in the sim, so we are trying to
// attach an entity to it.
internal brain *
GetOrAddBrain(sim_region *SimRegion, brain_id ID, brain_type Type)
{
    TIMED_FUNCTION();

    brain *Result = 0;

    brain_hash *Hash = GetHashFromID(SimRegion, ID);
    Result = Hash->Ptr;

    if(!Result)
    {
        Assert(SimRegion->BrainCount < SimRegion->MaxBrainCount);
        Assert(IsEmpty(SimRegion->BrainHashOccupancy, Hash - SimRegion->BrainHashInternal)); // NOTE: Don't try to fill something already filled
        Result = SimRegion->Brains + SimRegion->BrainCount++;
        *Result = {}; // NOTE: Removed ZeroStruct here!
        Result->ID = ID;
        Result->Type = Type;

        Hash->Ptr = Result;

        MarkOccupied(SimRegion, Hash);
    }

    return(Result);
}

// STUDY: Unpack
internal void
ConnectEntityPointers(sim_region *SimRegion)
{
    TIMED_FUNCTION();

    forN(u32, EntityIndex, SimRegion->EntityCount)
    {
        entity *Entity = SimRegion->Entities + EntityIndex;

        LoadTraversableReference(SimRegion, &Entity->Occupying); // NOTE: Convert from abs pos to relative
        if(Entity->Occupying.Entity.Ptr)
        {
            Entity->Occupying.Entity.Ptr->Traversables[Entity->Occupying.Index].Occupier = Entity;
        }

        LoadTraversableReference(SimRegion, &Entity->CameFrom);
        LoadTraversableReference(SimRegion, &Entity->AutoBoostTo);
    }
}

internal void
AddEntityToHash(sim_region *SimRegion, entity *Entity)
{
    TIMED_FUNCTION();

    entity_hash *Entry = GetHashFromID(SimRegion, Entity->ID);
    Assert(IsEmpty(SimRegion->EntityHashOccupancy, Entry - SimRegion->EntityHashInternal));
    // NOTE: Either nothing in the hash slot before, which we were
    // trying to set, or it's equal to the one we are trying to put in.
    // Thus, can overset hash slots.
    Entry->Ptr = Entity;
    MarkOccupied(SimRegion, Entry);

    entity_hash *TestEntry = GetHashFromID(SimRegion, Entity->ID);
    Assert(TestEntry == Entry);
    Assert(TestEntry->Ptr == Entity);
}

// TODO: Merge simregion and simstorage?
internal void
PackEntityReference(sim_region *SimRegion, entity_reference *Ref)
{
    if(Ref->Ptr != 0)
    {
        // NOTE: E.g. Hero don't follow a deleted entity
        if(IsDeleted(Ref->Ptr))
        {
            Ref->Index.Value = 0;
        }
        else
        {
            Ref->Index = Ref->Ptr->ID;
        }
    }
    else if(Ref->Index.Value)
    {
        // NOTE: E.g. Referencing somebody that walks out of the
        // simregion, may still want to remember that. If ptr is 0, no
        // longer visible for now, but still want to store the
        // index. "Did I set the value to 0?" = trying to clear or
        // "Did the entity move out of the simregion?" = pointer
        // didn't load. If in hash table, someone must have set it to
        // 0, and trying to clear out the reference when trying to pack.
        if(SimRegion && GetHashFromID(SimRegion, Ref->Index))
        {
            // NOTE: If world creation time or if something is get
            // back, then someone must is trying to clear/rid.
            Ref->Index.Value = 0;
        }
    }
}

internal void
PackTraversableReference(sim_region *SimRegion, traversable_reference *Ref)
{
    // TODO: Pack this!
    PackEntityReference(SimRegion, &Ref->Entity);
}

internal sim_region *
BeginWorldChange(memory_arena *SimArena, world *World, world_p Origin,
                 rect3 Bounds, f32 dt)
{
    TIMED_FUNCTION();

    // TODO: If entities are stored in the world, would not need game state here

    BEGIN_BLOCK("SimArenaAlloc");
    // NOTE: Transient Storage
    // STUDY: When you pass no clear, you must _initialise everything_
    // and look side-by-side of the struct. However, we cannot do this
    // as the hashes must be cleared else we cannot use them for lookups!
    sim_region *SimRegion = PushStruct(SimArena, sim_region, NoClear());
    END_BLOCK();

    BEGIN_BLOCK("SimArenaClear");
    ZeroStruct(SimRegion->EntityHashOccupancy);
    ZeroStruct(SimRegion->BrainHashOccupancy);
    SimRegion->NullEntity = {};
    //*SimRegion = {};
    END_BLOCK();

    SimRegion->World = World;

    // STUDY: IMPORTANT: For what I want to do keep updateable bounds
    // and not simulating one rooms' worth refer to HmH start of 351!
    // We did this to reduce the number of world chunk that'll need to
    // be passed in; there'll be lots of world chunk passed in for me!
    SimRegion->Origin = Origin;
    SimRegion->Bounds = Bounds;
    SimRegion->UpdatableBounds = SimRegion->Bounds;

    // NOTE: Similar to the pushstruct with NoClear, the pusharray should be the same
    // TODO: Fine tune entity count?
    SimRegion->MaxEntityCount = 4096;
    SimRegion->EntityCount = 0;
    SimRegion->Entities = PushArray(SimArena, entity, SimRegion->MaxEntityCount, NoClear());

    SimRegion->MaxBrainCount = 256;
    SimRegion->BrainCount = 0;
    SimRegion->Brains = PushArray(SimArena, brain, SimRegion->MaxBrainCount, NoClear());

    world_p MinChunkP = MapIntoChunkSpace(World, SimRegion->Origin, GetMinCorner(SimRegion->Bounds));
    world_p MaxChunkP = MapIntoChunkSpace(World, SimRegion->Origin, GetMaxCorner(SimRegion->Bounds));

    DEBUG_VALUE(SimRegion->Origin.Chunk.x);
    DEBUG_VALUE(SimRegion->Origin.Chunk.y);
    DEBUG_VALUE(SimRegion->Origin.Chunk.z);
    DEBUG_VALUE(SimRegion->Origin.Offset_);

    for(s32 ChunkZ = MinChunkP.Chunk.z;
        ChunkZ <= MaxChunkP.Chunk.z;
        ++ChunkZ)
    {
        for(s32 ChunkY = MinChunkP.Chunk.y;
            ChunkY <= MaxChunkP.Chunk.y;
            ++ChunkY)
        {
            for(s32 ChunkX = MinChunkP.Chunk.y;
                ChunkX <= MaxChunkP.Chunk.y;
                ++ChunkX)
            {
                world_chunk *Chunk = RemoveWorldChunk(World, V3S(ChunkX, ChunkY, ChunkZ));

                if(Chunk)
                {
                    // NOTE: Check Hash - not really necessary, remove!
                    Assert(Chunk->Chunk.x == ChunkX);
                    Assert(Chunk->Chunk.y == ChunkY);
                    Assert(Chunk->Chunk.z == ChunkZ);

                    world_p ChunkP = {ChunkX, ChunkY, ChunkZ};
                    // NOTE: Map entity into camera space
                    v3 ChunkDelta = Subtract(SimRegion->World, &ChunkP, &SimRegion->Origin);
                    world_entity_block *FirstBlock = Chunk->FirstBlock;
                    world_entity_block *LastBlock = FirstBlock;
                    for(world_entity_block *Block = FirstBlock;
                        Block;
                        Block = Block->Next)
                    {
                        LastBlock = Block;

                        // NOTE: Change from unpacking entities from a block
                        forN(u32, EntityIndex, Block->EntityCount)
                        {
                            if(SimRegion->EntityCount < SimRegion->MaxEntityCount)
                            {
                                // STUDY: Store the actual entites, not its index
                                entity *Source = (entity *)Block->EntityData + EntityIndex;
                                // STUDY: Assumes you hadn't added it
                                // twice, was checked for loading
                                entity_id ID = Source->ID;

                                entity *Dest = SimRegion->Entities + SimRegion->EntityCount++;

                                Assert(Source);
                                {
                                    // NOTE: Decompression step, but not a copy!
                                    *Dest = *Source;
                                    Dest->ID = ID;
                                }

                                AddEntityToHash(SimRegion, Dest);
                                Dest->P += ChunkDelta;

                                // NOTE: Not a gameplay concern, but a region gather.
                                if(EntityOverlapsRectangle(Dest->P, Dest->CollisionVolume, SimRegion->UpdatableBounds))
                                {
                                    Dest->Flags |= EntityFlag_Active;
                                }

                                if(Dest->BrainID.Value)
                                {
                                    brain *Brain = GetOrAddBrain(SimRegion, Dest->BrainID, (brain_type)Dest->BrainSlot.Type);

                                    // If not using an array...
                                    //Assert(Dest->BrainSlot.Index < Len(Brain->Array));

                                    // TODO: Metaprogram this!
                                    // TODO: Try with sizeof(game_input::Controllers)?
                                    // STUDY: Do pointer arithmetic in
                                    // u8, else C++ can do it wrong if
                                    // it doesn't come from the same
                                    // memory allocation / pointer
                                    // granularity. If pointer
                                    // arithmetic isn't aligned to an
                                    // 8-byte boundary, C++ is allowed
                                    // to substitute to inferior
                                    // arithmetic for a speed win
                                    // (18-bytes might be troubling).
                                    u8 *Ptr = (u8 *)&Brain->Array;
                                    Ptr += sizeof(entity *)*Dest->BrainSlot.Index;
                                    Assert(Ptr <= ((u8 *)Brain + sizeof(brain) - sizeof(entity *))); // STUDY: Ensure 8-bytes aren't pointing off the end
                                    *((entity **)Ptr) = Dest;
                                }

                                // TODO: Keep a special list of room instead of full brute force?
                                // if(Dest->BrainSlot.Type == Type_brain_room)
                            }
                            else
                            {
                                InvalidCodePath;
                            }
                        }
                    }

                    // STUDY: Changed from single threaded to
                    // multithread by processing all of the head and
                    // tail end of the list. Much faster insert to not
                    // have to have to walk the list again and better
                    // walked outside the mutex!
                    AddToFreeList(World, Chunk, FirstBlock, LastBlock);
                }
            }
        }
    }

    ConnectEntityPointers(SimRegion);
    DEBUG_VALUE(SimRegion->EntityCount);

    return(SimRegion);
}

// TODO: Could make this more efficient by binning things more intelligently
internal void
EndWorldChange(sim_region *Region, world *World)
{
    TIMED_FUNCTION();

    forN(u32, EntityIndex, Region->EntityCount)
    {
        entity *Entity = Region->Entities + EntityIndex;
        if(!(Entity->Flags & EntityFlag_Deleted))
        {
            // STUDY: From simregion relative to chunk relative by
            // taking the inverse delta.
            world_p EntityP = MapIntoChunkSpace(World, Region->Origin, Entity->P);
            world_p ChunkP = EntityP;
            ChunkP.Offset_ = V3(0, 0, 0); // NOTE: Must remove offset

            v3 ChunkDelta = EntityP.Offset_ - Entity->P;

//            v3 OldEntityP = Entity->P;
            Entity->P += ChunkDelta;
            // NOTE: Finds what chunk entity should be in to put it in, vs
            // PackingIntoChunk (accelerated case a priori) = you have the chunk, then packs.
            entity *DestE = (entity *)UseChunkSpace(World, sizeof(*Entity), ChunkP);
            // TODO: This is normally the step to pack
            // NOTE: Packing must happen at store time!
            *DestE = *Entity;
            PackTraversableReference(Region, &DestE->Occupying);
            PackTraversableReference(Region, &DestE->CameFrom);
            PackTraversableReference(Region, &DestE->AutoBoostTo);

            DestE->ddP = V3(0, 0, 0);
            DestE->ddtBob = 0.0f;

//            v3 ReverseChunkDelta = Subtract(Region->World, &ChunkP, &Region->Origin);
//            v3 TestP = Entity->P + ReverseChunkDelta;
//            Assert(OldEntityP.z == TestP.z);
        }
    }
}

internal entity *
CreateEntity(sim_region *Region, entity_id ID)
{
    TIMED_FUNCTION();
    entity *Result = &Region->NullEntity;
    if(Region->EntityCount < Region->MaxEntityCount)
    {
        Result = Region->Entities + Region->EntityCount++;
    }
    else
    {
        InvalidCodePath;
    }

    // TODO: Worry about this taking a while once entities are large (sparse clear?)
    *Result = {}; // NOTE: Removed ZeroStruct here!

    Result->ID = ID;
    AddEntityToHash(Region, Result);

    return(Result);
}

internal void
DeleteEntity(sim_region *Region, entity *Entity)
{
    if(Entity)
    {
        Entity->Flags |= EntityFlag_Deleted;
    }
}

// NOTE: Camera "center" is the sim region center for this code to
// work properly. It cannot add the offset from the sim center to the
// camera as a displacement or will fail when moving between rooms at
// the change over point.
internal void
UpdateCameraForEntityMovement(game_camera *Camera, sim_region *SimRegion, world *World, entity *Entity,
                              f32 dt, f32 CameraOffsetZ)
{
    // NOTE: Only going to call this for one particular entity; no one else calls!
    Assert(Entity->ID.Value == Camera->FollowingEntityIndex.Value);

    // TODO: Keep a special list of room during unpack instead of full
    // brute force by looping over all entities?
    entity *InRoom = 0;
    entity *SpecialCamera = 0;
    forN(u32, TestIndex, SimRegion->EntityCount)
    {
        entity *TestEntity = SimRegion->Entities + TestIndex;
        if(TestEntity->BrainSlot.Type == Type_brain_room)
        {
            if(EntityOverlapsEntity(Entity, TestEntity))
            {
                InRoom = TestEntity;
            }
        }

        // TODO: Fix velocity hero resting on place!
        if(TestEntity->CameraBehaviour)
        {
            b32 Pass = EntityOverlapsEntity(Entity, TestEntity);
            if(TestEntity->CameraBehaviour & Camera_GeneralVelocityConstraint)
            {
                // STUDY: Previous pass needs to pass
                Pass = Pass && IsInRange(TestEntity->CameraMinVelocity,
                                         Length(Entity->dP),
                                         TestEntity->CameraMaxVelocity);
            }
            if(TestEntity->CameraBehaviour & Camera_DirectionalVelocityConstraint)
            {
                // STUDY: Inner product loses ability to ask how fast
                // an entity goes in any dir or arbirary motion ->
                // becomes a scalar
                Pass = Pass && IsInRange(TestEntity->CameraMinVelocity,
                                         Dot(TestEntity->CameraVelocityDirection, Entity->dP),
                                         TestEntity->CameraMaxVelocity);
            }

            if(Pass)
            {
                SpecialCamera = TestEntity;
            }
        }
    }

    // TODO: Start using a controller instead of room delta
    if(SpecialCamera)
    {
        if(IsEqual(Camera->InSpecial, SpecialCamera->ID))
        {
            // NOTE: In the same camera as last time
            Camera->tInSpecial += dt; // STUDY: Acculmulator
        }
        else
        {
            Camera->InSpecial = SpecialCamera->ID;
            Camera->tInSpecial = 0.0f;
        }
    }
    else
    {
        Clear(&Camera->InSpecial);
    }

    if(InRoom)
    {
        rect3 RoomVolume = Offset(InRoom->CollisionVolume, InRoom->P);
        v3 SimCenter = V3(GetCenter(RoomVolume).xy, RoomVolume.Min.z);

        v3 TargetP = SimCenter;
        // TODO: Hook InRoom->CameraOffset.z into initworld!
        f32 TargetOffsetZ = InRoom->CameraOffset.z = CameraOffsetZ;

        if(SpecialCamera && (Camera->tInSpecial > SpecialCamera->CameraMinTime))
        {
            // NOTE: Camera follows entity, sim region isn't thinking
            // about where the player is; it's based on the room!

            // STUDY: Distinguish between looking at a player to move
            // (with the camera following at all times) and at an area
            // to be static (player freely moves without moving the
            // camera)
            if(SpecialCamera->CameraBehaviour & Camera_Inspect)
            {
                // NOTE: Look at controlling bounding box's position = area
                TargetP = SpecialCamera->P;
            }

            if(SpecialCamera->CameraBehaviour & Camera_ViewPlayer)
            {
                // NOTE: Look at controlling player's position
                TargetP = Entity->P;
            }

            if(SpecialCamera->CameraBehaviour & Camera_Offset)
            {
                TargetOffsetZ = SpecialCamera->CameraOffset.z;
                TargetP.xy += SpecialCamera->CameraOffset.xy;
            }
        }

        Camera->SimCenter = MapIntoChunkSpace(World, SimRegion->Origin, SimCenter);
        Camera->TargetP = MapIntoChunkSpace(World, SimRegion->Origin, TargetP);
        Camera->TargetOffsetZ = TargetOffsetZ;
    }

    // NOTE: This is really the first time we mapped the CameraP
    v3 P = Subtract(World, &Camera->P, &Camera->SimCenter);
    v3 TargetP = Subtract(World, &Camera->TargetP, &Camera->SimCenter);

    f32 OffsetZ = Camera->OffsetZ;
    f32 TargetOffsetZ = Camera->TargetOffsetZ;

    v3 DeltaP = (TargetP - P);
    P += dt*DeltaP; // NOTE: Same as setting it just for testing

    f32 DeltaOffsetZ = (TargetOffsetZ - OffsetZ);
    OffsetZ += dt*DeltaOffsetZ; // NOTE: Same as setting it just for testing

    Camera->P = MapIntoChunkSpace(World, Camera->SimCenter, P);
    Camera->OffsetZ = OffsetZ;
}

// NOTE: Checking if checking should happen at all
// NOTE: Per-entity collision suppression
internal b32
CanCollide(entity *A, entity *B)
{
    b32 Result = false;

    if(A != B)
    {
        // NOTE: A should always be the higher value, swaps both ways to
        // make sure they are the same entry
        if(A->ID.Value > B->ID.Value)
        {
            Swap(entity *, A, B);
        }

        if(IsSet(A, EntityFlag_Collides) && IsSet(B, EntityFlag_Collides))
        {
            // NOTE: Property-based logic goes here
            if(HasArea(A->CollisionVolume) && HasArea(B->CollisionVolume))
            {
                Result = true;
            }
        }
    }
    return(Result);
}

internal b32
HandleCollision(entity *A, entity *B)
{
    b32 StopsOnCollision = true;

#if 0
    // STUDY: Handles symmetrical double-dispatch flip on the diagonal
    if(A->Type > B->Type)
    {
        Swap(entity *, A, B);
    }
#endif

    return(StopsOnCollision);
}

internal b32
CanOverlap(entity *Mover, entity *Region)
{
    b32 Result = false;

    if(Mover != Region)
    {
#if 0
        if(Region->Type == EntityType_Stairwell)
        {
            Result = true;
        }
#endif
    }

    return(Result);
}

internal b32
SpeculativeCollide(entity *Mover, entity *Region, v3 TestP)
{
    // NOTE: Want to know if hero is going off or on a stairwell!
    b32 Result = true;

#if 0
    // NOTE: Lets us go on stairwell only when entering from bottom or top,
    // not walk to the side and pop up where at the top / bottom
    if(Region->Type == EntityType_Stairwell)
    {
        // TODO: Needs work!
        f32 StepHeight = 0.1f;
#if 0
        Result = ((AbsoluteValue(GetEntityGroundPoint(Mover).z - Ground) > StepHeight) ||
                  ((Bary.Y > 0.1f) && (Bary.Y < 0.9f)));
#endif
        v3 MoverGroundPoint = GetEntityGroundPoint(Mover, TestP);
        f32 Ground = GetStairGround(Region, MoverGroundPoint);
        Result = (AbsoluteValue(MoverGroundPoint.z - Ground) > StepHeight);
    }
#endif

    return(Result);
}

internal b32
IsOccupied(traversable_reference Ref)
{
    b32 Result = true;

    entity_traversable_point *Dest = GetTraversable(Ref);
    if(Dest)
    {
        Result = (Dest->Occupier != 0);
    }

    return(Result);
}

// NOTE: Makes it so that no two entities can take the same space!
internal b32
TransactionalOccupy(entity *Entity, traversable_reference *DestRef, traversable_reference DesiredRef)
{
    b32 Result = false;

    entity_traversable_point *Desired = GetTraversable(DesiredRef);
    if(Desired && !Desired->Occupier)
    {
        entity_traversable_point *Dest = GetTraversable(*DestRef);
        if(Dest)
        {
            Dest->Occupier = 0;
        }
        *DestRef = DesiredRef;
        Desired->Occupier = Entity;
        Result = true;
    }

    return(Result);
}

internal void
MoveEntity(sim_region *SimRegion, entity *Entity, f32 dt, v3 ddP)
{
    world *World = SimRegion->World;

    v3 PlayerDelta = (0.5f*ddP*Sqr(dt) + Entity->dP*dt);
    Entity->dP = ddP*dt + Entity->dP;
    // TODO: Upgrade physical motion routines to handle capping the
    // maximum velocity?
//    Assert(LengthSq(Entity->dP) <= Sqr(SimRegion->MaxEntityVelocity));

    f32 DistanceRemaining = Entity->DistanceLimit;
    if(DistanceRemaining == 0)
    {
        // TODO: Do we want to formalise this number
        DistanceRemaining = 10000.0f;
    }

    forN(u32, Iteration, 4)
    {
        f32 tMin = 1.0f;
        f32 tMax = 1.0f; // STUDY: Furthest you can move is the max, we used to use to figure out how far to go through moveable space!

        f32 PlayerDeltaLength = Length(PlayerDelta);
        // TODO: What do we want to do for epsilons here
        // Think this through for the final collision code
        if(PlayerDeltaLength > 0.0f)
        {
            if(PlayerDeltaLength > DistanceRemaining)
            {
                tMin = (DistanceRemaining / PlayerDeltaLength);
            }

            v3 WallNormalMin = {};
            v3 WallNormalMax = {};
            entity *HitEntityMin = 0;
            entity *HitEntityMax = 0;
            // NOTE: All other entity indexes should start at 1
            // 0 is reserved for null entity

            v3 DesiredP = Entity->P + PlayerDelta;

            // NOTE: Optimisation to avoid entering the loop in the
            // case where the test entity is non-spatial!
            // TODO: Spatial Partition here
            forN(u32, TestHighEntityIndex, SimRegion->EntityCount)
            {
                // NOTE: If the two indices differ, check! (we cannot collide
                // against ourselves)
                entity *TestEntity = SimRegion->Entities + TestHighEntityIndex;
                if(CanCollide(Entity, TestEntity))
                {
                    v3 VolumeDim = GetDim(Entity->CollisionVolume);
                    v3 VolumeP = GetCenter(Entity->CollisionVolume);

                    v3 TestVolumeDim = GetDim(TestEntity->CollisionVolume);
                    v3 TestVolumeP = GetCenter(TestEntity->CollisionVolume);

                    v3 MinkowskiDiameter = TestVolumeDim + VolumeDim;

                    v3 MinCorner = -0.5f*MinkowskiDiameter;
                    v3 MaxCorner = 0.5f*MinkowskiDiameter;
                    // NOTE: Above is the same as {0.5f*TileSideInMeters, 0.5f*TileSideInMeters};

                    v3 Rel = ((Entity->P + VolumeP) -
                              (TestEntity->P + TestVolumeP));

                    // TODO: Do we want an open inclusion in the MaxCorner?
                    if((Rel.z >= MinCorner.z) && (Rel.z < MaxCorner.z))
                    {
                        test_wall Walls[] =
                            {
                                {MinCorner.x, V2(Rel.x, Rel.y), V2(PlayerDelta.x, PlayerDelta.y), MinCorner.y, MaxCorner.y, V3(-1, 0, 0)},
                                {MaxCorner.x, V2(Rel.x, Rel.y), V2(PlayerDelta.x, PlayerDelta.y), MinCorner.y, MaxCorner.y, V3(1, 0, 0)},
                                {MinCorner.y, V2(Rel.y, Rel.x), V2(PlayerDelta.y, PlayerDelta.x), MinCorner.x, MaxCorner.x, V3(0, -1, 0)},
                                {MaxCorner.y, V2(Rel.y, Rel.x), V2(PlayerDelta.y, PlayerDelta.x), MinCorner.x, MaxCorner.x, V3(0, 1, 0)},
                            };

                        f32 tMinTest = tMin;
                        entity *TestHitEntity = 0; // NOTE: Serves same purpose as a b32

                        v3 TestWallNormal = {};
                        foreach(u32, WallIndex, Walls)
                        {
                            test_wall *Wall = Walls + WallIndex;

                            f32 tEpsilon = 0.001f;
                            if(Wall->Delta.x != 0.0f)
                            {
                                f32 tResult = (Wall->X - Wall->Rel.x) / Wall->Delta.x;
                                f32 Y = Wall->Rel.y + tResult*Wall->Delta.y;
                                if((tResult >= 0.0f) && (tMinTest > tResult))
                                {
                                    // NOTE: tResult is the closest collision
                                    // And that the intersection points is not backwards (> 0)
                                    // Assuming that the wall exists at that point (below statement)
                                    // NOTE: Checks if hit was earlier than it used to be
                                    if((Y >= Wall->MinY) && (Y <= Wall->MaxY))
                                    {
                                        tMinTest = Max(0.0f, tResult - tEpsilon);
                                        // NOTE: Clamp against 0, to not make the player moves backwards
                                        TestWallNormal = Wall->Normal;
                                        TestHitEntity = TestEntity;
                                    }
                                }
                            }
                                        
                            // TODO: We need a concept of stepping on to vs. stepping
                            // off of here so we can prevent you from _leaving_ stairs
                            // instead of just preventing you from getting on to them.
                            if(TestHitEntity)
                            {
                                v3 TestP = Entity->P + tMinTest*PlayerDelta;
                                if(SpeculativeCollide(Entity, TestEntity, TestP))
                                {
                                    tMin = tMinTest;
                                    WallNormalMin = TestWallNormal;
                                    HitEntityMin = TestEntity;
                                }
                            }
                        }
                    }
                }
            }

            v3 WallNormal;
            entity *HitEntity;
            f32 tStop;
            if(tMin < tMax)
            {
                tStop = tMin;
                HitEntity = HitEntityMin;
                WallNormal = WallNormalMin;
            }
            else
            {
                tStop = tMax;
                HitEntity = HitEntityMax;
                WallNormal = WallNormalMax;
            }

            // NOTE: Multiply delta by minimum intersection, thus if we hit
            // something, we would only go as far as we hit
            Entity->P += tStop*PlayerDelta;
            DistanceRemaining -= tStop*PlayerDeltaLength;
            if(HitEntity)
            {
                PlayerDelta = DesiredP - Entity->P;

                // NOTE: Hit something that was overlapping and now
                // its not or vice versa
                // NOTE: If suppose to stop the player, the state does
                // not change. Pass WasOverlapping to Collision,
                // decides if player should be stopped when crossing
                // boundarary, knowing if leaving or entering it
                b32 StopsOnCollision = HandleCollision(Entity, HitEntity);
                if(StopsOnCollision)
                {
                    // NOTE: Don't stop you from leaving something
                    // that you were not supposed to be ever in. Does
                    // not change; it did not enter or exit
                    PlayerDelta = PlayerDelta - 1*Dot(PlayerDelta, WallNormal)*WallNormal;
                    // NOTE: Velocity clipping, thus will no longer has any component if a wall was hit
                    Entity->dP = Entity->dP - 1*Dot(Entity->dP, WallNormal)*WallNormal;
                }
            }
            else
            {
                break;
            }
        }
        else
        {
            break;
        }
    }

    if(Entity->DistanceLimit != 0)
    {
        Entity->DistanceLimit = DistanceRemaining;
    }
}

enum traversable_search_flag
{
    TraverableSearch_Unoccupied = BitSet(0),
};
// STUDY: Overwrites ClosestP
internal b32
GetClosestTraversable(sim_region *SimRegion, v3 FromP, traversable_reference *Result,
                      enum32(traversable_search_flag) Flags = 0)
{
    TIMED_FUNCTION();

    b32 Found = false;

    // TODO: Make spatial queries easy for things
    f32 ClosestDistanceSq = Sqr(1000.0f);
    forN(u32, TestEntityIndex, SimRegion->EntityCount)
    {
        entity *TestEntity = SimRegion->Entities + TestEntityIndex;
        forN(u32, PIndex, TestEntity->TraversableCount)
        {
            entity_traversable_point P =
                GetSimSpaceTraversable(TestEntity, PIndex);
            if(!(Flags & TraverableSearch_Unoccupied) || (P.Occupier == 0))
            {
                v3 ToPoint = P.P - FromP;
                // TODO: What should the hopping coeff be to prefer
                // traversable points in XY?
                //ToPoint.z = ClampAboveZero(AbsoluteValue(ToPoint.z) - 1.0f);

                f32 TestDSq = LengthSq(ToPoint);
                if(ClosestDistanceSq > TestDSq)
                {
                    // STUDY: Instead of storing the position, P.P. We are
                    // storing what the entity is semantically standing
                    // on. The thing you are standing on.
                    Result->Entity.Ptr = TestEntity;
                    Result->Entity.Index = TestEntity->ID;
                    Result->Index = PIndex;
                    ClosestDistanceSq = TestDSq;
                    Found = true;
                }
            }
        }
    }

    if(!Found)
    {
        Result->Entity.Ptr = 0;
        Result->Index = 0;
    }

    return(Found);
}

internal b32
GetClosestTraversableAlongRay(sim_region *SimRegion, v3 FromP, v3 Dir,
                              traversable_reference Skip, traversable_reference *Result,
                              enum32(traversable_search_flag) Flags = 0)
{
    TIMED_FUNCTION();

    b32 Found = false;

    forN(u32, ProbeIndex, 5)
    {
        v3 SampleP = FromP + 0.5f*(f32)ProbeIndex*Dir;
        if(GetClosestTraversable(SimRegion, SampleP, Result, Flags))
        {
            if(!IsEqual(Skip, *Result))
            {
                Found = true;
                break;
            }
        }
    }

    return(Found);
}

struct closest_entity
{
    entity *Entity;
    v3 Delta;
    f32 DistanceSq;
};
internal closest_entity
GetClosestEntityWithBrain(sim_region *SimRegion, v3 P, enum32(brain_type) Type, f32 MaxRadius = 20.0f)
{
    closest_entity Result = {};
    Result.DistanceSq = Sqr(MaxRadius); // NOTE: Max search, same as sqroot
    forN(u32, TestEntityIndex, SimRegion->EntityCount)
    {
        entity *TestEntity = SimRegion->Entities + TestEntityIndex;
        if(IsType(TestEntity->BrainSlot, Type))
        {
            v3 TestDelta = TestEntity->P - P;
            f32 TestDSq = LengthSq(TestDelta);
            if(Result.DistanceSq > TestDSq)
            {
                Result.Entity = TestEntity;
                Result.DistanceSq = TestDSq;
                Result.Delta = TestDelta;
            }
        }
    }

    return(Result);
}

internal rect3
GetWorldChunkBounds(world *World, v3s Chunk)
{
    v3 ChunkCenter = World->ChunkDimInMeters*V3i(Chunk);
    rect3 Result = AddDiameterTo(ChunkCenter, World->ChunkDimInMeters);
    return(Result);
}

