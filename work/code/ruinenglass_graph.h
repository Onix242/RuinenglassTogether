#if !defined(RUINENGLASS_GRAPH_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

/********************************
   WHAT IS ADJACENCY MATRIX (MULTI)GRAPH?
   ******************************

    Logine: Graph stored as a symmetric matrix (with lower triangle
    optimisation)

    Heuristic functions for cost are sqrt distance and fairmath pity
    system (lerp & variants) model.

    IMPORTANT: Example graph:

          god   ppl
            o--o----o
           /  /    revolt
          o--o
    royalty  govt

    IMPORTANT: Details:

    - Only a unique edge, no duplicate edges from the same node.

    - Any _edge (uniform, weighted) don't store any info about node
      connections, it's implied by the EdgeTable's index.

    - IMPORTANT: You can save EdgeIndex, you can later,
      InvertRemaleyHash(EdgeIndex) gives which nodes are
      connected. Ordered by "highest" assigned in array/enum.

    - Allows null nodes (0)

    - Allows self-loops allowed e.g. RemaleyHash(1, 1) rather than
      maintaining a separate list!

    - Ignores row-major or column-major
 
    Uses pairwise matrices (remaley hash) for both an undirected graph
    and to store two-axis data, and lerp as the resolution structure
    (fairmath). Fairmath is stored as a _percent_ uses base, t, impact
    (at either extremes, 1% and 99% is bounded and any changes are very
    impactful and tries move you to the middle, 50%). 0% and 100% are
    thresholds that can only be set manually.
 
    Fairmath is to transition within the matrix (edge weights).

    IMPORTANT: Use uniform (weighted) graphs for:

    - Social graphs (characters, factions and how items are passed
      around?)

    - Plain connectivity (uniform movement costs, high-level
      room-to-room macro layer (before running a local layer =
      navmesh), dungeon layout, teleport networks, landmark uniform
      distance)
   
    - Precomputed "all-pairs" pathfinding table (TD, MOBA, RTS)
   
    - Puzzle state space (tech tree or crafting, especially those with
      reversible actions)
   
    - High level pathfinding game AI steering (e.g. deciding room
      before local steering)

    RESOURCE: https://www.redblobgames.com/pathfinding/visibility-graphs/
    TODO(chowie): Good for Visibility graphs/Dense Waypoint Networks?
    For 3D, I would just do character eye level because no one can jump?
    - Higher or lower per entity height
    - Hand add nodes for POIs/landmarks or by sym64?
    - Player/entity should have a node too
   
    COULDDO: Make sparse graph with hash? (however, you must store the index)

    COULDDO: Support directional graphs? Add this into triangle matrix
    enum dense_edge_type : u8
    {
        EdgeType_AtoB = BitSet(0),
        EdgeType_BtoA = BitSet(1),
        EdgeType_ABBA = EdgeType_AtoB | EdgeType_BtoA,
    };

    NOTE: Remaley Hash guarantees A (l-value) is always the
    highest, must do the same with tags.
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

    TODO: Maps, social links

    Vertex:
    TODO: Add coord v3 .x .y .z for A* heuristics
    COULDDO: Occupancy count
    COULDDO: (3rd person) Camera collision weights?
    COULDDO: Timestamp as player moves into nodes (anything that needs
    to leave/follow a trail or a scent_intensity)
    COULDDO: Sound propagation?
    COULDDO: Dread timers (last visited or player stress levels)
    COULDDO: Tags: Scenic values, comforts, claustrophobia

    Edge:
    COULDDO: Max Height (for tall/short entities)
    COULDDO: enum Traversal actions (walk, jump, swim, climb ladder)
    COULDDO: IsLocked, RequiresKey, IsDestructible
    COULDDO: Terrain type: mud, water, ice, road or movement speed multipliers
    COULDDO: Dialogue bark or audio shifts
    COULDDO: Traversal penalities attempting to cross two conversing
    NPCs, walk around crowds or going to a quiet area

    TODO: LRU cache to not have to recalc the recent paths again (A, B)
    TODO: Unbias dead-ends and edges of map?
    COULDDO: Global cost modifiers to rain or night. Use logishpos() curve
    or sigmoid if you want to transition between cycles e.g. day/night
    or rising floods. Notably this can be specific per entity!
    e.g. (base_cost * exp(global_panic * edge_danger))
    e.g. base_cost ** risk_tolerance
    COULDDO: Save important paths where NPCs got stuck, ambushed
    COULDDO: Camera fustrum's currently visible nodes, to prevent
    pop-ins if need to spawn something

    RESOURCE(): https://www.drmaciver.com/2017/05/a-hybrid-voting-system-for-scheduling/
    TODO: Randomise for waypoints

    Everyone selects 4-5 options e.g. times available

    So for scheduling it seems like approval voting is in fact very
    well suited. But is there a system that combines the benefits of
    both?

    There is! It's in fact an extremely direct hybrid of the two,
    but weirdly not one I’ve seen before.

    1. Everyone casts a vote as in approval voting. That is, they
    specify a list of acceptable options.

    2. When tallying, you pick a random voter and restrict the set
    of possible winners to the ones on their ballot.

    3. Amongst that restricted set, votes are tallied as per normal
    approval voting, picking the one that the largest number of
    people approve of.

    And that’s all there is to it. It satisfies the proportionality
    criterion that any voting block will on average get an
    acceptable answer at least in proportion to the size of the bloc
    (they may get it much more than that, but that’s intrinsic to
    the problem: e.g. the set of people who are happy with every
    answer will get an acceptable answer 100% of the time), while
    still being broadly majoritarian because of the approval voting
    component.

    You can also add a threshold if you like. Because each person
    votes for multiple options, doing so is much simpler than in
    normal random ballot, and much more reasonable, so you could
    quite easily decide to e.g. exclude any options from the
    schedule that fewer than half of the people can go to (or even
    more complicated criterion like e.g. it being at least some
    fixed fraction of the approval winning outcome). The result is
    that you only end up excluding people who really can't make any
    day that most other people in the group can. Which is fair
    enough really, though a bit unfortunate.

    Is this applicable to non-scheduling problems? I don't know. It
    might be! I think it adds a strong centrist bias to random
    ballot, which can be both good and bad.

    The properties of scheduling which matter here are I think:

    Every voter typically has many acceptable options
    It's something done often enough that the randomness tends to balance out
    It's something where despite that consensus is probably more important than true proportionality.

*/

