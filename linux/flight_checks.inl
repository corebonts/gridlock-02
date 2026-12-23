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
  if (old != 255 || chart.travelDests().size() != 9) ++failures;
  for (int i = 0; i < 2; ++i) {
    Kit near, far;
    near.airfield(i, true);
    far.airfield(i, false);
    auto p = AIRFIELD[i];
    W.stream(p, {}, true);
    missions.beaten |= 1u << (8 + i);
    auto dests = chart.travelDests();
    vec3 landing = onLand(AIR_SPOT[i]);
    if (dests.size() != size_t(10 + i) || len(dests.back().landP - AIR_SPOT[i]) > .01f ||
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
  return failures;
}
