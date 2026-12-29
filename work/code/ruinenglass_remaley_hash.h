#if !defined(RUINENGLASS_REMALEY_HASH_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

/********************************
        WHAT IS REMALEY HASH?
   ******************************

    // RESOURCE(mason remaley): https://gamesbymason.com/2020/03/30/symmetric-matrices/

    Logline: 2->1 Invertible Perfect Hash for Graph Adjacency List

    IMPORTANT: Details:

    - Input order agnostic (pairwise means swaps min to ensure ID is
      consistent), A is always the highest value (column major).
      Thus, simplifying the API.

    - Supports self-loop edges (diagonal of matrix), e.g. RemaleyHash(1, 1)

    - Supports null edges, e.g. RemaleyHash(1, 0)

    - Hash can be inverted to get the original row/col, when combined
      with a fixed array. The hash doesn't need to be saved, reverse
      the array's index (if you're filtering by type e.g. weight).

    - Avoids double dispatch problem i.e. updating edges between nodes
      usually means updating on both ends. Remaley hash stores a
      single edge as a number and updates both ends simultaneously by
      altering the number, O(n).

    - Same code for hash is used for interval overlap (animation timelines)

    IMPORTANT: How to use:

    - RemaleyHash(A, B);
      Typically, A, B are enums/types.

    - Later, can check an index's row/col via InvertRemaleyHash(Index);

    IMPORTANT: Where to use:

    - Narrative Simulation:
      = Map social NPC relationship web(s) e.g. Who knows who
      = Emotional matrix for narrative/story games
      = You may combine/nest all of the above!
        e.g. struct NarrativeRemaleyHashEdge { u32 SocialRelations; u32 EmotionMatrix; u32 FAVVE; }

    - Spatial connections between towns/cities (most 4x games/MMOs/Metroidvanias), 
    (for level design) if the player can access it from their locations.
    It could mean if a road should be procedurally generated or not.
    OR just as documentation like Breath of the Wild.
      = On a micro-scale, random generation of buildings/houses? E.g. should
      the kitchen be connected to the living room or not?

    - Correlation between different parameters (for procedural animation systems),
    maybe you want to cut down on the total number of parameters (to simplify).

    - Expand out settings e.g. [software render  render by Win GDI]
                               [opengl render    render by Opengl]

    - Collision response system handled differently for each type

    - Type knockout chart like in a tournament, to check if everyone beat each other

    - Pairwise Comparison Surveys, "what out of two options do you like more?"
      = Winrate
      = Probabilistic: Bayesian/Glicko/Trueskill ELO score in competitive games
      = Binary: If only one person votes

    - "Interval Overlap" for:
      = Timeline systems (12/24 hr clock in-game or animation timeline systems too!)
        point = within an hour
        interval = between hours
      = (For this game) Repligram numbers
        point = 1 number (priority)
        interval = 2 numbers (priorities)
        Convenience of auto swapping numbers around (lowest to highest)

    - Simple 3D modelling program?
      = InvertRemaleyHash(), then take vertices and rehash (with
      itself) e.g. RemaleyHash(2) to vertices without maintaining an
      edge list
*/

// NOTE(chowie): Guarantees both .x to be the smallest and .y the largest
internal u32
RemaleyHash(u16 A, u16 B)
{
    v2u Pair = {(u32)B, (u32)A}; // NOTE(chowie): In general, most will automatically write A > B
    if(A < B)
    {
        Swap(u32, Pair.a, Pair.b);
    }

    u32 Result = TriangleNumberMat(Pair);
    return(Result);
}

// NOTE(chowie): Pairwise diagonal
// #
// # #
// # # #
// # # A #
// # A # # #
// A # # # # #
internal u32
RemaleyHash(u16 A)
{
    u32 Result = TriangleNumberMat(A);
    return(Result);
}

// NOTE(chowie): Guarantees both .x to be the smallest and .y the largest
struct pairwise_index_result
{
    u16 Row;
    u16 Col;
};
internal pairwise_index_result
InvertRemaleyHash(u32 Ordinal)
{
    u16 Row = GetPairwiseRow16(Ordinal);
    u16 Pitch = (u16)TriangleNumber(Row); // STUDY(chowie): Neat way I found to handle 0th case without a clamp

    pairwise_index_result Result = {};
    Result.Row = Row;
    Result.Col = (u16)Ordinal - Pitch;
    return(Result);
}

internal b32
VerifyRemaleyHashIntegrity(u32 Source, u32 Copy)
{
    b32 Result = (Source == Copy);
    return(Result);
}

internal b32
VerifyEdgeIntegrity(u16 Source, u16 Copy)
{
    b32 Result = VerifyRemaleyHashIntegrity(Source, Copy);
    return(Result);
}

//
// Adjacency Matrix
//

