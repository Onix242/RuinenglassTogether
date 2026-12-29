#if !defined(RUINENGLASS_BALLOT_BRAIN_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

/********************************
      WHAT IS BALLOT BRAIN?
   ******************************

    Logline: Alternative to utility AI and behaviour trees for NPC
    group actions, based on real-life plurality voting systems. This
    more seamlessly ties to economical budgets for actions using
    quadratic voting + random ballots for variation. More limited
    options to tune, but more easily allows players to participate.

    IMPORTANT: Details:

    1. Everyone casts a vote as in approval voting (from a limited set
    e.g. 5-7). That is, they specify a list of acceptable options from
    a budget, using quadratic voting you buy votes worth squared of
    the value of the vote itself. e.g. budget of 50 can go all in:
    7^2 + 1^2 (49 + 1 = 50).

    2. When tallying, you pick a random voter and restrict the set
    of possible winners to the ones on their ballot.

    3. Amongst that restricted set, votes are tallied as per normal
    approval voting, picking the one that the largest number of
    people approve of with the largest votes.

    Recommended Credit Budgets (for 5 Options)

    Credit   Max All-In  Popular Split Examples   Best For
    Budget   Votes
             (budget)

    16       4 votes     3+2+1+1 (9+4+1+1 = 15)   Compact step up from 10 with clean
                         2+2+2+2 (16)             whole-number max

    25       5 votes     4+3 (16+9 = 25)          Best sweet spot for 5 options
                         3+3+2+1+1 (24)           (clean 5-vote cap)

    36       6 votes     4+4+2 (16+16+4 = 36)     Giving equal top weight (4 + 4)
                         5+3+1+1 (36)             to two favorites

    50       7 votes     5+5 (25+25 = 50)         Two equal strong favorites (5 + 5)
                         4+4+3+3 (50)             or smooth tiers

    100      10 votes    8+6 (64+36 = 100)        Most intuitive UI, feels like
                         6+6+4+3+1 (98)           spending 100%

    - Can be used at the start of graph search (to set goal for path)
      or recast vote at each node.

    RESOURCE(): https://www.drmaciver.com/2017/05/a-hybrid-voting-system-for-scheduling/
    RESOURCE(): https://drmaciver.com/2016/11/democracy-for-lunch/

    And that's all there is to it. It satisfies the proportionality
    criterion that any voting block will on average get an
    acceptable answer at least in proportion to the size of the bloc
    (they may get it much more than that, but that's intrinsic to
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

    - Every voter typically has many acceptable options
    - It's something done often enough that the randomness tends to balance out
    - It's something where despite that consensus is probably more important than true proportionality.

    RESOURCE(mr.4th): Shuffling a POSET - https://www.youtube.com/watch?v=dr-jUCelobk
      > Topological sort in two passes odd and even in pairs
      > Useful for randomising a list fairly while still mailing certain ordered rules.
      > Might be useful for language learning e.g. transitive verbs are tested before intransitive!
      > Even/Odd int http://marc-b-reynolds.github.io/math/2022/12/16/ParityWalks.html
      > https://marc-b-reynolds.github.io/math/2022/01/28/RNGParity.html
        ~"u  |= 1; return u ^ (u >> 1);" = "return u ^ rotl(u,1)" // 3u
        ~"u <<= 1; return u ^ (u >> 1);" = "return u ^ rotl(u,1) ^ 1" // 3u + 1

*/

// COULDDO: Credit roll-over for unused with a max cap of 100?
#define NUM_OPTIONS 5

struct voter
{
    sym64 ID;
    s32 Budget; // NOTE: Budgets are best for 5 options
    s32 Ballot[NUM_OPTIONS];
};

struct voter_group
{
    sym64 ID;
    voter *Voters;
    s32 VoterCount;

    s32 TotalOptions;
    u64 Options[NUM_OPTIONS];

    s32 ApprovalRatings[NUM_OPTIONS];
    s32 SupporterCount[NUM_OPTIONS];

    v3 CentroidRadius;
    // TODO: Run boid simulation/separation on centroid or maybe
    // incorporate the brain system?
};

