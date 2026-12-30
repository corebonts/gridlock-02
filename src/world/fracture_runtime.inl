// Included inside DestructionMgr. Geometry is worker-owned until the main
// thread swaps the whole tile and releases its pieces together.
std::vector<Fracture::Structure> structures;
std::vector<Fracture::Piece> pieces;
std::vector<int> dirtyTiles;
std::vector<int> ownedTiles;  // where the damage is the player's doing
bool owned(int tile) const { return std::find(ownedTiles.begin(), ownedTiles.end(), tile) != ownedTiles.end(); }
void own(int tile, int by) {
  if (by != DR_NONE && !owned(tile)) ownedTiles.push_back(tile);
}
int serial = 0;
void dirty(int tile) {
  if (std::find(dirtyTiles.begin(), dirtyTiles.end(), tile) == dirtyTiles.end()) dirtyTiles.push_back(tile);
}
void publish() {
  // Let an in-flight cut become visible even under a sustained barrage.
  // Accumulate subsequent changes in one snapshot for the following swap.
  size_t pending = 0;
  for (int id : dirtyTiles) {
    auto &tile = *W.tile[id];
    if (tile.requested != tile.applied && std::any_of(structures.begin(), structures.end(), [&](const auto &s) { return s.tile == id && !s.cuts.empty(); })) {
      dirtyTiles[pending++] = id;
      continue;
    }
    DamageSnapshot m;
    for (auto &s : structures)
      if (s.tile == id) m.cuts.insert(m.cuts.end(), s.cuts.begin(), s.cuts.end());
    std::sort(m.cuts.begin(), m.cuts.end(), [](auto &a, auto &b) { return a.id < b.id; });
    W.enqueueRebuild(*W.tile[id], m, ++serial);
  }
  dirtyTiles.resize(pending);
}
Fracture::Structure *findStructure(int tile, int key) {
  for (auto &s : structures)
    if (s.tile == tile && s.key == key) return &s;
  return nullptr;
}
void bridgeStrike(Tile &t, vec3 p, float power) {
  if (power < .95f || fabsf(p.z - BR_Z) > 15.3f + power * 2 || (fabsf(p.z - BR_Z) < BR_HW - 3.f * power && p.y < bridgeY(p.x) + 4)) return;
  float side = sgn(p.z - BR_Z), x = clampf(p.x, t.x0 + .01f, t.x1 - .01f);
  if (x > -196.f || fabsf(x - BR_TOWER_E) < 15 || fabsf(x - BR_TOWER_W) < 15 || fabsf(x - Kit::CAB_W) < 14 || fabsf(x - Kit::CAB_E) < 14 ||
      (x >= -590 && x <= -534))
    return;
  float right = t.x1 - 10 * floorf((t.x1 - x) / 10), left = std::max(t.x0, right - 10);
  float yl = bridgeY(left), yr = bridgeY(right), y = bridgeY(x);
  float top = x > BR_X1 ? y + 8.f : std::min(Kit::cableY(left), Kit::cableY(right)) - 1.6f;
  bool overhead = p.y > y + 3 && fabsf(p.z - BR_Z) < BR_HW + 1;
  if (overhead) {
    bool gantry = false;
    for (float gx : {-300.f, -640.f, -1000.f, -1330.f})
      if (fabsf(gx - x) < 2) {
        left = gx - 1.8f;
        right = gx + 1.8f;
        gantry = true;
      }
    if (!gantry || p.y > y + 11) return;
  }
  if (p.y < y - 11 || (!overhead && p.y > top + 1)) return;
  int key = 100 + (int)roundf((t.x1 - right) / 10) * 3 + (overhead ? 2 : side > 0 ? 1 : 0);
  if (findStructure(t.id, key)) return;
  FractureCut c;
  c.id = ++serial;
  c.structure = key;
  c.bridge = true;
  float a = BR_Z + side * 10.31f, b = BR_Z + side * 15.3f;
  if (overhead) {
    a = BR_Z - BR_OUT;
    b = BR_Z + BR_OUT;
  }
  if (a > b) std::swap(a, b);
  c.lo.y = overhead ? y + 4.f : std::min(yl, yr) - 7.9f;
  c.hi.y = overhead ? y + 11 : std::max(y + 1.6f, std::min(top, std::max(y + 6.f, p.y + 1.f)));
  c.footprint({left, a}, {right, a}, {right, b}, {left, b});
  c.kick = {0, .6f, side * 3};
  structures.emplace_back();
  auto &s = structures.back();
  s.tile = t.id;
  s.key = key;
  s.lo = c.lo;
  s.hi = c.hi;
  s.landmark = true;
  s.touchedAt = gTime;
  s.cuts.push_back(c);
  dirty(t.id);
  pinNear(p);
  noteMayhem(45000);
}
void strike(vec3 p, vec3 out, float power, int direct = -1, int by = DR_PLAYER) {
  float range = std::max(2.f, power * 3.4f);
  if (fabsf(p.z - BR_Z) < 22 && p.x < BR_X0 && p.x > BR_X2) {
    for (auto &t : W.tile)
      if (t->kind == TK_BRIDGE && t->state == Tile::LIVE && p.x >= t->x0 && p.x < t->x1) {
        own(t->id, by);
        bridgeStrike(*t, p, power);
      }
  }
  std::vector<std::pair<int, int>> seen;
  auto apply = [&](int si) {
    if (si < 0 || si >= (int)W.sol.size()) return;
    const Solid &s = W.sol[si];
    if (s.structure < 0 || p.y < s.y0 - range || p.y > s.yb + range) return;
    float u, v;
    if (!s.local(p.x, p.z, u, v, range)) return;
    for (auto &tp : W.tile) {
      Tile &t = *tp;
      if (t.state != Tile::LIVE || si < t.sol0 || si >= t.sol0 + t.nsol) continue;
      auto id = std::make_pair(t.id, s.structure);
      if (std::find(seen.begin(), seen.end(), id) != seen.end()) return;
      seen.push_back(id);
      auto *model = findStructure(t.id, s.structure);
      if (!model) {
        if (std::count_if(structures.begin(), structures.end(), [](auto &s) { return !s.bays.empty(); }) >= MAX_LOTS) return;
        structures.emplace_back();
        model = &structures.back();
        model->init(t, s, W.sol);
      }
      model->touchedAt = gTime;
      own(t.id, by);
      int before = serial;
      model->strike(p, out, power, serial);
      if (serial != before) {
        dirty(t.id);
        pinNear(p);
        sfxAt(SX_CREAK, p, .85f, r.r(.88f, 1.08f));
      }
      return;
    }
  };
  apply(direct);
  W.near(p.x, p.z, range, [&](int si, const Solid &) {
    apply(si);
    return false;
  });
}
void stress() {
  for (auto &s : structures) {
    if (s.bays.empty() || s.collapsed || s.nextSolve < 0 || s.nextSolve > gTime) continue;
    int before = serial;
    bool active = s.solve(serial, .05f);
    s.nextSolve = active ? gTime + .05f : -1;
    if (serial != before) {
      dirty(s.tile);
      s.touchedAt = gTime;
      auto &c = s.cuts.back();
      vec3 p = (c.lo + c.hi) * .5f;
      if (gTime - s.lastEvent > 1.f) {
        s.lastEvent = gTime;
        sfxAt(SX_COLLAPSE, p, 1.f, r.r(.85f, 1.05f));
        // One replay beat for a substantial failure. Individual bending
        // connections still make noise but should not evict the launch.
        if (serial - before >= 5 || s.remaining == 0) {
          float low = p.y, high = p.y;
          for (auto it = s.cuts.rbegin(); it != s.cuts.rend() && it->id > before; it++) {
            low = std::min(low, it->lo.y);
            high = std::max(high, it->hi.y);
          }
          gEvents.push(EV_COLLAPSE, {p.x, (low + high) * .5f, p.z}, std::max(5.f, high - low), s.tile, 0);
        }
      }
    }
    if (!s.remaining && !s.landmark && !s.cuts.empty()) {
      s.collapsed = true;
      noteMayhem(2400000L + (long)((s.hi.y - s.lo.y) * 165000), true);
    }
  }
}
static constexpr int MAX_PIECES = 384;
int bodyLimit() const { return R.lite ? RUBBLE_LITE_N : RUBBLE_N; }
void spawnPiece(const FractureCut &c, int tile, Mesh &m, bool synthetic, float density, bool falling = false) {
  if (m.i.empty()) return;
  vec3 lo{1e6f, 1e6f, 1e6f}, hi = -lo;
  for (auto &v : m.v) {
    lo = {std::min(v.p.x, lo.x), std::min(v.p.y, lo.y), std::min(v.p.z, lo.z)};
    hi = {std::max(v.p.x, hi.x), std::max(v.p.y, hi.y), std::max(v.p.z, hi.z)};
  }
  if (synthetic && len(hi - lo) < .35f) return;
  // Retain a replay window where possible. New live impacts take priority.
  if (pieces.size() >= MAX_PIECES) {
    auto it = std::find_if(pieces.begin(), pieces.end(), [](auto &a) { return !a.live(); });
    if (it == pieces.end()) return;
    it->mesh.free();
    pieces.erase(it);
  }
  pieces.emplace_back();
  auto &a = pieces.back();
  a.id = c.id;
  a.tile = tile;
  a.structure = c.structure;
  a.birth = gTime;
  a.active = !falling;
  a.falling = falling;
  a.synthetic = synthetic;
  a.p = (lo + hi) * .5f;
  a.h = (hi - lo) * .45f;
  a.h = {std::max(.08f, a.h.x), std::max(.08f, a.h.y), std::max(.08f, a.h.z)};
  a.mass = clampf(density * 8 * a.h.x * a.h.y * a.h.z, 35, 8000);
  vec3 h = a.h * a.h;
  a.invI = vec3{1 / (h.y + h.z), 1 / (h.x + h.z), 1 / (h.x + h.y)} * (3 / a.mass);
  for (auto &v : m.v) v.p -= a.p;
  a.mesh.upload(m, true);
  a.v = c.kick + r.dir() * .65f;
  a.w = r.dir() * (1.3f / std::max(1.f, len(a.h)));
  a.sample(gTime);
}
void release(const FractureCut &c, int tile, Mesh &skin) {
  vec3 center = (c.hi + c.lo) * .5f;
  // Split the actual clipped skin by wall direction. A corner peels away
  // as two differently rotating panels, never as a textured solid cube.
  // An oblique crack through the facing gives brick and window panels
  // separate centres of mass. Interpolate the original UVs at the seam.
  Mesh faces[9];
  Rng crack(c.id * 923 + 7);
  vec3 plane = {crack.r(-.85f, .85f), 1, crack.r(-.85f, .85f)};
  for (size_t j = 0; j < skin.i.size(); j += 3) {
    Vtx tri[] = {skin.v[skin.i[j]], skin.v[skin.i[j + 1]], skin.v[skin.i[j + 2]]};
    auto n = tri[0].n;
    int face = fabsf(n.y) > .65f ? 4 : fabsf(n.x) > fabsf(n.z) ? (n.x > 0 ? 1 : 0) : (n.z > 0 ? 3 : 2);
    if (face == 4 || c.bridge) {
      Fracture::fan(faces[face], tri, 3);
      continue;
    }
    Vtx upper[4], lower[4];
    int u = 0, l = 0;
    bool below = false;
    for (int k = 0; k < 3; k++) {
      auto &a = tri[k], &b = tri[(k + 1) % 3];
      float da = dot(a.p - center, plane), db = dot(b.p - center, plane);
      below |= da < 0;
      if (da >= 0) upper[u++] = a;
      if (da <= 0) lower[l++] = a;
      if (da * db < 0) upper[u++] = lower[l++] = Fracture::interpolate(a, b, da / (da - db));
    }
    Fracture::fan(faces[face], upper, u);
    if (below) Fracture::fan(faces[face + 5], lower, l);
  }
  for (auto &m : faces) spawnPiece(c, tile, m, false, c.bridge ? 180 : 450);
  if (!c.bridge) {
    Mesh slab;
    MB b(&slab);
    b.st = S(0x827b71, M_STONE, .94f);
    vec3 h = (c.hi - c.lo) * .36f;
    vec3 floor{center.x, c.hi.y - .29f, center.z}, rise{0, .23f, 0};
    // A fractured plate follows the skewed perimeter of this bay.
    vec3 rim[4];
    for (int j = 0; j < 4; j++) rim[j] = lerp(floor, vec3{c.corners[j].x, floor.y, c.corners[j].y}, .84f);
    b.quad(rim[3], rim[2], rim[1], rim[0]);
    b.quad(rim[0] - rise, rim[1] - rise, rim[2] - rise, rim[3] - rise);
    for (int j = 0; j < 4; j++) {
      int n = (j + 1) % 4;
      b.quad(rim[j] - rise, rim[j], rim[n], rim[n] - rise);
    }

    spawnPiece(c, tile, slab, true, 2000);
    Mesh column;
    MB post(&column);
    post.st = S(0x53483c, M_METAL, .64f);
    post.box(center, {.12f, h.y, .13f});
    spawnPiece(c, tile, column, true, 3100);
    Mesh beam;
    MB girder(&beam);
    girder.st = S(0x493f3b, M_METAL, .7f);
    girder.box(floor - vec3{0, .32f, 0}, {h.x, .14f, .08f});
    spawnPiece(c, tile, beam, true, 2600);
    size_t plate = pieces.size();
    while (plate > 0 && pieces[plate - 1].id == c.id && pieces[plate - 1].synthetic) --plate;
    for (size_t j = plate + 1; j < pieces.size(); j++) pieces[j].join(pieces[plate]);
  }
  fx.smoke(center, {0, 1, 0}, 2.4f, 1, 4);
}
// Keep the full clipped surface even when the rigid-body pool is busy.
// Split overflow along its longest axis into spatially local falling groups.
// Each group costs one draw and one swept ground query, no pair solver.
struct Panel {
  const FractureCut *cut;
  Mesh *mesh;
  vec3 center;
};
void dropGroups(int tile, Panel *panels, int count, int groups) {
  if (!count) return;
  if (groups > 1) {
    Fracture::Box bounds;
    for (int i = 0; i < count; ++i) bounds.add(panels[i].center);
    vec3 d = bounds.hi - bounds.lo;
    vec3 axis = d.y > d.x && d.y > d.z ? vec3{0, 1, 0} : d.x > d.z ? vec3{1, 0, 0} : vec3{0, 0, 1};
    int mid = count / 2;
    std::nth_element(panels, panels + mid, panels + count, [&](const Panel &a, const Panel &b) { return dot(a.center, axis) < dot(b.center, axis); });
    dropGroups(tile, panels, mid, groups / 2);
    dropGroups(tile, panels + mid, count - mid, groups - groups / 2);
    return;
  }
  Mesh &group = *panels[0].mesh;
  for (int i = 1; i < count; ++i) {
    Mesh &m = *panels[i].mesh;
    uint32_t base = group.v.size();
    group.v.insert(group.v.end(), m.v.begin(), m.v.end());
    for (auto index : m.i) group.i.push_back(base + index);
  }
  spawnPiece(*panels[0].cut, tile, group, false, 350, true);
}
void pollRebuilds() {
  World::RebuildResult res;
  while (true) {
    int spare = bodyLimit(), groups = 0;
    for (const auto &a : pieces) {
      spare -= a.active;
      groups += a.falling;
    }
    // Leave the previous tile visible if even the lightweight pool is full.
    if (groups >= bodyLimit() || !W.popRebuild(res)) break;
    Tile &t = *W.tile[res.tileId];
    if (res.revision != t.requested) continue;
    // Resolve instances against the live tile before its prop slots change.
    // Already shattered props must never reappear on a later roof failure.
    if (t.state == Tile::LIVE) {
      for (auto &skin : res.skins) {
        if (skin.propKind < 0) continue;
        for (int j = t.prop0; j < t.prop0 + t.nprop; ++j) {
          const Prop &q = W.props[j];
          if (q.kind != skin.propKind || q.broken || len(q.p - skin.anchor) > .01f) continue;
          skin.mesh = W.proto[q.kind].mesh;
          mat4 transform = mAt(q.p, q.yaw);
          for (auto &v : skin.mesh.v) {
            v.p = xform(transform, v.p);
            v.n = xdir(transform, v.n);
          }
          break;
        }
      }
    }
    W.applyTileRebuild(res);
    if (t.state != Tile::LIVE || res.skins.empty()) continue;
    // A settled fragment may have lost the ledge it came to rest on.
    for (auto &bit : rubble)
      if (bit.on && bit.still && t.dist(bit.c) < 2) {
        bit.still = false;
        bit.rest = 0;
      }
    // Count only detached bays. Reserve the worst case of nine wall faces
    // and three framing members before choosing the detailed path.
    int bays = 0, walls = 0, fixtures = 0;
    for (auto &skin : res.skins) {
      bays += !skin.fixture;
      if (!skin.mesh.i.empty()) {
        if (skin.fixture) ++fixtures;
        else ++walls;
      }
    }
    noteMayhem(12500L * bays);
    bool detailed = bays * 12 + fixtures <= spare;
    std::vector<Panel> overflow;
    const auto &cuts = t.damage.cuts;
    // Keep fixtures whole. Spread remaining physical bodies across the
    // exposed storeys and give every other panel to a falling group.
    int wallBudget = std::clamp(spare - fixtures, 0, walls);
    int share = 0, physical = 0;
    for (bool fixture : {true, false}) {
      for (auto &skin : res.skins) {
        if (skin.fixture != fixture || (skin.mesh.i.empty() && (!detailed || fixture))) continue;
        auto c = std::lower_bound(cuts.begin(), cuts.end(), skin.id, [](const auto &c, int id) { return c.id < id; });
        if (c == cuts.end() || c->id != skin.id) continue;
        vec3 center = (c->hi + c->lo) * .5f;
        if (detailed && !fixture) {
          release(*c, t.id, skin.mesh);
          continue;
        }
        if (!fixture) share += wallBudget;
        if (spare > 0 && (fixture || share >= walls)) {
          if (!fixture) share -= walls;
          spawnPiece(*c, t.id, skin.mesh, false, 350);
          --spare;
          if (physical++ % 5 == 0) fx.smoke(center, {0, 1, 0}, 2.4f, 1, 4);
        } else
          overflow.push_back({&*c, &skin.mesh, center});
      }
    }
    int budget = std::max(1, (bodyLimit() - groups) / 3);
    dropGroups(t.id, overflow.data(), overflow.size(), std::min(budget, (int)overflow.size()));
  }
}
static bool clearRoute(vec3 p) {
  if (gMap.nearest(p, nullptr, {}, true, 4.7f) >= 0) return true;
  if (p.x < BR_X0 && p.x > BR_X2 && fabsf(p.z - BR_Z) < BR_OUT + 3) return true;
  for (vec3 field : AIRFIELD)
    if (fabsf(p.x - field.x) < 50 && fabsf(p.z - field.z) < 190) return true;
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && t->kind == TK_BLOCK && t->dist(p) < 2) {
      const Block &b = gMap.block[t->a];
      if (b.special != BK_CITY || p.x < b.x0 + 5 || p.x > b.x1 - 5 || p.z < b.z0 + 5 || p.z > b.z1 - 5) return true;
    }
  return false;
}
void stepPieces(float dt) {
  int impactBudget = 3;
  Fracture::Piece *plate = nullptr;
  for (auto &a : pieces) {
    if (!a.synthetic) continue;
    if (!plate || plate->id != a.id)
      plate = &a;
    else if (a.connected)
      a.joint(*plate, dt);
  }
  for (auto &a : pieces) {
    if (!a.live()) continue;
    a.v.y -= 9.81f * dt;
    a.p += a.v * dt;
    if (len(a.w) > .001f) a.q = qnorm(qmul(qaxis(norm(a.w), len(a.w) * dt), a.q));
    if (a.falling) {
      float bottom = a.p.y - a.h.y;
      float ground = W.ground(a.p.x, a.p.z, bottom - a.v.y * dt + .08f).y;
      a.sample(gTime);
      if (bottom <= ground && a.v.y < 0) {
        a.end = gTime;
        a.falling = false;
        vec3 at{a.p.x, ground, a.p.z};
        fx.smoke(at, {0, 1, 0}, 3.f, 1.4f, 4);
        if (a.mass > 110) addRubbleMound(at, {.57f, .51f, .46f}, 1.3f);
      }
      continue;
    }
    float peak = 0;
    int solid = -1;
    vec3 hit{}, normal{};
    bool resting = false;
    for (int k = 0; k < 8; k++) {
      vec3 v = a.p + qrot(a.q, a.h * vec3{k & 1 ? 1.f : -1.f, k & 2 ? 1.f : -1.f, k & 4 ? 1.f : -1.f});
      // A single broad-phase walk handles the ground and wall contacts.
      // Reject other storeys before evaluating convex footprint planes.
      float floor = terrainY(v.x, v.z), depth = -1;
      int si = -1;
      vec3 n;
      W.near(v.x, v.z, .045f, [&](int id, const Solid &s) {
        if (s.y0 > v.y + .85f || std::max(s.ya, s.yb) < v.y || W.cone(s)) return false;
        float u, z;
        if (!s.local(v.x, v.z, u, z, .045f)) return false;
        float slope = 0, top = s.top(u, &slope);
        if (top <= v.y + .85f) {
          if (top >= v.y && top > floor && s.local(v.x, v.z, u, z)) {
            floor = top;
            si = id;
            n = norm(vec3{-slope * s.cs, 1, -slope * s.sn});
          }
        } else if (floor < v.y && s.y0 <= v.y + .02f) {
          vec2 offset;
          if (s.push(v.x, v.z, .045f, offset) && len(offset) > depth) {
            n = norm(vec3{offset.x, 0, offset.y});
            depth = std::min(.12f, len(offset));
            si = id;
          }
        }
        return false;
      });
      if (floor >= v.y) {
        resting = true;
        depth = floor - v.y;
        if (si < 0) n = terrainN(v.x, v.z);
      } else if (depth < 0)
        continue;
      float impulse = a.contact(v, n, depth);
      if (impulse > peak) {
        peak = impulse;
        hit = v;
        solid = si;
        normal = n;
      }
    }
    for (auto &b : pieces) {
      if (&a == &b) break;
      if (b.active && !(a.connected && b.id == a.id)) a.pair(b);
    }
    if (!hero.riding() && gTime - a.hitTime > .25f) {
      vec3 p = hero.p + vec3{0, .9f, 0}, d = a.closest(p) - p;
      if (len(d) < .62f && len(a.v - hero.v) > 2.4f) {
        hero.hurt(sat(len(a.v - hero.v) * a.mass / 32000));
        a.hitTime = gTime;
        a.contact(p, norm(a.p - p), .1f);
      }
    }
    for (auto &car : cars.v) {
      if (!car.on || car.wrecked || len(car.p - a.p) > len(a.h) + len(car.s().half) + 3) continue;
      vec3 point = a.closest(car.cg()), l = car.local(point) - vec3{0, car.s().cy, 0}, h = car.s().half;
      if (fabsf(l.x) > h.x || fabsf(l.y) > h.y || fabsf(l.z) > h.z) continue;
      vec3 overlap = h - vec3{fabsf(l.x), fabsf(l.y), fabsf(l.z)};
      vec3 n = overlap.y < std::min(overlap.x, overlap.z) ? car.up() * sgn(l.y) : overlap.x < overlap.z ? car.fwd() * sgn(l.x) : car.right() * sgn(l.z);
      float speed = -dot(a.velocity(point - a.p) - car.v, n);
      if (speed < 1) continue;
      float impulse = speed / (a.compliance(point - a.p, n) + 1 / car.s().mass);
      a.impulse(point - a.p, n * impulse);
      car.mode = VM_SIM;
      car.lane = -1;
      car.v -= n * (impulse / car.s().mass);
      if (gTime - a.hitTime > .25f) {
        cars.hurt(car.id, point, -n, sat(impulse / 16000.f), owned(a.tile) ? DR_PLAYER : DR_NONE);
        if (car.health <= 0) car.fireT = std::max(car.fireT, 5.f);
        a.hitTime = gTime;
      }
    }
    if (peak > 1600 && impactBudget > 0 && gTime - a.hitTime > .25f) {
      --impactBudget;
      a.hitTime = gTime;
      fx.smoke(hit, normal * 2, 2, 1.3f, 3.8f);
      sfxAt(SX_THUD, hit, .82f, r.r(.68f, .9f));
      if (peak > 8000) {
        crushWaves.push_back({hit, clampf(len(a.h), 1, 4), owned(a.tile)});
        if (solid >= 0 && W.sol[solid].structure >= 0 && peak > 14500) strike(hit, normal, clampf(peak / 68000, .24f, 1.15f), solid, owned(a.tile) ? DR_PLAYER : DR_NONE);
      }
    }
    if (resting) {
      a.v *= .94f;
      a.w *= .93f;
      if (len(a.v) + len(a.w) < 1.2f)
        a.sleep += dt;
      else
        a.sleep = 0;
    } else
      a.sleep = 0;
    a.sample(gTime);
    if (a.sleep > .18f || gTime - a.birth > 14 || a.p.y < waterY(a.p)) {
      a.active = false;
      a.end = gTime;
      if (resting && a.mass > 110 && !clearRoute(a.p)) addRubbleMound(a.p, {.57f, .51f, .46f}, clampf(len(a.h) * .4f, .8f, 1.3f));
    }
  }
  pieces.erase(std::remove_if(pieces.begin(), pieces.end(),
                              [](auto &a) {
                                if (a.live() || gTime - a.end < 31) return false;
                                a.mesh.free();
                                return true;
                              }),
               pieces.end());
}
void drawPieces(bool replay, float time) {
  for (const auto &a : pieces) {
    if (!replay && !a.live()) continue;
    if (replay && (time >= a.end || (time < a.birth && a.synthetic))) continue;
    auto pose = replay ? a.at(time) : Fracture::Pose{gTime, a.p, a.q};
    R.inst(&a.mesh, mTrans(pose.p) * mQuat(pose.q));
  }
}
