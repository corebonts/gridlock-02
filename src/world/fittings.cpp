#include "game.h"
// Things that break one by one: the columns, stands, lamps and signs of a station (struct Fitting). How they look whole and as wrecks is made together with
// the tile (kit_metro.cpp, struct Wreckable); here is what it takes to break them, and the noise, dust and pieces when it happens.

namespace {
struct FitRow {
  float ram;          // m/s at which a car of 1.7 t takes it down
  int nx, ny, nz;     // into how many pieces it falls, x along its longer side
  bool wood, glass;
  long cash;
};
const FitRow &rowOf(int k) {
  static const FitRow v[] = {
      {11, 1, 3, 1, false, false, 42000},  // FIT_COLUMN
      {12, 1, 2, 1, false, false, 30000},  // FIT_POST
      {4, 3, 2, 2, true, false, 6500},   // FIT_STAND
      {3, 2, 1, 1, true, false, 900},    // FIT_BENCH
      {2, 2, 1, 1, false, true, 1200},    // FIT_SIGN
      {2, 1, 1, 1, false, true, 350},    // FIT_LAMP
      {4, 1, 1, 1, false, false, 1800},  // FIT_FENCE
      {5, 1, 1, 1, false, false, 7500},  // FIT_GATE
      {4, 1, 1, 1, false, true, 9000},   // FIT_MACHINE
      {7, 3, 2, 2, true, true, 28000},   // FIT_BOOTH
  };
  static_assert(sizeof v / sizeof *v == FIT_N, "one per kind");
  return v[k];
}
// Takes a mesh apart by the middle of each triangle. Good for what consists of many small parts.
std::vector<Mesh> chunks(const Mesh &m, vec3 lo, vec3 hi, int nx, int ny, int nz) {
  std::vector<Mesh> v((size_t)(nx * ny * nz));
  const vec3 d = hi - lo;
  auto cell = [](float x, float l, int n) { return std::min(n - 1, std::max(0, (int)(x / std::max(l, .01f) * n))); };
  for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
    const Vtx *q[3] = {&m.v[m.i[i]], &m.v[m.i[i + 1]], &m.v[m.i[i + 2]]};
    const vec3 c = (q[0]->p + q[1]->p + q[2]->p) / 3 - lo;
    Mesh &o = v[(size_t)((cell(c.x, d.x, nx) * ny + cell(c.y, d.y, ny)) * nz + cell(c.z, d.z, nz))];
    for (const Vtx *a : q) {
      o.i.push_back((uint32_t)o.v.size());
      o.v.push_back(*a);
    }
  }
  return v;
}
float away(const Fitting &f, vec3 p) {  // from p to its box
  const vec3 d = p - f.c;
  return len(vec3{std::max(0.f, fabsf(d.x) - f.h.x), std::max(0.f, fabsf(d.y) - f.h.y), std::max(0.f, fabsf(d.z) - f.h.z)});
}
float enters(const Fitting &f, vec3 o, vec3 d) {  // how far along a ray its box begins, or 1e9
  float t0 = 0, t1 = 1e9f;
  const float a[3] = {o.x - f.c.x, o.y - f.c.y, o.z - f.c.z}, b[3] = {d.x, d.y, d.z}, h[3] = {f.h.x, f.h.y, f.h.z};
  for (int i = 0; i < 3; i++) {
    if (fabsf(b[i]) < 1e-6f) {
      if (fabsf(a[i]) > h[i]) return 1e9f;
      continue;
    }
    const float u = (-h[i] - a[i]) / b[i], v = (h[i] - a[i]) / b[i];
    t0 = std::max(t0, std::min(u, v));
    t1 = std::min(t1, std::max(u, v));
  }
  return t0 <= t1 ? t0 : 1e9f;
}
template <class F>
void eachFit(vec3 p, float r, F &&fn) {
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && !t->fits.empty() && t->dist(p) < r)
      for (Fitting &f : t->fits)
        if (!f.down) fn(*t, f);
}
}  // namespace

