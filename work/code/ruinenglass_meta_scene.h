#if !defined(RUINENGLASS_META_SCENE_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

enum scene_layer_flags
{
    SceneLayerFlag_AtInfinity = BitSet(0),
    SceneLayerFlag_CounterCameraX = BitSet(1),
    SceneLayerFlag_CounterCameraY = BitSet(2),
    SceneLayerFlag_Transient = BitSet(3),
    SceneLayerFlag_Floaty = BitSet(4),
};

struct scene_layer
{
    v3 P;
    f32 Height;
    u32 Flags;
    v2 Param;
};

struct layered_scene
{
    asset_type_id AssetType;
    u32 ShotIndex;
    u32 LayerCount;
    scene_layer *Layers;

    f32 Duration;
    v3 CameraStart;
    v3 CameraEnd;

    f32 tFadeIn;
};

enum cutscene_id
{
    CutsceneID_Intro,
};
struct game_mode_cutscene
{
    cutscene_id ID;
    f32 t;
};

struct game_mode_title_screen
{
    f32 t;
};

struct game_state;
struct tran_state;
internal void PlayIntroCutscene(game_state *GameState, tran_state *TranState);
internal void PlayTitleScreen(game_state *GameState, tran_state *TranState);

#define RUINENGLASS_META_SCENE_H
#endif
