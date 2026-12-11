/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Casey Muratori $
   $Notice: (C) Copyright 2014 by Molly Rocket, Inc. All Rights Reserved. $
   ======================================================================== */

/* TODO:

   This is extremely rudimentary compression code that does the bare
   minimum to work. To make the compression better, you could:

   1) Figure out an efficient way to expand the LZ encode to support >
   256 size lookback and/or runs.

   2) Add an entropy backend like Huffman, Arthmetic or ANS family.

   3) Add a hash lookup or other acceleration structure to the LZ
   encoder so it isn't unusably slow.

   4) Add better heuristics to LZ compressor to get to the optimal
   parse.

   5) Add preconditioners to test whether something better can be done
   for bitmaps (differencing, deinterleaving by 4 etc.).

   6) Add the concept of switchable compression mid-stream to allow
   different blocks to be encoded with different methods.

   STUDY: Even after you know what you're doing with compression
   there's lots of fiddling - getting to a theoretical level and
   getting to the mechanics of how things are encoded. Working out the
   details to fits the problems as well as possible is optimising
   render code and measurement.
*/

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <memory.h>
#include <stdint.h>

typedef size_t umm;
typedef char unsigned u8;
typedef int unsigned u32;
typedef int32_t b32x;
typedef double r64;

#define internal static

enum stat_type
{
    Stat_Literal,
    Stat_Repeat,
    Stat_Copy,

    Stat_Count,
};
// STUDY: Reflection would go here, little more robust than an array,
// so you don't get the wrong printouts if you rearrange values. This
// is a really smart way to printout!
internal char *GetStatName(stat_type Type)
{
#define StringCase(a) case a: {return ((char *)(#a + 5));}
    switch(Type)
    {
        StringCase(Stat_Literal);
        StringCase(Stat_Repeat);
        StringCase(Stat_Copy);
    }

    return("unknown");
}

struct stat
{
    umm Count;
    umm Total;
};

struct stat_group
{
    umm CompressedBytes;
    umm UncompressedBytes;
    stat Stats[Stat_Count];
};

internal r64
Percent(umm Num, umm Den)
{
    r64 Result = 0.0f;

    if(Den != 0)
    {
        Result = (r64)Num / (r64)Den;
    }

    return(100.0*Result);
}

internal void
PrintStats(stat_group *Stats)
{
    if(Stats->UncompressedBytes > 0)
    {
        fprintf(stdout, "Compression: %.0f -> %.0f (%.02f%%)\n",
                (r64)Stats->UncompressedBytes,
                (r64)Stats->CompressedBytes,
                Percent(Stats->CompressedBytes, Stats->UncompressedBytes));

        forN(u32, StatIndex, Stat_Count)
        {
            stat *Stat = Stats->Stats + StatIndex;
            if(Stat->Count)
            {
                fprintf(stdout, "%s: %.0f %.0f\n",
                        GetStatName((stat_type)StatIndex),
                        (r64)Stat->Count, (r64)Stat->Total);
            }
        }
    }
}

internal void
Increment(stat_group *Stats, stat_type Type, umm Value)
{
    ++Stats->Stats[Type].Count;
    Stats->Stats[Type].Total += Value;
}

#define COMPRESS_HANDLER(name) umm name(stat_group *Stats, umm InSize, u8 *InBase, umm MaxOutSize, u8 *OutBase)
#define DECOMPRESS_HANDLER(name) void name(umm InSize, u8 *InBase, umm OutSize, u8 *OutBase)

typedef COMPRESS_HANDLER(compress_handler);
typedef DECOMPRESS_HANDLER(decompress_handler);

struct compressor
{
    char *Name;
    compress_handler *Compress;
    decompress_handler *Decompress;
};

struct file_contents
{
    umm Size;
    u8 *Contents;
};
internal file_contents
ReadEntireFileIntoMemory(char *Filename)
{
    file_contents Result = {};
    
    FILE *File = fopen(Filename, "rb"); // STUDY: "r" = read in ASCII, "rb" read in binary; other will do weird translation of the data
    if(File)
    {
        fseek(File, 0, SEEK_END);
        // TODO: 64-bit safe file size in CRT?
        Result.Size = ftell(File);
        fseek(File, 0, SEEK_SET);

        Result.Contents = (u8 *)malloc(Result.Size);
        fread(Result.Contents, Result.Size, 1, File);
        
        fclose(File);
    }
    else
    {
        fprintf(stderr, "Unable to read file %s\n", Filename);
    }

    return(Result);
}

