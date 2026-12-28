// ./tools/run_game_test.sh tools/test_jumps.cpp --dev
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>
#include <cmath>
#include <cstring>

static void clearCars() {
  for (auto &c : cars.v)
    if (c.on) cars.remove(c.id);
}

static int ticks(float sec) { return (int)ceilf(sec / DT); }

static void tickJump(Vehicle &c, PMode mode, vec3 p, vec3 v, bool up, int wheels = 4) {
  gTime += DT;
  recd.count++;
  c.p = p;
  c.v = v;
  for (int w = 0; w < 4; ++w) c.contact[w] = (!up && w < wheels);
  hero.mode = mode;
  hero.veh = c.id;
  hero.p = p;
  hero.v = v;
  hero.dead = hero.busted = false;
  if (mode == PM_BIKE) {
    Bike &bk = gBikes[c.id];
    bk.gen = c.gen;
    bk.mode = up ? BM_AIR : BM_ROLL;
  }
  places.flying(DT);
}

static void setupSyntheticCar(int kind, int jumpIdx, int &vehId) {
  clearCars();
  const Jump &j = JUMPS[jumpIdx];
  vec3 dir = yawDir(j.yaw);
  vec3 start = j.p - dir * 10.f;
  vehId = cars.spawn(kind, start, j.yaw, VM_SIM);
  assert(vehId >= 0);
  Vehicle &c = cars.v[vehId];
  c.driver = DR_PLAYER;
  c.wrecked = false;
  c.q = qaxis({0, 1, 0}, -j.yaw);
  places.resetJump();
  for (int i = 0; i < JUMP_N; ++i) places.jump[i] = false;
  places.jumps = 0;
  gDash.big.clear();
  hero.cash = 1000;
}

