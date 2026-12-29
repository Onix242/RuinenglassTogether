/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "ruinenglass_graph.h"

internal uniform_graph *
InitUniformGraph(memory_arena *Arena, s16 NodeMax, sym64 ID)
{
    uniform_graph *Result = PushStruct(Arena, uniform_graph);
    Result->EdgeTable = PushArray(Arena, uniform_edge, PAIRWISE_TABLE_MAX(NodeMax));
    Result->NodeMax = NodeMax;
    Result->ID = ID;

    return(Result);
}

internal weighted_graph *
InitWeightedGraph(memory_arena *Arena, s16 NodeMax, sym64 ID)
{
    weighted_graph *Result = PushStruct(Arena, weighted_graph);
    Result->EdgeTable = PushArray(Arena, weighted_edge, PAIRWISE_TABLE_MAX(NodeMax));
    Result->NodeMax = NodeMax;
    Result->ID = ID;

    return(Result);
}

internal void
SetEdge(uniform_graph *Graph, u16 A, u16 B)
{
    u32 EdgeIndex = RemaleyHash(A, B);
    if(Graph->EdgeTable[EdgeIndex].IsValid == 0) { ++Graph->EdgeCount; }

    Graph->EdgeTable[EdgeIndex].IsValid = true;
}

internal void
SetEdge(weighted_graph *Graph, u16 A, u16 B, f32 Cost = 1.0f)
{
    u32 EdgeIndex = RemaleyHash(A, B);
    if(Graph->EdgeTable[EdgeIndex].Cost == 0.0f) { ++Graph->EdgeCount; }

    Graph->EdgeTable[EdgeIndex].Cost = Cost;
}

internal void
RecostEdge(weighted_graph *Graph, fairmath_op Op, u32 Index, f32 Delta,
           fairmath_stat_outcome StatOutcome = StatOutcome_Punchy)
{
    if(Graph->EdgeTable[Index].Cost != 0.0f)
    {
        fairmath NewCost = FairmathOpPercent(Op, V2(Graph->EdgeTable[Index].Cost, Delta), StatOutcome);
        Graph->EdgeTable[Index] = { NewCost.Norm.t };
    }
}

internal void
RecostEdge(weighted_graph *Graph, fairmath_op Op, u16 A, u16 B, f32 Delta,
           fairmath_stat_outcome StatOutcome = StatOutcome_Punchy)
{
    RecostEdge(Graph, Op, RemaleyHash(A, B), Delta, StatOutcome);
}

// RESOURCE: https://www.johndcook.com/blog/2025/06/24/log-ish/
// NOTE(chowie): Logish compresses high values to lower, pulls
// extreme lower numbers higher, e.g. expect base 1% -> 7%.
// NOTE(chowie): Think of a stealth game or action game.
// You make the cost of going to difficult to get spots high.
// In the middle of the game, it starts to cost less.
internal void
RecostEdgeLogish(weighted_graph *Graph, u32 Index)
{
    if(Graph->EdgeTable[Index].Cost != 0.0f)
    {
        f32 Log = LogishPos(Clamp01MapToRange(0, Graph->EdgeTable[Index].Cost, 100));
        f32 Rounded = Clamp(1, Round(100.0f*Log), 100);
        Graph->EdgeTable[Index] = { Rounded };
    }
}

internal void
RecostEdgeLogish(weighted_graph *Graph, u16 A, u16 B)
{
    RecostEdgeLogish(Graph, RemaleyHash(A, B));
}

internal void
RecostAllEdgesLogish(weighted_graph *Graph)
{
    for(s16 EdgeIndex = 0;
        (EdgeIndex < PAIRWISE_TABLE_MAX(Graph->NodeMax)) && (Graph->EdgeCount != 0);
        ++EdgeIndex)
    {
        RecostEdgeLogish(Graph, EdgeIndex);
    }
}

// TODO: SetEdge + Distance sqrt() if save x,y,z of nodes
// TODO: Sqrt() Distance as a heuristic/evaluation function

internal void
ClearEdge(uniform_graph *Graph, u32 Index)
{
    if(Graph->EdgeTable[Index].IsValid == 1)
    {
        Graph->EdgeTable[Index] = {};
        --Graph->EdgeCount;
    }
}

