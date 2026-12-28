#include "entities/outfit_art.inl"
// ---- the loaded city ---------------------------------------------------------
static void paintBikes();
extern void paintExtCarSigns();
static void paintPlaces();
enum TileKind { TK_BLOCK, TK_SHORE, TK_EAST, TK_PARK, TK_EDGE_N, TK_EDGE_S, TK_BRIDGE, TK_JERSEY, TK_AIRFIELD, TK_WATER, TK_TUNNEL };
struct Tile {
  enum State { EMPTY, QUEUED, BUILT, LIVE };
  int id = 0;
  TileKind kind = TK_BLOCK;
  int a = 0, b = 0;
  float x0 = 0, x1 = 0, z0 = 0, z1 = 0;
  std::atomic<int> state{EMPTY};  // a, b: which block, street or cell of its kind
  GpuMesh mesh, glass, far;
  Kit *kit = nullptr;
  Cooked cm, cg;
  int sol0 = 0, nsol = 0, rail0 = 0, nrail = 0, prop0 = 0, nprop = 0;
  std::vector<Emitter> emit;
  std::vector<Light> lights;
  vec4 fountain{0, 0, 0, 0};
  float d = 0, swap = -9;
  bool going = false;  // swap: when its near and far looks last changed places; going: on the way back to the far one
  bool pinned = false; // held live up to DROP_R_DAMAGED while active destruction/broken rooftop props remain in view
  DamageSnapshot damage;
  int requested = 0, applied = 0, prepared = 0;
  float dist(vec3 p) const {
    // The eastern Jersey cells also build the export yard & south port refinery wharf beyond their terrain grid.
    const float east = kind == TK_JERSEY && a == 3 && z0 < OIL_Z1 && z1 > YARD_Z0 ? YARD_X : x1;
    float dx = std::max({x0 - p.x, 0.f, p.x - east}), dz = std::max({z0 - p.z, 0.f, p.z - z1});
    return sqrtf(dx * dx + dz * dz);
  }
};
// Hands out runs of consecutive slots, so indices into the shared arrays stay valid while a tile is loaded.
struct Slots {
  std::vector<std::pair<int, int>> gap;
  int top = 0;
  int take(int n) {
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
  void give(int a, int n) {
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
};

#include "fracture_geometry.inl"

struct World {
  static constexpr float GC = 8, PAD = 1.3f, NEAR_R = 150, DROP_R = 230, DROP_R_DAMAGED = 420, SWAP = .7f;
  static const int GX = 512 + NJ_EXTENSION / 8, GZ = 345 + (NORTH_EXTENSION + SOUTH_EXTENSION) / 8;  // collision cells; NEAR_R: tiles closer than this are built in full, and dropped beyond DROP_R; SWAP: seconds in which
                                        // one look melts into the other
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Prop> props;
  std::vector<Emitter> emit;
  Slots sSol, sRail, sProp;
  std::vector<std::vector<int>> cell, rcell;
  mutable std::vector<uint32_t> mark;
  mutable uint32_t stamp = 0;
  std::vector<std::unique_ptr<Tile>> tile;
  vec3 fountain{-17, 0, 18.5f};
  float fountainR = 3.7f, fountainY = .42f;
  int version = 0;
  GpuMesh propMesh[PR_COUNT], propGlass[PR_COUNT];
  Kit proto[PR_COUNT];
  int live = 0;  // version changes whenever the loaded set does

  // ---- queries. Indices into sol, rails and props stay valid while their tile is loaded ----
  static int cx(float x) { return std::max(0, std::min(GX - 1, (int)floorf((x + 2060 + NJ_EXTENSION) / GC))); }
  static int cz(float z) { return std::max(0, std::min(GZ - 1, (int)floorf((z + 1520 + NORTH_EXTENSION) / GC))); }
  // Calls fn(index, solid) for every solid whose footprint may come within r of (x, z); fn returns true to stop.
  template <class F>
  void near(float x, float z, float r, F &&fn) const {
    if (r <= PAD) {
      for (int i : cell[cz(z) * GX + cx(x)])
        if (fn(i, sol[i])) return;
      return;
    }
    stamp++;
    int a0 = cx(x - r), a1 = cx(x + r), b0 = cz(z - r), b1 = cz(z + r);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i : cell[b * GX + a])
          if (mark[i] != stamp) {
            mark[i] = stamp;
            if (fn(i, sol[i])) return;
          }
  }
  template <class F>
  void railsNear(float x, float z, float r, F &&fn) const {  // fn(index, rail)
    std::vector<int> seen;
    int a0 = cx(x - r), a1 = cx(x + r), b0 = cz(z - r), b1 = cz(z + r);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i : rcell[b * GX + a])
          if (std::find(seen.begin(), seen.end(), i) == seen.end()) {
            seen.push_back(i);
            fn(i, rails[i]);
          }
  }
  std::vector<int> list(vec3 p, float r) const {
    std::vector<int> o;
    near(p.x, p.z, r, [&](int i, const Solid &) {
      o.push_back(i);
      return false;
    });
    return o;
  }
  std::vector<int> railList(vec3 p, float r) const {
    std::vector<int> o;
    railsNear(p.x, p.z, r, [&](int i, const Rail &) { o.push_back(i); });
    return o;
  }
  // The highest surface at (x, z) that is not above yMax; the land itself when nothing stands there.
  Ground ground(float x, float z, float yMax) const {
    float ty = terrainY(x, z);
    bool cut = inTunnelOpenCut(x, z) || (ty > yMax && inUnderRiverTunnel({x, yMax, z}));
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
  bool cone(const Solid &s) const {
    return s.prop >= 0 && props[s.prop].kind == PR_CONE;
  }  // only cars feel traffic cones; whoever walks or rolls into one kicks it over
  // Push a vertical capsule out of anything taller than a step. Returns the summed push direction. r up to 1.3 m.
  bool collide(vec3 &p, float r, float step, float height, vec3 &nOut, int ignore = -1, int *who = nullptr) const {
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
  float ray(vec3 o, vec3 d, float maxT, bool all = false,
            int *who = nullptr) const {  // distance to the first solid along a ray; thin things only when all is set. The land is not included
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
  float sight(vec3 o, vec3 d, float maxT, bool all = false) const {
    float t = ray(o, d, maxT, all);
    if (d.y > -.02f && terrainFlat(o.x, o.z) && terrainFlat(o.x + d.x * t, o.z + d.z * t)) return t;
    for (float s = 0; s < t; s += std::max(.5f, t / 40)) {
      vec3 p = o + d * s;
      if (!inUnderRiverTunnel(p) && !inTunnelOpenCut(p.x, p.z) && p.y < terrainY(p.x, p.z)) return s;
    }
    return t;
  }
  bool clear(vec3 a, vec3 b) const {
    vec3 e = b - a;
    float L = len(e);
    return L < .01f || ray(a, e / L, L) >= L - .02f;
  }

  // ---- props ----
  // Takes a broken prop out of the world; whoever knocked it down spawns the flying piece.
  void breakProp(int i) {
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
  static void place(const Kit &k, const Prop &q, std::vector<Solid> &so, std::vector<Rail> &ra,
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
  void addTile(TileKind k, int a, int b, float x0, float x1, float z0, float z1) {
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
  void listTiles() {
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
  }
  static void buildNear(const Tile &t, Kit &k) {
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
      default:
        break;
    }
    k.edges();
    k.settle();
    Fracture::tag(t, k);
  }
  static void buildFar(const Tile &t, Kit &k, const DamageSnapshot *mask = nullptr) {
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
      case TK_WATER:
        k.waterFar();
        break;
    }
    if (mask) Fracture::apply(k, *mask, ranges, true);
  }
  // A finished tile with the solids and edges of its props.
  Kit *assemble(const Tile &t, const DamageSnapshot *mask = nullptr, int after = 0, std::vector<Fracture::Skin> *skins = nullptr) const {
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
  void prepare(Tile &t, const DamageSnapshot *mask = nullptr) const {
    Kit *k = assemble(t, mask);
    t.cm = cook(k->mesh, 16);
    t.cg = cook(k->glass, 32);
    k->mesh = Mesh();
    k->glass = Mesh();
    t.kit = k;
    t.state = Tile::BUILT;
  }
  void commit(Tile &t) {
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
    if (len(vec3{k.fountain.x, 0, k.fountain.z}) > 0) {
    }
    t.mesh.commit(t.cm);
    t.glass.commit(t.cg);
    t.cm = Cooked();
    t.cg = Cooked();
    delete t.kit;
    t.kit = nullptr;
    t.state = Tile::LIVE;
    t.going = false;
    t.swap = -9;
    live++;
    relist();
    version++;
  }
  template <class F>
  static void eachCellOf(const Rail &r, std::vector<std::vector<int>> &g, F &&f) {
    int last = -1;
    for (float s = 0;; s += GC * .45f) {
      vec3 p = r.at(std::min(s, r.total));
      int c = cz(p.z) * GX + cx(p.x);
      if (c != last) f(g[c]);
      last = c;
      if (s >= r.total) break;
    }
  }
  template <class F>
  void eachCell(const Rail &r, F &&f) {
    eachCellOf(r, rcell, f);
  }
  void drop(Tile &t) {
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
    t.state = Tile::EMPTY;
    live--;
    relist();
    version++;
  }
  int addDynSolid(const Solid &s) {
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
  void updateDynSolid(int id, const Solid &s) {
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
  void relist() {
    emit.clear();
    for (auto &t : tile)
      if (t->state == Tile::LIVE) emit.insert(emit.end(), t->emit.begin(), t->emit.end());
  }

  // ---- async collapse & far-skyline rebuilds ----
  struct RebuildJob {
    int tileId, revision, after;
    DamageSnapshot mask;
  };
  struct RebuildResult {
    int tileId = -1, revision = 0;
    std::unique_ptr<Kit> kit;
    Cooked cm, cg, cf;
    std::vector<Fracture::Skin> skins;
  };
  std::deque<RebuildJob> rebuildJobs;
  std::deque<RebuildResult> rebuildDone;

  Tile *findBlockTile(int blockId) {
    for (auto &t : tile)
      if (t->kind == TK_BLOCK && t->a == blockId) return t.get();
    return nullptr;
  }
  void enqueueRebuild(Tile &t, const DamageSnapshot &mask, int revision) {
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
  bool popRebuild(RebuildResult &out) {
    std::lock_guard<std::mutex> l(mx);
    if (rebuildDone.empty()) return false;
    out = std::move(rebuildDone.front());
    rebuildDone.pop_front();
    return true;
  }
  void processRebuildJob(const RebuildJob &job) {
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
  void applyTileRebuild(RebuildResult &res) {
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

  // ---- workers ----
  bool hold = false;
  std::vector<std::thread> pool;
  std::mutex mx;
  std::condition_variable cv;
  std::deque<Tile *> jobs;
  bool stop = false;
  int workers = 1;
  void run() {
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
  void shut() {
    {
      std::lock_guard<std::mutex> l(mx);
      stop = true;
    }
    cv.notify_all();
    for (auto &t : pool) t.join();
    pool.clear();
  }
  ~World() { shut(); }  // whichever way the program ends
  template <class F>
  static void parallel(int n, F &&f) {
    int k = std::max(1, (int)std::thread::hardware_concurrency());
    std::atomic<int> at{0};
    std::vector<std::thread> v;
    for (int i = 0; i < k; i++)
      v.emplace_back([&] {
        for (int j; (j = at++) < n;) f(j);
      });
    for (auto &t : v) t.join();
  }
  template <class F>
  static void parallelPump(int n, F &&f, const std::function<void()> &pump) {
    if (!pump) {
      parallel(n, std::forward<F>(f));
      return;
    }
    int k = std::max(1, (int)std::thread::hardware_concurrency());
    std::atomic<int> at{0}, left{k};
    std::mutex m;
    std::condition_variable cvDone;
    std::vector<std::thread> v;
    for (int i = 0; i < k; i++)
      v.emplace_back([&] {
        for (int j; (j = at++) < n;) f(j);
        if (--left == 0) {
          std::lock_guard<std::mutex> lk(m);
          cvDone.notify_one();
        }
      });
    {
      std::unique_lock<std::mutex> lk(m);
      while (left.load() > 0) {
        cvDone.wait_for(lk, std::chrono::milliseconds(16));
        lk.unlock();
        pump();
        lk.lock();
      }
    }
    for (auto &t : v) t.join();
  }

  static void paintAtlasCpu() {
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
        case 11: paintPlaces(); break;
      }
    });
    Outfits::paintGear();
    gAtlas.unpremultiplyCpu();
  }

  void initGeometry(const std::function<void(float)> &show, const std::function<void()> &pump = nullptr) {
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

  void init(const std::function<void(float)> &show) {  // show: told now and then how far it has come
    gMap.build();
    paintAtlasCpu();
    gAtlas.uploadGpu();
    show(.56f);
    initGeometry(show);
  }
  // Keeps the right tiles loaded around p; v lets it look ahead. Call once per frame. With block set it finishes everything in range before returning.
  std::vector<vec3> projectileFocus;
  void stream(vec3 p, vec3 v, bool block = false, const std::function<void()> &pump = nullptr) {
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
  // Hands this frame's static geometry and props to the renderer.
  void draw(vec3 eye, vec3 fwd) {
    R.statics.clear();
    R.glassy.clear();
    R.fades.clear();
    for (auto &t : tile) {
      if (t->state == Tile::LIVE) {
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
      const bool alwaysLit = t->kind == TK_TUNNEL;
      if (alwaysLit || gEnv.lamps())
        for (auto &l : t->lights) {
          const bool underground = alwaysLit || l.p.y < -1.5f;
          if (!underground && !gEnv.lamps()) continue;
          if (len(l.p - eye) < l.r + 160) R.light(l.p, l.c * (underground ? .82f : gEnv.night() * .5f), l.r, l.d, l.cone);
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
    if (gEnv.lamps())
      for (auto &e : emit)
        if (e.kind == 6) R.lamp(e.p);
    R.statVer = version;
  }
};
static World W;
// ---- what just happened ------------------------------------------------------
// Systems tell each other things through this list. Events raised during one tick can be read by everyone until the end of the next.
enum EvType {
  EV_CRASH,
  EV_PED_HIT,
  EV_PED_SCARED,
  EV_SHOT,
  EV_PUNCH,
  EV_JACK,
  EV_ENTER,
  EV_EXIT,
  EV_HORN,
  EV_PROP,
  EV_WRECKED,
  EV_EXPLODE,
  EV_TRICK,
  EV_BAIL,
  EV_WASTED,
  EV_BUSTED,
  EV_SPLASH,
  EV_NEARMISS,
  EV_AIR,
  EV_CASH,
  EV_COP_HIT,
  EV_COLLAPSE,
  EV_HELI_HIT
};
struct Event {
  int type;
  vec3 p;
  float mag;
  int who, by;
};  // who: vehicle, pedestrian or prop index; by: 0 the player, -1 nobody in particular, else a DriverKind. mag: closing speed, points, seconds or dollars as
    // fits the type
struct EventBus {
  std::vector<Event> now, last;
  void push(int t, vec3 p, float mag = 0, int who = -1, int by = -1) {
    if (now.size() < 256) now.push_back({t, p, mag, who, by});
  }
  void flip() {
    last.swap(now);
    now.clear();
  }
};  // read `last`
static EventBus gEvents;

// After dark: pools of warm light under the lantern posts nearest the camera. The posts are baked into the tiles; each leaves an emitter of kind 5 at its bell.
static void lanternLights(vec3 eye) {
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
