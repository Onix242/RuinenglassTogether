/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#include "ruinenglass_particles.h"

internal void
SpawnFire(particle_cache *Cache, v3 AtPInit)
{
    if(Cache)
    {
        particle_system *System = &Cache->FireSystem;
        random_series *Entropy = &Cache->FXEntropy;

        v3_4x AtP = ToV34x(AtPInit);

        u32 ParticleIndex4 = System->NextParticle4++;
        // STUDY: Check for wrapping
        if(System->NextParticle4 >= MAX_PARTICLE_COUNT_4)
        {
            System->NextParticle4 = 0;
        }

        particle_4x *A = System->Particles + ParticleIndex4;

        A->P.x = MMSetExpr(RandomBetween(Entropy, V2(-0.05f, 0.05f)));
        A->P.y = MMSetExpr(0);
        A->P.z = MMSetExpr(0);
        A->P += AtP;

        A->dP.x = MMSetExpr(RandomBetween(Entropy, V2(-0.01f, 0.01f)));
        A->dP.y = MMSetExpr(7.0f*RandomBetween(Entropy, V2(0.7f, 1.0f)));
        A->dP.z = MMSetExpr(0.0f);

        // STUDY: NOTE: Nice puddle in X? Particle->dP = V3(RandomBetween(&Entropy, -0.5f, 0.5f), 0.0f, RandomBetween(&Entropy, 0.7f, 1.0f), 0.0f);
        A->ddP.x = MMSetExpr(0.0f);
        A->ddP.y = MMSetExpr(-9.8f);
        A->ddP.z = MMSetExpr(0.0f);

        A->C.r = MMSetExpr(RandomBetween(Entropy, V2(0.75f, 1.0f)));
        A->C.g = MMSetExpr(RandomBetween(Entropy, V2(0.75f, 1.0f)));
        A->C.b = MMSetExpr(RandomBetween(Entropy, V2(0.75f, 1.0f)));
        A->C.a = MMSetExpr(1.0f);

        A->dC.r = MMSetExpr(0.0f);
        A->dC.g = MMSetExpr(0.0f);
        A->dC.b = MMSetExpr(0.0f);
        A->dC.a = MMSetExpr(-1.0f);
    }
}

