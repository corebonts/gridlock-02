#pragma once

#ifdef __ANDROID__
#include <android/asset_manager.h>
#include <android/log.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#ifdef GRIDLOCK_CORE_IMPL
#define STB_TRUETYPE_IMPLEMENTATION
#endif
#include "../../third_party/stb_truetype.h"

// ============================================================================
//  Lightweight thread-safe CoreFoundation / CoreGraphics / CoreText shim
//  for Gridlock '02 on Android (and Linux host validation).
// ============================================================================

using CGFloat = float;
using UniChar = uint16_t;
using CGGlyph = uint16_t;
using OSStatus = int32_t;

struct CGPoint {
  CGFloat x = 0, y = 0;
};
struct CGSize {
  CGFloat width = 0, height = 0;
};
struct CGRect {
  CGPoint origin;
  CGSize size;
};
struct CGAffineTransform {
  CGFloat a = 1, b = 0, c = 0, d = 1, tx = 0, ty = 0;
};

static inline CGRect CGRectMake(CGFloat x, CGFloat y, CGFloat w, CGFloat h) { return {{x, y}, {w, h}}; }
static inline CGSize CGSizeMake(CGFloat w, CGFloat h) { return {w, h}; }
static const CGAffineTransform CGAffineTransformIdentity = {1, 0, 0, 1, 0, 0};

enum {
  kCGImageAlphaNone = 0,
  kCGImageAlphaPremultipliedLast = 1,
};
enum {
  kCGLineCapButt = 0,
  kCGLineCapRound = 1,
  kCGLineCapSquare = 2,
};
enum {
  kCGLineJoinMiter = 0,
  kCGLineJoinRound = 1,
  kCGLineJoinBevel = 2,
};
enum {
  kCGBlendModeNormal = 0,
  kCGBlendModeClear = 16,
};
enum {
  kCGTextFill = 0,
  kCGTextStroke = 1,
  kCGTextFillStroke = 2,
};
enum {
  kCFStringEncodingUTF8 = 0x08000100,
};
enum {
  kCTFontOrientationHorizontal = 1,
};

struct CFObj {
  enum Kind { CF_STRING, CF_DICT, CF_ATTRSTR, CF_FONT, CF_LINE, CF_COLORSPACE } kind;
  virtual ~CFObj() = default;
};

using CFTypeRef = const void *;
struct CFStringObj : CFObj {
  std::string s;
  CFStringObj(const char *str) : s(str ? str : "") { kind = CF_STRING; }
};
using CFStringRef = const CFStringObj *;

static const int kCTFontAttributeName_val = 1;
static const int kCTForegroundColorFromContextAttributeName_val = 2;
static const int kCFBooleanTrue_val = 3;
static const void *kCTFontAttributeName = &kCTFontAttributeName_val;
static const void *kCTForegroundColorFromContextAttributeName = &kCTForegroundColorFromContextAttributeName_val;
static const void *kCFBooleanTrue = &kCFBooleanTrue_val;
static const int kCFTypeDictionaryKeyCallBacks = 0;
static const int kCFTypeDictionaryValueCallBacks = 0;

struct CFDictionaryObj : CFObj {
  const void *font = nullptr;
  CFDictionaryObj() { kind = CF_DICT; }
};
using CFDictionaryRef = const CFDictionaryObj *;

struct CFAttributedStringObj : CFObj {
  std::string text;
  const void *font = nullptr;
  CFAttributedStringObj() { kind = CF_ATTRSTR; }
};
using CFAttributedStringRef = const CFAttributedStringObj *;

struct CGColorSpaceObj : CFObj {
  bool gray = false;
  CGColorSpaceObj(bool g) : gray(g) { kind = CF_COLORSPACE; }
};
using CGColorSpaceRef = CGColorSpaceObj *;

// ---- Font Bank (loaded once at startup, immutable afterwards -> thread-safe) ----
struct FontFaceData {
  std::vector<uint8_t> bytes;
  stbtt_fontinfo info{};
  bool loaded = false;
  float capRatio = 0.72f;
};

struct FontBank {
  enum Slot { F_SANS_BLACK, F_SANS_BOLD, F_SERIF_BOLD, F_MONO_BOLD, F_SLOT_N };
  FontFaceData faces[F_SLOT_N];
  bool initialized = false;
  std::mutex mu;

#ifdef __ANDROID__
  static bool loadAsset(AAssetManager *mgr, const char *path, std::vector<uint8_t> &out) {
    if (!mgr) return false;
    AAsset *a = AAssetManager_open(mgr, path, AASSET_MODE_BUFFER);
    if (!a) return false;
    off_t sz = AAsset_getLength(a);
    if (sz > 0) {
      out.resize((size_t)sz);
      AAsset_read(a, out.data(), (size_t)sz);
    }
    AAsset_close(a);
    return !out.empty();
  }
#endif

  static bool loadFile(const char *path, std::vector<uint8_t> &out) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz > 0) {
      out.resize((size_t)sz);
      if (fread(out.data(), 1, (size_t)sz, f) != (size_t)sz) out.clear();
    }
    fclose(f);
    return !out.empty();
  }

  void finalizeFace(int i, bool ok) {
    FontFaceData &d = faces[i];
    if (ok && stbtt_InitFont(&d.info, d.bytes.data(), stbtt_GetFontOffsetForIndex(d.bytes.data(), 0))) {
      d.loaded = true;
      int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
      int gh = stbtt_FindGlyphIndex(&d.info, 'H');
      if (gh && stbtt_GetGlyphBox(&d.info, gh, &x0, &y0, &x1, &y1) && y1 > 0) {
        float sc = stbtt_ScaleForPixelHeight(&d.info, 1.0f);
        d.capRatio = (float)y1 * sc;
      }
      __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "Loaded font slot %d (%zu bytes, capRatio=%.3f)", i, d.bytes.size(), d.capRatio);
    } else {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "Failed to load font slot %d", i);
    }
  }

