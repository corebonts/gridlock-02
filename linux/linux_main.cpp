// ============================================================================
//  Linux Host for GRIDLOCK '02  (zero -dev packages required!)
//  - Headed mode:   SDL2 + OpenGL ES 3.2 window, KB/mouse/gamepad + SDL2 audio
//  - Headless mode: Mesa surfaceless EGL Pbuffer + GLES 3.2, --smoke-test, .ppm
//  Included directly at the end of src/gridlock.cpp under #ifndef GAME_TEST
// ============================================================================

// tools/run_all_tests.sh puts many tests, which all include this, into one program.
#ifndef GRIDLOCK_LINUX_MAIN
#define GRIDLOCK_LINUX_MAIN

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
#include <map>
#include <string>
#include <tuple>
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
  bool verifyAllExt = false;
  bool checkReplay = false;
  bool testDestruction = false;
  bool dumpAtlasStats = false;
  bool dumpWorldJson = false;
  bool profileInit = false;
  bool noAudio = false;
  int frames = 30;
  int width = 0;
  int height = 0;
  float scaleOverride = -1.0f;
  float inspectHour = 14.5f;
  bool hasInspectPoint = false;
  vec3 inspectEye{0, 0, 0}, inspectLook{0, 0, 0};
  std::vector<vec2> probePoints;
  std::string inspectLandmark;
  std::string inspectVehicle;
  std::string inspectVignette;
  std::string inspectBatch;
  std::string verifySuite;
  vec3 auditAt{};  // --audit-at X,Z,R: keep the geometry audit to this circle (z holds R)
  std::string outDir;
  std::string screenshot;
  std::string fontsDir;
};

static bool parseVec2Arg(const char *s, vec2 &out) {
  float x = 0, z = 0;
  if (sscanf(s, "%f,%f", &x, &z) != 2) return false;
  out = {x, z};
  return true;
}

static bool parseVec3Arg(const char *s, vec3 &out) {
  float x = 0, y = 0, z = 0;
  if (sscanf(s, "%f,%f,%f", &x, &y, &z) != 3) return false;
  out = {x, y, z};
  return true;
}

static std::string trimCopy(const std::string &s) {
  size_t a = 0, b = s.size();
  while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
  while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) b--;
  return s.substr(a, b - a);
}

static bool validateVerifySuite(const std::string &csv) {
  static const char *const kValid[] = {"landmarks", "vehicles", "casino", "airfields", "launcher", "south", "tunnel", "geometry", "all"};
  if (csv.empty()) return false;
  size_t pos = 0;
  bool sawAny = false;
  while (pos <= csv.size()) {
    size_t comma = csv.find(',', pos);
    std::string tok = trimCopy((comma == std::string::npos) ? csv.substr(pos) : csv.substr(pos, comma - pos));
    if (!tok.empty()) {
      sawAny = true;
      bool ok = false;
      for (const char *v : kValid) {
        if (tok == v) {
          ok = true;
          break;
        }
      }
      if (!ok) {
        fprintf(stderr, "Unknown --verify-suite entry: '%s' (valid: landmarks,vehicles,casino,airfields,launcher,south,tunnel,geometry,all)\n", tok.c_str());
        return false;
      }
    }
    if (comma == std::string::npos) break;
    pos = comma + 1;
  }
  if (!sawAny) {
    fprintf(stderr, "--verify-suite requires at least one suite name\n");
    return false;
  }
  return true;
}

static bool suiteEnabled(const std::string &csv, const char *name) {
  if (csv.empty() || csv == "all") return true;
  size_t pos = 0;
  while (pos <= csv.size()) {
    size_t comma = csv.find(',', pos);
    std::string tok = trimCopy((comma == std::string::npos) ? csv.substr(pos) : csv.substr(pos, comma - pos));
    if (tok == "all" || tok == name) return true;
    if (comma == std::string::npos) break;
    pos = comma + 1;
  }
  return false;
}

static std::string jsonEscape(const char *s) {
  std::string out;
  if (!s) return out;
  for (const unsigned char *p = (const unsigned char *)s; *p; ++p) {
    switch (*p) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\b': out += "\\b"; break;
      case '\f': out += "\\f"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (*p < 0x20) {
          char buf[8];
          snprintf(buf, sizeof(buf), "\\u%04x", *p);
          out += buf;
        } else {
          out += (char)*p;
        }
        break;
    }
  }
  return out;
}

static double finiteOr(double v, double fallback = 0.0) {
  return std::isfinite(v) ? v : fallback;
}

