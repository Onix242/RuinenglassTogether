/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "ruinenglass_asset.h"

/*
  NOTE: The handmade asset system was made for reading files off the
  drive that are packed by an offline asset packer that follows the
  file format in hha_assets.

  It is built on a series of tables that are flat loaded. Asset types
  are remapped at load time.
 */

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

    finalise_asset_operation FinaliseOperation;
    u32 FinalState;

    platform_texture_op_queue *TextureOpQueue;
};

internal void
AddOp(platform_texture_op_queue *Queue, texture_op *Source)
{
    BeginTicketMutex(&Queue->Mutex);

    // TODO: Can we devise a soft failure case for running out of ops?
    Assert(Queue->FirstFree);
    texture_op *Dest = Queue->FirstFree;
    Queue->FirstFree = Dest->Next;

    *Dest = *Source;
    Assert(Dest->Next == 0);

    if(Queue->Last)
    {
        Queue->Last = Queue->Last->Next = Dest;
    }
    else
    {
        Queue->First = Queue->Last = Dest;
    }

    EndTicketMutex(&Queue->Mutex);
}

internal void
LoadAssetWorkDirectly(load_asset_work *Work)
{
    TIMED_FUNCTION();

    Platform.ReadDataFromFile(Work->Handle, Work->Offset, Work->Size, Work->Destination);
    if(PlatformNoFileErrors(Work->Handle))
    {
        switch(Work->FinaliseOperation)
        {
            case FinaliseAsset_None:
            {
                // NOTE: Nothing to do.
            } break;

            case FinaliseAsset_Font:
            {
                loaded_font *Font = &Work->Asset->Header->Font;
                hha_font *HHA = &Work->Asset->HHA.Font;
                for(u32 GlyphIndex = 1;
                    GlyphIndex < HHA->GlyphCount;
                    ++GlyphIndex)
                {
                    hha_font_glyph *Glyph = Font->Glyphs + GlyphIndex;

                    Assert(Glyph->UnicodeCodePoint < HHA->OnePastHighestCodePoint);
                    Assert((u32)(u16)GlyphIndex == GlyphIndex);
                    Font->UnicodeMap[Glyph->UnicodeCodePoint] = (u16)GlyphIndex;
                }
            } break;

            case FinaliseAsset_Bitmap:
            {
                loaded_bitmap *Bitmap = &Work->Asset->Header->Bitmap;
                texture_op Op = {};
                Op.IsAllocate = true;
                Op.Allocate.Dim = Bitmap->Dim;
                Op.Allocate.Data = Bitmap->Memory;
                Op.Allocate.ResultHandle = &Bitmap->TextureHandle;
                AddOp(Work->TextureOpQueue, &Op);
            } break;
        }
    }

    CompletePreviousWritesBeforeFutureWrites;

    if(!PlatformNoFileErrors(Work->Handle))
    {
        // NOTE: Filled with bogus data here and set to final state.
        ZeroSize(Work->Size, Work->Destination);
    }

    // TODO: Probably want to do move this on the queue instead of the
    // textures
    Work->Asset->State = Work->FinalState;
}
internal PLATFORM_WORK_QUEUE_CALLBACK(LoadAssetWork)
{
    load_asset_work *Work = (load_asset_work *)Data;

    LoadAssetWorkDirectly(Work);

    EndTaskWithMemory(Work->Task);
}

internal asset_file *
GetFile(game_assets *Assets, u32 FileIndex)
{
    Assert(FileIndex < Assets->FileCount);
    asset_file *Result = Assets->Files + FileIndex;

    return(Result);
}

internal platform_file_handle *
GetFileHandleFor(game_assets *Assets, u32 FileIndex)
{
    platform_file_handle *Result = &GetFile(Assets, FileIndex)->Handle;

    return(Result);
}

internal asset_memory_block *
InsertBlock(asset_memory_block *Prev, u64 Size, void *Memory)
{
    Assert(Size > sizeof(asset_memory_block));
    asset_memory_block *Block = (asset_memory_block *)Memory;
    Block->Flags = 0;
    Block->Size = Size - sizeof(asset_memory_block);
    Block->Prev = Prev;
    Block->Next = Prev->Next;
    Block->Prev->Next = Block;
    Block->Next->Prev = Block;
    return(Block);
}

