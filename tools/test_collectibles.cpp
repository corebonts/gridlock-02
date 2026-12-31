// ./tools/run_game_test.sh tools/test_collectibles.cpp --dev
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

static std::string regionOf(vec3 p) {
  if (p.y < -6.f && p.x > -1300.f && p.x < -250.f && p.z > 840.f && p.z < 1070.f)
    return "Palisade Tunnel / Caisson";
  if (CasinoCity::contains(p)) return "Casino City, NJ";
  if (len(flat(p - vec3{312.f, 0.f, 2096.f})) < 110.f) return "Liberty Island";
  if (p.x < -2150.f && p.z > -620.f && p.z < 80.f) return "Palisade Airfield (NJ)";
  if (p.x < -1840.f && p.z >= -1410.f) return "NJ Industrial / Airpark";
  if (p.x >= -1840.f && p.x <= -1440.f && p.z >= 420.f) return "NJ Quarry";
  if (p.x <= -1120.f && p.x >= -1360.f && p.y < 18.f) return "NJ Waterfront / Boardwalk / Yards";
  if (p.x < -1120.f) return "NJ Palisade Heights";
  if (p.x < -460.f && p.x > -1380.f && fabsf(p.z - BR_Z) < 60.f && p.y > 10.f)
    return "57th St Bridge";
  if (p.x < -460.f) {
    if (len(flat(p - vec3{-736.f, 0.f, 365.f})) < 180.f) return "Hudson Airfield Pier";
    if (p.x < -470.f && p.z > -190.f && p.z < 120.f && p.y > 10.f) return "USS Vigilance Carrier";
    return "Hudson Piers";
  }
  if (p.z < -1380.f) return "North Headland (66th-78th)";
  if (p.z > 1040.f) return "South Manhattan / Village / Battery";
  if (p.x >= 270.f && p.x <= 785.f && p.z <= -920.f && p.z >= -1425.f) return "Central Park";
  if (p.z < -912.f && p.x < 270.f) return "Upper West Side";
  if (p.z < -912.f && p.x > 785.f) return "Upper East Side";
  if (p.x < 264.f) return "Hell's Kitchen / West Midtown";
  if (p.x < 1144.f) return "Midtown Core (8th-Park)";
  return "East Midtown / East River";
}

static float minParkedCarDist(vec3 p) {
  float best = 999.f;
  for (const auto &sp : traffic.spot) {
    if (sp.kind < 0) continue;
    if (fabsf(sp.p.y - p.y) > 2.5f) continue;
    float d = len(flat(sp.p - p));
    if (d < best) best = d;
  }
  return best;
}

static float minRoadLaneDist(vec3 p) {
  float ls = 0.f;
  int l = gMap.nearest(p, &ls, {0, 0, 0}, false, 15.f);
  if (l < 0) return 999.f;
  vec3 lp = gMap.at(l, ls);
  if (fabsf(lp.y - p.y) > 3.f) return 999.f;
  return len(flat(lp - p));
}

struct Placed {
  std::string cat;
  int idx;
  std::string name;
  vec3 p;
  std::string region;
};

