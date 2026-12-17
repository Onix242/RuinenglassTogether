#if !defined(RUINENGLASS_CAMERA_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// TODO(chowie): Camera behaviour is in entity and world mode

enum camera_xform_flag
{
    Camera_IsOrtho = BitSet(0),
    Camera_IsDebug = BitSet(1), // NOTE: Sets game camera or debug camera
};

struct camera_xform
{
    b32 Orthographic;
    f32 FocalLength; // NOTE: How far away from monitor
    v3 CameraP; // NOTE: Offset in relation to ground etc.
};

struct camera
{
    f32 FocalLength;

    f32 NearClipPlane;
    f32 FarClipPlane;

    v3 Offset;
    v3 LockOnControls;
    enum32(camera_xform_flag) XFormType;
};

// m4x4 NoCameraXform = Identity();
internal m4x3
DefaultCameraXform(void)
{
    m4x3 Result =
    {
        V3(1, 0, 0),
        V3(0, 1, 0),
        V3(0, 0, 1),
        V3(0, 0, 0),
    };

    return(Result);
}

#define RUINENGLASS_CAMERA_H
#endif
