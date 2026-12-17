#if !defined(RUINENGLASS_ASSET_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// NOTE: Asset slots were proliferation, asset memory header exists
// for assets that are loaded. The assets size of data will dwarf what
// was on there!
struct loaded_sound
{
    s16 *Samples[2]; // NOTE: Support mono for SFX and music in stereo.
    u32 SampleCount;
    u32 ChannelCount;
};

struct loaded_font
{
    hha_font_glyph *Glyphs;
    // NOTE: Looks up two things
    f32 *HorizontalAdvance;
    u32 BitmapIDOffset;
    u16 *UnicodeMap;
};

// TODO: Streamline by using header pointer as an indicator of unloaded status?
enum asset_state
{
    AssetState_Unloaded,
    AssetState_Queued,
    AssetState_Loaded,
};

enum asset_header_type
{
    AssetType_None,
    AssetType_Bitmap,
    AssetType_Sound,
    AssetType_Font,
};

struct asset_memory_header
{
    asset_memory_header *Next;
    asset_memory_header *Prev;

    enum32(asset_header_type) AssetType;
    u32 AssetIndex;
    u32 TotalSize;
    union
    {
        loaded_bitmap Bitmap;
        loaded_sound Sound;
        loaded_font Font;
    };
};

// NOTE: Just augmented version of HHA with file index!
struct asset
{
    // NOTE: u16 would be nice, does not work with atomic writes unfortunately!
    enum32(asset_state) State;
    asset_memory_header *Header;

    hha_asset HHA;
    u32 FileIndex;
};

// NOTE: Pick asset type that is not random
struct asset_vector
{
    f32 E[Tag_Count];
};

struct asset_type
{
    u32 FirstAssetIndex;
    u32 OnePastLastAssetIndex;
};

struct asset_file
{
    platform_file_handle Handle;

    hha_header Header;
    hha_asset_type *AssetTypeArray; // COULDDO(chowie): Proper thread stacks would render AssetTypeArray as useless!

    // NOTE: Rebase tags - tag arrays are by index, it won't start at
    // zero if we concat them together! Touch asset struct on load!
    u32 TagBase;
    s32 FontBitmapIDOffset;
};

enum asset_memory_block_flags
{
    AssetMemory_Used = 0x1,
};
struct asset_memory_block
{
    asset_memory_block *Prev;
    asset_memory_block *Next;
    // NOTE: u64 for alignment reasons otherwise would be u32
    enum64(asset_memory_block_flags) Flags;
    memory_index Size;
};

// NOTE: Loaded from disc
struct game_assets
{
    memory_arena NonRestoredMemory;

    platform_texture_op_queue *TextureOpQueue;

    // TODO: This is a back-pointer
    struct tran_state *TranState;

    asset_memory_block MemorySentinel;

    // NOTE: Sentinel is a dummy header one that is not attached to
    // any assets, in asset structure so it's always there.
    asset_memory_header LoadedAssetSentinel;

    f32 TagRange[Tag_Count];

    u32 FileCount;
    asset_file *Files;

    u32 TagCount;
    hha_tag *Tags;

    u32 AssetCount;
    asset *Assets;

    // NOTE: Perhaps not all of them have been loaded
    asset_type AssetTypes[Asset_Count];
};

//
//
//

internal void
BeginAssetLock(game_assets *Assets)
{
    for(;;)
    {
        if(AtomicCompareExchangeU32(&Assets->TranState->OperationLock, 1, 0) == 0)
        {
            break;
        }
    }
}

internal void
EndAssetLock(game_assets *Assets)
{
    CompletePreviousWritesBeforeFutureWrites;
    Assets->TranState->OperationLock = 0;
}

internal void
InsertAssetHeaderAtFront(game_assets *Assets, asset_memory_header *Header)
{
    asset_memory_header *Sentinel = &Assets->LoadedAssetSentinel;

    Header->Prev = Sentinel;
    Header->Next = Sentinel->Next;

    Header->Next->Prev = Header;
    Header->Prev->Next = Header;
}

internal void
RemoveAssetHeaderFromList(asset_memory_header *Header)
{
    Header->Prev->Next = Header->Next;
    Header->Next->Prev = Header->Prev;

    // NOTE: Uncessary, but helps for debugging
    Header->Next = Header->Prev = 0;
}

