/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

internal move_spec
DefaultMoveSpec(void)
{
    move_spec Result;

    Result.UnitMaxAccelVector = false;
    Result.Speed = 1.0f;
    Result.Drag = 0.0f;

    return(Result);
}

internal void
DrawHitPoints(entity *Entity, render_group *PieceGroup, object_xform *ObjectXform)
{
    if(Entity->HitPointMax >= 1)
    {
        v2 HealthDim = {0.2f, 0.2f};
        f32 SpacingX = 1.5f*HealthDim.x;
        v2 HitP = {-0.5f*(Entity->HitPointMax - 1)*SpacingX, -0.25f};
        v2 dHitP = {SpacingX, 0.0f};
        forN(u32, HealthIndex, Entity->HitPointMax)
        {
            hit_point *HitPoint = Entity->HitPoint + HealthIndex;
            v4 Colour = DatavizPalette(Vermillion);
            if(HitPoint->FilledAmount == 0)
            {
                Colour = DatavizPalette(Blue);
            }

            PushRect(PieceGroup, ObjectXform, V3(HitP, 0.1f), HealthDim, Colour);
            HitP += dHitP;
        }
    }
}

// NOTE: TypicalFloorHeight now cannot be arbitrarily changed anymore;
// the whole concept of slices is based on this.
internal s32
ConvertToLayerRelative(world_mode *WorldMode, f32 *Z)
{
    s32 RelativeIndex = 0;
    RecanonicaliseCoord(WorldMode->TypicalFloorHeight, &RelativeIndex, Z);
    return(RelativeIndex);
}

#if BUILD_INTERNAL
internal void
DEBUGPickEntity(sim_region *SimRegion, entity *Entity,
                render_group *RenderGroup, object_xform *EntityXform)
{
    if(DEBUG_UI_ENABLED)
    {
        // STUDY: NOTE: Announcement of system to track from
        // frame-to-frame; notion of an identifier that will
        // be generated from things you know is
        // unique. ID is a stable way of referring
        // that's store persistently! 'WorldMode->LowEntities
        // + Entity->ID'
        // TODO: We don't have a way to unique-ify these
        debug_id EntityDebugID = DEBUG_POINTER_ID(PointerFromU32(void, Entity->ID.Value));
        if(DEBUG_REQUESTED(EntityDebugID))
        {
            DEBUG_BEGIN_DATA_BLOCK("Simulation/Entity");
        }

        // TODO: This needs raycasting now, if you want to reenable!
#if 0
        forN(u32, VolumeIndex, Entity->Collision->VolumeCount)
        {
            entity_collision_volume *Volume = Entity->Collision->Volumes + VolumeIndex;

            v3 LocalMouseP = Unproject(RenderGroup, *EntityXform, GET_DEBUG_MOUSE_P(), 1.0f);

            if((LocalMouseP.x > -0.5f*Volume->Dim.x) && (LocalMouseP.x < 0.5f*Volume->Dim.x) &&
               (LocalMouseP.y > -0.5f*Volume->Dim.y) && (LocalMouseP.y < 0.5f*Volume->Dim.y))
            {
                // NOTE: Z-depth only applies after Unprojecting the mouse
                DEBUG_HIT(EntityDebugID, LocalMouseP.z);
            }

            v4 OutlineColour;
            if(DEBUG_HIGHLIGHTED(EntityDebugID, &OutlineColour))
            {
                PushRectOutline(RenderGroup, EntityXform, Volume->OffsetP - V3(0, 0, 0.5f*Volume->Dim.z), Volume->Dim.xy, OutlineColour, 0.05f);
            }
        }
#endif
        if(DEBUG_REQUESTED(EntityDebugID))
        {
            DEBUG_VALUE(Entity->ID.Value);
            DEBUG_VALUE(Entity->P);
            DEBUG_VALUE(Entity->dP);
            DEBUG_VALUE(Entity->DistanceLimit);
            DEBUG_VALUE(Entity->FacingDirection);
            DEBUG_VALUE(Entity->tBob);
            DEBUG_VALUE(Entity->HitPointMax);
#if 0
            DEBUG_BEGIN_ARRAY(Entity->HitPoint);
            forN(u32, HitPointIndex, Entity->HitPointMax)
            {
                DEBUG_VALUE(Entity->HitPoint[HitPointIndex]);
            }
            DEBUG_END_ARRAY();
            DEBUG_VALUE(Entity->Sword);
#endif
            DEBUG_VALUE(Entity->WalkableDim);
            DEBUG_VALUE(Entity->WalkableHeight);

            DEBUG_END_DATA_BLOCK("Simulation/Entity");
        }
    }
}
#else
#define DEBUGPickEntity(...)
#endif

