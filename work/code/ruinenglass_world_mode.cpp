/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// TODO: Figure out why the height dim is of a different ratio?
// E.g. V2(0.5f*TileSideInMeters, TileSideInMeters)
// COULDDO: Move out to the world creation utilities, once they exist,
// make it nice & localised so tile size doesn't have to be fixed.
#define TileSideInMeters 1.0f
#define ROOM_RADIUSX 10
#define ROOM_RADIUSY 4

// COULDDO: Shadows will have to be special-cased as they require
// their own path as well. Probably with tagging - the renderer will
// need to know shadows and not treat them as normal objects if two
// shadows overlap (and double darken).
#define ShadowAlpha 0.5f

internal rect3
MakeSimpleGroundedCollision(v3 Dim, v3 Offset = V3(0, 0, 0))
{
    rect3 Result = AddDiameterTo(V3(Offset.x, 0 + Offset.y, 0.5f*Dim.z + Offset.z), Dim);
    return(Result);
}

internal void
AddPiece(entity *Entity, asset_type_id AssetType, v2 Dim, v3 Offset, v4 Colour, u32 Flags = 0)
{
    Assert(Entity->PieceCount < Len(Entity->Pieces));
    entity_visible_piece *Piece = Entity->Pieces + Entity->PieceCount++;
    Piece->AssetType = AssetType;
    Piece->Dim = Dim;
    Piece->Offset = Offset;
    Piece->Colour = Colour;
    Piece->Flags = Flags;
}

internal void
AddPiece(entity *Entity, asset_type_id AssetType, f32 Height, v3 Offset, v4 Colour, u32 Flags = 0)
{
    AddPiece(Entity, AssetType, V2(0, Height), Offset, Colour, Flags);
}

internal brain_id
AddBrain(world_mode *WorldMode)
{
    brain_id ID = {++WorldMode->LastUsedEntityStorageIndex};
    return(ID);
}

internal entity_id
AllocateEntityID(world_mode *WorldMode)
{
    entity_id Result = {++WorldMode->LastUsedEntityStorageIndex};
    return(Result);
}

// NOTE: Do we need to have a begin/end paradigm for adding
// entities so that they can be brought into the high set when
// they are added and in the camera region?
internal entity *
BeginEntity(world_mode *WorldMode)
{
//    Assert(WorldMode->CreationBufferIndex < Len(WorldMode->CreationBuffer));
//    entity *Entity = WorldMode->CreationBuffer + WorldMode->CreationBufferIndex++;
//    *Entity = {};

    entity *Entity = CreateEntity(WorldMode->CreationRegion, AllocateEntityID(WorldMode));
    Entity->XAxis = V2(1, 0);
    Entity->YAxis = Perp(Entity->XAxis);

    return(Entity);
}

// STUDY: Passing the P doesn't need to happen on creation, reduce
// storing instead passing at the end.
// STUDY: Streaming in and out doesn't require a deletion strategy,
// simply stop streaming out
internal void
EndEntity(world_mode *WorldMode, entity *Entity, world_p P)
{
//    --WorldMode->CreationBufferIndex;
//    Assert(EntityLow == (WorldMode->CreationBuffer + WorldMode->CreationBufferIndex));
    
    Entity->P = Subtract(WorldMode->World, &P, &WorldMode->CreationRegion->Origin); // NOTE: We don't need to store chunk as entity would be in a chunk, just need to know its offset
//    PackEntityIntoWorld(WorldMode->World, 0, EntityLow, P);
}

internal entity *
BeginGroundedEntity(world_mode *WorldMode)
{
    entity *Entity = BeginEntity(WorldMode);

    return(Entity);
}

// NOTE: Since we don't have tiles anymore, this is just a positioning aid
internal world_p
ChunkPFromTileP(world *World, v3s AbsTile,
                v3 AdditionalOffset = V3(0,0,0))
{
    world_p BasePos = {};

    f32 TileDepthInMeters = World->ChunkDimInMeters.z;

    v3 TileDim = V3(TileSideInMeters, TileSideInMeters, TileDepthInMeters);
    v3 Offset = (TileDim*V3((f32)AbsTile.x, (f32)AbsTile.y, (f32)AbsTile.z));
    Offset.z -= 0.4f*TileDepthInMeters; // NOTE: Only needed to move the centroid of the floor downwards for simregion gathering
    world_p Result = MapIntoChunkSpace(World, BasePos, AdditionalOffset + Offset);

    Assert(IsCannonical(World, Result.Offset_));

    return(Result);
}

internal void
InitHitPoints(entity *EntityLow, u32 HitPointCount)
{
    Assert(HitPointCount <= Len(EntityLow->HitPoint));
    EntityLow->HitPointMax = HitPointCount;
    forN(u32, HitPointIndex, EntityLow->HitPointMax)
    {
        hit_point *HitPoint = EntityLow->HitPoint + HitPointIndex;
        HitPoint->Flags = 0;
        HitPoint->FilledAmount = HIT_POINT_SUB_COUNT;
    }
}

internal void
AddMonstar(world_mode *WorldMode, world_p P, traversable_reference StandingOn)
{
    entity *Entity = BeginGroundedEntity(WorldMode);
    AddFlags(Entity, EntityFlag_Collides);

    InitHitPoints(Entity, 3);

    Entity->BrainSlot = BrainSlotFor(brain_monstar, Body);
    Entity->BrainID = AddBrain(WorldMode);
    Entity->Occupying = StandingOn;

    AddPiece(Entity, Asset_Shadow, 4.5f, V3(0, 0, 0), V4(1, 1, 1, ShadowAlpha));
    AddPiece(Entity, Asset_Torso, 4.5f, V3(0, 0, 0), V4(1, 1, 1, 1));

    EndEntity(WorldMode, Entity, P);
}

