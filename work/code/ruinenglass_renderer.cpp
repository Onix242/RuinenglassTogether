/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// IMPORTANT: TODO: Remove object transform altogether! See HmH
internal v3
GetRenderEntityBasisP(object_xform *ObjectXform, v3 OriginalP)
{
    v3 P = OriginalP + ObjectXform->OffsetP;
    return(P);
}

internal render_group_entry_header *
PushBuffer(render_group *RenderGroup, u32 DataSize)
{
    game_render_commands *Commands = RenderGroup->Commands;

    render_group_entry_header *Result = {};

    // TODO: Pushing with an arena!
    // NOTE: Vestigal code that walks backwards to push sort entries,
    // top down for data. Would jump into the right place.
    u8 *PushBufferEnd = Commands->PushBufferBase + Commands->MaxPushBufferSize; // STUDY: Acts like an end pointer
    if((Commands->PushBufferDataAt + DataSize) <= PushBufferEnd) // STUDY: This is check only works for code we can control, security for user input computation can fail and wrapping
    {
        Result = (render_group_entry_header *)Commands->PushBufferDataAt;
        Commands->PushBufferDataAt += DataSize;
    }
    else
    {
        // NOTE: At this point, the push buffer would overflow
        InvalidCodePath;
    }

    return(Result);
}

// NOTE: Sorting stuff in order, everything else is reversed-order
internal void
PushSortBarrier(render_group *RenderGroup, b32 TurnOffSorting)
{
    // TODO: Do we want the sort barrier again? To clump things together occasionally
}

#define PushRenderElement(Group, type) (type *)PushRenderElement_(Group, sizeof(type), RenderGroupEntryType_##type)
internal void *
PushRenderElement_(render_group *Group, u32 Size, render_group_entry_type Type)
{
    game_render_commands *Commands = Group->Commands;

    void *Result = 0;

    Size += sizeof(render_group_entry_header);
    render_group_entry_header *Push = PushBuffer(Group, Size);
    if(Push)
    {
        render_group_entry_header *Header = Push;
        Header->Type = (u16)Type;
        Result = (u8 *)Header + sizeof(*Header);
#if BUILD_SLOW
        Header->DebugTag = Group->DebugTag;
#endif
    }
    else
    {
        // NOTE: At this point, the push buffer would overflow
        InvalidCodePath;
    }

    Group->CurrentQuads = 0; // COULDDO: Might need to change this later depends on what we push!

    return(Result);
}

// NOTE: Bitmap must have a dimension and filled in
internal used_bitmap_dim
GetBitmapDim(render_group *Group, object_xform *ObjectXform,
             loaded_bitmap *Bitmap, f32 Height, v3 Offset, f32 CAlign,
             v2 XAxis = V2(1, 0), v2 YAxis = V2(0, 1))
{
    used_bitmap_dim Dim;

    Dim.Size = V2(Height*Bitmap->WidthOverHeight, Height);

    // STUDY: Alignment point was based on the flat rectilinear ground point, must be kept the same when sheared
    Dim.Align = CAlign*(Bitmap->AlignPercentage*Dim.Size);
    Dim.P.z = Offset.z;
    Dim.P.xy = Offset.xy - Dim.Align.x*XAxis - Dim.Align.y*YAxis;
    Dim.BasisP = GetRenderEntityBasisP(ObjectXform, Dim.P);

    return(Dim);
}

// NOTE: Colour Premultiply
// TODO: To implement fading to modulating/changing fog colours, you
// would have to set up directly in the renderer. You would have to
// set up a separate texture unit or shader with procedural-ness and
// specify blend per pixel with graphics API instead of colour. Adding
// another layer of complexity; another source of screen space
// data. However, the storecolour code runs once at push time.
// STUDY: Module allows alpha blending & fog effects! Only works if
// fading to black. Then, you would need a concept of a fog value to
// _blend to_ - more flexible than our purposes.
internal v4
StoreColour(v4 Source)
{
    v4 Dest;
    Dest.a = Source.a;
    Dest.rgb = Dest.a*Source.rgb;
    // STUDY: We can reverse the sense; inv modulation = higher you
    // go, more you blend in the colour. So you can init to 0;

    return(Dest);
}

