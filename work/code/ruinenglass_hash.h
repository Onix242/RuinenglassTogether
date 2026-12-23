#if !defined(RUINENGLASS_HASH_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "ruinenglass_remaley_hash.h"

//
// GENERAL (N -> N)
//

// RESOURCE(reed): https://www.reedbeta.com/blog/hash-functions-for-gpu-rendering/
// NOTE(chowie): Compared to Wang Hash, slightly better performance and much better statistical quality
internal u32
PCGHash(u32 Value)
{
    u32 State = Value*747796405u + 2891336453u;
    u32 Word = ((State >> ((State >> 28u) + 4u)) ^ State)*277803737u;
    u32 Result = (Word >> 22u) ^ Word;
    return(Result);
}

// RESOURCE(): https://www.jcgt.org/published/0009/03/02/paper.pdf
// RESOURCE(): https://web.archive.org/web/20240610235256/https://rene.ruhr/gfx/gpuhash/
// NOTE(chowie): For multi-threading, SIMD
// NOTE(chowie): These are also good for just generating random numbers
internal v2u
PCGHash(v2u Value)
{
    Value = Value*1664525u + V2U(1013904223u);

    Value.x += Value.y*1664525u;
    Value.y += Value.x*1664525u;

    Value.x ^= Value.x >> 16u;
    Value.y ^= Value.y >> 16u;

    Value.x += Value.y*1664525u;
    Value.y += Value.x*1664525u;

    Value.x ^= Value.x >> 16u;
    Value.y ^= Value.y >> 16u;

    return Value;
}

// NOTE(chowie): For multi-threading, SIMD
// NOTE(chowie): These are also good for just generating random numbers
internal v3u
PCGHash(v3u Value)
{
    Value = Value*1664525u + V3U(1013904223u);

    Value.x += Value.y*Value.z;
    Value.y += Value.z*Value.x;
    Value.z += Value.x*Value.y;

    Value.x ^= Value.x >> 16u;
    Value.y ^= Value.y >> 16u;
    Value.z ^= Value.z >> 16u;

    Value.x += Value.y*Value.z;
    Value.y += Value.z*Value.x;
    Value.z += Value.x*Value.y;

    return(Value);
}

// NOTE(chowie): For multi-threading, SIMD
// NOTE(chowie): These are also good for just generating random numbers
internal v4u
PCGHash(v4u Value)
{
    Value = Value*1664525u + V4U(1013904223u);

    Value.x += Value.y*Value.w;
    Value.y += Value.z*Value.x;
    Value.z += Value.x*Value.y;
    Value.w += Value.y*Value.z;

    Value.x ^= Value.x >> 16u;
    Value.y ^= Value.y >> 16u;
    Value.z ^= Value.z >> 16u;
    Value.w ^= Value.w >> 16u;

    Value.x += Value.y*Value.w;
    Value.y += Value.z*Value.x;
    Value.z += Value.x*Value.y;
    Value.w += Value.y*Value.z;

    return(Value);
}

internal u32
PCGHash2(v2u Value)
{
    u32 Result = PCGHash(Value.x + PCGHash(Value.y));
    return(Result);
}

//
// STRING
//

// RESOURCE(): https://theartincode.stanis.me/008-djb2/
// RESOURCE(): https://cowboyprogramming.com/2007/01/04/practical-hash-ids/
// RESOURCE(): https://randygaul.github.io/data-structures/architecture/hash/2015/12/11/Preprocessed-Strings-for-Asset-IDs.html
// COULDDO(chowie): Try preprocessing step on strings to be made as hash

// NOTE(from randygaul): This allows to hash a prefix string, and then
// feed the result off to hash the suffix. Mick explains this in his
// article this idea of combining hashed values as a useful feature
// for supporting tools and assets. This can be implemented both at
// compile or run-time (though I haven't quite thought of a need to do
// this at compile-time yet)
//
// In other words, given a hash value from a string A (HASH(A)), and
// given another string B, then you can calculate HASH(A+B) by
// calculating HASH(B) using a starting value of HASH(A). This means
// you can calculate HASH(A+B) without ever knowing the actual
// contents of the string A. This is very useful if you have assets
// that have a series of different extensions or other appended
// strings (e.g.: MDL_ROBOT_01_ might have MDL_ROBOT_01_LEFT_ARM,
// MDL_ROBOTO_01_LEFT_LEG, etc.) You can quickly calculate the hash
// values of the string with the extensions without having to know the
// original string.
//
// COULDDO(chowie): Integer hashed strings when assets are "locked for
// release" and store important strings in a debug table.

// RESOURCE(): https://theartincode.stanis.me/008-djb2/
#define DJB2HASH_MAGICNUMBER 5381

internal u32
DJB2Hash(char *s)
{
    u32 Result = 0;
    for(char *Scan = s;
        *Scan;
        ++Scan)
    {
        Result = ((DJB2HASH_MAGICNUMBER << 5) + DJB2HASH_MAGICNUMBER) + *Scan;
    }

    return(Result);
}

// COULDDO(chowie): Do I care enough to support case-sensitive hash? (Remove ToLower)
internal u32
DJB2Hash(u32 Prefix, char Suffix)
{
    ToLower(Suffix);
    u32 Result = ((Prefix << 5) + Prefix) + Suffix;
    return(Result);
}

internal u32
DJB2Hash(char Suffix)
{
    u32 Result = DJB2Hash(DJB2HASH_MAGICNUMBER, Suffix);
    return(Result);
}

// COULDDO(chowie): Is prefix or infix function possible?

// IMPORTANT(chowie): Case-insensitive hash by default
internal u32
DJB2Hash(u32 Prefix, char *Suffix)
{
    u32 Result = Prefix;
    for(char *Scan = Suffix;
        *Scan;
        Scan++)
    {
        Result = DJB2Hash(Result, *Scan);
    }

    return(Result);
}

internal u32
DJB2NestedHash(char *Suffix)
{
    u32 Result = DJB2Hash(DJB2HASH_MAGICNUMBER, Suffix);
    return(Result);
}

//
// Spatial Hash
//

// TODO(chowie): Spatial Hash Table? For particles?
// RESOURCE(): https://matthias-research.github.io/pages/tenMinutePhysics/index.html
// RESOURCE(cincotti): https://carmencincotti.com/2022-10-31/spatial-hash-maps-part-one/#how-to-populate-a-dense-hash-table
internal u32
MullerHash(v3s Value)
{
    s32 Result = (Value.x*92837111) ^ (Value.y*689287499) ^ (Value.z*283923481);
    return(Abs(Result));
}

#define RUINENGLASS_HASH_H
#endif
