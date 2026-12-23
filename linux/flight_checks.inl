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