static void runUnitTests() {
  printf("=== UNIT & REGRESSION TESTS ===\n");
  assert(JUMP_N == 25);

  // T1: Approach hint (right direction, wrong direction, barge, wet, ordinary driving, live flight)
  {
    int id = -1;
    setupSyntheticCar(VK_CAB, 22, id);  // HEAVY LIFT
    Vehicle &c = cars.v[id];
    const Jump &j = JUMPS[22];
    vec3 dir = yawDir(j.yaw);
    tickJump(c, PM_CAR, j.p - dir * 20.f, dir * 15.f, false, 4);
    tickJump(c, PM_CAR, j.p - dir * 19.f, dir * 15.f, false, 4);
    std::string h = places.jumpHint();
    assert(places.approach == 22);
    assert(h.find("HEAVY LIFT") != std::string::npos && h.find("FT") != std::string::npos);
    // Wrong direction -> no hint
    tickJump(c, PM_CAR, j.p - dir * 18.f, -dir * 15.f, false, 4);
    assert(places.approach == -1 && places.jumpHint().empty());
    // Ordinary slow driving -> no hint
    tickJump(c, PM_CAR, j.p - dir * 17.f, dir * 2.f, false, 4);
    assert(places.approach == -1 && places.jumpHint().empty());

    // DRIVING RANGE shows ONTO BARGE
    setupSyntheticCar(VK_CAB, 24, id);
    Vehicle &c2 = cars.v[id];
    const Jump &j2 = JUMPS[24];
    vec3 d2 = yawDir(j2.yaw);
    tickJump(c2, PM_CAR, j2.p - d2 * 16.f, d2 * 15.f, false, 4);
    tickJump(c2, PM_CAR, j2.p - d2 * 15.f, d2 * 15.f, false, 4);
    assert(places.jumpHint().find("ONTO BARGE") != std::string::npos);

    // CATAPULT (wet) shows OR SPLASH on vehicle, NOT on skateboard
    setupSyntheticCar(VK_CAB, 6, id);
    Vehicle &c3 = cars.v[id];
    const Jump &j3 = JUMPS[6];
    vec3 d3 = yawDir(j3.yaw);
    tickJump(c3, PM_CAR, j3.p - d3 * 16.f, d3 * 15.f, false, 4);
    tickJump(c3, PM_CAR, j3.p - d3 * 15.f, d3 * 15.f, false, 4);
    assert(places.jumpHint().find("OR SPLASH") != std::string::npos);
    places.flyVeh = -1;
    assert(places.jumpHint().find("OR SPLASH") == std::string::npos);
    printf("  T1 approach & live hints: PASS\n");
  }

  // T2: Late takeoff (0.25s armed grace window past j.r) + live flight readout
  {
    int id = -1;
    setupSyntheticCar(VK_CAB, 22, id);
    Vehicle &c = cars.v[id];
    const Jump &j = JUMPS[22];
    vec3 dir = yawDir(j.yaw);
    // Drive through j.p while grounded -> arms jump
    tickJump(c, PM_CAR, j.p - dir * 1.f, dir * 20.f, false, 4);
    tickJump(c, PM_CAR, j.p + dir * 1.f, dir * 20.f, false, 4);
    assert(places.armed == 22);
    // Continue grounded past j.r (6m) for 0.12s (within 0.25s grace)
    int graceN = ticks(.12f);
    for (int t = 0; t < graceN; ++t) tickJump(c, PM_CAR, j.p + dir * (2.f + 5.f * t / graceN), dir * 20.f, false, 4);
    assert(len(flat(c.p - j.p)) > j.r);
    assert(places.armed == 22);
    // Now become airborne -> should still launch!
    vec3 launchP = c.p;
    int airN = ticks(.35f);
    for (int t = 1; t <= airN; ++t)
      tickJump(c, PM_CAR, launchP + dir * (20.f * t / airN) + vec3{0, 2.f, 0}, dir * 20.f, true, 0);
    assert(places.fly == 22);
    assert(places.jumpHint().find(" / ") != std::string::npos);
    // Land cleanly for 0.28s
    vec3 landP = c.p - vec3{0, 2.f, 0};
    for (int t = 0; t < ticks(.28f); ++t) tickJump(c, PM_CAR, landP + dir * (t * .1f), dir * 12.f, false, 4);
    assert(places.jump[22] && places.jumps == 1);
    printf("  T2 late takeoff grace window: PASS\n");
  }

  // T3: Ramp suspension chatter (<0.08s) preserves armed window
  {
    int id = -1;
    setupSyntheticCar(VK_CAB, 22, id);
    Vehicle &c = cars.v[id];
    const Jump &j = JUMPS[22];
    vec3 dir = yawDir(j.yaw);
    tickJump(c, PM_CAR, j.p, dir * 20.f, false, 4);
    tickJump(c, PM_CAR, j.p + dir * 2.f, dir * 20.f, false, 4);
    assert(places.armed == 22);
    // Move just past j.r, chatter airborne for 2 ticks (<0.08s), touch down 1 tick, then real launch
    tickJump(c, PM_CAR, j.p + dir * 7.0f, dir * 20.f, true, 0);
    tickJump(c, PM_CAR, j.p + dir * 7.3f, dir * 20.f, true, 0);
    assert(places.fly == 22);
    tickJump(c, PM_CAR, j.p + dir * 7.6f, dir * 20.f, false, 4);
    assert(places.fly == -1 && places.armed == 22);  // armed preserved!
    // Real launch 1 tick later
    vec3 lp = j.p + dir * 7.6f;
    int airN = ticks(.35f);
    for (int t = 1; t <= airN; ++t) tickJump(c, PM_CAR, lp + dir * (20.f * t / airN) + vec3{0, 2.f, 0}, dir * 20.f, true, 0);
    assert(places.fly == 22);
    vec3 landP = c.p - vec3{0, 2.f, 0};
    for (int t = 0; t < ticks(.28f); ++t) tickJump(c, PM_CAR, landP + dir * (t * .1f), dir * 12.f, false, 4);
    assert(places.jump[22]);
    printf("  T3 ramp chatter preserves armed window: PASS\n");
  }

  // T4: Suspension bounce on landing + ground-roll exclusion
  {
    int id = -1;
    setupSyntheticCar(VK_CAB, 22, id);  // required = 18*0.9 - 0.5 = 15.7m
    Vehicle &c = cars.v[id];
    const Jump &j = JUMPS[22];
    vec3 dir = yawDir(j.yaw);
    tickJump(c, PM_CAR, j.p, dir * 20.f, false, 4);
    // Fly 14.5m (short of 15.7m)
    int airN = ticks(.30f);
    for (int t = 1; t <= airN; ++t) tickJump(c, PM_CAR, j.p + dir * (14.5f * t / airN) + vec3{0, 2.f, 0}, dir * 20.f, true, 0);
    // Touch down and roll 6m on the ground (during settle) -> must NOT count grounded roll!
    int landN = ticks(.28f);
    for (int t = 0; t < landN; ++t) tickJump(c, PM_CAR, j.p + dir * (14.5f + 6.f * t / landN), dir * 18.f, false, 4);
    assert(!places.jump[22] && places.fly == -1);
    assert(!gDash.big.empty() && gDash.big.back().b.find("FT SHORT") != std::string::npos);

    // Now test bounce: fly 14.5m, touch down & roll 3m, bounce 2m in air (total air = 16.5m > 15.7m), then settle!
    setupSyntheticCar(VK_CAB, 22, id);
    Vehicle &cb = cars.v[id];
    tickJump(cb, PM_CAR, j.p, dir * 20.f, false, 4);
    for (int t = 1; t <= airN; ++t) tickJump(cb, PM_CAR, j.p + dir * (14.5f * t / airN) + vec3{0, 2.f, 0}, dir * 20.f, true, 0);
    // Touch down for 6 ticks (~0.05s), rolling 3m on ground
    for (int t = 0; t < 6; ++t) tickJump(cb, PM_CAR, j.p + dir * (14.5f + .6f * t), dir * 18.f, false, 4);
    // Bounce in air for 0.12s, flying 2.0m further
    int bN = ticks(.12f);
    for (int t = 1; t <= bN; ++t) tickJump(cb, PM_CAR, j.p + dir * (17.5f + 2.0f * t / bN) + vec3{0, .8f, 0}, dir * 18.f, true, 0);
    // Settle on all 4 wheels for 0.28s
    for (int t = 0; t < landN; ++t) tickJump(cb, PM_CAR, j.p + dir * (19.5f + t * .1f), dir * 12.f, false, 4);
    assert(places.jump[22]);
    // Verify rolled distance (3m) was excluded: flyD ~ 16.5m, NOT 19.5m
    assert(places.flyD > 16.0f && places.flyD < 17.5f);
    printf("  T4 landing bounce & roll exclusion: PASS (flyD=%.2fm)\n", places.flyD);
  }

  // T5: Mid-air lip graze at airT=0.10s does NOT cause false 1.5s settle timeout
  {
    int id = -1;
    setupSyntheticCar(VK_CAB, 0, id);  // 34TH ST GAP (40m)
    Vehicle &c = cars.v[id];
    const Jump &j = JUMPS[0];
    vec3 dir = yawDir(j.yaw);
    tickJump(c, PM_CAR, j.p, dir * 25.f, false, 4);
    // 0.11s airborne
    int initN = ticks(.11f);
    for (int t = 1; t <= initN; ++t) tickJump(c, PM_CAR, j.p + dir * (3.f * t / initN) + vec3{0, 2.f, 0}, dir * 25.f, true, 0);
    // 2 ticks lip graze (1 wheel contact)
    tickJump(c, PM_CAR, j.p + dir * 3.2f + vec3{0, 2.f, 0}, dir * 25.f, false, 1);
    tickJump(c, PM_CAR, j.p + dir * 3.4f + vec3{0, 2.f, 0}, dir * 25.f, false, 1);
    // Then 2.0 seconds of clean flight covering 42m
    int flyN = ticks(2.0f);
    for (int t = 1; t <= flyN; ++t)
      tickJump(c, PM_CAR, j.p + dir * (3.4f + 42.f * t / flyN) + vec3{0, 5.f, 0}, dir * 21.f, true, 0);
    assert(places.fly == 0);  // Must NOT have timed out mid-air!
    // Land cleanly for 0.28s
    for (int t = 0; t < ticks(.28f); ++t) tickJump(c, PM_CAR, j.p + dir * (45.4f + t * .1f), dir * 15.f, false, 4);
    assert(places.jump[0]);
    printf("  T5 mid-air lip graze no false timeout: PASS\n");
  }

  // T6: One-wheel bike landing + BMX charged hop with sticky contact flags
  {
    int id = -1;
    setupSyntheticCar(VK_SPORTBIKE, 23, id);  // SPECIAL DELIVERY (16m -> req 13.9m)
    Vehicle &c = cars.v[id];
    const Jump &j = JUMPS[23];
    vec3 dir = yawDir(j.yaw);
    tickJump(c, PM_BIKE, j.p, dir * 20.f, false, 2);
    int airN = ticks(.35f);
    for (int t = 1; t <= airN; ++t) tickJump(c, PM_BIKE, j.p + dir * (16.f * t / airN) + vec3{0, 2.f, 0}, dir * 20.f, true, 0);
    // Land on ONE wheel (wheelie touchdown) in BM_ROLL for 0.28s
    for (int t = 0; t < ticks(.28f); ++t) tickJump(c, PM_BIKE, j.p + dir * (16.f + t * .1f), dir * 15.f, false, 1);
    assert(places.jump[23]);

    // BMX charged hop where contact[0..1] remain true while BM_AIR
    setupSyntheticCar(VK_BMX, 23, id);
    Vehicle &bmx = cars.v[id];
    tickJump(bmx, PM_BIKE, j.p, dir * 13.f, false, 2);
    for (int t = 1; t <= airN; ++t) {
      gTime += DT;
      recd.count++;
      bmx.p = j.p + dir * (15.f * t / airN) + vec3{0, 2.f, 0};
      bmx.v = dir * 13.f;
      bmx.contact[0] = bmx.contact[1] = true;  // sticky wheel flags!
      hero.mode = PM_BIKE;
      hero.veh = bmx.id;
      hero.p = bmx.p;
      hero.v = bmx.v;
      gBikes[bmx.id].gen = bmx.gen;
      gBikes[bmx.id].mode = BM_AIR;
      places.flying(DT);
    }
    assert(places.fly == 23);
    for (int t = 0; t < ticks(.28f); ++t) tickJump(bmx, PM_BIKE, j.p + dir * (15.f + t * .1f), dir * 10.f, false, 2);
    assert(places.jump[23]);
    printf("  T6 one-wheel bike landing & BMX charged hop: PASS\n");
  }

  // T7: Marginal distance (exact required passes; slightly short fails with >=1 FT SHORT)
  {
    int id = -1;
    setupSyntheticCar(VK_CAB, 23, id);  // SPECIAL DELIVERY: d=16, required=13.9m
    Vehicle &c = cars.v[id];
    const Jump &j = JUMPS[23];
    vec3 dir = yawDir(j.yaw);
    tickJump(c, PM_CAR, j.p, dir * 18.f, false, 4);
    int airN = ticks(.30f);
    // Exact boundary (required + 1e-3 for float rounding)
    for (int t = 1; t <= airN; ++t)
      tickJump(c, PM_CAR, j.p + dir * ((j.required() + .001f) * t / airN) + vec3{0, 2.f, 0}, dir * 18.f, true, 0);
    for (int t = 0; t < ticks(.28f); ++t) tickJump(c, PM_CAR, j.p + dir * (j.required() + .001f + t * .05f), dir * 10.f, false, 4);
    assert(places.jump[23]);

    // Barely short (0.05m short -> "1 FT SHORT", never "0 FT SHORT")
    setupSyntheticCar(VK_CAB, 23, id);
    Vehicle &c2 = cars.v[id];
    tickJump(c2, PM_CAR, j.p, dir * 18.f, false, 4);
    for (int t = 1; t <= airN; ++t)
      tickJump(c2, PM_CAR, j.p + dir * ((j.required() - .05f) * t / airN) + vec3{0, 2.f, 0}, dir * 18.f, true, 0);
    for (int t = 0; t < ticks(.28f); ++t) tickJump(c2, PM_CAR, j.p + dir * (j.required() - .05f + t * .05f), dir * 10.f, false, 4);
    assert(!places.jump[23]);
    assert(!gDash.big.empty() && gDash.big.back().b == "1 FT SHORT");
    printf("  T7 marginal distance & short message: PASS\n");
  }

  // T8: Failure conditions (wrecked, ejected, overturned roof, vehicle switch, unstable settle)
  {
    const Jump &j = JUMPS[22];
    vec3 dir = yawDir(j.yaw);
    auto launchCar = [&](int &id) -> Vehicle & {
      setupSyntheticCar(VK_CAB, 22, id);
      Vehicle &c = cars.v[id];
      tickJump(c, PM_CAR, j.p, dir * 20.f, false, 4);
      int airN = ticks(.20f);
      for (int t = 1; t <= airN; ++t) tickJump(c, PM_CAR, j.p + dir * (8.f * t / airN) + vec3{0, 3.f, 0}, dir * 20.f, true, 0);
      assert(places.fly == 22);
      return c;
    };

    // 8a: Vehicle wrecked
    int id = -1;
    Vehicle &c1 = launchCar(id);
    c1.wrecked = true;
    tickJump(c1, PM_CAR, c1.p + dir, dir * 10.f, true, 0);
    assert(places.fly == -1 && !places.jump[22] && gDash.big.back().b == "VEHICLE WRECKED");

    // 8b: Ejection on dry land
    Vehicle &c2 = launchCar(id);
    gTime += DT;
    hero.mode = PM_FOOT;
    hero.veh = -1;
    hero.p = c2.p;
    places.flying(DT);
    assert(places.fly == -1 && !places.jump[22] && gDash.big.back().b == "RIDER DOWN");

    // 8c: Overturned on roof (wheels==0, up().y < 0, near ground)
    Vehicle &c3 = launchCar(id);
    float gy = W.ground(c3.p.x, c3.p.z, c3.p.y + 1.f).y;
    c3.q = qaxis({1, 0, 0}, PI);  // upside down
    tickJump(c3, PM_CAR, {c3.p.x, gy + c3.s().cy + c3.s().half.y, c3.p.z}, dir * 5.f, true, 0);
    assert(places.fly == -1 && !places.jump[22] && gDash.big.back().b == "LAND ON YOUR WHEELS");

    // 8d: Switching vehicles mid-jump
    Vehicle &c4 = launchCar(id);
    int id2 = cars.spawn(VK_CAB, c4.p + dir * 2.f, j.yaw, VM_SIM);
    assert(id2 >= 0 && id2 != id);
    cars.v[id2].driver = DR_PLAYER;
    tickJump(cars.v[id2], PM_CAR, c4.p + dir * 2.f, dir * 15.f, true, 0);
    assert(places.fly == -1 && !places.jump[22] && gDash.big.back().b == "STAY WITH YOUR RIDE");

    // 8e: Car stuck on 1 wheel for >1.5s -> settle timeout
    Vehicle &c5 = launchCar(id);
    for (int t = 0; t < ticks(1.7f); ++t) {
      if (places.fly < 0) break;
      tickJump(c5, PM_CAR, c5.p + dir * .05f, dir * 5.f, false, 1);
    }
    assert(places.fly == -1 && !places.jump[22] && gDash.big.back().b == "LAND ON YOUR WHEELS");
    printf("  T8 failure conditions (wreck/eject/flip/switch/settle): PASS\n");
  }

  // T9: Water landings (wet pass + wet auto-eject pass, dry water fail, barge water fail, barge pass)
  {
    // 9a: CATAPULT (wet) splash passes
    int id = -1;
    setupSyntheticCar(VK_CAB, 6, id);
    Vehicle &c = cars.v[id];
    const Jump &j = JUMPS[6];
    vec3 dir = yawDir(j.yaw);  // PI (-X into Hudson)
    tickJump(c, PM_CAR, j.p, dir * 20.f, false, 4);
    int airN = ticks(.40f);
    float wy = waterY(-740, j.p.z);
    for (int t = 1; t <= airN; ++t) {
      float u = (float)t / airN;
      vec3 pos{j.p.x - 42.f * u, lerp(j.p.y, wy + .3f, u), j.p.z};
      tickJump(c, PM_CAR, pos, dir * 20.f + vec3{0, -10.f, 0}, true, 0);
    }
    vec3 wp{-741, wy - .2f, j.p.z};
    tickJump(c, PM_CAR, wp, dir * 15.f + vec3{0, -10.f, 0}, true, 0);
    assert(places.jump[6] && places.fly == -1);

    // 9b: CATAPULT (wet) with player.inl auto-eject into water passes!
    setupSyntheticCar(VK_SPORTBIKE, 6, id);
    Vehicle &cb = cars.v[id];
    tickJump(cb, PM_BIKE, j.p, dir * 20.f, false, 2);
    for (int t = 1; t <= airN; ++t) {
      float u = (float)t / airN;
      vec3 pos{j.p.x - 42.f * u, lerp(j.p.y, wy + .3f, u), j.p.z};
      tickJump(cb, PM_BIKE, pos, dir * 20.f + vec3{0, -10.f, 0}, true, 0);
    }
    cb.p = wp;
    hero.mode = PM_FOOT;
    hero.veh = -1;
    hero.p = wp;
    gTime += DT;
    recd.count++;
    places.flying(DT);
    assert(places.jump[6] && places.fly == -1);

    // 9c: DRIVING RANGE (barge) landing in water misses barge -> "LAND ON THE BARGE"
    setupSyntheticCar(VK_CAB, 24, id);
    Vehicle &cd = cars.v[id];
    const Jump &jd = JUMPS[24];
    vec3 dd = yawDir(jd.yaw);
    tickJump(cd, PM_CAR, jd.p, dd * 18.f, false, 4);
    float wyD = waterY(-698, 781);
    int dN = ticks(.20f);
    for (int t = 1; t <= dN; ++t) {
      float u = (float)t / dN;
      vec3 pos{lerp(jd.p.x, -697.5f, u), lerp(jd.p.y, wyD + .2f, u), 781.f};
      tickJump(cd, PM_CAR, pos, dd * 12.f + vec3{0, -6.f, 0}, true, 0);
    }
    vec3 missW{-698, wyD - .2f, 781};  // between pier and barge
    tickJump(cd, PM_CAR, missW, dd * 10.f, true, 0);
    assert(!places.jump[24] && gDash.big.back().b == "LAND ON THE BARGE");

    // 9d: DRIVING RANGE (barge) landing on barge with >= required distance passes
    setupSyntheticCar(VK_CAB, 24, id);
    Vehicle &cd2 = cars.v[id];
    tickJump(cd2, PM_CAR, jd.p, dd * 20.f, false, 4);
    for (int t = 1; t <= airN; ++t) tickJump(cd2, PM_CAR, jd.p + dd * (20.f * t / airN) + vec3{0, 2.f, 0}, dd * 20.f, true, 0);
    for (int t = 0; t < ticks(.28f); ++t) tickJump(cd2, PM_CAR, jd.p + dd * (20.f + t * .1f), dd * 12.f, false, 4);
    assert(places.jump[24]);
    printf("  T9 water & barge landings: PASS\n");
  }

  // T10: Duplicate rewards prevented + 25/25 full collection bonus
  {
    int id = -1;
    setupSyntheticCar(VK_CAB, 22, id);
    Vehicle &c = cars.v[id];
    const Jump &j = JUMPS[22];
    vec3 dir = yawDir(j.yaw);
    auto doCleanJump = [&]() {
      tickJump(c, PM_CAR, j.p, dir * 20.f, false, 4);
      int airN = ticks(.35f);
      for (int t = 1; t <= airN; ++t) tickJump(c, PM_CAR, j.p + dir * (20.f * t / airN) + vec3{0, 2.f, 0}, dir * 20.f, true, 0);
      for (int t = 0; t < ticks(.28f); ++t) tickJump(c, PM_CAR, j.p + dir * (20.f + t * .1f), dir * 12.f, false, 4);
    };
    long cash0 = hero.cash;
    doCleanJump();
    assert(places.jump[22] && places.jumps == 1 && hero.cash == cash0 + 600);
    long cash1 = hero.cash;
    doCleanJump();  // Repeat same jump -> NO extra cash, NO double count!
    assert(places.jumps == 1 && hero.cash == cash1);
    printf("  T10 duplicate reward guard: PASS\n");
  }

  // T11: Save backwards compatibility (22-jump legacy save -> 25/25 bonus -> 25-jump round trip)
  {
    std::string oldSave =
        "GRIDLOCK 02 SAVE 1\n"
        "cash 5000\n"
        "seconds 1200\n"
        "jumps 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21\n"
        "end\n";
    SaveData d;
    assert(Saves::parse(oldSave, d));
    assert(d.jumps == ((1ull << 22) - 1ull));
    saves.apply(d);
    assert(places.jumps == 22);
    for (int i = 0; i < 22; ++i) assert(places.jump[i]);
    for (int i = 22; i < 25; ++i) assert(!places.jump[i]);

    // Complete 22, 23, 24 and verify 25/25 triggers $15,000 bonus
    long cashBefore25 = hero.cash;
    for (int idx : {22, 23, 24}) {
      clearCars();
      const Jump &j = JUMPS[idx];
      vec3 dir = yawDir(j.yaw);
      int vid = cars.spawn(VK_CAB, j.p - dir * 5.f, j.yaw, VM_SIM);
      Vehicle &c = cars.v[vid];
      c.driver = DR_PLAYER;
      places.resetJump();
      tickJump(c, PM_CAR, j.p, dir * 20.f, false, 4);
      int airN = ticks(.35f);
      for (int t = 1; t <= airN; ++t) tickJump(c, PM_CAR, j.p + dir * (22.f * t / airN) + vec3{0, 2.f, 0}, dir * 20.f, true, 0);
      for (int t = 0; t < ticks(.28f); ++t) tickJump(c, PM_CAR, j.p + dir * (22.f + t * .1f), dir * 12.f, false, 4);
      assert(places.jump[idx]);
    }
    assert(places.jumps == 25);
    // 23rd=$2800, 24th=$2900, 25th=$3000 + $15000 bonus = +$23,700
    assert(hero.cash == cashBefore25 + 2800 + 2900 + 3000 + 15000);

    // Round-trip all 25 jumps through SaveData -> text -> parse -> apply
    SaveData gathered = saves.take();
    assert(gathered.jumps == ((1ull << 25) - 1ull));
    std::string serialized = Saves::text(gathered);
    SaveData reloaded;
    assert(Saves::parse(serialized, reloaded));
    assert(reloaded.jumps == ((1ull << 25) - 1ull));
    saves.apply(reloaded);
    assert(places.jumps == 25);
    for (int i = 0; i < 25; ++i) assert(places.jump[i]);
    printf("  T11 save compatibility (22->25 + round-trip): PASS\n");
  }
  clearCars();
}