internal asset_memory_header *
GetAsset(game_assets *Assets, u32 ID)
{
    Assert(ID <= Assets->AssetCount);
    asset *Asset = Assets->Assets + ID;

    asset_memory_header *Result = 0;

    BeginAssetLock(Assets);

    // NOTE: Forward progress style lock - most of the time it
    // will be free. Responsible for keeping from accidently
    // modifying the linked list twice at once.
    if(Asset->State == AssetState_Loaded)
    {
        Result = Asset->Header;
        RemoveAssetHeaderFromList(Result);
        InsertAssetHeaderAtFront(Assets, Result);

        CompletePreviousWritesBeforeFutureWrites;
    }

    EndAssetLock(Assets);

    return(Result);
}

// NOTE: Prevent direct access unlike before
internal loaded_bitmap *
GetBitmap(game_assets *Assets, bitmap_id ID)
{
    asset_memory_header *Header = GetAsset(Assets, ID.Value);

    loaded_bitmap *Result = Header ? &Header->Bitmap : 0;

    return(Result);
}

internal hha_bitmap *
GetBitmapInfo(game_assets *Assets, bitmap_id ID)
{
    Assert(ID.Value <= Assets->AssetCount);
    hha_bitmap *Result = &Assets->Assets[ID.Value].HHA.Bitmap;

    return(Result);
}

internal loaded_sound *
GetSound(game_assets *Assets, sound_id ID)
{
    asset_memory_header *Header = GetAsset(Assets, ID.Value);

    loaded_sound *Result = Header ? &Header->Sound : 0;

    return(Result);
}

internal hha_sound *
GetSoundInfo(game_assets *Assets, sound_id ID)
{
    Assert(ID.Value <= Assets->AssetCount);
    hha_sound *Result = &Assets->Assets[ID.Value].HHA.Sound;

    return(Result);
}

internal loaded_font *
GetFont(game_assets *Assets, font_id ID)
{
    asset_memory_header *Header = GetAsset(Assets, ID.Value);

    loaded_font *Result = Header ? &Header->Font : 0;

    return(Result);
}

internal hha_font *
GetFontInfo(game_assets *Assets, font_id ID)
{
    Assert(ID.Value <= Assets->AssetCount);
    hha_font *Result = &Assets->Assets[ID.Value].HHA.Font;

    return(Result);
}

internal b32
IsValid(bitmap_id ID)
{
    b32 Result = (ID.Value != 0);

    return(Result);
}

internal b32
IsValid(sound_id ID)
{
    b32 Result = (ID.Value != 0);

    return(Result);
}

internal void LoadBitmap(game_assets *Assets, bitmap_id ID, b32 Immediate);
internal void PrefetchBitmap(game_assets *Assets, bitmap_id ID) {LoadBitmap(Assets, ID, false);}
internal void LoadSound(game_assets *Assets, sound_id ID);
internal void PrefetchSound(game_assets *Assets, sound_id ID) {LoadSound(Assets, ID);}
internal void LoadFont(game_assets *Assets, font_id ID, b32 Immediate);
internal void PrefetchFont(game_assets *Assets, font_id ID) {LoadFont(Assets, ID, false);}

internal sound_id
GetNextSoundInChain(game_assets *Assets, sound_id ID, b32 SoundFinished)
{
    sound_id Result = {};

    hha_sound *Info = GetSoundInfo(Assets, ID);
    switch(Info->Chain)
    {
        case HHASoundChain_None:
        {
            // NOTE: Nothing to do.
        } break;

        case HHASoundChain_Loop:
        {
            Result = ID;
        } break;

        case HHASoundChain_Advance:
        {
            Result.Value = ID.Value + 1;
            if(SoundFinished)
            {
                Result.Value = 0;
                Result = ID;
            }
        } break;

        InvalidDefaultCase;
    }

    return(Result);
}


// STUDY: Suppose we did tons of adds to the linked list (1000's per
// frame) and hammering on the mutexes; we could with task_with_memory
// Tasks when there's one per thread, we could build separate lists
// for each thread. When the tasks get retired, take them off then and
// put them on a main list as a chunk. Thus, you take the mutex once
// then do two writes.
enum finalise_asset_operation
{
    FinaliseAsset_None,
    FinaliseAsset_Font,
    FinaliseAsset_Bitmap,
};
struct load_asset_work
{
    task_with_memory *Task;
    asset *Asset;

    platform_file_handle *Handle;
    // NOTE: u64 instead of memory_index for file API
    u64 Offset;
    u64 Size;
    void *Destination;

    enum32(finalise_asset_operation) FinaliseOperation;
    u32 FinalState;

    platform_texture_op_queue *TextureOpQueue;
};

#define RUINENGLASS_ASSET_H
#endif
