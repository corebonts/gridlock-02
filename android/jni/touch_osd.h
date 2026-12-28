#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

// ============================================================================
//  Multi-touch On-Screen Display (OSD) Virtual Gamepad for GRIDLOCK '02
//  - Auto-shows when the screen is touched in gameplay
//  - Auto-hides the moment any gamepad / keyboard / mouse input is used
//  - Drawn natively via Ink SDF primitives (zero Android View overhead)
// ============================================================================

struct OsdBtn {
  int id = 0;
  float cx = 0, cy = 0;  // center in 720-high Ink canvas coords
  float rx = 40, ry = 40;
  bool round = true;
  const char *label = "";
  unsigned accent = Ink::CAB;
};

enum OsdBtnId {
  OSD_RT = 1,
  OSD_LT,
  OSD_A,
  OSD_B,
  OSD_X,
  OSD_Y,
  OSD_LB,
  OSD_RB,
  OSD_UTIL,   // weapon cycle / radio / reset
  OSD_MAP,
  OSD_CAM,
  OSD_PAUSE,
  OSD_REPLAY,
  OSD_REP_ANGLE,
  OSD_REP_BACK,
};

struct TouchOsd {
  struct Finger {
    int id = -1;
    float x = 0, y = 0;       // current pos in 720-high Ink canvas coords
    float lastX = 0, lastY = 0;
    enum Role { ROLE_NONE, ROLE_STICK, ROLE_BTN, ROLE_LOOK } role = ROLE_NONE;
    int btnId = 0;
  };

  std::vector<Finger> fingers;
  std::vector<OsdBtn> btns;

  // Virtual left stick state
  float restX = 285.f, restY = 570.f, stickR = 82.f;
  float stickOriginX = 285.f, stickOriginY = 570.f;
  float stickKnobX = 285.f, stickKnobY = 570.f;
  bool stickActive = false;
  float lx = 0, ly = 0;  // -1..1 (+x right, +y up/forward)

  // Camera drag delta accumulated since last pumpInput
  float lookDx = 0, lookDy = 0;

  // Active pressed button bitmask
  uint32_t heldMask = 0;

  // Smooth fade alpha (0 = hidden, 1 = visible)
  float alpha = 0.f;
  bool visible = false;

  void resetTouches() {
    fingers.clear();
    stickActive = false;
    lx = ly = 0;
    lookDx = lookDy = 0;
    heldMask = 0;
  }

  void hide() {
    visible = false;
    resetTouches();
  }

  void show() { visible = true; }

  bool isDown(int id) const { return (heldMask & (1u << id)) != 0; }