static bool ride(int i, int kind, float speed) {
  const Jump &j = JUMPS[i];
  vec3 dir = yawDir(j.yaw);
  vec3 start = j.p - dir * (i >= 22 ? 45.f : i == 17 || i == 18 ? 6.f : 17.f);
  start.y = W.ground(start.x, start.z, j.p.y + 1).y;
  hero.veh = cars.spawn(kind, start, j.yaw, VM_SIM);
  assert(hero.veh >= 0);
  Vehicle &c = cars.v[hero.veh];
  c.driver = DR_PLAYER;
  hero.mode = isBikeKind(kind) ? PM_BIKE : PM_CAR;
  c.v = dir * speed;
  for (float &w : c.wv) w = speed / c.s().wheelR;
  places.resetJump();
  places.jump[i] = false;
  places.jumps = 0;
  gDash.big.clear();
  float takeoff = -100, peak = 0;
  for (int tick = 0; tick < 840; ++tick) {
    gTime += DT;
    recd.count++;
    c.in.thr = kind == VK_BMX ? 1 : 0;
    c.in.jump = kind == VK_BMX && dot(j.p - c.p, dir) < 9 && dot(j.p - c.p, dir) > .75f;
    cars.step(DT);
    hero.p = c.p;
    hero.v = c.v;
    places.flying(DT);
    if (places.fly == i) {
      takeoff = dot(places.from - j.p, dir);
      peak = std::max(peak, places.flyD);
    }
    if (c.driver != DR_PLAYER || places.jump[i] || (peak > 2 && places.fly < 0)) break;
  }
  printf("  [%2d] %-22s kind=%2d v=%4.1f launch=%5.1f fly=%5.1f end=%5.1f %s\n", i, j.name, kind, speed, takeoff, peak,
         dot(c.p - j.p, dir), places.jump[i] ? "PASS" : "FAIL");
  cars.remove(c.id);
  return places.jump[i];
}

