// ----------------------------------------------------------------------------
//  Geometry audit (--verify-suite geometry): what the renderer cannot draw right.
//    zfight      two faces fight for the same depth
//    seethrough  a culled face is seen from behind, so whatever lies beyond shows through
//    backlit     a two-sided solid surface is seen from behind, so it is lit as if it faced away
//    hole        land one can stand on with nothing drawn there
//  Findings go to geometry.tsv; tools/geometry_report.py names the source lines and judges them.
//  Build with linux/build.sh --audit to have the source lines.
// ----------------------------------------------------------------------------
namespace GeoAudit {

static uint32_t whoOf(const Vtx &v) {
#ifdef GRIDLOCK_GEOMETRY_AUDIT
  return v.who;
#else
  return v.m[0] + 1u;  // without the audit build, findings are only told apart by material
#endif
}
static std::string whoText(uint32_t id) {
#ifdef GRIDLOCK_GEOMETRY_AUDIT
  return geometryWhoText(id);
#else
  return "mat" + std::to_string(id - 1);
#endif
}

struct Tri {
  vec3 a, b, c, n;  // n: the way it faces once cook() has turned it along its vertex normals
  const Vtx *v[3];
  uint8_t mat;
  Fam fam;
};

static void addTri(std::vector<Tri> &o, const Mesh &m, uint32_t i, uint32_t j, uint32_t k) {
  Tri t;
  t.v[0] = &m.v[i];
  t.v[1] = &m.v[j];
  t.v[2] = &m.v[k];
  t.a = t.v[0]->p;
  t.b = t.v[1]->p;
  t.c = t.v[2]->p;
  vec3 g = cross(t.b - t.a, t.c - t.a);
  const float l = len(g);
  if (l < 2e-6f) return;
  t.n = g / l;
  if (dot(t.n, t.v[0]->n + t.v[1]->n + t.v[2]->n) < 0) t.n = -t.n;
  t.mat = t.v[0]->m[0];
  t.fam = famOf(t.mat);
  o.push_back(t);
}
static void addMesh(std::vector<Tri> &o, const Mesh &m) {
  for (size_t i = 0; i + 2 < m.i.size(); i += 3) addTri(o, m, m.i[i], m.i[i + 1], m.i[i + 2]);
}
static void addLevel(std::vector<Tri> &o, const Mesh &m, const Cooked &c, int level) {
  for (const Chunk &q : c.ch)
    for (uint32_t k = q.first[level], e = k + q.n[level]; k + 2 < e; k += 3) addTri(o, m, c.i[k], c.i[k + 1], c.i[k + 2]);
}

// ---- rays -------------------------------------------------------------------
struct Bvh {
  struct Node {
    vec3 lo, hi;
    int first, n, right;
  };
  const std::vector<Tri> *t = nullptr;
  std::vector<int> id;
  std::vector<Node> node;
  static float axis(vec3 v, int a) { return a == 0 ? v.x : a == 1 ? v.y : v.z; }
  void build(const std::vector<Tri> &tris) {
    t = &tris;
    id.resize(tris.size());
    for (size_t i = 0; i < id.size(); i++) id[i] = (int)i;
    node.clear();
    node.reserve(tris.size());
    if (!tris.empty()) split(0, (int)tris.size());
  }
  int split(int first, int n) {
    const int at = (int)node.size();
    node.push_back({{1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}, first, n, 0});
    vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    for (int i = first; i < first + n; i++) {
      const Tri &q = (*t)[id[i]];
      for (vec3 p : {q.a, q.b, q.c}) {
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
      }
    }
    node[at].lo = lo;
    node[at].hi = hi;
    if (n <= 4) return at;
    const vec3 d = hi - lo;
    const int a = d.x > d.y && d.x > d.z ? 0 : d.y > d.z ? 1 : 2, half = n / 2;
    std::nth_element(id.begin() + first, id.begin() + first + half, id.begin() + first + n, [&](int x, int y) {
      const Tri &p = (*t)[x], &q = (*t)[y];
      return axis(p.a, a) + axis(p.b, a) + axis(p.c, a) < axis(q.a, a) + axis(q.b, a) + axis(q.c, a);
    });
    split(first, half);
    const int r = split(first + half, n - half);
    node[at].right = r;
    node[at].n = 0;
    return at;
  }
  // Nearest hit within maxT, or -1. Where a front and a back face share the spot, the front one is taken. solid: cut-outs and glass are passed through.
  int hit(vec3 o, vec3 d, float maxT, bool solid, float *tOut = nullptr) const {
    if (node.empty()) return -1;
    int best = -1, stack[96], top = 0;
    float bt = maxT;
    bool front = false;
    const vec3 inv{1 / (fabsf(d.x) < 1e-9f ? 1e-9f : d.x), 1 / (fabsf(d.y) < 1e-9f ? 1e-9f : d.y), 1 / (fabsf(d.z) < 1e-9f ? 1e-9f : d.z)};
    stack[top++] = 0;
    while (top) {
      const Node &q = node[stack[--top]];
      float t0 = 0, t1 = bt + .003f;
      for (int a = 0; a < 3; a++) {
        float x = (axis(q.lo, a) - axis(o, a)) * axis(inv, a), y = (axis(q.hi, a) - axis(o, a)) * axis(inv, a);
        if (x > y) std::swap(x, y);
        t0 = std::max(t0, x);
        t1 = std::min(t1, y);
      }
      if (t0 > t1) continue;
      if (!q.n) {
        stack[top++] = q.right;
        stack[top++] = (int)(&q - node.data()) + 1;
        continue;
      }
      for (int i = q.first; i < q.first + q.n; i++) {
        const Tri &r = (*t)[id[i]];
        if (solid && (r.mat == M_LEAF || r.mat == M_FENCE || r.fam == FM_PANE)) continue;  // sign quads are opaque: shut gates are one
        const vec3 e1 = r.b - r.a, e2 = r.c - r.a, p = cross(d, e2);
        const float det = dot(e1, p);
        if (fabsf(det) < 1e-10f) continue;
        const vec3 s = o - r.a;
        const float u = dot(s, p) / det;
        if (u < -1e-4f || u > 1.0001f) continue;
        const vec3 w = cross(s, e1);
        const float v = dot(d, w) / det;
        if (v < -1e-4f || u + v > 1.0001f) continue;
        const float at = dot(e2, w) / det;
        if (at < 1e-4f) continue;
        const bool f = dot(d, r.n) < 0;
        if (at < bt - .002f || (at < bt + .002f && (best < 0 || (f && !front)))) {
          bt = std::min(bt, at);
          best = id[i];
          front = f;
        }
      }
    }
    if (tOut) *tOut = bt;
    return best;
  }
};

// ---- findings ---------------------------------------------------------------
struct Finding {
  int count = 0, lod = 9;
  float area = 0, best = -1;
  vec3 pos, eye;
  int mat = 0;
  const char *where = "";
};
using Key = std::tuple<std::string, uint32_t, uint32_t, int>;  // type, the two call chains, and for holes the place
struct Report {
  std::mutex lock;
  std::map<Key, Finding> all;
  void add(const std::string &type, uint32_t a, uint32_t b, float area, int lod, vec3 pos, vec3 eye, int mat, const char *where, int cell = 0) {
    std::lock_guard<std::mutex> g(lock);
    Finding &f = all[Key{type, std::min(a, b), std::max(a, b), cell}];
    f.count++;
    f.area += area;
    f.lod = std::min(f.lod, lod);
    if (area > f.best) {
      f.best = area;
      f.pos = pos;
      f.eye = eye;
      f.mat = mat;
      f.where = where;
    }
  }
};

// ---- faces that share a plane -----------------------------------------------
struct Flat {
  int w, u, v;      // axis the face looks along most, and the other two
  float k, ku, kv;  // the plane: x[w] = k + ku * x[u] + kv * x[v]
  vec2 p[3], lo, hi;
};
static bool isDecal(uint8_t m) { return m == M_SIGN || m == M_PAINT; }  // VS_SCENE lets these win over what they lie on
static float area2(const std::vector<vec2> &p) {
  float a = 0;
  for (size_t i = 2; i < p.size(); i++) a += (p[i - 1].x - p[0].x) * (p[i].y - p[0].y) - (p[i - 1].y - p[0].y) * (p[i].x - p[0].x);
  return a * .5f;
}
// The part two triangles of one plane share.
static std::vector<vec2> shared(const Flat &a, const Flat &b) {
  std::vector<vec2> poly{b.p[0], b.p[1], b.p[2]}, next;
  const float turn = (a.p[1].x - a.p[0].x) * (a.p[2].y - a.p[0].y) - (a.p[1].y - a.p[0].y) * (a.p[2].x - a.p[0].x) > 0 ? 1.f : -1.f;
  for (int e = 0; e < 3 && !poly.empty(); e++) {
    const vec2 p = a.p[e], q = a.p[(e + 1) % 3];
    auto side = [&](vec2 x) { return turn * ((q.x - p.x) * (x.y - p.y) - (q.y - p.y) * (x.x - p.x)); };
    next.clear();
    for (size_t i = 0; i < poly.size(); i++) {
      const vec2 x = poly[i], y = poly[(i + 1) % poly.size()];
      const float sx = side(x), sy = side(y);
      if (sx >= 0) next.push_back(x);
      if ((sx > 0 && sy < 0) || (sx < 0 && sy > 0)) next.push_back(x + (y - x) * (sx / (sx - sy)));
    }
    poly.swap(next);
  }
  return poly;
}
// Barycentric weights of a point of the plane.
static vec3 weights(const Flat &f, vec2 q) {
  const vec2 e1 = f.p[1] - f.p[0], e2 = f.p[2] - f.p[0], d = q - f.p[0];
  const float den = e1.x * e2.y - e1.y * e2.x, v = (d.x * e2.y - d.y * e2.x) / den, w = (e1.x * d.y - e1.y * d.x) / den;
  return {1 - v - w, v, w};
}
// Would it show which of the two won?
static bool looksAlike(const Tri &a, const Flat &fa, const Tri &b, const Flat &fb, vec2 q) {
  if (a.mat != b.mat) return false;
  for (int i = 0; i < 3; i++)
    if (abs((int)a.v[0]->c[i] - (int)b.v[0]->c[i]) > 2 || abs((int)a.v[0]->m[i + 1] - (int)b.v[0]->m[i + 1]) > 2) return false;
  if (a.mat == M_PLAIN || a.mat == M_GLOW || a.mat == M_ASPHALT || a.mat == M_PAINT || a.mat == M_PAVER || a.mat == M_GRASS)
    return true;  // shaded from the place in the world alone
  const vec3 u = weights(fa, q), v = weights(fb, q);
  const vec2 x = a.v[0]->uv * u.x + a.v[1]->uv * u.y + a.v[2]->uv * u.z, y = b.v[0]->uv * v.x + b.v[1]->uv * v.y + b.v[2]->uv * v.z;
  const float tol = a.mat == M_SIGN || a.mat == M_SCREEN ? .001f : .02f;
  return fabsf(x.x - y.x) < tol && fabsf(x.y - y.y) < tol;
}
// Buried faces fight unseen: from a little in front, every way out ends at once.
static bool buried(const Bvh &bvh, vec3 p, vec3 n) {
  const vec3 u = norm(cross(n, fabsf(n.y) < .9f ? vec3{0, 1, 0} : vec3{1, 0, 0})), w = cross(n, u), o = p + n * .004f;
  if (bvh.hit(o, n, .12f, true) < 0) return false;
  for (int i = 0; i < 8; i++) {
    const float a = TAU * i / 8;
    if (bvh.hit(o, norm(n * .45f + u * cosf(a) + w * sinf(a)), .25f, true) < 0) return false;
  }
  return true;
}
struct Box {
  float x0, x1, z0, z1;
  bool has(vec3 p) const { return p.x >= x0 && p.x < x1 && p.z >= z0 && p.z < z1; }
};
static void coplanar(const std::vector<Tri> &tris, const Bvh &bvh, const Box &box, int lod, const char *where, Report &rep) {
  constexpr float CELL = 2.f, SLAB = .02f, GAP = .002f;
  std::vector<Flat> flat_(tris.size());
  struct Entry {
    uint64_t key;
    int tri;
  };
  std::vector<Entry> grid;
  auto hash = [](int nx, int ny, int nz, int s, int a, int b) {
    uint64_t h = 1469598103934665603ull;
    for (int v : {nx, ny, nz, s, a, b}) h = (h ^ (uint32_t)v) * 1099511628211ull;
    return h;
  };
  for (size_t i = 0; i < tris.size(); i++) {
    const Tri &t = tris[i];
    Flat &f = flat_[i];
    if (t.mat == M_LEAF || t.mat == M_FENCE) continue;
    const vec3 an{fabsf(t.n.x), fabsf(t.n.y), fabsf(t.n.z)};
    f.w = an.x > an.y && an.x > an.z ? 0 : an.y > an.z ? 1 : 2;
    f.u = (f.w + 1) % 3;
    f.v = (f.w + 2) % 3;
    const float nw = Bvh::axis(t.n, f.w);
    f.k = dot(t.n, t.a) / nw;
    f.ku = -Bvh::axis(t.n, f.u) / nw;
    f.kv = -Bvh::axis(t.n, f.v) / nw;
    const vec3 q[3] = {t.a, t.b, t.c};
    for (int j = 0; j < 3; j++) f.p[j] = {Bvh::axis(q[j], f.u), Bvh::axis(q[j], f.v)};
    f.lo = {std::min({f.p[0].x, f.p[1].x, f.p[2].x}), std::min({f.p[0].y, f.p[1].y, f.p[2].y})};
    f.hi = {std::max({f.p[0].x, f.p[1].x, f.p[2].x}), std::max({f.p[0].y, f.p[1].y, f.p[2].y})};
  }
  const int nq = 32;
  auto cells = [&](const Flat &f, int &a0, int &a1, int &b0, int &b1) {
    a0 = (int)floorf(f.lo.x / CELL);
    a1 = (int)floorf(f.hi.x / CELL);
    b0 = (int)floorf(f.lo.y / CELL);
    b1 = (int)floorf(f.hi.y / CELL);
    if ((long)(a1 - a0 + 1) * (b1 - b0 + 1) > 4000) a1 = a0 - 1;  // the sea and the like
  };
  auto height = [](const Flat &f, float u, float v) { return f.k + f.ku * u + f.kv * v; };
  for (size_t i = 0; i < tris.size(); i++) {
    const Tri &t = tris[i];
    const Flat &f = flat_[i];
    if (t.mat == M_LEAF || t.mat == M_FENCE) continue;
    int a0, a1, b0, b1;
    cells(f, a0, a1, b0, b1);
    const int nx = (int)lrintf(t.n.x * nq), ny = (int)lrintf(t.n.y * nq), nz = (int)lrintf(t.n.z * nq);
    for (int a = a0; a <= a1; a++)
      for (int b = b0; b <= b1; b++)
        grid.push_back({hash(nx, ny, nz, (int)floorf(height(f, (a + .5f) * CELL, (b + .5f) * CELL) / SLAB), a, b), (int)i});
  }
  std::sort(grid.begin(), grid.end(), [](const Entry &a, const Entry &b) { return a.key < b.key || (a.key == b.key && a.tri < b.tri); });
  auto first = [&](uint64_t key) { return std::lower_bound(grid.begin(), grid.end(), key, [](const Entry &e, uint64_t k) { return e.key < k; }); };
  for (size_t i = 0; i < tris.size(); i++) {
    const Tri &t = tris[i];
    const Flat &f = flat_[i];
    if (t.mat == M_LEAF || t.mat == M_FENCE) continue;
    int a0, a1, b0, b1;
    cells(f, a0, a1, b0, b1);
    const int nx = (int)lrintf(t.n.x * nq), ny = (int)lrintf(t.n.y * nq), nz = (int)lrintf(t.n.z * nq);
    for (int a = a0; a <= a1; a++)
      for (int b = b0; b <= b1; b++) {
        const int s = (int)floorf(height(f, (a + .5f) * CELL, (b + .5f) * CELL) / SLAB);
        for (int ds = -1; ds <= 1; ds++) {
          const uint64_t key = hash(nx, ny, nz, s + ds, a, b);
          for (auto it = first(key); it != grid.end() && it->key == key && it->tri < (int)i; ++it) {
            const Tri &o = tris[it->tri];
            const Flat &g = flat_[it->tri];
            if (g.w != f.w || dot(t.n, o.n) < .999f || (t.fam == FM_PANE && o.fam == FM_PANE)) continue;
            // each pair is judged once: in the cell where their boxes begin to overlap
            const vec2 lo{std::max(f.lo.x, g.lo.x), std::max(f.lo.y, g.lo.y)}, hi{std::min(f.hi.x, g.hi.x), std::min(f.hi.y, g.hi.y)};
            if (hi.x <= lo.x || hi.y <= lo.y || (int)floorf(lo.x / CELL) != a || (int)floorf(lo.y / CELL) != b) continue;
            const std::vector<vec2> p = shared(f, g);
            if (p.size() < 3) continue;
            vec2 mid{0, 0};
            float round = 0;
            for (size_t j = 0; j < p.size(); j++) {
              mid = mid + p[j];
              round += len(p[(j + 1) % p.size()] - p[j]);
            }
            mid = mid * (1.f / p.size());
            const float nw = fabsf(Bvh::axis(t.n, f.w)), area = fabsf(area2(p)) / nw;
            if (area < .004f || area / std::max(round, .01f) < .004f) continue;
            const float gap = fabsf(height(f, mid.x, mid.y) - height(g, mid.x, mid.y)) * nw;
            if (gap > GAP || (isDecal(t.mat) != isDecal(o.mat) && gap < .0005f)) continue;
            if (looksAlike(t, f, o, g, mid)) continue;
            float xyz[3];
            xyz[f.u] = mid.x;
            xyz[f.v] = mid.y;
            xyz[f.w] = height(f, mid.x, mid.y);
            const vec3 at{xyz[0], xyz[1], xyz[2]};
            if (!box.has(at) || (t.n.y < -.9f && at.y < terrainY(at.x, at.z) + .3f) || at.y < waterY(at) - .8f || buried(bvh, at, t.n)) continue;  // also out of sight under the water
            rep.add("zfight", whoOf(*t.v[0]), whoOf(*o.v[0]), area, lod, at, at + t.n * 5.f + vec3{.8f, 1.2f, .8f}, t.mat, where);
          }
        }
      }
  }
}

// ---- tiles ------------------------------------------------------------------
struct Built {
  Mesh mesh, glass;
  std::vector<Solid> sol;
};
static std::unique_ptr<Built> buildTile(const Tile &t) {
  Kit *k = new Kit;
  World::buildNear(t, *k);
  auto b = std::make_unique<Built>();
  b->mesh = std::move(k->mesh);
  b->glass = std::move(k->glass);
  b->sol = std::move(k->sol);
  delete k;
  return b;
}
static Box reach(const Tile &t) {  // where its geometry can lie
  float x1 = t.x1;
  if (t.kind == TK_JERSEY && t.a == 3 && t.z0 < OIL_Z1 && t.z1 > YARD_Z0) x1 = std::max(x1, (float)YARD_X);
  return {t.x0 - 60, x1 + 60, t.z0 - 60, t.z1 + 60};
}

// ---- what one sees ----------------------------------------------------------
struct Scene {
  std::vector<Tri> tris;
  Bvh bvh;
  std::vector<const Solid *> sol;
  bool inside(vec3 p) const {
    for (const Solid *s : sol) {
      float u, v;
      if (s->y0 < p.y && s->local(p.x, p.z, u, v, .3f) && s->top(u) > p.y - .3f) return true;
    }
    return false;
  }
  float floorAt(float x, float z, float headroom) const {
    const float land = terrainY(x, z);
    float y = land;
    for (const Solid *s : sol) {
      float u, v;
      if (!s->local(x, z, u, v)) continue;
      const float top = s->top(u);
      if (top > y && top <= land + headroom) y = top;
    }
    return y;
  }
};
static void look(const Scene &sc, vec3 eye, bool aerial, const char *where, Report &rep) {
  const int N = aerial ? 700 : 600;
  struct Seen {
    int tri;
    float t;
    vec3 d;
  };
  std::vector<Seen> bad;
  int hits = 0, behind = 0;
  for (int i = 0; i < N; i++) {
    const float y = aerial ? -1 + .8f * (i + .5f) / N : -.9f + 1.5f * (i + .5f) / N, r = sqrtf(std::max(0.f, 1 - y * y)), a = i * 2.399963f;
    const vec3 d{cosf(a) * r, y, sinf(a) * r};
    float t;
    const int h = sc.bvh.hit(eye, d, aerial ? 70.f : 40.f, true, &t);
    if (h < 0) continue;
    hits++;
    const Tri &q = sc.tris[h];
    if (dot(d, q.n) <= .02f) continue;
    behind++;
    bad.push_back({h, t, d});
  }
  if (behind * 4 > hits) return;  // inside something that needs no walls from in here
  for (const Seen &s : bad) {
    const Tri &q = sc.tris[s.tri];
    const bool culled = q.fam == FM_WALL || q.fam == FM_GROUND;
    if (!culled && q.mat != M_GRASS && q.mat != M_ROCK) continue;
    const vec3 point = eye + s.d * s.t;
    // the slack of the ray test grows with the triangle: past the edge of a long one there is no face to see from behind
    const float over = std::max({std::min({q.a.x, q.b.x, q.c.x}) - point.x, point.x - std::max({q.a.x, q.b.x, q.c.x}), std::min({q.a.y, q.b.y, q.c.y}) - point.y,
                                 point.y - std::max({q.a.y, q.b.y, q.c.y}), std::min({q.a.z, q.b.z, q.c.z}) - point.z, point.z - std::max({q.a.z, q.b.z, q.c.z})});
    if (over > .0005f) continue;
    // the water is one sheet, part of no tile: what lies beyond it is hidden, except down a tunnel's open cut
    if (eye.y > WATER_Y && point.y < WATER_Y) {
      const vec3 wet = eye + s.d * (s.t * (eye.y - WATER_Y) / (eye.y - point.y));
      if (!inTunnelOpenCut(wet.x, wet.z)) continue;
    }
    rep.add(culled ? "seethrough" : "backlit", whoOf(*q.v[0]), whoOf(*q.v[0]), 1, 0, eye + s.d * s.t, eye, q.mat, where);
  }
}

static const char *kindName(TileKind k) {
  static const char *n[] = {"block", "shore", "east", "park", "edgeN", "edgeS", "bridge", "jersey", "airfield", "water", "tunnel"};
  return n[k];
}

// ---- the sweep --------------------------------------------------------------
static constexpr float SWEEP = 96.f;  // one cell is looked at with every tile that reaches into it
static void sweepCell(int cx, int cz, const std::vector<const Tile *> &near_, std::map<int, std::unique_ptr<Built>> &cache, Report &rep) {
  const Box box{cx * SWEEP, (cx + 1) * SWEEP, cz * SWEEP, (cz + 1) * SWEEP}, wide{box.x0 - 45, box.x1 + 45, box.z0 - 45, box.z1 + 45};
  Scene sc;
  const char *where = "city";
  for (const Tile *t : near_) {
    auto &b = cache[t->id];
    if (!b) b = buildTile(*t);
    where = kindName(t->kind);
    for (const Mesh *m : {&b->mesh, &b->glass}) {
      for (size_t i = 0; i + 2 < m->i.size(); i += 3) {
        const vec3 p = m->v[m->i[i]].p, q = m->v[m->i[i + 1]].p, r = m->v[m->i[i + 2]].p;
        if (std::max({p.x, q.x, r.x}) < wide.x0 || std::min({p.x, q.x, r.x}) > wide.x1 || std::max({p.z, q.z, r.z}) < wide.z0 ||
            std::min({p.z, q.z, r.z}) > wide.z1)
          continue;
        addTri(sc.tris, *m, m->i[i], m->i[i + 1], m->i[i + 2]);
      }
    }
    for (const Solid &s : b->sol) sc.sol.push_back(&s);
  }
  if (sc.tris.empty()) return;
  sc.bvh.build(sc.tris);
  coplanar(sc.tris, sc.bvh, box, 0, where, rep);

  auto dry = [](float x, float z) { return !inRiver(x, z) && !inTunnelOpenCut(x, z) && waterY(x, z) < -100.f; };
  auto tiled = [&](float x, float z) {
    for (const Tile *t : near_)
      if (x >= t->x0 && x < t->x1 && z >= t->z0 && z < t->z1) return true;
    return false;
  };
  // eyes: along the ground, and a looser net overhead
  for (float x = box.x0 + 5; x < box.x1; x += 12)
    for (float z = box.z0 + 5; z < box.z1; z += 12) {
      if (!tiled(x, z) || !dry(x, z)) continue;
      const vec3 eye{x, sc.floorAt(x, z, 2.8f) + 1.7f, z};
      if (!sc.inside(eye)) look(sc, eye, false, where, rep);
    }
  for (float x = box.x0 + 16; x < box.x1; x += 32)
    for (float z = box.z0 + 16; z < box.z1; z += 32) {
      if (!tiled(x, z)) continue;
      const vec3 eye{x, terrainY(x, z) + 28, z};
      if (!sc.inside(eye)) look(sc, eye, true, where, rep);
    }

  // land that is not drawn: the highest face turned up over every square metre
  constexpr int N = (int)SWEEP;
  std::vector<float> top(N * N, -1e9f);
  for (const Tri &t : sc.tris) {
    // anything that shows from above counts, however steep; a culled face only from its front
    const bool culled = t.fam == FM_WALL || t.fam == FM_GROUND;
    if (culled ? t.n.y < .02f : fabsf(t.n.y) < .02f) continue;
    const float x0 = std::min({t.a.x, t.b.x, t.c.x}), x1 = std::max({t.a.x, t.b.x, t.c.x}), z0 = std::min({t.a.z, t.b.z, t.c.z}),
                z1 = std::max({t.a.z, t.b.z, t.c.z});
    const float den = (t.b.z - t.c.z) * (t.a.x - t.c.x) + (t.c.x - t.b.x) * (t.a.z - t.c.z);
    if (fabsf(den) < 1e-7f) continue;
    for (int i = std::max(0, (int)(x0 - box.x0 - .5f)); i <= std::min(N - 1, (int)(x1 - box.x0)); i++)
      for (int j = std::max(0, (int)(z0 - box.z0 - .5f)); j <= std::min(N - 1, (int)(z1 - box.z0)); j++) {
        const float x = box.x0 + i + .5f, z = box.z0 + j + .5f;
        const float u = ((t.b.z - t.c.z) * (x - t.c.x) + (t.c.x - t.b.x) * (z - t.c.z)) / den,
                    v = ((t.c.z - t.a.z) * (x - t.c.x) + (t.a.x - t.c.x) * (z - t.c.z)) / den;
        if (u < -.001f || v < -.001f || u + v > 1.001f) continue;
        top[j * N + i] = std::max(top[j * N + i], u * t.a.y + v * t.b.y + (1 - u - v) * t.c.y);
      }
  }
  std::vector<uint8_t> hole(N * N, 0);
  for (int j = 0; j < N; j++)
    for (int i = 0; i < N; i++) {
      const float x = box.x0 + i + .5f, z = box.z0 + j + .5f;
      if (!tiled(x, z) || !dry(x, z)) continue;
      // on a slope the drawing may lie below the walked height by as much as the land climbs in two metres
      const float h = terrainY(x, z);
      float relief = 0;
      for (const vec2 d : {vec2{2, 0}, vec2{-2, 0}, vec2{0, 2}, vec2{0, -2}}) relief = std::max(relief, fabsf(terrainY(x + d.x, z + d.y) - h));
      hole[j * N + i] = top[j * N + i] < h - .35f - relief;
    }
  std::vector<int> todo;
  for (int s = 0; s < N * N; s++) {
    if (hole[s] != 1) continue;
    todo.assign(1, s);
    hole[s] = 2;
    vec2 sum{0, 0};
    int n = 0;
    while (!todo.empty()) {
      const int q = todo.back(), i = q % N, j = q / N;
      todo.pop_back();
      sum = sum + vec2{box.x0 + i + .5f, box.z0 + j + .5f};
      n++;
      const int next[4] = {i ? q - 1 : -1, i < N - 1 ? q + 1 : -1, j ? q - N : -1, j < N - 1 ? q + N : -1};
      for (int k : next)
        if (k >= 0 && hole[k] == 1) {
          hole[k] = 2;
          todo.push_back(k);
        }
    }
    if (n < 6) continue;
    const vec2 c = sum * (1.f / n);
    const vec3 at{c.x, terrainY(c.x, c.y), c.y};
    rep.add("hole", 0, 0, (float)n, 0, at, at + vec3{9, 9, 9}, 0, where, (cx + 512) * 1024 + (cz + 512));
  }
}

static std::atomic<long long> levelTris[2][LODS];  // near and far meshes: what each detail level of the city costs to draw

static void checkLevels(const Mesh &m, float grain, int from, const char *where, Report &rep) {
  if (m.i.empty()) return;
  const Cooked c = cook(m, grain);
  if (strcmp(where, "model"))
    for (const Chunk &k : c.ch)
      for (int l = 0; l < LODS; l++) levelTris[!strcmp(where, "far")][l] += k.n[l] / 3;
  for (int l = from; l < LODS; l++) {
    std::vector<Tri> t;
    addLevel(t, m, c, l);
    Bvh bvh;
    bvh.build(t);
    coplanar(t, bvh, {-1e9f, 1e9f, -1e9f, 1e9f}, l, where, rep);
  }
}

// at: x, z and radius to keep to. A radius of 0 takes the whole city, a negative one only the prop and vehicle models.
static int run(const std::string &outPath, vec2 at, float radius) {
  Report rep;
  const int nThreads = std::max(1u, std::min(12u, std::thread::hardware_concurrency()));
  auto parallel = [&](int n, const std::function<void(int)> &job) {
    std::atomic<int> next{0};
    std::vector<std::thread> t;
    for (int k = 0; k < nThreads; k++)
      t.emplace_back([&] {
        for (int i; (i = next++) < n;) job(i);
      });
    for (auto &q : t) q.join();
  };
  auto wanted = [&](const Box &b) {
    if (radius <= 0) return radius == 0;
    return at.x + radius > b.x0 && at.x - radius < b.x1 && at.y + radius > b.z0 && at.y - radius < b.z1;
  };
  std::vector<const Tile *> tiles;
  for (const auto &t : W.tile)
    if (t->kind != TK_WATER && wanted({t->x0, t->x1, t->z0, t->z1})) tiles.push_back(t.get());

  // Cells by column, so that a worker can keep the tiles of the cell it has just left.
  std::map<int, std::map<int, std::vector<const Tile *>>> columns;
  for (const Tile *t : tiles)
    for (int x = (int)floorf(t->x0 / SWEEP); x <= (int)floorf((t->x1 - .01f) / SWEEP); x++)
      for (int z = (int)floorf(t->z0 / SWEEP); z <= (int)floorf((t->z1 - .01f) / SWEEP); z++)
        if (wanted({x * SWEEP, (x + 1) * SWEEP, z * SWEEP, (z + 1) * SWEEP})) columns[x][z];
  for (auto &col : columns)
    for (auto &cell : col.second) {
      const float x0 = col.first * SWEEP - 45, x1 = x0 + SWEEP + 90, z0 = cell.first * SWEEP - 45, z1 = z0 + SWEEP + 90;
      for (const auto &t : W.tile) {
        if (t->kind == TK_WATER) continue;
        const Box r = reach(*t);
        if (r.x1 - 45 > x0 && r.x0 + 45 < x1 && r.z1 - 45 > z0 && r.z0 + 45 < z1) cell.second.push_back(t.get());
      }
    }
  std::vector<std::pair<int, std::map<int, std::vector<const Tile *>> *>> work;
  for (auto &col : columns) work.push_back({col.first, &col.second});
  __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "GEOMETRY sweep: %zu tiles, %zu columns, %d threads", tiles.size(), work.size(), nThreads);

