#include "game.h"
// What happens to a metro car that is shot at or blown up. Panes crack and fall out, leaves of the doors, panels under the windows, benches, lamps and
// ventilators come off one by one (TrainPlan::parts). A bullet goes through glass and, weaker, through the thin steel, so whoever sits behind it can be hit.
// How each part looks, whole and as a wreck, is in train_art.cpp.
using P = TrainPlan;

namespace {
constexpr float MID = (P::IW + P::HW) / 2;
constexpr float CAR_HP[] = {.6f, 6.5f, 5, .05f, 2.5f, 3};  // by TrainPlan::Kind; a pistol shot is about .35
constexpr long CAR_COST[] = {400, 6000, 3500, 700, 1200, 2500};
static_assert(sizeof CAR_HP / sizeof *CAR_HP == P::KINDS && sizeof CAR_COST / sizeof *CAR_COST == P::KINDS, "one for each kind");
constexpr float MENDED = 240;  // seconds until the workshop has had it, if nobody is near
constexpr size_t MARKS = 96;   // bullet marks on one car

bool in(const P::Part &q, float x, float y) { return x > q.lo.x && x < q.hi.x && y > q.lo.y && y < q.hi.y; }
float away(const P::Part &q, vec3 l) {
  return len(vec3{std::max({q.lo.x - l.x, 0.f, l.x - q.hi.x}), std::max({q.lo.y - l.y, 0.f, l.y - q.hi.y}), std::max({q.lo.z - l.z, 0.f, l.z - q.hi.z})});
}
}  // namespace

// In this order: panes of the sides, panes of the ends, leaves of the doors, their panes, panels, lamps, benches, ventilators.
const std::vector<TrainPlan::Part> &TrainPlan::parts() {
  static const std::vector<Part> v = [] {
    std::vector<Part> o;
    for (int k = 0; k < 2; k++)
      for (const vec4 &w : windows(k)) o.push_back({PANE, k, -1, {w.x, w.y, k ? IW : -HW}, {w.z, w.w, k ? HW : -IW}});
    for (int e = 0; e < 2; e++)
      for (const vec4 &w : endWindows()) o.push_back({PANE, 2 + e, -1, {e ? HL - .08f : -HL, w.y, e ? -w.z : w.x}, {e ? HL : -HL + .08f, w.w, e ? -w.x : w.z}});
    for (Kind kind : {LEAF, PANE})
      for (int k = 0; k < 2; k++)
        for (int d = 0; d < DOORS; d++)
          for (int j = 0; j < 2; j++) {
            const vec4 w = leafWindow(j);
            const float a = DOOR_X[d] + (j ? 0 : -DOOR_HW), b = a + DOOR_HW;
            o.push_back(kind == LEAF ? Part{LEAF, k, leaf(k, d, j), {a, FLOOR, k ? IW : -HW}, {b, DOOR_TOP, k ? HW : -IW}}
                                     : Part{PANE, k, leaf(k, d, j), {DOOR_X[d] + w.x, w.y, k ? IW : -HW}, {DOOR_X[d] + w.z, w.w, k ? HW : -IW}});
          }
    for (int k = 0; k < 2; k++)
      for (int i = 1; i < DOORS; i++) {
        const vec4 w = windows(k)[i];
        o.push_back({PANEL, k, -1, {w.x, PANEL_Y, k ? IW : -HW}, {w.z, WIN0, k ? HW : -IW}});
      }
    for (int i = 0; i < 3; i++) o.push_back({LAMP, 0, -1, {LAMP_X[i], CEIL - .08f, -.75f}, {LAMP_X[i + 1], CEIL - .03f, .75f}});
    for (const Bench &b : benches()) o.push_back({BENCH, b.side > 0, -1, {b.x0, FLOOR + .06f, b.side < 0 ? -IW : IW - SEAT_D}, {b.x1, SEAT_Y + .4f, b.side < 0 ? -IW + SEAT_D : IW}});
    for (float x : VENT_X) o.push_back({VENT, 0, -1, {x - 1.3f, 3.57f, -.62f}, {x + 1.3f, 3.70f, .62f}});
    return o;
  }();
  return v;
}