internal asset_memory_block *
FindBlockForSize(game_assets *Assets, memory_index Size)
{
    asset_memory_block *Result = 0;

    // TODO: This probably will need to be accelerated in the future
    // as the resident asset count grows.

    // TODO: Find the best match block!
    for(asset_memory_block *Block = Assets->MemorySentinel.Next;
        Block != &Assets->MemorySentinel;
        Block = Block->Next)
    {
        if(!(Block->Flags & AssetMemory_Used))
        {
            if(Block->Size >= Size)
            {
                Result = Block;
                break;
            }
        }
    }

    return(Result);
}

internal b32
MergeIfPossible(game_assets *Assets, asset_memory_block *First, asset_memory_block *Second)
{
    b32 Result = false;

    // NOTE:
    if((First != &Assets->MemorySentinel) &&
        (Second != &Assets->MemorySentinel))
    {
        if(!(First->Flags & AssetMemory_Used) &&
           !(Second->Flags & AssetMemory_Used))
        {
            u8 *ExpectedSecond = (u8 *)First + sizeof(asset_memory_block) + First->Size;
            if((u8 *)Second == ExpectedSecond)
            {
                // NOTE: Remove from list
                Second->Next->Prev = Second->Prev;
                Second->Prev->Next = Second->Next;

                // NOTE: Includes subsume the second header -> into usable block space!
                First->Size += sizeof(asset_memory_block) + Second->Size;

                Result = true;
            }
        }
    }

    return(Result);
}

internal asset_memory_header *
AcquireAssetMemory(game_assets *Assets, u32 Size, u32 AssetIndex, asset_header_type AssetType)
{
    TIMED_FUNCTION();

    asset_memory_header *Result = 0;

    BeginAssetLock(Assets);

    asset_memory_block *Block = FindBlockForSize(Assets, Size);
    for(;;)
    {
        // NOTE: Splits block half, and stores asset in first
        // half. After the merge, the free may not fit the thing it's
        // are trying to fit
        if(Block && (Size <= Block->Size))
        {
            Block->Flags |= AssetMemory_Used;

            // NOTE: Always place asset there!
            Result = (asset_memory_header *)(Block + 1);

            memory_index RemainingSize = Block->Size - Size;
            memory_index BlockSplitThreshold = 4096; // TODO: Set this based on the smallest asset size
            // NOTE: Inserts header with a free block
            if(RemainingSize > BlockSplitThreshold)
            {
                Block->Size -= RemainingSize;
                InsertBlock(Block, RemainingSize, (u8 *)Result + Size);
            }
            else
            {
                // TODO: Actually record the unused portion of memory
                // in a block to do the merge on blocks when
                // neighbours are freed.
            }

            break;
        }
        else
        {
            // NOTE: Mostly filled all memory (possibly includes fragmentation)
            // NOTE: Touched furthest in the past, is what is least likely necessary on the next frame!
            for(asset_memory_header *Header = Assets->LoadedAssetSentinel.Prev;
                Header != &Assets->LoadedAssetSentinel;
                Header = Header->Prev)
            {
                asset *Asset = Assets->Assets + Header->AssetIndex;
                // NOTE: Not in the middle of being process of the background task
                if(Asset->State >= AssetState_Loaded)
                {
                    Assert(Asset->State == AssetState_Loaded);

                    RemoveAssetHeaderFromList(Header);

                    if(Asset->Header->AssetType == AssetType_Bitmap)
                    {
                        texture_op Op = {};
                        Op.IsAllocate = false;
                        Op.Deallocate.Handle = Asset->Header->Bitmap.TextureHandle;
                        AddOp(Assets->TextureOpQueue, &Op);
                    }

                    // NOTE: Only block that could be big enough for
                    // the one to put an asset there is the one that's
                    // operated on now (only one that could have expanded)!
                    Block = (asset_memory_block *)Asset->Header - 1;
                    Block->Flags &= ~AssetMemory_Used;

                    if(MergeIfPossible(Assets, Block->Prev, Block))
                    {
                        Block = Block->Prev;
                    }

                    MergeIfPossible(Assets, Block, Block->Next);

                    Asset->State = AssetState_Unloaded;
                    Asset->Header = 0;
                    break;
                }
            }
        }
    }

    if(Result)
    {
        Result->AssetType = AssetType;
        Result->AssetIndex = AssetIndex;
        Result->TotalSize = Size;
        InsertAssetHeaderAtFront(Assets, Result);
    }

    EndAssetLock(Assets);

    return(Result);
}

