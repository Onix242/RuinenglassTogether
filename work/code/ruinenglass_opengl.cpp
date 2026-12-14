/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

#define GL_DEBUG_SEVERITY_HIGH            0x9146
#define GL_DEBUG_SEVERITY_MEDIUM          0x9147
#define GL_DEBUG_SEVERITY_LOW             0x9148
#define GL_DEBUG_TYPE_MARKER              0x8268
#define GL_DEBUG_TYPE_PUSH_GROUP          0x8269
#define GL_DEBUG_TYPE_POP_GROUP           0x826A
#define GL_DEBUG_SEVERITY_NOTIFICATION    0x826B

#define GL_DEBUG_OUTPUT_SYNCHRONOUS       0x8242
#define GL_ARRAY_BUFFER                   0x8892

#define GL_STREAM_DRAW                    0x88E0
#define GL_STREAM_READ                    0x88E1
#define GL_STREAM_COPY                    0x88E2
#define GL_STATIC_DRAW                    0x88E4
#define GL_STATIC_READ                    0x88E5
#define GL_STATIC_COPY                    0x88E6
#define GL_DYNAMIC_DRAW                   0x88E8
#define GL_DYNAMIC_READ                   0x88E9
#define GL_DYNAMIC_COPY                   0x88EA

// RESOURCE(): - https://registry.khronos.org/OpenGL/api/GL/glcorearb.h
// RESOURCE: https://registry.khronos.org/OpenGL/extensions/ARB/ARB_framebuffer_sRGB.txt or https://registry.khronos.org/OpenGL/extensions/EXT/EXT_framebuffer_sRGB.txt
#define GL_CLAMP_TO_EDGE                  0x812F

#define GL_FRAMEBUFFER_SRGB               0x8DB9
#define GL_SRGB8_ALPHA8                   0x8C43

#define GL_SHADING_LANGUAGE_VERSION       0x8B8C
#define GL_FRAGMENT_SHADER                0x8B30
#define GL_VERTEX_SHADER                  0x8B31
#define GL_COMPILE_STATUS                 0x8B81
#define GL_LINK_STATUS                    0x8B82
#define GL_VALIDATE_STATUS                0x8B83

#define GL_FRAMEBUFFER                    0x8D40
#define GL_READ_FRAMEBUFFER               0x8CA8
#define GL_DRAW_FRAMEBUFFER               0x8CA9
#define GL_COLOR_ATTACHMENT0              0x8CE0
#define GL_FRAMEBUFFER_COMPLETE           0x8CD5

#define GL_MULTISAMPLE                    0x809D
#define GL_SAMPLE_ALPHA_TO_COVERAGE       0x809E
#define GL_SAMPLE_ALPHA_TO_ONE            0x809F
#define GL_SAMPLE_COVERAGE                0x80A0
#define GL_SAMPLE_BUFFERS                 0x80A8
#define GL_SAMPLES                        0x80A9
#define GL_SAMPLE_COVERAGE_VALUE          0x80AA
#define GL_TEXTURE_2D_MULTISAMPLE         0x9100
#define GL_MAX_SAMPLES                    0x8D57
#define GL_MAX_COLOR_TEXTURE_SAMPLES      0x910E
#define GL_MAX_DEPTH_TEXTURE_SAMPLES      0x910F

#define GL_DEPTH_ATTACHMENT               0x8D00
#define GL_DEPTH_COMPONENT16              0x81A5
#define GL_DEPTH_COMPONENT24              0x81A6
#define GL_DEPTH_COMPONENT32              0x81A7
#define GL_DEPTH_COMPONENT32F             0x8CAC

// NOTE: Windows-specific
#define WGL_CONTEXT_MAJOR_VERSION_ARB           0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB           0x2092
#define WGL_CONTEXT_LAYER_PLANE_ARB             0x2093
#define WGL_CONTEXT_FLAGS_ARB                   0x2094
#define WGL_CONTEXT_PROFILE_MASK_ARB            0x9126

#define WGL_CONTEXT_DEBUG_BIT_ARB               0x0001
#define WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB  0x0002

#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB        0x00000001
#define WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB 0x00000002

#define GL_NUM_EXTENSIONS                 0x821D

GL_DEBUG_CALLBACK(OpenGLDebugCallback)
{
    // TODO: Check severity for medium/high messages?
    if(severity == GL_DEBUG_SEVERITY_HIGH)
    {
        char *ErrorMessage = (char *)message;
        Assert(!"OpenGL error encountered");
    }
}

