#if !defined(RUINENGLASS_RANDOM_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// IMPORTANT(chowie): Don't use a LUT (Lookup Table) for RNG, LUT are
// less favourable (for RNG) because it's a lot harder to fully SIMD.

//
// PCG
//

// RESOURCE(o'neill): https://www.pcg-random.org/download.html
// RESOURCE(): More complete PCG - https://gist.github.com/mmozeiko/1561361cd4105749f80bb0b9223e9db8
// RESOURCE(inigo quilez): https://iquilezles.org/articles/sfrand/
// STUDY(chowie): Passing in Series/Seed has benefits of
// multithreading, compared to C-standard rand(), one for each thread
// on the stack
#define PCG32_DEFAULT_MULTIPLIER 6364136223846793005ULL
#define PCG32_DEFAULT_INCREMENT  1442695040888963407ULL
struct random_series
{
    u64 State;
};

internal u32
PCG32Next(random_series *Series)
{
    u64 State = Series->State;
    Series->State = State*PCG32_DEFAULT_MULTIPLIER + PCG32_DEFAULT_INCREMENT;

    // XSH-RR
    u32 Value = (u32)((State ^ (State >> 18)) >> 27);
    int Rot = State >> 59;
    u32 Result = RotateRight(Value, Rot);
    return(Result);
}

internal u64
PCG32Next64(random_series *Series)
{
    u64 Value = PCG32Next(Series);
    Value <<= 32;
    Value |= PCG32Next(Series);
    return(Value);
}

internal void
RandomSeed(random_series *Series, u64 Seed)
{
    Series->State = 0ULL;
    PCG32Next(Series);
    Series->State += Seed;
    PCG32Next(Series);
}

internal void
PCG32Advance(random_series *Series, u64 Delta)
{
    u64 CurrentMult = PCG32_DEFAULT_MULTIPLIER;
    u64 CurrentInc  = PCG32_DEFAULT_INCREMENT;

    u64 AccMult = 1;
    u64 AccInc  = 0;
    while(Delta != 0)
    {
        if(Odd(Delta))
        {
            AccMult *= CurrentMult;
            AccInc = AccInc*CurrentMult + CurrentInc;
        }
        CurrentInc = (CurrentMult + 1)*CurrentInc;
        CurrentMult *= CurrentMult;
        Delta >>= 1;
    }

    Series->State = AccMult*Series->State + AccInc;
}

// RESOURCE(): https://www.johndcook.com/blog/2020/02/19/inverse-congruence-rng/
// RESOURCE(): https://www.johndcook.com/blog/2015/04/01/integration-by-darts/
// NOTE(chowie): Reasons why you might want to undo rng generation:
// - Alot of times for math equations e.g. for graphical effects in
//   shaders is a limiting factor to rewind is adding rng (this
//   removes it). This includes physics too.
// - Debugging becomes a lot easier
// - Generating stuff steps (e.g. in chunks) can be undone in steps,
//   can even reverse proc gen. Regenerate rng but continue to move
//   forward in time (if rng determined time).
// - Rewind an outcome e.g. a dice roll for a choice and take it
//   again, you can!
// - After reversing, you can advance to regenerate a different seed.
// Means you don't have to save the seed to go back. Good for proc gen!
// - Good for sampling rejection and Monte-carlo
// RESOURCE(): https://www.pcg-random.org/using-pcg-c.html
internal void
PCG32Backstep(random_series *Series, u32 Step = 1)
{
    PCG32Advance(Series, U64Max - Step);
}

// NOTE(chowie): [0, 1)
// NOTE(chowie): Backstep amount PCG32Backstep(&PCG, 1)
internal f32
RandomUnilateral(random_series *Series)
{
    u32 x = PCG32Next(Series);
    f32 Result = (f32)(s32)(x >> 8)*0x1.0p-24f;
    return(Result);
}

// RESOURCE(tyler glaiel): Mewgenics - https://www.youtube.com/watch?v=grY-1x7Z40k
// NOTE(chowie): Example usage, "if(RandomChance(Series, .75))"
internal b32
RandomChance(random_series *Series, f32 Threshold)
{
    b32 Result = false;
    f32 Check = RandomUnilateral(Series);
    if(RandomUnilateral(Series) <= Threshold)
    {
        Result = true;
    }

    return(Result);
}