struct asset_memory_size
{
    u32 Total;
    u32 Data;
    u32 Section;
};

internal void
LoadBitmap(game_assets *Assets, bitmap_id ID, b32 Immediate)
{
    TIMED_FUNCTION();

    asset *Asset = Assets->Assets + ID.Value;
    if(ID.Value)
    {
        if(AtomicCompareExchangeU32((u32 *)&Asset->State, AssetState_Queued, AssetState_Unloaded) ==
           AssetState_Unloaded)
        {
            task_with_memory *Task = 0;

            if(!Immediate)
            {
                Task = BeginTaskWithMemory(Assets->TranState, false);
            }

            if(Immediate || Task)
            {
                hha_bitmap *Info = &Asset->HHA.Bitmap;

                asset_memory_size Size = {};
                Size.Section = 4*Info->Dim.Width;
                Size.Data = Info->Dim.Height*Size.Section;
                Size.Total = Size.Data + sizeof(asset_memory_header);

                Asset->Header = AcquireAssetMemory(Assets, Size.Total, ID.Value, AssetType_Bitmap);

                loaded_bitmap *Bitmap = &Asset->Header->Bitmap;
                Bitmap->AlignPercentage = Info->AlignPercentage;
                Bitmap->WidthOverHeight = (f32)Info->Dim.x / (f32)Info->Dim.y;
                Bitmap->Dim = Info->Dim;
                Bitmap->Pitch = Size.Section;
                Bitmap->TextureHandle = 0;
                Bitmap->Memory = (Asset->Header + 1);

                load_asset_work Work;
                Work.Task = Task;
                Work.Asset = Assets->Assets + ID.Value;
                Work.Handle = GetFileHandleFor(Assets, Asset->FileIndex);
                Work.Offset = Asset->HHA.DataOffset;
                Work.Size = Size.Data;
                Work.Destination = Bitmap->Memory;
                Work.FinaliseOperation = FinaliseAsset_Bitmap;
                Work.FinalState = AssetState_Loaded;
                Work.TextureOpQueue = Assets->TextureOpQueue;
                if(Task)
                {
                    load_asset_work *TaskWork = PushStruct(&Task->Arena, load_asset_work, NoClear());
                    *TaskWork = Work;
                    Platform.AddEntry(Assets->TranState->LowPriorityQueue, LoadAssetWork, TaskWork);
                }
                else
                {
                    LoadAssetWorkDirectly(&Work);
                }
            }
            else
            {
                Asset->State = AssetState_Unloaded;
            }
        }
        else if(Immediate)
        {
            // TODO: A more cohorent story for when two force-loads
            // people hit at the same time?
            asset_state volatile *State = (asset_state volatile *)&Asset->State;
            while(*State == AssetState_Queued) {}
        }
    }
}

internal void
LoadSound(game_assets *Assets, sound_id ID)
{
    TIMED_FUNCTION();

    asset *Asset = Assets->Assets + ID.Value;
    if(ID.Value &&
       (AtomicCompareExchangeU32((u32 *)&Asset->State, AssetState_Queued, AssetState_Unloaded) ==
        AssetState_Unloaded))
    {
        task_with_memory *Task = BeginTaskWithMemory(Assets->TranState, false);
        if(Task)
        {
            hha_sound *Info = &Asset->HHA.Sound;

            asset_memory_size Size = {};
            Size.Section = Info->SampleCount*sizeof(s16);
            Size.Data = Info->ChannelCount*Size.Section;
            Size.Total = Size.Data + sizeof(asset_memory_header);

            Asset->Header = (asset_memory_header *)AcquireAssetMemory(Assets, Size.Total, ID.Value, AssetType_Sound);
            loaded_sound *Sound = &Asset->Header->Sound;

            Sound->SampleCount = Info->SampleCount;
            Sound->ChannelCount = Info->ChannelCount;
            u32 ChannelSize = Size.Section;

            void *Memory = (Asset->Header + 1);
            s16 *SoundAt = (s16 *)Memory;
            forN(u32, ChannelIndex, Sound->ChannelCount)
            {
                Sound->Samples[ChannelIndex] = SoundAt;
                SoundAt += ChannelSize;
            }

            load_asset_work *Work = PushStruct(&Task->Arena, load_asset_work);
            Work->Task = Task;
            Work->Asset = Assets->Assets + ID.Value;
            Work->Handle = GetFileHandleFor(Assets, Asset->FileIndex);
            Work->Offset = Asset->HHA.DataOffset;
            Work->Size = Size.Data;
            Work->Destination = Memory;
            Work->FinaliseOperation = FinaliseAsset_None;
            Work->FinalState = (AssetState_Loaded);

            Platform.AddEntry(Assets->TranState->LowPriorityQueue, LoadAssetWork, Work);
        }
        else
        {
            Assets->Assets[ID.Value].State = AssetState_Unloaded;
        }
    }
}