internal void
AddSnakeSegment(world_mode *WorldMode, world_p P, traversable_reference StandingOn,
                brain_id BrainID, u32 SegmentIndex) // NOTE: Pass in same brain_id to be aggregated up
{
    entity *Entity = BeginGroundedEntity(WorldMode);
    AddFlags(Entity, EntityFlag_Collides);

    Entity->BrainSlot = IndexedBrainSlotFor(brain_snake, Segments, SegmentIndex);
    Entity->BrainID = BrainID;
    Entity->Occupying = StandingOn;

    InitHitPoints(Entity, 3);

    AddPiece(Entity, Asset_Shadow, 1.5f, V3(0, 0, 0), V4(1, 1, 1, 0.5f*ShadowAlpha));
    AddPiece(Entity, SegmentIndex ? Asset_Torso : Asset_Head, 1.5f, V3(0, 0, 0.25f), V4(1, 1, 1, 1), PieceMove_BobOffset);

    EndEntity(WorldMode, Entity, P);
}

internal void
AddFamiliar(world_mode *WorldMode, world_p P, traversable_reference StandingOn)
{
    entity *Entity = BeginGroundedEntity(WorldMode);

    Entity->BrainSlot = BrainSlotFor(brain_familiar, Head);
    Entity->BrainID = AddBrain(WorldMode);
    Entity->Occupying = StandingOn;

    AddPiece(Entity, Asset_Shadow, 2.5f, V3(0, 0, 0), V4(1, 1, 1, 0.5f*ShadowAlpha));
    AddPiece(Entity, Asset_Head, 2.5f, V3(0, 0, 0.25f), V4(1, 1, 1, 1), PieceMove_BobOffset);

    EndEntity(WorldMode, Entity, P);
}

// TODO: Remove!
struct standard_room
{
    world_p P[64][64];
    traversable_reference Ground[64][64];
};
internal standard_room
AddStandardRoom(world_mode *WorldMode, v3s AbsTile,
                random_series *Series, b32 LeftHole, b32 RightHole,
                s32 RadiusX = ROOM_RADIUSX, s32 RadiusY = ROOM_RADIUSY)
{
    world *World = WorldMode->World;
    standard_room Result = {};

    LeftHole = true;
    RightHole = true;

    for(s32 OffsetY = -RadiusY;
        OffsetY <= RadiusY;
        ++OffsetY)
    {
        for(s32 OffsetX = -RadiusX;
            OffsetX <= RadiusX;
            ++OffsetX)
        {
            world_p P = ChunkPFromTileP(WorldMode->World,
                                        V3S(AbsTile.x + OffsetX, AbsTile.y + OffsetY, AbsTile.z));

            traversable_reference StandingOn = {};

            if(LeftHole &&
               (OffsetX >= -5) &&
               (OffsetX <= -3) &&
               (OffsetY >= 0) &&
               (OffsetY <= 1))
            {
                // NOTE: Hole down to floor below
            }
            else if(RightHole &&
                   (OffsetX >= 3) &&
                   (OffsetX <= 4) &&
                   (OffsetY >= -1) &&
                   (OffsetY <= 2))
            {
            }
            else
            {
                P.Offset_.x += 0.0f*RandomBilateral(Series);
                P.Offset_.y += 0.0f*RandomBilateral(Series);
                P.Offset_.z += 0.5f + 0.5f*RandomUnilateral(Series);

                entity *Entity = BeginGroundedEntity(WorldMode);
                StandingOn.Entity.Ptr = Entity;
                StandingOn.Entity.Index = Entity->ID;
                Entity->TraversableCount = 1;
                Entity->Traversables[0].P = V3(0, 0, 0);
                Entity->Traversables[0].Occupier = 0;
                AddPiece(Entity, Asset_Grass, V2(0.5f*TileSideInMeters, TileSideInMeters), V3(0, 0, 0),
                         SRGBToLinear(0.31f, 0.49f, 0.32f, 1), PieceType_Cube); // IMPORTANT: Cubes' dim
                EndEntity(WorldMode, Entity, P);
            }

            s32 ArrayX = (OffsetX + RadiusX);
            s32 ArrayY = (OffsetY + RadiusY);
            Result.P[ArrayX][ArrayY] = P;
            Result.Ground[ArrayX][ArrayY] = StandingOn;
        }
    }

    world_p StairP[4];
    for(s32 OffsetY = -1;
        OffsetY <= 2;
        ++OffsetY)
    {
        s32 OffsetX = 3;
        world_p P =
            ChunkPFromTileP(WorldMode->World,
                            V3S(AbsTile.x + OffsetX, AbsTile.y + OffsetY, AbsTile.z),
                            V3(0.5f*TileSideInMeters, 0, 0));
        StairP[OffsetY + 1] = P;

        traversable_reference StandingOn = {};

        P.Offset_.z += 0.3f - (f32)(OffsetY + 2)*0.8f;

        entity *Entity = BeginGroundedEntity(WorldMode);
        StandingOn.Entity.Ptr = Entity;
        StandingOn.Entity.Index = Entity->ID;
        Entity->TraversableCount = 1;
        Entity->Traversables[0].P = V3(0, 0, 0);
        Entity->Traversables[0].Occupier = 0;
        AddPiece(Entity, Asset_Grass, V2(0.5f*TileSideInMeters, TileSideInMeters), V3(0, 0, 0),
                 SRGBToLinear(0.31f, 0.49f, 0.32f, 1), PieceType_Cube); // IMPORTANT: Cubes' dim
        EndEntity(WorldMode, Entity, P);

        s32 ArrayX = (OffsetX + RadiusX);
        s32 ArrayY = (OffsetY + RadiusY);
        Result.P[ArrayX][ArrayY] = P;
        Result.Ground[ArrayX][ArrayY] = StandingOn;
    }

    {
        // NOTE: Hole camera
        entity *Entity = BeginGroundedEntity(WorldMode);
        Entity->CameraBehaviour = Camera_Inspect|Camera_Offset|Camera_GeneralVelocityConstraint;
        Entity->CameraOffset = V3(0.0f, 2.0f, 2.0f);
        Entity->CameraMinTime = 1.0f;
        Entity->CameraMinVelocity = 0.0f;
        Entity->CameraMaxVelocity = 0.1f;
        f32 XDim = 1.5f*TileSideInMeters;
        f32 YDim = 0.5f*TileSideInMeters;
        Entity->CollisionVolume =
            RectMinMax(V3(-XDim, -YDim, 0.0f),
                       V3(XDim, YDim, 0.5f*WorldMode->TypicalFloorHeight)); // NOTE: May not know if it's RectCenterDim()
        EndEntity(WorldMode, Entity, Result.P[(-4 + RadiusX)][(-1 + RadiusY)]);
    }

    {
        // NOTE: Stairs camera, on stairs
        entity *Entity = BeginGroundedEntity(WorldMode);
        Entity->CameraBehaviour = Camera_ViewPlayer;
        f32 XDim = 0.5f*TileSideInMeters;
        f32 YDim = 1.5f*TileSideInMeters;
        Entity->CollisionVolume =
            RectMinMax(V3(-XDim, -YDim, -0.5f*WorldMode->TypicalFloorHeight),
                       V3(XDim, YDim, 0.3f*WorldMode->TypicalFloorHeight)); // NOTE: May not know if it's RectCenterDim()
        EndEntity(WorldMode, Entity, StairP[2]);

        // NOTE: Stairs camera, at stairs' stop
        Entity = BeginGroundedEntity(WorldMode);
        Entity->CameraBehaviour = Camera_ViewPlayer|Camera_DirectionalVelocityConstraint;
        Entity->CameraVelocityDirection = V3(0, 1, 0); // NOTE: Velocity when moving down the stairwell
        Entity->CameraMinVelocity = 0.2f;
        Entity->CameraMaxVelocity = F32Max;
        XDim = 1.0f*TileSideInMeters;
        YDim = 1.5f*TileSideInMeters;
        Entity->CollisionVolume =
            RectMinMax(V3(-XDim, -YDim, -0.2f*WorldMode->TypicalFloorHeight),
                       V3(XDim, YDim, 0.5f*WorldMode->TypicalFloorHeight)); // NOTE: May not know if it's RectCenterDim()
        EndEntity(WorldMode, Entity, StairP[0]);
    }

    entity *Room = BeginGroundedEntity(WorldMode);
    Room->CollisionVolume =
        MakeSimpleGroundedCollision(V3((2*RadiusX + 1)*TileSideInMeters, (2*RadiusY + 1)*TileSideInMeters, WorldMode->TypicalFloorHeight));

    Room->BrainSlot = SpecialBrainSlot(Type_brain_room);
    f32 Diff = Max(0.0f, Max(RadiusX - ROOM_RADIUSX, RadiusY - ROOM_RADIUSY));
    EndEntity(WorldMode, Room, ChunkPFromTileP(WorldMode->World, AbsTile));

    return(Result);
}

