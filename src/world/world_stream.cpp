#include "game.h"
std::vector<int> World::list(vec3 p, float r) const {
  std::vector<int> o;
  near(p.x, p.z, r, [&](int i, const Solid &) {
    o.push_back(i);
    return false;
  });
  return o;
}
std::vector<int> World::railList(vec3 p, float r) const {
  std::vector<int> o;
  railsNear(p.x, p.z, r, [&](int i, const Rail &) { o.push_back(i); });
  return o;
}
// The highest surface at (x, z) that is not above yMax; the land itself when nothing stands there.
Ground World::ground(float x, float z, float yMax) const {
  float ty = terrainY(x, z);
  bool cut = openCut(x, z) || (ty > yMax && underground({x, yMax, z}));
  Ground g{cut ? -1e9f : ty, cut ? vec3{0, 1, 0} : terrainN(x, z), inPark(x, z) ? Kit::parkSurf(x, z) : terrainFlat(x, z) ? SF_ASPHALT : SF_DIRT, -1};
  for (int i : cell[cz(z) * GX + cx(x)]) {
    const Solid &s = sol[i];
    float u, v;
    if (!s.local(x, z, u, v)) continue;
    float sl, y = s.top(u, &sl);
    if (y <= yMax && y > g.y && !cone(s)) {
      g.y = y;
      g.surf = s.surf;
      g.id = i;
      g.n = sl != 0 ? norm(vec3{-sl * s.cs, 1, -sl * s.sn}) : vec3{0, 1, 0};
    }
  }
  return g;
}
// Push a vertical capsule out of anything taller than a step. Returns the summed push direction. r up to 1.3 m.
bool World::collide(vec3 &p, float r, float step, float height, vec3 &nOut, int ignore, int *who) const {
  bool hit = false;
  nOut = {0, 0, 0};
  for (int i : cell[cz(p.z) * GX + cx(p.x)]) {
    const Solid &s = sol[i];
    if (i == ignore || s.y0 > p.y + height || cone(s)) continue;
    float u, v;
    if (!s.local(p.x, p.z, u, v, r) || s.top(clampf(u, -s.hx, s.hx)) <= p.y + step) continue;
    vec2 w;
    if (!s.push(p.x, p.z, r, w)) continue;
    vec3 q{w.x, 0, w.y};
    p += q;
    nOut += q;
    hit = true;
    if (who) *who = i;
  }
  if (hit) nOut = norm(nOut);
  return hit;
}
float World::ray(vec3 o, vec3 d, float maxT, bool all,
          int *who) const {  // distance to the first solid along a ray; thin things only when all is set. The land is not included
  float best = maxT;
  stamp++;
  float hx = fabsf(d.x) > 1e-6f ? GC / fabsf(d.x) : 1e9f, hz = fabsf(d.z) > 1e-6f ? GC / fabsf(d.z) : 1e9f;
  int a = cx(o.x), b = cz(o.z);
  float gx = (o.x + 2060 + NJ_EXTENSION) / GC, gz = (o.z + 1520 + NORTH_EXTENSION) / GC, tx = d.x > 0 ? (floorf(gx) + 1 - gx) * hx : (gx - floorf(gx)) * hx,
        tz = d.z > 0 ? (floorf(gz) + 1 - gz) * hz : (gz - floorf(gz)) * hz, t = 0;
  for (int guard = 0; guard < 1200; guard++) {
    for (int i : cell[b * GX + a])
      if (mark[i] != stamp) {
        mark[i] = stamp;
        const Solid &s = sol[i];
        if ((s.thin && !all) || s.yb < s.y0) continue;
        float h = s.hit(o, d, best);
        if (h < best) {
          best = h;
          if (who) *who = i;
        }
      }
    t = std::min(tx, tz);
    if (t > best) break;
    if (tx < tz) {
      a += d.x > 0 ? 1 : -1;
      tx += hx;
    } else {
      b += d.z > 0 ? 1 : -1;
      tz += hz;
    }
    if (a < 0 || b < 0 || a >= GX || b >= GZ) break;
  }
  return best;
}
// As ray, but the land counts too.
float World::sight(vec3 o, vec3 d, float maxT, bool all) const {
  float t = ray(o, d, maxT, all);
  if (d.y > -.02f && terrainFlat(o.x, o.z) && terrainFlat(o.x + d.x * t, o.z + d.z * t)) return t;
  for (float s = 0; s < t; s += std::max(.5f, t / 40)) {
    vec3 p = o + d * s;
    if (!underground(p) && !openCut(p.x, p.z) && p.y < terrainY(p.x, p.z)) return s;
  }
  return t;
}
bool World::clear(vec3 a, vec3 b) const {
  vec3 e = b - a;
  float L = len(e);
  return L < .01f || ray(a, e / L, L) >= L - .02f;
}
// ---- props ----
// Takes a broken prop out of the world; whoever knocked it down spawns the flying piece.
void World::breakProp(int i) {
  Prop &q = props[i];
  if (q.broken) return;
  q.broken = true;
  q.brokenAt = gTime;
  for (int k = 0; k < q.nsol; k++) {
    Solid &s = sol[q.sol0 + k];
    s.y0 = 1e6f;
    s.ya = s.yb = -1e6f;
  }
  for (int k = 0; k < q.nrail; k++)
    for (auto &p : rails[q.rail0 + k].p) p.y = -1e6f;
}
// ---- things that can be broken one by one ----
static constexpr float WRECK_STAYS = 240;  // seconds until somebody has cleared up, if nobody is near
// Puts the wrecks into the mesh behind everything else and tells for each vertex what it belongs to.
static std::vector<uint32_t> addWrecks(Kit &k) {
  std::vector<uint32_t> part;
  if (k.fits.empty()) return part;
  for (Fitting &f : k.fits) {
    Mesh &m = f.wreck.mesh;
    const uint32_t v0 = f.wreck.v0 = (uint32_t)k.mesh.v.size();
    k.mesh.v.insert(k.mesh.v.end(), m.v.begin(), m.v.end());
    for (uint32_t i : m.i) k.mesh.i.push_back(v0 + i);
  }
  part.resize(k.mesh.v.size());
  uint32_t n = 1;
  for (const Fitting &f : k.fits)
    for (const Fitting::Part *p : {&f.whole, &f.wreck}) {
      std::fill_n(part.begin() + p->v0, p->mesh.v.size(), n);
      n++;
    }
  return part;
}
static std::vector<GVtx> looks(const Fitting &f, const Fitting::Part &p, bool there) {
  std::vector<GVtx> v;
  v.reserve(p.mesh.v.size());
  for (const Vtx &a : p.mesh.v) {
    v.push_back(packed(a));
    if (!there) v.back().p = f.c;
  }
  return v;
}
void World::showFit(Tile &t, Fitting &f, bool wreck) {
  f.out = wreck;
  t.mesh.patch(f.whole.v0, looks(f, f.whole, !wreck));
  t.mesh.patch(f.wreck.v0, looks(f, f.wreck, wreck));
  t.glass.patch(f.glass.v0, looks(f, f.glass, !wreck));
  for (int i = 0; i < f.nlight; i++) {
    Light &l = t.lights[f.light0 + i] = f.light[i];
    if (wreck) l.p.y = -1e5f;
  }
}
void World::breakFit(Tile &t, Fitting &f, float at) {
  if (f.down) return;
  f.down = true;
  f.at = at;
  for (int i = 0; i < f.nsol; i++) {
    Solid &s = sol[t.sol0 + f.sol0 + i];
    f.solid.push_back(s);
    s.y0 = 1e6f;
    s.ya = s.yb = -1e6f;
  }
  for (int i = t.rail0; i < t.rail0 + t.nrail; i++) {
    Rail &r = rails[i];
    if (!std::all_of(r.p.begin(), r.p.end(), [&](vec3 p) { return fabsf(p.x - f.c.x) < f.h.x + .06f && fabsf(p.y - f.c.y) < f.h.y + .06f && fabsf(p.z - f.c.z) < f.h.z + .06f; })) continue;
    f.rail.push_back({i, r});
    for (vec3 &p : r.p) p.y = -1e6f;
  }
  showFit(t, f, true);
}
void World::mendFits() {
  for (auto &t : tile) {
    t->wrecks.clear();
    for (Fitting &f : t->fits) {
      if (!f.down) continue;
      for (int i = 0; i < (int)f.solid.size(); i++) sol[t->sol0 + f.sol0 + i] = f.solid[i];
      for (auto &r : f.rail) rails[r.first] = r.second;
      f.solid.clear();
      f.rail.clear();
      f.down = false;
      showFit(*t, f, false);
    }
  }
}
void World::place(const Kit &k, const Prop &q, std::vector<Solid> &so, std::vector<Rail> &ra,
                  std::vector<Emitter> *em) {  // a prototype's solids and edges, moved into place
  float c = cosf(q.yaw), s = sinf(q.yaw);
  for (Solid o : k.sol) {
    float x = o.cx * c - o.cz * s, z = o.cx * s + o.cz * c, cs = o.cs * c - o.sn * s, sn = o.sn * c + o.cs * s;
    o.cx = x + q.p.x;
    o.cz = z + q.p.z;
    o.cs = cs;
    o.sn = sn;
    o.y0 += q.p.y;
    o.ya += q.p.y;
    o.yb += q.p.y;
    so.push_back(o);
  }
  for (Rail r : k.rails) {
    for (auto &p : r.p) p = q.p + vec3{p.x * c - p.z * s, p.y, p.x * s + p.z * c};
    ra.push_back(r);
  }
  if (em)
    for (Emitter e : k.emit) {
      e.p = q.p + vec3{e.p.x * c - e.p.z * s, e.p.y, e.p.x * s + e.p.z * c};
      em->push_back(e);
    }
}
// ---- tiles ----
void World::addTile(TileKind k, int a, int b, float x0, float x1, float z0, float z1) {
  auto t = std::make_unique<Tile>();
  t->id = (int)tile.size();
  t->kind = k;
  t->a = a;
  t->b = b;
  t->x0 = x0;
  t->x1 = x1;
  t->z0 = z0;
  t->z1 = z1;
  tile.push_back(std::move(t));
}
void World::listTiles() {
  for (auto &b : gMap.block)
    if (b.special != BK_PARK) addTile(TK_BLOCK, b.id, 0, avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
  for (int n = ST_SOUTH; n < ST_FULL; n++) {
    // Traffic requires a live tile under each parked vehicle. Include the full pier decks.
    float west = SHORE_W - 90, north = stZ(n + 1);
    switch (n) {
      case 36:
      case 46:
      case 51: west = SHORE_W - 240; break;
      case 33: west = -600; break;
      case 38: west = -630; break;  // tow pound
      case 43: west = -590; break;
      case 44: west = -650; break;
      case 50:  // cruise terminal extends past the next street
        west = -700;
        north = -314;
        break;
      case 55: west = -700; break;
      case 58: west = -606; break;
      case 63: west = -680; break;  // 63rd St Riverside Pier & transfer gantry
    }
    addTile(TK_SHORE, n, 0, west, avX(A12), north, stZ(n));
    addTile(TK_EAST, n, 0, avX(A1), SHORE_E + 52, stZ(n + 1), stZ(n));
  }
  for (int j = 0; j < 4; j++)
    for (int i = 0; i < 4; i++) addTile(TK_PARK, i, j, avX(A8) + 132 * i, avX(A8) + 132 * (i + 1), -912 - 127.f * (4 - j), -912 - 127.f * (3 - j));
  for (int i = 0; i < 13; i++) {
    float x1 = BR_X0 - i * 100.f;
    addTile(TK_BRIDGE, i, 0, std::max(x1 - 100, BR_X2), x1, BR_Z - 40, BR_Z + 40);
  }
  // Palisade Under-River Tunnel slices + Maintenance Complex & Caisson Skate Park tile
  for (int i = 0; i < 10; i++) {
    float x1 = TUN_PORTAL_E - i * 92.f;
    float x0 = std::max(x1 - 92.f, TUN_W0 - 16.f);
    if (x1 <= x0 + .1f) break;
    addTile(TK_TUNNEL, i, 0, x0, x1, TUN_NJ_Z0 - 2.f, TUN_NJ_Z1 + 2.f);
  }
  addTile(TK_TUNNEL, -1, 0, TUN_SKATE_X0 - 6.f, TUN_VALVE_X1 + 6.f, TUN_SKATE_Z0 - 4.f, TUN_MAINT_Z1 + 4.f);
  for (int j = 0; j < 20; j++)
    for (int i = 0; i < 4; i++) addTile(TK_JERSEY, i, j, -1960 + 175.f * i, -1960 + 175.f * (i + 1), -1500 + 135.f * j, -1500 + 135.f * (j + 1));
  for (int i = 0; i < 2; i++) {
    auto p = AIRFIELD[i];
    addTile(TK_AIRFIELD, i, 0, p.x - (i ? 105 : 52), i ? AIRPORT_RD : SHORE_W, p.z - 190, p.z + 190);
  }
  // Append western tiles so existing streamed geometry keeps its original order.
  for (int j = 0; j < 20; ++j)
    for (int i = -5; i < 0; ++i)
      addTile(TK_JERSEY, i, j, NJ_OLD_EDGE + 175.f * i, NJ_OLD_EDGE + 175.f * (i + 1), -1500 + 135.f * j, -1500 + 135.f * (j + 1));
  // Where a complete city block no longer fits, stream a slice of the
  // headland instead. Each row narrows monotonically towards North Point.
  for (int n = ST_FULL; n < ST_TIP; n++) {
    int k = streetInset(n + 1);
    float za = stZ(n), zb = stZ(n + 1), zm = (za + zb) * .5f;
    float sw = std::min({westShoreX(za), westShoreX(zm), westShoreX(zb)});
    float se = std::max({eastShoreX(za), eastShoreX(zm), eastShoreX(zb)});
    for (int i = -1; i < AV_N; i++) {
      if (n < ST_HI && i >= k && i < AV_N - 1 - k) continue;
      if (avX(i + 1) <= sw || avX(i) >= se) continue;
      addTile(TK_EDGE_N, n, i, avX(i), avX(i + 1), zb, za);
    }
  }
  // One row per cross street. Omit complete city blocks and open water.
  for (int n = ST_SOUTH; n > ST_POINT; --n) {
    int k = streetInset(n - 1);
    float z0 = stZ(n), z1 = stZ(n - 1), sw = MAP_X1, se = MAP_X0;
    for (int j = 0; j <= 20; ++j) {
      float z = lerp(z0, z1, j / 20.f);
      sw = std::min(sw, westShoreX(z));
      se = std::max(se, eastShoreX(z));
    }
    for (int i = -1; i < AV_N; ++i) {
      if (n > ST_LO && i >= k && i < AV_N - 1 - k) continue;
      if (avX(i + 1) <= sw || avX(i) >= se) continue;
      addTile(TK_EDGE_S, n, i, avX(i), avX(i + 1), z0, z1);
    }
  }
  addTile(TK_WATER, 0, 0, MAP_X0 - 1500, MAP_X1 + 1500, MAP_Z0 - 1500, MAP_Z1 + 1500);
  // Append the northern plateau and waterfront without renumbering existing tiles.
  for (int j = -NJ_NORTH_ROWS; j < 0; ++j)
    for (int i = -5; i < 4; ++i)
      addTile(TK_JERSEY, i, j, NJ_OLD_EDGE + 175.f * i, NJ_OLD_EDGE + 175.f * (i + 1), -1500 + 135.f * j, -1500 + 135.f * (j + 1));
  // The metro lies below the tiles of the street: pieces of about 48 m along each line that is there.
  const metro::Map &m = metro::map();
  for (metro::BuiltDef d : metro::builtDefs()) {
    if (d.line != metro::LN_A) d.s1 = std::min(d.s1, m.line[d.line].len);  // the tiles of A keep their numbers
    const int n = std::max(1, (int)roundf((d.s1 - d.s0) / METRO_TILE));
    for (int i = 0; i < n; i++) {
      const float s0 = lerp(d.s0, d.s1, (float)i / n), s1 = lerp(d.s0, d.s1, (float)(i + 1) / n);
      float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
      for (int j = 0; j <= 16; j++)
        for (float o : {-13.5f, 13.5f}) {
          const vec3 p = m.world(d.line, lerp(s0, s1, j / 16.f), o, 0);
          x0 = std::min(x0, p.x), x1 = std::max(x1, p.x), z0 = std::min(z0, p.z), z1 = std::max(z1, p.z);
        }
      addTile(TK_METRO, d.line, 0, x0, x1, z0, z1);
      tile.back()->s0 = s0;
      tile.back()->s1 = s1;
    }
  }
}
void World::buildNear(const Tile &t, Kit &k) {
  switch (t.kind) {
    case TK_AIRFIELD:
      k.airfield(t.a, true);
      break;
    case TK_BLOCK:
      k.blockNear(gMap.block[t.a]);
      break;
    case TK_SHORE:
      k.shoreNear(t.a);
      break;
    case TK_EAST:
      k.eastNear(t.a);
      break;
    case TK_PARK:
      k.parkNear(t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_EDGE_N:
    case TK_EDGE_S:
      k.edgeNear(t.kind == TK_EDGE_N, t.a, t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_BRIDGE:
      k.bridgeNear(t.x0, t.x1);
      break;
    case TK_TUNNEL:
      if (t.a < 0)
        k.tunnelSkateNear();
      else
        k.tunnelNear(t.x0, t.x1);
      break;
    case TK_JERSEY:
      k.jerseyNear(t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_METRO:
      k.metroNear(t.a, t.s0, t.s1);
      break;
    default:
      break;
  }
  openPavement(t, k);
  k.edges();
  k.settle();
  Fracture::tag(t, k);
}
void World::buildFar(const Tile &t, Kit &k, const DamageSnapshot *mask) {
  Fracture::Ranges ranges(mask != nullptr);
  switch (t.kind) {
    case TK_AIRFIELD:
      k.airfield(t.a, false);
      break;
    case TK_BLOCK:
      k.blockFar(gMap.block[t.a]);
      break;
    case TK_SHORE:
      k.shoreFar(t.a);
      break;
    case TK_EAST:
      k.eastFar(t.a);
      break;
    case TK_PARK:
      k.parkFar(t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_EDGE_N:
    case TK_EDGE_S:
      k.edgeFar(t.kind == TK_EDGE_N, t.a, t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_BRIDGE:
      k.bridgeFar(t.x0, t.x1);
      break;
    case TK_TUNNEL:
      if (t.a < 0)
        k.tunnelSkateFar();
      else
        k.tunnelFar(t.x0, t.x1);
      break;
    case TK_JERSEY:
      k.jerseyFar(t.x0, t.x1, t.z0, t.z1);
      break;
    case TK_METRO:
      k.metroFar(t.a, t.s0, t.s1);
      break;
    case TK_WATER:
      k.waterFar();
      break;
  }
  if (mask) Fracture::apply(k, *mask, ranges, true);
}
// A finished tile with the solids and edges of its props.
Kit *World::assemble(const Tile &t, const DamageSnapshot *mask, int after, std::vector<Fracture::Skin> *skins) const {
  Kit *k = new Kit;
  Fracture::Ranges ranges(mask != nullptr);
  buildNear(t, *k);
  if (mask) Fracture::apply(*k, *mask, ranges, false, after, skins);
  for (auto &q : k->props) {
    q.sol0 = (int)k->sol.size();
    q.rail0 = (int)k->rails.size();
    place(proto[q.kind], q, k->sol, k->rails, &k->emit);
    q.nsol = (int)k->sol.size() - q.sol0;
    q.nrail = (int)k->rails.size() - q.rail0;
    for (int i = 0; i < q.nrail; i++) k->rails[q.rail0 + i].finish();
    int id = (int)(&q - k->props.data());
    for (int i = 0; i < q.nsol; i++) k->sol[q.sol0 + i].prop = id;
  }
  return k;
}
// Everything a worker can do for a tile without touching the World.
void World::prepare(Tile &t, const DamageSnapshot *mask) const {
  Kit *k = assemble(t, mask);
  const auto part = addWrecks(*k);
  t.cm = cook(k->mesh, 16, true, part);
  for (const Fitting &f : k->fits)
    for (size_t i = 0; i < f.wreck.mesh.v.size(); i++) t.cm.v[f.wreck.v0 + i].p = f.c;
  t.cg = cook(k->glass, 32);
  k->mesh = Mesh();
  k->glass = Mesh();
  t.kit = k;
  t.state = Tile::BUILT;
}
void World::commit(Tile &t) {
  Kit &k = *t.kit;
  t.nsol = (int)k.sol.size();
  t.sol0 = sSol.take(t.nsol);
  if (sSol.top > (int)sol.size()) sol.resize(sSol.top);
  mark.resize(sol.size(), 0);
  t.nrail = (int)k.rails.size();
  t.rail0 = sRail.take(t.nrail);
  if (sRail.top > (int)rails.size()) rails.resize(sRail.top);
  t.nprop = (int)k.props.size();
  t.prop0 = sProp.take(t.nprop);
  if (sProp.top > (int)props.size()) props.resize(sProp.top);
  for (int i = 0; i < t.nsol; i++) {
    Solid &s = sol[t.sol0 + i] = k.sol[i];
    if (s.prop >= 0) s.prop += t.prop0;
    vec2 r = s.reach();
    int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) cell[b * GX + a].push_back(t.sol0 + i);
  }
  for (int i = 0; i < t.nrail; i++) {
    Rail &r = rails[t.rail0 + i] = k.rails[i];
    eachCell(r, [&](std::vector<int> &c) {
      if (c.empty() || c.back() != t.rail0 + i) c.push_back(t.rail0 + i);
    });
  }
  for (int i = 0; i < t.nprop; i++) {
    Prop &q = props[t.prop0 + i] = k.props[i];
    q.sol0 += t.sol0;
    q.rail0 += t.rail0;
  }
  t.emit = k.emit;
  t.lights = k.lights;
  t.fits = std::move(k.fits);
  if (len(vec3{k.fountain.x, 0, k.fountain.z}) > 0) {
  }
  t.mesh.commit(t.cm);
  t.glass.commit(t.cg);
  t.cm = Cooked();
  t.cg = Cooked();
  delete t.kit;
  t.kit = nullptr;
  t.state = Tile::LIVE;
  for (Fitting &f : t.fits) f.light.assign(t.lights.begin() + f.light0, t.lights.begin() + f.light0 + f.nlight);
  t.wrecks.erase(std::remove_if(t.wrecks.begin(), t.wrecks.end(), [](const auto &w) { return gTime - w.second > WRECK_STAYS; }), t.wrecks.end());
  for (const auto &w : t.wrecks)
    for (Fitting &f : t.fits)
      if (len(f.c - w.first) < .01f) breakFit(t, f, w.second);
  t.going = false;
  t.swap = -9;
  live++;
  relist();
  version++;
}
void World::drop(Tile &t) {
  for (int i = t.sol0; i < t.sol0 + t.nsol; i++) {
    Solid &s = sol[i];
    vec2 r = s.reach();
    int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) {
        auto &c = cell[b * GX + a];
        c.erase(std::remove_if(c.begin(), c.end(), [&](int q) { return q >= t.sol0 && q < t.sol0 + t.nsol; }), c.end());
      }
  }
  for (int i = t.rail0; i < t.rail0 + t.nrail; i++) {
    eachCell(rails[i], [&](std::vector<int> &c) { c.erase(std::remove(c.begin(), c.end(), i), c.end()); });
    rails[i] = Rail();
  }
  sSol.give(t.sol0, t.nsol);
  sRail.give(t.rail0, t.nrail);
  sProp.give(t.prop0, t.nprop);
  t.nsol = t.nrail = t.nprop = 0;
  t.mesh.free();
  t.glass.free();
  t.emit.clear();
  t.lights.clear();
  t.fits.clear();
  t.state = Tile::EMPTY;
  live--;
  relist();
  version++;
}
int World::addDynSolid(const Solid &s) {
  int id = sSol.take(1);
  if (sSol.top > (int)sol.size()) sol.resize(sSol.top);
  mark.resize(sol.size(), 0);
  sol[id] = s;
  vec2 r = s.reach();
  int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
  for (int b = b0; b <= b1; b++)
    for (int a = a0; a <= a1; a++) cell[b * GX + a].push_back(id);
  return id;
}
void World::updateDynSolid(int id, const Solid &s) {
  const Solid &old = sol[id];
  vec2 ro = old.reach();
  int oa0 = cx(old.cx - ro.x - PAD), oa1 = cx(old.cx + ro.x + PAD), ob0 = cz(old.cz - ro.y - PAD), ob1 = cz(old.cz + ro.y + PAD);
  for (int b = ob0; b <= ob1; b++)
    for (int a = oa0; a <= oa1; a++) {
      auto &c = cell[b * GX + a];
      c.erase(std::remove(c.begin(), c.end(), id), c.end());
    }
  sol[id] = s;
  vec2 r = s.reach();
  int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
  for (int b = b0; b <= b1; b++)
    for (int a = a0; a <= a1; a++) cell[b * GX + a].push_back(id);
}
void World::relist() {
  emit.clear();
  for (auto &t : tile)
    if (t->state == Tile::LIVE) emit.insert(emit.end(), t->emit.begin(), t->emit.end());
}
Tile *World::findBlockTile(int blockId) {
  for (auto &t : tile)
    if (t->kind == TK_BLOCK && t->a == blockId) return t.get();
  return nullptr;
}
void World::enqueueRebuild(Tile &t, const DamageSnapshot &mask, int revision) {
  {
    std::lock_guard<std::mutex> l(mx);
    t.requested = revision;
    t.damage = mask;
    for (auto &job : rebuildJobs)
      if (job.tileId == t.id) {
        job = {t.id, revision, t.applied, mask};
        return;
      }
    rebuildJobs.push_back({t.id, revision, t.applied, mask});
  }
  cv.notify_one();
}
bool World::popRebuild(RebuildResult &out) {
  std::lock_guard<std::mutex> l(mx);
  if (rebuildDone.empty()) return false;
  out = std::move(rebuildDone.front());
  rebuildDone.pop_front();
  return true;
}
void World::processRebuildJob(const RebuildJob &job) {
  RebuildResult res;
  res.tileId = job.tileId;
  res.revision = job.revision;
  const Tile &t = *tile[job.tileId];
  auto *mask = job.mask.empty() ? nullptr : &job.mask;
  res.kit.reset(assemble(t, mask, job.after, &res.skins));
  res.cm = cook(res.kit->mesh, 16);
  res.cg = cook(res.kit->glass, 32);
  res.kit->mesh = Mesh();
  res.kit->glass = Mesh();
  Kit fk;
  buildFar(t, fk, mask);
  res.cf = cook(fk.mesh, 128);
  std::lock_guard<std::mutex> l(mx);
  rebuildDone.push_back(std::move(res));
}
// Atomically swaps a live tile's mesh/solids/props/far in one frame (preserving already-broken props).
void World::applyTileRebuild(RebuildResult &res) {
  if (res.tileId < 0 || res.tileId >= (int)tile.size()) return;
  Tile &t = *tile[res.tileId];
  if (res.revision != t.requested) return;
  t.applied = res.revision;
  t.far.commit(res.cf);
  if (!res.kit || t.state != Tile::LIVE) return;
  // Preserve props already knocked down on this tile
  struct BrokenRec {
    int kind;
    vec3 p;
  };
  std::vector<BrokenRec> wasBroken;
  for (int i = t.prop0; i < t.prop0 + t.nprop; i++)
    if (props[i].broken) wasBroken.push_back({props[i].kind, props[i].p});
  // Unregister old solids and rails
  for (int i = t.sol0; i < t.sol0 + t.nsol; i++) {
    Solid &s = sol[i];
    vec2 r = s.reach();
    int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) {
        auto &c = cell[b * GX + a];
        c.erase(std::remove_if(c.begin(), c.end(), [&](int q) { return q >= t.sol0 && q < t.sol0 + t.nsol; }), c.end());
      }
  }
  for (int i = t.rail0; i < t.rail0 + t.nrail; i++) {
    eachCell(rails[i], [&](std::vector<int> &c) { c.erase(std::remove(c.begin(), c.end(), i), c.end()); });
    rails[i] = Rail();
  }
  sSol.give(t.sol0, t.nsol);
  sRail.give(t.rail0, t.nrail);
  sProp.give(t.prop0, t.nprop);
  // Commit new kit + meshes in-place
  Kit &k = *res.kit;
  t.nsol = (int)k.sol.size();
  t.sol0 = sSol.take(t.nsol);
  if (sSol.top > (int)sol.size()) sol.resize(sSol.top);
  mark.resize(sol.size(), 0);
  t.nrail = (int)k.rails.size();
  t.rail0 = sRail.take(t.nrail);
  if (sRail.top > (int)rails.size()) rails.resize(sRail.top);
  t.nprop = (int)k.props.size();
  t.prop0 = sProp.take(t.nprop);
  if (sProp.top > (int)props.size()) props.resize(sProp.top);
  for (int i = 0; i < t.nsol; i++) {
    Solid &s = sol[t.sol0 + i] = k.sol[i];
    if (s.prop >= 0) s.prop += t.prop0;
    vec2 r = s.reach();
    int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) cell[b * GX + a].push_back(t.sol0 + i);
  }
  for (int i = 0; i < t.nrail; i++) {
    Rail &r = rails[t.rail0 + i] = k.rails[i];
    eachCell(r, [&](std::vector<int> &c) {
      if (c.empty() || c.back() != t.rail0 + i) c.push_back(t.rail0 + i);
    });
  }
  for (int i = 0; i < t.nprop; i++) {
    Prop &q = props[t.prop0 + i] = k.props[i];
    q.sol0 += t.sol0;
    q.rail0 += t.rail0;
    for (const auto &br : wasBroken) {
      if (br.kind == q.kind && len(q.p - br.p) < .35f) {
        breakProp(t.prop0 + i);
        break;
      }
    }
  }
  t.emit = k.emit;
  t.lights = k.lights;
  t.mesh.commit(res.cm);
  t.glass.commit(res.cg);
  relist();
  version++;
}
void World::run() {
  for (;;) {
    Tile *t = nullptr;
    DamageSnapshot mask;
    bool hasRebuild = false;
    RebuildJob rjob;
    {
      std::unique_lock<std::mutex> l(mx);
      cv.wait(l, [&] { return stop || !rebuildJobs.empty() || !jobs.empty(); });
      if (stop) return;
      if (!rebuildJobs.empty()) {
        rjob = rebuildJobs.front();
        rebuildJobs.pop_front();
        hasRebuild = true;
      } else {
        t = jobs.front();
        jobs.pop_front();
        mask = t->damage;
        t->prepared = t->requested;
      }
    }
    if (hasRebuild)
      processRebuildJob(rjob);
    else
      prepare(*t, mask.empty() ? nullptr : &mask);
  }
}
void World::shut() {
  {
    std::lock_guard<std::mutex> l(mx);
    stop = true;
  }
  cv.notify_all();
  for (auto &t : pool) t.join();
  pool.clear();
}
void World::paintAtlasCpu() {
  gAtlas.begin();
  // Run all 12 independent signage/shop/decal groups in parallel; each writes to disjoint static UV handles.
  parallel(12, [](int job) {
    switch (job) {
      case 0: { Kit k; k.paintShops(); } break;
      case 1: { Kit k; k.paintProps(); } break;
      case 2: { Kit k; k.paintCity(); } break;
      case 3: { Kit k; k.paintWest(); } break;
      case 4: { Kit k; k.paintEast(); } break;
      case 5: { Kit k; k.paintJersey(); } break;
      case 6: { Kit k; k.paintExt(); } break;
      case 7: CarSigns::paint(); break;
      case 8: paintExtCarSigns(); break;
      case 9: LawSigns::paint(); break;
      case 10: paintBikes(); break;
      case 11: paintPlaces(); paintTrains(); break;
    }
  });
  Outfits::paintGear();
  gAtlas.unpremultiplyCpu();
}
void World::initGeometry(const std::function<void(float)> &show, const std::function<void()> &pump) {
  cell.resize(GX * GZ);
  rcell.resize(GX * GZ);
  parallelPump(
      PR_COUNT,
      [&](int i) {
        proto[i].protoProp(i);
        proto[i].edges();
      },
      pump);
  for (int i = 0; i < PR_COUNT; i++) {
    if (!proto[i].mesh.i.empty()) propMesh[i].upload(proto[i].mesh);
    if (!proto[i].glass.i.empty()) propGlass[i].upload(proto[i].glass);
  }
  if (pump) pump();
  listTiles();
  Renderer::EnvBaker envBaker;
  envBaker.initGround([](float x, float z) { return inRiver(x, z) ? WATER_Y : terrainY(x, z); });
  const int n = (int)tile.size(), PART = 90;  // a part at a time, so that the next one finds the memory of the last
  for (int a = 0; a < n; a += PART) {
    std::vector<Cooked> far(std::min(PART, n - a));
    parallelPump(
        (int)far.size(),
        [&](int i) {
          Kit k;
          buildFar(*tile[a + i], k);
          envBaker.rasterize(k.mesh);
          if (!k.glass.i.empty()) envBaker.rasterize(k.glass);
          far[i] = cook(k.mesh, 128);
        },
        pump);
    for (size_t i = 0; i < far.size(); i++)
      if (!far[i].i.empty()) tile[a + i]->far.commit(far[i]);
    show(.56f + .16f * std::min(n, a + PART) / n);
  }
  {
    std::vector<uint8_t> envL0, envL1;
    envBaker.finalize(envL0, envL1);
    R.uploadEnvMap(envL0, envL1);
  }
  workers = std::max(2, std::min(6, (int)std::thread::hardware_concurrency() - 3));
  for (int i = 0; i < workers; i++) pool.emplace_back([this] { run(); });
}
void World::init(const std::function<void(float)> &show) {  // show: told now and then how far it has come
  gMap.build();
  paintAtlasCpu();
  gAtlas.uploadGpu();
  show(.56f);
  initGeometry(show);
}
void World::stream(vec3 p, vec3 v, bool block, const std::function<void()> &pump) {
  for (;;) {
    std::vector<Tile *> want;
    int busy = 0;
    vec3 q = p + v * 1.6f;
    for (auto &t : tile) {
      if (t->kind == TK_WATER) continue;
      t->d = std::min(t->dist(p), t->dist(q));
      if (!block)
        for (auto focus : projectileFocus) t->d = std::min(t->d, t->dist(focus) + 65);
      if (dot(v, v) > 6400) t->d = std::min(t->d, t->dist(p + v * .8f));
      int s = t->state;
      if (s == Tile::QUEUED) busy++;
      if (s == Tile::LIVE) {
        const float dropR = t->pinned ? DROP_R_DAMAGED : DROP_R;
        const bool out = t->d > dropR && !hold;
        if (out != t->going) {
          t->going = out;
          t->swap = gTime - std::max(0.f, SWAP - (gTime - t->swap));
        }
        if (out && (block || gTime - t->swap >= SWAP)) {
          t->pinned = false;
          drop(*t);
        }
      }
      if (s == Tile::EMPTY && t->d < NEAR_R) want.push_back(t.get());
      if (s == Tile::BUILT || (s == Tile::QUEUED && t->d < 1)) {
      }
    }
    std::sort(want.begin(), want.end(), [](Tile *a, Tile *b) { return a->d < b->d; });
    {
      std::lock_guard<std::mutex> l(mx);
      for (Tile *t : want) {
        if (!block && busy >= workers + 1) break;
        t->state = Tile::QUEUED;
        jobs.push_back(t);
        busy++;
      }
    }
    cv.notify_all();
    int done = 0;
    bool gap = false;
    std::vector<Tile *> ready;
    for (auto &t : tile)
      if (t->state == Tile::BUILT) ready.push_back(t.get());
    std::sort(ready.begin(), ready.end(), [](Tile *a, Tile *b) { return a->d < b->d; });
    for (Tile *t : ready) {
      if (!block && done && t->d > 12) break;
      if (t->prepared != t->requested) {
        delete t->kit;
        t->kit = nullptr;
        t->state = Tile::EMPTY;
        continue;
      }
      commit(*t);
      if (!block) t->swap = gTime;
      done++;
    }
    for (auto &t : tile)
      if (t->state != Tile::LIVE && t->kind != TK_WATER) gap |= block ? t->d < NEAR_R : t->d < 1;
    if (!gap) return;
    if (pump) pump();
    std::this_thread::sleep_for(std::chrono::milliseconds(1));  // the ground under the player must exist before the next step
  }
}
// Light does not go through floors, and a place on the ground has room for few lamps: leave out those of the other storey, unless they shine down a stairwell nearby.
static bool metroLit(vec3 eye, vec3 lamp) {
  const float d = len(flat(lamp - eye));
  if (!metro::inside(eye)) return lamp.y > metro::MEZZ_Y && d < 30;
  return (eye.y > metro::MEZZ_Y) == (lamp.y > metro::MEZZ_Y) || d < 14;
}
// Hands this frame's static geometry and props to the renderer.
void World::draw(vec3 eye, vec3 fwd) {
  R.statics.clear();
  R.glassy.clear();
  R.fades.clear();
  R.beyond.clear();
  R.beyondGlass.clear();
  R.holes.clear();
  const metro::Layers see = metro::layers(eye);
  const bool below = metro::inside(eye);
  if (see.under && see.street) metro::holes(eye, R.holes);
  R.beyondShades = below;  // the houses stand between the sun and the stairs. Nothing below shades the street
  R.apart = metro::builtDefs().empty() ? nullptr : below ? +[](vec3 p) { return p.y > -1.5f && !metro::inside(p); } : +[](vec3 p) { return metro::inside(p); };
  for (auto &t : tile) {
    if (!(t->kind == TK_METRO ? see.under : see.street)) continue;
    if ((t->kind == TK_METRO) != below) {
      const bool live = t->state == Tile::LIVE;
      if (live || t->far.n) R.beyond.push_back(live ? &t->mesh : &t->far);
      if (live && t->glass.n) R.beyondGlass.push_back(&t->glass);
    } else if (t->state == Tile::LIVE) {
      R.statics.push_back(&t->mesh);
      if (float k = (gTime - t->swap) / SWAP; k < 1 && t->far.n) {
        k = t->going ? 1 - sat(k) : sat(k);
        R.fades.push_back({&t->mesh, k, false});
        R.fades.push_back({&t->far, k, true});
      }
      if (t->glass.n) R.glassy.push_back(&t->glass);
    } else if (t->far.n)
      R.statics.push_back(&t->far);
    if (t->state != Tile::LIVE) continue;
    if (!t->wrecks.empty())  // in a replay they stand until the moment they broke
      for (Fitting &f : t->fits)
        if (f.down && f.out != (gTime >= f.at)) showFit(*t, f, !f.out);
    const bool alwaysLit = t->kind == TK_TUNNEL || t->kind == TK_METRO;
    if (alwaysLit || gEnv.lamps())
      for (auto &l : t->lights) {
        const bool underground = alwaysLit || l.p.y < -1.5f;
        if (!underground && !gEnv.lamps()) continue;
        if (t->kind == TK_METRO && !metroLit(eye, l.p)) continue;
        if (len(l.p - eye) < l.r + 160) {
          R.light(l.p, l.c * (underground ? .82f : gEnv.night() * .5f), l.r, l.d, l.cone);
          R.lights.back().deep = t->kind == TK_METRO;
        }
      }
    for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
      const Prop &q = props[i];
      if (q.broken && gTime >= q.brokenAt) continue;
      vec3 d = q.p - eye;
      float L = len(d);
      const float maxD = (PROPS[q.kind].farDraw && PROPS[q.kind].h > 4.5f) ? 340.f : 210.f;
      if (L > maxD || (!PROPS[q.kind].farDraw && PROPS[q.kind].h < 1.6f && L > 110) || (dot(d, fwd) < -30)) continue;
      mat4 X = mAt(q.p, q.yaw);
      if (propMesh[q.kind].n) R.inst(&propMesh[q.kind], X);
      if (propGlass[q.kind].n) R.inst(&propGlass[q.kind], X);
      if (gEnv.lamps()) {
        if (q.kind == PR_LAMP) R.lamp(xform(X, {2.32f, 7.7f, 0}));
        else if (q.kind == PR_ROOF_POLE && L < 160) R.light(q.p + vec3{0, 5.7f, 0}, vec3{1.f, .92f, .78f} * (gEnv.night() * .5f), 18);
        else if (q.kind == PR_FLOOD_POLE && L < 180) R.light(q.p + vec3{0, 7.5f, 0}, vec3{1.f, .95f, .86f} * (gEnv.night() * .7f), 28);
        else if (q.kind == PR_PRECINCT_LAMP && L < 80) R.light(q.p + vec3{0, 2.85f, 0}, vec3{.22f, .95f, .76f} * (gEnv.night() * .6f), 10);
      }
    }
  }
  if (gEnv.lamps() && see.street)
    for (auto &e : emit)
      if (e.kind == 6) R.lamp(e.p);
  R.statVer = version * 4 + see.key();  // the shadow maps follow when a layer comes or goes
}
int Slots::take(int n) {
  if (n <= 0) return 0;
  for (auto &g : gap)
    if (g.second >= n) {
      int a = g.first;
      g.first += n;
      g.second -= n;
      return a;
    }
  int a = top;
  top += n;
  return a;
}
void Slots::give(int a, int n) {
  if (n <= 0) return;
  gap.push_back({a, n});
  std::sort(gap.begin(), gap.end());
  std::vector<std::pair<int, int>> o;
  for (auto &g : gap) {
    if (!g.second) continue;
    if (!o.empty() && o.back().first + o.back().second == g.first)
      o.back().second += g.second;
    else
      o.push_back(g);
  }
  if (!o.empty() && o.back().first + o.back().second == top) {
    top = o.back().first;
    o.pop_back();
  }
  gap.swap(o);
}
// After dark: pools of warm light under the lantern posts nearest the camera. The posts are baked into the tiles; each leaves an emitter of kind 5 at its bell.
void lanternLights(vec3 eye) {
  if (!gEnv.lamps()) return;
  std::vector<std::pair<float, vec3>> v;
  for (auto &e : W.emit)
    if (e.kind == 5) {
      float d = len(e.p - eye);
      if (d < 75) v.push_back({d, e.p});
    }
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && t->dist(eye) < 75)
      for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
        const Prop &q = W.props[i];
        if (q.kind != PR_LANTERN || q.broken) continue;
        vec3 p = q.p + vec3{0, 3.4f, 0};
        float d = len(p - eye);
        if (d < 75) v.push_back({d, p});
      }
  size_t n = std::min<size_t>(v.size(), 12);
  std::partial_sort(v.begin(), v.begin() + n, v.end(), [](auto &a, auto &b) { return a.first < b.first; });
  for (size_t i = 0; i < n; i++) R.light(v[i].second, vec3{1.f, .80f, .52f} * (2.2f * smooth(75, 55, v[i].first)), 13);
}