internal render_entry_textured_quads *
GetCurrentQuads(render_group *Group, u32 QuadCount)
{
    game_render_commands *Commands = Group->Commands;

    if(!Group->CurrentQuads) // NOTE: Start by pushing/fill one texture quad first
    {
        Group->CurrentQuads = (render_entry_textured_quads *)
            PushRenderElement_(Group, sizeof(render_entry_textured_quads), RenderGroupEntryType_render_entry_textured_quads);
        Group->CurrentQuads->QuadCount = 0;
        Group->CurrentQuads->VertexArrayOffset = Commands->VertexCount;
        Group->CurrentQuads->Setup = Group->LastSetup;
    }

    render_entry_textured_quads *Result = Group->CurrentQuads;
    if((Commands->VertexCount + 4*QuadCount) > Commands->MaxVertexCount)
    {
        Result = 0;
    }

    return(Result);
}

// STUDY: v4 P is because some of the points requires a z-bias!
// STUDY: Putting triangles in memory, similar to how
// OpenGL fixed-function pipeline would operate
// NOTE: For pre-packed colours
internal void
PushQuad(render_group *Group, loaded_bitmap *Bitmap,
         v4 P0, v2 UV0, u32 C0,
         v4 P1, v2 UV1, u32 C1,
         v4 P2, v2 UV2, u32 C2,
         v4 P3, v2 UV3, u32 C3)
{
    game_render_commands *Commands = Group->Commands;

    render_entry_textured_quads *Entry = Group->CurrentQuads;
    Assert(Entry);

    ++Entry->QuadCount;

    // NOTE: Divide by 4 = ">> 2", one bitmap for every 4 vertices. COULDDO: Could be fancier later!
    Commands->QuadBitmaps[Commands->VertexCount / 4] = Bitmap;
    textured_vertex *Vert = Commands->VertexArray + Commands->VertexCount;
    Commands->VertexCount += 4;

    // STUDY: This only works because of glDrawArrays TriangleStrip,
    // but wouldn't work when switching over to texture atlas (use UV
    // or texture array - atlas + depth, to pick out part of the image
    // we wanted) or cards specifying per primitive like Nvidia.
    // NOTE: Lower triangle
    Vert[0].P = P0;
    Vert[0].UV = UV0;
    Vert[0].Colour = C0;

    Vert[1].P = P3;
    Vert[1].UV = UV3;
    Vert[1].Colour = C3;

    Vert[2].P = P1;
    Vert[2].UV = UV1;
    Vert[2].Colour = C1;

    // NOTE: Upper triangle
    Vert[3].P = P2;
    Vert[3].UV = UV2;
    Vert[3].Colour = C2;
}

internal void
PushLineSegment(render_group *RenderGroup, loaded_bitmap *Bitmap,
                v3 FromP, v4 FromCf32, v3 ToP, v4 ToCf32, f32 Thickness) // NOTE: Thickness is in world space
{
    // COULDDO: Map the entire texture to a line for now, when and why
    // would you use texture mapping for lines?
    u32 FromC = RGBAPack4x8(255.0f*FromCf32);
    u32 ToC = RGBAPack4x8(255.0f*ToCf32);

    v3 CameraZ = RenderGroup->GameXForm.Delta.z;
    v3 Line = ToP - FromP;
    // COULDDO(chowie): This is similar enough to TripleScalar?
    Line -= Dot(CameraZ, Line)*CameraZ; // NOTE: Removes line segment not in plane of the screen
    v3 LinePerp = Cross(CameraZ, Line);
    f32 LinePerpLen = Length(LinePerp); // NOTE: Acts as NOZ()
#if 0
    if(LinePerpLen < Thickness) // STUDY: As line vector gets close to 0, we basically get no vector at all
    {
        LinePerp = RenderGroup->DebugXForm.Y;
    }
    else
#endif
    {
        LinePerp /= LinePerpLen;
    }

    LinePerp *= Thickness;

    // NOTE: We'll never bias the Z
    v4 P0 = V4(FromP - LinePerp, 0);
    v2 UV0 = {0, 0};
    u32 C0 = FromC;
    
    v4 P1 = V4(ToP - LinePerp, 0);
    v2 UV1 = {1, 0};
    u32 C1 = ToC;
    
    v4 P2 = V4(ToP + LinePerp, 0);
    v2 UV2 = {1, 1};
    u32 C2 = ToC;
    
    v4 P3 = V4(FromP + LinePerp, 0);
    v2 UV3 = {0, 1};
    u32 C3 = FromC;

    PushQuad(RenderGroup, Bitmap,
             P0, UV0, C0,
             P1, UV1, C1,
             P2, UV2, C2,
             P3, UV3, C3);
}

