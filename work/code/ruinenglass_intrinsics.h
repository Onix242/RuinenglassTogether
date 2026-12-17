#if !defined(RUINENGLASS_INTRINSICS_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

internal s32
SignOf(s32 Value)
{
    s32 Result = (Value >= 0) ? 1 : -1;
    return(Result);
}

internal f32
SignOf(f32 Value)
{
    __m128 SignMask = _mm_set1_ps(-0.0f); // NOTE(chowie): -0.0f = 1 << 31
    __m128 One = _mm_set_ss(1.0f);
    __m128 SignBit = _mm_and_ps(_mm_set_ss(Value), SignMask);
    __m128 Combined = _mm_or_ps(One, SignBit);

    f32 Result = _mm_cvtss_f32(Combined);
    return(Result);
}

internal f64
SignOf(f64 Value)
{
    __m128d SignMask = _mm_set1_pd(-0.0f); // NOTE(chowie): -0.0f = 1 << 31
    __m128d One = _mm_set_sd(1.0f);
    __m128d SignBit = _mm_and_pd(_mm_set_sd(Value), SignMask);
    __m128d Combined = _mm_or_pd(One, SignBit);

    f64 Result = _mm_cvtsd_f64(Combined);
    return(Result);
}

// RESOURCE(wychmaster): https://stackoverflow.com/questions/57870896/writing-a-portable-sse-avx-version-of-stdcopysign
// RESOURCE(theowl84): Same technique using andnot to negate can be observed here - http://fastcpp.blogspot.com/2011/03/changing-sign-of-float-values-using-sse.html
internal f32
CopySign(f32 Sign, f32 Value)
{
    __m128 SignMask = _mm_set1_ps(-0.0f);
    __m128 ExtractSign = _mm_and_ps(_mm_set_ss(Sign), SignMask);
    __m128 ExtractValue = _mm_andnot_ps(SignMask, _mm_set_ss(Value)); // STUDY(chowie): Equivalent of Abs(Value)

    f32 Result = _mm_cvtss_f32(_mm_or_ps(ExtractSign, ExtractValue));
    return(Result);
}

internal f32
Sqrt(f32 F32)
{
    f32 Result = _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(F32)));
    return(Result);
}

internal f64
Sqrt(f64 F64)
{
    f64 Result = _mm_cvtsd_f64(_mm_sqrt_pd(_mm_set_sd(F64)));
    return(Result);
}

// RESOURCE(martins): https://handmade.network/forums/t/6940-understanding_basic_simd#21153
// RESOURCE(cbloom): http://cbloomrants.blogspot.com/2010/11/11-20-10-function-approximation-by_20.html
// NOTE(chowie): 1/sqrt(x), replaces normalising vectors
internal f32
InvSqrt(f32 F32)
{
    __m128 Half = _mm_set1_ps(0.5f);
    __m128 Three = _mm_set1_ps(3.0f);
    __m128 Value = _mm_set_ss(F32);
    __m128 Rsqrt = _mm_rsqrt_ss(Value);

    // NOTE(chowie): Newton's
    __m128 Temp = _mm_mul_ps(_mm_mul_ps(Value, Rsqrt), Rsqrt);
    Rsqrt = _mm_mul_ps(_mm_mul_ps(Half, Rsqrt), _mm_sub_ps(Three, Temp));

    f32 Result = _mm_cvtss_f32(Rsqrt);
    return(Result);
}

// RESOURCE(norbert): https://stackoverflow.com/questions/5508628/how-to-absolute-2-double-or-4-floats-using-sse-instruction-set-up-to-sse4
internal f32
Abs(f32 F32)
{
    __m128 SignMask = _mm_set1_ps(-0.0f); // NOTE(chowie): -0.0f = 1 << 31
    __m128 ExtractValue = _mm_andnot_ps(SignMask, _mm_set_ss(F32));

    f32 Result = _mm_cvtss_f32(ExtractValue);
    return(Result);
}

// RESOURCE(brumme): https://bits.stephan-brumme.com/absInteger.html
internal s32
Abs(s32 S32)
{
    s32 Shift = S32 >> 31;
    s32 Result = (S32 ^ Shift) - Shift; // NOTE(chowie) s32 Result = (Value < 0) ? -Value : Value;
    return(Result);
}

