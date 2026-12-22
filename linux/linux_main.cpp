// ============================================================================
//  Linux Host for GRIDLOCK '02  (zero -dev packages required!)
//  - Headed mode:   SDL2 + OpenGL ES 3.2 window, KB/mouse/gamepad + SDL2 audio
//  - Headless mode: Mesa surfaceless EGL Pbuffer + GLES 3.2, --smoke-test, .ppm
//  Included directly at the end of src/gridlock.cpp under #ifndef GAME_TEST
// ============================================================================

#include <dlfcn.h>
#include <errno.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace linux_host {

// ----------------------------------------------------------------------------
//  Timing & math helpers
// ----------------------------------------------------------------------------
static double nowSec() {
  struct timespec ts {};
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static void sleepUntil(double targetSec) {
  struct timespec ts {};
  ts.tv_sec = (time_t)targetSec;
  ts.tv_nsec = (long)((targetSec - (double)ts.tv_sec) * 1e9);
  if (ts.tv_nsec < 0) ts.tv_nsec = 0;
  if (ts.tv_nsec >= 1000000000L) {
    ts.tv_sec++;
    ts.tv_nsec -= 1000000000L;
  }
  while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, nullptr) == EINTR) {}
}

static float deadzone(float v, float dz = 0.14f) {
  float a = fabsf(v);
  if (a <= dz) return 0.0f;
  float s = (a - dz) / (1.0f - dz);
  return v < 0 ? -s : s;
}

static void radialDeadzone(float x, float y, float dz, float &ox, float &oy) {
  float m = sqrtf(x * x + y * y);
  if (m <= dz) {
    ox = oy = 0.0f;
    return;
  }
  float nm = std::min(1.0f, (m - dz) / (1.0f - dz));
  ox = (x / m) * nm;
  oy = (y / m) * nm;
}

static bool dirExists(const std::string &p) {
  struct stat st {};
  return !p.empty() && stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

static bool fileExists(const std::string &p) {
  struct stat st {};
  return !p.empty() && stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

static std::string exeDir() {
  char buf[4096];
  ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
  if (n <= 0) return ".";
  buf[n] = '\0';
  std::string s(buf);
  size_t slash = s.find_last_of('/');
  return (slash == std::string::npos) ? "." : s.substr(0, slash);
}

static std::string findFontsDir(const std::string &explicitDir) {
  if (!explicitDir.empty()) return explicitDir;
  const std::string ed = exeDir();
  const std::string cands[] = {
      "android/app/src/main/assets/fonts",
      ed + "/../../android/app/src/main/assets/fonts",
      ed + "/../android/app/src/main/assets/fonts",
      ed + "/../assets/fonts",
      ed + "/assets/fonts",
      ed + "/fonts",
  };
  for (const auto &c : cands) {
    if (dirExists(c) && fileExists(c + "/sans_bold.ttf")) return c;
  }
  return "android/app/src/main/assets/fonts";
}

static std::string defaultSaveDir() {
  const char *xdg = getenv("XDG_DATA_HOME");
  if (xdg && xdg[0] != '\0') return std::string(xdg) + "/gridlock-02";
  const char *home = getenv("HOME");
  if (home && home[0] != '\0') return std::string(home) + "/.local/share/gridlock-02";
  return "/tmp/gridlock-02-save";
}

static bool writePpmScreenshot(const std::string &path, int w, int h, double *outMeanLuma = nullptr, bool *outAllFinite = nullptr) {
  if (w <= 0 || h <= 0) return false;
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  std::vector<uint8_t> rgba((size_t)w * (size_t)h * 4u, 0);
  glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
  if (outMeanLuma) {
    double sum = 0.0;
    const size_t pxCount = (size_t)w * (size_t)h;
    for (size_t i = 0; i < pxCount; i++) {
      const double r = rgba[i * 4 + 0];
      const double g = rgba[i * 4 + 1];
      const double b = rgba[i * 4 + 2];
      sum += 0.2126 * r + 0.7152 * g + 0.0722 * b;
    }
    *outMeanLuma = pxCount ? sum / (double)pxCount : 0.0;
  }
  if (outAllFinite) *outAllFinite = true;
  if (path.empty()) return true;

  FILE *f = fopen(path.c_str(), "wb");
  if (!f) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "Failed to open screenshot path: %s", path.c_str());
    return false;
  }
  fprintf(f, "P6\n%d %d\n255\n", w, h);
  std::vector<uint8_t> row((size_t)w * 3u);
  for (int y = h - 1; y >= 0; y--) {
    const uint8_t *src = rgba.data() + (size_t)y * (size_t)w * 4u;
    for (int x = 0; x < w; x++) {
      row[x * 3 + 0] = src[x * 4 + 0];
      row[x * 3 + 1] = src[x * 4 + 1];
      row[x * 3 + 2] = src[x * 4 + 2];
    }
    fwrite(row.data(), 1, row.size(), f);
  }
  fclose(f);
  __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "Saved screenshot: %s (%dx%d)", path.c_str(), w, h);
  return true;
}

static bool sampleFramebufferLuma(int w, int h, double &outMeanLuma, int &outNonBlackPx) {
  outMeanLuma = 0.0;
  outNonBlackPx = 0;
  if (w <= 0 || h <= 0) return false;
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  std::vector<uint8_t> rgba((size_t)w * (size_t)h * 4u, 0);
  glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
  const size_t pxCount = (size_t)w * (size_t)h;
  double sum = 0.0;
  int nonBlack = 0;
  for (size_t i = 0; i < pxCount; i++) {
    const int r = rgba[i * 4 + 0];
    const int g = rgba[i * 4 + 1];
    const int b = rgba[i * 4 + 2];
    sum += 0.2126 * r + 0.7152 * g + 0.0722 * b;
    if (r + g + b > 6) nonBlack++;
  }
  outMeanLuma = pxCount ? sum / (double)pxCount : 0.0;
  outNonBlackPx = nonBlack;
  return true;
}

// ----------------------------------------------------------------------------
//  CLI options
// ----------------------------------------------------------------------------
struct Options {
  bool headless = false;
  bool smokeTest = false;
  bool noAudio = false;
  int frames = 30;
  int width = 0;
  int height = 0;
  float scaleOverride = -1.0f;
  std::string screenshot;
  std::string fontsDir;
};

static bool parseArgs(int argc, char **argv, Options &opt) {
  for (int i = 1; i < argc; i++) {
    const char *a = argv[i];
    auto needVal = [&](const char *flag) -> const char * {
      if (i + 1 >= argc) {
        fprintf(stderr, "Missing value for %s\n", flag);
        return nullptr;
      }
      return argv[++i];
    };
    if (strcmp(a, "--headless") == 0) {
      opt.headless = true;
    } else if (strcmp(a, "--smoke-test") == 0) {
      opt.smokeTest = true;
      opt.headless = true;
      opt.noAudio = true;
    } else if (strcmp(a, "--no-audio") == 0) {
      opt.noAudio = true;
    } else if (strcmp(a, "--frames") == 0) {
      const char *v = needVal(a);
      if (!v) return false;
      opt.frames = std::max(1, atoi(v));
    } else if (strcmp(a, "--width") == 0) {
      const char *v = needVal(a);
      if (!v) return false;
      opt.width = std::max(64, atoi(v));
    } else if (strcmp(a, "--height") == 0) {
      const char *v = needVal(a);
      if (!v) return false;
      opt.height = std::max(64, atoi(v));
    } else if (strcmp(a, "--scale") == 0) {
      const char *v = needVal(a);
      if (!v) return false;
      opt.scaleOverride = clampf((float)atof(v), 0.25f, 1.5f);
    } else if (strcmp(a, "--screenshot") == 0) {
      const char *v = needVal(a);
      if (!v) return false;
      opt.screenshot = v;
    } else if (strcmp(a, "--fonts") == 0) {
      const char *v = needVal(a);
      if (!v) return false;
      opt.fontsDir = v;
    } else if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
      printf(
          "Usage: %s [options]\n"
          "  --headless          Run via Mesa surfaceless EGL Pbuffer (no display)\n"
          "  --smoke-test        Implies --headless + --no-audio; run automated verification\n"
          "  --frames N          Frames to render in --headless mode (default: 30)\n"
          "  --width W           Window / Pbuffer width (default: 1280 headed, 640 headless)\n"
          "  --height H          Window / Pbuffer height (default: 720 headed, 360 headless)\n"
          "  --scale S           Render scale override (e.g. 0.5)\n"
          "  --screenshot PATH   Save final headless frame as binary P6 .ppm\n"
          "  --no-audio          Disable hardware audio output\n"
          "  --fonts DIR         Path to fonts directory\n",
          argv[0]);
      exit(0);
    } else {
      fprintf(stderr, "Unknown option: %s (try --help)\n", a);
      return false;
    }
  }
  if (opt.width <= 0) opt.width = opt.headless ? 640 : 1280;
  if (opt.height <= 0) opt.height = opt.headless ? 360 : 720;
  return true;
}

