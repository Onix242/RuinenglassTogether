#if !defined(RUINENGLASS_STRING_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

struct buffer
{
    umm Size;
    u8 *Data;
};
typedef buffer string;
#define CONST_STRING(String) {sizeof(String) - 1, (u8 *)(String)}

//
// Char Filters
//

internal b32
IsHex(char c)
{
    b32 Result = (((c >= '0') && (c <= '9')) ||
                  ((c >= 'A') && (c <= 'F')));
    return(Result);
}

internal u32
GetHex(char c)
{
    u32 Result = 0;
    if((c >= '0') && (c <= '9'))
    {
        Result = c - '0';
    }
    else if((c >= 'A') && (c <= 'F'))
    {
        Result = 0xA + (c - 'A');
    }

    return(Result);
}

internal b32
IsSlash(u8 c)
{
    b32 Result = (c == '/' || c == '\\');
    return(Result);
}

internal b32
IsDot(u8 c)
{
    b32 Result = (c == '.');
    return(Result);
}

internal b32
IsSymIndicator(u8 c)
{
    b32 Result = (c == '$');
    return(Result);
}

internal b32
IsUpper(u8 c)
{
    b32 Result = (c >= 'A') && (c <= 'Z');
    return(Result);
}

internal void
ToLower(string String)
{
    forN(umm, At, String.Size)
    {
        if(IsUpper(String.Data[At]))
        {
            String.Data[At] ^= (1 << 5);
        }
    }
}

// RESOURCE(): https://handmade.network/forums/t/8696-implementing_ctype.h_functions_using_bit_operations.
internal b32
IsLower(char c)
{
    b32 Result = (c >= 'a') && (c <= 'z');
    return(Result);
}

internal b32
IsUpper(char c)
{
    b32 Result = (c >= 'A') && (c <= 'Z');
    return(Result);
}

internal b32
IsDigit(char c)
{
    b32 Result = (c >= '0') && (c <= '9');
    return(Result);
}

internal b32
IsAlpha(char c)
{
    b32 Result = ((c ^ 0x40) - 1) < 0x5B; // NOTE(chowie): 
    return(Result);
}

internal b32
IsAlnum(char c)
{
    b32 Result = IsDigit(c) || IsAlpha(c);
    return(Result);
}

internal s32
ToDigit(char c)
{
    s32 Result = c - '0';
    return(Result);
}

internal char
ToChar(u32 i)
{
    char Result = (char)(i + '0');
    return(Result);
}

// RESOURCE(): http://0x80.pl/notesen/2016-01-06-swar-swap-case.html
internal void
ToUpper(char c)
{
    if(IsLower(c))
    {
        c ^= (1 << 5);
    }
}

internal void
ToUpper(char *s, umm n)
{
    forN(umm, j, n)
    {
        if(IsLower(s[j]))
        {
            s[j] ^= (1 << 5);
        }
    }
}

internal void
ToLower(char s)
{
    if(IsUpper(s))
    {
        s ^= (1 << 5);
    }
}

internal void
ToLower(char *s, umm n)
{
    forN(umm, j, n)
    {
        if(IsUpper(s[j]))
        {
            s[j] ^= (1 << 5);
        }
    }
}

// RESOURCE(): http://0x80.pl/notesen/2016-12-21-swar-digits-validate.html
// COULDDO(chowie): SSE?
internal b32
IsAllDigits(char* String, umm Size)
{
    b32 Result = true;
    forN(umm, i, Size)
    {
        u8 c = (u8)(String[i] - '0');
        if(c > 9)
        {
            Result = false;
            break;
        }
    }

    return(Result);
}

//
// Cstring conversions
//

internal umm
LenZ(char *String)
{
    umm At = 0;
    if(String)
    {
        while(*String++)
        {
            ++At;
        }
    }

    return(At);
}

internal string
BundleString(char *Z, umm Size)
{
    string Result = {Size, (u8 *)Z};
    return(Result);
}

internal string
BundleString(u8 *String, umm Size)
{
    string Result = {Size, String};
    return(Result);
}

internal string
WrapZ(char *Z)
{
    string Result = {LenZ(Z), (u8 *)Z};
    return(Result);
}

//
//
//

// RESOURCE(): http://0x80.pl/notesen/2023-11-20-popcount-suggestions.html
// IMPORTANT(chowie): Alternative to Levenshtein Distance for fuzzy match!
internal void
ByteHistogram(u32 *Histogram, string String)
{
    forN(u32, i, String.Size)
    {
        u32 b = String.Data[i];
        Histogram[b]++;
    }
}