static const char *specialBlockName(int s) {
  switch (s) {
    case BK_CITY: return "city";
    case BK_SKATE: return "skate";
    case BK_TIMES: return "times";
    case BK_EMPIRE: return "empire";
    case BK_HERALD: return "herald";
    case BK_GARDEN: return "garden";
    case BK_POST: return "post";
    case BK_BRYANT: return "bryant";
    case BK_ROCK: return "rock";
    case BK_MOMA: return "moma";
    case BK_PATRICK: return "patrick";
    case BK_CENTRAL: return "central";
    case BK_CHRYSLER: return "chrysler";
    case BK_CITICORP: return "citicorp";
    case BK_PLAZA: return "plaza";
    case BK_CARNEGIE: return "carnegie";
    case BK_PORTAUTH: return "portauth";
    case BK_JAVITS: return "javits";
    case BK_LEVER: return "lever";
    case BK_CIRCLE: return "circle";
    case BK_PARK: return "park";
    case BK_HELMSLEY: return "helmsley";
    default:
      if (const ExtLandmarkDesc *d = extLandmarkBySpecial(s)) return d->slug;
      return "unknown";
  }
}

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
    } else if (strcmp(a, "--verify-all-ext") == 0) {
      opt.verifyAllExt = true;
    } else if (strcmp(a, "--verify-suite") == 0) {
      const char *v = needVal(a);
      if (!v) return false;
      if (!validateVerifySuite(v)) return false;
      opt.verifySuite = v;
      opt.verifyAllExt = true;
      opt.headless = true;
      opt.noAudio = true;
    } else if (strcmp(a, "--audit-at") == 0) {
      const char *v = needVal(a);
      if (!v || !parseVec3Arg(v, opt.auditAt)) return false;
    } else if (strcmp(a, "--check-replay") == 0) {
      opt.checkReplay = true;
      opt.headless = true;
      opt.noAudio = true;
    } else if (strcmp(a, "--test-destruction") == 0) {
      opt.testDestruction = true;
      opt.headless = true;
      opt.noAudio = true;
    } else if (strcmp(a, "--dump-atlas-stats") == 0) {
      opt.dumpAtlasStats = true;
      opt.headless = true;
      opt.noAudio = true;
    } else if (strcmp(a, "--dump-world-json") == 0) {
      opt.dumpWorldJson = true;
      opt.headless = true;
      opt.noAudio = true;
    } else if (strcmp(a, "--inspect-batch") == 0) {
      const char *v = needVal(a);
      if (!v) return false;
      opt.inspectBatch = v;
      opt.headless = true;
      opt.noAudio = true;
    } else if (strcmp(a, "--probe-point") == 0) {
      const char *v = needVal(a);
      vec2 pt{};
      if (!v || !parseVec2Arg(v, pt)) return false;
      opt.probePoints.push_back(pt);
      opt.headless = true;
      opt.noAudio = true;
    } else if (strcmp(a, "--profile-init") == 0) {
      opt.profileInit = true;
    } else if (strcmp(a, "--inspect-landmark") == 0) {
      const char *v = needVal(a);
      if (!v) return false;
      opt.inspectLandmark = v;
      opt.headless = true;
      opt.noAudio = true;
    } else if (strcmp(a, "--inspect-vehicle") == 0) {
      const char *v = needVal(a);
      if (!v) return false;
      opt.inspectVehicle = v;
      opt.headless = true;
      opt.noAudio = true;
    } else if (strcmp(a, "--inspect-vignette") == 0) {
      const char *v = needVal(a);
      if (!v) return false;
      opt.inspectVignette = v;
      opt.headless = true;
      opt.noAudio = true;
    } else if (strcmp(a, "--inspect-point") == 0) {
      const char *v = needVal(a);
      if (!v || !parseVec3Arg(v, opt.inspectEye)) return false;
      opt.hasInspectPoint = true;
      opt.headless = true;
      opt.noAudio = true;
    } else if (strcmp(a, "--look") == 0) {
      const char *v = needVal(a);
      if (!v || !parseVec3Arg(v, opt.inspectLook)) return false;
    } else if (strcmp(a, "--hour") == 0) {
      const char *v = needVal(a);
      if (!v) return false;
      opt.inspectHour = clampf((float)atof(v), 0.0f, 23.99f);
    } else if (strcmp(a, "--out-dir") == 0) {
      const char *v = needVal(a);
      if (!v) return false;
      opt.outDir = v;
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
          "  --verify-all-ext    Audit all registered extension landmarks, vehicles, vignettes\n"
          "  --verify-suite CSV  Run a subset of --verify-all-ext suites:\n"
          "                      landmarks,vehicles,casino,airfields,launcher,south,tunnel,all\n"
          "  --audit-at X,Z,R    Keep the geometry suite to a circle (build with --audit)\n"
          "  --check-replay      Verify replay camera/playback in headless mode\n"
          "  --test-destruction  Run destruction verification suite & render shots to --out-dir\n"
          "  --inspect-landmark SLUG  Audit & render 3 angles of an extension landmark to --out-dir\n"
          "  --inspect-vehicle SLUG   Audit, physics-test & render 4 angles of a vehicle to --out-dir\n"
          "  --inspect-vignette SLUG  Render 3 angles of a registered vignette to --out-dir\n"
          "  --inspect-batch PATH     Render pipe-delimited manifest shots in one session to --out-dir\n"
          "                           (name|ex,ey,ez|lx,ly,lz|hour|fov|rain|fog|hero)\n"
          "  --inspect-point X,Y,Z    Render headless shot from eye X,Y,Z (use with --look & --screenshot)\n"
          "  --probe-point X,Z   Query world/tile/solid JSON at X,Z (repeatable)\n"
          "  --dump-world-json   Dump road grid, shorelines, special blocks & ext slugs as JSON\n"
          "  --look X,Y,Z        Camera look-at target for --inspect-point\n"
          "  --hour H            Time of day (0..24) for --inspect-point\n"
          "  --out-dir DIR       Output directory for --inspect-* shots\n"
          "  --dump-atlas-stats  Print procedural texture atlas page usage\n"
          "  --profile-init      Print initialization timing breakdown\n"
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
  SC_1 = 30, SC_2 = 31, SC_3 = 32, SC_4 = 33, SC_5 = 34, SC_6 = 35,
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
  int (*setHint)(const char *, const char *) = nullptr;
  void (*stopTextInput)(void) = nullptr;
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
           req(setRelativeMouseMode, "SDL_SetRelativeMouseMode") &&
           req(setHint, "SDL_SetHint") && req(stopTextInput, "SDL_StopTextInput") &&
           req(numJoysticks, "SDL_NumJoysticks") &&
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
  bool kbPulse[512] = {};
  bool gpDown[GP_COUNT] = {};
  bool freeAim = false;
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
      case SC_6:
        return K_6;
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
    memset(kbPulse, 0, sizeof(kbPulse));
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

    if (game.mode == Game::TITLE || game.mode == Game::PAUSE || places.tuneOpen) {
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
      if (!kbDown[sc] && !kbPulse[sc]) continue;
      int gk = mapScancode(sc);
      if (hero.mode == PM_CAR && hero.veh >= 0 && cars.v[hero.veh].s().cls == VC_AIRCRAFT && game.mode != Game::PAUSE) {
        if (sc == SC_UP) gk = K_DIVE_AIR;
        if (sc == SC_DOWN) gk = K_CLIMB_AIR;
      }
      if (gk >= 0) {
        if (kbDown[sc]) nextDown[gk] = true;
        if (kbPulse[sc]) extraHits.push_back(gk);
      }
      kbPulse[sc] = false;
    }
    if (mouseLeft) nextDown[K_FIRE] = true;
    if (mouseRight) nextDown[K_AIM] = true;

    // 2. Context-aware Gamepad mapping (identical to android_main.cpp)
    const bool inMenu = (game.mode == Game::TITLE || game.mode == Game::PAUSE || places.tuneOpen);
    const bool inReplay = (game.mode == Game::REPLAY);
    const bool onBoard = (hero.mode == PM_BOARD);
    const bool inCar = (hero.mode == PM_CAR);
    const bool onBike = (hero.mode == PM_BIKE);
    const bool inAirBoard = onBoard && (sk8.st == SK_AIR || sk8.st == SK_GRIND);
    const bool inAirBike = onBike && hero.veh >= 0 && gBikes[hero.veh].mode != BM_ROLL;

    if (lt <= .30f || hero.mode != PM_FOOT || inMenu || inReplay) freeAim = false;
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
        if (gOn(GP_X)) nextDown[K_ENTER] = true;
        if (gOn(GP_Y)) nextDown[K_T] = true;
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
      if (gOn(GP_X) || gOn(GP_DLEFT)) nextDown[K_REPLAY] = true;
      if (gOn(GP_R1) || gOn(GP_DDOWN)) nextDown[K_CAM] = true;
      if (gOn(GP_L1)) nextDown[K_LEFT] = true;
      if (gOn(GP_DRIGHT)) nextDown[K_RIGHT] = true;
      if (gOn(GP_Y)) nextDown[K_RESET] = true;
      if (lt > 0.35f) nextDown[K_MANUAL] = true;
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
        if (missions.canRetry()) extraHits.push_back(K_T);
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
            if (gOn(GP_L1) && (gHit(GP_L1) || prevKey[K_SHOVE])) nextDown[K_SHOVE] = true;
          }
        } else {
          if (gOn(GP_L1) && (gHit(GP_L1) || prevKey[K_ACT])) nextDown[K_ACT] = true;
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
        if (lt > 0.30f) {
          if (gHit(GP_R3)) freeAim = !freeAim;
          nextDown[K_AIM] = true;
          if (!freeAim) nextDown[K_Q] = true;
        } else if (gOn(GP_R3)) nextDown[K_V] = true;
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

static void ensureDir(const std::string &dir) {
  if (dir.empty()) return;
  std::string cur;
  for (size_t i = 0; i < dir.size(); i++) {
    cur += dir[i];
    if (dir[i] == '/' && cur.size() > 1) mkdir(cur.c_str(), 0755);
  }
  mkdir(dir.c_str(), 0755);
}

static int auditDestruction(const std::string &outDir, int pw, int ph, float scale) {
  int rc = 0;
  ensureDir(outDir);
  __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "=== DESTRUCTION VERIFICATION START (%dx%d) ===", pw, ph);

  auto renderShot = [&](const std::string &name, vec3 eye, vec3 at, float hour) {
    gEnv.hour = hour;
    gEnv.rain = gEnv.wet = gEnv.fog = 0.0f;
    View v;
    v.eye = eye;
    v.at = at;
    v.fov = 0.92f;
    R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
    R.insts.clear();
    R.lights.clear();
    vec3 fwd = norm(v.at - v.eye);
    gDestruct.updateOffscreen(v.eye, fwd);
    gDestruct.syncRenderer();
    W.draw(v.eye, fwd);
    gDestruct.draw(v);
    lanternLights(v.eye);
    static Mesh m;
    m.clear();
    MB b(&m);
    Kit::westLive(b, v.eye);
    cars.draw(game.cur, v);
    traffic.drawSignals(b, v.eye);
    harbor.draw(b, v);
    R.dyn.upload(m, true);
    fx.emitQuads(v);
    R.render(v, at, 0, pw, ph);
    glFinish();
    writePpmScreenshot(outDir + "/" + name, pw, ph);
  };

  // Focus on 6th Ave & 46th St (dense Midtown curtain-wall & office towers + storefronts)
  const vec3 midCenter{avX(A6), 2.f, stZ(46)};
  gDestruct.clear();
  W.stream(midCenter, {0, 0, 0}, true);

  // Locate a building wall east of 6th Ave for ground & upper-floor strikes
  vec3 wallGround{}, wallHigh{};
  int solGround = -1, solHigh = -1;
  float bestG = 80.f, bestH = 80.f;
  for (float dz = -35.f; dz <= 35.f; dz += 5.f) {
    vec3 oG{avX(A6), 2.2f, stZ(46) + dz};
    int sG = -1;
    float dG = W.ray(oG, {1, 0, 0}, 60.f, true, &sG);
    if (dG < bestG && sG >= 0 && (W.sol[sG].bldFlags & 1)) {
      bestG = dG;
      solGround = sG;
      wallGround = oG + vec3{dG, 0, 0};
    }
    vec3 oH{avX(A6), 36.f, stZ(46) + dz};
    int sH = -1;
    float dH = W.ray(oH, {1, 0, 0}, 60.f, true, &sH);
    if (dH < bestH && sH >= 0 && (W.sol[sH].bldFlags & 1)) {
      bestH = dH;
      solHigh = sH;
      wallHigh = oH + vec3{dH, 0, 0};
    }
  }
  if (solGround < 0 || solHigh < 0) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL: could not locate Midtown building solids (solG=%d solH=%d)", solGround, solHigh);
    return 1;
  }
  __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "Found Midtown targets: ground=(%.1f,%.1f,%.1f col=0x%x) high=(%.1f,%.1f,%.1f col=0x%x curtain=%d)",
                      wallGround.x, wallGround.y, wallGround.z, W.sol[solGround].wallCol,
                      wallHigh.x, wallHigh.y, wallHigh.z, W.sol[solHigh].wallCol, (W.sol[solHigh].bldFlags >> 1) & 1);

  auto awaitGeometry = [&] {
    gDestruct.publish();
    for (int i = 0; i < 8000; ++i) {
      gDestruct.pollRebuilds();
      gDestruct.publish();
      bool done = gDestruct.dirtyTiles.empty();
      for (auto &t : W.tile)
        if (t->requested != t->applied) done = false;
      if (done) return;
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL: fracture rebuild timed out");
    rc = 1;
  };
  auto simulate = [&](int steps) {
    for (int i = 0; i < steps; i++) {
      gTime += DT;
      gDestruct.step(DT);
      fx.step(game.cur, DT);
    }
    awaitGeometry();
  };
  auto check = [&](bool pass, const char *label) {
    __android_log_print(pass ? ANDROID_LOG_INFO : ANDROID_LOG_ERROR, "Gridlock02", "%s: %s", pass ? "PASS" : "FAIL", label);
    if (!pass) rc = 1;
  };
  auto report = [&] {
    for (auto &s : gDestruct.structures)
      __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "tile=%d key=%d cells=%d/%zu cuts=%zu solids=%d from %.1f %.1f %.1f to %.1f %.1f %.1f", s.tile, s.key,
                          s.remaining, s.bays.size(), s.cuts.size(), W.tile[s.tile]->nsol, s.lo.x, s.lo.y, s.lo.z, s.hi.x, s.hi.y, s.hi.z);
  };
  // 1. Before shot (clean street & towers)
  renderShot("01_before.ppm", wallGround + vec3{-24.f, 7.f, 22.f}, wallGround + vec3{0, 12.f, 0}, 15.8f);

  // 2. Street-level storefront gunfire + heavy car wall slam + street blast
  for (int i = 0; i < 6; i++) {
    gDestruct.onBullet(wallGround + vec3{0, 0.2f * (i % 3), (i - 2.5f) * 1.1f}, {1, 0, 0}, solGround, 0.35f, DR_PLAYER);
  }
  gDestruct.onVehicleWallHit(wallGround + vec3{0, 0, -4.5f}, {-1, 0, 0}, 18.f, 1800.f, DR_PLAYER);
  gDestruct.onRocketHit(wallGround + vec3{0, 1.5f, 3.5f}, {-1, 0, 0}, solGround, 1.45f, false);
  blasts.detonate(wallGround + vec3{-0.5f, 1.5f, 3.5f}, 1.45f, -1, DR_PLAYER, false);

  awaitGeometry();
  for (int i = 0; i < 180; i++) {
    gTime += DT;
    blasts.step(DT);
    gDestruct.step(DT);
    fx.step(game.cur, DT);
  }
  awaitGeometry();
  report();
  check(!gDestruct.pieces.empty() && !gDestruct.mayhemBuildings, "local breach without a building-wide failure");
  renderShot("02_street_blast.ppm", {avX(A6) - 4.f, 3.6f, wallGround.z + 15.f}, wallGround + vec3{0, 2.6f, 1.f}, 15.8f);

  // 3. Fighter jet (Viper) sustained skyscraper rocket barrage.
  const vec3 jetPos{avX(A6) - 2.f, wallHigh.y + 12.f, wallHigh.z + 28.f};
  int jetId = cars.spawn(VK_VIPER, jetPos, -0.78f, VM_SIM);
  if (jetId >= 0) {
    Vehicle &jet = cars.v[jetId];
    jet.airborne = true;
    jet.q = qmul(qaxis({0, 1, 0}, 0.78f), qmul(qaxis({0, 0, 1}, -0.10f), qaxis({1, 0, 0}, 0.42f)));
    cars.write(game.cur);
  }
  // Aim at the actual surfaces after every tile swap. The middle shot
  // goes directly through the ray that we test after the salvo.
  for (int k = -2; k <= 2; k++) {
    vec3 origin{avX(A6), wallHigh.y + k * 5.f, wallHigh.z + k * 3.f};
    int id = -1;
    float d = W.ray(origin, {1, 0, 0}, 60, true, &id);
    if (id < 0) continue;
    vec3 hitP = origin + vec3{d, 0, 0};
    gDestruct.onRocketHit(hitP, {-1, 0, 0}, id, 1.65f, true);
    fx.explode(hitP + vec3{-.8f, 0, 0}, 1.55f);
  }
  awaitGeometry();
  // Also find and burst a nearby rooftop water tower if present
  int burstTowers = 0;
  for (auto &t : W.tile) {
    if (t->state != Tile::LIVE) continue;
    for (int j = t->prop0; j < t->prop0 + t->nprop; j++) {
      if (!W.props[j].broken && W.props[j].kind == PR_WATER_TOWER && len(flat(W.props[j].p - wallHigh)) < 110.f) {
        topple(j, W.props[j].p + vec3{0, 4.f, 0}, {-1, 0, 0}, 20.f, {10.f, 5.f, 0}, DR_PLAYER);
        burstTowers++;
        if (burstTowers >= 2) break;
      }
    }
    if (burstTowers >= 2) break;
  }
  // Record physical pieces before and after the first impacts.
  bool sawActiveActor = false;
  for (int i = 0; i < 210; i++) {
    gTime += DT;
    blasts.step(DT);
    gDestruct.step(DT);
    fx.step(game.cur, DT);
    for (const auto &ac : gDestruct.pieces)
      if (ac.active) sawActiveActor = true;
    if (i == 45) awaitGeometry();
  }
  // Capture dramatic mid-collapse shot behind the banking Viper jet!
  renderShot("03_jet_collapse_mid.ppm", {avX(A6) - 6.f, wallHigh.y + 18.f, wallHigh.z + 64.f}, wallHigh + vec3{0, -4.f, 0}, 16.4f);

  // 4. Hit a different floor of the damaged tower while work is pending.
  int baseSol = -1;
  float baseD = W.ray({avX(A6), 4.f, wallHigh.z}, {1, 0, 0}, 60.f, true, &baseSol);
  if (baseSol >= 0 && baseD < 60.f) {
    vec3 bp{avX(A6) + baseD, 4.f, wallHigh.z};
    for (int k = 0; k < 3; k++) gDestruct.onRocketHit(bp + vec3{0, k * 2.f, 0}, {-1, 0, 0}, baseSol, 1.8f, true);
  }
  for (int i = 0; i < 660; i++) {
    gTime += DT;
    blasts.step(DT);
    gDestruct.step(DT);
    fx.step(game.cur, DT);
    if (i == 45) awaitGeometry();
  }
  if (jetId >= 0) {
    cars.remove(jetId);
    jetId = -1;
    cars.write(game.cur);
  }
  awaitGeometry();
  report();
  renderShot("04_partial_aftermath.ppm", {avX(A6) - 8.f, 15.f, wallHigh.z + 36.f}, {wallHigh.x + 12.f, 4.5f, wallHigh.z}, 16.4f);

  // 4b. Tier 4 verification: throwable sticky demolition satchel charges + remote detonation + ruptured NYC gas/steam mains + mayhem tally!
  const vec3 satchelOrigin = {avX(A6) + 2.f, CURB + 2.0f, wallGround.z - 12.f};
  gDestruct.throwCharge(satchelOrigin, {13.5f, 4.2f, 0.f});
  gDestruct.throwCharge(satchelOrigin + vec3{0, 0.2f, 2.2f}, {13.5f, 3.6f, 0.f});
  gDestruct.addMainJet({avX(A6) + 2.5f, CURB, wallHigh.z + 6.f}, true);
  gDestruct.addMainJet({avX(A6) - 3.0f, CURB, wallHigh.z + 12.f}, false);
  for (int i = 0; i < 95; i++) {
    gTime += DT;
    gDestruct.step(DT);
    fx.step(game.cur, DT);
  }
  const int armedBeforeDet = gDestruct.armedChargeCount();
  renderShot("05_tier4_satchel_gasmain.ppm", {avX(A6) - 9.f, 4.2f, wallHigh.z + 24.f}, {avX(A6) + 6.f, 2.8f, wallHigh.z + 5.f}, 19.2f);
  const bool detStarted = gDestruct.detonateCharges();
  int chargeDetsFired = 0;
  for (int i = 0; i < 80; i++) {
    gTime += DT;
    blasts.step(DT);
    gDestruct.step(DT);
    for (const auto &det : gDestruct.pendingDets) {
      gDestruct.onRocketHit(det.p, det.n, det.hitSol, 1.85f, true);
      blasts.detonate(det.p, 1.75f, -1, DR_PLAYER, false);
      chargeDetsFired++;
    }
    gDestruct.pendingDets.clear();
    fx.step(game.cur, DT);
  }

  // Verify the collapsed building's upper airspace is now OPEN (ray through wallHigh passes past old wall!)
  int postHitSol = -1;
  float postAirRay = W.ray({avX(A6), wallHigh.y, wallHigh.z}, {1, 0, 0}, bestH + 8.f, true, &postHitSol);
  const bool airspaceOpened = (postAirRay > bestH + 2.f);

  // Assert active damage persisted + finite physics
  int activeBlasts = 0, activeRubble = 0, activeMounds = 0, activeVents = 0, damagedLots = 0, pinnedCount = 0, activeMains = 0;
  for (auto &b : gDestruct.blasts) if (b.on) activeBlasts++;
  for (auto &o : gDestruct.rubble) {
    if (o.on) {
      activeRubble++;
      if (!isVecFinite(o.c) || !isVecFinite(o.v)) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL: non-finite rubble position/velocity");
        rc = 1;
      }
    }
  }
  for (auto &m : gDestruct.mounds) if (m.on) activeMounds++;
  for (auto &v : gDestruct.vents) if (v.on) activeVents++;
  for (auto &lt : gDestruct.structures)
    if (!lt.cuts.empty()) damagedLots++;
  for (auto &mj : gDestruct.mains) if (mj.on) activeMains++;
  for (auto &t : W.tile) if (t->pinned) pinnedCount++;
  __android_log_print(ANDROID_LOG_INFO, "Gridlock02",
                      "Post-collapse state: sawActor=%d damagedLots=%d airspaceOpened=%d (ray=%.1f vs %.1f) blasts=%d rubble=%d mounds=%d vents=%d mains=%d "
                      "armed=%d detFired=%d mayhem=$%ld (%d bldgs) waterTowersBurst=%d pinnedTiles=%d",
                      (int)sawActiveActor, damagedLots, (int)airspaceOpened, postAirRay, bestH, activeBlasts, activeRubble, activeMounds, activeVents,
                      activeMains, armedBeforeDet, chargeDetsFired, gDestruct.mayhemCash, gDestruct.mayhemBuildings, burstTowers, pinnedCount);
  if (!sawActiveActor || damagedLots == 0 || !airspaceOpened || activeBlasts == 0 || activeVents == 0 || pinnedCount == 0 || armedBeforeDet < 2 ||
      !detStarted || chargeDetsFired < 2 || activeMains < 2 || gDestruct.mayhemCash <= 0) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL: expected falling structure, satchels, gas/steam mains, mayhem tally, & pinned tiles");
    rc = 1;
  }

  // 5. Verify seamless offscreen eviction & skyline restore: move 520m away facing strictly away + advance 52s
  gTime += 52.f;
  const vec3 awayCam = wallHigh + vec3{-520.f, 30.f, 0.f};
  gDestruct.updateOffscreen(awayCam, {-1, 0, 0});
  awaitGeometry();
  gDestruct.syncRenderer();
  int postBlasts = 0, postMounds = 0, postLots = 0, postPinned = 0;
  for (auto &b : gDestruct.blasts) if (b.on) postBlasts++;
  for (auto &m : gDestruct.mounds) if (m.on) postMounds++;
  postLots = gDestruct.structures.size();
  for (auto &t : W.tile) if (t->pinned) postPinned++;
  __android_log_print(ANDROID_LOG_INFO, "Gridlock02",
                      "Post offscreen reset (>420m behind cam, +52s): blasts=%d mounds=%d lots=%d pinnedTiles=%d R.nBlasts=%d",
                      postBlasts, postMounds, postLots, postPinned, R.nBlasts);
  if (postBlasts != 0 || postMounds != 0 || postLots != 0 || postPinned != 0 || R.nBlasts != 0) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL: offscreen reset did not cleanly evict all destruction & collapse state");
    rc = 1;
  }
  if (jetId >= 0) cars.remove(jetId);
  // Find a tank on a raised stair bulkhead, then take out one storey
  // below it. No blast touches the tank or its roof directly.
  gDestruct.clear();
  awaitGeometry();
  auto testRoof = [&] {
    for (auto &t : W.tile) {
      if (t->state != Tile::LIVE || t->kind != TK_BLOCK || gMap.block[t->a].special != BK_CITY) continue;
      for (int j = t->prop0; j < t->prop0 + t->nprop; ++j) {
        const Prop tank = W.props[j];
        if (tank.kind != PR_WATER_TOWER || tank.broken || tank.p.y < 48) continue;
        vec3 p = tank.p;
        int roof = W.ground(p.x, p.z, p.y + .05f).id;
        if (roof < 0 || W.sol[roof].y0 < p.y - 8 || W.sol[roof].yb < p.y - .05f) continue;
        const Solid support = W.sol[roof];
        check(support.lotIdx >= 0 && support.structure == support.lotIdx, "tank bulkhead shares building supports");
        auto &model = gDestruct.structures.emplace_back();
        model.init(*t, support, W.sol);
        int stride = model.nx * model.nz;
        int floor = std::max(0, model.ny - 7);
        vec3 eye = p + vec3{20, 10, 23};
        renderShot("09_tank_before.ppm", eye, p, 15);
        for (int i = floor * stride; i < (floor + 1) * stride; ++i)
          if (model.bays[i].present) model.detach(i, {}, gDestruct.serial);
        model.nextSolve = 0;
        gDestruct.dirty(t->id);
        gDestruct.stress();
        check(std::none_of(model.bays.begin() + floor * stride, model.bays.end(), [](const auto &b) { return b.present; }),
              "unsupported upper storeys detach together");
        awaitGeometry();
        check(W.ground(p.x, p.z, p.y + 8).y < p.y - 8, "tank and roof collision removed together");
        Kit far;
        World::buildFar(*t, far, &t->damage);
        bool floating = false;
        for (auto idx : far.mesh.i) {
          vec3 d = far.mesh.v[idx].p - p;
          if (d.y > 2 && len(flat(d)) < 2.5f) floating = true;
        }
        check(!floating, "distant tank removed with roof");
        std::vector<Fracture::Skin> skins;
        std::unique_ptr<Kit> rebuilt(W.assemble(*t, &t->damage, 0, &skins));
        size_t expected = 0, drawn = 0;
        for (auto &skin : skins) expected += skin.propKind < 0 ? skin.mesh.i.size() : W.proto[skin.propKind].mesh.i.size();
        int rigid = 0, groups = 0, tankId = -1;
        for (auto &a : gDestruct.pieces) {
          rigid += a.active;
          groups += a.falling;
          drawn += a.mesh.n;
          if (a.mesh.n == W.propMesh[tank.kind].n && len(a.p - p - vec3{0, 3.95f, 0}) < .25f) tankId = a.id;
        }
        check(rigid <= gDestruct.bodyLimit() && groups > 0 && drawn == expected, "large collapse preserves all detached triangles within body budget");
        simulate(120);
        bool fell = false;
        for (auto &a : gDestruct.pieces)
          if (a.id == tankId && a.mesh.n == W.propMesh[tank.kind].n && a.p.y < p.y + 2) fell = true;
        check(fell, "intact tank falls with its supports");
        renderShot("10_tank_falling.ppm", eye, p, 15);
        return;
      }
    }
    check(false, "found Midtown rooftop tank");
  };
  testRoof();
  // The Hudson Bridge uses a sloped deck and two different rail networks.
  gDestruct.clear();
  const float bx = (BR_TOWER_E + BR_TOWER_W) * .5f;
  vec3 bridge{bx, bridgeY(bx) + .18f, BR_Z + 11.5f};
  W.stream(bridge, {}, true);
  for (float off : {0.f, 10.f, -10.f}) gDestruct.strike(bridge + vec3{off, 0, 0}, {0, 1, 0}, 1.6f);
  awaitGeometry();
  simulate(300);
  check(W.ground(bx, bridge.z, bridge.y + 1).y < bridge.y - 1, "bridge outer walkway removed");
  for (float side : {-1.f, 1.f}) {
    bool clear = true;
    for (float x = BR_X0 - 4; x > BR_X2 + 4; x -= 2) {
      if (fmodf(BR_X0 - x, 100) == 4) W.stream({x, bridgeY(x), BR_Z}, {}, true);
      vec3 p{x, bridgeY(x) + .1f, BR_Z + side * 5.2f}, n{};
      if (fabsf(W.ground(x, p.z, p.y + .5f).y - bridgeY(x)) > .2f || W.collide(p, .95f, .25f, 1.55f, n)) clear = false;
    }
    check(clear, side > 0 ? "westbound vehicle clearance" : "eastbound vehicle clearance");
  }
  W.stream(bridge, {}, true);
  renderShot("06_bridge.ppm", bridge + vec3{-30, 11, 26}, bridge, 14.f);
  for (float dir : {-1.f, 1.f}) {
    float x = bx - 42 * dir;
    int id = cars.spawn(VK_CAB, {x, bridgeY(x) + .1f, BR_Z + dir * 5.2f}, dir > 0 ? 0 : PI, VM_SIM);
    check(id >= 0, "test cab available");
    if (id < 0) continue;
    auto &car = cars.v[id];
    car.driver = DR_PLAYER;
    car.v = {dir * 16, 0, 0};
    for (int tick = 0; tick < 720 && (car.p.x - bx) * dir < 35; tick++) {
      car.in.thr = .25f;
      cars.step(DT);
    }
    check((car.p.x - bx) * dir >= 35 && fabsf(car.p.y - bridgeY(car.p.x)) < 1, dir > 0 ? "drove east across damaged span" : "drove west across damaged span");
    cars.remove(id);
  }
  gDestruct.clear();
  awaitGeometry();
  // Drop real simulated panels onto the player and a parked cab.
  Hero savedHero = hero;
  hero = Hero();
  hero.p = {bx, bridgeY(bx), BR_Z + 5.2f};
  vec3 parked{bx, bridgeY(bx), BR_Z - 5.2f};
  int cab = cars.spawn(VK_CAB, parked, 0);
  for (vec3 p : {hero.p, parked}) {
    Mesh m;
    MB b(&m);
    b.st = S(0x706459, M_STONE, .9f);
    b.box(p + vec3{0, 4, 0}, {.9f, .24f, .8f});
    FractureCut cut;
    cut.id = ++gDestruct.serial;
    gDestruct.spawnPiece(cut, -1, m, false, 720);
  }
  simulate(160);
  check(hero.hp < 1, "falling panel hits player");
  check(cab >= 0 && cars.v[cab].health < 1, "falling panel hits parked car");
  simulate(360);
  bool blocked = false;
  for (auto &m : gDestruct.mounds) blocked |= m.on;
  check(!blocked, "settling panels leave bridge lanes clear");
  cars.remove(cab);
  hero = savedHero;
  // A registered landmark must retain its spine after repeated strikes.
  for (auto &b : gMap.block)
    if (b.special == BK_EXT_CLINTON_FIREHOUSE) {
      vec3 center{(b.x0 + b.x1) * .5f, 4, (b.z0 + b.z1) * .5f};
      W.stream(center, {}, true);
      Tile *t = W.findBlockTile(b.id);
      int target = -1;
      for (int i = t->sol0; i < t->sol0 + t->nsol; i++)
        if (W.sol[i].structure >= 0 && W.sol[i].yb > 14) {
          target = i;
          break;
        }
      check(target >= 0, "landmark registered for fracture");
      if (target < 0) break;
      Solid original = W.sol[target];
      vec3 corner{original.cx - original.hx + .8f, original.y0 + 3, original.cz + original.hz - .8f};
      for (int i = 0; i < 3; i++) gDestruct.strike(corner, {-.6f, .2f, .7f}, 1.55f, target);
      awaitGeometry();
      simulate(480);
      simulate(420);
      auto *s = gDestruct.findStructure(t->id, original.structure);
      check(s && s->landmark && s->remaining > 0 && s->cuts.size() > 1, "landmark loses connected sections and keeps its core");
      check(W.ray(corner + vec3{0, 0, 5}, {0, 0, -1}, 10, true) > 6, "open corner after fracture");
      check(W.ray({original.cx, corner.y, original.cz}, {0, 0, 1}, 2, true) < .1f, "landmark center solid");
      renderShot("07_corner.ppm", corner + vec3{-14, 5, 18}, corner + vec3{2, 2, -1}, 15.f);
      report();
      break;
    }
  for (auto &b : gMap.block)
    if (b.special == BK_EMPIRE) {
      gDestruct.clear();
      awaitGeometry();
      vec3 center{(b.x0 + b.x1) * .5f, 6, (b.z0 + b.z1) * .5f};
      W.stream(center, {}, true);
      Tile *t = W.findBlockTile(b.id);
      int target = -1;
      for (int i = t->sol0; i < t->sol0 + t->nsol; i++) {
        const auto &s = W.sol[i];
        if (s.structure >= 0 && s.yb > center.y && s.y0 < center.y && s.hx > 20) {
          target = i;
          break;
        }
      }
      check(target >= 0, "Empire State Building mass registered");
      if (target >= 0) {
        Solid s = W.sol[target];
        vec3 impact{s.cx + s.hx - .5f, center.y, s.cz};
        gDestruct.strike(impact, {1, 0, 0}, 2.1f, target);
        simulate(100);
        auto *model = gDestruct.findStructure(t->id, s.structure);
        check(model && model->landmark && !model->cuts.empty() && model->remaining > 0, "built-in landmark retains its core");
        check(W.ray({s.cx, center.y, s.cz}, {1, 0, 0}, 3, true) < .1f, "built-in core still collides");
      }
      break;
    }
  // Discover test targets in live tiles rather than relying on runtime solid IDs.
  auto testDistrict = [&](vec3 focus, TileKind kind, const char *label, bool demolish) {
    gDestruct.clear();
    awaitGeometry();
    W.stream(focus, {}, true);
    Tile *target = nullptr;
    int id = -1;
    float best = 1e6f;
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE && t->kind == kind) {
        for (int i = t->sol0; i < t->sol0 + t->nsol; i++) {
          auto &s = W.sol[i];
          if (s.structure < 0 || s.yb - s.y0 < 3 || s.hx < 2 || s.hz < 2 || s.y0 > focus.y + 3) continue;
          float d = len(vec3{s.cx, s.y0, s.cz} - focus);
          if (d < best) {
            best = d;
            target = t.get();
            id = i;
          }
        }
      }
    check(target != nullptr, label);
    if (!target) return;
    const Solid s = W.sol[id];
    Fracture::Structure stable;
    stable.init(*target, s, W.sol);
    int dummy = 0;
    for (int k = 0; k < 120; k++) stable.solve(dummy, .05f);
    check(!dummy, "intact structure remains in equilibrium");
    vec3 impact{s.cx, s.y0 + 2, s.cz};
    impact += vec3{s.cs, 0, s.sn} * (s.hx - .3f);
    gDestruct.strike(impact, {s.cs, 0, s.sn}, 1.6f, id);
    simulate(60);
    auto *model = gDestruct.findStructure(target->id, s.structure);
    check(model && !model->cuts.empty() && model->remaining > 0, "local damage in district");
    if (!model || !demolish) return;
    // Remove only foundation-level supports. The upper mass must then fail
    // under gravity without receiving a second blast.
    int first = model->cuts.size();
    for (int i = 0; i < model->nx * model->nz; i++)
      if (model->bays[i].present) model->detach(i, {0, 0, 0}, gDestruct.serial);
    int broken = model->cuts.size();
    model->nextSolve = 0;
    gDestruct.dirty(target->id);
    simulate(2);
    model = gDestruct.findStructure(target->id, s.structure);
    check(model && broken > first && model->cuts.size() > (size_t)broken && model->collapsed && gDestruct.mayhemBuildings == 1,
          "loss of supports propagates and counts once");
    simulate(150);
    for (const auto &piece : gDestruct.pieces)
      if (!isVecFinite(piece.p) || !isVecFinite(piece.v) || !isVecFinite(piece.w)) check(false, "finite rigid body state");
    renderShot("08_demolition.ppm", impact + vec3{16, 8, 12}, impact, 15);
    simulate(860);
    bool solidRubble = false;
    for (const auto &m : gDestruct.mounds)
      if (m.on && m.dynSol >= 0 && !gDestruct.clearRoute(m.p)) {
        const auto &sol = W.sol[m.dynSol];
        solidRubble |= sol.yb > m.p.y + .25f;
      }
    check(solidRubble, "heavy debris leaves solid rubble away from the roadway");
  };
  testDistrict({NJ_AV[1], NJ_Y, NJ_ST[4]}, TK_JERSEY, "Palisade Heights", true);
  testDistrict({SHORE_W, 1, stZ(39)}, TK_SHORE, "waterfront", false);
  for (vec3 field : AIRFIELD) testDistrict(field, TK_AIRFIELD, "airfield", false);
  testDistrict({-2054.f, NJ_Y, -56.f}, TK_JERSEY, "Palisade Airpark foundry", false);
  testDistrict({-2046.f, NJ_Y, -370.f}, TK_JERSEY, "Palisade Air Cargo drive-through", false);
  testDistrict({-1232.f, NJ_LOW, 814.f}, TK_JERSEY, "South Port Refinery tank", false);
  // Engine integration: explosive refinery tank farm, RoadMap connectivity, overhead clearances, DIY skateparks & new tapes
  {
    blasts.clear();
    vec3 refP = BlastSys::tankPos(4);
    W.stream(refP, {}, true);
    blasts.detonate(refP, 1.6f, -1, DR_PLAYER);
    for (int tick = 0; tick < 60; ++tick) blasts.step(DT);
    check(blasts.tankFire[4] > 0.f && blasts.tankFire[5] > 0.f, "South Port Refinery tanks chain-detonate");
    blasts.clear();

    auto path = gMap.route({AIRPORT_RD, NJ_Y, -300.f}, {RIVER_RD, NJ_LOW, 860.f}, {0, 0, 1});
    check(path.size() >= 6 && gMap.nearest({IND_WEST_X, NJ_Y, -300.f}) >= 0 && gMap.nearest({RIVER_RD, NJ_LOW, 950.f}) >= 0,
          "RoadMap routes continuously from Palisade Airfield to South Port Refinery");

    // Verify full truck headroom (4.5 m) under overhead pipe bridges, weigh-gate, and drive-through warehouse
    W.stream({AIRPORT_RD, NJ_Y, 560.f}, {}, true);
    check(W.ray({AIRPORT_RD, NJ_Y + 3.8f, 540.f}, {0, 0, 1}, 40.f, true) >= 39.f, "Airport Rd pipe bridge clears tall trucks");
    W.stream({-2046.f, NJ_Y, -370.f}, {}, true);
    check(W.ray({-2090.f, NJ_Y + 3.8f, -370.f}, {1, 0, 0}, 88.f, true) >= 87.f, "Air Cargo drive-through warehouse lane clear");
    W.stream({-1278.f, NJ_LOW, 560.f}, {}, true);
    check(W.ray({-1292.f, NJ_LOW + 3.8f, 560.f}, {1, 0, 0}, 30.f, true) >= 29.f, "Port Palisade weigh-gate clears trucks");
    W.stream({EDR_X, 0.f, 722.f}, {}, true);
    check(W.ray({EDR_X, 3.8f, 706.f}, {0, 0, 1}, 32.f, true) >= 31.f, "East River Station 37 pipe bridge clears drive");

    // Verify both new DIY skateparks have grindable rails and all 4 new tapes (60..63) sit cleanly on ground
    auto hasRailsNear = [&](vec3 p) {
      W.stream(p, {}, true);
      int n = 0;
      W.railsNear(p.x, p.z, 24.f, [&](int, const Rail &) { ++n; });
      return n >= 3;
    };
    check(hasRailsNear({-2094.f, NJ_Y, -422.f}), "Foundry Banks DIY skatepark rails live");
    check(hasRailsNear({-1271.f, NJ_LOW, 734.f}) && fabsf(W.ground(-1258.f, 734.f, NJ_LOW + 2.f).y - NJ_LOW) < .1f,
          "Portside DIY skate plaza rails & over-water pier solid live");
    bool tapesOk = true;
    for (int ti = 60; ti < TAPE_N; ++ti) {
      W.stream(TAPES[ti], {}, true);
      float gy = W.ground(TAPES[ti].x, TAPES[ti].z, TAPES[ti].y + .5f).y;
      tapesOk &= std::isfinite(gy) && gy > WATER_Y + 1.f && fabsf(gy - TAPES[ti].y) < 12.f;
    }
    check(tapesOk, "Appended skate tapes 60..63 land on valid walkable ground");
  }
  if (drainGlErrors("test-destruction") != 0) rc = 1;
  __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "=== DESTRUCTION VERIFICATION %s ===", rc == 0 ? "PASSED" : "FAILED");
  return rc;
}