internal umm 
GetMaxCompressedOutSize(umm InSize)
{
    // NOTE: When you write your own compressor, they have
    // some kind of idea/estimate of how far they would
    // inflate to. How big it might become when processing
    // TODO: Estimate the equation for our compressor
    umm OutSize = 256 + 8*InSize;
    return(OutSize);
}

internal void
Copy(umm Size, u8 *Source, u8 *Dest)
{
    while(Size--)
    {
        *Dest++ = *Source++;
    }
}

// STUDY: CASEY grew up with this kind of compressor - just doing token
// then count inflates the size. Or could do it one bit that says if
// literal or regular but can only do 127 bits (divide number in half)
// but can say for each one which kind it is (literals or runs).
COMPRESS_HANDLER(RLECompress)
{
    u8 *Out = OutBase;

#define MAX_LITERAL_COUNT 255
#define MAX_RUN_COUNT 255
    u8 Literals[MAX_LITERAL_COUNT];
    int LiteralCount = 0;

    u8 *In = InBase;
    u8 *InEnd = In + InSize;
    while(In <= InEnd)
    {
        u8 StartValue = (In == InEnd) ? 0 : In[0];
        umm Run = 0; // NOTE: First time will be equal
        while((Run < (umm)(InEnd - In)) &&
              (Run < MAX_RUN_COUNT) &&
              (In[Run] == StartValue)) // NOTE: Still seeing the same value previously
        {
            ++Run;
        }

        // TODO: Perhaps a run > 4 might be more worth it?
        // STUDY: ((In + 1) == InEnd) to flush the buffer
        if((In == InEnd) || (Run > 1) || (LiteralCount == MAX_LITERAL_COUNT))
        {
            Increment(Stats, Stat_Literal, LiteralCount);
            Increment(Stats, Stat_Repeat, Run);

            // NOTE: Output a literal/run pair
            u8 LiteralCount8 = (u8)LiteralCount;
            assert(LiteralCount8 == LiteralCount); // NOTE: Guarantee it can fit in the space
            *Out++ = LiteralCount8;

            forN(u32, LiteralIndex, LiteralCount)
            {
                *Out++ = Literals[LiteralIndex];
            }
            LiteralCount = 0;

            u8 Run8 = (u8)Run;
            assert(Run8 == Run); // NOTE: Guarantee it can fit in the space
            *Out++ = Run8;

            *Out++ = StartValue;

            In += Run;

            if(In == InEnd)
            {
                break;
            }
        }
        else
        {
            // NOTE: Encode buffer literals
            Literals[LiteralCount++] = StartValue;

            ++In;
        }
    }
    assert(In == InEnd);
    assert(LiteralCount == 0);

#undef MAX_LITERAL_COUNT
#undef MAX_RUN_COUNT

    umm OutSize = Out - OutBase;
    assert(OutSize <= MaxOutSize);

    return(OutSize);
}

// STUDY: Rep = Replication
DECOMPRESS_HANDLER(RLEDecompress)
{
    u8 *Out = OutBase;
    u8 *In = InBase;
    u8 *InEnd = In + InSize;
    while(In < InEnd)
    {
        // NOTE: Read how many to copy - copy that many
        int LiteralCount = *In++;
        while(LiteralCount--)
        {
            *Out++ = *In++;
        }

        // STUDY: Could add the rep count of 0 (or a reserved
        // character), then literals must come after it, repvalue
        // would be how many they're. Whereas non-zero repcount would
        // be a copy. But not obvious like LZ.
        // NOTE: Read how many to replicate; if we haven't hit the end
        // of the data, keep going!
        int RepCount = *In++;
        u8 RepValue = *In++;
        while(RepCount--)
        {
            *Out++ = RepValue;
        }
    }
    assert(In == InEnd);
}

