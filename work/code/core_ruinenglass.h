#if !defined(CORE_RUINENGLASS_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include <memory.h>
#include <stdarg.h> // NOTE: <varargs.h> is older version

#include "ruinenglass_intrinsics.h"
#include "ruinenglass_math.h"
#include "ruinenglass_memory.h"
#include "ruinenglass_string.h"
#include "ruinenglass_sort.h"
#include "ruinenglass_hash.h"
#include "ruinenglass_random.h"

#include "config.h"
#include "palette.h"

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
StringsAreEqual(memory_index ALength, char *A, memory_index BLength, char *B)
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

/* STUDY: Instead from returning how many char has passed
struct s32_from_z
{
    s32 Value;
    char *NewAt;
};
Could be simplified with a **At
*/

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

#define CORE_RUINENGLASS_H
#endif
