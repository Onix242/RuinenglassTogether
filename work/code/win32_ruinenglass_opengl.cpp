/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// IMPORTANT: 3.2 is the minimum for RenderDoc
// NOTE: This is a modern version of OpenGL
int Win32OpenGLAttribs[] =
{
    WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
    WGL_CONTEXT_MINOR_VERSION_ARB, 3,
    WGL_CONTEXT_FLAGS_ARB, WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB // NOTE: Enable this for testing (cannot use this flag with deprecated OpenGL calls)
#if BUILD_INTERNAL
    | WGL_CONTEXT_DEBUG_BIT_ARB
#endif
    ,
//    WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB,
    0, WGL_CONTEXT_CORE_PROFILE_BIT_ARB, // TODO: Find out if I'm supposed to remove 'WGL_CONTEXT_PROFILE_MASK_ARB'
    0,
};

internal void
Win32SetPixelFormat(HDC WindowDC)
{
    int SuggestedPixelFormatIndex = 0;
    GLuint ExtendedPick = 0;
    if(wglChoosePixelFormatARB)
    {
        // TODO: This needs to happen after we create the initial OpenGL
        // context, but how do we do that given that the DC needs to be in
        // the correct format first? Do we just wglMakeCurrent back to
        // zero, and _then_ reset the pixel format?
        int IntAttribList[] =
            {
                WGL_DRAW_TO_WINDOW_ARB, GL_TRUE, // 0
                WGL_ACCELERATION_ARB, WGL_FULL_ACCELERATION_ARB, // 1
                WGL_SUPPORT_OPENGL_ARB, GL_TRUE, // 2
#if BUILD_STREAMING
                WGL_DOUBLE_BUFFER_ARB, GL_FALSE, // 3
#else
                WGL_DOUBLE_BUFFER_ARB, GL_TRUE, // 3
#endif
                WGL_PIXEL_TYPE_ARB, WGL_TYPE_RGBA_ARB, // 4
                WGL_FRAMEBUFFER_SRGB_CAPABLE_ARB, GL_TRUE, // 5
                0,
            };

        // STUDY: We don't need to set depth bits in SetPixelFormat,
        // the framebuffers depth_bits_arb are not used and the only
        // time we're using this is from the textures we create! Those
        // textures have Z-buffer and thus don't need the framebuffer
        // to have depth bits. sRGB_capable_arb framebuffers are not
        // necessary because we're not drawing direct to framebuffer.
        // NOTE: We could remove srgb capable check + flags because
        // it's done all in textures now

        if(!OpenGL.SupportsSRGBFramebuffer)
        {
            IntAttribList[10] = 0;
        }

        wglChoosePixelFormatARB(WindowDC, IntAttribList, 0, 1,
                                &SuggestedPixelFormatIndex, &ExtendedPick);
    }

    if(!ExtendedPick)
    {
        // TODO: Hey Raymond Chen, what's the deal here? Is cColorBits
        // actually supposed to exclude the alpha bits like the MSDN
        // documents says, or not?
        PIXELFORMATDESCRIPTOR DesiredPixelFormat = {};
        DesiredPixelFormat.nSize = sizeof(DesiredPixelFormat);
        DesiredPixelFormat.nVersion = 1;
#if BUILD_STREAMING
        DesiredPixelFormat.dwFlags = PFD_SUPPORT_OPENGL|PFD_DRAW_TO_WINDOW;
#else
        DesiredPixelFormat.dwFlags = PFD_SUPPORT_OPENGL|PFD_DRAW_TO_WINDOW|PFD_DOUBLEBUFFER;
#endif
        DesiredPixelFormat.iPixelType = PFD_TYPE_RGBA;

        DesiredPixelFormat.cColorBits = 32;
        DesiredPixelFormat.cAlphaBits = 8;
        DesiredPixelFormat.cDepthBits = 24;
        DesiredPixelFormat.iLayerType = PFD_MAIN_PLANE;

        SuggestedPixelFormatIndex = ChoosePixelFormat(WindowDC, &DesiredPixelFormat);
    }

    PIXELFORMATDESCRIPTOR SuggestedPixelFormat = {};
    DescribePixelFormat(WindowDC, SuggestedPixelFormatIndex,
                        sizeof(SuggestedPixelFormat), &SuggestedPixelFormat);
    SetPixelFormat(WindowDC, SuggestedPixelFormatIndex, &SuggestedPixelFormat);
}

