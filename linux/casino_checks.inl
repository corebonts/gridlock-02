// Exercise the live collision cells, including the former northern noise wall.
static int auditCasinoRoads() {
  namespace cc = CasinoCity;
  const auto &climb = casinoClimb();
  int errors = 0, samples = 0, roads = 0;
  auto fail = [&](const char *why, vec3 p) {
    if (++errors <= 16) __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "CASINO ROADS %s at (%.2f, %.2f, %.2f)", why, p.x, p.y, p.z);
  };
  if (climb.size() < 3) return 1;
  const vec3 base{RIVER_RD, NJ_LOW, -1330}, crest{cc::X[cc::NX], NJ_Y, cc::Z[1]};
  if (len(climb.front() - base) > .01f || len(climb.back() - crest) > .01f) fail("disconnected landing", base);
  for (float dir : {-1.f, 1.f}) {
    const vec3 ocean{RIVER_RD + dir * 1.9f, NJ_LOW, -1162};
    const vec3 strip{(cc::X[3] + cc::X[4]) * .5f, NJ_Y, cc::Z[1] - dir * 1.9f};
    auto path = dir > 0 ? gMap.route(ocean, strip, {0, 0, -1}) : gMap.route(strip, ocean, {1, 0, 0});
    bool onGrade = false;
    for (vec3 p : path)
      if (len(p - climb[climb.size() / 2]) < 8) onGrade = true;
    if (!onGrade) fail("route bypassed climb", dir > 0 ? ocean : strip);
  }

  // Sample both lane centres, the outer driving margins and the centreline.
  auto probe = [&](vec3 p, vec3 right, bool asphalt) {
    for (float offset : {-4.9f, -1.9f, 0.f, 1.9f, 4.9f}) {
      vec3 q = p + right * offset, n;
      const Ground g = W.ground(q.x, q.z, q.y + .5f);
      ++samples;
      if (!std::isfinite(g.y) || fabsf(g.y - q.y) > .045f || (asphalt && g.surf != SF_ASPHALT))
        fail("ride surface mismatch", q);
      else if (W.collide(q, 1.1f, .22f, 4.2f, n))
        fail("obstruction", p + right * offset);
    }
  };
  float maxGrade = 0, run = 0;
  vec3 focus{RIVER_RD, NJ_LOW, -1162};
  W.stream(focus, {}, true);
  for (float z = focus.z; z > base.z; z -= 2) probe({RIVER_RD, NJ_LOW, z}, {1, 0, 0}, false);
  for (size_t i = 1; i < climb.size(); ++i) {
    vec3 a = climb[i - 1], e = climb[i] - a;
    float d = len(flat(e));
    if (!std::isfinite(d) || d < .01f || e.z > .01f || e.x > .01f || e.y < -.001f || e.y > .12f * d) {
      fail("reversal or invalid grade", a);
      continue;
    }
    if (len(a - focus) > 85) W.stream(focus = a, {}, true);
    run += d;
    maxGrade = std::max(maxGrade, e.y / d);
    int count = (int)ceilf(d);
    for (int k = 0; k < count; ++k) probe(a + e * ((k + .5f) / count), {-e.z / d, 0, e.x / d}, true);
  }

  // Each straight edge must have a two-way road and clear streamed lanes.
  // Visit rows in alternating order so neighbouring blocks stay resident.
  auto edge = [&](vec3 a, vec3 b) {
    ++roads;
    auto match = [&](const Road &r) {
      if (r.kind != RK_JERSEY || r.fwd.empty() || r.back.empty() || r.p.size() != 2) return false;
      return (len(r.p.front() - a) < .01f && len(r.p.back() - b) < .01f) || (len(r.p.front() - b) < .01f && len(r.p.back() - a) < .01f);
    };
    if (std::none_of(gMap.road.begin(), gMap.road.end(), match)) fail("missing road", a);
    vec3 d = norm(b - a), right{-d.z, 0, d.x};
    int count = (int)ceilf(len(b - a) / 2);
    for (int k = 0; k <= count; ++k) probe(lerp(a, b, float(k) / count), right, true);
  };
  for (int j = 0; j <= cc::NZ; ++j)
    for (int k = 0; k <= cc::NX; ++k) {
      int i = j & 1 ? k : cc::NX - k;
      vec3 p{cc::X[i], NJ_Y, cc::Z[j]};
      W.stream({i < cc::NX ? (p.x + cc::X[i + 1]) * .5f : p.x, NJ_Y, j < cc::NZ ? (p.z + cc::Z[j + 1]) * .5f : p.z}, {}, true);
      if (i < cc::NX) edge(p, {cc::X[i + 1], NJ_Y, p.z});
      if (j < cc::NZ) edge(p, {p.x, NJ_Y, cc::Z[j + 1]});
    }
  for (float x : {cc::X[1], NJ_AV[2], NJ_AV[1], NJ_AV[0]}) {
    vec3 a{x, NJ_Y, cc::Z[cc::NZ]}, b{x, NJ_Y, x == cc::X[1] ? cc::airportZ : NJ_ST_N[1]};
    W.stream((a + b) * .5f, {}, true);
    edge(a, b);
    probe({x, NJ_Y, -1414}, {1, 0, 0}, true);
    if (x == cc::X[1]) {
      vec3 airport{AIRPORT_RD, NJ_Y, cc::airportZ};
      W.stream((b + airport) * .5f, {}, true);
      edge(b, airport);
    }
  }
  __android_log_print(errors ? ANDROID_LOG_ERROR : ANDROID_LOG_INFO, "Gridlock02",
                      "CASINO ROADS %s blocks=%d roads=%d climb=%.1fm grade=%.2f%% probes=%d errors=%d", errors ? "FAIL" : "PASS", cc::NX * cc::NZ, roads + 1,
                      run, 100 * maxGrade, samples, errors);
  return errors != 0;
}