// RESOURCE(wojciech mula): http://0x80.pl/notesen/2018-03-11-sse-abs-unsigned.html
// NOTE(from mula): Maximum(A - B, 0); saturated arithmetic. Clamps to
// zero if subtraction is negative. Calculates two saturated
// subtracts, one for A - B and B - A; merge them with bitwise or.
// It's safe, because one of the subtract results is zero.
internal u32
AbsDifferenceClampAboveZero(u32 A, u32 B)
{
    __m128i NewA = _mm_set1_epi32((s32)A);
    __m128i NewB = _mm_set1_epi32((s32)B);
    __m128i AB = _mm_subs_epu8(NewA, NewB);
    __m128i BA = _mm_subs_epu8(NewB, NewA);

    __m128i Result = _mm_or_si128(AB, BA);
    return((u32)_mm_extract_epi8(Result, 0));
}

internal u32
RotateLeft(u32 Value, s32 Amount)
{
#if COMPILER_MSVC
    u32 Result = _rotl(Value, Amount);
#else
    // TODO(chowie): Port to other compiler platforms
    Amount &= 31;
    u32 Result = ((Value << Amount) | (Value >> (32 - Amount)));
#endif

    return(Result);
}

internal u32
RotateRight(u32 Value, s32 Amount)
{
#if COMPILER_MSVC
    u32 Result = _rotr(Value, Amount);
#else
    // TODO(chowie): Port to other compiler platforms
    Amount &= 31;
    u32 Result = ((Value >> Amount) | (Value << (32 - Amount)));
#endif

    return(Result);
}

// NOTE(chowie): SSE4.1
internal f32
Round(f32 F32)
{
    f32 Result = _mm_cvtss_f32(_mm_round_ss(_mm_setzero_ps(), _mm_set_ss(F32),
                                            (_MM_FROUND_TO_NEAREST_INT |_MM_FROUND_NO_EXC)));
    return(Result);
}

internal v2
Round(v2 Value)
{
    v2 Result = {Round(Value.x), Round(Value.y)};
    return(Result);
}

internal s32
RoundF32ToS32(f32 F32)
{
    s32 Result = _mm_cvtss_si32(_mm_set_ss(F32));
    return(Result);
}

internal u32
RoundF32ToU32(f32 F32)
{
    u32 Result = (u32)_mm_cvtss_si32(_mm_set_ss(F32));
    return(Result);
}

// NOTE(chowie): SSE 4.1
internal f32
Floor(f32 F32)
{
    f32 Result = _mm_cvtss_f32(_mm_floor_ss(_mm_setzero_ps(), _mm_set_ss(F32)));
    return(Result);
}

// NOTE(chowie): This has better compability than converting floor positive to f64
internal f64
Floor(f64 F64)
{
    f64 Result = _mm_cvtsd_f64(_mm_floor_sd(_mm_setzero_pd(), _mm_set_sd(F64)));
    return(Result);
}

// NOTE(chowie): Floor for non-negative values, only [0 .. +2147483648) range.
internal f32
FloorPositive(f32 F32)
{
    Assert(SignOf(F32) == 1.0f);
    f32 Result = _mm_cvtss_f32(_mm_cvtepi32_ps(_mm_cvttps_epi32(_mm_set_ss(F32))));
    return(Result);
}

internal f64
FloorPositive(f64 F64)
{
    Assert(SignOf(F64) == 1.0f);
    f64 Result = _mm_cvtsd_f64(_mm_cvtepi64_pd(_mm_cvttpd_epi64(_mm_set_sd(F64))));
    return(Result);
}

internal s32
FloorF32ToS32(f32 F32)
{
    s32 Result = (s32)Floor(F32);
    return(Result);
}

internal u32
FloorF32ToU32(f32 F32)
{
    u32 Result = (u32)FloorPositive(F32);
    return(Result);
}

internal u16
FloorF32ToU16(f32 F32)
{
    u16 Result = (u16)FloorPositive(F32);
    return(Result);
}

internal u64
FloorF64ToU64(f64 F64)
{
    u64 Result = (u64)Floor(F64);
    return(Result);
}

internal f32
Ceil(f32 F32)
{
    f32 Result = _mm_cvtss_f32(_mm_ceil_ss(_mm_setzero_ps(), _mm_set_ss(F32)));
    return(Result);
}

internal s32
CeilF32ToS32(f32 F32)
{
    s32 Result = _mm_cvtss_si32(_mm_ceil_ss(_mm_setzero_ps(), _mm_set_ss(F32)));
    return(Result);
}

internal s32
TruncF32ToS32(f32 F32)
{
    s32 Result = (s32)F32;
    return(Result);
}

