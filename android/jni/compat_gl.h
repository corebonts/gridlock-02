#pragma once

#include <EGL/egl.h>
#include <GLES3/gl32.h>
#include <GLES2/gl2ext.h>
#include <android/log.h>
#include <cstring>
#include <algorithm>

#ifndef GL_DEPTH_CLAMP
#define GL_DEPTH_CLAMP 0x864F
#endif
#ifndef GL_LOWER_LEFT_EXT
#define GL_LOWER_LEFT_EXT 0x8CA1
#endif
#ifndef GL_NEGATIVE_ONE_TO_ONE_EXT
#define GL_NEGATIVE_ONE_TO_ONE_EXT 0x935E
#endif
#ifndef GL_ZERO_TO_ONE_EXT
#define GL_ZERO_TO_ONE_EXT 0x935F
#endif
#ifndef GL_CLIP_DISTANCE0
#define GL_CLIP_DISTANCE0 0x3000
#endif
#ifndef GL_TIME_ELAPSED
#define GL_TIME_ELAPSED 0x88BF
#endif
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
#ifndef GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif
#ifndef GL_RGBA16
#define GL_RGBA16 0x805B
#endif
#ifndef GL_COMPLETION_STATUS_KHR
#define GL_COMPLETION_STATUS_KHR 0x91B1
#endif

using PFNGLGETQUERYOBJECTUI64VEXTPROC_GL = void (*)(GLuint id, GLenum pname, GLuint64 *params);
using PFNGLCLIPCONTROLEXTPROC_GL = void (*)(GLenum origin, GLenum depth);

struct GlesCaps {
  bool hasAniso = false;
  float maxAniso = 1.0f;
  bool hasDepthClamp = false;
  bool hasClipControl = false;
  PFNGLCLIPCONTROLEXTPROC_GL clipControlEXT = nullptr;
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

  void init() {
    const char *vendor = (const char *)glGetString(GL_VENDOR);
    const char *renderer = (const char *)glGetString(GL_RENDERER);
    const char *version = (const char *)glGetString(GL_VERSION);
    const char *exts = (const char *)glGetString(GL_EXTENSIONS);
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "GL Vendor: %s | Renderer: %s | Version: %s",
                        vendor ? vendor : "?", renderer ? renderer : "?", version ? version : "?");

    hasAniso = hasExt(exts, "GL_EXT_texture_filter_anisotropic");
    if (hasAniso) glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
    hasDepthClamp = hasExt(exts, "GL_EXT_depth_clamp");
    if (hasExt(exts, "GL_EXT_clip_control")) clipControlEXT = (PFNGLCLIPCONTROLEXTPROC_GL)eglGetProcAddress("glClipControlEXT");
    hasClipControl = clipControlEXT != nullptr;
    hasTimerQuery = hasExt(exts, "GL_EXT_disjoint_timer_query");
    hasColorBufferFloat = hasExt(exts, "GL_EXT_color_buffer_float");
    hasNorm16 = hasExt(exts, "GL_EXT_texture_norm16");
    hasParallelShaderCompile = hasExt(exts, "GL_KHR_parallel_shader_compile") || hasExt(exts, "GL_ARB_parallel_shader_compile");
    GLint numBinFmts = 0;
    glGetIntegerv(GL_NUM_PROGRAM_BINARY_FORMATS, &numBinFmts);
    hasProgramBinary = (numBinFmts > 0);
    if (hasTimerQuery) {
      getQueryObjectui64vEXT = (PFNGLGETQUERYOBJECTUI64VEXTPROC_GL)eglGetProcAddress("glGetQueryObjectui64vEXT");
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
  if (gGlesCaps.hasClipControl) gGlesCaps.clipControlEXT(GL_LOWER_LEFT_EXT, on ? GL_ZERO_TO_ONE_EXT : GL_NEGATIVE_ONE_TO_ONE_EXT);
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
