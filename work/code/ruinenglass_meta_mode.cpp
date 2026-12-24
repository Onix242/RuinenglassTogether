/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "ruinenglass_meta_mode.h"

internal b32
CheckForMetaInput(game_state *GameState, tran_state *TranState, game_input *Input)
{
    b32 Result = false;
    foreach(u32, ControllerIndex, Input->Controllers)
    {
        game_controller_input *Controller = GetController(Input, ControllerIndex);
        if(TapDown(Controller->Back))
        {
            Input->QuitRequested = true;
            break;
        }
        else if(TapDown(Controller->Start))
        {
            InitWorld(GameState, TranState);
            Result = true;
            break;
        }
    }

    return(Result);
}

internal u64
GetFirstAvailablePreferenceID(lang_tags LangTags)
{
    u64 Result = 0;

    b32 Running = true;
    u64 Prefix = ToRadix40(CONST_STRING("set_l_"));
    for(u32 TagIndex = 0;
        (TagIndex < LangTags.Max) && Running;
        ++TagIndex)
    {
        u64 FirstPreference = ToRadix40(Prefix, LangTags.Tags[TagIndex]);
        switch(FirstPreference)
        {
            case $set_l_en_US:
            case $set_l_fr_FR:
            case $set_l_it_IT:
            {
                Result = FirstPreference;
                Running = false;
            } break;
        }
    }

    return(Result);
}

#define CUTSCENE_WARMUP_SECONDS 2.0f

internal void
RenderLayeredScene(game_assets *Assets, render_group *RenderGroup, v2s Dim,
                   layered_scene *Scene, f32 tNormal)
{
    f32 FocalLength = 0.78f;

    f32 SceneFadeValue = 1.0f;
    if(tNormal < Scene->tFadeIn)
    {
        SceneFadeValue = Clamp01MapToRange(0.0f, tNormal, Scene->tFadeIn);
    }

    // TODO: Appears non-linear?
    v4 Colour = {SceneFadeValue, SceneFadeValue, SceneFadeValue, 1.0f};

    v3 CameraStart = Scene->CameraStart;
    v3 CameraEnd = Scene->CameraEnd;
    v3 CameraOffset = Lerp(CameraStart, tNormal, CameraEnd);
    if(RenderGroup)
    {
        // TODO: Replace code to make simplify with CameraP by changing the camera
        SetCameraXform(RenderGroup, false, FocalLength,
                       DefaultCameraXform(),
                       0.1f, 1000.0f);
    }

    // NOTE: Asking for a specific thing anyway - 10.0f is ensurance but can just be 1.0f!
    asset_vector MatchVector = {};
    MatchVector.E[Tag_ShotIndex] = (f32)Scene->ShotIndex;

    if(Scene->LayerCount == 0)
    {
        Clear(RenderGroup, V4(0.0f, 0.0f, 0.0f, 1.0f));
    }

    for(u32 LayerIndex = 1;
        LayerIndex <= Scene->LayerCount;
        ++LayerIndex)
    {
        scene_layer Layer = Scene->Layers[LayerIndex - 1];
        b32 Active = true;

        if(Layer.Flags & SceneLayerFlag_Transient)
        {
            Active = ((tNormal >= Layer.Param.x) &&
                      (tNormal < Layer.Param.y));
        }

        if(Active)
        {
            MatchVector.E[Tag_LayerIndex] = (f32)LayerIndex;
            bitmap_id LayerImage = GetBestMatchBitmapFrom(Assets, Scene->AssetType, &MatchVector);

            if(RenderGroup)
            {
                object_xform Xform = DefaultFlatXform();

                v3 P = Layer.P;
                if(Layer.Flags & SceneLayerFlag_AtInfinity)
                {
                    P.z += CameraOffset.z;
                }

                if(Layer.Flags & SceneLayerFlag_Floaty)
                {
                    P.y += Layer.Param.x*Sin(Layer.Param.y*tNormal);
                }

                if(Layer.Flags & SceneLayerFlag_CounterCameraX)
                {
                    Xform.OffsetP.x = P.x + CameraOffset.x;
                }
                else
                {
                    Xform.OffsetP.x = P.x - CameraOffset.x;
                }

                if(Layer.Flags & SceneLayerFlag_CounterCameraY)
                {
                    Xform.OffsetP.y = P.y + CameraOffset.y;
                }
                else
                {
                    Xform.OffsetP.y = P.y - CameraOffset.y;
                }

                Xform.OffsetP.z = P.z - CameraOffset.z;

                RenderGroup->DebugTag = LayerIndex;
                PushBitmap(RenderGroup, &Xform, LayerImage, Layer.Height, V3(0, 0, 0), Colour);
            }
            else
            {
                PrefetchBitmap(Assets, LayerImage);
            }
        }
    }
}