// NOTE(chowie): [0, 1)
// NOTE(chowie): Backstep amount PCG32Backstep(&PCG, 1)
internal f64
RandomUnilateralF64(random_series *Series)
{
    u64 x = PCG32Next64(Series);
    f64 Result = (f64)(s64)(x >> 11)*0x1.0p-53;
    return(Result);
}

// NOTE(chowie): [0, 1]
// NOTE(chowie): Backstep amount PCG32Backstep(&PCG, 1)
internal f32
RandomUnilateralAlt(random_series *Series)
{
    f32 Result = (f32)(PCG32Next(Series) >> 1) / (U32Max >> 1);
    return(Result);
}

// RESOURCE(): https://stackoverflow.com/questions/2106503/pseudorandom-number-generator-exponential-distribution
// TODO(chowie): Double check this is correct
// NOTE(chowie): Not uniform!
internal f32
RandomExpUnilateral(random_series *Series, f32 Rate)
{
    f32 Result = Log((1.0f - RandomUnilateral(Series))/(-Rate));
    return(Result);
}

// RESOURCE: https://github.com/apple/swift/pull/39143
// NOTE(chowie): Lemire Uniform [0, n). No divisions, branchless
// NOTE(chowie): Backstep amount PCG32Backstep(&PCG, 2). Unlike most other functions are 1
internal u32
RandomBounds(random_series *Series, u32 Max)
{
    u64 A = (u64)Max*PCG32Next(Series);
    u64 B = (u32)A + (((u64)Max*PCG32Next(Series)) >> 32);
    u32 Result = (A >> 32) + (B >> 32);
    return(Result);
}

// NOTE: Binormal (-1 to 1) 
// NOTE(chowie): Backstep amount PCG32Backstep(&PCG, 1)
internal f32
RandomBilateral(random_series *Series)
{
    f32 Result = 2.0f*RandomUnilateral(Series) - 1.0f;
    return(Result);
}

// NOTE(chowie): [Min, Max)
// NOTE(chowie): Backstep amount PCG32Backstep(&PCG, 1)
internal u32
RandomBetween(random_series *Series, v2u Range)
{
    u32 Bound = Range.Max - Range.Min;
    // RESOURCE(): Fast Random Integer Generation in an Interval: https://arxiv.org/abs/1805.10941
    u64 m = (u64)PCG32Next(Series)*(u64)Bound;
    u32 l = (u32)m;

    if(l < Bound)
    {
        u32 t = -(s32)Bound % Bound;
        while(l < t)
        {
            m = (u64)PCG32Next(Series)*(u64)Bound;
            l = (u32)m;
        }
    }

    u32 Result = Range.Min + (u32)(m >> 32);
    return(Result);
}

// NOTE(chowie): Backstep amount PCG32Backstep(&PCG, 1)
internal f32
RandomBetween(random_series *Series, v2 Range)
{
    f32 Result = Lerp(Range.Min, RandomUnilateral(Series), Range.Max);
    return(Result);
}

// TODO(chowie): Larger memory window (passed as an array), 2 or 4
// indexes of storage?
internal u32
RandomBoundsNoRepeat1(random_series *Series, u32 Max, u32 Count)
{
    u32 Result = 0;
    u32 PrevIndex = Count;
    do
    {
        Result = RandomBounds(Series, Max);
    } while(PrevIndex == Result);

    return(Result);
}

internal u32
RandomBetweenNoRepeat1(random_series *Series, v2u Range, u32 Count)
{
    u32 Result = 0;
    u32 PrevIndex = Count;
    do
    {
        Result = RandomBetween(Series, Range);
    } while(PrevIndex == Result);

    return(Result);
}

// NOTE(chowie) How to use PCG:
// random_series PCG;
// RandomSeed(&PCG, 3);
// printf("Step 1. PCG: %u\n", PCG32Next(&PCG));
// printf("Step 2. PCG: %u\n", PCG32Next(&PCG));
// printf("Step 3. PCG: %u\n", PCG32Next(&PCG));
// PCG32Backstep(&PCG, 1);
// printf("Step 4. Backstepped PCG: %u\n", PCG32Next(&PCG));
// printf("Step 5. PCG: %u\n", PCG32Next(&PCG));

#define RUINENGLASS_RANDOM_H
#endif