internal void
ClearEdge(uniform_graph *Graph, u16 A, u16 B)
{
    ClearEdge(Graph, RemaleyHash(A, B));
}

internal void
ClearEdge(weighted_graph *Graph, u32 Index)
{
    if(Graph->EdgeTable[Index].Cost != 0.0f)
    {
        Graph->EdgeTable[Index] = {};
        --Graph->EdgeCount;
    }
}

internal void
ClearEdge(weighted_graph *Graph, u16 A, u16 B)
{
    ClearEdge(Graph, RemaleyHash(A, B));
}

internal void
ClearNeighbourEdges(uniform_graph *Graph, u16 Row)
{
    forN(s16, EdgeIndex, Graph->NodeMax)
    {
        u32 NeighbourIndex = RemaleyHash(Row, (u16)EdgeIndex);
        ClearEdge(Graph, NeighbourIndex);
    }
}

internal void
ClearNeighbourEdges(weighted_graph *Graph, u16 Row)
{
    forN(s16, EdgeIndex, Graph->NodeMax)
    {
        u32 NeighbourIndex = RemaleyHash(Row, (u16)EdgeIndex);
        ClearEdge(Graph, NeighbourIndex);
    }
}

// COULDDO(chowie): Make a check for Disconnected() graphs?
internal uniform_path *
GetNeighbours(memory_arena *Arena, uniform_graph *Graph, u16 Row)
{
    uniform_path *Result = PushStruct(Arena, uniform_path);
    Result->Nodes = PushArray(Arena, u16, Graph->NodeMax);
    Result->Connections = 0;

    forN(s16, EdgeIndex, Graph->NodeMax)
    {
        u32 NeighbourIndex = RemaleyHash(Row, (u16)EdgeIndex);
        if(Graph->EdgeTable[NeighbourIndex].IsValid == 1)
        {
            Result->Nodes[Result->Connections] = EdgeIndex;
            ++Result->Connections;
        }
    }

    return(Result);
}

internal weighted_path *
GetNeighbours(memory_arena *Arena, weighted_graph *Graph, u16 Row)
{
    weighted_path *Result = PushStruct(Arena, weighted_path);
    Result->Nodes = PushArray(Arena, s16, Graph->NodeMax);
    Result->Connections = 0;

    forN(s16, EdgeIndex, Graph->NodeMax)
    {
        u32 NeighbourIndex = RemaleyHash(Row, (u16)EdgeIndex);
        if(Graph->EdgeTable[NeighbourIndex].Cost != 0.0f)
        {
            Result->Nodes[Result->Connections] = EdgeIndex;
            ++Result->Connections;
        }
    }

    return(Result);
}

//
// Pathfinding Algorithms
//