global scene_layer IntroLayers1[] =
{
    {{0.0f, 0.0f, -200.0f}, 300.0f, SceneLayerFlag_AtInfinity}, // NOTE: Sky background - not moving
    {{0.0f, 0.0f, -170.0f}, 300.0f}, // NOTE: Weird sky light
    {{0.0f, 0.0f, -100.0f}, 40.0f}, // NOTE: Backmost row of trees
    {{0.0f, 10.0f, -70.0f}, 80.0f}, // NOTE: Middle hills and trees
    {{0.0f, 0.0f, -50.0f}, 70.0f}, // NOTE: Font hills and trees
    {{30.0f, 0.0f, -30.0f}, 50.0f}, // NOTE: Right side tree and fence
    {{0.0f, -2.0f, -20.0f}, 40.0f}, // NOTE: Orphanage
    {{2.0f, -1.0f, -5.0f}, 25.0f}, // NOTE: Tree
};

global scene_layer IntroLayers2[] =
{
    {{3.0f, -4.0f, -62.0f}, 102.0f}, // NOTE: Hero and tree
    {{0.0f, 0.0f, -14.0f}, 22.0f}, // NOTE: Wall and window
    {{0.0f, 2.0f, -8.0f}, 10.0f}, // NOTE: Icicles
};

global scene_layer IntroLayers3[] =
{
    {{0.0f, 0.0f, -30.0f}, 100.0f, SceneLayerFlag_AtInfinity}, // NOTE: Sky
    {{0.0f, 0.0f, -20.0f}, 45.0f, SceneLayerFlag_CounterCameraY}, // NOTE: Trees
    {{0.0f, -2.0f, -4.0f}, 15.0f, SceneLayerFlag_CounterCameraY}, // NOTE: Walls and windows
    {{0.0f, 0.35f, -0.5f}, 1.0f}, // NOTE: Hero
};

global scene_layer IntroLayers4[] =
{
    {{0.0f, 0.0f, -4.1f}, 6.0f}, // NOTE: Background
    {{-1.2f, -0.2f, -4.0f}, 4.0f, SceneLayerFlag_Transient, {0.0f, 0.5f}}, // NOTE: Hero and Santa holding hat
    {{-1.2f, -0.2f, -4.0f}, 4.0f, SceneLayerFlag_Transient, {0.5f, 1.0f}}, // NOTE: Santa putting hat on Hero
    {{2.25f, -1.5f, -3.0f}, 2.0f}, // NOTE: Foreground girl
    {{0.0f, 0.35f, -1.0f}, 1.0f}, // Forground Bells and decoration
};

global scene_layer IntroLayers5[] =
{
    {{0.0f, 0.0f, -20.0f}, 30.0f}, // NOTE: Sky
    {{0.0f, 0.0f, -5.0f}, 8.0f, SceneLayerFlag_Transient, {0.0f, 0.5f}}, // NOTE: Doors closed
    {{0.0f, 0.0f, -5.0f}, 8.0f, SceneLayerFlag_Transient, {0.5f, 1.0f}}, // NOTE: Doors burst open
    {{0.0f, 0.0f, -3.0f}, 4.0f, SceneLayerFlag_Transient, {0.5f, 1.0f}}, // NOTE: Krampus
    {{0.0f, 0.0f, -2.0f}, 4.0f, SceneLayerFlag_Transient, {0.5f, 1.0f}}, // NOTE: Snow
};

global scene_layer IntroLayers6[] =
{
    {{0.0f, 0.0f, -8.0f}, 12.0f}, // NOTE: Krumpus bursting in
    {{0.0f, 0.0f, -5.0f}, 8.0f}, // NOTE: Snow
    {{1.0f, -1.0f, -3.0f}, 3.0f}, // NOTE: Running Child
    {{0.85f, -0.95f, -3.0f}, 0.5f}, // NOTE: Tears of Child
    {{-2.0f, -1.0f, -2.5f}, 2.0f}, // NOTE: Child to side
    {{0.2f, 0.5f, -1.0f}, 1.0f}, // NOTE: Ribbons
};

global scene_layer IntroLayers7[] =
{
    {{-0.5f, 0.0f, -8.0f}, 12.0f, SceneLayerFlag_CounterCameraX}, // NOTE: Hero
    {{-1.0f, 0.0f, -4.0f}, 6.0f}, // NOTE: Krumpus
};