internal opengl_info
OpenGLGetInfo(b32 ModernContext)
{
    opengl_info Result = {};

    Result.ModernContext = ModernContext;
    Result.Vendor = (char *)glGetString(GL_VENDOR);
    Result.Renderer = (char *)glGetString(GL_RENDERER);
    Result.Version = (char *)glGetString(GL_VERSION);
    if(Result.ModernContext)
    {
        Result.ShadingLanguageVersion = (char *)glGetString(GL_SHADING_LANGUAGE_VERSION);
    }
    else
    {
        Result.ShadingLanguageVersion = "(none)";
    }

    GLint ExtensionCount = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &ExtensionCount);
    forN(GLint, ExtensionIndex, ExtensionCount)
    {
        char *ExtensionName = (char *)glGetStringi(GL_EXTENSIONS, ExtensionIndex);

        // STUDY: If 0 is to make everything an else if, being a bit clever
        if(0) {}
        else if(StringsAreEqual(ExtensionName, "GL_EXT_texture_sRGB")) {Result.GL_EXT_texture_sRGB = true;}
        else if(StringsAreEqual(ExtensionName, "GL_EXT_framebuffer_sRGB")) {Result.GL_ARB_framebuffer_sRGB = true;}
        else if(StringsAreEqual(ExtensionName, "GL_ARB_framebuffer_sRGB")) {Result.GL_ARB_framebuffer_sRGB = true;}
        else if(StringsAreEqual(ExtensionName, "GL_ARB_framebuffer_object")) {Result.GL_ARB_framebuffer_object = true;}
        // TODO: Make sure this works!
    }

    // NOTE: You could use scanf, but if it's easy enough to write a
    // parser, caseys just does it!
    char *MajorAt = Result.Version;
    char *MinorAt = 0;
    for(char *At = Result.Version;
        *At;
        ++At)
    {
        if(At[0] == '.')
        {
            MinorAt = At + 1;
            break;
        }
    }

    s32 Major = 1;
    s32 Minor = 0;
    if(MinorAt)
    {
        Major = S32FromZ(MajorAt);
        Minor = S32FromZ(MinorAt);
    }

    if((Major > 2) || ((Major == 2) && (Minor >= 1)))
    {
        // NOTE: We _believe_ we have srgb textures in 2.1 and above
        // automatically
        Result.GL_EXT_texture_sRGB = true;
    }

    // NOTE: Tests if render target is available
//    Result.GL_ARB_framebuffer_object = 0;

    return(Result);
}

global u32 GlobalFramebufferCount = 0; // NOTE: Framebuffer 0 is the default framebuffer
global GLuint GlobalFramebufferHandles[256] = {0};
global GLuint GlobalFramebufferTextures[256] = {0};
internal void
OpenGLBindFramebuffer(u32 TargetIndex, rect2i DrawRegion)
{
//    if(!glBindFramebuffer)
//    {
//        TargetIndex = 0;
//    }

    v2s Dim = V2S(GetWidth(DrawRegion), GetHeight(DrawRegion));

    glBindFramebuffer(GL_FRAMEBUFFER, GlobalFramebufferHandles[TargetIndex]);
    glViewport(0, 0, Dim.Width, Dim.Height);
}

internal void
OpenGLLineVertices(v3 MinP, v3 MaxP)
{
    f32 Z = MaxP.z;

    glVertex3f(MinP.x, MinP.y, Z);
    glVertex3f(MaxP.x, MinP.y, Z);

    glVertex3f(MaxP.x, MinP.y, Z);
    glVertex3f(MaxP.x, MaxP.y, Z);

    glVertex3f(MaxP.x, MaxP.y, Z);
    glVertex3f(MinP.x, MaxP.y, Z);

    glVertex3f(MinP.x, MaxP.y, Z);
    glVertex3f(MinP.x, MinP.y, Z);
}

internal void
GLQuad(v3 P0, v2 T0, v4 C0,
       v3 P1, v2 T1, v4 C1,
       v3 P2, v2 T2, v4 C2,
       v3 P3, v2 T3, v4 C3)
{
    // STUDY: Winding counter-clockwise for backface culling

    // 3_____2
    // |    /|
    // |   / | [0, 1, 2]
    // |  /  | [0, 2, 3]
    // | /   |
    // 0/____1

    // NOTE: Lower triangle
    glColor4fv(C0.E);
    glTexCoord2fv(T0.E);
    glVertex3fv(P0.E);

    glColor4fv(C1.E);
    glTexCoord2fv(T1.E);
    glVertex3fv(P1.E);

    glColor4fv(C2.E);
    glTexCoord2fv(T2.E);
    glVertex3fv(P2.E);

    // NOTE: Upper triangle
    glColor4fv(C0.E);
    glTexCoord2fv(T0.E);
    glVertex3fv(P0.E);

    glColor4fv(C2.E);
    glTexCoord2fv(T2.E);
    glVertex3fv(P2.E);

    glColor4fv(C3.E);
    glTexCoord2fv(T3.E);
    glVertex3fv(P3.E);
}

