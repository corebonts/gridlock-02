static int auditLauncher() {
  const Hero before = hero;
  const auto mode = game.mode;
  const Input input = game.in;
  const AirTraffic pool = aviation;
  hero = Hero{};
  hero.mode = PM_FOOT;
  game.mode = Game::PLAY;
  game.in = {};
  int failures = 0;
  SaveData old;
  SaveIn ammo{"ammo", " 0 1 34 90"};
  old.each(ammo);
  if (old.ammo[WP_SMG] != 90 || old.ammo[WP_LAUNCHER]) ++failures;

  Front menu;
  menu.point(.99f, .99f);
  menu.click = true;
  menu.steer(game.in, DT);
  if (hero.has[WP_LAUNCHER]) ++failures;
  menu.openPause();
  menu.click = true;
  hero.hp = .25f;
  const long notes = snd.notes;
  if (menu.steer(game.in, DT) != Front::NOTHING || hero.hp != 1 || hero.armor != 1) ++failures;
  if (snd.notes != notes + 1 || snd.note[notes % Audio::NOTES].sfx != SX_CHECKPOINT || menu.refillFlash <= 0) ++failures;
  menu.steer(game.in, .5f);
  if (menu.refillFlash > 0 || snd.notes != notes + 1) ++failures;
  for (int w = WP_BAT; w < WP_N; ++w)
    if (!hero.has[w] || hero.ammo[w] != MAX_AMMO) ++failures;

  LinuxInput pad;
  pad.rawLt = 1;
  pad.pump(DT);
  if (!game.in.down[K_Q] || !game.in.down[K_AIM]) ++failures;
  pad.gpDown[GP_R3] = true;
  pad.pump(DT);
  if (game.in.down[K_Q] || game.in.down[K_V] || !game.in.down[K_AIM]) ++failures;
  pad.rawLt = 0;
  pad.gpDown[GP_R3] = false;
  pad.pump(DT);
  pad.rawLt = 1;
  pad.pump(DT);
  if (!game.in.down[K_Q]) ++failures;

  Player shooter;
  Input trigger;
  trigger.hit[K_5] = trigger.hit[K_FIRE] = true;
  shooter.arms(trigger, DT);
  shooter.arms(trigger, DT);
  const auto &round = aviation.rounds[pool.launched % 12];
  if (hero.weapon != WP_LAUNCHER || hero.ammo[WP_LAUNCHER] != MAX_AMMO - 1 ||
      aviation.launched != pool.launched + 1 || round.ticks != 240 || round.owner != -1 ||
      fabsf(len(round.d) - 1) > .001f) ++failures;
  // Aim vertically in clear air. Free aim must drop the lock but keep the skyward ray.
  const Chopper savedHeli = police.heli;
  hero.p += vec3{0, 500, 0};  // Stay clear of aircraft stands so shot.step() cannot populate the next audit.
  ModeCam camera;
  camera.look(0, -2000);
  hero.look = camera.forward();
  shooter.camEye = hero.p;
  shooter.sk.j[J_HAR] = hero.p + vec3{0, 1.4f, 0};
  police.heli = {};
  police.heli.on = true;
  police.heli.p = hero.p + vec3{0, 40, 0};
  Input aim;
  aim.down[K_AIM] = aim.down[K_Q] = aim.hit[K_Q] = true;
  shooter.arms(aim, DT);
  if (!shooter.lockHeli || len(shooter.aimAt - police.heli.center()) > .01f) ++failures;
  aim.down[K_Q] = aim.hit[K_Q] = false;
  for (int i = 0; i * DT < 1.1f; ++i) shooter.arms(aim, DT);
  if (shooter.lockHeli || shooter.aimDir.y < .999f) ++failures;
  aim.hit[K_FIRE] = true;
  shooter.arms(aim, DT);
  AirTraffic shot;
  shot.rounds[0] = aviation.rounds[(aviation.launched - 1) % 12];
  if (aviation.launched != pool.launched + 2 || shot.rounds[0].d.y < .999f || police.heli.hp != 1) ++failures;
  for (int i = 0; i < 24 && shot.rounds[0].ticks; ++i) shot.step();
  if (police.heli.hp > 0 || shot.rounds[0].ticks) ++failures;
  hero.weapon = WP_PISTOL;
  police.heli.hp = 1;
  shooter.bullet(hero.p, hero.look, 20, .35f, DR_PLAYER, -1);
  if (police.heli.hp != 1) ++failures;
  shooter.bullet(hero.p, hero.look, 90, .35f, DR_PLAYER, -1);
  if (fabsf(police.heli.hp - .93f) > .001f) ++failures;
  police.heli = savedHeli;
  aviation = pool;
  hero = before;
  game.mode = mode;
  game.in = input;
  __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "Launcher and aiming checks: %d failures", failures);
  return failures;
}