// Makes a upside down L-shape of triangle numbers
// #
// A A
// # A #
// # A # #
// NOTE(chowie): To show the range/permutations?
// e.g. Anger has Anger-Null, Anger-Love, Anger-Indifferent, Anger-Hate,
// Anger-Anger, Anger-Stress, Anger-Calm ... etc
// NOTE(chowie): Searching is O(RowMax)
internal u32 *
GetRemaleyHashTableOppositeRowsByIndex(memory_arena *Arena, u16 Row, u32 PairwiseTableCount)
{
    u32 *Result = PushArray(Arena, u32, PairwiseTableCount);
    forN(u32, RemaleyHashIndex, PairwiseTableCount)
    {
        Result[RemaleyHashIndex] = RemaleyHash(Row, (u16)RemaleyHashIndex);
    }

    return(Result);
}

// NOTE(chowie): Random combination
internal u32
RandomRemaleyHashTableRow(random_series *Series, u16 Row, u32 PairwiseTableCount)
{
    u32 Result = RemaleyHash(Row, (u16)RandomBounds(Series, PairwiseTableCount));
    return(Result);
}

internal u32
SampleRemaleyHashTable(random_series *Series, u32 PairwiseTableCount)
{
    u32 Result = RemaleyHash((u16)RandomBounds(Series, PairwiseTableCount), (u16)RandomBounds(Series, PairwiseTableCount));
    return(Result);
}

internal u32
SampleRemaleyHashTableDiagonal(random_series *Series, u32 PairwiseTableCount)
{
    u32 Result = RemaleyHash((u16)RandomBounds(Series, PairwiseTableCount));
    return(Result);
}

internal b32
IsRowInRemaleyHash(u32 RemaleyHash, u16 SourceRow)
{
    b32 Result = false;
    pairwise_index_result Pairwise = InvertRemaleyHash(RemaleyHash);
    if((Pairwise.Row == SourceRow) || (Pairwise.Col == SourceRow))
    {
        Result = true;
    }

    return(Result);
}

// NOTE(chowie): How connected a community is
internal f32
RemaleyHashDensity(u32 EdgeCount, u32 MaxNodeCount)
{
    f32 Result = (f32)(EdgeCount/TriangleNumber(MaxNodeCount));
    return(Result);
}

// COULDDO(chowie): Is it possible to use Lerp()?
internal f32
RemaleyHashSparsity(u32 EdgeCount, u32 MaxNodeCount)
{
    f32 Result = 1.0f - (f32)(EdgeCount/TriangleNumber(MaxNodeCount));
    return(Result);
}

//
// #
// # #
// # # #
// # # # #_________ Sampling rect
// # # # #|#      |
// # # # #|# #    |
// # # # #|# # #  |
// # # # #|# # # #|
// TODO(chowie): This is incorrect
internal u32
SampleRemaleyHash(random_series *Series, rect2i Rect)
{
    u32 RowOffset = GetPairwiseRow32((u32)Rect.Min.x);
    u32 Bounds = TriangleNumber((u32)GetWidth(Rect));

    // NOTE(chowie): This 1D sampling works because of how
    // RemaleyHash is mapped to a triangle!
    u32 SampleEdge = RandomBounds(Series, Bounds);
    u32 Result = RowOffset + SampleEdge; // Sampled Triangle

    return(Result);
}

//
// Interval
// RESOURCE(): https://codeforces.com/blog/entry/98629
//

internal u32
RemaleyHashInterval(u16 A, u16 B)
{
    u32 Result = RemaleyHash(A, B);
    return(Result);
}

// NOTE(chowie): Interval is same as point
internal u32
RemaleyHashInterval(u16 A)
{
    u32 Result = RemaleyHash(A);
    return(Result);
}

internal pairwise_index_result
InvertRemaleyHashInterval(u32 A)
{
    pairwise_index_result Result = InvertRemaleyHash(A);
    return(Result);
}

internal b32
IsRemaleyHashIntervalPoint(u32 A)
{
    pairwise_index_result Pair = InvertRemaleyHash(A);
    b32 Result = (Pair.Row == Pair.Col);
    return(Result);
}

internal b32
RemaleyHashClosedIntervalsOverlap(v2u IntervalA, v2u IntervalB)
{
    b32 Result = ClosedIntervalsOverlap(IntervalA, IntervalB);
    return(Result);
}

internal b32
RemaleyHashHalfOpenIntervalsOverlap(v2u IntervalA, v2u IntervalB)
{
    b32 Result = HalfOpenIntervalsOverlap(IntervalA, IntervalB);
    return(Result);
}

internal b32
RemaleyHashPointInClosedInterval(u32 Point, v2u Interval)
{
    b32 Result = PointInClosedInterval(Point, Interval);
    return(Result);
}

internal b32
RemaleyHashPointInHalfOpenInterval(u32 Point, v2u Interval)
{
    b32 Result = PointInHalfOpenInterval(Point, Interval);
    return(Result);
}

internal v2u
MoveRemaleyHashInterval(u32 A, s32 Diff)
{
    pairwise_index_result Pair = InvertRemaleyHashInterval(A);
    v2u Result = V2U(Abs((s32)Pair.Row + Diff), Abs((s32)Pair.Col + Diff));
    return(Result);
}