// ----------------------------------------------------------------------------
//  Dynamic EGL loader (headless surfaceless Pbuffer + GLES 3.2)
// ----------------------------------------------------------------------------
using EGLDisplay = void *;
using EGLConfig = void *;
using EGLContext = void *;
using EGLSurface = void *;
using EGLint = int32_t;
using EGLenum = unsigned int;
using EGLBoolean = unsigned int;
using EGLAttrib = intptr_t;

static constexpr EGLDisplay kEglNoDisplay = nullptr;
static constexpr EGLContext kEglNoContext = nullptr;
static constexpr EGLSurface kEglNoSurface = nullptr;
static constexpr EGLint kEglNone = 0x3038;
static constexpr EGLint kEglAlphaSize = 0x3021;
static constexpr EGLint kEglBlueSize = 0x3022;
static constexpr EGLint kEglGreenSize = 0x3023;
static constexpr EGLint kEglRedSize = 0x3024;
static constexpr EGLint kEglDepthSize = 0x3025;
static constexpr EGLint kEglSurfaceType = 0x3033;
static constexpr EGLint kEglPbufferBit = 0x0001;
static constexpr EGLint kEglRenderableType = 0x3040;
static constexpr EGLint kEglOpenglEs3Bit = 0x0040;
static constexpr EGLint kEglWidth = 0x3057;
static constexpr EGLint kEglHeight = 0x3056;
static constexpr EGLint kEglContextMajorVersion = 0x3098;
static constexpr EGLint kEglContextMinorVersion = 0x30FB;
static constexpr EGLenum kEglOpenglEsApi = 0x30A0;
static constexpr EGLenum kEglPlatformSurfacelessMesa = 0x31DD;

struct EglApi {
  void *lib = nullptr;
  void *(*getProcAddress)(const char *) = nullptr;
  EGLDisplay (*getPlatformDisplay)(EGLenum, void *, const EGLAttrib *) = nullptr;
  EGLDisplay (*getDisplay)(void *) = nullptr;
  EGLBoolean (*initialize)(EGLDisplay, EGLint *, EGLint *) = nullptr;
  EGLBoolean (*bindAPI)(EGLenum) = nullptr;
  EGLBoolean (*chooseConfig)(EGLDisplay, const EGLint *, EGLConfig *, EGLint, EGLint *) = nullptr;
  EGLSurface (*createPbufferSurface)(EGLDisplay, EGLConfig, const EGLint *) = nullptr;
  EGLContext (*createContext)(EGLDisplay, EGLConfig, EGLContext, const EGLint *) = nullptr;
  EGLBoolean (*makeCurrent)(EGLDisplay, EGLSurface, EGLSurface, EGLContext) = nullptr;
  EGLBoolean (*destroySurface)(EGLDisplay, EGLSurface) = nullptr;
  EGLBoolean (*destroyContext)(EGLDisplay, EGLContext) = nullptr;
  EGLBoolean (*terminate)(EGLDisplay) = nullptr;
  EGLint (*getError)(void) = nullptr;

  bool load() {
    lib = dlopen("libEGL.so.1", RTLD_LAZY | RTLD_LOCAL);
    if (!lib) lib = dlopen("libEGL.so", RTLD_LAZY | RTLD_LOCAL);
    if (!lib) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "Failed to dlopen libEGL.so.1: %s", dlerror());
      return false;
    }
    getProcAddress = reinterpret_cast<decltype(getProcAddress)>(dlsym(lib, "eglGetProcAddress"));
    getPlatformDisplay = reinterpret_cast<decltype(getPlatformDisplay)>(dlsym(lib, "eglGetPlatformDisplay"));
    getDisplay = reinterpret_cast<decltype(getDisplay)>(dlsym(lib, "eglGetDisplay"));
    initialize = reinterpret_cast<decltype(initialize)>(dlsym(lib, "eglInitialize"));
    bindAPI = reinterpret_cast<decltype(bindAPI)>(dlsym(lib, "eglBindAPI"));
    chooseConfig = reinterpret_cast<decltype(chooseConfig)>(dlsym(lib, "eglChooseConfig"));
    createPbufferSurface = reinterpret_cast<decltype(createPbufferSurface)>(dlsym(lib, "eglCreatePbufferSurface"));
    createContext = reinterpret_cast<decltype(createContext)>(dlsym(lib, "eglCreateContext"));
    makeCurrent = reinterpret_cast<decltype(makeCurrent)>(dlsym(lib, "eglMakeCurrent"));
    destroySurface = reinterpret_cast<decltype(destroySurface)>(dlsym(lib, "eglDestroySurface"));
    destroyContext = reinterpret_cast<decltype(destroyContext)>(dlsym(lib, "eglDestroyContext"));
    terminate = reinterpret_cast<decltype(terminate)>(dlsym(lib, "eglTerminate"));
    getError = reinterpret_cast<decltype(getError)>(dlsym(lib, "eglGetError"));
    return getProcAddress && initialize && bindAPI && chooseConfig && createPbufferSurface && createContext && makeCurrent &&
           destroySurface && destroyContext && terminate && getError && (getPlatformDisplay || getDisplay);
  }
};

static EglApi gEgl;
static void *eglGetProcThunk(const char *name) {
  return gEgl.getProcAddress ? gEgl.getProcAddress(name) : nullptr;
}

struct HeadlessEgl {
  EGLDisplay dpy = kEglNoDisplay;
  EGLContext ctx = kEglNoContext;
  EGLSurface surf = kEglNoSurface;

  bool init(int w, int h) {
    if (!gEgl.load()) return false;
    if (gEgl.getPlatformDisplay) {
      dpy = gEgl.getPlatformDisplay(kEglPlatformSurfacelessMesa, nullptr, nullptr);
    }
    if (dpy == kEglNoDisplay && gEgl.getDisplay) {
      dpy = gEgl.getDisplay(nullptr);
    }
    if (dpy == kEglNoDisplay) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EGL: failed to obtain display");
      return false;
    }
    EGLint maj = 0, min = 0;
    if (!gEgl.initialize(dpy, &maj, &min)) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EGL: eglInitialize failed (0x%x)", gEgl.getError());
      return false;
    }
    if (!gEgl.bindAPI(kEglOpenglEsApi)) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EGL: eglBindAPI(ES) failed (0x%x)", gEgl.getError());
      return false;
    }

    EGLConfig cfg = nullptr;
    EGLint numCfg = 0;
    const EGLint cfgAttribs[] = {
        kEglRenderableType, kEglOpenglEs3Bit,
        kEglSurfaceType, kEglPbufferBit,
        kEglRedSize, 8,
        kEglGreenSize, 8,
        kEglBlueSize, 8,
        kEglAlphaSize, 8,
        kEglDepthSize, 0,
        kEglNone,
    };
    if (!gEgl.chooseConfig(dpy, cfgAttribs, &cfg, 1, &numCfg) || numCfg <= 0) {
      const EGLint cfgAttribsDepth[] = {
          kEglRenderableType, kEglOpenglEs3Bit,
          kEglSurfaceType, kEglPbufferBit,
          kEglRedSize, 8,
          kEglGreenSize, 8,
          kEglBlueSize, 8,
          kEglAlphaSize, 8,
          kEglDepthSize, 24,
          kEglNone,
      };
      if (!gEgl.chooseConfig(dpy, cfgAttribsDepth, &cfg, 1, &numCfg) || numCfg <= 0) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EGL: eglChooseConfig failed (0x%x)", gEgl.getError());
        return false;
      }
    }

    const EGLint pbAttribs[] = {kEglWidth, w, kEglHeight, h, kEglNone};
    surf = gEgl.createPbufferSurface(dpy, cfg, pbAttribs);
    if (surf == kEglNoSurface) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EGL: eglCreatePbufferSurface failed (0x%x)", gEgl.getError());
      return false;
    }

    const EGLint ctxAttribs32[] = {kEglContextMajorVersion, 3, kEglContextMinorVersion, 2, kEglNone};
    ctx = gEgl.createContext(dpy, cfg, kEglNoContext, ctxAttribs32);
    if (ctx == kEglNoContext) {
      const EGLint ctxAttribs30[] = {kEglContextMajorVersion, 3, kEglContextMinorVersion, 0, kEglNone};
      ctx = gEgl.createContext(dpy, cfg, kEglNoContext, ctxAttribs30);
    }
    if (ctx == kEglNoContext) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EGL: eglCreateContext failed (0x%x)", gEgl.getError());
      return false;
    }

    if (!gEgl.makeCurrent(dpy, surf, surf, ctx)) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EGL: eglMakeCurrent failed (0x%x)", gEgl.getError());
      return false;
    }

    if (!gridlockLoadGles3(eglGetProcThunk)) return false;
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "Headless EGL %d.%d Pbuffer %dx%d ready", maj, min, w, h);
    return true;
  }

  void shutdown() {
    if (dpy != kEglNoDisplay) {
      gEgl.makeCurrent(dpy, kEglNoSurface, kEglNoSurface, kEglNoContext);
      if (surf != kEglNoSurface) {
        gEgl.destroySurface(dpy, surf);
        surf = kEglNoSurface;
      }
      if (ctx != kEglNoContext) {
        gEgl.destroyContext(dpy, ctx);
        ctx = kEglNoContext;
      }
      gEgl.terminate(dpy);
      dpy = kEglNoDisplay;
    }
  }
};

