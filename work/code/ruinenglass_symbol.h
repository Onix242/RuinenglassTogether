#if !defined(RUINENGLASS_SYMBOL_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

/*
    RESOURCE(green): https://chrisgreendevelopmentblog.wordpress.com/2024/10/03/approaches-for-efficient-unique-symbols-in-c/

    Logline: Automatic unique symbol generator (hashed strings)
    pre-processed at the "prebuild step"

    Architecture:
                 [symbol_preprocessor.cpp]
                  Separate .exe in build
                             |
                     |---------------| reads
                     v               v
      [loc_symbol_data.txt]      [dev_symbol_data.txt]
               Edit values prefixed with '$'
                     |_______________|
                             | reformatted
                             v
                    [symbol_generated.h]
                Use #defines, prefixed with '$'
                Hooks into core_ruinenglass.h

    IMPORTANT: Details:
    - Only use for strings <= 12 characters
    - Automatically converts strings to lowercase
    - Don't need to make a string hash table or worry about hash collisions
    - Can be created at runtime and "prebuild step"

    Details From Chris Green:
    - Similar to LISP style symbols
    - At execution time, symbols are stored and passed around as a
      simple primitive type which can be efficiently passed by value
      and compared numerically. This means it is an integer or pointer
      type.
    - Symbols can be used in code without being declared separately.
    - Symbols with the same name declared in one module (a .lib, .dll
      or .cpp file) hold identical values.
    - Symbol names can also come from data files at runtime.
    - Symbols are strongly typed. This prevents errors and also allows
      automatic type conversions from strings if desired.

    IMPORTANT: How to use:
    - Use #define e.g. $png, to reference anywhere in the program as a
      string. Can call the following:

    - FromRadix40() to extract as string
        string Print = FromRadix40(&TextArena, $png)

    - ToRadix40(sym64 Prefix, string Suffix) to append a new string at the
      end. E.g. for animation, if arm was had a hash, you can call
      ToRadix40 to append a string (e.g. _01) for arm_01 or (e.g. _L)
      for arm_L.
        sym64 NewArm = ToRadix40($arm, CONST_STRING("_01"));
        sym64 LArm = ToRadix40($arm, CONST_STRING("_L"));
      OR
        sym64 BodyPart = ToRadix40Sing($hero_, $arm);

    - In standard string comparison:
        sym64 Part = ToRadix40Range(CONST_STRING("hero_arm"), 2, 4);
        sym64 Hero = ToRadix40Chop(CONST_STRING("hero_arm"), 4);
        sym64 Arm  = ToRadix40Skip(CONST_STRING("hero_arm"), 4);

    - Combine with different string ops
        string EXEPath   = CONST_STRING("work\code\FairChanceFairDetective.exe");
        string EXEFolder = ChopLastSlash(EXEPath);
        string EXEName   = SkipLastSlash(EXEPath);
        string FileName  = ChopLastDot(EXEPath);
        string FileType  = SkipLastDot(EXEPath);

    - Switch statement "case"
        switch(ParseRadix40)
        {
            case $png:
            {
               printf(FromRadix40(&TextArena, $png));
            } break;

            case $ttf:
            {
               ...
            } break;
        }

    STUDY: Typical Use Cases (useful in large codebases):
    - For referenced entities/UI
        struct
        {
            string LongName;
            sym64 ShortDevNameRadix40;
            string Desc;
        };

    - Debugging symbols durable to hotloading

    RESOURCE: Polyglot Gamedev - https://docs.google.com/spreadsheets/d/17f0dQawb-s_Fd7DHgmVvJoEGDMH_yoSd8EYigrb0zmM/htmlview#
    - Localization of specialised params within .csv file

    Gameplay (From Chris Green):
    - "I wrote the rules system for Magic the Gathering Online, which
      was the first (maybe still the only?) code implementing the full
      exact rules of MTG. Because in Magic, any game object (a card, a
      spell on the stack, a continuous or triggered effect, the player
      status, etc) can have an arbitrary set of properties, including
      overlaying properties from other objects on it, such as
      enchantments that change the enchanted creature, end of turn
      effects, etc. There are many thousands of possible properties,
      and every new card set creates more. In addition, you have to
      encode arbitrary matching operations, and other cards have to be
      able to even modify the _queries_ (for instance changing color
      words).

    - Given this, a struct holding all the properties of a game object
      like a card would not work - the struct would be massive and
      ever-changing as many properties only appear on a small number
      of cards, and the struct would have to be annotated for things
      like serialization (the game state sent to client computers
      consisted of these property lists, transmitted as deltas). So
      there was one class (I don't have the code anymore but I called
      it something like a "MTGThing" or "MTGObject"). The description
      of something like a Forest would be a property list, created at
      init time from a c++ array (note that this was written
      pre-c++11, so some choices for implementation weren't
      available). All unique ids used a unique prefix of MA_ so it
      looked something like this:

      MA_NAME, "Forest", MA_IS_LAND, 1, MA_IS_FOREST, 1, MA_ABILITY_LIST, 
      { { MA_ABILITYDESCR ,"Add {G}", MA_COST, "T", MA_ACTION, 
      { MA_ACTION_FN, AddMana, MA_ADD_GREEN_AMOUNT, 1 } } } ...

    Graphics/Shader (From Chris Green):
    - "I implemented a completely different symbol system in a game
       engine at Valve where it was used for several things. One
       instance was for connecting between code and materials/shaders.
       Shaders are written separately and can be loaded
       dynamically. but c++ code might want to set a property looked
       at by a shader, without having to add and maintain a settings
       struct for each shader. It is also desirable to set a property
       on a draw call that a shader can see, but which it might ignore
       because the particular shader doesn't have that option, but
       others used on similar objects might. This system uses a string
       syntax for tokens in the code like Renderer()->SetProperty(
       "numFilterTaps", 4 ) (not actual code). Underlying this is a
       class for the symbol that converts the string to a hash value."
*/

