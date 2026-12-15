/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

internal void
MarkBrainActives(brain *Brain)
{
    u32 BrainFlags = 0;
    forN(u32, SlotIndex, MAX_BRAIN_SLOT_COUNT)
    {
        entity *Entity = GetEntityInSlot(Brain, SlotIndex);
        if(Entity)
        {
            BrainFlags |= Entity->Flags;
        }
    }

    if(BrainFlags & EntityFlag_Active)
    {
        forN(u32, SlotIndex, MAX_BRAIN_SLOT_COUNT)
        {
            entity *Entity = GetEntityInSlot(Brain, SlotIndex);
            if(Entity)
            {
                Entity->Flags |= EntityFlag_Active;
            }
        }
    }
}

// COULDDO: Technically you can try to be clever and only do that input
// part at particular sections. But don't really care atm.
internal void
ExecuteBrain(game_state *GameState, random_series *Entropy, game_input *Input,
             sim_region *SimRegion, brain *Brain, f32 dt)
{
    switch(Brain->Type)
    {
        case Type_brain_hero:
        {
            // STUDY: Dummy controler to reduce awkward branching
            // below for conhero movement for animation below!
            controlled_hero ConHero_ = {};
            controlled_hero *ConHero = &ConHero_;

            // STUDY: We don't need to check for deletion for brains as they run upfront
            brain_hero *Parts = &Brain->Hero;
            entity *Head = Parts->Head;
            entity *Body = Parts->Body;
            entity *Glove = Parts->Glove;

            v2 dSword = {};
//                f32 dZ = 0.0f;
            b32 Exited = false;
            b32 DebugSpawn = false;
            b32 Attacked = false;

            // TODO: CASEY's hunch is to move input out so brains
            // isn't direct from input; input baked down isn't ideal.
            if(Input)
            {
                u32 ControllerIndex = Brain->ID.Value - ReservedBrainID_FirstHero;
                game_controller_input *Controller = GetController(Input, ControllerIndex);
                ConHero = GameState->ControlledHeroes + ControllerIndex;

                if(Controller->IsAnalog)
                {
                    // NOTE: Use analog movement tuning
                    ConHero->ddP = Controller->LStickAverage;
                }
                else
                {
                    f32 Recenter = 0.5f;
                    // NOTE: Use digital movement tuning
                    if(WentDown(Controller->MoveUp))
                    {
                        ConHero->ddP = V2(0, 1);
                        ConHero->RecenterTimer = Recenter;
                    }
                    if(WentDown(Controller->MoveDown))
                    {
                        ConHero->ddP = V2(0, -1);
                        ConHero->RecenterTimer = Recenter;
                    }
                    if(WentDown(Controller->MoveLeft))
                    {
                        ConHero->ddP = V2(-1, 0);
                        ConHero->RecenterTimer = Recenter;
                    }
                    if(WentDown(Controller->MoveRight))
                    {
                        ConHero->ddP = V2(1, 0);
                        ConHero->RecenterTimer = Recenter;
                    }

                    if(!IsDown(Controller->MoveLeft) &&
                       !IsDown(Controller->MoveRight))
                    {
                        ConHero->ddP.x = 0.0f;
                        if(IsDown(Controller->MoveUp))
                        {
                            ConHero->ddP.y = 1.0f;
                        }
                        if(IsDown(Controller->MoveDown))
                        {
                            ConHero->ddP.y = -1.0f;
                        }
                    }

                    if(!IsDown(Controller->MoveUp) &&
                       !IsDown(Controller->MoveDown))
                    {
                        ConHero->ddP.y = 0.0f;
                        if(IsDown(Controller->MoveLeft))
                        {
                            ConHero->ddP.x = -1.0f;
                        }
                        if(IsDown(Controller->MoveRight))
                        {
                            ConHero->ddP.x = 1.0f;
                        }
                    }

                    if(WentDown(Controller->Start))
                    {
                        DebugSpawn = true;
                    }
                }

                if(Head && WentDown(Controller->Start))
                {
                    entity *ClosestHero = 0;
                    f32 ClosestHeroDSq = Sqr(10.0f); // NOTE: 10m maximum search, same as sqrt
                    forN(u32, TestEntityIndex, SimRegion->EntityCount)
                    {
                        entity *TestEntity = SimRegion->Entities + TestEntityIndex;
                        if((TestEntity->BrainID.Value != Head->BrainID.Value) &&
                           TestEntity->BrainID.Value)
                        {
                            f32 TestDSq = LengthSq(TestEntity->P - Head->P);
                            if(ClosestHeroDSq > TestDSq)
                            {
                                ClosestHero = TestEntity;
                                ClosestHeroDSq = TestDSq;
                            }
                        }
                    }

                    if(ClosestHero)
                    {
                        brain_id OldBrainID = Head->BrainID;
                        brain_slot OldBrainSlot = Head->BrainSlot;
                        Head->BrainID = ClosestHero->BrainID;
                        Head->BrainSlot = ClosestHero->BrainSlot;
                        ClosestHero->BrainID = OldBrainID;
                        ClosestHero->BrainSlot = OldBrainSlot;
                    }
                }

//                if(WentDown(Controller->ActionUp))
//                {
//                    Attacked = true;
//                    dSword = V2(0.0f, 1.0f);
//                }
                if(WentDown(Controller->ActionDown))
                {
                    Attacked = true;
                    dSword = V2(0.0f, -1.0f);
                }
                if(WentDown(Controller->ActionLeft))
                {
                    Attacked = true;
                    dSword = V2(-1.0f, 0.0f);
                }
                if(WentDown(Controller->ActionRight))
                {
                    Attacked = true;
                    dSword = V2(1.0f, 0.0f);
                }

                if(Glove && (Glove->MovementMode != MovementMode_AngleOffset))
                {
                    Attacked = false;
                }

                if(WentDown(Controller->Back))
                {
                    Exited = true;
                }
            }

            if(Glove && Attacked)
            {
                Glove->tMovement = 0;
                Glove->MovementMode = MovementMode_AngleAttackSwipe;
                Glove->AngleStart = Glove->AngleCurrent;
                Glove->AngleTarget = (Glove->AngleCurrent > 0.0f) ? -0.25f*Tau32 : 0.25f*Tau32;
                Glove->AngleSwipeDistance = 2.0f;
            }

            if(Head)
            {
                // TODO: Change to using acceleration vector
                if(Attacked)
                {
                    Head->FacingDirection = ATan2(dSword.y, dSword.x);
                }
            }

            traversable_reference Traversable;
            if(Head && GetClosestTraversable(SimRegion, Head->P, &Traversable))
            {
                if(Body)
                {
                    if(Body->MovementMode == MovementMode_Planted)
                    {
                        if(!IsEqual(Traversable, Body->Occupying))
                        {
                            Body->CameFrom = Body->Occupying; // NOTE: Might be redunant saving old, should be equal regardless
                            if(TransactionalOccupy(Body, &Body->Occupying, Traversable))
                            {
                                Body->tMovement = 0.0f;
                                Body->MovementMode = MovementMode_Hopping;
                            }
                        }
                    }
                }

                v3 ClosestP = GetSimSpaceTraversable(Body->Occupying).P;

                v3 ddP = V3(ConHero->ddP, 0); // STUDY: Passed non-normalised to compute the spring.
                f32 ddPLength = LengthSq(ddP);
                // NOTE: Player delta is the best distance if we stood still, LengthSq(PlayerDelta)
                if(ddPLength > 1.0f) // STUDY: Unit length to not go faster on a diagonal
                {
                    // NOTE: 1.0f is the MaxAcceleration^2, MaxAcceleration is
                    // 1.0f because we are producing the direction
                    ddP *= InvSqrt(ddPLength);
                }
                f32 MoveSpeed = 30.0f;
                f32 Drag = 8.0f;
                ddP *= MoveSpeed;

                b32 TimerIsUp = (ConHero->RecenterTimer == 0.0f);
                b32 NoPush = (LengthSq(ConHero->ddP) < 0.1f);
                f32 Cp = NoPush ? 300.0f : 25.0f;
                b32 Recenter[3] = {};
                forN(u32, E, 3)
                {
#if 1
                    if(NoPush || (TimerIsUp && (Sqr(ddP.E[E]) < 0.1f))) // Only two elements - RESOURCE: https://hero.handmade.network/forums/code-discussion/t/1251-day_289__currently_harmless_out_of_bounds_read
#else
                    if(NoPush)
#endif
                    {
                        Recenter[E] = true;
                        ddP.E[E] = Cp*(ClosestP.E[E] - Head->P.E[E]) - 30.0f*Head->dP.E[E];
                    }
                    else
                    {
                        // TODO: Implement ODE here!
                        ddP.E[E] += -Drag*Head->dP.E[E]; // NOTE: Friction!
                    }
                }

                ConHero->RecenterTimer = ClampAboveZero(ConHero->RecenterTimer - dt);

                Head->ddP = ddP;
            }

            if(Body)
            {
                Body->FacingDirection = Head->FacingDirection;
                // STUDY: Prevent the keeping of velocity, overshooting in animation
                Body->dP = V3(0, 0, 0);

                if(Body->MovementMode == MovementMode_Planted)
                {
                    Body->P = GetSimSpaceTraversable(Body->Occupying).P;

                    if(Head)
                    {
                        // STUDY: Multiple inputs -> one output to
                        // pair entities. Use a norm of the input to
                        // pre-summarise the input like length.
                        f32 HeadDistance = 0.0f;
                        HeadDistance += LengthSq(Head->P - Body->P);

                        f32 MaxHeadDistance = 0.5f;
                        f32 tHeadDistance = Clamp01MapToRange(0.0f, HeadDistance, MaxHeadDistance);
                        Body->ddtBob = -20.0f*tHeadDistance;
                    }
                }

                v3 HeadDelta = {};
                if(Head)
                {
                    HeadDelta = Head->P - Body->P;
                }
                Body->FloorDisplace = (0.25f*HeadDelta).xy;
                Body->YAxis = Perp(Body->XAxis) + 0.5f*HeadDelta.xy;
            }

            if(Glove && Body)
            {
                Glove->AngleBase = Body->P;
                Glove->FacingDirection = Body->FacingDirection;
            }

            if(Exited)
            {
                DeleteEntity(SimRegion, Head);
                DeleteEntity(SimRegion, Body);
                ConHero->BrainID.Value = 0;
            }
        } break;

        case Type_brain_snake:
        {
            brain_snake *Parts = &Brain->Snake;

            entity *Head = Parts->Segments[0];
            if(Head)
            {
                v3 Delta = {RandomBilateral(Entropy),
                    RandomBilateral(Entropy),
                    0.0f};
                traversable_reference Traversable;
                if(GetClosestTraversable(SimRegion, Head->P + Delta, &Traversable))
                {
                    if(Head->MovementMode == MovementMode_Planted)
                    {
                        if(!IsEqual(Traversable, Head->Occupying))
                        {
                            traversable_reference LastOccupying = Head->Occupying;
                            Head->CameFrom = Head->Occupying; // NOTE: Might be redunant saving old, should be equal regardless
                            if(TransactionalOccupy(Head, &Head->Occupying, Traversable))
                            {
                                Head->tMovement = 0.0f;
                                Head->MovementMode = MovementMode_Hopping;

                                for(u32 SegmentIndex = 1;
                                    SegmentIndex < Len(Parts->Segments);
                                    ++SegmentIndex)
                                {
                                    entity *Segment = Parts->Segments[SegmentIndex];
                                    if(Segment)
                                    {
                                        // NOTE: This should always
                                        // succeed as we just evict
                                        // the last segment spot.
                                        Segment->CameFrom = Segment->Occupying;
                                        TransactionalOccupy(Segment, &Segment->Occupying, LastOccupying);
                                        LastOccupying = Segment->CameFrom;

                                        Segment->tMovement = 0.0f;
                                        Segment->MovementMode = MovementMode_Hopping;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        } break;

        case Type_brain_familiar:
        {
            brain_familiar *Parts = &Brain->Familiar;
            entity *Head = Parts->Head;

            if(Head)
            {
                b32 Blocked = true;

                traversable_reference Traversable;
                if(GetClosestTraversable(SimRegion, Head->P, &Traversable))
                {
                    // STUDY: Spring & _block_ notion also
                    // oscillates. Want to make entities think about
                    // moving onto the next square.
                    if(IsEqual(Traversable, Head->Occupying))
                    {
                        Blocked = false;
                    }
                    else
                    {
                        if(TransactionalOccupy(Head, &Head->Occupying, Traversable))
                        {
                            Blocked = false;
                        }
                    }
                }

                v3 TargetP = GetSimSpaceTraversable(Head->Occupying).P;
                if(!Blocked)
                {
                    // TODO: Make spatial queries easy for things; make a findclosestentity
                    closest_entity Closest = 
                        GetClosestEntityWithBrain(SimRegion, Head->P, Type_brain_hero);

                    if(Closest.Entity) // && (ClosestHeroDSq > Sqr(3.0f)))
                    {
                        traversable_reference TargetTraversable;
                        if(GetClosestTraversableAlongRay(SimRegion, Head->P, NOZ(Closest.Delta),
                                                         Head->Occupying, &TargetTraversable))
                        {
                            if(!IsOccupied(TargetTraversable))
                            {
                                TargetP = Closest.Entity->P;
                            }
                        }
                    }
                }

                Head->ddP = 10.0f*(TargetP - Head->P) - 8.0f*(Head->dP);
            }
        } break;

        case Type_brain_floaty_thing_for_now:
        {
            // TODO: Think about what this stuff should
            // mean or does mean or will mean?
            //Entity->P.z += 0.05f*Cos(Entity->tBob);
            //Entity->tBob += dt;
        } break;

        case Type_brain_monstar:
        {
            brain_monstar *Parts = &Brain->Monstar;
            entity *Body = Parts->Body;
            if(Body)
            {
                v3 Delta = {RandomBilateral(Entropy),
                    RandomBilateral(Entropy),
                    0.0f};
                traversable_reference Traversable;
                if(GetClosestTraversable(SimRegion, Body->P + Delta, &Traversable))
                {
                    if(Body->MovementMode == MovementMode_Planted)
                    {
                        if(!IsEqual(Traversable, Body->Occupying))
                        {
                            Body->CameFrom = Body->Occupying; // NOTE: Might be redunant saving old, should be equal regardless
                            if(TransactionalOccupy(Body, &Body->Occupying, Traversable))
                            {
                                Body->tMovement = 0.0f;
                                Body->MovementMode = MovementMode_Hopping;
                            }
                        }
                    }
                }
            }
        } break;

        InvalidDefaultCase;
    }
}