// NOTE: Extra parameters to account for 1-pixel apron
internal void
OpenGLRectangle(v3 MinP, v3 MaxP, v4 PremulColour, v2 MinUV = V2(0, 0), v2 MaxUV = V2(1, 1))
{
    glBegin(GL_TRIANGLES);

    glColor4f(PremulColour.r, PremulColour.g, PremulColour.b, PremulColour.a);

    // NOTE: Lower triangle
    glTexCoord2f(MinUV.x, MinUV.y);
    glVertex3f(MinP.x, MinP.y, MinP.z);

    glTexCoord2f(MaxUV.x, MinUV.y);
    glVertex3f(MaxP.x, MinP.y, MinP.z);

    glTexCoord2f(MaxUV.x, MaxUV.y);
    glVertex3f(MaxP.x, MaxP.y, MinP.z);

    // NOTE: Upper triangle
    glTexCoord2f(MinUV.x, MinUV.y);
    glVertex3f(MinP.x, MinP.y, MinP.z);

    glTexCoord2f(MaxUV.x, MaxUV.y);
    glVertex3f(MaxP.x, MaxP.y, MinP.z);

    glTexCoord2f(MinUV.x, MaxUV.y);
    glVertex3f(MinP.x, MaxP.y, MinP.z);

    glEnd();
}

internal void
OpenGLDisplayBitmap(v2s Dim, void *Memory, s32 Pitch,
                    rect2i DrawRegion, v4 ClearColour, GLuint BlitTexture)
{
    Assert(Pitch == (Dim.Width*4));
    OpenGLBindFramebuffer(0, DrawRegion);

    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    // NOTE: Never submit over someone's existing texture, Without
    // swapping between renderers, glBindTexture(GL_TEXTURE_2D, 1);
    glBindTexture(GL_TEXTURE_2D, BlitTexture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, Dim.Width, Dim.Height, 0,
                 GL_BGRA_EXT, GL_UNSIGNED_BYTE, Memory);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);

    // NOTE: Mipmapping
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_LOD, 0);
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LOD, 0);
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_R, GL_CLAMP);

    glEnable(GL_TEXTURE_2D);

    glClearColor(ClearColour.r, ClearColour.g, ClearColour.b, ClearColour.a);
    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // TODO: This need to be worked out to do the full screen draw
    glMatrixMode(GL_PROJECTION);
    // COULDDO: Reverse Z/Infinite Far Clip Plane would have to undo 2.0f
    f32 a = SafeRatio1(2.0f, 1.0f);
    f32 b = SafeRatio1(2.0f*(f32)Dim.Width, (f32)Dim.Height);
    f32 Proj[] =
        {
            a,  0,  0,  0,
            0,  b,  0,  0,
            0,  0,  1,  0,
            0,  0,  0,  1,
        };
    glLoadMatrixf(Proj);

    // TODO: Decide how to handle the aspect ratio - black bars or crop?
    v3 MinP = {0, 0, 0};
    v3 MaxP = {(f32)Dim.Width, (f32)Dim.Height, 0.0f}; // NOTE: Buffer is to fit into the display
    v4 Colour = {1, 1, 1, 1};

    OpenGLRectangle(MinP, MaxP, Colour);

    glBindTexture(GL_TEXTURE_2D, 0);
    glEnable(GL_BLEND);
}

internal void *
OpenGLAllocateTexture(v2s Dim, void *Data)
{
    GLuint Handle;
    glGenTextures(1, &Handle);
    glBindTexture(GL_TEXTURE_2D, Handle);
    glTexImage2D(GL_TEXTURE_2D, 0,
                 OpenGL.DefaultSpriteTextureFormat,
                 Dim.Width, Dim.Height, 0,
                 GL_BGRA_EXT, GL_UNSIGNED_BYTE, Data);

    // TODO: Set mipmapping here?
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_2D, 0);

    Assert(sizeof(Handle) <= sizeof(void *));
    void *Result = PointerFromU32(void, Handle);
    return(Result);
}

// STUDY: CASEY structured as header code that's shared, then
// vertex+fragment. Otherwise, if couldn't pass array of strings,
// you would have to concat them together!
internal GLuint
OpenGLCreateProgram(char *Defines, char *HeaderCode, char *VertexCode, char *FragmentCode)
{
    // RESOURCE: http://docs.gl/gl3/glShaderSource
    // STUDY: Array of strings with length to concat each string and
    // process like straight source file cheaply for #includes without
    // you having to do it yourself

    GLuint VertexShaderID = glCreateShader(GL_VERTEX_SHADER);
    GLchar *VertexShaderCode[] =
        {
            Defines,
            HeaderCode, 
            VertexCode, 
        };
    glShaderSource(VertexShaderID, Len(VertexShaderCode), VertexShaderCode, 0);
    glCompileShader(VertexShaderID);

    GLuint FragmentShaderID = glCreateShader(GL_FRAGMENT_SHADER);
    GLchar *FragmentShaderCode[] =
        {
            Defines,
            HeaderCode, 
            FragmentCode, 
        };
    glShaderSource(FragmentShaderID, Len(FragmentShaderCode), FragmentShaderCode, 0);
    glCompileShader(FragmentShaderID);

    GLuint ProgramID = glCreateProgram();
    glAttachShader(ProgramID, VertexShaderID);
    glAttachShader(ProgramID, FragmentShaderID);
    glLinkProgram(ProgramID);

    glValidateProgram(ProgramID);
    GLint Linked = false;
    glGetProgramiv(ProgramID, GL_LINK_STATUS, &Linked);
    if(!Linked)
    {
        GLsizei Ignored;
        char VertexErrors[4096];
        char FragmentErrors[4096];
        char ProgramErrors[4096];
        glGetShaderInfoLog(VertexShaderID, sizeof(VertexErrors), &Ignored, VertexErrors);
        glGetShaderInfoLog(FragmentShaderID, sizeof(FragmentErrors), &Ignored, FragmentErrors);
        glGetProgramInfoLog(ProgramID, sizeof(ProgramErrors), &Ignored, ProgramErrors);

        Assert(!"Shader validation failed");
    }

    return(ProgramID);
}