CarHurt *Metro::hurtOf(int key, bool make) {
  if (key < 0) return nullptr;
  if (hurt.size() < train.size() * CARS) hurt.resize(train.size() * CARS);
  if (key >= (int)hurt.size()) return nullptr;
  CarHurt &h = hurt[key];
  if (h.part.empty()) {
    if (!make) return nullptr;
    for (const P::Part &q : P::parts()) h.part.push_back({CAR_HP[q.kind], CarHurt::WHOLE});
  }
  return &h;
}
bool Metro::stands(int key, int part) const { return key >= (int)hurt.size() || hurt[key].part.empty() || gTime < hurt[key].part[part].at; }
// Doorways that nothing shuts any more: a bit for each, those with z < 0 first.
uint8_t Metro::gaps(int key) const {
  uint8_t o = 0;
  if (key < (int)hurt.size() && !hurt[key].part.empty())
    for (int k = 0; k < 2; k++)
      for (int d = 0; d < P::DOORS; d++) o |= (!stands(key, P::leaf(k, d, 0)) && !stands(key, P::leaf(k, d, 1))) << (k * P::DOORS + d);
  return o;
}
void Metro::mend() {
  for (CarHurt &h : hurt) h = CarHurt();
}
void Metro::workshop() {
  for (size_t i = 0; i < hurt.size(); i++)
    if (!hurt[i].part.empty() && gTime - hurt[i].last > MENDED && len(train[i / CARS].car[i % CARS].p - hero.p) > 110) hurt[i] = CarHurt();
}

