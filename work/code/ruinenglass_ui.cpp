/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow & Matthew Pham $
   $Notice: $
   ======================================================================== */

// NOTE: Generic UI code
// TODO: Move draw functions out
internal b32
InteractionsAreEqual(debug_interaction A, debug_interaction B)
{
    b32 Result = (DebugIDsAreEqual(A.ID, B.ID) &&
                  (A.Type == B.Type) &&
                  (A.Target == B.Target) &&
                  (A.Generic == B.Generic));

    return(Result);
}

internal b32
InteractionIsHot(debug_state *DebugState, debug_interaction B)
{
    b32 Result = InteractionsAreEqual(DebugState->HotInteraction, B);

    if(B.Type == DebugInteraction_None)
    {
        Result = false;
    }

    return(Result);
}

internal b32
IsHex(char Char)
{
    b32 Result = (((Char >= '0') && (Char <= '9')) ||
                  ((Char >= 'A') && (Char <= 'F')));

    return(Result);
}

internal u32
GetHex(char Char)
{
    u32 Result = 0;

    if((Char >= '0') && (Char <= '9'))
    {
        Result = Char - '0';
    }
    else if((Char >= 'A') && (Char <= 'F'))
    {
        Result = 0xA + (Char - 'A');
    }

    return(Result);
}

// TODO: CASEY thinks the highlighting by hexcodes is ridiculous
// NOTE: Text should go through here!
internal rect2
TextOp(debug_state *DebugState, debug_text_op Op, v2 P, char *String, v4 Colour = ReadingTextPalette(White),
       f32 AtZ = 0.0f)
{
    rect2 Result = InvertedInfinityRect2();
    if(DebugState && DebugState->DebugFont)
    {
        render_group *RenderGroup = &DebugState->RenderGroup;
        loaded_font *Font = DebugState->DebugFont;
        hha_font *Info = DebugState->DebugFontInfo;

        u32 PrevCodePoint = 0;
        f32 CharScale = DebugState->FontScale;
        f32 AtTextY = P.y;
        f32 AtTextX = P.x;
        for(char *At = String;
            *At;
            )
        {
            if((At[0] == '\\') &&
               (At[1] == '#') &&
               (At[2] != 0) &&
               (At[3] != 0) &&
               (At[4] != 0))
            {
                f32 CScale = 1.0f / 9.0f;
                Colour = V4(Clamp01(CScale*(f32)(At[2] - '0')),
                            Clamp01(CScale*(f32)(At[3] - '0')),
                            Clamp01(CScale*(f32)(At[4] - '0')),
                            1.0f);
                At += 5;
            }
            else if((At[0] == '\\') &&
                    (At[1] == '^') &&
                    (At[2] != 0))
            {
                f32 CScale = 1.0f / 9.0f;
                CharScale = DebugState->FontScale*Clamp01(CScale*(f32)(At[2] - '0'));
                At += 3;
            }
            else
            {
                u32 CodePoint = *At;
                if((At[0] == '\\') &&
                   (IsHex(At[1])) &&
                   (IsHex(At[2])) &&
                   (IsHex(At[3])) &&
                   (IsHex(At[4])))
                {
                    CodePoint = ((GetHex(At[1]) << 12) |
                                 (GetHex(At[2]) << 8) |
                                 (GetHex(At[3]) << 4) |
                                 (GetHex(At[4]) << 0));
                    At += 4;
                }

                // NOTE: Advancement at the head end
                f32 AdvanceX = CharScale*GetHorizontalAdvanceForPair(Info, Font, PrevCodePoint, CodePoint);
                AtTextX += AdvanceX;

                // NOTE: Special-case spaces!
                if(CodePoint != ' ')
                {
                    bitmap_id BitmapID = GetBitmapForGlyph(RenderGroup->Assets, Info, Font, CodePoint);
                    hha_bitmap *BitmapInfo = GetBitmapInfo(RenderGroup->Assets, BitmapID);

                    // NOTE: Similar code passes that will not fall out of sync/
                    f32 BitmapScale = CharScale*(f32)BitmapInfo->Dim.y;
                    v3 BitmapOffset = V3(AtTextX, AtTextY, AtZ);
                    if(Op == DEBUGTextOp_DrawText)
                    {
                        // NOTE: Transforms (in a crazy way) assumes
                        // transforms automatically is going to be in
                        // some plane of text and the Z will just
                        // sort?
                        // TODO: HmH 295 0h53m53s - Perform the union when we draw
                        PushBitmap(RenderGroup, &DebugState->ShadowXform, BitmapID, BitmapScale,
                                   BitmapOffset + V3(2.0f, -2.0f, 0.0f), V4(0, 0, 0, 1.0f), 1.0f); // NOTE: Text shadow, moves in pixel space!
                        PushBitmap(RenderGroup, &DebugState->TextXform, BitmapID, BitmapScale,
                                   BitmapOffset, Colour, 1.0f);
                    }
                    else
                    {
                        Assert(Op == DEBUGTextOp_SizeText);

                        loaded_bitmap *Bitmap = GetBitmap(RenderGroup->Assets, BitmapID);
                        if(Bitmap)
                        {
                            object_xform Flat = DefaultFlatXform();
                            // TODO: HmH 295 0h53m53s - Extra work performed here
                            used_bitmap_dim Dim = GetBitmapDim(RenderGroup, &Flat, Bitmap, BitmapScale, BitmapOffset, 1.0f);
                            rect2 GlyphDim = RectMinDim(Dim.P.xy, Dim.Size);
                            Result = Union(Result, GlyphDim);
                        }
                    }
                }

                PrevCodePoint = CodePoint;

                ++At;
            }
        }
    }

    return(Result);
}

