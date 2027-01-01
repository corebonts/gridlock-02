#pragma once

#include <dlfcn.h>

#include <algorithm>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

// ============================================================================
//  Linux GLES 3.2 Compatibility Header (zero -dev packages required!)
//  Loads all GLES 3.2 entry points dynamically via eglGetProcAddress /
//  SDL_GL_GetProcAddress with dlsym fallback.
// ============================================================================

#ifndef ANDROID_LOG_UNKNOWN
#define ANDROID_LOG_UNKNOWN 0
#define ANDROID_LOG_DEFAULT 1
#define ANDROID_LOG_VERBOSE 2
#define ANDROID_LOG_DEBUG 3
#define ANDROID_LOG_INFO 4
#define ANDROID_LOG_WARN 5
#define ANDROID_LOG_ERROR 6
#define ANDROID_LOG_FATAL 7
#endif

static inline int __android_log_print(int prio, const char *tag, const char *fmt, ...) {
  const char *lvl = "I";
  switch (prio) {
    case ANDROID_LOG_DEBUG:
    case ANDROID_LOG_VERBOSE:
      lvl = "D";
      break;
    case ANDROID_LOG_WARN:
      lvl = "W";
      break;
    case ANDROID_LOG_ERROR:
    case ANDROID_LOG_FATAL:
      lvl = "E";
      break;
    default:
      lvl = "I";
      break;
  }
  int n = fprintf(stderr, "[%s/%s] ", lvl, tag ? tag : "Gridlock02");
  va_list ap;
  va_start(ap, fmt);
  n += vfprintf(stderr, fmt, ap);
  va_end(ap);
  fputc('\n', stderr);
  fflush(stderr);
  return n;
}

// ---- Standard Khronos GLES 3.2 types ----
using GLenum = unsigned int;
using GLboolean = unsigned char;
using GLbitfield = unsigned int;
using GLvoid = void;
using GLbyte = int8_t;
using GLshort = int16_t;
using GLint = int32_t;
using GLubyte = uint8_t;
using GLushort = uint16_t;
using GLuint = uint32_t;
using GLsizei = int32_t;
using GLfloat = float;
using GLclampf = float;
using GLchar = char;
using GLintptr = ptrdiff_t;
using GLsizeiptr = ptrdiff_t;
using GLint64 = int64_t;
using GLuint64 = uint64_t;
using GLsync = struct __GLsync *;

// ---- Official Khronos GLES 3.2 constants ----
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_NONE 0
#define GL_ZERO 0
#define GL_ONE 1
#define GL_NO_ERROR 0
#define GL_INVALID_INDEX 0xFFFFFFFFu

#define GL_DEPTH_BUFFER_BIT 0x00000100
#define GL_COLOR_BUFFER_BIT 0x00004000

#define GL_TRIANGLES 0x0004

#define GL_LEQUAL 0x0203

#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_DST_ALPHA 0x0304

#define GL_CW 0x0900
#define GL_CCW 0x0901

#define GL_CULL_FACE 0x0B44
#define GL_DEPTH_TEST 0x0B71
#define GL_BLEND 0x0BE2
#define GL_SCISSOR_TEST 0x0C11

#define GL_UNPACK_ALIGNMENT 0x0CF5
#define GL_PACK_ALIGNMENT 0x0D05

#define GL_PROGRAM_BINARY_RETRIEVABLE_HINT 0x8257
#define GL_PROGRAM_BINARY_LENGTH 0x8741
#define GL_NUM_PROGRAM_BINARY_FORMATS 0x87FE
#define GL_COMPLETION_STATUS_KHR 0x91B1

#define GL_TEXTURE_2D 0x0DE1

#define GL_UNSIGNED_BYTE 0x1401
#define GL_UNSIGNED_SHORT 0x1403
#define GL_UNSIGNED_INT 0x1405
#define GL_FLOAT 0x1406

#define GL_DEPTH_COMPONENT 0x1902
#define GL_RED 0x1903
#define GL_RGB 0x1907
#define GL_RGBA 0x1908

#define GL_VENDOR 0x1F00
#define GL_RENDERER 0x1F01
#define GL_VERSION 0x1F02
#define GL_EXTENSIONS 0x1F03

#define GL_NEAREST 0x2600
#define GL_LINEAR 0x2601
#define GL_LINEAR_MIPMAP_LINEAR 0x2703

#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_WRAP_S 0x2802
#define GL_TEXTURE_WRAP_T 0x2803
#define GL_REPEAT 0x2901

#define GL_CLIP_DISTANCE0 0x3000

#define GL_POLYGON_OFFSET_FILL 0x8037
#define GL_RGBA8 0x8058
#define GL_RGBA16 0x805B
#define GL_MULTISAMPLE 0x809D
#define GL_SAMPLE_ALPHA_TO_COVERAGE 0x809E
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_TEXTURE_MAX_LEVEL 0x813D
#define GL_DEPTH_COMPONENT24 0x81A6
#define GL_NUM_EXTENSIONS 0x821D
#define GL_RG 0x8227
#define GL_R8 0x8229
#define GL_RG8 0x822B
#define GL_R32F 0x822E
#define GL_RG16F 0x822F

#define GL_TEXTURE0 0x84C0
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF

#define GL_DEPTH_CLAMP 0x864F
#define GL_LOWER_LEFT_EXT 0x8CA1
#define GL_NEGATIVE_ONE_TO_ONE_EXT 0x935E
#define GL_ZERO_TO_ONE_EXT 0x935F
#define GL_GEQUAL 0x0206