static int auditAirfields(int pw, int ph, float scale) {
  int failures = 0;
  // Old saves list spot indices. Neither airport may reinterpret a pre-expansion bit.
  uint64_t old = 0;
  SaveIn legacy{"spots", " 0 1 2 3 4 5 6 7"};
  legacy.set("spots", old, SPOT_N);
  const auto original = missions.beaten;
  missions.beaten = (uint32_t)old;
  auto skateStops = [] {
    auto stops = chart.travelDests();
    stops.erase(std::remove_if(stops.begin(), stops.end(), [](const auto &d) { return d.icon != BI_SKATE; }), stops.end());
    return stops;
  };
  if (old != 255 || skateStops().size() != 8) ++failures;
  for (int i = 0; i < 2; ++i) {
    Kit near, far;
    near.airfield(i, true);
    far.airfield(i, false);
    auto p = AIRFIELD[i];
    W.stream(p, {}, true);
    missions.beaten |= 1u << (8 + i);
    auto dests = skateStops();
    vec3 landing = onLand(AIR_SPOT[i]);
    if (dests.size() != size_t(9 + i) || len(dests.back().landP - AIR_SPOT[i]) > .01f ||
        fabsf(landing.y - p.y) > .05f || !Player::roomAt(landing) || near.rails.empty()) ++failures;
    if (near.mesh.i.size() > 45000 * 3 || far.mesh.i.size() > 6000 * 3 || near.sol.size() > 250 || near.lights.size() > 24) ++failures;
    for (int z = -175; z <= 175; z += 5)
      for (int x = -21; x <= 21; x += 3)
        if (fabsf(W.ground(p.x + x, p.z + z, p.y + 20).y - p.y) > .03f) ++failures;
    for (int k : {VK_HUDSON, VK_FALCON, VK_VIPER}) {
      int id = cars.spawn(k, aircraftStand(i, k - VK_HUDSON), -PI / 2, VM_SIM);
      if (id < 0) return 1;
      Vehicle &c = cars.v[id];
      c.driver = DR_PLAYER;
      c.engine = true;
      c.in.thr = 1;
      for (int j = 0; j < 800 && c.p.y < p.y + 10 && !c.wrecked; j++) fly(c, DT);
      if (!c.airborne || c.wrecked || !isVecFinite(c.p) || c.p.z < p.z - 140) ++failures;
      c.p = p + vec3{0, 6, 130};
      c.pitch = 0;
      c.in = {};
      c.in.lean = -.18f;
      c.v = {0, 0, k == VK_VIPER ? -39.f : -24.f};
      for (int j = 0; j < 600 && c.airborne && !c.wrecked; j++) fly(c, DT);
      c.in.hand = true;
      for (int j = 0; j < 180; j++) fly(c, DT);
      if (c.wrecked || c.airborne || !isVecFinite(c.p) || len(c.v) > .1f || fabsf(c.p.z - p.z) > 176) ++failures;
      if (k == VK_VIPER && !i) {
        AirTraffic test;
        c.p.y = 240;
        c.in.jump = true;
        for (int tick = 0; tick < 7200; tick++) test.fire(c);
        if (test.launched != 240) ++failures;
      }
      cars.remove(id);
    }
    // A real projectile must hit the parked sedan before the end of its segment.
    int victim = cars.spawn(VK_SEDAN, p, 0);
    if (victim < 0) return 1;
    AirTraffic salvo;
    salvo.rounds[0] = {p + vec3{0, .75f, 9}, {0, 0, -1}, -1, 240};
    for (int tick = 0; tick < 5; tick++) salvo.step();
    if (salvo.rounds[0].ticks || cars.v[victim].health > 0 || cars.v[victim].blame != DR_PLAYER) ++failures;
    cars.remove(victim);
    if (!i) {
      // 1. Diving rocket ground impact must land on the surface (no underground overshoot) and damage a sedan 5 m beside it.
      blasts.clear();
      int beside = cars.spawn(VK_SEDAN, p + vec3{5.f, 0, 0}, 0);
      if (beside < 0) return 1;
      AirTraffic dive;
      vec3 dir = norm(vec3{0, -1, -1});
      dive.rounds[0] = {p + vec3{0, 12.f, 12.f}, dir, -1, 240};
      for (int tick = 0; tick < 12 && dive.rounds[0].ticks > 0; tick++) dive.step();
      float gnd = W.ground(dive.rounds[0].p.x, dive.rounds[0].p.z, p.y + 5.f).y;
      if (dive.rounds[0].ticks || dive.rounds[0].p.y < gnd - .1f || dive.rounds[0].p.y > gnd + .35f ||
          cars.v[beside].health > .35f || len(cars.v[beside].v) < 1.5f) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "ROCKET GROUND TEST FAILED y=%.2f gnd=%.2f hp=%.2f v=%.2f",
                            dive.rounds[0].p.y, gnd, cars.v[beside].health, len(cars.v[beside].v));
        ++failures;
      }
      cars.remove(beside);

      // 1b. Bare terrain diving rocket (no deck solid) must also stop right at terrainY, not underground.
      AirTraffic diveTerr;
      vec3 street{0, 0, 0};
      diveTerr.rounds[0] = {street + vec3{0, 12.f, 12.f}, dir, -1, 240};
      for (int tick = 0; tick < 12 && diveTerr.rounds[0].ticks > 0; tick++) diveTerr.step();
      float tg = terrainY(diveTerr.rounds[0].p.x, diveTerr.rounds[0].p.z);
      if (diveTerr.rounds[0].ticks || diveTerr.rounds[0].p.y < tg - .1f || diveTerr.rounds[0].p.y > tg + .35f) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "ROCKET TERRAIN TEST FAILED y=%.2f tg=%.2f", diveTerr.rounds[0].p.y, tg);
        ++failures;
      }

      // 2. Fuel Tanker hit by a rocket must take lethal damage (not reduced by mass scaling), detonate with secondary blasts,
      //    and damage a bystander sedan 18 m away.
      blasts.clear();
      int tanker = cars.spawn(VK_FUELTRUCK, p + vec3{0, 0, -20}, 0);
      int bystander = cars.spawn(VK_SEDAN, p + vec3{18.f, 0, -20}, 0);
      if (tanker < 0 || bystander < 0) return 1;
      AirTraffic vsTank;
      vsTank.rounds[0] = {p + vec3{0, 1.5f, -10}, {0, 0, -1}, -1, 240};
      for (int tick = 0; tick < 10; tick++) vsTank.step();
      if (cars.v[tanker].health > 0) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FUEL TANKER ROCKET DAMAGE FAILED hp=%.2f", cars.v[tanker].health);
        ++failures;
      }
      for (int tick = 0; tick < 60; tick++) {
        upkeep(cars.v[tanker], DT);
        blasts.step(DT);
      }
      if (!cars.v[tanker].wrecked || cars.v[bystander].health >= .99f) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FUEL TANKER CHAIN FAILED wrecked=%d bystanderHp=%.2f",
                            (int)cars.v[tanker].wrecked, cars.v[bystander].health);
        ++failures;
      }
      cars.remove(tanker);
      cars.remove(bystander);

      // 3. Airfield Aviation Fuel Farm must react to a rocket hit with secondary tank blasts and damage a nearby vehicle.
      blasts.clear();
      vec3 tp = BlastSys::tankPos(0);
      int apronCar = cars.spawn(VK_SEDAN, tp + vec3{-14.f, -2.15f, 0}, 0);
      if (apronCar < 0) return 1;
      blasts.detonate(tp + vec3{-4.f, 0, 0}, 1.4f, -1, DR_PLAYER);
      for (int tick = 0; tick < 45; tick++) blasts.step(DT);
      if (blasts.tankFire[0] <= 0 || cars.v[apronCar].health >= .95f) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "FUEL FARM TEST FAILED fire=%.2f carHp=%.2f",
                            blasts.tankFire[0], cars.v[apronCar].health);
        ++failures;
      }
      cars.remove(apronCar);

      // 4. NJ Gas Station pump hit must chain-react across neighboring pumps in the forecourt.
      blasts.clear();
      vec3 gasP{NJ_AV[0] - NJ_HW - 25.f, NJ_Y + CURB, BR_Z - TOLL_HW - 21.f};
      W.stream(gasP, {}, true);
      int firstPump = -1, totalPumps = 0;
      for (auto &t : W.tile)
        if (t->state == Tile::LIVE && t->dist(gasP) < 40.f)
          for (int j = t->prop0; j < t->prop0 + t->nprop; j++)
            if (W.props[j].kind == PR_GASPUMP && !W.props[j].broken) {
              if (firstPump < 0) firstPump = j;
              ++totalPumps;
            }
      if (firstPump >= 0 && totalPumps >= 4) {
        topple(firstPump, W.props[firstPump].p, {0, 0, 1}, 18.f, {0, 0, -6}, DR_PLAYER);
        for (int tick = 0; tick < 90; tick++) blasts.step(DT);
        int brokenPumps = 0;
        for (auto &t : W.tile)
          if (t->state == Tile::LIVE && t->dist(gasP) < 40.f)
            for (int j = t->prop0; j < t->prop0 + t->nprop; j++)
              if (W.props[j].kind == PR_GASPUMP && W.props[j].broken) ++brokenPumps;
        if (brokenPumps < 4) {
          __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "GAS STATION CHAIN FAILED broken=%d/%d", brokenPumps, totalPumps);
          ++failures;
        }
      } else {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "GAS STATION PUMPS NOT FOUND total=%d", totalPumps);
        ++failures;
      }
      blasts.clear();
      W.stream(p, {}, true);
    }
    std::string dir = std::string("/tmp/gridlock-inspect/") + (i ? "palisade_airfield" : "hudson_municipal");
    ensureDir("/tmp/gridlock-inspect");
    ensureDir(dir);
    int parked[3];
    for (int j = 0; j < 3; j++) parked[j] = cars.spawn(VK_HUDSON + j, aircraftStand(i, j), -PI / 2);
    cars.write(game.shown);
    renderInspectShot(dir + "/aerial.ppm", p + vec3{155, 214, 278}, p, 15, pw, ph, scale);
    renderInspectShot(dir + "/approach.ppm", p + vec3{0, 20, 228}, p, 18.6f, pw, ph, scale);
    renderInspectShot(dir + "/skate.ppm", AIR_PARK[i] + vec3{20, 19, 32}, AIR_PARK[i], 16, pw, ph, scale);
    for (int id : parked) cars.remove(id);
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "AIRFIELD %d near=%zu far=%zu lights=%zu cumulative failures=%d", i, near.mesh.i.size() / 3,
                        far.mesh.i.size() / 3, near.lights.size(), failures);
  }
  missions.beaten = original;
  W.stream(CARRIER_STERN, {}, true);
  int jets[2];
  for (int j = 0; j < 2; ++j) {
    jets[j] = cars.spawn(VK_VIPER, carrierStand(j), carrierHeading(j));
    if (jets[j] < 0) return 1;
  }
  std::string dir = "/tmp/gridlock-inspect/vigilance";
  ensureDir(dir);
  cars.write(game.shown);
  renderInspectShot(dir + "/deck.ppm", {-478, 45, 98}, {-555, 15, 46}, 15, pw, ph, scale);
  renderInspectShot(dir + "/gangway.ppm", {-481, 9, 20}, {-579, 12, 17}, 16, pw, ph, scale);
  for (int j = 0; j < 2; ++j) {
    auto &c = cars.v[jets[j]];
    c.driver = DR_PLAYER;
    c.engine = true;
    c.in.thr = 1;
    for (int tick = 0; tick < 600 && !c.wrecked && c.p.x > CARRIER_STERN.x - CARRIER_LENGTH; tick++) fly(c, DT);
    if (!c.airborne || c.wrecked || c.p.y < CARRIER_STERN.y + 6) ++failures;
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "CARRIER bay %d x=%.1f y=%.1f wrecked=%d failures=%d", j, c.p.x, c.p.y, c.wrecked, failures);
    cars.remove(jets[j]);
  }

  // Mid-air aircraft bailout, unmanned deceleration/stall/crash, and paragliding audit.
  {
    const Hero savedHero = hero;
    const auto savedMode = game.mode;
    const Input savedIn = game.in;
    game.mode = Game::PLAY;
    game.in = {};

    std::string gdir = "/tmp/gridlock-inspect/paraglide";
    ensureDir("/tmp/gridlock-inspect");
    ensureDir(gdir);

    const vec3 startBase{60.f, 130.f, 220.f};
    W.stream(startBase, {0, 0, -50}, true);

    for (int k : {VK_HUDSON, VK_FALCON, VK_VIPER}) {
      const float initSp = k == VK_VIPER ? 88.f : k == VK_FALCON ? 52.f : 36.f;
      int id = cars.spawn(k, startBase, -PI * .5f, VM_SIM);
      if (id < 0) {
        ++failures;
        continue;
      }
      Vehicle &c = cars.v[id];
      c.stand = 0;
      c.driver = DR_PLAYER;
      c.engine = true;
      c.airborne = true;
      c.pitch = 0.f;
      c.bank = 0.f;
      c.q = qaxis({0, 1, 0}, PI * .5f);
      c.v = c.fwd() * initSp;

      hero = Hero{};
      hero.mode = PM_CAR;
      hero.veh = id;
      hero.p = c.p;
      hero.v = c.v;
      hero.yaw = c.yaw();
      player.sinceMode = 1.0f;

      Input bailIn;
      bailIn.hit[K_ENTER] = true;
      player.step(bailIn, DT);
      if (hero.mode != PM_GLIDE || hero.veh != -1 || c.driver != DR_NONE || !c.abandoned || c.blame != DR_PLAYER ||
          !isVecFinite(hero.p) || !isVecFinite(hero.v)) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "BAILOUT FAIL kind=%d mode=%d veh=%d ab=%d", k, (int)hero.mode, hero.veh, (int)c.abandoned);
        ++failures;
      }

      bool sawSlowdown = false, sawNoseDown = false, shotGlide = false;
      for (int tick = 0; tick < 2400 && c.on && !c.wrecked; ++tick) {
        Input glideIn;
        if (tick > 60 && tick < 130) glideIn.down[K_RIGHT] = true;
        player.step(glideIn, DT);
        aviation.stands();
        fly(c, DT);
        upkeep(c, DT);
        blasts.step(DT);
        if (len(c.v) < initSp * .85f) sawSlowdown = true;
        if (c.pitch < -.15f) sawNoseDown = true;
        if (k == VK_VIPER && !shotGlide && player.glideOpen >= .99f && tick >= 95) {
          shotGlide = true;
          player.write(game.shown);
          cars.write(game.shown);
          vec3 back = yawDir(hero.yaw);
          renderInspectShot(gdir + "/glide_midtown.ppm", hero.p - back * 7.2f + vec3{1.5f, 3.6f, 0}, hero.p + vec3{0, 2.0f, 0}, 15.5f, pw, ph, scale, true);
        }
      }
      if (!c.on || !c.wrecked || !sawSlowdown || !sawNoseDown) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "UNMANNED CRASH FAIL kind=%d on=%d wrecked=%d slow=%d nose=%d y=%.1f sp=%.1f",
                            k, (int)c.on, (int)c.wrecked, (int)sawSlowdown, (int)sawNoseDown, c.p.y, len(c.v));
        ++failures;
      } else if (k == VK_VIPER) {
        // Let any mid-air wreckage fall to rest, then capture crash shot.
        for (int tick = 0; tick < 600 && c.airborne; ++tick) {
          fly(c, DT);
          upkeep(c, DT);
        }
        if (c.airborne) ++failures;
        W.stream(c.p, {}, true);
        cars.write(game.shown);
        renderInspectShot(gdir + "/plane_crash.ppm", c.p + vec3{16.f, 10.f, 16.f}, c.p + vec3{0, 1.5f, 0}, 15.5f, pw, ph, scale);
      }
      if (c.on) cars.remove(id);
    }

    // Paraglider controls: steering, dive vs flare, ground landing, water landing, and mid-air cutaway.
    W.stream(AIRFIELD[0], {}, true);
    hero = Hero{};
    hero.mode = PM_GLIDE;
    hero.p = AIRFIELD[0] + vec3{0, 50.f, 0};
    hero.yaw = 0.f;
    hero.v = {13.5f, -2.6f, 0};
    player.glideT = 1.0f;
    player.glideOpen = 1.0f;
    player.glidePopped = true;
    player.glideBank = 0.f;
    player.glidePitch = 0.f;
    player.glideSpeed = 13.5f;
    player.hv = {13.5f, 0, 0};
    player.vy = -2.6f;

    float yaw0 = hero.yaw;
    for (int tick = 0; tick < 72; ++tick) {
      Input in;
      in.down[K_RIGHT] = true;
      player.step(in, DT);
    }
    if (player.glideBank < .25f || wrapPi(hero.yaw - yaw0) < .15f) ++failures;

    for (int tick = 0; tick < 90; ++tick) {
      Input in;
      in.down[K_UP] = true;
      player.step(in, DT);
    }
    const float diveSp = len(flat(hero.v)), diveVy = hero.v.y;

    for (int tick = 0; tick < 110; ++tick) {
      Input in;
      in.down[K_DOWN] = true;
      player.step(in, DT);
    }
    const float flareSp = len(flat(hero.v)), flareVy = hero.v.y;
    if (!(flareSp < diveSp - 4.f && flareVy > diveVy + 1.5f)) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "GLIDE TRIM FAIL diveSp=%.1f flareSp=%.1f diveVy=%.1f flareVy=%.1f",
                          diveSp, flareSp, diveVy, flareVy);
      ++failures;
    }

    // Soft runway landing -> PM_FOOT without death or damage.
    hero.p = AIRFIELD[0] + vec3{0, 10.f, 0};
    hero.hp = 1.f;
    for (int tick = 0; tick < 800 && hero.mode == PM_GLIDE; ++tick) {
      Input in;
      in.down[K_OLLIE] = true;
      player.step(in, DT);
    }
    if (hero.mode != PM_FOOT || hero.dead || hero.hp < .99f) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "GLIDE LAND FAIL mode=%d dead=%d hp=%.2f", (int)hero.mode, (int)hero.dead, hero.hp);
      ++failures;
    }

    // Water touchdown -> PM_SWIM.
    hero.mode = PM_GLIDE;
    hero.p = {-600.f, 8.f, 0.f};
    hero.v = {10.f, -2.5f, 0.f};
    player.glideT = 1.0f;
    player.glideOpen = 1.0f;
    player.glideSpeed = 10.f;
    player.vy = -2.5f;
    for (int tick = 0; tick < 600 && hero.mode == PM_GLIDE; ++tick) {
      Input in;
      player.step(in, DT);
    }
    if (hero.mode != PM_SWIM) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "GLIDE WATER FAIL mode=%d", (int)hero.mode);
      ++failures;
    }

    // Mid-air cutaway -> PM_FOOT in A_AIR, then re-deploy paraglider with SPACE (K_OLLIE) after 0.2s freefall.
    hero.mode = PM_GLIDE;
    hero.p = AIRFIELD[0] + vec3{0, 45.f, 0};
    hero.v = {12.f, -2.5f, 0};
    player.glideT = 1.2f;
    player.glideOpen = 1.0f;
    Input cutIn;
    cutIn.hit[K_ENTER] = true;
    player.step(cutIn, DT);
    if (hero.mode != PM_FOOT || player.act != Player::A_AIR || player.canDeployGlide()) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "GLIDE CUTAWAY FAIL mode=%d act=%d can=%d", (int)hero.mode, (int)player.act,
                          (int)player.canDeployGlide());
      ++failures;
    }
    for (int tick = 0; tick < 30; ++tick) {
      Input fallIn;
      player.step(fallIn, DT);
    }
    if (!player.canDeployGlide()) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "GLIDE REDEPLOY ELIGIBILITY FAIL y=%.1f airT=%.2f", hero.p.y, player.airT);
      ++failures;
    }
    {
      Input depIn;
      depIn.hit[K_OLLIE] = true;
      player.step(depIn, DT);
      if (hero.mode != PM_GLIDE || !isVecFinite(hero.p) || !isVecFinite(hero.v)) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "GLIDE REDEPLOY FAIL mode=%d", (int)hero.mode);
        ++failures;
      }
    }

    // Normal street jump must NOT allow paraglider deployment, while high skyscraper-height drop MUST deploy cleanly.
    player.toFoot(AIRFIELD[0] + vec3{0, 0, 20.f}, 0.f);
    {
      Input jmpIn;
      jmpIn.hit[K_OLLIE] = jmpIn.down[K_OLLIE] = true;
      player.step(jmpIn, DT);
      for (int tick = 0; tick < 30; ++tick) {
        Input airIn;
        player.step(airIn, DT);
      }
      if (player.canDeployGlide()) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "STREET JUMP FALSE GLIDE FAIL y=%.1f", hero.p.y);
        ++failures;
      }
      Input tryIn;
      tryIn.hit[K_OLLIE] = true;
      player.step(tryIn, DT);
      if (hero.mode == PM_GLIDE) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "STREET JUMP DEPLOYED GLIDE FAIL");
        ++failures;
      }
    }
    // High drop (skyscraper BASE jump) -> deploys paraglider on K_OLLIE and glides to a safe landing.
    player.toFoot(AIRFIELD[0], 0.f);
    hero.p = AIRFIELD[0] + vec3{0, 35.f, 0};
    player.fall();
    player.hv = {5.5f, 0, 0};
    for (int tick = 0; tick < 30; ++tick) {
      Input fallIn;
      player.step(fallIn, DT);
    }
    if (!player.canDeployGlide()) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "SKYSCRAPER BASE JUMP ELIGIBILITY FAIL y=%.1f airT=%.2f", hero.p.y, player.airT);
      ++failures;
    }
    {
      Input depIn;
      depIn.hit[K_OLLIE] = true;
      player.step(depIn, DT);
      if (hero.mode != PM_GLIDE || player.glideOpen > .1f || player.glideSpeed < 8.f) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "SKYSCRAPER BASE JUMP DEPLOY FAIL mode=%d open=%.2f sp=%.1f", (int)hero.mode,
                            player.glideOpen, player.glideSpeed);
        ++failures;
      }
      hero.hp = 1.f;
      for (int tick = 0; tick < 3600 && hero.mode == PM_GLIDE; ++tick) {
        Input gIn;
        gIn.down[K_OLLIE] = true;
        player.step(gIn, DT);
      }
      if (hero.mode != PM_FOOT || hero.dead || hero.hp < .99f) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "SKYSCRAPER BASE JUMP LAND FAIL mode=%d dead=%d hp=%.2f", (int)hero.mode,
                            (int)hero.dead, hero.hp);
        ++failures;
      }
    }

    // Wrecked airborne aircraft must fall to ground (never float mid-air).
    int wrk = cars.spawn(VK_FALCON, AIRFIELD[0] + vec3{0, 60.f, 0}, 0, VM_SIM);
    if (wrk >= 0) {
      Vehicle &wc = cars.v[wrk];
      wc.wrecked = true;
      wc.airborne = true;
      wc.v = {6.f, -2.f, 0};
      wc.w = {1.f, .5f, 1.f};
      for (int tick = 0; tick < 600 && wc.airborne; ++tick) fly(wc, DT);
      float gnd = W.ground(wc.p.x, wc.p.z, wc.p.y + 2.f).y;
      if (wc.airborne || fabsf(wc.p.y - gnd) > .25f) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "WRECK FALL FAIL air=%d y=%.2f gnd=%.2f", (int)wc.airborne, wc.p.y, gnd);
        ++failures;
      }
      cars.remove(wrk);
    }

    gDestruct.clear();
    blasts.clear();
    gEvents.flip();
    gEvents.flip();
    player.toFoot(savedHero.p, savedHero.yaw);
    hero = savedHero;
    game.mode = savedMode;
    game.in = savedIn;
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "BAILOUT+PARAGLIDE AUDIT cumulative failures=%d", failures);
  }
  return failures;
}

