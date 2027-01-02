#include "game.h"
#include "helicopter.inl"
#include "flight.inl"
#include "boating.inl"

static const Feel FEEL[VK_SPORTBIKE] = {{1.02f, 1.06f, .95f, 1.0f, 1.00f, .96f, 4, 5400, 1},      {1.02f, 1.08f, .92f, 1.0f, 1.00f, .94f, 4, 5600, 1},
                                        {1.04f, 1.08f, .85f, 1.25f, 1.05f, .95f, 5, 6400, 1.15f}, {1.06f, 1.10f, .45f, 1.45f, 1.05f, .96f, 6, 8000, 1},
                                        {1.05f, 1.00f, .80f, 1.15f, 1.20f, 1.35f, 4, 6200, 1},    {.98f, 1.08f, 1.0f, .85f, .85f, .93f, 5, 5400, 1},
                                        {.96f, 1.08f, .95f, .75f, .70f, .93f, 5, 5600, 1},        {1.05f, 1.07f, .70f, 1.2f, 1.10f, 1.02f, 5, 6000, 1},
                                        {.97f, 1.10f, 1.0f, .85f, .75f, .93f, 5, 4800, 1.3f},     {.95f, 1.12f, .95f, .7f, .50f, .92f, 5, 3400, 1.7f},
                                        {.95f, 1.14f, .95f, .62f, .40f, .92f, 5, 2700, 2.0f}};
const Feel &feelOf(int kind) {
  if (kind >= VK_EXT_FIRST && kind < VK_N) return FEEL[(int)vehMeta(kind).feelPreset];
  return FEEL[std::max(0, std::min((int)VK_SPORTBIKE - 1, kind))];
}
// The links of the lattice: along each axis and across every face of its cells.
struct Links {
  struct L {
    uint8_t a, b;
    float k;
  };
  std::vector<L> l;
  Links() {
    auto id = [](int i, int j, int k) { return (uint8_t)((i * LY + j) * LZ + k); };
    auto in = [](int i, int j, int k) { return i >= 0 && j >= 0 && k >= 0 && i < LX && j < LY && k < LZ; };
    static const int D[9][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 1, 0}, {1, -1, 0}, {1, 0, 1}, {1, 0, -1}, {0, 1, 1}, {0, 1, -1}};
    for (auto &d : D)
      for (int i = 0; i < LX; i++)
        for (int j = 0; j < LY; j++)
          for (int k = 0; k < LZ; k++)
            if (in(i + d[0], j + d[1], k + d[2]))
              l.push_back({id(i, j, k), id(i + d[0], j + d[1], k + d[2]), std::abs(d[0]) + std::abs(d[1]) + std::abs(d[2]) == 1 ? .30f : .16f});
  }
};
static const Links gLinks;
static const char PART_KG[VP_N] = {9, 9, 16, 14, 22, 22, 20, 20, 0, 0, 0, 0, 24, 24, 24, 24, 0, 0};
static vec3 clampNode(const Hull &h, int n, vec3 d) {
  return {clampf(d.x, h.lo[n].x, h.hi[n].x), clampf(d.y, h.lo[n].y, h.hi[n].y), clampf(d.z, h.lo[n].z, h.hi[n].z)};
}
static float gearTop(const VehSpec &s, const Feel &f, int g) {
  return s.vmax * 1.05f * powf(.27f, (float)(f.gears - g) / (f.gears - 1));
}  // speed at the red line in gear g
static int doorNode(const VehSpec &s, float x) { return std::max(1, std::min(LX - 2, (int)lroundf((x / s.half.x * .5f + .5f) * (LX - 1)))); }