  void rebuildLayout(float W, float H, int gameMode, int heroMode, int vehIdx, int weapon) {
    btns.clear();
    restX = std::min(W * 0.22f, 290.f);
    if (restX < 258.f) restX = 258.f;
    restY = H - 144.f;
    stickR = 78.f;
    if (!stickActive) {
      stickOriginX = stickKnobX = restX;
      stickOriginY = stickKnobY = restY;
    }

    if (gameMode == Game::REPLAY) {
      btns.push_back({OSD_REP_ANGLE, W - 210.f, H - 64.f, 64.f, 26.f, false, "ANGLE", Ink::CAB});
      btns.push_back({OSD_REP_BACK, W - 82.f, H - 64.f, 54.f, 26.f, false, "BACK", Ink::STOP});
      return;
    }
    if (gameMode != Game::PLAY) return;

    const bool onBoard = (heroMode == PM_BOARD);
    const bool inCar = (heroMode == PM_CAR);
    const bool onBike = (heroMode == PM_BIKE);
    const bool gliding = (heroMode == PM_GLIDE);
    const bool isBmx = onBike && vehIdx >= 0 && cars.v[vehIdx].on && cars.v[vehIdx].s().cls == VC_BICYCLE;
    const bool plane = inCar && vehIdx >= 0 && cars.v[vehIdx].s().cls == VC_AIRCRAFT;
    const bool riding = inCar || onBike;
    const bool gunOut = (heroMode == PM_FOOT && weapon >= WP_PISTOL);
    const bool canGlide = (heroMode == PM_FOOT && player.canDeployGlide());

    // Top-center utility strip (compact, clear of score & cash)
    const float midX = W * 0.5f;
    btns.push_back({OSD_MAP, midX - 132.f, 34.f, 36.f, 18.f, false, "MAP", Ink::PAPER});
    btns.push_back({OSD_CAM, midX - 44.f, 34.f, 36.f, 18.f, false, "CAM", Ink::PAPER});
    btns.push_back({OSD_REPLAY, midX + 44.f, 34.f, 36.f, 18.f, false, "REC", Ink::PAPER});
    btns.push_back({OSD_PAUSE, midX + 132.f, 34.f, 38.f, 18.f, false, "PAUSE", Ink::CAB});

    if (gliding) {
      btns.push_back({OSD_A, W - 94.f, H - 114.f, 54.f, 54.f, true, "FLARE", Ink::GO});
      btns.push_back({OSD_Y, W - 98.f, H - 236.f, 40.f, 40.f, true, "DROP", Ink::STOP});
      return;
    }

    // Left shoulder buttons (above bottom-left minimap)
    const char *ltLbl = riding ? "BRK" : onBoard ? "BRK" : "AIM";
    const bool airTricks = onBoard && (sk8.st == SK_AIR || sk8.st == SK_GRIND);
    const char *lbLbl = onBoard ? (airTricks ? "SHOVE" : sk8.tow >= 0 ? "DROP" : "TOW") : riding ? "BACK" : "SK8";
    btns.push_back({OSD_LT, 112.f, H - 252.f, 46.f, 26.f, false, ltLbl, Ink::STOP});
    if (!plane) btns.push_back({OSD_LB, 112.f, H - 318.f, 46.f, 22.f, false, lbLbl, Ink::PAPER});

    // Right primary thumb cluster
    const char *rtLbl = inCar ? "GAS" : isBmx ? "PEDAL" : onBike ? "GAS" : onBoard ? (airTricks ? "GRAB" : "PUSH") : (gunOut ? "FIRE" : "HIT");
    const char *aLbl = plane ? "STOP" : onBoard ? "OLLIE" : isBmx ? "HOP" : riding ? "DRIFT" : canGlide ? "GLIDE" : "JUMP";
    const char *xLbl = onBoard ? "FLIP" : onBike ? "TRICK" : inCar ? "USE" : "PUNCH";
    const char *bLbl = onBoard ? "HEEL" : riding ? "HORN" : "DUCK";
    const char *yLbl = onBoard ? "OFF" : riding ? "EXIT" : "RIDE";
    const char *rbLbl = onBoard ? "MAN" : isBmx ? "MAN" : onBike ? "WHL" : inCar ? "HORN" : "USE";
    const char *utLbl = onBoard ? "RST" : riding ? "RADIO" : "WPN";

    if (onBoard) {
      // THPS-style: OLLIE (hold to speed up, release to ollie) is the primary thumb button
      btns.push_back({OSD_A, W - 94.f, H - 114.f, 54.f, 54.f, true, aLbl, Ink::GO});
      btns.push_back({OSD_RT, W - 216.f, H - 96.f, 42.f, 42.f, true, rtLbl, Ink::CAB});
    } else {
      btns.push_back({OSD_RT, W - 94.f, H - 114.f, 54.f, 54.f, true, rtLbl, Ink::CAB});
      btns.push_back({OSD_A, W - 216.f, H - 96.f, 46.f, 46.f, true, aLbl, canGlide ? Ink::CAB : Ink::GO});
    }
    if (!plane) btns.push_back({OSD_X, W - 302.f, H - 178.f, 40.f, 40.f, true, xLbl, Ink::PAPER});
    if (!plane) btns.push_back({OSD_B, W - 208.f, H - 204.f, 40.f, 40.f, true, bLbl, Ink::PAPER});
    btns.push_back({OSD_Y, W - 98.f, H - 236.f, 40.f, 40.f, true, yLbl, Ink::CAB});
    if (plane) rbLbl = "FIRE";
    if (!plane || cars.v[vehIdx].kind == VK_VIPER) btns.push_back({OSD_RB, W - 282.f, H - 274.f, 46.f, 24.f, false, rbLbl, Ink::PAPER});
    btns.push_back({OSD_UTIL, W - 98.f, H - 316.f, 44.f, 22.f, false, utLbl, Ink::PAPER});
  }

  int hitButton(float x, float y) const {
    for (const auto &b : btns) {
      if (b.round) {
        float dx = (x - b.cx) / (b.rx + 10.f);
        float dy = (y - b.cy) / (b.ry + 10.f);
        if (dx * dx + dy * dy <= 1.0f) return b.id;
      } else {
        if (fabsf(x - b.cx) <= b.rx + 8.f && fabsf(y - b.cy) <= b.ry + 8.f) return b.id;
      }
    }
    return 0;
  }

  void recalcMask() {
    uint32_t m = 0;
    bool hasStick = false;
    for (const auto &f : fingers) {
      if (f.role == Finger::ROLE_BTN && f.btnId > 0 && f.btnId < 31) m |= (1u << f.btnId);
      if (f.role == Finger::ROLE_STICK) hasStick = true;
    }
    heldMask = m;
    if (!hasStick) {
      stickActive = false;
      lx = ly = 0;
      stickOriginX = stickKnobX = restX;
      stickOriginY = stickKnobY = restY;
    }
  }