static int auditReplay(int pw, int ph, float scale) {
  int failures = 0;
  // Reset transient state cleanly for a deterministic Viper airstrike replay test.
  game.endReplay();
  gDestruct.clear();
  blasts.clear();
  moments = Moments();
  replay = Replay();
  game.mode = Game::PLAY;
  game.in = {};

  // Target intersection & facade in Midtown (open avenue approach from south -> north).
  const vec3 target{60.f, 1.f, 0.f};
  W.stream(target, {0, 0, 0}, true);

  // Spawn a fuel tanker + 2 sedans at the target intersection.
  int tgtIds[3] = {-1, -1, -1};
  tgtIds[0] = cars.spawn(VK_FUELTRUCK, target + vec3{0, 0, 0}, 0, VM_SIM);
  tgtIds[1] = cars.spawn(VK_SEDAN, target + vec3{6.f, 0, -3.f}, .3f, VM_SIM);
  tgtIds[2] = cars.spawn(VK_CAB, target + vec3{-6.f, 0, 4.f}, -.2f, VM_SIM);

  // Spawn a Viper F-16A diving gently toward the target from 180m south, 48m up.
  const vec3 startP = target + vec3{0, 48.f, 185.f};
  W.stream(startP, {0, 0, -80}, true);
  int jetId = cars.spawn(VK_VIPER, startP, -PI * .5f, VM_SIM);
  if (jetId < 0) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "REPLAY FAIL: could not spawn Viper");
    return 1;
  }
  Vehicle &jet = cars.v[jetId];
  jet.driver = DR_PLAYER;
  jet.engine = true;
  jet.airborne = true;
  jet.pitch = -.20f;
  jet.q = qmul(qaxis({0, 1, 0}, PI * .5f), qaxis({0, 0, 1}, jet.pitch));
  jet.v = jet.fwd() * 82.f;

  hero.mode = PM_CAR;
  hero.veh = jetId;
  hero.p = jet.p;
  hero.v = jet.v;
  hero.yaw = jet.yaw();
  hero.dead = hero.busted = false;

  // Record 1.0s approach, then fire a 3-rocket salvo, then fly past for 2.8s.
  for (int tick = 0; tick < 460; ++tick) {
    if (jet.on && !jet.wrecked) {
      jet.in = VehCtl();
      jet.in.thr = .85f;
      // Hold gentle dive during firing window, then pull up cleanly after firing.
      jet.in.lean = tick < 175 ? -.06f : .42f;
      jet.in.jump = (tick >= 105 && tick <= 170);
    }
    game.tick(true);
  }

  // 1. Verify aircraft sizing in bodyAt() (must be aircraft-scale > 4.0, not 1.2 bicycle scale).
  const long midTick = std::max(recd.oldest() + 10, recd.count - 300);
  const Body jb = bodyAt(Star(), midTick);
  if (jb.k < 4.0f) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "REPLAY FAIL: Viper bodyAt().k=%.2f (expected > 4.0)", jb.k);
    ++failures;
  }

  // 2. Verify no bogus BT_LEAP was emitted while flying the Viper, and that airstrike beats clustered cleanly.
  auto recentClips = moments.recent();
  bool sawAirBoom = false, sawBogusLeap = false;
  for (const auto &m : recentClips) {
    for (const auto &bt : m.beat) {
      if (bt.kind == BT_LEAP) sawBogusLeap = true;
      if ((bt.kind == BT_BOOM || bt.kind == BT_COLLAPSE) && bt.fromAir) sawAirBoom = true;
    }
  }
  if (sawBogusLeap) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "REPLAY FAIL: bogus BT_LEAP recorded during Viper flight");
    ++failures;
  }
  if (!sawAirBoom) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "REPLAY FAIL: no fromAir BT_BOOM/BT_COLLAPSE beat recorded (clips=%zu)", recentClips.size());
    ++failures;
  }

  // 3. Start replay and verify multi-act edit, camera finiteness, hull clearance, and framing.
  game.startReplay();
  if (game.mode != Game::REPLAY || !replay.on || replay.shots.size() < 2) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "REPLAY FAIL: replay did not start cleanly (mode=%d shots=%zu)", (int)game.mode, replay.shots.size());
    ++failures;
  } else {
    bool hasJetShot = false, hasBlastShot = false;
    for (size_t si = 0; si < replay.shots.size(); ++si) {
      const Shot &s = replay.shots[si];
      const Motion &mo = replay.cast[s.who];
      if (mo.air) hasJetShot = true;
      if (mo.who.veh == -2) hasBlastShot = true;
      double mid = (s.a + s.b) * .5;
      vec3 e = replay.eyeAt(s, mid), a = replay.aimAt(s, mid);
      auto isFin = [](vec3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); };
      if (!isFin(e) || !isFin(a)) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "REPLAY FAIL: non-finite camera on shot %zu", si);
        ++failures;
      }
      if (mo.air && !Replay::bolted(s.type)) {
        float dist = len(e - mo.body.at(mid));
        if (dist < 5.0f) {
          __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "REPLAY FAIL: external jet shot %zu inside hull (dist=%.2f)", si, dist);
          ++failures;
        }
      }
    }
    if (!hasJetShot || !hasBlastShot) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "REPLAY FAIL: expected both jet and blast shots (jet=%d blast=%d shots=%zu)", (int)hasJetShot,
                          (int)hasBlastShot, replay.shots.size());
      ++failures;
    }

    // Render 3 representative replay frames (Act 1 jet, Act 2 impact, Act 3 aftermath) for visual inspection.
    std::string dir = "/tmp/gridlock-inspect/replay-jet";
    ensureDir("/tmp/gridlock-inspect");
    ensureDir(dir);
    const char *names[3] = {"act1_jet.ppm", "act2_impact.ppm", "act3_aftermath.ppm"};
    for (int k = 0; k < 3; ++k) {
      size_t si = std::min(replay.shots.size() - 1, (size_t)(k * (int)replay.shots.size() / 3));
      replay.cur = si;
      const Shot &s = replay.shots[si];
      replay.t = lerp((float)s.a, (float)s.b, k == 1 ? .22f : .5f);
      replay.shotT = .35f;
      replay.total = 1.0f;
      recd.sample(replay.t, replay.snap);
      game.shown = replay.snap;
      gTime = game.shown.t;
      gEnv.hour = 15.5f;
      View v = replay.view();
      W.stream(v.at, {0, 0, 0}, true);
      fx.step(game.shown, DT);
      game.draw(v, DT, 0, pw, ph, scale);
      writePpmScreenshot(dir + "/" + names[k], pw, ph);
    }

    // 4. Test rewatch same cut (R), cycling variants (Z), and manual slow-mo (SHIFT).
    const size_t shotsBefore = replay.shots.size();
    const ShotT firstTypeBefore = replay.shots[0].type;
    game.startReplay(0, true);
    if (replay.shots.size() != shotsBefore || replay.shots[0].type != firstTypeBefore) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "REPLAY FAIL: rewatch same cut altered shot layout");
      ++failures;
    }
    double t0 = replay.t;
    game.in.down[K_MANUAL] = false;
    game.advance(1.f / 60.f, true);
    double dNorm = replay.t - t0;
    game.startReplay(0, true);
    t0 = replay.t;
    game.in.down[K_MANUAL] = true;
    game.advance(1.f / 60.f, true);
    double dSlow = replay.t - t0;
    game.in.down[K_MANUAL] = false;
    if (!(dSlow > 0 && dNorm > dSlow * 2.0)) {
      __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "REPLAY FAIL: manual slow-mo did not slow playback (norm=%.3f slow=%.3f)", dNorm, dSlow);
      ++failures;
    }
    // Cycle 2 more director styles to confirm all 3 variants build cleanly.
    for (int v = 0; v < 2; ++v) {
      game.startReplay(0, false);
      if (!replay.on || replay.shots.empty()) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "REPLAY FAIL: variant %d failed to build", v + 1);
        ++failures;
      }
    }
  }

  // Rewind and interpolate recorded translations and rotations after a contact.
  Fracture::Piece piece;
  piece.p = {0, 20, 0};
  piece.sample(100);
  piece.p = {1, 12, 0};
  piece.q = qaxis({1, 0, 0}, 1);
  piece.sample(101);
  piece.p = {2, 13, 0};
  piece.sample(102);
  if (piece.at(99).p.y != 20 || piece.at(101.5f).p.y != 12.5f || piece.at(103).p.y != 13 || fabsf(piece.at(100.5f).q.x - sinf(.25f)) > .001f) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "REPLAY FAIL: recorded fracture motion");
    ++failures;
  }
  gDestruct.addBlastZone({10, 5, 10}, 5.f, 1.f, 0.f, 1.f);
  float blastT = gTime;
  gDestruct.syncRenderer(true, blastT - 2.f);
  int beforeCount = R.nBlasts;
  gDestruct.syncRenderer(true, blastT + .5f);
  int afterCount = R.nBlasts;
  if (afterCount <= beforeCount) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "REPLAY FAIL: blast scar timestamp filter failed (before=%d after=%d)", beforeCount, afterCount);
    ++failures;
  }

  game.endReplay();
  for (int id : tgtIds)
    if (id >= 0) cars.remove(id);
  cars.remove(jetId);
  __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "Replay audit: %d failures (title='%s' shots=%zu)", failures, replay.rec.title.c_str(), replay.shots.size());
  return failures;
}
