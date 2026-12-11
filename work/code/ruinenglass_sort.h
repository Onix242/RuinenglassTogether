#if !defined(RUINENGLASS_SORT_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

struct sort_entry
{
    union
    {
        f32 SortKey;
        u32 USortKey;
    };
    u32 Index;
};

internal u32
SortKeyToU32(f32 SortKey)
{
    // NOTE: Turn 32-bit floating point value into some strictly
    // ascending 32-bit uint value
    u32 KeyBits = *((u32*)&SortKey);
    u32 Mask = -(s32)(KeyBits >> 31) | 0x80000000;
    KeyBits ^= Mask;

    return(KeyBits);
}

internal void
MergeSort(u32 Count, sort_entry *First, sort_entry *Temp)
{
    if(Count == 1)
    {
        // NOTE: No work to do
    }
    else if(Count == 2)
    {
        sort_entry *EntryA = First;
        sort_entry *EntryB = First + 1;
        if(EntryA->SortKey > EntryB->SortKey)
        {
            Swap(sort_entry *, EntryA, EntryB);
        }
    }
    else
    {
        u32 Half0 = Count / 2;
        u32 Half1 = Count - Half0;

        // NOTE: Three buffers, third one is the remainder of Half1
        Assert(Half0 >= 1);
        Assert(Half1 >= 1);

        sort_entry *InHalf0 = First;
        sort_entry *InHalf1 = First + Half0;
        sort_entry *End = First + Count;

        MergeSort(Half0, InHalf0, Temp);
        MergeSort(Half1, InHalf1, Temp);

        sort_entry *ReadHalf0 = InHalf0;
        sort_entry *ReadHalf1 = InHalf1;

        sort_entry *Out = Temp;
        forN(u32, Index, Count)
        {
            if(ReadHalf0 == InHalf1)
            {
                *Out++ = *ReadHalf1++;
            }
            else if(ReadHalf1 == End)
            {
                *Out++ = *ReadHalf0++;
            }
            else if(ReadHalf0->SortKey < ReadHalf1->SortKey)
            {
                *Out++ = *ReadHalf0++;
            }
            else
            {
                *Out++ = *ReadHalf1++;
            }
        }
        Assert(Out == (Temp + Count));
        Assert(ReadHalf0 == InHalf1);
        Assert(ReadHalf1 == End);

        // TODO: Not really necessary if ping-pong
        forN(u32, Index, Count)
        {
            First[Index] = Temp[Index];
        }
    }
}

internal void
InsertionSort(sort_entry *Entries, u32 Start, u32 End)
{
    for(u32 Index = Start + 1;
        Index < End;
        ++Index)
    {
        f32 Value = Entries[Index].SortKey;
        if(Entries[Index - 1].SortKey > Value)
        {
            u32 Index2 = Index;
            do
            {
                Entries[Index2].SortKey = Entries[Index2 - 1].SortKey;
            }
            while(--Index2 > Start && Entries[Index2 - 1].SortKey > Value);
            Entries[Index2].SortKey = Value;
        }
    }
}

internal void
InsertionSortU32(sort_entry *Entries, u32 Start, u32 End)
{
    for(u32 Index = Start + 1;
        Index < End;
        ++Index)
    {
        u32 Value = Entries[Index].USortKey;
        if(Entries[Index - 1].USortKey > Value)
        {
            u32 Index2 = Index;
            do
            {
                Entries[Index2].USortKey = Entries[Index2 - 1].USortKey;
            }
            while(--Index2 > Start && Entries[Index2 - 1].USortKey > Value);
            Entries[Index2].USortKey = Value;
        }
    }
}

internal u32
GetByteN(u32 Value, u32 ByteIndex)
{
    u32 Result = ((Value >> (8*ByteIndex)) & 0xFF);
    return(Result);
}

// RESOURCE(chowie): https://fastcpp.blogspot.com/2011/03/changing-sign-of-float-values-using-sse.html
// RESOURCE(herf): https://stereopsis.com/radix.html
// RESOURCE(): https://web.archive.org/web/20190821115842/https://gist.github.com/mmozeiko/0bd42648536b164f5dc8
// RESOURCE(): https://www.toptal.com/developers/sorting-algorithms
// RESOURCE(): https://hero.handmade.network/forums/code-discussion/t/984-day_229__what_about_radix_sort
// COULDDO(chowie): If the list gets larger, transforms this into 4
// passes. 256->2048 to process 11-bits at a time. Thus you only need,
// 3 arrays, not 4. (for million+ data to sort).
// NOTE(chowie): Improves over radix at count = 4096
// STUDY: Requires a single value to sort in
internal void
RadixSort5n(u32 Count, sort_entry *Entries, sort_entry *Temp)
{
    sort_entry *Source = Entries;

    // NOTE: First pass - count how many of each key
    u32 Counts[4][256] = {};
    forN(u32, Index, Count)
    {
        u32 Key = SortKeyToU32(Source[Index].SortKey);
        Counts[0][GetByteN(Key, 0)]++;
        Counts[1][GetByteN(Key, 1)]++;
        Counts[2][GetByteN(Key, 2)]++;
        Counts[3][GetByteN(Key, 3)]++;
    }

    forN(u32, DigitIndex, 4)
    {
        u32 TotalCount = 0;
        forN(u32, Index, 256)
        {
            u32 CurrentCount = Counts[DigitIndex][Index];
            Counts[DigitIndex][Index] = TotalCount;
            TotalCount += CurrentCount;
        }
    }

    // NOTE: Second pass - place elements into the right location
    forN(u32, DigitIndex, 4)
    {
        forN(u32, Index, Count)
        {
            u32 Key = SortKeyToU32(Source[Index].SortKey);
            u32 Digit = GetByteN(Key, DigitIndex);

            Temp[Counts[DigitIndex][Digit]++] = Source[Index];
        }

        Swap(sort_entry *, Source, Temp);
    }
}

internal void
RadixSort5n(u32 Count, u32 *Entries, u32 *Temp)
{
    u32 *Source = Entries;

    // NOTE(chowie): First pass - count how many of each key
    u32 Counts[4][256] = {};
    forN(u32, Index, Count)
    {
        Counts[0][GetByteN(Source[Index], 0)]++;
        Counts[1][GetByteN(Source[Index], 1)]++;
        Counts[2][GetByteN(Source[Index], 2)]++;
        Counts[3][GetByteN(Source[Index], 3)]++;
    }

    forN(u32, DigitIndex, 4)
    {
        u32 TotalCount = 0;
        forN(u32, Index, 256)
        {
            u32 CurrentCount = Counts[DigitIndex][Index];
            Counts[DigitIndex][Index] = TotalCount;
            TotalCount += CurrentCount;
        }
    }

    // NOTE(chowie): Second pass - place elements into the right location
    forN(u32, DigitIndex, 4)
    {
        forN(u32, Index, Count)
        {
            u32 Digit = GetByteN(Source[Index], DigitIndex);

            Temp[Counts[DigitIndex][Digit]++] = Source[Index];
        }

        Swap(u32 *, Source, Temp);
    }
}

#define RUINENGLASS_SORT_H
#endif
