#if !defined(RUINENGLASS_OPENGL_H)
/* ========================================================================
   $File: $
   $Date: $
   $Revision: $
   $Creator: Michael Chow $
   $Notice: $
   ======================================================================== */

// TODO(chowie): Hash table would be better. However, it is only at
// startup, so not that bad.
struct opengl_info
{
    b32 ModernContext;

    char *Vendor;
    char *Renderer;
    char *Version;
    char *ShadingLanguageVersion;
//    char *Extensions;

    b32 GL_EXT_texture_sRGB;
    b32 GL_ARB_framebuffer_sRGB;
    b32 GL_ARB_framebuffer_object;
};

struct opengl
{
    GLint MaxMultiSampleCount;
    b32 SupportsSRGBFramebuffer;

    GLuint DefaultSpriteTextureFormat;
    GLuint DefaultFramebufferTextureFormat;

    GLuint VertexBuffer;

    GLuint ReservedBlitTexture;
    GLuint BasicZBiasProg;

    GLuint XformID;
    GLuint TextureSamplerID;
    GLuint CameraP;
    GLuint FogDirection;
    GLuint FogColour;
    GLuint FogStartDistance;
    GLuint FogEndDistance;

    GLuint VertPID;
    GLuint VertUVID;
    GLuint VertColourID;

    loaded_bitmap WhiteBitmap;
    u32 White[4][4];
};

//
//
//

global GLuint GlobalBlitTextureHandle;

#define WGL_DRAW_TO_WINDOW_ARB                  0x2001
#define WGL_ACCELERATION_ARB                    0x2003
#define WGL_FULL_ACCELERATION_ARB               0x2027
#define WGL_SUPPORT_OPENGL_ARB                  0x2010
#define WGL_DOUBLE_BUFFER_ARB                   0x2011
#define WGL_PIXEL_TYPE_ARB                      0x2013
#define WGL_TYPE_RGBA_ARB                       0x202B
#define WGL_COLOR_BITS_ARB                      0x2014
#define WGL_FRAMEBUFFER_SRGB_CAPABLE_ARB        0x20A9

#define WGL_RED_BITS_ARB                        0x2015
#define WGL_GREEN_BITS_ARB                      0x2017
#define WGL_BLUE_BITS_ARB                       0x2019
#define WGL_ALPHA_BITS_ARB                      0x201B
#define WGL_DEPTH_BITS_ARB                      0x2022

typedef HGLRC WINAPI wgl_create_context_attribs_arb(HDC hDC, HGLRC hshareContext,
                                                    const int *attribList);

typedef BOOL WINAPI wgl_choose_pixel_format_arb(HDC hdc,
                                                const int *piAttribIList,
                                                const FLOAT *pfAttribFList,
                                                UINT nMaxFormats,
                                                int *piFormats,
                                                UINT *nNumFormats);

typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;

typedef void WINAPI gl_bind_framebuffer(GLenum target, GLuint framebuffer);
typedef void WINAPI gl_gen_framebuffers(GLsizei n, GLuint *framebuffers);
typedef void WINAPI gl_framebuffer_texture_2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
typedef GLenum WINAPI gl_check_framebuffer_status(GLenum target);
typedef void WINAPI gl_tex_image_2D_multisample(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height, GLboolean fixedsamplelocations);
typedef void WINAPI gl_blit_framebuffer(GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter);

typedef void WINAPI gl_attach_shader(GLuint program, GLuint shader);
typedef void WINAPI gl_compile_shader(GLuint shader);
typedef GLuint WINAPI gl_create_program(void);
typedef GLuint WINAPI gl_create_shader(GLenum type);
typedef void WINAPI gl_link_program(GLuint program);
typedef void WINAPI gl_shader_source(GLuint shader, GLsizei count, GLchar **string, GLint *length);

typedef void WINAPI gl_get_program_info_log(GLuint program, GLsizei bufSize, GLsizei *length, GLchar *infoLog);
typedef void WINAPI gl_get_shader_info_log(GLuint shader, GLsizei bufSize, GLsizei *length, GLchar *infoLog);
typedef void WINAPI gl_validate_program(GLuint program);
typedef void WINAPI gl_get_programiv(GLuint program, GLenum pname, GLint *params);

typedef GLint WINAPI gl_get_uniform_location(GLuint program, const GLchar *name);
typedef void WINAPI gl_use_program(GLuint program);
typedef void WINAPI gl_uniform_matrix4fv(GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);

typedef void WINAPI gl_uniform1i(GLint location, GLint v0);