static bool renderInspectShot(const std::string &path, vec3 eye, vec3 at, float hour, int pw, int ph, float scale,
                              bool includeHero = false, float fov = 0.90f, float rain = 0.0f, float fog = 0.0f) {
  gEnv.hour = hour;
  gEnv.rain = rain;
  gEnv.wet = rain > 0.0f ? rain * 0.7f : 0.0f;
  gEnv.fog = fog;
  W.stream(at, {0, 0, 0}, true);
  View v;
  v.eye = eye;
  v.at = at;
  v.fov = fov;
  R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
  R.insts.clear();
  R.lights.clear();
  W.draw(v.eye, norm(v.at - v.eye));
  lanternLights(v.eye);
  static Mesh m;
  m.clear();
  MB b(&m);
  const Snap &s = game.shown;
  Kit::westLive(b, v.eye);
  if (includeHero) player.draw(b, s, v);
  cars.draw(s, v);
  traffic.drawSignals(b, v.eye);
  harbor.draw(b, v);
  places.draw(b, s, v);
  freeroam.draw(b, v, s.t);
  R.dyn.upload(m, true);
  R.render(v, at, 0, pw, ph);
  glFinish();
  return writePpmScreenshot(path, pw, ph);
}

// Character look-dev: people in the real scene shader, on the ground at `at`, seen from the side `eye` lies on.
// spec: who,pose,turn[,frame[,lod[,count[,time[,face]]]]]
//   who    dex[:<top>:<legs>:<shoes>:<hat>, styles of PlayerOutfit] | cast:<CastId> | role:<Role>:<seed> | crowd:<seed> | face:<0-7 men, 8-15 women, 16+ enum FaceId + 8>:<age 0-100>:<hairT 0-9, plus 10 for each further cut> bareheaded in a T-shirt
//   pose   idle walk run sit (on the ground) bench (at the height of a seat) aim talk phone hands fallen crouch
//   turn   degrees away from facing the camera
//   frame  face | low (the face from below) | eyes | mouth | chin (the mouth from below) | bust | body | a distance in metres (then the shot's fov applies)
//   lod    0 near, 1 middle, 2 far, 3 a long way off, -1 the closest the game has    count: that many people abreast, seeds counting up    time: seconds, for motion strips
//   face   nothing: at rest | live: as in the game at that time, with Dex where the camera is; whoever talks says a line from second 0 on if he is Dex or one of the cast
//          | fields of Expr such as blink=.5;yaw=20;jaw=1 (yaw and pitch in degrees)
static bool renderPersonShot(const std::string &path, const std::string &spec, vec3 eye, vec3 at, float hour, int pw, int ph, float scale, float fov,
                             float rain, float fog) {
  std::vector<std::string> f;
  for (size_t a = 0;;) {
    size_t c = spec.find(',', a);
    f.push_back(trimCopy(spec.substr(a, c == std::string::npos ? c : c - a)));
    if (c == std::string::npos) break;
    a = c + 1;
  }
  if (f.size() < 3) return false;
  f.resize(8);
  int which = 0, seed = 0, hair = 3;
  enum { DEX, CAST, ROLE, CROWD, FACE } who;
  int worn[4] = {-1, -1, -1, -1};
  if (f[0] == "dex" || sscanf(f[0].c_str(), "dex:%d:%d:%d:%d", &worn[0], &worn[1], &worn[2], &worn[3]) == 4) who = DEX;
  else if (sscanf(f[0].c_str(), "cast:%d", &which) == 1 && which >= 0 && which < C_ROLES) who = CAST;
  else if (sscanf(f[0].c_str(), "role:%d:%d", &which, &seed) == 2 && which >= 0 && which < RL_N) who = ROLE;
  else if (sscanf(f[0].c_str(), "crowd:%d", &seed) == 1) who = CROWD;
  else if (sscanf(f[0].c_str(), "face:%d:%d:%d", &which, &seed, &hair) >= 2 && which >= 0 && which < 8 + FC_END && hair >= 0 && hair < 40) who = FACE;
  else return false;
  const std::string &pose = f[1], frame_ = f[3].empty() ? std::string("body") : f[3];
  static const char *known[] = {"idle", "walk", "run", "sit", "bench", "aim", "talk", "phone", "hands", "fallen", "crouch"};
  if (std::none_of(std::begin(known), std::end(known), [&](const char *k) { return pose == k; })) return false;
  const int lod = f[4].empty() ? 0 : atoi(f[4].c_str()), count = f[5].empty() ? 1 : std::max(1, std::min(40, atoi(f[5].c_str())));
  const float time = f[6].empty() ? 3.f : (float)atof(f[6].c_str()), keepTime = gTime;
  gEnv.hour = hour;
  gEnv.rain = rain;
  gEnv.wet = rain * .7f;
  gEnv.fog = fog;
  W.stream(at, {0, 0, 0}, true);
  at.y = W.ground(at.x, at.z, at.y + 1.5f).y;
  gTime = time;
  static Snap s;
  s = game.shown;
  s.t = time;
  const vec3 away = norm(flat(eye - at)), side_ = cross(vec3{0, 1, 0}, away);
  const bool live = f[7] == "live";
  Expr set;
  for (size_t a = 0; !live && a < f[7].size();) {
    static const std::pair<const char *, float Expr::*> known[] = {{"blink", &Expr::blink}, {"lids", &Expr::lids}, {"yaw", &Expr::yaw},   {"pitch", &Expr::pitch}, {"jaw", &Expr::jaw},
                                                                   {"lips", &Expr::lips},   {"brow", &Expr::brow}, {"knit", &Expr::knit}, {"smile", &Expr::smile}};
    const size_t e = std::min(f[7].find(';', a), f[7].size()), q = f[7].find('=', a);
    const auto k = std::find_if(std::begin(known), std::end(known), [&](const auto &x) { return q < e && f[7].substr(a, q - a) == x.first; });
    if (k == std::end(known)) return false;
    set.*k->second = (float)atof(f[7].c_str() + q + 1) * (k->second == &Expr::yaw || k->second == &Expr::pitch ? PI / 180 : 1);
    a = e + 1;
  }
  static Mesh m;
  m.clear();
  MB b(&m);
  vec3 head = at + vec3{0, 1.6f, 0};
  for (int i = 0; i < count; i++) {
    const int id = seed + i;
    Rng r(id * 7919 + 17);
    PlayerOutfit o;
    for (int q = 0; q < 4 && worn[0] >= 0; q++) o.style[q] = (uint8_t)std::min(worn[q], q ? q == 3 ? 5 : 4 : 5);
    Look l = who == DEX ? skaterLook(o) : who == CAST ? castLook(which) : who == ROLE ? roleLook(which, r) : randomLook(r);
    if (who == FACE) {
      l = Look();
      l.skin = rgb(0xaa7a56), l.hair = rgb(0x2c1c12), l.pants = l.shoe = rgb(0x26282e), l.top = l.hat = rgb(0x5a6d8e);
      l.face = which < 16 ? which % 8 : which - 8, l.fem = which < 16 ? which > 7 : (l.face == FC_MINA || l.face == FC_LORRAINE || (l.face >= FC_BEA && l.face <= FC_RUTH)), l.age = seed * .01f, l.hairT = hair % 10, l.cut = hair / 10;
    }
    NpcS n;
    n.id = (int16_t)(who == CAST ? 900 + which : id);
    n.p = at + side_ * ((i - (count - 1) * .5f) * .85f);
    n.p.y = W.ground(n.p.x, n.p.z, n.p.y + .5f).y;
    n.yaw = atan2f(away.z, away.x) + atof(f[2].c_str()) * PI / 180;
    if (loaded(l)) n.kit = KT_LEFT;  // as Life::cast does
    if (pose == "walk") n.speed = 1.4f, n.phase = 4.75f * 1.4f * time + i;
    if (pose == "run") n.speed = 4.2f, n.pose = PK_RUN, n.phase = 4.2f * TAU / strideOf(4.2f) * time + i;
    if (pose == "sit" || pose == "bench") n.pose = PK_SIT, n.a = 1, n.p.y += pose == "bench" ? .47f : 0;
    if (pose == "aim") n.pose = PK_AIM;
    if (pose == "talk") n.talk = 1;
    if (pose == "phone") n.hold = HD_CALL, n.phone = 1;
    if (pose == "hands") n.pose = PK_HANDSUP;
    if (pose == "fallen") n.pose = PK_FALLEN, n.a = .5f;
    if (pose == "crouch") n.pose = PK_COWER, n.a = .5f;
    Move mv;
    mv.speed = n.speed;
    mv.phase = n.phase;
    const Skel sk = who == DEX && (pose == "idle" || pose == "talk" || n.speed > 0) ? solveBody(moveBody(n.p, n.yaw, mv, l, time)) : personSkel(n, l, s);
    if (count == 1) head = sk.j[J_HEAD];
    Expr e = set;
    if (live) {
      const vec3 lens = head + away * 1.15f;
      gSpeech = Speech();
      if (pose == "talk" && (who == DEX || who == CAST))
        gSpeech.hear(Speech::cast(who == DEX ? 0 : which), "Listen to me. I drove a cab in this town for thirty years, and nobody ever paid me to stop. You understand? Good.", 9, head, lens);
      if (who == DEX) s.sk = sk, e = dexFace(s, sk, lens);
      else s.sk.j[J_HEAD] = lens, s.flags = 0, e = npcFace(n, sk, s, lens, std::min(lod, 1));
      printf("FACE %.3f blink %.2f lids %.2f yaw %.3f pitch %.3f jaw %.2f lips %.2f brow %.2f knit %.2f smile %.2f\n", time, e.blink, e.lids, e.yaw, e.pitch, e.jaw, e.lips, e.brow, e.knit, e.smile);
    }
    drawPerson(b, sk, l, lod, e);
  }
  View v;
  v.fov = fov;
  if (frame_ == "face") v.at = head + vec3{0, .01f, 0}, v.fov = .36f, v.eye = v.at + away * 1.15f;
  else if (frame_ == "low") v.at = head + vec3{0, .01f, 0}, v.fov = .36f, v.eye = v.at + away * 1.04f - vec3{0, .50f, 0};
  else if (frame_ == "eyes" || frame_ == "mouth") v.at = head + vec3{0, frame_ == "eyes" ? .008f : -.062f, 0}, v.fov = .15f, v.eye = v.at + away * 1.15f;
  else if (frame_ == "chin") v.at = head - vec3{0, .062f, 0}, v.fov = .15f, v.eye = v.at + away * 1.02f - vec3{0, .53f, 0};
  else if (frame_ == "bust") v.at = head - vec3{0, .22f, 0}, v.fov = .46f, v.eye = v.at + away * 2.1f + vec3{0, .1f, 0};
  else if (frame_ == "body") {
    v.at = at + vec3{0, .90f, 0};
    v.fov = .42f;
    v.eye = v.at + away * std::max(5.f, count * .85f * .5f / tanf(.21f) * ph / pw + 1) + vec3{0, .35f, 0};
  } else {
    const float d = (float)atof(frame_.c_str());
    if (d <= 0) { gTime = keepTime; return false; }
    v.at = at + vec3{0, 1.f, 0};
    v.eye = v.at + away * d + vec3{0, .55f, 0};
  }
  R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
  R.insts.clear();
  R.lights.clear();
  W.draw(v.eye, norm(v.at - v.eye));
  lanternLights(v.eye);
  printf("PERSON %s lod %d: %zu triangles, %zu vertices each\n", spec.c_str(), lod, m.i.size() / 3 / count, m.v.size() / count);
  R.dyn.upload(m, true);
  R.render(v, at + vec3{0, .8f, 0}, 0, pw, ph);
  glFinish();
  gTime = keepTime;
  return writePpmScreenshot(path, pw, ph);
}