// COULDDO: Adding entities could return a StorageIndex?
internal void
AddWall(world_mode *WorldMode, world_p P, traversable_reference StandingOn)
{
    entity *Entity = BeginGroundedEntity(WorldMode);
    Entity->CollisionVolume =
        MakeSimpleGroundedCollision(V3(TileSideInMeters, TileSideInMeters, WorldMode->TypicalFloorHeight));

    // STUDY: Entities uniquely prescribe how they will be rendered
    // with a data layout, like a scripting language approach. Records
    // with functions to use based on a few calls into params and
    // unpacking them in that way - quite limited.
    AddPiece(Entity, Asset_Tree, 2.5f, V3(0, 0, 0), V4(1, RandomUnilateral(&WorldMode->EffectsEntropy), 1, 1));

    Entity->Occupying = StandingOn;

    AddFlags(Entity, EntityFlag_Collides);
    EndEntity(WorldMode, Entity, P);
}

internal void
AddStair(world_mode *WorldMode, v3s AbsTile)
{
    world_p P = ChunkPFromTileP(WorldMode->World, AbsTile);
    entity *Entity = BeginGroundedEntity(WorldMode);
    Entity->CollisionVolume =
        MakeSimpleGroundedCollision(V3(TileSideInMeters, 2.0f*TileSideInMeters, 1.1f*WorldMode->TypicalFloorHeight));
    AddFlags(Entity, EntityFlag_Collides);
    Entity->WalkableDim = GetDim(Entity->CollisionVolume).xy;
    Entity->WalkableHeight = WorldMode->TypicalFloorHeight;
    EndEntity(WorldMode, Entity, P);
}

// TODO: We will scan the closest traversable to wherever the camera
// is to stick the player. We will probably need info on if you can
// get to where you're going. When starting the game, put that player
// at a known location -> when other players join, search traversables
// of where the current player is. So we don't stick them in a wall.
internal void
AddPlayer(world_mode *WorldMode, sim_region *SimRegion, traversable_reference StandingOn,
          brain_id BrainID)
{
    WorldMode->CreationRegion = SimRegion;
    world_p P = MapIntoChunkSpace(SimRegion->World, SimRegion->Origin,
                                  GetSimSpaceTraversable(StandingOn).P);

    // TODO: To have entities with no collision but with collides
    // flag, maybe for rooms, have volumes but don't want to collide
    entity *Body = BeginGroundedEntity(WorldMode);
    entity *Head = BeginGroundedEntity(WorldMode);
    Head->CollisionVolume = MakeSimpleGroundedCollision(V3(1.0f, 0.5f, 0.5f), V3(0, 0, 0.7f));
    AddFlags(Head, EntityFlag_Collides);

    entity *Glove = BeginGroundedEntity(WorldMode);
    AddFlags(Glove, EntityFlag_Collides);
    Glove->MovementMode = MovementMode_AngleOffset;
    Glove->AngleCurrent = -0.25f*Tau32;
    Glove->AngleBaseDistance = 0.3f;
    Glove->AngleSwipeDistance = 1.0f;
    Glove->AngleCurrentDistance = 0.3f;

    InitHitPoints(Body, 3);

    // TODO: Probably need a creation-time system to guarantee no
    // overlapping occupation.
    Body->Occupying = StandingOn;

    Body->BrainSlot = BrainSlotFor(brain_hero, Body);
    Body->BrainID = BrainID;
    Head->BrainSlot = BrainSlotFor(brain_hero, Head);
    Head->BrainID = BrainID;
    Glove->BrainSlot = BrainSlotFor(brain_hero, Glove);
    Glove->BrainID = BrainID;

    if(WorldMode->Camera.FollowingEntityIndex.Value == 0)
    {
        WorldMode->Camera.FollowingEntityIndex = Head->ID;
    }

    entity_id Result = Head->ID;

    v4 Colour = V4(1, 1, 1, 1);
    // NOTE: Floating stuff that needs to be attached would require an offset
    f32 HeroSizeC = 3.0f;
    AddPiece(Body, Asset_Shadow, HeroSizeC*1.0f, V3(0, 0, 0), V4(1, 1, 1, ShadowAlpha));
    AddPiece(Body, Asset_Torso, HeroSizeC*1.2f, V3(0, 0, 0), Colour, PieceMove_AxesDeform);
    AddPiece(Body, Asset_Cape, HeroSizeC*1.2f, V3(0, -0.1f, 0), Colour, PieceMove_AxesDeform|PieceMove_BobOffset);
    AddPiece(Head, Asset_Head, HeroSizeC*1.2f, V3(0, -0.7f, 0), Colour);
    AddPiece(Glove, Asset_Sword, HeroSizeC*0.25f, V3(0, 0, 0), Colour);

    EndEntity(WorldMode, Glove, P);
    EndEntity(WorldMode, Head, P);
    EndEntity(WorldMode, Body, P);

    WorldMode->CreationRegion = 0;
}