#define GL_RGBA32F 0x8814
#define GL_RGBA16F 0x881A
#define GL_TEXTURE_COMPARE_MODE 0x884C
#define GL_TEXTURE_COMPARE_FUNC 0x884D
#define GL_COMPARE_REF_TO_TEXTURE 0x884E
#define GL_QUERY_RESULT 0x8866
#define GL_QUERY_RESULT_AVAILABLE 0x8867
#define GL_ARRAY_BUFFER 0x8892
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#define GL_TIME_ELAPSED 0x88BF
#define GL_STREAM_DRAW 0x88E0
#define GL_STATIC_DRAW 0x88E4

#define GL_UNIFORM_BUFFER 0x8A11
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82

#define GL_TEXTURE_2D_ARRAY 0x8C1A
#define GL_R11F_G11F_B10F 0x8C3A
#define GL_SRGB8_ALPHA8 0x8C43
#define GL_READ_FRAMEBUFFER 0x8CA8
#define GL_DRAW_FRAMEBUFFER 0x8CA9
#define GL_DEPTH_COMPONENT32F 0x8CAC
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_COLOR 0x1800
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_DEPTH_ATTACHMENT 0x8D00
#define GL_FRAMEBUFFER 0x8D40
#define GL_RENDERBUFFER 0x8D41
#define GL_RGBA16UI 0x8D76
#define GL_RGBA_INTEGER 0x8D99
#define GL_INT_2_10_10_10_REV 0x8D9F

#define GL_SAMPLE_MASK 0x8E51
#define GL_TEXTURE_2D_MULTISAMPLE 0x9100

using PFNGLGETQUERYOBJECTUI64VEXTPROC_GL = void (*)(GLuint id, GLenum pname, GLuint64 *params);
using PFNGLCLIPCONTROLEXTPROC_GL = void (*)(GLenum origin, GLenum depth);