global scene_layer IntroLayers8[] =
{
    {{0.0f, 0.0f, -8.0f}, 12.0f}, // NOTE: Krampus
    {{0.0f, -1.0f, -5.0f}, 4.0f, SceneLayerFlag_Floaty, {0.05f, 15.0f}}, // NOTE: Glove
    {{3.0f, -1.5f, -3.0f}, 2.0f}, // NOTE: Children
    {{0.0f, 0.0f, -1.5f}, 2.5f}, // NOTE: Ribbons
};

global scene_layer IntroLayers9[] =
{
    {{0.0f, 0.0f, -8.0f}, 12.0f}, // NOTE: Hero
    {{0.0f, 0.25f, -3.0f}, 4.0f}, // NOTE: Ribbon
    {{1.0f, 0.0f, -2.0f}, 3.0f}, // NOTE: Lamp
    {{1.0f, 0.1f, -1.0f}, 2.0f}, // NOTE: Ribbon side
};

global scene_layer IntroLayers10[] =
{
    {{-15.0f, 25.0f, -100.0f}, 130.0f, SceneLayerFlag_AtInfinity}, // NOTE: Sky
    {{0.0f, 0.0f, -10.0f}, 22.0f}, // NOTE: Window
    {{-0.8f, -0.2f, -3.0f}, 4.5f}, // NOTE: Hero
    {{0.0f, 0.0f, -2.0f}, 4.5f}, // NOTE: Door
    {{0.0f, -0.25f, -1.0f}, 1.5f}, // NOTE: Hat Collection
    {{0.2f, 0.0f, -0.5f}, 1.0f}, // NOTE: Top hanging baubles
};

global scene_layer IntroLayers11[] =
{
    {{0.0f, 0.0f, -100.0f}, 150.0f, SceneLayerFlag_AtInfinity}, // NOTE: Sky
    {{0.0f, 10.0f, -40.0f}, 40.0f}, // NOTE: Hills
    {{0.0f, 3.2f, -20.0f}, 23.0f}, // NOTE: Hills
    {{0.25f, 0.9f, -10.0f}, 13.5f}, // NOTE: Hills
    {{-0.5f, 0.625f, -5.0f}, 7.0f}, // NOTE: Hills
    {{0.0f, 0.1f, -2.5f}, 3.9f}, // NOTE: Hills
    {{-0.3f, -0.15f, -1.0f}, 1.2f}, // NOTE: Hero
};

#define INTRO_SHOT(Index) Asset_OpeningCutScene, Index, Len(IntroLayers##Index), IntroLayers##Index
global layered_scene IntroCutscene[] = 
{
    // TODO: Tune values to music, there really isn't any precision concerns, not a beat game!
    {Asset_None, 0, 0, 0, CUTSCENE_WARMUP_SECONDS}, // NOTE: Give the streaming system enough time to load!
    {INTRO_SHOT(1), 20.0f, {0.0f, 0.0f, 10.0f}, {-4.0f, -2.0f, 5.0f}, 0.1f},
    {INTRO_SHOT(2), 20.0f, {0.0f, 0.0f, 0.0f}, {2.0f, -2.0f, -4.0f}},
    {INTRO_SHOT(3), 20.0f, {0.0f, 0.5f, 0.0f}, {0.0f, 6.5f, -1.5f}},
    {INTRO_SHOT(4), 20.0f, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -0.5f}},
    {INTRO_SHOT(5), 20.0f, {0.0f, 0.0f, 0.0f}, {0.0f, 0.5f, -1.0f}},
    {INTRO_SHOT(6), 20.0f, {0.0f, 0.0f, 0.0f}, {-0.5f, 0.5f, -1.0f}},
    {INTRO_SHOT(7), 20.0f, {0.0f, 0.0f, 0.0f}, {2.0f, 0.0f, 0.0f}},
    {INTRO_SHOT(8), 20.0f, {0.0f, 0.0f, 0.0f}, {0.0f, -0.5f, -1.0f}},
    {INTRO_SHOT(9), 20.0f, {0.0f, 0.0f, 0.0f}, {-0.75f, -0.5f, -1.0f}},
    {INTRO_SHOT(10), 20.0f, {0.0f, 0.0f, 0.0f}, {0.1f, 0.05f, -0.5f}},
    {INTRO_SHOT(11), 20.0f, {0.0f, 0.0f, 0.0f}, {0.6f, 0.5f, -2.0f}},
};

struct cutscene
{
    u32 SceneCount;
    layered_scene *Scenes;
};
// STUDY: Make a table to be indexed
global cutscene Cutscenes[] =
{
    {Len(IntroCutscene), IntroCutscene},
};