internal void
OpenGLRenderCommands(game_render_commands *Commands,
                     rect2i DrawRegion, v2s WinDim)
{
    // IMPORTANT: Depth testing doesn't occur in the shader, still
    // fixed-function! Because of the way the fragment assembly works.
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_DEPTH_TEST);
    // RESOURCE(): https://registry.khronos.org/OpenGL-Refpages/es1.1/xhtml/glSampleCoverage.xml
    glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    glEnable(GL_SAMPLE_ALPHA_TO_ONE);
    glEnable(GL_MULTISAMPLE);

    glEnable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    // TODO: Error dialogue in platform layer if userendertargets
    // can't happen! Because our pipeline requires multisample
    b32 UseRenderTargets = (glBindFramebuffer != 0);
    Assert(UseRenderTargets);

    u32 MaxRenderTargetIndex = Commands->MaxRenderTargetIndex;
    if(MaxRenderTargetIndex >= GlobalFramebufferCount)
    {
        u32 NewFramebufferCount = Commands->MaxRenderTargetIndex + 1;
        Assert(NewFramebufferCount < Len(GlobalFramebufferHandles));
        u32 NewCount = NewFramebufferCount - GlobalFramebufferCount;
        glGenFramebuffers(NewCount, GlobalFramebufferHandles + GlobalFramebufferCount);
        for(u32 TargetIndex = GlobalFramebufferCount;
            TargetIndex <= Commands->MaxRenderTargetIndex; // STUDY: Max use <=, Count use <
            ++TargetIndex)
        {
            Assert(glGetError() == GL_NO_ERROR);

            // TODO: IMPORTANT: Fix multisampling!!!
#define ATTACHMENT_COUNT 2
            // RESOURCE(): http://docs.gl/gl3/glTexImage2DMultisample
            GLuint TexHandle[ATTACHMENT_COUNT];
            glGenTextures(ATTACHMENT_COUNT, TexHandle);
            glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, TexHandle[0]);

            Assert(glGetError() == GL_NO_ERROR);

            glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, OpenGL.MaxMultiSampleCount,
                                    OpenGL.DefaultFramebufferTextureFormat,
                                    GetWidth(DrawRegion), GetHeight(DrawRegion), GL_FALSE);

            Assert(glGetError() == GL_NO_ERROR);

            // TODO: Check if 16-bit depth buffer would be faster
            // RESOURCE(): Other formats (including stencil) - https://www.khronos.org/opengl/wiki/Image_Format
            glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, TexHandle[1]);
            glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, OpenGL.MaxMultiSampleCount,
                                    GL_DEPTH_COMPONENT32F, // STUDY: For long draw distances, it should be a larger depth buffer
                                    GetWidth(DrawRegion), GetHeight(DrawRegion), GL_FALSE);

            Assert(glGetError() == GL_NO_ERROR);

            glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0);

            GlobalFramebufferTextures[TargetIndex] = TexHandle[0];
            glBindFramebuffer(GL_FRAMEBUFFER, GlobalFramebufferHandles[TargetIndex]);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                   GL_TEXTURE_2D_MULTISAMPLE, TexHandle[0],
                                   0);

            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                   GL_TEXTURE_2D_MULTISAMPLE, TexHandle[1],
                                   0); // COULDDO: Last param is mipmap level!

            // TODO: Create a depth buffer for this framebuffer - create a render target cannot be used without a depth buffer
            // glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, TextureHandle, 0);
            GLenum Status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
            Assert(Status == GL_FRAMEBUFFER_COMPLETE);
        }

        GlobalFramebufferCount = NewFramebufferCount;
    }

    forN(u32, TargetIndex, (MaxRenderTargetIndex + 1)) // STUDY: Max use <=, Count use <
    {
        if(UseRenderTargets)
        {
            OpenGLBindFramebuffer(TargetIndex, DrawRegion);
        }

        if(TargetIndex == 0)
        {
            glScissor(0, 0, WinDim.Width, WinDim.Height);
        }
        else
        {
            glScissor(0, 0, GetWidth(DrawRegion), GetHeight(DrawRegion));
        }

        glClearDepth(1.0f);
        glClearColor(Commands->ClearColour.r, Commands->ClearColour.g,
                     Commands->ClearColour.b, Commands->ClearColour.a);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    }

    v2 ClipScale = V2(SafeRatio0((f32)GetWidth(DrawRegion), (f32)Commands->Dim.Width),
                      SafeRatio0((f32)GetHeight(DrawRegion), (f32)Commands->Dim.Height));

    u32 CurrentRenderTargetIndex = 0xFFFFFFFF;
    // TODO: Make loop work like it did before (make the headers push
    // in order again)

    m4x4 Proj = Identity();
    for(u8 *HeaderAt = Commands->PushBufferBase;
        HeaderAt < Commands->PushBufferDataAt;
        HeaderAt += sizeof(render_group_entry_header))
    {
        render_group_entry_header *Header = (render_group_entry_header *)HeaderAt;
        void *Data = (u8 *)Header + sizeof(*Header);
        switch(Header->Type)
        {
            case RenderGroupEntryType_render_entry_blend_render_target:
            {
                HeaderAt += sizeof(render_entry_blend_render_target);
                render_entry_blend_render_target *Entry = (render_entry_blend_render_target *)Data;
                if(UseRenderTargets)
                {
                    glBindTexture(GL_TEXTURE_2D, GlobalFramebufferTextures[Entry->SourceTargetIndex]);
                    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // NOTE: Blendmode for non-premultiplied alpha
                    OpenGLRectangle(V3(0, 0, 0), V3((f32)Commands->Dim.Width, (f32)Commands->Dim.Height, 0.0f),
                                    V4(1, 1, 1, Entry->Alpha));
                    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); // NOTE: Blendmode for premultiplied alpha
                }
            } break;

            case RenderGroupEntryType_render_entry_textured_quads:
            {
                HeaderAt += sizeof(render_entry_textured_quads);
                render_entry_textured_quads *Entry = (render_entry_textured_quads *)Data;

                render_setup *Setup = &Entry->Setup;
                // TODO: Revamp how we use render targets
                if(UseRenderTargets || // COULDDO: We'll probably always use a render target, could remove?
                   (Setup->RenderTargetIndex <= MaxRenderTargetIndex))
                {
                    // STUDY: CASEY like to always have the things assignment on one side
                    if(CurrentRenderTargetIndex != Setup->RenderTargetIndex)
                    {
                        CurrentRenderTargetIndex = Setup->RenderTargetIndex;
                        Assert(CurrentRenderTargetIndex <= MaxRenderTargetIndex);
                        OpenGLBindFramebuffer(CurrentRenderTargetIndex, DrawRegion);
                    }
                }

                rect2i ClipRect = Setup->ClipRect;
#if 1
                // TODO: This probably old because we already read to an offscreen target now!
                ClipRect.Min.x = RoundF32ToU32(ClipScale.x*ClipRect.Min.x);
                ClipRect.Max.x = RoundF32ToU32(ClipScale.x*ClipRect.Max.x);
                ClipRect.Min.y = RoundF32ToU32(ClipScale.y*ClipRect.Min.y);
                ClipRect.Max.y = RoundF32ToU32(ClipScale.y*ClipRect.Max.y);

                if(!UseRenderTargets || (Setup->RenderTargetIndex == 0))
                {
                    // STUDY: Not doing this anymore, we have a multi-sample buffer
                    ClipRect = Offset(ClipRect, DrawRegion.Min);
                }
#endif

                // STUDY: Interpreted relative to the viewport? Or in a weird way?
                glScissor(ClipRect.Min.x, ClipRect.Min.y,
                          ClipRect.Max.x - ClipRect.Min.x,
                          ClipRect.Max.y - ClipRect.Min.y);

                glUseProgram(OpenGL.BasicZBiasProg);
//                        glBindProgram(OpenGL.BasicZBiasProg);
                // IMPORTANT: Remember this is stored column-major, not row-major; they're reversed
                glUniformMatrix4fv(OpenGL.XformID, 1, GL_TRUE, Setup->Proj.E[0]);
                glUniform1i(OpenGL.TextureSamplerID, 0); // STUDY: Bind texture unit index to use
                // NOTE: Why would you simplify from the viewing
                // matrix is this provides us with the ability to
                // view the fog from the different direction. From
                // game camera then can look at debug.
                glUniform3fv(OpenGL.CameraP, 1, Setup->CameraP.E);
                glUniform3fv(OpenGL.FogDirection, 1, Setup->FogDirection.E);
                glUniform3fv(OpenGL.FogColour, 1, Setup->FogColour.E);
                glUniform1f(OpenGL.FogStartDistance, Setup->FogStartDistance);
                glUniform1f(OpenGL.FogEndDistance, Setup->FogEndDistance);

                GLuint PArray = OpenGL.VertPID;
                GLuint UVArray = OpenGL.VertUVID;
                GLuint CArray = OpenGL.VertColourID;

                glBufferData(GL_ARRAY_BUFFER,
                             Commands->VertexCount*sizeof(textured_vertex),
                             Commands->VertexArray,
                             GL_STREAM_DRAW); // COULDDO: Would GL_STATIC_DRAW be better?

                // TODO: IMPORTANT: Until blend_render_target's
                // OpenGLrect call is removed, keep the vertex
                // stuff here. Otherwise, it should go up top the
                // function!

                // TODO: Normals (especially for directional lighting)
                glEnableVertexAttribArray(PArray);
                glEnableVertexAttribArray(UVArray);
                glEnableVertexAttribArray(CArray);

                u8 *VertexBase = (u8 *)Commands->VertexArray;
                // STUDY: Stride is for multiple sets of vertex data, we only have
                // 1. Thus, we want to set it up for all vertices to move as you
                // expect, moving one full vertex at a time
                glVertexAttribPointer(PArray, 4, GL_FLOAT, false, sizeof(textured_vertex), (void *)offsetof(textured_vertex, P)); // COULDDO: 4 because z-bias, but I can remove it later!
                glVertexAttribPointer(UVArray, 2, GL_FLOAT, false, sizeof(textured_vertex), (void *)offsetof(textured_vertex, UV));
                glVertexAttribPointer(CArray, 4, GL_UNSIGNED_BYTE, true, sizeof(textured_vertex), (void *)offsetof(textured_vertex, Colour));

                // COULDDO: Loop could be removed with bindless textures (OpenGL extensions)

                BEGIN_BLOCK("OpenGL::QuadLoop");
                // TODO: Use texture array/texture atlas/backing(packing) system.
                // Should probably switch to a geometry shader,
                // index buffer or triangles to build in index
                // buffer in parallel.
                loaded_bitmap *LastBitmap = 0; // STUDY: It the bitmap doesn't change, saves texture!
                for(u32 VertIndex = Entry->VertexArrayOffset;
                    VertIndex < (Entry->VertexArrayOffset + 4*Entry->QuadCount);
                    VertIndex += 4)
                {
                    loaded_bitmap *Bitmap = Commands->QuadBitmaps[VertIndex / 4];
                    Assert(Bitmap);
                    if(Bitmap != LastBitmap)
                    {
                        // TODO: Hold the frame if we are not ready with the texture?
                        glBindTexture(GL_TEXTURE_2D, (GLuint)U32FromPointer(Bitmap->TextureHandle));
                        LastBitmap = Bitmap;
                    }
                    glDrawArrays(GL_TRIANGLE_STRIP, VertIndex, 4);
                }

                glUseProgram(0);

                glDisableVertexAttribArray(PArray);
                glDisableVertexAttribArray(UVArray);
                glDisableVertexAttribArray(CArray);
                END_BLOCK();
            } break;

            InvalidDefaultCase;
        }
    }

    glBindFramebuffer(GL_READ_FRAMEBUFFER, GlobalFramebufferHandles[0]);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);

    glViewport(DrawRegion.Min.x, DrawRegion.Min.y, WinDim.Width, WinDim.Height);
    // RESOURCE: http://docs.gl/gl3/glBlitFramebuffer
    // NOTE: Required to call (other than taking a texture to blit to
    // screen), to resolve multisample is to blit -> bind to
    // framebuffer and blit from synthetic framebuffer 0.
    // "Resolve" = average colour or do some filter.
    glBlitFramebuffer(0, 0, GetWidth(DrawRegion), GetHeight(DrawRegion),
                      DrawRegion.Min.x, DrawRegion.Min.y,
                      DrawRegion.Max.x, DrawRegion.Max.y,
                      GL_COLOR_BUFFER_BIT, // STUDY: This part is the resolve and doesn't help with depth at all
                      GL_NEAREST);
    // TODO: Check depth buffer in renderdoc! Capture frame, click on textures and inspect depth component!
}