// ---- Dynamic GLES 3.2 dispatch table ----
struct GridlockGlesProcs {
  void (*ActiveTexture)(GLenum texture) = nullptr;
  void (*AttachShader)(GLuint program, GLuint shader) = nullptr;
  void (*BeginQuery)(GLenum target, GLuint id) = nullptr;
  void (*BindBuffer)(GLenum target, GLuint buffer) = nullptr;
  void (*BindBufferBase)(GLenum target, GLuint index, GLuint buffer) = nullptr;
  void (*BindFramebuffer)(GLenum target, GLuint framebuffer) = nullptr;
  void (*BindRenderbuffer)(GLenum target, GLuint renderbuffer) = nullptr;
  void (*BindTexture)(GLenum target, GLuint texture) = nullptr;
  void (*BindVertexArray)(GLuint array) = nullptr;
  void (*BlendFunc)(GLenum sfactor, GLenum dfactor) = nullptr;
  void (*BlendFuncSeparate)(GLenum sfactorRGB, GLenum dfactorRGB, GLenum sfactorAlpha, GLenum dfactorAlpha) = nullptr;
  void (*BlitFramebuffer)(GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1,
                          GLbitfield mask, GLenum filter) = nullptr;
  void (*BufferData)(GLenum target, GLsizeiptr size, const void *data, GLenum usage) = nullptr;
  void (*BufferSubData)(GLenum target, GLintptr offset, GLsizeiptr size, const void *data) = nullptr;
  GLenum (*CheckFramebufferStatus)(GLenum target) = nullptr;
  void (*Clear)(GLbitfield mask) = nullptr;
  void (*ClearColor)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) = nullptr;
  void (*ClearDepthf)(GLfloat d) = nullptr;
  void (*CompileShader)(GLuint shader) = nullptr;
  GLuint (*CreateProgram)(void) = nullptr;
  GLuint (*CreateShader)(GLenum type) = nullptr;
  void (*DeleteBuffers)(GLsizei n, const GLuint *buffers) = nullptr;
  void (*DeleteFramebuffers)(GLsizei n, const GLuint *framebuffers) = nullptr;
  void (*DeleteRenderbuffers)(GLsizei n, const GLuint *renderbuffers) = nullptr;
  void (*DeleteShader)(GLuint shader) = nullptr;
  void (*DeleteTextures)(GLsizei n, const GLuint *textures) = nullptr;
  void (*DeleteVertexArrays)(GLsizei n, const GLuint *arrays) = nullptr;
  void (*DepthFunc)(GLenum func) = nullptr;
  void (*DepthMask)(GLboolean flag) = nullptr;
  void (*ColorMask)(GLboolean r, GLboolean g, GLboolean b, GLboolean a) = nullptr;
  void (*Disable)(GLenum cap) = nullptr;
  void (*DrawArrays)(GLenum mode, GLint first, GLsizei count) = nullptr;
  void (*DrawBuffers)(GLsizei n, const GLenum *bufs) = nullptr;
  void (*DrawElements)(GLenum mode, GLsizei count, GLenum type, const void *indices) = nullptr;
  void (*DrawElementsInstanced)(GLenum mode, GLsizei count, GLenum type, const void *indices, GLsizei instancecount) = nullptr;
  void (*Enable)(GLenum cap) = nullptr;
  void (*EnableVertexAttribArray)(GLuint index) = nullptr;
  void (*EndQuery)(GLenum target) = nullptr;
  void (*Finish)(void) = nullptr;
  void (*Flush)(void) = nullptr;
  void (*FramebufferRenderbuffer)(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer) = nullptr;
  void (*FramebufferTexture2D)(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level) = nullptr;
  void (*FramebufferTextureLayer)(GLenum target, GLenum attachment, GLuint texture, GLint level, GLint layer) = nullptr;
  void (*FrontFace)(GLenum mode) = nullptr;
  void (*GenBuffers)(GLsizei n, GLuint *buffers) = nullptr;
  void (*GenFramebuffers)(GLsizei n, GLuint *framebuffers) = nullptr;
  void (*GenQueries)(GLsizei n, GLuint *ids) = nullptr;
  void (*GenRenderbuffers)(GLsizei n, GLuint *renderbuffers) = nullptr;
  void (*GenTextures)(GLsizei n, GLuint *textures) = nullptr;
  void (*GenVertexArrays)(GLsizei n, GLuint *arrays) = nullptr;
  void (*GenerateMipmap)(GLenum target) = nullptr;
  GLenum (*GetError)(void) = nullptr;
  void (*GetFloatv)(GLenum pname, GLfloat *data) = nullptr;
  void (*GetIntegerv)(GLenum pname, GLint *data) = nullptr;
  void (*GetProgramBinary)(GLuint program, GLsizei bufSize, GLsizei *length, GLenum *binaryFormat, void *binary) = nullptr;
  void (*GetProgramInfoLog)(GLuint program, GLsizei bufSize, GLsizei *length, GLchar *infoLog) = nullptr;
  void (*GetProgramiv)(GLuint program, GLenum pname, GLint *params) = nullptr;
  void (*ProgramBinary)(GLuint program, GLenum binaryFormat, const void *binary, GLsizei length) = nullptr;
  void (*ProgramParameteri)(GLuint program, GLenum pname, GLint value) = nullptr;
  void (*DeleteProgram)(GLuint program) = nullptr;
  void (*GetQueryObjectuiv)(GLuint id, GLenum pname, GLuint *params) = nullptr;
  void (*GetShaderInfoLog)(GLuint shader, GLsizei bufSize, GLsizei *length, GLchar *infoLog) = nullptr;
  void (*GetShaderiv)(GLuint shader, GLenum pname, GLint *params) = nullptr;
  const GLubyte *(*GetString)(GLenum name) = nullptr;
  const GLubyte *(*GetStringi)(GLenum name, GLuint index) = nullptr;
  GLuint (*GetUniformBlockIndex)(GLuint program, const GLchar *uniformBlockName) = nullptr;
  GLint (*GetUniformLocation)(GLuint program, const GLchar *name) = nullptr;
  void (*InvalidateFramebuffer)(GLenum target, GLsizei numAttachments, const GLenum *attachments) = nullptr;
  void (*LinkProgram)(GLuint program) = nullptr;
  void (*PixelStorei)(GLenum pname, GLint param) = nullptr;
  void (*PolygonOffset)(GLfloat factor, GLfloat units) = nullptr;
  void (*ReadBuffer)(GLenum src) = nullptr;
  void (*ReadPixels)(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void *pixels) = nullptr;
  void (*RenderbufferStorageMultisample)(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height) = nullptr;
  void (*SampleMaski)(GLuint maskNumber, GLbitfield mask) = nullptr;
  void (*Scissor)(GLint x, GLint y, GLsizei width, GLsizei height) = nullptr;
  void (*ShaderSource)(GLuint shader, GLsizei count, const GLchar *const *string, const GLint *length) = nullptr;
  void (*TexImage2D)(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format,
                     GLenum type, const void *pixels) = nullptr;
  void (*TexImage3D)(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border,
                     GLenum format, GLenum type, const void *pixels) = nullptr;
  void (*TexParameterf)(GLenum target, GLenum pname, GLfloat param) = nullptr;
  void (*TexParameteri)(GLenum target, GLenum pname, GLint param) = nullptr;
  void (*TexStorage2DMultisample)(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height,
                                  GLboolean fixedsamplelocations) = nullptr;
  void (*TexSubImage2D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format,
                        GLenum type, const void *pixels) = nullptr;
  void (*TexSubImage3D)(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height,
                        GLsizei depth, GLenum format, GLenum type, const void *pixels) = nullptr;
  void (*Uniform1f)(GLint location, GLfloat v0) = nullptr;
  void (*Uniform1i)(GLint location, GLint v0) = nullptr;
  void (*Uniform2f)(GLint location, GLfloat v0, GLfloat v1) = nullptr;
  void (*Uniform3f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2) = nullptr;
  void (*Uniform4fv)(GLint location, GLsizei count, const GLfloat *value) = nullptr;
  void (*UniformBlockBinding)(GLuint program, GLuint uniformBlockIndex, GLuint uniformBlockBinding) = nullptr;
  void (*UniformMatrix4fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat *value) = nullptr;
  void (*UseProgram)(GLuint program) = nullptr;
  void (*VertexAttrib1f)(GLuint index, GLfloat x) = nullptr;
  void (*VertexAttrib4f)(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) = nullptr;
  void (*VertexAttribDivisor)(GLuint index, GLuint divisor) = nullptr;
  void (*VertexAttribPointer)(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void *pointer) = nullptr;
  void (*Viewport)(GLint x, GLint y, GLsizei width, GLsizei height) = nullptr;

  // Optional extension entry points
  PFNGLGETQUERYOBJECTUI64VEXTPROC_GL GetQueryObjectui64vEXT = nullptr;
  PFNGLCLIPCONTROLEXTPROC_GL ClipControlEXT = nullptr;
};

