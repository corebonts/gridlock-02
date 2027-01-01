// Holes in the pavement where the metro's stairs go down. Cuts road, pavement and paint of a finished tile, and the slabs one stands on.
// Triangles keep their places in the list, because damage to buildings remembers them by number.
static bool fixedPost(int kind) { return kind == PR_LAMP || kind == PR_SIGNAL || kind == PR_SIGNAL_B || kind == PR_SIGPOLE; }  // the traffic and the lighting count on these
static void openPavement(const Tile &t, Kit &k) {
  if (metro::builtDefs().empty() || t.kind == TK_METRO) return;
  static const float TOP = CURB + .06f, LOW = -.06f;  // lawns lie 45 mm below the street
  const metro::Map &m = metro::map();
  for (size_t w = 0; w < m.wayBuilt.size(); w++) {
    if (!m.wayBuilt[w] || metro::wayDefs()[w].kind == metro::WAY_HATCH) continue;
    const Poly hole = m.hole((int)w);
    vec2 lo = hole[0], hi = lo, in[4];
    for (vec2 q : hole) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    }
    if (hi.x <= t.x0 - 2 || lo.x >= t.x1 + 2 || hi.y <= t.z0 - 2 || lo.y >= t.z1 + 2) continue;
    // Trees, bins and paper boxes make room, here and in front of the first step. What cannot move keeps the stairs away: test_metro_map sees to that.
    k.props.erase(std::remove_if(k.props.begin(), k.props.end(), [&](const Prop &q) { return q.p.y < 1 && !fixedPost(q.kind) && m.inTheWay((int)w, q.p.x, q.p.z); }), k.props.end());
    const float turn = polyArea(hole) > 0 ? 1.f : -1.f;
    for (int j = 0; j < 4; j++) {
      const vec2 e = norm(hole[(j + 1) % 4] - hole[j]);
      in[j] = vec2{-e.y, e.x} * turn;
    }

    Mesh &g = k.mesh;
    const size_t n = g.i.size();
    for (size_t i = 0; i < n; i += 3) {
      std::vector<Vtx> face{g.v[g.i[i]], g.v[g.i[i + 1]], g.v[g.i[i + 2]]};
      float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
      for (const Vtx &v : face) {
        x0 = std::min(x0, v.p.x), x1 = std::max(x1, v.p.x);
        y0 = std::min(y0, v.p.y), y1 = std::max(y1, v.p.y);
        z0 = std::min(z0, v.p.z), z1 = std::max(z1, v.p.z);
      }
      if (y0 < LOW || y1 > TOP || x1 <= lo.x || x0 >= hi.x || z1 <= lo.y || z0 >= hi.y) continue;
      std::vector<std::vector<Vtx>> keep;
      for (int j = 0; j < 4 && face.size() >= 3; j++) {
        std::vector<Vtx> a, b;
        bool beyond = false;
        for (size_t l = 0; l < face.size(); l++) {
          const Vtx &u = face[l], &v = face[(l + 1) % face.size()];
          float du = dot(vec2{u.p.x, u.p.z} - hole[j], in[j]), dv = dot(vec2{v.p.x, v.p.z} - hole[j], in[j]);
          if (fabsf(du) < .0002f) du = 0;
          if (fabsf(dv) < .0002f) dv = 0;
          beyond |= du < 0;
          if (du >= 0) a.push_back(u);
          if (du <= 0) b.push_back(u);
          if (du * dv < 0) {
            a.push_back(Fracture::interpolate(u, v, du / (du - dv)));
            b.push_back(a.back());
          }
        }
        if (beyond && b.size() >= 3) keep.push_back(std::move(b));
        face.swap(a);
      }
      if (face.size() < 3) continue;  // it only came near
      for (auto &f : keep) Fracture::fan(g, f.data(), (int)f.size());
      g.i[i + 1] = g.i[i + 2] = g.i[i];
    }

    std::vector<Solid> more;
    for (Solid &s : k.sol) {
      if ((s.t != SOL_BOX && s.t != SOL_POLY && s.t != SOL_CYL) || s.yb > TOP || s.yb < LOW || s.ya != s.yb) continue;
      Poly p = Fracture::outline(s), gone = p;
      for (int j = 0; j < 4; j++) gone = clipPoly(gone, hole[j], in[j]);
      if (gone.size() < 3 || fabsf(polyArea(gone)) < 1e-4f) continue;
      for (int j = 0; j < 4; j++) {
        Fracture::prism(more, s, clipPoly(p, hole[j], in[j] * -1.f));
        p = clipPoly(p, hole[j], in[j]);
      }
      s.hx = -1;  // marks it for the sweep below
    }
    k.sol.erase(std::remove_if(k.sol.begin(), k.sol.end(), [](const Solid &s) { return s.hx < 0; }), k.sol.end());
    k.sol.insert(k.sol.end(), more.begin(), more.end());
  }
  // The railing and the lamps come with the tile the first step lies in.
  if (t.kind != TK_BLOCK && t.kind != TK_SHORE && t.kind != TK_EAST && t.kind != TK_PARK && t.kind != TK_EDGE_N && t.kind != TK_EDGE_S) return;
  for (size_t w = 0; w < m.wayBuilt.size(); w++) {
    const metro::WayDef &d = metro::wayDefs()[w];
    if (const vec3 p = m.world(d.line, d.s, d.o, 0); m.wayBuilt[w] && p.x >= t.x0 && p.x < t.x1 && p.z >= t.z0 && p.z < t.z1) k.metroHead((int)w);
  }
}