// TODO: Instead of the DrawBuffer, could pass a screen cliprect. But
// don't want to go down that rabbit hole for now.
internal void
UpdateAndRenderEntities(f32 TypicalFloorHeight, sim_region *SimRegion, f32 dt,
                        // NOTE: Optional Rendering...
                        render_group *RenderGroup,
                        v4 BackgroundColour,
                        particle_cache *ParticleCache,
                        game_assets *Assets)
{
    TIMED_FUNCTION();

    forN(u32, EntityIndex, SimRegion->EntityCount)
    {
        entity *Entity = SimRegion->Entities + EntityIndex;

        // STUDY: Room-locked you wouldn't care about updatable compared to free-scrolling
        if(Entity->Flags & EntityFlag_Active)
        {
            BEGIN_BLOCK("EntityBoost");

            // TODO: Should non-active entities not do sim stuff?
            if(GetTraversable(Entity->AutoBoostTo))
            {
                forN(u32, TraversableIndex, Entity->TraversableCount)
                {
                    entity_traversable_point *Traversable = Entity->Traversables + TraversableIndex;
                    entity *Occupier = Traversable->Occupier;
                    if(Occupier && (Occupier->MovementMode == MovementMode_Planted))
                    {
                        Occupier->CameFrom = Occupier->Occupying; // NOTE: Might be redunant saving old, should be equal regardless
                        if(TransactionalOccupy(Occupier,
                                               &Occupier->Occupying,
                                               Entity->AutoBoostTo))
                        {
                            Occupier->tMovement = 0.0f;
                            Occupier->MovementMode = MovementMode_Hopping;
                        }
                    }
                }
            }

            END_BLOCK();

            //
            // NOTE: "Physics"
            //

            BEGIN_BLOCK("EntityPhysics");

            switch(Entity->MovementMode)
            {
                case MovementMode_Planted:
                {
                } break;

                case MovementMode_Hopping:
                {
                    v3 MovementTo = GetSimSpaceTraversable(Entity->Occupying).P;
                    v3 MovementFrom = GetSimSpaceTraversable(Entity->CameFrom).P;

                    f32 tJump = 0.1f;
                    f32 tThrust = 0.2f;
                    f32 tLand = 0.9f;

                    if(Entity->tMovement < tThrust) // NOTE: Takeoff phase
                    {
                        Entity->ddtBob = 30.0f;
                    }

                    if(Entity->tMovement < tLand) // NOTE: Ballistic phase
                    {
                        f32 t = Clamp01MapToRange(tJump, Entity->tMovement, tLand);
                        v3 a = V3(0, -2.0f, 0);
                        v3 b = (MovementTo - MovementFrom) - a;
                        Entity->P = a*Sqr(t) + b*t + MovementFrom;
                    }

                    // NOTE: Landing phase
                    if(Entity->tMovement >= 1.0f)
                    {
                        Entity->P = MovementTo;
                        Entity->CameFrom = Entity->Occupying;
                        Entity->MovementMode = MovementMode_Planted;
                        Entity->dtBob = -2.0f;

                        SpawnFire(ParticleCache, Entity->P);
                    }

                    Entity->tMovement += 4.0f*dt;
                    if(Entity->tMovement > 1.0f)
                    {
                        Entity->tMovement = 1.0f;
                    }
                } break;

                case MovementMode_AngleAttackSwipe:
                {
                    if(Entity->tMovement < 1.0f)
                    {
                        Entity->AngleCurrent = Lerp(Entity->AngleStart,
                                                    Entity->tMovement,
                                                    Entity->AngleTarget);

                        Entity->AngleCurrentDistance = Lerp(Entity->AngleBaseDistance,
                                                            Triangle01(Entity->tMovement),
                                                            Entity->AngleSwipeDistance);
                    }
                    else
                    {
                        Entity->MovementMode = MovementMode_AngleOffset;
                        Entity->AngleCurrent = Entity->AngleTarget;
                        Entity->AngleCurrentDistance = Entity->AngleBaseDistance;
                    }

                    Entity->tMovement += 10.0f*dt;
                    if(Entity->tMovement > 1.0f)
                    {
                        Entity->tMovement = 1.0f;
                    }
                }
                case MovementMode_AngleOffset:
                {
                    v2 Arm = Entity->AngleCurrentDistance*Arm2(Entity->AngleCurrent + Entity->FacingDirection);
                    Entity->P = Entity->AngleBase + V3(Arm.x, Arm.y + 0.5f, 0.0f);
                } break;
            }
                        
            // STUDY: Acceleration pushes back towards 0
            f32 Cp = 100.0f;
            f32 Cv = 10.0f;
            Entity->ddtBob += Cp*(0.0f - Entity->tBob) + Cv*(0.0f - Entity->dtBob);
            Entity->tBob += Entity->ddtBob*Sqr(dt)*0.5f + Entity->dtBob*dt; // RESOURCE: Bob integration error - https://hero.handmade.network/forums/code-discussion/t/1163
            Entity->dtBob += Entity->ddtBob*dt;

            if(LengthSq(Entity->dP) > 0 || LengthSq(Entity->ddP) > 0.0f)
            {
                MoveEntity(SimRegion, Entity, dt, Entity->ddP);
            }

            END_BLOCK();

            BEGIN_BLOCK("EntityRender");

            if(RenderGroup)
            {
                // NOTE: Offset for all entities but could set the focal
                // length differently for different entity transforms.
                object_xform EntityXform = DefaultUprightXform();
                EntityXform.OffsetP = GetEntityGroundPoint(Entity);

                //
                // NOTE: Rendering
                //

                asset_vector MatchVector = {};
                MatchVector.E[Tag_FacingDirection] = Entity->FacingDirection;

                /* TODO:

                   This is where articulate figures will happen. It
                   should begin by creating a sort key for the entire
                   armature. Then, it should be able to guarantee each
                   piece will be rendered in the order submitted after
                   being sorted into a scene by the key.

                   This should elimite the need for render_group-side
                   sort bias, as the user is in control of setting the
                   sort value specifically.

                   We should be able to call a sort key transform
                   routine, that does the entity_basis transform, then
                   reports the sort key to us.

                   _Probably_ we will want the sort keys to be u32's,
                   to convert to float at this time. That way we can
                   use the low bits for maintaining order? Or maybe
                   just use a stable sort?
                */

                BEGIN_BLOCK("RenderPieces");
                forN(u32, PieceIndex, Entity->PieceCount)
                {
                    entity_visible_piece *Piece = Entity->Pieces + PieceIndex;
                    bitmap_id BitmapID = GetBestMatchBitmapFrom(Assets, Piece->AssetType, &MatchVector);

                    v2 XAxis = {1, 0};
                    v2 YAxis = Perp(XAxis);
                    if(Piece->Flags & PieceMove_AxesDeform)
                    {
                        XAxis = Entity->XAxis;
                        YAxis = Entity->YAxis;
                    }

                    f32 tBob = 0.0f;
                    v3 Offset = {};
                    if(Piece->Flags & PieceMove_BobOffset)
                    {
                        tBob = Entity->tBob;
                        Offset = V3(Entity->FloorDisplace, 0.0f);
                        Offset.y = Entity->tBob;
                    }

                    v4 Colour = Piece->Colour;
                    if(Piece->Flags & PieceType_Cube)
                    {
                        // TODO: Swap over to textures via
                        // GetBestMatchBitmapFrom(Assets, Asset_Tuft,
                        // &MatchVector). To set the default colour,
                        // set to V4(1, 1, 1, 1).
                        PushCube(RenderGroup, RenderGroup->Commands->WhiteBitmap, EntityXform.OffsetP + Piece->Offset, Piece->Dim, Colour);
                    }
                    else
                    {
                        PushBitmap(RenderGroup, &EntityXform, BitmapID, Piece->Dim.y, Offset + Piece->Offset, Colour, 1.0f, XAxis, YAxis);
                    }
                }
                END_BLOCK();

                BEGIN_BLOCK("RenderHP");
                DrawHitPoints(Entity, RenderGroup, &EntityXform);
                END_BLOCK();

                BEGIN_BLOCK("RenderVolume");
                EntityXform.Upright = false;
                if(HasArea(Entity->CollisionVolume))
                {
                    v4 Colour = DatavizPalette(Yellow);
#if BUILD_INTERNAL
                    if(Entity->Flags & EntityFlag_Collides)
                    {
                        Colour = DatavizPalette(BluishGreen);
                    }
#endif

                    PushVolumeOutline(RenderGroup, &EntityXform, Entity->CollisionVolume, Colour, 0.01f);
                }
                END_BLOCK();

#if 0
                forN(u32, TraversableIndex, Entity->TraversableCount)
                {
                    entity_traversable_point *Traversable = Entity->Traversables + TraversableIndex;
                    // NOTE: Volumes are center in dim, 0.5f*Volume->Dim.z to peg to ground at base of volume
                    v4 Colour = V4(0.8f, 0.5f, 0.5f, 1.0f);

                    if(GetTraversable(Entity->AutoBoostTo))
                    {
                        Colour = V4(1.0f, 0.0f, 1.0f, 1.0f);
                    }
                    if(Traversable->Occupier)
                    {
                        Colour = V4(0.4f, 0.4f, 1.0f, 1.0f);
                    }

                    PushCube(RenderGroup, EntityXform, Traversable->P, V2(1.4f, 1.4f), Colour);
                    //PushRect(RenderGroup, &EntityXform, Traversable->P, V2(1.4f, 1.4f), Colour);
                    //PushRectOutline(RenderGroup, EntityXform, Traversable->P, V2(1.2f, 1.2f), V4(0, 0, 0, 1));
                }
#endif

                BEGIN_BLOCK("EntityDebug");
                DEBUGPickEntity(SimRegion, Entity, RenderGroup, &EntityXform);
                END_BLOCK();
            }

            END_BLOCK();
        }
    }
}

