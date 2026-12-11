/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "core_ruinenglass.h"
#include "ruinenglass_renderer.cpp"
#include "ruinenglass_asset.cpp"
#include "ruinenglass_audio.cpp"
#include "ruinenglass_world.cpp"
#include "ruinenglass_particles.cpp"
#include "ruinenglass_sim_region.cpp"
#include "ruinenglass_brain.cpp"
#include "ruinenglass_entity.cpp"
#include "ruinenglass_world_mode.cpp"
//#include "ruinenglass_meta.cpp"
#include "ruinenglass_meta_scene.cpp"

// NOTE: Begin farming off tasks
internal task_with_memory *
BeginTaskWithMemory(tran_state *TranState, b32 DependsOnGameMode)
{
    task_with_memory *FoundTask = 0;
    foreach(u32, TaskIndex, TranState->Tasks)
    {
        task_with_memory *Task = TranState->Tasks + TaskIndex;
        if(!Task->BeingUsed)
        {
            FoundTask = Task;
            Task->BeingUsed = true;
            Task->DependsOnGameMode = DependsOnGameMode;
            Task->MemoryFlush = BeginTemporaryMemory(&Task->Arena);
            break;
        }
    }

    return(FoundTask);
}

// NOTE: Assured that you have tasks
internal void
EndTaskWithMemory(task_with_memory *Task)
{
    EndTemporaryMemory(Task->MemoryFlush);

    CompletePreviousWritesBeforeFutureWrites;
    Task->BeingUsed = false;
}

internal game_assets *
DEBUGGetGameAssets(game_memory *Memory)
{
    game_assets *Assets = 0;

    tran_state *TranState = Memory->TranState;
    if(TranState)
    {
        Assets = TranState->Assets;
    }

    return(Assets);
}

internal void
SetGameMode(game_state *GameState, tran_state *TranState, game_mode GameMode)
{
    b32 NeedToWait = false;
    foreach(u32, TaskIndex, TranState->Tasks)
    {
        NeedToWait = (NeedToWait || TranState->Tasks[TaskIndex].DependsOnGameMode);
    }
    if(NeedToWait)
    {
        Platform.CompleteAllWork(TranState->LowPriorityQueue);
    }
    Clear(&GameState->ModeArena);
    GameState->GameMode = GameMode;
}

#if BUILD_INTERNAL
debug_table *GlobalDebugTable;
game_memory *DebugGlobalMemory;
#endif

platform_api Platform;

