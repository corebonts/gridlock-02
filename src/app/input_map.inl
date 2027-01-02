// ============================================================================
//  25. WHAT BOTH HOSTS SHARE: GAMEPAD AND FRAME PACING
//      linux_main.cpp and android_main.cpp collect raw buttons and sticks and
//      hand them over here. What a button does is decided in this one place.
//      The touch buttons are Android's own (android_main.cpp, touch_osd.h).
// ============================================================================

enum PadButton { GP_A, GP_B, GP_X, GP_Y, GP_L1, GP_R1, GP_L2, GP_R2, GP_L3, GP_R3, GP_START, GP_SELECT, GP_DUP, GP_DDOWN, GP_DLEFT, GP_DRIGHT, GP_COUNT };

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

struct InputMap {
  bool prevKey[K_COUNT] = {}, prevGp[GP_COUNT] = {};
  bool freeAim = false;
  // Menu repeat timers for stick/dpad navigation
  float repTimerY = 0, repTimerX = 0;
  int lastMenuDy = 0, lastMenuDx = 0;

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

  // Adds what the gamepad asks for. gp: GP_COUNT buttons; ly: +1 is up; extraHits: keys that are only tapped.
  void pad(const bool *gp, float lx, float ly, float lt, float rt, float dt, bool *nextDown, std::vector<int> &extraHits) {
    auto gOn = [&](int id) { return gp[id]; };
    auto gHit = [&](int id) { return gp[id] && !prevGp[id]; };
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
        // Discrete menu navigation with smooth repeat for stick & D-pad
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
    } else if (golf.over()) {
      // Over a golf ball: one button swings, the sticks and the D-pad aim and pick the club
      if (gOn(GP_START)) nextDown[K_PAUSE] = true;
      if (gOn(GP_SELECT)) nextDown[K_METHOD] = true;
      if (gOn(GP_A)) nextDown[K_OLLIE] = true;
      if (gOn(GP_B)) nextDown[K_ENTER] = true;
      if (gOn(GP_X) || gOn(GP_L1)) nextDown[K_T] = true;
      if (gOn(GP_L3)) nextDown[K_RESET] = true;
      if (gOn(GP_DUP) || ly > .75f) nextDown[K_UP] = true;
      if (gOn(GP_DDOWN) || ly < -.75f) nextDown[K_DOWN] = true;
      if (gOn(GP_DLEFT)) nextDown[K_LEFT] = true;
      if (gOn(GP_DRIGHT)) nextDown[K_RIGHT] = true;
    } else {
      // Gameplay (PLAY)
      if (gOn(GP_START)) nextDown[K_PAUSE] = true;
      if (gOn(GP_SELECT)) nextDown[K_METHOD] = true;  // City Map
      if (gOn(GP_A)) nextDown[K_OLLIE] = true;        // Jump / Ollie / Handbrake / BMX Hop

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
      if (gHit(GP_DLEFT)) extraHits.push_back(K_REPLAY);
      if (gHit(GP_DDOWN)) {
        if (hero.mode == PM_FOOT)
          cycleWeapon(-1, extraHits);
        else
          extraHits.push_back(K_CAM);
      }
      if (gHit(GP_DUP)) {
        if (hero.mode == PM_FOOT)
          cycleWeapon(+1, extraHits);
        else
          extraHits.push_back(K_MUSIC);
      }
      if (gHit(GP_DRIGHT)) {
        if (missions.canRetry() || golf.playing())
          extraHits.push_back(K_T);
        else if (hero.mode == PM_FOOT)
          extraHits.push_back(K_CAM);
        else
          extraHits.push_back(K_RESET);
      }

      if (onBoard) {
        // Skateboard mode (Tony Hawk-inspired layout; RT=push, LT=brake via Skater::ground)
        if (gOn(GP_R1) || gOn(GP_L3)) nextDown[K_MANUAL] = true;
        if (gOn(GP_R3)) nextDown[K_BOARD] = true;
        if (gOn(GP_Y)) {
          if (player.nearVeh >= 0)
            nextDown[K_ENTER] = true;
          else
            nextDown[K_BOARD] = true;
        }
        if (inAirBoard) {
          // Air tricks: X=Kickflip, B=Heelflip, LB=Shove-it; L2/R2 modifiers: 360 Flip, Hardflip, Impossible; L2/R2 alone = Grabs
          if (lt > 0.35f) {
            if (gOn(GP_X))
              nextDown[K_TRE] = true;
            else if (gOn(GP_B))
              nextDown[K_HARD] = true;
            else
              nextDown[K_INDY] = true;
          } else if (rt > 0.35f) {
            if (gOn(GP_X))
              nextDown[K_IMP] = true;
            else
              nextDown[K_METHOD] = true;
          } else {
            if (gOn(GP_X)) nextDown[K_KICK] = true;
            if (gOn(GP_B)) nextDown[K_HEEL] = true;
            if (gOn(GP_L1) && (gHit(GP_L1) || prevKey[K_SHOVE])) nextDown[K_SHOVE] = true;
          }
        } else {
          // On ground / rail (push & brake come purely from in.rt / in.lt!)
          if (gOn(GP_L1) && (gHit(GP_L1) || prevKey[K_ACT])) nextDown[K_ACT] = true;  // Grab car bumper / interact
          if (gOn(GP_X)) nextDown[K_KICK] = true;  // Prep flip / kick
          if (gOn(GP_B)) nextDown[K_HEEL] = true;
        }
      } else if (inCar || onBike) {
        // Vehicle / BMX / Motorcycle mode (GTA layout; RT=gas/pedal, LT=brake/reverse)
        if (gOn(GP_Y)) nextDown[K_ENTER] = true;     // Exit vehicle
        if (gOn(GP_L3)) nextDown[K_HORN] = true;     // Horn / Police Siren
        if (gOn(GP_R3)) nextDown[K_V] = true;        // Look back
        if (gOn(GP_R1)) nextDown[K_MANUAL] = true;   // Wheelie / Manual
        if (onBike && inAirBike) {
          if (lt > 0.35f) {
            if (gOn(GP_X))
              nextDown[K_TRE] = true;
            else if (gOn(GP_B))
              nextDown[K_HARD] = true;
            else if (gOn(GP_L1))
              nextDown[K_IMP] = true;
            else
              nextDown[K_INDY] = true;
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
        // On Foot / Swimming (GTA layout)
        if (gOn(GP_Y)) nextDown[K_ENTER] = true;     // Enter / steal vehicle
        if (gOn(GP_L1)) nextDown[K_BOARD] = true;    // Drop / hop on skateboard
        if (gOn(GP_R1)) nextDown[K_ACT] = true;      // Talk / buy / phone / enter shop
        if (gOn(GP_B)) nextDown[K_X] = true;         // Crouch / sneak
        if (gOn(GP_X)) nextDown[K_KICK] = true;      // Punch / swing / melee
        if (gOn(GP_L3)) nextDown[K_MANUAL] = true;   // Sprint
        if (lt > 0.30f) {
          if (gHit(GP_R3)) {
            if (hero.weapon == WP_RIFLE)
              extraHits.push_back(K_ZOOM);
            else
              freeAim = !freeAim;
          }
          nextDown[K_AIM] = true;
          if (!freeAim) nextDown[K_Q] = true;
        } else if (gOn(GP_R3)) nextDown[K_V] = true;
        if (rt > 0.30f) nextDown[K_FIRE] = true;
      }
    }
  }

  // Everything that is held, from all sources -> in.down and in.hit.
  void commit(Input &in, const bool *gp, const bool *nextDown, const std::vector<int> &extraHits) {
    for (int k = 0; k < K_COUNT; k++) {
      if (nextDown[k] && !prevKey[k]) {
        in.hit[k] = true;
        in.any = true;
      }
      in.down[k] = nextDown[k];
      prevKey[k] = nextDown[k];
    }
    for (int k : extraHits)
      if (k >= 0 && k < K_COUNT) {
        in.hit[k] = true;
        in.any = true;
      }
    memcpy(prevGp, gp, sizeof prevGp);
  }
};

// The frame limit, the length of a frame and the numbers for the FPS counter. Times are the host's clock in seconds.
struct FramePacer {
  int hz = -1;  // 0: as fast as it goes
  double prevT = 0, fpsWinT, nextPresent = 0;
  int fpsWinFrames = 0;
  Pacer &pace;
  FramePacer(double now, Pacer &p) : fpsWinT(now), pace(p) {}
  // True when the option has changed: the host sets its swap interval.
  bool limitChanged() {
    const int limHz = Front::fpsLimitHz(front.fpsLimit);
    if (limHz == hz) return false;
    hz = limHz;
    R.budget = hz == 30 ? 28.0f : hz == 40 ? 21.0f : hz == 60 ? 14.0f : hz == 90 ? 9.5f : hz == 120 ? 7.2f : 13.5f;
    nextPresent = 0;
    return true;
  }
  float begin(double t0) {
    if (prevT > 0) {
      fpsWinFrames++;
      const double winElapsed = t0 - fpsWinT;
      if (winElapsed >= 0.25) {
        const float instFps = (float)(fpsWinFrames / winElapsed), instMs = (float)(winElapsed * 1000.0 / fpsWinFrames);
        front.fpsNow = front.fpsNow < 1.f ? instFps : lerp(front.fpsNow, instFps, .45f);
        front.frameMsNow = front.frameMsNow < .1f ? instMs : lerp(front.frameMsNow, instMs, .45f);
        fpsWinT = t0;
        fpsWinFrames = 0;
      }
    }
    const float rawDt = prevT > 0 ? clampf((float)(t0 - prevT), 0.0005f, 0.05f) : 1.0f / 60.0f;
    prevT = t0;
    return hz == 0 ? rawDt : pace.step(t0);
  }
  // After drawing: when to wake up for the swap, 0 for at once.
  double end(double t0, double t1) {
    pace.cost(std::max((float)((t1 - t0) * 1000.0), R.gpuMs));
    if (hz <= 0) return 0;
    const double period = 1.0 / hz;
    if (nextPresent <= 0 || t1 - nextPresent > period * 2) nextPresent = t1;
    nextPresent += period;
    const double wakeAt = nextPresent - 0.0012;  // 1.2 ms before the beat of the display
    return wakeAt > t1 ? wakeAt : 0;
  }
};
