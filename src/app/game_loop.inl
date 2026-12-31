#include "../gameplay/airports.inl"
#include "../gameplay/marinas.inl"
// ============================================================================
//  24. GAME LOOP + WINDOW
// ============================================================================

struct Game {
  enum Mode { TITLE, PLAY, REPLAY, PAUSE } mode = TITLE;
  Input in;
  double acc = 0;
  Snap prev, cur, shown;
  View frozenView;
  float liveTime = 0;
  int variant = 0;
  Moment clip;
  float hour0 = 0, rain0 = 0, wet0 = 0, fog0 = 0;
  bool again = false;  // the weather to come back to; again: the same moment is shown once more
  bool profileInit = false;
  GLuint frozenFb = 0, frozenTex = 0;
  int frozenW = 0, frozenH = 0;
  float frozenHour = 0, frozenRain = 0, frozenWet = 0, frozenFog = 0;
  bool frozenShake = true;
  bool frozenValid = false;  // the paused menu reuses one world frame instead of redrawing the frozen street every frame
  bool mixedPaused = false;
  // show is called between the stages with the share of the work that is done, so that the window can say something meanwhile.
  void init(const std::function<void(float)> &show = [](float) {}) {
    using Clk = std::chrono::steady_clock;
    auto msSince = [](Clk::time_point t0) { return std::chrono::duration<double, std::milli>(Clk::now() - t0).count(); };
    const auto tStart = Clk::now();
    auto tStage = tStart;
    auto logStage = [&](const char *name) {
      if (profileInit) {
        __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "INIT PROFILE: %-22s %7.1f ms", name, msSince(tStage));
        tStage = Clk::now();
      }
    };

    float lastK = 0.f;
    auto stepShow = [&](float k) {
      lastK = k;
      show(k);
    };
    auto pump = [&] { show(lastK); };

    ink.init();
    R.makeNoise();
    stepShow(.08f);
    logStage("ink + noise");

    // Overlap CPU procedural texture baking + road map + parallel 12-way signage atlas painting
    // with GPU shader compilation/linking on the main thread.
    Renderer::CpuTexData texData;
    std::atomic<bool> cpuDone{false};
    std::thread cpuWorker([&] {
      gMap.build();
      // Run wear, waves, 5 leaf layers, UI font/words, and 12 atlas paint groups across worker threads
      World::parallel(8, [&](int j) {
        if (j == 0)
          Renderer::bakeWearCpu(texData);
        else if (j == 1)
          Renderer::bakeWavesCpu(texData);
        else if (j == 2)
          ui.bakeCpu();
        else
          Renderer::bakeLeavesCpu(texData, j - 3);
      });
      World::paintAtlasCpu();
      cpuDone.store(true, std::memory_order_release);
    });

    R.initPrograms(stepShow);
    R.initGpuState();
    logStage("shaders + gpu state");

