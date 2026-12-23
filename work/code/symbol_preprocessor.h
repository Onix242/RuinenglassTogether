#if !defined(SYMBOL_PREPROCESSOR_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

//
// IMPORTANT: Don't rearrangle the language list at the top of loc_symbol.txt
//

//
// NOTE: Edit the files to create symbol list
//
// /loc/loc_symbol.txt
// /dev/dev_symbol.txt
// /loc/loc_generated.csv
//

// IMPORTANT: Dump script into symbol_generated.cpp, so one can easily
// refer to symbol_generated.h
// RESOURCE: https://hoi4.paradoxwikis.com/Localisation
// RESOURCE: QA - https://dukope.com/devlogs/papers-please/localizing-2/
// TODO:
// - Add Specific .csv values e.g.
//
//   key, maxchar, category, en-US, es-ES, notes
//   io_conf, 12, "Tutorial", "confirm", "confirmar", "confirm action"
//   ...
//   use fprintf(File, "...");
// RESOURCE: https://legendsoflocalization.com/articles/untranslated-text-in-video-games/
//   key, speaker, gender, location, en-US, es-ES, notes
//   io_conf, "player", "female", "King's Chamber", "What?", "Que?", "Surprised"
//
// - Hook in text colours (based on palette.h)
// COULDDO: It's a bit overkill for now. Turn config.h into a
// settings_generated file -> from anything with $set_ prefix
// COULDDO: It's a bit overkill for now. Check for duplicate keys with
// hash table. Append if key doesn't exist
// TODO: Make multiple csv lists?
// TODO: Make a radix40 hash increment e.g. 001 -> 002. Use for
// dialogue keys? A way to skip certain cultural numbers e.g. 4 for JP + CN
// You should be able to do it pretty quickly because radix40 hash incremented
// looks at the last character, run atoi()?
// TODO: Expand key names? e.g. io_conf expands to confirm?
// TODO: Add more info/explainations from engine to loc? 3D positioning to key?
// TODO: Link radix40 hash keys to longer/expanded text. Connect dialogue in?
// TODO: Attaching keys to assets
// TODO: Control codes e.g. @ is I believe is safe to use? Use for plurals?
// RESOURCE: https://legendsoflocalization.com/articles/ffa-seiken-densetsu-dev-notes/
// COULDDO: Translation comparision
// RESOURCE: https://legendsoflocalization.com/articles/classic-game-translations-quietly-changing/
// Game Mechanic IDEA: Translation of a piece of text subtly changing
// over time? Probaby 2 windows, same setup of Bacanno, a story teller
// reading the story! OR the idea of the Illiad's multiple 
// translations!. An "old" version could be pixel art based.
// TODO: Credits should have mini portraits of people using the 3D
// models? Like old JRPGs

#include <memory.h>
#include <stdio.h>
#include "ruinenglass_types.h"

//
// Removed core libs and replaced with specific functions
//

struct buffer
{
    umm Size;
    u8 *Data;
};
typedef buffer string;
#define CONST_STRING(String) {sizeof(String) - 1, (u8 *)(String)}

#define RADIX40_MAX_STRING_SIZE 12
global string Radix40ToAscii = CONST_STRING("?0123456789_.abcdefghijklmnopqrstuvwxyz"); // 39/40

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
IsDigit(char c)
{
    b32 Result = (c >= '0') && (c <= '9');
    return(Result);
}

internal b32
IsAlpha(char C)
{
    b32 Result = (((C >= 'a') && (C <= 'z')) ||
                  ((C >= 'A') && (C <= 'Z')));

    return(Result);
}

internal b32
IsAlnum(char c)
{
    b32 Result = IsDigit(c) || IsAlpha(c);
    return(Result);
}

//
//
//

global unsigned char GlobalMemory[Megabytes(16)];
struct linear_memory_arena
{
    umm Size;
    u8 *Base;
    umm Used;
};

internal void
LinearInitArena(linear_memory_arena *Arena, umm Size, u8 *Base)
{
    Arena->Size = Size;
    Arena->Base = Base;
    Arena->Used = 0;
}

#define LinearPushStruct(Arena, type) (type *)LinearPushSize_(Arena, sizeof(type))
#define LinearPushArray(Arena, Count, type) (type *)LinearPushSize_(Arena, (Count)*sizeof(type))
inline void *
LinearPushSize_(linear_memory_arena *Arena, umm Size)
{
    Assert((Arena->Used + Size) <= Arena->Size);

    void *Result = Arena->Base + Arena->Used;
    Arena->Used += Size;

    return(Result);
}

internal string
LinearPushString(linear_memory_arena *Arena, string String)
{
    string Result = {0};
    Result.Data = LinearPushArray(Arena, String.Size + 1, u8);
    Result.Size = String.Size;

    memcpy(Result.Data, String.Data, String.Size);
    Result.Data[Result.Size] = 0;

    return(Result);
}

internal string *
LinearStringCreateFromStringZ(linear_memory_arena *Arena, u8 *StringZ, umm Count)
{
    string *String = LinearPushStruct(Arena, string);
    
    String->Data = LinearPushArray(Arena, Count, u8);
    String->Size = Count;

    memcpy(String->Data, StringZ, (umm)Count);

    return(String);
}

inline void
LinearClearArena(linear_memory_arena *Arena)
{
    LinearInitArena(Arena, Arena->Size, Arena->Base);
}

//
//
//

enum token_type
{
    Token_EndOfStream,

    Token_Identifier,
    Token_Radix40_Symbol, // '$'
    Token_NewLine,
};

struct token
{
    enum32(token_type) Type;
    string Text;
};

struct tokenizer
{
    u8 *At;
};

struct meta_radix40_symbol
{
    string Name;
    meta_radix40_symbol *Next;
};
global meta_radix40_symbol *FirstRadix40Symbol;

struct symbol_files
{
    FIELD_ARRAY(char *,
    {
        char *Loc;
        char *Dev;
        char *Csv;
    });
};

//
//
//

typedef struct _SYSTEMTIME
{
    u16 wYear;
    u16 wMonth;
    u16 wDayOfWeek;
    u16 wDay;
    u16 wHour;
    u16 wMinute;
    u16 wSecond;
    u16 wMilliseconds;
} SYSTEMTIME;

#ifdef __cplusplus
extern "C" {
#endif

__declspec(dllimport) void __stdcall GetSystemTime(SYSTEMTIME *lpSystemTime);
__declspec(dllimport) void __stdcall GetLocalTime(SYSTEMTIME *lpSystemTime);

#ifdef __cplusplus
}
#endif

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
WrapZ(char *Z)
{
    string Result = {LenZ(Z), (u8 *)Z};
    return(Result);
}

internal u32
RoundF32ToU32(f32 F32)
{
    u32 Result = (u32)_mm_cvtss_si32(_mm_set_ss(F32));
    return(Result);
}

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

global char *
LocColumns[]
{
    "Key",
    "Category",
    "MaxChar",

    "Notes", // NOTE: Don't rearrange "Notes"
};

#define SYMBOL_PREPROCESSOR_H
#endif