#include "casino_checks.inl"
#include "geometry_checks.inl"

static int auditLandmarkCell(const ExtLandmarkDesc &d, const std::string &outDir, int pw, int ph, float scale) {
  int rc = 0;
  const Block *blk = nullptr;
  for (const auto &b : gMap.block) {
    if (b.i == d.av && b.n == d.st) {
      blk = &b;
      break;
    }
  }
  if (!blk) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-LANDMARK FAIL [%s]: block (%d, %d) not found on map", d.slug, d.av, d.st);
    return 1;
  }
  if (blk->special != d.specialId) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02",
                        "EXT-LANDMARK FAIL [%s]: block (%d, %d) is already claimed by built-in special=%d (expected %d)",
                        d.slug, d.av, d.st, blk->special, d.specialId);
    return 1;
  }

  // Build near and far Kit directly for exact geometry/collision/budget audit
  Kit nearK, farK;
  nearK.blockNear(*blk);
  nearK.edges();
  nearK.settle();
  farK.blockFar(*blk);

  const size_t nearTris = (nearK.mesh.i.size() + nearK.glass.i.size()) / 3;
  const size_t farTris = farK.mesh.i.size() / 3;
  const size_t solCount = nearK.sol.size();
  const size_t lightCount = nearK.lights.size();

  int badVerts = 0;
  for (const auto &v : nearK.mesh.v) {
    const bool subCut = (inTunnelOpenCut(v.p.x, v.p.z) ||
                         (d.specialId == BK_EXT_JERSEY_TUNNEL && v.p.x >= TUN_PORTAL_E - 20.f && v.p.x <= TUN_E0 + 4.f && fabsf(v.p.z - TUN_Z) <= TUN_HW + 2.5f)) &&
                        v.p.y >= TUN_Y - 2.0f;
    if (!isVecFinite(v.p) || !isVecFinite(v.n) || (!subCut && v.p.y < -2.0f)) badVerts++;
  }
  int roadSpill = 0;
  for (const auto &s : nearK.sol) {
    if (s.yb <= CURB + 0.05f) continue;  // ground/sidewalk slab
    vec2 r = s.reach();
    if (s.cx - r.x < blk->x0 - 0.35f || s.cx + r.x > blk->x1 + 0.35f || s.cz - r.y < blk->z0 - 0.35f || s.cz + r.y > blk->z1 + 0.35f) {
      // roads() owns the planted median on Park Avenue blocks. Match its
      // concrete ledge to the generated rail before excluding it from the audit.
      if (blk->i == APARK && s.cx == avX(APARK) && s.y0 == 0 && s.yb == .42f &&
          fabsf(r.x - 1.7f) < .001f && s.cz - r.y >= blk->z0 && s.cz + r.y <= blk->z1 &&
          std::any_of(nearK.rails.begin(), nearK.rails.end(), [&](const Rail &rail) {
            return rail.name && !strcmp(rail.name, "Park Avenue Median") && rail.p.size() == 2 &&
                   rail.p[0].x == s.cx - r.x && rail.p[1].x == s.cx - r.x &&
                   rail.p[0].z == s.cz - r.y && rail.p[1].z == s.cz + r.y;
          })) continue;
      roadSpill++;
    }
  }

  if (nearTris == 0) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-LANDMARK FAIL [%s]: near mesh is empty", d.slug);
    rc = 1;
  }
  if (badVerts > 0) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-LANDMARK FAIL [%s]: %d non-finite or sunken vertices", d.slug, badVerts);
    rc = 1;
  }
  if (roadSpill > 0) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-LANDMARK FAIL [%s]: %d solid(s) protrude outside kerb bounds into roadway", d.slug, roadSpill);
    rc = 1;
  }
  if (nearTris > 45000) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-LANDMARK FAIL [%s]: near tris %zu exceeds mobile budget (45000)", d.slug, nearTris);
    rc = 1;
  }
  if (farTris > 6000) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-LANDMARK FAIL [%s]: far tris %zu exceeds mobile budget (6000)", d.slug, farTris);
    rc = 1;
  }
  if (solCount > 250) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-LANDMARK FAIL [%s]: solid count %zu exceeds budget (250)", d.slug, solCount);
    rc = 1;
  }
  if (lightCount > 24) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-LANDMARK FAIL [%s]: light count %zu exceeds budget (24)", d.slug, lightCount);
    rc = 1;
  }

  __android_log_print(ANDROID_LOG_INFO, "Gridlock02",
                      "EXT-LANDMARK %s [%s]: nearTris=%zu farTris=%zu solids=%zu rails=%zu props=%zu lights=%zu roadSpill=%d",
                      rc == 0 ? "PASS" : "FAIL", d.slug, nearTris, farTris, solCount, nearK.rails.size(), nearK.props.size(), lightCount, roadSpill);

  if (!outDir.empty()) {
    ensureDir(outDir);
    const float cx = (blk->x0 + blk->x1) * .5f;
    const float cz = (blk->z0 + blk->z1) * .5f;
    const vec3 target{cx, 7.0f, cz};
    // Keep street cameras in the road. Offsets beyond the opposite kerb
    // can put the camera inside a neighbouring tenement.
    const float street = stZ(blk->n);
    renderInspectShot(outDir + "/day_street.ppm", {avX(blk->i), 4.5f, street}, {cx - 10.f, 6.5f, cz}, 14.5f, pw, ph, scale);
    renderInspectShot(outDir + "/dusk_street.ppm", {avX(blk->i + 1), 4.8f, street}, {cx + 8.f, 6.0f, cz}, 18.4f, pw, ph, scale);
    renderInspectShot(outDir + "/aerial.ppm", {cx - 32.f, 85.f, street}, target, 11.5f, pw, ph, scale);
    renderInspectShot(outDir + "/plaza_close.ppm", {cx, 3.2f, street}, {cx, 4.5f, blk->z0 + 8.f}, 15.2f, pw, ph, scale);
  }
  return rc;
}