extern GridlockGlesProcs gGles;

bool gridlockLoadGles3(void *(*getProc)(const char *));

#ifdef GRIDLOCK_CORE_IMPL
GridlockGlesProcs gGles;

bool gridlockLoadGles3(void *(*getProc)(const char *)) {
  void *libGles = dlopen("libGLESv2.so.2", RTLD_LAZY | RTLD_LOCAL);
  void *libGl = dlopen("libGL.so.1", RTLD_LAZY | RTLD_LOCAL);

  auto resolve = [&](const char *name) -> void * {
    void *p = nullptr;
    if (getProc) p = getProc(name);
    if (!p && libGles) p = dlsym(libGles, name);
    if (!p && libGl) p = dlsym(libGl, name);
    return p;
  };

  bool ok = true;
  auto loadReq = [&](auto &dst, const char *name) {
    void *p = resolve(name);
    if (!p) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "Missing required GLES 3.2 symbol: %s", name);
      ok = false;
    }
    dst = reinterpret_cast<std::remove_reference_t<decltype(dst)>>(p);
  };
  auto loadOpt = [&](auto &dst, const char *name) {
    dst = reinterpret_cast<std::remove_reference_t<decltype(dst)>>(resolve(name));
  };

  loadReq(gGles.ActiveTexture, "glActiveTexture");
  loadReq(gGles.AttachShader, "glAttachShader");
  loadReq(gGles.BeginQuery, "glBeginQuery");
  loadReq(gGles.BindBuffer, "glBindBuffer");
  loadReq(gGles.BindBufferBase, "glBindBufferBase");
  loadReq(gGles.BindFramebuffer, "glBindFramebuffer");
  loadReq(gGles.BindRenderbuffer, "glBindRenderbuffer");
  loadReq(gGles.BindTexture, "glBindTexture");
  loadReq(gGles.BindVertexArray, "glBindVertexArray");
  loadReq(gGles.BlendFunc, "glBlendFunc");
  loadReq(gGles.BlendFuncSeparate, "glBlendFuncSeparate");
  loadReq(gGles.BlitFramebuffer, "glBlitFramebuffer");
  loadReq(gGles.BufferData, "glBufferData");
  loadReq(gGles.BufferSubData, "glBufferSubData");
  loadReq(gGles.CheckFramebufferStatus, "glCheckFramebufferStatus");
  loadReq(gGles.Clear, "glClear");
  loadReq(gGles.ClearColor, "glClearColor");
  loadReq(gGles.ClearDepthf, "glClearDepthf");
  loadReq(gGles.CompileShader, "glCompileShader");
  loadReq(gGles.CreateProgram, "glCreateProgram");
  loadReq(gGles.CreateShader, "glCreateShader");
  loadReq(gGles.DeleteBuffers, "glDeleteBuffers");
  loadReq(gGles.DeleteFramebuffers, "glDeleteFramebuffers");
  loadReq(gGles.DeleteRenderbuffers, "glDeleteRenderbuffers");
  loadReq(gGles.DeleteShader, "glDeleteShader");
  loadReq(gGles.DeleteTextures, "glDeleteTextures");
  loadReq(gGles.DeleteVertexArrays, "glDeleteVertexArrays");
  loadReq(gGles.DepthFunc, "glDepthFunc");
  loadReq(gGles.DepthMask, "glDepthMask");
  loadReq(gGles.ColorMask, "glColorMask");
  loadReq(gGles.Disable, "glDisable");
  loadReq(gGles.DrawArrays, "glDrawArrays");
  loadReq(gGles.DrawBuffers, "glDrawBuffers");
  loadReq(gGles.DrawElements, "glDrawElements");
  loadReq(gGles.DrawElementsInstanced, "glDrawElementsInstanced");
  loadReq(gGles.Enable, "glEnable");
  loadReq(gGles.EnableVertexAttribArray, "glEnableVertexAttribArray");
  loadReq(gGles.EndQuery, "glEndQuery");
  loadReq(gGles.Finish, "glFinish");
  loadReq(gGles.Flush, "glFlush");
  loadReq(gGles.FramebufferRenderbuffer, "glFramebufferRenderbuffer");
  loadReq(gGles.FramebufferTexture2D, "glFramebufferTexture2D");
  loadReq(gGles.FramebufferTextureLayer, "glFramebufferTextureLayer");
  loadReq(gGles.FrontFace, "glFrontFace");
  loadReq(gGles.GenBuffers, "glGenBuffers");
  loadReq(gGles.GenFramebuffers, "glGenFramebuffers");
  loadReq(gGles.GenQueries, "glGenQueries");
  loadReq(gGles.GenRenderbuffers, "glGenRenderbuffers");
  loadReq(gGles.GenTextures, "glGenTextures");
  loadReq(gGles.GenVertexArrays, "glGenVertexArrays");
  loadReq(gGles.GenerateMipmap, "glGenerateMipmap");
  loadReq(gGles.GetError, "glGetError");
  loadReq(gGles.GetFloatv, "glGetFloatv");
  loadReq(gGles.GetIntegerv, "glGetIntegerv");
  loadOpt(gGles.GetProgramBinary, "glGetProgramBinary");
  loadReq(gGles.GetProgramInfoLog, "glGetProgramInfoLog");
  loadReq(gGles.GetProgramiv, "glGetProgramiv");
  loadOpt(gGles.ProgramBinary, "glProgramBinary");
  loadOpt(gGles.ProgramParameteri, "glProgramParameteri");
  loadReq(gGles.DeleteProgram, "glDeleteProgram");
  loadReq(gGles.GetQueryObjectuiv, "glGetQueryObjectuiv");
  loadReq(gGles.GetShaderInfoLog, "glGetShaderInfoLog");
  loadReq(gGles.GetShaderiv, "glGetShaderiv");
  loadReq(gGles.GetString, "glGetString");
  loadReq(gGles.GetStringi, "glGetStringi");
  loadReq(gGles.GetUniformBlockIndex, "glGetUniformBlockIndex");
  loadReq(gGles.GetUniformLocation, "glGetUniformLocation");
  loadReq(gGles.InvalidateFramebuffer, "glInvalidateFramebuffer");
  loadReq(gGles.LinkProgram, "glLinkProgram");
  loadReq(gGles.PixelStorei, "glPixelStorei");
  loadReq(gGles.PolygonOffset, "glPolygonOffset");
  loadReq(gGles.ReadBuffer, "glReadBuffer");
  loadReq(gGles.ReadPixels, "glReadPixels");
  loadReq(gGles.RenderbufferStorageMultisample, "glRenderbufferStorageMultisample");
  loadReq(gGles.SampleMaski, "glSampleMaski");
  loadReq(gGles.Scissor, "glScissor");
  loadReq(gGles.ShaderSource, "glShaderSource");
  loadReq(gGles.TexImage2D, "glTexImage2D");
  loadReq(gGles.TexImage3D, "glTexImage3D");
  loadReq(gGles.TexParameterf, "glTexParameterf");
  loadReq(gGles.TexParameteri, "glTexParameteri");
  loadReq(gGles.TexStorage2DMultisample, "glTexStorage2DMultisample");
  loadReq(gGles.TexSubImage2D, "glTexSubImage2D");
  loadReq(gGles.TexSubImage3D, "glTexSubImage3D");
  loadReq(gGles.Uniform1f, "glUniform1f");
  loadReq(gGles.Uniform1i, "glUniform1i");
  loadReq(gGles.Uniform2f, "glUniform2f");
  loadReq(gGles.Uniform3f, "glUniform3f");
  loadReq(gGles.Uniform4fv, "glUniform4fv");
  loadReq(gGles.UniformBlockBinding, "glUniformBlockBinding");
  loadReq(gGles.UniformMatrix4fv, "glUniformMatrix4fv");
  loadReq(gGles.UseProgram, "glUseProgram");
  loadReq(gGles.VertexAttrib1f, "glVertexAttrib1f");
  loadReq(gGles.VertexAttrib4f, "glVertexAttrib4f");
  loadReq(gGles.VertexAttribDivisor, "glVertexAttribDivisor");
  loadReq(gGles.VertexAttribPointer, "glVertexAttribPointer");
  loadReq(gGles.Viewport, "glViewport");

  loadOpt(gGles.GetQueryObjectui64vEXT, "glGetQueryObjectui64vEXT");
  loadOpt(gGles.ClipControlEXT, "glClipControlEXT");
  return ok;
}
#endif