internal u32
SafeTruncU64(u64 Value)
{
    Assert(Value <= U64Max);
    u32 Result = (u32)Value;
    return(Result);
}

internal u32
SafeTruncU32(u64 Value)
{
    Assert(Value <= U32Max);
    u32 Result = (u32)Value;
    return(Result);
}

internal u16
SafeTruncU16(u32 Value)
{
    Assert(Value <= U16Max);
    u16 Result = (u16)Value;
    return(Result);
}

internal u8
SafeTruncU8(u64 Value)
{
    Assert(Value <= U8Max);
    u8 Result = (u8)Value;
    return(Result);
}

// NOTE(chowie): Exact same as modf
internal f32
Fract(f32 F32)
{
    f32 Result = (F32 - Floor(F32));
    return(Result);
}

internal f32
FractPositive(f32 F32)
{
    f32 Result = (F32 - FloorPositive(F32));
    return(Result);
}

internal f64
FractPositive(f64 F64)
{
    f64 Result = (F64 - FloorPositive(F64));
    return(Result);
}

internal b32
IsInteger(f32 F32)
{
    b32 Result = (Fract(F32) == 0.0f);
    return(Result);
}

internal b32
IsIntegerPositive(f32 F32)
{
    b32 Result = (FractPositive(F32) == 0.0f);
    return(Result);
}

internal b32
IsIntegerPositive(f64 F64)
{
    b32 Result = (FractPositive(F64) == 0.0f);
    return(Result);
}

// RESOURCE(): FMA improvements - https://momentsingraphics.de/FMA.html
// NOTE(chowie): Requires AVX, otherwise use _mm_add and _mm_sub if unsure about the architecture
// f32 Result = fmaf(MultA, MultB, AddValue);
// NOTE(chowie): "A x B + C". A hidden benefit of fma is that it only rounds once (at the end).
// A * B is maintained with enough accuracy, by the time that C is added, it's much closer to the result of A * B + C.
// NOTE(chowie): DifferenceOfProducts multiplying by a power of 2 is exact to IEEE, Quadratic Formula = DifferenceOfProducts(b, b, 4 * a, c)
internal f32
Fma(f32 A, f32 B, f32 Add)
{
    f32 Result = _mm_cvtss_f32(_mm_fmadd_ss(_mm_set_ss(A), _mm_set_ss(B), _mm_set_ss(Add)));
    return(Result);
}

internal f32
Fnms(f32 A, f32 B, f32 Add)
{
    f32 Result = _mm_cvtss_f32(_mm_fnmadd_ss(_mm_set_ss(A), _mm_set_ss(B), _mm_set_ss(Add)));
    return(Result);
}

// RESOURCE(pharr): https://pharr.org/matt/blog/2019/11/03/difference-of-floats
// RESOURCE(njuffa): https://stackoverflow.com/questions/63665010/accurate-floating-point-computation-of-the-sum-and-difference-of-two-products
// RESOURCE(njuffa): https://stackoverflow.com/questions/49191477/companion-to-hypot/58511178#58511178
// NOTE(chowie): A*B - C*D for better accuracy; avoids catatrophic cancellation (high precision calculations without needing to convert to r64)
// TODO(chowie): Convert this to SIMD?
// TODO(chowie): Also use this for quadratic discriminant, 2x2 matrix etc...
internal f32
DifferenceOfProducts(f32 A, f32 B, f32 C, f32 D)
{
    f32 Mult = C*D;
    f32 Error = Fma(-C, D, Mult);
    f32 Difference = Fma(A, B, -Mult);

    f32 Result = Difference + Error;
    return(Result);
}

// NOTE(chowie): A*B + C*D
internal f32
SumOfProducts(f32 A, f32 B, f32 C, f32 D)
{
    f32 Mult = C*D;
    f32 Error = Fma(C, -D, Mult);
    f32 Difference = Fma(A, B, Mult);

    f32 Result = Difference - Error;
    return(Result);
}

struct bitscan_result
{
    b32 Found;
    u32 Index;
};
internal bitscan_result
Ctz(u32 Value)
{
    bitscan_result Result = {};

#if COMPILER_MSVC
    Result.Found = _BitScanForward((unsigned long *)&Result.Index, Value);
#else
    foreachN(u32, Test, 32)
    {
        if(Value & (1 << Test))
        {
            Result.Index = Test;
            Result.Found = true;
            break;
        }
    }
#endif

    return(Result);
}

