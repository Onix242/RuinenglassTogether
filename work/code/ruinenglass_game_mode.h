#if !defined(RUINENGLASS_GAME_MODE_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// TODO: Move all .h files up top

struct task_with_memory
{
    b32 BeingUsed;
    b32 DependsOnGameMode;
    memory_arena Arena;

    temporary_memory MemoryFlush;
};

// NOTE: Separate from gamestate
struct tran_state
{
    memory_arena TranArena;

    task_with_memory Tasks[4]; // TODO: Remove from asset system

    struct game_assets *Assets;

    platform_work_queue *HighPriorityQueue;
    platform_work_queue *LowPriorityQueue;

    u32 OperationLock;
};

internal task_with_memory *BeginTaskWithMemory(tran_state *TranState, b32 DependsOnGameMode);
internal void EndTaskWithMemory(task_with_memory *Task);

// TODO: IMPORTANT: Combine all .h files into .cpp counterparts? Some
// functions may need reordering into new files? May need a preprocessor
#include "ruinenglass_graph.cpp"
#include "ruinenglass_world.cpp"

#include "ruinenglass_camera.h"
#include "ruinenglass_brain.h"
#include "ruinenglass_entity.h"
#include "ruinenglass_sim_region.h"
#include "ruinenglass_world_mode.h"
#include "ruinenglass_renderer.h"

#include "ruinenglass_asset.cpp"
#include "ruinenglass_audio.cpp"

#include "ruinenglass_renderer.cpp"
#include "ruinenglass_camera.cpp"
#include "ruinenglass_particles.cpp"
#include "ruinenglass_sim_region.cpp"
#include "ruinenglass_entity.cpp"

#include "ruinenglass_meta_mode.h"

// NOTE: These are the controller requests for simulation
struct controlled_hero
{
    brain_id BrainID;
    f32 RecenterTimer;
    v2 ddP; // NOTE: Stored in here to remember the last controller facing dir pressed
};

struct hero_bitmap_ids
{
    bitmap_id Head;
    bitmap_id Cape;
    bitmap_id Torso;
};

enum game_mode
{
    GameMode_None,

    GameMode_MainMenu,
    GameMode_Settings,
    GameMode_Branding,
    GameMode_World,
};

struct game_state
{
    memory_arena GameArena;

    FIELD_ARRAY(memory_arena,
    {
        memory_arena ModeArena; // NOTE: Something that tracks with the game is where the particle system belongs!
        memory_arena AudioArena; // TODO: Move into audio system proper
    });

    controlled_hero ControlledHeroes[MAX_CONTROLLER_COUNT];
    //controlled_hero ControlledHeroes[ArrayCount(((game_input *)0)->Controllers)];
    // NOTE: Would like to take the size of the member (must have type or variable),
    // Ideally, Controllers by the first array element but you can't do that in C.
    // Would look like this, controlled_hero ControlledHeroes[sizeof(game_input::Controllers)];
    // We are saying "pretend that null pointer is a pointer to a game input
    // structure, and pretend to derefence it's Controllers array, then do array count."
    // NOTE: Sizeof does not generate code, looks at what the size would be and returns it.
    // the pointer does not have to be valid (bogus), it just needs to be the right type
    // This is how to do a sizeof, of something that you don't have the value of

    audio_state AudioState;
    playing_sound *Music;

    enum32(game_mode) GameMode;
    union
    {
        main_menu_mode *MainMenuMode;
        settings_mode *SettingsMode;
        branding_mode *BrandingMode;
        world_mode *WorldMode;
    };
};

internal void SetGameMode(game_state *GameState, tran_state *TranState, enum32(game_mode) GameMode);

//
//
//

#include "ruinenglass_brain.cpp"
#include "ruinenglass_world_mode.cpp"
// #Include "ruinenglass_debug_preprocessor.cpp"

#define RUINENGLASS_GAME_MODE_H
#endif