// ---- Inline GLES 3.2 wrappers (no macros colliding with struct members) ----
static inline void glActiveTexture(GLenum texture) { gGles.ActiveTexture(texture); }
static inline void glAttachShader(GLuint program, GLuint shader) { gGles.AttachShader(program, shader); }
static inline void glBeginQuery(GLenum target, GLuint id) { gGles.BeginQuery(target, id); }
static inline void glBindBuffer(GLenum target, GLuint buffer) { gGles.BindBuffer(target, buffer); }
static inline void glBindBufferBase(GLenum target, GLuint index, GLuint buffer) { gGles.BindBufferBase(target, index, buffer); }
static inline void glBindFramebuffer(GLenum target, GLuint framebuffer) { gGles.BindFramebuffer(target, framebuffer); }
static inline void glBindRenderbuffer(GLenum target, GLuint renderbuffer) { gGles.BindRenderbuffer(target, renderbuffer); }
static inline void glBindTexture(GLenum target, GLuint texture) { gGles.BindTexture(target, texture); }
static inline void glBindVertexArray(GLuint array) { gGles.BindVertexArray(array); }
static inline void glBlendFunc(GLenum sfactor, GLenum dfactor) { gGles.BlendFunc(sfactor, dfactor); }
static inline void glBlendFuncSeparate(GLenum sfactorRGB, GLenum dfactorRGB, GLenum sfactorAlpha, GLenum dfactorAlpha) {
  gGles.BlendFuncSeparate(sfactorRGB, dfactorRGB, sfactorAlpha, dfactorAlpha);
}
static inline void glBlitFramebuffer(GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1,
                                     GLbitfield mask, GLenum filter) {
  gGles.BlitFramebuffer(srcX0, srcY0, srcX1, srcY1, dstX0, dstY0, dstX1, dstY1, mask, filter);
}
static inline void glBufferData(GLenum target, GLsizeiptr size, const void *data, GLenum usage) {
  gGles.BufferData(target, size, data, usage);
}
static inline void glBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size, const void *data) { gGles.BufferSubData(target, offset, size, data); }
static inline GLenum glCheckFramebufferStatus(GLenum target) { return gGles.CheckFramebufferStatus(target); }
static inline void glClear(GLbitfield mask) { gGles.Clear(mask); }
static inline void glClearColor(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) { gGles.ClearColor(red, green, blue, alpha); }
static inline void glClearDepthf(GLfloat d) { gGles.ClearDepthf(d); }
static inline void glCompileShader(GLuint shader) { gGles.CompileShader(shader); }
static inline GLuint glCreateProgram(void) { return gGles.CreateProgram(); }
static inline GLuint glCreateShader(GLenum type) { return gGles.CreateShader(type); }
static inline void glDeleteBuffers(GLsizei n, const GLuint *buffers) { gGles.DeleteBuffers(n, buffers); }
static inline void glDeleteFramebuffers(GLsizei n, const GLuint *framebuffers) { gGles.DeleteFramebuffers(n, framebuffers); }
static inline void glDeleteRenderbuffers(GLsizei n, const GLuint *renderbuffers) { gGles.DeleteRenderbuffers(n, renderbuffers); }
static inline void glDeleteShader(GLuint shader) { gGles.DeleteShader(shader); }
static inline void glDeleteTextures(GLsizei n, const GLuint *textures) { gGles.DeleteTextures(n, textures); }
static inline void glDeleteVertexArrays(GLsizei n, const GLuint *arrays) { gGles.DeleteVertexArrays(n, arrays); }
static inline void glDepthFunc(GLenum func) { gGles.DepthFunc(func); }
static inline void glDepthMask(GLboolean flag) { gGles.DepthMask(flag); }
static inline void glColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a) { gGles.ColorMask(r, g, b, a); }
static inline void glDisable(GLenum cap) { gGles.Disable(cap); }
static inline void glDrawArrays(GLenum mode, GLint first, GLsizei count) { gGles.DrawArrays(mode, first, count); }
static inline void glDrawBuffers(GLsizei n, const GLenum *bufs) { gGles.DrawBuffers(n, bufs); }
static inline void glDrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices) {
  gGles.DrawElements(mode, count, type, indices);
}
static inline void glDrawElementsInstanced(GLenum mode, GLsizei count, GLenum type, const void *indices, GLsizei instancecount) {
  gGles.DrawElementsInstanced(mode, count, type, indices, instancecount);
}
static inline void glEnable(GLenum cap) { gGles.Enable(cap); }
static inline void glEnableVertexAttribArray(GLuint index) { gGles.EnableVertexAttribArray(index); }
static inline void glEndQuery(GLenum target) { gGles.EndQuery(target); }
static inline void glFinish(void) { gGles.Finish(); }
static inline void glFlush(void) { gGles.Flush(); }
static inline void glFramebufferRenderbuffer(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer) {
  gGles.FramebufferRenderbuffer(target, attachment, renderbuffertarget, renderbuffer);
}
static inline void glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level) {
  gGles.FramebufferTexture2D(target, attachment, textarget, texture, level);
}
static inline void glFramebufferTextureLayer(GLenum target, GLenum attachment, GLuint texture, GLint level, GLint layer) {
  gGles.FramebufferTextureLayer(target, attachment, texture, level, layer);
}
static inline void glFrontFace(GLenum mode) { gGles.FrontFace(mode); }
static inline void glGenBuffers(GLsizei n, GLuint *buffers) { gGles.GenBuffers(n, buffers); }
static inline void glGenFramebuffers(GLsizei n, GLuint *framebuffers) { gGles.GenFramebuffers(n, framebuffers); }
static inline void glGenQueries(GLsizei n, GLuint *ids) { gGles.GenQueries(n, ids); }
static inline void glGenRenderbuffers(GLsizei n, GLuint *renderbuffers) { gGles.GenRenderbuffers(n, renderbuffers); }
static inline void glGenTextures(GLsizei n, GLuint *textures) { gGles.GenTextures(n, textures); }
static inline void glGenVertexArrays(GLsizei n, GLuint *arrays) { gGles.GenVertexArrays(n, arrays); }
static inline void glGenerateMipmap(GLenum target) { gGles.GenerateMipmap(target); }
static inline GLenum glGetError(void) { return gGles.GetError(); }
static inline void glGetFloatv(GLenum pname, GLfloat *data) { gGles.GetFloatv(pname, data); }
static inline void glGetIntegerv(GLenum pname, GLint *data) { gGles.GetIntegerv(pname, data); }
static inline void glGetProgramBinary(GLuint program, GLsizei bufSize, GLsizei *length, GLenum *binaryFormat, void *binary) {
  if (gGles.GetProgramBinary) gGles.GetProgramBinary(program, bufSize, length, binaryFormat, binary);
}
static inline void glGetProgramInfoLog(GLuint program, GLsizei bufSize, GLsizei *length, GLchar *infoLog) {
  gGles.GetProgramInfoLog(program, bufSize, length, infoLog);
}
static inline void glGetProgramiv(GLuint program, GLenum pname, GLint *params) { gGles.GetProgramiv(program, pname, params); }
static inline void glProgramBinary(GLuint program, GLenum binaryFormat, const void *binary, GLsizei length) {
  if (gGles.ProgramBinary) gGles.ProgramBinary(program, binaryFormat, binary, length);
}
static inline void glProgramParameteri(GLuint program, GLenum pname, GLint value) {
  if (gGles.ProgramParameteri) gGles.ProgramParameteri(program, pname, value);
}
static inline void glDeleteProgram(GLuint program) { gGles.DeleteProgram(program); }
static inline void glGetQueryObjectuiv(GLuint id, GLenum pname, GLuint *params) { gGles.GetQueryObjectuiv(id, pname, params); }
static inline void glGetShaderInfoLog(GLuint shader, GLsizei bufSize, GLsizei *length, GLchar *infoLog) {
  gGles.GetShaderInfoLog(shader, bufSize, length, infoLog);
}
static inline void glGetShaderiv(GLuint shader, GLenum pname, GLint *params) { gGles.GetShaderiv(shader, pname, params); }
static inline const GLubyte *glGetString(GLenum name) { return gGles.GetString(name); }
static inline const GLubyte *glGetStringi(GLenum name, GLuint index) { return gGles.GetStringi(name, index); }
static inline GLuint glGetUniformBlockIndex(GLuint program, const GLchar *uniformBlockName) {
  return gGles.GetUniformBlockIndex(program, uniformBlockName);
}
static inline GLint glGetUniformLocation(GLuint program, const GLchar *name) { return gGles.GetUniformLocation(program, name); }
static inline void glInvalidateFramebuffer(GLenum target, GLsizei numAttachments, const GLenum *attachments) {
  gGles.InvalidateFramebuffer(target, numAttachments, attachments);
}
static inline void glLinkProgram(GLuint program) { gGles.LinkProgram(program); }
static inline void glPixelStorei(GLenum pname, GLint param) { gGles.PixelStorei(pname, param); }
static inline void glPolygonOffset(GLfloat factor, GLfloat units) { gGles.PolygonOffset(factor, units); }
static inline void glReadBuffer(GLenum src) { gGles.ReadBuffer(src); }
static inline void glReadPixels(GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void *pixels) {
  gGles.ReadPixels(x, y, width, height, format, type, pixels);
}
static inline void glRenderbufferStorageMultisample(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height) {
  gGles.RenderbufferStorageMultisample(target, samples, internalformat, width, height);
}
static inline void glSampleMaski(GLuint maskNumber, GLbitfield mask) { gGles.SampleMaski(maskNumber, mask); }
static inline void glScissor(GLint x, GLint y, GLsizei width, GLsizei height) { gGles.Scissor(x, y, width, height); }
static inline void glShaderSource(GLuint shader, GLsizei count, const GLchar *const *string, const GLint *length) {
  gGles.ShaderSource(shader, count, string, length);
}
static inline void glTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border,
                                GLenum format, GLenum type, const void *pixels) {
  gGles.TexImage2D(target, level, internalformat, width, height, border, format, type, pixels);
}
static inline void glTexImage3D(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLsizei depth,
                                GLint border, GLenum format, GLenum type, const void *pixels) {
  gGles.TexImage3D(target, level, internalformat, width, height, depth, border, format, type, pixels);
}
static inline void glTexParameterf(GLenum target, GLenum pname, GLfloat param) { gGles.TexParameterf(target, pname, param); }
static inline void glTexParameteri(GLenum target, GLenum pname, GLint param) { gGles.TexParameteri(target, pname, param); }
static inline void glTexStorage2DMultisample(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height,
                                             GLboolean fixedsamplelocations) {
  gGles.TexStorage2DMultisample(target, samples, internalformat, width, height, fixedsamplelocations);
}
static inline void glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height,
                                   GLenum format, GLenum type, const void *pixels) {
  gGles.TexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, pixels);
}
static inline void glTexSubImage3D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height,
                                   GLsizei depth, GLenum format, GLenum type, const void *pixels) {
  gGles.TexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, pixels);
}
static inline void glUniform1f(GLint location, GLfloat v0) { gGles.Uniform1f(location, v0); }
static inline void glUniform1i(GLint location, GLint v0) { gGles.Uniform1i(location, v0); }
static inline void glUniform2f(GLint location, GLfloat v0, GLfloat v1) { gGles.Uniform2f(location, v0, v1); }
static inline void glUniform3f(GLint location, GLfloat v0, GLfloat v1, GLfloat v2) { gGles.Uniform3f(location, v0, v1, v2); }
static inline void glUniform4fv(GLint location, GLsizei count, const GLfloat *value) { gGles.Uniform4fv(location, count, value); }
static inline void glUniformBlockBinding(GLuint program, GLuint uniformBlockIndex, GLuint uniformBlockBinding) {
  gGles.UniformBlockBinding(program, uniformBlockIndex, uniformBlockBinding);
}
static inline void glUniformMatrix4fv(GLint location, GLsizei count, GLboolean transpose, const GLfloat *value) {
  gGles.UniformMatrix4fv(location, count, transpose, value);
}
static inline void glUseProgram(GLuint program) { gGles.UseProgram(program); }
static inline void glVertexAttrib1f(GLuint index, GLfloat x) { gGles.VertexAttrib1f(index, x); }
static inline void glVertexAttrib4f(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) { gGles.VertexAttrib4f(index, x, y, z, w); }
static inline void glVertexAttribDivisor(GLuint index, GLuint divisor) { gGles.VertexAttribDivisor(index, divisor); }
static inline void glVertexAttribPointer(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride,
                                         const void *pointer) {
  gGles.VertexAttribPointer(index, size, type, normalized, stride, pointer);
}
static inline void glViewport(GLint x, GLint y, GLsizei width, GLsizei height) { gGles.Viewport(x, y, width, height); }