COMPRESS_HANDLER(LZCompress)
{
    u8 *Out = OutBase;
    u8 *In = InBase;

#define MAX_LOOKBACK_COUNT 255
#define MAX_LITERAL_COUNT 255
#define MAX_RUN_COUNT 255
    u8 Literals[MAX_LITERAL_COUNT];
    int LiteralCount = 0;

    u8 *InEnd = In + InSize;
    while(In <= InEnd)
    {
        umm MaxLookback = In - InBase;
        if(MaxLookback > MAX_LOOKBACK_COUNT)
        {
            MaxLookback = MAX_LOOKBACK_COUNT;
        }

        // NOTE: When looking for a match, we can only go far back as
        // we could've encoded. As we looking for pattern matches for
        // any run, we can't look for them longer as we can encode. < 255
        umm BestRun = 0;
        umm BestDistance = 0;
        for(u8 *WindowStart = In - MaxLookback;
            WindowStart < In;
            ++WindowStart)
        {
            umm WindowSize = InEnd - WindowStart;
            if(WindowSize > MAX_RUN_COUNT) // NOTE: Normally it will be longer
            {
                WindowSize = MAX_RUN_COUNT;
            }

            u8 *WindowEnd = WindowStart + WindowSize;
            u8 *TestIn = In;
            u8 *WindowIn = WindowStart;
            umm TestRun = 0;
            while((WindowIn < WindowEnd) && (*TestIn++ == *WindowIn++)) // NOTE: Cap end and keep track how many matches
            {
                ++TestRun;
            }

            if(BestRun < TestRun)
            {
                BestRun = TestRun;
                BestDistance = In - WindowStart;
            }
        }

        b32x OutputRun = false;
        if(LiteralCount)
        {
            OutputRun = (BestRun > 4);
        }
        else
        {
            OutputRun = (BestRun > 2);
        }

        if((In == InEnd) || OutputRun || (LiteralCount == MAX_LITERAL_COUNT))
        {
            // NOTE: Flush
            u8 LiteralCount8 = (u8)LiteralCount;
            assert(LiteralCount8 == LiteralCount); // NOTE: Guarantee it can fit in the space
            if(LiteralCount8) // NOTE: If we don't have any literals to encode, we don't have to compared to RLE
            {
                Increment(Stats, Stat_Literal, LiteralCount);

                *Out++ = LiteralCount8;
                *Out++ = 0;

                forN(u32, LiteralIndex, LiteralCount)
                {
                    *Out++ = Literals[LiteralIndex];
                }
                LiteralCount = 0;
            }

            if(OutputRun) // NOTE: Only need to flush literal buffer
            {
                Increment(Stats, (BestDistance >= BestRun) ? Stat_Copy : Stat_Repeat, BestRun);

                u8 Run8 = (u8)BestRun;
                assert(Run8 == BestRun); // NOTE: Guarantee it can fit in the space
                *Out++ = Run8;

                u8 Distance8 = (u8)BestDistance;
                assert(Distance8 == BestDistance);
                *Out++ = Distance8; // NOTE: Lookback at the prev symbol and replicate that (for run-size)

                In += BestRun;
            }

            if(In == InEnd)
            {
                break;
            }
        }
        else
        {
            // NOTE: Encode buffer literals
            Literals[LiteralCount++] = *In++;
        }
    }
    assert(In == InEnd);

#undef MAX_LOOKBACK_COUNT
#undef MAX_LITERAL_COUNT
#undef MAX_RUN_COUNT

    umm OutSize = Out - OutBase;
    assert(OutSize <= MaxOutSize);

    return(OutSize);
}

DECOMPRESS_HANDLER(LZDecompress)
{
    u8 *Out = OutBase;
    u8 *In = InBase;
    u8 *InEnd = In + InSize;
    while(In < InEnd)
    {
        // NOTE: Read how many to copy - copy that many
        int Count = *In++;
        u8 CopyDistance = *In++;

        u8 *Source = (Out - CopyDistance);
        if(CopyDistance == 0)
        {
            Source = In;
            In += Count;
        }

        // STUDY: Read how many to replicate; If you have a large
        // copycount than the copy distance, you will replicate. And
        // allows (without special params) to replicate values longer
        // than one symbol e.g. go back 4, copy 8 values in the buffer
        while(Count--)
        {
            *Out++ = *Source++;
        }
    }
    assert(In == InEnd);
}

// NOTE: Doing in this way to have these options selectable!
compressor Compressors[] =
{
    {"rle", RLECompress, RLEDecompress},
    {"lz", LZCompress, LZDecompress},
};