  parallel((int)work.size(), [&](int k) {
    std::map<int, std::unique_ptr<Built>> cache;
    for (auto &cell : *work[k].second) {
      sweepCell(work[k].first, cell.first, cell.second, cache, rep);
      std::map<int, std::unique_ptr<Built>> keep;
      for (const Tile *t : cell.second) keep[t->id] = std::move(cache[t->id]);
      cache.swap(keep);
    }
  });
  parallel((int)tiles.size(), [&](int k) {
    const Tile &t = *tiles[k];
    {
      const auto b = buildTile(t);
      checkLevels(b->mesh, 16, 1, kindName(t.kind), rep);
      checkLevels(b->glass, 32, 1, kindName(t.kind), rep);
    }
    Kit *far = new Kit;
    World::buildFar(t, *far);
    checkLevels(far->mesh, 128, 0, "far", rep);
    delete far;
  });
#ifdef GRIDLOCK_GEOMETRY_AUDIT
  if (radius <= 0) {
    std::vector<const Mesh *> up;
    for (const Mesh &m : geometryUploads) up.push_back(&m);
    parallel((int)up.size(), [&](int k) { checkLevels(*up[k], 0, 0, "model", rep); });
  }
#endif

  for (int k = 0; k < 2; k++)
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "GEOMETRY %s triangles per detail level: %lld %lld %lld %lld", k ? "far" : "near",
                        levelTris[k][0].load(), levelTris[k][1].load(), levelTris[k][2].load(), levelTris[k][3].load());
  FILE *f = fopen(outPath.c_str(), "w");
  if (!f) {
    __android_log_print(ANDROID_LOG_ERROR, "Gridlock02", "GEOMETRY FAIL: cannot write %s", outPath.c_str());
    return 1;
  }
  for (const auto &kv : rep.all) {
    const Finding &q = kv.second;
    const std::string &type = std::get<0>(kv.first);
    if ((type == "seethrough" || type == "backlit") && q.count < 6) continue;
    const uint32_t a = std::get<1>(kv.first), b = std::get<2>(kv.first);
    fprintf(f, "%s\t%s\t%s\t%d\t%.3f\t%d\t%.2f,%.2f,%.2f\t%.2f,%.2f,%.2f\t%d\t%s\n", type.c_str(), a ? whoText(a).c_str() : "-",
            b ? whoText(b).c_str() : "-", q.count, q.area, q.lod, q.pos.x, q.pos.y, q.pos.z, q.eye.x, q.eye.y, q.eye.z, q.mat, q.where);
  }
  fclose(f);
  __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "GEOMETRY findings written: %s (%zu groups)", outPath.c_str(), rep.all.size());
  return 0;
}

}  // namespace GeoAudit