// NOTE: For pack colours for you
internal void
PushQuad(render_group *Group, loaded_bitmap *Bitmap,
         v4 P0, v2 UV0, v4 C0,
         v4 P1, v2 UV1, v4 C1,
         v4 P2, v2 UV2, v4 C2,
         v4 P3, v2 UV3, v4 C3)
{
    PushQuad(Group, Bitmap,
             P0, UV0, RGBAPack4x8(255.0f*C0),
             P1, UV1, RGBAPack4x8(255.0f*C1),
             P2, UV2, RGBAPack4x8(255.0f*C2),
             P3, UV3, RGBAPack4x8(255.0f*C3));
}

internal void
PushBitmap(render_group *Group, object_xform *ObjectXform,
           loaded_bitmap *Bitmap, f32 Height, v3 Offset, v4 Colour,
           f32 CAlign = 1.0f, v2 XAxis2 = V2(1, 0), v2 YAxis2 = V2(0, 1))
{
    // NOTE: Guard for 0-width bitmap for some reason to
    // prevent crashing; rather not render anything.
    if(Bitmap->Dim.Width && Bitmap->Dim.Height)
    {
        used_bitmap_dim Dim = GetBitmapDim(Group, ObjectXform, Bitmap, Height, Offset, CAlign,
                                           XAxis2, YAxis2);
        v2 Size = Dim.Size;

        render_entry_textured_quads *Entry = GetCurrentQuads(Group, 1);
        // NOTE: Ensures there is space. Otherwise, it is discarded
        if(Entry)
        {
            v3 MinP = Dim.BasisP;
            f32 ZBias = 0.0f;
            v4 PremulColour = StoreColour(Colour);
            v3 XAxis = Size.x*V3(XAxis2, 0.0f);
            v3 YAxis = Size.y*V3(YAxis2, 0.0f);

            if(ObjectXform->Upright)
            {
                ZBias = 0.25f*Height;

                // NOTE: Straight 90 deg upright
                v3 XAxis0 = Size.x*V3(XAxis2.x, 0.0f, XAxis2.y);
                v3 YAxis0 = Size.y*V3(YAxis2.x, 0.0f, YAxis2.y);
                // STUDY: Sprite card billboarding - camera axis if the sprite isn't flat TODO: Check HmH 366 again for billboarding!
                v3 XAxis1 = Size.x*(XAxis2.x*Group->GameXForm.Delta.x + XAxis2.y*Group->GameXForm.Delta.y);
                v3 YAxis1 = Size.y*(YAxis2.x*Group->GameXForm.Delta.x + YAxis2.y*Group->GameXForm.Delta.y);

                // NOTE: Blend between upright and angled to camera
                XAxis = XAxis1;
                YAxis = YAxis1;
                YAxis.z = Lerp(YAxis0.z, 0.8f, YAxis1.z);
            }

            // STUDY: Blow out UV data internal!
            v2 OneTexelUV = 1.0f/V2i(Bitmap->Dim);
            v2 MinUV = V2(OneTexelUV.u, OneTexelUV.v);
            v2 MaxUV = V2(1.0f - OneTexelUV.u, 1.0f - OneTexelUV.v);

            u32 PackColour = RGBAPack4x8(255.0f*PremulColour);

            // TODO: STUDY: I won't need Z-bias, so change back to V3! Before HmH 368

            // NOTE: Starts from the bottom left corner, not by half-dim
            v4 MinXMinY = V4(MinP, 0.0f);
            v4 MinXMaxY = V4(MinP + YAxis, ZBias);
            v4 MaxXMinY = V4(MinP + XAxis, 0.0f);
            v4 MaxXMaxY = V4(MinP + XAxis + YAxis, ZBias);

            PushQuad(Group, Bitmap,
                     MinXMinY, V2(MinUV.x, MinUV.y), PackColour, // NOTE: Lower triangle
                     MaxXMinY, V2(MaxUV.x, MinUV.y), PackColour,
                     MaxXMaxY, V2(MaxUV.x, MaxUV.y), PackColour,
                     MinXMaxY, V2(MinUV.x, MaxUV.y), PackColour); // NOTE: Upper triangle
        }
    }
}

internal void
PushBitmap(render_group *Group, object_xform *ObjectXform,
           bitmap_id ID, f32 Height, v3 Offset, v4 Colour,
           f32 CAlign = 1.0f, v2 XAxis = V2(1, 0), v2 YAxis = V2(0, 1))
{
    loaded_bitmap *Bitmap = GetBitmap(Group->Assets, ID);
    // COULDDO: Don't want every load bitmap to have it's own thread;
    // only those associated to the main thread should. Had
    // RenderedInBackground for ground chunks.
    if(Bitmap)
    {
        PushBitmap(Group, ObjectXform, Bitmap, Height, Offset, Colour,
                   CAlign, XAxis, YAxis);
    }
    else
    {
        LoadBitmap(Group->Assets, ID, false);
    }
}