internal void
InitWorld(game_state *GameState, tran_state *TranState)
{
    SetGameMode(GameState, TranState, GameMode_World);

    world_mode *WorldMode = PushStruct(&GameState->ModeArena, world_mode);

    WorldMode->ParticleCache = PushStruct(&GameState->ModeArena, particle_cache,
                                          AlignNoClear(16));
    InitParticleCache(WorldMode->ParticleCache, TranState->Assets);

    u32 LastUsedEntityStorageIndex = ReservedBrainID_FirstFree;

    random_series PCG;
    RandomSeed(&PCG, 1234);
    WorldMode->EffectsEntropy = PCG;
    WorldMode->TypicalFloorHeight = 5.0f;
    WorldMode->DebugCameraControls.Pitch = Pi32*0.15f;

    // NOTE: Picked dimensions roughly based on the camera/room!
    v3 WorldChunkDimInMeters = V3(17.0f*1.4f, 9.0f*1.4f, WorldMode->TypicalFloorHeight);
    WorldMode->World = CreateWorld(WorldChunkDimInMeters, &GameState->ModeArena);
    WorldMode->StandardRoomDim = V3(17.0f*1.4f, 9.0f*1.4f, WorldMode->TypicalFloorHeight);

    temporary_memory SimMemory = BeginTemporaryMemory(&TranState->TranArena);
    world_p NullOrigin = {};
    rect3 NullRect = {};
    WorldMode->CreationRegion = BeginWorldChange(&TranState->TranArena, WorldMode->World,
                                                 NullOrigin, NullRect, 0);

    // NOTE: World gen
    u32 DoorDirection = 0;
    s32 ScreenBaseX = 0;
    s32 ScreenBaseY = 0;
    s32 ScreenBaseZ = 0;
    s32 RoomCenterTileX = 0;
    s32 RoomCenterTileY = 0;
    s32 AbsTileZ = ScreenBaseZ;

    s32 LastScreenZ = AbsTileZ;

    b32 DoorLeft = false;
    b32 DoorRight = false;
    b32 DoorTop = false;
    b32 DoorBottom = false;
    b32 DoorUp = false;
    b32 DoorDown = false;
    random_series *Series = &WorldMode->World->GameEntropy;
    standard_room PrevRoom = {};
    forN(u32, ScreenIndex, 3)
    {
        LastScreenZ = AbsTileZ;

        s32 RoomRadiusX = ROOM_RADIUSX + RandomBounds(Series, 4);
        s32 RoomRadiusY = ROOM_RADIUSY + RandomBounds(Series, 4);
        if(DoorDirection == 1)
        {
            RoomCenterTileX += RoomRadiusX;
        }
        else if(DoorDirection == 0)
        {
            RoomCenterTileY += RoomRadiusY;
        }

        // NOTE: Switch for turning stairwells on and off
#if 0
        //u32 DoorDirection = RandomBounds(&Series, (DoorUp || DoorDown) ? 2 : 3);
        DoorDirection = RandomBounds(Series, (DoorUp || DoorDown) ? 2 : 4);
#else
        DoorDirection = RandomBounds(Series, 2);
#endif

        DoorDirection = 2;
//        DoorDirection = 3;

        b32 CreatedZDoor = false;
        if(DoorDirection == 3)
        {
            CreatedZDoor = true;
            DoorDown = true;
        }
        else if(DoorDirection == 2)
        {
            CreatedZDoor = true;
            DoorUp = true;
        }
        else if(DoorDirection == 1)
        {
            DoorRight = true;
        }
        else
        {
            DoorTop = true;
        }

        // STUDY: This is a smart way to do alternating!
        b32 LeftHole = ScreenIndex % 2;
        b32 RightHole = !LeftHole;
        if(ScreenIndex == 0)
        {
            LeftHole = false;
            RightHole = false;
        }

        u32 RoomWidth   = 2*RoomRadiusX + 1;
        u32 RoomHeight  = 2*RoomRadiusY + 1;

        standard_room Room = AddStandardRoom(WorldMode,
                                             V3S(RoomCenterTileX, RoomCenterTileY, AbsTileZ),
                                             Series, LeftHole, RightHole,
                                             RoomRadiusX, RoomRadiusY);

#if 1
//        AddMonstar(WorldMode, Room.P[3][6], Room.Ground[3][6]);
//        AddFamiliar(WorldMode, Room.P[4][3], Room.Ground[4][3]);

        brain_id SnakeBrainID = AddBrain(WorldMode);
        forN(u32, SegmentIndex, 5)
        {
            u32 X = 2 + SegmentIndex;
            AddSnakeSegment(WorldMode, Room.P[X][2], Room.Ground[X][2], SnakeBrainID, SegmentIndex);
        }
#endif

        // STUDY: Len the rooms?
        forN(u32, TileY, RoomHeight)
        {
            forN(u32, TileX, RoomWidth)
            {
                world_p P = Room.P[TileX][TileY];
                traversable_reference Ground = Room.Ground[TileX][TileY];

                b32 ShouldBeDoor = false;
                if((TileX == 0) && (!DoorLeft || (TileY != (RoomHeight/2))))
                {
                    ShouldBeDoor = true;
                }

                if((TileX == (RoomWidth - 1)) && (!DoorRight || (TileY != (RoomHeight/2))))
                {
                    ShouldBeDoor = true;
                }

                if((TileY == 0) && (!DoorBottom || (TileX != (RoomWidth/2))))
                {
                    ShouldBeDoor = true;
                }

                if((TileY == (RoomHeight - 1)) && (!DoorTop || (TileX != (RoomWidth/2))))
                {
                    ShouldBeDoor = true;
                }

                if(ShouldBeDoor)
                {
                    AddWall(WorldMode, P, Ground);
                }
                else if(CreatedZDoor)
                {
#if 0
                    if(((AbsTileZ % 2) && (TileX == 10) && (TileY == 5)) ||
                       (!(AbsTileZ % 2) && (TileX == 4) && (TileY == 5)))
                    {
                        AddStair(WorldMode, AbsTileX, AbsTileY, DoorDown ? AbsTileZ - 1 : AbsTileZ);
                    }
#endif
                }
            }
        }

        DoorLeft = DoorRight;
        DoorBottom = DoorTop;

        if(CreatedZDoor)
        {
            DoorDown = !DoorDown;
            DoorUp = !DoorUp;
        }
        else
        {
            DoorUp = false;
            DoorDown = false;
        }

        DoorRight = false;
        DoorTop = false;

        if(DoorDirection == 3)
        {
            AbsTileZ -= 1;
        }
        else if(DoorDirection == 2)
        {
            AbsTileZ += 1;
        }
        else if(DoorDirection == 1)
        {
            RoomCenterTileX += RoomRadiusX + 1;
        }
        else
        {
            RoomCenterTileY += RoomRadiusY + 1;
        }

        PrevRoom = Room;
    }

    world_p NewCameraP = {};
    v3s CameraTile = {RoomCenterTileX, RoomCenterTileY, LastScreenZ};
    NewCameraP = ChunkPFromTileP(WorldMode->World, CameraTile);
    WorldMode->Camera.P = WorldMode->Camera.SimCenter = NewCameraP; // STUDY: All values equals to the right-most, so NewCameraP!

    EndWorldChange(WorldMode->CreationRegion, WorldMode->World);
    WorldMode->CreationRegion = 0; // NOTE: Incase someone tries to use it, crash
    EndTemporaryMemory(SimMemory);

    GameState->WorldMode = WorldMode;
}