// Budget each feature independently, then walk through the streamed doorways
// with all adjacent props, pavement and collision geometry present.
static int auditCasinoSites() {
  namespace cc = CasinoCity;
  int errors = 0;
  for (const char *slug :
       {"imperial", "royal_mariner", "golden_cavalier", "casino_arcade", "lucky_seven", "starlight_theatre", "casino_gateway", "hudson_vista", "casino_skate"}) {
    const auto *v = extVignetteBySlug(slug);
    if (!v) {
      ++errors;
      continue;
    }
    Kit nearSite, farSite;
    nearSite.vignette(*v, true);
    farSite.vignette(*v, false);
    const size_t nearTris = (nearSite.mesh.i.size() + nearSite.glass.i.size()) / 3;
    const size_t farTris = (farSite.mesh.i.size() + farSite.glass.i.size()) / 3;
    int bad = 0, spill = 0;
    for (auto *m : {&nearSite.mesh, &nearSite.glass, &farSite.mesh, &farSite.glass})
      for (const auto &vertex : m->v)
        if (!isVecFinite(vertex.p) || !isVecFinite(vertex.n)) ++bad;
    for (auto &s : nearSite.sol) {
      const auto r = s.reach();
      for (float x : cc::X)
        if (fabsf(s.cx - x) < NJ_HW + r.x - .01f) ++spill;
      for (float z : cc::Z)
        if (fabsf(s.cz - z) < NJ_HW + r.y - .01f) ++spill;
    }
    const bool fail = !nearTris || !farTris || nearTris > 45000 || farTris > 6000 || nearSite.sol.size() > 250 || nearSite.lights.size() > 24 || bad || spill;
    errors += fail;
    __android_log_print(fail ? ANDROID_LOG_ERROR : ANDROID_LOG_INFO, "Gridlock02",
                        "CASINO %s [%s] nearTris=%zu farTris=%zu solids=%zu lights=%zu bad=%d roadSpill=%d", fail ? "FAIL" : "PASS", slug, nearTris, farTris,
                        nearSite.sol.size(), nearSite.lights.size(), bad, spill);
    if (!strcmp(slug, "casino_skate")) {
      W.stream({v->x, NJ_Y, v->z}, {}, true);
      const float floor = NJ_Y + CURB;
      auto height = [&](float dx) { return W.ground(v->x + dx, v->z - 12, floor + 3).y - floor; };
      bool ok = nearSite.rails.size() >= 5 && fabsf(height(0)) < .02f;
      for (float side : {-1.f, 1.f})
        ok &= fabsf(height(side * 3.25f) - .525f) < .02f && fabsf(height(side * 30) - 2.3f) < .02f;

      // The reel should be in reach at jump height, out of reach on the flat.
      const vec3 gap{v->x, floor, v->z - 12};
      const int reel = 4;
      const auto &tape = SECRET_TAPES[reel];
      ok &= !tape.snap && !near2(tape.p, gap, 1.75f, 2.6f) && near2(tape.p, gap + vec3{0, 1, 0}, 1.75f, 2.6f);
      SaveData before, after;
      before.lostTapes.secretTapes = (1ull << reel) | 1ull;
      ok &= Saves::parse(Saves::text(before), after) && after.lostTapes.secretTapes == before.lostTapes.secretTapes && after.lostTapes.secretTape;
      __android_log_print(ok ? ANDROID_LOG_INFO : ANDROID_LOG_ERROR, "Gridlock02", "CASINO skate ramps, rails and tape %s", ok ? "PASS" : "FAIL");
      errors += !ok;
    }
    const bool arcade = !strcmp(slug, "casino_arcade");
    if (!arcade && strcmp(slug, "imperial") && strcmp(slug, "royal_mariner") && strcmp(slug, "golden_cavalier")) continue;
    W.stream({v->x, NJ_Y, v->z}, {}, true);
    float dir = !strcmp(slug, "imperial") ? -1.f : 1.f;
    for (float z = 59; z >= (arcade ? -59 : 12); z -= .5f) {
      vec3 p{v->x, NJ_Y + CURB, v->z + z * dir}, n;
      if (fabsf(W.ground(p.x, p.z, p.y + .3f).y - p.y) > .12f || W.collide(p, .42f, .25f, 1.9f, n)) {
        __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "CASINO blocked entrance %s at %.2f %.2f", slug, p.x, p.z);
        ++errors;
        break;
      }
    }
  }
  return errors != 0;
}