int main() {
  setbuf(stdout, nullptr);
  gStory = false;
  gLinuxNoAudio = true;
  linux_host::initLinuxFonts("");
  linux_host::HeadlessEgl egl;
  assert(egl.init(1280, 720));
  gGlesCaps.init();
  game.init();
  game.warm(0, 1280, 720, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;
  clearCars();

  runUnitTests();

  printf("\n=== FULL 25-JUMP PHYSICS AUDIT ===\n");
  for (int i = 0; i < JUMP_N; ++i) {
    const Jump &j = JUMPS[i];
    W.stream(j.p, {}, true);
    if (i < 22) {
      bool ok = false;
      for (int kind : {VK_SPORTBIKE, VK_CAB, VK_BMX}) {
        for (float v : {13.f, 23.f, 30.f, 37.f}) {
          if (kind == VK_BMX && v > 13) break;
          if (ride(i, kind, v)) {
            ok = true;
            break;
          }
        }
        if (ok) break;
      }
      assert(ok && "Existing jump failed physics audit");
      continue;
    }
    // New jumps (22..24): verify CAB, SPORTBIKE, and BMX each have a passing run!
    for (int kind : {VK_CAB, VK_SPORTBIKE, VK_BMX}) {
      bool ok = false;
      for (float v : {13.f, 18.f, 22.f, 26.f}) {
        if (kind == VK_BMX && v > 13.f) break;
        if (ride(i, kind, v)) {
          ok = true;
          break;
        }
      }
      assert(ok && "New jump failed for required vehicle class");
    }
  }
  printf("\nALL STUNT REGRESSION, SAVE COMPAT, AND 25-JUMP PHYSICS TESTS PASSED!\n");
  W.shut();
  egl.shutdown();
  return 0;
}