// NOTE(chowie): Byte Diff
#define ASCII_BYTE_HISTOGRAM_MAX 128
internal u32
FuzzyMatch(u32 *HistogramA, u32 *HistogramB)
{
    u32 Result = 0;
    forN(u32, i, ASCII_BYTE_HISTOGRAM_MAX)
    {
        Result += AbsDifferenceClampAboveZero(HistogramA[i], HistogramB[i]);
    }

    return(Result);
}

internal u32
ClearLeftMostSet(u32 Value)
{
    Assert(Value != 0);
    return(Value & (Value - 1));
}

// RESOURCE(): http://0x80.pl/notesen/2016-11-28-simd-strfind.html#generic-sse-avx2
// COULDDO(chowie): Threshold? 0 = "full" match, 1 = partial match (but accept as "full")
internal umm
Substring(string Source, string Needle) // NOTE(chowie): Needle can be of any size
{
    Assert((Needle.Size > 0) && (Source.Size > 0));

    __m128i First = _mm_set1_epi8(Needle.Data[0]);
    __m128i Last  = _mm_set1_epi8(Needle.Data[Needle.Size - 1]);

    for(umm i = 0;
        i < Source.Size;
        i += 16)
    {
        __m128i FirstBlock = _mm_loadu_si128((__m128i *)(Source.Data + i));
        __m128i LastBlock  = _mm_loadu_si128((__m128i *)(Source.Data + i + Needle.Size - 1));

        __m128i EqFirst = _mm_cmpeq_epi8(First, FirstBlock);
        __m128i EqLast  = _mm_cmpeq_epi8(Last, LastBlock);

        u16 Mask = (u16)_mm_movemask_epi8(_mm_and_si128(EqFirst, EqLast));

        while(Mask != 0)
        {
            bitscan_result BitPos = Ctz((u32)Mask);

            if(memcmp(Source.Data + i + (umm)BitPos.Index + 1, Needle.Data + 1, Needle.Size - 2) == 0)
            {
                return(i + (umm)BitPos.Index);
            }

            Mask = (u16)ClearLeftMostSet((u32)Mask);
        }
    }

    // TODO(chowie): Error log
    return(999999);
}

//
//
//

internal b32
StringsAreEqual(string A, string B)
{
    b32 Result = true;
    if(A.Size != B.Size)
    {
        Result = false;
    }

    forN(u32, Index, A.Size)
    {
        if(A.Data[Index] != B.Data[Index])
        {
            Result = false;
        }
    }

    return(Result);
}

// NOTE(chowie): Chop finds position, reducing its size and "doesn't chop"
internal string
ChopLastSlash(string String)
{
    string Result = String;
    if(String.Size > 0)
    {
        // NOTE(chowie): Position is one past last slash
        umm Position = String.Size;
        for(umm At = String.Size - 1;
            At >= 0;
            --At)
        {
            if(IsSlash(String.Data[At]))
            {
                Position = At;
                break;
            }
        }

        // NOTE(chowie): Chop resulting string
        Result.Size = Position;
    }

    return(Result);
}

// NOTE(chowie): Chop finds position, reducing its size and "doesn't chop"
internal string
ChopLastDot(string String)
{
    string Result = String;
    if(String.Size > 0)
    {
        // NOTE(chowie): Position is one past last slash
        umm Position = String.Size;
        for(umm At = String.Size - 1;
            At >= 0;
            --At)
        {
            if(IsDot(String.Data[At]))
            {
                Position = At;
                break;
            }
        }

        // NOTE(chowie): Chop resulting string
        Result.Size = Position;
    }

    return(Result);
}

// NOTE(chowie): SkipLastSlash should mirror ChopLastSlash
internal string
SkipLastSlash(string String)
{
    string Result = String;
    if(String.Size > 0)
    {
        // NOTE(chowie): Position is one past last slash
        umm At = String.Size - 1;
        for(;
            At >= 0;
            --At)
        {
            if(IsSlash(String.Data[At]))
            {
                break;
            }
        }

        Result.Data = String.Data + At;
        Result.Size = String.Size - At;
    }

    return(Result);
}

internal string
SkipLastDot(string String)
{
    string Result = String;
    if(String.Size > 0)
    {
        // NOTE(chowie): Position is one past last slash
        umm At = String.Size - 1;
        for(;
            At >= 0;
            --At)
        {
            if(IsDot(String.Data[At]))
            {
                break;
            }
        }

        Result.Data = String.Data + At;
        Result.Size = String.Size - At;
    }

    return(Result);
}