extern "C"
GAME_UPDATE_AND_RENDER(GameUpdateAndRender)
{
    Platform = Memory->PlatformAPI;

#if BUILD_INTERNAL
    GlobalDebugTable = Memory->DebugTable;
    DebugGlobalMemory = Memory;

    {
        DEBUG_DATA_BLOCK("Renderer");
        DEBUG_B32(Global_Renderer_TestWeirdDrawBufferSize);
        {
            DEBUG_DATA_BLOCK("Camera");
            DEBUG_B32(Global_Renderer_Camera_UseDebug);
            DEBUG_VALUE(Global_Renderer_Camera_DebugDistance);
            DEBUG_B32(Global_Renderer_Camera_RoomBased);
        }
    }

    {
        DEBUG_DATA_BLOCK("AI/Familiar");
        DEBUG_B32(Global_AI_Familiar_FollowsHero);
    }

    {
        DEBUG_DATA_BLOCK("Particles");
        DEBUG_B32(Global_Particles_Test);
        DEBUG_B32(Global_Particles_ShowGrid);
    }

    {
        DEBUG_DATA_BLOCK("Simulation");
        DEBUG_VALUE(Global_Timestep_Percentage);
        DEBUG_B32(Global_Simulation_UseSpaceOutlines);
    }

    {
        DEBUG_DATA_BLOCK("Profile");
        DEBUG_UI_ELEMENT(DebugType_FrameSlider, FrameSlider);
        DEBUG_UI_ELEMENT(DebugType_LastFrameInfo, LastFrame);
        DEBUG_UI_ELEMENT(DebugType_DebugMemoryInfo, DebugMemory);
        DEBUG_UI_ELEMENT(DebugType_TopClocksList, GameUpdateAndRender);
    }

#endif

    TIMED_FUNCTION();

    Input->dtForFrame *= Global_Timestep_Percentage / 100.0f;

    game_state *GameState = Memory->GameState;
    if(!GameState)
    {
        GameState = Memory->GameState = BootstrapPushStruct(game_state, TotalArena);
        InitialiseAudioState(&GameState->AudioState, &GameState->AudioArena);
    }

    // NOTE: Transient memory init
    tran_state *TranState = Memory->TranState;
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

        //GameState->Music = PlaySound(&GameState->AudioState, GetFirstSoundFrom(TranState->Assets, Asset_Music));
    }

    {
        DEBUG_DATA_BLOCK("Memory");
        memory_arena *ModeArena = &GameState->ModeArena;
        DEBUG_VALUE(ModeArena);

        memory_arena *AudioArena = &GameState->AudioArena;
        DEBUG_VALUE(AudioArena);

        memory_arena *TranArena = &TranState->TranArena;
        DEBUG_VALUE(TranArena);
    }

    if(GameState->GameMode == GameMode_None)
    {
        //PlayTitleScreen(GameState, TranState);
        PlayIntroCutscene(GameState, TranState);
#if 1
        // NOTE: Jumps straight to game
        // TODO: Ideally you would bunch this up, and say "playworld & add new player"
//        PlayWorld(GameState, TranState);

        // NOTE: Overwrites input with start - as if some person pushed start
        game_controller_input *Controller = GetController(Input, 0);
        Controller->Start.EndedDown = true;
        Controller->Start.HalfTransitionCount = 1;
#endif
    }

#if 0
    {
        v2 MusicVolume;
        MusicVolume.y = SafeRatio0((f32)Input->MouseX, (f32)Buffer->Width);
        MusicVolume.x = 1.0f - MusicVolume.y;
        ChangeVolume(&GameState->AudioState, GameState->Music, 0.01f, MusicVolume);
    }
#endif

    //
    // NOTE: Render
    //
    temporary_memory RenderMemory = BeginTemporaryMemory(&TranState->TranArena);

    // TODO: Decide on what push buffer size is!
    render_group RenderGroup_ = BeginRenderGroup(TranState->Assets, RenderCommands, RenderCommands->Dim);
    render_group *RenderGroup = &RenderGroup_;

    b32 Rerun = false;
    do
    {
        switch(GameState->GameMode)
        {
            case GameMode_TitleScreen:
            {
                Rerun = UpdateAndRenderTitleScreen(GameState, TranState, RenderGroup, RenderCommands->Dim,
                                                   Input, GameState->TitleScreen);
            } break;

            case GameMode_Cutscene:
            {
                Rerun = UpdateAndRenderCutscene(GameState, TranState, RenderGroup, RenderCommands->Dim,
                                                Input, GameState->Cutscene);
            } break;

            case GameMode_World:
            {
                Rerun = UpdateAndRenderWorld(GameState, GameState->WorldMode, TranState, Input, RenderGroup, RenderCommands->Dim);
            } break;

            InvalidDefaultCase;
        }
    } while(Rerun);

    EndRenderGroup(RenderGroup);

    EndTemporaryMemory(RenderMemory);

#if 0
    if(!HeroesExist && QuitRequested)
    {
        Memory->QuitRequested = true;
    }
#endif

    CheckArena(&GameState->ModeArena);
    CheckArena(&TranState->TranArena);
}

// NOTE: Separate call for separate game state, in sync with game.
extern "C"
GAME_GET_SOUND_SAMPLES(GameGetSoundSamples)
{
    game_state *GameState = Memory->GameState;
    tran_state *TranState = Memory->TranState;
    //GameOutputSound(GameState, SoundBuffer, 400);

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