// ---- Capability probing & helpers matching android/jni/compat_gl.h ----
struct GlesCaps {
  bool hasAniso = false;
  float maxAniso = 1.0f;
  bool hasDepthClamp = false;
  bool hasClipControl = false;
  bool hasTimerQuery = false;
  bool hasColorBufferFloat = false;
  bool hasNorm16 = false;
  bool hasParallelShaderCompile = false;
  bool hasProgramBinary = false;
  PFNGLGETQUERYOBJECTUI64VEXTPROC_GL getQueryObjectui64vEXT = nullptr;

  static bool hasExt(const char *exts, const char *name) {
    if (!exts || !name) return false;
    const size_t n = strlen(name);
    const char *p = exts;
    while ((p = strstr(p, name)) != nullptr) {
      if ((p == exts || p[-1] == ' ') && (p[n] == '\0' || p[n] == ' ')) return true;
      p += n;
    }
    return false;
  }

  static bool hasExtIndexed(const char *name) {
    if (!gGles.GetIntegerv || !gGles.GetStringi || !name) return false;
    GLint count = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    for (GLint i = 0; i < count; i++) {
      const char *e = (const char *)glGetStringi(GL_EXTENSIONS, (GLuint)i);
      if (e && strcmp(e, name) == 0) return true;
    }
    return false;
  }

