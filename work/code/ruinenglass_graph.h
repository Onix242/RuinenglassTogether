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

    IMPORTANT: Example graph:

          god   ppl
            o--o----o
           /  /    revolt
          o--o
    royalty  govt

    IMPORTANT: Details:

    - No need to save edge connections to nodes explicitly,
      InvertRemaleyHash(EdgeIndex) gives which nodes are
      connected. Ordered by "highest" assigned in array/enum.

    - Only a unique edge, no duplicate edges from the same node.

    - Null nodes using 0 (remaley hash allows 0. 0 is unusual, usually
      reserved in a perfect hash), self-loops allowed e.g.
      RemaleyHash(1, 1) rather than maintaining a separate list!

    - Ignores row-major or column-major
 
    Uses pairwise matrices (remaley hash) for both an undirected graph
    and to store two-axis data, and lerp as the resolution structure
    (fairmath). Fairmath is stored as a _percent_ uses base, t, impact
    (at either extremes, 1% and 99% is bounded and any changes are very
    impactful and tries move you to the middle, 50%). 0% and 100% are
    thresholds that can only be set manually.
 
    Fairmath is to transition within the matrix (edge weights).
*/

// TODO: Auto-generate this data (tables + enums)?
// TODO: Do the same for maps?
global sym64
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

global sym64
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

// COULDDO: Do I need to support directional graphs?
enum dense_edge_type : u8
{
    EdgeType_AtoB = BitSet(0),
    EdgeType_BtoA = BitSet(1),
    EdgeType_ABBA = EdgeType_AtoB | EdgeType_BtoA,
};
struct dense_edge
{
    sym64 ID;
    enum8(dense_edge_type) Type;
    u8 FairmathWeight; // TODO: Use!
    b32 Visited; // TODO: Use!
    // IMPORTANT: Edge doesn't store any info about it's edge, it's
    // implied by the EdgeTable's index
};

#define PAIRWISE_TABLE_MAX(TableDim) (TableDim * (TableDim + 1) / 2)
struct dense_graph
{
    sym64 ID;
    dense_edge *EdgeTable;
    u32 EdgeCount;
    s32 NodeMax;
};

union path_graph
{
    struct
    {
        s32 *Path;
        s32 Distance;
    };
    struct
    {
        u32 *Nodes;
        u32 Connections;
    };
};

// COULDDO: Make sparse graph with hash? (however, you must store the index)

#define RUINENGLASS_GRAPH_H
#endif
