// North of 65th the grid gives way to a park along both rivers. One tile
// owns each path segment and shoreline panel, even across a streaming seam.
void headland(int n, float x0, float x1, float z0, float z1) {
  MB m = mb();
  const bool fine = !farView;
  auto owns = [&](float x, float z) { return x >= x0 && x < x1 && z >= z0 && z < z1; };
  auto reserved = [](vec2 p, float margin) {
    for (int i = 0; i < EXT_VIGNETTE_N; i++) {
      auto &v = EXT_VIGNETTES[i];
      if (v.zone == VZ_NORTH && len(p - vec2{v.x, v.z}) < v.r + margin) return true;
    }
    return false;
  };

  // Match the half-roads laid by the adjoining city blocks, including the
  // exposed ends of cross streets where the next row is narrower.
  int k = streetInset(n), next = streetInset(n + 1);
  float left = avX(k) - avHW(k), right = n == ST_FULL ? EDR_X + EDR_HW : avX(AV_N - 1 - k) + avHW(AV_N - 1 - k);
  bool west = x1 <= avX(next);
  float outer = west ? avX(next) - avHW(next) : avX(AV_N - 1 - next) + avHW(AV_N - 1 - next);
  auto strip = [&](float a, float b, float c, float d, bool walk) {
    a = std::max(a, x0);
    b = std::min(b, x1);
    if (b <= a) return;
    if (walk) extBox({a, -.1f, c}, {b, CURB, d}, S(0xa89e90, M_SIDEWALK, .92f), SF_CONCRETE, fine);
    else roads(a, b, c, d);
  };
  if (n <= ST_HI) {
    float z = z1 - stHW(n);
    strip(left, right, z, z1, false);
    if (n < ST_HI) {
      strip(west ? outer : x0, west ? x1 : outer, z0, z, false);
      strip(west ? outer - 5 : outer, west ? outer : outer + 5, z0, z, true);
      strip(west ? left : outer + 5, west ? outer - 5 : right, z - 5, z, true);
    } else {
      strip(left, avX(A7) - 5, z - 5, z, true);
      strip(avX(A7) + 5, avX(A5) - 5, z - 5, z, true);
      strip(avX(A5) + 5, right, z - 5, z, true);
    }
  }

  // Shared lattice at both LODs. Clamp each row against its true shoreline.
  // The flat shoulders only need two columns. Sample the hills every 4 m.
  const int nx = n < ST_HI ? 1 : 44, nz = 20;
  m.st = S(0x687536, M_GRASS, .95f);
  uint32_t first = (uint32_t)mesh.v.size();
  for (int j = 0; j <= nz; ++j) {
    float z = lerp(z0, z1, float(j) / nz);
    float a = clampf(westShoreX(z), x0, x1), b = clampf(eastShoreX(z), x0, x1);
    for (int i = 0; i <= nx; ++i) {
      float x = clampf(lerp(x0, x1, float(i) / nx), a, b);
      m.vert({x, northwoodY(x, z) - .045f, z}, n < ST_HI ? vec3{0, 1, 0} : terrainN(x, z), {x, z});
      if (i && j) {
        uint32_t d = first + j * (nx + 1) + i;
        m.tri(d - nx - 2, d - 1, d);
        m.tri(d - nx - 2, d, d - nx - 1);
      }
    }
  }
  for (int side : {-1, 1}) {
    auto bank = [&](float z) { return side < 0 ? westShoreX(z) : eastShoreX(z); };
    for (int j = 0; j < nz; ++j) {
      float a = lerp(z0, z1, float(j) / nz), b = lerp(z0, z1, float(j + 1) / nz);
      vec3 u{bank(a), 0, a}, v{bank(b), 0, b}, c = (u + v) * .5f;
      if (!owns(c.x, c.z)) continue;
      if (side > 0) std::swap(u, v);
      vec3 down{0, RIVERBED, 0};
      m.st = S(n < ST_HI ? 0x827a6a : 0x665f55, n < ST_HI ? M_STONE : M_ROCK, .94f, 0, .7f);
      m.quad(u + down, v + down, v, u);
      if (n < ST_HI) {
        vec3 in{-side * 2.f, 0, 0};
        m.quad(u, v, v + in, u + in);
        if (fine && j % 10 != 4) tileRun(PR_RIVER_RAIL, u + in * .27f, v + in * .27f, 2.5f);
        if (fine && j == 4) ladder(c, -(side - 1) * PI * .5f, -WATER_Y);
      } else if (!reserved({c.x, c.z}, 2)) {
        Rng rock(179 * n + j * 7 + side);
        float h = rock.r(.45f, 1.5f);
        m.ball(c + vec3{side * .6f, -.95f, 0}, {2.f, h, 2.6f}, fine ? 7 : 5, 4);
      }
    }
  }

  // Both pedestrians and the map use these same splines. Keep a local
  // subset of samples as a clearance envelope for trees and glacial rock.
  std::vector<vec3> clearance;
  for (auto &w : northWays()) {
    const auto &p = w.p;
    float hw = w.w * .5f;
    auto edge = [&](int i, float off) {
      vec2 d = norm(p[std::min(i + 1, int(p.size()) - 1)] - p[std::max(i - 1, 0)]);
      vec2 q = p[i] + vec2{-d.y, d.x} * off;
      return vec3{q.x, northwoodY(q.x, q.y), q.y};
    };
    for (int i = 0; i < (int)p.size(); ++i) {
      if (p[i].x < x0 - 11 || p[i].x > x1 + 11 || p[i].y < z0 - 11 || p[i].y > z1 + 11) continue;
      clearance.push_back({p[i].x, hw + 3, p[i].y});
      if (!i || !owns(p[i].x, p[i].y)) continue;
      vec3 lift{0, w.road ? .048f : .024f, 0};
      m.st = w.road ? S(0x51514c, M_ASPHALT, .93f) : S(0xb09770, M_PAVER, .95f, 0, .5f);
      for (float a : {-hw, 0.f}) m.quad(edge(i - 1, a) + lift, edge(i - 1, a + hw) + lift, edge(i, a + hw) + lift, edge(i, a) + lift);
      if (w.road) {
        m.st = S(0xdac997, M_PAINT, .85f);
        lift.y += .012f;
        for (float a : {-hw + .18f, hw - .28f}) m.quad(edge(i - 1, a) + lift, edge(i - 1, a + .1f) + lift, edge(i, a + .1f) + lift, edge(i, a) + lift);
      }
      if (!fine || i % 16 || reserved(p[i], 4)) continue;
      vec3 lamp = edge(i, hw + 1.3f);
      if (lamp.z > -1919 && n >= ST_HI) continue;
      prop(PR_LANTERN, lamp);
      if (!w.road && i % 48 == 0) prop(PR_BENCH, edge(i - 2, hw + 1.2f), atan2f(p[i].y - p[i - 1].y, p[i].x - p[i - 1].x));
    }
  }
  Rng r(211 * n + int(x0) * 17 + 52000);
  for (int i = 0; i < (n < ST_HI ? 66 : 114); ++i) {
    float x = r.r(x0, x1), z = r.r(z0, z1);
    if (x < westShoreX(z) + 6 || x > eastShoreX(z) - 6 || reserved({x, z}, 3)) continue;
    if (n <= ST_HI && z > z1 - 15 && x >= left - 4 && x <= right + 4) continue;
    if (n < ST_HI && (west ? x > outer - 9 : x < outer + 9)) continue;
    if (std::any_of(clearance.begin(), clearance.end(), [&](vec3 q) { return len(vec2{x - q.x, z - q.z}) < q.y; })) continue;
    float y = northwoodY(x, z);
    if (n >= ST_HI && i % 14 == 0) {
      m.st = S(0x756e62, M_ROCK, .94f);
      m.ball({x, y - .35f, z}, {2.1f, 1.55f, 1.7f}, fine ? 7 : 5, 4);
      if (fine) solid(SOL_CYL, {x, 0, z}, {1.6f, 0, 1.6f}, 0, y - 1, y + .91f, y + .91f, SF_CONCRETE);
    } else {
      float h = r.r(7, 15);
      grove(x, y, z, h, fall(r), n * 319 + i * 29 + (int)x0, fine);
    }
  }
  extVignettesIn(VZ_NORTH, x0, x1, z0, z1, fine);
}