internal string
SkipLastSymIndicator(string String)
{
    string Result = String;
    if(String.Size > 0)
    {
        // NOTE(chowie): Position is one past last slash
        umm At = 0;
        for(;
            At < String.Size;
            At++)
        {
            if(IsSymIndicator(String.Data[At]))
            {
                break;
            }
        }

        String.Data = String.Data + At;
    }

    return(Result);
}

// NOTE(chowie): Chop finds position, reducing its size and "doesn't chop"
// TODO(chowie): This is wrong, I think SizeRemaining needs to go
internal string
Chop(string String, umm Amount)
{
    umm ClampedAmount = Min(Amount, String.Size);
    umm SizeRemaining = String.Size - ClampedAmount;

    string Result =
    {
        SizeRemaining,
        String.Data,
    };

    return(Result);
}

internal string
Skip(string String, umm Amount)
{
    umm ClampedAmount = Min(Amount, String.Size);
    umm SizeRemaining = String.Size - ClampedAmount;

    string Result =
    {
        SizeRemaining,
        String.Data + ClampedAmount,
    };

    return(Result);
}

// STUDY(chowie): Opl = one past last
internal string
SubstrOpl(string String, umm First, umm Opl)
{
    umm ClampedOpl = Min(Opl, String.Size);
    umm ClampedFirst = Min(First, ClampedOpl);

    string Result =
    {
        ClampedOpl - ClampedFirst,
        String.Data + ClampedFirst,
    };

    return(Result);
}

internal string
SubstrSize(string String, umm First, umm Size)
{
    string Result = SubstrOpl(String, First, First + Size);
    return(Result);
}

internal string
Range(u8 *First, u8 *Opl)
{
    string Result =
    {
        (umm)(Opl - First),
        First,
    };

    return(Result);
}

internal string
Prefix(string String, umm Size)
{
    string Result =
    {
        Min(Size, String.Size),
        String.Data,
    };

    return(Result);
}

internal string
Postfix(string String, umm Size)
{
    umm ClampedSize = Min(Size, String.Size);
    umm SkipTo = String.Size - ClampedSize;

    string Result =
    {
        ClampedSize,
        String.Data + SkipTo,
    };

    return(Result);
}

internal string
StripSymIndicatorIfPossible(string Source)
{
    if(IsSymIndicator(Source.Data[0]))
    {
        Source = Skip(Source, 1);
    }

    return(Source);
}

//
//
//

internal string
PushString(memory_arena *Arena, string String)
{
    string Result = {0};
    Result.Data = PushArray(Arena, u8, String.Size + 1);
    Result.Size = String.Size;

    memcpy(Result.Data, String.Data, String.Size);
    Result.Data[Result.Size] = 0;

    return(Result);
}

internal string *
StringCreateFromStringZ(memory_arena *Arena, umm Count, u8 *StringZ)
{
    string *String = PushStruct(Arena, string);

    String->Data = PushArray(Arena, u8, Count);
    String->Size = Count;

    memcpy(String->Data, StringZ, (umm)Count);

    return(String);
}

//
// Radix 40
// RESOURCE(green): https://chrisgreendevelopmentblog.wordpress.com/2024/10/03/approaches-for-efficient-unique-symbols-in-c/
//

#define RADIX40_MAX_STRING_SIZE 12
// COULDDO(chowie): Add "@"?
// IMPORTANT(chowie): API works under assumption of Radix40ToAscii[],
// convert between custom formats e.g. ConlangRadix40ToAscii[]
global string Radix40ToAscii        = CONST_STRING("?0123456789_.abcdefghijklmnopqrstuvwxyz"); // 39/40
global string ConlangRadix40ToAscii = CONST_STRING("?(![{,%}]?)_.abcdefghijklmnopqrstuvwxyz"); // 39/40
static_assert(sizeof(Radix40ToAscii) == sizeof(ConlangRadix40ToAscii));