// STUDY: Instead of callbacks for textures, defer it. Separate
// threads was calling it back immediately. They cannot have their own
// OpenGL context, since that proved buggy. We'll do our own atomic
// operation to build a list of what we need to do, hand it off to
// another thread so that it can go off to one thread. OpenGL will
// only see that one thread.
// RESOURCE: https://hero.handmade.network/forums/code-discussion/t/1072-day_244__white_rectangles
// STUDY: We had originally called glFlush in a texture-bind call. For
// single threaded, all commands are expected to call in order! This
// was to finish the OpenGL commands so far. Normally, we wouldn't
// care, as any rendering in the command stream with the submitted
// texture should happen later in the stream. Thus, the Tex2D
// specification would've finished by the time that rendering occurs
// as far as the gl is concerned.
internal void
OpenGLManageTextures(texture_op *First)
{
    for(texture_op *Op = First;
        Op;
        Op = Op->Next)
    {
        if(Op->IsAllocate)
        {
            *Op->Allocate.ResultHandle = OpenGLAllocateTexture(Op->Allocate.Dim, Op->Allocate.Data);
        }
        else
        {
            GLuint Handle = (GLuint)U32FromPointer(Op->Deallocate.Handle);
            glDeleteTextures(1, &Handle);
        }
    }
}