#ifdef __ANDROID__
  void init(AAssetManager *mgr) {
    std::lock_guard<std::mutex> lk(mu);
    if (initialized) return;
    static const char *assetPaths[F_SLOT_N] = {
        "fonts/sans_black.ttf",
        "fonts/sans_bold.ttf",
        "fonts/serif_bold.ttf",
        "fonts/mono_bold.ttf",
    };
    static const char *fallbackPaths[F_SLOT_N][3] = {
        {"/system/fonts/Roboto-Bold.ttf", "/usr/share/fonts/truetype/lato/Lato-Black.ttf", "/system/fonts/Roboto-Regular.ttf"},
        {"/system/fonts/Roboto-Bold.ttf", "/usr/share/fonts/truetype/lato/Lato-Bold.ttf", "/system/fonts/Roboto-Regular.ttf"},
        {"/system/fonts/NotoSerif-Bold.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf", "/system/fonts/Roboto-Bold.ttf"},
        {"/system/fonts/DroidSansMono.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf", "/system/fonts/Roboto-Regular.ttf"},
    };

    for (int i = 0; i < F_SLOT_N; i++) {
      FontFaceData &d = faces[i];
      bool ok = loadAsset(mgr, assetPaths[i], d.bytes);
      for (int k = 0; !ok && k < 3; k++) ok = loadFile(fallbackPaths[i][k], d.bytes);
      finalizeFace(i, ok);
    }
    initialized = true;
  }
#else
  void initFromMemory(const uint8_t *const ptrs[F_SLOT_N], const size_t sizes[F_SLOT_N]) {
    std::lock_guard<std::mutex> lk(mu);
    if (initialized) return;
    for (int i = 0; i < F_SLOT_N; i++) {
      FontFaceData &d = faces[i];
      bool ok = false;
      if (ptrs && sizes && ptrs[i] && sizes[i] > 0) {
        d.bytes.assign(ptrs[i], ptrs[i] + sizes[i]);
        ok = true;
      }
      finalizeFace(i, ok);
    }
    initialized = true;
  }

  void initFromDir(const char *fontsDir) {
    std::lock_guard<std::mutex> lk(mu);
    if (initialized) return;
    static const char *names[F_SLOT_N] = {
        "sans_black.ttf",
        "sans_bold.ttf",
        "serif_bold.ttf",
        "mono_bold.ttf",
    };
    static const char *fallbackPaths[F_SLOT_N][3] = {
        {"/usr/share/fonts/truetype/lato/Lato-Black.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans-Bold.ttf"},
        {"/usr/share/fonts/truetype/lato/Lato-Bold.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans-Bold.ttf"},
        {"/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf", "/usr/share/fonts/dejavu-serif-fonts/DejaVuSerif-Bold.ttf", "/usr/share/fonts/truetype/liberation/LiberationSerif-Bold.ttf"},
        {"/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf", "/usr/share/fonts/dejavu-sans-mono-fonts/DejaVuSansMono-Bold.ttf", "/usr/share/fonts/truetype/liberation/LiberationMono-Bold.ttf"},
    };

    for (int i = 0; i < F_SLOT_N; i++) {
      FontFaceData &d = faces[i];
      bool ok = false;
      if (fontsDir && fontsDir[0]) {
        std::string p = std::string(fontsDir) + "/" + names[i];
        ok = loadFile(p.c_str(), d.bytes);
      }
      for (int k = 0; !ok && k < 3; k++) ok = loadFile(fallbackPaths[i][k], d.bytes);
      finalizeFace(i, ok);
    }
    initialized = true;
  }
#endif

  const FontFaceData *pick(const std::string &name, float &scaleX, float &shear) {
#ifdef __ANDROID__
    if (!initialized) init(nullptr);
#else
    if (!initialized) initFromDir(nullptr);
#endif
    scaleX = 1.0f;
    shear = 0.0f;
    int slot = F_SANS_BOLD;
    if (name.find("Menlo") != std::string::npos) {
      slot = F_MONO_BOLD;
      scaleX = 0.98f;
    } else if (name.find("DINCondensed") != std::string::npos) {
      slot = F_SANS_BLACK;
      scaleX = 0.72f;
    } else if (name.find("CondensedBlack") != std::string::npos) {
      slot = F_SANS_BLACK;
      scaleX = 0.78f;
    } else if (name.find("CondensedBold") != std::string::npos) {
      slot = F_SANS_BOLD;
      scaleX = 0.80f;
    } else if (name.find("Impact") != std::string::npos) {
      slot = F_SANS_BLACK;
      scaleX = 0.76f;
    } else if (name.find("Futura") != std::string::npos) {
      slot = F_SANS_BLACK;
      scaleX = 0.82f;
    } else if (name.find("MarkerFelt") != std::string::npos) {
      slot = F_SANS_BLACK;
      scaleX = 1.02f;
      shear = 0.08f;
    } else if (name.find("BrushScript") != std::string::npos) {
      slot = F_SERIF_BOLD;
      scaleX = 0.92f;
      shear = 0.22f;
    } else if (name.find("Copperplate") != std::string::npos || name.find("Rockwell") != std::string::npos) {
      slot = F_SERIF_BOLD;
      scaleX = 1.00f;
    } else if (name.find("Chalkduster") != std::string::npos) {
      slot = F_SANS_BOLD;
      scaleX = 0.96f;
    } else {
      slot = F_SANS_BOLD;
      scaleX = 0.96f;
    }
    if (faces[slot].loaded) return &faces[slot];
    for (int i = 0; i < F_SLOT_N; i++)
      if (faces[i].loaded) return &faces[i];
    return nullptr;
  }
};

extern FontBank gFontBank;

struct CTFontObj : CFObj {
  const FontFaceData *face = nullptr;
  float size = 16.0f;
  float scale = 1.0f;
  float scaleX = 1.0f;
  float shear = 0.0f;
  CTFontObj(const std::string &name, float sz) : size(sz) {
    kind = CF_FONT;
    face = gFontBank.pick(name, scaleX, shear);
    if (face && face->loaded) {
      // Scale so em-size matches CoreText closely
      scale = stbtt_ScaleForMappingEmToPixels(&face->info, sz);
    }
  }
};
using CTFontRef = const CTFontObj *;

struct CTLineObj : CFObj {
  std::string text;
  CTFontRef font = nullptr;
  CTLineObj() { kind = CF_LINE; }
};
using CTLineRef = const CTLineObj *;

