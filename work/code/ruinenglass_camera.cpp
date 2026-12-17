/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

internal camera
GetStandardCamera(v3 LockOnControls, enum32(camera_xform_flag) XFormType,
                  v3 Offset)
{
    camera Result = {};

    Result.LockOnControls = LockOnControls;
    Result.NearClipPlane = 0.1f;
    Result.FarClipPlane = 100.0f;
    Result.FocalLength = 0.6f;
    Result.Offset = Offset;
    Result.XFormType = XFormType;

    return(Result);
}

internal m4x4
BuildCameraObjectMat(v3 Camera, v3 Offset)
{
    m4x4 Result = (ZRotation(Camera.Orbit) *
                   XRotation(Camera.Pitch) *
                   Translation(Offset + V3(0, 0, Camera.Dolly)));
    return(Result);
}

// COULDDO: Pass entire transform, remove need for enum "ortho" flags in SetCameraXForm()
internal void
ViewFromCamera(render_group *RenderGroup, camera *Camera, b32 Fog)
{
    m4x4 XForm = BuildCameraObjectMat(Camera->LockOnControls, Camera->Offset);
    SetCameraXform(RenderGroup, Camera->XFormType, Camera->FocalLength, M4x3(XForm),
                   Camera->NearClipPlane, Camera->FarClipPlane, Fog); // NOTE: Inverting camera xform
}

