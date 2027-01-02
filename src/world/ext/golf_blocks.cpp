#include "world/kit.h"

namespace gridlock_kit_impl {
static vec3 golfOn(float x, float z, float up = 0) { return {x, terrainY(x, z) + up, z}; }
void Kit::paintGolf() {
  for (int k = 0; k < Golf::HOLES; k++) {
    tGolfTee[k] = gAtlas.add(224, 168, [k](Paint &p) {
      const auto &q = Golf::HOLE[k];
      char no[12], par[16], yd[16];
      snprintf(no, sizeof no, "%d", k + 1);
      snprintf(par, sizeof par, "PAR %d", q.par);
      snprintf(yd, sizeof yd, "%d YDS", (int)roundf(Golf::land().len[k] * 1.0936f));
      p.all(0x173a2a);
      p.frame(0xd8c48a, 6, 3);
      p.text(no, F_COPPER, 84, 58, 64, 0xf4ead0, 96);
      p.text(par, F_COND, 32, 160, 98, 0xd8c48a, 110);
      p.text(yd, F_COND, 30, 160, 62, 0xf4ead0, 110);
      p.text(q.name, F_COPPER, 22, 112, 24, 0xd8c48a, 204);
    });
    tGolfFlag[k] = gAtlas.add(96, 64, [k](Paint &p) {
      char no[12];
      snprintf(no, sizeof no, "%d", k + 1);
      p.all(0xc2281e);
      p.text(no, F_COND, 48, 48, 16, 0xffffff, 80);
    });
  }
  tGolfGate = gAtlas.add(512, 128, [](Paint &p) {
    p.all(0x173a2a);
    p.frame(0xd8c48a, 6, 3);
    p.text("PALISADE HEIGHTS", F_COPPER, 46, 256, 66, 0xf4ead0, 470);
    p.text("GOLF CLUB  *  EST. 1924", F_COPPER, 28, 256, 24, 0xd8c48a, 470);
  });
  tGolfShop = gAtlas.add(256, 48, [](Paint &p) {
    p.all(0x2c2018);
    p.frame(0xd8c48a, 4, 2);
    p.text("PRO SHOP  *  STARTER", F_COPPER, 23, 128, 15, 0xf4ead0, 236);
  });
  tGolfCarts = gAtlas.add(256, 48, [](Paint &p) {
    p.all(0x173a2a);
    p.frame(0xd8c48a, 4, 2);
    p.text("CARTS", F_COPPER, 28, 128, 17, 0xf4ead0, 236);
  });
  tGolfRange = gAtlas.add(320, 64, [](Paint &p) {
    p.all(0xf0e8d0);
    p.frame(0x173a2a, 4, 3);
    p.text("PRACTICE RANGE", F_COPPER, 30, 160, 30, 0x173a2a, 300);
    p.text("STAY BEHIND THE LINE  *  IRONS AND WOODS", F_COND, 14, 160, 12, 0x8a2a1e, 300);
  });
  tGolf150 = gAtlas.add(64, 48, [](Paint &p) {
    p.all(0xf4f0e4);
    p.text("150", F_COND, 34, 32, 12, 0xb02a1e, 60);
  });
  tGolfSlow = gAtlas.add(128, 96, [](Paint &p) {
    p.all(0xf0d23a);
    p.frame(0x1a1a18, 5, 3);
    p.text("CARTS", F_COND, 30, 64, 54, 0x1a1a18, 110);
    p.text("5 M.P.H.", F_COND, 26, 64, 20, 0x1a1a18, 110);
  });
}

// ---- the ground ----
// Every triangle of the height grid is cut where one kind of grass ends and the next begins, along the same straight lines that Land::lie() reads. So the edges
// are sharp, nothing lies on top of anything else, and a ball on the picture of the fringe is on the fringe.
namespace {
enum { GA_PAVE, GA_PATH, GA_SAND, GA_GREEN, GA_FRINGE, GA_TEE, GA_FAIR, GA_N };
struct GolfV {
  vec3 p, n;
  vec2 uv;
  float a[GA_N];  // above 0 inside; GA_PATH: metres to the left or right of its middle
};
GolfV mixV(const GolfV &a, const GolfV &b, float t) {
  GolfV o;
  o.p = lerp(a.p, b.p, t);
  o.n = lerp(a.n, b.n, t);
  o.uv = a.uv + (b.uv - a.uv) * t;
  for (int i = 0; i < GA_N; i++) o.a[i] = lerp(a.a[i], b.a[i], t);
  return o;
}
// The parts of a convex polygon where f is above 0 and where it is not.
template <class F>
void split(const std::vector<GolfV> &p, F f, std::vector<GolfV> &in, std::vector<GolfV> &out) {
  in.clear();
  out.clear();
  for (size_t i = 0; i < p.size(); i++) {
    const GolfV &a = p[i], &b = p[(i + 1) % p.size()];
    const float u = f(a), v = f(b);
    (u > 0 ? in : out).push_back(a);
    if ((u > 0) != (v > 0)) {
      const GolfV c = mixV(a, b, u / (u - v));
      in.push_back(c);
      out.push_back(c);
    }
  }
  if (in.size() < 3) in.clear();
  if (out.size() < 3) out.clear();
}
Finish golfFinish(int layer, vec3 p) {
  const float q = landNoise(p.x * .05f, p.z * .05f), w = landNoise(p.x * .17f + 3, p.z * .17f);
  switch (layer) {
    case GA_PAVE:
      return S(0x4a4a4b, M_ASPHALT, .92f);
    case GA_PATH:
      return S(0x77726a, M_ASPHALT, .9f);
    case GA_SAND:
      return S(rgb(0xdccda2) * (.94f + .1f * w), M_ROOF, .95f);
    case GA_GREEN:
      return S(rgb(0x7ea548) * (.96f + .08f * w), M_GRASS, .9f, 0, .78f);
    case GA_FRINGE:
      return S(rgb(0x668c3c) * (.94f + .1f * w), M_GRASS, .93f, 0, .55f);
    case GA_TEE:
      return S(rgb(0x759c44) * (.94f + .1f * w), M_GRASS, .92f, 0, .9f);
    case GA_FAIR:
      return S(rgb(0x64903a) * (.86f + .2f * q), M_GRASS, .93f, 0, .65f);
    default: {  // the rough turns to straw on the hills and to sand at the lake
      const float d = Golf::inside(p.x, p.z) ? Golf::land().read(Golf::land().lake, p.x, p.z) : -9, dry = smooth(.5f, .8f, q * .7f + w * .4f),
                  shore = smooth(-3.4f, -1.2f, d) * smooth(.3f, .5f, q);
      return S(lerp(lerp(rgb(0x66773c), rgb(0x8c8044), dry * .75f), rgb(0xe0cc9c) * 1.25f, shore) * (.80f + .2f * q + .18f * w), M_GRASS, .96f);
    }
  }
}
}  // namespace
void Kit::golfGround(const Rect &t, bool fine) {
  const Golf::Land &L = Golf::land();
  const int g = fine ? 1 : 2;  // cells of the grid to a cell of the mesh
  const float s = Golf::STEP * g;
  const int i0 = std::max(0, (int)floorf((t.x0 - Golf::X0) / s)), i1 = std::min((Golf::NX - 1) / g, (int)ceilf((t.x1 - Golf::X0) / s)),
            j0 = std::max(0, (int)floorf((t.z0 - Golf::Z0) / s)), j1 = std::min((Golf::NZ - 1) / g, (int)ceilf((t.z1 - Golf::Z0) / s));
  if (i1 <= i0 || j1 <= j0) return;
  const int W = i1 - i0 + 1;
  std::vector<GolfV> v(W * (j1 - j0 + 1));
  for (int j = j0; j <= j1; j++)
    for (int i = i0; i <= i1; i++) {
      const int k = j * g * Golf::NX + i * g;
      auto H = [&](int a, int b) { return L.h[std::max(0, std::min(Golf::NZ - 1, b)) * Golf::NX + std::max(0, std::min(Golf::NX - 1, a))]; };
      GolfV &q = v[(j - j0) * W + i - i0];
      const float x = Golf::X0 + i * s, z = Golf::Z0 + j * s, e = Golf::STEP;
      q.p = {x, L.h[k], z};
      q.n = norm(vec3{H(i * g - 1, j * g) - H(i * g + 1, j * g), 2 * e, H(i * g, j * g - 1) - H(i * g, j * g + 1)});
      q.uv = x > Golf::CLUB.y ? vec2{z, x} : std::max(L.fair[k], std::max(L.green[k], L.tee[k])) > -6 ? L.mown(x, z) : vec2{x, z};
      q.a[GA_PAVE] = L.pave[k];
      q.a[GA_PATH] = fine ? L.lane[k] : 60;
      q.a[GA_SAND] = L.sand[k];
      q.a[GA_GREEN] = L.green[k];
      q.a[GA_FRINGE] = L.green[k] + Golf::Land::FRINGE;
      q.a[GA_TEE] = L.tee[k];
      q.a[GA_FAIR] = L.fair[k];
    }
  MB m = mb();
  std::vector<int> seen(v.size() * (GA_N + 1), -1);
  auto emit = [&](const std::vector<GolfV> &p, int layer) {
    uint32_t id[16];
    const int n = std::min<int>(16, (int)p.size());
    for (int i = 0; i < n; i++) {
      m.st = golfFinish(layer, p[i].p);
      id[i] = m.vert(p[i].p, p[i].n, layer == GA_GREEN ? vec2{p[i].p.x, p[i].p.z} : p[i].uv);
    }
    for (int i = 1; i + 1 < n; i++)
      if (len(cross(p[i].p - p[0].p, p[i + 1].p - p[0].p)) > 1e-4f) m.tri(id[0], id[i], id[i + 1]);
  };
  std::vector<GolfV> p, in, out;
  for (int j = j0; j < j1; j++)
    for (int i = i0; i < i1; i++) {
      const float x = Golf::X0 + i * s, z = Golf::Z0 + j * s;
      if (!Golf::inside(x + .5f * s, z + .5f * s)) continue;
      const int k = (j - j0) * W + i - i0, c[4] = {k, k + 1, k + W + 1, k + W};
      const bool cut = x < t.x0 || x + s > t.x1 || z < t.z0 || z + s > t.z1;
      for (int h = 0; h < 2; h++) {
        const int q[3] = {c[0], h ? c[3] : c[2], h ? c[2] : c[1]};
        int layer = GA_N;
        bool mixed = cut;
        const float e0 = v[q[0]].a[GA_PATH], e1 = v[q[1]].a[GA_PATH], e2 = v[q[2]].a[GA_PATH], pw = Golf::PATH_W;
        const bool lane = Golf::Land::lanes(e0, e1, e2) && std::min(e0, std::min(e1, e2)) < pw && std::max(e0, std::max(e1, e2)) > -pw;
        for (int a = 0; a < GA_N && !mixed; a++) {
          const int up = a != GA_PATH ? (v[q[0]].a[a] > 0) + (v[q[1]].a[a] > 0) + (v[q[2]].a[a] > 0) : !lane ? 0 : fabsf(e0) < pw && fabsf(e1) < pw && fabsf(e2) < pw ? 3 : 1;
          if (up == 3) {
            layer = a;
            break;
          }
          mixed = up > 0;
        }
        if (!mixed) {  // most of them: whole, and sharing their corners
          uint32_t id[3];
          for (int a = 0; a < 3; a++) {
            int &o = seen[q[a] * (GA_N + 1) + layer];
            if (o < 0) {
              m.st = golfFinish(layer, v[q[a]].p);
              o = (int)m.vert(v[q[a]].p, v[q[a]].n, layer == GA_GREEN ? vec2{v[q[a]].p.x, v[q[a]].p.z} : v[q[a]].uv);
            }
            id[a] = o;
          }
          m.tri(id[0], id[1], id[2]);
          continue;
        }
        p = {v[q[0]], v[q[1]], v[q[2]]};
        if (cut) {
          split(p, [&](const GolfV &a) { return a.p.x - t.x0; }, in, out), p = in;
          split(p, [&](const GolfV &a) { return t.x1 - a.p.x; }, in, out), p = in;
          split(p, [&](const GolfV &a) { return a.p.z - t.z0; }, in, out), p = in;
          split(p, [&](const GolfV &a) { return t.z1 - a.p.z; }, in, out), p = in;
        }
        auto rest = [&](int from) {  // the kinds from this one on
          for (int a = from; a < GA_N && !p.empty(); a++) {
            split(p, [&](const GolfV &b) { return b.a[a]; }, in, out);
            if (!in.empty()) emit(in, a);
            p = out;
          }
          if (!p.empty()) emit(p, GA_N);
        };
        static_assert(GA_PAVE == 0 && GA_PATH == 1, "the path is cut by hand");
        split(p, [&](const GolfV &b) { return b.a[GA_PAVE]; }, in, out);
        if (!in.empty()) emit(in, GA_PAVE);
        p = out;
        if (lane && !p.empty()) {  // one side of the path, the path, and the other side
          split(p, [&](const GolfV &b) { return b.a[GA_PATH] - pw; }, in, out);
          const std::vector<GolfV> right = in;
          p = out;
          split(p, [&](const GolfV &b) { return b.a[GA_PATH] + pw; }, in, out);
          p = out;
          if (!in.empty()) emit(in, GA_PATH);
          rest(GA_PATH + 1);
          p = right;
        }
        rest(GA_PATH + 1);
      }
    }
  if (fine) return;
  // from afar the grid is too coarse for the cart paths: thin strips just above it
  m.st = golfFinish(GA_PATH, {});
  for (const auto &w : L.way)
    for (size_t i = 0; i + 2 < w.size(); i += 2) {
      const vec2 a = w[i], b = w[i + 2], d = b - a;
      const float l = sqrtf(d.x * d.x + d.y * d.y);
      if (l < .5f || !t.has((a.x + b.x) * .5f, (a.y + b.y) * .5f) || L.read(L.pave, a.x, a.y) > 0) continue;
      const vec2 o = vec2{-d.y, d.x} * (Golf::PATH_W / l);
      m.quadFacing(golfOn(a.x - o.x, a.y - o.y, .12f), golfOn(a.x + o.x, a.y + o.y, .12f), golfOn(b.x + o.x, b.y + o.y, .12f), golfOn(b.x - o.x, b.y - o.y, .12f), {0, 1, 0});
    }
}

// ---- water, its banks and the two stone bridges ----
void Kit::golfWater(const Rect &t, bool fine) {
  const Golf::Land &L = Golf::land();
  MB m = mb();
  const Finish water = S(0x2b4440, M_RIVER, .05f, 0, 0);
  for (float z = Golf::Z0; z < Golf::Z1; z += 8)
    for (float x = Golf::X0; x < Golf::X1; x += 8) {
      if (!t.has(x + 4, z + 4) || L.read(L.lake, x + 4, z + 4) < -7.5f) continue;
      const float y = z < -1380 ? Golf::POND_Y5 : Golf::LAKE_Y;
      m.st = water;
      m.quad({x, y, z + 8}, {x + 8, y, z + 8}, {x + 8, y, z}, {x, y, z});
    }
  // the brook: a strip that dips under its banks
  for (size_t i = 0; i + 1 < L.brook.size(); i++) {
    const vec3 a = L.brook[i], b = L.brook[i + 1];
    if (!t.has((a.x + b.x) * .5f, (a.z + b.z) * .5f) || L.read(L.lake, b.x, b.z) > 1.5f || L.read(L.lake, a.x, a.z) > 1.5f) continue;
    auto side = [&](size_t k) {
      const vec3 d = flat(L.brook[std::min(L.brook.size() - 1, k + 1)] - L.brook[k ? k - 1 : 0]);
      return norm(vec3{-d.z, 0, d.x}) * 2.7f;
    };
    const vec3 u = side(i), w = side(i + 1);
    m.st = water;
    m.quadFacing(a - u, a + u, b + w, b - w, {0, 1, 0});
  }
  for (const auto &c : L.culvert) {
    if (!t.has(c.p.x, c.p.y)) continue;
    const float yaw = atan2f(c.d.y, c.d.x), top = terrainY(c.p.x, c.p.y);
    MB q = mb();
    q.X = mAt({c.p.x, 0, c.p.y}, yaw);
    const Finish stone = S(0x8d867a, M_STONE, .92f, 0, .7f), cap = S(0xb0a894, M_STONE, .85f, 0, 1);
    for (float o : {-1.f, 1.f}) {
      const float z = o * 2.15f;
      q.st = stone;
      q.bbox({-4.2f, c.y - .7f, z - .22f}, {4.2f, top + .42f, z + .22f}, 4);
      q.st = cap;
      q.bbox({-4.35f, top + .42f, z - .3f}, {4.35f, top + .56f, z + .3f});
      for (float x : {-4.2f, 4.2f}) q.bbox({x - .32f, top - 1.2f, z - .32f}, {x + .32f, top + .78f, z + .32f}, 4);
      if (!fine) continue;
      solid(SOL_BOX, {c.p.x - sinf(yaw) * z, 0, c.p.y + cosf(yaw) * z}, {4.3f, 0, .28f}, yaw, c.y - .7f, top + .56f, top + .56f, SF_CONCRETE);
      // the mouth: a dark arch with a ring of cut stone round it
      const float f = z + o * .232f;
      auto at = [&](float r, int k) { return vec3{cosf(PI * k / 10) * r, c.y - .1f + sinf(PI * k / 10) * r * .95f, f}; };
      for (int k = 0; k < 10; k++) {
        q.st = S(0x0c0e0d, M_PLAIN, .95f);
        const uint32_t v = q.vert({0, c.y - .1f, f}, {0, 0, o}, {0, 0});
        q.vert(at(.95f, o > 0 ? k : k + 1), {0, 0, o}, {0, 0});
        q.vert(at(.95f, o > 0 ? k + 1 : k), {0, 0, o}, {0, 0});
        q.tri(v, v + 1, v + 2);
        q.st = cap;
        const vec3 up{0, 0, o * .03f};
        q.quadFacing(at(.95f, k) + up, at(1.2f, k) + up, at(1.2f, k + 1) + up, at(.95f, k + 1) + up, {0, 0, o});
      }
    }
  }
  if (!fine) return;
  // reeds, rocks and rushes along the shore
  for (float z = std::max(t.z0, Golf::Z0); z < std::min(t.z1, Golf::Z1); z += 2.6f)
    for (float x = std::max(t.x0, Golf::X0); x < std::min(t.x1, Golf::X1); x += 2.6f) {
      const float e = L.read(L.lake, x, z), br = L.read(L.stream, x, z);
      if (e < -3 && br < 0) continue;
      Rng r((unsigned)(int)(x * 11) * 73856093u ^ (unsigned)(int)(z * 11) * 19349663u);
      const float a = x + r.r(-1, 1), b = z + r.r(-1, 1), d = L.read(L.lake, a, b), w = L.water(a, b), y = terrainY(a, b), deep = w - y;
      if (w < 0 || deep > .55f || deep < -.5f || !t.has(a, b) || L.read(L.path, a, b) < 3.4f) continue;
      const bool brook = d < -3;
      if (!brook && landNoise(a * .07f + 5, b * .07f) < .46f) {
        if (r.chance(.22f)) {
          m.st = S(rgb(0x7d776c) * r.r(.8f, 1.15f), M_ROCK, .95f);
          const float u = lerp(x, a, .3f), v = lerp(z, b, .3f);  // apart from each other
          m.ball({u, terrainY(u, v) + .05f, v}, {r.r(.3f, .7f), r.r(.2f, .42f), r.r(.3f, .7f)}, 7, 4);
        }
        continue;
      }
      if (!r.chance(brook ? .3f : .8f) || L.read(L.fair, a, b) > -4) continue;
      const int n = brook ? 8 : 15;
      for (int i = 0; i < n; i++) {
        const float q = r.r(0, TAU), u = r.r(0, .8f), h = (brook ? .6f : 1.f) * r.r(.8f, 1.7f), c = r.r(0, TAU), wd = r.r(.012f, .024f);
        const vec3 o = golfOn(a + cosf(q) * u, b + sinf(q) * u, -.05f), tip = o + vec3{r.r(-.25f, .25f) * h, h, r.r(-.25f, .25f) * h}, s{cosf(c) * wd, 0, sinf(c) * wd};
        m.st = S(rgb(r.chance(.45f) ? 0xa8965a : 0x707a3c) * r.r(.75f, 1.1f), M_PLAIN, .9f);
        m.quad(o - s, o + s, tip + s * .3f, tip - s * .3f);
        if (!brook && i % 5 == 0) {
          m.st = S(0x4a3018, M_CLOTH, .95f);
          m.cyl(tip - vec3{0, .05f, 0}, tip + vec3{0, .17f, 0}, .022f, .02f, 5);
        }
      }
    }
  // a jetty on the south shore
  const float jx = -2640, jz = -1034;
  if (t.has(jx, jz)) {
    const float y = Golf::LAKE_Y + .55f;
    float z1 = jz;
    while (terrainY(jx, z1) < y - .05f && z1 < jz + 16) z1 += .5f;
    m.st = S(0x7a6a54, M_WOOD, .9f, 0, .3f);
    m.bbox({jx - 1, y - .12f, z1 - 15}, {jx + 1, y, z1 + .5f});
    m.bbox({jx - 2.6f, y - .124f, z1 - 18}, {jx + 2.6f, y - .004f, z1 - 15.002f});
    solidBox({jx - 1, y - .12f, z1 - 15}, {jx + 1, y, z1 + .5f}, SF_WOOD, true);
    solidBox({jx - 2.6f, y - .12f, z1 - 18}, {jx + 2.6f, y, z1 - 15}, SF_WOOD, true);
    m.st = S(0x5a4a38, M_WOOD, .95f, 0, .8f);
    for (float z : {z1 - 17.8f, z1 - 15.2f, z1 - 10, z1 - 5})
      for (float s : {-1.f, 1.f}) {
        const float x = jx + s * (z < z1 - 14 ? 2.72f : 1.12f);
        m.cyl({x, Golf::LAKE_Y - 2.3f, z}, {x, y + .55f, z}, .11f, .1f, 7);
      }
    prop(PR_BENCH, {jx, y, z1 - 17.3f}, PI);
  }
}

void Kit::golfTrees(const Rect &t, bool fine) {
  East e(*this, fine);
  for (const Golf::Tree &q : Golf::land().tree) {
    if (!t.has(q.x, q.z)) continue;
    Rng r(q.seed);
    e.bigTree(q.x, q.z, q.h, q.kind == 2 ? 0x34502c : East::autumn(r, q.x, q.z), q.seed, q.kind);
  }
}

// ---- the wild parts ----  ledges of grey rock, tall dry grass and red bushes wherever nobody mows
void Kit::golfWild(const Rect &t, bool fine) {
  const Golf::Land &L = Golf::land();
  MB m = mb();
  auto wild = [&](float x, float z, float r) {  // r metres of rough all round
    if (!Golf::inside(x, z) || Golf::rim(x, z) < r + 3) return false;
    return L.read(L.fair, x, z) < -r - 3 && L.read(L.green, x, z) < -r - 5 && L.read(L.tee, x, z) < -r - 3 && L.read(L.sand, x, z) < -r - 1 && L.read(L.path, x, z) > r + 3 &&
           L.read(L.pave, x, z) < -r - 3 && L.read(L.lake, x, z) < -r;
  };
  auto boulder = [&](float x, float z, float s, Rng &r) {
    const vec3 h{s * r.r(.8f, 1.3f), s * r.r(.55f, .8f), s * r.r(.7f, 1.1f)};
    const vec3 p = golfOn(x, z, h.y * .25f);
    m.st = S(rgb(0x807b72) * r.r(.85f, 1.12f), M_ROCK, .95f);
    m.ball(p, h, s > 1 ? 10 : 7, s > 1 ? 6 : 4);
    if (fine && s > .45f) solid(SOL_CYL, p, {(h.x + h.z) * .45f, 0, (h.x + h.z) * .45f}, 0, p.y - h.y, p.y + h.y * .8f, p.y + h.y * .8f, SF_CONCRETE);
  };
  const float g = 23;
  for (int j = (int)floorf(t.z0 / g); j <= (int)floorf(t.z1 / g); j++)
    for (int i = (int)floorf(t.x0 / g); i <= (int)floorf(t.x1 / g); i++) {
      Rng r((unsigned)i * 73856093u ^ (unsigned)j * 19349663u);
      const float x = (i + r.r(.15f, .85f)) * g, z = (j + r.r(.15f, .85f)) * g, R = r.r(2.4f, 5.2f);
      if (!t.has(x, z) || x > Golf::CLUB.x - 15 && z > Golf::CLUB.z - 15 || landNoise(x * .019f + 3, z * .019f) < .44f || !wild(x, z, R)) continue;
      bool tree = false;
      L.near(x, z, R + 2, [&](const Golf::Tree &q) { tree |= (q.x - x) * (q.x - x) + (q.z - z) * (q.z - z) < (R + .6f) * (R + .6f); });
      if (tree) continue;
      bool line = false;  // nothing hard where the ball should fly
      for (int k = 0; k < Golf::HOLES; k++) line |= Golf::Land::along(L.mid[k], {x, z}) < 22;
      if (line) continue;
      const float yaw = r.r(0, TAU);
      for (int k = 0; k < 5; k++) {  // a ledge of bare rock: big stones, half sunk, in a row
        const float a = (k - 2) * .42f * R, b = r.r(-.28f, .28f) * R, px = x + cosf(yaw) * a - sinf(yaw) * b, pz = z + sinf(yaw) * a + cosf(yaw) * b, s = R * r.r(.34f, .5f) * (1.15f - .16f * abs(k - 2));
        const vec3 c = golfOn(px, pz, -s * .1f), h{s * 1.25f, s * r.r(.55f, .85f), s * .9f};
        m.X = mAt(c, yaw + r.r(-.5f, .5f));
        m.st = S(rgb(0x858078) * r.r(.88f, 1.1f), M_ROCK, .95f);
        m.ball({0, 0, 0}, h, fine ? 11 : 7, fine ? 7 : 4);
        m.X = mTrans({0, 0, 0});
        if (fine) solid(SOL_CYL, c, {s * .92f, 0, s * .92f}, 0, c.y - 1, c.y + h.y * .85f, c.y + h.y * .85f, SF_CONCRETE);
      }
      std::vector<vec3> lie;  // x, z and radius of those around it
      for (int k = 0; k < 4; k++) {
        const float a = r.r(0, TAU), d = R * r.r(1.15f, 1.8f), bx = x + cosf(a) * d * 1.2f, bz = z + sinf(a) * d, s = r.r(.3f, 1.1f);
        if (!fine && s < .7f) continue;
        bool free_ = wild(bx, bz, 1);
        for (const vec3 &q : lie) free_ &= Golf::Land::len2({q.x - bx, q.y - bz}) > (q.z + s * 1.3f) * (q.z + s * 1.3f);
        if (!free_) continue;
        lie.push_back({bx, bz, s * 1.3f});
        boulder(bx, bz, s, r);
      }
    }
  // stones in and along the brook
  Rng q(1897);
  for (size_t i = 0; i + 1 < L.brook.size(); i++) {
    const vec3 a = L.brook[i], d = flat(L.brook[i + 1] - a), n = norm(vec3{-d.z, 0, d.x});
    const int c = (int)(len(d) / 1.5f) + 1;
    for (int k = 0; k < c; k++) {
      const float o = (q.chance(.5f) ? 1 : -1) * (q.chance(.2f) ? q.r(.2f, 1) : q.r(1.7f, 3.6f)), s = q.r(.22f, .85f);
      const vec3 p = a + d * ((k + q.f()) / c) + n * o;
      Rng r(q.i(1 << 20));
      if (!t.has(p.x, p.z) || (!fine && s < .6f) || L.read(L.path, p.x, p.z) < 3 || L.read(L.lake, p.x, p.z) > 1 || L.read(L.fair, p.x, p.z) > -1) continue;
      boulder(p.x, p.z, s, r);
    }
  }
  if (!fine) return;
  const float h = 3.7f;
  for (int j = (int)floorf(t.z0 / h); j <= (int)floorf(t.z1 / h); j++)
    for (int i = (int)floorf(t.x0 / h); i <= (int)floorf(t.x1 / h); i++) {
      Rng r((unsigned)i * 83492791u ^ (unsigned)j * 19349663u);
      const float x = (i + r.f()) * h, z = (j + r.f()) * h, n = landNoise(x * .045f + 11, z * .045f);
      if (!t.has(x, z) || n < .54f || x > Golf::CLUB.x - 15 && z > Golf::CLUB.z - 15 || !wild(x, z, .8f)) continue;
      if (r.chance(.09f)) {  // a bush in its autumn red
        const float s = r.r(.5f, .95f);
        for (int k = 0; k < 34; k++) {
          const vec3 v = r.dir(), p = golfOn(x, z, s * .6f) + v * vec3{s, s * .65f, s} * r.r(.45f, 1), nn = norm(v + vec3{0, .6f, 0}), u = norm(cross(nn, r.dir())), w = cross(nn, u);
          const float c = r.r(.16f, .3f);
          m.st = S(rgb(r.chance(.6f) ? 0x9a3a22 : 0xb8642a) * r.r(.7f, 1.2f), M_LEAF);
          m.quadUV(p - u * c - w * c, p + u * c - w * c, p + u * c + w * c, p - u * c + w * c, {0, 0, 1, 1});
        }
        continue;
      }
      for (int k = 0; k < 30; k++) {
        const float a = r.r(0, TAU), d = r.r(0, .9f), y = r.r(.45f, 1.05f), c = r.r(0, TAU), wd = r.r(.009f, .018f);
        const vec3 o = golfOn(x + cosf(a) * d, z + sinf(a) * d, -.05f), tip = o + vec3{r.r(-.4f, .4f) * y, y, r.r(-.4f, .4f) * y}, s{cosf(c) * wd, 0, sinf(c) * wd};
        m.st = S(rgb(r.chance(.7f) ? 0xb8a468 : 0x8a8a48) * r.r(.75f, 1.15f), M_PLAIN, .9f);
        m.quad(o - s, o + s, tip + s * .25f, tip - s * .25f);
      }
    }
}

// ---- the holes ----
void Kit::golfFlag(vec3 p, int k, bool fine) {
  MB m = mb();
  m.st = S(0xf2ecd8, M_PLAIN, .5f);
  m.cyl(p - vec3{0, .15f, 0}, p + vec3{0, 2.25f, 0}, fine ? .016f : .03f, fine ? .011f : .025f, fine ? 6 : 3, false);
  const float a = .5f + k * .13f;
  const vec3 d = yawDir(a), s{-d.z, 0, d.x};
  m.st = S({1, 1, 1}, M_SIGN, .8f);
  patch(m, fine ? 7 : 1, 1, [&](float u, float v) { return p + vec3{0, 1.84f + v * .38f - .08f * u * u, 0} + d * (u * .55f + .015f) + s * (.05f * sinf(u * 7 + k) * u); }, tGolfFlag[k]);
}
void Kit::golfHoles(const Rect &t, bool fine) {
  const Golf::Land &L = Golf::land();
  MB m = mb();
  auto hole = [&](vec2 c) {
    const vec3 p = golfOn(c.x, c.y);
    const vec3 n = L.normal(c.x, c.y), u = norm(cross(n, vec3{0, 0, 1})), w = cross(u, n);
    m.st = S(0x0a0b0a, M_PLAIN, .95f);
    const uint32_t v = m.vert(p + n * .008f, n, {0, 0});
    for (int i = 0; i <= 14; i++) m.vert(p + n * .008f + (u * cosf(TAU * i / 14) + w * sinf(TAU * i / 14)) * .075f, n, {0, 0});
    for (int i = 0; i < 14; i++) m.tri(v, v + 2 + i, v + 1 + i);
  };
  for (int k = 0; k < Golf::HOLES; k++) {
    const vec2 c = L.cup(k), o = L.teeAt(k);
    if (t.has(c.x, c.y)) {
      golfFlag(golfOn(c.x, c.y), k, fine);
      if (fine) hole(c);
    }
    // a post where 150 yards are left
    if (Golf::HOLE[k].par > 3 && fine) {
      float s = L.len[k] - 137;
      for (size_t i = 0; i + 1 < L.mid[k].size(); i++) {
        const vec2 a = L.mid[k][i], d = L.mid[k][i + 1] - a;
        const float l = sqrtf(d.x * d.x + d.y * d.y);
        if (s > l) {
          s -= l;
          continue;
        }
        const float off = -Golf::HOLE[k].side * (Golf::Land::half(k, L.len[k] - 137, L.len[k]) + 1.6f);
        const vec2 p = a + d * (s / l) + vec2{-d.y, d.x} * (off / l);
        if (t.has(p.x, p.y)) {
          const vec3 b = golfOn(p.x, p.y);
          m.st = S(0xf4f0e4, M_PLAIN, .7f);
          m.bbox(b + vec3{-.05f, -.2f, -.05f}, b + vec3{.05f, 1.1f, .05f}, 4);
          decal(m, b + vec3{.062f, .72f, .13f}, {0, 0, -.26f}, {0, .2f, 0}, tGolf150);
          m.bbox(b + vec3{-.056f, .7f, -.14f}, b + vec3{.056f, .94f, .14f});
          solid(SOL_BOX, b, {.06f, 0, .06f}, 0, b.y - .2f, b.y + 1.1f, b.y + 1.1f, SF_WOOD, true);
        }
        break;
      }
    }
    if (!fine || !t.has(o.x, o.y)) continue;
    const float yaw = L.teeYaw(k);
    const vec2 f{cosf(yaw), sinf(yaw)}, r{-f.y, f.x};
    auto P = [&](float a, float b, float up = 0) { return golfOn(o.x + f.x * a + r.x * b, o.y + f.y * a + r.y * b, up); };
    for (int s = 0; s < 3; s++)  // markers: red, white, blue
      for (float d : {-2.6f, 2.6f}) {
        m.st = S(s == 0 ? 0xc22a20 : s == 1 ? 0xf0ece0 : 0x24408a, M_PLAIN, .35f);
        m.ball(P(4.6f - s * 4.2f, d, .06f), {.09f, .09f, .09f}, 9, 6);
      }
    const float sd = (float)Golf::HOLE[k].side;
    {  // the sign, read from the path
      const vec3 b = P(1.5f, sd * 7.2f);
      const float a = yaw + (sd > 0 ? PI / 2 : -PI / 2);
      MB q = mb();
      q.X = mAt(b, a);
      q.st = S(0x5a4632, M_WOOD, .9f, 0, .5f);
      for (float z : {-.62f, .62f}) q.bbox({-.06f, -.3f, z - .06f}, {.06f, 1.55f, z + .06f}, 4);
      q.bbox({-.035f, .62f, -.56f}, {.035f, 1.45f, .56f});
      decal(q, {.04f, .65f, .52f}, {0, 0, -1.04f}, {0, .78f, 0}, tGolfTee[k]);
      decal(q, {-.04f, .65f, -.52f}, {0, 0, 1.04f}, {0, .78f, 0}, tGolfTee[k]);
      solid(SOL_BOX, b, {.07f, 0, .68f}, a, b.y - .3f, b.y + 1.55f, b.y + 1.55f, SF_WOOD, true);
    }
    prop(PR_BENCH, P(-2.6f, sd * 7.0f), sd > 0 ? yaw : yaw + PI);
    prop(PR_TRASH, P(-4.4f, sd * 7.2f), 0);
    {  // ball washer with its towel
      const vec3 b = P(-.6f, sd * 6.8f);
      m.st = S(0x2a5a3a, M_METAL, .5f);
      m.cyl(b - vec3{0, .2f, 0}, b + vec3{0, .85f, 0}, .035f, .035f, 7, false);
      m.cyl(b + vec3{0, .85f, 0}, b + vec3{0, 1.12f, 0}, .1f, .1f, 10);
      m.st = S(0xb02a1e, M_PLAIN, .4f);
      m.ball(b + vec3{0, 1.24f, 0}, {.05f, .05f, .05f}, 8, 5);
      m.st = S(0xe8e4d8, M_CLOTH, .95f);
      m.bbox(b + vec3{.06f, .42f, -.1f}, b + vec3{.075f, .84f, .1f});
      solid(SOL_CYL, b, {.1f, 0, .1f}, 0, b.y - .2f, b.y + 1.2f, b.y + 1.2f, SF_METAL, true);
    }
  }
  for (int i = 0; i < 3; i++) {
    const vec2 p = Golf::Land::practice(i);
    if (!t.has(p.x, p.y)) continue;
    const vec3 b = golfOn(p.x, p.y);
    m.st = S(0xf2ecd8, M_PLAIN, .5f);
    m.cyl(b, b + vec3{0, .62f, 0}, .01f, .01f, 5, false);
    m.st = S(0xe8c23a, M_CLOTH, .8f);
    plate(m, b + vec3{.01f, .6f, 0}, b + vec3{.01f, .42f, 0}, b + vec3{.24f, .48f, .01f}, b + vec3{.24f, .54f, .01f}, .006f);
    if (fine) hole(p);
  }
}

// ---- the clubhouse ----  A country house of 1924: fieldstone below, shingles above, a slate roof with gables, and a terrace over the last green.
void Kit::golfClub(bool fine) {
  const float Y = NJ_Y, B = .45f, F = 3.9f, E = B + F + 3.0f;  // ground, floor, first storey, eaves
  const float X0 = -2486, X1 = -2434, Z0 = -891, Z1 = -875;     // the house
  const vec3 o{-2460, Y, 0};
  MB m = mb();
  const Finish stone = S(0x8f8778, M_STONE, .95f, 0, .35f), trim = S(0xf0eadc, M_PLAIN, .6f), shingle = S(0x6d5a45, M_WOOD, .95f, 0, .25f), cap = S(0xb8ae9a, M_STONE, .85f, 0, 1),
               slate = S(0x454b50, M_ROOF, .9f), flag = S(0x9a9182, M_PAVER, .9f);
  // terraces: one floor all round, steps down to the lawn
  const float TX0 = X0 - 5, TX1 = X1 + 5, TZ0 = Z0 - 11, TZ1 = Z1 + 4;
  m.st = flag;
  auto deck = [&](float a, float b, float c, float d) { m.quad({a, Y + B, d}, {b, Y + B, d}, {b, Y + B, c}, {a, Y + B, c}); };
  deck(TX0, TX1, TZ0, Z0);
  deck(TX0, TX1, Z1, TZ1);
  deck(TX0, X0, Z0, Z1);
  deck(X1, TX1, Z0, Z1);
  m.st = stone;
  m.bbox({TX0, Y - .3f, TZ0}, {TX1, Y + B, TZ1}, 4 | 8);
  if (fine) solidBox({TX0, Y - .3f, TZ0}, {TX1, Y + B, TZ1}, SF_CONCRETE);
  auto steps = [&](float x, float z, float s, float hw) {  // s: which way they go down along z
    m.st = cap;
    for (int i = 0; i < 2; i++) {
      const float a = z + s * .42f * i, b = z + s * .42f * (i + 1);
      m.bbox({x - hw, Y - .1f, std::min(a, b)}, {x + hw, Y + B * (2 - i) / 3, std::max(a, b)}, 4 | (s > 0 ? 16 : 32));
    }
    if (fine) solid(SOL_WEDGE, {x, 0, z + s * .5f}, {.5f, 0, hw}, s > 0 ? -PI / 2 : PI / 2, Y - .1f, Y, Y + B, SF_CONCRETE);
  };
  for (float x : {-2478.f, -2460.f, -2442.f}) steps(x, TZ0, -1, 2.4f);
  steps(-2460, TZ1, 1, 3.2f);
  // one wall: stone to the first floor, shingles above, windows in white frames. gable: height of the gable over it
  auto wall = [&](vec3 a, vec3 r, vec3 n, float w, float top, float gable, int nx, int seed, bool door) {
    MB q = facade(a, r, n);
    q.st = stone;
    q.quad({0, B, 0}, {w, B, 0}, {w, B + F, 0}, {0, B + F, 0});
    q.st = shingle;
    q.quad({0, B + F, 0}, {w, B + F, 0}, {w, top, 0}, {0, top, 0});
    if (gable > 0) q.quad({0, top, 0}, {w, top, 0}, {w * .5f + .01f, top + gable, 0}, {w * .5f - .01f, top + gable, 0});
    q.st = trim;
    q.bbox({-.05f, B + F - .16f, 0}, {w + .05f, B + F + .12f, .1f}, 16);
    if (nx < 1) return;
    const float bw = w / nx;
    for (int i = 0; i < nx; i++) {
      const float c = (i + .5f) * bw;
      const bool dr = door && i == nx / 2;
      const float gw = dr ? 2.4f : 2.0f, y0 = dr ? B : B + .55f, y1 = B + 2.95f;
      q.st = trim;
      if (fine) {
        q.bbox({c - gw * .5f - .14f, y1, 0}, {c + gw * .5f + .14f, y1 + .2f, .12f}, 16);
        if (!dr) q.bbox({c - gw * .5f - .14f, y0 - .12f, 0}, {c + gw * .5f + .14f, y0, .16f}, 16);
        for (float s : {-1.f, 1.f}) q.bbox({c + s * (gw * .5f + .07f) - .07f, y0, 0}, {c + s * (gw * .5f + .07f) + .07f, y1, .1f}, 16 | 12);
        for (float s : {-1.f / 6, 1.f / 6}) q.bbox({c + s * gw - .025f, y0, .05f}, {c + s * gw + .025f, y1, .09f}, 16 | 12);
        q.bbox({c - gw * .5f, y1 - .75f, .05f}, {c + gw * .5f, y1 - .7f, .085f}, 16 | 3);
      }
      q.st = S(0xffffff, M_WINDOW, .1f);
      const float u = seed * 31.f + i * 3.1f;
      q.quadUV({c - gw * .5f, y0, .048f}, {c + gw * .5f, y0, .048f}, {c + gw * .5f, y1, .048f}, {c - gw * .5f, y1, .048f}, {u, y0, u + gw, y1});
      if (top < B + F + 2) continue;
      const float v0 = B + F + .9f, v1 = v0 + 1.45f, hw = .62f;
      if (fine) {
        q.st = trim;
        q.bbox({c - hw - .1f, v0 - .1f, 0}, {c + hw + .1f, v0, .1f}, 16);
        q.bbox({c - hw - .1f, v1, 0}, {c + hw + .1f, v1 + .1f, .1f}, 16);
        for (float s : {-1.f, 1.f}) q.bbox({c + s * (hw + .05f) - .05f, v0, 0}, {c + s * (hw + .05f) + .05f, v1, .08f}, 16 | 12);
        q.bbox({c - .025f, v0, .05f}, {c + .025f, v1, .08f}, 16 | 12);
        q.st = S(0x2c4a3a, M_PLAIN, .7f);
        for (float s : {-1.f, 1.f}) q.bbox({c + s * (hw + .42f) - .28f, v0, 0}, {c + s * (hw + .42f) + .28f, v1, .05f}, 16);
      }
      q.st = S(0xffffff, M_WINDOW, .1f);
      q.quadUV({c - hw, v0, .048f}, {c + hw, v0, .048f}, {c + hw, v1, .048f}, {c - hw, v1, .048f}, {u + 1, v0, u + 1 + 2 * hw, v1});
    }
  };
  const float W = X1 - X0, D = Z1 - Z0, RH = 5.6f;
  wall({X0, Y, Z1}, {1, 0, 0}, {0, 0, 1}, W, E, 0, 11, 41, true);
  wall({X1, Y, Z0}, {-1, 0, 0}, {0, 0, -1}, W, E, 0, 11, 42, true);
  wall({X1, Y, Z1}, {0, 0, -1}, {1, 0, 0}, D, E, RH, 3, 43, true);
  wall({X0, Y, Z0}, {0, 0, 1}, {-1, 0, 0}, D, E, RH, 3, 44, true);
  auto roof = [&](float a, float b, float c, float d, float h, bool ridgeX) {
    m.X = mTrans({0, Y, 0});
    if (fine)
      roof2(m, a, b, c, d, E, h, ridgeX, .6f, slate);
    else {
      m.st = slate;
      const float e = .6f;
      if (ridgeX) {
        const float k = h / ((d - c) * .5f) * e, zc = (c + d) * .5f;
        for (float s : {-1.f, 1.f}) m.quadFacing({a - e, E - k, s > 0 ? d + e : c - e}, {b + e, E - k, s > 0 ? d + e : c - e}, {b + e, E + h, zc}, {a - e, E + h, zc}, {0, 1, s});
      } else {
        const float k = h / ((b - a) * .5f) * e, xc = (a + b) * .5f;
        for (float s : {-1.f, 1.f}) m.quadFacing({s > 0 ? b + e : a - e, E - k, c - e}, {s > 0 ? b + e : a - e, E - k, d + e}, {xc, E + h, d + e}, {xc, E + h, c - e}, {s, 1, 0});
      }
    }
    m.X = mTrans({0, 0, 0});
  };
  roof(X0, X1, Z0, Z1, RH, true);
  // two cross wings with gables of their own, standing out on both sides
  for (float c : {-2476.f, -2444.f}) {
    const float a = c - 5, b = c + 5, n = Z0 - 1.6f, s = Z1 + 1.6f;
    wall({a, Y, s}, {1, 0, 0}, {0, 0, 1}, 10, E, 4.6f, 2, (int)c & 31, false);
    wall({b, Y, n}, {-1, 0, 0}, {0, 0, -1}, 10, E, 4.6f, 2, (int)c & 15, false);
    wall({b, Y, s}, {0, 0, -1}, {1, 0, 0}, 1.6f, E, 0, 0, 1, false);
    wall({a, Y, Z1}, {0, 0, 1}, {-1, 0, 0}, 1.6f, E, 0, 0, 1, false);
    wall({b, Y, Z0}, {0, 0, -1}, {1, 0, 0}, 1.6f, E, 0, 0, 1, false);
    wall({a, Y, n}, {0, 0, 1}, {-1, 0, 0}, 1.6f, E, 0, 0, 1, false);
    roof(a, b, n, s, 4.6f, false);
    if (fine) {
      solidBox({a, Y, n}, {b, Y + E, s}, SF_CONCRETE);
      solid(SOL_WEDGE, {c - 2.5f, 0, (n + s) * .5f}, {2.5f, 0, (s - n) * .5f}, 0, Y + E, Y + E, Y + E + 4.6f, SF_CONCRETE);
      solid(SOL_WEDGE, {c + 2.5f, 0, (n + s) * .5f}, {2.5f, 0, (s - n) * .5f}, PI, Y + E, Y + E, Y + E + 4.6f, SF_CONCRETE);
      for (float z : {n, s}) {  // a round window in the gable
        const float f = z < o.z && z == n ? -1.f : 1.f;
        m.st = trim;
        m.cyl({c, Y + E + 1.9f, z}, {c, Y + E + 1.9f, z + f * .09f}, .55f, .55f, 18);
        m.st = S(0xffe0a8, M_GLOW, .4f, .12f);
        m.cyl({c, Y + E + 1.9f, z + f * .09f}, {c, Y + E + 1.9f, z + f * .1f}, .43f, .43f, 18);
      }
    }
  }
  if (fine) {
    solidBox({X0, Y, Z0}, {X1, Y + E, Z1}, SF_CONCRETE);
    const float zc = (Z0 + Z1) * .5f;
    solid(SOL_WEDGE, {o.x, 0, (Z0 + zc) * .5f}, {D * .25f, 0, W * .5f}, PI / 2, Y + E, Y + E, Y + E + RH, SF_CONCRETE);
    solid(SOL_WEDGE, {o.x, 0, (Z1 + zc) * .5f}, {D * .25f, 0, W * .5f}, -PI / 2, Y + E, Y + E, Y + E + RH, SF_CONCRETE);
  }
  for (float x : {-2488.f + 1.2f, -2468.f, -2452.f, -2434.f + .8f}) {  // chimneys of fieldstone
    const bool end = x < -2480 || x > -2440;
    m.st = stone;
    m.bbox({x - .8f, end ? Y : Y + E + 2, -884.1f}, {x + .8f, Y + E + RH + 1.9f, -881.9f}, 4);
    m.st = cap;
    m.bbox({x - .95f, Y + E + RH + 1.9f, -884.25f}, {x + .95f, Y + E + RH + 2.15f, -881.75f});
    if (!fine) continue;
    m.st = S(0x9a5a3c, M_PLAIN, .9f);
    for (float s : {-.55f, .55f}) m.cyl({x, Y + E + RH + 2.15f, -883 + s}, {x, Y + E + RH + 2.8f, -883 + s}, .2f, .16f, 9);
    if (end) solidBox({x - .8f, Y, -884.1f}, {x + .8f, Y + E + RH + 1.9f, -881.9f}, SF_CONCRETE);
  }
  {  // a cupola with a clock and a golfer's weather vane
    const float y = Y + E + RH - .9f, c = -2460, z = -883;
    m.st = trim;
    m.bbox({c - 1.3f, y, z - 1.3f}, {c + 1.3f, y + 2.7f, z + 1.3f}, 4 | 8);
    m.st = S(0x5f8f7c, M_ROOF, .8f);
    lathe(m, {c, y + 2.7f, z}, {0, 1, 0}, {{2.2f, 0}, {1.3f, .5f}, {.7f, 1.4f}, {.08f, 2.1f}}, 4);
    m.st = S(0x2a2c2c, M_METAL, .5f);
    m.cyl({c, y + 4.8f, z}, {c, y + 6.4f, z}, .035f, .025f, 5);
    if (fine) {
      m.bbox({c - .8f, y + 5.7f, z - .02f}, {c + .8f, y + 5.76f, z + .02f});
      plate(m, {c + .4f, y + 6.0f, z}, {c + .4f, y + 5.46f, z}, {c + 1.05f, y + 5.73f, z}, {c + 1.05f, y + 5.74f, z}, .02f);
      for (float s : {-1.f, 1.f}) {
        m.st = S(0xf0e8d0, M_PLAIN, .5f, .05f);
        m.cyl({c, y + 1.55f, z + s * 1.3f}, {c, y + 1.55f, z + s * 1.34f}, .85f, .85f, 24);
        m.st = S(0x1c1c1a, M_PLAIN, .5f);
        m.bbox({c - .035f, y + 1.5f, z + s * 1.35f - .006f}, {c + .035f, y + 2.2f, z + s * 1.35f + .006f});
        m.bbox({c - .42f, y + 1.53f, z + s * 1.362f - .004f}, {c + .035f, y + 1.6f, z + s * 1.362f + .004f});
      }
    }
  }
  // verandas: the long one to the course, a porch over the front door
  auto porch = [&](float a, float b, float z, float dz, int posts) {
    const float h0 = Y + B + 2.95f, lo = std::min(z, z + dz), hi = std::max(z, z + dz);
    m.st = slate;
    plate(m, dz > 0 ? vec3{a - .3f, h0, z + dz + .35f} : vec3{b + .3f, h0, z + dz - .35f}, dz > 0 ? vec3{b + .3f, h0, z + dz + .35f} : vec3{a - .3f, h0, z + dz - .35f},
          dz > 0 ? vec3{b + .3f, h0 + .8f, z + (dz > 0 ? .02f : -.02f)} : vec3{a - .3f, h0 + .8f, z - .02f},
          dz > 0 ? vec3{a - .3f, h0 + .8f, z + .02f} : vec3{b + .3f, h0 + .8f, z - .02f}, .12f);
    m.st = trim;
    m.bbox({a, h0 - .42f, dz > 0 ? hi - .2f : lo}, {b, h0 - .12f, dz > 0 ? hi : lo + .2f});
    for (int i = 0; i < posts; i++) {
      const float x = lerp(a + .2f, b - .2f, (float)i / (posts - 1)), q = z + dz - (dz > 0 ? .1f : -.1f);
      m.st = stone;
      m.bbox({x - .32f, Y + B, q - .32f}, {x + .32f, Y + B + .95f, q + .32f}, 4);
      m.st = trim;
      m.bbox({x - .14f, Y + B + .95f, q - .14f}, {x + .14f, h0 - .42f, q + .14f}, 12);
      if (fine) solid(SOL_BOX, {x, 0, q}, {.3f, 0, .3f}, 0, Y + B, h0 - .2f, h0 - .2f, SF_CONCRETE, true);
    }
    if (fine) {
      solid(SOL_BOX, {(a + b) * .5f, 0, z + dz * .5f}, {(b - a) * .5f, 0, fabsf(dz) * .5f}, 0, h0 - .1f, h0 + .5f, h0 + .5f, SF_CONCRETE, true);
      for (float x = a + 3; x < b - 2; x += 7) {
        m.st = S(0xffdca0, M_GLOW, .5f, .5f);
        m.cyl({x, h0 - .5f, z + dz * .5f}, {x, h0 - .2f, z + dz * .5f}, .12f, .09f, 8);
      }
    }
  };
  porch(-2470.6f, -2449.4f, Z0, -4.4f, 6);
  porch(-2466, -2454, Z1, 3.7f, 4);
  if (fine) {
    extWarmLight({-2460, Y + 3.2f, Z1 + 3}, 15);
    extWarmLight({-2466, Y + 3.1f, Z0 - 4}, 16);
    extWarmLight({-2452, Y + 3.1f, Z0 - 4}, 16);
    extWarmLight({-2480, Y + 3.4f, Z0 - 6}, 14);
    extWarmLight({-2439, Y + 3.4f, Z0 - 6}, 14);
  }
  sign({-2465.2f, Y + B + 2.56f, Z1 + 3.71f}, {10.4f, 0, 0}, {0, .26f, 0}, tGolfShop, .25f);
  if (!fine) return;
  // wall round the terrace, open at the steps
  const float wz = TZ0 + .22f;
  auto low = [&](vec3 a, vec3 b) {
    m.st = stone;
    m.bbox(a, {b.x, b.y - .1f, b.z}, 4);
    m.st = cap;
    m.bbox({a.x - .06f, b.y - .1f, a.z - .06f}, {b.x + .06f, b.y, b.z + .06f});
    solidBox(a, b, SF_CONCRETE);
    const bool lx = b.x - a.x > b.z - a.z;
    rail({lx ? vec3{a.x, b.y, (a.z + b.z) * .5f} : vec3{(a.x + b.x) * .5f, b.y, a.z}, lx ? vec3{b.x, b.y, (a.z + b.z) * .5f} : vec3{(a.x + b.x) * .5f, b.y, b.z}}, SF_CONCRETE,
         "Clubhouse Terrace");
  };
  for (vec2 q : {vec2{TX0, -2480.6f}, vec2{-2475.4f, -2462.6f}, vec2{-2457.4f, -2444.6f}, vec2{-2439.4f, TX1}}) low({q.x, Y + B, wz - .2f}, {q.y, Y + B + .62f, wz + .2f});
  for (float x : {TX0 + .2f, TX1 - .2f}) low({x - .2f, Y + B, wz + .2f}, {x + .2f, Y + B + .62f, TZ1});
  for (int i = 0; i < 6; i++) {
    const vec2 q = Golf::TERRACE[i];
    prop(PR_CAFE_TABLE, {q.x, Golf::TERRACE_Y, q.y}, q.x);
    for (int k = 0; k < 2; k++) {
      const float a = Golf::terraceSeat(i, k);
      prop(PR_CHAIR, {q.x + cosf(a) * .85f, Golf::TERRACE_Y, q.y + sinf(a) * .85f}, a + PI / 2);
    }
  }
  for (float x : {-2489.5f, -2430.5f})
    for (float z : {-897.f, -884.f, -874.f}) prop(PR_PLANTER, {x, Y + B, z}, PI / 2);
  for (float x : {-2469.f, -2451.f}) prop(PR_BENCH, {x, Y + B, Z1 + .6f}, PI);
  for (float x : {-2486.f, -2468.f, -2452.f, -2434.f}) prop(PR_LANTERN, {x, Y, TZ0 - 1.6f}, 0);
  Rng r(77);
  for (float x = TX0 + 1; x < TX1; x += 2.1f)  // shrubs below the front terrace
    if (fabsf(x + 2460) > 4.2f && fabsf(x + 2460) < 24) foliage(m, {x, Y + .55f, TZ1 + .8f}, {1.15f, .55f, .55f}, 34, r, .2f, .12f);
}

// ---- the yard ----  the drive with its gate, parking, the cart barn
void Kit::golfYard(const Rect &t, bool fine) {
  const float Y = NJ_Y;
  MB m = mb();
  const Finish stone = S(0x8f8778, M_STONE, .95f, 0, .35f), cap = S(0xb8ae9a, M_STONE, .85f, 0, 1);
  if (t.has(-2460, -800)) {
    for (float s : {-1.f, 1.f}) {  // gateposts and the walls beside them
      const float x = Golf::DRIVE_X + s * 8.2f, z = -797;
      m.st = stone;
      m.bbox({x - .6f, Y, z - .6f}, {x + .6f, Y + 2.9f, z + .6f}, 4);
      m.st = cap;
      m.bbox({x - .75f, Y + 2.9f, z - .75f}, {x + .75f, Y + 3.1f, z + .75f});
      m.st = S(0xffe2b0, M_GLOW, .5f, .5f);
      m.ball({x, Y + 3.38f, z}, {.27f, .3f, .27f}, fine ? 12 : 6, fine ? 8 : 4);
      const float a = std::min(x + s * .6f, x + s * 9), b = std::max(x + s * .6f, x + s * 9);
      m.st = stone;
      m.bbox({a, Y, z - .25f}, {b, Y + 1.7f, z + .25f}, 4);
      m.st = cap;
      m.bbox({a, Y + 1.7f, z - .34f}, {b, Y + 1.84f, z + .34f});
      sign({a + 1.1f, Y + .32f, z + .262f}, {b - a - 2.2f, 0, 0}, {0, 1.2f, 0}, tGolfGate, .12f);
      if (!fine) continue;
      solidBox({x - .6f, Y, z - .6f}, {x + .6f, Y + 2.9f, z + .6f}, SF_CONCRETE);
      solidBox({a, Y, z - .25f}, {b, Y + 1.84f, z + .25f}, SF_CONCRETE);
      extWarmLight({x, Y + 3.3f, z + 1}, 11);
      Rng r((int)x);
      foliage(m, {(a + b) * .5f, Y + .14f, z + .95f}, {3.6f, .16f, .45f}, 90, r, .13f, .45f);
    }
  }
  const vec2 c{Golf::DRIVE_X, Golf::CIRCLE_Z};
  if (t.has(c.x, c.y)) {  // the island of the turning circle
    m.st = cap;
    m.cyl({c.x, Y, c.y}, {c.x, Y + .28f, c.y}, 6, 6, fine ? 36 : 14);
    m.st = S(0x64763e, M_GRASS, .95f);
    lathe(m, {c.x, Y + .283f, c.y}, {0, 1, 0}, {{5.7f, 0}, {4, .25f}, {2, .42f}, {.02f, .46f}}, fine ? 30 : 10);
    East(*this, fine).flag({c.x, Y + .6f, c.y}, 10.5f, tStars, .5f, 2.6f);
    if (fine) {
      solid(SOL_CYL, {c.x, 0, c.y}, {6, 0, 6}, 0, Y - .2f, Y + .28f, Y + .28f, SF_GRASS);
      solid(SOL_CYL, {c.x, 0, c.y}, {.14f, 0, .14f}, 0, Y, Y + 10, Y + 10, SF_METAL, true);
      Rng r(1924);
      for (int i = 0; i < 9; i++) foliage(m, {c.x + cosf(i * TAU / 9) * 2.1f, Y + .8f, c.y + sinf(i * TAU / 9) * 2.1f}, {.75f, .22f, .75f}, 40, r, .13f, .75f);
    }
  }
  if (fine) {
    for (int row = 0; row < 3; row++) {  // stalls of the car park; Kit::extraSpots puts cars in them
      const float z = -846.5f + row * 17;
      for (float x = -2519.5f; x < -2476; x += 3.1f)
        if (t.has(x, z)) line(x, z - 2.6f, x, z + 2.6f, .1f, 0xe0dccf, Y + .012f);
    }
    for (float z : {-840.f, -820.f})
      if (t.has(-2523.5f, z)) prop(PR_LAMP, {-2523.5f, Y, z}, 0);
    for (float z : {-858.f, -824.f})
      for (float x : {-2450.f, -2470.f})
        if (t.has(x, z)) prop(PR_LANTERN, {x, Y, z}, 0);
    for (vec2 q : {vec2{-2430, -858}, vec2{-2406, -836}, vec2{-2404, -856}})
      if (t.has(q.x, q.y)) prop(PR_BENCH, {q.x, Y, q.y}, atan2f(Golf::PRACTICE.y - q.y, Golf::PRACTICE.x - q.x) + PI / 2);
  }
  East e(*this, fine);
  static const vec3 tr[] = {{-2448, -806, 11}, {-2512, -862, 9}, {-2438, -822, 12}, {-2428, -804, 10}, {-2408, -803, 11}, {-2391, -832, 9}, {-2394, -866, 10}, {-2434, -864, 8},
                            {-2500, -853.5f, 10}, {-2525, -800, 9}, {-2499, -899, 11}, {-2392, -812, 8},  {-2526, -856, 10}};
  for (int i = 0; i < 13; i++)
    if (t.has(tr[i].x, tr[i].y)) {
      Rng r(i * 71 + 5);
      e.bigTree(tr[i].x, tr[i].y, tr[i].z, East::autumn(r, tr[i].x + i * 30, tr[i].y), i * 977 + 11, i % 4 == 1 ? 1 : 0);
    }
  if (!t.has(-2405, -914)) return;
  // the barn: open doors to the south, where the carts stand and charge
  const float x0 = -2421, x1 = -2389, z0 = -919.5f, z1 = -908.5f, h = 3.5f;
  const Finish board = S(0x5f6a58, M_WOOD, .9f, 0, .2f), white = S(0xf0eadc, M_PLAIN, .6f);
  m.st = board;
  m.bbox({x0, Y, z0}, {x1, Y + h, z0 + .2f}, 4);
  for (float x : {x0, x1 - .2f}) m.bbox({x, Y, z0 + .2f}, {x + .2f, Y + h, z1}, 4 | 16);
  for (float s : {0.f, 1.f}) {  // gables
    MB q = facade(s > 0 ? vec3{x1, Y, z1} : vec3{x0, Y, z0}, {0, 0, s > 0 ? -1.f : 1.f}, {s > 0 ? 1.f : -1.f, 0, 0});
    q.st = board;
    q.quad({0, h, 0}, {z1 - z0, h, 0}, {(z1 - z0) * .5f + .01f, h + 3, 0}, {(z1 - z0) * .5f - .01f, h + 3, 0});
  }
  m.X = mTrans({0, Y, 0});
  roof2(m, x0, x1, z0, z1, h, 3, true, .5f, S(0x454b50, M_ROOF, .9f));
  m.X = mTrans({0, 0, 0});
  m.st = white;
  m.bbox({x0 + .2f, Y + 2.85f, z1 - .2f}, {x1 - .2f, Y + h, z1 - .004f});
  for (int i = 1; i < 5; i++) m.bbox({x0 + i * 6.4f - .15f, Y, z1 - .3f}, {x0 + i * 6.4f + .15f, Y + 2.85f, z1 - .01f}, 12);
  m.st = white;
  m.bbox({-2408.06f, Y + 2.2f, z1 - .1f}, {-2401.94f, Y + 2.846f, z1 + .05f});
  sign({-2408, Y + 2.25f, z1 + .06f}, {6, 0, 0}, {0, .55f, 0}, tGolfCarts, .2f);
  if (!fine) return;
  solidBox({x0, Y, z0}, {x1, Y + h, z0 + .2f}, SF_WOOD);
  for (float x : {x0, x1 - .2f}) solidBox({x, Y, z0}, {x + .2f, Y + h, z1}, SF_WOOD);
  for (int i = 1; i < 5; i++) solidBox({x0 + i * 6.4f - .15f, Y, z1 - .3f}, {x0 + i * 6.4f + .15f, Y + 2.85f, z1}, SF_WOOD, true);
  solid(SOL_WEDGE, {(x0 + x1) * .5f, 0, z0 + (z1 - z0) * .25f}, {(z1 - z0) * .25f, 0, (x1 - x0) * .5f}, PI / 2, Y + h, Y + h, Y + h + 3, SF_WOOD);
  solid(SOL_WEDGE, {(x0 + x1) * .5f, 0, z1 - (z1 - z0) * .25f}, {(z1 - z0) * .25f, 0, (x1 - x0) * .5f}, -PI / 2, Y + h, Y + h, Y + h + 3, SF_WOOD);
  for (int i = 0; i < 9; i++) {  // chargers on the back wall
    const float x = x0 + 2 + i * 3.5f;
    m.st = S(0x8a9092, M_METAL, .5f);
    m.bbox({x - .2f, Y + 1, z0 + .2f}, {x + .2f, Y + 1.5f, z0 + .42f}, 16);
    m.st = S(i % 3 ? 0x3ad058 : 0xe04028, M_GLOW, .4f, .5f);
    m.bbox({x - .03f, Y + 1.36f, z0 + .42f}, {x + .03f, Y + 1.4f, z0 + .426f}, 16);
    m.st = S(0x1a1a1a, M_RUBBER, .8f);
    m.tube({{x, Y + 1, z0 + .35f}, {x + .2f, Y + .4f, z0 + .5f}, {x + .5f, Y + .03f, z0 + 1.2f}}, .018f, 5);
  }
  m.st = S(0xffe2b0, M_GLOW, .5f, .5f);
  for (float x : {-2413.f, -2405.f, -2397.f}) m.bbox({x - .6f, Y + 3.2f, -914.1f}, {x + .6f, Y + 3.28f, -913.9f});
  extWarmLight({-2412, Y + 2.9f, -911}, 12);
  extWarmLight({-2398, Y + 2.9f, -911}, 12);
  prop(PR_TRASH, {-2387.5f, Y, -906}, 0);
}

// Electric carts (code 15): on the chargers in the barn, lined up in the yard, and left beside some of the tees.
void Kit::golfCarts(std::vector<Spot> &out) {
  for (int i = 0; i < 9; i++)
    if (i != 3 && i != 6) out.push_back({{-2418.1f + i * 3.5f, NJ_Y, -917.3f}, PI / 2, 15});
  for (int i = 0; i < 3; i++) out.push_back({{-2423.f + i * 2.1f, NJ_Y, -899.5f}, -PI / 2, 15});
  const Golf::Land &g = Golf::land();
  for (int k : {0, 1, 2, 4, 6, 7, 8}) {  // the nearest free stretch of path
    const vec2 tee = g.teeAt(k);
    float best = 1e9f;
    vec2 at = tee;
    for (float x = tee.x - 30; x <= tee.x + 30; x += 1)
      for (float z = tee.y - 30; z <= tee.y + 30; z += 1) {
        const float d = sqrtf(Golf::Land::len2(vec2{x, z} - tee));
        if (d < best && d > 7 && g.read(g.path, x, z) < .35f && g.lie(x, z) == Golf::L_PATH) best = d, at = {x, z};
      }
    if (best > 100) continue;
    float yaw = 0, mid = 1e9f;  // along the path: the heading in which the next metres stay nearest to its middle
    for (int a = 0; a < 24; a++) {
      float sum = 0;
      for (float s : {-2.f, -1.f, 1.f, 2.f}) sum += g.read(g.path, at.x + cosf(a * PI / 24) * s, at.y + sinf(a * PI / 24) * s);
      if (sum < mid) mid = sum, yaw = a * PI / 24;
    }
    const vec2 side{-sinf(yaw), cosf(yaw)};  // beside it, on the side of the tee, where others can still pass
    at = at + side * ((tee.x - at.x) * side.x + (tee.y - at.y) * side.y > 0 ? 2.3f : -2.3f);
    out.push_back({{at.x, terrainY(at.x, at.y), at.y}, yaw, 15});
  }
}

// ---- the driving range ----
void Kit::golfRange(const Rect &t, bool fine) {
  const float Y = NJ_Y, X = Golf::MAT_X;
  MB m = mb();
  const Finish post = S(0x4a5a52, M_METAL, .6f);
  // mats under a long open roof
  if (t.has(X, -840)) {
    const float z0 = Golf::MAT_Z0 - 2, z1 = Golf::MAT_Z1 + 2;
    m.st = S(0xa39e92, M_SIDEWALK, .9f);
    m.bbox({X - 5, Y - .2f, z0}, {X + 1.6f, Y + .08f, z1}, 4);
    m.st = S(0x454b50, M_ROOF, .9f);
    plate(m, {X + 1.2f, Y + 3.3f, z1 + .6f}, {X + 1.2f, Y + 3.3f, z0 - .6f}, {X - 5.2f, Y + 2.7f, z0 - .6f}, {X - 5.2f, Y + 2.7f, z1 + .6f}, .14f);
    if (fine) solidBox({X - 5, Y - .2f, z0}, {X + 1.6f, Y + .08f, z1}, SF_CONCRETE);
    for (float z = z0 + .3f; z < z1 + .1f; z += 8) {
      m.st = S(0x6a5640, M_WOOD, .9f, 0, .4f);
      m.bbox({X - 4.6f, Y + .08f, z - .1f}, {X - 4.4f, Y + 2.62f, z + .1f}, 12);
      m.bbox({X + .4f, Y + .08f, z - .1f}, {X + .6f, Y + 3.08f, z + .1f}, 12);
      if (fine) {
        solidBox({X - 4.6f, Y, z - .1f}, {X - 4.4f, Y + 2.7f, z + .1f}, SF_WOOD, true);
        solidBox({X + .4f, Y, z - .1f}, {X + .6f, Y + 3.1f, z + .1f}, SF_WOOD, true);
      }
    }
    sign({X - 4.62f, Y + 2.06f, -848}, {0, 0, 8}, {0, .55f, 0}, tGolfRange, .1f);
    if (fine) {
      for (float z = Golf::MAT_Z0 + 2; z < Golf::MAT_Z1; z += 4) {
        m.st = S(0x3f7a3a, M_GRASS, .9f, 0, .55f);
        m.bbox({X - .8f, Y + .08f, z - .8f}, {X + .8f, Y + .105f, z + .8f}, 4);
        m.st = S(0x2c3a30, M_METAL, .6f);  // tray of balls
        m.bbox({X - .5f, Y + .105f, z + .95f}, {X + .1f, Y + .2f, z + 1.35f}, 4);
        m.st = S(0xf4f2ea, M_PLAIN, .4f);
        for (int i = 0; i < 6; i++) m.ball({X - .42f + (i % 3) * .1f, Y + .22f, z + 1.05f + (i / 3) * .12f}, {.0214f, .0214f, .0214f}, 6, 4);
        m.st = S(0x346e4a, M_PLAIN, .7f);
        m.bbox({X - .9f, Y + .08f, z - 2.02f}, {X + 1, Y + .62f, z - 1.98f}, 4);
      }
      for (float z : {-874.f, -856.f, -838.f, -820.f}) extWarmLight({X - 1, Y + 2.9f, z}, 12);
      for (float z = -876; z < -808; z += 12) {
        m.st = S(0xffe2b0, M_GLOW, .5f, .5f);
        m.bbox({X - 2.2f, Y + 2.72f, z - .5f}, {X - 2, Y + 2.78f, z + .5f});
      }
      for (float z : {-878.f, -844.f, -812.f}) prop(PR_BENCH, {X - 3.9f, Y + .08f, z}, -PI / 2);
    }
  }
  // targets: flags with rings of white stones at 50, 100, 150 and 190 yards
  static const vec3 mark[] = {{-2327, -856, 4.5f}, {-2281, -828, 6}, {-2236, -860, 7}, {-2199, -838, 7}};
  for (int i = 0; i < 4; i++) {
    const vec3 q = mark[i];
    if (!t.has(q.x, q.y)) continue;
    const vec3 b = golfOn(q.x, q.y);
    static const unsigned col[] = {0xc22a20, 0xf0ece0, 0x24408a, 0xe8c23a};
    m.st = S(0xf2ecd8, M_PLAIN, .5f);
    m.cyl(b - vec3{0, .1f, 0}, b + vec3{0, 3, 0}, .035f, .025f, fine ? 6 : 3, false);
    m.st = S(col[i], M_CLOTH, .8f);
    plate(m, b + vec3{.03f, 2.95f, 0}, b + vec3{.03f, 2.3f, 0}, b + vec3{1, 2.55f, .1f}, b + vec3{1, 2.7f, .1f}, .012f);
    if (!fine) continue;
    m.st = S(0xe8e4d8, M_ROCK, .8f);
    for (int k = 0; k < 22; k++) m.ball(golfOn(q.x + cosf(k * TAU / 22) * q.z, q.y + sinf(k * TAU / 22) * q.z, .03f), {.16f, .09f, .16f}, 6, 4);
  }
  if (fine) {
    Rng r((int)(t.x0 + t.z0 * 3));  // yesterday's balls
    m.st = S(0xf4f2ea, M_PLAIN, .4f);
    for (int i = 0; i < 150; i++) {
      const float x = r.r(-2350, -2180), z = r.r(-884, -806);
      if (t.has(x, z)) m.ball(golfOn(x, z, .018f), {.0214f, .0214f, .0214f}, 5, 3);
    }
  }
  // nets on tall poles at the end and along the north side
  const float H = 15, ex = Golf::RX1 - 5;
  std::vector<vec3> p;
  for (float x = -2350; x < ex - 4; x += 20) p.push_back({x, 0, Golf::RZ0 + 6});
  for (float z = Golf::RZ0 + 6; z < Golf::Z1 - 4; z += 19) p.push_back({ex, 0, z});
  p.push_back({ex, 0, Golf::Z1 - 5});
  for (size_t i = 0; i < p.size(); i++) {
    const vec3 a = golfOn(p[i].x, p[i].z);
    if (t.has(a.x, a.z)) {
      m.st = post;
      m.cyl(a - vec3{0, .3f, 0}, {a.x, Y + H, a.z}, .17f, .1f, fine ? 7 : 3, false);
      if (fine) solid(SOL_CYL, a, {.17f, 0, .17f}, 0, a.y - .3f, Y + H, Y + H, SF_METAL);
    }
    if (i + 1 == p.size()) break;
    const vec3 b = golfOn(p[i + 1].x, p[i + 1].z);
    if (!t.has((a.x + b.x) * .5f, (a.z + b.z) * .5f)) continue;
    const float l = len(flat(b - a));
    m.st = S(0x3c4a44, M_FENCE);
    m.quadUV({a.x, a.y, a.z}, {b.x, b.y, b.z}, {b.x, Y + H, b.z}, {a.x, Y + H, a.z}, {0, 0, l * .5f, H * .5f});
    m.st = post;
    m.cyl({a.x, Y + H - .05f, a.z}, {b.x, Y + H - .05f, b.z}, .03f, .03f, 4, false);
    if (fine) solid(SOL_BOX, (a + b) * .5f, {l * .5f, 0, .05f}, atan2f(b.z - a.z, b.x - a.x), std::min(a.y, b.y), Y + H, Y + H, SF_METAL, true);
  }
}

void Kit::golfCourse(const Rect &t, bool fine, std::vector<Rect> &ground) {
  if (!t.meets(Golf::X0, Golf::RX1, Golf::Z0, -768)) return;
  cutGround(ground, {Golf::X0, Golf::X1, Golf::Z0, Golf::Z1});
  cutGround(ground, {Golf::X1, Golf::RX1, Golf::RZ0, Golf::Z1});
  street_(t, {Golf::DRIVE_X, NJ_Y, Golf::Z1}, {Golf::DRIVE_X, NJ_Y, -768}, 5.5f, {}, fine, &ground);
  golfGround(t, fine);
  golfWater(t, fine);
  golfTrees(t, fine);
  golfWild(t, fine);
  golfHoles(t, fine);
  golfYard(t, fine);
  golfRange(t, fine);
  if (t.has(-2460, -883)) golfClub(fine);
}
}  // namespace gridlock_kit_impl