static inline CFStringRef CFStringCreateWithCString(void *, const char *cStr, uint32_t) { return new CFStringObj(cStr); }

static inline CFDictionaryRef CFDictionaryCreate(void *, const void **keys, const void **values, long count, const void *, const void *) {
  auto *d = new CFDictionaryObj();
  for (long i = 0; i < count; i++) {
    if (keys[i] == kCTFontAttributeName) d->font = values[i];
  }
  return d;
}

static inline CFAttributedStringRef CFAttributedStringCreate(void *, CFStringRef str, CFDictionaryRef attrs) {
  auto *a = new CFAttributedStringObj();
  if (str) a->text = str->s;
  if (attrs) a->font = attrs->font;
  return a;
}

static inline void CFRelease(CFTypeRef obj) {
  if (!obj) return;
  delete static_cast<const CFObj *>(obj);
}

static inline CGColorSpaceRef CGColorSpaceCreateDeviceRGB() { return new CGColorSpaceObj(false); }
static inline CGColorSpaceRef CGColorSpaceCreateDeviceGray() { return new CGColorSpaceObj(true); }
static inline void CGColorSpaceRelease(CGColorSpaceRef cs) { delete cs; }

static inline CTFontRef CTFontCreateWithName(CFStringRef name, CGFloat size, const CGAffineTransform *) {
  return new CTFontObj(name ? name->s : "", size);
}

static inline CGFloat CTFontGetCapHeight(CTFontRef f) {
  if (!f || !f->face || !f->face->loaded) return f ? f->size * 0.72f : 12.0f;
  int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  int gh = stbtt_FindGlyphIndex(&f->face->info, 'H');
  if (gh && stbtt_GetGlyphBox(&f->face->info, gh, &x0, &y0, &x1, &y1) && y1 > 0) {
    return (float)y1 * f->scale;
  }
  return f->size * 0.72f;
}

static inline bool CTFontGetGlyphsForCharacters(CTFontRef f, const UniChar *chars, CGGlyph *glyphs, long count) {
  bool all = true;
  for (long i = 0; i < count; i++) {
    int g = (f && f->face && f->face->loaded) ? stbtt_FindGlyphIndex(&f->face->info, (int)chars[i]) : 0;
    glyphs[i] = (CGGlyph)g;
    if (!g) all = false;
  }
  return all;
}

static inline CGRect CTFontGetBoundingRectsForGlyphs(CTFontRef f, int, const CGGlyph *glyphs, CGRect *rects, long count) {
  CGRect uni = CGRectMake(0, 0, 0, 0);
  if (!f || !f->face || !f->face->loaded) {
    for (long i = 0; i < count; i++)
      if (rects) rects[i] = CGRectMake(0, 0, 0, 0);
    return uni;
  }
  for (long i = 0; i < count; i++) {
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    CGRect r = CGRectMake(0, 0, 0, 0);
    if (glyphs[i] && stbtt_GetGlyphBox(&f->face->info, glyphs[i], &x0, &y0, &x1, &y1)) {
      float rx0 = x0 * f->scale * f->scaleX;
      float rx1 = x1 * f->scale * f->scaleX;
      float ry0 = y0 * f->scale;
      float ry1 = y1 * f->scale;
      if (f->shear != 0.0f) {
        float s0 = ry0 * f->shear, s1 = ry1 * f->shear;
        rx0 += std::min(s0, s1);
        rx1 += std::max(s0, s1);
      }
      r = CGRectMake(rx0, ry0, std::max(0.0f, rx1 - rx0), std::max(0.0f, ry1 - ry0));
    }
    if (rects) rects[i] = r;
    uni = r;
  }
  return uni;
}

static inline double CTFontGetAdvancesForGlyphs(CTFontRef f, int, const CGGlyph *glyphs, CGSize *advances, long count) {
  double total = 0;
  for (long i = 0; i < count; i++) {
    float a = 0;
    if (f && f->face && f->face->loaded) {
      int adv = 0, lsb = 0;
      stbtt_GetGlyphHMetrics(&f->face->info, glyphs[i], &adv, &lsb);
      a = adv * f->scale * f->scaleX;
    }
    if (advances) advances[i] = CGSizeMake(a, 0);
    total += a;
  }
  return total;
}

static inline CTLineRef CTLineCreateWithAttributedString(CFAttributedStringRef a) {
  auto *ln = new CTLineObj();
  if (a) {
    ln->text = a->text;
    ln->font = static_cast<CTFontRef>(a->font);
  }
  return ln;
}