    while (!cpuDone.load(std::memory_order_acquire)) {
      pump();
      std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
    cpuWorker.join();
    logStage("wait cpu tex+atlas");

    R.uploadWear(texData);
    R.uploadWaves(texData);
    R.uploadLeaves(texData);
    ui.uploadGpu();
    gAtlas.uploadGpu([&](float frac) { stepShow(.40f + .15f * frac); });
    stepShow(.55f);
    logStage("upload tex+atlas");

    W.initGeometry(stepShow, pump);
    gDestruct.init();
    logStage("world proto+far");

    chart.init();
    Kit().puddles();
    for (int i=0; i<8; ++i) {
      Mesh m;
      MB b(&m);
      buildBoard(b, Outfits::deck[i], i);
      life.boardMesh[i].upload(m);
    }
    W.stream({-33, 0, -1}, {0, 0, 0}, true, pump);
    stepShow(.76f);
    logStage("chart+puddles+stream");

    cars.init(pump);
    stepShow(.86f);
    logStage("cars");

    bikeArt.init();
    helmetArt.init();
    stepShow(.90f);
    logStage("bikes+helmets");

    life.init();
    traffic.init();
    police.init();
    missions.init();
    stepShow(.95f);
    snd.prepare();
    sk8.respawn({-33, 0, -1}, 0);
    sk8.fade = 1;
    sk8.animate();
    for (int i = 0; i < 4; i++) tick(false);
    prev = cur;
    cam.snapTo(cur);
    logStage("life+missions+ticks");
    if (profileInit) __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "INIT PROFILE: %-22s %7.1f ms", "TOTAL game.init", msSince(tStart));
  }
  // One small thing of every kind in daylight, at night and in the rain, drawn behind the loading picture: the graphics driver finishes a shader when something
  // is first drawn with it, and nobody should meet that pause in the street.
  void warm(GLuint fb, int pw, int ph, float scale, const std::function<void(float)> &show = [](float) {}) {
    const Env sky = gEnv;
    const Puddle at = R.pud.empty() ? Puddle{-33, 0, 1, 1} : R.pud[0];
    View v;
    v.eye = {at.x - 5, 1.6f, at.z};
    v.at = {at.x, 1.4f, at.z};
    static const Mat mat[FM_N] = {M_METAL, M_ASPHALT, M_BRICK, M_SHOPWIN, M_SIGN, M_PANE, M_CLOTH};
    GpuMesh one[FM_N];
    for (int k = 0; k < 2 * FM_N; k++) {
      const int f = k % FM_N;
      Mesh m;
      MB b(&m);
      b.st = S(0x808080, mat[f], .7f, 0, f == FM_WORN ? F_JERSEY / 255.f : 0);
      b.quad({at.x, .3f, at.z - 1}, {at.x, .3f, at.z + 1}, {at.x, 2, at.z + 1}, {at.x, 2, at.z - 1});
      if (!one[f].vb) one[f].upload(m);
      show((k + 1.f) / (2 * FM_N));
      R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
      gEnv.hour = k < FM_N ? 16 : 21.5f;
      gEnv.rain = gEnv.wet = k < FM_N ? 0 : 1;
      R.insts.clear();
      R.lights.clear();
      R.statics.assign(1, &one[f]);
      R.glassy = R.statics;
      R.fades.assign(1, {&one[f], .25f + k % 4 * .25f, false});
      R.fades.push_back({&one[f], k % 4 * .25f, true});
      R.inst(&one[f], mat4());
      for (R.thin = 1; R.thin < 4; R.thin++) R.inst(&one[f], mat4());
      R.thin = 0;
      R.light(v.at, {1, 1, 1}, 30);
      R.parts.assign(3, PartV());
      R.dyn.upload(m, true);
      R.render(v, v.at, fb, pw, ph);
    }
    ui.begin(pw, ph);
    ui.rect(0, 0, 1, 1, {0, 0, 0, 1});
    ui.flush(fb, pw, ph);
    ink.begin(fb, pw, ph);
    ink.box(0, 0, 1, 1, 0, {0, 0, 0, 1});
    chart.render(Chart::Eye(), 9);
    for (auto &q : one) q.free();
    R.statics.clear();
    R.glassy.clear();
    R.fades.clear();
    R.insts.clear();
    R.parts.clear();
    gEnv = sky;
    for (auto &c : R.cs) c = Renderer::Casc();
    R.roofAt = {1e9f, 0, 0};
    R.lastEye = {1e9f, 0, 0};
    for (bool &q : R.tqOn) q = false;
    R.gpuMs = 0;
    R.calm = 0;
    R.scale = 1;
    R.lite = false;  // as if nothing had happened
  }
  // A number that is none spreads to everything it touches. A car or a passer-by who has caught one is gone; the player is put back where he was well a moment
  // ago.
  static bool fine(vec3 p) { return fabsf(p.x) + fabsf(p.y) + fabsf(p.z) < 2e4f; }  // false for NaN as well
  void sane() {
    static vec3 well{-33, 0, -1};
    static int n = 0;
    bool lost = false;
    for (auto &c : cars.v)
      if (c.on && !(fine(c.p) && fine(c.v) && fine(c.w) && fabsf(c.q.x) + fabsf(c.q.y) + fabsf(c.q.z) + fabsf(c.q.w) < 9)) {
        lost |= hero.veh == c.id;
        cars.remove(c.id);
      }
    for (auto &q : life.npc)
      if (q.on && !(fine(q.p) && fine(q.v))) q.on = false;
    if (lost || !(fine(hero.p) && fine(hero.v) && fabsf(hero.yaw) < 1e4f) ||
        (hero.mode == PM_BOARD && !(fine(sk8.pos) && fine(sk8.vel) && fabsf(sk8.yaw) < 1e4f))) {
      player.toFoot(Player::freeNear(well, well.y + 1), 0);
      player.board = true;
    } else if (++n % 60 == 0 && hero.mode != PM_RAGDOLL)
      well = hero.p;
  }
  // Cars that were the traffic's, a job's, a lot's or a police unit's and are nobody's now. The traffic takes them away once they are out of sight; else every
  // one would stand about for ever in the place of another, and after hours of play the streets are empty.
  void nobodys() {
    static uint32_t had[VEH_MAX];
    static int n = 0;
    if (++n % 120) return;
    for (auto &c : cars.v) {
      if (!c.on) continue;
      if (traffic.slot[c.id]) had[c.id] = c.gen;
      if (traffic.slot[c.id] || c.id == hero.veh || c.id == player.target) continue;
      bool own = (missions.gift.i == c.id && missions.gift.gen == c.gen) ||
                 (missions.delivered.i == c.id && missions.delivered.gen == c.gen);
      auto is = [&](int car, uint32_t gen) { own |= car == c.id && gen == c.gen; };
      for (auto &q : police.u)
        if (q.on) is(q.car, q.gen);
      for (auto &q : missions.car) is(q.i, q.gen);
      for (auto &q : lots.held) is(q.car, q.gen);
      if (own) {
        had[c.id] = c.gen;
        continue;
      }
      if (had[c.id] != c.gen) continue;
      c.mission = false;
      if (c.driver == DR_PLAYER) c.driver = DR_NONE;
      if (c.driver > DR_PLAYER) {
        c.driver = DR_CIVIL;
        if (traffic.adopt(c.id, true)) continue;
        c.in = VehCtl();
        c.in.brk = 1;
      }
      for (auto &q : traffic.stray) is(q.car, q.gen);
      if (!own) traffic.stray.push_back({c.id, c.gen, gTime});
    }
  }
  // One 120 Hz step of the whole world.
  void tick(bool control) {
    Input none;
    const bool active = control && !missions.keys(in);
    const Input &k = active ? in : none;
    static double clock = 0;
    if ((float)clock != gTime) clock = gTime;
    clock += DT;
    gTime = (float)clock;
    gEnv.hour = fmodf(gEnv.hour + gEnv.rate * DT / 60, 24.f);
    gEvents.flip();
    gDash.blips.clear();
    hero.look = hero.mode == PM_BOARD ? yawDir(cam.yaw)
              : hero.mode == PM_FOOT && player.gunOut() ? mcam.forward()
              : norm(yawDir(mcam.yaw) + vec3{0, -sinf(mcam.pitch), 0});
    stuntStep(DT);
    player.step(k, DT);
    if (hero.mode == PM_BOARD) {
      sk8.step(k, active);
      hero.p = sk8.pos;
      hero.v = sk8.vel;
      hero.yaw = sk8.yaw;
    }
    vec3 home = hero.p;
    if (mode == TITLE) hero.p = front.focus;  // on the title the city lives where the camera flies
    traffic.step(DT, hero.p);
    lots.step(hero.p);
    police.step(DT);
    aviation.step();
    marinas.step();
    harbor.step();
    cars.step(DT);
    gDestruct.step(DT);
    if (!gDestruct.pendingDets.empty()) {
      for (const auto &det : gDestruct.pendingDets) {
        gDestruct.onRocketHit(det.p, det.n, det.hitSol, 1.85f, true, det.by);
        blasts.detonate(det.p, 1.75f, -1, det.by, false);
      }
      gDestruct.pendingDets.clear();
    }
    for (const auto &mj : gDestruct.mains) {
      if (!mj.on || !mj.fire) continue;
      for (auto &c : cars.v) {
        if (!c.on || c.wrecked) continue;
        if (len(flat(c.p - mj.p)) < 2.6f && fabsf(c.p.y - mj.p.y) < 3.5f) {
          c.fireT = std::max(c.fireT, 5.2f);
        }
      }
    }
    if (gDestruct.bannerT > 0.f && mode == PLAY) {
      gDash.say(gDestruct.bannerTitle, gDestruct.bannerSub, 0xf2b21a, 3.0f);
      gDestruct.bannerT = 0.f;
    }
    if (!gDestruct.crushWaves.empty()) {
      for (const auto &cw : gDestruct.crushWaves) {
        const vec3 cp = cw.p;
        const float rad = cw.r;
        float camD = len(flat(cp - hero.p));
        float sh = smooth(135.f, 18.f, camD) * 1.15f;
        if (sh > .02f) {
          player.shake = std::max(player.shake, sh);
          sk8.shake = std::max(sk8.shake, sh);
        }
        blasts.blastProps(cp, rad, 1.2f, cw.owned ? DR_PLAYER : DR_NONE);
        if (mode == PLAY && cw.owned) police.crime(1.5f, 4, cp, true);
      }
      gDestruct.crushWaves.clear();
    }
    life.playerRun = missions.cur == Missions::TRICKS || sk8.cb.on;
    int h = life.step(DT, hero.p, hero.v, hero.mode == PM_BOARD && sk8.st == SK_BAIL);
    if (h >= 0 && hero.mode == PM_BOARD) {
      sk8.bump(flat(life.npc[h].p - sk8.pos));
    }
    if (mode == TITLE)
      hero.p = home;
    else
      front.tally.step(DT);
    missions.step(DT);
    nobodys();
    sane();
    prev = cur;
    cur = Snap();
    cur.t = gTime;
    cur.hour = gEnv.hour;
    if (hero.mode == PM_BOARD) sk8.write(cur);
    player.write(cur);
    cars.write(cur);
    life.write(cur);
    police.write(cur);
    recd.push(cur);
    fx.step(cur, DT);
  }
  // Hands the audio thread everything that can be heard from the camera at this moment (45h_ears).
  void mix() {
    const bool paused = mode == PAUSE;
    // A paused world makes no new noise; only menu clicks add a note, so leave the mixer on the last scene otherwise.
    if (paused && mixedPaused && snd.notes == snd.told) return;
    const bool rp = mode == REPLAY && replay.on, brd = shown.mode == PM_BOARD;
    const vec3 eye = rp ? replay.eye : brd ? cam.eye : mcam.oldEye;
    ears.title = mode == TITLE;
    ears.hear(shown, eye,
              rp    ? replay.at - eye
              : brd ? yawDir(cam.yaw)
                    : mcam.oldAt - eye,
              rp, paused, rp && replay.cur < replay.shots.size() ? replay.shots[replay.cur].speed : 1, [](int i) { return life.npc[i].look.fem; });
    mixedPaused = paused;
  }
  float wantRep = 0;
  std::vector<Moment> clips;
  int clipIdx = 0;
  void streamClipFocus(const Moment &m) {
    W.projectileFocus.clear();
    vec3 primary = recd.head(m.trick ? m.rec.t0 : m.beat[0].t).pos;
    vec3 target = primary;
    bool hasTarget = false;
    if (!m.trick) {
      for (const auto &bt : m.beat) {
        if (bt.kind == BT_BOOM || bt.kind == BT_COLLAPSE) {
          W.projectileFocus.push_back(bt.p);
          if (!hasTarget) {
            target = bt.p;
            hasTarget = true;
          }
        }
      }
    }
    W.stream(primary, {0, 0, 0}, true);  // the place may have been left behind
    if (hasTarget && len(flat(target - primary)) > 40.f) W.stream(target, {0, 0, 0}, true);
    W.projectileFocus.clear();
  }
  void startReplay(int clipDelta = 0, bool sameCut = false) {
    if (mode != REPLAY && hero.mode == PM_BOARD && sk8.st != SK_GROUND && sk8.st != SK_BAIL) return;
    if (mode != REPLAY) {
      clips = moments.recent();
      if (clips.empty()) return;
      clipIdx = moments.bestIndex(clips);
      again = clips[clipIdx].id == clip.id;
      clip = clips[clipIdx];
    } else if (clipDelta != 0 && clips.size() > 1) {
      clipIdx = (clipIdx + clipDelta + (int)clips.size()) % (int)clips.size();
      clip = clips[clipIdx];
      again = false;
      sameCut = false;
    } else if (!sameCut) {
      again = true;
    }
    if (clip.beat.empty() && !clip.trick) return;
    if (sameCut && mode == REPLAY && replay.restart()) {
      snd.play(SX_TAPE, .7f);
      return;
    }
    if (!sameCut) variant = (mode == REPLAY && clipDelta == 0) || again ? variant + 1 : 0;
    W.hold = true;
    streamClipFocus(clip);
    if (!replay.start(clip, variant, sameCut)) {
      if (mode == REPLAY) endReplay();
      W.hold = false;
      return;
    }
    replay.clipIdx = clipIdx;
    replay.clipCount = std::max(1, (int)clips.size());
    replay.manualSlow = false;
    if (mode != REPLAY) {
      liveTime = gTime;
      hour0 = gEnv.hour;
      rain0 = gEnv.rain;
      wet0 = gEnv.wet;
      fog0 = gEnv.fog;
    }
    mode = REPLAY;
    snd.play(SX_TAPE, .8f);
  }
  void endReplay() {
    replay.on = false;
    mode = PLAY;
    W.hold = false;
    gTime = liveTime;
    gEnv.hour = hour0;
    gEnv.rain = rain0;
    gEnv.wet = wet0;
    gEnv.fog = fog0;
    for (auto &q : R.rip) q.w = 0;
    fx.step(cur, 1e-4f);
    snd.play(SX_TAPE, .5f, 0, 1.2f);
    acc = 0;
    hud.t = 0;
  }
  // Keys that act on the game itself. Returns false when nothing below should see this frame's presses.
  void menu(float dt) {
    auto pressed = [&](Key k) {
      bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };  // consumed here, so a frame without a sim tick cannot toggle twice
    if (mode == PLAY && places.menuHome >= 0) {
      int home = places.menuHome;
      places.menuHome = -1;
      if (!hero.heat && places.ownsHome(home)) {
        mode = PAUSE;
        front.openResidence(home);
        memset(in.hit, 0, sizeof in.hit);
        return;
      }
    }
    if (mode == PLAY && missions.desk >= 0) {
      const int desk = missions.desk;
      missions.desk = -1;
      mode = PAUSE;
      front.openSelector(flightSelector(desk / 2, desk % 2), true);
      memset(in.hit, 0, sizeof in.hit);
      return;
    }
    if (mode != PAUSE || (front.page != Front::OUTFIT && front.page != Front::RESIDENCE))
      front.apply(dt, mode == PLAY);
    if (mode == TITLE || mode == PAUSE) {
      if (front.steer(in, dt) == Front::RESUME) {
        if (front.page == Front::OUTFIT) R.freeTarget(front.studioTarget);
        if (mode == TITLE) {
          front.leave();
          acc = DT;
        }
        mode = PLAY;
      }
      memset(in.hit, 0, sizeof in.hit);
      return;
    }  // the title, the pause menu and the big map
    if (mode == PLAY && places.tuneOpen) {
      const int nOpt = Places::TUNE_ITEM_N + 1;
      if (pressed(K_UP)) {
        places.tuneSel = (places.tuneSel + nOpt - 1) % nOpt;
        snd.play(SX_CLICK, .45f);
      }
      if (pressed(K_DOWN)) {
        places.tuneSel = (places.tuneSel + 1) % nOpt;
        snd.play(SX_CLICK, .45f);
      }
      static const Key numKeys[6] = {K_1, K_2, K_3, K_4, K_5, K_6};
      for (int i = 0; i < 6; i++)
        if (pressed(numKeys[i])) {
          places.tuneSel = i;
          places.tuneBuy(i);
        }
      const bool mv = front.moved, ck = front.click;
      front.moved = front.click = false;
      const int hit = hud.tuneBoxAt(front.mouse);
      if (mv && hit >= 0) places.tuneSel = hit;
      if (ck && hit >= 0) {
        places.tuneSel = hit;
        places.tuneBuy(hit);
      }
      if (pressed(K_OK) || pressed(K_OLLIE)) places.tuneBuy(places.tuneSel);
      if (pressed(K_PAUSE) || pressed(K_ENTER)) {
        snd.play(SX_CLICK, .5f, 0, .85f);
        places.closeTune();
      }
      memset(in.hit, 0, sizeof in.hit);
      return;
    }
    const bool stunt = in.down[K_OLLIE] || (hero.mode == PM_BOARD ? sk8.st != SK_GROUND || sk8.charging
                                                                  : hero.mode == PM_BIKE && hero.veh >= 0 && gBikes[hero.veh].mode != BM_ROLL);
    if (mode == PLAY && in.hit[K_METHOD] && !stunt && !hero.dead && !hero.busted) {
      in.hit[K_METHOD] = false;
      mode = PAUSE;
      front.openMap(true);
      return;
    }  // M is a grab in the air and the map everywhere else
    if (pressed(K_MUSIC)) snd.button();
    if (pressed(K_HELP)) hud.help = !hud.help;
    pressed(K_FULL);
    bool cam_ = pressed(K_CAM), pause = pressed(K_PAUSE), rep = pressed(K_REPLAY);
    if (mode == REPLAY) {
      if (pause || in.hit[K_OLLIE] || in.hit[K_OK] || in.hit[K_ENTER]) {
        endReplay();
        in.down[K_OLLIE] = false;
        memset(in.hit, 0, sizeof in.hit);
      } else if (pressed(K_LEFT) && clips.size() > 1)
        startReplay(-1, false);
      else if (pressed(K_RIGHT) && clips.size() > 1)
        startReplay(+1, false);
      else if (pressed(K_RESET))
        startReplay(0, true);
      else if (cam_ || rep)
        startReplay(0, false);
    } else if (pause && mode == PLAY) {
      mode = PAUSE;
      front.openPause();
    } else if (mode == PLAY && rep) {
      startReplay();
      if (mode != REPLAY) wantRep = 1.8f;
    } else if (cam_ && mode == PLAY) {
      cam.mode = (cam.mode + 1) % 3;
      mcam.mode = (mcam.mode + 1) % 3;
    }
    if (mode == PLAY && wantRep > 0) {
      wantRep -= dt;
      if (hero.mode != PM_BOARD || (sk8.st == SK_GROUND && sk8.landT > .35f)) {
        wantRep = 0;
        startReplay();
      }
    }  // Z in the air is kept until the landing
  }
  // Advances the replay or the world by dt and returns the camera for this frame. The test harness calls this too.
  View advance(float dt, bool fixed = false) {
    View v;
    bool was = mode == REPLAY;
    menu(dt);
    if (mode == REPLAY) {
      float sdt = 0;
      replay.manualSlow = in.down[K_MANUAL];
      const float rdt = replay.manualSlow ? dt * .35f : dt;
      if (!replay.step(rdt, sdt))
        endReplay();
      else {
        shown = replay.snap;
        gTime = shown.t;
        gEnv.hour = shown.hour;
        const auto &x = recd.extra((long)replay.t);
        gEnv.rain = x.rain;
        gEnv.wet = x.wet;
        gEnv.fog = x.fog;
        v = replay.view();
        W.projectileFocus.clear();
        W.projectileFocus.push_back(v.eye);
        W.projectileFocus.push_back(v.at);
        W.stream(v.at, {0, 0, 0});
        W.projectileFocus.clear();
        fx.step(shown, sdt);
      }
    }
    if (mode != REPLAY) {
      if (mode == PLAY) {
        float g = Front::gainOf(front.gain);
        float sx = in.mx, sy = in.my;
        if (fabsf(in.rx) > 1e-3f || fabsf(in.ry) > 1e-3f) {
          float cx = in.rx * (.35f + .65f * fabsf(in.rx));
          float cy = in.ry * (.35f + .65f * fabsf(in.ry));
          sx += cx * dt * 760.f;
          sy += cy * dt * 560.f;
        }
        mcam.look(sx * g, sy * (front.invert ? -g : g));
      }
      if (mode != PAUSE) {
        if (!was) acc += dt;
        int n = 0;
        while (acc >= DT * .999 && n < 8) {
          tick(mode == PLAY);
          acc -= DT;
          n++;
          memset(in.hit, 0, sizeof in.hit);
        }
        if (n == 8 || fixed) acc = 0;
        mixSnap(shown, prev, cur, fixed ? 1.f : (float)(acc / DT));
        if (!front.shake) shown.shake = sk8.shake = 0;
      }
      const bool pauseFrozen = mode == PAUSE && (frozenValid || front.page == Front::CHART);
      if (pauseFrozen) {
        v = frozenView;
      } else {
        float cd = mode == PAUSE ? 0 : dt;
        if (shown.mode == PM_BOARD) {
          v = cam.update(shown, sk8, cd, mode == TITLE);
          mcam.yaw = cam.yaw;
          mcam.init = true;
        } else {
          v = mcam.update(shown, cd);
          cam.yaw = mcam.yaw;
        }
        if (mode == TITLE) v = front.fly(dt);
        if (mode == PLAY) {
          missions.film(v);
          saves.step(dt);
        }
        frozenView = v;
      }
    }
    if (!(fine(v.eye) && fine(v.at) && fabsf(v.fov) < 4)) {
      cam = ChaseCam();
      mcam = ModeCam();
      cam.snapTo(cur);
      mcam.yaw = cam.yaw;
      v = View();
      v.at = hero.p + vec3{0, 1.2f, 0};
      v.eye = v.at + vec3{-3, 1, 0};
    }
    if (mode == REPLAY || mode == PAUSE) memset(in.hit, 0, sizeof in.hit);
    in.any = false;
    in.mx = in.my = 0;
    W.projectileFocus.clear();
    if (mode == PLAY) {
      for (auto &r : aviation.rounds)
        if (r.ticks > 0) {
          W.projectileFocus.push_back(r.p + r.d * 64);
          W.projectileFocus.push_back(r.p + r.d * 135);
        }
      for (const auto &c : cars.v)
        if (c.on && c.s().cls == VC_AIRCRAFT && c.abandoned && !c.wrecked) {
          W.projectileFocus.push_back(c.p);
          W.projectileFocus.push_back(c.p + c.fwd() * 75.f);
        }
    }
    if (mode == PLAY || (mode == TITLE && front.page != Front::CHART)) W.stream(mode == TITLE ? front.focus : hero.p, hero.v);
    return v;
  }
