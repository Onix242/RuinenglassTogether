/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "ruinenglass_graph.h"

internal dense_graph *
InitDenseGraph(memory_arena *Arena, u32 NodeMax, sym64 ID)
{
    dense_graph *Result = PushStruct(Arena, dense_graph);
    Result->EdgeTable = PushArray(Arena, dense_edge, PAIRWISE_TABLE_MAX(NodeMax));
    Result->NodeMax = NodeMax;
    Result->ID = ID;

    return(Result);
}

internal void
SetDenseEdge(memory_arena *Arena, dense_graph *Graph, u16 A, u16 B,
             sym64 ID, u8 Weight = 0, b32 Visited = false,
             enum8(dense_edge_type) Type = EdgeType_ABBA)
{
    dense_edge *Edge = PushStruct(Arena, dense_edge);
    Edge->ID = ID;

    // NOTE: Remaley Hash guarantees A (l-value) is always the
    // highest, must do the same with tags.
    if(A < B && (Type == EdgeType_AtoB))
    {
        Edge->Type = EdgeType_BtoA;
    }
    else if(A < B && (Type == EdgeType_BtoA))
    {
        Edge->Type = EdgeType_AtoB;
    }
    else
    {
        Edge->Type = Type;
    }

    Edge->FairmathWeight = Weight;
    Edge->Visited = Visited;

    u32 EdgeIndex = RemaleyHash(A, B);
    Graph->EdgeTable[EdgeIndex] = *Edge;
    ++Graph->EdgeCount;
}

internal void
ClearDenseEdge(memory_arena *Arena, dense_graph *Graph, u32 Index)
{
    Graph->EdgeTable[Index] = {};
}

internal void
ClearDenseEdge(memory_arena *Arena, dense_graph *Graph, u16 A, u16 B)
{
    ClearDenseEdge(Arena, Graph, RemaleyHash(A, B));
}

// COULDDO: Fold this into get path uniform
internal path_graph *
GetNeighbours(memory_arena *Arena, dense_graph *Graph, u16 Row)
{
    path_graph *Result = PushStruct(Arena, path_graph);
    Result->Nodes = PushArray(Arena, u32, Graph->NodeMax);
    Result->Connections = 0;

    forN(s32, EdgeIndex, Graph->NodeMax)
    {
        u32 NeighbourIndex = RemaleyHash(Row, (u16)EdgeIndex);
        if(Graph->EdgeTable[NeighbourIndex].ID != 0)
        {
            Result->Nodes[Result->Connections] = EdgeIndex;
            ++Result->Connections;
        }
    }

    return(Result);
}

// TODO: Weights? Visited?
// RESOURCE(): https://zdimension.fr/everyone-gets-bidirectional-bfs-wrong/
internal void
GetPathUniformBidirectionalBFS(dense_graph *Graph, s32 Source, s32 Dest, path_graph *OutPath,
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
                if(Graph->EdgeTable[EdgeIndex].ID != 0)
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

    s32 PathLen = 0;
    if(MeetNode != -1) // NOTE: No path exists
    {
        // NOTE: 1. Walk backward from MeetNode to Source
        for(s32 Curr = MeetNode;
            Curr != -2;
            Curr = ParentForward[Curr])
        {
            OutPath->Path[PathLen++] = Curr;
        }

        // NOTE: Reverse the first half so it's Source -> ... -> MeetNode
        forN(s32, i, PathLen / 2)
        {
            Swap(s32, OutPath->Path[i], OutPath->Path[PathLen - 1 - i]);
        }

        // NOTE: 2. Walk forward from ParentBackward[MeetNode] to Dest
        for(s32 Curr = ParentBackward[MeetNode];
            Curr != -2;
            Curr = ParentBackward[Curr])
        {
            OutPath->Path[PathLen++] = Curr;
        }
    }

    OutPath->Distance = PathLen;
}

// NOTE: Uniform path = all weights = 1, or not separate visited flag.
//
// NOTE: Use for:
//
// - Social graphs (characters, factions and possible evolving items)
//
// - Plain connectivity (uniform movement costs, room-to-room, dungeon
//   layout, teleport networks, landmark uniform distance)
//
// - Puzzle state space (tech tree or crafting, especially those with
//   reversible actions)
//
// - High level pathfinding game AI steering (e.g. deciding room before
//   local steering)
internal void
GetShortestPathUniform(memory_arena *Arena, dense_graph *Graph, path_graph *Path,
                       s32 Source, s32 Dest)
{
    s32 *QueueForward = PushArray(Arena, s32, Graph->NodeMax);
    s32 *QueueBackward = PushArray(Arena, s32, Graph->NodeMax);
    s32 *NextQueue = PushArray(Arena, s32, Graph->NodeMax);
    s32 *ParentForward = PushArray(Arena, s32, Graph->NodeMax);
    s32 *ParentBackward = PushArray(Arena, s32, Graph->NodeMax);

    GetPathUniformBidirectionalBFS(Graph, top_royalty, top_revolt, Path,
                                   QueueForward, QueueBackward, NextQueue,
                                   ParentForward, ParentBackward);
}