internal void
PushCube(render_group *Group, loaded_bitmap *Bitmap, v3 P, v2 Dim, v4 Colour)
{
    render_entry_textured_quads *Entry = GetCurrentQuads(Group, 6);
    // NOTE: Ensures there is space. Otherwise, it is discarded
    if(Entry)
    {
        f32 Nx = P.x - Dim.Radius;
        f32 Px = P.x + Dim.Radius;
        f32 Ny = P.y - Dim.Radius;
        f32 Py = P.y + Dim.Radius;
        f32 Nz = P.z - Dim.Height;
        f32 Pz = P.z;

        // TODO: I don't need a Z-bias?
        // STUDY: A trick to find the top and bottom of
        // the cube, look at Z-axis, all 4 are Pz (P0-3)
        // and Nz (P4-7)
        v4 P0 = {Nx, Ny, Pz, 0};
        v4 P1 = {Px, Ny, Pz, 0};
        v4 P2 = {Px, Py, Pz, 0};
        v4 P3 = {Nx, Py, Pz, 0};

        v4 P4 = {Nx, Ny, Nz, 0};
        v4 P5 = {Px, Ny, Nz, 0};
        v4 P6 = {Px, Py, Nz, 0};
        v4 P7 = {Nx, Py, Nz, 0};

        v4 TopColour = StoreColour(Colour);
        v4 BotColour = {0, 0, 0, TopColour.a};

        // NOTE: Colour wash, top colour should be the
        // brightest version, sides will be dimmer the
        // slower it goes.
        v4 CTop = V4(0.75f*TopColour.rgb, TopColour.a);
        v4 CBot = V4(0.25f*TopColour.rgb, TopColour.a);

        v2 T0 = {0, 0};
        v2 T1 = {1, 0};
        v2 T2 = {1, 1};
        v2 T3 = {0, 1};

        // STUDY: Counter-clockwise for culling
        //        -x+y-z           +x+y-z
        //          7______________6
        //          /             /|
        //         /             / |
        //        /             /  |
        //-x+y+z /      +x+y+z /   |
        //     3/_____________/2   |
        //      |             |    |
        //      |             |    |
        //      |             |    |
        //      | -x-y-z      |    |
        //      |   4         |    |5 +x-y-z
        //      |             |   /
        //      |             |  /
        //      |             | /
        //     0|_____________|/1 +x+y-z
        // -x-y+z

        PushQuad(Group, Bitmap,
                 P0, T0, TopColour,
                 P1, T1, TopColour,
                 P2, T2, TopColour,
                 P3, T3, TopColour);

        PushQuad(Group, Bitmap,
                 P7, T0, BotColour,
                 P6, T1, BotColour,
                 P5, T2, BotColour,
                 P4, T3, BotColour);

        PushQuad(Group, Bitmap,
                 P4, T0, CBot,
                 P5, T1, CBot,
                 P1, T2, CTop,
                 P0, T3, CTop);

        PushQuad(Group, Bitmap,
                 P2, T0, CTop,
                 P6, T1, CBot,
                 P7, T2, CBot,
                 P3, T3, CTop);

        PushQuad(Group, Bitmap,
                 P1, T0, CTop,
                 P5, T1, CBot,
                 P6, T2, CBot,
                 P2, T3, CTop);

        PushQuad(Group, Bitmap,
                 P7, T0, CBot,
                 P4, T1, CBot,
                 P0, T2, CTop,
                 P3, T3, CTop);
    }
}

internal void
PushCube(render_group *Group, bitmap_id ID, v3 P, v2 Dim, v4 Colour)
{
    loaded_bitmap *Bitmap = GetBitmap(Group->Assets, ID);
    if(Bitmap)
    {
        PushCube(Group, Bitmap, P, Dim, Colour);
    }
    else
    {
        LoadBitmap(Group->Assets, ID, false);
    }
}

