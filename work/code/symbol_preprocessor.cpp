/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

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
IsWhitespaceNoEndOfLine(char C)
{
    b32 Result = ((C == ' ') ||
                  (C == '\t') ||
                  (C == '\v') ||
                  (C == '\f'));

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

internal char *
ReadEntireFileZ(char *FileName)
{
    char *Result = 0;

    FILE *File = fopen(FileName, "r");
    if(File)
    {
        DEFER(fclose(File));

        fseek(File, 0, SEEK_END);
        size_t FileSize = ftell(File);
        fseek(File, 0, SEEK_SET);

        Result = (char *)malloc(FileSize + 1);
        fread(Result, FileSize, 1, File);
        Result[FileSize] = 0;
    }

    return(Result);
}

static void
EatAllWhitespaceNoEndOfLine(tokenizer *Tokenizer)
{
    for(;;)
    {
        if(IsWhitespaceNoEndOfLine(Tokenizer->At[0]))
        {
            ++Tokenizer->At;
        }
        else
        {
            break;
        }
    }
}

internal token
GetToken(tokenizer *Tokenizer)
{
    EatAllWhitespaceNoEndOfLine(Tokenizer);

    token Token = {};
    Token.Text.Size = 1;
    Token.Text.Data = Tokenizer->At;
    u8 C = Tokenizer->At[0];
    ++Tokenizer->At;
    switch(C)
    {
        case '\0': {Token.Type = Token_EndOfStream;} break;
        case '$':  {Token.Type = Token_Radix40_Symbol;} break;

        case '\n':
        case '\r': {Token.Type = Token_NewLine;} break;

        default:
        {
            if(IsAlnum(C))
            {
                Token.Type = Token_Identifier;
                while(IsAlnum((char)Tokenizer->At[0]) ||
                      (Tokenizer->At[0] == '_'))
                {
                    ++Tokenizer->At;
                }

                Token.Text.Size = Tokenizer->At - Token.Text.Data;
            }
            else
            {
                Assert("Token unknown!");
            }
        }
    }

    return(Token);
}

internal void
ParseRadix40(tokenizer *Tokenizer, linear_memory_arena *TextArena)
{
    token NameToken = GetToken(Tokenizer);

    string Extract = LinearPushString(TextArena, NameToken.Text);

    meta_radix40_symbol *Meta = LinearPushStruct(TextArena, meta_radix40_symbol);
    Meta->Name = Extract;
    Meta->Next = FirstRadix40Symbol;
    FirstRadix40Symbol = Meta;
}

int
main(int ArgCount, char **Args)
{
    linear_memory_arena TextArena;
    void *ArenaBase = GlobalMemory;
    LinearInitArena(&TextArena, Megabytes(64), (u8 *)ArenaBase);

    char *FileName = "..\\code\\symbol_data.txt";
    char *FileContents = ReadEntireFileZ(FileName);

    tokenizer Tokenizer = {};
    Tokenizer.At = (u8 *)FileContents;

    b32 Parsing = true;
    while(Parsing)
    {
        token Token = GetToken(&Tokenizer);
        switch(Token.Type)
        {
            case Token_EndOfStream:
            {
                Parsing = false;
            } break;

            case Token_Radix40_Symbol:
            {
                ParseRadix40(&Tokenizer, &TextArena);
            } break;

            default:
            {
            }
        }
    }

    for(meta_radix40_symbol *Meta = FirstRadix40Symbol;
        Meta;
        Meta = Meta->Next)
    {
        printf("#define $%s %llu\n",
               (char *)Meta->Name.Data, ToRadix40(Meta->Name));
    }
}

