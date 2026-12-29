#if !defined(RUINENGLASS_BRAIN_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "ruinenglass_ballot_brain.h"

struct entity;

//
// NOTE: Brain types
//

// NOTE: Could uses enums for types, but we like proper scoping
struct brain_hero
{
    entity *Head;
    entity *Body;
    entity *Glove;
};

struct brain_monstar
{
    entity *Body;
};

struct brain_snake
{
    entity *Segments[16];
};

struct brain_familiar
{
    entity *Head;
};

//
// NOTE: Brain
//

// STUDY: Combined brain_type and brain structs to reduce assignment
// error. Brain type and slots where it should be bundled together.
// TODO: Brain_Familiar would be more a behaviour type
// NOTE: No Brain_None, since controller id can be 0
enum brain_type
{
    Type_brain_hero,

    // NOTE: Test brains
    Type_brain_snake,
    Type_brain_familiar,
    Type_brain_floaty_thing_for_now,
    Type_brain_monstar,

    // NOTE: Special types to mark special entities, doesn't get
    // actual brain (brainID set to 0)
    Type_brain_room, // NOTE: Max num rooms in a sim region is proportional to max brain slots - wants to be more first class; more knowledge of what a room is, so sideways.

    Type_brain_count,
};

// STUDY: Instead of slot having an index and the type doesn't appear
// anywhere. The slot might want to give back both
struct brain_slot
{
    u16 Type;
    u16 Index;
};
internal b32
IsType(brain_slot Slot, enum32(brain_type) Type)
{
    b32 Result = ((Slot.Index != 0) && (Slot.Type == (u16)Type));
    return(Result);
}

internal brain_slot
SpecialBrainSlot(enum32(brain_type) Type)
{
    brain_slot Result = {(u16)Type, 0};
    return(Result);
}

// STUDY: &(((type *)0)->Member) is how many bytes in at the start of
// the structure. " - (entity **)0" is how many entity * from 0 to there (pointer offset).
#define BrainSlotFor(type, Member) BrainSlotFor_(Type_##type, &(((type *)0)->Member) - (entity **)0)
#define IndexedBrainSlotFor(type, Member, Index) BrainSlotFor_(Type_##type, (u16)(Index) + (u16)((((type *)0)->Member) - (entity **)0))
internal brain_slot
BrainSlotFor_(enum32(brain_type) Type, u16 PackValue)
{
    // STUDY: Removes needing to use .index for slot!
    brain_slot Result = {(u16)Type, PackValue};
    return(Result);
}

struct brain_id // NOTE: This is separate from entity_id table
{
    u32 Value;
};
internal brain_id
NoBrain(void)
{
    brain_id Result = {};
    return(Result);
}

struct brain
{
    brain_id ID;
    brain_type Type;

    union
    {
        entity *Array;
        brain_hero Hero;
        brain_monstar Monstar;
        brain_familiar Familiar;
        brain_snake Snake;
    };
};

#define MAX_BRAIN_SLOT_COUNT ((sizeof(brain) - offsetof(brain, Array)) / sizeof(entity *))
/*
  u8 *Ptr = (u8 *)&Brain->Array;
  Ptr += sizeof(entity *)*Dest->BrainSlot.Index;
  Assert(Ptr <= ((u8 *)Brain + sizeof(brain) - sizeof(entity *))); // STUDY: Ensure 8-bytes aren't pointing off the end
*/

internal entity *
GetEntityInSlot(brain *Brain, u32 SlotIndex)
{
    Assert(SlotIndex < MAX_BRAIN_SLOT_COUNT);
    entity *Result = (&Brain->Array)[SlotIndex]; // STUDY: Access point like in an array to give us the pointer of the slot index
    return(Result);
}

// NOTE: Maps to the physical controller e.g. 0-3.
// NOTE: Brains start at 1, not 0 unlike controllerindex
enum reserved_brain_id
{
    ReservedBrainID_FirstHero = 1,
    ReservedBrainID_LastHero = (ReservedBrainID_FirstHero + MAX_CONTROLLER_COUNT - 1),

    ReservedBrainID_FirstFree,
};

#define RUINENGLASS_BRAIN_H
#endif