static inline double CTLineGetTypographicBounds(CTLineRef ln, CGFloat *ascent, CGFloat *descent, CGFloat *leading) {
  if (ascent) *ascent = 0;
  if (descent) *descent = 0;
  if (leading) *leading = 0;
  if (!ln || !ln->font || !ln->font->face || !ln->font->face->loaded) return 0;
  const CTFontObj *f = ln->font;
  double w = 0;
  int prevG = 0;
  const uint8_t *p = (const uint8_t *)ln->text.data();
  const uint8_t *end = p + ln->text.size();
  while (p < end) {
    uint32_t cp = *p++;
    if (cp >= 0x80) {
      if ((cp & 0xE0) == 0xC0 && p < end) {
        cp = ((cp & 0x1F) << 6) | (*p++ & 0x3F);
      } else if ((cp & 0xF0) == 0xE0 && p + 1 < end) {
        cp = ((cp & 0x0F) << 12) | ((p[0] & 0x3F) << 6) | (p[1] & 0x3F);
        p += 2;
      } else if ((cp & 0xF8) == 0xF0 && p + 2 < end) {
        cp = ((cp & 0x07) << 18) | ((p[0] & 0x3F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
        p += 3;
      }
    }
    int g = stbtt_FindGlyphIndex(&f->face->info, (int)cp);
    if (prevG && g) w += stbtt_GetGlyphKernAdvance(&f->face->info, prevG, g) * f->scale * f->scaleX;
    int adv = 0, lsb = 0;
    stbtt_GetGlyphHMetrics(&f->face->info, g, &adv, &lsb);
    w += adv * f->scale * f->scaleX;
    prevG = g;
  }
  return w;
}

// ============================================================================
//  CGContext 2D Software Rasterizer (y-up canvas -> top-down pixel buffer)
// ============================================================================

struct CGContextObj {
  struct State {
    CGAffineTransform m = CGAffineTransformIdentity;
    float fillR = 1, fillG = 1, fillB = 1, fillA = 1;
    float strokeR = 1, strokeG = 1, strokeB = 1, strokeA = 1;
    float lineWidth = 1;
    int lineCap = kCGLineCapButt;
    int lineJoin = kCGLineJoinMiter;
    int blendMode = kCGBlendModeNormal;
    int textMode = kCGTextFill;
    int clipX0 = 0, clipY0 = 0, clipX1 = 0, clipY1 = 0;  // bitmap pixel coords [x0, x1) x [y0, y1)
  };
  struct SubPath {
    std::vector<CGPoint> pts;
    bool closed = false;
  };

  uint8_t *data = nullptr;
  bool owned = false;
  int w = 0, h = 0, stride = 0;
  bool gray = false;
  int alphaInfo = kCGImageAlphaPremultipliedLast;

  State st;
  std::vector<State> stack;
  std::vector<SubPath> path;
  CGPoint textPos{0, 0};

  CGContextObj(void *buf, int W, int H, int bytesPerRow, bool isGray, int alpha)
      : w(W), h(H), stride(bytesPerRow), gray(isGray), alphaInfo(alpha) {
    if (buf) {
      data = static_cast<uint8_t *>(buf);
      owned = false;
    } else {
      data = (uint8_t *)calloc((size_t)H * bytesPerRow, 1);
      owned = true;
    }
    st.clipX0 = 0;
    st.clipY0 = 0;
    st.clipX1 = W;
    st.clipY1 = H;
  }
  ~CGContextObj() {
    if (owned && data) free(data);
  }

  inline CGPoint xform(float x, float y) const {
    return {st.m.a * x + st.m.c * y + st.m.tx, st.m.b * x + st.m.d * y + st.m.ty};
  }
  // Convert CG y-up canvas point to bitmap y-down pixel coords
  inline CGPoint toBmp(float x, float y) const {
    CGPoint p = xform(x, y);
    return {p.x, (float)h - p.y};
  }
  inline float avgScale() const {
    float sx = hypotf(st.m.a, st.m.b);
    float sy = hypotf(st.m.c, st.m.d);
    return 0.5f * (sx + sy);
  }

  inline void blendPixel(int px, int py, float r, float g, float b, float a, float cov) {
    if (px < st.clipX0 || px >= st.clipX1 || py < st.clipY0 || py >= st.clipY1) return;
    float sa = a * cov;
    if (sa <= 1e-4f) return;
    if (sa > 1.0f) sa = 1.0f;

    if (st.blendMode == kCGBlendModeClear) {
      float inv = 1.0f - cov;
      if (gray) {
        uint8_t &d = data[py * stride + px];
        d = (uint8_t)(d * inv + 0.5f);
      } else {
        uint8_t *d = data + py * stride + px * 4;
        for (int c = 0; c < 4; c++) d[c] = (uint8_t)(d[c] * inv + 0.5f);
      }
      return;
    }

    if (gray) {
      float lum = std::max(0.0f, std::min(1.0f, 0.299f * r + 0.587f * g + 0.114f * b));
      uint8_t &d = data[py * stride + px];
      float out = lum * sa + (d / 255.0f) * (1.0f - sa);
      d = (uint8_t)std::max(0, std::min(255, (int)(out * 255.0f + 0.5f)));
    } else {
      uint8_t *d = data + py * stride + px * 4;
      float inv = 1.0f - sa;
      float dr = d[0] / 255.0f, dg = d[1] / 255.0f, db = d[2] / 255.0f, da = d[3] / 255.0f;
      // Premultiplied source-over
      float or_ = r * sa + dr * inv;
      float og_ = g * sa + dg * inv;
      float ob_ = b * sa + db * inv;
      float oa_ = sa + da * inv;
      d[0] = (uint8_t)std::max(0, std::min(255, (int)(or_ * 255.0f + 0.5f)));
      d[1] = (uint8_t)std::max(0, std::min(255, (int)(og_ * 255.0f + 0.5f)));
      d[2] = (uint8_t)std::max(0, std::min(255, (int)(ob_ * 255.0f + 0.5f)));
      d[3] = (uint8_t)std::max(0, std::min(255, (int)(oa_ * 255.0f + 0.5f)));
    }
  }

  // Fast 4x supersampled scanline polygon fill in bitmap coords
  void fillPolys(const std::vector<std::vector<CGPoint>> &polys, float r, float g, float b, float a) {
    float minY = (float)st.clipY1, maxY = (float)st.clipY0;
    float minX = (float)st.clipX1, maxX = (float)st.clipX0;
    for (const auto &poly : polys) {
      if (poly.size() < 3) continue;
      for (const auto &p : poly) {
        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);
      }
    }
    int iy0 = std::max(st.clipY0, (int)floorf(minY));
    int iy1 = std::min(st.clipY1, (int)ceilf(maxY));
    int ix0 = std::max(st.clipX0, (int)floorf(minX));
    int ix1 = std::min(st.clipX1, (int)ceilf(maxX));
    if (ix0 >= ix1 || iy0 >= iy1) return;

    const int spanW = ix1 - ix0;
    std::vector<float> cov(spanW);
    std::vector<float> xs;
    xs.reserve(32);

    constexpr int SS = 4;
    constexpr float INV_SS = 1.0f / SS;

    for (int py = iy0; py < iy1; py++) {
      std::fill(cov.begin(), cov.end(), 0.0f);
      for (int s = 0; s < SS; s++) {
        float sy = py + (s + 0.5f) * INV_SS;
        xs.clear();
        for (const auto &poly : polys) {
          size_t n = poly.size();
          if (n < 3) continue;
          for (size_t i = 0, j = n - 1; i < n; j = i++) {
            const CGPoint &p0 = poly[j];
            const CGPoint &p1 = poly[i];
            if ((p0.y <= sy && p1.y > sy) || (p1.y <= sy && p0.y > sy)) {
              float t = (sy - p0.y) / (p1.y - p0.y);
              xs.push_back(p0.x + t * (p1.x - p0.x));
            }
          }
        }
        if (xs.size() < 2) continue;
        std::sort(xs.begin(), xs.end());
        for (size_t k = 0; k + 1 < xs.size(); k += 2) {
          float xA = xs[k], xB = xs[k + 1];
          if (xB <= ix0 || xA >= ix1) continue;
          xA = std::max(xA, (float)ix0);
          xB = std::min(xB, (float)ix1);
          int px0 = (int)floorf(xA);
          int px1 = (int)floorf(xB);
          if (px0 == px1) {
            if (px0 >= ix0 && px0 < ix1) cov[px0 - ix0] += (xB - xA) * INV_SS;
          } else {
            if (px0 >= ix0 && px0 < ix1) cov[px0 - ix0] += (px0 + 1.0f - xA) * INV_SS;
            for (int px = std::max(ix0, px0 + 1); px < std::min(ix1, px1); px++) cov[px - ix0] += INV_SS;
            if (px1 >= ix0 && px1 < ix1) cov[px1 - ix0] += (xB - px1) * INV_SS;
          }
        }
      }
      for (int i = 0; i < spanW; i++) {
        if (cov[i] > 0.0f) blendPixel(ix0 + i, py, r, g, b, a, cov[i]);
      }
    }
  }

  // Antialiased capsule stroke in bitmap coords
  void strokeSegment(CGPoint a, CGPoint b, float halfW, float r, float g, float bl, float al) {
    float pad = halfW + 1.5f;
    int ix0 = std::max(st.clipX0, (int)floorf(std::min(a.x, b.x) - pad));
    int ix1 = std::min(st.clipX1, (int)ceilf(std::max(a.x, b.x) + pad));
    int iy0 = std::max(st.clipY0, (int)floorf(std::min(a.y, b.y) - pad));
    int iy1 = std::min(st.clipY1, (int)ceilf(std::max(a.y, b.y) + pad));
    if (ix0 >= ix1 || iy0 >= iy1) return;

    float dx = b.x - a.x, dy = b.y - a.y;
    float len2 = dx * dx + dy * dy;
    float invLen2 = len2 > 1e-8f ? 1.0f / len2 : 0.0f;

    for (int py = iy0; py < iy1; py++) {
      float y = py + 0.5f;
      for (int px = ix0; px < ix1; px++) {
        float x = px + 0.5f;
        float t = ((x - a.x) * dx + (y - a.y) * dy) * invLen2;
        if (t < 0.0f)
          t = 0.0f;
        else if (t > 1.0f)
          t = 1.0f;
        float qx = a.x + dx * t - x;
        float qy = a.y + dy * t - y;
        float d = sqrtf(qx * qx + qy * qy) - halfW;
        if (d < 0.75f) {
          float cov = std::max(0.0f, std::min(1.0f, 0.5f - d));
          if (cov > 0.0f) blendPixel(px, py, r, g, bl, al, cov);
        }
      }
    }
  }

  void fillRect(CGRect rc, bool clearMode) {
    // Fast axis-aligned path when no rotation/shear
    if (fabsf(st.m.b) < 1e-5f && fabsf(st.m.c) < 1e-5f) {
      CGPoint p0 = toBmp(rc.origin.x, rc.origin.y);
      CGPoint p1 = toBmp(rc.origin.x + rc.size.width, rc.origin.y + rc.size.height);
      float xA = std::min(p0.x, p1.x), xB = std::max(p0.x, p1.x);
      float yA = std::min(p0.y, p1.y), yB = std::max(p0.y, p1.y);
      int ix0 = std::max(st.clipX0, (int)floorf(xA));
      int ix1 = std::min(st.clipX1, (int)ceilf(xB));
      int iy0 = std::max(st.clipY0, (int)floorf(yA));
      int iy1 = std::min(st.clipY1, (int)ceilf(yB));
      if (ix0 >= ix1 || iy0 >= iy1) return;

      int savedBlend = st.blendMode;
      if (clearMode) st.blendMode = kCGBlendModeClear;

      for (int py = iy0; py < iy1; py++) {
        float cy = std::min((float)(py + 1), yB) - std::max((float)py, yA);
        if (cy <= 0) continue;
        for (int px = ix0; px < ix1; px++) {
          float cx = std::min((float)(px + 1), xB) - std::max((float)px, xA);
          if (cx > 0) blendPixel(px, py, st.fillR, st.fillG, st.fillB, st.fillA, cx * cy);
        }
      }
      st.blendMode = savedBlend;
      return;
    }

    std::vector<CGPoint> q = {
        toBmp(rc.origin.x, rc.origin.y),
        toBmp(rc.origin.x + rc.size.width, rc.origin.y),
        toBmp(rc.origin.x + rc.size.width, rc.origin.y + rc.size.height),
        toBmp(rc.origin.x, rc.origin.y + rc.size.height),
    };
    int savedBlend = st.blendMode;
    if (clearMode) st.blendMode = kCGBlendModeClear;
    fillPolys({q}, st.fillR, st.fillG, st.fillB, st.fillA);
    st.blendMode = savedBlend;
  }

  void drawGlyphBitmap(const CTFontObj *f, int glyphIdx, float penX, float penY, float outlineRadius) {
    if (!f || !f->face || !f->face->loaded || !glyphIdx) return;

    const float sxMat = hypotf(st.m.a, st.m.b);
    const float syMat = hypotf(st.m.c, st.m.d);
    const float scX = f->scale * f->scaleX * sxMat;
    const float scY = f->scale * syMat;
    if (scX <= 1e-6f || scY <= 1e-6f) return;

    int gw = 0, gh = 0, xoff = 0, yoff = 0;
    uint8_t *bmp = stbtt_GetGlyphBitmap(&f->face->info, scX, scY, glyphIdx, &gw, &gh, &xoff, &yoff);
    if (!bmp) return;

    const bool rotated = (fabsf(st.m.b) > 1e-4f || fabsf(st.m.c) > 1e-4f || st.m.a < 0 || st.m.d < 0 || fabsf(f->shear) > 1e-4f);

    auto blit = [&](const uint8_t *src, int sw, int sh, int ox, int oy, float r, float g, float b, float a) {
      if (!rotated) {
        CGPoint base = toBmp(penX, penY);
        int bx0 = (int)floorf(base.x + 0.5f) + ox;
        int by0 = (int)floorf(base.y + 0.5f) + oy;
        for (int gy = 0; gy < sh; gy++) {
          int py = by0 + gy;
          if (py < st.clipY0 || py >= st.clipY1) continue;
          const uint8_t *row = src + gy * sw;
          for (int gx = 0; gx < sw; gx++) {
            uint8_t v = row[gx];
            if (v) blendPixel(bx0 + gx, py, r, g, b, a, v * (1.0f / 255.0f));
          }
        }
      } else {
        // Compute transformed bounding box in bitmap space
        float invSx = 1.0f / std::max(sxMat, 1e-5f);
        float invSy = 1.0f / std::max(syMat, 1e-5f);
        auto corner = [&](float lx, float ly) {
          float gx = lx * invSx;
          float gy = -ly * invSy;  // y-down glyph -> y-up canvas
          gx += gy * f->shear;
          return toBmp(penX + gx, penY + gy);
        };
        CGPoint c0 = corner((float)ox, (float)oy);
        CGPoint c1 = corner((float)(ox + sw), (float)oy);
        CGPoint c2 = corner((float)(ox + sw), (float)(oy + sh));
        CGPoint c3 = corner((float)ox, (float)(oy + sh));
        int ix0 = std::max(st.clipX0, (int)floorf(std::min(std::min(c0.x, c1.x), std::min(c2.x, c3.x))) - 1);
        int ix1 = std::min(st.clipX1, (int)ceilf(std::max(std::max(c0.x, c1.x), std::max(c2.x, c3.x))) + 1);
        int iy0 = std::max(st.clipY0, (int)floorf(std::min(std::min(c0.y, c1.y), std::min(c2.y, c3.y))) - 1);
        int iy1 = std::min(st.clipY1, (int)ceilf(std::max(std::max(c0.y, c1.y), std::max(c2.y, c3.y))) + 1);

        // Inverse of CTM
        float det = st.m.a * st.m.d - st.m.b * st.m.c;
        if (fabsf(det) < 1e-8f) return;
        float idet = 1.0f / det;

        for (int py = iy0; py < iy1; py++) {
          float cy = (float)h - (py + 0.5f);
          for (int px = ix0; px < ix1; px++) {
            float cx = px + 0.5f;
            float rx = cx - st.m.tx, ry = cy - st.m.ty;
            float lx = (st.m.d * rx - st.m.c * ry) * idet - penX;
            float ly = (-st.m.b * rx + st.m.a * ry) * idet - penY;
            lx -= ly * f->shear;
            float u = lx * sxMat - ox;
            float v = -ly * syMat - oy;
            int u0 = (int)floorf(u - 0.5f), v0 = (int)floorf(v - 0.5f);
            float fu = (u - 0.5f) - u0, fv = (v - 0.5f) - v0;
            auto smp = [&](int x, int y) -> float {
              return (x >= 0 && x < sw && y >= 0 && y < sh) ? src[y * sw + x] * (1.0f / 255.0f) : 0.0f;
            };
            float cov = (smp(u0, v0) * (1 - fu) + smp(u0 + 1, v0) * fu) * (1 - fv) +
                        (smp(u0, v0 + 1) * (1 - fu) + smp(u0 + 1, v0 + 1) * fu) * fv;
            if (cov > 1e-3f) blendPixel(px, py, r, g, b, a, cov);
          }
        }
      }
    };

    if (outlineRadius > 0.25f) {
      int rad = std::max(1, (int)ceilf(outlineRadius * avgScale()));
      int dw = gw + rad * 2, dh = gh + rad * 2;
      std::vector<uint8_t> dil((size_t)dw * dh, 0);
      float r2 = (outlineRadius * avgScale()) * (outlineRadius * avgScale());
      // Copy glyph interior directly, then only dilate non-interior pixels (100% bit-exact, ~10-20x faster).
      for (int y = 0; y < gh; y++) {
        memcpy(dil.data() + (size_t)(y + rad) * dw + rad, bmp + (size_t)y * gw, (size_t)gw);
      }
      for (int y = 0; y < gh; y++) {
        const uint8_t *row = bmp + (size_t)y * gw;
        const uint8_t *rowUp = (y > 0) ? (row - gw) : nullptr;
        const uint8_t *rowDn = (y + 1 < gh) ? (row + gw) : nullptr;
        for (int x = 0; x < gw; x++) {
          uint8_t v = row[x];
          if (!v) continue;
          if (v == 255 && x > 0 && x + 1 < gw && rowUp && rowDn && row[x - 1] == 255 && row[x + 1] == 255 && rowUp[x] == 255 && rowDn[x] == 255)
            continue;
          for (int ky = -rad; ky <= rad; ky++) {
            int maxKx = (int)floorf(sqrtf(std::max(0.0f, r2 + 0.5f - (float)(ky * ky))));
            uint8_t *drow = dil.data() + (size_t)(y + rad + ky) * dw + (x + rad);
            for (int kx = -maxKx; kx <= maxKx; kx++) {
              if (v > drow[kx]) drow[kx] = v;
            }
          }
        }
      }
      blit(dil.data(), dw, dh, xoff - rad, yoff - rad, st.strokeR, st.strokeG, st.strokeB, st.strokeA);
    }

    if (st.textMode != kCGTextStroke) {
      blit(bmp, gw, gh, xoff, yoff, st.fillR, st.fillG, st.fillB, st.fillA);
    }
    stbtt_FreeBitmap(bmp, nullptr);
  }
};

using CGContextRef = CGContextObj *;

static inline CGContextRef CGBitmapContextCreate(void *data, size_t w, size_t h, size_t, size_t bytesPerRow, CGColorSpaceRef cs, uint32_t alphaInfo) {
  return new CGContextObj(data, (int)w, (int)h, (int)bytesPerRow, cs ? cs->gray : false, (int)alphaInfo);
}
static inline void CGContextRelease(CGContextRef g) { delete g; }

static inline void CGContextSaveGState(CGContextRef g) {
  if (g) g->stack.push_back(g->st);
}
static inline void CGContextRestoreGState(CGContextRef g) {
  if (g && !g->stack.empty()) {
    g->st = g->stack.back();
    g->stack.pop_back();
  }
}

static inline void CGContextTranslateCTM(CGContextRef g, CGFloat tx, CGFloat ty) {
  if (!g) return;
  auto &m = g->st.m;
  m.tx += m.a * tx + m.c * ty;
  m.ty += m.b * tx + m.d * ty;
}
static inline void CGContextScaleCTM(CGContextRef g, CGFloat sx, CGFloat sy) {
  if (!g) return;
  auto &m = g->st.m;
  m.a *= sx;
  m.b *= sx;
  m.c *= sy;
  m.d *= sy;
}
static inline void CGContextRotateCTM(CGContextRef g, CGFloat angle) {
  if (!g) return;
  float cs = cosf(angle), sn = sinf(angle);
  auto &m = g->st.m;
  float na = m.a * cs + m.c * sn;
  float nb = m.b * cs + m.d * sn;
  float nc = -m.a * sn + m.c * cs;
  float nd = -m.b * sn + m.d * cs;
  m.a = na;
  m.b = nb;
  m.c = nc;
  m.d = nd;
}

static inline void CGContextClipToRect(CGContextRef g, CGRect rc) {
  if (!g) return;
  CGPoint c0 = g->toBmp(rc.origin.x, rc.origin.y);
  CGPoint c1 = g->toBmp(rc.origin.x + rc.size.width, rc.origin.y);
  CGPoint c2 = g->toBmp(rc.origin.x + rc.size.width, rc.origin.y + rc.size.height);
  CGPoint c3 = g->toBmp(rc.origin.x, rc.origin.y + rc.size.height);
  int x0 = (int)floorf(std::min(std::min(c0.x, c1.x), std::min(c2.x, c3.x)));
  int x1 = (int)ceilf(std::max(std::max(c0.x, c1.x), std::max(c2.x, c3.x)));
  int y0 = (int)floorf(std::min(std::min(c0.y, c1.y), std::min(c2.y, c3.y)));
  int y1 = (int)ceilf(std::max(std::max(c0.y, c1.y), std::max(c2.y, c3.y)));
  g->st.clipX0 = std::max(g->st.clipX0, x0);
  g->st.clipY0 = std::max(g->st.clipY0, y0);
  g->st.clipX1 = std::min(g->st.clipX1, x1);
  g->st.clipY1 = std::min(g->st.clipY1, y1);
}

static inline void CGContextSetRGBFillColor(CGContextRef g, CGFloat r, CGFloat gr, CGFloat b, CGFloat a) {
  if (!g) return;
  g->st.fillR = r;
  g->st.fillG = gr;
  g->st.fillB = b;
  g->st.fillA = a;
}
static inline void CGContextSetRGBStrokeColor(CGContextRef g, CGFloat r, CGFloat gr, CGFloat b, CGFloat a) {
  if (!g) return;
  g->st.strokeR = r;
  g->st.strokeG = gr;
  g->st.strokeB = b;
  g->st.strokeA = a;
}
static inline void CGContextSetGrayFillColor(CGContextRef g, CGFloat gray, CGFloat a) {
  CGContextSetRGBFillColor(g, gray, gray, gray, a);
}
static inline void CGContextSetLineWidth(CGContextRef g, CGFloat w) {
  if (g) g->st.lineWidth = w;
}
static inline void CGContextSetLineCap(CGContextRef g, int cap) {
  if (g) g->st.lineCap = cap;
}
static inline void CGContextSetLineJoin(CGContextRef g, int join) {
  if (g) g->st.lineJoin = join;
}
static inline void CGContextSetBlendMode(CGContextRef g, int mode) {
  if (g) g->st.blendMode = mode;
}

static inline void CGContextFillRect(CGContextRef g, CGRect rc) {
  if (g) g->fillRect(rc, false);
}
static inline void CGContextClearRect(CGContextRef g, CGRect rc) {
  if (g) g->fillRect(rc, true);
}
static inline void CGContextStrokeRect(CGContextRef g, CGRect rc) {
  if (!g) return;
  float hw = g->st.lineWidth * 0.5f * g->avgScale();
  CGPoint p0 = g->toBmp(rc.origin.x, rc.origin.y);
  CGPoint p1 = g->toBmp(rc.origin.x + rc.size.width, rc.origin.y);
  CGPoint p2 = g->toBmp(rc.origin.x + rc.size.width, rc.origin.y + rc.size.height);
  CGPoint p3 = g->toBmp(rc.origin.x, rc.origin.y + rc.size.height);
  g->strokeSegment(p0, p1, hw, g->st.strokeR, g->st.strokeG, g->st.strokeB, g->st.strokeA);
  g->strokeSegment(p1, p2, hw, g->st.strokeR, g->st.strokeG, g->st.strokeB, g->st.strokeA);
  g->strokeSegment(p2, p3, hw, g->st.strokeR, g->st.strokeG, g->st.strokeB, g->st.strokeA);
  g->strokeSegment(p3, p0, hw, g->st.strokeR, g->st.strokeG, g->st.strokeB, g->st.strokeA);
}

static inline void CGContextFillEllipseInRect(CGContextRef g, CGRect rc) {
  if (!g) return;
  float cx = rc.origin.x + rc.size.width * 0.5f;
  float cy = rc.origin.y + rc.size.height * 0.5f;
  float rx = rc.size.width * 0.5f;
  float ry = rc.size.height * 0.5f;
  int segs = std::max(24, std::min(96, (int)(std::max(rx, ry) * g->avgScale() * 1.2f)));
  std::vector<CGPoint> pts;
  pts.reserve(segs);
  for (int i = 0; i < segs; i++) {
    float a = 6.283185307f * i / segs;
    pts.push_back(g->toBmp(cx + cosf(a) * rx, cy + sinf(a) * ry));
  }
  g->fillPolys({pts}, g->st.fillR, g->st.fillG, g->st.fillB, g->st.fillA);
}

static inline void CGContextStrokeEllipseInRect(CGContextRef g, CGRect rc) {
  if (!g) return;
  float cx = rc.origin.x + rc.size.width * 0.5f;
  float cy = rc.origin.y + rc.size.height * 0.5f;
  float rx = rc.size.width * 0.5f;
  float ry = rc.size.height * 0.5f;
  float hw = g->st.lineWidth * 0.5f * g->avgScale();
  int segs = std::max(32, std::min(128, (int)(std::max(rx, ry) * g->avgScale() * 1.5f)));
  CGPoint prev = g->toBmp(cx + rx, cy);
  for (int i = 1; i <= segs; i++) {
    float a = 6.283185307f * i / segs;
    CGPoint cur = g->toBmp(cx + cosf(a) * rx, cy + sinf(a) * ry);
    g->strokeSegment(prev, cur, hw, g->st.strokeR, g->st.strokeG, g->st.strokeB, g->st.strokeA);
    prev = cur;
  }
}

static inline void CGContextMoveToPoint(CGContextRef g, CGFloat x, CGFloat y) {
  if (!g) return;
  g->path.push_back({{g->toBmp(x, y)}, false});
}
static inline void CGContextAddLineToPoint(CGContextRef g, CGFloat x, CGFloat y) {
  if (!g) return;
  if (g->path.empty()) g->path.push_back({{}, false});
  g->path.back().pts.push_back(g->toBmp(x, y));
}
static inline void CGContextAddQuadCurveToPoint(CGContextRef g, CGFloat cpx, CGFloat cpy, CGFloat x, CGFloat y) {
  if (!g || g->path.empty() || g->path.back().pts.empty()) return;
  CGPoint p0 = g->path.back().pts.back();
  CGPoint p1 = g->toBmp(cpx, cpy);
  CGPoint p2 = g->toBmp(x, y);
  constexpr int N = 12;
  for (int i = 1; i <= N; i++) {
    float t = (float)i / N;
    float it = 1.0f - t;
    g->path.back().pts.push_back({it * it * p0.x + 2 * it * t * p1.x + t * t * p2.x,
                                  it * it * p0.y + 2 * it * t * p1.y + t * t * p2.y});
  }
}
static inline void CGContextClosePath(CGContextRef g) {
  if (g && !g->path.empty()) g->path.back().closed = true;
}
static inline void CGContextFillPath(CGContextRef g) {
  if (!g) return;
  std::vector<std::vector<CGPoint>> polys;
  polys.reserve(g->path.size());
  for (auto &sp : g->path)
    if (sp.pts.size() >= 3) polys.push_back(std::move(sp.pts));
  g->path.clear();
  if (!polys.empty()) g->fillPolys(polys, g->st.fillR, g->st.fillG, g->st.fillB, g->st.fillA);
}
static inline void CGContextStrokePath(CGContextRef g) {
  if (!g) return;
  float hw = g->st.lineWidth * 0.5f * g->avgScale();
  for (const auto &sp : g->path) {
    for (size_t i = 1; i < sp.pts.size(); i++) {
      g->strokeSegment(sp.pts[i - 1], sp.pts[i], hw, g->st.strokeR, g->st.strokeG, g->st.strokeB, g->st.strokeA);
    }
    if (sp.closed && sp.pts.size() >= 2) {
      g->strokeSegment(sp.pts.back(), sp.pts.front(), hw, g->st.strokeR, g->st.strokeG, g->st.strokeB, g->st.strokeA);
    }
  }
  g->path.clear();
}

static inline void CGContextSetTextMatrix(CGContextRef, CGAffineTransform) {}
static inline void CGContextSetTextDrawingMode(CGContextRef g, int mode) {
  if (g) g->st.textMode = mode;
}
static inline void CGContextSetTextPosition(CGContextRef g, CGFloat x, CGFloat y) {
  if (g) g->textPos = {x, y};
}

static inline void CTFontDrawGlyphs(CTFontRef f, const CGGlyph *glyphs, const CGPoint *positions, size_t count, CGContextRef g) {
  if (!f || !g) return;
  float outline = (g->st.textMode == kCGTextFillStroke || g->st.textMode == kCGTextStroke) ? g->st.lineWidth * 0.5f : 0.0f;
  for (size_t i = 0; i < count; i++) {
    g->drawGlyphBitmap(f, glyphs[i], positions[i].x, positions[i].y, outline);
  }
}

static inline void CTLineDraw(CTLineRef ln, CGContextRef g) {
  if (!ln || !ln->font || !ln->font->face || !ln->font->face->loaded || !g) return;
  const CTFontObj *f = ln->font;
  float x = g->textPos.x;
  float y = g->textPos.y;
  float outline = (g->st.textMode == kCGTextFillStroke || g->st.textMode == kCGTextStroke) ? g->st.lineWidth * 0.5f : 0.0f;
  int prevG = 0;
  const uint8_t *p = (const uint8_t *)ln->text.data();
  const uint8_t *end = p + ln->text.size();
  while (p < end) {
    uint32_t cp = *p++;
    if (cp >= 0x80) {
      if ((cp & 0xE0) == 0xC0 && p < end) {
        cp = ((cp & 0x1F) << 6) | (*p++ & 0x3F);
      } else if ((cp & 0xF0) == 0xE0 && p + 1 < end) {
        cp = ((cp & 0x0F) << 12) | ((p[0] & 0x3F) << 6) | (p[1] & 0x3F);
        p += 2;
      } else if ((cp & 0xF8) == 0xF0 && p + 2 < end) {
        cp = ((cp & 0x07) << 18) | ((p[0] & 0x3F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
        p += 3;
      }
    }
    int gi = stbtt_FindGlyphIndex(&f->face->info, (int)cp);
    if (prevG && gi) x += stbtt_GetGlyphKernAdvance(&f->face->info, prevG, gi) * f->scale * f->scaleX;
    if (gi) g->drawGlyphBitmap(f, gi, x, y, outline);
    int adv = 0, lsb = 0;
    stbtt_GetGlyphHMetrics(&f->face->info, gi, &adv, &lsb);
    x += adv * f->scale * f->scaleX;
    prevG = gi;
  }
}