// RESOURCE(): https://zdimension.fr/everyone-gets-bidirectional-bfs-wrong/
internal void
GetPathBidirectionalBFS(uniform_graph *Graph, s32 Source, s32 Dest, uniform_path *OutPath,
                        s32 *QueueForward,  s32 *QueueBackward, s32 *NextQueue,
                        s32 *ParentForward, s32 *ParentBackward)
{
    Assert(Source != Dest);

    // NOTE: -1 = unvisited, -2 = root (Source or Dest)
    forN(s32, i, Graph->NodeMax)
    {
        ParentForward[i] = -1;
        ParentBackward[i] = -1;
    }

    s32 ForwardCount = 0;
    s32 BackwardCount = 0;
    QueueForward[ForwardCount++] = Source;
    ParentForward[Source] = -2;

    QueueBackward[BackwardCount++] = Dest;
    ParentBackward[Dest] = -2;

    s32 MeetNode = -1;

    while(ForwardCount > 0 && BackwardCount > 0)
    {
        // NOTE: Always expand the smaller frontier
        s32 *CurrQueue = QueueForward;
        s32 *CurrCount = &ForwardCount;
        s32 *CurrParent = ParentForward;
        s32 *OtherParent = ParentBackward;

        if(ForwardCount > BackwardCount)
        {
            CurrQueue = QueueBackward;
            CurrCount = &BackwardCount;
            CurrParent = ParentBackward;
            OtherParent = ParentForward;
        }

        s32 NextCount = 0;
        forN(s32, CurrIndex, *CurrCount)
        {
            s32 u = CurrQueue[CurrIndex];

            forN(s32, v, Graph->NodeMax)
            {
                // COULDDO: Do more with neighbour index?
                u32 EdgeIndex = RemaleyHash((u16)u, (u16)v);
                if(Graph->EdgeTable[EdgeIndex].IsValid == 1)
                {
                    // NOTE: Frontiers meet: v was already
                    // visited by the opposite search
                    if(OtherParent[v] != -1)
                    {
                        if(CurrParent[v] == -1)
                        {
                            CurrParent[v] = u;
                        }

                        MeetNode = v;
                        break;
                    }

                    if(CurrParent[v] == -1)
                    {
                        CurrParent[v] = u;
                        NextQueue[NextCount++] = v;
                    }
                }
            }

            if(MeetNode != -1) break;
        }

        if(MeetNode != -1) break;

        forN(s32, i, NextCount)
        {
            CurrQueue[i] = NextQueue[i];
        }

        *CurrCount = NextCount;
    }

    s16 PathLen = 0;
    if(MeetNode != -1) // NOTE: No path exists
    {
        // NOTE: 1. Walk backward from MeetNode to Source
        for(s32 Curr = MeetNode;
            Curr != -2;
            Curr = ParentForward[Curr])
        {
            OutPath->Path[PathLen++] = (s16)Curr;
        }

        // NOTE: Reverse the first half so it's Source -> ... -> MeetNode
        forN(s16, i, PathLen / 2)
        {
            Swap(s16, OutPath->Path[i], OutPath->Path[PathLen - 1 - i]);
        }

        // NOTE: 2. Walk forward from ParentBackward[MeetNode] to Dest
        for(s32 Curr = ParentBackward[MeetNode];
            Curr != -2;
            Curr = ParentBackward[Curr])
        {
            OutPath->Path[PathLen++] = (s16)Curr;
        }
    }

    OutPath->Distance = PathLen;
}

internal void
GetPath(memory_arena *Arena, uniform_graph *Graph, uniform_path *Path,
        s32 Source, s32 Dest)
{
    s32 *QueueForward = PushArray(Arena, s32, Graph->NodeMax);
    s32 *QueueBackward = PushArray(Arena, s32, Graph->NodeMax);
    s32 *NextQueue = PushArray(Arena, s32, Graph->NodeMax);
    s32 *ParentForward = PushArray(Arena, s32, Graph->NodeMax);
    s32 *ParentBackward = PushArray(Arena, s32, Graph->NodeMax);

    GetPathBidirectionalBFS(Graph, top_royalty, top_revolt, Path,
                            QueueForward, QueueBackward, NextQueue,
                            ParentForward, ParentBackward);
}

internal void
RelaxEdge(s32 u, s32 v, f32 Cost, min_heap_node *CurrHeap, s32 *CurrCount, f32 *CurrCost,
          f32 *OtherCost, s32 *CurrParent, b32 *CurrSettled, f32 *BestCost, s32 *MeetNode)
{
    if(CurrSettled[v] || (Cost == F32Max)) { return; }

    // NOTE: Cost to reach v from u with cost applied
    f32 NewCost = CurrCost[u] + Cost;
    if(NewCost < CurrCost[v])
    {
        CurrCost[v] = NewCost;
        CurrParent[v] = u;
        HeapPush(CurrHeap, CurrCount, v, NewCost);

        // NOTE: Has the opposite search reached v
        if(OtherCost[v] < F32Max)
        {
            f32 Total = NewCost + OtherCost[v];
            if(Total < *BestCost)
            {
                *BestCost = Total;
                *MeetNode = v;
            }
        }
    }
}