internal void
LoadFont(game_assets *Assets, font_id ID, b32 Immediate)
{
    TIMED_FUNCTION();

    // TODO: Merge this all this boilerplate! Same between loadbitmap, loadsound, loadfont
    asset *Asset = Assets->Assets + ID.Value;
    if(ID.Value)
    {
        if(AtomicCompareExchangeU32((u32 *)&Asset->State, AssetState_Queued, AssetState_Unloaded) ==
           AssetState_Unloaded)
        {
            task_with_memory *Task = 0;

            if(!Immediate)
            {
                Task = BeginTaskWithMemory(Assets->TranState, false);
            }

            if(Immediate || Task)
            {
                //asset *Asset = Assets->Assets + ID.Value;
                hha_font *Info = &Asset->HHA.Font;

                // NOTE: Twice because 2D lookup
                u32 HorizontalAdvanceSize = sizeof(f32)*Info->GlyphCount*Info->GlyphCount;
                u32 GlyphsSize = Info->GlyphCount*sizeof(hha_font_glyph);
                u32 UnicodeMapSize = sizeof(u16)*Info->OnePastHighestCodePoint;
                u32 SizeData = GlyphsSize + HorizontalAdvanceSize;
                u32 SizeTotal = SizeData + sizeof(asset_memory_header) + UnicodeMapSize;

                Asset->Header = AcquireAssetMemory(Assets, SizeTotal, ID.Value, AssetType_Font);

                loaded_font *Font = &Asset->Header->Font;
                Font->BitmapIDOffset = GetFile(Assets, Asset->FileIndex)->FontBitmapIDOffset;
                Font->Glyphs = (hha_font_glyph *)(Asset->Header + 1);
                Font->HorizontalAdvance = (f32 *)((u8 *)Font->Glyphs + GlyphsSize);
                Font->UnicodeMap = (u16 *)((u8 *)Font->HorizontalAdvance + HorizontalAdvanceSize);

                ZeroSize(UnicodeMapSize, Font->UnicodeMap);

                load_asset_work Work;
                Work.Task = Task;
                Work.Asset = Assets->Assets + ID.Value;
                Work.Handle = GetFileHandleFor(Assets, Asset->FileIndex);
                Work.Offset = Asset->HHA.DataOffset;
                Work.Size = SizeData;
                Work.Destination = Font->Glyphs;
                Work.FinaliseOperation = FinaliseAsset_Font;
                Work.FinalState = AssetState_Loaded;
                if(Task)
                {
                    load_asset_work *TaskWork = PushStruct(&Task->Arena, load_asset_work, NoClear());
                    *TaskWork = Work;
                    Platform.AddEntry(Assets->TranState->LowPriorityQueue, LoadAssetWork, TaskWork);
                }
                else
                {
                    LoadAssetWorkDirectly(&Work);
                }
            }
            else
            {
                Asset->State = AssetState_Unloaded;
            }
        }
        else if(Immediate)
        {
            // TODO: A more cohorent story for when two force-loads
            // people hit at the same time?
            asset_state volatile *State = (asset_state volatile *)&Asset->State;
            while(*State == AssetState_Queued) {}
        }
    }
}

//
//
//