internal void
OpenGLInit(opengl_info Info, b32 FramebufferSupportsSRGB)
{
    // STUDY: I sucessfully implemented sRGB sucessfully than HmH!
    // COULDDO: Can remove shadersimtex flags!
    b32 ShaderSimTexReadSRGB  = true;
    b32 ShaderSimTexWriteSRGB = true;

    glGenTextures(1, &OpenGL.ReservedBlitTexture);

    glGetIntegerv(GL_MAX_COLOR_TEXTURE_SAMPLES, &OpenGL.MaxMultiSampleCount);
    if(OpenGL.MaxMultiSampleCount > 16)
    {
        OpenGL.MaxMultiSampleCount = 16;
    }

    // RESOURCE: https://registry.khronos.org/OpenGL/api/GL/glcorearb.h
    // RESOURCE: https://registry.khronos.org/OpenGL/extensions/EXT/EXT_sRGB.txt
    // NOTE: If we can go full sRGB on the texture side and the
    // framebuffer side, we can enable it. Otherwise, it is safer for
    // us to pass it straight through.
    OpenGL.DefaultSpriteTextureFormat = GL_RGBA8;
    OpenGL.DefaultFramebufferTextureFormat = GL_RGBA8;

    if(Info.GL_EXT_texture_sRGB)
    {
        OpenGL.DefaultSpriteTextureFormat = GL_SRGB8_ALPHA8;
        ShaderSimTexReadSRGB = false;
    }

    // TODO: Actually check for extensions!
    if(FramebufferSupportsSRGB &&
       Info.GL_EXT_texture_sRGB && Info.GL_ARB_framebuffer_sRGB)
    {
        GLuint TestTexture;
        glGenTextures(1, &TestTexture);
        glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, TestTexture);
        glGetError();
        glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, OpenGL.MaxMultiSampleCount,
                                GL_SRGB8_ALPHA8,
                                1920, 1080, GL_FALSE);
        if(glGetError() == GL_NO_ERROR)
        {
            OpenGL.DefaultFramebufferTextureFormat = GL_SRGB8_ALPHA8;
            glEnable(GL_FRAMEBUFFER_SRGB);
            ShaderSimTexWriteSRGB = false;
        }
        glDeleteTextures(1, &TestTexture);
        glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0);
    }