// NOTE: For explicit positioning
internal void
TextOutAt(debug_state *DebugState, v2 P, char *String, v4 Colour = ReadingTextPalette(White), f32 AtZ = 0.0f)
{
    TextOp(DebugState, DEBUGTextOp_DrawText, P, String, Colour, AtZ);
}

internal rect2
GetTextSize(debug_state *DebugState, char *String)
{
    rect2 Result = TextOp(DebugState, DEBUGTextOp_SizeText, V2(0, 0), String);
    return(Result);
}

internal rect2
GetTextSize(debug_state *DebugState, v2 At, char *String)
{
    rect2 Result = TextOp(DebugState, DEBUGTextOp_SizeText, At, String);
    return(Result);
}

internal f32
GetLineAdvance(debug_state *DebugState)
{
    f32 Result = GetLineAdvanceFor(DebugState->DebugFontInfo)*DebugState->FontScale;
    return(Result);
}

internal f32
GetBaseline(debug_state *DebugState)
{
    f32 Result = DebugState->FontScale*GetStartingBaselineY(DebugState->DebugFontInfo);
    return(Result);
}

internal debug_interaction
SetPointerInteraction(debug_id DebugID, void **Target, void *Value)
{
    debug_interaction Result = {};
    Result.ID = DebugID;
    Result.Type = DebugInteraction_SetPointer;
    Result.Target = Target;
    Result.Pointer = Value;

    return(Result);
}

internal debug_interaction
SetU32Interaction(debug_id DebugID, u32 *Target, u32 Value)
{
    debug_interaction Result = {};
    Result.ID = DebugID;
    Result.Type = DebugInteraction_SetU32;
    Result.Target = Target;
    Result.U32 = Value;

    return(Result);
}

internal layout
BeginLayout(debug_state *DebugState, v2 MouseP, v2 UpperLeftCorner)
{
    layout Layout = {};
    Layout.DebugState = DebugState;
    Layout.MouseP = MouseP;
    Layout.BaseCorner = Layout.At = UpperLeftCorner;
    Layout.LineAdvance = DebugState->FontScale*GetLineAdvanceFor(DebugState->DebugFontInfo);
    Layout.SpacingY = 4.0f;
    Layout.SpacingX = 4.0f;

    return(Layout);
}

internal void
EndLayout(layout *Layout)
{
}

internal layout_element
BeginElementRect(layout *Layout, v2 *Dim)
{
    layout_element Element = {};

    Element.Layout = Layout;
    Element.Dim = Dim;

    return(Element);
}

internal void
MakeElementSizable(layout_element *Element)
{
    Element->Size = Element->Dim;
}

internal void
DefaultInteraction(layout_element *Element, debug_interaction Interaction)
{
    Element->Interaction = Interaction;
}

// NOTE: Carriage Return / Line Feed
internal void
AdvanceElement(layout *Layout, rect2 ElementRect)
{
    Layout->NextYDelta = Min(Layout->NextYDelta, GetMinCorner(ElementRect).y - Layout->At.y);

    if(Layout->NoLineFeed)
    {
        Layout->At.x = GetMaxCorner(ElementRect).x + Layout->SpacingX;
    }
    else
    {
        Layout->At.y += Layout->NextYDelta - Layout->SpacingY; // TODO: Little janky
        Layout->LineInitialised = false;
    }
}