internal u32
GetBestMatchAssetFrom(game_assets *Assets, asset_type_id TypeID, asset_vector *MatchVector)
{
    TIMED_FUNCTION();

    u32 Result = 0;

    f32 BestDiff = F32Max;
    asset_type *Type = Assets->AssetTypes + TypeID;
    for(u32 AssetIndex = Type->FirstAssetIndex;
        AssetIndex < Type->OnePastLastAssetIndex;
        ++AssetIndex)
    {
        asset *Asset = Assets->Assets + AssetIndex;

        f32 TotalWeightedDiff = 0.0f;
        for(u32 TagIndex = Asset->HHA.FirstTagIndex;
            TagIndex < Asset->HHA.OnePastLastTagIndex;
            ++TagIndex)
        {
            hha_tag *Tag = Assets->Tags + TagIndex;

            f32 A = MatchVector->E[Tag->ID];
            f32 B = Tag->Value;
            f32 D0 = Abs(A - B);
            f32 D1 = Abs((A - Assets->TagRange[Tag->ID]*SignOf(A)) - B);
            f32 Difference = Min(D0, D1);

            TotalWeightedDiff += Difference;
        }

        if(BestDiff > TotalWeightedDiff)
        {
            BestDiff = TotalWeightedDiff;
            Result = AssetIndex;
        }
    }

    return(Result);
}

internal u32
GetRandomAssetFrom(game_assets *Assets, asset_type_id TypeID, random_series *Series)
{
    TIMED_FUNCTION();

    u32 Result = 0;

    asset_type *Type = Assets->AssetTypes + TypeID;
    if(Type->FirstAssetIndex != Type->OnePastLastAssetIndex)
    {
        u32 Count = (Type->OnePastLastAssetIndex - Type->FirstAssetIndex);
        u32 Choice = RandomBounds(Series, Count);
        Result = Type->FirstAssetIndex + Choice;
    }

    return(Result);
}

internal u32
GetFirstAssetFrom(game_assets *Assets, asset_type_id TypeID)
{
    TIMED_FUNCTION();

    u32 Result = 0;

    asset_type *Type = Assets->AssetTypes + TypeID;
    if(Type->FirstAssetIndex != Type->OnePastLastAssetIndex)
    {
        Result = Type->FirstAssetIndex;
    }

    return(Result);
}

// NOTE: This one actually gets used!
// NOTE: These are really for type-checking, nothing else!
internal bitmap_id
GetBestMatchBitmapFrom(game_assets *Assets, asset_type_id TypeID, asset_vector *MatchVector)
{
    bitmap_id Result = {GetBestMatchAssetFrom(Assets, TypeID, MatchVector)};
    return(Result);
}

internal bitmap_id
GetFirstBitmapFrom(game_assets *Assets, asset_type_id TypeID)
{
    bitmap_id Result = {GetFirstAssetFrom(Assets, TypeID)};
    return(Result);
}

internal bitmap_id
GetRandomBitmapFrom(game_assets *Assets, asset_type_id TypeID, random_series *Series)
{
    bitmap_id Result = {GetRandomAssetFrom(Assets, TypeID, Series)};
    return(Result);
}

internal sound_id
GetBestMatchSoundFrom(game_assets *Assets, asset_type_id TypeID, asset_vector *MatchVector)
{
    sound_id Result = {GetBestMatchAssetFrom(Assets, TypeID, MatchVector)};
    return(Result);
}

internal font_id
GetBestMatchFontFrom(game_assets *Assets, asset_type_id TypeID,
                     asset_vector *MatchVector)
{
    font_id Result = {GetBestMatchAssetFrom(Assets, TypeID, MatchVector)};
    return(Result);
}

internal sound_id
GetFirstSoundFrom(game_assets *Assets, asset_type_id TypeID)
{
    sound_id Result = {GetFirstAssetFrom(Assets, TypeID)};
    return(Result);
}

internal sound_id
GetRandomSoundFrom(game_assets *Assets, asset_type_id TypeID, random_series *Series)
{
    sound_id Result = {GetRandomAssetFrom(Assets, TypeID, Series)};
    return(Result);
}