// ----------------------------------------------------------------------------
//  Dynamic SDL2 loader & ABI definitions (x86_64 Linux SDL 2.0 ABI)
// ----------------------------------------------------------------------------
using SDL_Window = struct SDL_Window;
using SDL_GLContext = void *;
using SDL_GameController = struct SDL_GameController;
using SDL_Joystick = struct SDL_Joystick;

static constexpr uint32_t kSdlInitVideo = 0x00000020u;
static constexpr uint32_t kSdlInitGameController = 0x00002000u;

static constexpr int kSdlWindowPosCentered = 0x2FFF0000;
static constexpr uint32_t kSdlWindowOpenGL = 0x00000002u;
static constexpr uint32_t kSdlWindowShown = 0x00000004u;
static constexpr uint32_t kSdlWindowResizable = 0x00000020u;
static constexpr uint32_t kSdlWindowAllowHighDpi = 0x00002000u;
static constexpr uint32_t kSdlWindowFullscreenDesktop = 0x00001001u;

static constexpr int kSdlGlRedSize = 0;
static constexpr int kSdlGlGreenSize = 1;
static constexpr int kSdlGlBlueSize = 2;
static constexpr int kSdlGlAlphaSize = 3;
static constexpr int kSdlGlDoubleBuffer = 5;
static constexpr int kSdlGlDepthSize = 6;
static constexpr int kSdlGlContextMajorVersion = 17;
static constexpr int kSdlGlContextMinorVersion = 18;
static constexpr int kSdlGlContextProfileMask = 21;
static constexpr int kSdlGlContextProfileEs = 0x0004;

static constexpr uint32_t kSdlQuit = 0x100u;
static constexpr uint32_t kSdlWindowEvent = 0x200u;
static constexpr uint32_t kSdlKeyDown = 0x300u;
static constexpr uint32_t kSdlKeyUp = 0x301u;
static constexpr uint32_t kSdlMouseMotion = 0x400u;
static constexpr uint32_t kSdlMouseButtonDown = 0x401u;
static constexpr uint32_t kSdlMouseButtonUp = 0x402u;
static constexpr uint32_t kSdlMouseWheel = 0x403u;
static constexpr uint32_t kSdlControllerAxisMotion = 0x650u;
static constexpr uint32_t kSdlControllerButtonDown = 0x651u;
static constexpr uint32_t kSdlControllerButtonUp = 0x652u;
static constexpr uint32_t kSdlControllerDeviceAdded = 0x653u;
static constexpr uint32_t kSdlControllerDeviceRemoved = 0x654u;

static constexpr uint8_t kSdlWindowEventSizeChanged = 6;
static constexpr uint8_t kSdlWindowEventFocusGained = 12;
static constexpr uint8_t kSdlWindowEventFocusLost = 13;
static constexpr uint8_t kSdlWindowEventClose = 14;

static constexpr uint8_t kSdlButtonLeft = 1;
static constexpr uint8_t kSdlButtonRight = 3;

enum SdlScancode {
  SC_A = 4, SC_B = 5, SC_C = 6, SC_D = 7, SC_E = 8, SC_F = 9, SC_G = 10, SC_H = 11,
  SC_I = 12, SC_J = 13, SC_K = 14, SC_L = 15, SC_M = 16, SC_N = 17, SC_O = 18, SC_P = 19,
  SC_Q = 20, SC_R = 21, SC_S = 22, SC_T = 23, SC_U = 24, SC_V = 25, SC_W = 26, SC_X = 27,
  SC_Y = 28, SC_Z = 29,
  SC_1 = 30, SC_2 = 31, SC_3 = 32, SC_4 = 33, SC_5 = 34,
  SC_RETURN = 40, SC_ESCAPE = 41, SC_TAB = 43, SC_SPACE = 44, SC_F11 = 68,
  SC_RIGHT = 79, SC_LEFT = 80, SC_DOWN = 81, SC_UP = 82, SC_KP_ENTER = 88,
  SC_LCTRL = 224, SC_LSHIFT = 225, SC_RCTRL = 228, SC_RSHIFT = 229,
};

enum SdlControllerButton {
  GC_BTN_A = 0, GC_BTN_B = 1, GC_BTN_X = 2, GC_BTN_Y = 3,
  GC_BTN_BACK = 4, GC_BTN_GUIDE = 5, GC_BTN_START = 6,
  GC_BTN_LEFTSTICK = 7, GC_BTN_RIGHTSTICK = 8,
  GC_BTN_LEFTSHOULDER = 9, GC_BTN_RIGHTSHOULDER = 10,
  GC_BTN_DPAD_UP = 11, GC_BTN_DPAD_DOWN = 12, GC_BTN_DPAD_LEFT = 13, GC_BTN_DPAD_RIGHT = 14,
};

enum SdlControllerAxis {
  GC_AXIS_LEFTX = 0, GC_AXIS_LEFTY = 1,
  GC_AXIS_RIGHTX = 2, GC_AXIS_RIGHTY = 3,
  GC_AXIS_TRIGGERLEFT = 4, GC_AXIS_TRIGGERRIGHT = 5,
};

struct SdlKeysym {
  int32_t scancode;
  int32_t sym;
  uint16_t mod;
  uint32_t unused;
};

struct SdlWindowEvent {
  uint32_t type, timestamp, windowID;
  uint8_t event, pad1, pad2, pad3;
  int32_t data1, data2;
};

struct SdlKeyboardEvent {
  uint32_t type, timestamp, windowID;
  uint8_t state, repeat, pad2, pad3;
  SdlKeysym keysym;
};

struct SdlMouseMotionEvent {
  uint32_t type, timestamp, windowID, which, state;
  int32_t x, y, xrel, yrel;
};

struct SdlMouseButtonEvent {
  uint32_t type, timestamp, windowID, which;
  uint8_t button, state, clicks, pad1;
  int32_t x, y;
};

struct SdlMouseWheelEvent {
  uint32_t type, timestamp, windowID, which;
  int32_t x, y;
  uint32_t direction;
  float preciseX, preciseY;
};

struct SdlControllerAxisEvent {
  uint32_t type, timestamp;
  int32_t which;
  uint8_t axis, pad1, pad2, pad3;
  int16_t value;
  uint16_t pad4;
};

struct SdlControllerButtonEvent {
  uint32_t type, timestamp;
  int32_t which;
  uint8_t button, state, pad1, pad2;
};

struct SdlControllerDeviceEvent {
  uint32_t type, timestamp;
  int32_t which;
};

union SdlEvent {
  uint32_t type;
  SdlWindowEvent window;
  SdlKeyboardEvent key;
  SdlMouseMotionEvent motion;
  SdlMouseButtonEvent button;
  SdlMouseWheelEvent wheel;
  SdlControllerAxisEvent caxis;
  SdlControllerButtonEvent cbutton;
  SdlControllerDeviceEvent cdevice;
  uint8_t padding[128];
};

struct SdlDisplayMode {
  uint32_t format;
  int w, h, refresh_rate;
  void *driverdata;
};

