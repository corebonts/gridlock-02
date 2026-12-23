static int auditAirfields(int pw, int ph, float scale) {
  int failures = 0;
  for (int i = 0; i < 2; ++i) {
    Kit near, far;
    near.airfield(i, true);
    far.airfield(i, false);
    auto p = AIRFIELD[i];
    W.stream(p, {}, true);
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
    for (int id : parked) cars.remove(id);
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "AIRFIELD %d near=%zu far=%zu lights=%zu cumulative failures=%d", i, near.mesh.i.size() / 3,
                        far.mesh.i.size() / 3, near.lights.size(), failures);
  }
  return failures;
}