internal void
EndElement(layout_element *Element)
{
    layout *Layout = Element->Layout;
    debug_state *DebugState = Layout->DebugState;
    object_xform NoXform = DebugState->BackingXform;

    if(!Layout->LineInitialised)
    {
        Layout->At.x = Layout->BaseCorner.x + Layout->Depth*2.0f*Layout->LineAdvance;
        Layout->LineInitialised = true;
        Layout->NextYDelta = 0.0f; // TODO: There's no point to set it as a delta, there are better ways!
    }

    f32 SizeHandlePixels = 4.0f;

    v2 Frame = {0, 0};
    if(Element->Size)
    {
        Frame.x = SizeHandlePixels;
        Frame.y = SizeHandlePixels;
    }

    v2 TotalDim = *Element->Dim + 2.0f*Frame;

    v2 TotalMinCorner = V2(Layout->At.x,
                           Layout->At.y - TotalDim.y);
    v2 TotalMaxCorner = TotalMinCorner + TotalDim;

    v2 InteriorMinCorner = TotalMinCorner + Frame;
    v2 InteriorMaxCorner = InteriorMinCorner + *Element->Dim;

    rect2 TotalBounds = RectMinMax(TotalMinCorner, TotalMaxCorner);
    Element->Bounds = RectMinMax(InteriorMinCorner, InteriorMaxCorner);

    if(Element->Interaction.Type && IsInRectangle(Element->Bounds, Layout->MouseP))
    {
        DebugState->NextHotInteraction = Element->Interaction;
    }

    if(Element->Size)
    {
        PushRect(&DebugState->RenderGroup, &NoXform, RectMinMax(V2(TotalMinCorner.x, InteriorMinCorner.y),
                                                                  V2(InteriorMinCorner.x, InteriorMaxCorner.y)), 0.0f,
                 V4(0, 0, 0, 1));
        PushRect(&DebugState->RenderGroup, &NoXform, RectMinMax(V2(InteriorMaxCorner.x, InteriorMinCorner.y),
                                                                  V2(TotalMaxCorner.x, InteriorMaxCorner.y)), 0.0f,
                 V4(0, 0, 0, 1));

        PushRect(&DebugState->RenderGroup, &NoXform, RectMinMax(V2(InteriorMinCorner.x, TotalMinCorner.y),
                                                                  V2(InteriorMaxCorner.x, InteriorMinCorner.y)), 0.0f,
                 V4(0, 0, 0, 1));
        PushRect(&DebugState->RenderGroup, &NoXform, RectMinMax(V2(InteriorMinCorner.x, InteriorMaxCorner.y),
                                                                  V2(InteriorMaxCorner.x, TotalMaxCorner.y)), 0.0f,
                 V4(0, 0, 0, 1));

        debug_interaction SizeInteraction = {};
        SizeInteraction.Type = DebugInteraction_Resize;
        SizeInteraction.P = Element->Size;

        rect2 SizeBox = AddRadiusTo(
            RectMinMax(V2(InteriorMaxCorner.x, TotalMinCorner.y),
                       V2(TotalMaxCorner.x, InteriorMinCorner.y)), V2(4.0f, 4.0f));
        PushRect(&DebugState->RenderGroup, &NoXform, SizeBox, 0.0f,
                 (HotPaletteOrNot(InteractionIsHot(DebugState, SizeInteraction))));
        if(IsInRectangle(SizeBox, Layout->MouseP))
        {
            DebugState->NextHotInteraction = SizeInteraction;
        }
    }

    AdvanceElement(Layout, TotalBounds);
}