internal v2u
AddRadiusRemaleyHashInterval(v2u Interval, s32 Diff)
{
    v2u Result = V2U(Abs((s32)Interval.Start - (s32)Diff), Abs((s32)Interval.End + (s32)Diff));
    return(Result);
}

internal v2u
SubRadiusRemaleyHashInterval(v2u Interval, s32 Diff)
{
    v2u Result = V2U(Abs((s32)Interval.Start + (s32)Diff), Abs((s32)Interval.End - (s32)Diff));
    return(Result);
}

// NOTE(chowie): Can extend/convert point into interval
internal v2u
OffsetRemaleyHashInterval(v2u Interval, v2s Diff)
{
    v2u Result = V2U(Abs((s32)Interval.Start + (s32)Diff.Start), Abs((s32)Interval.End + (s32)Diff.End));
    return(Result);
}

// NOTE(chowie): If can't combine, result = 0.
// NOTE(chowie): Even if half open interval, treat as closed interval for overlap
internal u32
JoinRemaleyHashIntervalsOverlap(u32 A, u32 B)
{
    u32 Result = 0;

    pairwise_index_result TestA = InvertRemaleyHashInterval(A);
    pairwise_index_result TestB = InvertRemaleyHashInterval(B);
    if(RemaleyHashClosedIntervalsOverlap(V2U((u32)TestA.Row, (u32)TestA.Col), V2U((u32)TestB.Row, (u32)TestB.Col)))
    {
        Result = RemaleyHashInterval(Min(TestA.Row, TestB.Row), Max(TestA.Col, TestB.Col));
    }

    return(Result);
}

// NOTE(chowie): Join regardless of overlap
internal u32
AbsJoinRemaleyHashInterval(u32 A, u32 B)
{
    pairwise_index_result TestA = InvertRemaleyHashInterval(A);
    pairwise_index_result TestB = InvertRemaleyHashInterval(B);

    u32 Result = RemaleyHashInterval(Min(TestA.Row, TestB.Row), Max(TestA.Col, TestB.Col));
    return(Result);
}

// NOTE(chowie): Inspired by 3D modelling programs, it drives me crazy
// I have to both merge, then weld as separate ops.
internal u32
WeldRemaleyHashIntervalOrJoinIfPossible(u32 A, u32 B, s32 Threshold)
{
    u32 Result = 0;

    pairwise_index_result TestA = InvertRemaleyHashInterval(A);
    pairwise_index_result TestB = InvertRemaleyHashInterval(B);
    if(RemaleyHashClosedIntervalsOverlap(AddRadiusRemaleyHashInterval(V2U((u32)TestA.Row, (u32)TestA.Col), Threshold),
                                         AddRadiusRemaleyHashInterval(V2U((u32)TestB.Row, (u32)TestB.Col), Threshold)))
    {
        Result = RemaleyHashInterval(Min(TestA.Row, TestB.Row), Max(TestA.Col, TestB.Col));
    }
    else if(SignOf(Threshold) == -1)
    {
        // NOTE(chowie): Join fallback if -tive weld threshold misses an obvious connection
        if(RemaleyHashClosedIntervalsOverlap(V2U((u32)TestA.Row, (u32)TestA.Col), V2U((u32)TestB.Row, (u32)TestB.Col)))
        {
            Result = RemaleyHashInterval(Min(TestA.Row, TestB.Row), Max(TestA.Col, TestB.Col));
        }
    }

    return(Result);
}

internal v2u
SplitRemaleyHashInterval(u32 Interval, u16 At)
{
    pairwise_index_result Pair = InvertRemaleyHashInterval(Interval);
    v2u Result = {RemaleyHashInterval(Pair.Row, At), RemaleyHashInterval(At, Pair.Col)};
    return(Result);
}

// NOTE(chowie): Deletes interval, keeping the point (or edge to
// vertices using 3D modelling analogy)
// NOTE(chowie): Also useful for Repligrams (2 max)
// - Splitting RemaleyHash(1,2) to two separate groups
// |-------------------------|
// | Index, RemaleyHash(1, 2)| Interval
// |-------------------------|
// | Index, RemaleyHash(0, 0)| Point
// |-------------------------|
//
//               |
//               v
// |-------------------------|
// | Index, RemaleyHash(2, 2)| Point
// |-------------------------|
// | Index, RemaleyHash(1, 1)| Point
// |-------------------------|
//
// From this: |---#######-----|
// To this:   |---#-----#-----|
internal v2u
SplitRemaleyHashIntervalToPoint(u32 A)
{
    pairwise_index_result Pair = InvertRemaleyHashInterval(A);
    v2u Result = {RemaleyHashInterval(Pair.Row), RemaleyHashInterval(Pair.Col)};
    return(Result);
}

// NOTE(chowie): Compare duration of hash
internal u32
RemaleyHashFinalInterval(u32 A, u32 B)
{
    u32 Result = Max(A, B);
    return(Result);
}

#define RUINENGLASS_REMALEY_HASH_H
#endif