internal bitscan_result
Clz(u32 Value)
{
    bitscan_result Result = {};

#if COMPILER_MSVC
    Result.Found = _BitScanReverse((unsigned long *)&Result.Index, Value);
#else
    for(u32 Test = 32;
        Test > 32;
        --Test)
    {
        if(Value & (1 << (Test - 1)))
        {
            Result.Index = Test - 1;
            Result.Found = true;
            break;
        }
    }
#endif

    return(Result);
}

//
//
//

// RESOURCE: https://web.archive.org/web/20211023131624/https://lolengine.net/blog/2012/4/3/beyond-de-bruijn
// RESOURCE: https://web.archive.org/web/20210724051712/https://lolengine.net/attachment/blog/2012/4/3/beyond-de-bruijn/debruijn.cpp
// NOTE(chowie): Beyond De Bruijn: fast binary logarithm of a 10-bit number
// STUDY(chowie): Computing the binary logarithm is
// equivalent to knowing the position of the highest order set
// bit. For instance, log2(0x1) is 0 and log2(0x100) is 8.
// TODO(chowie): Use for mipmapping?
global s32 MagicTable[16] = 
{
    0, 1, 2, 8, -1, 3, 5, 9, 9, 7, 4, -1, 6, -1, -1, -1,
};
internal s32
Log2(u32 Value)
{
    Value |= Value >> 1;
    Value |= Value >> 2;
    Value |= Value >> 4;
    s32 Result = MagicTable[(u32)(Value * 0x5a1a1a2u) >> 28];
    return(Result);
}

// RESOURCE(): Includes other math functions - https://github.com/romeric/fastapprox/tree/master/fastapprox/src

// TODO(chowie): Do I need 64-bit versions?
// RESOURCE(ankerl): http://martin.ankerl.com/2007/10/04/optimized-pow-approximation-for-java-and-c-c/
// RESOURCE(ekmett): https://github.com/ekmett/approximate/blob/master/cbits/fast.c
// NOTE(from ekmett): These can be _quite_ inaccurate. ~20% in many cases, but being much faster (~7x) may
// * permit more loop iterations of tuning algorithms that only need approximate powers.
// NOTE(chowie): Exp must be between -700 to 700
union rational_approx
{
    f32 f;
    s32 x;
};
internal f32
Exp(f32 Value)
{
    rational_approx Exp;
    Exp.x = (s32)(12102203*Value + 1064866805);
    return(Exp.f);
}

internal f32
Log(f32 Value)
{
    rational_approx Log = { Value };
    f32 Result = (Log.x - 1064866805)*8.262958405176314e-8f; /* 1 / 12102203.0; */
    return(Result);
}

// RESOURCE(): https://www.johndcook.com/blog/2025/06/24/log-ish/
// "I could see how this could be very handy. Often you want something
// like a logarithmic scale, not for the exact properties of the
// logarithm but because it brings big numbers closer in. And for big
// values of x there's little difference between log(x) vs log(1 + x).
//
// The function above is linear near the origin, literally linear for
// negative values and approximately linear for small positive values.
//
// I've occasionally needed something like a log scale, but one that
// would handle values that dip below zero. This transformation would
// be good for that. If data were equally far above and below zero,
// I'd use something like arctangent instead."
// STUDY(chowie): This is how you 'patch functions together' with a mediocre fit
// IMPORTANT(chowie): Beware these functions have a slight bump at the
// transition point, 0!
// f(x) = { log(1 + x) if x > 0
//        { x          if x <= 0
internal f32
Logish(f32 Value)
{
    f32 Result = Value;
    if(Value > 0)
    {
        Result = Log(1 + Value);
    }
    return(Result);
}

// TODO(chowie): Use this for smoothing + lerp for mountain gen not perlin
// noise or erosion https://www.youtube.com/watch?v=gsJHzBTPG0Y
// NOTE(chowie): This is more effective "1 + 1/(1 + x)"
internal f32
LogishPos(f32 Value)
{
    f32 Result = Log(1 + Value);
    return(Result);
}

// NOTE(chowie): This is basically "1 + 1/(1 + x)" if you only care about f32 0-1
internal f32
LogishPosCheap(f32 Value)
{
    f32 Result = Value - (Value*Value)/2;
    return(Result);
}

// NOTE(chowie): This is more effective "1/(1 + x)"
internal f32
InvLogishPos(f32 Value)
{
    f32 Result = 1 - Log(Value);
    return(Result);
}