// A diagonal camera at twice the site radius is often inside the hotel
// across the street. Use pavement views and include the public interiors.
static bool inspectCasinoSite(const ExtVignetteDesc &v, const std::string &dir, int pw, int ph, float scale) {
  bool ok = true;
  auto shot = [&](const char *name, vec3 eye, vec3 at, float hour) {
    if (!renderInspectShot(dir + "/" + name + ".ppm", eye, at, hour, pw, ph, scale)) ok = false;
  };
  const std::string slug(v.slug);
  const vec3 o{v.x, NJ_Y, v.z};
  float d = slug == "imperial" || slug == "casino_arcade" ? -1.f : 1.f;
  if (slug == "casino_gateway") {
    shot("day", {-1374, 44, -1885}, {-1490, 53, -1877}, 16);
    shot("dusk", {-1417, 43, -1893}, {-1455, 51, -1860}, 20);
    shot("road", {-1344, 17, -1580}, {-1346, 29, -1695}, 15);
    shot("aerial", {-1115, 129, -1321}, {-1455, 44, -1630}, 14);
  } else if (slug == "casino_skate") {
    shot("day", o + vec3{18, 4, 33}, o + vec3{-4, 1, 0}, 15);
    shot("dusk", o + vec3{-19, 3, -18}, o + vec3{5, 1, -8}, 19);
    shot("aerial", o + vec3{12, 54, 46}, o, 14);
  } else if (slug == "hudson_vista") {
    shot("day", o + vec3{-18, 3, 7}, o + vec3{0, 4, 0}, 15);
    shot("dusk", o + vec3{-7, 2, -23}, o + vec3{0, 3, 0}, 20);
    shot("aerial", o + vec3{-30, 30, 51}, o, 14);
  } else if (slug == "lucky_seven") {
    shot("day", o + vec3{-36, 4, 37}, o + vec3{0, 16, -11}, 16);
    shot("dusk", {-1760, 68, -1734}, {-1872, 64, -1872}, 18.5f);
    shot("aerial", o + vec3{-45, 94, 58}, o, 13);
  } else {
    shot("day", o + vec3{36, 4, 67 * d}, o + vec3{0, 11, 30 * d}, 14.5f);
    shot("dusk", o + vec3{-5, 3, 68 * d}, o + vec3{0, 8, 36 * d}, 20);
    shot("aerial", o + vec3{64, 100, 150 * d}, o + vec3{0, 32, 0}, 12);
    if (slug == "casino_arcade")
      shot("interior", {-1653, 42.1f, -1814}, {-1643, 42.7f, -1829}, 18);
    else if (slug == "imperial" || slug == "golden_cavalier" || slug == "royal_mariner")
      shot("interior", o + vec3{4, 2, 31 * d}, o + vec3{-2, 3, 9 * d}, 19);
  }
  return ok;
}