// NOTE: Look to see if any players are trying to join
internal void
CheckForJoiningPlayers(game_input *Input, game_state *GameState,
                       world_mode *WorldMode, sim_region *SimRegion)
{
    if(Input)
    {
        foreach(u32, ControllerIndex, Input->Controllers)
        {
            game_controller_input *Controller = GetController(Input, ControllerIndex);
            controlled_hero *ConHero = GameState->ControlledHeroes + ControllerIndex;
            if(ConHero->BrainID.Value == 0)
            {
                if(TapDown(Controller->Start))
                {
                    *ConHero = {};
                    traversable_reference Traversable;
                    if(GetClosestTraversable(SimRegion, V3(0, 0, 0), &Traversable))
                    {
                        ConHero->BrainID = {ReservedBrainID_FirstHero + ControllerIndex};
                        AddPlayer(WorldMode, SimRegion, Traversable, ConHero->BrainID);
                    }
                    else
                    {
                        // TODO: GameUI that tells you there's no safe
                        // place... Keep trying on subsequent frames?
                    }
                }
            }
        }
    }
}

internal world_sim
BeginSim(memory_arena *TempArena, world *World, world_p SimCenterP, rect3 SimBounds, f32 dt)
{
    world_sim Result = {};
    // TODO: How big should we expand here?
    // NOTE: Don't expand in Z more than have to
    temporary_memory SimMemory = BeginTemporaryMemory(TempArena);
    sim_region *SimRegion = BeginWorldChange(TempArena, World, SimCenterP, SimBounds, dt);

    Result.SimMemory = SimMemory;
    Result.SimRegion = SimRegion;

    return(Result);
}

internal void
Sim(world_sim *WorldSim, f32 TypicalFloorHeight, random_series *GameEntropy, f32 dt,
    // NOTE: Optional Rendering...
    v4 BackgroundColour, game_state *GameState,
    game_assets *Assets, game_input *Input, render_group *RenderGroup,
    particle_cache *ParticleCache)
{
    sim_region *SimRegion = WorldSim->SimRegion;

    BEGIN_BLOCK("Execute Brains");
    forN(u32, BrainIndex, SimRegion->BrainCount)
    {
        brain *Brain = SimRegion->Brains + BrainIndex;
        MarkBrainActives(Brain);
    }

    forN(u32, BrainIndex, SimRegion->BrainCount)
    {
        brain *Brain = SimRegion->Brains + BrainIndex;
        ExecuteBrain(GameState, GameEntropy, Input, SimRegion, Brain, dt);
    }
    END_BLOCK();

    UpdateAndRenderEntities(TypicalFloorHeight, SimRegion, dt,
                            RenderGroup, BackgroundColour, ParticleCache, Assets);
}

internal void
EndSim(world_sim *WorldSim, world *World)
{
    // TODO: Hoist camera update out to a place where the renderer can
    // know about the location of the camera at the end of the frame,
    // so there isn't a frame of lag in camera updating compared to
    // the hero.
    EndWorldChange(WorldSim->SimRegion, World);
    EndTemporaryMemory(WorldSim->SimMemory);
}