internal game_assets *
AllocateGameAssets(memory_index Size, tran_state *TranState,
                   platform_texture_op_queue *TextureOpQueue)
{
    TIMED_FUNCTION();

    game_assets *Assets = BootstrapPushStruct(game_assets, NonRestoredMemory, NonRestoredArena());
    memory_arena *Arena = &Assets->NonRestoredMemory;

    Assets->TranState = TranState;
    Assets->TextureOpQueue = TextureOpQueue;

    Assets->MemorySentinel.Flags = 0;
    Assets->MemorySentinel.Size = 0;
    Assets->MemorySentinel.Prev = &Assets->MemorySentinel;
    Assets->MemorySentinel.Next = &Assets->MemorySentinel;

    // NOTE: Avoid asset store being cleared out for no reason
    InsertBlock(&Assets->MemorySentinel, Size, PushSize(Arena, Size, NoClear()));

    // NOTE: Dummy init list value, benefit: gets you out of constantly checking for null
    Assets->LoadedAssetSentinel.Next =
        Assets->LoadedAssetSentinel.Prev =
        &Assets->LoadedAssetSentinel;

    forN(u32, TagType, Tag_Count)
    {
        Assets->TagRange[TagType] = 100000.0f;
    }
    Assets->TagRange[Tag_FacingDirection] = Tau32;

    Assets->TagCount = 1;
    Assets->AssetCount = 1;

    {
        platform_file_group FileGroup = Platform.GetAllFilesOfTypeBegin(PlatformFileType_AssetFile);
        Assets->FileCount = FileGroup.FileCount;
        Assets->Files = PushArray(Arena, asset_file, Assets->FileCount);
        forN(u32, FileIndex, Assets->FileCount)
        {
            asset_file *File = Assets->Files + FileIndex;

            File->FontBitmapIDOffset = 0;
            File->TagBase = Assets->TagCount;

            File->Header = {};
            File->Handle = Platform.OpenNextFile(&FileGroup);
            Platform.ReadDataFromFile(&File->Handle, 0, sizeof(File->Header), &File->Header);

            u32 AssetTypeArraySize = File->Header.AssetTypeCount*sizeof(hha_asset_type);
            File->AssetTypeArray = (hha_asset_type *)PushSize(Arena, AssetTypeArraySize);
            Platform.ReadDataFromFile(&File->Handle, File->Header.AssetTypes,
                                      AssetTypeArraySize, File->AssetTypeArray);

            // NOTE: All we care about is getting back a header, we don't
            // care when that happens; if we cannot open the file, we
            // can't open the file.
            if(File->Header.MagicValue != HHA_MAGIC_VALUE)
            {
                Platform.FileError(&File->Handle, "HHA file has an invalid magic value.");
            }

            if(File->Header.Version > HHA_VERSION)
            {
                Platform.FileError(&File->Handle, "HHA file is of a later version.");
            }

            if(PlatformNoFileErrors(&File->Handle))
            {
                // NOTE: The first asset and tag slot in every HHA is
                // a null asset (reserved), it is not counted as
                // something that requires space!
                Assets->TagCount += (File->Header.TagCount - 1);
                Assets->AssetCount += (File->Header.AssetCount - 1);
            }
            else
            {
                // TODO: Eventually, have some way of notifying users of bogus files?
                InvalidCodePath;
            }
        }
        Platform.GetAllFilesOfTypeEnd(&FileGroup);
    }

    // NOTE: Allocate all metadata space
    Assets->Assets = PushArray(Arena, asset, Assets->AssetCount);
    Assets->Tags = PushArray(Arena, hha_tag, Assets->TagCount);

    // NOTE: Reserve one null tag at the beginning!
    Assets->Tags[0] = {};

    // NOTE: Load tags
    forN(u32, FileIndex, Assets->FileCount)
    {
        asset_file *File = Assets->Files + FileIndex;
        if(PlatformNoFileErrors(&File->Handle))
        {
            // NOTE: Skip the first tag, since it is null!
            u32 TagArraySize = sizeof(hha_tag)*(File->Header.TagCount - 1);
            Platform.ReadDataFromFile(&File->Handle, File->Header.Tags + sizeof(hha_tag),
                                     TagArraySize, Assets->Tags + File->TagBase);
            // NOTE: Tags don't really reference anything that needs
            // to be moved really! It is flat-loaded in this case.
        }
    }
 
    // NOTE: Reserve one null asset at the beginning!
    u32 AssetCount = 0;
    *(Assets->Assets + AssetCount) = {};
    ++AssetCount;
 
    // COULDDO: Exercise - how would you do this in a way that scaled
    // gracefully to hundreds of asset pack files? (or more!).
    forN(u32, DestTypeID, Asset_Count)
    {
        asset_type *DestType = Assets->AssetTypes + DestTypeID;
        DestType->FirstAssetIndex = AssetCount;

        forN(u32, FileIndex, Assets->FileCount)
        {
            asset_file *File = Assets->Files + FileIndex;
            if(PlatformNoFileErrors(&File->Handle))
            {
                forN(u32, SourceIndex, File->Header.AssetTypeCount)
                {
                    hha_asset_type *SourceType = File->AssetTypeArray + SourceIndex;

                    if(SourceType->TypeID == DestTypeID)
                    {
                        if(SourceType->TypeID == Asset_FontGlyph)
                        {
                            File->FontBitmapIDOffset = AssetCount - SourceType->FirstAssetIndex;
                        }

                        u32 AssetCountForType = (SourceType->OnePastLastAssetIndex -
                                                 SourceType->FirstAssetIndex);

                        temporary_memory TempMem = BeginTemporaryMemory(&TranState->TranArena);
                        hha_asset *HHAAssetArray = PushArray(&TranState->TranArena,
                                                             hha_asset, AssetCountForType);
                        Platform.ReadDataFromFile(&File->Handle,
                                                  File->Header.Assets +
                                                  SourceType->FirstAssetIndex*sizeof(hha_asset),
                                                  AssetCountForType*sizeof(hha_asset),
                                                  HHAAssetArray);
                        // NOTE: Absolute index
                        forN(u32, AssetIndex, AssetCountForType)
                        {
                            hha_asset *HHAAsset = HHAAssetArray + AssetIndex;

                            Assert(AssetCount < Assets->AssetCount);
                            asset *Asset = Assets->Assets + AssetCount++;

                            Asset->FileIndex = FileIndex;
                            Asset->HHA = *HHAAsset;
                            if(Asset->HHA.FirstTagIndex == 0)
                            {
                                Asset->HHA.FirstTagIndex = Asset->HHA.OnePastLastTagIndex = 0;
                            }
                            else
                            {
                                Asset->HHA.FirstTagIndex += (File->TagBase - 1);
                                Asset->HHA.OnePastLastTagIndex += (File->TagBase - 1);
                            }
                        }

                        EndTemporaryMemory(TempMem);
                    }
                }
            }
        }

        DestType->OnePastLastAssetIndex = AssetCount;
    }

    Assert(AssetCount == Assets->AssetCount);

    return(Assets);
}

