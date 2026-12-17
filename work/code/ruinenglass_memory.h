#if !defined(RUINENGLASS_MEMORY_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// STUDY: This may not be the most efficient way to store as oppose to a pointer!
struct memory_arena
{
    // TODO: If we see perf problems, move to used/base/size out?
    platform_memory_block *CurrentBlock;
    memory_index MinimumBlockSize;

    enum64(platform_memory_block_flags) AllocationFlags;
    s32 TempCount;
};

// STUDY: There's a harder way to not take as much space on the stack
// for saving dynamic info! You could save the pointer that you're at
// right now. It would give all the info you need.
struct temporary_memory
{
    memory_arena *Arena;
    platform_memory_block *Block;
    umm Used;
};

// COULDDO: Could be more overall performant, turn into a "REP" asm
// NOTE(chowie): Don't need to do zero struct, can use "*NewKey = {};"
#define ZeroStruct(Instance) ZeroSize(sizeof(Instance), &(Instance))
#define ZeroArray(Count, Pointer) ZeroSize(Count*sizeof((Pointer)[0]), Pointer)
internal void
ZeroSize(memory_index Size, void *Ptr)
{
    u8 *Byte = (u8 *)Ptr;
    while(Size--)
    {
        *Byte++ = 0;
    }
}

// NOTE: Zero for expandable arenas, we can choose not to bother
// initialising them with any memory. We can just set a minimum block
// size then know to expand.
internal void
SetMinimumBlockSize(memory_arena *Arena, memory_index MinimumBlockSize)
{
    Arena->MinimumBlockSize = MinimumBlockSize;
}

internal memory_index
GetAlignmentOffset(memory_arena *Arena, memory_index Alignment)
{
    memory_index AlignmentOffset = 0;

    memory_index ResultPointer = (memory_index)Arena->CurrentBlock->Base + Arena->CurrentBlock->Used;
    memory_index AlignmentMask = Alignment - 1;
    if(ResultPointer & AlignmentMask)
    {
        AlignmentOffset = Alignment - (ResultPointer & AlignmentMask);
    }

    return(AlignmentOffset);
}

enum arena_push_flag
{
    ArenaFlag_ClearToZero = BitSet(0), // NOTE: Avoid slow startup as to not clear to zero
};
struct arena_push_params
{
    enum32(arena_push_flag) Flags;
    u32 Alignment;
};

internal arena_push_params
DefaultArenaParams(void)
{
    arena_push_params Params;
    Params.Flags = ArenaFlag_ClearToZero;
    Params.Alignment = 4;
    return(Params);
}

internal arena_push_params
AlignNoClear(u32 Alignment)
{
    arena_push_params Params = DefaultArenaParams();
    Params.Flags &= ~ArenaFlag_ClearToZero;
    Params.Alignment = Alignment;
    return(Params);
}

internal arena_push_params
Align(u32 Alignment, b32 Clear)
{
    arena_push_params Params = DefaultArenaParams();
    if(Clear)
    {
        Params.Flags |= ArenaFlag_ClearToZero;
    }
    else
    {
        Params.Flags &= ~ArenaFlag_ClearToZero;
    }
    Params.Alignment = Alignment;
    return(Params);
}

internal arena_push_params
NoClear(void)
{
    arena_push_params Params = DefaultArenaParams();
    Params.Flags &= ~ArenaFlag_ClearToZero;
    return(Params);
}

struct arena_bootstrap_params
{
    enum64(platform_memory_block_flags) AllocationFlags;
    umm MinimumBlockSize;
};

internal arena_bootstrap_params
DefaultBootstrapParams(void)
{
    arena_bootstrap_params Params = {};
    return(Params);
}

internal arena_bootstrap_params
NonRestoredArena(void)
{
    arena_bootstrap_params Params = DefaultBootstrapParams();
    Params.AllocationFlags = PlatformMemory_NotRestored;
    return(Params);
}

// TODO: Optional "clear" parameter!
#define PushStruct(Arena, type, ...) (type *)PushSize_(Arena, sizeof(type), ## __VA_ARGS__)
#define PushArray(Arena, type, Count, ...) (type *)PushSize_(Arena, (Count)*sizeof(type), ## __VA_ARGS__)
#define PushSize(Arena, Size, ...) PushSize_(Arena, Size, ## __VA_ARGS__)
#define PushCopy(Arena, Size, Source, ...) Copy(Size, Source, PushSize_(Arena, Size, ## __VA_ARGS__))
// NOTE: The alternative would be providing the arena's a way to free
// memory on demand or give deallocation to the arena.
// NOTE: Matters where you were in the arena to how much we need to
// move for the alignment critera, concerns growing arenas e.g. moving
// 1-byte forward is size + 1, right on the 0-byte will be the size.
// Not the size we'll need in the new allocation but need to assume
// we need to be always aligned
// IMPORTANT: Only useful for knowing base pointer is overflow checking
internal memory_index
GetEffectiveSizeFor(memory_arena *Arena, memory_index SizeInit, arena_push_params Params = DefaultArenaParams())
{
    memory_index Size = SizeInit;

    memory_index AlignmentOffset = GetAlignmentOffset(Arena, Params.Alignment);
    Size += AlignmentOffset;

    return(Size);
}

internal b32
ArenaHasRoomFor(memory_arena *Arena, memory_index SizeInit, arena_push_params Params = DefaultArenaParams())
{
    memory_index Size = GetEffectiveSizeFor(Arena, SizeInit, Params);
    b32 Result = ((Arena->CurrentBlock->Used + Size) <= Arena->CurrentBlock->Size);
    return(Result);
}