internal
PLATFORM_WORK_QUEUE_CALLBACK(DoWorldSim)
{
    TIMED_FUNCTION();

    // TODO: It's inefficient to reallocate every time - this should
    // be something that's passed in as a property of the worker thread
    memory_arena Arena = {};
    DEFER_REF(Clear(&Arena));

    world_sim_work *Work = (world_sim_work *)Data;

    world *World = Work->WorldMode->World;

    // TODO: Too heavyweight - lock only for the world data struct
    // when we use them?
    // NOTE: Simulate a non-primary region of the world:
    world_sim WorldSim = BeginSim(&Arena, World, Work->SimCenterP, Work->SimBounds, Work->dt);
    Sim(&WorldSim, Work->WorldMode->TypicalFloorHeight, &World->GameEntropy,
        Work->dt, V4(0, 0, 0, 0), Work->GameState, 0, 0, 0, 0);
    EndSim(&WorldSim, World);
}

f32 WheelScrollZ;

internal b32
UpdateAndRenderWorldMode(game_state *GameState, tran_state *TranState, render_group *RenderGroup, v2s WinDim,
                         game_input *Input, world_mode *WorldMode)
{
    TIMED_FUNCTION();

    v4 FogColour = FogPalette(SilentHGrey);
    Clear(RenderGroup, FogColour); // NOTE: Clear should always be before camera xform

    v3 CameraOffset = V3(0, 0, WorldMode->Camera.OffsetZ);
    v3 MouseP = {};
    if(Input)
    {
        // COULDDO: Once camera is more formalised, Multiple
        // controllers need to pass in controller index and link to
        // the brain! So pass controller buttons to sim() with
        // executebrain()! It works, BUT! Maybe it's a bad idea to
        // store input into brains?
        // COULDDO: Zoom out different step notches?
        // f32 ZoomSpeed = (CameraOffset.z + WorldMode->DebugCameraControls.Dolly)*0.15f;
        // WorldMode->DebugCameraControls.Dolly += ZoomSpeed*dMouseP.y;
        // STUDY: Above is Poor man's differential eq, the same amount
        // you move is less when you're further away, 3D software like
        // Maya is bad where you try to zoom into the object and clip
        // in. The amount you move is proportional by how far you are
        // = feels uniform
        // COULDDO: When hit map, zoom out camera? Or start zoomed out?
        MouseP = Input->Mouse;
        v3 dMouseP = MouseP - WorldMode->LastMouseP;

        game_controller_input *Controller = GetController(Input, 0);
        if(TapDown(Controller->ActionUp))
        {
            WorldMode->UseDebugCamera = !WorldMode->UseDebugCamera;
        }

        if(WorldMode->UseDebugCamera)
        {
            if(HoldDown(Input->MouseButtons[PlatformMouseButton_Left]))
            {
                f32 RotSpeed = 0.001f*Pi32;
                WorldMode->DebugCameraControls.Orbit -= RotSpeed*dMouseP.x;
                WorldMode->DebugCameraControls.Pitch += RotSpeed*dMouseP.y;
                // COULDDO: Tune this value if people feel too dizzy/sick rotating in 3D
                // For Repligrams = Pi32*0.6f (partially sees bottom of items)
                // For MapInspection = Pi32*0.4f (hides bottom of map)
                WorldMode->DebugCameraControls.Pitch = Clamp(0, WorldMode->DebugCameraControls.Pitch, Pi32*0.6f);
            }

            // NOTE: Binary zoom in-and-out
            v2 Zoom = V2(0, 20);
            if(MouseP.z == -1)
            {
                WorldMode->ScrollZ = -1;
            }
            else if(MouseP.z == 1)
            {
                WorldMode->ScrollZ = 1;
            }

            // NOTE: Do not combine if statement with above, you can
            // "hold" the zoom (before it reaches to min/max).
            f32 Delta = WorldMode->TargetDolly + WorldMode->ScrollZ;
            WorldMode->TargetDolly = Clamp(Zoom.Min, Delta, Zoom.Max);
            if((WorldMode->DebugCameraControls.Dolly - WorldMode->TargetDolly) > Epsilon32)
            {
                f32 t = 0.15f; // COULDDO: Explore framerate independent smoothing? "1.0f - Exp(-10.0f * Input->dtForFrame)"
                WorldMode->DebugCameraControls.Dolly = Lerp(WorldMode->DebugCameraControls.Dolly, t, WorldMode->TargetDolly);
            }
            else
            {
                WorldMode->DebugCameraControls.Dolly = WorldMode->TargetDolly;
            }
        }

        WorldMode->LastMouseP = MouseP;
    }
    SET_DEBUG_MOUSE_P(MouseP.xy);
    // TODO(chowie): Reset camera to original position
    // WorldMode->DebugCameraControls = {0, 0, 0};

    world *World = WorldMode->World;

    f32 FocalLength = 0.6f;
    camera_params Camera = GetStandardCameraParams(WinDim.Width, FocalLength);
    WorldMode->CameraControls = {0.025f*Pi32, 0, 0};

    m4x4 CameraOrientation = ZRotation(WorldMode->CameraControls.Orbit)*XRotation(WorldMode->CameraControls.Pitch);
    v3 DeltaFromSim = Subtract(World, &WorldMode->Camera.P, &WorldMode->Camera.SimCenter);
    v3 CameraXForm = CameraOrientation*(CameraOffset + DeltaFromSim + V3(0, 0, WorldMode->CameraControls.Dolly)); // NOTE: Placing camera

    f32 NearClipPlane = 0.1f;
    f32 FarClipPlane = 100.0f;

    // NOTE: Game camera
    SetCameraXform(RenderGroup, 0, Camera.FocalLength,
                   M4x3(CameraOrientation, CameraXForm),
                   NearClipPlane, FarClipPlane, true); // NOTE: Inverting camera xform

    if(WorldMode->UseDebugCamera)
    {
        CameraOrientation = ZRotation(WorldMode->DebugCameraControls.Orbit)*XRotation(WorldMode->DebugCameraControls.Pitch);
        CameraXForm = CameraOrientation*(CameraOffset + V3(0, 0, WorldMode->DebugCameraControls.Dolly));

        SetCameraXform(RenderGroup, Camera_IsDebug, Camera.FocalLength,
                       M4x3(CameraOrientation, CameraXForm),
                       NearClipPlane, FarClipPlane, false);
    }

    rect3 WorldCameraRect = GetCameraRectangleAtTarget(RenderGroup, WorldMode->Camera.OffsetZ);
    rect2 ScreenBounds = AddDiameterTo(V2(0, 0), V2(WorldCameraRect.Max.x - WorldCameraRect.Min.x,
                                                    WorldCameraRect.Max.y - WorldCameraRect.Min.y));
    // NOTE: Effectively a culling value, want to set based on what renderer can see
    rect3 CameraBoundsInMeters = RectMinMax(V3(ScreenBounds.Min, 0.0f), V3(ScreenBounds.Max, 0.0f));
    // NOTE: Look 3 floors below and 1 floor up -> 0 floor up (just delete max)
    CameraBoundsInMeters.Min.z = -3.0f*WorldMode->TypicalFloorHeight;
    CameraBoundsInMeters.Max.z =  1.0f*WorldMode->TypicalFloorHeight;

    rect3 SimBounds = AddDiameterTo(V3(0, 0, 0), 3.0f*WorldMode->StandardRoomDim);

#if 0
    // STUDY: Like a tiled render work for the world, but sim
    world_sim_work SimWork[16];
    u32 SimIndex = 0;
    forN(u32, SimY, 4)
    {
        forN(u32, SimX, 4)
        {
            world_sim_work *Work = SimWork + SimIndex;

            world_p CenterP = WorldMode->Camera.P;
            CenterP.ChunkX += -70*(SimX + 1);
            CenterP.ChunkY += -70*(SimY + 1);

            Work->SimCenterP = CenterP;
            Work->SimBounds = SimBounds;
            Work->WorldMode = WorldMode;
            Work->dt = Input->dtForFrame;
            Work->GameState = GameState;

            // NOTE: This is the multi-threaded path
            Platform.AddEntry(TranState->HighPriorityQueue, DoWorldSim, Work);
        }
    }
    Platform.CompleteAllWork(TranState->HighPriorityQueue); // STUDY: Without this, it will crash!
#endif

    f32 dt = Input->dtForFrame;
    // NOTE: Simulates primary region
    world_sim WorldSim = BeginSim(&TranState->TranArena, World,
                                  WorldMode->Camera.SimCenter, SimBounds, dt);
    {
        CheckForJoiningPlayers(Input, GameState, WorldMode, WorldSim.SimRegion);

        // NOTE: Simulate the world forward
        Sim(&WorldSim, WorldMode->TypicalFloorHeight, &World->GameEntropy, dt, FogColour, GameState,
            TranState->Assets, Input, RenderGroup, WorldMode->ParticleCache);

        // TODO: Set the camera after moving the entities, can still
        // be done in a single pass; write all the entities and not
        // set the camera transform. Merge camera update down into
        // simulation so we correctly update the camera for the
        // current frame. Output vertex buffer data, we just won't set
        // the camera transforms after the simulation.

        world_p LastP = WorldMode->Camera.P;

        // STUDY: Beginsim > update camera > set the
        // camera. Then you wouldn't need to save the camera frame to
        // frame and can know it directly.
        entity *CameraEntity = GetEntityByID(WorldSim.SimRegion, WorldMode->Camera.FollowingEntityIndex);
        if(CameraEntity)
        {
            UpdateCameraForEntityMovement(&WorldMode->Camera, WorldSim.SimRegion, World, CameraEntity, dt);
        }

        v3 FrameToFrameCameraDeltaP = Subtract(World, &WorldMode->Camera.P, &LastP); // NOTE: In world space
        // STUDY: Can render a fade out particles when there's not an entity associated with them anymore
        UpdateAndRenderParticleSystems(WorldMode->ParticleCache, dt, RenderGroup, -FrameToFrameCameraDeltaP);

#if BUILD_INTERNAL
        object_xform WorldXform = DefaultUprightXform();
        PushRectOutline(RenderGroup, &WorldXform, V3(0, 0, 0.005f), GetDim(ScreenBounds), DatavizPalette(Vermillion));
//        PushRectOutline(RenderGroup, &WorldXform, V3(0, 0, 0.005f), GetDim(SimBounds).xy, V4(0, 1, 1, 1));
        PushRectOutline(RenderGroup, &WorldXform, V3(0, 0, 0.005f), GetDim(WorldSim.SimRegion->Bounds).xy, DatavizPalette(SkyBlue));
        PushVolumeOutline(RenderGroup, &WorldXform, WorldCameraRect, DatavizPalette(ReddishPurple));

//        rect3 ChunkRect = GetWorldChunkBounds(World, V3S(0, 0, 0));
//        PushRectOutline(RenderGroup, &WorldXform, GetCenter(ChunkRect), GetDim(ChunkRect).xy, V4(1, 1, 1, 1));
#endif
    }

    EndSim(&WorldSim, World);

    //
    // Go to main menu
    //

    b32 HeroesExist = false;
    foreach(u32, ConHeroIndex, GameState->ControlledHeroes)
    {
        if(GameState->ControlledHeroes[ConHeroIndex].BrainID.Value)
        {
            HeroesExist = true;
            break;
        }
    }

    if(!HeroesExist)
    {
        PlayMainMenuMode(GameState, TranState);
    }

    b32 Result = false;
    return(Result);
}