// NOTE(chowie): This is basically "1/(1 + x)" if you only care about f32 0-1
internal f32
InvLogishPosCheap(f32 Value)
{
    f32 Result = 1 - Value + (Value*Value)/2;
    return(Result);
}

// RESOURCE(mineiro): https://web.archive.org/web/20150113003634/http://fastapprox.googlecode.com/svn/trunk/fastapprox/src/fastonebigheader.h
// TODO(chowie): Trig? Lambert?
internal f32
Lgamma(f32 Value)
{
    f32 Result = -0.0810614667f - Value - Log(Value) + (0.5f + Value)*Log(1.0f + Value);
    return(Result);
}

// RESOURCE(): https://www.johndcook.com/blog/tag/neural-networks/
// NOTE(chowie): Also called "logistic function" or "s-curve", similar to tanh(x*k)
internal f32
Sigmoid(f32 Value)
{
    f32 Result = 1/(1 + Exp(-Value));
    return(Result);
}

// NOTE(chowie): Comparable to C-standard pow. There was a "more
// precise" version but this was more precise for the circle. I assume
// because of FMA rounding at the end (instead of after each math
// op). See my notes of Fma instruction.
internal f32
Pow(f32 A, f32 B)
{
    rational_approx Pow = { A };
    Pow.x = (s32)(B*(Pow.x - 1064866805) + 1064866805);
    return(Pow.f);
}

global u8
PowiHighestBitSet[] =
{
    0, 1, 2, 2, 3, 3, 3, 3,
    4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5,
    6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 255, // NOTE(from orlp): Anything past 63 overflows with base > 1
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255,
};
// RESOURCE(orlp): https://stackoverflow.com/questions/101439/the-most-efficient-way-to-implement-an-integer-based-power-function-powint-int
// RESOURCE(orlp): https://gist.github.com/orlp/3551590
// IMPORTANT(chowie): Must pass in s32, s64 is to not overflow for 16^8
internal s64
Powi(s64 Base, u8 Exp)
{
    // NOTE(from orlp): Use 255 as an overflow/underflow marker
    Assert(Exp && (PowiHighestBitSet[Exp] != 255));

    s64 Result = 1;
    switch(PowiHighestBitSet[Exp])
    {
        // STUDY(chowie): Cascades down
        case 6:
        {
            if(Odd(Exp))
            {
                Result *= Base;
            }
            Exp >>= 1;
            Base *= Base;
        }
        case 5:
        {
            if(Odd(Exp))
            {
                Result *= Base;
            }
            Exp >>= 1;
            Base *= Base;
        }
        case 4:
        {
            if(Odd(Exp))
            {
                Result *= Base;
            }
            Exp >>= 1;
            Base *= Base;
        }
        case 3:
        {
            if(Odd(Exp))
            {
                Result *= Base;
            }
            Exp >>= 1;
            Base *= Base;
        }
        case 2:
        {
            if(Odd(Exp))
            {
                Result *= Base;
            }
            Exp >>= 1;
            Base *= Base;
        }
        case 1:
        {
            if(Odd(Exp))
            {
                Result *= Base;
            }
        }
    }

    return(Result);
}        

// RESOURCE: https://www.evanmiller.org/mathematical-hacker.html
// NOTE(chowie): Original article has lround
internal u32
Fibonacci(u32 Value)
{
    u32 Result = RoundF32ToU32((Pow(0.5f + 0.5f*Sqrt(5.0f), (f32)Value) - 
                                Pow(0.5f - 0.5f*Sqrt(5.0f), (f32)Value)) / 
                                Sqrt(5.0f));
    return(Result);
}

internal u32
Factorial(u32 Value)
{
    u32 Result = RoundF32ToU32(Exp(Lgamma((f32)Value + 1)));
    return(Result);
}

//
// TODO(chowie): Remove math.h
//

#include "math.h"

internal f32
Sin(f32 Angle)
{
    f32 Result = sinf(Angle);
    return(Result);
}

internal f32
Cos(f32 Angle)
{
    f32 Result = cosf(Angle);
    return(Result);
}

internal f32
ASin(f32 Angle)
{
    f32 Result = asinf(Angle);
    return(Result);
}

internal f32
ACos(f32 Angle)
{
    f32 Result = acosf(Angle);
    return(Result);
}

internal f32
ATan(f32 Angle)
{
    f32 Result = atanf(Angle);
    return(Result);
}

internal f32
ATan2(f32 Y, f32 X)
{
    f32 Result = atan2f(Y, X);
    return(Result);
}

#define RUINENGLASS_INTRINSICS_H
#endif
