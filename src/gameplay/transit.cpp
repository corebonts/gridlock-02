#include "game.h"
// The transit police: who is on duty in the metro, how they get from one floor to the other, and what they think of people who do not pay.
// They are ordinary officers (Actor) with a station. Where they can go follows from metro::map(), so a new station has them by itself.

static vec3 onLine(int line, float s, float o, float y) { return metro::map().world(line, s, o, y); }
static float deck(int line) { return (metro::lineDefs()[line].form == metro::TUBES ? metro::DEEP : metro::SHALLOW) + metro::PLAT_H; }
static float post(int line, bool hall) { return hall ? 5.6f : metro::lineDefs()[line].form == metro::TUBES ? 2.7f : 6.3f; }  // as o: where they stand and walk
static constexpr float PAST = 7.32f, LANE = 3.3f;  // as o: past the stairs on a platform, and past their wells in a hall

// What stands in the way on a floor, seen from above: u is s, v is o.
struct Blocked {
  float u0, u1, v0, v1;
  bool cuts(vec2 a, vec2 b, float pad) const {
    float t0 = 0, t1 = 1;
    const float d[2] = {b.x - a.x, b.y - a.y}, p[2] = {a.x, a.y}, lo[2] = {u0 - pad, v0 - pad}, hi[2] = {u1 + pad, v1 + pad};
    for (int i = 0; i < 2; i++) {
      if (fabsf(d[i]) < 1e-5f) {
        if (p[i] <= lo[i] || p[i] >= hi[i]) return false;
        continue;
      }
      const float x = (lo[i] - p[i]) / d[i], y = (hi[i] - p[i]) / d[i];
      t0 = std::max(t0, std::min(x, y)), t1 = std::min(t1, std::max(x, y));
    }
    return t0 < t1;
  }
};
// The next corner on the shortest way from a to b round those things.
static vec2 roundThem(vec2 a, vec2 b, const std::vector<Blocked> &all) {
  auto free_ = [&](vec2 p, vec2 q) { return std::none_of(all.begin(), all.end(), [&](const Blocked &r) { return r.cuts(p, q, .28f); }); };
  if (free_(a, b)) return b;
  auto far = [](vec2 p, vec2 q) { return hypotf(p.x - q.x, p.y - q.y); };
  std::vector<vec2> at{b};
  for (const Blocked &r : all)
    for (int i = 0; i < 4; i++) at.push_back({i & 1 ? r.u1 + .8f : r.u0 - .8f, i & 2 ? r.v1 + .8f : r.v0 - .8f});
  std::vector<float> d(at.size(), 1e9f);  // how far it is from each to b
  std::vector<bool> done(at.size());
  d[0] = 0;
  for (size_t n = 0; n < at.size(); n++) {
    size_t k = at.size();
    for (size_t i = 0; i < at.size(); i++)
      if (!done[i] && d[i] < 1e8f && (k == at.size() || d[i] < d[k])) k = i;
    if (k == at.size()) break;
    done[k] = true;
    for (size_t i = 0; i < at.size(); i++)
      if (!done[i] && d[k] + far(at[i], at[k]) < d[i] && free_(at[i], at[k])) d[i] = d[k] + far(at[i], at[k]);
  }
  size_t best = 0;
  float len_ = 1e9f;
  for (size_t i = 1; i < at.size(); i++)
    if (const float l = far(a, at[i]) + d[i] + (free_(a, at[i]) ? 0 : 500); far(a, at[i]) > .3f && l < len_) len_ = l, best = i;
  return at[best];
}
// Deep stations: one platform between the tubes, and escalators whose wells take up the middle of both floors.
static vec3 tubeWay(const Actor &n, vec3 to, int line, float s, float o, float ts, float to_) {
  const float floor = deck(line), mid = (metro::MEZZ_Y + floor) / 2;
  const bool up = to.y > mid, high = n.p.y > mid;
  std::vector<Blocked> wall;
  const metro::Space *on = nullptr, *his = nullptr, *by = nullptr;
  auto end = [](const metro::Space &q, bool top) { return top == (q.yb > q.ya) ? q.s1 : q.s0; };
  auto out = [](const metro::Space &q, bool top) { return top == (q.yb > q.ya) ? 1.f : -1.f; };
  auto in = [](const metro::Space &q, float u, float v) { return u > q.s0 && u < q.s1 && fabsf(v) < metro::WELL_HW; };
  float best = 1e9f;
  for (const metro::Space &q : metro::map().space) {
    if (q.stop != n.stop || !q.built) continue;
    if (q.kind == metro::SP_STAFF && !high && q.o0 > -metro::TUBE_EDGE) wall.push_back({q.s0 - .12f, q.s1 + .12f, q.o0 - .12f, q.o1 + .12f});
    if (q.kind != metro::SP_ESCALATOR) continue;
    wall.push_back({q.s0, q.s1, -metro::WELL_HW, metro::WELL_HW});
    if (in(q, s, o)) on = &q;
    if (in(q, ts, to_)) his = &q;
    if (const float l = fabsf(s - end(q, high)) + fabsf(ts - end(q, !high)); l < best) best = l, by = &q;
  }
  auto lane = [](float v) { return v > 0 ? metro::BELT_O : -metro::BELT_O; };
  if (on) {
    if (on == his && (o > 0) == (to_ > 0)) return onLine(line, ts, lane(o), to.y);
    const bool top = on == his ? fabsf(ts - end(*on, true)) < fabsf(ts - end(*on, false)) : up;
    return onLine(line, end(*on, top) + out(*on, top) * .7f, lane(o), top ? metro::MEZZ_Y : floor);
  }
  const float y = high ? metro::MEZZ_Y : floor;
  if (his || up != high) {
    if (his) by = his;
    if (!by) return n.p;
    const float v = his ? lane(to_) : metro::beltWay(*by, metro::BELT_O) * (up ? 1.f : -1.f) > 0 ? metro::BELT_O : -metro::BELT_O, e = end(*by, high), d = out(*by, high);
    if ((s - e) * d > 0 && (s - e) * d < 1.3f && fabsf(o - v) < .25f) return onLine(line, e - d * 1.5f, v, y);
    const vec2 w = roundThem({s, o}, {e + d * .9f, v}, wall);
    return onLine(line, w.x, w.y, y);
  }
  const vec2 w = roundThem({s, o}, {ts, high ? to_ : clampf(to_, .5f - metro::TUBE_EDGE, metro::TUBE_EDGE - .5f)}, wall);  // he does not climb down on the tracks
  return onLine(line, w.x, w.y, y);
}
// Halls and platforms are open spaces that Police::course() gets through by itself; between them there are only the stairs.
vec3 Police::metroWay(Actor &n, vec3 to) {
  const int line = metro::stopDefs()[n.stop].line;
  float s, o, ts, to_;
  if (to.y > -3 || !metro::map().locate(line, n.p.x, n.p.z, s, o) || !metro::map().locate(line, to.x, to.z, ts, to_)) return n.p;  // up in the street others take over
  if (metro::lineDefs()[line].form == metro::TUBES) return tubeWay(n, to, line, s, o, ts, to_);
  const float mid = (metro::MEZZ_Y + metro::SHALLOW + metro::PLAT_H) / 2;
  const int side = o > 0 ? 1 : -1, aim = to_ > 0 ? 1 : -1;
  const bool up = to.y > mid, high = n.p.y > metro::MEZZ_Y - .5f;
  const float floor = metro::SHALLOW + metro::PLAT_H;
  for (const MetroFlight &f : flightsOf(n.stop, side))  // on the steps
    if (const float u = (f.foot - s) / (f.foot - f.top); u > 0 && u < .98f && fabsf(o - f.o) < 1.05f && fabsf(n.p.y - lerp(f.yFoot, f.yTop, u)) < .6f)
      return up || aim != side ? onLine(line, f.top - f.out * .9f, f.o, f.yTop) : onLine(line, f.foot + f.out * .9f, f.o, f.yFoot);
  if (high) {
    if (up) return to;
    const auto v = flightsOf(n.stop, aim);
    if (v.empty()) return to;
    const MetroFlight *f = &v[0];
    for (const MetroFlight &g : v)
      if (fabsf(s - g.top) + fabsf(ts - g.foot) < fabsf(s - f->top) + fabsf(ts - f->foot)) f = &g;
    if ((s - f->top) * f->out > -.5f && fabsf(o - f->o) > .3f)  // beside the well: back along it first
      return fabsf(fabsf(o) - LANE) > .4f && side == aim && fabsf(o) < 4.9f ? onLine(line, s, aim * LANE, f->yTop) : onLine(line, f->top - f->out * 1.3f, fabsf(o) > 6 ? o : aim * LANE, f->yTop);
    if (fabsf(o - f->o) > .35f) return onLine(line, f->top - f->out * .9f, f->o, f->yTop);
    return onLine(line, f->foot, f->o, f->yFoot);
  }
  if (!up && aim == side) {  // the same platform. He does not climb down on the tracks
    if (fabsf(to_) < metro::BOX_EDGE + .45f && fabsf(o) > metro::BOX_EDGE) return onLine(line, ts, side * (metro::BOX_EDGE + .5f), floor);
    const float way = ts > s ? 1.f : -1.f;
    for (const MetroFlight &f : flightsOf(n.stop, side)) {  // along the wall where stairs stand in between
      const float lo = std::min(f.foot, f.top) - .7f, hi = std::max(f.foot, f.top) + .7f;
      if (std::max(s, ts) < lo || std::min(s, ts) > hi || (fabsf(to_) > PAST - .4f && ts > lo && ts < hi && fabsf(o) > PAST - .4f)) continue;
      return fabsf(o) < PAST - .35f ? onLine(line, s + way * .8f, side * PAST, floor) : onLine(line, way > 0 ? hi + .5f : lo - .5f, side * PAST, floor);
    }
    return to;
  }
  const auto v = flightsOf(n.stop, side);
  if (v.empty()) return n.p;
  const MetroFlight *f = &v[0];
  for (const MetroFlight &g : v)
    if (fabsf(s - g.foot) < fabsf(s - f->foot)) f = &g;
  if ((s - f->foot) * f->out < .45f) {  // round the stairs to their foot
    if ((s - (f->top - f->out * .9f)) * f->out < 0 && fabsf(o) < PAST - .4f) return onLine(line, f->top - f->out * 1.1f, side * PAST, floor);
    return onLine(line, f->foot + f->out * .9f, side * PAST, floor);
  }
  if (fabsf(o - f->o) > .35f) return onLine(line, f->foot + f->out * .9f, f->o, floor);
  return onLine(line, f->top, f->o, f->yTop);
}
// Up and down between the stairs, with a stop now and then to look at people.
void Police::metroRound(Actor &n, float d, float dt) {
  const int line = metro::stopDefs()[n.stop].line;
  const float mid = metro::map().stop[n.stop].s;
  float s, o;
  if (!metro::map().locate(line, n.p.x, n.p.z, s, o)) return go(n, n.p, 0, dt);
  const bool hall = n.p.y > metro::MEZZ_Y - .5f;
  if ((n.beat -= dt) < -12) n.beat = r.r(4, 12);
  const int way = (n.id + n.turnAt) & 1 ? 1 : -1;
  const float end = mid + way * 11.f;
  if ((s - end) * way > -.6f) n.turnAt++, n.beat = r.r(2, 6);
  if (n.beat > 0) {
    go(n, n.p, 0, dt);
    const vec3 e = d < 12 && fabsf(hero.p.y - n.p.y) < 2 ? flat(hero.p - n.p) : metro::map().frame(line, s).r * (hall || metro::lineDefs()[line].form == metro::TUBES ? (float)n.side : -(float)n.side);  // at him, at the turnstiles, or at the track
    if (len(e) > .1f) n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-3 * dt));
  } else
    go(n, onLine(line, end, n.side * post(line, hall), n.p.y), 1.2f, dt);
}
int Police::transitCop(int stop, bool hall) {
  const metro::StopDef &q = metro::stopDefs()[stop];
  for (int k = 0; k < 12; k++) {
    const int side = r.chance(.5f) ? 1 : -1;
    const vec3 p = onLine(q.line, metro::map().stop[stop].s + r.r(-13, 13), side * post(q.line, hall), hall ? metro::MEZZ_Y : deck(q.line));
    vec3 w = p, nn;
    if (len(p - hero.p) < 13 || !tileReady(p) || !::unseen(p, 18) || W.collide(w, .35f, .4f, 1.6f, nn)) continue;
    const int i = person(AR_COP, p, r.r(-PI, PI), WP_PISTOL);
    if (i < 0) return -1;
    a[i].stop = stop, a[i].side = side;
    a[i].job = Actor::BEAT;
    return i;
  }
  return -1;
}
void Police::transit(float dt) {
  if ((transitT -= dt) > 0) return;
  transitT = .6f;
  const metro::Space *room = metro::room(hero.p + vec3{0, .8f, 0});
  float s = 0, o;
  int at = -1;
  if (room && metro::map().locate(room->line, hero.p.x, hero.p.z, s, o)) {
    float best = 75;
    for (size_t i = 0; i < metro::map().stop.size(); i++)
      if (const metro::Stop &q = metro::map().stop[i]; q.def->line == room->line && !(q.def->flags & metro::ST_CLOSED) && fabsf(q.s - s) < best) best = fabsf(q.s - s), at = (int)i;
  }
  int n = 0, hall = 0;
  for (int k = 0; k < LAW_N; k++)
    if (Actor &q = a[k]; q.on && q.stop >= 0) {
      if (q.stop != at && !q.out && ::unseen(q.p, 12)) {
        drop(k);
        continue;
      }
      n += !q.out, hall += !q.out && q.p.y > metro::MEZZ_Y - .5f;
      if (hero.heat > 0 && !q.out && q.sees && q.p.y > hero.p.y + .6f && metro::inside(hero.p + vec3{0, .8f, 0}) && hero.p.y < deck(metro::stopDefs()[q.stop].line) - .6f && len(q.p - hero.p) < 14 && q.sayT < -4) say(q, "Get off the tracks!");
    }
  if (at < 0 || hero.dead || hero.busted) return;
  if (at != dutyStop) {
    dutyStop = at;
    duty = metro::stopDefs()[at].mezz >= 40 ? 3 : 1 + r.i(3);  // at the big ones always both
  }
  const int st = hero.stars();
  if (st == 0) {
    if ((duty & 1) && !hall) n += transitCop(at, true) >= 0;
    if ((duty & 2) && n - hall < 1) transitCop(at, false);
  } else if (n < std::min(2 + st, 5)) {
    const int i = transitCop(at, hero.p.y < metro::MEZZ_Y - 1.5f);  // from where he is not
    if (i >= 0) a[i].job = Actor::HUNT, transitT = 7.f - st;
  }
}
bool Police::fareBeaten() {
  for (int k = 0; k < LAW_N; k++)
    if (Actor &n = a[k]; n.on && !n.out && n.stop >= 0 && n.p.y > metro::MEZZ_Y - 1.5f && len(n.p - hero.p) < 30 && W.clear(eye(n), hero.p + vec3{0, 1.2f, 0})) {
      n.sayT = 0;
      say(n, "Hey! That costs a buck fifty!", 2.4f);
      n.sees = true, n.lost = 0;
      crime(1, 1, hero.p, true);
      return true;
    }
  return false;
}
