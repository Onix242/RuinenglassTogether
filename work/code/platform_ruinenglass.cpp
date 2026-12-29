/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// TODO: Make core_ruinenglass truly portable and combine types.h into core_
#include "ruinenglass_types.h"
#include "platform_ruinenglass.h"
#include "core_ruinenglass.h"

#include "ruinenglass_game_mode.cpp"
#include "ruinenglass_meta_mode.cpp"

platform_api Platform;

#if BUILD_INTERNAL
debug_table *GlobalDebugTable;
game_memory *DebugGlobalMemory;
#endif

extern "C"
GAME_UPDATE_AND_RENDER(GameUpdateAndRender)
{
    Platform = Memory->PlatformAPI;

    game_state *GameState = Memory->GameState;
    tran_state *TranState = Memory->TranState;

    foreach(u32, ArenaIndex, GameState->E)
    {
        memory_arena *Arena = GameState->E + ArenaIndex;
        Arena = &GameState->E[ArenaIndex];
    }

    memory_arena *TranArena = &TranState->TranArena;

    Input->dtForFrame *= Global_Timestep_Percentage / 100.0f;

    //
    // Debug Interface
    //

#if BUILD_INTERNAL
    GlobalDebugTable = Memory->DebugTable;
    DebugGlobalMemory = Memory;

    DebugList(&GameState->ModeArena, &GameState->AudioArena, TranArena);
#endif

    //
    // Init Memory
    //

    if(!GameState)
    {
        // COULDDO: Should GameArena be used in more places?
        GameState = Memory->GameState = BootstrapPushStruct(game_state, GameArena);
        InitialiseAudioState(&GameState->AudioState, &GameState->AudioArena);
    }

    if(!TranState)
    {
        TranState = Memory->TranState = BootstrapPushStruct(tran_state, TranArena);

        TranState->HighPriorityQueue = Memory->HighPriorityQueue;
        TranState->LowPriorityQueue = Memory->LowPriorityQueue;
        foreach(u32, TaskIndex, TranState->Tasks)
        {
            task_with_memory *Task = TranState->Tasks + TaskIndex;
            // NOTE: For sorting and allocating render groups
            Task->BeingUsed = false;
        }

        // Megabytes(16) is good for testing, change to 512 for the future!
        // NOTE: For cutscenes, fetches 512mb of bitmaps is not in cache because it is set to 256mb atm!
        TranState->Assets = AllocateGameAssets(Megabytes(256), TranState, &Memory->TextureOpQueue);

        // TODO: Without proper timestepping, audio messes up!
        // TODO: Audio cuts shorts abruptly after ~1min? I think audio
        // chunking isn't working as intended
        // GameState->Music = PlaySound(&GameState->AudioState, GetFirstSoundFrom(TranState->Assets, Asset_Music));
    }

    temporary_memory RenderMemory = BeginTemporaryMemory(&TranState->TranArena);

    //
    // Load loc string table
    //

    // TODO: Run this in settings too
    // TODO: Read off pack file

    lang_tags LangTags = {};
    w16 DefaultLang[512];
    Platform.GetPreferredLanguages(DefaultLang, sizeof(DefaultLang), &LangTags);
    u64 LangID = GetFirstAvailablePreferenceID(LangTags);

    //
    // NPC Voting Test (To create graph goal)
    //

    u32 TotalVoters = 3;
    voter_group *VoterGroup = InitVoterGroup(&TranState->TranArena, WaypointTopicSymbols,
                                             TotalVoters);

    CastVote(VoterGroup);
    CreateItinerary(&TranState->TranArena, VoterGroup);

    //
    // Graph Test TODO: Use this in game_mode_world.cpp for various things?
    //

    // COULDDO: Automate this in a UI to pack/text file like Path of Exile 2 (POE2)?
    //
    // $map_brchap
    // top_royalty top_govt $lnk_advisor
    //

    uniform_graph *Graph = InitUniformGraph(&TranState->TranArena, Len(WaypointTopicSymbols),
                                            $map_brchap);
    SetEdge(Graph, top_royalty, top_govt);
    SetEdge(Graph, top_god, top_royalty);
    SetEdge(Graph, top_god, top_ppl);
    SetEdge(Graph, top_govt, top_ppl);
    SetEdge(Graph, top_revolt, top_ppl);

//    ClearEdge(Graph, top_royalty, top_govt);

    uniform_path *Neighbours = GetNeighbours(&TranState->TranArena, Graph, top_govt);
    u32 *OppositeRows = GetRemaleyHashTableOppositeRowsByIndex(&TranState->TranArena,
                                                               top_govt, Graph->NodeMax);

    uniform_path *PathGraph = PushStruct(&TranState->TranArena, uniform_path);
    PathGraph->Path = PushArray(&TranState->TranArena, s16, Graph->NodeMax);

    GetPath(&TranState->TranArena, Graph, PathGraph,
            top_royalty, top_revolt);

    //

    weighted_graph *WeightedGraph = InitWeightedGraph(&TranState->TranArena, Len(WaypointTopicSymbols),
                                                      $map_brchap);
    SetEdge(WeightedGraph, top_royalty, top_govt, 5.0f);
    SetEdge(WeightedGraph, top_god, top_royalty, 3.0f);
    SetEdge(WeightedGraph, top_god, top_ppl, 10.0f);
    SetEdge(WeightedGraph, top_govt, top_ppl, 1.0f);
    SetEdge(WeightedGraph, top_revolt, top_ppl, 1.0f);

//    ClearEdge(WeightedGraph, top_royalty, top_govt);

    weighted_path *WeightedPath = PushStruct(&TranState->TranArena, weighted_path);
    WeightedPath->Path = PushArray(&TranState->TranArena, s16, Graph->NodeMax);
    WeightedPath->Cost = 0.0f;

    GetPath(&TranState->TranArena, WeightedGraph, WeightedPath,
            top_royalty, top_revolt);

    RecostEdge(WeightedGraph, FairmathOp_Add, top_god, top_ppl, 50);

    // COULDDO: Visited paths changes it's weights to something lower?
    // COULDDO: Weights = traversal block types in the world?

    //
    // Render
    //

    // TODO: Decide on what push buffer size is!
    render_group RenderGroup_ = BeginRenderGroup(TranState->Assets, RenderCommands, RenderCommands->Dim);
    render_group *RenderGroup = &RenderGroup_;

#if 0
    {
        v2 MusicVolume;
        MusicVolume.y = SafeRatio0((f32)Input->Mouse.x, (f32)RenderCommands->Dim.x);
        MusicVolume.x = 1.0f - MusicVolume.y;
        ChangeVolume(&GameState->AudioState, GameState->Music, 0.01f, MusicVolume);
    }
#endif

    b32 Rerun = false;
    do
    {
        switch(GameState->GameMode)
        {
            case GameMode_None:
            {
                PlayBrandingMode(GameState, TranState);
            } break;

            case GameMode_MainMenu:
            {
                Rerun = UpdateAndRenderMainMenuMode(GameState, TranState, RenderGroup, RenderCommands->Dim,
                                                    Input, GameState->MainMenuMode);
            } break;

            case GameMode_Settings:
            {
                Rerun = UpdateAndRenderSettingsMode(GameState, TranState, RenderGroup, RenderCommands->Dim,
                                                    Input, GameState->SettingsMode);
            } break;

            case GameMode_Branding:
            {
                Rerun = UpdateAndRenderBrandingMode(GameState, TranState, RenderGroup, RenderCommands->Dim,
                                                    Input, GameState->BrandingMode);
            } break;

            case GameMode_World:
            {
                Rerun = UpdateAndRenderWorldMode(GameState, TranState, RenderGroup, RenderCommands->Dim,
                                                 Input, GameState->WorldMode);
            } break;

            InvalidDefaultCase;
        }
    } while(Rerun);

    EndRenderGroup(RenderGroup);
    EndTemporaryMemory(RenderMemory);

    CheckArena(&GameState->ModeArena);
    CheckArena(&TranState->TranArena);
}

// NOTE: Separate call for separate game state, in sync with game.
extern "C"
GAME_GET_SOUND_SAMPLES(GameGetSoundSamples)
{
    game_state *GameState = Memory->GameState;
    tran_state *TranState = Memory->TranState;

    OutputPlayingSounds(&GameState->AudioState, SoundBuffer, TranState->Assets, &TranState->TranArena);
}

#if BUILD_INTERNAL
#include "ruinenglass_debug_collation.cpp"
#else
extern "C"
DEBUG_GAME_FRAME_END(DEBUGGameFrameEnd)
{
}
#endif

