// ============================================================================
//  Android EGL + GLES 3.2 + Gamepad/KB/Mouse/Touch Host for GRIDLOCK '02
//  Included directly at the end of src/gridlock.cpp under #ifndef GAME_TEST
// ============================================================================

#include <android/asset_manager_jni.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <jni.h>
#include <time.h>

#include <atomic>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

#include "touch_osd.h"

namespace android_host {

static JavaVM *gJvm = nullptr;
static jobject gActivityObj = nullptr;
static jmethodID gFinishMethod = nullptr;

static void requestActivityFinish() {
  if (!gJvm || !gActivityObj || !gFinishMethod) return;
  JNIEnv *env = nullptr;
  bool attached = false;
  if (gJvm->GetEnv((void **)&env, JNI_VERSION_1_6) != JNI_OK) {
    if (gJvm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env) return;
    attached = true;
  }
  env->CallVoidMethod(gActivityObj, gFinishMethod);
  if (env->ExceptionCheck()) env->ExceptionClear();
  if (attached) gJvm->DetachCurrentThread();
}

static double now() {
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

// Logical source IDs for multi-source Held tracking
enum {
  ASRC_KB_BASE = 0,       // Android keycodes 0..255
  ASRC_GP_BASE = 256,     // Gamepad virtual actions
  ASRC_GP_A = 256,
  ASRC_GP_B,
  ASRC_GP_X,
  ASRC_GP_Y,
  ASRC_GP_L1,
  ASRC_GP_R1,
  ASRC_GP_L2,
  ASRC_GP_R2,
  ASRC_GP_L3,
  ASRC_GP_R3,
  ASRC_GP_START,
  ASRC_GP_SELECT,
  ASRC_GP_DUP,
  ASRC_GP_DDOWN,
  ASRC_GP_DLEFT,
  ASRC_GP_DRIGHT,
  ASRC_GP_LS_UP,
  ASRC_GP_LS_DOWN,
  ASRC_GP_LS_LEFT,
  ASRC_GP_LS_RIGHT,
  ASRC_MOUSE_LEFT,
  ASRC_MOUSE_RIGHT,
  ASRC_TOTAL = 320
};

struct InputState {
  std::mutex mu;
  bool kbDown[256] = {};
  bool gpDown[32] = {};  // indexed by (ASRC_GP_xxx - ASRC_GP_BASE)
  bool mouseLeft = false, mouseRight = false;
  float rawLx = 0, rawLy = 0;  // left stick raw (-1..1, +y down from Android)
  float rawRx = 0, rawRy = 0;  // right stick raw (-1..1, +y down from Android)
  float rawLt = 0, rawRt = 0;  // triggers 0..1
  bool analogLt = false, analogRt = false;  // the trigger has reported a part-way value, so its button press is ignored
  float hatX = 0, hatY = 0;

  // Queued deltas / menu pointer events
  float accMx = 0, accMy = 0, accWheel = 0;
  float ptrX = 0.5f, ptrY = 0.5f;
  bool ptrMoved = false, ptrPress = false, ptrClick = false;
  bool anyPressed = false;
  bool usingGamepad = false;
  bool hideOsdRequested = false;

  struct TouchEv {
    int id, action;
    float nx, ny;
  };
  std::vector<TouchEv> touchQueue;
  uint32_t prevOsdMask = 0;

  // One-shot pulse queue for instant actions (weapon cycle, map, pause, etc.)
  std::vector<int> pulses;

  // Menu repeat timers for stick/dpad navigation
  float repTimerY = 0, repTimerX = 0;
  int lastMenuDy = 0, lastMenuDx = 0;

  // Previous merged button state (render thread only)
  bool prevKey[K_COUNT] = {};
  bool freeAim = false;
  bool prevGp[32] = {};
  bool prevKb[256] = {};
  int curWeaponSlot = 0;
};

static int mapAndroidKey(int kc) {
  switch (kc) {
    case AKEYCODE_W:
    case AKEYCODE_DPAD_UP:
      return K_UP;
    case AKEYCODE_S:
    case AKEYCODE_DPAD_DOWN:
      return K_DOWN;
    case AKEYCODE_A:
    case AKEYCODE_DPAD_LEFT:
      return K_LEFT;
    case AKEYCODE_D:
    case AKEYCODE_DPAD_RIGHT:
      return K_RIGHT;
    case AKEYCODE_SPACE:
      return K_OLLIE;
    case AKEYCODE_J:
      return K_KICK;
    case AKEYCODE_K:
      return K_HEEL;
    case AKEYCODE_L:
      return K_SHOVE;
    case AKEYCODE_U:
      return K_TRE;
    case AKEYCODE_I:
      return K_HARD;
    case AKEYCODE_O:
      return K_IMP;
    case AKEYCODE_N:
      return K_INDY;
    case AKEYCODE_M:
      return K_METHOD;
    case AKEYCODE_SHIFT_LEFT:
    case AKEYCODE_SHIFT_RIGHT:
      return K_MANUAL;
    case AKEYCODE_Z:
      return K_REPLAY;
    case AKEYCODE_C:
      return K_CAM;
    case AKEYCODE_R:
      return K_RESET;
    case AKEYCODE_B:
      return K_MUSIC;
    case AKEYCODE_P:
    case AKEYCODE_ESCAPE:
      return K_PAUSE;
    case AKEYCODE_TAB:
      return K_HELP;
    case AKEYCODE_F:
      return K_ENTER;
    case AKEYCODE_G:
      return K_BOARD;
    case AKEYCODE_H:
      return K_HORN;
    case AKEYCODE_E:
      return K_ACT;
    case AKEYCODE_Q:
      return K_Q;
    case AKEYCODE_X:
      return K_X;
    case AKEYCODE_V:
      return K_V;
    case AKEYCODE_T:
      return K_T;
    case AKEYCODE_1:
      return K_1;
    case AKEYCODE_2:
      return K_2;
    case AKEYCODE_3:
      return K_3;
    case AKEYCODE_4:
      return K_4;
    case AKEYCODE_5:
      return K_5;
    case AKEYCODE_6:
      return K_6;
    case AKEYCODE_ENTER:
    case AKEYCODE_NUMPAD_ENTER:
    case AKEYCODE_DPAD_CENTER:
      return K_OK;
    case AKEYCODE_CTRL_LEFT:
    case AKEYCODE_CTRL_RIGHT:
      return K_FIRE;
    default:
      return -1;
  }
}

struct Engine {
  std::thread renderThread;
  std::mutex mu;
  std::condition_variable cv;

  ANativeWindow *pendingWin = nullptr;
  ANativeWindow *activeWin = nullptr;
  bool surfaceChanged = false;
  bool surfaceDestroyed = false;
  bool paused = false;
  bool quit = false;
  bool initialized = false;
  bool audioStarted = false;
  float refreshHz = 60.0f;

  EGLDisplay display = EGL_NO_DISPLAY;
  EGLContext context = EGL_NO_CONTEXT;
  EGLSurface surface = EGL_NO_SURFACE;
  EGLConfig config = nullptr;
  int pw = 1, ph = 1;
  float scale = 1.0f;

  Pacer pace;
  InputState inp;
  TouchOsd osd;

  void initEGL() {
    display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    eglInitialize(display, nullptr, nullptr);

    const EGLint attribs[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 0,
        EGL_NONE,
    };
    EGLint numCfg = 0;
    eglChooseConfig(display, attribs, &config, 1, &numCfg);
    if (numCfg <= 0) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "eglChooseConfig failed");
      return;
    }

    const EGLint ctxAttribs[] = {
        EGL_CONTEXT_MAJOR_VERSION, 3,
        EGL_CONTEXT_MINOR_VERSION, 2,
        EGL_NONE,
    };
    context = eglCreateContext(display, config, EGL_NO_CONTEXT, ctxAttribs);
    if (context == EGL_NO_CONTEXT) {
      const EGLint ctxAttribs30[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 0, EGL_NONE};
      context = eglCreateContext(display, config, EGL_NO_CONTEXT, ctxAttribs30);
    }
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "EGL initialized (context=%p)", context);
  }

  bool attachSurface(ANativeWindow *win) {
    detachSurface();
    if (!win || display == EGL_NO_DISPLAY || context == EGL_NO_CONTEXT) return false;
    surface = eglCreateWindowSurface(display, config, win, nullptr);
    if (surface == EGL_NO_SURFACE) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "eglCreateWindowSurface failed: 0x%x", eglGetError());
      return false;
    }
    if (!eglMakeCurrent(display, surface, surface, context)) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "eglMakeCurrent failed: 0x%x", eglGetError());
      eglDestroySurface(display, surface);
      surface = EGL_NO_SURFACE;
      return false;
    }
    eglSwapInterval(display, 1);
    EGLint w = 1, h = 1;
    eglQuerySurface(display, surface, EGL_WIDTH, &w);
    eglQuerySurface(display, surface, EGL_HEIGHT, &h);
    pw = std::max(1, (int)w);
    ph = std::max(1, (int)h);
    scale = std::min(1.0f, 1700.0f / pw);
    pace.screen(refreshHz);
    R.budget = (float)std::min(13.5, 1000.0 / pace.hz * (pace.hz > 90 ? 1.62 : 0.82));
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "EGL surface attached: %dx%d scale=%.3f hz=%.1f", pw, ph, scale, pace.hz);
    return true;
  }

  void detachSurface() {
    if (display != EGL_NO_DISPLAY) {
      eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
      if (surface != EGL_NO_SURFACE) {
        eglDestroySurface(display, surface);
        surface = EGL_NO_SURFACE;
      }
    }
  }

  void destroyEGL() {
    detachSurface();
    if (display != EGL_NO_DISPLAY) {
      if (context != EGL_NO_CONTEXT) {
        eglDestroyContext(display, context);
        context = EGL_NO_CONTEXT;
      }
      eglTerminate(display);
      display = EGL_NO_DISPLAY;
    }
  }

  double lastLoadDraw = -1.0;
  float lastLoadK = -1.0f;
  void showLoading(float k) {
    if (surface == EGL_NO_SURFACE) return;
    {
      std::lock_guard<std::mutex> lk(mu);
      if (quit || surfaceDestroyed) return;
    }
    const double nowT = now();
    if (lastLoadDraw >= 0.0 && (nowT - lastLoadDraw) < 0.016 && fabsf(k - lastLoadK) < 0.05f) return;
    lastLoadDraw = nowT;
    lastLoadK = k;
    EGLint w = pw, h = ph;
    eglQuerySurface(display, surface, EGL_WIDTH, &w);
    eglQuerySurface(display, surface, EGL_HEIGHT, &h);
    pw = std::max(1, (int)w);
    ph = std::max(1, (int)h);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    eglSwapBuffers(display, surface);
  }

  void cycleWeapon(int dir, std::vector<int> &extraHits) {
    int cur = hero.weapon;
    for (int step = 1; step <= WP_N; step++) {
      int cand = (cur + dir * step + WP_N * 4) % WP_N;
      if (hero.has[cand]) {
        extraHits.push_back(K_1 + cand);
        return;
      }
    }
  }

  // Merge keyboard, gamepad (context-aware!), mouse, and touch into game.in
  void pumpInput(float dt) {
    bool kb[256];
    bool gp[32];
    bool mL, mR;
    float rLx, rLy, rRx, rRy, rLt, rRt, hX, hY;
    float mx, my, wh;
    float px, py;
    bool pMoved, pPress, pClick, any, useGp, hideOsd, anLt, anRt;
    std::vector<int> pulses;
    std::vector<InputState::TouchEv> touches;

    {
      std::lock_guard<std::mutex> lk(inp.mu);
      memcpy(kb, inp.kbDown, sizeof(kb));
      memcpy(gp, inp.gpDown, sizeof(gp));
      mL = inp.mouseLeft;
      mR = inp.mouseRight;
      rLx = inp.rawLx;
      rLy = inp.rawLy;
      rRx = inp.rawRx;
      rRy = inp.rawRy;
      rLt = inp.rawLt;
      rRt = inp.rawRt;
      anLt = inp.analogLt;
      anRt = inp.analogRt;
      hX = inp.hatX;
      hY = inp.hatY;
      mx = inp.accMx;
      my = inp.accMy;
      wh = inp.accWheel;
      inp.accMx = inp.accMy = inp.accWheel = 0;
      px = inp.ptrX;
      py = inp.ptrY;
      pMoved = inp.ptrMoved;
      pPress = inp.ptrPress;
      pClick = inp.ptrClick;
      inp.ptrMoved = inp.ptrClick = false;
      any = inp.anyPressed;
      inp.anyPressed = false;
      useGp = inp.usingGamepad;
      hideOsd = inp.hideOsdRequested;
      inp.hideOsdRequested = false;
      pulses.swap(inp.pulses);
      touches.swap(inp.touchQueue);
    }

    // Update Touch OSD layout & process multi-touch events
    const float canvasH = 720.f;
    const float canvasW = canvasH * pw / std::max(1, ph);
    osd.rebuildLayout(canvasW, canvasH, game.mode, hero.mode, hero.veh, hero.weapon);
    if (hideOsd) osd.hide();
    if (game.mode == Game::PLAY || game.mode == Game::REPLAY) {
      for (const auto &te : touches) osd.onTouch(te.id, te.action, te.nx, te.ny, canvasW, canvasH, game.mode);
    } else if (!osd.fingers.empty()) {
      osd.resetTouches();
    }

    // Fold D-pad hat into gpDown slots
    gp[ASRC_GP_DLEFT - ASRC_GP_BASE] |= (hX < -0.5f);
    gp[ASRC_GP_DRIGHT - ASRC_GP_BASE] |= (hX > 0.5f);
    gp[ASRC_GP_DUP - ASRC_GP_BASE] |= (hY < -0.5f);
    gp[ASRC_GP_DDOWN - ASRC_GP_BASE] |= (hY > 0.5f);

    // Radial deadzones for sticks
    float lx = 0, lyDown = 0, rx = 0, ry = 0;
    radialDeadzone(rLx, rLy, 0.14f, lx, lyDown);
    radialDeadzone(rRx, rRy, 0.14f, rx, ry);
    float ly = -lyDown;  // +1 = forward/up
    float lt = deadzone(rLt, 0.08f);
    float rt = deadzone(rRt, 0.08f);

    // L2/R2 button presses count as a full pull only on controllers without analog triggers
    if (gp[ASRC_GP_L2 - ASRC_GP_BASE] && !anLt) lt = 1.0f;
    if (gp[ASRC_GP_R2 - ASRC_GP_BASE] && !anRt) rt = 1.0f;

    auto gOn = [&](int id) -> bool { return gp[id - ASRC_GP_BASE]; };
    auto gHit = [&](int id) -> bool {
      int idx = id - ASRC_GP_BASE;
      return gp[idx] && !inp.prevGp[idx];
    };

    // Merge Touch OSD virtual stick, triggers, and camera look when OSD is visible
    if (osd.visible && (game.mode == Game::PLAY || game.mode == Game::REPLAY)) {
      if (fabsf(osd.lx) > fabsf(lx)) lx = osd.lx;
      if (fabsf(osd.ly) > fabsf(ly)) ly = osd.ly;
      if (osd.isDown(OSD_RT)) rt = 1.0f;
      if (osd.isDown(OSD_LT)) lt = 1.0f;
      mx += osd.lookDx;
      my += osd.lookDy;
      osd.lookDx = osd.lookDy = 0;
    }

    Input &in = game.in;
    gGamepadActive = useGp;
    in.gamepad = useGp || osd.visible;
    in.lx = lx;
    in.ly = ly;
    in.rx = rx;
    in.ry = ry;
    in.lt = lt;
    in.rt = rt;
    in.mx += mx;
    in.my += my;
    if (any) in.any = true;

    // Menu / map touch & mouse pointer forwarding
    if (game.mode == Game::TITLE || game.mode == Game::PAUSE || places.tuneOpen) {
      if (wh != 0) front.wheel += wh;
      if (pMoved) front.point(px, py);
      front.press = pPress;
      if (pClick) {
        front.point(px, py);
        front.click = true;
      }
    }

    bool nextDown[K_COUNT] = {};
    std::vector<int> extraHits = pulses;

    // 1. Hardware keyboard
    for (int kc = 0; kc < 256; kc++) {
      if (!kb[kc]) continue;
      int gk = mapAndroidKey(kc);
      if (hero.mode == PM_CAR && hero.veh >= 0 && cars.v[hero.veh].s().cls == VC_AIRCRAFT && game.mode != Game::PAUSE) {
        if (kc == AKEYCODE_DPAD_UP) gk = K_DIVE_AIR;
        if (kc == AKEYCODE_DPAD_DOWN) gk = K_CLIMB_AIR;
      }
      if (gk >= 0) nextDown[gk] = true;
    }
    if (mL) nextDown[K_FIRE] = true;
    if (mR) nextDown[K_AIM] = true;

    // 2. Context-aware Gamepad mapping
    const bool inMenu = (game.mode == Game::TITLE || game.mode == Game::PAUSE || places.tuneOpen);
    const bool inReplay = (game.mode == Game::REPLAY);
    const bool onBoard = (hero.mode == PM_BOARD);
    const bool inCar = (hero.mode == PM_CAR);
    const bool onBike = (hero.mode == PM_BIKE);
    const bool inAirBoard = onBoard && (sk8.st == SK_AIR || sk8.st == SK_GRIND);
    const bool inAirBike = onBike && hero.veh >= 0 && gBikes[hero.veh].mode != BM_ROLL;

    if (lt <= .30f || hero.mode != PM_FOOT || inMenu || inReplay) inp.freeAim = false;
    if (inMenu) {
      const bool onMap = (front.page == Front::CHART);
      if (gOn(ASRC_GP_A)) nextDown[K_OK] = true;
      if (gOn(ASRC_GP_B) || gOn(ASRC_GP_START)) nextDown[K_PAUSE] = true;
      if (gOn(ASRC_GP_SELECT)) nextDown[onMap ? K_METHOD : K_HELP] = true;
      if (gOn(ASRC_GP_R3)) nextDown[K_RESET] = true;
      if (gOn(ASRC_GP_L1)) nextDown[K_Q] = true;
      if (gOn(ASRC_GP_R1)) nextDown[K_ACT] = true;

      if (onMap) {
        if (gOn(ASRC_GP_DUP)) nextDown[K_UP] = true;
        if (gOn(ASRC_GP_DDOWN)) nextDown[K_DOWN] = true;
        if (gOn(ASRC_GP_DLEFT)) nextDown[K_LEFT] = true;
        if (gOn(ASRC_GP_DRIGHT)) nextDown[K_RIGHT] = true;
        if (gOn(ASRC_GP_X)) nextDown[K_ENTER] = true;
        if (gOn(ASRC_GP_Y)) nextDown[K_T] = true;
      } else {
        // Discrete menu navigation with smooth repeat for stick & D-pad
        int dy = (gOn(ASRC_GP_DDOWN) || ly < -0.50f) ? 1 : (gOn(ASRC_GP_DUP) || ly > 0.50f) ? -1 : 0;
        int dx = (gOn(ASRC_GP_DRIGHT) || lx > 0.50f) ? 1 : (gOn(ASRC_GP_DLEFT) || lx < -0.50f) ? -1 : 0;
        if (dy != 0) {
          if (dy != inp.lastMenuDy) {
            extraHits.push_back(dy > 0 ? K_DOWN : K_UP);
            inp.repTimerY = 0.34f;
          } else {
            inp.repTimerY -= dt;
            if (inp.repTimerY <= 0) {
              extraHits.push_back(dy > 0 ? K_DOWN : K_UP);
              inp.repTimerY = 0.13f;
            }
          }
        } else {
          inp.repTimerY = 0;
        }
        if (dx != 0) {
          if (dx != inp.lastMenuDx) {
            extraHits.push_back(dx > 0 ? K_RIGHT : K_LEFT);
            inp.repTimerX = 0.34f;
          } else {
            inp.repTimerX -= dt;
            if (inp.repTimerX <= 0) {
              extraHits.push_back(dx > 0 ? K_RIGHT : K_LEFT);
              inp.repTimerX = 0.13f;
            }
          }
        } else {
          inp.repTimerX = 0;
        }
        inp.lastMenuDy = dy;
        inp.lastMenuDx = dx;
      }
    } else if (inReplay) {
      if (gOn(ASRC_GP_A) || gOn(ASRC_GP_B) || gOn(ASRC_GP_START)) nextDown[K_PAUSE] = true;
      if (gOn(ASRC_GP_X) || gOn(ASRC_GP_DLEFT)) nextDown[K_REPLAY] = true;
      if (gOn(ASRC_GP_R1) || gOn(ASRC_GP_DDOWN)) nextDown[K_CAM] = true;
      if (gOn(ASRC_GP_L1)) nextDown[K_LEFT] = true;
      if (gOn(ASRC_GP_DRIGHT)) nextDown[K_RIGHT] = true;
      if (gOn(ASRC_GP_Y)) nextDown[K_RESET] = true;
      if (lt > 0.35f) nextDown[K_MANUAL] = true;
    } else {
      // Gameplay (PLAY)
      if (gOn(ASRC_GP_START)) nextDown[K_PAUSE] = true;
      if (gOn(ASRC_GP_SELECT)) nextDown[K_METHOD] = true;  // City Map
      if (gOn(ASRC_GP_A)) nextDown[K_OLLIE] = true;        // Jump / Ollie / Handbrake / BMX Hop

      // Left stick horizontal drives digital left/right for menus, rails, spin.
      // Left stick vertical only drives K_UP/K_DOWN where appropriate (foot, swim, manual/wheelie balance, bike air flips) —
      // NEVER accelerates/brakes cars, bikes, or skateboard (triggers exclusively handle gas/push and brake!).
      if (!inCar) {
        if (ly > 0.38f) nextDown[K_UP] = true;
        if (ly < -0.38f) nextDown[K_DOWN] = true;
      }
      if (lx < -0.38f) nextDown[K_LEFT] = true;
      if (lx > 0.38f) nextDown[K_RIGHT] = true;

      // D-pad common shortcuts
      if (gHit(ASRC_GP_DLEFT)) extraHits.push_back(K_REPLAY);
      if (gHit(ASRC_GP_DDOWN)) {
        if (hero.mode == PM_FOOT)
          cycleWeapon(-1, extraHits);
        else
          extraHits.push_back(K_CAM);
      }
      if (gHit(ASRC_GP_DUP)) {
        if (hero.mode == PM_FOOT)
          cycleWeapon(+1, extraHits);
        else
          extraHits.push_back(K_MUSIC);
      }
      if (gHit(ASRC_GP_DRIGHT)) {
        if (missions.failed >= 0)
          extraHits.push_back(K_T);
        else if (hero.mode == PM_FOOT)
          extraHits.push_back(K_CAM);
        else
          extraHits.push_back(K_RESET);
      }

      if (onBoard) {
        // Skateboard mode (Tony Hawk-inspired layout; RT=push, LT=brake via Skater::ground)
        if (gOn(ASRC_GP_R1) || gOn(ASRC_GP_L3)) nextDown[K_MANUAL] = true;
        if (gOn(ASRC_GP_R3)) nextDown[K_BOARD] = true;
        if (gOn(ASRC_GP_Y)) {
          if (player.nearVeh >= 0)
            nextDown[K_ENTER] = true;
          else
            nextDown[K_BOARD] = true;
        }
        if (inAirBoard) {
          // Air tricks: X=Kickflip, B=Heelflip, LB=Shove-it; L2/R2 modifiers: 360 Flip, Hardflip, Impossible; L2/R2 alone = Grabs
          if (lt > 0.35f) {
            if (gOn(ASRC_GP_X))
              nextDown[K_TRE] = true;
            else if (gOn(ASRC_GP_B))
              nextDown[K_HARD] = true;
            else
              nextDown[K_INDY] = true;
          } else if (rt > 0.35f) {
            if (gOn(ASRC_GP_X))
              nextDown[K_IMP] = true;
            else
              nextDown[K_METHOD] = true;
          } else {
            if (gOn(ASRC_GP_X)) nextDown[K_KICK] = true;
            if (gOn(ASRC_GP_B)) nextDown[K_HEEL] = true;
            if (gOn(ASRC_GP_L1) && (gHit(ASRC_GP_L1) || inp.prevKey[K_SHOVE])) nextDown[K_SHOVE] = true;
          }
        } else {
          // On ground / rail (push & brake come purely from in.rt / in.lt!)
          if (gOn(ASRC_GP_L1) && (gHit(ASRC_GP_L1) || inp.prevKey[K_ACT])) nextDown[K_ACT] = true;  // Grab car bumper / interact
          if (gOn(ASRC_GP_X)) nextDown[K_KICK] = true;  // Prep flip / kick
          if (gOn(ASRC_GP_B)) nextDown[K_HEEL] = true;
        }
      } else if (inCar || onBike) {
        // Vehicle / BMX / Motorcycle mode (GTA layout; RT=gas/pedal, LT=brake/reverse)
        if (gOn(ASRC_GP_Y)) nextDown[K_ENTER] = true;     // Exit vehicle
        if (gOn(ASRC_GP_L3)) nextDown[K_HORN] = true;     // Horn / Police Siren
        if (gOn(ASRC_GP_R3)) nextDown[K_V] = true;        // Look back
        if (gOn(ASRC_GP_R1)) nextDown[K_MANUAL] = true;   // Wheelie / Manual
        if (onBike && inAirBike) {
          if (lt > 0.35f) {
            if (gOn(ASRC_GP_X))
              nextDown[K_TRE] = true;
            else if (gOn(ASRC_GP_B))
              nextDown[K_HARD] = true;
            else if (gOn(ASRC_GP_L1))
              nextDown[K_IMP] = true;
            else
              nextDown[K_INDY] = true;
          } else if (rt > 0.35f) {
            nextDown[K_METHOD] = true;
          } else {
            if (gOn(ASRC_GP_X)) nextDown[K_KICK] = true;
            if (gOn(ASRC_GP_B)) nextDown[K_HEEL] = true;
            if (gOn(ASRC_GP_L1)) nextDown[K_SHOVE] = true;
          }
        } else {
          if (gOn(ASRC_GP_B)) nextDown[K_HORN] = true;
          if (gOn(ASRC_GP_X)) nextDown[K_ACT] = true;
          if (gOn(ASRC_GP_L1)) nextDown[K_V] = true;
        }
      } else {
        // On Foot / Swimming (GTA layout)
        if (gOn(ASRC_GP_Y)) nextDown[K_ENTER] = true;     // Enter / steal vehicle
        if (gOn(ASRC_GP_L1)) nextDown[K_BOARD] = true;    // Drop / hop on skateboard
        if (gOn(ASRC_GP_R1)) nextDown[K_ACT] = true;      // Talk / buy / phone / enter shop
        if (gOn(ASRC_GP_B)) nextDown[K_X] = true;         // Crouch / sneak
        if (gOn(ASRC_GP_X)) nextDown[K_KICK] = true;      // Punch / swing / melee
        if (gOn(ASRC_GP_L3)) nextDown[K_MANUAL] = true;   // Sprint
        if (lt > 0.30f) {
          if (gHit(ASRC_GP_R3)) inp.freeAim = !inp.freeAim;
          nextDown[K_AIM] = true;
          if (!inp.freeAim) nextDown[K_Q] = true;
        } else if (gOn(ASRC_GP_R3)) nextDown[K_V] = true;
        if (rt > 0.30f) nextDown[K_FIRE] = true;
      }
    }

    // 3. Touch OSD virtual buttons (merged cleanly alongside gamepad/KB)
    if (osd.visible && (game.mode == Game::PLAY || game.mode == Game::REPLAY)) {
      auto oOn = [&](int id) -> bool { return osd.isDown(id); };
      auto oHit = [&](int id) -> bool { return ((osd.heldMask & (1u << id)) != 0) && ((inp.prevOsdMask & (1u << id)) == 0); };

      if (inReplay) {
        if (oOn(OSD_REP_BACK)) nextDown[K_PAUSE] = true;
        if (oHit(OSD_REP_ANGLE)) extraHits.push_back(K_CAM);
      } else {
        if (oOn(OSD_PAUSE)) nextDown[K_PAUSE] = true;
        if (oOn(OSD_MAP)) nextDown[K_METHOD] = true;
        if (oHit(OSD_CAM)) extraHits.push_back(K_CAM);
        if (oHit(OSD_REPLAY)) extraHits.push_back(K_REPLAY);
        if (oOn(OSD_A)) nextDown[K_OLLIE] = true;
        if (oHit(OSD_UTIL)) {
          if (missions.failed >= 0)
            extraHits.push_back(K_T);
          else if (hero.mode == PM_FOOT)
            cycleWeapon(+1, extraHits);
          else if (inCar || onBike)
            extraHits.push_back(K_MUSIC);
          else
            extraHits.push_back(K_RESET);
        }

        if (onBoard) {
          if (oOn(OSD_RB)) nextDown[K_MANUAL] = true;
          if (oOn(OSD_Y)) nextDown[player.nearVeh >= 0 ? K_ENTER : K_BOARD] = true;
          if (inAirBoard) {
            if (oOn(OSD_LT)) {
              if (oOn(OSD_X))
                nextDown[K_TRE] = true;
              else if (oOn(OSD_B))
                nextDown[K_HARD] = true;
              else
                nextDown[K_INDY] = true;
            } else if (oOn(OSD_RT)) {
              if (oOn(OSD_X))
                nextDown[K_IMP] = true;
              else
                nextDown[K_METHOD] = true;
            } else {
              if (oOn(OSD_X)) nextDown[K_KICK] = true;
              if (oOn(OSD_B)) nextDown[K_HEEL] = true;
              if (oOn(OSD_LB) && (oHit(OSD_LB) || inp.prevKey[K_SHOVE])) nextDown[K_SHOVE] = true;
            }
          } else {
            if (oOn(OSD_LB) && (oHit(OSD_LB) || inp.prevKey[K_ACT])) nextDown[K_ACT] = true;
            if (oOn(OSD_X)) nextDown[K_KICK] = true;
            if (oOn(OSD_B)) nextDown[K_HEEL] = true;
          }
        } else if (inCar || onBike) {
          if (oOn(OSD_Y)) nextDown[K_ENTER] = true;
          if (oOn(OSD_LB)) nextDown[K_V] = true;
          if (inCar) {
            if (oOn(OSD_RB) && hero.veh >= 0 && cars.v[hero.veh].kind == VK_VIPER) nextDown[K_FIRE] = true;
            if (oOn(OSD_RB) || oOn(OSD_B)) nextDown[K_HORN] = true;
            if (oOn(OSD_X)) nextDown[K_ACT] = true;
          } else {
            if (oOn(OSD_RB)) nextDown[K_MANUAL] = true;
            if (inAirBike) {
              if (oOn(OSD_X)) nextDown[K_KICK] = true;
              if (oOn(OSD_B)) nextDown[K_HEEL] = true;
              if (oOn(OSD_LB)) nextDown[K_SHOVE] = true;
            } else {
              if (oOn(OSD_B)) nextDown[K_HORN] = true;
              if (oOn(OSD_X)) nextDown[K_ACT] = true;
            }
          }
        } else if (hero.mode == PM_GLIDE) {
          if (oOn(OSD_Y)) nextDown[K_ENTER] = true;  // Detach paraglider
        } else {
          // On Foot / Swim
          if (oOn(OSD_Y)) nextDown[K_ENTER] = true;
          if (oOn(OSD_LB)) nextDown[K_BOARD] = true;
          if (oOn(OSD_RB)) nextDown[K_ACT] = true;
          if (oOn(OSD_B)) nextDown[K_X] = true;
          if (oOn(OSD_X)) nextDown[K_KICK] = true;
          if (oOn(OSD_LT)) {
            nextDown[K_AIM] = true;
            nextDown[K_Q] = true;
          }
          if (oOn(OSD_RT)) nextDown[K_FIRE] = true;
          // Auto-sprint when left stick pushed near full deflection on foot
          if (osd.stickActive && hypotf(osd.lx, osd.ly) > 0.90f && !oOn(OSD_LT)) nextDown[K_MANUAL] = true;
        }
      }
      inp.prevOsdMask = osd.heldMask;
    } else {
      inp.prevOsdMask = 0;
    }

    // Apply transitions -> in.down & in.hit
    for (int k = 0; k < K_COUNT; k++) {
      if (nextDown[k] && !inp.prevKey[k]) {
        in.hit[k] = true;
        in.any = true;
      }
      in.down[k] = nextDown[k];
      inp.prevKey[k] = nextDown[k];
    }
    for (int k : extraHits) {
      if (k >= 0 && k < K_COUNT) {
        in.hit[k] = true;
        in.any = true;
      }
    }
    memcpy(inp.prevGp, gp, sizeof(gp));
    memcpy(inp.prevKb, kb, sizeof(kb));
  }

  void loop() {
    initEGL();
    if (display == EGL_NO_DISPLAY || context == EGL_NO_CONTEXT) return;

    while (true) {
      bool shouldRender = false;
      {
        std::unique_lock<std::mutex> lk(mu);
        cv.wait(lk, [&] {
          return quit || surfaceChanged || surfaceDestroyed || (!paused && activeWin != nullptr);
        });
        if (quit) break;

        if (surfaceDestroyed) {
          surfaceDestroyed = false;
          detachSurface();
          if (activeWin) {
            ANativeWindow_release(activeWin);
            activeWin = nullptr;
          }
          continue;
        }

        if (surfaceChanged) {
          surfaceChanged = false;
          if (activeWin && activeWin != pendingWin) ANativeWindow_release(activeWin);
          activeWin = pendingWin;
          pendingWin = nullptr;
          if (activeWin) {
            if (!attachSurface(activeWin)) continue;
          }
        }

        shouldRender = (!paused && surface != EGL_NO_SURFACE);
      }

      if (!shouldRender) continue;

      if (!initialized) {
        gGlesCaps.init();
        gDrawTouchOsd = [this](float dt_) {
          osd.draw(dt_, game.mode);
          gTouchOsdAlpha = osd.alpha;
        };
        saves.open(Saves::folder());
        game.init([this](float k) { showLoading(k * 0.92f); });
        game.warm(0, pw, ph, scale, [this](float k) { showLoading(0.92f + 0.08f * k); });
        game.in = Input();
        initialized = true;
        snd.start();
        audioStarted = true;
        __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "Game initialized and warmed up!");
      }

      double prevT = 0.0;
      double fpsWinT = now();
      int fpsWinFrames = 0;
      double nextPresent = 0.0;
      int appliedLimit = -1;

      while (true) {
        {
          std::lock_guard<std::mutex> lk(mu);
          if (quit || surfaceChanged || surfaceDestroyed || paused || surface == EGL_NO_SURFACE) break;
        }

        snd.pollRestart();

        // Update surface dimensions if rotated/resized
        EGLint sw = pw, sh = ph;
        eglQuerySurface(display, surface, EGL_WIDTH, &sw);
        eglQuerySurface(display, surface, EGL_HEIGHT, &sh);
        if (sw > 0 && sh > 0 && (sw != pw || sh != ph)) {
          pw = (int)sw;
          ph = (int)sh;
          scale = std::min(1.0f, 1700.0f / pw);
        }

        // Apply FPS limit option changes (vsync + GPU frame budget)
        const int limHz = Front::fpsLimitHz(front.fpsLimit);
        if (limHz != appliedLimit) {
          appliedLimit = limHz;
          eglSwapInterval(display, limHz == 0 ? 0 : 1);
          R.budget = limHz == 30    ? 28.0f
                     : limHz == 40  ? 21.0f
                     : limHz == 60  ? 14.0f
                     : limHz == 90  ? 9.5f
                     : limHz == 120 ? 7.2f
                                    : 13.5f;
          nextPresent = 0.0;
        }

        const double t0 = now();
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

        pumpInput(dt);
        ears.away = paused;
        R.dozing = paused;

        game.frame(dt, 0, pw, ph, scale * R.scale);

        // Invalidate MSAA depth after post pass to save Adreno TBDR writeback bandwidth
        if (R.msFb) {
          glBindFramebuffer(GL_FRAMEBUFFER, R.msFb);
          gridlockInvalidate(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT);
          glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        const double t1 = now();
        pace.cost(std::max((float)((t1 - t0) * 1000.0), R.gpuMs));

        // Precision FPS limiter (aligned with 120Hz divisors: 30, 40, 60, 90, 120)
        if (limHz > 0) {
          const double period = 1.0 / (double)limHz;
          if (nextPresent <= 0.0 || t1 - nextPresent > period * 2.0) {
            nextPresent = t1;
          }
          nextPresent += period;
          const double wakeAt = nextPresent - 0.0012;  // 1.2ms before vsync beat
          if (wakeAt > t1) {
            glFlush();
            sleepUntil(wakeAt);
          }
        }

        const double tSwap0 = now();
        eglSwapBuffers(display, surface);
        pace.shown(tSwap0, now());

        if (front.quit) {
          break;
        }
      }

      if (front.quit) {
        break;
      }
    }

    const bool quittingApp = front.quit;
    if (initialized) {
      saves.quit();
      snd.stop();
      W.shut();
    }
    destroyEGL();
    if (activeWin) {
      ANativeWindow_release(activeWin);
      activeWin = nullptr;
    }
    if (pendingWin) {
      ANativeWindow_release(pendingWin);
      pendingWin = nullptr;
    }
    if (quittingApp) {
      __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "Save & quit complete; finishing Activity");
      requestActivityFinish();
    }
  }

  void startThread() {
    std::lock_guard<std::mutex> lk(mu);
    if (!renderThread.joinable()) {
      quit = false;
      renderThread = std::thread([this] { loop(); });
    }
  }

  void setSurface(ANativeWindow *win) {
    std::lock_guard<std::mutex> lk(mu);
    if (pendingWin) ANativeWindow_release(pendingWin);
    pendingWin = win;
    surfaceChanged = true;
    surfaceDestroyed = false;
    cv.notify_all();
  }

  void clearSurface() {
    std::lock_guard<std::mutex> lk(mu);
    if (pendingWin) {
      ANativeWindow_release(pendingWin);
      pendingWin = nullptr;
    }
    surfaceDestroyed = true;
    cv.notify_all();
  }

  void setPaused(bool p) {
    {
      std::lock_guard<std::mutex> lk(mu);
      paused = p;
      if (p) {
        if (initialized && game.mode == Game::PLAY) {
          game.mode = Game::PAUSE;
          front.openPause();
        }
        if (audioStarted) snd.pause();
      } else {
        if (audioStarted) snd.resume();
      }
    }
    cv.notify_all();
  }

  void shutdown() {
    {
      std::lock_guard<std::mutex> lk(mu);
      quit = true;
    }
    cv.notify_all();
    if (renderThread.joinable()) renderThread.join();
  }
};