static_assert(sizeof(SdlKeysym) == 16, "SDL_Keysym size mismatch");
static_assert(offsetof(SdlKeyboardEvent, keysym) == 16, "SDL_KeyboardEvent.keysym offset mismatch");
static_assert(offsetof(SdlMouseMotionEvent, xrel) == 28, "SDL_MouseMotionEvent.xrel offset mismatch");
static_assert(offsetof(SdlMouseButtonEvent, button) == 16, "SDL_MouseButtonEvent.button offset mismatch");
static_assert(offsetof(SdlMouseWheelEvent, y) == 20, "SDL_MouseWheelEvent.y offset mismatch");
static_assert(offsetof(SdlControllerAxisEvent, value) == 16, "SDL_ControllerAxisEvent.value offset mismatch");
static_assert(offsetof(SdlControllerButtonEvent, button) == 12, "SDL_ControllerButtonEvent.button offset mismatch");

struct SdlApi {
  void *lib = nullptr;
  int (*init)(uint32_t) = nullptr;
  void (*quit)(void) = nullptr;
  const char *(*getError)(void) = nullptr;
  SDL_Window *(*createWindow)(const char *, int, int, int, int, uint32_t) = nullptr;
  void (*destroyWindow)(SDL_Window *) = nullptr;
  void (*getWindowSize)(SDL_Window *, int *, int *) = nullptr;
  void (*glGetDrawableSize)(SDL_Window *, int *, int *) = nullptr;
  int (*setWindowFullscreen)(SDL_Window *, uint32_t) = nullptr;
  uint32_t (*getWindowFlags)(SDL_Window *) = nullptr;
  int (*getWindowDisplayIndex)(SDL_Window *) = nullptr;
  int (*getCurrentDisplayMode)(int, SdlDisplayMode *) = nullptr;
  int (*glSetAttribute)(int, int) = nullptr;
  SDL_GLContext (*glCreateContext)(SDL_Window *) = nullptr;
  void (*glDeleteContext)(SDL_GLContext) = nullptr;
  int (*glMakeCurrent)(SDL_Window *, SDL_GLContext) = nullptr;
  int (*glSetSwapInterval)(int) = nullptr;
  void (*glSwapWindow)(SDL_Window *) = nullptr;
  void *(*glGetProcAddress)(const char *) = nullptr;
  int (*pollEvent)(SdlEvent *) = nullptr;
  int (*setRelativeMouseMode)(int) = nullptr;
  int (*numJoysticks)(void) = nullptr;
  int (*isGameController)(int) = nullptr;
  SDL_GameController *(*gameControllerOpen)(int) = nullptr;
  void (*gameControllerClose)(SDL_GameController *) = nullptr;
  SDL_Joystick *(*gameControllerGetJoystick)(SDL_GameController *) = nullptr;
  int32_t (*joystickInstanceID)(SDL_Joystick *) = nullptr;
  SDL_GameController *(*gameControllerFromInstanceID)(int32_t) = nullptr;
  const char *(*gameControllerName)(SDL_GameController *) = nullptr;

  bool load() {
    lib = dlopen("libSDL2-2.0.so.0", RTLD_LAZY | RTLD_LOCAL);
    if (!lib) lib = dlopen("libSDL2.so", RTLD_LAZY | RTLD_LOCAL);
    if (!lib) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "Failed to dlopen libSDL2-2.0.so.0: %s", dlerror());
      return false;
    }
    auto req = [&](auto &dst, const char *name) -> bool {
      void *p = dlsym(lib, name);
      if (!p) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "Missing SDL2 symbol: %s", name);
        return false;
      }
      dst = reinterpret_cast<std::remove_reference_t<decltype(dst)>>(p);
      return true;
    };
    return req(init, "SDL_Init") && req(quit, "SDL_Quit") && req(getError, "SDL_GetError") &&
           req(createWindow, "SDL_CreateWindow") && req(destroyWindow, "SDL_DestroyWindow") &&
           req(getWindowSize, "SDL_GetWindowSize") && req(glGetDrawableSize, "SDL_GL_GetDrawableSize") &&
           req(setWindowFullscreen, "SDL_SetWindowFullscreen") && req(getWindowFlags, "SDL_GetWindowFlags") &&
           req(getWindowDisplayIndex, "SDL_GetWindowDisplayIndex") &&
           req(getCurrentDisplayMode, "SDL_GetCurrentDisplayMode") &&
           req(glSetAttribute, "SDL_GL_SetAttribute") && req(glCreateContext, "SDL_GL_CreateContext") &&
           req(glDeleteContext, "SDL_GL_DeleteContext") && req(glMakeCurrent, "SDL_GL_MakeCurrent") &&
           req(glSetSwapInterval, "SDL_GL_SetSwapInterval") && req(glSwapWindow, "SDL_GL_SwapWindow") &&
           req(glGetProcAddress, "SDL_GL_GetProcAddress") && req(pollEvent, "SDL_PollEvent") &&
           req(setRelativeMouseMode, "SDL_SetRelativeMouseMode") && req(numJoysticks, "SDL_NumJoysticks") &&
           req(isGameController, "SDL_IsGameController") && req(gameControllerOpen, "SDL_GameControllerOpen") &&
           req(gameControllerClose, "SDL_GameControllerClose") &&
           req(gameControllerGetJoystick, "SDL_GameControllerGetJoystick") &&
           req(joystickInstanceID, "SDL_JoystickInstanceID") &&
           req(gameControllerFromInstanceID, "SDL_GameControllerFromInstanceID") &&
           req(gameControllerName, "SDL_GameControllerName");
  }
};

static SdlApi gSdl;
static void *sdlGetProcThunk(const char *name) {
  return gSdl.glGetProcAddress ? gSdl.glGetProcAddress(name) : nullptr;
}

// ----------------------------------------------------------------------------
//  Context-aware Input State (mirrors android_main.cpp)
// ----------------------------------------------------------------------------
enum {
  GP_A = 0,
  GP_B,
  GP_X,
  GP_Y,
  GP_L1,
  GP_R1,
  GP_L2,
  GP_R2,
  GP_L3,
  GP_R3,
  GP_START,
  GP_SELECT,
  GP_DUP,
  GP_DDOWN,
  GP_DLEFT,
  GP_DRIGHT,
  GP_COUNT
};

struct LinuxInput {
  bool kbDown[512] = {};
  bool gpDown[GP_COUNT] = {};
  bool prevGp[GP_COUNT] = {};
  bool prevKey[K_COUNT] = {};
  bool mouseLeft = false, mouseRight = false;
  float rawLx = 0, rawLy = 0;
  float rawRx = 0, rawRy = 0;
  float rawLt = 0, rawRt = 0;
  float accMx = 0, accMy = 0, accWheel = 0;
  float ptrX = 0.5f, ptrY = 0.5f;
  bool ptrMoved = false, ptrPress = false, ptrClick = false;
  bool anyPressed = false;
  bool usingGamepad = false;
  float repTimerY = 0, repTimerX = 0;
  int lastMenuDy = 0, lastMenuDx = 0;

  static int mapScancode(int sc) {
    switch (sc) {
      case SC_W:
      case SC_UP:
        return K_UP;
      case SC_S:
      case SC_DOWN:
        return K_DOWN;
      case SC_A:
      case SC_LEFT:
        return K_LEFT;
      case SC_D:
      case SC_RIGHT:
        return K_RIGHT;
      case SC_SPACE:
        return K_OLLIE;
      case SC_J:
        return K_KICK;
      case SC_K:
        return K_HEEL;
      case SC_L:
        return K_SHOVE;
      case SC_U:
        return K_TRE;
      case SC_I:
        return K_HARD;
      case SC_O:
        return K_IMP;
      case SC_N:
        return K_INDY;
      case SC_M:
        return K_METHOD;
      case SC_LSHIFT:
      case SC_RSHIFT:
        return K_MANUAL;
      case SC_Z:
        return K_REPLAY;
      case SC_C:
        return K_CAM;
      case SC_R:
        return K_RESET;
      case SC_B:
        return K_MUSIC;
      case SC_P:
      case SC_ESCAPE:
        return K_PAUSE;
      case SC_TAB:
        return K_HELP;
      case SC_F:
        return K_ENTER;
      case SC_G:
        return K_BOARD;
      case SC_H:
        return K_HORN;
      case SC_E:
        return K_ACT;
      case SC_Q:
        return K_Q;
      case SC_X:
        return K_X;
      case SC_V:
        return K_V;
      case SC_T:
        return K_T;
      case SC_1:
        return K_1;
      case SC_2:
        return K_2;
      case SC_3:
        return K_3;
      case SC_4:
        return K_4;
      case SC_5:
        return K_5;
      case SC_RETURN:
      case SC_KP_ENTER:
        return K_OK;
      case SC_LCTRL:
      case SC_RCTRL:
        return K_FIRE;
      default:
        return -1;
    }
  }