//
//
//

internal u32
GetGlyphFromCodePoint(hha_font *Info, loaded_font *Font, u32 CodePoint)
{
    u32 Result = 0;
    if(CodePoint < Info->OnePastHighestCodePoint)
    {
        Result = Font->UnicodeMap[CodePoint];
        Assert(Result < Info->GlyphCount);
    }

    return(Result);
}

internal f32
GetHorizontalAdvanceForPair(hha_font *Info, loaded_font *Font, u32 DesiredPrevCodePoint, u32 DesiredCodePoint)
{
    u32 PrevGlyph = GetGlyphFromCodePoint(Info, Font, DesiredPrevCodePoint);
    u32 Glyph = GetGlyphFromCodePoint(Info, Font, DesiredCodePoint);

    // STUDY: 2D array indexing, prev and codepoint
    f32 Result = Font->HorizontalAdvance[PrevGlyph*Info->GlyphCount + Glyph];

    return(Result);
}

internal bitmap_id
GetBitmapForGlyph(game_assets *Assets, hha_font *Info, loaded_font *Font, u32 DesiredCodePoint)
{
    u32 Glyph = GetGlyphFromCodePoint(Info, Font, DesiredCodePoint);
    bitmap_id Result = Font->Glyphs[Glyph].BitmapID;
    Result.Value += Font->BitmapIDOffset;

    return(Result);
}

internal f32
GetLineAdvanceFor(hha_font *Info)
{
    f32 Result = Info->AscenderHeight + Info->DescenderHeight + Info->ExternalLeading;

    return(Result);
}

internal f32
GetStartingBaselineY(hha_font *Info)
{
    f32 Result = Info->AscenderHeight;

    return(Result);
}
