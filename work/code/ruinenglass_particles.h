#if !defined(RUINENGLASS_PARTICLES_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// NOTE: SOA style
#define MAX_PARTICLE_COUNT 128
#define MAX_PARTICLE_COUNT_4 (MAX_PARTICLE_COUNT/4)

// COULDDO: Can write using SIMD math directly HmH 337/338; it's fast
// now! Can be separate; don't need this in this struct anymore! Can
// operate directly on the arrays! Change back to what we had before;
// it's much slower on modern machines!
struct particle_4x
{
    v3_4x P;
    v3_4x dP;
    v3_4x ddP;
    v4_4x C;
    v4_4x dC;

    f32 FloorZ;
    s32 ChunkZ;
    u32 Pad[2];
};

struct particle_system
{
    particle_4x Particles[MAX_PARTICLE_COUNT_4];
    u32 NextParticle4;
    bitmap_id BitmapID;
};

struct particle_cache
{
    random_series FXEntropy; // NOTE: Not for gameplay ever
    particle_system FireSystem;
};

#define RUINENGLASS_PARTICLES_H
#endif
