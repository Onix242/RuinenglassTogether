#if !defined(CORE_RUINENGLASS_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// TODO: Move all .h files up top
#include "ruinenglass_platform.h"
#include "ruinenglass_shared.h"
#include "ruinenglass_random.h"
#include "ruinenglass_file_formats.h"
//#include "ruinenglass_meta.h"
#include "ruinenglass_meta_scene.h"

#include "ruinenglass_world.h"
#include "ruinenglass_brain.h"
#include "ruinenglass_entity.h"
#include "ruinenglass_sim_region.h"
#include "ruinenglass_world_mode.h"
#include "ruinenglass_renderer.h"
#include "ruinenglass_particles.h"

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

//    v2s EnvMap;
    // NOTE: 0 is top, 1 is middle, 2 is top
//    environment_map EnvMaps[3];

    u32 OperationLock;
};

#include "ruinenglass_asset.h"
#include "ruinenglass_audio.h"

// NOTE: These are the controller requests for simulation
struct controlled_hero
{
    brain_id BrainID;
    f32 RecenterTimer;
    v2 ddP; // NOTE: Stored in here to remember the last controller facing dir pressed
};

/*
struct ground_buffer
{
    // NOTE: An invald P tells us that this ground_buffer has not been filled
    world_position P; // NOTE: This the center of the bitmap, relative
                      // to the camera to tell offset from the center
                      // of the screen
    loaded_bitmap Bitmap;
};
*/

struct hero_bitmap_ids
{
    bitmap_id Head;
    bitmap_id Cape;
    bitmap_id Torso;
};

enum game_mode
{
    GameMode_None,

    GameMode_TitleScreen,
    GameMode_Cutscene,
    GameMode_World,
};

struct game_state
{
    // NOTE: For live-loop editing when reloading, platform is a no
    // since it sets isinitalise to true if reloaded before startup.
//    b32 IsInitialised;

    memory_arena TotalArena;

    memory_arena ModeArena; // NOTE: Something that tracks with the game is where the particle system belongs!
    memory_arena AudioArena; // TODO: Move into audio system proper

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
    
//    loaded_bitmap TestDiffuse; // TODO: Refill with grey
//    loaded_bitmap TestNormal;

    audio_state AudioState;
    playing_sound *Music;

    game_mode GameMode;
    union
    {
        game_mode_title_screen *TitleScreen;
        game_mode_cutscene *Cutscene;
        world_mode *WorldMode;
    };
};

internal task_with_memory *BeginTaskWithMemory(tran_state *TranState, b32 DependsOnGameMode);
internal void EndTaskWithMemory(task_with_memory *Task);
internal void SetGameMode(game_state *GameState, tran_state *TranState, game_mode GameMode);

#define CORE_RUINENGLASS_H
#endif