void DestructionMgr::breakFit(Tile &t, Fitting &f, vec3 push, int by) {
  if (f.down) return;
  const FitRow &q = rowOf(f.kind);
  const bool column = f.kind == FIT_COLUMN || f.kind == FIT_POST, seen = len(f.c - lastCamPos) < 90;
  const vec3 tint = rgb(f.tint), lo = f.c - f.h, hi = f.c + f.h;
  W.breakFit(t, f, gTime);
  t.wrecks.push_back({f.c, gTime});
  own(t.id, by);
  if (by == DR_PLAYER) noteMayhem(q.cash);
  // the pieces
  int busy = 0;
  for (const auto &a : pieces) busy += a.live();
  if (f.kind != FIT_LAMP && seen) {
    std::vector<Mesh> v;
    if (column) {
      const float y0 = lo.y + .5f, y1 = hi.y - .35f;
      for (int i = 0; i < q.ny; i++) v.push_back(slabOf(f.whole.mesh, lerp(y0, y1, (float)i / q.ny), lerp(y0, y1, (i + .96f) / q.ny), true));
      if (f.kind == FIT_COLUMN)
        for (Mesh &m : v) {  // the concrete inside of the tiles
          vec3 a{1e6f, 1e6f, 1e6f}, b = -a;
          for (const Vtx &x : m.v) a = {std::min(a.x, x.p.x), std::min(a.y, x.p.y), std::min(a.z, x.p.z)}, b = {std::max(b.x, x.p.x), std::max(b.y, x.p.y), std::max(b.z, x.p.z)};
          MB c(&m);
          c.st = S(0x7e776c, M_ROCK, .95f);
          c.box((a + b) * .5f, vec3{(b.x - a.x) * .34f, (b.y - a.y) * .5f + .05f, (b.z - a.z) * .34f});
        }
    } else {
      const bool alongX = f.h.x >= f.h.z;
      v = chunks(f.whole.mesh, lo, hi, alongX ? q.nx : q.nz, q.ny, alongX ? q.nz : q.nx);
    }
    FractureCut c;
    c.structure = -1;
    for (Mesh &m : v) {
      if (m.i.empty() || busy >= bodyLimit()) continue;
      c.id = ++serial;
      c.kick = push * r.r(.7f, 1.2f) + vec3{0, r.r(.3f, 1.4f), 0};
      if (!spawnPiece(c, t.id, m, true, column ? 1500 : 160)) continue;
      pieces.back().stays = true;
      pieces.back().w += cross(vec3{0, 1, 0}, push) * r.r(.15f, .4f);
      busy++;
    }
  }
  // crumbs, dust and noise
  const int n = column ? 12 : f.kind == FIT_BOOTH || f.kind == FIT_STAND ? 9 : f.kind == FIT_LAMP ? 0 : 4;
  for (int i = 0; i < n; i++) {
    const vec3 p = f.c + vec3{r.r(-1, 1) * f.h.x, r.r(-1, 1) * f.h.y, r.r(-1, 1) * f.h.z};
    addRubble(column ? (i % 3 ? RB_BRICK : RB_CONCRETE) : q.wood ? RB_PLANK : RB_BRICK, p, push * r.r(.3f, 1.1f) + r.dir() * r.r(.6f, 2.2f) + vec3{0, r.r(0, 2), 0}, r.dir() * r.r(3, 9), tint, r.r(.16f, column ? .55f : .36f));
  }
  if (q.glass) {
    fx.shards(f.c, push * .5f + vec3{0, .6f, 0}, f.kind == FIT_LAMP ? 10 : f.kind == FIT_BOOTH ? 34 : 18);
    sfxAt(SX_GLASS, f.c, f.kind == FIT_LAMP ? .45f : .8f, r.r(.95f, 1.25f));
  }
  if (f.nlight) fx.sparks(f.c + vec3{0, f.h.y * .6f, 0}, push * .3f - vec3{0, .5f, 0}, 14);
  if (column) {
    for (int i = 0; i < 5; i++) fx.smoke(lerp(lo, hi, i / 4.f), push * .25f + r.dir() * .8f, 1.7f, .35f, 3.2f);
    for (int i = 0; i < 5; i++)  // what it held up lets go of some plaster
      addRubble(RB_CONCRETE, vec3{f.c.x + r.r(-1.5f, 1.5f), hi.y - .15f, f.c.z + r.r(-1.5f, 1.5f)}, r.dir() * .5f, r.dir() * 3.f, {.72f, .70f, .66f}, r.r(.2f, .45f));
    sfxAt(SX_COLLAPSE, f.c, .75f, r.r(1.25f, 1.5f));
    sfxAt(SX_DEBRIS, f.c, .9f, r.r(.85f, 1.05f));
  } else if (f.kind != FIT_LAMP) {
    fx.burst(f.c, push * .3f + vec3{0, .8f, 0}, 9, 1.6f, tint * .8f, .4f, .2f, Fx::VAPOUR, .3f, 1.f);
    sfxAt(q.wood ? SX_DEBRIS : SX_CRASH, f.c, .7f, r.r(1.f, 1.3f));
  }
}
bool DestructionMgr::shootFit(vec3 o, vec3 d, float t, float dmg, int by) {
  const vec3 at = o + d * t;
  if (std::min(o.y, at.y) > -2) return false;  // all of it is under the street
  Tile *in = nullptr;
  Fitting *hit = nullptr;
  float best = t + .12f;
  for (auto &q : W.tile) {
    if (q->state != Tile::LIVE || q->fits.empty() || std::min(q->dist(o), q->dist(at)) > 60) continue;
    for (Fitting &f : q->fits)
      if (!f.down)
        if (const float u = enters(f, o, d); u < best) best = u, in = q.get(), hit = &f;
  }
  if (!hit) return false;
  const vec3 p = o + d * best;
  const FitRow &q = rowOf(hit->kind);
  hit->hp -= dmg;
  if (q.glass) {
    fx.shards(p - d * .05f, d * -1.5f, 6);
    sfxAt(SX_GLASS, p, .35f, r.r(1.1f, 1.4f));
  }
  if (hit->kind == FIT_COLUMN) {
    addRubble(RB_BRICK, p - d * .1f, d * -r.r(1.f, 3.f) + r.dir() + vec3{0, 1, 0}, r.dir() * 8.f, rgb(hit->tint), r.r(.12f, .25f));
    fx.burst(p, d * -1.2f, 5, 1.f, rgb(hit->tint) * .9f, .4f, .09f, Fx::VAPOUR, .3f, .7f);
    if (!std::any_of(blasts, blasts + MAX_BLASTS, [&](const BlastZone &b) { return b.on && len(b.p - p) < b.r && b.r > .8f; })) addBlastZone(p, .36f, 0.f, 2.f, .2f);
  }
  if (hit->hp <= 0) breakFit(*in, *hit, d * (1.2f + std::min(dmg, 2.f) * 1.4f), by);
  return true;
}
void DestructionMgr::blastFits(vec3 at, float power, int by) {
  metroTrains.blast(at, power, by);
  const float R = 4.4f * sqrtf(power) + .6f;
  eachFit(at, R + 2, [&](Tile &t, Fitting &f) {
    const float d = away(f, at);
    if (d > R) return;
    const vec3 to = f.c - at;
    const float l = len(to);
    // Not through walls and floors. What lies between is asked from a little before the box, or the thing would hide itself.
    if (d > .5f && W.ray(at, to / std::max(l, .01f), std::max(0.f, d - .25f), true) < d - .26f) {
      vec3 up = f.c + vec3{0, f.h.y * .7f, 0} - at;
      const float lu = len(up);
      if (W.ray(at, up / std::max(lu, .01f), std::max(0.f, d - .25f), true) < d - .26f) return;
    }
    const float k = 1 - d / R;
    f.hp -= power * 24 * k * k + (k > .1f ? .6f : 0);
    if (f.hp <= 0) breakFit(t, f, norm(flat(to) + vec3{0, .15f, 0}) * ((f.kind == FIT_COLUMN || f.kind == FIT_POST ? 2.5f : 6.5f) * (.35f + k) * sqrtf(power)), by);
  });
}
bool DestructionMgr::throwOff(Mesh &m, vec3 kick, float density) {
  FractureCut c;
  c.structure = -1;
  c.id = ++serial;
  c.kick = kick;
  if (!spawnPiece(c, -1, m, true, density)) return false;
  pieces.back().stays = true;
  return true;
}
bool DestructionMgr::ramFit(vec3 at, vec3 away_, float speed, float mass, int by) {
  if (!metro::inside(at + vec3{0, .5f, 0})) return false;
  bool any = false;
  eachFit(at, 4, [&](Tile &t, Fitting &f) {
    if (away(f, at) > .55f || speed * sqrtf(mass / 1700) < rowOf(f.kind).ram) return;
    breakFit(t, f, away_ * (-.45f * speed), by);
    any = true;
  });
  return any;
}