// NOTE: Allocations should always want to clear probably? Maybe not the world?
internal void *
PushSize_(memory_arena *Arena, memory_index SizeInit, arena_push_params Params = DefaultArenaParams())
{
    void *Result = 0;

    memory_index Size = 0;
    if(Arena->CurrentBlock)
    {
        Size = GetEffectiveSizeFor(Arena, SizeInit, Params);
    }

    if(!Arena->CurrentBlock ||
       (Arena->CurrentBlock->Used + Size) > Arena->CurrentBlock->Size)
    {
        Size = SizeInit; // NOTE: The base will automatically be aligned now!
        if(Arena->AllocationFlags & (PlatformMemory_OverflowCheck |
                                     PlatformMemory_UnderflowCheck))
        {
            // NOTE: Exactly allocate the amount and chain block together
            Arena->MinimumBlockSize = 0;
            Size = AlignPow2(Size, Params.Alignment);
        }
        else if(!Arena->MinimumBlockSize)
        {
            // TODO: Tune default block size eventually?
            Arena->MinimumBlockSize = 1024*1024;
        }

        memory_index BlockSize = Max(Size, Arena->MinimumBlockSize);

        platform_memory_block *NewBlock = Platform.AllocateMemory(BlockSize, Arena->AllocationFlags);
        NewBlock->ArenaPrev = Arena->CurrentBlock;
        Arena->CurrentBlock = NewBlock;
    }

    Assert((Arena->CurrentBlock->Used + Size) <= Arena->CurrentBlock->Size);

    // TODO: Assert alignment!
    memory_index AlignmentOffset = GetAlignmentOffset(Arena, Params.Alignment);
    Result = Arena->CurrentBlock->Base + Arena->CurrentBlock->Used + AlignmentOffset;
    Arena->CurrentBlock->Used += Size;

    Assert(Size >= SizeInit);

    if(Params.Flags & ArenaFlag_ClearToZero)
    {
        ZeroSize(SizeInit, Result);
    }

    return(Result);
}

// NOTE: This is generally not for production use, but really
// something needing during testing, but who knows?
internal char *
PushString(memory_arena *Arena, char *Source)
{
    // NOTE: Include the null terminator
    u32 Size = 1;
    for(char *At = Source;
        *At;
        ++At)
    {
        ++Size;
    }

    char *Dest = (char *)PushSize_(Arena, Size, NoClear());
    forN(u32, CharIndex, Size)
    {
        Dest[CharIndex] = Source[CharIndex];
    }

    return(Dest);
}

internal char *
PushAndNullTerminate(memory_arena *Arena, u32 Length, char *Source)
{
    char *Dest = (char *)PushSize_(Arena, Length + 1, NoClear());
    forN(u32, CharIndex, Length)
    {
        Dest[CharIndex] = Source[CharIndex];
    }
    Dest[Length] = 0;

    return(Dest);
}

internal temporary_memory
BeginTemporaryMemory(memory_arena *Arena)
{
    temporary_memory Result;

    Result.Arena = Arena;
    Result.Block = Arena->CurrentBlock;
    Result.Used = Arena->CurrentBlock ? Arena->CurrentBlock->Used : 0;

    ++Arena->TempCount;

    return(Result);
}

// NOTE: Basically popping!
internal void
FreeLastBlock(memory_arena *Arena)
{
    platform_memory_block *Free = Arena->CurrentBlock;
    Arena->CurrentBlock = Free->ArenaPrev;
    // STUDY: Have to pass flags here, cannot use VirtualQuery in Win32 for changing base pointer
    Platform.DeallocateMemory(Free);
}

internal void
EndTemporaryMemory(temporary_memory TempMem)
{
    memory_arena *Arena = TempMem.Arena;
    // NOTE: Walk backwards to original place that took temp memory from
    while(Arena->CurrentBlock != TempMem.Block)
    {
        FreeLastBlock(Arena);
    }

    if(Arena->CurrentBlock)
    {
        Assert(Arena->CurrentBlock->Used >= TempMem.Used);
        // NOTE: Always retracting memory
        Arena->CurrentBlock->Used = TempMem.Used;
        Assert(Arena->TempCount > 0);
    }

    --Arena->TempCount;
}

// NOTE: Wipes out state wouldn't work if allocated blocks sticks around
// NOTE: Similar to begin and end temporary memory, pretty much
// permanent until wanting to clear it.
internal void
Clear(memory_arena *Arena)
{
    while(Arena->CurrentBlock)
    {
        FreeLastBlock(Arena);
    }
}

// NOTE: Verify that we ended every frame with a balance number of begins and ends.
internal void
CheckArena(memory_arena *Arena)
{
    Assert(Arena->TempCount == 0);
}

// NOTE: General purpose mem copy - not for performance!
internal void *
Copy(memory_index Size, void *SourceInit, void *DestInit)
{
    u8 *Source = (u8 *)SourceInit;
    u8 *Dest = (u8 *)DestInit;
    while(Size--) {*Dest++ = *Source++;}

    return(DestInit);
}

#define BootstrapPushStruct(type, Member, ...) (type *)BootstrapPushSize_(sizeof(type), offsetof(type, Member), ## __VA_ARGS__)
internal void *
BootstrapPushSize_(umm StructSize, umm OffsetToArena,
                   arena_bootstrap_params BootstrapParams = DefaultBootstrapParams(),
                   arena_push_params Params = DefaultArenaParams())
{
    memory_arena Bootstrap = {};
    BootstrapParams.AllocationFlags = BootstrapParams.AllocationFlags;
    BootstrapParams.MinimumBlockSize = BootstrapParams.MinimumBlockSize;
    void *StructPush = PushSize(&Bootstrap, StructSize, Params);
    *(memory_arena *)((u8 *)StructPush + OffsetToArena) = Bootstrap; // NOTE: Block-copy values into debug state

    return(StructPush);
}

#define RUINENGLASS_MEMORY_H
#endif