  static int mapControllerButton(uint8_t btn) {
    switch (btn) {
      case GC_BTN_A: return GP_A;
      case GC_BTN_B: return GP_B;
      case GC_BTN_X: return GP_X;
      case GC_BTN_Y: return GP_Y;
      case GC_BTN_LEFTSHOULDER: return GP_L1;
      case GC_BTN_RIGHTSHOULDER: return GP_R1;
      case GC_BTN_LEFTSTICK: return GP_L3;
      case GC_BTN_RIGHTSTICK: return GP_R3;
      case GC_BTN_START: return GP_START;
      case GC_BTN_BACK:
      case GC_BTN_GUIDE: return GP_SELECT;
      case GC_BTN_DPAD_UP: return GP_DUP;
      case GC_BTN_DPAD_DOWN: return GP_DDOWN;
      case GC_BTN_DPAD_LEFT: return GP_DLEFT;
      case GC_BTN_DPAD_RIGHT: return GP_DRIGHT;
      default: return -1;
    }
  }

  static void cycleWeapon(int dir, std::vector<int> &extraHits) {
    int cur = hero.weapon;
    for (int step = 1; step <= WP_N; step++) {
      int cand = (cur + dir * step + WP_N * 4) % WP_N;
      if (hero.has[cand]) {
        extraHits.push_back(K_1 + cand);
        return;
      }
    }
  }

  void clearFocusLost() {
    memset(kbDown, 0, sizeof(kbDown));
    mouseLeft = mouseRight = false;
    ptrPress = false;
    accMx = accMy = accWheel = 0.0f;
  }

  void pump(float dt) {
    float lx = 0, lyDown = 0, rx = 0, ry = 0;
    radialDeadzone(rawLx, rawLy, 0.14f, lx, lyDown);
    radialDeadzone(rawRx, rawRy, 0.14f, rx, ry);
    float ly = -lyDown;
    float lt = deadzone(rawLt, 0.08f);
    float rt = deadzone(rawRt, 0.08f);
    if (gpDown[GP_L2] && lt < 0.5f) lt = 1.0f;
    if (gpDown[GP_R2] && rt < 0.5f) rt = 1.0f;

    auto gOn = [&](int id) -> bool { return gpDown[id]; };
    auto gHit = [&](int id) -> bool { return gpDown[id] && !prevGp[id]; };

    Input &in = game.in;
    gGamepadActive = usingGamepad;
    in.gamepad = usingGamepad;
    in.lx = lx;
    in.ly = ly;
    in.rx = rx;
    in.ry = ry;
    in.lt = lt;
    in.rt = rt;
    in.mx += accMx;
    in.my += accMy;
    accMx = accMy = 0.0f;
    if (anyPressed) in.any = true;
    anyPressed = false;

    if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {
      if (accWheel != 0.0f) front.wheel += accWheel;
      accWheel = 0.0f;
      if (ptrMoved) front.point(ptrX, ptrY);
      front.press = ptrPress;
      if (ptrClick) {
        front.point(ptrX, ptrY);
        front.click = true;
      }
      ptrMoved = ptrClick = false;
    } else {
      accWheel = 0.0f;
      ptrMoved = ptrClick = false;
    }

    bool nextDown[K_COUNT] = {};
    std::vector<int> extraHits;

    // 1. Keyboard + mouse buttons
    for (int sc = 0; sc < 512; sc++) {
      if (!kbDown[sc]) continue;
      int gk = mapScancode(sc);
      if (gk >= 0) nextDown[gk] = true;
    }
    if (mouseLeft) nextDown[K_FIRE] = true;
    if (mouseRight) nextDown[K_AIM] = true;

    // 2. Context-aware Gamepad mapping (identical to android_main.cpp)
    const bool inMenu = (game.mode == Game::TITLE || game.mode == Game::PAUSE);
    const bool inReplay = (game.mode == Game::REPLAY);
    const bool onBoard = (hero.mode == PM_BOARD);
    const bool inCar = (hero.mode == PM_CAR);
    const bool onBike = (hero.mode == PM_BIKE);
    const bool inAirBoard = onBoard && (sk8.st == SK_AIR || sk8.st == SK_GRIND);
    const bool inAirBike = onBike && hero.veh >= 0 && gBikes[hero.veh].mode != BM_ROLL;

    if (inMenu) {
      const bool onMap = (front.page == Front::CHART);
      if (gOn(GP_A)) nextDown[K_OK] = true;
      if (gOn(GP_B) || gOn(GP_START)) nextDown[K_PAUSE] = true;
      if (gOn(GP_SELECT)) nextDown[onMap ? K_METHOD : K_HELP] = true;
      if (gOn(GP_R3)) nextDown[K_RESET] = true;
      if (gOn(GP_L1)) nextDown[K_Q] = true;
      if (gOn(GP_R1)) nextDown[K_ACT] = true;

      if (onMap) {
        if (gOn(GP_DUP)) nextDown[K_UP] = true;
        if (gOn(GP_DDOWN)) nextDown[K_DOWN] = true;
        if (gOn(GP_DLEFT)) nextDown[K_LEFT] = true;
        if (gOn(GP_DRIGHT)) nextDown[K_RIGHT] = true;
      } else {
        int dy = (gOn(GP_DDOWN) || ly < -0.50f) ? 1 : (gOn(GP_DUP) || ly > 0.50f) ? -1 : 0;
        int dx = (gOn(GP_DRIGHT) || lx > 0.50f) ? 1 : (gOn(GP_DLEFT) || lx < -0.50f) ? -1 : 0;
        if (dy != 0) {
          if (dy != lastMenuDy) {
            extraHits.push_back(dy > 0 ? K_DOWN : K_UP);
            repTimerY = 0.34f;
          } else {
            repTimerY -= dt;
            if (repTimerY <= 0) {
              extraHits.push_back(dy > 0 ? K_DOWN : K_UP);
              repTimerY = 0.13f;
            }
          }
        } else {
          repTimerY = 0;
        }
        if (dx != 0) {
          if (dx != lastMenuDx) {
            extraHits.push_back(dx > 0 ? K_RIGHT : K_LEFT);
            repTimerX = 0.34f;
          } else {
            repTimerX -= dt;
            if (repTimerX <= 0) {
              extraHits.push_back(dx > 0 ? K_RIGHT : K_LEFT);
              repTimerX = 0.13f;
            }
          }
        } else {
          repTimerX = 0;
        }
        lastMenuDy = dy;
        lastMenuDx = dx;
      }
    } else if (inReplay) {
      if (gOn(GP_A) || gOn(GP_B) || gOn(GP_START)) nextDown[K_PAUSE] = true;
      if (gOn(GP_X) || gOn(GP_Y) || gOn(GP_DLEFT)) nextDown[K_REPLAY] = true;
      if (gOn(GP_R1) || gOn(GP_DDOWN)) nextDown[K_CAM] = true;
    } else {
      if (gOn(GP_START)) nextDown[K_PAUSE] = true;
      if (gOn(GP_SELECT)) nextDown[K_METHOD] = true;
      if (gOn(GP_A)) nextDown[K_OLLIE] = true;

      if (!inCar) {
        if (ly > 0.38f) nextDown[K_UP] = true;
        if (ly < -0.38f) nextDown[K_DOWN] = true;
      }
      if (lx < -0.38f) nextDown[K_LEFT] = true;
      if (lx > 0.38f) nextDown[K_RIGHT] = true;

      if (gHit(GP_DLEFT)) extraHits.push_back(K_REPLAY);
      if (gHit(GP_DDOWN)) {
        if (hero.mode == PM_FOOT) cycleWeapon(-1, extraHits);
        else extraHits.push_back(K_CAM);
      }
      if (gHit(GP_DUP)) {
        if (hero.mode == PM_FOOT) cycleWeapon(+1, extraHits);
        else extraHits.push_back(K_MUSIC);
      }
      if (gHit(GP_DRIGHT)) {
        if (missions.failed >= 0) extraHits.push_back(K_T);
        else if (hero.mode == PM_FOOT) extraHits.push_back(K_CAM);
        else extraHits.push_back(K_RESET);
      }

      if (onBoard) {
        if (gOn(GP_R1) || gOn(GP_L3)) nextDown[K_MANUAL] = true;
        if (gOn(GP_R3)) nextDown[K_BOARD] = true;
        if (gOn(GP_Y)) nextDown[player.nearVeh >= 0 ? K_ENTER : K_BOARD] = true;
        if (inAirBoard) {
          if (lt > 0.35f) {
            if (gOn(GP_X)) nextDown[K_TRE] = true;
            else if (gOn(GP_B)) nextDown[K_HARD] = true;
            else nextDown[K_INDY] = true;
          } else if (rt > 0.35f) {
            if (gOn(GP_X)) nextDown[K_IMP] = true;
            else nextDown[K_METHOD] = true;
          } else {
            if (gOn(GP_X)) nextDown[K_KICK] = true;
            if (gOn(GP_B)) nextDown[K_HEEL] = true;
            if (gOn(GP_L1)) nextDown[K_SHOVE] = true;
          }
        } else {
          if (gOn(GP_L1)) nextDown[K_ACT] = true;
          if (gOn(GP_X)) nextDown[K_KICK] = true;
          if (gOn(GP_B)) nextDown[K_HEEL] = true;
        }
      } else if (inCar || onBike) {
        if (gOn(GP_Y)) nextDown[K_ENTER] = true;
        if (gOn(GP_L3)) nextDown[K_HORN] = true;
        if (gOn(GP_R3)) nextDown[K_V] = true;
        if (gOn(GP_R1)) nextDown[K_MANUAL] = true;
        if (onBike && inAirBike) {
          if (lt > 0.35f) {
            if (gOn(GP_X)) nextDown[K_TRE] = true;
            else if (gOn(GP_B)) nextDown[K_HARD] = true;
            else if (gOn(GP_L1)) nextDown[K_IMP] = true;
            else nextDown[K_INDY] = true;
          } else if (rt > 0.35f) {
            nextDown[K_METHOD] = true;
          } else {
            if (gOn(GP_X)) nextDown[K_KICK] = true;
            if (gOn(GP_B)) nextDown[K_HEEL] = true;
            if (gOn(GP_L1)) nextDown[K_SHOVE] = true;
          }
        } else {
          if (gOn(GP_B)) nextDown[K_HORN] = true;
          if (gOn(GP_X)) nextDown[K_ACT] = true;
          if (gOn(GP_L1)) nextDown[K_V] = true;
        }
      } else {
        if (gOn(GP_Y)) nextDown[K_ENTER] = true;
        if (gOn(GP_L1)) nextDown[K_BOARD] = true;
        if (gOn(GP_R1)) nextDown[K_ACT] = true;
        if (gOn(GP_B)) nextDown[K_X] = true;
        if (gOn(GP_X)) nextDown[K_KICK] = true;
        if (gOn(GP_L3)) nextDown[K_MANUAL] = true;
        if (gOn(GP_R3)) nextDown[K_V] = true;
        if (lt > 0.30f) {
          nextDown[K_AIM] = true;
          nextDown[K_Q] = true;
        }
        if (rt > 0.30f) nextDown[K_FIRE] = true;
      }
    }

    for (int k = 0; k < K_COUNT; k++) {
      if (nextDown[k] && !prevKey[k]) {
        in.hit[k] = true;
        in.any = true;
      }
      in.down[k] = nextDown[k];
      prevKey[k] = nextDown[k];
    }
    for (int k : extraHits) {
      if (k >= 0 && k < K_COUNT) {
        in.hit[k] = true;
        in.any = true;
      }
    }
    memcpy(prevGp, gpDown, sizeof(gpDown));
  }
};

