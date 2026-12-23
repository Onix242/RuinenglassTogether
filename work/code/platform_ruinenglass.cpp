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

// TODO: Extract a double-null-terminated list of language
// tags (e.g. "en-US\0fr-FR\0\0"). Use At (e.g., "en-US", then
// "fr-FR")
//    while(*At != '\0')
//    {
//    }
internal void
DefaultLangToText(char *Buffer, char *End)
{
    char *tags[8];
    u32 tagCount = 0;

    char *current = Buffer;
    while(*current != '\0')
    {
        tags[tagCount++] = current; // Save pointer to the start of this tag

        while(*current != '\0')
        {
            ++current;
        }
        ++current;
    }

    for(char *Current = Buffer;
        *Current != '\0';
        Current += LenZ(Current) + 1)
    {
        if(StringsAreEqual(Current, "en-US"))
        {
            break;
        }
    }

//    Buffer = d7sam_concat("set_l_")(Extracted);
}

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
    // Load loc .csv file
    //

    // TODO: Load csv at startup and when changing language in
    // settings into a hash table
    // TODO: GetKeyboardLayout()

    char DefaultLang[512];
    u32 LangCount = Platform.GetPreferredLanguages(DefaultLang, sizeof(DefaultLang));

    DefaultLangToText(DefaultLang, DefaultLang + sizeof(DefaultLang));

    //
    // Graph Test TODO: Remove and use this for various things!
    //

    dense_graph *Graph = InitDenseGraph(&TranState->TranArena, PAIRWISE_TABLE_MAX(Len(WaypointTopicSymbols)),
                                        Len(WaypointTopicSymbols));
    AddOrUpdateDenseEdge(&TranState->TranArena, Graph, top_royalty, top_govt, $lnk_superst, EdgeType_BtoA);

    ClearDenseEdge(&TranState->TranArena, Graph, top_royalty, top_govt);

    u32 NeighbourCount = TraverseNeighbours(&TranState->TranArena, Graph, top_govt, EdgeType_AtoB);
    u32 *OppositeRows = GetRemaleyHashTableOppositeRows(&TranState->TranArena, top_govt, Graph->NodeMax);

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