typedef void WINAPI type_glUniform1f(GLint location, GLfloat v0);
typedef void WINAPI type_glUniform2fv(GLint location, GLsizei count, const GLfloat *value);
typedef void WINAPI type_glUniform3fv(GLint location, GLsizei count, const GLfloat *value);
typedef void WINAPI type_glUniform4fv(GLint location, GLsizei count, const GLfloat *value);

// TODO: IMPORTANT: Switch over to "type_" and not underscoring
// everything for less typing and slightly easier automation (if you
// wanted reflection). Change this for GetInputState stub?
// HmH D371 2:06:05 - You could use a #include file with all of them for macro tricks!
typedef void WINAPI type_glEnableVertexAttribArray(GLuint index);
typedef void WINAPI type_glDisableVertexAttribArray(GLuint index);
typedef GLint WINAPI type_glGetAttribLocation(GLuint program, const GLchar *name);
typedef void WINAPI type_glVertexAttribPointer(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void *pointer);

typedef void WINAPI type_glBindVertexArray(GLuint array);
typedef void WINAPI type_glGenVertexArrays(GLsizei n, GLuint *arrays);

// STUDY: This trick is to make platform independent
#define GL_DEBUG_CALLBACK(Name) void WINAPI Name(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar *message, const void *userParam)
typedef GL_DEBUG_CALLBACK(GLDEBUGPROC);

typedef void WINAPI type_glDebugMessageCallbackARB(GLDEBUGPROC callback, const void *userParam);

typedef void WINAPI type_glGenBuffers(GLsizei n, GLuint *buffers);
typedef void WINAPI type_glBindBuffer(GLenum target, GLuint buffer);
typedef void WINAPI type_glBufferData(GLenum target, GLsizeiptr size, const void *data, GLenum usage);

typedef const GLubyte * WINAPI type_glGetStringi(GLenum name, GLuint index);

#define OpenGLGlobalFunction(Name) global type_##Name *Name

global gl_bind_framebuffer *glBindFramebuffer;
global gl_gen_framebuffers *glGenFramebuffers;
global gl_framebuffer_texture_2D *glFramebufferTexture2D;
global gl_check_framebuffer_status *glCheckFramebufferStatus;

global gl_attach_shader *glAttachShader;
global gl_compile_shader *glCompileShader;
global gl_create_program *glCreateProgram;
global gl_create_shader *glCreateShader;
global gl_link_program *glLinkProgram;
global gl_shader_source *glShaderSource;

global gl_get_program_info_log *glGetProgramInfoLog;
global gl_get_shader_info_log *glGetShaderInfoLog;
global gl_validate_program *glValidateProgram;
global gl_get_programiv *glGetProgramiv;

global gl_get_uniform_location *glGetUniformLocation;
global gl_use_program *glUseProgram;
global gl_uniform_matrix4fv *glUniformMatrix4fv;

global gl_uniform1i *glUniform1i;

OpenGLGlobalFunction(glEnableVertexAttribArray);
OpenGLGlobalFunction(glDisableVertexAttribArray);
OpenGLGlobalFunction(glGetAttribLocation);
OpenGLGlobalFunction(glVertexAttribPointer);
OpenGLGlobalFunction(glBindVertexArray);
OpenGLGlobalFunction(glGenVertexArrays);
OpenGLGlobalFunction(glDebugMessageCallbackARB);
OpenGLGlobalFunction(glBindBuffer);
OpenGLGlobalFunction(glGenBuffers);
OpenGLGlobalFunction(glBufferData);
OpenGLGlobalFunction(glGetStringi);
OpenGLGlobalFunction(glUniform1f);
OpenGLGlobalFunction(glUniform2fv);
OpenGLGlobalFunction(glUniform3fv);
OpenGLGlobalFunction(glUniform4fv);

typedef BOOL WINAPI wgl_swap_interval_ext(int interval); // NOTE: Marking with a WINAPI might matter for 32-bit code, not 64-bit!
typedef const char *WINAPI wgl_get_extensions_string_ext(void);

global gl_tex_image_2D_multisample *glTexImage2DMultisample;
global gl_blit_framebuffer *glBlitFramebuffer;
global wgl_create_context_attribs_arb *wglCreateContextAttribsARB;
global wgl_choose_pixel_format_arb *wglChoosePixelFormatARB;
global wgl_swap_interval_ext *wglSwapIntervalEXT;
global wgl_get_extensions_string_ext *wglGetExtensionsStringEXT;

#define RUINENGLASS_OPENGL_H
#endif