// NOTE(chowie): Case-insenstive hash by default
internal s32
ToRadix40(u8 c)
{
    // NOTE(chowie): Normal order, 0-9, Special char, a-z.
    // Below is optimised by most frequent/typeable on a keyboard.

    s32 Result = 0;
    if((c >= 'a') && (c <= 'z'))
    {
        Result = 1 + 11 + 1 + (c - 'a');
    }
    else if((c >= 'A') && (c <= 'Z')) // NOTE(chowie): Poor man's ToLower, implicit
    {
        Result = 1 + 11 + 1 + (c - 'A');
    }
    else if(( c >= '0' ) && ( c <= '9' ))
    {
        Result = 1 + c - '0';
    }
    else
    {
        // NOTE(chowie): Mirrors position of numbers in array, offsets 1 + 11.
        switch(c)
        {
            case '(':
            {
                Result = 1;
            } break;

            case '!':
            {
                Result = 1 + 1;
            } break;

            case '[':
            {
                Result = 1 + 2;
            } break;

            case '{':
            {
                Result = 1 + 3;
            } break;

            case ',':
            {
                Result = 1 + 4;
            } break;

            case '%':
            {
                Result = 1 + 5;
            } break;

            case '}':
            {
                Result = 1 + 6;
            } break;

            case ']':
            {
                Result = 1 + 7;
            } break;

            case '?':
            {
                Result = 1 + 8;
            } break;

            case ')':
            {
                Result = 1 + 9;
            } break;

            case '_':
            case ' ':
            {
                Result = 1 + 10;
            } break;

            case '.':
            {
                Result = 1 + 11;
            } break;
        };
    }

    return(Result);
}

internal u64
ToRadix40(string String)
{
    Assert(String.Size <= RADIX40_MAX_STRING_SIZE);

    u64 Result = 0;
    for(u8 *Scan = String.Data;
        *Scan;
        Scan++)
    {
        Result = 40*Result + ToRadix40(*Scan);
    }

    return(Result);
}

// COULDDO(chowie): Is prefix or infix function possible?
internal u64
ToRadix40(u64 Prefix, string Suffix)
{
    u64 Result = Prefix;
    for(u8 *Scan = Suffix.Data;
        *Scan;
        Scan++)
    {
        Result = 40*Result + ToRadix40(*Scan);
    }

    return(Result);
}

internal u64
ToRadix40Range(string String, umm Start = 0, umm End = 0)
{
    Assert(End <= RADIX40_MAX_STRING_SIZE);
    Assert(AbsDifferenceClampAboveZero((u32)Start, (u32)End) <= RADIX40_MAX_STRING_SIZE);

    u64 Result = 0;
    umm Count = 0 + Start;
    for(u8 *Scan = String.Data + Start;
        *Scan && (Count < End);
        Scan++, Count++)
    {
        Result = 40*Result + ToRadix40(*Scan);
    }

    return(Result);
}

internal u64
ToRadix40Chop(string String, umm End)
{
    Assert(End <= RADIX40_MAX_STRING_SIZE);

    u64 Result = 0;

    umm Count = 0;
    for(u8 *Scan = String.Data;
        *Scan && (Count < End);
        Scan++, Count++)
    {
        Result = 40*Result + ToRadix40(*Scan);
    }

    return(Result);
}

internal u64
ToRadix40Skip(string String, umm Start)
{
    Assert(String.Size <= RADIX40_MAX_STRING_SIZE);
    Assert(Start <= String.Size);

    u64 Result = 0;
    for(u8 *Scan = String.Data + Start;
        *Scan;
        Scan++)
    {
        Result = 40*Result + ToRadix40(*Scan);
    }

    return(Result);
}

internal string
FromRadix40(memory_arena *Arena, u64 Radix, b32 SymIndicator = false, string Ref = Radix40ToAscii)
{
    string Result = {};
    Result.Data = PushArray(Arena, u8, RADIX40_MAX_STRING_SIZE);

    *(--Result.Data) = '\0'; // TODO(chowie): Unnecessary? To remove because of pascal-style strings
    while(Radix)
    {
        *(--Result.Data) = Ref.Data[Radix % 40];
        Radix /= 40;
        Result.Size++;
    }

    if(SymIndicator && (Ref.Data == Radix40ToAscii.Data))
    {
        *(--Result.Data) = '$'; // COULDDO(chowie): Optional symbol indicator, "sym_"?
        Result.Size++;
    }

    return(Result);
}

// NOTE(chowie): Appends chars at end of string like djb2 hash()
// COULDDO(chowie): Improve adding a single character without fromradix40()?
internal u64
ToRadix40Sing(u64 Prefix, u64 Suffix)
{
    u64 Result = Prefix;
    Result = 40*Result + Suffix;
    return(Result);
}
// TODO(chowie): Slow-path, converts with from. Check if this is wrong!
internal u64
ToRadix40Mult(memory_arena *Arena, u64 Prefix, u64 Suffix)
{
    string FromRadixStringTest = FromRadix40(Arena, Suffix, false);
    u64 nValue = ToRadix40(Prefix, FromRadixStringTest);
    return(nValue);
}

// RESOURCE(): https://github.com/mojobojo/smaz/blob/master/smaz.c
// TODO(chowie): String compression

#define RUINENGLASS_STRING_H
#endif
