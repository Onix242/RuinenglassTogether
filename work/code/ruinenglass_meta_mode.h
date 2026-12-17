#if !defined(RUINENGLASS_META_MODE_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// TODO: Move image_carousel out to ruinenglass_ui.cpp!
struct image_carousel
{
    f32 t;
    u32 Index;
};
internal image_carousel
ImageCarouselTimerBetween(image_carousel Carousel, random_series *Series, v2u ImageRange,
                          f32 TimerMax, f32 dt)
{
    image_carousel Result = Carousel;
    if(Result.t > TimerMax)
    {
        Result.Index = RandomBetweenNoRepeat1(Series, ImageRange, Result.Index);
        Result.t = 0.0f;
    }
    else
    {
        Result.t += dt;
    }

    return(Result);
}

internal image_carousel
ImageCarouselTimerBounds(image_carousel Carousel, random_series *Series, u32 MaxBounds,
                         f32 TimerMax, f32 dt)
{
    image_carousel Result = Carousel;
    if(Result.t > TimerMax)
    {
        Result.Index = RandomBoundsNoRepeat1(Series, MaxBounds, Result.Index);
        Result.t = 0.0f;
    }
    else
    {
        Result.t += dt;
    }

    return(Result);
}

enum cutscene_id
{
    CutsceneID_Intro,
};
struct branding_mode
{
    enum32(cutscene_id) ID;
    f32 t;
};

struct main_menu_mode
{
    random_series Series;
    image_carousel Carousel;
};

struct settings_mode
{
    f32 t;
};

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
    enum32(asset_type_id) AssetType;
    u32 ShotIndex;
    u32 LayerCount;
    scene_layer *Layers;

    f32 Duration;
    v3 CameraStart;
    v3 CameraEnd;

    f32 tFadeIn;
};

struct game_state;
struct tran_state;
internal void PlayStudioLogoMode(game_state *GameState, tran_state *TranState);
internal void PlayMainMenuMode(game_state *GameState, tran_state *TranState);
internal void PlaySettingsMode(game_state *GameState, tran_state *TranState);

#define RUINENGLASS_META_MODE_H
#endif
