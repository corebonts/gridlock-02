#include "world/kit.h"

namespace gridlock_kit_impl {
// At either end the grid gives way to a park along both rivers. One tile
// owns each path segment and shoreline panel, even across a streaming seam.
void Kit::headland(bool north, int n, float x0, float x1, float z0, float z1) {
  const int dir = north ? 1 : -1;
  const auto zone = north ? VZ_NORTH : VZ_SOUTH;
  const int terminal = north ? ST_HI : ST_LO;
  const bool alongside = dir * (terminal - n) > 0;
  const float street = north ? z1 : z0, end = north ? z0 : z1;
  MB m = mb();
  const bool fine = !farView;
  auto owns = [&](float x, float z) { return x >= x0 && x < x1 && z >= z0 && z < z1; };
  auto reserved = [zone](vec2 p, float margin) {
    for (int i = 0; i < EXT_VIGNETTE_N; i++) {
      auto &v = EXT_VIGNETTES[i];
      if (v.zone == zone && len(p - vec2{v.x, v.z}) < v.r + margin) return true;
    }
    return false;
  };

  // Match the half-roads laid by the adjoining city blocks, including the
  // exposed ends of cross streets where the next row is narrower.
  int k = streetInset(n), next = streetInset(n + dir);
  float left = avX(k) - avHW(k), right = n == ST_FULL ? EDR_X + EDR_HW : avX(AV_N - 1 - k) + avHW(AV_N - 1 - k);
  bool west = x1 <= avX(next);
  float outer = west ? avX(next) - avHW(next) : avX(AV_N - 1 - next) + avHW(AV_N - 1 - next);
  auto strip = [&](float a, float b, float c, float d, bool walk) {
    a = std::max(a, x0);
    b = std::min(b, x1);
    if (b <= a) return;
    if (c > d) std::swap(c, d);
    if (walk) extBox({a, -.1f, c}, {b, CURB, d}, S(0xa89e90, M_SIDEWALK, .92f), SF_CONCRETE, fine);
    else roads(a, b, c, d);
  };
  if (alongside || n == terminal) {
    float z = street - dir * stHW(n);
    strip(left, right, z, street, false);
    if (alongside) {
      strip(west ? outer : x0, west ? x1 : outer, end, z, false);
      strip(west ? outer - 5 : outer, west ? outer : outer + 5, end, z, true);
      strip(west ? left : outer + 5, west ? outer - 5 : right, z - dir * 5, z, true);
    } else {
      strip(left, avX(A7) - 5, z - dir * 5, z, true);
      strip(avX(A7) + 5, avX(A5) - 5, z - dir * 5, z, true);
      strip(avX(A5) + 5, right, z - dir * 5, z, true);
    }
  }

  // Shared lattice at both LODs. Clamp each row against its true shoreline.
  // The flat shoulders only need two columns. Sample the hills every 4 m.
  const int nx = alongside || !north ? 1 : 44, nz = 20;
  auto rowZ = [&](int j) {
    float t = float(j) / nz;
    if (!north && n == ST_POINT + 1) t *= 2 - t; // finer sampling around the rounded tip
    return lerp(z0, z1, t);
  };
  m.st = S(0x687536, M_GRASS, .95f);
  uint32_t first = (uint32_t)mesh.v.size();
  for (int j = 0; j <= nz; ++j) {
    float z = rowZ(j);
    float a = clampf(westShoreX(z), x0, x1), b = clampf(eastShoreX(z), x0, x1);
    for (int i = 0; i <= nx; ++i) {
      float x = clampf(lerp(x0, x1, float(i) / nx), a, b);
      m.vert({x, northwoodY(x, z) - .045f, z}, nx == 1 ? vec3{0, 1, 0} : terrainN(x, z), {x, z});
      if (i && j) {
        uint32_t d = first + j * (nx + 1) + i;
        m.tri(d - nx - 2, d - 1, d);
        m.tri(d - nx - 2, d, d - nx - 1);
      }
    }
  }
  // Where a shore crosses the tile's side between two rows, the clamped lattice
  // cuts the corner and leaves a wedge of land undrawn.
  for (int side : {-1, 1}) {
    const float e = side < 0 ? x0 : x1;
    for (int j = 0; j < nz; ++j) {
      const float a = rowZ(j), b = rowZ(j + 1);
      const float sa = side < 0 ? westShoreX(a) : eastShoreX(a), sb = side < 0 ? westShoreX(b) : eastShoreX(b);
      const bool outA = side * (sa - e) > 0, outB = side * (sb - e) > 0;
      if (outA == outB) continue;
      const float in = outA ? sb : sa, inZ = outA ? b : a;
      if (in < x0 || in > x1) continue;
      vec2 p[3] = {{in, inZ}, {e, lerp(a, b, (e - sa) / (sb - sa))}, {e, outA ? a : b}};
      const vec2 g = p[1] - p[0], h = p[2] - p[0];
      if (g.x * h.y - g.y * h.x > 0) std::swap(p[1], p[2]); // face up
      const uint32_t d = (uint32_t)mesh.v.size();
      for (const vec2 q : p) m.vert({q.x, northwoodY(q.x, q.y) - .045f, q.y}, nx == 1 ? vec3{0, 1, 0} : terrainN(q.x, q.y), q);
      m.tri(d, d + 1, d + 2);
    }
  }
  for (int side : {-1, 1}) {
    auto bank = [&](float z) { return side < 0 ? westShoreX(z) : eastShoreX(z); };
    for (int j = 0; j < nz; ++j) {
      float a = rowZ(j), b = rowZ(j + 1);
      vec3 u{bank(a), 0, a}, v{bank(b), 0, b}, c = (u + v) * .5f;
      if (!owns(c.x, c.z)) continue;
      if (side > 0) std::swap(u, v);
      if (!alongside)  // the rock bank stops at the grass: a lip above it would be seen from behind
        for (vec3 *q : {&u, &v}) q->y = northwoodY(q->x, q->z) - .045f;
      vec3 down{0, RIVERBED, 0};
      m.st = S(alongside ? 0x827a6a : 0x665f55, alongside ? M_STONE : M_ROCK, .94f, 0, .7f);
      m.quad(u + down, v + down, v, u);
      if (alongside) {
        vec3 in{-side * 2.f, 0, 0};
        m.quad(u, v, v + in, u + in);
        if (fine && j % 10 != 4) tileRun(PR_RIVER_RAIL, u + in * .27f, v + in * .27f, 2.5f);
        if (fine && j == 4) ladder({c.x, WATER_Y, c.z}, -(side - 1) * PI * .5f, -WATER_Y);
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
  for (auto &w : coastalWays()) {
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
      if (!alongside && dir * (stZ(terminal) - lamp.z) < 19) continue;
      prop(PR_LANTERN, lamp);
      if (!w.road && i % 48 == 0) prop(PR_BENCH, edge(i - 2, hw + 1.2f), atan2f(p[i].y - p[i - 1].y, p[i].x - p[i - 1].x));
    }
  }
  Rng r(211 * n + int(x0) * 17 + 52000);
  for (int i = 0; i < (north ? (alongside ? 66 : 114) : 26); ++i) {
    float x = r.r(x0, x1), z = r.r(z0, z1);
    // Clear the sight line from the bay to the memorial.
    if (!north && z > 2056 && fabsf(x - SOUTH_X) < 52) continue;
    if (x < westShoreX(z) + 6 || x > eastShoreX(z) - 6 || reserved({x, z}, 3)) continue;
    if ((alongside || n == terminal) && dir * (street - z) < 15 && x >= left - 4 && x <= right + 4) continue;
    if (alongside && (west ? x > outer - 9 : x < outer + 9)) continue;
    if (std::any_of(clearance.begin(), clearance.end(), [&](vec3 q) { return len(vec2{x - q.x, z - q.z}) < q.y; })) continue;
    float y = northwoodY(x, z);
    if (!alongside && i % 14 == 0) {
      m.st = S(0x756e62, M_ROCK, .94f);
      m.ball({x, y - .35f, z}, {2.1f, 1.55f, 1.7f}, fine ? 7 : 5, 4);
      if (fine) solid(SOL_CYL, {x, 0, z}, {1.6f, 0, 1.6f}, 0, y - 1, y + .91f, y + .91f, SF_CONCRETE);
    } else {
      float h = r.r(7, 15);
      grove(x, y, z, h, fall(r), n * 319 + i * 29 + (int)x0, fine);
    }
  }
  extVignettesIn(zone, x0, x1, z0, z1, fine);
}
}  // namespace gridlock_kit_impl