#define RADIX40_MAX_STRING_SIZE 12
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

            case '-':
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

internal sym64
ToRadix40(string String)
{
    Assert(String.Size <= RADIX40_MAX_STRING_SIZE);

    sym64 Result = 0;
    for(u8 *Scan = String.Data;
        *Scan;
        Scan++)
    {
        Result = 40*Result + ToRadix40(*Scan);
    }

    return(Result);
}

// COULDDO(chowie): Is prefix or infix function possible?
internal sym64
ToRadix40(sym64 Prefix, string Suffix)
{
    sym64 Result = Prefix;
    for(u8 *Scan = Suffix.Data;
        *Scan;
        Scan++)
    {
        Result = 40*Result + ToRadix40(*Scan);
    }

    return(Result);
}

internal sym64
ToRadix40Range(string String, umm Start = 0, umm End = 0)
{
    Assert(End <= RADIX40_MAX_STRING_SIZE);
    Assert(AbsDifferenceClampAboveZero((u32)Start, (u32)End) <= RADIX40_MAX_STRING_SIZE);

    sym64 Result = 0;
    umm Count = 0 + Start;
    for(u8 *Scan = String.Data + Start;
        *Scan && (Count < End);
        Scan++, Count++)
    {
        Result = 40*Result + ToRadix40(*Scan);
    }

    return(Result);
}

internal sym64
ToRadix40Chop(string String, umm End)
{
    Assert(End <= RADIX40_MAX_STRING_SIZE);

    sym64 Result = 0;

    umm Count = 0;
    for(u8 *Scan = String.Data;
        *Scan && (Count < End);
        Scan++, Count++)
    {
        Result = 40*Result + ToRadix40(*Scan);
    }

    return(Result);
}

internal sym64
ToRadix40Skip(string String, umm Start)
{
    Assert(String.Size <= RADIX40_MAX_STRING_SIZE);
    Assert(Start <= String.Size);

    sym64 Result = 0;
    for(u8 *Scan = String.Data + Start;
        *Scan;
        Scan++)
    {
        Result = 40*Result + ToRadix40(*Scan);
    }

    return(Result);
}

internal string
FromRadix40(memory_arena *Arena, sym64 Radix, b32 SymIndicator = false, string Ref = Radix40ToAscii)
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
internal sym64
ToRadix40Sing(sym64 Prefix, sym64 Suffix)
{
    sym64 Result = Prefix;
    Result = 40*Result + Suffix;
    return(Result);
}

// TODO(chowie): Slow-path, converts with from. Check if this is wrong!
internal sym64
ToRadix40Mult(memory_arena *Arena, sym64 Prefix, sym64 Suffix)
{
    string FromRadixStringTest = FromRadix40(Arena, Suffix, false);
    sym64 nValue = ToRadix40(Prefix, FromRadixStringTest);
    return(nValue);
}

#define RUINENGLASS_SYMBOL_H
#endif