// STUDY: In = input, Out = output
// STUDY: We always have to encode some number of literals and some
// number of replications. A better compressor might use bit-coded
// e.g. using one bit in the value to say if it's a run or copy!
int
main(int ArgCount, char **Args)
{
    if(ArgCount == 5)
    {
        umm FinalOutSize = 0;
        u8 *FinalOutBuffer = 0;

        char *CodecName = Args[1];
        char *Command = Args[2];
        char *InFilename = Args[3];
        char *OutFilename = Args[4];

        stat_group Stats = {};

        compressor *Compressor = 0;
        foreach(u32, CompressorIndex, Compressors)
        {
            compressor *TestCompressor = Compressors + CompressorIndex;
            if(strcmp(CodecName, TestCompressor->Name) == 0)
            {
                Compressor = TestCompressor;
                break;
            }
        }

        if(Compressor)
        {
            // TODO: Could have a command that combines both commands
            file_contents InFile = ReadEntireFileIntoMemory(InFilename);
            if(strcmp(Command, "compress") == 0)
            {
                umm OutBufferSize = GetMaxCompressedOutSize(InFile.Size);
                u8 *OutBuffer = (u8 *)malloc(OutBufferSize + 4);
                umm CompressedSize = Compressor->Compress(&Stats, InFile.Size, InFile.Contents, OutBufferSize, OutBuffer + 4);
                *(u32 *)OutBuffer = (u32)InFile.Size;

                // STUDY: OutBuffer is for the max + header. But when we
                // actually compress, we likely wouldn't use the max. So
                // add back in the header size.
                FinalOutSize = CompressedSize + 4;
                FinalOutBuffer = OutBuffer;

                Stats.UncompressedBytes = InFile.Size;
                Stats.CompressedBytes = CompressedSize;
            }
            else if(strcmp(Command, "decompress") == 0)
            {
                if(InFile.Size >= 4)
                {
                    // STUDY: Decompressor usually tells how big things should
                    // be, but we're changing that to the property of the
                    // outer layer. "GetDecompressedOutSize(InFile.Size, InFile.Contents);"
                    umm OutBufferSize = *(u32 *)InFile.Contents;
                    u8 *OutBuffer = (u8 *)malloc(OutBufferSize);
                    Compressor->Decompress(InFile.Size - 4, InFile.Contents + 4, OutBufferSize, OutBuffer);

                    FinalOutSize = OutBufferSize; // NOTE: OutBufferSize doesn't have any adjustments unlike for compression!
                    FinalOutBuffer = OutBuffer;
                }
                else
                {
                    fprintf(stderr, "Invalid input file\n");
                }
            }
            else if(strcmp(Command, "test") == 0)
            {
                umm OutBufferSize = GetMaxCompressedOutSize(InFile.Size);
                u8 *OutBuffer = (u8 *)malloc(OutBufferSize);
                u8 *TestBuffer = (u8 *)malloc(InFile.Size);
                umm CompressedSize = Compressor->Compress(&Stats, InFile.Size, InFile.Contents, OutBufferSize, OutBuffer);
                Compressor->Decompress(CompressedSize, OutBuffer, InFile.Size, TestBuffer);
                if(memcmp(InFile.Contents, TestBuffer, InFile.Size) == 0)
                {
                    fprintf(stderr, "Success!\n");
                }
                else
                {
                    fprintf(stderr, "Failure :(\n");
                }

                Stats.UncompressedBytes = InFile.Size;
                Stats.CompressedBytes = CompressedSize;
            }
            else
            {
                fprintf(stderr, "Unrecognised command %s\n", Command);
            }
        }
        else
        {
            fprintf(stderr, "Unrecognised compressor %s\n", Command);
        }

        if(FinalOutBuffer)
        {
            FILE *OutFile = fopen(OutFilename, "wb");
            if(OutFile)
            {
                fwrite(FinalOutBuffer, 1, FinalOutSize, OutFile);
            }
            else
            {
                fprintf(stderr, "Unable to output file %s\n", OutFilename);
            }
        }

        PrintStats(&Stats);
    }
    else
    {
        fprintf(stderr, "Usage: %s [algorithm] compress   [raw filename] [compressed filename]\n",
                Args[0]);
        fprintf(stderr, "       %s [algorithm] decompress [compressed filename] [raw filename]\n",
                Args[0]);
        fprintf(stderr, "       %s [algorithm] test [raw filename] [compressed filename]\n",
                Args[0]);

        foreach(u32, CompressorIndex, Compressors)
        {
            compressor *Compressor = Compressors + CompressorIndex;
            fprintf(stderr, "[algorithm] = %s\n", Compressor->Name);
        }
    }
}