static void testSaveCompat() {
  printf("=== 1. SAVE COMPATIBILITY & MIGRATION TESTS ===\n");
  assert(TAPE_N == 64);
  assert(SECRET_TAPE_N == 20);
  assert(SMASH_BOARD_N == 50);
  assert(SPEED_TRAP_N == 12);

  // Legacy v1 save (old 25 boards, 5 secret tapes, 8 speed traps, legacy secret_tape=1, no seen_* keys)
  const std::string legacyText =
      "GRIDLOCK 02 SAVE 1\n"
      "jobs 0 1 2\n"
      "cash 12345\n"
      "seconds 3600\n"
      "tapes 0 5 12 63\n"
      "secret_tape 1\n"
      "secret_tapes 0 4\n"
      "speed_stars 3 2 1 0 3 2 1 0\n"
      "speed_best 125 102 80 0 112 91 77 0\n"
      "boards 0 1 2 24\n"
      "end\n";
  SaveData d;
  assert(Saves::parse(legacyText, d));
  assert(d.lostTapes.secretTape);
  assert((d.lostTapes.secretTapes & 1ull) && (d.lostTapes.secretTapes & (1ull << 4)));
  assert((d.lostTapes.tapes & 1ull) && (d.lostTapes.tapes & (1ull << 63)));
  assert((d.freeroam.boardsMask & 1ull) && (d.freeroam.boardsMask & (1ull << 24)));
  // mend() must mark already-collected items as discovered
  assert((d.lostTapes.seenTapes & d.lostTapes.tapes) == d.lostTapes.tapes);
  assert((d.lostTapes.seenSecretTapes & d.lostTapes.secretTapes) == d.lostTapes.secretTapes);
  assert((d.freeroam.seenBoards & d.freeroam.boardsMask) == d.freeroam.boardsMask);
  // trailing speed traps 8..11 default safely to 0
  static const int expStars[8] = {3, 2, 1, 0, 3, 2, 1, 0};
  for (int i = 0; i < 8; ++i) assert(d.freeroam.speedStars[i] == expStars[i]);
  for (int i = 8; i < SPEED_TRAP_N; ++i) {
    assert(d.freeroam.speedStars[i] == 0);
    assert(d.freeroam.speedBest[i] == 0.f);
  }

  // Round-trip new expanded ranges + seen_* masks
  d.lostTapes.secretTapes |= (1ull << 19);
  d.lostTapes.seenSecretTapes |= (1ull << 7) | (1ull << 19);
  d.freeroam.boardsMask |= (1ull << 49);
  d.freeroam.seenBoards |= (1ull << 30) | (1ull << 49);
  d.lostTapes.seenTapes |= (1ull << 40);
  d.freeroam.speedStars[11] = 3;
  d.freeroam.speedBest[11] = 142.5f;
  SaveData d2;
  assert(Saves::parse(Saves::text(d), d2));
  assert(d2.lostTapes.secretTapes == d.lostTapes.secretTapes);
  assert(d2.lostTapes.seenSecretTapes == (d.lostTapes.seenSecretTapes | d.lostTapes.secretTapes));
  assert(d2.freeroam.boardsMask == d.freeroam.boardsMask);
  assert(d2.freeroam.seenBoards == (d.freeroam.seenBoards | d.freeroam.boardsMask));
  assert(d2.lostTapes.seenTapes == (d.lostTapes.seenTapes | d.lostTapes.tapes));
  assert(d2.freeroam.speedStars[11] == 3 && fabsf(d2.freeroam.speedBest[11] - 142.5f) < 0.01f);

  // Fast travel discount math: $500 at 0, $250 at 25, FREE at 50
  Features::apply(SaveData());
  assert(freeroam.fastTravelCost() == 500);
  freeroam.boardsSmashed = 25;
  assert(freeroam.fastTravelCost() == 250);
  freeroam.boardsSmashed = SMASH_BOARD_N;
  assert(freeroam.fastTravelCost() == 0);
  Features::apply(SaveData());
  printf("  Save compat & fast travel discount: PASS\n");
}

static void testProximityDiscovery() {
  printf("=== 2. PROXIMITY MAP DISCOVERY & LAYER ISOLATION TESTS ===\n");
  // Reset state
  Features::apply(SaveData());
  hero.dead = hero.busted = false;
  hero.mode = PM_FOOT;
  hero.veh = -1;

  auto countBlips = [&](int icon) {
    int c = 0;
    for (const auto &b : gDash.blips)
      if (b.icon == icon) c++;
    return c;
  };

  // Far away over open water -> zero discovered tapes, secret tapes, or smash boards
  hero.p = {-900.f, 0.f, 200.f};
  gDash.blips.clear();
  places.step(DT);
  Features::step(DT, true);
  assert(lostTapes.seenTapes == 0 && lostTapes.seenSecretTapes == 0 && freeroam.seenBoards == 0);
  assert(countBlips(BI_TAPE) == 0 && countBlips(BI_SECRET_TAPE) == 0 && countBlips(BI_BOARD) == 0);

  // Move right above the underwater Palisade Tunnel secret tape (surface y = 0 vs tunnel y = -15.7)
  // Must NOT discover the tunnel secret tape or tunnel smash board from the river surface!
  hero.p = {SECRET_TAPE_POS.x, 0.f, SECRET_TAPE_POS.z};
  gDash.blips.clear();
  places.step(DT);
  Features::step(DT, true);
  assert((lostTapes.seenSecretTapes & 1ull) == 0);
  assert((freeroam.seenBoards & (1ull << 38)) == 0);

  // Enter the tunnel near SECRET_TAPE_POS (within 30m, same layer) -> MUST discover bit 0!
  hero.p = {SECRET_TAPE_POS.x, SECRET_TAPE_POS.y, SECRET_TAPE_POS.z + 25.f};
  W.stream(hero.p, {}, true);
  gDash.blips.clear();
  places.step(DT);
  Features::step(DT, true);
  assert((lostTapes.seenSecretTapes & 1ull) != 0);
  assert(countBlips(BI_SECRET_TAPE) >= 1);

  // Move within 50m of Tape[0] (-17, 0.2, 25) -> MUST discover Tape[0]
  hero.p = {-25.f, 0.5f, 55.f};
  W.stream(hero.p, {}, true);
  gDash.blips.clear();
  places.step(DT);
  Features::step(DT, true);
  assert((lostTapes.seenTapes & 1ull) != 0);
  assert(countBlips(BI_TAPE) >= 1);

  // Move within 50m of Board[0] (-215.7, 0.14, -24.5) -> MUST discover Board[0]
  hero.p = {-215.7f, 0.5f, 15.f};
  W.stream(hero.p, {}, true);
  gDash.blips.clear();
  places.step(DT);
  Features::step(DT, true);
  assert((freeroam.seenBoards & 1ull) != 0);
  assert(countBlips(BI_BOARD) >= 1);

  // Move far away again -> discovered blips MUST persist on the map!
  hero.p = {-900.f, 0.f, 200.f};
  gDash.blips.clear();
  places.step(DT);
  Features::step(DT, true);
  assert(countBlips(BI_TAPE) >= 1 && countBlips(BI_SECRET_TAPE) >= 1 && countBlips(BI_BOARD) >= 1);
  printf("  Proximity discovery & tunnel vertical isolation: PASS\n");
}

