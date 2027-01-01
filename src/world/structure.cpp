#include "game.h"
namespace Fracture {
int Structure::neighbor(int i, int edge) const {
  int x = i % nx, z = (i / nx) % nz;
  switch (edge) {
  case 0:
    return x ? i - 1 : -1;
  case 1:
    return x + 1 < nx ? i + 1 : -1;
  case 2:
    return z ? i - nx : -1;
  default:
    return z + 1 < nz ? i + nx : -1;
  }
}
vec2 Structure::corner(int x, int y, int z) const {
  // Adjacent bays share an edge. Vary the fracture line on each storey.
  Rng rng(101 + key * 19 + x * 3127 + z * 5737 + y * 11717);
  float dx = x == 0 ? -.48f : x == nx ? .48f : step.x * rng.r(-.19f, .19f);
  float dz = z == 0 ? -.48f : z == nz ? .48f : step.z * rng.r(-.19f, .19f);
  return {lo.x + x * step.x + dx, lo.z + z * step.z + dz};
}
FractureCut Structure::volume(int i) const {
  int x = i % nx, y = i / (nx * nz), z = (i / nx) % nz;
  FractureCut c;
  c.structure = key;
  c.lo.y = lo.y + y * step.y;
  c.hi.y = lo.y + (y + 1) * step.y;
  if (bays[i].roof > 0) c.hi.y = std::max(c.hi.y, bays[i].roof + 1.15f);
  c.footprint(corner(x, y, z), corner(x + 1, y, z), corner(x + 1, y, z + 1), corner(x, y, z + 1));
  return c;
}
void Structure::init(const Tile &t, const Solid &hit, const std::vector<Solid> &sol) {
  tile = t.id;
  key = hit.structure;
  landmark = t.kind == TK_BLOCK && gMap.block[t.a].special != BK_CITY;
  strength = hit.surf == SF_WOOD ? .68f : hit.surf == SF_METAL ? 1.18f : hit.surf == SF_CONCRETE ? 1.1f : 1;
  lo = {1e6f, 1e6f, 1e6f};
  hi = -lo;
  std::vector<const Solid *> parts;
  for (int j = t.sol0; j < t.sol0 + t.nsol; j++) {
    auto &s = sol[j];
    if (s.structure != key || (s.bldFlags & SOL_TRIM)) continue;  // trim is cut with the bays but does not shape them
    vec2 h = s.reach();
    parts.push_back(&s);
    lo = {std::min(lo.x, s.cx - h.x), std::min(lo.y, s.y0), std::min(lo.z, s.cz - h.y)};
    hi = {std::max(hi.x, s.cx + h.x), std::max(hi.y, s.yb), std::max(hi.z, s.cz + h.y)};
  }
  lo.y = std::max(lo.y, terrainY(hit.cx, hit.cz) + .16f);
  vec3 extent = hi - lo;
  auto count = [](float d, float pitch, int cap) { return std::max(1, std::min(cap, (int)roundf(d / pitch))); };
  nx = count(extent.x, 4.2f, 16);
  nz = count(extent.z, 4.2f, 16);
  ny = count(extent.y, 3.55f, 48);
  if (landmark) {
    nx = std::max(3, nx);
    nz = std::max(3, nz);
  }
  step = {extent.x / nx, extent.y / ny, extent.z / nz};
  bays.resize(nx * ny * nz);
  for (int i = 0; i < (int)bays.size(); i++) {
    Bay &b = bays[i];
    auto c = volume(i);
    vec3 p = (c.lo + c.hi) * .5f;
    for (auto s : parts) {
      if (s->yb <= c.lo.y || s->y0 >= c.hi.y) continue;
      vec2 h = s->reach();
      if (s->cx + h.x < c.lo.x || s->cx - h.x > c.hi.x || s->cz + h.y < c.lo.z || s->cz - h.y > c.hi.z) continue;
      Poly inside = outline(*s);
      for (int e = 0; e < 4; e++) inside = clipPoly(inside, c.corners[e], c.inward[e]);
      if (inside.size() < 3 || fabsf(polyArea(inside)) < .01f) continue;
      if (s->yb <= c.hi.y + .01f) b.roof = s->yb;
      b.present = true;
      b.mass = step.x * step.z * (s->surf == SF_WOOD ? 180.f : s->surf == SF_METAL ? 340.f : 540.f);
      b.core = landmark && abs(i % nx - nx / 2) <= nx / 6 && abs((i / nx) % nz - nz / 2) <= nz / 6;
      remaining++;
      break;
    }
  }
  // Establish the original dead load before any connections break.
  distribute(true);
}
// Breadth-first paths inside each floor route cantilever loads towards
// intact columns. Each supported bay transfers its reaction down a storey.
void Structure::distribute(bool design) {
  constexpr int freeSpan = 10000;
  const int stride = nx * nz;
  for (auto &b : bays) b.load = b.mass * 9.81f;
  std::vector<int> order;
  order.reserve(bays.size());
  // Find paths to ground from the bottom up. A floating floor cannot
  // support the next storey while it waits for the next solver tick.
  for (int floor = 0; floor < ny; ++floor) {
    size_t begin = order.size();
    for (int i = floor * stride; i < (floor + 1) * stride; i++) {
      Bay &b = bays[i];
      b.span = freeSpan;
      if (!b.present) continue;
      if (!floor || b.core || bays[i - stride].span != freeSpan) {
        b.span = 0;
        order.push_back(i);
      }
    }
    for (size_t k = begin; k < order.size(); k++) {
      int i = order[k];
      for (int e = 0; e < 4; e++) {
        int n = neighbor(i, e);
        if (n < 0 || !bays[n].present || bays[n].span != freeSpan || bays[i].joint[e] <= 0) continue;
        bays[n].span = bays[i].span + 1;
        order.push_back(n);
      }
    }
  }
  // Reverse the same traversal to transfer loads back to the foundation.
  for (auto it = order.rbegin(); it != order.rend(); it++) {
    int i = *it;
    Bay &b = bays[i];
    if (!b.span) {
      if (i >= stride && !b.core) bays[i - stride].load += b.load;
    } else {
      float support = 0;
      for (int e = 0; e < 4; e++) {
        int n = neighbor(i, e);
        if (n >= 0 && bays[n].span < b.span) support += b.joint[e];
      }
      for (int e = 0; e < 4; e++) {
        int n = neighbor(i, e);
        if (n >= 0 && bays[n].span < b.span) bays[n].load += b.load * b.joint[e] / std::max(.001f, support);
      }
      // Bending moment grows with the length of unsupported floor.
      b.load *= 1.f + .42f * b.span;
    }
  }
  if (design)
    for (auto &b : bays) b.design = b.load;
}
void Structure::detach(int i, vec3 kick, int &serial) {
  Bay &b = bays[i];
  b.present = false;
  --remaining;
  FractureCut c = volume(i);
  c.id = ++serial;
  c.kick = kick;
  cuts.push_back(c);
}
bool Structure::solve(int &serial, float dt) {
  distribute(false);
  bool active = false;
  for (int i = 0; i < (int)bays.size(); i++) {
    Bay &b = bays[i];
    if (!b.present || b.core) continue;
    float capacity = b.design * 2.65f * strength * std::max(.08f, 1 - b.damage);
    // Each beam end carries its share of the unsupported bending
    // moment. A yielded connection can shed load to the other edges.
    if (b.span > 0 && b.span < 10000) {
      float support = 0;
      for (int e = 0; e < 4; e++) {
        int n = neighbor(i, e);
        if (n >= 0 && bays[n].span < b.span) support += b.joint[e];
      }
      float strain = b.load / std::max(1.f, b.design * strength * 1.65f * support);
      if (strain > 1) {
        for (int e = 0; e < 4; e++) {
          int n = neighbor(i, e);
          if (n < 0 || bays[n].span >= b.span || b.joint[e] <= 0) continue;
          b.joint[e] = bays[n].joint[e ^ 1] = std::max(0.f, b.joint[e] - dt * (strain - 1));
          active = true;
        }
      }
    }
    float overload = b.load / std::max(1.f, capacity) - 1;
    if (overload > 0) {
      // Integrate flexural strain, including damping on moment reversal.
      b.speed += (9.81f * std::min(5.f, overload) - 4 * b.speed) * dt;
      b.deflection += b.speed * dt;
      active = true;
    } else {
      b.deflection *= .65f;
      b.speed = 0;
    }
    if (b.span >= 10000 || b.deflection > .085f) {
      detach(i, {0, -b.speed, 0}, serial);
      active = true;
    }
  }
  return active;
}
void Structure::strike(vec3 p, vec3 out, float power, int &serial) {
  float radius = 2.6f + power * 2.2f;
  float energy = power * 1.18f / strength;
  // A hit can only reach a few floors, even on the tallest towers.
  int first = std::max(0, (int)floorf((p.y - radius - lo.y - 1.15f) / step.y));
  int last = std::min(ny, 1 + (int)floorf((p.y + radius - lo.y) / step.y));
  for (int i = first * nx * nz; i < last * nx * nz; i++) {
    Bay &b = bays[i];
    if (!b.present || b.core) continue;
    auto c = volume(i);
    vec3 center = (c.hi + c.lo) * .5f;
    float d = std::max({0.f, c.lo.y - p.y, p.y - c.hi.y});
    for (int j = 0; j < 4; j++) d = std::max(d, -c.distance(p, j));
    if (d > radius) continue;
    // Fracture toughness varies across the masonry, even within a floor.
    Rng r(211 + i * 317 + key * 23);
    float hit = energy * sat(1 - (d * .7f + len(center - p) * .3f) / radius) * r.r(.86f, 1.14f);
    if (c.contains(p) && power >= 1.35f) hit = std::max(hit, 1.02f);
    b.damage += hit;
    for (int e = 0; e < 4; e++) {
      int n = neighbor(i, e);
      if (n < 0 || bays[n].core) continue;
      b.joint[e] = bays[n].joint[e ^ 1] = std::max(0.f, b.joint[e] - .43f * hit);
    }
    if (b.damage >= 1) detach(i, (out + norm(center - p) * .45f) * (hit * 3.f), serial);
  }
  nextSolve = 0;
}
}  // namespace Fracture