internal void
GetPathBidirectionalDijkstra(weighted_graph *Graph, s32 Source, s32 Dest, weighted_path *OutPath,
                             min_heap_node *HeapForward, min_heap_node *HeapBackward,
                             f32 *CostForward, f32 *CostBackward,
                             s32 *ParentForward, s32 *ParentBackward,
                             b32 *SettledForward, b32 *SettledBackward)
{
    Assert(Source != Dest);

    forN(s16, i, Graph->NodeMax)
    {
        CostForward[i] = F32Max;
        CostBackward[i] = F32Max;
        ParentForward[i] = -1;
        ParentBackward[i] = -1;
        SettledForward[i] = 0;
        SettledBackward[i] = 0;
    }

    s32 ForwardCount = 0;
    s32 BackwardCount = 0;
    CostForward[Source] = 0.0f;
    HeapPush(HeapForward, &ForwardCount, Source, 0.0f);

    CostBackward[Dest] = 0.0f;
    HeapPush(HeapBackward, &BackwardCount, Dest, 0.0f);

    f32 BestCost = F32Max;
    s32 MeetNode = -1;

    while(ForwardCount > 0 && BackwardCount > 0)
    {
        if(HeapForward[0].Cost + HeapBackward[0].Cost >= BestCost) { break; }

        min_heap_node *CurrHeap = HeapForward;
        s32 *CurrCount = &ForwardCount;
        f32 *CurrCost = CostForward;
        f32 *OtherCost = CostBackward;
        s32 *CurrParent = ParentForward;
        b32 *CurrSettled = SettledForward;

        if(ForwardCount > BackwardCount)
        {
            CurrHeap = HeapBackward;
            CurrCount = &BackwardCount;
            CurrCost = CostBackward;
            OtherCost = CostForward;
            CurrParent = ParentBackward;
            CurrSettled = SettledBackward;
        }

        min_heap_node Top = HeapPop(CurrHeap, CurrCount);
        s32 u = Top.Node;

        if(CurrSettled[u]) { continue; }
        CurrSettled[u] = 1;

        forN(s32, v, Graph->NodeMax)
        {
            if(v == u || CurrSettled[v]) { continue; }

            // COULDDO: Do more with neighbour index?
            u32 EdgeIndex = RemaleyHash((u16)u, (u16)v);
            if(Graph->EdgeTable[EdgeIndex].Cost != 0.0f)
            {
                RelaxEdge(u, v, Graph->EdgeTable[EdgeIndex].Cost, CurrHeap, CurrCount,
                          CurrCost, OtherCost, CurrParent, CurrSettled, &BestCost, &MeetNode);
            }
        }
    }

    OutPath->Cost = F32Max;
    if(MeetNode != -1)
    {
        OutPath->Cost = BestCost;
        s32 PathLen = 0;

        for(s32 Curr = MeetNode;
            Curr != -1;
            Curr = ParentForward[Curr])
        {
            OutPath->Path[PathLen++] = (s16)Curr;
        }

        forN(s16, i, PathLen / 2)
        {
            Swap(s16, OutPath->Path[i], OutPath->Path[PathLen - 1 - i]);
        }

        for(s32 Curr = ParentBackward[MeetNode];
            Curr != -1;
            Curr = ParentBackward[Curr])
        {
            OutPath->Path[PathLen++] = (s16)Curr;
        }
    }
}

#define MAX_HEAP(Count) (Count*(Count - 1))
internal void
GetPath(memory_arena *Arena, weighted_graph *Graph, weighted_path *Path,
        s32 Source, s32 Dest)
{
    min_heap_node *HeapForward = PushArray(Arena, min_heap_node, MAX_HEAP(Graph->NodeMax));
    min_heap_node *HeapBackward = PushArray(Arena, min_heap_node, MAX_HEAP(Graph->NodeMax));
    f32 *CostForward = PushArray(Arena, f32, Graph->NodeMax);
    f32 *CostBackward = PushArray(Arena, f32, Graph->NodeMax);
    s32 *ParentForward = PushArray(Arena, s32, Graph->NodeMax);
    s32 *ParentBackward = PushArray(Arena, s32, Graph->NodeMax);
    b32 *SettledForward = PushArray(Arena, b32, Graph->NodeMax);
    b32 *SettledBackward = PushArray(Arena, b32, Graph->NodeMax);

    GetPathBidirectionalDijkstra(Graph, Source, Dest, Path, HeapForward, HeapBackward,
                                 CostForward, CostBackward, ParentForward, ParentBackward,
                                 SettledForward, SettledBackward);
}