// A spanning landmark can have a different layout on each block.
static int auditLandmark(const ExtLandmarkDesc &d, const std::string &outDir, int pw, int ph, float scale) {
  int rc = 0;
  for (int i = 0; i < d.avSpan; ++i)
    for (int j = 0; j < d.stSpan; ++j) {
      ExtLandmarkDesc cell = d;
      cell.av += i;
      cell.st += j;
      rc |= auditLandmarkCell(cell, i || j ? "" : outDir, pw, ph, scale);
    }
  return rc;
}

#include "flight_checks.inl"
static int auditVehicle(int kind, const std::string &outDir, int pw, int ph, float scale) {
  int rc = 0;
  const char *slug = vehSlug(kind);
  const VehSpec &s = VEH[kind];
  const std::string caption = Moments::a_(kind);
  if (caption.empty() || caption == "A VEHICLE") {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-VEHICLE FAIL [%s]: missing replay collision caption", slug);
    rc = 1;
  }
  if (s.mass <= 0 || s.wheelR <= 0 || s.half.x <= 0 || s.half.y <= 0 || s.half.z <= 0) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-VEHICLE FAIL [%s]: invalid VehSpec dimensions/mass", slug);
    rc = 1;
  }
  if (fabsf(s.axF) >= s.half.x || fabsf(s.axR) >= s.half.x) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-VEHICLE FAIL [%s]: axles (%.2f, %.2f) outside half.x (%.2f)", slug, s.axF, s.axR, s.half.x);
    rc = 1;
  }
  if (isCarKind(kind) && carArt.lod[kind][0].whole.n == 0) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-VEHICLE FAIL [%s]: LOD0 mesh is empty", slug);
    rc = 1;
  }
  const int lod0Tris = isCarKind(kind) ? carArt.lod[kind][0].whole.n / 3 : 0;
  if (lod0Tris > 40000) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-VEHICLE FAIL [%s]: LOD0 tris %d exceeds mobile budget (40000)", slug, lod0Tris);
    rc = 1;
  }

  // Spawn on clear flat street in Hell's Kitchen (or Hudson River for watercraft) and run physics ticks
  const vec3 spawnP = s.cls == VC_AIRCRAFT ? AIRFIELD[0] : s.cls == VC_BOAT ? vec3{-900.f, WATER_Y, 0.f} : vec3{-33.f, 0.05f, 0.0f};
  W.stream(spawnP, {0, 0, 0}, true);
  // Clear nearby cars so test vehicle has clean pavement
  for (auto &c : cars.v)
    if (c.on && len(flat(c.p - spawnP)) < 25.f) cars.remove(c.id);
  int id = cars.spawn(kind, spawnP, 0.0f, VM_SIM);
  if (id < 0) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-VEHICLE FAIL [%s]: garage pool full", slug);
    return 1;
  }
  Vehicle &c = cars.v[id];
  c.engine = true;
  c.driver = DR_PLAYER;
  if (vehMeta(kind).hasSiren || kind == VK_POLICE) c.siren = true;

  for (int t = 0; t < 190; t++) {
    c.in = VehCtl();
    if (t >= 30 && t < 150) {
      c.in.thr = 0.90f;
      c.in.steer = 0.08f;
    } else if (t >= 150) {
      c.in.brk = 1.0f;
    }
    cars.step(DT);
    const float minY = s.cls == VC_BOAT ? WATER_Y - 1.5f : -1.0f;
    const float maxY = s.cls == VC_BOAT ? WATER_Y + 2.5f : 10.0f;
    if (!c.on || !isVecFinite(c.p) || !isVecFinite(c.v) || c.p.y < minY || c.p.y > maxY) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-VEHICLE FAIL [%s]: unstable physics at tick %d (p=%.2f,%.2f,%.2f)", slug, t, c.p.x, c.p.y, c.p.z);
      rc = 1;
      break;
    }
  }
  const float moved = c.on ? len(flat(c.p - spawnP)) : 0.0f;
  if (moved < 1.5f) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-VEHICLE FAIL [%s]: vehicle barely accelerated (moved=%.2fm)", slug, moved);
    rc = 1;
  }

  // Pump offline audio to verify finite DSP for this vehicle's audio mapping
  float peak = 0.0f;
  bool audioFinite = false;
  if (!snd.audioOut.pumpOffline(1024, peak, audioFinite) || !audioFinite) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "EXT-VEHICLE FAIL [%s]: audio DSP non-finite", slug);
    rc = 1;
  }

  __android_log_print(ANDROID_LOG_INFO, "Gridlock02",
                      "EXT-VEHICLE %s [%s]: name=\"%s\" lod0Tris=%d moved=%.2fm audioKind=%d finite=1",
                      rc == 0 ? "PASS" : "FAIL", slug, s.name, lod0Tris, moved, audioKindOf(kind));

  if (!outDir.empty() && c.on) {
    ensureDir(outDir);
    // Re-center cleanly at spawnP for crisp 4-angle studio turntable shots
    c.p = spawnP;
    c.v = c.w = {0, 0, 0};
    c.q = qaxis({0, 1, 0}, 0.0f);
    c.lights = VL_HEAD | VL_BRAKE | (c.siren ? VL_SIREN : 0);
    for (int t = 0; t < 15; t++) {
      c.in = VehCtl();
      cars.step(DT);
    }
    cars.write(game.shown);
    const vec3 ctr = c.p + vec3{0, s.cy, 0};
    const float dist = std::max(5.8f, len(s.half) * 2.55f);
    renderInspectShot(outDir + "/front_34.ppm", ctr + vec3{dist * .76f, dist * .28f, -dist * .68f}, ctr, 14.5f, pw, ph, scale);
    renderInspectShot(outDir + "/rear_34.ppm", ctr + vec3{-dist * .78f, dist * .30f, dist * .66f}, ctr, 18.6f, pw, ph, scale);
    renderInspectShot(outDir + "/side.ppm", ctr + vec3{0.0f, dist * .14f, -dist * .98f}, ctr, 15.0f, pw, ph, scale);
    renderInspectShot(outDir + "/top_34.ppm", ctr + vec3{dist * .55f, dist * .78f, -dist * .55f}, ctr, 12.0f, pw, ph, scale);
  }
  if (c.on) cars.remove(id);
  return rc;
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