#if BUILD_INTERNAL
    if(glDebugMessageCallbackARB)
    {
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallbackARB(OpenGLDebugCallback, 0);
    }
#endif

    GLuint DummyVertexArray;
    glGenVertexArrays(1, &DummyVertexArray);
    glBindVertexArray(DummyVertexArray);

    glGenBuffers(1, &OpenGL.VertexBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, OpenGL.VertexBuffer);

    // STUDY: "Here docs"
    // STUDY: Put "\n" so the program can output the error line
    // NOTE: No longer need to slip version number into defines!
    char Defines[1024];
    FormatString(sizeof(Defines), Defines,
                 "#version 130\n",
                 "#define ShaderSimTexWriteSRGB %d\n", // STUDY: Instead of using an if and leaving the string blank if false, just use %d to show if available or not!
                 "#define ShaderSimTexReadSRGB %d\n",
                 ShaderSimTexWriteSRGB,
                 ShaderSimTexReadSRGB);

    char *HeaderCode = R"FOO(
    // Header Code
    #define m4x4 mat4x4
    #define f32 float
    #define v4 vec4
    #define v3 vec3
    #define v2 vec2
    #define V4 vec4
    #define V3 vec3
    #define V2 vec2
    #define Lerp(a, t, b) mix(a, b, t)
    #define Clamp01(t) clamp(t, 0, 1)
    #define Clamp(min, t, max) clamp(t, min, max)
    #define Inner(a, b) dot(a, b)

    f32 Clamp01MapToRange(f32 Min, f32 t, f32 Max)
    {
        f32 Range = Max - Min;
        f32 Result = Clamp01((t - Min) / Range);

        return(Result);
    }
    )FOO";

    // NOTE: GLSL "uniform" = doesn't vary by vertex (comes down as a
    // set), specified once per batch -> gets used. gl_Position and
    // gl_Vertex would vary per vertex! In later versions, you might
    // have to state "varying", it just assumes in this version.
    // STUDY: Special variable to output position "gl_Position"
    // because communicate to rasterizer (that we don't control)
    // STUDY: Shader compilation optimisation sees thread that
    // produces the output, i.e. gl_Position. Thus, knows it's knows
    // to do the Z transform
    char *VertexCode = R"FOO(
    // Vertex Code

    uniform m4x4 Xform; // STUDY: Uniform can't be modified

    // TODO: Render Setup struct could be passed to the shader as a
    // Uniform Buffer Object (UBO) instead of separate uniforms. But
    // it may not be supported everywhere.
    // TODO: For now include this here, can do this with little shaders
    uniform v3 CameraP;
    uniform v3 FogDirection;
    uniform f32 FogStartDistance;
    uniform f32 FogEndDistance;

    // STUDY: "in" = supplied per vertex, NOTE: If var with "in" isn't use, error is thrown!
    in v4 VertP;
    in v2 VertUV;
    in v4 VertColour;
    smooth out v2  FragUV; // STUDY: Line up Input/Output pair with fragment
    smooth out v4  FragColour;
    smooth out f32 FogAmount;
    void main(void)
    {
        v4 InVertex = V4(VertP.xyz, 1.0); // NOTE: Overwrite with bias
        f32 ZBias = VertP.w;

        // NOTE: World space
        v4 ZVertex = InVertex; // NOTE: Dummy Z-vertex
        ZVertex.z += ZBias;

        // NOTE: Xform = Full camera + proj, invertex = world space, ZMin/ZMax = clip space.
        // We Xform twice, once with real world position, and once with offsetting world position
        // as specified by the input vertex. We compute what the z value could be for depth sorting,
        // sprite card, not standing upright in sorting even though not drawn like that spatially.
        v4 ZMinXform = Xform*InVertex;
        v4 ZMaxXform = Xform*ZVertex;

        // NOTE: Z-Bias is dependent on w coord, thus we need " a' = w/w' ", a = original z coord
        f32 ModifiedZ = (ZMinXform.w / ZMaxXform.w)*ZMaxXform.z; // NOTE: Clip space -1 to 1

        // NOTE: gl_Position remains as the only fixed-function
        // pipeline in modern GPU - rasterization/blending isn't
        // programmable (because multithread synchonisation +
        // might have to look like shaders & interleaved)
        gl_Position = V4(ZMinXform.x, ZMinXform.y, ModifiedZ, ZMinXform.w); // STUDY: Bias top-most points, with w-coord divide

        FragUV = VertUV.xy;
        FragColour = VertColour;

        f32 FogDistance = Inner(ZVertex.xyz - CameraP, FogDirection);

        FogAmount = Clamp01MapToRange(FogStartDistance, FogDistance, FogEndDistance);
    }
    )FOO";

    // NOTE: Interpolate colours baricentrically
    char *FragmentCode = R"FOO(
    // Fragment Code

    uniform sampler2D TextureSampler; // NOTE: Per batch for sampler
    uniform v3 FogColour; // NOTE: Not srgb, but linear light
    out v4 ResultColour;
    smooth in v2 FragUV;
    smooth in v4 FragColour;
    smooth in f32 FogAmount;
    void main(void)
    {
//        v4 TexSample = V4(1, 0, 0, 1);
        v4 TexSample = texture(TextureSampler, FragUV);
        if(TexSample.a > 0)
        {
        #if ShaderSimTexWriteSRGB
            TexSample.rgb *= TexSample.rgb;
        #endif
    
            v4 ModulatedColour = FragColour*TexSample;
            ResultColour.rgb = Lerp(ModulatedColour.rgb, FogAmount, FogColour.rgb);
            ResultColour.a = ModulatedColour.a;

        #if ShaderSimTexReadSRGB
            ResultColour.rgb = sqrt(ResultColour.rgb);
        #endif
        }
        else
        {
            discard;
        }
    }
    )FOO";

    // STUDY: These are being asked in the final result (linked
    // shader), you ask for the final compiled result, not for
    // individual shaders!
    OpenGL.BasicZBiasProg = OpenGLCreateProgram(Defines, HeaderCode, VertexCode, FragmentCode);
    OpenGL.XformID = glGetUniformLocation(OpenGL.BasicZBiasProg, "Xform");
    OpenGL.TextureSamplerID = glGetUniformLocation(OpenGL.BasicZBiasProg, "TextureSampler");
    OpenGL.VertPID = glGetAttribLocation(OpenGL.BasicZBiasProg, "VertP");
    OpenGL.VertUVID = glGetAttribLocation(OpenGL.BasicZBiasProg, "VertUV");
    OpenGL.VertColourID = glGetAttribLocation(OpenGL.BasicZBiasProg, "VertColour");

    OpenGL.CameraP = glGetUniformLocation(OpenGL.BasicZBiasProg, "CameraP");
    OpenGL.FogDirection = glGetUniformLocation(OpenGL.BasicZBiasProg, "FogDirection");
    OpenGL.FogColour = glGetUniformLocation(OpenGL.BasicZBiasProg, "FogColour");
    OpenGL.FogStartDistance = glGetUniformLocation(OpenGL.BasicZBiasProg, "FogStartDistance");
    OpenGL.FogEndDistance = glGetUniformLocation(OpenGL.BasicZBiasProg, "FogEndDistance");

//    Set8(OpenGL.White, 0xFFFFFFFF);

    forN(u32, Y, 4)
    {
        forN(u32, X, 4)
        {
            OpenGL.White[Y][X] = 0xFFFFFFFF;
        }
    }

    OpenGL.WhiteBitmap.Memory = OpenGL.White;
    OpenGL.WhiteBitmap.AlignPercentage = V2(0.5f, 0.5f);
    OpenGL.WhiteBitmap.WidthOverHeight = 1.0f;
    OpenGL.WhiteBitmap.Dim = V2S(4, 4);
    OpenGL.WhiteBitmap.Pitch = 16;
    OpenGL.WhiteBitmap.TextureHandle = OpenGLAllocateTexture(V2S(1, 1), &OpenGL.White);
}