internal voter_group *
InitVoterGroup(memory_arena *Arena, sym64 *Table, u32 TotalVoters)
{
    voter_group *Result = PushStruct(Arena, voter_group);
    Result->Voters = PushArray(Arena, voter, TotalVoters);
    Result->TotalOptions = NUM_OPTIONS;

    // NOTE: Removes $top_null
    memcpy(Result->Options, Table + 1,
           (Len(Table) - 1) * sizeof(Table[0]));

    return(Result);
}

// TODO: Any NPCs too far from the group should drop out from voting
// (until they catch up in proximity)! Maybe even give them a
// temporary penalty (lower budget for leaving the group)
internal void
CastVote(voter_group *VoterGroup)
{
    u32 VoterCount = 0;
    VoterGroup->Voters[VoterCount++] = { $npc_f_guard, 50, {7, 1, 0, 0, 0} }; // Spent: 49 + 1 = 50/50
    VoterGroup->Voters[VoterCount++] = { $npc_m_guard, 35, {0, 4, 4, 0, 0} }; // Spent: 16 + 16 = 32/35
    VoterGroup->Voters[VoterCount++] = { $npc_f_guard, 65, {0, 0, 6, 5, 2} }; // Spent: 36 + 25 + 4 = 65/65
    VoterGroup->VoterCount = VoterCount;
}

internal void
TallyVote(voter_group *VoterGroup)
{
    forN(s32, v, VoterGroup->VoterCount)
    {
        forN(s32, o, VoterGroup->TotalOptions)
        {
            s32 Votes = VoterGroup->Voters[v].Ballot[o];
            if(Votes > 0)
            {
                VoterGroup->ApprovalRatings[o] += Votes;
                VoterGroup->SupporterCount[o]++;
            }
        }
    }
}

// NOTE: Restricts eligible winners strictly to options where
// ChosenVoter cast > 0 Votes
internal s32
GetWinner(voter_group *VoterGroup, voter *ChosenVoter)
{
    s32 Winner = -1; // NOTE: Don't assume the winner is Option A
    forN(s32, o, VoterGroup->TotalOptions)
    {
        if(ChosenVoter->Ballot[o] <= 0)
        {
            continue;
        }

        if(Winner == -1)
        {
            Winner = o;
            continue;
        }

        if(VoterGroup->ApprovalRatings[o] > VoterGroup->ApprovalRatings[Winner] ||
           (VoterGroup->ApprovalRatings[o] == VoterGroup->ApprovalRatings[Winner] &&
            VoterGroup->SupporterCount[o] > VoterGroup->SupporterCount[Winner]))
        {
            Winner = o;
        }
    }

    return(Winner);
}

internal void
CreateItinerary(memory_arena *Arena, voter_group *VoterGroup)
{
    TallyVote(VoterGroup);

    random_series PCG;
    RandomSeed(&PCG, 1234);

    s32 ChosenIndex = RandomBounds(&PCG, VoterGroup->VoterCount);
    voter *RandomBallot = &VoterGroup->Voters[ChosenIndex];

    s32 WinnerIndex = GetWinner(VoterGroup, RandomBallot);
    s32 EnumOptionWon = WinnerIndex + 1;
    s32 EnumVoterWon = ChosenIndex + 1;
    // COULDDO: To catch budget spent use
    // 'ValidateBudgetSpent(ChosenVoter)/VoterGroup->Budget'

//        printf("Winner: %s (%d votes, %d/%d supporters)\n",
//               Options[winner], ApprovalRatings[winner], SupporterCount[winner], NUM_VOTERS);
}

// NOTE: Calculates total credits spent (sum of votes^2) and returns -1 if negative
// COULDDO: Do it need this function, bundle function parms voters into group
internal s32
ValidateBudgetSpent(voter_group *VoterGroup, voter *Voters)
{
    s32 Result = 0;
    forN(s32, o, VoterGroup->TotalOptions)
    {
        Result += QUADRATIC(Voters->Ballot[o]);
    }

    return(Result);
}
//        s32 Spent = ValidateBudgetSpent(&Voters[v], TotalOptions);
//
//        if(Spent < 0 || Spent > Voters[v].Budget)
//        {
//            printf("Warning: Voter %d invalid or exceeded their %d-credit budget (spent %d); skipped.\n",
//                   v + 1, Voters[v].Budget, Spent);
//            continue;
//        }

#define RUINENGLASS_BALLOT_BRAIN_H
#endif
