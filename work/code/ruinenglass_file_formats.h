#if !defined(RUINENGLASS_FILE_FORMATS_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

//
// IDs
//

// STUDY: Fake type for things to be passed around typed, and good
// compile-time checking, instead of void.
#pragma pack(push, 1)
struct bitmap_id
{
    u32 Value;
};

struct sound_id
{
    u32 Value;
};

struct font_id
{
    u32 Value;
};
#pragma pack(pop)

//
//
//

// NOTE: Actual max unicode codepoints!
#define ONE_PAST_MAX_FONT_CODEPOINT (0x10FFFF + 1)

enum asset_font_type
{
    FontType_Default = 0,
    FontType_Debug = 10,
};

enum asset_tag_id
{
    Tag_Smoothness,
    Tag_Flatness,
    Tag_FacingDirection, // Angle in radians off of due right
    Tag_UnicodeCodePoint,
    Tag_FontType, // NOTE: 0 Default Game Font, 10 Debug font?

    Tag_ShotIndex,
    Tag_LayerIndex,

    Tag_Count,
};

enum asset_type_id
{
    Asset_None,

    //
    // NOTE: Bitmaps
    //

    Asset_Shadow,
    Asset_Tree,
    Asset_Sword,
    //Asset_Stairwell,
    Asset_Rock,

    Asset_Grass,
    Asset_Tuft,
    Asset_Stone,

    Asset_Head,
    Asset_Cape,
    Asset_Torso,

    Asset_Font,
    // NOTE: Marking in file - probably not going to be used!
    Asset_FontGlyph,

    //
    // NOTE: Sounds
    //

    Asset_Bloop,
    Asset_Crack,
    Asset_Drop,
    Asset_Glide,
    Asset_Music,
    Asset_Puhp,

    //
    // NOTE:
    //

    Asset_OpeningCutScene,

    Asset_Count,
};

#pragma pack(push, 1)

struct hha_header
{
#define HHA_MAGIC_VALUE FILE_FORMAT_CODE('h', 'h', 'a', 'f')
    u32 MagicValue;

#define HHA_VERSION 0
    u32 Version;

    u32 TagCount;
    u32 AssetTypeCount;
    u32 AssetCount;

    // NOTE: Offsets in the file
    u64 Tags; // hha_tag[TagCount]
    u64 AssetTypes; // hha_asset_type[AssetTypeCount]
    u64 Assets; // hha_asset[AssetCount]

    // TODO: Primacy numbers for asset files?

    /* TODO: File nerfs assets

       u32 FileGUID[8];
       u32 RemovalCount;

       struct hha_asset_removal
       {
           u32 FileGUID[8];
           u32 AssetIndex;
       };
     */
};

struct hha_tag
{
    u32 ID;
    f32 Value;
};

struct hha_asset_type
{
    u32 TypeID;
    u32 FirstAssetIndex;
    u32 OnePastLastAssetIndex;
};

enum hha_sound_chain
{
    HHASoundChain_None,
    HHASoundChain_Loop,
    HHASoundChain_Advance,
};
struct hha_bitmap
{
    v2s Dim;
    v2 AlignPercentage;
    /* NOTE: Data is:

       u32 Pixels[Dim[1]][Dim[0]];
     */
};
struct hha_sound
{
    u32 SampleCount;
    u32 ChannelCount;
    enum32(hha_sound_chain) Chain;
    /* NOTE: Data is:

       s16 Channels[ChannelCount][SampleCount];
     */
};
struct hha_font_glyph
{
    u32 UnicodeCodePoint;
    bitmap_id BitmapID;
};
struct hha_font
{
    u32 OnePastHighestCodePoint;
    u32 GlyphCount;
    f32 AscenderHeight;
    f32 DescenderHeight;
    f32 ExternalLeading;
    /* NOTE: Data is:

       hha_font_glyph CodePoints[GlyphCount];
       // NOTE: Looks up two things
       f32 HorizontalAdvance[GlyphCount][GlyphCount];
    */
};
struct hha_asset
{
    // NOTE: Late-loaded thing
    u64 DataOffset;
    u32 FirstTagIndex;
    u32 OnePastLastTagIndex;
    union
    {
        hha_bitmap Bitmap;
        hha_sound Sound;
        hha_font Font;
    };
};

#pragma pack(pop)

#define RUINENGLASS_FILE_FORMATS_H
#endif
