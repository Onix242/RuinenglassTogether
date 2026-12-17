#if !defined(PALETTE_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#define RandomPaletteFromID(Array, ID) Array[U32FromPointer(ID) % Len(Array)]

// RESOURCE(): https://jfly.uni-koeln.de/color/
// NOTE: Okabe-Ito Colourblind Palette (except black/grey)
global v3
DatavizPaletteTable[] =
{
    {0.9f, 0.6f, 0}, // Orange
    {0.35f, 0.7f, 0.9f}, // Sky Blue
    {0, 0.6f, 0.5f}, // Bluish Green
    {0.95f, 0.9f, 0.25f}, // Yellow
    {0, 0.45f, 0.7f}, // Blue
    {0.8f, 0.4f, 0}, // Vermillion
    {0.8f, 0.6f, 0.7f}, // Reddish Purple
};

enum dataviz_palette
{
    Orange,
    SkyBlue,
    BluishGreen,
    Yellow,
    Blue,
    Vermillion,
    ReddishPurple,

    DataViz_Count,
};

internal v4
DatavizPalette(enum32(dataviz_palette) Flag, f32 Alpha = 1)
{
    v4 Result = V4(DatavizPaletteTable[Flag], Alpha);
    return(Result);
}

global v3
ReadingTextPaletteTable[] =
{
    {0.9f, 0.9f, 1}, // White
    {0.1f, 0.1f, 1}, // Black
    {0.5f, 0.5f, 0.5f}, // Grey
};

enum readingtext_palette
{
    White,
    Black,
    Grey,

    ReadingText_Count,
};

internal v4
ReadingTextPalette(enum32(readingtext_palette) Flag, f32 Alpha = 1)
{
    v4 Result = V4(ReadingTextPaletteTable[Flag], Alpha);
    return(Result);
}

global v3
FogPaletteTable[] =
{
    DatavizPaletteTable[0],
    DatavizPaletteTable[1],
    DatavizPaletteTable[2],
    DatavizPaletteTable[3],
    DatavizPaletteTable[4],
    DatavizPaletteTable[5],
    DatavizPaletteTable[6],
    {0.25f, 0.25f, 0.25f}, // Fog
};

enum fog_palette
{
    // Use data viz numbers
    SilentHGrey = DataViz_Count,

    Fog_Count,
};

internal v4
FogPalette(enum32(fog_palette) Flag, f32 Alpha = 1)
{
    v4 Result = V4(FogPaletteTable[Flag], Alpha);
    return(Result);
}

//
// UI
//

internal v4
HotPalette(f32 Alpha = 1)
{
    v4 Result = V4(DatavizPaletteTable[Yellow], Alpha);
    return(Result);
}

#define HotPaletteOrNot(Cond) (Cond) ? HotPalette() : ReadingTextPalette(White)

#define PALETTE_H
#endif
