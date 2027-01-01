// Worker-side geometric difference. Keep the original material, normals and UVs
// on both sides of each break, including storefronts, murals and curtain glass.
namespace Fracture {
struct Skin {
  int id;
  Mesh mesh;
  bool fixture = false;
  int propKind = -1;
  vec3 anchor{};
};
static void tag(const Tile &t, Kit &k) {
  if (t.kind == TK_BRIDGE || t.kind == TK_PARK) return;
  std::vector<int> masses;
  for (int i = 0; i < (int)k.sol.size(); ++i) {
    Solid &s = k.sol[i];
    if (s.blockId >= 0 && s.lotIdx >= 0) {
      s.structure = s.lotIdx;
      continue;
    }
    // Only above-grade architectural prisms. Exclude road decks, retaining
    // walls, vehicle ramps, piers, platforms, planters and terrain skirts.
    if ((s.t != SOL_BOX && s.t != SOL_POLY && s.t != SOL_CYL) || s.thin || s.surf == SF_ASPHALT || s.surf == SF_DIRT || s.surf == SF_GRASS || s.surf == SF_WATER) continue;
    float grade = terrainY(s.cx, s.cz);
    if (s.y0 < grade - 2 || s.yb < WATER_Y + 2.35f || s.yb - std::max(s.y0, grade) < (t.kind == TK_AIRFIELD ? .6f : 2.3f) || s.yb < grade + 2.35f ||
        s.hx * s.hz < 2 || std::min(s.hx, s.hz) < .18f)
      continue;
    s.structure = 10000 + i;
    s.bldFlags |= 1;
    if (!s.wallCol) s.wallCol = s.surf == SF_BRICK ? 0x904839 : s.surf == SF_METAL ? 0x606a6c : 0xb6ab99;
    masses.push_back(i);
  }
  // Join stacked setbacks or hangar roof sections to their actual supports.
  for (int i : masses)
    for (int j : masses) {
      const Solid &a = k.sol[i], &b = k.sol[j];
      if (a.structure == b.structure || fabsf(a.yb - b.y0) > 1.1f || a.y0 >= b.y0) continue;
      vec2 h = a.reach() + b.reach();
      if (fabsf(a.cx - b.cx) >= h.x - .1f || fabsf(a.cz - b.cz) >= h.y - .1f) continue;
      int old = b.structure;
      for (int m : masses)
        if (k.sol[m].structure == old) k.sol[m].structure = a.structure;
    }
  // Ledges and parapets go with the mass they hang on, so that nothing is left to stand on in the air.
  for (Solid &s : k.sol) {
    if (!(s.bldFlags & SOL_TRIM) || s.structure >= 0) continue;
    for (int i : masses) {
      const Solid &a = k.sol[i];
      vec2 h = a.reach() + s.reach();
      if (fabsf(a.cx - s.cx) >= h.x || fabsf(a.cz - s.cz) >= h.y || a.y0 > s.y0 + .1f || a.yb < s.y0 - .1f) continue;
      s.structure = a.structure;
      s.bldFlags |= 1;
      s.wallCol = a.wallCol;
      break;
    }
  }
}
static Vtx interpolate(const Vtx &a, const Vtx &b, float f) {
  Vtx v = a;
  v.p = lerp(a.p, b.p, f);
  v.n = norm(lerp(a.n, b.n, f));
  v.uv = a.uv + (b.uv - a.uv) * f;
  for (int i = 0; i < 4; i++) v.c[i] = (uint8_t)lerp(a.c[i], b.c[i], f);
  return v;
}
static void fan(Mesh &m, const Vtx *p, int n) {
  if (n < 3) return;
  uint32_t base = m.v.size();
  m.v.insert(m.v.end(), p, p + n);
  for (int j = 2; j < n; j++) {
    if (len(cross(p[j - 1].p - p[0].p, p[j].p - p[0].p)) < .00001f) continue;
    m.i.insert(m.i.end(), {base, base + (unsigned)j - 1, base + (unsigned)j});
  }
}
struct Box {
  vec3 lo{1e6f, 1e6f, 1e6f}, hi{-1e6f, -1e6f, -1e6f};
  void add(vec3 p) {
    lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
    hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
  }
  template <class T> bool touches(const T &c) const {
    return hi.x >= c.lo.x && lo.x <= c.hi.x && hi.z >= c.lo.z && lo.z <= c.hi.z && hi.y >= c.lo.y && lo.y <= c.hi.y;
  }
};
// Index the cuts once per rebuild. An intact wall on the other side of a
// block should cost one bounding box test even when a tower has fallen.
struct Cutter {
  struct Node {
    Box box;
    int first, last, left = -1, right = -1;
  };
  const std::vector<FractureCut> &cuts;
  std::vector<int> order, candidates;
  std::vector<Node> nodes;
  using Face = std::vector<Vtx>;
  std::vector<Face> pending;
  int build(int begin, int end) {
    int index = nodes.size();
    Node n{{}, begin, end};
    for (int j = begin; j < end; j++) {
      auto &c = cuts[order[j]];
      n.box.add(c.lo);
      n.box.add(c.hi);
    }
    nodes.push_back(n);
    if (end - begin > 6) {
      vec3 d = n.box.hi - n.box.lo;
      vec3 axis = d.y > d.x && d.y > d.z ? vec3{0, 1, 0} : d.x > d.z ? vec3{1, 0, 0} : vec3{0, 0, 1};
      int mid = (begin + end) / 2;
      std::nth_element(order.begin() + begin, order.begin() + mid, order.begin() + end,
                       [&](int a, int b) { return dot(cuts[a].lo + cuts[a].hi, axis) < dot(cuts[b].lo + cuts[b].hi, axis); });
      n.left = build(begin, mid);
      n.right = build(mid, end);
      nodes[index] = n;
    }
    return index;
  }
  explicit Cutter(const DamageSnapshot &mask) : cuts(mask.cuts) {
    for (int i = 0; i < (int)cuts.size(); i++) order.push_back(i);
    build(0, order.size());
  }
  void query(const Box &box, int index) {
    auto &n = nodes[index];
    if (!box.touches(n.box)) return;
    if (n.left >= 0) {
      query(box, n.left);
      query(box, n.right);
      return;
    }
    for (int j = n.first; j < n.last; j++)
      if (box.touches(cuts[order[j]])) candidates.push_back(order[j]);
  }
  const Ranges::Mount *wall = nullptr;
  vec3 mounted(vec3 p) const { return wall ? wall->project(p) : p; }
  void split(Face &face, const FractureCut &cut, Mesh *skin, std::vector<Face> &outside) {
    for (int j = 0; j < 6; j++) {
      bool apart = true;
      for (auto &v : face)
        if (cut.distance(mounted(v.p), j) >= -.0002f) {
          apart = false;
          break;
        }
      if (apart) {
        outside.push_back(std::move(face));
        return;
      }
    }
    Face inner, outer;
    // Slice in height first so unrelated floors don't subdivide each other.
    for (int j : {4, 5, 0, 1, 2, 3}) {
      outer.clear();
      inner.clear();
      bool extendsOutside = false;
      for (size_t l = 0; l < face.size(); l++) {
        auto &u = face[l], &v = face[(l + 1) % face.size()];
        float du = cut.distance(mounted(u.p), j), dv = cut.distance(mounted(v.p), j);
        if (fabsf(du) < .0002f) du = 0;
        if (fabsf(dv) < .0002f) dv = 0;
        if (du < 0) extendsOutside = true;
        if (du >= 0) inner.push_back(u);
        if (du <= 0) outer.push_back(u);
        if (du * dv < 0) {
          Vtx q = interpolate(u, v, du / (du - dv));
          inner.push_back(q);
          outer.push_back(q);
        }
      }
      if (extendsOutside && outer.size() >= 3) outside.push_back(std::move(outer));
      if (inner.size() < 3) return;
      face.swap(inner);
    }
    if (skin) fan(*skin, face.data(), face.size());
  }
  // Use the oldest matching cut so later rebuilds cannot release a fixture twice.
  int support(vec3 p, int owner = -1) {
    Box point;
    point.add(p);
    candidates.clear();
    query(point, 0);
    int first = -1;
    for (int k : candidates)
      if ((first < 0 || k < first) && (owner < 0 || cuts[k].structure == owner) && cuts[k].contains(p)) first = k;
    return first;
  }
  void carve(Mesh &m, const Ranges &ranges, bool glass, const std::vector<int> &removed, std::vector<Skin> *skins) {
    std::vector<uint32_t> old;
    m.i.swap(old);
    m.i.reserve(old.size());
    std::vector<Face> outside;
    size_t lot = 0, fixture = 0, facade = 0;
    for (size_t i = 0; i < old.size(); i += 3) {
      // The cut footprint projects past the outside wall. Never carve the
      // opposite side of a party wall out of an undamaged neighbour.
      while (lot < ranges.lots.size() && i >= (glass ? ranges.lots[lot].glassLast : ranges.lots[lot].last)) ++lot;
      int owner = -1;
      if (lot < ranges.lots.size()) {
        auto &l = ranges.lots[lot];
        if (i >= (glass ? l.glassFirst : l.first)) owner = l.key;
      }
      // A fixture stands or falls with its mounting point, including all
      // triangles above or outside the bay (tank legs, ladders, antennas).
      if (!glass && fixture < ranges.fixtures.size() && i == ranges.fixtures[fixture].first) {
        const auto &a = ranges.fixtures[fixture++];
        int k = support(a.anchor, owner);
        if (k < 0)
          m.i.insert(m.i.end(), old.begin() + i, old.begin() + a.last);
        else if (removed[k] >= 0) {
          skins->push_back({cuts[k].id, {}, true});
          Mesh &body = skins->back().mesh;
          for (size_t j = i; j < a.last; ++j) {
            body.i.push_back(body.v.size());
            body.v.push_back(m.v[old[j]]);
          }
        }
        i = a.last - 3;
        continue;
      }
      while (facade < ranges.walls.size() && i >= ranges.walls[facade].last) ++facade;
      wall = !glass && facade < ranges.walls.size() && i >= ranges.walls[facade].first ? &ranges.walls[facade] : nullptr;
      Box box;
      for (int j = 0; j < 3; j++) box.add(mounted(m.v[old[i + j]].p));
      candidates.clear();
      query(box, 0);
      if (owner >= 0)
        candidates.erase(std::remove_if(candidates.begin(), candidates.end(), [&](int k) { return cuts[k].structure != owner; }), candidates.end());
      if (candidates.empty()) {
        m.i.insert(m.i.end(), old.begin() + i, old.begin() + i + 3);
        continue;
      }
      std::sort(candidates.begin(), candidates.end());
      pending.clear();
      pending.push_back({m.v[old[i]], m.v[old[i + 1]], m.v[old[i + 2]]});
      for (int k : candidates) {
        outside.clear();
        for (auto &f : pending) split(f, cuts[k], removed[k] < 0 ? nullptr : &(*skins)[removed[k]].mesh, outside);
        pending.swap(outside);
        if (pending.empty()) break;
      }
      for (auto &f : pending) fan(m, f.data(), f.size());
    }
  }
};
static Poly outline(const Solid &s) {
  Poly p;
  if (s.t == SOL_POLY) {
    for (int i = 0; i < s.np; i++) p.push_back(s.pt[i] + vec2{s.cx, s.cz});
  } else if (s.t == SOL_CYL) {
    for (int i = 0; i < 6; i++) {
      float a = TAU * i / 6;
      p.push_back({s.cx + cosf(a) * s.hx, s.cz + sinf(a) * s.hx});
    }
  } else {
    vec2 c{s.cx, s.cz}, x{s.cs * s.hx, s.sn * s.hx}, z{-s.sn * s.hz, s.cs * s.hz};
    p = {c - x - z, c + x - z, c + x + z, c - x + z};
  }
  return p;
}
static void prism(std::vector<Solid> &out, Solid s, const Poly &raw) {
  Poly p;
  p.reserve(raw.size());
  for (vec2 q : raw)
    if (p.empty() || len(q - p.back()) > 1e-3f) p.push_back(q);
  while (p.size() > 1 && len(p.back() - p.front()) <= 1e-3f) p.pop_back();
  if (p.size() < 3 || fabsf(polyArea(p)) < .01f) return;
  if (p.size() > 6) {
    for (size_t j = 2; j < p.size(); j++) prism(out, s, {p[0], p[j - 1], p[j]});
    return;
  }
  float x = p[0].x, X = x, z = p[0].y, Z = z;
  for (auto q : p) {
    x = std::min(x, q.x);
    X = std::max(X, q.x);
    z = std::min(z, q.y);
    Z = std::max(Z, q.y);
  }
  s.t = SOL_POLY;
  s.cx = (x + X) * .5f;
  s.cz = (z + Z) * .5f;
  s.hx = (X - x) * .5f;
  s.hz = (Z - z) * .5f;
  s.np = p.size();
  for (int i = 0; i < s.np; i++) s.pt[i] = p[i] - vec2{s.cx, s.cz};
  out.push_back(s);
}
static void cutSolid(const Solid &s, const FractureCut &c, std::vector<Solid> &out, Mesh &caps, Cutter &cutter) {
  vec2 h = s.reach();
  float y = std::max(s.y0, c.lo.y), Y = std::min(s.yb, c.hi.y);
  if (s.structure != c.structure || Y - y < .002f || s.cx + h.x <= c.lo.x || s.cx - h.x >= c.hi.x || s.cz + h.y <= c.lo.z || s.cz - h.y >= c.hi.z) {
    out.push_back(s);
    return;
  }
  Poly p = outline(s), hole = p;
  for (int j = 0; j < 4; j++) hole = clipPoly(hole, c.corners[j], c.inward[j]);
  if (hole.size() < 3 || fabsf(polyArea(hole)) < 1e-4f) {
    out.push_back(s);
    return;
  }
  Solid q = s;
  if (y > s.y0 + .002f) {
    q.ya = q.yb = y;
    out.push_back(q);
  }
  if (Y < s.yb - .002f) {
    q = s;
    q.y0 = Y;
    out.push_back(q);
  }
  q = s;
  q.y0 = y;
  q.ya = q.yb = Y;
  for (int j = 0; j < 4; j++) {
    prism(out, q, clipPoly(p, c.corners[j], c.inward[j] * -1));
    p = clipPoly(p, c.corners[j], c.inward[j]);
  }
  // Seal only the newly exposed cross sections. The exterior stays open.
  MB m(&caps);
  m.st = S(0x514b44, M_ROCK, .98f);
  auto pt = [](vec2 v, float h) { return vec3{v.x, h, v.y}; };
  for (size_t j = 0; j < hole.size(); j++) {
    vec2 a = hole[j], b = hole[(j + 1) % hole.size()], e = norm(b - a), mid = (a + b) * .5f + vec2{e.y, -e.x} * .015f;
    float u, v;
    if (len(b - a) < .02f || !s.local(mid.x, mid.y, u, v)) continue;
    auto beyond = pt(mid, (y + Y) * .5f);
    Box range;
    range.add(beyond);
    cutter.candidates.clear();
    cutter.query(range, 0);
    bool exposed = true;
    for (int idx : cutter.candidates)
      if (cutter.cuts[idx].structure == c.structure && cutter.cuts[idx].contains(beyond)) exposed = false;
    if (!exposed) continue;
    m.st = S(0x50443d, M_BRICK, .98f);
    m.quad(pt(a, y), pt(b, y), pt(b, Y), pt(a, Y));
    if (len(b - a) > 1.3f && Y - y > 1.3f) {
      Rng rng(c.id * 711 + j);
      // A broken stringer, a column remnant and bent bars at the torn edge.
      vec2 f{-e.y, e.x};
      vec2 at = a + (b - a) * rng.r(.18f, .82f) + f * .16f;
      // Crumbled edges at the ends of the wall and the floor line.
      // Keep the profile inside the reach of the collision surface.
      auto tornEdge = [&](vec3 start, vec3 end, vec3 inward) {
        int n = std::max(2, (int)(len(end - start) * 2));
        vec3 previous = start;
        for (int k = 1; k <= n; k++) {
          vec3 a0 = lerp(start, end, (k - 1.f) / n), b0 = lerp(start, end, (float)k / n);
          vec3 tip = b0 + inward * rng.r(.04f, .46f) + vec3{f.x, 0, f.y} * rng.r(.08f, .37f);
          m.st = S(rng.chance(.4f) ? 0x79594b : 0x907c67, M_ROCK, .95f);
          m.quad(a0, b0, tip, previous);
          m.quad(previous, tip, b0, a0);
          previous = tip;
        }
      };
      tornEdge(pt(a, y), pt(a, Y), {e.x, 0, e.y});
      tornEdge(pt(b, Y), pt(b, y), {-e.x, 0, -e.y});
      tornEdge(pt(a, Y), pt(b, Y), {0, -1, 0});
      m.st = S(0x493e36, M_METAL, .68f);
      m.box(pt(at, (y + Y) * .5f), {.12f, (Y - y) * .5f, .13f});
      for (int r = 0; r < 4; r++) {
        vec2 q = a + (b - a) * rng.f();
        vec3 base = pt(q, y + .14f);
        vec3 bend = base + vec3{f.x, rng.r(-.4f, .35f), f.y} * rng.r(.3f, .83f);
        m.cyl(base, bend, .026f, .017f, 4, false);
      }
    }
    for (float level = y + .18f; level < Y; level += 3.6f) {
      m.st = S(0x867c6f, M_STONE, .97f);
      vec2 f{-e.y * .15f, e.x * .15f};
      m.quad(pt(a + f, level - .18f), pt(b + f, level - .18f), pt(b + f, level), pt(a + f, level));
    }
  }
  m.st = S(0x635d55, M_ROCK, .95f);
  for (int side : {-1, 1}) {
    float level = side < 0 ? y : Y;
    if (side < 0 ? y <= s.y0 + .002f : Y >= s.yb - .002f) continue;
    std::vector<Poly> faces{hole};
    Box box;
    for (vec2 v : hole) box.add(pt(v, level + side * .01f));
    cutter.candidates.clear();
    cutter.query(box, 0);
    for (int index : cutter.candidates) {
      const auto &adj = cutter.cuts[index];
      if (adj.structure != c.structure) continue;
      std::vector<Poly> outside;
      for (auto &f : faces) {
        for (int j = 0; j < 4 && f.size() >= 3; j++) {
          auto q = clipPoly(f, adj.corners[j], adj.inward[j] * -1);
          if (q.size() > 2 && fabsf(polyArea(q)) > .001f) outside.push_back(std::move(q));
          f = clipPoly(f, adj.corners[j], adj.inward[j]);
        }
      }
      faces.swap(outside);
    }
    for (auto &f : faces) {
      if (side < 0) std::reverse(f.begin(), f.end());
      for (size_t j = 2; j < f.size(); j++) m.quad(pt(f[0], level), pt(f[j - 1], level), pt(f[j], level), pt(f[0], level));
    }
  }
}
static void apply(Kit &k, const DamageSnapshot &damage, const Ranges &ranges, bool far, int after = 0, std::vector<Skin> *skins = nullptr) {
  Cutter cutter(damage);
  std::vector<int> removed(damage.cuts.size(), -1);
  if (skins) {
    for (size_t i = 0; i < damage.cuts.size(); i++) {
      const auto &c = damage.cuts[i];
      if (c.id <= after) continue;
      removed[i] = skins->size();
      skins->push_back({c.id, {}});
    }
  }
  auto gone = [&](const auto &v) { return cutter.support(v.p) >= 0; };
  k.props.erase(std::remove_if(k.props.begin(), k.props.end(), [&](const Prop &q) {
    int k = cutter.support(q.p);
    if (k < 0) return false;
    if (removed[k] >= 0 && (q.kind == PR_ROOF_POLE || (q.kind >= PR_WATER_TOWER && q.kind <= PR_ROOF_HVAC)))
      skins->push_back({damage.cuts[k].id, {}, true, q.kind, q.p});
    return true;
  }), k.props.end());
  k.lights.erase(std::remove_if(k.lights.begin(), k.lights.end(), gone), k.lights.end());
  k.emit.erase(std::remove_if(k.emit.begin(), k.emit.end(), gone), k.emit.end());
  cutter.carve(k.mesh, ranges, false, removed, skins);
  cutter.carve(k.glass, ranges, true, removed, skins);
  if (far) return;
  for (const auto &c : damage.cuts) {
    std::vector<Solid> out;
    out.reserve(k.sol.size() + 8);
    for (const Solid &s : k.sol) {
      if (!c.bridge)
        cutSolid(s, c, out, k.mesh, cutter);
      else {
        Solid q = s;
        // The original asphalt wedge extends under both walkways. Split
        // only the missing side, keeping the sloped traffic lanes intact.
        if (s.thin && s.hz < .4f && s.hx < .8f && c.contains({s.cx, s.yb, s.cz}) && s.y0 < c.lo.y) {
          q.ya = q.yb = c.lo.y;
        } else if (s.thin && s.hx < .4f && s.hz < .4f && s.yb - s.y0 > 2.f && c.contains({s.cx, s.y0 + .05f, s.cz})) {
          q.y0 = c.hi.y;
          if (q.y0 >= s.yb) continue;
        } else if (s.cx > c.lo.x && s.cx < c.hi.x && s.surf == SF_ASPHALT && fabsf(s.cz - BR_Z) < 2 && s.hz >= BR_HW) {
          float z0 = s.cz - s.hz, z1 = s.cz + s.hz;
          if (c.lo.z > BR_Z) z1 = std::min(z1, c.lo.z);
          if (c.hi.z < BR_Z) z0 = std::max(z0, c.hi.z);
          q.hz = (z1 - z0) * .5f;
          q.cz = (z0 + z1) * .5f;
        } else if (c.contains({s.cx, (s.y0 + s.yb) * .5f, s.cz}) && (s.yb - s.y0 < 12 || (s.thin && s.hx < .4f)))
          continue;
        out.push_back(q);
      }
    }
    k.sol.swap(out);
    std::vector<Rail> rails;
    for (auto &r : k.rails) {
      bool cut = false;
      for (size_t j = 1; j < r.p.size(); j++)
        if (c.contains((r.p[j - 1] + r.p[j]) * .5f) || c.contains(r.p[j])) {
          cut = true;
          break;
        }
      if (!cut) {
        rails.push_back(std::move(r));
        continue;
      }
      Rail span;
      span.name = r.name;
      span.surf = r.surf;
      span.side = r.side;
      span.in = r.in;
      auto flush = [&] {
        if (span.p.size() > 1) {
          span.finish();
          rails.push_back(span);
        }
        span.p.clear();
      };
      for (size_t j = 1; j < r.p.size(); j++) {
        if (c.contains((r.p[j - 1] + r.p[j]) * .5f)) {
          flush();
          continue;
        }
        if (span.p.empty()) span.p.push_back(r.p[j - 1]);
        span.p.push_back(r.p[j]);
      }
      flush();
    }
    k.rails.swap(rails);
  }
}
} // namespace Fracture