internal void
PushVolumeOutline(render_group *Group, object_xform *ObjectXform, rect3 Rectangle, v4 Colour, f32 Thickness = 0.1f)
{
    render_entry_textured_quads *Entry = GetCurrentQuads(Group, 6);
    // NOTE: Ensures there is space. Otherwise, it is discarded
    if(Entry)
    {
        loaded_bitmap *Bitmap = Group->Commands->WhiteBitmap;

        v3 OffsetP = ObjectXform->OffsetP;

        // STUDY: Vertices = 2^3 = 8, Edges between any pair of
        // vertices where only one differs = 12.
        f32 Nx = OffsetP.x + Rectangle.Min.x;
        f32 Px = OffsetP.x + Rectangle.Max.x;
        f32 Ny = OffsetP.y + Rectangle.Min.y;
        f32 Py = OffsetP.y + Rectangle.Max.y;
        f32 Nz = OffsetP.z + Rectangle.Min.z;
        f32 Pz = OffsetP.z + Rectangle.Max.z;

        // TODO: I don't need a Z-bias?
        // STUDY: A trick to find the top and bottom of
        // the cube, look at Z-axis, all 4 are Pz (P0-3)
        // and Nz (P4-7)
        v3 P0 = {Nx, Ny, Pz};
        v3 P1 = {Px, Ny, Pz};
        v3 P2 = {Px, Py, Pz};
        v3 P3 = {Nx, Py, Pz};

        v3 P4 = {Nx, Ny, Nz};
        v3 P5 = {Px, Ny, Nz};
        v3 P6 = {Px, Py, Nz};
        v3 P7 = {Nx, Py, Nz};

        v4 C = StoreColour(Colour);

        // STUDY: Counter-clockwise for culling
        //        -x+y-z           +x+y-z
        //          7______________6
        //          /             /|
        //         /             / |
        //        /             /  |
        //-x+y+z /      +x+y+z /   |
        //     3/_____________/2   |
        //      |             |    |
        //      |             |    |
        //      |             |    |
        //      | -x-y-z      |    |
        //      |   4         |    |5 +x-y-z
        //      |             |   /
        //      |             |  /
        //      |             | /
        //     0|_____________|/1 +x+y-z
        // -x-y+z

        PushLineSegment(Group, Bitmap, P0, C, P1, C, Thickness);
        PushLineSegment(Group, Bitmap, P0, C, P3, C, Thickness);
        PushLineSegment(Group, Bitmap, P0, C, P4, C, Thickness);

        PushLineSegment(Group, Bitmap, P2, C, P1, C, Thickness);
        PushLineSegment(Group, Bitmap, P2, C, P3, C, Thickness);
        PushLineSegment(Group, Bitmap, P2, C, P6, C, Thickness);

        PushLineSegment(Group, Bitmap, P5, C, P1, C, Thickness);
        PushLineSegment(Group, Bitmap, P5, C, P4, C, Thickness);
        PushLineSegment(Group, Bitmap, P5, C, P6, C, Thickness);

        PushLineSegment(Group, Bitmap, P7, C, P3, C, Thickness);
        PushLineSegment(Group, Bitmap, P7, C, P4, C, Thickness);
        PushLineSegment(Group, Bitmap, P7, C, P6, C, Thickness);
    }
}

internal loaded_font *
PushFont(render_group *Group, font_id ID)
{
    loaded_font *Font = GetFont(Group->Assets, ID);
    if(Font)
    {
        // NOTE: Nothing to do!
    }
    else
    {
        LoadFont(Group->Assets, ID, false);
    }

    return(Font);
}

internal void
PushRect(render_group *Group, object_xform *ObjectXform,
         v3 Offset, v2 Dim, v4 Colour)
{
    v3 P = (Offset - V3(0.5f*Dim, 0));
    v3 BasisP = GetRenderEntityBasisP(ObjectXform, P);
    v2 ScaledDim = Dim;

    render_entry_textured_quads *Entry = GetCurrentQuads(Group, 1);
    // NOTE: Ensures there is space. Otherwise, it is discarded
    if(Entry)
    {
        v4 PremulColour = StoreColour(Colour);
        u32 C = RGBAPack4x8(255.0f*PremulColour);

        v3 MinP = BasisP;
        v3 MaxP = BasisP + V3(ScaledDim, 0);

        v2 MinUV = {0, 0};
        v2 MaxUV = {1, 1};

        loaded_bitmap *Bitmap = Group->Commands->WhiteBitmap;
        PushQuad(Group, Bitmap,
                 V4(MinP.x, MinP.y, MinP.z, 0), V2(MinUV.x, MinUV.y), C, // NOTE: Lower triangle
                 V4(MaxP.x, MinP.y, MinP.z, 0), V2(MaxUV.x, MinUV.y), C,
                 V4(MaxP.x, MaxP.y, MinP.z, 0), V2(MaxUV.x, MaxUV.y), C,
                 V4(MinP.x, MaxP.y, MinP.z, 0), V2(MinUV.x, MaxUV.y), C); // NOTE: Upper triangle
    }
}