internal v2
BasicTextElement(layout *Layout, char *Text, debug_interaction ItemInteraction,
                 v4 ItemColour, v4 HotColour = HotPalette(),
                 f32 Border = 0.0f, v4 BackdropColour = V4(0, 0, 0, 0))
{
    debug_state *DebugState = Layout->DebugState;

    rect2 TextBounds = GetTextSize(DebugState, Text);
    v2 Dim = {GetDim(TextBounds).x + 2.0f*Border, Layout->LineAdvance + 2.0f*Border}; // TODO: Would rather Dim = AddRadiusTo(Dim, Border);

    layout_element LayoutElement = BeginElementRect(Layout, &Dim);
    DefaultInteraction(&LayoutElement, ItemInteraction);
    EndElement(&LayoutElement);

    b32 IsHot = InteractionIsHot(Layout->DebugState, ItemInteraction);

    if(BackdropColour.w > 0.0f) // TODO: Make the renderer do that!
    {
        PushRect(&DebugState->RenderGroup,
                 &DebugState->BackingXform, LayoutElement.Bounds, 0.0f,
                 BackdropColour);
    }

    TextOutAt(DebugState, V2(GetMinCorner(LayoutElement.Bounds).x + Border,
                             GetMaxCorner(LayoutElement.Bounds).y - Border -
                             DebugState->FontScale*GetStartingBaselineY(DebugState->DebugFontInfo)),
              Text, IsHot ? HotColour : ItemColour);

    return(Dim);
}

internal void
BeginRow(layout *Layout)
{
    ++Layout->NoLineFeed;
}

internal void
Label(layout *Layout, char *Name)
{
    debug_interaction NullInteraction = {};
    BasicTextElement(Layout, Name, NullInteraction,
                     ReadingTextPalette(White), ReadingTextPalette(White));
}

internal void
ActionButton(layout *Layout, char *Name, debug_interaction Interaction)
{
    BasicTextElement(Layout, Name, Interaction,
                     ReadingTextPalette(Grey), HotPalette(),
                     4.0f, DatavizPalette(BluishGreen));
}

internal void
BooleanButton(layout *Layout, char *Name, b32 Highlight, debug_interaction Interaction)
{
    BasicTextElement(Layout, Name, Interaction,
                     Highlight ? DatavizPalette(Orange) : ReadingTextPalette(Grey), HotPalette(),
                     4.0f, DatavizPalette(BluishGreen));
}

// STUDY: Normally you assume that you can't draw a row of buttons
// until after I know how many buttons there are in the case of
// filling a width. Where you would have to divide by the number of
// buttons that there are. But we can just stack buttons up along the way.
internal void
EndRow(layout *Layout)
{
    Assert(Layout->NoLineFeed > 0);
    --Layout->NoLineFeed;

    AdvanceElement(Layout, RectMinMax(Layout->At, Layout->At));
}

struct tooltip_buffer
{
    umm Size;
    char *Data;
};
internal tooltip_buffer
AddTooltip(debug_state *DebugState)
{
    tooltip_buffer Result;
    Result.Size = sizeof(DebugState->TooltipText[0]);
    if(DebugState->TooltipCount < Len(DebugState->TooltipText))
    {
        Result.Data = DebugState->TooltipText[DebugState->TooltipCount++];
    }
    else
    {
        // NOTE: Overfill the old one because we ran out of space
        // STUDY: Prevents buffer overruns, but this is usually for game code not debug
        Result.Data = DebugState->TooltipText[DebugState->TooltipCount - 1];
    }

    return(Result);
}

internal void
DrawTooltips(debug_state *DebugState)
{
    render_group *RenderGroup = &DebugState->RenderGroup;
    transient_clip_rect TransientClipRect(RenderGroup, DebugState->DefaultClipRect);

    layout *Layout = &DebugState->MouseTextLayout;

    forN(u32, TooltipIndex, DebugState->TooltipCount)
    {
        char *Text = DebugState->TooltipText[TooltipIndex];

        rect2 TextBounds = GetTextSize(DebugState, Text);
        v2 Dim = {GetDim(TextBounds).x, Layout->LineAdvance};

        layout_element LayoutElement = BeginElementRect(Layout, &Dim);
        EndElement(&LayoutElement);

        PushRect(&DebugState->RenderGroup,
                 &DebugState->TooltipXform, AddRadiusTo(LayoutElement.Bounds, V2(4.0f, 4.0f)), 0.0f,
                 V4(0, 0, 0, 0.7f));

        // TODO: Why not pass in tooltip transform??? Eventually make
        // Z flow through the debug system sensibly
        TextOutAt(DebugState, V2(GetMinCorner(LayoutElement.Bounds).x,
                                 GetMaxCorner(LayoutElement.Bounds).y -
                                 DebugState->FontScale*GetStartingBaselineY(DebugState->DebugFontInfo)),
                  Text, ReadingTextPalette(White), 4000.0f);
    }
}