static Engine gEngine;

}  // namespace android_host

extern "C" {

JNIEXPORT void JNICALL Java_com_gridlock02_app_MainActivity_nativeInit(
    JNIEnv *env, jobject thiz, jobject assetManager, jstring saveDir, jfloat refreshHz, jboolean hasGamepad) {
  env->GetJavaVM(&android_host::gJvm);
  if (android_host::gActivityObj) env->DeleteGlobalRef(android_host::gActivityObj);
  android_host::gActivityObj = env->NewGlobalRef(thiz);
  jclass cls = env->GetObjectClass(thiz);
  android_host::gFinishMethod = env->GetMethodID(cls, "finishFromNative", "()V");
  env->DeleteLocalRef(cls);

  AAssetManager *mgr = AAssetManager_fromJava(env, assetManager);
  gFontBank.init(mgr);
  if (saveDir) {
    const char *s = env->GetStringUTFChars(saveDir, nullptr);
    if (s) {
      gAndroidSaveDir = s;
      env->ReleaseStringUTFChars(saveDir, s);
    }
  }
  {
    std::lock_guard<std::mutex> lk(android_host::gEngine.inp.mu);
    android_host::gEngine.inp.usingGamepad = (hasGamepad != JNI_FALSE);
  }
  gGamepadActive = (hasGamepad != JNI_FALSE);
  android_host::gEngine.refreshHz = refreshHz > 24.0f ? refreshHz : 60.0f;
  android_host::gEngine.startThread();
}

JNIEXPORT void JNICALL Java_com_gridlock02_app_MainActivity_nativeSurfaceCreated(JNIEnv *env, jobject, jobject surface) {
  ANativeWindow *win = ANativeWindow_fromSurface(env, surface);
  android_host::gEngine.setSurface(win);
}

JNIEXPORT void JNICALL Java_com_gridlock02_app_MainActivity_nativeSurfaceDestroyed(JNIEnv *, jobject) {
  android_host::gEngine.clearSurface();
}

JNIEXPORT void JNICALL Java_com_gridlock02_app_MainActivity_nativePause(JNIEnv *, jobject) {
  android_host::gEngine.setPaused(true);
}

JNIEXPORT void JNICALL Java_com_gridlock02_app_MainActivity_nativeResume(JNIEnv *, jobject) {
  android_host::gEngine.setPaused(false);
}

JNIEXPORT void JNICALL Java_com_gridlock02_app_MainActivity_nativeDestroy(JNIEnv *, jobject) {
  android_host::gEngine.shutdown();
}

JNIEXPORT void JNICALL Java_com_gridlock02_app_MainActivity_nativeBack(JNIEnv *, jobject) {
  auto &st = android_host::gEngine.inp;
  std::lock_guard<std::mutex> lk(st.mu);
  st.pulses.push_back(K_PAUSE);
  st.anyPressed = true;
}

JNIEXPORT void JNICALL Java_com_gridlock02_app_MainActivity_nativeKey(JNIEnv *, jobject, jint keyCode, jboolean down, jboolean isGamepad) {
  auto &st = android_host::gEngine.inp;
  std::lock_guard<std::mutex> lk(st.mu);
  if (down) st.anyPressed = true;
  if (isGamepad) {
    st.usingGamepad = true;
    if (down) st.hideOsdRequested = true;
    int slot = -1;
    switch (keyCode) {
      case AKEYCODE_BUTTON_A: slot = android_host::ASRC_GP_A; break;
      case AKEYCODE_BUTTON_B: slot = android_host::ASRC_GP_B; break;
      case AKEYCODE_BUTTON_X: slot = android_host::ASRC_GP_X; break;
      case AKEYCODE_BUTTON_Y: slot = android_host::ASRC_GP_Y; break;
      case AKEYCODE_BUTTON_L1: slot = android_host::ASRC_GP_L1; break;
      case AKEYCODE_BUTTON_R1: slot = android_host::ASRC_GP_R1; break;
      case AKEYCODE_BUTTON_L2: slot = android_host::ASRC_GP_L2; break;
      case AKEYCODE_BUTTON_R2: slot = android_host::ASRC_GP_R2; break;
      case AKEYCODE_BUTTON_THUMBL: slot = android_host::ASRC_GP_L3; break;
      case AKEYCODE_BUTTON_THUMBR: slot = android_host::ASRC_GP_R3; break;
      case AKEYCODE_BUTTON_START: slot = android_host::ASRC_GP_START; break;
      case AKEYCODE_BUTTON_SELECT:
      case AKEYCODE_BUTTON_MODE: slot = android_host::ASRC_GP_SELECT; break;
      case AKEYCODE_DPAD_UP: slot = android_host::ASRC_GP_DUP; break;
      case AKEYCODE_DPAD_DOWN: slot = android_host::ASRC_GP_DDOWN; break;
      case AKEYCODE_DPAD_LEFT: slot = android_host::ASRC_GP_DLEFT; break;
      case AKEYCODE_DPAD_RIGHT: slot = android_host::ASRC_GP_DRIGHT; break;
      default: break;
    }
    if (slot >= 0) st.gpDown[slot - android_host::ASRC_GP_BASE] = (down != JNI_FALSE);
  } else {
    if (keyCode != AKEYCODE_ESCAPE) {
      st.usingGamepad = false;
      if (down) st.hideOsdRequested = true;
    }
    if (keyCode >= 0 && keyCode < 256) st.kbDown[keyCode] = (down != JNI_FALSE);
  }
}

JNIEXPORT void JNICALL Java_com_gridlock02_app_MainActivity_nativeGamepadAxes(
    JNIEnv *, jobject, jfloat lx, jfloat ly, jfloat rx, jfloat ry, jfloat lt, jfloat rt, jfloat hatX, jfloat hatY) {
  auto &st = android_host::gEngine.inp;
  std::lock_guard<std::mutex> lk(st.mu);
  st.rawLx = lx;
  st.rawLy = ly;
  st.rawRx = rx;
  st.rawRy = ry;
  st.rawLt = lt;
  st.rawRt = rt;
  if (lt > 0.01f && lt < 0.99f) st.analogLt = true;
  if (rt > 0.01f && rt < 0.99f) st.analogRt = true;
  st.hatX = hatX;
  st.hatY = hatY;
  if (fabsf(lx) > 0.25f || fabsf(ly) > 0.25f || fabsf(rx) > 0.25f || fabsf(ry) > 0.25f || lt > 0.25f || rt > 0.25f ||
      fabsf(hatX) > 0.5f || fabsf(hatY) > 0.5f) {
    st.usingGamepad = true;
    st.hideOsdRequested = true;
    st.anyPressed = true;
  }
}

JNIEXPORT void JNICALL Java_com_gridlock02_app_MainActivity_nativeTouch(
    JNIEnv *, jobject, jint pointerId, jint action, jfloat nx, jfloat ny) {
  auto &st = android_host::gEngine.inp;
  std::lock_guard<std::mutex> lk(st.mu);
  st.touchQueue.push_back({pointerId, action, nx, ny});
  if (action == 0) st.anyPressed = true;
}

JNIEXPORT void JNICALL Java_com_gridlock02_app_MainActivity_nativePointer(
    JNIEnv *, jobject, jfloat nx, jfloat ny, jboolean pressed, jboolean clicked, jfloat dx, jfloat dy, jfloat wheel) {
  auto &st = android_host::gEngine.inp;
  std::lock_guard<std::mutex> lk(st.mu);
  st.ptrX = nx;
  st.ptrY = ny;
  st.ptrMoved = true;
  st.ptrPress = (pressed != JNI_FALSE);
  if (clicked) {
    st.ptrClick = true;
    st.anyPressed = true;
  }
  st.accMx += dx;
  st.accMy += dy;
  st.accWheel += wheel;
}

JNIEXPORT void JNICALL Java_com_gridlock02_app_MainActivity_nativeMouseButton(JNIEnv *, jobject, jint button, jboolean down) {
  auto &st = android_host::gEngine.inp;
  std::lock_guard<std::mutex> lk(st.mu);
  if (down) st.anyPressed = true;
  if (button == 0) st.mouseLeft = (down != JNI_FALSE);
  if (button == 1) st.mouseRight = (down != JNI_FALSE);
}

}  // extern "C"
