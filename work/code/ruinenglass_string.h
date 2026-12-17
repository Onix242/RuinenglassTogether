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

// NOTE(chowie): atoi
internal s32
S32FromZInternal(char **AtInit)
{
    s32 Result = {};

    char *At = *AtInit;
    while((*At >= '0') &&
          (*At <= '9'))
    {
        Result *= 10; // STUDY: Read first things we see of string, assumes a digit. For every place we move, digits (accumulator) should increase up by pow of 10
        Result += (*At - '0');
        ++At;
    }

    *AtInit = At;

    return(Result);
}

internal s32
S32FromZ(char *At)
{
    char *Ignored = At;
    s32 Result = S32FromZInternal(&At);
    return(Result);
}

internal b32
IsEndOfLine(char C)
{
    b32 Result = ((C == '\n') ||
                   (C == '\r'));

    return(Result);
}

internal b32
IsWhitespace(char C)
{
    b32 Result = ((C == ' ') ||
                   (C == '\t') ||
                   (C == '\v') ||
                   (C == '\f') ||
                   IsEndOfLine(C));

    return(Result);
}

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
IsPipe(u8 c)
{
    b32 Result = (c == '|');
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

// NOTE(chowie): Log10 should really start from 0
internal s32
NumDigitsLog10(u32 Value)
{
    u32 Result = 0;
    if(Value < 10000000000)
    {
        Result = ((Value >= 1000000000) ? 10 :
                  (Value >= 100000000) ? 9 :
                  (Value >= 10000000) ? 8 :
                  (Value >= 1000000) ? 7 :
                  (Value >= 100000) ? 6 :
                  (Value >= 10000) ? 5 :
                  (Value >= 1000) ? 4 :
                  (Value >= 100) ? 3 :
                  (Value >= 10) ? 2 : 1);
    }
    else
    {
        Result = ((Value >= 1000000000000000000) ? 19 :
                  (Value >= 100000000000000000) ? 18 :
                  (Value >= 10000000000000000) ? 17 :
                  (Value >= 1000000000000000) ? 16 :
                  (Value >= 100000000000000) ? 15 :
                  (Value >= 10000000000000) ? 14 :
                  (Value >= 1000000000000) ? 13 :
                  (Value >= 100000000000) ? 12 : 11);
    }

    return(Result);
}

// RESOURCE(): https://gist.github.com/d7samurai/140807683843a06195c33494e3546a84
// TODO(chowie): Add the string to float conversion!

/* NOTE(chowie): Sample string usage
   char *name = "slim shady";
   int   line = 1337;
   float temp = -98.567f;
   //OutputDebugStringA(d7sam_concat(line)(" attention!\n"));
   //OutputDebugStringA(d7sam_concat(" attention!")(line)("\n"));

   // attention, slim shady! there's an error in line 1337 : the error code is 666 and the temperature is -98.6 degrees
   OutputDebugStringA(d7sam_concat("attention, ")(name)("! there's an error in line ")(line)(" : the error code is ")(666)(" and the temperature is ")(temp, 1)(" degrees\n"));
*/

// STUDY(chowie): It's easier to print out to a temp buffer, to do
// whatever you want and reconstruct the number e.g. you can take a
// high number and pad to low number
#define TEMP_BUFFER_SIZE 512
#define Base10 10
global f32 Bases[] = { 1, 10, 100, 1000, 10000, 100000, 1000000 };
// RESOURCE: https://gist.github.com/d7samurai/1d778693ba33bbd2b9d709b209cc0aba
// TODO(chowie): Convert to using arenas!
// TODO(chowie): This hideous functions is really convenient! Probably only use this for debugging only!
struct d7sam_concat
{
    d7sam_concat(char* Source) { operator()(Source); }
    d7sam_concat(s32 Value) { operator()(Value); }
    d7sam_concat(f32 Value, u32 Decimals = 2) { operator()(Value, Decimals); }

    u32 CharCount = 0;
    char TempBuffer[TEMP_BUFFER_SIZE];

    d7sam_concat &
    operator()(char* Source)
    {
        // TODO(chowie): How do I remove the null terminator?
        // NOTE(chowie): Include null terminator
        u32 Size = (u32)LenZ(Source) + 1;

        forN(u32, CharIndex, Size)
        {
            TempBuffer[CharCount++] = Source[CharIndex];
        }
        CharCount--;

        return(*this);
    }

    // TODO(chowie): Compare this vs HmH OpenGLParseNumber
    d7sam_concat &
    operator()(s32 Value)
    {
        b32 Negative = (Value < 0);
        if(Negative)
        {
            Value = -Value;
        }

        CharCount += NumDigitsLog10(Value) + Negative;
        s32 CharIndex = CharCount;

        // STUDY(chowie): Process digits backwards; must flip buffer!
        TempBuffer[CharIndex--] = 0; // STUDY(chowie): Null terminate at the end (even if buffer is full)
        do {
            TempBuffer[CharIndex--] = '0' + (Value % Base10); // STUDY(chowie): Value % Base -> 1st Digit
            Value /= Base10; // STUDY(chowie): Value / Base -> Moves one digit down e.g. 123 -> 12
        } while(Value);

        if(Negative)
        {
            TempBuffer[CharIndex] = '-';
        }

        return(*this);
    }

    d7sam_concat &
    operator()(f32 Value, u32 Decimals = 2)
    {
        b32 Negative = (Value < 0);
        if(Negative)
        {
            Value = -Value;
        }

        u32 CastValue = RoundF32ToU32(Bases[Decimals]*Value);
        u32 MaxDecimals = Max(NumDigitsLog10(CastValue), (s32)Decimals + 1);
        CharCount += MaxDecimals + Negative + (Decimals > 0);
        u32 CharIndex = CharCount;

        TempBuffer[CharIndex--] = 0;
        do {
            TempBuffer[CharIndex--] = '0' + (CastValue % Base10);
            CastValue /= Base10; // STUDY(chowie): For floats, dividing by 10 is destructive and precision may be loss because 10 isn't a power of 2!
            if(CharIndex == (CharCount - Decimals - 1))
            {
                TempBuffer[CharIndex--] = '.';
            }
        } while(CastValue || ((CharCount - CharIndex) <= (Decimals ? Decimals + 2 : 0)));

        if(Negative)
        {
            TempBuffer[CharIndex] = '-';
        }

        return(*this);
    }

    operator char* ()
    {
        return(TempBuffer);
    }
};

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

internal void
CatStrings(umm SourceACount, char *SourceA,
           umm SourceBCount, char *SourceB,
           umm DestCount, char *Dest)
{
    // TODO: Dest bound checking
    forN(u32, Index, SourceACount)
    {
        *Dest++ = *SourceA++;
    }
    forN(u32, Index, SourceBCount)
    {
        *Dest++ = *SourceB++;
    }

    *Dest++ = 0;
    // NOTE: Insertion of NULL terminator
}

internal b32
StringsAreEqual(char *A, char *B)
{
    // NOTE: To pass in null pointers!
    b32 Result = (A == B);

    if(A && B)
    {
        // NOTE: Could do (*A++ == *B++) instead
        while(*A && *B && (*A == *B))
        {
            ++A;
            ++B;
        }
        // NOTE: Could do ((*A == *B) && (*A == 0)) instead
        Result = ((*A == 0) && (*B == 0));
    }

    return(Result);
}

internal b32
StringsAreEqual(umm ALength, char *A, char *B)
{
    b32 Result = false;
    if(B)
    {
        char *At = B;
        for(umm Index = 0;
            Index < ALength;
            ++Index, ++At)
        {
            if((*At == 0) ||
               (A[Index] != *At))
            {
                return(false);
            }
        }

        Result = (*At == 0);
    }
    else
    {
        Result = (ALength == 0);
    }

    return(Result);
}

internal b32
StringsAreEqual(umm ALength, char *A, umm BLength, char *B)
{
    // NOTE: To pass in null pointers!
    b32 Result = (ALength == BLength);

    if(Result)
    {
        Result = true;
        forN(u32, Index, ALength)
        {
            if(A[Index] != B[Index])
            {
                Result = false;
                break;
            }
        }
    }

    return(Result);
}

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
                ++At;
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
                ++At;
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
                ++At;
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

//
//
//


/* STUDY: Instead from returning how many char has passed
struct s32_from_z
{
    s32 Value;
    char *NewAt;
};
Could be simplified with a **At
*/

struct format_dest
{
    umm Size;
    char *At;
};

internal void
OutChar(format_dest *Dest, char Value)
{
    if(Dest->Size)
    {
        --Dest->Size;
        *Dest->At++ = Value;
    }
}

internal void
OutChars(format_dest *Dest, char *Value)
{
    // NOTE: Eh not speedy, are we?
    while(*Value)
    {
        OutChar(Dest, *Value++);
    }
}

// NOTE: Would've rather had these as functions, but pointers messes
// with Clang compatability.
// STUDY: Always promote smaller types to 32-bit ints. Passing a char
// down would see conversion up to int (is how vararg is defined).
// STUDY: ArgList is a pointer to advance, unfornatately we have to
// dereference it so that their (va_arg) macro can reference.
#define ReadVarArgUnsignedInteger(Length, ArgList) ((Length == 8) ? va_arg(ArgList, u64) : (u64)va_arg(ArgList, u32))
#define ReadVarArgSignedInteger(Length, ArgList) ((Length == 8) ? va_arg(ArgList, s64) : (s64)va_arg(ArgList, s32))
// STUDY: Passing as a macro doesn't need passing as an address
#define ReadVarArgFloat(Length, ArgList) va_arg(ArgList, f64)

char DecChars[] = "0123456789";
char LowerHexChars[] = "0123456789abcdef";
char UpperHexChars[] = "0123456789ABCDEF";
internal void
U64ToASCII(format_dest *Dest, u64 Value, u32 Base, char *Digits)
{
    Assert(Base != 0);

    char *Start = Dest->At;
    do
    {
        u64 DigitIndex = (Value % Base);
        char Digit = Digits[DigitIndex];
        OutChar(Dest, Digit);

        Value /= Base;
    } while(Value != 0);
    char *End = Dest->At;

    while(Start < End)
    {
        --End;
        Swap(char, *End, *Start);
        ++Start;
    }
}

internal void
F64ToASCII(format_dest *Dest, f64 Value, u32 Precision)
{
    if(Value < 0)
    {
        OutChar(Dest, '-');
        Value = -Value;
    }

    u64 IntegerPart = (u64)Value;
    Value -= (f64)IntegerPart;
    U64ToASCII(Dest, IntegerPart, 10, DecChars);

    OutChar(Dest, '.');

    // TODO: This is not an accurate way to do this!
    forN(u32, PrecisionIndex, Precision)
    {
        Value *= 10.0f;
        u32 Integer = (u32)Value;
        Value -= (f32)Integer;
        OutChar(Dest, DecChars[Integer]);
    }
}

internal umm
FormatStringList(umm DestSize, char *DestInit, char *Format, va_list ArgList)
{
    format_dest Dest = {DestSize, DestInit};
    if(Dest.Size)
    {
        char *At = Format;
        while(At[0])
        {
            // STUDY: *At is a pointer instead of At[0] because it doesn't require any lookahead
            if(*At == '%')
            {
                ++At;

                b32 ForceSign = false;
                b32 PadWithZeros = false;
                b32 LeftJustify = false;
                b32 PositiveSignIsBlank = false;
                b32 AnnotateIfNotZero = false;

                b32 Parsing = true;
                b32 Reverse = true;

                //
                // NOTE: Handle the flags
                //
                Parsing = true;
                while(Parsing)
                {
                    switch(*At)
                    {
                        // STUDY: To read in any order, cannot use an multiple ifs; needs a loop!
                        case '+': { ForceSign = true; } break;
                        case '0': { PadWithZeros = true; } break;
                        case '-': { LeftJustify = true; } break;
                        case ' ': { PositiveSignIsBlank = true; } break;
                        case '#': { AnnotateIfNotZero = true; } break;
                        default: { Parsing = false; } break;
                    }

                    if(Parsing)
                    {
                        ++At;
                    }
                }

                //
                // NOTE: Handle the width
                //
                b32 WidthSpecified = false;
                s32 Width = 0;
                if(*At == '*')
                {
                    Width = va_arg(ArgList, int);
                    WidthSpecified = true;
                    ++At;
                }
                else if((*At >= '0') && (*At <= '9'))
                {
                    Width = S32FromZInternal(&At);
                    WidthSpecified = true;
                }

                //
                // NOTE: Handle the precision
                //
                b32 PrecisionSpecified = false;
                s32 Precision = 0;
                if(*At == '.')
                {
                    ++At;

                    if(*At == '*')
                    {
                        Precision = va_arg(ArgList, int);
                        PrecisionSpecified = true;
                        ++At;
                    }
                    else if((*At >= '0') && (*At <= '9'))
                    {
                        Precision = S32FromZInternal(&At);
                        PrecisionSpecified = true;
                    }
                    else
                    {
                        Assert(!"Malformed precision specifier!");
                    }
                }

                // TODO: Right now, routine doesn't allow
                // non-specified precisions, so just non-specified
                // precisions to a specified value.
                if(!PrecisionSpecified)
                {
                    Precision = 6;
                }

                //
                // NOTE: Handle the length
                //
                u32 IntegerLength = 4;
                u32 FloatLength = 8;
                // TODO: Actually set different values here!
                if((At[0] == 'h') && (At[1] == 'h'))
                {
                    At += 2;
                }
                else if((At[0] == 'l') && (At[1] == 'l'))
                {
                    At += 2;
                }
                else if(*At == 'h')
                {
                    ++At;
                }
                else if(*At == 'l')
                {
                    IntegerLength = 8;
                    ++At;
                }
                else if(*At == 'j')
                {
                    ++At;
                }
                else if(*At == 'z')
                {
                    ++At;
                }
                else if(*At == 't')
                {
                    ++At;
                }
                else if(*At == 'L')
                {
                    ++At;
                }

                char TempBuffer[64];
                char *Temp = TempBuffer;
                format_dest TempDest = {Len(TempBuffer), Temp};
                char *Prefix = ""; // NOTE: We may need to insert padding between sign or 0/0x and the actual value
                b32 IsFloat = false;

                switch(*At)
                {
                    case 'd':
                    case 'i':
                    {
                        s64 Value = ReadVarArgSignedInteger(IntegerLength, ArgList);
                        b32 WasNegative = (Value < 0);
                        if(WasNegative)
                        {
                            Value = -Value;
                        }
                        U64ToASCII(&TempDest, (u64)Value, 10, DecChars); // NOTE: Could do Len(DecChars) - 1 as it includes null terminator, or just 10

                        // TODO: Make this a common routine once
                        // floating point is available.
                        if(WasNegative)
                        {
                            Prefix = "-";
                        }
                        else if(ForceSign)
                        {
                            Assert(!PositiveSignIsBlank); // NOTE: Not a problem, but probably shouldn"t be specified
                            Prefix = "+";
                        }
                        else if(PositiveSignIsBlank)
                        {
                            Prefix = " ";
                        }
                    } break;

                    case 'u':
                    {
                        u64 Value = ReadVarArgUnsignedInteger(IntegerLength, ArgList);
                        U64ToASCII(&TempDest, Value, 10, DecChars);
                    } break;

                    case 'o':
                    {
                        u64 Value = ReadVarArgUnsignedInteger(IntegerLength, ArgList);
                        U64ToASCII(&TempDest, Value, 8, DecChars);
                        if(AnnotateIfNotZero && (Value != 0))
                        {
                            Prefix = "0";
                        }
                    } break;

                    case 'x':
                    {
                        u64 Value = ReadVarArgUnsignedInteger(IntegerLength, ArgList);
                        U64ToASCII(&TempDest, Value, 16, LowerHexChars);
                        if(AnnotateIfNotZero && (Value != 0))
                        {
                            Prefix = "0x";
                        }
                    } break;

                    case 'X':
                    {
                        u64 Value = ReadVarArgUnsignedInteger(IntegerLength, ArgList);
                        U64ToASCII(&TempDest, Value, 16, UpperHexChars);
                        if(AnnotateIfNotZero && (Value != 0))
                        {
                            Prefix = "0X";
                        }
                    } break;

                    // TODO: Support other kinds of floating point prints (basic decimal output for now)
                    case 'f':
                    case 'F':
                    case 'e':
                    case 'E':
                    case 'g':
                    case 'G':
                    case 'a':
                    case 'A':
                    {
                        f64 Value = ReadVarArgFloat(FloatLength, ArgList);
                        F64ToASCII(&TempDest, Value, Precision);
                        IsFloat = true;
                    } break;

                    case 'c':
                    {
                        int Value = va_arg(ArgList, int);
                        OutChar(&TempDest, (char)Value);
                    } break;

                    case 's':
                    {
                        char *String = va_arg(ArgList, char *);

                        // TODO: Obey precision (how long do you treat
                        // string - instead of null terminator, you
                        // cap it for that long), width (how wide it
                        // prints out) etc.

                        Temp = String;
                        if(PrecisionSpecified)
                        {
                            TempDest.Size = 0;
                            for(char *Scan = String;
                                *Scan && (TempDest.Size < Precision);
                                ++Scan)
                            {
                                ++TempDest.Size;
                            }
                        }
                        else
                        {
                            TempDest.Size = LenZ(String);
                        }
                        TempDest.At = String + TempDest.Size;
                    } break;

                    case 'p':
                    {
                        void *Value = va_arg(ArgList, void *);
                        U64ToASCII(&TempDest, *(umm *)&Value, 16, LowerHexChars);
                    } break;

                    case 'n':
                    {
                        int *TabDest = va_arg(ArgList, int *);
                        *TabDest = (int)(Dest.At - DestInit); // NOTE: Cast back to int because x64 doesn't allow printing 64-bit values, at 2GB int runs out of space
                    } break;

                    case '%':
                    {
                        OutChar(&Dest, '%');
                    } break;

                    default:
                    {
                        Assert(!"Unrecognised format specifier");
                    } break;
                }

                if(TempDest.At - Temp)
                {
                    smm UsePrecision = Precision;
                    if(IsFloat || !PrecisionSpecified)
                    {
                        UsePrecision = (TempDest.At - Temp);
                    }

                    smm PrefixLength = LenZ(Prefix);
                    smm UseWidth = Width;
                    smm ComputedWidth = UsePrecision + PrefixLength;
                    if(UseWidth < ComputedWidth)
                    {
                        UseWidth = ComputedWidth;
                    }

                    if(PadWithZeros)
                    {
                        Assert(!LeftJustify); // NOTE: A problem, but no way to do it?
                        LeftJustify = false;
                    }

                    if(!LeftJustify)
                    {
                        while(UseWidth > (UsePrecision + PrefixLength))
                        {
                            OutChar(&Dest, PadWithZeros ? '0' : ' ');
                            --UseWidth;
                        }
                    }

                    // NOTE: Printout routine. We don't know whether to
                    // print out all of these characters (if precision
                    // isn't big enough) or if the width is big enough
                    // (and print less or more of them). You could specify
                    // a precision or width larger than what we got. Thus,
                    // we have to start adding numbers to it.
                    for(char *Pre = Prefix;
                        *Pre && UseWidth;
                        ++Pre)
                    {
                        OutChar(&Dest, *Pre);
                        --UseWidth;
                    }

                    if(UsePrecision > UseWidth)
                    {
                        UsePrecision = UseWidth;
                    }
                    while(UsePrecision > (TempDest.At - Temp))
                    {
                        OutChar(&Dest, '0');
                        --UsePrecision;
                        --UseWidth;
                    }
                    while(UsePrecision && (TempDest.At != Temp))
                    {
                        OutChar(&Dest, *Temp++);
                        --UsePrecision;
                        --UseWidth;
                    }

                    if(LeftJustify)
                    {
                        while(UseWidth)
                        {
                            OutChar(&Dest, ' ');
                            --UseWidth;
                        }
                    }
                }

                if(*At)
                {
                    ++At;
                }
            }
            else
            {
                OutChar(&Dest, *At++);
            }
        }

        if(Dest.Size)
        {
            Dest.At[0] = 0;
        }
        else
        {
            Dest.At[-1] = 0; // STUDY: If no space remaining, overwrite the last char (we know we can always because we check if there's any size in the most outer if)
        }
    }

    umm Result = Dest.At - DestInit;
    return(Result);
}

// NOTE: Call format string with va_arg functions or who themselves
// was a vararg function and already got the list.
internal umm
FormatString(umm DestSize, char *Dest, char *Format, ...)
{
    va_list ArgList;

    va_start(ArgList, Format);
    umm Result = FormatStringList(DestSize, Dest, Format, ArgList);
    va_end(ArgList);

    return(Result);
}

#define RUINENGLASS_STRING_H
#endif