// ----------------------------------------------------------------------------
//  Headless & Smoke Test Runner
// ----------------------------------------------------------------------------
static int drainGlErrors(const char *stage) {
  int count = 0;
  GLenum err;
  while ((err = glGetError()) != GL_NO_ERROR) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "GL error 0x%x after %s", err, stage);
    count++;
    if (count > 16) break;
  }
  return count;
}

static bool isVecFinite(vec3 v) {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

extern "C" {
extern const uint8_t gEmbFontSansBlack[], gEmbFontSansBlackEnd[];
extern const uint8_t gEmbFontSansBold[], gEmbFontSansBoldEnd[];
extern const uint8_t gEmbFontSerifBold[], gEmbFontSerifBoldEnd[];
extern const uint8_t gEmbFontMonoBold[], gEmbFontMonoBoldEnd[];
}

static void initLinuxFonts(const std::string &explicitDir) {
  if (!explicitDir.empty()) {
    gFontBank.initFromDir(explicitDir.c_str());
    return;
  }
  const uint8_t *ptrs[FontBank::F_SLOT_N] = {
      gEmbFontSansBlack,
      gEmbFontSansBold,
      gEmbFontSerifBold,
      gEmbFontMonoBold,
  };
  const size_t sizes[FontBank::F_SLOT_N] = {
      (size_t)(gEmbFontSansBlackEnd - gEmbFontSansBlack),
      (size_t)(gEmbFontSansBoldEnd - gEmbFontSansBold),
      (size_t)(gEmbFontSerifBoldEnd - gEmbFontSerifBold),
      (size_t)(gEmbFontMonoBoldEnd - gEmbFontMonoBold),
  };
  gFontBank.initFromMemory(ptrs, sizes);
}

static int runHeadless(const Options &opt) {
  gLinuxNoAudio = true;

  initLinuxFonts(opt.fontsDir);

  const std::string smokeSaveDir = "/tmp/gridlock-smoke-save";
  if (opt.smokeTest) {
    unlink((smokeSaveDir + "/save.txt").c_str());
    unlink((smokeSaveDir + "/save.bad.txt").c_str());
    gAndroidSaveDir = smokeSaveDir;
  } else {
    gAndroidSaveDir = defaultSaveDir();
  }

  HeadlessEgl egl;
  if (!egl.init(opt.width, opt.height)) {
    return 1;
  }

  int rc = 0;
  const int pw = opt.width;
  const int ph = opt.height;
  const float baseScale = opt.scaleOverride > 0.0f ? opt.scaleOverride : 1.0f;

  gGlesCaps.init();
  saves.open(Saves::folder());
  game.init([](float) {});
  game.warm(0, pw, ph, baseScale, [](float) {});
  game.in = Input();
  snd.start();

  if (opt.smokeTest) {
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "=== SMOKE TEST START (%dx%d scale=%.2f) ===", pw, ph, baseScale);

    // 1. Verify init/warm produced zero GL errors
    if (drainGlErrors("init+warm") != 0) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL: GL errors during init/warm");
      rc = 1;
    } else {
      __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "PASS [1/6]: init, shaders, atlas, world, warm (GL_NO_ERROR)");
    }

    // 2. Step 15 title-screen frames and verify non-black pixels
    for (int i = 0; i < 15; i++) {
      game.frame(1.0f / 60.0f, 0, pw, ph, baseScale * R.scale);
    }
    glFinish();
    double titleLuma = 0.0;
    int titleNonBlack = 0;
    sampleFramebufferLuma(pw, ph, titleLuma, titleNonBlack);
    if (titleNonBlack < (pw * ph) / 20 || titleLuma < 2.0) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL: title frame appears black (luma=%.2f nonBlack=%d/%d)",
                          titleLuma, titleNonBlack, pw * ph);
      rc = 1;
    } else {
      __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "PASS [2/6]: title rendered (luma=%.2f nonBlack=%d/%d)",
                          titleLuma, titleNonBlack, pw * ph);
    }

    // 3. Enter PLAY via K_OK, step 30 frames on foot, switch to board (K_BOARD), step 20 frames pushing & ollieing
    game.in = Input();
    game.in.hit[K_OK] = true;
    game.in.any = true;
    for (int i = 0; i < 3; i++) {
      game.frame(1.0f / 60.0f, 0, pw, ph, baseScale * R.scale);
    }
    if (game.mode != Game::PLAY) {
      game.in.hit[K_OK] = true;
      game.frame(1.0f / 60.0f, 0, pw, ph, baseScale * R.scale);
    }
    if (game.mode != Game::PLAY) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL: K_OK did not enter Game::PLAY (mode=%d)", (int)game.mode);
      rc = 1;
    }

    // Ensure on foot first if needed, record start pos, move & look
    const vec3 startPos = hero.p;
    game.in = Input();
    game.in.down[K_UP] = true;
    game.in.down[K_MANUAL] = true;
    for (int i = 0; i < 30; i++) {
      game.in.mx = (i % 6 < 3) ? 2.0f : -2.0f;
      game.frame(1.0f / 60.0f, 0, pw, ph, baseScale * R.scale);
    }
    const vec3 afterFootPos = hero.p;

    // Switch to skateboard via K_BOARD, push & ollie
    game.in = Input();
    game.in.hit[K_BOARD] = true;
    game.frame(1.0f / 60.0f, 0, pw, ph, baseScale * R.scale);
    game.in.hit[K_BOARD] = false;
    game.in.down[K_UP] = true;
    for (int i = 0; i < 20; i++) {
      if (i == 10) game.in.down[K_OLLIE] = true;
      if (i == 12) game.in.down[K_OLLIE] = false;
      game.frame(1.0f / 60.0f, 0, pw, ph, baseScale * R.scale);
    }
    const vec3 endPos = hero.p;
    const float movedDist = len(flat(endPos - startPos));
    if (!isVecFinite(startPos) || !isVecFinite(afterFootPos) || !isVecFinite(endPos) || movedDist < 0.05f) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02",
                          "FAIL: hero movement/finiteness check failed (start=%.2f,%.2f,%.2f end=%.2f,%.2f,%.2f dist=%.3f)",
                          startPos.x, startPos.y, startPos.z, endPos.x, endPos.y, endPos.z, movedDist);
      rc = 1;
    } else {
      __android_log_print(ANDROID_LOG_INFO, "Gridlock02",
                          "PASS [3/6]: PLAY + foot + board moved %.2fm (mode=%d heroMode=%d finite=1)",
                          movedDist, (int)game.mode, (int)hero.mode);
    }

    // 4. Pump 2048 offline audio frames and verify finite output
    float peak = 0.0f;
    bool audioFinite = false;
    if (!snd.audioOut.pumpOffline(2048, peak, audioFinite) || !audioFinite) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL: offline audio pump failed (finite=%d peak=%.4f)",
                          (int)audioFinite, peak);
      rc = 1;
    } else {
      __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "PASS [4/6]: offline audio 2048 frames finite (peak=%.4f)", peak);
    }

    // 5. Save & reload roundtrip to temp directory
    saves.put(true);
    if (saves.pen.joinable()) saves.pen.join();
    const std::string savePath = smokeSaveDir + "/save.txt";
    bool saveOk = fileExists(savePath);
    if (saveOk) {
      FILE *sf = fopen(savePath.c_str(), "rb");
      if (sf) {
        std::string txt;
        char buf[4096];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), sf)) > 0) txt.append(buf, n);
        fclose(sf);
        SaveData parsed;
        saveOk = Saves::parse(txt, parsed);
      } else {
        saveOk = false;
      }
    }
    if (!saveOk) {
      // Force synchronous write via quit() and re-verify
      saves.quit();
      FILE *sf = fopen(savePath.c_str(), "rb");
      if (sf) {
        std::string txt;
        char buf[4096];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), sf)) > 0) txt.append(buf, n);
        fclose(sf);
        SaveData parsed;
        saveOk = Saves::parse(txt, parsed);
      }
    }
    if (!saveOk) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL: save/load roundtrip failed at %s", savePath.c_str());
      rc = 1;
    } else {
      Saves verify;
      verify.open(smokeSaveDir);
      __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "PASS [5/6]: save/load roundtrip OK (%s)", savePath.c_str());
    }

    // 6. Optional screenshot + final GL error check
    glFinish();
    if (!opt.screenshot.empty()) {
      if (!writePpmScreenshot(opt.screenshot, pw, ph)) rc = 1;
    }
    if (drainGlErrors("smoke-end") != 0) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL: GL errors at end of smoke test");
      rc = 1;
    } else {
      __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "PASS [6/6]: final GL_NO_ERROR check");
    }

    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "=== SMOKE TEST %s ===", rc == 0 ? "PASSED" : "FAILED");
  } else {
    for (int i = 0; i < opt.frames; i++) {
      game.frame(1.0f / 60.0f, 0, pw, ph, baseScale * R.scale);
    }
    glFinish();
    if (!opt.screenshot.empty()) {
      if (!writePpmScreenshot(opt.screenshot, pw, ph)) rc = 1;
    }
    if (drainGlErrors("headless") != 0) rc = 1;
  }

  saves.quit();
  snd.stop();
  W.shut();
  egl.shutdown();
  return rc;
}