//
// NOTE: Old code below
//

/*
internal void
ClearCollisionRulesFor(game_mode_world *WorldMode, u32 ID)
{
    // TODO: Need to make better data structure to allow the removal
    // of collision without searching the entire table
    // NOTE: One way to make removal easy would be to always
    // add _both_ orders of the pairs of storage indices to the
    // hash table, so no matter which position the entity is in,
    // you can always find it.  Then, when you do your first pass
    // through for removal, you just remember the original top
    // of the free list, and when you're done, do a pass through all
    // the new things on the free list, and remove the reverse of
    // those pairs.
    foreach(u32, HashBucket, WorldMode->CollisionRuleHash)
    {
        for(pairwise_collision_rule **Rule = &WorldMode->CollisionRuleHash[HashBucket];
            *Rule;
            )
        {
            if(((*Rule)->IDA == ID) ||
               ((*Rule)->IDB == ID))
            {
                pairwise_collision_rule *RemovedRule = *Rule;
                *Rule = (*Rule)->NextInHashExternal;

                RemovedRule->NextInHash = WorldMode->FirstFreeCollisionRule;
                WorldMode->FirstFreeCollisionRule = RemovedRule;
            }
            else
            {
                Rule = &(*Rule)->NextInHashExternal;
            }
        }
    }
}

internal void
AddCollisionRule(game_mode_world *WorldMode, u32 IDA, u32 IDB, b32 CanCollide)
{
    // TODO: Collapse this with ShouldCollide
    if(IDA > IDB)
    {
        Swap(u32, IDA, IDB);
    }

    pairwise_collision_rule *Found = 0;
    u32 HashBucket = IDA & (Len(WorldMode->CollisionRuleHash) - 1);
    for(pairwise_collision_rule *Rule = WorldMode->CollisionRuleHash[HashBucket];
        Rule;
        Rule = Rule->NextInHashExternal)
    {
        if((Rule->IDA == IDA) &&
           (Rule->IDB == IDB))
        {
            Found = Rule;
            break;
        }
    }

    if(!Found)
    {
        Found = WorldMode->FirstFreeCollisionRule;
        if(Found)
        {
            WorldMode->FirstFreeCollisionRule = Found->NextInHashExternal;
        }
        else
        {
            Found = PushStruct(WorldMode->World->Arena, pairwise_collision_rule);
        }

        Found->NextInHashExternal = WorldMode->CollisionRuleHash[HashBucket];
        WorldMode->CollisionRuleHash[HashBucket] = Found;
    }

    if(Found)
    {
        Found->IDA = IDA;
        Found->IDB = IDB;
        Found->CanCollide = CanCollide;
    }
}
*/