// What a ray meets of the trains, from near to far. The solids of the cars are left out of the ray through the world meanwhile.
std::vector<Metro::Cross> Metro::path(vec3 o, vec3 d, float t) const {
  std::vector<Cross> v;
  if (std::min(o.y, o.y + d.y * t) > -2) return v;
  for (size_t i = 0; i < train.size(); i++)
    for (int c = 0; c < CARS; c++) {
      const CarPose &q = train[i].car[c];
      const vec3 m = q.p + vec3{0, 2, 0} - o;
      if (len(m - d * clampf(dot(m, d), 0, t)) > 9.4f) continue;
      const int key = (int)i * CARS + c;
      const vec3 a = q.local(o), b = q.local(o + d) - a;
      const float door[2] = {smooth(0, 1, train[i].door[c & 1]) * P::SLIDE, smooth(0, 1, train[i].door[~c & 1]) * P::SLIDE};
      const auto &part = P::parts();
      auto add = [&](float u, int what, int id, vec3 n) {
        if (u > 0 && u < t) v.push_back({u, key, what, id, a + b * u, n * (dot(n, b) > 0 ? -1.f : 1.f)});
      };
      // Sides and ends are thought of as one sheet in the middle of the wall.
      for (int f = 0; f < 4; f++) {
        const bool end = f > 1;
        const float e = f & 1 ? 1.f : -1.f, u = end ? (e * (P::HL - .04f) - a.x) / b.x : (e * MID - a.z) / b.z;
        if (!(u > 0 && u < t)) continue;
        const vec3 p = a + b * u, n = end ? vec3{1, 0, 0} : vec3{0, 0, 1};
        if (p.y < P::SKIRT || p.y > P::CEIL || fabsf(end ? p.z : p.x) > (end ? P::HW : P::HL)) continue;
        bool open = false, done = false;
        if (!end)
          for (int w = 0; w < P::DOORS && p.y > P::FLOOR && p.y < P::DOOR_TOP; w++) {
            const float x = p.x - P::DOOR_X[w];
            if (fabsf(x) > P::DOOR_HW) continue;
            const int j = x > 0, leaf = P::leaf(f, w, j);
            const float in_ = fabsf(x) - door[f];  // from the edge where the leaves meet
            open = in_ < 0 || !stands(key, leaf);
            if (!open) {
              const vec4 g = P::leafWindow(j);
              const float lx = j ? in_ : -in_;
              if (lx > g.x && lx < g.z && p.y > g.y && p.y < g.w) {
                const int pane = P::leafPane(f, w, j);
                if (stands(key, pane)) add(u, GLASS, pane, n);
              } else
                add(u, STEEL, leaf, n);
            }
            done = true;
          }
        for (size_t k = 0; k < part.size() && !done; k++) {
          const P::Part &g = part[k];
          if (g.side != f || g.leaf >= 0 || (g.kind != P::PANE && g.kind != P::PANEL)) continue;
          if (end ? !(p.z > g.lo.z && p.z < g.hi.z && p.y > g.lo.y && p.y < g.hi.y) : !in(g, p.x, p.y)) continue;
          if (stands(key, (int)k)) add(u, g.kind == P::PANE ? GLASS : STEEL, (int)k, n);
          done = true;
        }
        if (!done) add(u, STEEL, -1, n);
      }
      auto flat_ = [&](float y, float hx, float hz, int what) {
        const float u = (y - a.y) / b.y;
        const vec3 p = a + b * u;
        if (u > 0 && fabsf(p.x) < hx && fabsf(p.z) < hz) add(u, what, -1, {0, 1, 0});
      };
      flat_(b.y > 0 ? P::SKIRT : P::FLOOR, P::HL, P::HW, STOP);
      flat_(b.y > 0 ? P::CEIL - .03f : P::ROOF - .05f, P::HL, P::IW, STOP);
      {  // the cab
        float u = (P::CAB_X - a.x) / b.x;
        vec3 p = a + b * u;
        if (u > 0 && p.z > P::CAB_Z && p.z < P::IW && p.y > P::FLOOR && p.y < P::CEIL) add(u, STEEL, -1, {1, 0, 0});
        u = (P::CAB_Z - a.z) / b.z;
        p = a + b * u;
        if (u > 0 && p.x > P::CAB_X && p.x < P::HL && p.y > P::FLOOR && p.y < P::CEIL) add(u, STEEL, -1, {0, 0, 1});
      }
      auto box = [&](vec3 lo, vec3 hi) {  // where a ray comes into a box, or -1
        float t0 = 0, t1 = 1e9f;
        const float A[3] = {a.x, a.y, a.z}, B[3] = {b.x, b.y, b.z}, L[3] = {lo.x, lo.y, lo.z}, H[3] = {hi.x, hi.y, hi.z};
        for (int k = 0; k < 3; k++) {
          const float g = fabsf(B[k]) < 1e-6f ? 1e-6f : B[k], u0 = (L[k] - A[k]) / g, u1 = (H[k] - A[k]) / g;
          t0 = std::max(t0, std::min(u0, u1));
          t1 = std::min(t1, std::max(u0, u1));
        }
        return t0 < t1 ? t0 : -1.f;
      };
      for (size_t k = 0; k < part.size(); k++) {
        const P::Part &g = part[k];
        if ((g.kind != P::LAMP && g.kind != P::BENCH && g.kind != P::VENT) || !stands(key, (int)k)) continue;
        vec3 hi = g.hi;
        if (g.kind == P::BENCH) hi.y = P::SEAT_Y;  // the backs lie against the wall
        add(box(g.lo, hi), g.kind == P::LAMP ? LIGHT : SEAT, (int)k, g.kind == P::LAMP ? vec3{0, 1, 0} : vec3{0, 0, 1});
      }
      add(box({-P::HL + .2f, .15f, -1.2f}, {P::HL - .2f, P::FLOOR - .24f, 1.2f}), STOP, -1, {0, 0, 1});  // what hangs under the floor
    }
  std::sort(v.begin(), v.end(), [](const Cross &a, const Cross &b) { return a.t < b.t; });
  for (size_t i = 0; i < v.size(); i++)
    if (v[i].what == STOP) v.resize(i + 1);
  return v;
}
void Metro::mark(int key, const Cross &c, vec3 dir, bool glass) {
  CarHurt &h = *hurtOf(key, true);
  auto put = [&](vec3 p, vec3 n) {
    if (h.mark.size() >= MARKS) h.mark.erase(h.mark.begin());
    int leaf = -1;  // it slides with the door
    if (c.part >= 0) leaf = P::parts()[c.part].leaf;
    if (leaf >= 0) {
      const int j = leaf - P::leaf(0, 0, 0), t = key / CARS, k = j / (2 * P::DOORS);
      p.x -= (j & 1 ? 1.f : -1.f) * smooth(0, 1, train[t].door[k ^ (key % CARS & 1)]) * P::SLIDE;
    }
    h.mark.push_back({p, n, gTime, hurtR.r(0, TAU), (glass ? 1.f : 1.5f) * hurtR.r(.85f, 1.25f), (int16_t)c.part, (int16_t)leaf, glass});
  };
  const CarPose &q = train[key / CARS].car[key % CARS];
  const vec3 l = q.local(q.p + dir);
  const float s = fabsf(dot(l, c.n));
  if (s < .15f) return;
  // Where it came in and where it went out: the two skins of a wall. Everything else is one sheet.
  const bool side = fabsf(c.n.z) > .5f && fabsf(fabsf(c.p.z) - MID) < .02f, end = fabsf(c.n.x) > .5f && fabsf(c.p.x) > P::HL - .1f;
  const float half = glass ? .008f : c.part >= 0 && P::parts()[c.part].leaf >= 0 ? .029f : side ? (P::HW - P::IW) / 2 : end ? .04f : 0;
  for (float w : {1.f, -1.f}) {
    if (w < 0 && c.what == STOP) break;
    vec3 p = c.p - l * (w * half / s), n = c.n * w;
    float up = .004f;
    if (side && !glass && dot(n, vec3{0, 0, c.p.z}) > 0)  // on a rib
      for (float y : P::RIB_Y)
        if (p.y > y - .01f && p.y < y + .065f) up = .020f;
    put(p + n * up, n);
  }
}
// The bullet goes its way through what lies nearer than t, and leaves its marks. What it still has is returned.
float Metro::pierce(const std::vector<Cross> &v, vec3 o, vec3 d, float t, float dmg, int by) {
  if (!v.empty() && v[0].t <= t) metroPeople.scare(v[0].key / CARS, v[0].key % CARS);
  const float keeps = dmg > 1 ? .85f : .62f;  // a rifle hardly notices
  int loud = 0;
  for (const Cross &c : v) {
    if (c.t > t) break;
    const vec3 at = o + d * c.t;
    if (c.what == GLASS) {
      if (stands(c.key, c.part)) mark(c.key, c, d, true), fx.shards(at - d * .05f, d * -1.2f, 5);
      if (loud++ < 2) snd.at(SX_GLASS, at, .4f, hurtR.r(1.1f, 1.4f));
    } else if (c.what == STEEL) {
      mark(c.key, c, d, false);
      fx.sparks(at, d * -3.f, 7);
      if (loud++ < 2) snd.at(SX_RICO, at, .36f, hurtR.r(.85f, 1.1f));
    } else if (c.what == STOP) {
      mark(c.key, c, d, false);
      fx.sparks(at, d * -3.f, 6);
    } else if (c.what == SEAT)
      fx.burst(at, d * -1.f, 4, 1.f, {.7f, .5f, .3f}, .4f, .07f, Fx::VAPOUR, .3f, .6f);
    if (c.part >= 0) harm(c.key, c.part, dmg, d * (1.5f + std::min(dmg, 2.f)), by);
    if (c.what == STEEL || c.what == SEAT) dmg *= keeps;
  }
  return dmg;
}
// A fist, a boot or a bat. True if it met a train.
bool Metro::bash(vec3 o, vec3 d, float reach, float dmg, int by) {
  const auto v = path(o, d, reach);
  if (v.empty()) return false;
  const Cross &c = v[0];
  const vec3 at = o + d * c.t;
  snd.at(c.what == GLASS ? SX_GLASS : SX_THUD, at, c.what == GLASS ? .4f : .7f, hurtR.r(.9f, 1.2f));
  if (c.part >= 0 && (c.what == GLASS || c.what == LIGHT || c.what == SEAT)) {
    if (c.what == GLASS && dmg > .25f) mark(c.key, c, d, true);
    harm(c.key, c.part, dmg, d * 2, by);
  }
  return true;
}
void Metro::blast(vec3 at, float power, int by) {
  const float R = 4.4f * sqrtf(power) + .6f;
  if (at.y > -2) return;
  for (size_t i = 0; i < train.size(); i++)
    for (int c = 0; c < CARS; c++) {
      const CarPose &q = train[i].car[c];
      const vec3 l = q.local(at);
      if (fabsf(l.x) > P::HL + R || fabsf(l.z) > P::HW + R || l.y < -R || l.y > P::ROOF + 2) continue;  // nothing through the ceiling of the platform
      metroPeople.scare((int)i, c);
      const int key = (int)i * CARS + c;
      for (size_t k = 0; k < P::parts().size(); k++) {
        const P::Part &g = P::parts()[k];
        if (!stands(key, (int)k)) continue;
        const bool pane = g.kind == P::PANE || g.kind == P::LAMP;
        const float far = away(g, l), u = 1 - far / (pane ? R * 1.15f : R);
        if (u <= 0) continue;
        const vec3 mid = (g.lo + g.hi) * .5f;
        harm(key, (int)k, pane ? power * 6 * u : power * 17 * u * u, q.turn(norm(mid - l + vec3{0, .3f, 0})) * (6.5f * (.3f + u) * sqrtf(power)), by);
      }
    }
}
void Metro::harm(int key, int part, float dmg, vec3 push, int by) {
  if (!stands(key, part)) return;
  CarHurt &h = *hurtOf(key, true);
  h.last = gTime;
  if ((h.part[part].hp -= dmg) <= 0) breakPart(key, part, push, by);
}
void Metro::breakPart(int key, int part, vec3 push, int by) {
  CarHurt &h = *hurtOf(key, true);
  if (!stands(key, part)) return;
  const P::Part &g = P::parts()[part];
  const Train &t = train[key / CARS];
  const CarPose &q = t.car[key % CARS];
  h.part[part].at = h.last = gTime;
  if (by == DR_PLAYER) gDestruct.noteMayhem(CAR_COST[g.kind]);
  vec3 mid = (g.lo + g.hi) * .5f;
  if (g.leaf >= 0 && g.side < 2) mid.x += ((g.leaf - P::leaf(0, 0, 0)) & 1 ? 1.f : -1.f) * smooth(0, 1, t.door[g.side ^ (key % CARS & 1)]) * P::SLIDE;
  const vec3 at = q.world(mid);
  if (g.kind == P::PANE) {
    fx.shards(at, push * .5f + vec3{0, .4f, 0}, 26);
    snd.at(SX_GLASS, at, .8f, hurtR.r(.9f, 1.15f));
    return;
  }
  if (g.kind == P::LEAF) {  // takes its pane with it
    const int pane = part + 4 * P::DOORS;
    if (stands(key, pane)) h.part[pane].at = gTime, fx.shards(at, push * .5f, 18);
  }
  if (g.kind == P::LAMP) fx.shards(at, {0, -1, 0}, 16), fx.sparks(at, {0, -1.5f, 0}, 18), snd.at(SX_GLASS, at, .5f, 1.3f);
  if (g.kind == P::BENCH && player.act == Player::A_SIT && away(g, q.local(hero.p)) < .5f) player.standUp();
  // The piece itself. Parts of the wall always fall outwards, where there is room for them.
  Mesh m = trainPart(t.paint & 1, part);
  const float out = g.side & 1 ? 1.f : -1.f;
  const bool skin = g.kind == P::LEAF || g.kind == P::PANEL;
  vec3 off{0, 0, 0}, kick = push;
  if (skin) {
    off = {mid.x - (g.lo.x + g.hi.x) * .5f, 0, out * .32f};
    const vec3 n = q.turn({0, 0, out});
    kick = push - n * std::min(0.f, dot(push, n)) + n * 1.6f + q.turn({key % CARS & 1 ? -t.now.v : t.now.v, 0, 0});
  } else if (g.kind == P::VENT)
    off = {0, .15f, 0}, kick = push * .5f + vec3{0, 1, 0};
  else if (g.kind == P::LAMP)
    off = {0, -.15f, 0}, kick = push * .2f;
  for (Vtx &a : m.v) a.p = q.world(a.p + off), a.n = q.turn(a.n);
  gDestruct.throwOff(m, kick, g.kind == P::LEAF || g.kind == P::PANEL ? 260 : 120);
  if (g.kind != P::LAMP) {
    fx.sparks(at, push * .4f, 12);
    fx.burst(at, push * .3f, 6, 1.4f, {.5f, .5f, .5f}, .4f, .16f, Fx::VAPOUR, .3f, .9f);
    snd.at(SX_CRASH, at, .7f, hurtR.r(1.05f, 1.3f));
  }
}