internal void
UpdateAndRenderFire(particle_system *System, random_series *Entropy, f32 dt,
                    v3 FrameDisplacementInit, render_group *RenderGroup)
{
    object_xform Xform = DefaultUprightXform();
    v3_4x FrameDisplacement = ToV34x(FrameDisplacementInit);

#if 0
    // NOTE: Particle system test
    WorldMode->ParticleCels = {};

    f32 GridScale = 0.25f;
    f32 InvGridScale = 1.0f / GridScale;
    v3 GridOrigin {-0.5f*GridScale*PARTICLE_CEL_DIM, 0.0f, 0.0f};
    foreach(u32, ParticleIndex, WorldMode->Particles)
    {
        particle *Particle = WorldMode->Particles + ParticleIndex;

        v3 P = InvGridScale*(Particle->P - GridOrigin);

        s32 X = TruncateF32ToS32(P.x);
        s32 Y = TruncateF32ToS32(P.y);

        if(X < 0) {X = 0;}
        if(X > (PARTICLE_CEL_DIM - 1)) {X = (PARTICLE_CEL_DIM - 1);}
        if(Y < 0) {Y = 0;}
        if(Y > (PARTICLE_CEL_DIM - 1)) {Y = (PARTICLE_CEL_DIM - 1);}

        particle_cel *Cel = &WorldMode->ParticleCels[Y][X];
        f32 Density = Particle->Colour.a;
        Cel->Density += Density;
        Cel->VelocityTimesDensity += Density*Particle->dP;
    }

    if(Global_Particles_ShowGrid)
    {
        forN(u32, Y, PARTICLE_CEL_DIM)
        {
            forN(u32, X, PARTICLE_CEL_DIM)
            {
                particle_cel *Cel = &WorldMode->ParticleCels[Y][X];
                f32 Alpha = Clamp01(0.1f*Cel->Density);
                PushRect(RenderGroup, EntityXform, GridScale*V3((f32)X, (f32)Y, 0) + GridOrigin, GridScale*V2(1.0f, 1.0f),
                         V4(Alpha, Alpha, Alpha, Alpha));
            }
        }
    }
#endif

    // NOTE: Particle system test
    forN(u32, ParticleIndex4, MAX_PARTICLE_COUNT_4)
    {
        particle_4x *A = System->Particles + ParticleIndex4;

#if 0
        v3 P = InvGridScale*(Particle->P - GridOrigin);

        s32 X = TruncateF32ToS32(P.x);
        s32 Y = TruncateF32ToS32(P.y);

        if(X < 1) {X = 1;}
        if(X > (PARTICLE_CEL_DIM - 2)) {X = (PARTICLE_CEL_DIM - 2);}
        if(Y < 1) {Y = 1;}
        if(Y > (PARTICLE_CEL_DIM - 2)) {Y = (PARTICLE_CEL_DIM - 2);}

        particle_cel *CelCenter = &WorldMode->ParticleCels[Y][X];
        particle_cel *CelLeft = &WorldMode->ParticleCels[Y][X - 1];
        particle_cel *CelRight = &WorldMode->ParticleCels[Y][X + 1];
        particle_cel *CelDown = &WorldMode->ParticleCels[Y - 1][X];
        particle_cel *CelUp = &WorldMode->ParticleCels[Y + 1][X];

        v3 Dispersion = {};
        f32 Dc = 1.0f;
        Dispersion += Dc*(CelCenter->Density - CelLeft->Density)*V3(-1.0f, 0.0f, 0.0f);
        Dispersion += Dc*(CelCenter->Density - CelRight->Density)*V3(1.0f, 0.0f, 0.0f);
        Dispersion += Dc*(CelCenter->Density - CelDown->Density)*V3(0.0f, -1.0f, 0.0f);
        Dispersion += Dc*(CelCenter->Density - CelUp->Density)*V3(0.0f, 1.0f, 0.0f);

        v3 EffectsddP = Particle->ddP + Dispersion;
#endif

        // NOTE: Simulate the particle forward in time
        A->P += 0.5f*Sqr(dt)*A->ddP + dt*A->dP + FrameDisplacement;
//        A->P += FrameDisplacement;
        A->dP += dt*A->ddP;
        A->C += dt*A->dC;

#if 0
        // NOTE: Bounce off ground
        if(Particle->P.y < 0.0f)
        {
            f32 CoefficientOfRestitution = 0.3f;
            f32 CoefficientOfFriction = 0.7f;
            Particle->P.y = -Particle->P.y;
            Particle->dP.y = -CoefficientOfRestitution*Particle->dP.y;
            Particle->dP.x = CoefficientOfFriction*Particle->dP.x;
        }

        // TODO: Clamp colours in the renderer?
        v4 Colour;
        Colour.r = Clamp01(Particle->Colour.r);
        Colour.g = Clamp01(Particle->Colour.g);
        Colour.b = Clamp01(Particle->Colour.b);
        Colour.a = Clamp01(Particle->Colour.a);

        if(Colour.a > 0.9f)
        {
            Colour.a = 0.9f*Clamp01MapToRange(1.0f, Colour.a, 0.9f);
        }
#endif

        // NOTE: Render the particle
        forN(u32, SubIndex, 4)
        {
            v3 P =
            {
                M(A->P.x, SubIndex),
                M(A->P.y, SubIndex),
                M(A->P.z, SubIndex),
            };

            v4 C =
            {
                M(A->C.r, SubIndex),
                M(A->C.g, SubIndex),
                M(A->C.b, SubIndex),
                M(A->C.a, SubIndex),
            };

            if(C.a > 0)
            {
                PushBitmap(RenderGroup, &Xform, System->BitmapID, 1.0f, P, C);
            }
        }
    }
}

internal void
UpdateAndRenderParticleSystems(particle_cache *Cache, f32 dt, render_group *RenderGroup,
                               v3 FrameDisplacement)
{
    TIMED_FUNCTION();
    UpdateAndRenderFire(&Cache->FireSystem, &Cache->FXEntropy, dt, FrameDisplacement,
                        RenderGroup);
}

internal void
InitParticleCache(particle_cache *Cache, game_assets *Assets)
{
    *Cache = {};

    random_series PCG;
    RandomSeed(&PCG, 1234);
    Cache->FXEntropy = PCG;

    asset_vector MatchVector = {};
    MatchVector.E[Tag_FacingDirection] = 0.0f;

    Cache->FireSystem.BitmapID = GetBestMatchBitmapFrom(Assets,
                                                        Asset_Head, &MatchVector);
}