#ifdef GRIDLOCK_TUNE
  // tune.txt, see core/tune.h: twice a second, and only in a dev build.
  void tune(float dt) {
    static float wait = 0;
    if ((wait -= dt) > 0) return;
    wait = .5f;
    if (Tuning::dir.empty()) {
      Tuning::dir = gAndroidSaveDir;
      for (VehSpec &s : VEH) {
        std::string n = "vehicle.";
        for (const char *c = s.name; *c; c++) n += isalnum((unsigned char)*c) ? (char)tolower(*c) : '_';
        const std::pair<const char *, float *> of[] = {{".mass", &s.mass}, {".power", &s.power}, {".vmax", &s.vmax}, {".grip", &s.grip},
                                                       {".brake", &s.brake}, {".steer", &s.steer}, {".cg", &s.cgY}, {".front_drive", &s.drive}};
        for (auto &q : of) Tuning::add(n + q.first, q.second);
      }
    }
    if (Tuning::poll()) gDash.say("TUNED", fmt("%d values from tune.txt", (int)Tuning::wanted.size()), 0x7ee07e, 1.5f);
  }
#endif
  void frame(float dt, GLuint fb, int pw, int ph, float scale) {
    dt = std::min(dt, .05f);
#ifdef GRIDLOCK_TUNE
    tune(dt);
#endif
    View v = advance(dt);
    mix();
    draw(v, dt, fb, pw, ph, scale);
  }
  void ensureFrozen(int w, int h) {
    if (frozenFb && frozenW == w && frozenH == h) return;
    if (frozenFb) {
      glDeleteFramebuffers(1, &frozenFb);
      glDeleteTextures(1, &frozenTex);
    }
    glGenTextures(1, &frozenTex);
    glBindTexture(GL_TEXTURE_2D, frozenTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &frozenFb);
    glBindFramebuffer(GL_FRAMEBUFFER, frozenFb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, frozenTex, 0);
    frozenW = w;
    frozenH = h;
  }
  void renderWorld(const View &v, GLuint fb, int pw, int ph, float scale) {
    R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
    R.insts.clear();
    R.lights.clear();
    const vec3 camFwd = norm(v.at - v.eye);
    const bool rp = mode == REPLAY && replay.on;
    gDestruct.updateOffscreen(v.eye, camFwd);
    gDestruct.syncRenderer(rp, shown.t);
    W.draw(v.eye, camFwd);
    gDestruct.draw(v, rp, shown.t);
    lanternLights(v.eye);
    static Mesh m;
    m.clear();
    MB b(&m);
    const Snap &s = shown;
    gClose.frame(rp);
    if (!rp) missions.overhear(s.t);
    Kit::westLive(b, v.eye);
    player.draw(b, s, v);
    if ((s.flags & SNF_BOARD) && (s.mode == PM_BOARD || (len(s.boardP - v.eye) > .62f && len(v.eye - s.sk.j[J_HEAD]) > .42f)))
      R.inst(&life.boardMesh[s.outfit.style[4]], mTrans(s.boardP) * mQuat(s.boardQ));
    life.draw(b, s, v);
    police.draw(b, s, v);
    drawRiders(b, s, v);
    cars.draw(s, v);
    traffic.drawSignals(b, v.eye);
    harbor.draw(b, v);
    missions.draw(b, s, v);
    R.dyn.upload(m, true);
    fx.emitQuads(v);
    R.render(v, s.pos + vec3{0, .8f, 0}, fb, pw, ph);
  }
  void draw(const View &v, float dt, GLuint fb, int pw, int ph, float scale) {
    const Snap &s = shown;
    const bool mapOnly = front.page == Front::CHART && (mode == PAUSE || mode == TITLE);
    if (mode == PAUSE && front.page == Front::OUTFIT) {
      front.studio(fb,pw,ph);
    } else if (mapOnly) {
      // The map is opaque, so the world behind it is not drawn (nor refreshed).
      if (mode != PAUSE) frozenValid = false;
    } else if (mode == PAUSE) {
      // The pause menu leaves the world frozen. Render it once and reuse that frame until the menu closes.
      const bool changed = fabsf(gEnv.hour - frozenHour) > .001f || fabsf(gEnv.rain - frozenRain) > .001f || fabsf(gEnv.wet - frozenWet) > .001f ||
                           fabsf(gEnv.fog - frozenFog) > .001f || front.shake != frozenShake;
      if (!frozenValid || frozenW != pw || frozenH != ph || changed) {
        ensureFrozen(pw, ph);
        renderWorld(v, frozenFb, pw, ph, scale);
        frozenHour = gEnv.hour;
        frozenRain = gEnv.rain;
        frozenWet = gEnv.wet;
        frozenFog = gEnv.fog;
        frozenShake = front.shake;
        frozenValid = true;
      }
      R.present(frozenTex, fb, pw, ph);
    } else {
      frozenValid = false;
      renderWorld(v, fb, pw, ph, scale);
    }
    front.paint(mode == PLAY, mode == REPLAY, s, v, dt, fb, pw, ph);
  }
};
static Game game;

