#if !defined(RUINENGLASS_CAMERA_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

struct camera
{
    v3 Offset;
    v3 Shift;
    v3 Circular;

    f32 FocalLength;
    f32 NearClipPlane;
    f32 FarClipPlane;
};

// TODO(chowie): Camera behaviour is in entity and world mode
#define RUINENGLASS_CAMERA_H
#endif