// Drive the skater against a cab moving at a known speed on the vehicle inspection street.
static bool checkSkitch() {
  const vec3 start{-33.f, .05f, 0};
  W.stream(start, {}, true);
  int id = cars.spawn(VK_CAB, start, 0, VM_SIM);
  if (id < 0) return false;
  auto &cab = cars.v[id];
  cab.driver = DR_CIVIL;
  cab.v = {10, 0, 0};
  Skater rider;
  bool ok = true;
  auto check = [&](bool pass, const char *what) {
    if (!pass) __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL skitch: %s", what);
    ok &= pass;
  };
  auto approach = [&](float gap) {
    cab.p = start;
    rider.respawn(cab.at({-cab.s().half.x - gap, 0, 0}), 0);
    rider.vel = {7, 0, 0};
  };
  auto step = [&](const Input &in) {
    rider.step(in);
    cab.p += cab.v * DT;
  };
  Input push, tap, hold, brake, jump;
  push.gamepad = brake.gamepad = true;
  push.rt = 1;
  tap.hit[K_ACT] = tap.down[K_ACT] = hold.down[K_ACT] = true;
  brake.lt = .3f;
  brake.down[K_ACT] = true;
  jump.down[K_OLLIE] = true;
  approach(.8f);
  step(push);
  check(rider.tow < 0 && rider.towCan == id, "push stays free");
  step(tap);
  for (int i = 0; i < 40; ++i) step({});
  check(rider.tow == id && rider.vel.x > 9, "cab pulls rider");
  float speed = len(rider.vel);
  step(tap);
  check(rider.tow < 0 && len(rider.vel) > speed - .05f, "tap to coast");
  approach(3);
  step(tap);
  check(rider.tow < 0, "out of reach");
  cab.p.x -= 2;
  step({});
  check(rider.tow == id, "early tap");
  step(brake);
  check(rider.tow < 0 && rider.vel.x < 7, "light trigger releases and brakes");
  for (int i = 0; i < 150; ++i) {
    cab.p = rider.pos + vec3{cab.s().half.x + .8f, 0, 0};
    step(hold);
  }
  check(rider.towCan == id && rider.tow < 0, "held button cannot reattach");
  step(tap);
  step(jump);
  step({});
  check(rider.tow < 0 && rider.st == SK_AIR && rider.vel.y > 0, "ollie off bumper");
  cars.remove(id);
  return ok;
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
  game.profileInit = opt.profileInit;
  game.init([](float) {});
  game.warm(0, pw, ph, baseScale, [](float) {});
  game.in = Input();
  snd.start();

  if (opt.dumpAtlasStats || opt.verifyAllExt) {
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "ATLAS STATS: pages=%d lastPageUsedY=%d/%d (%.1f%%)",
                        gAtlas.lastPages, gAtlas.lastCy, Atlas::N, 100.0f * gAtlas.lastCy / Atlas::N);
  }

  if (opt.dumpWorldJson) {
    printf("WORLD_JSON_BEGIN\n");
    printf("{\n");
    printf("  \"av_x\": [");
    for (int i = 0; i < AV_N; i++) printf("%s%.3f", i ? ", " : "", avX(i));
    printf("],\n");
    printf("  \"av_names\": [");
    for (int i = 0; i < AV_N; i++) printf("%s\"%s\"", i ? ", " : "", jsonEscape(AV_NAME[i]).c_str());
    printf("],\n");
    printf("  \"st_lo\": %d,\n", ST_LO);
    printf("  \"st_hi\": %d,\n", ST_HI);
    printf("  \"st_p\": %.3f,\n", ST_P);
    printf("  \"av_p\": %.3f,\n", AV_P);
    printf("  \"av_x0\": %.3f,\n", AV_X0);

    printf("  \"north_bank_samples\": [");
    bool first = true;
    const float nzStart = stZ(ST_FULL), nzEnd = stZ(ST_TIP);
    float lastNz = nzStart + 100.0f;
    for (float z = nzStart; z >= nzEnd; z -= 25.0f) {
      printf("%s[%.3f, %.3f, %.3f]", first ? "" : ", ", z, finiteOr(northWestBank(z)), finiteOr(northEastBank(z)));
      first = false;
      lastNz = z;
    }
    if (lastNz > nzEnd + 0.5f) {
      printf("%s[%.3f, %.3f, %.3f]", first ? "" : ", ", nzEnd, finiteOr(northWestBank(nzEnd)), finiteOr(northEastBank(nzEnd)));
    }
    printf("],\n");

    printf("  \"south_bank_samples\": [");
    first = true;
    const float szStart = stZ(32), szEnd = stZ(ST_POINT);
    float lastSz = szStart - 100.0f;
    for (float z = szStart; z <= szEnd; z += 25.0f) {
      printf("%s[%.3f, %.3f, %.3f]", first ? "" : ", ", z, finiteOr(southBank(z, false)), finiteOr(southBank(z, true)));
      first = false;
      lastSz = z;
    }
    if (lastSz < szEnd - 0.5f) {
      printf("%s[%.3f, %.3f, %.3f]", first ? "" : ", ", szEnd, finiteOr(southBank(szEnd, false)), finiteOr(southBank(szEnd, true)));
    }
    printf("],\n");

    printf("  \"special_blocks\": {");
    first = true;
    for (const auto &b : gMap.block) {
      if (b.special != BK_CITY && b.special < BK_EXT_START) {
        char key[32];
        snprintf(key, sizeof(key), "%d:%d", b.i, b.n);
        printf("%s\"%s\": \"%s\"", first ? "" : ", ", key, jsonEscape(specialBlockName(b.special)).c_str());
        first = false;
      }
    }
    printf("},\n");

    printf("  \"ext_landmarks\": [");
    for (int i = 0; i < EXT_LANDMARK_N; i++) printf("%s\"%s\"", i ? ", " : "", jsonEscape(EXT_LANDMARKS[i].slug).c_str());
    printf("],\n");

    printf("  \"ext_vignettes\": [");
    for (int i = 0; i < EXT_VIGNETTE_N; i++) printf("%s\"%s\"", i ? ", " : "", jsonEscape(EXT_VIGNETTES[i].slug).c_str());
    printf("],\n");

    printf("  \"ext_vehicles\": [");
    first = true;
    for (int k = VK_EXT_FIRST; k < VK_N; k++) {
      printf("%s\"%s\"", first ? "" : ", ", jsonEscape(vehSlug(k)).c_str());
      first = false;
    }
    printf("]\n");
    printf("}\n");
    printf("WORLD_JSON_END\n");
    fflush(stdout);
  }

  for (const vec2 &pt : opt.probePoints) {
    const float x = pt.x, z = pt.y;
    const float ty = terrainY(x, z);
    const vec3 qp{x, ty, z};
    const bool inWat = (waterY(x, z) > -100.0f);
    const bool inTun = inUnderRiverTunnel(qp) || inTunnelOpenCut(x, z);
    const char *dsName = DS_NAME[districtAt(qp)];
    W.stream({x, std::max(ty, 0.0f), z}, {0, 0, 0}, true);

    const Tile *bestTile = nullptr;
    for (const auto &t : W.tile) {
      if (t->state != Tile::LIVE) continue;
      if (x < t->x0 || x > t->x1 || z < t->z0 || z > t->z1) continue;
      if (!bestTile || (bestTile->kind == TK_WATER && t->kind != TK_WATER) ||
          (bestTile->kind != TK_BLOCK && t->kind == TK_BLOCK)) {
        bestTile = t.get();
      }
    }

    int tx = bestTile ? bestTile->a : -1;
    int tz = bestTile ? bestTile->b : -1;
    int nSolids = bestTile ? bestTile->nsol : 0;
    float maxSolY = 0.0f;
    if (bestTile && bestTile->nsol > 0) {
      bool init = false;
      for (int i = bestTile->sol0; i < bestTile->sol0 + bestTile->nsol; i++) {
        if (!init || W.sol[i].yb > maxSolY) {
          maxSolY = W.sol[i].yb;
          init = true;
        }
      }
    }
    printf("PROBE_JSON: {\"x\":%.3f,\"z\":%.3f,\"terrainY\":%.3f,\"district\":\"%s\",\"inWater\":%s,\"inTunnel\":%s,\"tile\":[%d,%d],\"solids\":%d,\"maxSolidY\":%.3f}\n",
           finiteOr(x), finiteOr(z), finiteOr(ty), jsonEscape(dsName).c_str(), inWat ? "true" : "false", inTun ? "true" : "false",
           tx, tz, nSolids, finiteOr(maxSolY));
    fflush(stdout);
  }

  if (opt.verifyAllExt) {
    const bool runLandmarks = suiteEnabled(opt.verifySuite, "landmarks");
    const bool runVehicles = suiteEnabled(opt.verifySuite, "vehicles");
    const bool runCasino = suiteEnabled(opt.verifySuite, "casino");
    const bool runLauncher = suiteEnabled(opt.verifySuite, "launcher");
    const bool runAirfields = suiteEnabled(opt.verifySuite, "airfields");
    const bool runSouth = suiteEnabled(opt.verifySuite, "south");
    const bool runTunnel = suiteEnabled(opt.verifySuite, "tunnel");
    const char *suiteLabel = opt.verifySuite.empty() ? "all" : opt.verifySuite.c_str();
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "=== VERIFY ALL EXTENSIONS [suite=%s] (landmarks=%d vehicles=%d vignettes=%d) ===",
                        suiteLabel, EXT_LANDMARK_N, VK_N - VK_EXT_FIRST, EXT_VIGNETTE_N);
    if (runLandmarks) {
      for (int i = 0; i < EXT_LANDMARK_N; i++) {
        if (auditLandmark(EXT_LANDMARKS[i], "", pw, ph, baseScale) != 0) rc = 1;
      }
    }
    if (runVehicles) {
      for (int k = VK_EXT_FIRST; k < VK_N; k++) {
        if (auditVehicle(k, "", pw, ph, baseScale) != 0) rc = 1;
      }
    }
    if (runCasino) {
      if (auditCasinoRoads()) rc = 1;
      if (auditCasinoSites()) rc = 1;
    }
    if (runLauncher) {
      if (auditLauncher()) rc = 1;
    }
    if (runAirfields) {
      if (auditAirfields(pw, ph, baseScale)) rc = 1;
    }
    // Check both directions through the former southern boundary and the
    // navigable channel beyond the tip, independent of the landmark audit.
    if (runSouth) {
      int blocks = 0, errors = 0;
      for (const Block &b : gMap.block) {
        if (b.n >= ST_SOUTH) continue;
        ++blocks;
        if (gMap.blockAt((b.x0 + b.x1) * .5f, (b.z0 + b.z1) * .5f) != &b || b.pad.empty()) ++errors;
        for (float z : {b.z0, b.z1})
          if (inRiver(b.x0, z) || inRiver(b.x1, z)) ++errors;
      }
      vec3 downtown{avX(A7) + 40, 0, stZ(24)}, market{avX(A5) + 40, 0, stZ(33)};
      if (gMap.route(market, downtown).empty() || gMap.route(downtown, market).empty()) ++errors;
      if (blocks != 77 || MAP_Z1 < stZ(ST_POINT) + 100) ++errors;
      for (const auto &w : coastalWays())
        for (vec2 p : w.p)
          if (p.y >= stZ(ST_SOUTH) && inRiver(p.x, p.y)) ++errors;
      // Check actual streamed collision at the depot aisle, pavilion, last
      // street and plaza. These raised surfaces cannot pass on bare terrain.
      const vec3 ground[] = {{-172, CURB + .025f, 1178}, {1054.5f, CURB + .025f, 1254}, downtown, {SOUTH_X + 9, .08f, 2056}};
      for (vec3 p : ground) {
        W.stream(p, {0, 0, 0}, true);
        float y = W.ground(p.x, p.z, 1.2f).y;
        if (fabsf(y - p.y) > .04f || inRiver(p.x, p.z)) {
          __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "SOUTH ground (%.1f, %.1f) got %.2f expected %.2f", p.x, p.z, y, p.y);
          ++errors;
        }
      }
      float channel = stZ(ST_POINT) + 55;
      for (float x = -640; x < 1940; x += 10)
        if (waterY(x, channel) != WATER_Y || terrainY(x, channel) != RIVERBED) ++errors;
      __android_log_print(errors ? ANDROID_LOG_ERROR : ANDROID_LOG_INFO, "Gridlock02",
                          "SOUTH GRID %s blocks=%d errors=%d", errors ? "FAIL" : "PASS", blocks, errors);
      if (errors) rc = 1;
    }
    // Never part of "all": the findings need linux/build.sh --audit and tools/geometry_report.py to be judged.
    if (opt.verifySuite.find("geometry") != std::string::npos) {
      const std::string dir = opt.outDir.empty() ? "/tmp/gridlock-inspect/geometry" : opt.outDir;
      ensureDir(dir);
      if (GeoAudit::run(dir + "/geometry.tsv", {opt.auditAt.x, opt.auditAt.y}, opt.auditAt.z)) rc = 1;
    }
    // Palisade Under-River Tunnel, Maintenance Complex, Caisson Skate Park & Secret Tape audit
    if (runTunnel) {
      int tf = 0;
      auto routeW = gMap.route({avX(A5) + 40.f, 0, stZ(33)}, {RIVER_RD, NJ_LOW, 860.f});
      auto routeE = gMap.route({RIVER_RD, NJ_LOW, 860.f}, {avX(A5) + 40.f, 0, stZ(33)});
      if (routeW.empty() || routeE.empty()) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "TUNNEL FAIL: missing route between 33rd St Asian district and NJ port (w=%zu e=%zu)",
                            routeW.size(), routeE.size());
        tf++;
      }
      for (float x = -280.f; x >= -1288.f; x -= 24.f) {
        const float ty = tunnelY(x), tz = tunnelZ(x) - TUN_BORE_OFF;
        W.stream({x, ty, tz}, {0, 0, 0}, true);
        const Ground g = W.ground(x, tz, ty + 1.2f);
        if (fabsf(g.y - ty) > 0.35f) {
          __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "TUNNEL FAIL: road ground mismatch at x=%.1f got=%.2f exp=%.2f", x, g.y, ty);
          tf++;
        }
        if (waterY(vec3{x, ty + 0.5f, tz}) > -100.f) {
          __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "TUNNEL FAIL: tunnel wet at x=%.1f y=%.2f", x, ty);
          tf++;
        }
      }
      // Verify boat/water surface above the tunnel stays wet & unaffected!
      if (waterY(vec3{-850.f, WATER_Y - 0.1f, TUN_Z}) < -10.f || waterY(vec3{-795.f, WATER_Y - 0.1f, TUN_SKATE_CZ}) < -10.f) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "TUNNEL FAIL: Hudson surface water disrupted above tunnel");
        tf++;
      }
      // Verify Maintenance Room, Service Tunnel, Caisson Skate Park & Secret Tape catwalk floor & dryness
      const vec3 checks[] = {{-795.f, TUN_Y, 1000.f}, {-795.f, TUN_Y, 962.f}, {TUN_SKATE_CX, TUN_SKATE_Y, 920.f}, {-795.f, -16.7f, 878.5f}};
      for (vec3 q : checks) {
        W.stream(q, {0, 0, 0}, true);
        const Ground g = W.ground(q.x, q.z, q.y + 1.2f);
        if (fabsf(g.y - q.y) > 0.35f || waterY(q + vec3{0, .5f, 0}) > -100.f) {
          __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "TUNNEL FAIL: underground chamber check failed at (%.1f,%.1f,%.1f) g=%.2f wy=%.1f",
                              q.x, q.y, q.z, g.y, waterY(q + vec3{0, .5f, 0}));
          tf++;
        }
      }
      // Verify Underground Combat: (a) Rocket Launcher flies down the tunnel bore without exploding at muzzle;
      // (b) Shooting a cop registers damage and the ragdoll falls onto the tunnel floor instead of floating up!
      {
        const vec3 shooterP{-740.f, TUN_Y, TUN_Z - TUN_BORE_OFF};
        W.stream(shooterP, {0, 0, 0}, true);
        const vec3 rStart = shooterP + vec3{0, 1.4f, 0};
        const int rIdx = aviation.launched % 12;
        launchRocket(rStart, {-1.f, 0.f, 0.f});
        float maxDist = 0.f;
        for (int s = 0; s < 12; ++s) {
          aviation.step();
          maxDist = std::max(maxDist, len(aviation.rounds[rIdx].p - rStart));
        }
        aviation.rounds[rIdx].ticks = 0;
        if (maxDist < 25.f) {
          __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "TUNNEL FAIL: rocket detonated prematurely in tunnel (travel=%.1fm)", maxDist);
          tf++;
        }
        // Spawn a test officer in the tunnel, shoot him, and verify ragdoll stays on floor (never floats upward!)
        const vec3 copP{-752.f, TUN_Y, TUN_Z - TUN_BORE_OFF};
        int k = police.person(AR_COP, copP, 0.f, WP_PISTOL, -1);
        if (k < 0) {
          __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "TUNNEL FAIL: could not spawn test officer in tunnel");
          tf++;
        } else {
          const float hp0 = police.a[k].hp;
          player.bullet(shooterP + vec3{0, 1.35f, 0}, norm((copP + vec3{0, 1.15f, 0}) - (shooterP + vec3{0, 1.35f, 0})), 60.f, 0.55f, DR_PLAYER, -1);
          if (police.a[k].hp >= hp0 - 0.01f) {
            __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "TUNNEL FAIL: bullet failed to damage officer in tunnel (hp=%.2f->%.2f)", hp0, police.a[k].hp);
            tf++;
          }
          // Step ragdoll for 1.5s to ensure gravity keeps body on the tunnel road (not floating upward!)
          float maxY = copP.y;
          for (int s = 0; s < 90; ++s) {
            if (police.a[k].rag >= 0) {
              police.rag[police.a[k].rag].step(1.f / 60.f);
              maxY = std::max(maxY, police.rag[police.a[k].rag].p[J_CHEST].y);
            }
          }
          if (maxY > TUN_Y + 2.2f) {
            __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "TUNNEL FAIL: shot officer ragdoll floated upward in tunnel (maxY=%.2f, floor=%.2f)", maxY, TUN_Y);
            tf++;
          }
          police.drop(k);
        }
      }
      // Verify Secret Tape pickup + save roundtrip!
      places.secretTape[0] = false;
      places.secretTapes = 0;
      hero.p = SECRET_TAPE_POS;
      hero.mode = PM_FOOT;
      hero.dead = hero.busted = false;
      places.step(1.f / 60.f);
      if (!places.secretTape[0]) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "TUNNEL FAIL: secret tape failed to collect at SECRET_TAPE_POS");
        tf++;
      }
      SaveData sd = saves.take(), sd2;
      if (!Saves::parse(Saves::text(sd), sd2) || !sd2.secretTape || !(sd2.secretTapes & 1ull)) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "TUNNEL FAIL: secret_tape save/load roundtrip failed");
        tf++;
      }
      places.secretTape[0] = false;
      places.secretTapes = 0;
      __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "TUNNEL+MAINT+SKATEPARK AUDIT failures=%d (routeW=%zu routeE=%zu)", tf, routeW.size(), routeE.size());
      if (tf > 0) rc = 1;
    }
    if (drainGlErrors("verify-all-ext") != 0) rc = 1;
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "=== VERIFY ALL EXTENSIONS %s ===", rc == 0 ? "PASSED" : "FAILED");
  }

  if (!opt.inspectLandmark.empty()) {
    const ExtLandmarkDesc *d = extLandmarkBySlug(opt.inspectLandmark.c_str());
    if (!d) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "Unknown extension landmark slug: %s", opt.inspectLandmark.c_str());
      rc = 1;
    } else {
      const std::string dir = opt.outDir.empty() ? ("/tmp/gridlock-inspect/" + opt.inspectLandmark) : opt.outDir;
      if (auditLandmark(*d, dir, pw, ph, baseScale) != 0) rc = 1;
    }
  }

  if (!opt.inspectVehicle.empty()) {
    int k = vehKindBySlug(opt.inspectVehicle.c_str());
    if (k < 0) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "Unknown vehicle slug: %s", opt.inspectVehicle.c_str());
      rc = 1;
    } else {
      const std::string dir = opt.outDir.empty() ? ("/tmp/gridlock-inspect/" + opt.inspectVehicle) : opt.outDir;
      if (auditVehicle(k, dir, pw, ph, baseScale) != 0) rc = 1;
    }
  }

  if (!opt.inspectVignette.empty()) {
    const ExtVignetteDesc *v = extVignetteBySlug(opt.inspectVignette.c_str());
    if (!v) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "Unknown vignette slug: %s", opt.inspectVignette.c_str());
      rc = 1;
    } else {
      const std::string dir = opt.outDir.empty() ? ("/tmp/gridlock-inspect/" + opt.inspectVignette) : opt.outDir;
      ensureDir(dir);
      if (CasinoCity::contains({v->x, NJ_Y, v->z})) {
        if (!inspectCasinoSite(*v, dir, pw, ph, baseScale)) rc = 1;
      } else {
        // Piers/islands/waterfront sites may sit over water or riverbed; floor at 0.5 m.
        const float rawGy = terrainY(v->x, v->z);
        const float gy = rawGy < 0.0f ? fmaxf(rawGy, 0.5f) : rawGy;
        const float dist = std::max(10.f, v->r * 1.8f);
        renderInspectShot(dir + "/day.ppm", {v->x - dist, gy + 3.5f, v->z + dist}, {v->x, gy + 1.8f, v->z}, 14.5f, pw, ph, baseScale);
        renderInspectShot(dir + "/dusk.ppm", {v->x + dist, gy + 3.5f, v->z + dist}, {v->x, gy + 1.8f, v->z}, 18.5f, pw, ph, baseScale);
        renderInspectShot(dir + "/aerial.ppm", {v->x, gy + dist * 1.3f, v->z + dist * 1.1f}, {v->x, gy + 1.0f, v->z}, 12.0f, pw, ph, baseScale);
      }
    }
  }

  if (!opt.inspectBatch.empty()) {
    const std::string dir = opt.outDir.empty() ? "/tmp/gridlock-inspect/batch" : opt.outDir;
    ensureDir(dir);
    FILE *mf = fopen(opt.inspectBatch.c_str(), "rb");
    if (!mf) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "Failed to open --inspect-batch manifest: %s", opt.inspectBatch.c_str());
      rc = 1;
    } else {
      char lineBuf[2048];
      int lineNo = 0;
      while (fgets(lineBuf, sizeof(lineBuf), mf)) {
        lineNo++;
        std::string line = trimCopy(lineBuf);
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> fields;
        size_t pos = 0;
        while (pos <= line.size()) {
          size_t sep = line.find('|', pos);
          fields.push_back(trimCopy((sep == std::string::npos) ? line.substr(pos) : line.substr(pos, sep - pos)));
          if (sep == std::string::npos) break;
          pos = sep + 1;
        }
        if (fields.size() < 3 || fields[0].empty()) {
          __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "Batch manifest line %d invalid (need name|eye|look): %s", lineNo, line.c_str());
          rc = 1;
          continue;
        }
        vec3 eye{}, look{};
        if (!parseVec3Arg(fields[1].c_str(), eye) || !parseVec3Arg(fields[2].c_str(), look)) {
          __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "Batch manifest line %d invalid vec3: %s", lineNo, line.c_str());
          rc = 1;
          continue;
        }
        float hour = (fields.size() > 3 && !fields[3].empty()) ? clampf((float)atof(fields[3].c_str()), 0.0f, 23.99f) : 14.0f;
        float fov = (fields.size() > 4 && !fields[4].empty()) ? (float)atof(fields[4].c_str()) : 0.90f;
        float rain = (fields.size() > 5 && !fields[5].empty()) ? (float)atof(fields[5].c_str()) : 0.0f;
        float fog = (fields.size() > 6 && !fields[6].empty()) ? (float)atof(fields[6].c_str()) : 0.0f;
        int heroFlag = (fields.size() > 7 && !fields[7].empty()) ? atoi(fields[7].c_str()) : 0;
        const std::string outPath = dir + "/" + fields[0] + ".ppm";
        // Wardrobe fixture: category, style, dye, logo, viewing angle in degrees.
        if (fields.size()>8 && !fields[8].empty()) {
          int c,id,dye,logo,angle;
          if (sscanf(fields[8].c_str(),"%d,%d,%d,%d,%d",&c,&id,&dye,&logo,&angle)!=5 ||
              c<0 || c>=5 || id<0 || id>=Outfits::count[c] || dye<0 || dye>=12 || logo<0 || logo>6) {
            rc=1;
            continue;
          }
          Front saved=front;
          front.openWardrobe();
          front.selectCategory(c);
          front.row=c;
          front.turn=angle*PI/180;
          for(int k=0;k<4;k++) {
            front.draft.color[k]=(dye+3*k)%12;
            front.draft.logo[k]=logo;
            front.draft.style[k]=id%Outfits::count[k];
          }
          front.draft.style[c]=id;
          front.draft.color[std::min(c,3)]=dye;
          front.studio(0,pw,ph);
          ink.begin(0,pw,ph);
          front.propertyMenu();
          ink.flush();
          R.freeTarget(front.studioTarget);
          front=saved;
          if (!writePpmScreenshot(outPath,pw,ph) || drainGlErrors("wardrobe")) rc=1;
          continue;
        }
        if (fields.size() > 9 && !fields[9].empty()) {
          if (!renderPersonShot(outPath, fields[9], eye, look, hour, pw, ph, baseScale, fov, rain, fog) || drainGlErrors("person")) {
            fprintf(stderr, "Batch manifest line %d: person shot failed: %s\n", lineNo, fields[9].c_str());
            rc = 1;
          }
          continue;
        }
        if (!renderInspectShot(outPath, eye, look, hour, pw, ph, baseScale, heroFlag != 0, fov, rain, fog)) {
          rc = 1;
        } else {
          printf("BATCH SHOT READY: %s\n", outPath.c_str());
          fflush(stdout);
        }
      }
      fclose(mf);
    }
  }

  if (opt.hasInspectPoint) {
    const std::string path = opt.screenshot.empty() ? "/tmp/gridlock-inspect/point.ppm" : opt.screenshot;
    if (!renderInspectShot(path, opt.inspectEye, opt.inspectLook, opt.inspectHour, pw, ph, baseScale)) rc = 1;
  }

  if (opt.testDestruction) {
    const std::string dir = opt.outDir.empty() ? "/tmp/gridlock-inspect/destruction" : opt.outDir;
    if (auditDestruction(dir, pw, ph, baseScale) != 0) rc = 1;
  }

  if (opt.checkReplay) {
    if (auditReplay(pw, ph, baseScale) != 0) rc = 1;
    if (drainGlErrors("check-replay") != 0) rc = 1;
  }

  const bool didInspect = opt.verifyAllExt || opt.checkReplay || opt.testDestruction || opt.dumpAtlasStats || opt.dumpWorldJson ||
                          !opt.probePoints.empty() || !opt.inspectLandmark.empty() || !opt.inspectVehicle.empty() ||
                          !opt.inspectVignette.empty() || !opt.inspectBatch.empty() || opt.hasInspectPoint;

  if (opt.smokeTest) {
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "=== SMOKE TEST START (%dx%d scale=%.2f) ===", pw, ph, baseScale);

    // Off-grid parking must be inside a streamable tile or the cars stay visual-only.
    std::vector<Kit::Spot> parking;
    Kit::extraSpots(parking);
    for (const auto &spot : parking) {
      bool covered = false;
      for (const auto &tile : W.tile)
        if (tile->kind != TK_WATER && tile->dist(spot.p) == 0) {
          covered = true;
          break;
        }
      if (!covered) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL: uncovered parking spot at %.2f, %.2f", spot.p.x, spot.p.z);
        rc = 1;
      }
    }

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

    // Check actual vehicle promotion in the previously uncovered areas.
    for (vec3 focus : {vec3{-610, CURB, 641}, vec3{-665, 9, -285}, vec3{-1245, NJ_LOW, 598}}) {
      W.stream(focus, {}, true);
      // Parking updates every other traffic tick.
      for (int tick = 0; tick < 2; ++tick) traffic.step(DT, focus);
      int active = 0;
      for (const auto &spot : traffic.spot)
        if (len(spot.p - focus) < 30 && spot.car >= 0 && cars.v[spot.car].on) ++active;
      __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "Waterfront parking at %.0f, %.0f: %d active vehicles", focus.x, focus.z, active);
      if (!active) rc = 1;
    }

    if (!checkSkitch()) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FAIL: skitch controls");
      rc = 1;
    } else {
      __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "PASS: skitch controls");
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
  } else if (!didInspect) {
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
  gSdl.setHint("SDL_IME_SHOW_UI", "0");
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
  gSdl.stopTextInput();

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

  bool loadCancelled = false;
  double lastLoadDraw = -1.0;
  float lastLoadK = -1.0f;
  auto showLoading = [&](float k) {
    SdlEvent ev;
    while (gSdl.pollEvent(&ev)) {
      if (ev.type == kSdlQuit || (ev.type == kSdlWindowEvent && ev.window.event == kSdlWindowEventClose)) {
        loadCancelled = true;
      } else if (ev.type == kSdlWindowEvent && ev.window.event == kSdlWindowEventSizeChanged) {
        gSdl.glGetDrawableSize(win, &pw, &ph);
        pw = std::max(1, pw);
        ph = std::max(1, ph);
        if (opt.scaleOverride <= 0.0f) baseScale = std::min(1.0f, 1700.0f / pw);
      }
    }
    const double nowT = nowSec();
    if (lastLoadDraw >= 0.0 && (nowT - lastLoadDraw) < 0.016 && fabsf(k - lastLoadK) < 0.05f) return;
    lastLoadDraw = nowT;
    lastLoadK = k;
    gSdl.glGetDrawableSize(win, &pw, &ph);
    pw = std::max(1, pw);
    ph = std::max(1, ph);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    gSdl.glSwapWindow(win);
  };

  gGlesCaps.init();
  saves.open(Saves::folder());
  game.profileInit = opt.profileInit;
  game.init([&](float k) { showLoading(k * 0.92f); });
  if (!loadCancelled) game.warm(0, pw, ph, baseScale, [&](float k) { showLoading(0.92f + 0.08f * k); });
  game.in = Input();
  if (!loadCancelled) snd.start();

  Pacer pace;
  pace.screen(refreshHz);
  R.budget = (float)std::min(13.5, 1000.0 / pace.hz * (pace.hz > 90 ? 1.62 : 0.82));

  LinuxInput inp;
  if (!controllers.empty()) inp.usingGamepad = true;

  bool running = !loadCancelled;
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
            gSdl.stopTextInput();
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
          if (sc >= 0 && sc < 512) {
            inp.kbDown[sc] = down;
            if (down && !ev.key.repeat) inp.kbPulse[sc] = true;
          }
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

    const bool wantRelMouse = focused && (game.mode == Game::PLAY) && !places.tuneOpen;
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

#endif  // GRIDLOCK_LINUX_MAIN