void Hull::make(int kind) {
  static const float T[VK_BASE_N][LX] = {{.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                    {.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                    {.80f, .98f, 1, 1, .84f, .62f, .52f},
                                    {.74f, .82f, .96f, 1, .82f, .62f, .46f},
                                    {.62f, .68f, .95f, 1, .80f, .66f, .56f},
                                    {.94f, 1, 1, 1, .86f, .66f, .60f},
                                    {.60f, .95f, 1, 1, 1, .68f, .54f},
                                    {.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                    {.98f, 1, 1, 1, 1, .82f, .54f},
                                    {1, 1, 1, 1, 1, .84f, .78f},
                                    {1, 1, 1, 1, 1, 1, .98f},
                                    {.8f, .9f, .75f, .8f, .9f, 1, .8f},
                                    {.6f, .7f, .6f, .7f, .8f, 1, .8f},
                                    {.7f, .9f, .8f, .6f, .8f, 1, .8f},
                                    {.6f, .8f, .8f, .7f, .8f, 1, .8f}};
  static const int HULL_MAP[] = {VK_SEDAN, VK_COMPACT, VK_SPORT, VK_MUSCLE, VK_SUV, VK_LIMO, VK_VAN, VK_TRUCK, VK_BUS};
  const int tk = kind >= VK_EXT_FIRST ? HULL_MAP[(int)vehMeta(kind).hullPreset] : kind;
  const VehSpec &s = VEH[kind];
  vec3 h = s.half;
  float sx = 2 * h.x / (LX - 1), sy = 2 * h.y / (LY - 1), sz = 2 * h.z / (LZ - 1);
  bool tall = kind >= VK_EXT_FIRST ? vehMeta(kind).isTall : (kind == VK_BUS || kind == VK_TRUCK || kind == VK_VAN), car = s.cls == VC_CAR;
  tuck = !car ? .5f : tall ? .97f : .84f;
  low = s.cy - h.y + (car ? .05f : 0);
  for (int i = 0; i < LX; i++) top[i] = T[tk][i];
  for (int i = 0; i < LX; i++)
    for (int j = 0; j < LY; j++)
      for (int k = 0; k < LZ; k++) {
        int n0 = (i * LY + j) * LZ + k;
        vec3 p = rest[n0] = latticeRest(s, i, j, k);
        int e = std::min(i, LX - 1 - i);
        float ty = s.cy - h.y + 2 * h.y * top[i];
        p.y = j == 0 ? low + (e == 0 && car ? .06f : 0) : lerp(low, ty, j * .5f);
        if (j == 2) p.z *= tuck;
        shape[n0] = p;
        if (e == 0 || j != 1 || k == 0 || k == LZ - 1) skin[n++] = n0;
        float cx = std::min(sx * (e == 0   ? .90f
                                  : e == 1 ? .68f
                                           : .20f),
                            e == 0 ? .95f : .62f),
              cz = k == 0 || k == LZ - 1 ? std::min(sz * .72f, .46f) : .22f, cy = j == 2 ? std::min(sy * .60f, .55f) : j == 0 ? .05f : .16f;
        lo[n0] = {i < 3 ? -.12f : -cx, -cy, k < 2 ? -.14f : -cz};
        hi[n0] = {i > 3 ? .12f : cx, j == 0 ? .22f : j == 2 && e == 1 && !tall ? .44f : .26f, k < 2 ? cz : .14f};
        give[n0] = e == 0 ? 1 : e == 1 ? .7f : j == 2 ? .5f : .34f;
      }
  vec3 b = h * h;
  float m = s.mass;
  invI = vec3{1 / (m * (b.y + b.z) * .42f), 1 / (m * (b.x + b.z) * .30f), 1 / (m * (b.x + b.y) * .34f)};
  yield = m * 11.5f;
  R = len(h) + .15f;
}
                    // there, l0, l1: corners of the touching part, body frame, foe: against which vehicle
void Shell::pose(Vehicle &v) {
  c = &v;
  h = &hullFor(v.kind);
  X = v.fwd();
  Y = v.up();
  Z = v.right();
  O = v.p;
  G = O + Y * v.s().cgY;
  const float ramMass = (v.modBits & MOD_RAM) ? 1.45f : 1.0f;
  const float bikeMass = (v.s().cls != VC_CAR && v.driver == DR_NONE) ? (v.s().cls == VC_BICYCLE ? .22f : .62f) : 1.0f;
  im = 1 / (v.s().mass * ramMass * bikeMass);
  vec3 d = h->invI * (1.f / (ramMass * bikeMass));
  i0 = X * (d.x * X.x) + Y * (d.y * Y.x) + Z * (d.z * Z.x);
  i1 = X * (d.x * X.y) + Y * (d.y * Y.y) + Z * (d.z * Z.y);
  i2 = X * (d.x * X.z) + Y * (d.y * Y.z) + Z * (d.z * Z.z);
}
void Shell::set(Vehicle &v) {
  pose(v);
  work = bang = slide = 0;
  foe = -1;
  deep = false;
  v0 = v.v;
  move = {0, 0, 0};
  l0 = {1e9f, 1e9f, 1e9f};
  l1 = l0 * -1.f;
  lo = {1e9f, 1e9f, 1e9f};
  hi = lo * -1.f;
  bool bent = v.dent >= 0 || v.soft;
  for (int k = 0; k < h->n; k++) {
    int n = h->skin[k];
    vec3 p = world(bent ? h->shape[n] + v.d[n] : h->shape[n]);
    P[n] = p;
    lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
    hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
  }
}
float Shell::roof(float x) const {
  const VehSpec &s = c->s();
  const float u = clampf((x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
  const int i = (int)u;
  return s.cy + s.half.y * (2 * lerp(h->top[i], h->top[i + 1], u - i) - 1);
}  // height of the undented body x metres ahead of its middle
// Is a point (body frame, moving at vl) inside the bent body, grown by rad? Gives the way out through the side it came in by. over, under: how far the body
// the point belongs to reaches below and above it. Out over the top or underneath the whole of that body has to go, not the point alone, or bonnets would act
// as wedges and lift the car in front (a truck at speed does climb over a car).
bool Shell::inside(vec3 l, vec3 vl, float rad, vec3 &n, float &depth, bool sides, float over, float under) const {
  const VehSpec &s = c->s();
  if (!(fabsf(l.x) <= s.half.x + rad + .15f) || fabsf(l.z) > s.half.z + rad + .15f || l.y < h->low - rad - .1f || l.y > s.cy + s.half.y + rad + .2f)
    return false;
  float u = clampf((l.x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
  int i = (int)u;
  float ty = s.cy - s.half.y + 2 * s.half.y * lerp(h->top[i], h->top[i + 1], u - i), by = h->low,
        hz = s.half.z * lerp(1.f, h->tuck, sat((l.y - s.cy + s.half.y * .3f) / s.half.y)), xf = s.half.x, xr = -s.half.x, zl = -hz, zr = hz;
  if (c->dent >= 0 || c->soft) {
    xf += latticeAt(s, c->d, {s.half.x, l.y, l.z}).x;
    xr += latticeAt(s, c->d, {-s.half.x, l.y, l.z}).x;
    zr += latticeAt(s, c->d, {l.x, l.y, s.half.z}).z;
    zl += latticeAt(s, c->d, {l.x, l.y, -s.half.z}).z;
    ty += latticeAt(s, c->d, {l.x, s.cy + s.half.y, l.z}).y;
  }
  const float D[6] = {xf - l.x + rad, l.x - xr + rad, zr - l.z + rad, l.z - zl + rad, ty - l.y + rad, l.y - by + rad},
              in[6] = {-vl.x, vl.x, -vl.z, vl.z, -vl.y, vl.y};
  static const vec3 N[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}, {0, 1, 0}, {0, -1, 0}};
  float best = 1e9f;
  int b = -1;
  for (int k = 0; k < 6; k++) {
    if (D[k] <= 0) return false;
    if (sides && k > 3) continue;
    float way = k == 4 ? D[k] + over : k == 5 ? D[k] + under : D[k], q = way / (std::max(in[k], 0.f) + .5f);
    if (way > D[k] && way > .16f + .03f * std::max(in[k], 0.f)) q *= 5;
    if (q < best) {
      best = q;
      b = k;
    }
  }
  if (b < 0) return false;
  n = N[b];
  depth = D[b];
  return true;
}
// The way out of a solid for a point inside it that moves at v: through the face it entered by, never one that is buried in a neighbouring solid. from: the
// middle of the body, which must end up outside.
bool Contacts::wayOut(int id, vec3 p, vec3 v, vec3 from, vec3 &n, float &depth) const {
  const Solid &s = W.sol[id];
  float u, w;
  if (p.y <= s.y0 || !s.local(p.x, p.z, u, w)) return false;
  float sl, ty = s.top(u, &sl);
  if (p.y >= ty) return false;
  float best = 1e9f;
  bool first = true;
  auto face = [&](vec3 m, float d, bool side) {
    if (d < 0) return;
    float q = d / (std::max(-dot(v, m), 0.f) + .5f);
    if (dot(from - p, m) + .25f < d) q += 20;
    if (side && (d > .02f || !first))
      for (int o : near)
        if (o != id && holds(W.sol[o], p + m * (d + .04f))) {
          q += 10;
          break;
        }
    first = false;
    if (q < best) {
      best = q;
      n = m;
      depth = d;
    }
  };
  vec3 up = sl != 0 ? norm(vec3{-sl * s.cs, 1, -sl * s.sn}) : vec3{0, 1, 0};
  float dt = (ty - p.y) * up.y;
  if (dt < .07f && from.y > ty - .1f) {
    n = up;
    depth = dt;
    return true;
  }
  face(up, dt, false);
  if (s.y0 > .5f) face({0, -1, 0}, p.y - s.y0, false);
  if (s.t == SOL_CYL) {
    float r = sqrtf(u * u + w * w);
    face(r > .01f ? vec3{(u * s.cs - w * s.sn) / r, 0, (u * s.sn + w * s.cs) / r} : norm(flat(from - p)), s.hx - r, true);
  } else if (s.t == SOL_POLY) {
    for (int i = 0; i < s.np; i++) {
      vec2 a = s.pt[i], e = norm(s.pt[(i + 1) % s.np] - a), o{e.y, -e.x};
      face({o.x, 0, o.y}, -((u - a.x) * o.x + (w - a.y) * o.y), true);
    }
  } else {
    face({s.cs, 0, s.sn}, s.hx - u, true);
    if (s.t == SOL_BOX) face({-s.cs, 0, -s.sn}, s.hx + u, true);
    face({-s.sn, 0, s.cs}, s.hz - w, true);
    face({s.sn, 0, -s.cs}, s.hz + w, true);
  }
  return best < 1e9f;
}
void Contacts::add(Shell &a, Shell *b, vec3 p, vec3 n, float depth, int na, int nb, float grip, int sol, float wide) {
  Hit h;
  h.a = &a;
  h.b = b;
  h.p = p;
  h.n = n;
  h.depth = depth;
  h.na = na;
  h.nb = nb;
  h.grip = grip;
  h.sol = sol;
  h.wide = wide;
  hit.push_back(h);
}
// Contacts of a body with the land and everything standing on it.
void Contacts::world(Shell &s) {
  const Hull &h = *s.h;
  const bool inTun = underground(s.G) || openCut(s.G.x, s.G.z);
  float ground = inTun ? -1e9f : terrainY(s.G.x, s.G.z);
  if (!inTun && (s.lo.y < ground + .02f || !terrainFlat(s.G.x, s.G.z) || !terrainFlat(s.lo.x, s.lo.z) || !terrainFlat(s.hi.x, s.hi.z)))
    for (int k = 0; k < h.n; k++) {
      vec3 p = s.P[h.skin[k]];
      if (underground(p) || openCut(p.x, p.z)) continue;
      float y = terrainY(p.x, p.z);
      if (p.y >= y) continue;
      vec3 n = terrainN(p.x, p.z);
      float d = (y - p.y) * n.y;
      if (d > .9f && terrainY(s.G.x, s.G.z) < y - .8f) {
        n = norm(flat(s.G - p));
        d = .3f;
      }
      add(s, nullptr, p, n, d, h.skin[k], -1, s.Y.y > .65f && n.y > .85f ? .18f : .42f);
    }
  near.clear();
  float R = h.R;
  vec3 c = (s.lo + s.hi) * .5f;
  W.near(c.x, c.z, R, [&](int i, const Solid &q) {
    if (q.y0 > s.hi.y || std::max(q.ya, q.yb) < s.lo.y) return false;
    vec2 r = q.reach();
    if (q.cx + r.x < s.lo.x || q.cx - r.x > s.hi.x || q.cz + r.y < s.lo.z || q.cz - r.y > s.hi.z) return false;
    near.push_back(i);
    return false;
  });
  for (int id : near) {
    const Solid &q = W.sol[id];
    vec2 r = q.reach();
    int from = (int)hit.size();
    if (q.prop < 0 && (q.thin || q.yb > s.hi.y) && (q.t == SOL_BOX || q.t == SOL_WEDGE) && std::min(q.hx, q.hz) < .2f &&
        std::max(q.hx, q.hz) > .5f) {  // a fence or a thin wall: at speed the nodes would step over it, so whatever is on the far side of it from the middle
                                       // of the body has hit it
      float gu, gv, sg;
      q.local(s.G.x, s.G.z, gu, gv);
      const bool ax = q.hx < q.hz;
      const float hT = ax ? q.hx : q.hz, hL = ax ? q.hz : q.hx, gT = ax ? gu : gv, gL = ax ? gv : gu;
      sg = gT < 0 ? -1.f : 1.f;
      if (fabsf(gT) > hT) {
        const vec3 n = (ax ? vec3{q.cs, 0, q.sn} : vec3{-q.sn, 0, q.cs}) * sg;
        for (int k = 0; k < h.n; k++) {
          vec3 p = s.P[h.skin[k]];
          float u, v;
          q.local(p.x, p.z, u, v);
          float pT = (ax ? u : v) * sg, pL = ax ? v : u, d = hT - pT;
          if (d < 0 || d > 1.1f) continue;
          float f = d / (gT * sg - pT), y = lerp(p.y, s.G.y, f), l = lerp(pL, gL, f);
          if (fabsf(l) < hL && fabsf(pL) < hL + .3f && y > q.y0 && y < q.top(ax ? 0 : l)) add(s, nullptr, p, n, d, h.skin[k], -1, .20f, id);
        }
        if ((int)hit.size() > from) continue;
      }
    }
    for (int k = 0; k < h.n; k++) {
      int nd = h.skin[k];
      vec3 p = s.P[nd];
      if (fabsf(p.x - q.cx) > r.x || fabsf(p.z - q.cz) > r.y) continue;
      vec3 n;
      float d;
      if (!wayOut(id, p, s.vel(p), s.G, n, d)) continue;
      if (n.y < .3f && q.prop < 0 && q.t != SOL_CYL) {
        float lift = q.top(clampf((p.x - q.cx) * q.cs + (p.z - q.cz) * q.sn, -q.hx, q.hx)) - p.y;
        if (lift < .27f && s.G.y + .1f > p.y + lift && dot(n, s.X) * (dot(s.vel(p), s.X) + s.c->in.thr) < 0) {
          n = norm(n * .45f + vec3{0, 1, 0});
          d = lift * n.y;
        }
      }  // the nose rides up over a stair instead of digging in
      add(s, nullptr, p, n, d, nd, -1, n.y > .7f ? .42f : .20f, id);
    }
    // posts and corners slip between the nodes: test the solid's upright edges against the body instead
    float rad = q.t == SOL_CYL ? q.hx : 0;
    if (rad > .6f) continue;
    int ne = q.t == SOL_CYL ? 1 : q.t == SOL_POLY ? q.np : 4;
    for (int e = 0; e < ne; e++) {
      float u = 0, v = 0;
      if (q.t == SOL_POLY) {
        u = q.pt[e].x;
        v = q.pt[e].y;
      } else if (ne == 4) {
        u = e & 1 ? q.hx : -q.hx;
        v = e & 2 ? q.hz : -q.hz;
      }
      float x = q.cx + (q.t == SOL_POLY ? u : u * q.cs - v * q.sn), z = q.cz + (q.t == SOL_POLY ? v : u * q.sn + v * q.cs);
      if (x < s.lo.x - rad || x > s.hi.x + rad || z < s.lo.z - rad || z > s.hi.z + rad) continue;
      float y0 = std::max(q.y0, s.lo.y), y1 = std::min(q.top(clampf(u, -q.hx, q.hx)), s.hi.y);
      if (y1 < y0 + (rad > 0 || q.prop >= 0 ? .03f : .24f)) continue;
      vec3 bn;  // the end of a low median is a kerb, not a post
      float bd = 1e9f, by = 0;
      for (int k = 0; k < 4; k++) {
        vec3 p{x, lerp(y0, y1, .1f + .8f * k / 3), z}, l = s.local(p), n;
        float d;
        if (s.inside(l, s.turnIn(s.vel(p) * -1.f), rad, n, d, s.Y.y > .6f) && d < bd) {
          bd = d;
          bn = n;
          by = p.y;
        }
      }
      if (bd < 1e8f) {
        vec3 n = (s.X * bn.x + s.Y * bn.y + s.Z * bn.z) * -1.f;
        add(s, nullptr, {x, by, z}, n, bd, -1, -1, .22f, id, rad > 0 ? 3.2f : 2.2f);
      }
    }
    if (q.prop >= 0 && (int)hit.size() > from && knock(s, id, from)) hit.resize(from);
  }
}
// Contacts between two bodies: the nodes of each inside the other.
void Contacts::pair(Shell &a, Shell &b) {
  if (a.lo.x > b.hi.x || b.lo.x > a.hi.x || a.lo.z > b.hi.z || b.lo.z > a.hi.z || a.lo.y > b.hi.y || b.lo.y > a.hi.y) return;
  const bool level = dot(a.Y, b.Y) > .75f && a.c->s().cls == VC_CAR && b.c->s().cls == VC_CAR;
  for (int side = 0; side < 2; side++) {
    Shell &p = side ? b : a, &q = side ? a : b;
    for (int k = 0; k < p.h->n; k++) {
      int nd = p.h->skin[k];
      vec3 w = p.P[nd];
      if (w.x < q.lo.x || w.x > q.hi.x || w.y < q.lo.y || w.y > q.hi.y || w.z < q.lo.z || w.z > q.hi.z) continue;
      vec3 n;
      float d, over = 0, under = 0;
      const vec3 lp = level ? p.local(w) : vec3{0, 0, 0}, lq = q.local(w);
      if (level && !(p.c->s().mass > 2.2f * q.c->s().mass && len(p.c->v - q.c->v) > 15)) {
        over = std::max(0.f, lp.y - p.h->low);
        under = std::max(0.f, p.roof(lp.x) - lp.y);
      }
      if (!q.inside(lq, q.turnIn(p.vel(w) - q.vel(w)), 0, n, d, false, over, under)) continue;
      n = q.X * n.x + q.Y * n.y + q.Z * n.z;
      const bool bikePair = (a.c->s().cls == VC_CAR) != (b.c->s().cls == VC_CAR);
      const bool push = (level || bikePair) && fabsf(n.y) < .65f;
      if (push) n = norm(vec3{n.x, 0, n.z});
      if (side)
        add(a, &b, w, -n, d, -1, nd, .25f);
      else
        add(a, &b, w, n, d, nd, -1, .25f);
      if (level && push)
        hit.back().level = true, hit.back().mid = (std::max(w.y - over, w.y - lq.y + q.h->low) + std::min(w.y + under, w.y - lq.y + q.roof(lq.x))) * .5f;
    }
  }
}
void Debris::add(int mesh, vec3 origin, quat q, vec3 off, vec3 h, float m, vec3 v, vec3 w, vec3 col, int dent) {
  int k = -1;
  float worst = -1;
  for (int i = 0; i < DEB_N; i++) {
    if (!b[i].on) {
      k = i;
      break;
    }
    float q0 = b[i].t + len(b[i].c - hero.p) * .5f;
    if (q0 > worst) {
      worst = q0;
      k = i;
    }
  }
  Bit n;
  n.on = true;
  n.mesh = mesh;
  n.dent = dent;
  n.dentAt = gDents.puts;
  n.col = col;
  n.q = q;
  n.off = off;
  n.h = h;
  n.c = origin + qrot(q, off);
  n.v = v;
  n.w = w;
  n.m = m;
  b[k] = n;
}
void Debris::prop(int id, vec3 v, vec3 hitAt) {  // a fixture leaves the ground at speed v, struck at hitAt
  const Prop q = W.props[id];
  const PropDef &d = PROPS[q.kind];
  vec3 h = d.boxH.x > 0 ? d.boxH : vec3{d.r, d.h * .5f, d.r}, off{0, d.h * .5f, 0};
  if (d.boxH.x <= 0 && (q.kind == PR_BENCH || q.kind == PR_SAWHORSE || q.kind == PR_HOTDOG || q.kind == PR_BIKERACK)) h.z = d.r * .45f;
  if (q.kind == PR_SHED) {
    h = {1.9f, 1.75f, 1.5f};
    off.x = 1.95f;
  }
  if (q.kind == PR_TOLLARM) {
    h = {.1f, .5f, 1.6f};
    off.z = -1.6f;
  }
  const quat face = qaxis({0, 1, 0}, -q.yaw);
  vec3 c = q.p + qrot(face, off), arm = hitAt - c;
  vec3 ax = cross(arm, v);
  float k = d.h > 2.5f ? .55f : 1.f;
  add(q.kind, q.p, face, off, h, d.mass, v * k, ax * (1.4f / (h.y * h.y + .15f)) * (d.h > 2.5f ? .8f : .35f) + r.dir() * (d.h > 2.5f ? .2f : 2.f), {1, 1, 1},
      -1);
}
void Debris::step(float dt) {
  for (Bit &o : b) {
    if (!o.on) continue;
    o.t += dt;
    if (o.t > 240 || len(o.c - hero.p) > 190) {
      o.on = false;
      continue;
    }
    if (o.dent >= 0 && gDents.puts - o.dentAt > DentPool::N * 2 / 5) {
      const Dent k = gDents.d[o.dent];
      o.dent = gDents.put(k.d);
      o.dentAt = gDents.puts;
    }
    if (o.still) continue;
    o.v.y -= CAR_G * dt;
    o.v *= 1 - .12f * dt;
    o.w *= 1 - .5f * dt;
    if (o.mesh >= DEB_CAR_BASE && o.t < 3 && o.h.z > 3 * o.h.y && o.h.z > 1.5f * o.h.x) {
      const vec3 L = qrot(o.q, {0, 0, 1}), T = cross(L, vec3{0, 1, 0});
      o.w -= T * ((L.y * 34 + dot(o.w, T) * 7) * dt / std::max(.05f, dot(T, T)));
    }
    float lw = len(o.w);
    if (lw > 24) o.w *= 24 / lw;  // a bumper tumbles about its length and turns flat, it does not go end over end
    o.c += o.v * dt;
    lw = len(o.w);
    if (lw > 1e-4f) o.q = qnorm(qmul(qaxis(o.w / lw, lw * dt), o.q));
    float I = (o.h.x * o.h.x + o.h.y * o.h.y + o.h.z * o.h.z) * .36f, lift = 0;
    int down = 0;
    vec3 n;
    vec3 c0 = o.c;
    c0.y -= std::min(o.h.x, std::min(o.h.y, o.h.z));
    if (W.collide(c0, .12f, .25f, .3f, n)) {
      o.c += vec3{c0.x - o.c.x, 0, c0.z - o.c.z};
      float vn = dot(o.v, n);
      if (vn < 0) {
        o.v -= n * (vn * 1.35f);
        if (vn < -4) noiseAt(SX_THUD, o.c, .3f, 1.3f);
      }
    }
    float gy = W.ground(o.c.x, o.c.z, o.c.y + .4f).y;
    float R = len(o.h);
    if (o.c.y - R > gy + .3f) continue;
    for (int k = 0; k < 8; k++) {
      vec3 a = qrot(o.q, {k & 1 ? o.h.x : -o.h.x, k & 2 ? o.h.y : -o.h.y, k & 4 ? o.h.z : -o.h.z}), p = o.c + a;
      float g = R > .9f ? W.ground(p.x, p.z, p.y + .5f).y : gy;
      if (p.y >= g) continue;
      down++;
      lift = std::max(lift, g - p.y);
      vec3 v = o.v + cross(o.w, a);
      if (v.y >= 0) continue;
      vec3 ra = cross(a, vec3{0, 1, 0});
      float kn = 1 / (1 + dot(ra, ra) / I), j = -v.y * (v.y < -1.2f ? 1.32f : 1) * kn;
      o.v.y += j;
      o.w += ra * (j / I);
      if (v.y < -2.2f && o.m > 6) noiseAt(o.mesh >= DEB_CAR_BASE ? SX_CLANK : SX_THUD, p, sat(-v.y / 14) * .5f, o.mesh >= DEB_CAR_BASE ? .8f : 1.2f);
      vec3 t = flat(o.v + cross(o.w, a));
      float tl = len(t);
      if (tl > .02f) {
        t = t / tl;
        vec3 rt = cross(a, t);
        float kt = 1 / (1 + dot(rt, rt) / I), f = std::min(tl * kt, .5f * j + .25f * CAR_G * dt);
        o.v -= t * f;
        o.w -= rt * (f / I);
        if (tl > 5 && o.mesh >= DEB_CAR_BASE && r.chance(.12f)) fx.sparks(p, t * tl, 2);
      }
    }
    o.c.y += lift * .6f;
    if (down && len(o.v) < .35f && len(o.w) < .6f) {
      o.rest += dt;
      o.v *= .9f;
      o.w *= .85f;
      if (o.rest > .5f) o.still = true;
    } else
      o.rest = 0;
  }
}
// A moving car kicks what lies in its way.
void Debris::kick(const Shell &s) {
  float sp = len(s.c->v);
  if (sp < 1) return;
  for (Bit &o : b) {
    if (!o.on || o.t < .25f || o.m > 90 || o.c.x < s.lo.x - .3f || o.c.x > s.hi.x + .3f || o.c.z < s.lo.z - .3f || o.c.z > s.hi.z + .3f ||
        o.c.y > s.hi.y + .3f || o.c.y < s.lo.y - .4f)
      continue;
    vec3 n;
    float d;
    if (!s.inside(s.local(o.c), s.turnIn(o.v - s.vel(o.c)), std::min(.3f, std::min(o.h.x, o.h.z)), n, d, true)) continue;
    n = s.X * n.x + s.Z * n.z;
    vec3 rv = o.v - s.vel(o.c);
    float vn = dot(rv, n);
    if (vn < 0) {
      o.v += n * (-vn * 1.25f) + vec3{0, std::min(3.f, -vn * .22f), 0};
      o.w += r.dir() * std::min(9.f, -vn);
      if (vn < -3) noiseAt(SX_THUD, o.c, sat(-vn / 16) * .6f, 1.25f);
    }
    o.c += n * std::min(d, .3f);
    o.still = false;
    o.rest = 0;
  }
}
void Debris::write(Snap &s) const {
  for (int i = 0; i < DEB_N; i++) {
    const Bit &o = b[i];
    DebS &d = s.deb[i];
    d.mesh = o.on ? (int16_t)o.mesh : (int16_t)-1;
    if (!o.on) continue;
    d.q = o.q;
    d.p = o.c - qrot(o.q, o.off);
    d.dent = (int16_t)o.dent;
    d.col = o.col;
  }
}
vec3 BlastSys::tankPos(int idx) {
  if (idx < 4) {
    const int i = idx / 2, t = idx % 2;
    const float side = i ? -1.f : 1.f;
    const float ux = side * (i ? 66.f : 60.f);
    const float uz = (i ? 120.f : 124.f) + (t ? 3.8f : -3.8f);
    return AIRFIELD[i] + vec3{ux, 2.15f, uz};
  }
  if (idx < 10) {
    // South Port Oil Refinery vertical storage tanks (2 north + 4 south, r = 10.5m, h = 11.5m)
    static const vec3 ref[6] = {
        {-1245.4f, NJ_LOW + 5.5f, 814.f}, {-1218.6f, NJ_LOW + 5.5f, 814.f}, {-1245.4f, NJ_LOW + 5.5f, 918.6f},
        {-1218.6f, NJ_LOW + 5.5f, 918.6f}, {-1245.4f, NJ_LOW + 5.5f, 945.4f}, {-1218.6f, NJ_LOW + 5.5f, 945.4f},
    };
    return ref[idx - 4];
  }
  // North Turnpike Bulk Fuel Tank Farm (2x2, r = 7.5m, h = 10m)
  const int k = idx - 10;
  return {-2050.f + ((k & 1) ? 9.56f : -9.56f), NJ_Y + 5.f, -1000.f + ((k >> 1) ? 9.56f : -9.56f)};
}
void BlastSys::clear() {
  q.clear();
  for (int i = 0; i < TANK_N; i++) {
    tankCool[i] = tankFire[i] = 0;
    tankBy[i] = -1;
  }
  pumpBurst = 0;
  pumpBurstT = 0;
}
void BlastSys::disown() {  // what is queued or burning goes off as nobody's doing
  for (auto &b : q)
    if (b.by == DR_PLAYER) b.by = DR_NONE;
  for (int &by : tankBy)
    if (by == DR_PLAYER) by = DR_NONE;
}
void BlastSys::notePump(vec3 p, int by) {
  if (pumpBurstT <= 0 || len(p - pumpBurstP) > 28.f) {
    pumpBurst = 1;
    pumpBurstP = p;
  } else {
    pumpBurstP = lerp(pumpBurstP, p, .35f);
    ++pumpBurst;
  }
  pumpBurstT = 4.f;
  if (pumpBurst == 3) {
    // Underground storage tank / canopy secondary detonation once multiple pumps blow.
    queue(pumpBurstP + vec3{0, 1.5f, 0}, 1.9f, .45f, by);
  }
}
void BlastSys::detonate(vec3 p, float power, int skip, int by, bool destruct) {
  fx.explode(p, power);
  noiseAt(SX_BOOM, p, clampf(.85f + power * .28f, .9f, 1.55f), clampf(1.12f - power * .12f, .72f, 1.15f));
  gEvents.push(EV_EXPLODE, p, power, skip, by);
  cars.blast(p, skip, by, power, destruct);
}
void BlastSys::blastProps(vec3 at, float radius, float power, int by) {
  const float propR = radius * (power >= 1.2f ? 1.18f : 1.f);
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && t->dist(at) < propR + 8.f)
      for (int j = t->prop0; j < t->prop0 + t->nprop; j++) {
        auto &pr = W.props[j];
        if (pr.broken || PROPS[pr.kind].mass <= 0) continue;
        float d = len(pr.p + vec3{0, PROPS[pr.kind].h * .45f, 0} - at);
        if (d > propR) continue;
        float k = 1.f - d / std::max(1.f, propR);
        vec3 n = norm(pr.p - at + vec3{0, .4f, 0});
        topple(j, pr.p + vec3{0, PROPS[pr.kind].h * .4f, 0}, -n, 14.f + 7.f * power * (.4f + .6f * k), n * (7.f + 4.5f * power * (.4f + .6f * k)), by);
      }
}
void BlastSys::checkFuelFarms(vec3 at, float radius, int by) {
  for (int idx = 0; idx < TANK_N; idx++) {
    if (tankCool[idx] > 0) continue;
    vec3 tp = tankPos(idx);
    const float tr = tankRadius(idx);
    if (len(at - tp) > radius + tr) continue;
    tankCool[idx] = 45.f;
    tankFire[idx] = idx < 4 ? 22.f : 28.f;
    tankBy[idx] = by;
    const float pwr = idx < 4 ? 2.4f : 2.75f;
    const float off = idx < 4 ? 3.4f : tr * .55f;
    queue(tp, pwr, .15f, by);
    queue(tp + vec3{-off, .8f, 0}, 1.75f, .38f, by);
    queue(tp + vec3{off, .8f, 0}, 1.75f, .60f, by);
  }
}
void BlastSys::step(float dt) {
  if (pumpBurstT > 0) {
    pumpBurstT -= dt;
    if (pumpBurstT <= 0) pumpBurst = 0;
  }
  Rng &r = debris.r;
  for (int idx = 0; idx < TANK_N; idx++) {
    if (tankCool[idx] > 0) tankCool[idx] = std::max(0.f, tankCool[idx] - dt);
    if (tankFire[idx] > 0) {
      tankFire[idx] = std::max(0.f, tankFire[idx] - dt);
      vec3 tp = tankPos(idx);
      const float spread = idx < 4 ? 4.5f : tankRadius(idx) * .6f;
      if (len(tp - hero.p) < 340.f && r.chance(dt * 18.f)) {
        vec3 p = tp + vec3{r.r(-spread, spread), r.r(.2f, idx < 4 ? 1.6f : 5.5f), r.r(-spread * .4f, spread * .4f)};
        float k = sat(tankFire[idx] / 12.f);
        if (k > .2f) fx.fire(p, {r.r(-.8f, .8f), r.r(2.2f, 5.8f), r.r(-.8f, .8f)}, r.r(.7f, 1.8f) * k, r.r(.4f, .9f));
        fx.smoke(p + vec3{0, .8f, 0}, {r.r(-.7f, .7f), r.r(2.5f, 6.2f), r.r(-.7f, .7f)}, r.r(1.8f, 4.0f), .95f, r.r(2.6f, 4.8f));
      }
    }
  }
  if (q.empty()) return;
  std::vector<Pending> ready;
  for (size_t i = 0; i < q.size();) {
    q[i].delay -= dt;
    if (q[i].delay <= 0) {
      ready.push_back(q[i]);
      q.erase(q.begin() + (long)i);
    } else
      ++i;
  }
  for (const Pending &b : ready) detonate(b.p, b.power, b.skip, b.by);
}
static float nodeNoise(uint32_t gen, int n, int ch) {
  uint32_t h = gen * 73856093u ^ (uint32_t)n * 19349663u ^ (uint32_t)ch * 83492791u;
  h ^= h >> 13;
  h *= 0x5bd1e995u;
  h ^= h >> 15;
  return (h & 0xffff) / 32768.f - 1;
}  // -1..1, the same for one car every time
// Pushes the skin in by up to depth along m (body frame), at one node or spread around a point. Returns how much the metal took; full is how much of its travel
// is used up.
float dent(Vehicle &c, int node, vec3 at, vec3 m, float depth, float &full) {
  const Hull &h = hullFor(c.kind);
  if (depth <= 0) return 0;
  auto used = [&](int n) {
    vec3 d = c.d[n];
    float cap =
        fabsf(m.x) * (m.x > 0 ? h.hi[n].x : -h.lo[n].x) + fabsf(m.y) * (m.y > 0 ? h.hi[n].y : -h.lo[n].y) + fabsf(m.z) * (m.z > 0 ? h.hi[n].z : -h.lo[n].z);
    return dot(d, m) / std::max(.05f, cap);
  };
  auto fold = [&](int n, float a) {  // a panel pushed from its end folds: the next row of nodes rises and swells out
    int i = n / (LY * LZ), j = n / LZ % LY, k = n % LZ;
    if (fabsf(m.x) > .6f) {
      int q = i + (m.x > 0 ? 1 : -1);
      if (q < 0 || q >= LX) return;
      int b = (q * LY + j) * LZ + k;
      float r = .70f + .30f * nodeNoise(c.gen, b, 1);
      if (j == 2) c.d[b].y += a * .66f * r * (k == 0 || k == LZ - 1 ? .55f : 1);
      if (k == 0 || k == LZ - 1) c.d[b].z += (k ? 1 : -1) * a * .20f * r;
      c.d[b] = clampNode(h, b, c.d[b]);
    } else if (m.y < -.6f && j == 2)
      for (int e : {0, LZ - 1}) {
        int b = (i * LY + 1) * LZ + e;
        c.d[b].z += (e ? 1 : -1) * a * .16f;
        c.d[b] = clampNode(h, b, c.d[b]);
      }
    vec3 t{0, nodeNoise(c.gen, n, 2), nodeNoise(c.gen, n, 3)};
    c.d[n] = clampNode(h, n, c.d[n] + projPlane(t, m) * (a * .20f));
  };
  c.soft = true;
  c.crushT = 0;
  if (node >= 0) {
    vec3 o = c.d[node];
    c.d[node] = clampNode(h, node, o + m * depth);
    c.pin[node] = 1;
    float got = dot(c.d[node] - o, m);
    fold(node, got);
    full = std::max(full, used(node));
    return got;
  }
  float ww = 0, w[LN];
  vec3 q0 = latticeAt(c.s(), c.d, at);
  for (int k = 0; k < h.n; k++) {
    int n = h.skin[k];
    vec3 e = h.shape[n] - at;
    e.y *= .45f;
    w[n] = expf(-dot(e, e) / .30f);
    if (dot(e, m) > .5f) w[n] = 0;
  }  // a deep narrow dent: only the near side moves
  for (int it = 0; it < 2; it++) {
    vec3 D[LN];
    for (int n = 0; n < LN; n++) D[n] = {0, 0, 0};
    for (int k = 0; k < h.n; k++) D[h.skin[k]] = m * w[h.skin[k]];
    ww = std::max(.12f, dot(latticeAt(c.s(), D, at), m));
    float left = depth - dot(latticeAt(c.s(), c.d, at) - q0, m);
    if (left < .002f) break;
    for (int k = 0; k < h.n; k++) {
      int n = h.skin[k];
      if (w[n] < .02f) continue;
      float a = std::min(left * w[n] / ww, depth * 1.6f);
      c.d[n] = clampNode(h, n, c.d[n] + m * a);
      if (w[n] > .5f) c.pin[n] = 1;
      if (w[n] > .35f && !it) {
        fold(n, a * .7f);
        full = std::max(full, used(n) * w[n]);
      }
    }
  }
  return std::max(0.f, dot(latticeAt(c.s(), c.d, at) - q0, m));
}
// One tick of the lattice: springs to its bent shape, links that carry the blow through the body, yield. kick: the body's own change of speed (body frame),
// which the loose metal resists.
static void bendStep(Vehicle &c, vec3 kick, float dt) {
  const Hull &h = hullFor(c.kind);
  vec3 was[LN];
  memcpy(was, c.d, sizeof was);
  c.crushT += dt;
  float big = 0;
  for (int n = 0; n < LN; n++) {
    if (c.pin[n]) {
      c.dv[n] = {0, 0, 0};
      continue;
    }
    float g = h.give[n], w = lerp(54.f, 27.f, g);
    c.dv[n] += (c.set[n] - c.d[n]) * (w * w * dt) - kick * (.20f * g);
    c.dv[n] *= 1 / (1 + 2 * .30f * w * dt);
    float l = len(c.dv[n]);
    if (l > 22) c.dv[n] *= 22 / l;
    c.d[n] += c.dv[n] * dt;
  }
  for (int it = 0; it < 2; it++)
    for (auto &e : gLinks.l) {
      vec3 r = h.rest[e.a] - h.rest[e.b], a = r + c.d[e.a] - c.d[e.b], b = r + c.set[e.a] - c.set[e.b];
      float la = len(a), lb = len(b), l0 = len(r);
      if (la < 1e-4f) continue;
      float k = e.k, x = la - lb;
      if (la > l0 * 1.08f) {
        k = .45f;
        x = std::max(x, la - l0 * 1.08f);
      }
      if (la < l0 * .24f) {
        k = .5f;
        x = la - l0 * .24f;
      }
      float ga = c.pin[e.a] ? .02f : h.give[e.a], gb = c.pin[e.b] ? .02f : h.give[e.b];
      vec3 q = a * (x * k / (la * (ga + gb)));
      c.d[e.a] -= q * ga;
      c.d[e.b] += q * gb;
    }
  for (int i = 0; i + 1 < LX; i++)
    for (int j = 0; j < LY * LZ; j++) {
      int a = i * LY * LZ + j, b = a + LY * LZ;
      float r = h.rest[b].x - h.rest[a].x, g = r + c.d[b].x - c.d[a].x;
      if (g < r * .16f) {
        float q = (r * .16f - g), t = c.pin[a] == c.pin[b] ? h.give[a] / (h.give[a] + h.give[b]) : c.pin[b];
        c.d[a].x -= q * t;
        c.d[b].x += q * (1 - t);
      }
    }  // rows never pass through each other
  for (int n = 0; n < LN; n++) {
    c.d[n] = clampNode(h, n, c.d[n]);
    vec3 e = c.d[n] - c.set[n];
    float l = len(e), y = lerp(.034f, .046f, h.give[n]);
    if (l > y) c.set[n] += e * (1 - y / l);
    vec3 nv = (c.d[n] - was[n]) / dt;
    c.dv[n] = lerp(c.dv[n], nv, .5f);
    float lv = len(c.dv[n]);
    if (lv > 22) c.dv[n] *= 22 / lv;
    big = std::max(big, std::max(l * 6, lv));
    c.pin[n] = 0;
  }
  if (c.crushT > .35f && big < .06f) {
    memcpy(c.d, c.set, sizeof c.d);
    for (vec3 &v : c.dv) v = {0, 0, 0};
    c.soft = false;
  }
  float move = 0;
  if (c.dent >= 0) {
    const Dent &k = gDents.d[c.dent];
    for (int n = 0; n < LN; n++) {
      vec3 e = c.d[n] - k.d[n];
      move = std::max(move, dot(e, e));
    }
  } else
    for (vec3 &d : c.d) move = std::max(move, dot(d, d) * .5f);
  if (move > .004f * .004f || (!c.soft && move > 1e-8f)) {
    c.dent = gDents.put(c.d);
    c.dentAt = gDents.puts;
    for (int w = 0; w < 4; w++) {
      float cam;
      wheelBend(c.kind, w, c.d, c.toe[w], cam);
    }
  }
}
// Where a part of a car is, body frame: middle and half size. Used when it comes off.
static void partBox(int kind, int part, vec3 &c, vec3 &h) {
  const VehSpec &s = VEH[kind];
  vec3 b = s.half;
  float lo = s.cy - b.y;
  const Hull &hl = hullFor(kind);
  auto top = [&](float x) {
    float u = clampf((x / b.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
    int i = (int)u;
    return lo + 2 * b.y * lerp(hl.top[i], hl.top[i + 1], u - i);
  };
  switch (part) {
    case VP_BUMP_F:
      c = {b.x - .08f, lo + .30f, 0};
      h = {.10f, .13f, b.z * .97f};
      break;
    case VP_BUMP_R:
      c = {-b.x + .08f, lo + .32f, 0};
      h = {.10f, .13f, b.z * .97f};
      break;
    case VP_HOOD:
      c = {b.x * .70f, top(b.x * .7f), 0};
      h = {b.x * .24f, .035f, b.z * .84f};
      break;
    case VP_TRUNK:
      c = {-b.x * .82f, top(-b.x * .82f), 0};
      h = {b.x * .15f, .035f, b.z * .82f};
      break;
    case VP_DOOR_FL:
    case VP_DOOR_FR:
    case VP_DOOR_RL:
    case VP_DOOR_RR: {
      bool r = part == VP_DOOR_FR || part == VP_DOOR_RR, back = part >= VP_DOOR_RL;
      c = {s.door.x + (back ? -1.05f : .12f), lerp(lo, top(s.door.x), .55f), r ? b.z - .03f : -b.z + .03f};
      h = {.52f, b.y * .82f, .05f};
      break;
    }
    case VP_WHEEL_FL:
    case VP_WHEEL_FR:
    case VP_WHEEL_RL:
    case VP_WHEEL_RR:
      c = wheelHub(kind, part - VP_WHEEL_FL, SUSP_REST, nullptr);
      h = {s.wheelR, s.wheelR, s.wheelW * .5f};
      break;
    case VP_LAMP_L:
    case VP_LAMP_R:
      c = {b.x - .05f, lerp(lo, top(b.x), .72f), part == VP_LAMP_R ? b.z * .74f : -b.z * .74f};
      h = {.06f, .08f, .16f};
      break;
    case VP_GLASS_F:
      c = {s.seat.x + .75f, top(0) - .28f, 0};
      h = {.25f, .22f, b.z * .7f};
      break;
    case VP_GLASS_R:
      c = {s.seat.x - 1.6f, top(0) - .28f, 0};
      h = {.25f, .2f, b.z * .7f};
      break;
    default:
      c = {s.seat.x - .2f, top(0) - .25f, part == VP_GLASS_RT ? b.z * .86f : -b.z * .86f};
      h = {.8f, .2f, .04f};
      break;
  }
}
static bool hasPart(int kind, int part) {
  if (kind >= VK_EXT_FIRST) {
    const VehExtMeta &m = vehMeta(kind);
    if (part >= VP_WHEEL_FL && part <= VP_WHEEL_RR) return VEH[kind].hasWheel(part - VP_WHEEL_FL);
    if (m.openCab && (part == VP_DOOR_FL || part == VP_DOOR_FR || part == VP_GLASS_L || part == VP_GLASS_RT)) return false;
    if (part == VP_DOOR_RL || part == VP_DOOR_RR) return m.hasRearDoors;
    if (part == VP_HOOD) return m.hasHood;
    if (part == VP_TRUNK) return m.hasTrunk;
    return true;
  }
  if (part == VP_DOOR_RL || part == VP_DOOR_RR)
    return kind != VK_COMPACT && kind != VK_SPORT && kind != VK_MUSCLE && kind != VK_BUS && kind != VK_TRUCK && kind != VK_VAN;
  if (kind == VK_BUS) return part != VP_HOOD && part != VP_TRUNK && part != VP_DOOR_FL && part != VP_DOOR_FR;
  if (part == VP_TRUNK || part == VP_HOOD) return kind != VK_TRUCK && !(kind == VK_VAN && part == VP_TRUNK);
  return true;
}
// Takes a part off a vehicle: metal flies away as debris, glass and lamps burst. kick: extra speed, world frame.
static void tearOff(Vehicle &c, int part, vec3 kick) {
  if (c.broken >> part & 1 || !hasPart(c.kind, part)) return;
  c.broken |= 1u << part;
  c.loose &= ~(1u << part);
  vec3 m, h;
  partBox(c.kind, part, m, h);
  vec3 at = c.at(m + latticeAt(c.s(), c.d, m)), v = c.v + cross(c.w, at - c.cg());
  if (part >= VP_GLASS_F && part <= VP_GLASS_RT) {
    for (int i = 0; i < 3; i++) fx.shards(c.at(m + latticeAt(c.s(), c.d, m) + vec3{0, 0, h.z * (i - 1) * .6f}), v + kick * .5f, 16);
    if (c.sndT[2] <= 0) {
      noiseAt(SX_GLASS, at, .8f, debris.r.r(.92f, 1.1f));
      c.sndT[2] = .12f;
    }
    return;
  }
  if (part == VP_LAMP_L || part == VP_LAMP_R) {
    fx.shards(at, v + kick * .4f, 14);
    if (c.sndT[2] <= 0) {
      noiseAt(SX_GLASS, at, .35f, 1.35f);
      c.sndT[2] = .12f;
    }
    return;
  }
  if (const vec3 z = carArt.size[c.kind][part]; z.x > 0)
    m = carArt.mid[c.kind][part],
    h = {std::max(z.x, .03f), std::max(z.y, .03f), std::max(z.z, .03f)};  // the real shape: a bumper wraps round the corners and lies flat
  debris.add(Debris::DEB_CAR_BASE + c.kind * VP_N + part, c.p, c.q, m, h, PART_KG[part], v + kick, c.w + debris.r.dir() * (2 + len(kick)), c.col, c.dent);
}
// Solves all contacts of a tick together. Soft ones are held to the force the metal yields at, and bend it by their depth.
void resolve(std::vector<Hit> &hits, float dt) {
  for (Hit &h : hits) {
    Shell &a = *h.a, *b = h.b;
    vec3 ra = h.p - a.G, rb = b ? h.p - b->G : vec3{0, 0, 0};
    if (h.level) {
      const float even = lerp(.75f, .30f, smooth(16, 30, dot(b->c->v - a.c->v, h.n)));
      ra.y = lerp(h.mid - a.G.y, -.08f * a.c->s().cgY, even);
      rb.y = lerp(h.mid - b->G.y, -.08f * b->c->s().cgY, even);
      if (const float dive = .16f * smooth(5, 22, dot(b->c->v - a.c->v, h.n)); dive > 0)
        ra.y -= dive * fabsf(dot(h.n, a.X)), rb.y -= dive * fabsf(dot(h.n, b->X));
    }  // bumpers, sills and crossmembers take a push over their whole height, so it goes in near the middle of mass and not at the lowest node, or the struck
       // car would be tipped over the nose of the other. At real speed it still may be, and whatever is hit on the nose lifts its tail
    vec3 rel = a.c->v + cross(a.c->w, ra) - (b ? b->c->v + cross(b->c->w, rb) : vec3{0, 0, 0});
    h.v0 = -dot(rel, h.n);
    vec3 tv = rel + h.n * h.v0;
    h.vt = len(tv);
    h.t = h.vt > .01f ? tv / h.vt : norm(cross(h.n, vec3{.31f, .2f, .93f}));
    h.an = cross(ra, h.n);
    h.at = cross(ra, h.t);
    h.ian = a.spin(h.an);
    h.iat = a.spin(h.at);
    float kn = a.im + dot(h.an, h.ian), kt = a.im + dot(h.at, h.iat);
    if (b) {
      h.bn = cross(rb, h.n);
      h.bt = cross(rb, h.t);
      h.ibn = b->spin(h.bn);
      h.ibt = b->spin(h.bt);
      kn += b->im + dot(h.bn, h.ibn);
      kt += b->im + dot(h.bt, h.ibt);
    }
    h.mn = kn > 0 ? 1 / kn : 0;
    h.mt = kt > 0 ? 1 / kt : 0;
    h.left = h.depth - .012f;
    bool ca = a.c->s().cls == VC_CAR, cb = b && b->c->s().cls == VC_CAR;
    if (h.v0 < 1.1f || !(ca || cb)) {
      h.e = h.v0 > 1 ? .12f : 0;
      h.part = b ? .5f : 1;
      continue;
    }
    float ya = ca ? a.h->yield : a.c->s().mass * (a.c->driver == DR_NONE ? 1.5f : 3.2f),
          yb = cb ? b->h->yield : b ? b->c->s().mass * (b->c->driver == DR_NONE ? 1.5f : 3.2f) : 1e9f;
    if (ca && cb) {
      const float A = ya, B = yb;
      if (fabsf(dot(h.n, a.Z)) > .7f) ya = std::min(A, B * 3.5f);
      if (fabsf(dot(h.n, b->Z)) > .7f) yb = std::min(B, A * 3.5f);
    }  // the flank of a bus is sheet metal too
    h.soft = true;
    h.part = b ? yb / (ya + yb) : 1;
    float full = 0, took = 0;
    const vec3 la = a.local(h.p), ma = a.turnIn(h.n), lb = b ? b->local(h.p) : la, mb = b ? b->turnIn(-h.n) : ma;
    const float ramDentA = ((a.c->modBits & MOD_RAM) && (la.x > a.c->s().half.x * .20f || ma.x < -.35f)) ? .55f : 1.f;
    const float ramDentB = (b && (b->c->modBits & MOD_RAM) && (lb.x > b->c->s().half.x * .20f || mb.x < -.35f)) ? .55f : 1.f;
    if (ca) took += dent(*a.c, h.na, la, ma, h.depth * h.part * ramDentA, full);
    if (cb) took += dent(*b->c, h.nb, lb, mb, h.depth * (1 - h.part) * ramDentB, full);
    if (ca && cb && h.depth - took > .02f) {
      took += dent(*a.c, h.na, la, ma, (h.depth - took) * ramDentA, full);
      if (h.depth - took > .02f) took += dent(*b->c, h.nb, lb, mb, (h.depth - took) * ramDentB, full);
    }  // what one of them cannot take any more the other one has to
    h.left = h.depth - took;
    if (h.left < .03f)
      h.cap = std::min(ya, yb) * dt * h.wide * (b ? ca && cb ? .62f : .24f : 1) * (1 + 2.6f * full * full);
    else
      h.e = .08f;
  }
  int n = (int)hits.size();
  for (int it = 0; it < 10; it++)
    for (int q = 0; q < n; q++) {
      Hit &h = hits[it & 1 ? n - 1 - q : q];
      Vehicle &a = *h.a->c, *b = h.b ? h.b->c : nullptr;
      float vn = dot(a.v, h.n) + dot(a.w, h.an), ima = h.a->im, imb = b ? h.b->im : 0;
      if (b) vn -= dot(b->v, h.n) + dot(b->w, h.bn);
      float j = clampf(h.jn + (h.e * h.v0 - vn) * h.mn * .8f, 0, h.cap), d = j - h.jn;
      h.jn = j;
      a.v += h.n * (d * ima);
      a.w += h.ian * d;
      if (b) {
        b->v -= h.n * (d * imb);
        b->w -= h.ibn * d;
      }
      float vt = dot(a.v, h.t) + dot(a.w, h.at);
      if (b) vt -= dot(b->v, h.t) + dot(b->w, h.bt);
      float mx = h.grip * h.jn;
      j = clampf(h.jt - vt * h.mt * .8f, -mx, mx);
      d = j - h.jt;
      h.jt = j;
      a.v += h.t * (d * ima);
      a.w += h.iat * d;
      if (b) {
        b->v -= h.t * (d * imb);
        b->w -= h.ibt * d;
      }
    }
  for (Hit &h : hits)
    if (h.jn > 0) {
      Shell &a = *h.a, *b = h.b;
      float v1 = -(dot(a.c->v, h.n) + dot(a.c->w, h.an) - (b ? dot(b->c->v, h.n) + dot(b->c->w, h.bn) : 0)),
            e = h.v0 > 1.6f ? h.jn * std::max(0.f, h.v0 + v1) * .5f : 0;
      a.work += e * h.part * a.im;
      if (b) b->work += e * (1 - h.part) * b->im;
      for (Shell *s : {h.a, h.b})
        if (s) {
          const vec3 l = s->local(h.p);
          s->l0 = {std::min(s->l0.x, l.x), std::min(s->l0.y, l.y), std::min(s->l0.z, l.z)};
          s->l1 = {std::max(s->l1.x, l.x), std::max(s->l1.y, l.y), std::max(s->l1.z, l.z)};
          if (h.v0 > s->bang) {
            s->bang = h.v0;
            s->at = h.p;
            s->away = s == h.a ? h.n : -h.n;
            s->foe = s == h.a ? (b ? b->c->id : -1) : a.c->id;
          }
          if (h.vt > 2.2f && h.vt > s->slide) {
            s->slide = h.vt;
            s->slideP = h.p;
            s->slideV = h.t * (s == h.a ? h.vt : -h.vt);
          }
        }
    }
  for (Hit &h : hits)
    if (h.b && h.left > .45f) h.a->deep = h.b->deep = true;  // one inside the other: only a car put down on top of another gets there
  for (int it = 0; it < 3; it++)
    for (Hit &h : hits) {
      float im = h.a->im + (h.b ? h.b->im : 0), d = h.left - dot(h.a->move - (h.b ? h.b->move : vec3{0, 0, 0}), h.n);
      if (d <= 0 || im <= 0) continue;
      d = std::min(d * .45f, .22f) / im;
      h.a->move += h.n * (d * h.a->im);
      if (h.b) h.b->move -= h.n * (d * h.b->im);
    }
}
// Speed at which each kind of street furniture gives way to a 1700 kg car; a lighter thing needs more.
bool gives(int kind, float v, float m, float *lim) {
  static const float need[] = {
      5,    6,    4,    3,    1.4f, .7f,  3,    1.6f, 0,    .8f,  2.5f, 99,   99,   99,   5.5f, 5.5f,  // 0..15 (PR_SHELTER = 5.5)
      99,   2.6f, 2.2f, .4f,  .2f,  2,    6,    4.5f, 1.4f, 1.4f, 1.4f, 6,    99,   2.4f, 3,    .3f,   // 16..31
      1.8f, 2.2f, 2.6f, 3.2f, 1.2f, 2.2f, 2.8f, 2.8f, 3.4f, 3.2f, 3.0f, 3.0f, 2.6f, 2.0f,              // 32..45 (Tier 1 fences/railings/barriers)
      3.8f, 5.0f, 3.5f, 4.2f, 5.0f, 3.5f, 1.8f, 1.0f, 1.8f, 2.8f, 3.0f, 4.8f, 5.2f, 2.4f, .8f,  1.2f,  // 46..61
      .3f,  1.4f, 2.0f, 1.0f, 2.2f, .4f,  4.5f, 3.5f, 5.2f, 2.4f, 1.4f, 2.2f, 3.6f,                    // 62..74
      7.5f, 7.0f, 7.0f, 7.0f, 7.0f, 7.0f, 7.0f, 5.5f,                                                   // 75..82 (rooftop water tower, billboards, HVAC)
      99, 99, 99, .2f, .2f, .2f,  // street trees and curbside deliveries
  };
  static_assert(sizeof need / sizeof *need == PR_COUNT, "one per kind of prop");
  float l = need[kind] * sqrtf(1700 / m);
  if (lim) *lim = l;
  return PROPS[kind].mass > 0 && v >= l;
}
// A fixture is hit at `at` with closing speed v by something moving at vc, n pointing back at it: it flies off, with its noise, water and glass.
void topple(int pi, vec3 at, vec3 n, float v, vec3 vc, int by) {
  const Prop q = W.props[pi];
  const PropDef &d = PROPS[q.kind];
  const bool heavy = d.mass > 50;
  W.breakProp(pi);
  if (q.kind != PR_WATER_TOWER)
    debris.prop(pi, vc * .85f + n * (-v * .35f) + vec3{0, clampf(v * .16f, .5f, 3.2f), 0}, at);
  gEvents.push(EV_PROP, at, v, pi, by);
  noiseAt(heavy ? SX_CRASH : SX_THUD, at, sat(v / 16) * (heavy ? .8f : .6f), heavy ? 1.25f : 1.15f);
  if (v > 5 && d.mass > 25) fx.sparks(at, vc * .5f, 10);
  if (q.kind == PR_HYDRANT) fx.geyser(q.p);
  if (q.kind == PR_PHONE || q.kind == PR_NEWSBOX || (q.kind >= PR_NEWS2 && q.kind <= PR_NEWS4) || q.kind == PR_CART || q.kind == PR_SHELTER ||
      q.kind == PR_GUMBALL || q.kind == PR_PARKBOOTH)
    fx.shards(at, vc * .4f, q.kind == PR_SHELTER ? 28 : 14);
  if (q.kind == PR_LAMP || q.kind == PR_SIGNAL || q.kind == PR_SIGNAL_B || q.kind == PR_SIGPOLE || q.kind == PR_LANTERN || q.kind == PR_ROOF_POLE ||
      q.kind == PR_FLOOD_POLE || q.kind == PR_PRECINCT_LAMP || q.kind == PR_PARKSIGN)
    fx.sparks(q.p + vec3{0, d.h * .7f, 0}, vc * .2f, 16);
  if (q.kind == PR_PICKET || q.kind == PR_WOOD_FENCE || q.kind == PR_HOARDING || q.kind == PR_TIMBER_RAIL || q.kind == PR_PICNIC || q.kind == PR_COUCH ||
      q.kind == PR_FRUITSTAND)
    fx.burst(at, vc * .3f + vec3{0, 1.2f, 0}, 10, 1.4f, {.65f, .52f, .38f}, .55f, .09f, Fx::VAPOUR, .3f, .7f);
  if (q.kind == PR_GASPUMP) {
    fx.sparks(q.p + vec3{0, 1.f, 0}, vc * .4f + vec3{0, 3.f, 0}, 20);
    blasts.notePump(q.p, by);
    blasts.queue(q.p + vec3{0, 1.f, 0}, 1.25f, v > 15.f ? debris.r.r(.12f, .28f) : .06f, by);
  }
  if ((q.kind == PR_HOTDOG || q.kind == PR_CART) && v > 12.f) {
    // NYC street food cart propane tank pop.
    blasts.queue(q.p + vec3{0, 1.f, 0}, .75f, debris.r.r(.10f, .22f), by);
  }
  if (q.kind == PR_STEAMSTACK) {
    fx.burst(q.p + vec3{0, .8f, 0}, {0, 7.5f, 0}, 28, 2.2f, {.92f, .94f, .96f}, .75f, .35f, Fx::VAPOUR, -.45f, 2.2f);
    if (v > 10.f) gDestruct.addMainJet(q.p, false);
  }
  if (q.kind == PR_WATER_TOWER) {
    gDestruct.spawnWaterTowerBurst(q.p, vc);
  }
  if (q.kind >= PR_ROOF_BOARD_0 && q.kind <= PR_ROOF_BOARD_5) {
    gDestruct.spawnBillboardBurst(q.p, vc);
    gDestruct.pinNear(q.p);
  }
  if (q.kind == PR_ROOF_HVAC) {
    fx.sparks(q.p + vec3{0, .8f, 0}, vc * .4f + vec3{0, 2.f, 0}, 18);
    fx.smoke(q.p + vec3{0, 1.f, 0}, {0, 2.5f, 0}, 2.2f, .75f, 2.6f);
    gDestruct.pinNear(q.p);
  }
}
// Feet, boards and bicycle wheels kick traffic cones over.
void kickCones(vec3 p, vec3 v, int by) {
  if (dot(v, v) < 1) return;
  int hit = -1;
  W.near(p.x, p.z, .3f, [&](int, const Solid &s) {
    if (!W.cone(s) || fabsf(s.y0 - p.y) > .5f) return false;
    vec3 d = vec3{s.cx, p.y, s.cz} - p;
    if (dot(d, d) > .16f || dot(d, v) < 0) return false;
    hit = s.prop;
    return true;
  });
  if (hit >= 0) topple(hit, W.props[hit].p + vec3{0, .35f, 0}, norm(v) * -1.f, std::min(6.f, len(v)), v, by);
}
// Street furniture gives way when it is hit hard enough, and costs speed by its weight.
bool Contacts::knock(Shell &s, int id, int from) {
  int pi = W.sol[id].prop;
  const Prop &q = W.props[pi];
  const PropDef &d = PROPS[q.kind];
  if (q.broken) return false;
  float v = 0, lim;
  int b = from;
  for (int i = from; i < (int)hit.size(); i++) {
    float x = -dot(s.vel(hit[i].p), hit[i].n);
    if (x > v) {
      v = x;
      b = i;
    }
  }
  const float m = s.c->s().mass;
  if (!gives(q.kind, v, m, &lim)) return false;
  Hit h = hit[b];
  vec3 vc = s.vel(h.p);
  s.push(h.p, h.n * (v * d.mass * m / (d.mass + m) * .9f + m * lim * .22f));
  float full = 0;
  if (v > 4 && s.c->s().cls == VC_CAR && d.mass > 12) dent(*s.c, h.na, s.local(h.p), s.turnIn(h.n), clampf(v * d.mass / m * .30f, .02f, .22f), full);
  s.work += v * v * .5f * d.mass / m;
  if (d.mass > 12 && v > s.bang) {
    s.bang = std::min(v, 3 + v * d.mass / 200);
    s.at = h.p;
    s.away = h.n;
  }
  topple(pi, h.p, h.n, v, vc, s.c->driver);
  return true;
}
static float surfaceGrip(int sf) {
  switch (sf) {
    case SF_GRASS:
      return .62f;
    case SF_DIRT:
      return .66f;
    case SF_WOOD:
      return .85f;
    case SF_METAL:
      return .82f;
    case SF_BRICK:
      return .95f;
    case SF_WATER:
      return .3f;
    case SF_SAND:
      return .48f;
    default:
      return 1;
  }
}
// Height of the ground under a wheel: the tyre is round, so it meets a kerb a little early and climbs it.
static Ground underWheel(vec3 p, vec3 dir, float r, float yMax) {
  Ground g = W.ground(p.x, p.z, yMax);
  for (float q : {.66f, -.66f}) {
    Ground a = W.ground(p.x + dir.x * r * q, p.z + dir.z * r * q, yMax);
    a.y -= r * .249f;
    if (a.y > g.y) g.y = a.y;
  }
  return g;
}
// Suspension, tyres, engine and steering of a car for one tick: changes its velocity and spin.
static void driveCar(Shell &b, float dt) {
  Vehicle &c = *b.c;
  const VehSpec &s = c.s();
  const Feel &f = feelOf(c.kind);
  const float m = s.mass, sp = dot(c.v, b.X), side = dot(c.v, b.Z), a = fabsf(sp), T = suspTravel(c.kind);
  const bool burnLimp = !c.wrecked && c.health <= 0 && c.fireT < 2.5f && c.driver == DR_PLAYER && c.wetT <= 1.5f;
  bool dead = c.wrecked || (c.health <= 0 && !burnLimp) || c.wetT > 1.5f;
  vec3 up{0, 1, 0};
  float thr = dead ? 0 : c.in.thr, brk = c.in.brk;
  if (thr < 0 && sp > 1.2f) {
    brk = std::max(brk, -thr);
    thr = 0;
  }
  if (thr > 0 && sp < -1.2f) {
    brk = std::max(brk, thr);
    thr = 0;
  }
  c.thr = damp(c.thr, fabsf(thr), 12, dt);
  c.v.y -= CAR_G * dt;
  c.shiftT = std::max(0.f, c.shiftT - dt);
  // Keep the normal steering assist on entry. Once the rear wheels unlock,
  // let the driver steer the exit until the tyres are tracking again.
  const bool hasTurbo = (c.modBits & MOD_TURBO) != 0;
  const bool hasTires = (c.modBits & MOD_TIRES) != 0;
  const bool hasSusp = (c.modBits & MOD_SUSP) != 0;
  // members of the golf club get a cart without the governor
  const float turboTop = hasTurbo ? 1.15f : c.kind == VK_GOLFCART && c.driver == DR_PLAYER && golf.member ? 1.25f : 1.0f;
  const float turboPull = hasTurbo ? 1.18f : 1.0f;
  const float tireGrip = hasTires ? 1.14f : 1.0f;
  const float suspLean = hasSusp ? f.lean * 0.65f : f.lean;
  float wb = s.axF - s.axR, V = sqrtf(sp * sp + side * side), beta = V > 3 && c.gear > 0 ? atan2f(side, sp) * sat((V - 3) / 5) : 0,
        lock = std::min(s.steer, atanf(wb * CAR_G * s.grip * tireGrip * 1.12f / std::max(a * a, 1.f)) + .055f), want = c.in.steer * lock;
  const float rearSlip = side - dot(c.w, b.Y) * s.axR;
  if (c.driver != DR_PLAYER || V < 3 || fabsf(rearSlip) < .5f) c.handSlide = false;
  const bool recovering = c.handSlide && !c.in.hand;
  if (sp > 3 && !recovering) want = clampf(want + clampf(beta * .62f, -.42f, .42f), -s.steer, s.steer);
  float quick = (fabsf(want) < fabsf(c.steer) || want * c.steer < 0 ? 11 : 6.5f) * f.turn * (hasTires ? 1.12f : 1.0f);
  c.steer = damp(c.steer, want, quick, dt);
  // engine and automatic gearbox
  float fwd = 0;
  {
    float n = 0;
    for (int w = 0; w < 4; w++) {
      if (!s.hasWheel(w)) continue;
      float k = (w < 2 ? s.drive : 1 - s.drive) * s.axleShare(w);
      fwd += c.wv[w] * s.wheelR * k;
      n += k;
    }
    fwd /= n;
  }
  bool rev = thr < 0 || (thr == 0 && sp < -.6f && c.gear == 0);
  if (rev)
    c.gear = 0;
  else if (c.gear < 1)
    c.gear = 1;
  float baseVg = rev ? 9.5f : gearTop(s, f, c.gear);
  float vg = rev ? 9.5f : baseVg * turboTop, x = fabsf(fwd) / vg;
  if (!rev && c.shiftT <= 0) {
    if (x > .95f && c.gear < f.gears && a > vg * .7f) {
      c.gear++;
      c.shiftT = hasTurbo ? .14f : .17f;
      if (hasTurbo && c.driver == DR_PLAYER && len(b.G - hero.p) < 40) {
        fx.burst(b.world({-s.half.x - .08f, s.cy - s.half.y + .16f, s.half.z * .55f}), c.v * .3f - b.X * 3.5f, 3, 1.4f, {1.f, .55f, .18f}, .18f, .05f, Fx::SPARK, 0, .18f);
        noiseAt(SX_SPRAY, b.G, .16f, 1.65f);
      }
    } else if (c.gear > 1 && a < gearTop(s, f, c.gear - 1) * turboTop * (thr > .8f ? .72f : .5f))
      c.gear--;
  }
  float fine = burnLimp ? .45f : lerp(.65f, 1.f, sat((c.health - .05f) / .35f));
  if (!burnLimp && c.health < .18f && fmodf(gTime * 1.7f + c.id, 1.f) < .22f) fine *= .55f;  // a hurt engine loses power, then stutters
  float push = 0;
  if (thr != 0 && c.shiftT <= 0 && x < 1.03f) {
    float q = std::max(x, .3f);
    push = s.power * f.pull * turboPull * 1000 * (.72f + .9f * q - .75f * q * q) / (.87f * baseVg) * thr * fine * (rev ? .55f : 1);
  }
  float idle = c.kind == VK_BUS || c.kind == VK_TRUCK ? 620 : 850,
        rpm = dead ? 0 : idle + (f.red - idle) * std::max(std::min(x, 1.08f), c.thr * .34f * (x < .35f));
  c.rpm = damp(c.rpm, rpm, c.shiftT > 0 ? 9 : 16, dt);
  c.engine = !dead && c.driver != DR_NONE ? true : dead ? false : c.engine;
  // wheels
  vec3 hub[4];
  float comp[4], N0[4], N[4];
  Ground g[4];
  int down = 0;
  bool bent = c.dent >= 0;
  for (int w = 0; w < 4; w++) {
    comp[w] = -1;
    c.contact[w] = false;
    if (!s.hasWheel(w) || c.broken >> (VP_WHEEL_FL + w) & 1 || b.Y.y < .3f) continue;
    // A single steering wheel carries the entire front axle load.
    N0[w] = m * CAR_G * (w < 2 ? -s.axR : s.axF) / wb * s.axleShare(w);
    vec3 locHub = wheelHub(c.kind, w, 0, bent && c.driver != DR_PLAYER ? c.d : nullptr);
    if (bent && c.driver == DR_PLAYER) {
      vec3 off = latticeAt(s, c.d, locHub);
      locHub.x += clampf(off.x * .35f, -.12f, .12f);
      locHub.z += clampf(off.z * .35f, -.12f, .12f);
    }
    hub[w] = b.world(locHub);
    g[w] = underWheel(hub[w], b.X, s.wheelR, hub[w].y + T * b.Y.y + .08f);
    if (!underground(hub[w]) && !openCut(hub[w].x, hub[w].z) && g[w].y < terrainY(hub[w].x, hub[w].z) - .5f) continue;
    comp[w] = (g[w].y + s.wheelR - hub[w].y) / std::max(.35f, b.Y.y);
  }
  const float tc = c.in.hand ? 1.6f : f.spin;
  float wet = 1 - .26f * gEnv.wet, slide = 0, slam = 6;
  vec3 slamP;
  vec3 X = b.X, Z = b.Z;
  const int first = lround(gTime * 120.) & 1;
  for (int i = 0; i < 4; i++) {  // left and right take turns to go first, or the car would pull to one side
    const int w = i ^ first;
    if (!s.hasWheel(w)) continue;
    if (comp[w] <= 0) {
      c.susp[w] = damp(c.susp[w], 0, 12, dt);
      c.slip[w] = 0;
      c.marking &= ~(1 << w);
      c.wv[w] = damp(c.wv[w], w < 2 && s.drive < .4f ? c.wv[w] : c.thr > .1f ? vg * 1.05f * sgn(thr) / s.wheelR : 0, brk > .1f ? 9 : 1.6f, dt);
      c.spin[w] += c.wv[w] * dt;
      continue;
    }
    c.contact[w] = true;
    down++;
    float k = N0[w] / (SUSP_REST * T) * (hasSusp ? 1.18f : 1.0f), z = comp[w];
    vec3 gp{hub[w].x, g[w].y, hub[w].z}, n = g[w].n, vc = b.vel(gp);
    float vd = -dot(vc, n) / std::max(.4f, dot(b.Y, n)), cd = 2 * sqrtf(k * N0[w] / CAR_G) * (vd > 0 ? (hasSusp ? .38f : .30f) : (hasSusp ? .54f : .46f));
    float load = k * z + cd * vd;
    if (s.hasWheel(w ^ 1)) load += k * (hasSusp ? .26f : .16f) * (z - std::max(0.f, comp[w ^ 1]));
    if (z > T * .9f) load += k * 7 * (z - T * .9f);
    N[w] = clampf(load, 0, N0[w] * 6);
    if (z > T * .85f && c.susp[w] < .8f && vd > slam) slam = vd, slamP = hub[w] - b.O;
    c.susp[w] = clampf(z / T, 0, 1.45f);  // past its stop the wheel goes up into the arch, not into the road
    bool front = w < 2;
    const bool me = c.driver == DR_PLAYER;
    const float effToe = me ? (front ? clampf(c.toe[w] * .22f, -.055f, .055f) : clampf(c.toe[w] * .10f, -.025f, .025f)) : clampf(c.toe[w] * .55f, -.16f, .16f);
    float st = (front ? c.steer : 0) + effToe, cs = cosf(st), sn = sinf(st);
    vec3 u = norm(projPlane(X * cs + Z * sn, n)), r = cross(u, n);
    float vx = dot(vc, u), vy = dot(vc, r), hold = N0[w] / CAR_G / dt, over = N[w] / N0[w],
          mu = s.grip * tireGrip * (front ? f.front : f.rear) * surfaceGrip(g[w].surf) * wet * (1.04f - .06f * std::min(over, 3.f)) *
               (1 - (me ? .55f : .90f) * fabsf(effToe)),
          F = mu * N[w];
    float drive = push * (front ? s.drive : 1 - s.drive) * s.axleShare(w);
    float stop = brk * s.brake * N[w] + (c.thr < .05f ? .045f : .012f) * N[w], fx_, fy;
    bool lock4 = c.in.hand && !front;
    float sl;
    if (lock4) {
      float v = sqrtf(vx * vx + vy * vy) + 1e-4f, q = std::min(F * (a > 4 ? .66f : 1.f), v * hold * .5f) / v;
      fx_ = -vx * q;
      fy = -vy * q * .82f;
      c.wv[w] = damp(c.wv[w], 0, 26, dt);
      sl = v;
    } else {
      float at = vy / (fabsf(vx) + .9f), curve = sinf(1.45f * atanf(13.5f * at));
      fy = -curve * F;
      float slow = fabsf(vy) * hold * .42f;
      fy = clampf(fy, -slow, slow);
      float brakeF = std::min(std::min(stop, F * .95f), fabsf(vx) * hold * .8f);
      float go = drive;
      if (tc < 1) {
        float q = fabsf(fy) / (F + 1), mx = F * tc * sqrtf(std::max(.12f, 1 - .72f * q * q));
        go = clampf(go, -mx, mx);
      }
      bool spinning = fabsf(go) > F * .97f;
      fx_ = clampf(go, -F * .96f, F * .96f) - sgn(vx) * brakeF;
      if (spinning) fx_ = clampf(fx_, -F * .88f, F * .88f);
      float used = std::min(1.f, fabsf(fx_) / (F + 1)), room = F * sqrtf(1 - .80f * used * used) * (spinning ? .72f : 1);
      fy = clampf(fy, -room, room);
      float roll = vx / s.wheelR, extra = spinning ? std::min(fabsf(go) / (F + 1) - .96f, tc - .9f) * 26 : 0;
      if (brakeF > F * .93f && a > 6) roll *= .8f;
      c.wv[w] = damp(c.wv[w], roll + sgn(go) * std::max(0.f, extra), spinning ? 7 : 30, dt);
      sl = sqrtf(vy * vy + (c.wv[w] * s.wheelR - vx) * (c.wv[w] * s.wheelR - vx));
    }
    c.spin[w] += c.wv[w] * dt;
    vec3 J = (u * fx_ + r * fy) * dt;
    b.push(gp + b.Y * (s.cgY * .9f * (1 - suspLean)), J);
    b.push(gp, n * (N[w] * dt));
    if (g[w].surf == SF_SAND) b.push(gp, u * (-clampf(vx * .6f, -1, 1) * N[w] * .17f * dt));  // the tyre ploughs
    float mk = sat((sl - 2.4f) / 6) * sat(over * 1.2f);
    c.slip[w] = mk;
    slide = std::max(slide, mk);
    int sf = g[w].surf;
    bool soft = softGround(sf);
    if (mk > .12f || (soft && a > 3)) {
      vec3 q = gp + n * .012f;
      if (c.marking >> w & 1) {
        float L = len(q - c.mark[w]);
        if (L > .24f) {
          if (L < 2.5f) fx.skid(c.mark[w], q, s.wheelW * .92f, soft ? .35f + mk * .4f : mk, sf);
          c.mark[w] = q;
        }
      } else {
        c.marking |= 1 << w;
        c.mark[w] = q;
      }
      if (debris.r.chance((soft ? .06f * sat(a / 12) + mk * .2f : mk * mk * .34f)) && len(gp - hero.p) < 90)
        fx.tyre(gp, c.v * .25f + u * (vx - c.wv[w] * s.wheelR) * .12f, soft ? sat(a / 14) : mk, sf);
    } else
      c.marking &= ~(1 << w);
  }
  const float slamCut = hasSusp ? 8.6f : 6.3f;
  if (slam > slamCut && c.hitT > .15f) {  // down hard from a height: the springs go solid, the floor buckles, things shake loose
    float full = 0;
    const vec3 l = b.turnIn(slamP);
    dent(c, -1, l + vec3{0, .1f, 0}, {0, 1, 0}, clampf((slam - 6) * .022f, 0, .20f), full);
    c.health = std::max(0.f, c.health - (slam - 6) * (slam - 6) * .0022f * (c.driver == DR_PLAYER ? .5f : 1.f));
    fx.sparks(b.O + slamP, c.v * .5f, 10);
    fx.dust(b.O + slamP, c.v * .2f, .3f);
    noiseAt(SX_CRASH, b.G, clampf(slam * .035f, .2f, .55f), .8f);
    if (slam > 7.5f)
      for (int p : {VP_BUMP_F, VP_BUMP_R})
        if (!(c.broken >> p & 1) && debris.r.chance((slam - 7) * .14f)) c.loose |= 1u << p;
    c.hitT = 0;
    c.hitV = slam * .6f;
  }
  auto yaw = [&](float r) { c.w -= b.Y * r; };
  float turn = -dot(c.w, b.Y);
  if (down >= 2) {
    if (c.in.hand && V > 4) {
      const float ds = c.in.steer * (sp < -1.f ? -1.f : 1.f);
      c.handSlide = c.driver == DR_PLAYER && (c.contact[2] || c.contact[3]);
      if (turn * ds < 1.7f) yaw(ds * 4.2f * f.hand * sat(V / 9) * dt);
    } else if (recovering) {
      // Damp spin toward the driver's requested turn rate. Fade steering
      // through broadside so the assist changes sign smoothly in reverse.
      const float steer = c.in.steer * clampf(sp / 4.f, -1.f, 1.f);
      const float rate = steer * CAR_G * s.grip * wet / std::max(V, 8.f);
      yaw((rate - turn) * std::min(1.f, 9.f * dt));
    } else if (V > 4) {
      const bool past = fabsf(beta) > 1.62f;
      const float al = past ? beta - sgn(beta) * PI : beta;  // past broadside he swings on round, tail first, instead of back
      yaw(clampf(al, -.8f, .8f) * 4.2f * sat(V / 12) * dt);
      if (!past && turn * beta < 0) yaw(-turn * std::min(1.f, sat((fabsf(beta) - .38f) * 3) * 11 * dt));
    }
    float mx = CAR_G * s.grip * 1.3f / std::max(a, 5.f) + (c.in.hand ? 1.3f : .15f);
    if (fabsf(turn) > mx) yaw(-sgn(turn) * std::min(fabsf(turn) - mx, 1.f) * 7 * dt);
    if (fabsf(c.in.steer) < .05f) yaw(-turn * std::min(1.f, .9f + a * .03f) * dt);
  } else if (!down) {
    c.w += cross(b.Y, up) * (2.2f * std::max(0.f, b.Y.y) * dt);
    c.w *= 1 - .9f * dt;
    yaw(c.in.steer * 1.3f * dt);
    c.w += b.Z * (c.in.lean * -1.6f * dt);
  }
  // on its side or roof: whoever wants to drive on rocks it back over, sooner when he asks for it; everybody else gets out
  if (b.Y.y < .4f && len(c.v) < 3 && c.driver >= 0 && c.driver != DR_CIVIL && !dead) {
    c.flipT += dt;
    if (c.flipT > (c.in.thr != 0 || c.in.steer != 0 ? .5f : 1.4f)) {
      float d = fabsf(b.Z.y) < .35f && fabsf(c.in.steer) > .1f ? c.in.steer : b.Z.y >= 0 ? 1.f : -1.f;
      c.w += b.X * ((2.4f * d - dot(c.w, b.X)) * 9 * dt);
      c.v.y += CAR_G * .35f * dt;
    }
  } else
    c.flipT = std::max(0.f, c.flipT - dt * 2);
  const float effVmax = s.vmax * turboTop;
  float cdA = s.power * turboPull * 1000 * .84f / (effVmax * effVmax * effVmax * m);
  c.v -= c.v * (std::min(len(c.v) * cdA, .5f) * dt);
  if (down) c.v -= b.Y * (a * a * (c.kind == VK_SPORT ? .0016f : .0007f) * CAR_G * .5f * dt);
  c.w *= 1 - .25f * dt;
  float wy = waterY(b.G);
  if (b.G.y < wy + .3f) {  // in the water: it floats for a moment, then goes down by the nose
    const vec3 top{b.G.x, wy, b.G.z};
    if (c.wetT == 0) {
      fx.splash(top, clampf(len(c.v) * .10f + fabsf(c.v.y) * .16f, .6f, 3), flat(c.v));
      gEvents.push(EV_SPLASH, top, -c.v.y, c.id, c.driver);
      noiseAt(SX_SPLASH, b.G, 1, .8f);
    }
    c.wetT += dt;
    float deep = sat((wy + .35f - b.G.y) / (s.half.y * 1.6f)), full = sat((c.wetT - 2.5f) / 6);
    c.v.y += (CAR_G * deep * lerp(1.75f, .74f, full) - c.v.y * (2.6f * deep)) * dt;
    c.v *= 1 - (.9f * deep) * dt;
    c.w *= 1 - 1.8f * deep * dt;
    c.w += cross(b.Y, up) * (1.8f * deep * (1 - .6f * full) * dt) - b.Z * (.42f * full * dt);
    if (b.G.y > wy - .8f) {
      if (len(flat(c.v)) > 1.5f && debris.r.chance(.3f))
        fx.wake(top, flat(c.v), s.half.z);
      else if (debris.r.chance(.05f))
        fx.foam(top + b.X * debris.r.r(-2, 2) + b.Z, .4f, .3f);
    } else if (c.wetT < 22 && debris.r.chance(.07f))
      fx.foam(top + vec3{debris.r.r(-1, 1), 0, debris.r.r(-1, 1)}, debris.r.r(.12f, .4f), .5f);
  }
  if (c.sndT[0] <= 0 && slide > .30f) {
    noiseAt(SX_SKID, b.G, .20f + .35f * slide, debris.r.r(.92f, 1.08f) * (m > 4000 ? .75f : 1));
    c.sndT[0] = .24f;
  }
  if (a > 1 || c.thr > .1f) c.exh += dt * (c.thr > .5f ? 14 : 7);
  if (c.engine && !dead && c.exh > 1 && len(b.G - hero.p) < 45 && a < 12) {
    c.exh = 0;
    fx.exhaust(b.world({-s.half.x - .05f, s.cy - s.half.y + .16f, s.half.z * .55f}), c.v * .4f - b.X * .9f, .3f + .5f * c.thr);
  }
  c.lights = (c.lights & ~(VL_BRAKE | VL_HEAD | VL_REVERSE | VL_HORN | VL_FIRE)) | (brk > .1f || c.in.hand ? VL_BRAKE : 0) |
             (gEnv.lamps() && !dead && c.driver != DR_NONE ? VL_HEAD : 0) | (rev && sp < 0 ? VL_REVERSE : 0) | (c.in.horn || c.stuck > 0 ? VL_HORN : 0);
}
// Looks at how far the metal has moved and lets go of whatever could not have stayed on.
void shed(Vehicle &c, float bang, vec3 out) {
  if (c.s().cls != VC_CAR) return;
  auto D = [&](int i, int j, int k) -> const vec3 & { return c.d[(i * LY + j) * LZ + k]; };
  auto test = [&](int part, float amt, float loose, float off) {
    if (c.broken >> part & 1) return;
    if (amt > off)
      tearOff(c, part, out);
    else if (amt > loose && hasPart(c.kind, part))
      c.loose |= 1u << part;
  };
  float f = 0, b = 0, hood = 0, boot = 0;
  for (int k = 0; k < LZ; k++) {
    for (int j = 0; j < 2; j++) {
      f = std::max(f, -D(LX - 1, j, k).x);
      b = std::max(b, D(0, j, k).x);
    }
    hood = std::max(hood, std::max(-D(LX - 1, 2, k).x * .8f, D(LX - 2, 2, k).y * 2));
    boot = std::max(boot, std::max(D(0, 2, k).x * .8f, D(1, 2, k).y * 2));
  }
  test(VP_BUMP_F, f, .10f, bang > 9 ? .33f : 9);
  test(VP_BUMP_R, b, .10f, bang > 9 ? .33f : 9);
  test(VP_HOOD, hood, .20f, bang > 17 ? .52f : 9);
  test(VP_TRUNK, boot, .20f, bang > 15 ? .50f : 9);
  test(VP_LAMP_L, len(D(LX - 1, 1, 0)), 9, .07f);
  test(VP_LAMP_R, len(D(LX - 1, 1, LZ - 1)), 9, .07f);
  for (int part : {VP_DOOR_FL, VP_DOOR_FR, VP_DOOR_RL, VP_DOOR_RR}) {
    bool rt = part & 1 ? part == VP_DOOR_FR || part == VP_DOOR_RR : false;
    rt = part == VP_DOOR_FR || part == VP_DOOR_RR;
    int i = doorNode(c.s(), c.s().door.x + (part >= VP_DOOR_RL ? -1.05f : .1f));
    float z = D(i, 1, rt ? LZ - 1 : 0).z * (rt ? -1 : 1);
    test(part, z, .13f, bang > 11 ? .30f : 9);
  }
  auto shake = [&](int i, int j, int k) {
    int n = (i * LY + j) * LZ + k;
    return len(c.d[n]) + len(c.dv[n]) * .012f;
  };
  float gf = 0, gr = 0, gl = 0, gt = 0;
  for (int k = 0; k < LZ; k++) {
    gf = std::max(gf, shake(4, 2, k));
    gr = std::max(gr, shake(1, 2, k));
  }
  for (int i = 2; i < 5; i++) {
    gl = std::max(gl, shake(i, 2, 0));
    gt = std::max(gt, shake(i, 2, LZ - 1));
  }
  test(VP_GLASS_F, gf, 9, .115f);
  test(VP_GLASS_R, gr, 9, .17f);
  test(VP_GLASS_L, gl, 9, .11f);
  test(VP_GLASS_RT, gt, 9, .11f);
  const bool me = c.driver == DR_PLAYER;
  if (bang > (me ? 26.f : 16.f) && (!me || c.health < .35f || bang > 34.f)) {
    const float modBonus = (me && (c.modBits & (MOD_RAM | MOD_SUSP))) ? .04f : 0.f;
    for (int w = 0; w < 4; w++) {
      if (!c.s().hasWheel(w) || (c.broken >> (VP_WHEEL_FL + w) & 1)) continue;
      vec3 h = wheelHub(c.kind, w, SUSP_REST, nullptr);
      const float lim = (me ? .27f : .34f) + (me ? .05f : .14f) * nodeNoise(c.gen, w, 7) + modBonus;
      if (len(latticeAt(c.s(), c.d, h)) > lim) {
        tearOff(c, VP_WHEEL_FL + w, out + c.right() * (w & 1 ? 2.f : -2.f));
        if (me) break;
      }
    }
  }
}
// What a hard hit leaves behind: flakes of paint and trim, crumbs on the road, a radiator that bursts and a horn that will not stop.
static void scatter(Vehicle &c, vec3 at, vec3 v, float bang) {
  const float k = sat(bang / 20);
  fx.burst(at, v + vec3{0, 1.4f, 0}, 5 + (int)(26 * k), 2.2f + 3.5f * k, c.col * .8f, 1, .013f, Fx::DROP, 9.8f, 1.3f);
  fx.burst(at, v + vec3{0, 1.2f, 0}, 5 + (int)(24 * k), 2 + 3 * k, {.05f, .05f, .055f}, 1, .017f, Fx::DROP, 9.8f, 1.3f);
  if (bang > 9)
    fx.burst(at, v + vec3{0, 2.2f + 2 * k, 0}, 2 + (int)(9 * k), 2 + 3 * k, k > .7f ? c.col * .6f : vec3{.06f, .06f, .065f}, 1, .034f, Fx::DROP, 9.8f, 1.5f);
  if (const float g = W.ground(at.x, at.z, at.y + .3f).y; at.y - g < 1.6f && (!inRiver(at.x, at.z) || underground(at)))
    fx.litter({at.x + c.v.x * .06f, g, at.z + c.v.z * .06f}, .6f + 1.1f * k, .30f + .60f * k, c.col);
}
// A moment after a hard hit it shows what else has gone: the radiator, the horn.
void aftermath(Vehicle &c) {
  Rng &r = debris.r;
  const float bang = c.hitV;
  const vec3 at = c.at({c.s().half.x * .8f, c.s().cy, 0});
  float in = 0;
  for (int q = 0; q < LZ; q++) in = std::max(in, -c.d[((LX - 1) * LY + 1) * LZ + q].x);
  if (in > .22f && c.boil == 0 && c.kind != VK_BUS && c.kind != VK_SPORT) c.boil = r.r(16, 30), noiseAt(SX_SPRAY, at, .5f, .7f);
  if (in > .28f && bang > 11 && c.stuck == 0 && r.chance(c.driver == DR_PLAYER ? .22f : .4f)) c.stuck = r.r(4, 12);
}
// After the contacts of a tick: health, parts, sound, sparks and the news.
static void suffer(Shell &s, int by) {
  Vehicle &c = *s.c;
  float hard = c.kind == VK_BUS || c.kind == VK_TRUCK ? .55f : 1;
  if (c.driver == DR_PLAYER) hard *= .48f;
  if ((c.modBits & MOD_RAM) && s.local(s.at).x > c.s().half.x * .20f) hard *= .55f;
  if (s.work > .02f && !c.wrecked) {
    float dmg = s.work / 760 * hard;
    if (c.driver == DR_PLAYER) dmg = std::min(dmg, .34f);
    c.health = std::max(0.f, c.health - dmg);
    c.blame = by;
  }
  if (s.bang > 1.6f) {
    if (s.bang > 2.4f && c.hitT > .3f) {
      gEvents.push(EV_CRASH, s.at, s.bang, c.id, by);
      bool big = s.bang > 5;
      if (c.sndT[1] <= 0) {
        noiseAt(big ? SX_CRASH : SX_THUD, s.at, big ? .35f + .85f * sat(s.bang / 24) : .15f + s.bang * .09f,
                debris.r.r(.9f, 1.1f) * (c.s().mass > 4000 ? .78f : 1));
        c.sndT[1] = .16f;
      }
      const vec3 v = s.v0 + s.away * (s.bang * .8f);
      const bool flank = fabsf(dot(s.away, s.Z)) > .7f;  // two bodies hide what happens between them, so it comes out at both ends of the touching part
      for (int e = 0; e < 2; e++) {
        vec3 l = s.local(s.at), q = flank ? s.X : s.Z;
        float &w = flank ? l.x : l.z;
        w = e ? (flank ? s.l1.x : s.l1.z) + .10f : (flank ? s.l0.x : s.l0.z) - .10f;
        l.y = lerp(s.l0.y, s.l1.y, .6f);
        q = q * ((e ? 1.f : -1.f) * (1 + s.bang * .13f));
        const vec3 at = s.world(l) + s.away * .1f;
        if (s.bang > 4) {
          fx.sparks(at, v * .6f + q * 1.6f + s.away * (s.bang * .2f), (int)(3 + s.bang));
          fx.dust(at, v * .25f + q * .5f + s.away * .5f, sat(s.bang / 18));
        }
        if (s.bang > 5.5f && c.s().cls == VC_CAR) scatter(c, at, v * .5f + q, s.bang * .8f);
      }
      if (c.kind == VK_BUS && s.bang > 13 && flank) tearOff(c, dot(s.away, s.Z) > 0 ? VP_GLASS_L : VP_GLASS_RT, s.away * -1.f);
      if (s.foe < 0 && s.bang > 7.5f) gDestruct.onVehicleWallHit(s.at, s.away, s.bang, c.s().mass * ((c.modBits & MOD_RAM) ? 1.45f : 1.f), by);
    }
    if (s.bang > 2.4f || c.hitT > .3f) c.hitV = c.hitT > .3f ? s.bang : std::max(c.hitV, s.bang);
    c.hitT = 0;
    c.idle = 0;
  }
  if (s.slide > 2.6f && c.sndT[2] <= 0) {
    float k = sat(s.slide / 18);
    fx.sparks(s.slideP, s.slideV * .75f, 3 + (int)(k * 14));
    if (debris.r.chance(.35f)) noiseAt(SX_SCRAPE_CAR, s.slideP, .22f + .5f * k, debris.r.r(.9f, 1.1f));
    c.sndT[2] = .035f;
  }
  if (c.soft && (s.work > .05f || c.crushT < .3f))
    shed(c, std::max(s.bang, c.hitT < .2f ? c.hitV : 0), norm(c.p + vec3{0, .8f, 0} - s.at) * -2.f + vec3{0, 1.5f, 0});
}
// Smoke, fire and loose parts, at any time and in any mode.
void upkeep(Vehicle &c, float dt) {
  c.hitT += dt;
  for (float &t : c.sndT) t = std::max(0.f, t - dt);
  Rng &r = debris.r;
  if (gDents.puts - c.dentAt > DentPool::N * 2 / 5 && c.dent >= 0) {
    c.dent = gDents.put(c.d);
    c.dentAt = gDents.puts;
  }
  float sp = len(c.v);
  if (c.loose && sp > 9 && c.mode == VM_SIM)
    for (int p : {VP_HOOD, VP_BUMP_F, VP_BUMP_R, VP_TRUNK, VP_DOOR_FL, VP_DOOR_FR, VP_DOOR_RL, VP_DOOR_RR})
      if (c.loose >> p & 1) {
        if (p == VP_BUMP_F || p == VP_BUMP_R) {
          if (r.chance(.12f) && c.contact[0]) {
            vec3 m, h;
            partBox(c.kind, p, m, h);
            fx.sparks(c.at({m.x, .03f, r.r(-.6f, .6f)}), c.v * .8f, 2);
          }
        }
        if (r.chance((p == VP_HOOD ? sat((sp - 20) / 25) * 1.2f : .10f * sat(sp / 30)) * dt)) tearOff(c, p, p == VP_HOOD ? vec3{0, 6, 0} : vec3{0, 1, 0});
      }
  if (c.hitT >= .35f && c.hitT - dt < .35f && c.hitV > 6.5f && !c.wrecked && c.s().cls == VC_CAR) aftermath(c);
  if (c.stuck > 0) {
    c.stuck -= dt;
    if (c.wrecked) c.stuck = 0;
    c.lights = (c.lights & ~VL_HORN) | (c.stuck > 0 ? VL_HORN : 0);
  }
  if (c.health > .4f && !c.wrecked && c.fireT <= 0 && c.boil <= 0) return;
  bool nearby = len(c.p - hero.p) < (c.s().cls == VC_AIRCRAFT ? 420.f : 170.f);
  const VehSpec &s = c.s();
  bool rear = c.kind == VK_BUS;
  vec3 e = {s.half.x * (rear ? -.85f : .68f), s.cy + s.half.y * (rear ? .2f : s.cls == VC_CAR ? .2f : 0), 0};
  if (c.dent >= 0) e += latticeAt(s, c.d, e) * .7f;
  float wide = s.half.z * .5f;
  vec3 p = c.at(e), v = c.v * .35f;
  auto puff = [&](float rate, float size, float dark, float rise, float life) {
    if (nearby && r.chance(rate * dt))
      fx.smoke(p + c.right() * r.r(-wide, wide), v + vec3{r.r(-.3f, .5f), rise * r.r(.8f, 1.2f), r.r(-.3f, .3f)}, size * r.r(.8f, 1.25f), dark,
               life * r.r(.8f, 1.2f));
  };
  auto burnUp = [&](float rate, float size) {
    float up = clampf(size, .45f, 1);
    if (nearby && r.chance(rate * dt)) {
      vec3 q = p + c.right() * r.r(-wide, wide) * 1.3f + c.fwd() * r.r(-.5f, .5f);
      fx.fire(q, v + vec3{r.r(-.2f, .3f), r.r(1.3f, 2.5f) * up, r.r(-.2f, .2f)}, size * r.r(.8f, 1.3f), r.r(.42f, .8f) * up);
    }
  };
  if (c.boil > 0 && !c.wrecked) {
    c.boil = c.boil > dt ? c.boil - dt : -1;
    const float k = sat(c.boil / 9);
    const vec3 q = c.at({e.x + s.half.x * .16f, e.y + .06f, r.r(-wide, wide) * .7f});
    if (nearby && r.chance((4 + 14 * k) * dt))
      fx.smoke(q, v + vec3{r.r(-.3f, .4f), r.r(1.1f, 2.4f) * (.5f + .5f * k), r.r(-.3f, .3f)}, r.r(.45f, .95f), .05f, r.r(.9f, 1.7f));
    if (c.health > .4f && c.fireT <= 0) return;
  }  // a burst radiator
  c.lights &= ~VL_FIRE;
  if (c.wrecked) {
    c.fireT += dt;
    if (c.fireT < 16) {
      float k = 1 - c.fireT / 16;
      c.lights |= VL_FIRE;
      e.x = r.r(-.6f, .6f) * s.half.x;
      e.y = s.cy + s.half.y * .3f;
      p = c.at(e);
      burnUp(46 * k + 12, lerp(.5f, .9f, k));
      puff(12, 1.8f, .95f, 2.4f, 3.6f);
    } else if (c.fireT < 60)
      puff(4 * (1 - c.fireT / 60), 1.4f, .6f, 1.2f, 3);
    return;
  }
  if (c.health <= 0) {
    c.fireT += dt;
    c.burn = sat(c.fireT / 7.6f);
    c.lights |= VL_FIRE;
    burnUp(lerp(45, 65, c.burn), lerp(.42f, .95f, c.burn));
    puff(lerp(8, 20, c.burn), 1.3f, .95f, 2.2f, 2.8f);
    if (c.fireT > 7.2f) cars.explode(c.id, c.blame);
    return;
  }
  if (c.engine) {
    float k = 1 - c.health / .4f;
    puff(lerp(3, 17, k), lerp(.5f, 1.1f, k), lerp(.12f, .9f, sat(k * 1.3f - .2f)), 1.3f, 1.8f);
  }
}
void Garage::breakPane(int i, int part, vec3 kick) {
  if (i >= 0 && v[i].on) tearOff(v[i], part, kick);
}
void Garage::hurt(int i, vec3 p, vec3 dir, float amount, int by) {  // a bullet, a bat or a blast at p, going along dir
  if (i < 0 || !v[i].on || v[i].wrecked) return;
  Vehicle &c = v[i];
  float full = 0;
  c.health = std::max(0.f, c.health - amount);
  if (c.s().cls == VC_CAR) {
    vec3 l = c.local(p), m = qrot(qconj(c.q), dir);
    dent(c, -1, l, m, clampf(amount * .5f, .01f, .2f), full);
    if (l.y > c.s().cy) {
      int g = fabsf(l.z) > c.s().half.z * .7f ? (l.z > 0 ? VP_GLASS_RT : VP_GLASS_L) : l.x > c.s().seat.x ? VP_GLASS_F : VP_GLASS_R;
      if (r.chance(.6f)) tearOff(c, g, dir * 2.f);
    }
  }
  fx.sparks(p, dir * -3.f, 5);
  if (c.mode == VM_RAIL) c.mode = VM_SIM;
  c.blame = by;
}
void Garage::explode(int i, int by) {
  Vehicle &c = v[i];
  if (c.wrecked) return;
  c.wrecked = true;
  c.dead = 0;  // nothing is left of them to see
  for (int k = 0; k < 2; k++) c.deadPose[k] = c.deadFlags[k] = 0, c.deadT[k] = 0;
  c.deadThr = c.deadSteer = c.deadDriveT = 0;
  c.health = 0;
  c.burn = 1;
  c.fireT = 0;
  c.engine = false;
  c.siren = false;
  c.idle = 0;
  vec3 at = c.at({0, c.s().cy, 0});
  const bool fuelTanker = c.kind == VK_FUELTRUCK;
  const bool aircraft = c.s().cls == VC_AIRCRAFT;
  const float power = fuelTanker ? 2.2f : aircraft ? 1.6f : c.s().mass > 4000 ? 1.35f : 1.f;
  gEvents.push(EV_WRECKED, at, 0, i, by);
  gEvents.push(EV_EXPLODE, at, power, i, by);
  fx.explode(at, power);
  noiseAt(SX_BOOM, at, clampf(1.0f + power * .25f, 1.0f, 1.55f), clampf(1.08f - power * .10f, .75f, 1.05f));
  if (fuelTanker) {
    // Staggered secondary ruptures along the 7.5 m aluminum Jet-A / AvGas tank.
    blasts.queue(c.at({-2.4f, 1.8f, 0}), 1.6f, .16f, by, i);
    blasts.queue(c.at({0.f, 2.1f, 0}), 1.8f, .32f, by, i);
    blasts.queue(c.at({-1.2f, 1.9f, 0}), 1.4f, .50f, by, i);
  } else if (aircraft) {
    blasts.queue(c.at({0, 1.f, 0}), 1.1f, .24f, by, i);
  }
  Rng &q = debris.r;
  if (c.s().cls == VC_CAR) {
    for (int p = 0; p < VP_N; p++)
      if ((p < VP_WHEEL_FL || p > VP_WHEEL_RR) && (p >= VP_GLASS_F || q.chance(.75f))) {
        vec3 m, h;
        partBox(c.kind, p, m, h);
        tearOff(c, p, c.dir(norm(m - vec3{0, .5f, 0}) * q.r(4, 9)) + vec3{0, q.r(3, 8), 0});
      }
    for (int w = 0; w < 4; w++)
      if (q.chance(.3f)) tearOff(c, VP_WHEEL_FL + w, c.right() * ((w & 1 ? 1 : -1) * q.r(4, 9)) + vec3{0, q.r(3, 7), 0});
    const Hull &hull = hullFor(c.kind);
    for (int n = 0; n < LN; n++) {
      vec3 o = norm(hull.rest[n] - vec3{0, c.s().cy * .6f, 0});
      c.dv[n] += (o * q.r(3, 11) + q.dir() * 4.f);
      c.d[n] = clampNode(hull, n, c.d[n] + (o * .10f + q.dir() * .09f));
    }
    c.soft = true;
    c.crushT = 0;
  }
  blast(at, i, by, power);
}
void Garage::blast(vec3 at, int i, int by, float power, bool destruct) {
  Rng &q = debris.r;
  const float pwr = clampf(power, .75f, 2.4f);
  const float R = 11.f * pwr;
  for (auto &o : v)
    if (o.on) {
      vec3 d = o.at({0, o.s().cy, 0}) - at;
      float l = len(d);
      if (o.id != i && l > R) continue;
      if (o.mode != VM_SIM) {
        o.mode = VM_SIM;
        o.lane = -1;
      }
      o.idle = 0;
      if (o.id == i) {
        o.v += vec3{q.r(-1, 1), 6.5f * std::min(1.4f, pwr), q.r(-1, 1)};
        o.w += q.dir() * 2.2f;
        continue;
      }
      float prox = 1.f - l / R;
      float imp = prox * std::min(1.f, 1700.f / o.s().mass);
      vec3 n = norm(d + vec3{0, l * .3f, 0});
      o.v += n * (11.f * imp * std::min(1.8f, pwr));
      o.w += cross(vec3{0, 1, 0}, n) * (2.5f * imp) + q.dir() * imp;
      float full = 0;
      if (o.s().cls == VC_CAR) {
        vec3 m = qrot(qconj(o.q), flat(d) * (1 / std::max(.1f, len(flat(d))))), lp = o.local(at);
        lp = {clampf(lp.x, -o.s().half.x, o.s().half.x), o.s().cy, clampf(lp.z, -o.s().half.z, o.s().half.z)};
        dent(o, -1, lp, m, clampf(.30f * prox * pwr, .02f, .42f), full);
        shed(o, 12.f * prox * pwr, n * 3.f);
      }
      if (!o.wrecked) {
        o.blame = by;
        float dmg = (i < 0 ? 1.55f : .85f) * prox * std::max(.8f, pwr);
        if (o.kind == VK_FUELTRUCK) dmg *= 1.45f;
        o.health = std::max(0.f, o.health - dmg);
        if (o.health <= 0) {
          float fuse = (prox > .6f && pwr >= 1.3f) ? q.r(6.88f, 7.12f) : q.r(4.8f, 6.6f);
          o.fireT = std::max(o.fireT, fuse);
        }
      }
    }
  blasts.blastProps(at, R * .85f, pwr, by);
  blasts.checkFuelFarms(at, R, by);
  if (destruct) gDestruct.onBlast(at, pwr, by);
}
void Garage::step(float dt) {
  std::vector<Shell> &sh = crash.sh;
  sh.resize(VEH_MAX);
  crash.act.clear();
  crash.con.hit.clear();
  bool on_[VEH_MAX] = {};
  debris.step(dt);  // on_: in motion this tick
  blasts.step(dt);
  for (Vehicle &c : v) {
    if (!c.on) continue;
    if (c.dead || c.deadDriveT > 0) Occupants::step(c, dt);
    if (c.dead & 1) {  // shot at the wheel: whatever a script or a driver asks of the car, there is nobody to do it
      c.driver = DR_NONE;
      c.in = VehCtl();
      c.in.steer = c.deadSteer;
      if (c.deadDriveT > 0 && c.deadThr > 0)
        c.in.thr = c.deadThr;
      else
        c.in.brk = .08f;
    } else if (c.driver == DR_NONE)
      c.wound[0] = 0;  // the next one starts unhurt
    upkeep(c, dt);
    if (c.s().cls == VC_AIRCRAFT) {
      if (c.mode == VM_SIM) fly(c, dt);
      continue;
    }
    if (c.s().cls == VC_BOAT) {
      boatStep(c, dt);
      continue;
    }
    if (c.mode != VM_SIM) {
      if (c.soft && c.s().cls == VC_CAR) bendStep(c, {0, 0, 0}, dt);
      continue;
    }
    bool asked = fabsf(c.in.thr) > .02f || (c.driver == DR_PLAYER && fabsf(c.in.steer) > .02f) || c.soft || c.in.jump;
    if (c.driver == DR_NONE && !(c.dead & 1)) {
      c.in = VehCtl();
      c.in.hand = true;
      asked = c.soft;
    }
    if (len(c.v) < .09f && len(c.w) < .09f && !asked && (c.idle > 0 || c.contact[0] || c.contact[2] || c.up().y < .5f || c.s().cls != VC_CAR))
      c.idle += dt;
    else
      c.idle = 0;
    if (c.idle > .8f && c.s().cls == VC_CAR) {
      c.v = c.w = {0, 0, 0};
      for (float &q : c.wv) q = 0;
      if (c.driver == DR_NONE) c.mode = VM_PARKED;
      c.rpm = damp(c.rpm, c.engine ? 850.f : 0.f, 8, dt);
      c.thr = 0;
      c.lights = (c.lights & ~(VL_BRAKE | VL_HORN | VL_HEAD)) | (c.in.brk > .1f ? VL_BRAKE : 0) | (c.in.horn || c.stuck > 0 ? VL_HORN : 0) |
                 (gEnv.lamps() && c.engine ? VL_HEAD : 0);
      continue;
    }
    if (c.s().cls == VC_CAR) {
      sh[c.id].pose(c);
      driveCar(sh[c.id], dt);
    } else
      bikeStep(c, dt);
    if (!c.on) continue;
    sh[c.id].set(c);
    crash.act.push_back(c.id);
    on_[c.id] = true;
  }
  // contacts. A sleeping or lane-bound vehicle that is touched hard enough joins in; touched gently it stands like a wall
  auto &hits = crash.con.hit;
  bool done[VEH_MAX] = {};
  for (size_t k = 0; k < crash.act.size(); k++) {
    int i = crash.act[k];
    Shell &a = sh[i];
    done[i] = true;
    for (Vehicle &o : v) {
      if (!o.on || done[o.id]) continue;
      float R = a.h->R + hullFor(o.kind).R;
      vec3 d = o.p - a.O;
      if (dot(d, d) > R * R) continue;
      Shell &b = sh[o.id];
      if (!on_[o.id]) {
        b.set(o);
        b.fix();
      }
      size_t from = hits.size();
      crash.con.pair(a, b);
      if (on_[o.id] || hits.size() == from) continue;
      float hard = 0;
      for (size_t q = from; q < hits.size(); q++) hard = std::max(hard, -dot(a.vel(hits[q].p) - o.v, hits[q].n));
      if (hard > .05f || (o.mode == VM_PARKED && len(a.c->v) > .4f)) {
        if (o.mode == VM_RAIL) {
          o.lane = -1;
          o.in = VehCtl();
          o.in.brk = 1;
        }
        if (o.mode == VM_PARKED && o.s().cls != VC_CAR && o.driver == DR_NONE) bikeWake(o);
        o.mode = VM_SIM;
        o.idle = 0;
        b.pose(o);
        crash.act.push_back(o.id);
        on_[o.id] = true;
      }
    }
    if (a.c->s().cls == VC_CAR) crash.con.world(a);
  }
  solve(dt);
  people(dt);
}
void Garage::solve(float dt) {
  resolve(crash.con.hit, dt);
  for (int i : crash.act) {
    Shell &s = crash.sh[i];
    Vehicle &c = *s.c;
    bool car = c.s().cls == VC_CAR;
    if (!(dot(c.v, c.v) < 2e4f) || !(dot(c.w, c.w) < 1e4f)) {
      c.v = c.w = {0, 0, 0};
      c.q = qaxis({0, 1, 0}, atan2f(-s.X.z, s.X.x));
      if (!(dot(c.v + s.move, s.move) < 1e4f)) s.move = {0, 0, 0};
    }
    if (float l = len(s.move); l > .14f && !s.deep) s.move *= .14f / l;  // eased apart over a few ticks: half a metre in one looked like a jump
    if (car) {
      float l = len(c.w);
      if (l > 9) {
        c.w *= 9 / l;
        l = 9;
      }
      if (l > 1e-5f) c.q = qnorm(qmul(qaxis(c.w / l, l * dt), c.q));
      c.p = s.G + c.v * dt + s.move - c.up() * c.s().cgY;
      if (!underground(c.p) && !openCut(c.p.x, c.p.z)) {
        float g = terrainY(c.p.x, c.p.z);
        if (c.p.y < g - 2.5f) {
          c.p.y = g + .3f;
          c.v = {0, 0, 0};
        }
      }
    } else {
      c.p += (c.v - s.v0) * dt + s.move;
      if (c.driver == DR_NONE) {
        float l = len(c.w);
        if (l > 14) {
          c.w *= 14 / l;
          l = 14;
        }
        if (l > 1e-4f) c.q = qnorm(qmul(qaxis(c.w / l, l * dt), c.q));
      }
    }
    if (car && c.soft) bendStep(c, s.turnIn(c.v - s.v0), dt);
    suffer(s, s.foe >= 0 ? v[s.foe].driver : c.driver);
    debris.kick(s);
  }
}
void Garage::write(Snap &s) const {
  for (int i = 0; i < VEH_MAX; i++) {
    const Vehicle &c = v[i];
    VehS &o = s.veh_[i];
    if (!c.on) {
      o.kind = -1;
      continue;
    }
    o.p = c.p;
    o.q = c.q;
    o.col = c.col;
    o.door = c.door;
    o.steer = c.steer;
    o.spinF = c.spin[0];
    o.spinR = c.spin[2];
    for (int k = 0; k < 4; k++) {
      o.susp[k] = c.susp[k];
      o.slide = k ? std::max(o.slide, c.slip[k]) : c.slip[k];
    }
    o.lean = c.lean;
    o.rpm = c.rpm;
    o.burn = c.burn;
    o.kind = (int16_t)c.kind;
    o.dent = (int16_t)c.dent;
    o.gen = c.gen;
    o.broken = c.broken;
    o.loose = c.loose;
    o.lights = c.lights | (c.siren ? VL_SIREN : 0);
    o.driver = (int8_t)c.driver;
    o.dead = c.dead;
    o.deadKind = c.deadKind;
    for (int k = 0; k < 2; k++) {
      o.deadPose[k] = c.deadPose[k];
      o.deadT[k] = (uint8_t)clampf(c.deadT[k] * 255.f, 0.f, 255.f);
    }
    if (c.driver == DR_PLAYER && hero.dead && c.s().cls == VC_CAR && player.deadCarPose) {
      o.dead |= 1;
      o.deadPose[0] = player.deadCarPose;
      o.deadT[0] = (uint8_t)clampf(hero.deadT * 255.f, 0.f, 255.f);
    }
    o.mate = c.mate;
    o.modBits = c.modBits;
    o.wheelStyle = c.wheelStyle;
    o.law = c.law;
    if (isBikeKind(c.kind)) bikeWrite(c, o);
    if (c.s().cls == VC_AIRCRAFT) o.ex[0] = c.airborne && c.p.y > 15;
  }
  debris.write(s);
  for (const Vehicle &c : v)
    if (c.on) {
      VehS &o = s.veh_[c.id];
      o.thr = c.in.thr != 0 ? c.in.thr : c.thr;
      o.gear = (int8_t)(c.mode == VM_SIM ? c.gear : -1);
      o.engine = c.engine;
    }
}