internal void
PushRect(render_group *Group, object_xform *ObjectXform, rect2 Rectangle, f32 Z, v4 Colour)
{
    PushRect(Group, ObjectXform, V3(GetCenter(Rectangle), Z), GetDim(Rectangle), Colour);
}

internal void
PushRectOutline(render_group *Group, object_xform *ObjectXform, v3 Offset, v2 Dim, v4 Colour, f32 Thickness = 0.1f)
{
    // NOTE: Top and bottom
    PushRect(Group, ObjectXform, Offset - V3(0, 0.5f*Dim.y, 0), V2(Dim.x - Thickness - 0.01f, Thickness), Colour);
    PushRect(Group, ObjectXform, Offset + V3(0, 0.5f*Dim.y, 0), V2(Dim.x - Thickness - 0.01f, Thickness), Colour);

    // NOTE: Left and right
    PushRect(Group, ObjectXform, Offset - V3(0.5f*Dim.x, 0, 0), V2(Thickness, Dim.y + Thickness), Colour);
    PushRect(Group, ObjectXform, Offset + V3(0.5f*Dim.x, 0, 0), V2(Thickness, Dim.y + Thickness), Colour);
}

internal void
PushRectOutline(render_group *Group, object_xform *ObjectXform, rect2 Rectangle, f32 Z, v4 Colour, f32 Thickness = 0.1f)
{
    PushRectOutline(Group, ObjectXform, V3(GetCenter(Rectangle), Z), GetDim(Rectangle), Colour, Thickness);
}

internal void
Clear(render_group *Group, v4 Colour)
{
    Group->Commands->ClearColour = Colour;
    Group->LastSetup.FogColour = Colour.rgb; // V3(Square(Colour.r), Square(Colour.g), Square(Colour.b)); // NOTE: Same can clear to more fade into the background
}

internal void
PushBlendRenderTarget(render_group *Group, f32 Alpha, u32 SourceRenderTargetIndex)
{
    PushSortBarrier(Group, false);

    render_entry_blend_render_target *Blend =
        PushRenderElement(Group, render_entry_blend_render_target);

    Blend->SourceTargetIndex = SourceRenderTargetIndex;
    Blend->Alpha = Alpha;

    PushSortBarrier(Group, false);
}

// RESOURCE: https://stijnoomes.com/laws-of-rational-trigonometry/height-of-the-center-of-projection/
// STUDY: See if I can use this blog post to make calculating easier, instead of similar triangles
internal f32
FitCameraDistToHalfDim(f32 FocalLength, f32 MonitorHalfDimInMeters, f32 HalfDimInMeters)
{
    // NOTE: Or can be written like dv*(dw/vw)
    f32 Result = (FocalLength*HalfDimInMeters) / MonitorHalfDimInMeters; // NOTE: Monitor cannot be divided by 0, no need to guard
    return(Result);
}

internal v2
FitCameraDistToHalfDim(f32 FocalLength, f32 MonitorHalfDimInMeters, v2 HalfDimInMeters)
{
    v2 Result =
    {
        FitCameraDistToHalfDim(FocalLength, MonitorHalfDimInMeters, HalfDimInMeters.x),
        FitCameraDistToHalfDim(FocalLength, MonitorHalfDimInMeters, HalfDimInMeters.y),
    };

    return(Result);
}

// IMPORTANT: Proj, combines both world camera transform + projection
// matrix, no need to convert back to camera space at end of function.
internal v3
Unproject(render_group *Group, render_xform *XForm, // NOTE: Debug picking can unproj from debug camera, world sim can be from the game camera
          v2 PixelsXY, f32 WorldDistanceFromCameraZ) // STUDY: PixelsXY = screen coords in pixels
{

    // STUDY: Trying to find a z-value (negative in this case because
    // of right handed coord) to figure out where in clip space based
    // on the world distance, we would be
    v4 ProbeZ = V4(XForm->Delta.p - WorldDistanceFromCameraZ*XForm->Delta.z, 1.0f); // NOTE: To set w coord 0.0f will always be relative to the camera's location, and not a positional coord
    ProbeZ = XForm->Proj.Forward*ProbeZ;
//    f32 ClipZ = ProbeZ.z / ProbeZ.w;

    v2 ScreenCenter = 0.5f*Group->ScreenDim;

    // COULDDO: For an infinite far camera (reverse camera Z) would
    // have to undo 2.0f below
    // STUDY: Undo OpenGL projection for screen coord InvScreenDim to
    // put back to -1 to 1 to reverse transform
    v2 ClipspaceXY = (PixelsXY - ScreenCenter);
    ClipspaceXY.x *= 2.0f / Group->ScreenDim.x;
    ClipspaceXY.y *= 2.0f / Group->ScreenDim.y;

    ClipspaceXY.x *= ProbeZ.w;
    ClipspaceXY.y *= ProbeZ.w;

    // NOTE: Literal distance from camera is the z, not scalar transform
    v4 Clip = V4(ClipspaceXY.x, ClipspaceXY.y, ProbeZ.z, ProbeZ.w);

    v4 WorldP = XForm->Proj.Inverse*Clip;
    v3 Result = WorldP.xyz;

    return(Result);
}