// ----------------------------------------------------------------------------
//  Headed SDL2 + GLES 3.2 Runner
// ----------------------------------------------------------------------------
static int runHeaded(const Options &opt) {
  if (opt.noAudio) gLinuxNoAudio = true;

  if (!gSdl.load()) return 1;
  if (gSdl.init(kSdlInitVideo | kSdlInitGameController) != 0) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "SDL_Init failed: %s", gSdl.getError());
    return 1;
  }

  gSdl.glSetAttribute(kSdlGlContextProfileMask, kSdlGlContextProfileEs);
  gSdl.glSetAttribute(kSdlGlContextMajorVersion, 3);
  gSdl.glSetAttribute(kSdlGlContextMinorVersion, 2);
  gSdl.glSetAttribute(kSdlGlDoubleBuffer, 1);
  gSdl.glSetAttribute(kSdlGlRedSize, 8);
  gSdl.glSetAttribute(kSdlGlGreenSize, 8);
  gSdl.glSetAttribute(kSdlGlBlueSize, 8);
  gSdl.glSetAttribute(kSdlGlAlphaSize, 8);
  gSdl.glSetAttribute(kSdlGlDepthSize, 0);

  SDL_Window *win = gSdl.createWindow(
      "GRIDLOCK '02", kSdlWindowPosCentered, kSdlWindowPosCentered,
      opt.width, opt.height, kSdlWindowOpenGL | kSdlWindowShown | kSdlWindowResizable | kSdlWindowAllowHighDpi);
  if (!win) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "SDL_CreateWindow failed: %s", gSdl.getError());
    gSdl.quit();
    return 1;
  }

  SDL_GLContext ctx = gSdl.glCreateContext(win);
  if (!ctx) {
    gSdl.glSetAttribute(kSdlGlContextMinorVersion, 0);
    ctx = gSdl.glCreateContext(win);
  }
  if (!ctx) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "SDL_GL_CreateContext failed: %s", gSdl.getError());
    gSdl.destroyWindow(win);
    gSdl.quit();
    return 1;
  }

  if (gSdl.glMakeCurrent(win, ctx) != 0) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "SDL_GL_MakeCurrent failed: %s", gSdl.getError());
    gSdl.glDeleteContext(ctx);
    gSdl.destroyWindow(win);
    gSdl.quit();
    return 1;
  }

  if (!gridlockLoadGles3(sdlGetProcThunk)) {
    gSdl.glDeleteContext(ctx);
    gSdl.destroyWindow(win);
    gSdl.quit();
    return 1;
  }

  gSdl.glSetSwapInterval(1);

  float refreshHz = 60.0f;
  SdlDisplayMode dm{};
  int di = gSdl.getWindowDisplayIndex(win);
  if (di >= 0 && gSdl.getCurrentDisplayMode(di, &dm) == 0 && dm.refresh_rate >= 24) {
    refreshHz = (float)dm.refresh_rate;
  }

  int pw = opt.width, ph = opt.height;
  gSdl.glGetDrawableSize(win, &pw, &ph);
  pw = std::max(1, pw);
  ph = std::max(1, ph);
  float baseScale = opt.scaleOverride > 0.0f ? opt.scaleOverride : std::min(1.0f, 1700.0f / pw);

  // Open any initially connected game controllers
  std::vector<SDL_GameController *> controllers;
  auto openController = [&](int devIdx) {
    if (!gSdl.isGameController(devIdx)) return;
    SDL_GameController *gc = gSdl.gameControllerOpen(devIdx);
    if (!gc) return;
    controllers.push_back(gc);
    const char *nm = gSdl.gameControllerName(gc);
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "Controller connected: %s", nm ? nm : "unknown");
  };
  const int nJoy = gSdl.numJoysticks();
  for (int i = 0; i < nJoy; i++) openController(i);

  initLinuxFonts(opt.fontsDir);
  gAndroidSaveDir = defaultSaveDir();

  auto showLoading = [&](float k) {
    gSdl.glGetDrawableSize(win, &pw, &ph);
    pw = std::max(1, pw);
    ph = std::max(1, ph);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    gSdl.glSwapWindow(win);
  };

  gGlesCaps.init();
  saves.open(Saves::folder());
  game.init([&](float k) { showLoading(k * 0.92f); });
  game.warm(0, pw, ph, baseScale, [&](float k) { showLoading(0.92f + 0.08f * k); });
  game.in = Input();
  snd.start();

  Pacer pace;
  pace.screen(refreshHz);
  R.budget = (float)std::min(13.5, 1000.0 / pace.hz * (pace.hz > 90 ? 1.62 : 0.82));

  LinuxInput inp;
  if (!controllers.empty()) inp.usingGamepad = true;

  bool running = true;
  bool focused = true;
  bool relMouse = false;
  double prevT = 0.0;
  double fpsWinT = nowSec();
  int fpsWinFrames = 0;
  double nextPresent = 0.0;
  int appliedLimit = -1;

  while (running) {
    SdlEvent ev;
    while (gSdl.pollEvent(&ev)) {
      switch (ev.type) {
        case kSdlQuit:
          running = false;
          break;
        case kSdlWindowEvent:
          if (ev.window.event == kSdlWindowEventClose) {
            running = false;
          } else if (ev.window.event == kSdlWindowEventSizeChanged) {
            gSdl.glGetDrawableSize(win, &pw, &ph);
            pw = std::max(1, pw);
            ph = std::max(1, ph);
            if (opt.scaleOverride <= 0.0f) baseScale = std::min(1.0f, 1700.0f / pw);
          } else if (ev.window.event == kSdlWindowEventFocusGained) {
            focused = true;
          } else if (ev.window.event == kSdlWindowEventFocusLost) {
            focused = false;
            inp.clearFocusLost();
          }
          break;
        case kSdlKeyDown:
        case kSdlKeyUp: {
          const bool down = (ev.type == kSdlKeyDown);
          const int sc = ev.key.keysym.scancode;
          if (down && sc == SC_F11 && !ev.key.repeat) {
            const uint32_t fl = gSdl.getWindowFlags(win);
            gSdl.setWindowFullscreen(win, (fl & kSdlWindowFullscreenDesktop) ? 0u : kSdlWindowFullscreenDesktop);
            break;
          }
          if (sc >= 0 && sc < 512) inp.kbDown[sc] = down;
          if (down) {
            inp.anyPressed = true;
            if (sc != SC_ESCAPE) inp.usingGamepad = false;
          }
          break;
        }
        case kSdlMouseMotion: {
          int ww = pw, wh = ph;
          gSdl.getWindowSize(win, &ww, &wh);
          inp.ptrX = clampf((float)ev.motion.x / std::max(1, ww), 0.0f, 1.0f);
          inp.ptrY = clampf((float)ev.motion.y / std::max(1, wh), 0.0f, 1.0f);
          inp.ptrMoved = true;
          if (relMouse) {
            inp.accMx += (float)ev.motion.xrel;
            inp.accMy += (float)ev.motion.yrel;
          }
          break;
        }
        case kSdlMouseButtonDown:
        case kSdlMouseButtonUp: {
          const bool down = (ev.type == kSdlMouseButtonDown);
          int ww = pw, wh = ph;
          gSdl.getWindowSize(win, &ww, &wh);
          inp.ptrX = clampf((float)ev.button.x / std::max(1, ww), 0.0f, 1.0f);
          inp.ptrY = clampf((float)ev.button.y / std::max(1, wh), 0.0f, 1.0f);
          inp.ptrMoved = true;
          if (ev.button.button == kSdlButtonLeft) {
            inp.mouseLeft = down;
            inp.ptrPress = down;
            if (down) {
              inp.ptrClick = true;
              inp.anyPressed = true;
            }
          } else if (ev.button.button == kSdlButtonRight) {
            inp.mouseRight = down;
            if (down) inp.anyPressed = true;
          }
          break;
        }
        case kSdlMouseWheel:
          inp.accWheel += (float)ev.wheel.y * 28.0f;
          break;
        case kSdlControllerDeviceAdded:
          openController(ev.cdevice.which);
          break;
        case kSdlControllerDeviceRemoved: {
          SDL_GameController *gc = gSdl.gameControllerFromInstanceID(ev.cdevice.which);
          if (gc) {
            auto it = std::find(controllers.begin(), controllers.end(), gc);
            if (it != controllers.end()) controllers.erase(it);
            gSdl.gameControllerClose(gc);
            __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "Controller disconnected");
          }
          break;
        }
        case kSdlControllerButtonDown:
        case kSdlControllerButtonUp: {
          const bool down = (ev.type == kSdlControllerButtonDown);
          int slot = LinuxInput::mapControllerButton(ev.cbutton.button);
          if (slot >= 0) inp.gpDown[slot] = down;
          if (down) {
            inp.usingGamepad = true;
            inp.anyPressed = true;
          }
          break;
        }
        case kSdlControllerAxisMotion: {
          const float v = (float)ev.caxis.value / 32767.0f;
          switch (ev.caxis.axis) {
            case GC_AXIS_LEFTX: inp.rawLx = v; break;
            case GC_AXIS_LEFTY: inp.rawLy = v; break;
            case GC_AXIS_RIGHTX: inp.rawRx = v; break;
            case GC_AXIS_RIGHTY: inp.rawRy = v; break;
            case GC_AXIS_TRIGGERLEFT:
              inp.rawLt = clampf(v, 0.0f, 1.0f);
              inp.gpDown[GP_L2] = (inp.rawLt > 0.35f);
              break;
            case GC_AXIS_TRIGGERRIGHT:
              inp.rawRt = clampf(v, 0.0f, 1.0f);
              inp.gpDown[GP_R2] = (inp.rawRt > 0.35f);
              break;
            default: break;
          }
          if (fabsf(v) > 0.25f) {
            inp.usingGamepad = true;
            inp.anyPressed = true;
          }
          break;
        }
        default:
          break;
      }
    }

    if (!running) break;

    const bool wantRelMouse = focused && (game.mode == Game::PLAY);
    if (wantRelMouse != relMouse) {
      relMouse = wantRelMouse;
      gSdl.setRelativeMouseMode(relMouse ? 1 : 0);
    }

    const int limHz = Front::fpsLimitHz(front.fpsLimit);
    if (limHz != appliedLimit) {
      appliedLimit = limHz;
      gSdl.glSetSwapInterval(limHz == 0 ? 0 : 1);
      R.budget = limHz == 30    ? 28.0f
                 : limHz == 40  ? 21.0f
                 : limHz == 60  ? 14.0f
                 : limHz == 90  ? 9.5f
                 : limHz == 120 ? 7.2f
                                : 13.5f;
      nextPresent = 0.0;
    }

    const double t0 = nowSec();
    if (prevT > 0.0) {
      fpsWinFrames++;
      double winElapsed = t0 - fpsWinT;
      if (winElapsed >= 0.25) {
        float instFps = (float)(fpsWinFrames / winElapsed);
        float instMs = (float)(winElapsed * 1000.0 / fpsWinFrames);
        front.fpsNow = front.fpsNow < 1.f ? instFps : lerp(front.fpsNow, instFps, .45f);
        front.frameMsNow = front.frameMsNow < .1f ? instMs : lerp(front.frameMsNow, instMs, .45f);
        fpsWinT = t0;
        fpsWinFrames = 0;
      }
    }
    const float rawDt = prevT > 0.0 ? clampf((float)(t0 - prevT), 0.0005f, 0.05f) : (1.0f / 60.0f);
    prevT = t0;
    const float dt = limHz == 0 ? rawDt : pace.step(t0);

    inp.pump(dt);
    ears.away = false;
    R.dozing = false;

    game.frame(dt, 0, pw, ph, baseScale * R.scale);

    const double t1 = nowSec();
    pace.cost(std::max((float)((t1 - t0) * 1000.0), R.gpuMs));

    if (limHz > 0) {
      const double period = 1.0 / (double)limHz;
      if (nextPresent <= 0.0 || t1 - nextPresent > period * 2.0) nextPresent = t1;
      nextPresent += period;
      const double wakeAt = nextPresent - 0.0012;
      if (wakeAt > t1) {
        glFlush();
        sleepUntil(wakeAt);
      }
    }

    const double tSwap0 = nowSec();
    gSdl.glSwapWindow(win);
    pace.shown(tSwap0, nowSec());

    if (front.quit) break;
  }

  if (relMouse) gSdl.setRelativeMouseMode(0);
  saves.quit();
  snd.stop();
  W.shut();

  for (auto *gc : controllers) gSdl.gameControllerClose(gc);
  gSdl.glDeleteContext(ctx);
  gSdl.destroyWindow(win);
  gSdl.quit();
  return 0;
}

}  // namespace linux_host

int main(int argc, char **argv) {
  linux_host::Options opt;
  if (!linux_host::parseArgs(argc, argv, opt)) return 1;
  return opt.headless ? linux_host::runHeadless(opt) : linux_host::runHeaded(opt);
}