// COULDDO: Switch to this over "RenderLayeredScene()"?
internal b32
RenderCutsceneAtTime(game_assets *Assets, render_group *RenderGroup, v2s Dim,
                     branding_mode *Cutscene, f32 tCutscene)
{
    b32 CutsceneStillRunning = false;

    cutscene Info = Cutscenes[Cutscene->ID];
    f32 tBase = 0.0f;
    forN(u32, ShotIndex, Info.SceneCount)
    {
        layered_scene *Scene = Info.Scenes + ShotIndex;
        f32 tStart = tBase;
        f32 tEnd = tStart + Scene->Duration;

        if((tCutscene >= tStart) &&
           (tCutscene < tEnd))
        {
            //tNormal = 0.0f; //For scrub through the opening shot!
            // STUDY: Parallax and aprons!
            f32 tNormal = Clamp01MapToRange(tStart, tCutscene, tEnd);
            RenderLayeredScene(Assets, RenderGroup, Dim, &IntroCutscene[ShotIndex], tNormal);
            CutsceneStillRunning = true;
        }

        tBase = tEnd;
    }

    return(CutsceneStillRunning);
}

//
// Init Screens
//

internal void
PlayMainMenuMode(game_state *GameState, tran_state *TranState)
{
    SetGameMode(GameState, TranState, GameMode_MainMenu);

    main_menu_mode *Result = PushStruct(&GameState->ModeArena, main_menu_mode);

    Result->Carousel.t = 0;
    Result->Carousel.Index = 5;

    GameState->MainMenuMode = Result;
}

internal void
PlaySettingsMode(game_state *GameState, tran_state *TranState)
{
    SetGameMode(GameState, TranState, GameMode_Settings);

    settings_mode *Result = PushStruct(&GameState->ModeArena, settings_mode);

    Result->t = 0;

    GameState->SettingsMode = Result;
}

internal void
PlayBrandingMode(game_state *GameState, tran_state *TranState)
{
    SetGameMode(GameState, TranState, GameMode_Branding);

    branding_mode *Result = PushStruct(&GameState->ModeArena, branding_mode);

    Result->ID = CutsceneID_Intro;
    Result->t = 0;

    GameState->BrandingMode = Result;
}

internal b32
UpdateAndRenderMainMenuMode(game_state *GameState, tran_state *TranState, render_group *RenderGroup, v2s Dim,
                            game_input *Input, main_menu_mode *MainMenu)
{
    game_assets *Assets = TranState->Assets;

    b32 Result = CheckForMetaInput(GameState, TranState, Input);
    if(!Result)
    {
        // TODO: Add main menu UI text here
//        char Text[256];
//        FormatString(sizeof(Text), Text, "Start Game");
//        BasicTextElement(Layout, Text, ItemInteraction, ReadingTextPalette(White));

        // TODO: When polishing, use RandomBoundsNoRepeat1
        // with Len() of all possible images!
        image_carousel Carousel = ImageCarouselTimerBetween(MainMenu->Carousel, &MainMenu->Series,
                                                            V2U(1, 6), 10.0f, Input->dtForFrame);
        MainMenu->Carousel = Carousel;

        RenderLayeredScene(Assets, RenderGroup, Dim, &IntroCutscene[MainMenu->Carousel.Index], 1);
    }

    return(Result);
}

// TODO: Connect config.h?
internal b32
UpdateAndRenderSettingsMode(game_state *GameState, tran_state *TranState, render_group *RenderGroup, v2s Dim,
                            game_input *Input, settings_mode *Settings)
{
    game_assets *Assets = TranState->Assets;

    b32 Result = CheckForMetaInput(GameState, TranState, Input);
    if(!Result)
    {
        Clear(RenderGroup, V4(0.5f, 0.5f, 0.5f, 0));

        // TODO: Add settings screen UI here
//        char Text[256];
//        FormatString(sizeof(Text), Text, "Start Game");
//        BasicTextElement(Layout, Text, ItemInteraction, ReadingTextPalette(White));

        Settings->t += Input->dtForFrame;
    }

    return(Result);
}

internal b32
UpdateAndRenderBrandingMode(game_state *GameState, tran_state *TranState, render_group *RenderGroup,
                              v2s Dim, game_input *Input, branding_mode *Branding)
{
    game_assets *Assets = TranState->Assets;

    b32 Result = CheckForMetaInput(GameState, TranState, Input);
    if(!Result)
    {
        if(Branding->t > 3.0f)
        {
            PlayMainMenuMode(GameState, TranState);
        }
        else
        {
            Branding->t += Input->dtForFrame;
        }

        RenderLayeredScene(Assets, RenderGroup, Dim, &IntroCutscene[0], 1);
    }

    return(Result);
}