internal void
LoadWGLExtensions(void)
{
    WNDCLASSA WindowClass = {};

    WindowClass.lpfnWndProc = DefWindowProcA;
    WindowClass.hInstance = GetModuleHandle(0);
    WindowClass.lpszClassName = "HandmadeWGLLoader";

    // NOTE: Create a dummy window for the context to load the pixel format!
    if(RegisterClassA(&WindowClass))
    {
        HWND Window =
            CreateWindowExA(
                0,
                WindowClass.lpszClassName,
                "Handmade Hero",
                0,
                CW_USEDEFAULT,
                CW_USEDEFAULT,
                CW_USEDEFAULT,
                CW_USEDEFAULT,
                0,
                0,
                WindowClass.hInstance,
                0);

        HDC WindowDC = GetDC(Window);
        Win32SetPixelFormat(WindowDC);

        // RESOURCE: https://computergraphics.stackexchange.com/questions/8311/how-do-i-create-a-win32-window-with-a-vulkan-context
        // STUDY: OpenGL context ties together the concept of extension management, memory management, draw commands and surface presentation. In Vulkan those are all managed through independent interfaces.
        HGLRC OpenGLRC = wglCreateContext(WindowDC);
        if(wglMakeCurrent(WindowDC, OpenGLRC))
        {
            wglChoosePixelFormatARB =
                (wgl_choose_pixel_format_arb *)wglGetProcAddress("wglChoosePixelFormatARB");
            wglCreateContextAttribsARB =
                (wgl_create_context_attribs_arb *)wglGetProcAddress("wglCreateContextAttribsARB");
            wglGetExtensionsStringEXT = (wgl_get_extensions_string_ext *)wglGetProcAddress("wglGetExtensionsStringEXT");
            // RESOURCE: https://registry.khronos.org/OpenGL/extensions/EXT/WGL_EXT_swap_control.txt
            // NOTE: wglGetProcAddress is not technically what you do,
            // check for the existance of extensions by checking a string
            // to the drivers. But you still need to make the function
            // call after the fact. Casey thinks this is better though, in
            // theory you could get something different. Swap interval is
            // the only way to use this function.
            wglSwapIntervalEXT = (wgl_swap_interval_ext *)wglGetProcAddress("wglSwapIntervalEXT");

            if(wglGetExtensionsStringEXT)
            {
                char *Extensions = (char *)wglGetExtensionsStringEXT();
                char *At = Extensions;
                while(*At)
                {
                    while(IsWhitespace(*At)) {++At;}
                    char *End = At;
                    while(*End && !IsWhitespace(*End)) {++End;}

                    umm Count = End - At;

                    if(0) {}
                    else if(StringsAreEqual(Count, At, "WGL_EXT_framebuffer_sRGB")) {OpenGL.SupportsSRGBFramebuffer = true;}
                    else if(StringsAreEqual(Count, At, "WGL_ARB_framebuffer_sRGB")) {OpenGL.SupportsSRGBFramebuffer = true;}
                    // TODO: I only have WGL_ARB_framebuffer_sRGB not EXT

                    At = End;
                }
            }

            wglMakeCurrent(0, 0);
        }

        wglDeleteContext(OpenGLRC);
        ReleaseDC(Window, WindowDC);
        DestroyWindow(Window);
    }
}

