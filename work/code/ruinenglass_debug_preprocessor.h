#if !defined(RUINENGLASS_DEBUG_PREPROCESSOR_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

enum meta_type
{
    MetaType_world_chunk,
    MetaType_u32,
    MetaType_b32,
    MetaType_entity_type,
    MetaType_v3,
    MetaType_f32,
    MetaType_sim_entity_collision_volume_group,
    MetaType_s32,
    MetaType_hit_point,
    MetaType_entity_reference,
    MetaType_v2,
    MetaType_world,
    MetaType_world_p,
    MetaType_rect2,
    MetaType_rect3,
    MetaType_sim_region,
    MetaType_sim_entity,
    MetaType_sim_entity_hash,
    MetaType_sim_entity_collision_volume,
};

// NOTE: Hacky, does not support pointers to pointers
enum member_definition_flag
{
    MetaMemberFlag_IsPointer = 0x1,
};
struct member_definition
{
    enum32(member_definition_flag) Flags;
    enum32(meta_type) Type;
    char *Name;
    u32 Offset;
};

#define RUINENGLASS_DEBUG_PREPROCESSOR_H
#endif
