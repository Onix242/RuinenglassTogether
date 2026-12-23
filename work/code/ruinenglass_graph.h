#if !defined(RUINENGLASS_GRAPH_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

/********************************
        WHAT IS DENSE GRAPH?
   ******************************
    A remaley hash symmetric matrix + fairmath pity system (lerp & variants) model.

    o
     \
      o--o--o
       \ |
        o

    - Only a unique edgem, no duplicate edges from the same node.
    - Can use numeric space to add nodes instead of self-loops e.g.
      RemaleyHash(1, 1) = node rather than maintaining a separate list!
 
    Uses pairwise matrices (remaley hash) for both an undirected graph
    and to store two-axis data, and lerp as the resolution structure
    (fairmath). Fairmath is stored as a _percent_ uses base, t, impact
    (at either extremes, 1% and 99% is bounded and any changes are very
    impactful and tries move you to the middle, 50%). 0% and 100% are
    thresholds that can only be set manually.
 
    Fairmath is to transition within the matrix (edge weights).
*/

// TODO: Do the same for maps?
global u64
WaypointTopicSymbols[] =
{
    $top_null,
    $top_ppl,
    $top_god,
    $top_royalty,
    $top_govt,
    $top_revolt,
};

enum waypoint_topic_symbol
{
    top_null,
    top_ppl,
    top_god,
    top_royalty,
    top_govt,
    top_revolt,
};

global u64
WaypointLinkSymbols[] =
{
    $lnk_null,
    $lnk_superst,
    $lnk_dracolaw,
    $lnk_diviner,
    $lnk_qpiety,
    $lnk_advisor,
    $lnk_unrest,
};

enum dense_edge_type : u8
{
    EdgeType_AtoB = BitSet(0),
    EdgeType_BtoA = BitSet(1),
    EdgeType_ABBA = EdgeType_AtoB | EdgeType_BtoA,
};
struct dense_edge
{
    u64 Radix40; // String
    enum8(dense_edge_type) Type;
    u8 FairmathWeight;
    b32 Visited;
    // IMPORTANT: Edge doesn't store any info about it's edge, it's
    // implied by the EdgeTable's index
};

#define PAIRWISE_TABLE_MAX(TableDim) (TableDim * (TableDim + 1) / 2)
struct dense_graph
{
    dense_edge *EdgeTable;
    u32 EdgeCount;
    u32 NodeMax;
};

// TODO: Make sparse graph with hash? (however, you must store the index)
// RESOURCE(): https://zdimension.fr/everyone-gets-bidirectional-bfs-wrong/
// TODO: Bi-directional BFS

#define RUINENGLASS_GRAPH_H
#endif