/*
#if 0
#if 0
    WorldMode->Time += dt;

    v3 MapColour[] =
        {
            {1, 0, 0},
            {0, 1, 0},
            {0, 0, 1}
        };
    foreach(u32, MapIndex, TranState->EnvMaps)
    {
        environment_map *Map = TranState->EnvMaps + MapIndex;
        loaded_bitmap *LOD = Map->LOD + 0;
        b32 RowCheckerOn = false;
        s32 CheckerWidth = 16;
        s32 CheckerHeight = 16;
        rect2i ClipRect = {0, 0, LOD->Width, LOD->Height};
        for(s32 Y = 0;
            Y < LOD->Height;
            Y += CheckerHeight)
        {
            b32 CheckerOn = RowCheckerOn;
            for(s32 X = 0;
                X < LOD->Width;
                X += CheckerWidth)
            {
                v4 Colour = CheckerOn ? V4(MapColour[MapIndex], 1.0f) : V4(0, 0, 0, 1);
                v2 MinP = V2i(X, Y);
                v2 MaxP = MinP + V2i(CheckerWidth, CheckerHeight);
                DrawRectangle(LOD, MinP, MaxP, Colour, ClipRect, true);
                DrawRectangle(LOD, MinP, MaxP, Colour, ClipRect, false);
                CheckerOn = !CheckerOn;
            }
            RowCheckerOn = !RowCheckerOn;
        }
    }
    TranState->EnvMaps[0].Pz = -1.5f;
    TranState->EnvMaps[1].Pz = 0.0f;
    TranState->EnvMaps[2].Pz = 1.5f;

    DrawBitmap(TranState->EnvMaps[0].LOD + 0,
               &TranState->GroundBuffers[TranState->GroundBufferCount - 1].Bitmap,
               100.0f, 50.0f, 1.0f);

    //Angle = 0.0f;

    v2 Origin = ScreenCenter;

    f32 Angle = 0.1f*WorldMode->Time;
#if 1
    v2 Disp = {100.0f*Cos(5.0f*Angle),
        100.0f*Sin(3.0f*Angle)};
#else
    v2 Disp = {};
#endif

#if 1
    // NOTE: These are polar coordinates, everything is parameteric
    v2 XAxis = 100.0f*V2(Cos(10.0f*Angle), Sin(10.0f*Angle));
    v2 YAxis = Perp(XAxis);
#else
    v2 XAxis = {60.0f, 0};
    v2 YAxis = {0, 60.0f};
#endif
    u32 PIndex = 0;
    f32 CAngle = 5.0f*Angle;
#if 0
    v4 Colour = V4(0.5f + 0.5f*Sin(CAngle),
                   0.5f + 0.5f*Sin(2.9f*CAngle),
                   0.5f + 0.5f*Cos(9.9f*CAngle),
                   0.5f + 0.5f*Sin(10.0f*CAngle));
#else
    v4 Colour = V4(1.0f, 1.0f, 1.0f, 1.0f);
#endif
    CoordinateSystem(RenderGroup, Disp + Origin - 0.5f*XAxis - 0.5f*YAxis, XAxis, YAxis,
                     Colour,
                     &WorldMode->TestDiffuse,
                     &WorldMode->TestNormal,
                     TranState->EnvMaps + 2,
                     TranState->EnvMaps + 1,
                     TranState->EnvMaps + 0);
    v2 MapP = {0.0f, 0.0f};
    foreach(u32, MapIndex, TranState->EnvMaps)
    {
        environment_map *Map = TranState->EnvMaps + MapIndex;
        loaded_bitmap *LOD = Map->LOD + 0;

        XAxis = 0.5f * V2((f32)LOD->Width, 0.0f);
        YAxis = 0.5f * V2(0.0f, (f32)LOD->Height);

        CoordinateSystem(RenderGroup, MapP, XAxis, YAxis, V4(1.0f, 1.0f, 1.0f, 1.0f), LOD, 0, 0, 0, 0);
        MapP += YAxis + V2(0.0f, 6.0f);
    }
#endif
*/