// STUDY: HmH 371 2:14:10 - To move wglgetproc to platform and do
// lookups in OpenGL layer isn't very cross-platform (some
// platform have things built in and don't allow a getprocaddress
// call). But exposing macro might be better for ones that do have
// to duplicate it.
internal HGLRC
Win32InitOpenGL(HDC WindowDC)
{
    LoadWGLExtensions();

    Win32SetPixelFormat(WindowDC);

    b32 ModernContext = true;
    HGLRC OpenGLRC = 0;
    if(wglCreateContextAttribsARB)
    {
        // NOTE: SetPixelFormat should be here? But it won't set for without modern context!
        OpenGLRC = wglCreateContextAttribsARB(WindowDC, 0, Win32OpenGLAttribs);
    }

    if(!OpenGLRC)
    {
        ModernContext = false;
        OpenGLRC = wglCreateContext(WindowDC);
    }

    // TODO: Change these into a requirement to start the game
    if(wglMakeCurrent(WindowDC, OpenGLRC))
    {

#define Win32GetOpenGLFunction(Name) Name = (type_##Name *)wglGetProcAddress(#Name)
        Win32GetOpenGLFunction(glEnableVertexAttribArray);
        Win32GetOpenGLFunction(glDisableVertexAttribArray);
        Win32GetOpenGLFunction(glGetAttribLocation);
        Win32GetOpenGLFunction(glVertexAttribPointer);
        Win32GetOpenGLFunction(glDebugMessageCallbackARB);
        Win32GetOpenGLFunction(glBindVertexArray);
        Win32GetOpenGLFunction(glGenVertexArrays);

        Win32GetOpenGLFunction(glBindBuffer);
        Win32GetOpenGLFunction(glGenBuffers);
        Win32GetOpenGLFunction(glBufferData);
        Win32GetOpenGLFunction(glGetStringi);

        Win32GetOpenGLFunction(glUniform1f);
        Win32GetOpenGLFunction(glUniform2fv);
        Win32GetOpenGLFunction(glUniform3fv);
        Win32GetOpenGLFunction(glUniform4fv);

        opengl_info Info = OpenGLGetInfo(ModernContext);
        if(Info.GL_ARB_framebuffer_object)
        {
            glBindFramebuffer = (gl_bind_framebuffer *)wglGetProcAddress("glBindFramebuffer");
            glGenFramebuffers = (gl_gen_framebuffers *)wglGetProcAddress("glGenFramebuffers");
            glFramebufferTexture2D = (gl_framebuffer_texture_2D *)wglGetProcAddress("glFramebufferTexture2D");
            glCheckFramebufferStatus = (gl_check_framebuffer_status *)wglGetProcAddress("glCheckFramebufferStatus");
        }

        // TODO: Generate these files automatically
        glTexImage2DMultisample = (gl_tex_image_2D_multisample *)wglGetProcAddress("glTexImage2DMultisample");
        glBlitFramebuffer = (gl_blit_framebuffer *)wglGetProcAddress("glBlitFramebuffer");

        glAttachShader = (gl_attach_shader *)wglGetProcAddress("glAttachShader");
        glCompileShader = (gl_compile_shader *)wglGetProcAddress("glCompileShader");
        glCreateProgram = (gl_create_program *)wglGetProcAddress("glCreateProgram");
        glCreateShader = (gl_create_shader *)wglGetProcAddress("glCreateShader");
        glLinkProgram = (gl_link_program *)wglGetProcAddress("glLinkProgram");
        glShaderSource = (gl_shader_source *)wglGetProcAddress("glShaderSource");
        
        glGetProgramInfoLog = (gl_get_program_info_log *)wglGetProcAddress("glGetProgramInfoLog");
        glGetShaderInfoLog = (gl_get_shader_info_log *)wglGetProcAddress("glGetShaderInfoLog");
        glValidateProgram = (gl_validate_program *)wglGetProcAddress("glValidateProgram");
        glGetProgramiv = (gl_get_programiv *)wglGetProcAddress("glGetProgramiv");

        glGetUniformLocation = (gl_get_uniform_location *)wglGetProcAddress("glGetUniformLocation");
        glUseProgram = (gl_use_program *)wglGetProcAddress("glUseProgram");
        glUniformMatrix4fv = (gl_uniform_matrix4fv *)wglGetProcAddress("glUniformMatrix4fv");
        glUniform1i = (gl_uniform1i *)wglGetProcAddress("glUniform1i");

        if(wglSwapIntervalEXT)
        {
            wglSwapIntervalEXT(1); // NOTE: We don't know how long this is for a 120hz display vs 60hz display?
        }

        OpenGLInit(Info, OpenGL.SupportsSRGBFramebuffer);
    }

    return(OpenGLRC);
}