// TODO: Auto-generate this data (tables + enums)?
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

// COULDDO: If uniform graphs is used a lot, pack this into u64 bitmask + ctz?
struct uniform_edge
{
    u8 IsValid : 1;
};

// COULDDO: Add "sym64 ID;" for social graphs?
struct weighted_edge
{
    f32 Cost;
};

#define PAIRWISE_TABLE_MAX(TableDim) (TableDim * (TableDim + 1) / 2)
struct uniform_graph
{
    sym64 ID;
    uniform_edge *EdgeTable;
    u16 EdgeCount;
    s16 NodeMax;
};

struct weighted_graph
{
    sym64 ID;
    weighted_edge *EdgeTable;
    u16 EdgeCount;
    s16 NodeMax;
};

union uniform_path
{
    struct
    {
        s16 *Path;
        s16 Distance;
    };
    struct
    {
        u16 *Nodes;
        u16 Connections;
    };
};

union weighted_path
{
    struct
    {
        s16 *Path;
        f32 Cost;
    };
    struct
    {
        s16 *Nodes;
        u32 Connections;
    };
};

// TODO: s32 -> s16?
struct min_heap_node
{
    s32 Node;
    f32 Cost;
};

internal void
HeapPush(min_heap_node *Heap, s32 *Count, s32 Node, f32 Cost)
{
    s32 i = (*Count)++;
    while(i > 0)
    {
        s32 Parent = (i - 1) / 2;
        if(Heap[Parent].Cost <= Cost) { break; }
        Heap[i] = Heap[Parent];
        i = Parent;
    }

    Heap[i] = {Node, Cost};
}

internal min_heap_node
HeapPop(min_heap_node *Heap, s32 *Count)
{
    min_heap_node Top = Heap[0];
    min_heap_node Last = Heap[--(*Count)];

    s32 i = 0;
    while(i*2 + 1 < *Count)
    {
        s32 Left = i*2 + 1;
        s32 Right = Left + 1;
        s32 Smallest = (Right < *Count && Heap[Right].Cost < Heap[Left].Cost) ? Right : Left;
        if(Last.Cost <= Heap[Smallest].Cost) { break; }
        Heap[i] = Heap[Smallest];
        i = Smallest;
    }

    if(*Count > 0)
    {
        Heap[i] = Last;
    }

    return(Top);
}

#define RUINENGLASS_GRAPH_H
#endif
