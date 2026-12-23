/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "ruinenglass_graph.h"

internal u32
TraverseNeighbours(memory_arena *Arena, dense_graph *Graph,
                   u16 Row, enum8(dense_edge_type) Type)
{
    u32 Count = 0;
    forN(u32, EdgeIndex, Graph->NodeMax)
    {
        u32 NeighbourIndex = RemaleyHash(Row, (u16)EdgeIndex);
        if(Graph->EdgeTable[NeighbourIndex].Type == Type)
        {
            // TODO: Do something more useful here!
            ++Count;
        }
    }

    return(Count);
}

internal dense_graph *
InitDenseGraph(memory_arena *Arena, u32 EdgeTableSize, u32 NodeMax)
{
    dense_graph *Result = PushStruct(Arena, dense_graph);
    Result->EdgeTable = PushArray(Arena, dense_edge, EdgeTableSize);
    Result->NodeMax = NodeMax;

    return(Result);
}

internal void
AddOrUpdateDenseEdge(memory_arena *Arena, dense_graph *Graph, u16 A, u16 B,
                     u64 EdgeName, enum8(dense_edge_type) Type,
                     u8 Weight = 0, b32 Visited = false)
{
    dense_edge *Edge = PushStruct(Arena, dense_edge);
    Edge->Radix40 = EdgeName;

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