  // action: 0 = down, 1 = move, 2 = up/cancel; coords in normalized [0..1]
  void onTouch(int pointerId, int action, float nx, float ny, float W, float H, int gameMode) {
    if (gameMode != Game::PLAY && gameMode != Game::REPLAY) return;
    const bool wasVisible = visible;
    visible = true;

    const float x = nx * W;
    const float y = ny * H;

    if (action == 0) {
      // Remove any stale finger with same id
      fingers.erase(std::remove_if(fingers.begin(), fingers.end(), [&](const Finger &f) { return f.id == pointerId; }), fingers.end());

      Finger f;
      f.id = pointerId;
      f.x = f.lastX = x;
      f.y = f.lastY = y;

      int bid = wasVisible ? hitButton(x, y) : 0;
      if (bid > 0) {
        f.role = Finger::ROLE_BTN;
        f.btnId = bid;
      } else if (gameMode == Game::PLAY && !stickActive && x < W * 0.45f && y > 140.f && !(x < 196.f && y > H - 200.f)) {
        // Floating virtual left stick on left half (avoiding minimap & top-left mission)
        f.role = Finger::ROLE_STICK;
        stickActive = true;
        stickOriginX = clampf(x, 220.f, W * 0.40f);
        stickOriginY = clampf(y, 200.f, H - 90.f);
        stickKnobX = x;
        stickKnobY = y;
        lx = ly = 0;
      } else {
        // Right/open area: smooth touch-drag camera look
        f.role = Finger::ROLE_LOOK;
      }
      fingers.push_back(f);
      recalcMask();
      return;
    }

    if (action == 1) {
      for (auto &f : fingers) {
        if (f.id != pointerId) continue;
        float dx = x - f.lastX;
        float dy = y - f.lastY;
        f.lastX = f.x;
        f.lastY = f.y;
        f.x = x;
        f.y = y;

        if (f.role == Finger::ROLE_STICK) {
          float ox = x - stickOriginX;
          float oy = y - stickOriginY;
          float d = sqrtf(ox * ox + oy * oy);
          if (d > stickR) {
            ox = ox / d * stickR;
            oy = oy / d * stickR;
          }
          stickKnobX = stickOriginX + ox;
          stickKnobY = stickOriginY + oy;
          lx = clampf(ox / stickR, -1.f, 1.f);
          ly = clampf(-oy / stickR, -1.f, 1.f);  // +1 = up/forward
        } else if (f.role == Finger::ROLE_LOOK) {
          lookDx += dx * 1.45f;
          lookDy += dy * 1.15f;
        }
        break;
      }
      return;
    }

    // Up / cancel
    fingers.erase(std::remove_if(fingers.begin(), fingers.end(), [&](const Finger &f) { return f.id == pointerId; }), fingers.end());
    recalcMask();
  }

  void draw(float dt, int gameMode) {
    const float target = (visible && (gameMode == Game::PLAY || gameMode == Game::REPLAY)) ? 1.f : 0.f;
    alpha = damp(alpha, target, 14.f, dt);
    if (alpha < 0.02f) {
      alpha = 0.f;
      return;
    }

    Ink::Dim dim(ink, alpha);

    // 1. Virtual Left Stick (only during PLAY)
    if (gameMode == Game::PLAY) {
      const float bx = stickActive ? stickOriginX : restX;
      const float by = stickActive ? stickOriginY : restY;
      const float kx = stickActive ? stickKnobX : restX;
      const float ky = stickActive ? stickKnobY : restY;
      const float baseA = stickActive ? 0.42f : 0.24f;
      ink.disc(bx, by, stickR, Ink::C(Ink::NIGHT, baseA), 2.4f, Ink::C(stickActive ? Ink::CAB : Ink::PAPER, stickActive ? 0.72f : 0.35f));
      ink.disc(kx, ky, 32.f, Ink::C(stickActive ? Ink::CAB : Ink::PAPER, stickActive ? 0.84f : 0.46f), 2.f, Ink::C(Ink::NIGHT, 0.7f));
    }

    // 2. Action buttons
    for (const auto &b : btns) {
      const bool on = isDown(b.id);
      const float bgA = on ? 0.86f : 0.42f;
      const unsigned fillCol = on ? b.accent : Ink::NIGHT;
      const unsigned borderCol = on ? 0xffffff : b.accent;
      const unsigned txtCol = on ? Ink::NIGHT : Ink::PAPER;
      const float borderA = on ? 0.95f : 0.65f;

      if (b.round) {
        ink.disc(b.cx, b.cy, b.rx, Ink::C(fillCol, bgA), 2.4f, Ink::C(borderCol, borderA));
      } else {
        ink.box(b.cx - b.rx, b.cy - b.ry, b.rx * 2.f, b.ry * 2.f, 10.f, Ink::C(fillCol, bgA), {0, 0, 0, -1}, 2.0f, Ink::C(borderCol, borderA));
      }

      const float sz = b.round ? (b.rx >= 50.f ? 17.5f : 14.5f) : 13.f;
      Ink::Fx fx = on ? Ink::Fx() : Hud::ol(1.6f);
      ink.text(FN_CAPS, sz, b.cx, b.cy + 0.5f, Ink::C(txtCol, on ? 1.f : 0.92f), b.label, 0, fx);
    }
  }
};