// STUDY: Object transform has offset, gets applied at
// GetBitmapDim/GetBasisEntityBasisP (could be improved and a
// little wonky)
// v3 ObjectP = WorldP - ObjectXform.OffsetP;

// NOTE: Camera rect gets bigger/smaller depending on how far camera,
// unproject to show what the camera can see.
internal rect3
GetCameraRectangleAtDistance(render_group *Group, f32 WorldDistanceFromCameraZ)
{
    // STUDY: Unproject screen represents a rect that camera can view
    // at a certain distance
    v3 MinCorner = Unproject(Group, &Group->GameXForm, V2(0, 0), WorldDistanceFromCameraZ);
    v3 MaxCorner = Unproject(Group, &Group->GameXForm, Group->ScreenDim, WorldDistanceFromCameraZ);

    rect3 Result = RectMinMax(MinCorner, MaxCorner);

    return(Result);
}

// NOTE: Point where the camera is looking
internal rect3
GetCameraRectangleAtTarget(render_group *Group, f32 Z)
{
    rect3 Result = GetCameraRectangleAtDistance(Group, Z);
    return(Result);
}

// STUDY: Isn't going to be often, so CASEY's okay about copying matrices around.
// COULDDO: Be aware if pushing setups alot, be careful with passing matrices around!
// NOTE: Create clip rect, render target or camera transform. Want to
// store to modify one or the other.
inline void
PushSetup(render_group *RenderGroup, render_setup *NewSetup)
{
    if(RenderGroup->Commands->MaxRenderTargetIndex < NewSetup->RenderTargetIndex)
    {
        RenderGroup->Commands->MaxRenderTargetIndex = NewSetup->RenderTargetIndex;
    }

    // STUDY: We don't need pushrenderelement any more, or chain
    // together quads. We just need a new setup.
    RenderGroup->LastSetup = *NewSetup;
    RenderGroup->CurrentQuads = 0; // NOTE: Buffer quads, a new setup per quads.
}

// NOTE: Converts world space -> screen space
internal v2
WorldToScreenPoint(render_group *RenderGroup, object_xform *ObjectXform, v3 WorldP)
{
    v4 P = RenderGroup->LastSetup.Proj*V4((WorldP + ObjectXform->OffsetP), 1.0f);
    P.xyz /= P.w; // NOTE: Perspective divide

    // STUDY: Mapping screen dim to -1 to 1:
    // f(x) = ax + b
    // f(-1) = 0
    // f(1) = w
    // f(-1) = 0 = -a+b, f(1) = w = a+b
    // a = b, w = 2a (or a = w/2)
    // (w/2)x + (w/2)
    // Simplify, (w/2) + 1
    // NOTE: Goes from -1 to 1, need to convert to 0-1
    P.x = 0.5f*RenderGroup->ScreenDim.x*(P.x + 1.0f);
    P.y = 0.5f*RenderGroup->ScreenDim.y*(P.y + 1.0f);

    return(P.xy);
}

// COULDDO: Pass as center dim? Or min or max? HmH D379 5:00
// NOTE: In world space
internal rect2i
GetClipRect(render_group *RenderGroup, object_xform *ObjectXform, v3 Offset, v2 Dim)
{
    v2 MinCorner = WorldToScreenPoint(RenderGroup, ObjectXform, Offset);
    v2 MaxCorner = WorldToScreenPoint(RenderGroup, ObjectXform, Offset + V3(Dim, 0));

    rect2i Result = RectMinMax(RoundF32ToU32(MinCorner.x),
                               RoundF32ToU32(MinCorner.y),
                               RoundF32ToU32(MaxCorner.x),
                               RoundF32ToU32(MaxCorner.y));
    return(Result);
}