  void init() {
    const char *vendor = (const char *)glGetString(GL_VENDOR);
    const char *renderer = (const char *)glGetString(GL_RENDERER);
    const char *version = (const char *)glGetString(GL_VERSION);
    const char *exts = (const char *)glGetString(GL_EXTENSIONS);
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "GL Vendor: %s | Renderer: %s | Version: %s",
                        vendor ? vendor : "?", renderer ? renderer : "?", version ? version : "?");

    auto checkExt = [&](const char *name) -> bool {
      return exts ? hasExt(exts, name) : hasExtIndexed(name);
    };

    hasAniso = checkExt("GL_EXT_texture_filter_anisotropic");
    if (hasAniso) glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
    hasDepthClamp = checkExt("GL_EXT_depth_clamp");
    hasClipControl = checkExt("GL_EXT_clip_control") && gGles.ClipControlEXT && !getenv("GRIDLOCK_NO_CLIP_CONTROL");  // the variable tries the fallback
    hasTimerQuery = checkExt("GL_EXT_disjoint_timer_query");
    hasColorBufferFloat = checkExt("GL_EXT_color_buffer_float");
    hasNorm16 = checkExt("GL_EXT_texture_norm16");
    hasParallelShaderCompile = checkExt("GL_KHR_parallel_shader_compile") || checkExt("GL_ARB_parallel_shader_compile");
    GLint numBinFmts = 0;
    glGetIntegerv(GL_NUM_PROGRAM_BINARY_FORMATS, &numBinFmts);
    hasProgramBinary = (numBinFmts > 0 && gGles.GetProgramBinary && gGles.ProgramBinary && gGles.ProgramParameteri);
    if (hasTimerQuery) {
      getQueryObjectui64vEXT = gGles.GetQueryObjectui64vEXT;
      if (!getQueryObjectui64vEXT) hasTimerQuery = false;
    }
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02",
                        "GLES Caps: aniso=%d(%.0f) depthClamp=%d clipControl=%d timerQuery=%d fp16RT=%d norm16=%d parShader=%d progBin=%d(%d)",
                        hasAniso, maxAniso, hasDepthClamp, hasClipControl, hasTimerQuery, hasColorBufferFloat, hasNorm16, hasParallelShaderCompile, hasProgramBinary,
                        (int)numBinFmts);
  }
};