int main() {
  setbuf(stdout, nullptr);
  gStory = false;
  gLinuxNoAudio = true;
  linux_host::initLinuxFonts("");
  linux_host::HeadlessEgl egl;
  assert(egl.init(640, 360));
  gGlesCaps.init();
  game.init();
  game.warm(0, 640, 360, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;

  testSaveCompat();
  testProximityDiscovery();

  printf("=== 3. FULL WORLD GEOMETRY, PARKED-CAR & ANTI-OVERLAP AUDIT ===\n");
  std::vector<Placed> all;
  int errors = 0;

  // Smash Boards (50)
  for (int i = 0; i < SMASH_BOARD_N; ++i) {
    const SmashBoard &sb = SMASH_BOARDS[i];
    W.stream(sb.p, {}, true);
    auto gh = W.ground(sb.p.x, sb.p.z, sb.p.y + 2.5f);
    vec3 res{sb.p.x, gh.y, sb.p.z};
    vec3 n, cp = res + vec3{0, 0.25f, 0};
    bool wall = W.collide(cp, 1.35f, 0.2f, 1.8f, n);
    float cd = minParkedCarDist(res);
    float rd = minRoadLaneDist(res);
    bool wet = (gh.surf == SF_WATER) || (res.y < WATER_Y + 0.35f && !(res.y < -6.f && res.z > 840.f && res.z < 1070.f));
    bool yMismatch = fabsf(res.y - sb.p.y) > 1.5f;
    bool roadBlock = rd < 3.5f;
    if (wall || cd < 3.8f || wet || yMismatch || roadBlock || !std::isfinite(res.y)) {
      printf("  FAIL BOARD[%2d] %-24s pos=(%7.1f,%5.1f,%7.1f) rawY=%5.1f wall=%d carD=%4.1f roadD=%4.1f wet=%d yMis=%d\n",
             i, sb.area, res.x, res.y, res.z, sb.p.y, wall, cd, rd, wet, yMismatch);
      errors++;
    }
    all.push_back({"BOARD", i, sb.area, res, regionOf(res)});
  }

  // Secret Tapes (20)
  for (int i = 0; i < SECRET_TAPE_N; ++i) {
    const SecretTape &st = SECRET_TAPES[i];
    W.stream(st.p, {}, true);
    auto gh = W.ground(st.p.x, st.p.z, st.p.y + 0.02f);
    vec3 res = st.snap ? vec3{st.p.x, gh.y, st.p.z} : st.p;
    vec3 n, cp = res + vec3{0, 0.25f, 0};
    bool wall = W.collide(cp, 0.45f, 0.2f, 1.8f, n);
    float cd = minParkedCarDist(res);
    bool wet = st.snap && ((gh.surf == SF_WATER) || (res.y < WATER_Y + 0.35f && !(res.y < -6.f && res.z > 840.f && res.z < 1070.f)));
    bool yMismatch = st.snap && fabsf(res.y - st.p.y) > 1.8f;
    if (wall || cd < 3.8f || wet || yMismatch || !std::isfinite(res.y)) {
      printf("  FAIL SECRET[%2d] pos=(%7.1f,%5.1f,%7.1f) rawY=%5.1f wall=%d carD=%4.1f wet=%d yMis=%d | %s\n",
             i, res.x, res.y, res.z, st.p.y, wall, cd, wet, yMismatch, st.sub);
      errors++;
    }
    all.push_back({"SECRET", i, st.sub, res, regionOf(res)});
  }

  // Regular Tapes (64)
  for (int i = 0; i < TAPE_N; ++i) {
    vec3 raw = TAPES[i];
    W.stream(raw, {}, true);
    auto gh = W.ground(raw.x, raw.z, raw.y + 0.02f);
    vec3 res{raw.x, gh.y, raw.z};
    vec3 n, cp = res + vec3{0, 0.25f, 0};
    bool wall = W.collide(cp, 0.45f, 0.2f, 1.8f, n);
    float cd = minParkedCarDist(res);
    bool wet = (gh.surf == SF_WATER) || (res.y < WATER_Y + 0.35f && !(res.y < -6.f && res.z > 840.f && res.z < 1070.f));
    bool yMismatch = fabsf(res.y - raw.y) > 1.8f;
    if (wall || cd < 3.8f || wet || yMismatch || !std::isfinite(res.y)) {
      printf("  FAIL TAPE[%2d] pos=(%7.1f,%5.1f,%7.1f) rawY=%5.1f wall=%d carD=%4.1f wet=%d yMis=%d\n",
             i, res.x, res.y, res.z, raw.y, wall, cd, wet, yMismatch);
      errors++;
    }
    all.push_back({"TAPE", i, fmt("TAPE_%02d", i), res, regionOf(res)});
  }

  // Speed Traps (12)
  for (int i = 0; i < SPEED_TRAP_N; ++i) {
    const SpeedTrap &st = SPEED_TRAPS[i];
    W.stream(st.p, {}, true);
    float gy = FreeroamStunts::trapGroundY(i);
    if (!std::isfinite(gy) || (!st.isTunnel && gy < WATER_Y + 0.5f)) {
      printf("  FAIL SPEED[%2d] %-20s gy=%.2f\n", i, st.name, gy);
      errors++;
    }
  }

  // Pairwise separation checks
  for (size_t i = 0; i < all.size(); ++i) {
    for (size_t j = i + 1; j < all.size(); ++j) {
      float d = len(all[i].p - all[j].p);
      bool boardPair = (all[i].cat == "BOARD" || all[j].cat == "BOARD");
      float minSep = (all[i].cat == "BOARD" && all[j].cat == "BOARD") ? 25.f : boardPair ? 20.f : 15.f;
      if (d < minSep) {
        printf("  FAIL OVERLAP d=%5.2fm (<%.0fm): %s[%d] (%s) <--> %s[%d] (%s)\n",
               d, minSep, all[i].cat.c_str(), all[i].idx, all[i].name.c_str(),
               all[j].cat.c_str(), all[j].idx, all[j].name.c_str());
        errors++;
      }
    }
  }

  // Regional coverage check
  printf("\n=== 4. REGIONAL COVERAGE MATRIX ===\n");
  std::vector<std::string> regions = {
      "Hell's Kitchen / West Midtown",
      "Midtown Core (8th-Park)",
      "East Midtown / East River",
      "Upper West Side",
      "Central Park",
      "Upper East Side",
      "North Headland (66th-78th)",
      "South Manhattan / Village / Battery",
      "Liberty Island",
      "Hudson Piers",
      "USS Vigilance Carrier",
      "Hudson Airfield Pier",
      "57th St Bridge",
      "Palisade Tunnel / Caisson",
      "NJ Waterfront / Boardwalk / Yards",
      "NJ Palisade Heights",
      "NJ Quarry",
      "NJ Industrial / Airpark",
      "Palisade Airfield (NJ)",
      "Casino City, NJ",
  };
  printf("%-36s | TAPE | SECR | BRD  | TOTAL\n", "REGION");
  printf("-------------------------------------+------+------+------+------\n");
  for (const auto &reg : regions) {
    int cT = 0, cS = 0, cB = 0;
    for (const auto &it : all) {
      if (it.region != reg) continue;
      if (it.cat == "TAPE") cT++;
      else if (it.cat == "SECRET") cS++;
      else if (it.cat == "BOARD") cB++;
    }
    int tot = cT + cS + cB;
    printf("%-36s | %4d | %4d | %4d | %4d\n", reg.c_str(), cT, cS, cB, tot);
    if (tot == 0) {
      printf("  FAIL EMPTY REGION: %s\n", reg.c_str());
      errors++;
    }
  }

  printf("\nTOTAL ERRORS: %d\n", errors);
  assert(errors == 0);
  printf("ALL COLLECTIBLE GEOMETRY, ANTI-OVERLAP, COVERAGE, DISCOVERY & SAVE TESTS PASSED!\n");

  W.shut();
  egl.shutdown();
  return 0;
}