internal rect2i
GetClipRect(render_group *RenderGroup, object_xform *ObjectXform, rect2 Rectangle, f32 Z)
{
    rect2i Result = GetClipRect(RenderGroup, ObjectXform, V3(Rectangle.Min, Z),
                                GetDim(Rectangle));
    return(Result);
}

internal m4x3
DefaultCameraXform(void)
{
    m4x3 Result =
    {
        V3(1, 0, 0), // TODO: Integrate m3x3 identity matrix in math.h?
        V3(0, 1, 0), // m4x4 NoCameraXform = Identity();
        V3(0, 0, 1),
        V3(0, 0, 0),
    };

    return(Result);
}

// NOTE: "v3 CameraX, v3 CameraY, v3 CameraZ, v3 CameraP" params are for shearing!
// COULDDO: Change back to m4x4 in param before Day 365 change, so Day
// 364! Pass default params as identity matrix?
internal void
SetCameraXform(render_group *RenderGroup, u32 Flags, f32 FocalLength,
               m4x3 Camera = DefaultCameraXform(), // COULDDO: Pass entire transform, remove need for enum "ortho" flags
               f32 NearClipPlane = 0.1f, f32 FarClipPlane = 100.0f,
               b32 Fog = false)
{
    b32 IsOrtho = (Flags & Camera_IsOrtho);
    b32 IsDebug = (Flags & Camera_IsDebug);
    f32 b = SafeRatio1((f32)RenderGroup->Commands->Dim.Width, (f32)RenderGroup->Commands->Dim.Height); // COULDDO: Have renderer not run at {0, 0} dim and cut safe ratio

    render_xform *XForm = IsDebug ? &RenderGroup->DebugXForm : &RenderGroup->GameXForm; // STUDY: Write it where you want it to go!

    render_setup NewSetup = RenderGroup->LastSetup;

    m4x4_inv Proj;
    if(IsOrtho)
    {
        Proj = OrthographicProj(b, NearClipPlane, FarClipPlane);
    }
    else
    {
        Proj = PerspectiveProj(b, FocalLength, NearClipPlane, FarClipPlane);
    }

    if(Fog)
    {
        NewSetup.FogDirection = -Camera.z;
        NewSetup.FogStartDistance = 8.0f;
        NewSetup.FogEndDistance = 15.0f;
    }
    else
    {
        NewSetup.FogDirection = V3(0, 0, 0);
    }

    XForm->Delta = Camera;
    NewSetup.CameraP = Camera.p; // TODO: Use camera.p?

    m4x4_inv CameraC = CameraXform(Camera);
    XForm->Proj.Forward = Proj.Forward*CameraC.Forward; // STUDY: Remember right-most (being camera transform) comes first before projection
    XForm->Proj.Inverse = CameraC.Inverse*Proj.Inverse;

    NewSetup.Proj = XForm->Proj.Forward;

    PushSetup(RenderGroup, &NewSetup);

    if(!IsDebug)
    {
        RenderGroup->DebugXForm = RenderGroup->GameXForm;
    }
}

internal void
PushRenderTarget(render_group *RenderGroup, u32 RenderTargetIndex)
{
    render_setup NewSetup = RenderGroup->LastSetup;
    NewSetup.RenderTargetIndex = RenderGroup->LastSetup.RenderTargetIndex;

    PushSetup(RenderGroup, &NewSetup);
}

internal render_group
BeginRenderGroup(game_assets *Assets, game_render_commands *Commands, v2s PixelDim)
{
    render_group Result = {};

    Result.Assets = Assets;
    Result.Commands = Commands;
    Result.ScreenDim = V2i(PixelDim.Width, PixelDim.Height);

    render_setup NewSetup = {};
    NewSetup.FogStartDistance = 0.0f;
    NewSetup.FogEndDistance = 1.0f; // NOTE: Any value as long as not start distance
    NewSetup.ClipRect = RectMinDim(0, 0, PixelDim.Width, PixelDim.Height);
    NewSetup.Proj = Identity();

    // COULDDO: No one uses this, push something to not render anything?
    PushSetup(&Result, &NewSetup);

    return(Result);
}

internal void
EndRenderGroup(render_group *RenderGroup)
{
    // TODO: 
    // RenderGroup->Commands->MissingResourceCount += RenderGroup->MissingResourceCount;
}

internal void
BeginQuads(render_group *RenderGroup)
{
//    render_entry_textured_quads *
}

internal void
EndQuads(render_group *RenderGroup)
{
}