// ---- what the window needs besides Cocoa, kept apart so that it can be tried without one ----
// Everything that can be held down: key codes 0-127, then shift, control and the two mouse buttons.
enum { SRC_SHIFT = 128, SRC_CTRL, SRC_LEFT, SRC_RIGHT, SRC_N };
static int mapKey(int code) {
  static const std::pair<int, int> k[] = {
      {13, K_UP},         {126, K_UP},        {1, K_DOWN},       {125, K_DOWN}, {0, K_LEFT},   {123, K_LEFT}, {2, K_RIGHT},  {124, K_RIGHT},
      {49, K_OLLIE},      {38, K_KICK},       {40, K_HEEL},      {37, K_SHOVE}, {32, K_TRE},   {34, K_HARD},  {31, K_IMP},   {45, K_INDY},
      {46, K_METHOD},     {6, K_REPLAY},      {8, K_CAM},        {15, K_RESET}, {11, K_MUSIC}, {35, K_PAUSE}, {53, K_PAUSE}, {48, K_HELP},
      {3, K_ENTER},       {5, K_BOARD},       {4, K_HORN},       {14, K_ACT},   {12, K_Q},     {7, K_X},      {9, K_V},      {17, K_T},
      {18, K_1},          {19, K_2},          {20, K_3},         {21, K_4},     {23, K_5},     {22, K_6},     {36, K_OK},    {76, K_OK},    {SRC_SHIFT, K_MANUAL},
      {SRC_CTRL, K_FIRE}, {SRC_LEFT, K_FIRE}, {SRC_RIGHT, K_AIM}};
  for (auto &q : k)
    if (q.first == code) return q.second;
  return -1;
}
struct Held {
  bool on[SRC_N] = {};
  // An action stays down as long as one of its sources is: letting go of the mouse does not stop the fire that CTRL holds.
  void set(int src, bool d, Input &in) {
    if (src < 0 || src >= SRC_N || on[src] == d) return;
    on[src] = d;
    const int k = mapKey(src);
    if (d) in.any = true;
    if (k < 0) return;
    bool any = false;
    for (int i = 0; i < SRC_N && !any; i++) any = on[i] && mapKey(i) == k;
    if (any && !in.down[k]) in.hit[k] = true;
    in.down[k] = any;
  }
  void none(Input &in) {
    memset(on, 0, sizeof on);
    memset(in.down, 0, sizeof in.down);
    memset(in.hit, 0, sizeof in.hit);
    in.mx = in.my = 0;
  }
};
// The time between two pictures as the game should see it, and how often to show one. The clock is read at odd moments, but pictures appear on the beat of the
// screen, so a step close to a whole number of beats becomes one; what was cut off is paid back little by little, so the game never runs fast or slow. A screen
// with more than 90 beats a second gets a picture on every beat only while the work fits with room to spare: an even 60 looks better than a 120 that stumbles.
struct Pacer {
  double hz = 60, last = 0, owe = 0, flip = 0, off = 0, due = 0;
  int each = 1, good = 0, bad = 0, rest = 0, slip = 0;
  bool loose = false;
  void screen(double h) {
    if (!(h >= 24 && h <= 500)) h = 60;
    if (fabs(h - hz) < .5) return;
    hz = h;
    each = h > 90 ? 2 : 1;
    good = bad = rest = 0;
    owe = 0;
  }
  float step(double t) {
    double dt = last > 0 ? std::max(0., t - last) : 1 / hz;
    last = t;
    if (dt > .05) {
      owe = 0;
      return .05f;
    }
    const double P = 1 / hz, n = std::max(1., floor(dt / P + .5));
    off += (fabs(dt - n * P) / P - off) * .03;
    if (off > .22) return (float)dt;  // off: how far from the beat it usually is; a machine that keeps no beat gets the plain time
    owe += dt - n * P;
    if (fabs(owe) > 2 * P) {
      owe -= dt - n * P;
      return (float)dt;
    }
    const double fix = clampf((float)(owe * .05), (float)(-.05 * P), (float)(.05 * P));
    owe -= fix;
    return (float)(n * P + fix);
  }
  // ms: what the slower of processor and graphics needed for the picture.
  void cost(float ms) {
    if (hz <= 90) return;
    if (rest > 0) rest--;
    const double P = 1000 / hz;
    if (each == 1) {
      bad = ms > .95 * P ? bad + 3 : std::max(0, bad - 1);
      if (bad > 60) {
        each = 2;
        bad = good = 0;
        rest = 1800;
      }
    } else {
      good = ms < .7 * P ? good + 1 : 0;
      if (good > 120 && rest <= 0) {
        each = 1;
        good = bad = 0;
      }
    }
  }
  // Seconds to hold a finished picture back so that it goes out on the right beat. Whether handing it over waits for the screen differs from system to system:
  // if it does, flip tells where the beat is, and if not, an even distance to the last one has to do; the hair less lets a delay that crept in wear off.
  double wait(double t) {
    double e = (each > 1 || loose) && flip > 0 ? std::max(flip + (each - .45) / hz, due + (each - .002) / hz) : t;
    if (e < t || e - t > .1) e = t;
    due = e;
    return e - t;
  }
  // The picture was handed over from a to b. For a window that nobody sees, and on some systems always, the program is not held up then: it would draw hundreds
  // a second and empty the battery. Half a second of that and the clock keeps the beat, until the screen does again.
  void shown(double a, double b) {
    if (loose) {
      slip = b - a > .0015 ? slip + 1 : 0;
      if (slip > 10) {
        loose = false;
        slip = 0;
      }
    } else {
      slip = b - flip < .7 / hz ? slip + 1 : std::max(0, slip - 1);
      if (slip > 30) {
        loose = true;
        slip = 0;
      }
    }
    flip = b;
  }
};