extern GlesCaps gGlesCaps;

// Depth for the world's passes: reversed (1 at the lens, 0 far away) spreads a float depth buffer evenly over the distance, so that layers a few millimetres
// apart stay apart. Without the extension, and for everything else, depth stays the ordinary way round.
static inline void gridlockReverseDepth(bool on) {
  on = on && gGlesCaps.hasClipControl;
  if (gGlesCaps.hasClipControl) gGles.ClipControlEXT(GL_LOWER_LEFT_EXT, on ? GL_ZERO_TO_ONE_EXT : GL_NEGATIVE_ONE_TO_ONE_EXT);
  glDepthFunc(on ? GL_GEQUAL : GL_LEQUAL);
  glClearDepthf(on ? 0.f : 1.f);
}

static inline void gridlockDrawBufferNone() {
  const GLenum none = GL_NONE;
  glDrawBuffers(1, &none);
}

static inline void gridlockSetAniso(GLenum target, float level) {
  if (gGlesCaps.hasAniso) {
    glTexParameterf(target, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(level, gGlesCaps.maxAniso));
  }
}

static inline void gridlockInvalidate(GLenum target, GLenum attachment) {
  glInvalidateFramebuffer(target, 1, &attachment);
}

static inline void gridlockInvalidate2(GLenum target, GLenum a0, GLenum a1) {
  GLenum atts[2] = {a0, a1};
  glInvalidateFramebuffer(target, 2, atts);
}

static inline void glMultiDrawArrays(GLenum mode, const GLint *first, const GLsizei *count, GLsizei drawcount) {
  for (GLsizei i = 0; i < drawcount; i++) {
    if (count[i] > 0) glDrawArrays(mode, first[i], count[i]);
  }
}

static inline void glGetQueryObjectiv(GLuint id, GLenum pname, GLint *params) {
  GLuint v = 0;
  glGetQueryObjectuiv(id, pname, &v);
  if (params) *params = (GLint)v;
}

static inline void glGetQueryObjectui64v(GLuint id, GLenum pname, GLuint64 *params) {
  if (gGlesCaps.getQueryObjectui64vEXT) {
    gGlesCaps.getQueryObjectui64vEXT(id, pname, params);
  } else if (params) {
    *params = 0;
  }
}
