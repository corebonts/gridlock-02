#include "game.h"
// What the people in the metro do. Where they can go follows from metro::map() and TrainPlan, so a new station has them by itself.

static constexpr float COLUMN_STEP = 4.5f;  // the columns of a platform stand at the multiples of this

using Flight = MetroFlight;

// Where one stands and walks on a platform, as the size of o. In a box the track lies towards the middle, in the tubes away from it.
struct Floor {
  float mid, wait0, wait1, line, edge, off, in, track;  // line: in front of a door, edge: right before it, off and in: the first steps out of a car; track: the side it lies on
};
static const Floor &floorOf(int line) {
  static const Floor box{6, 5.3f, 7.2f, 5.3f, metro::BOX_EDGE + .5f, 4.1f, 5.5f, -1}, tubes{2.7f, 2.5f, 3.3f, 2.9f, metro::TUBE_EDGE - .5f, 3.6f, 2.7f, 1};
  return metro::lineDefs()[line].form == metro::TUBES ? tubes : box;
}

namespace {
// A way between the street and the paid part of the hall, from up there down to just behind the turnstile.
int entry(int stop, int side, Rng &r, vec3 *way) {
  const metro::Map &m = metro::map();
  const metro::Space *hall = nullptr;
  for (const metro::Space &q : m.space)
    if (q.kind == metro::SP_MEZZ && q.stop == stop && q.built) hall = &q;
  if (!hall) return 0;
  std::vector<const metro::WayDef *> ways;
  for (size_t i = 0; i < metro::wayDefs().size(); i++)
    if (const metro::WayDef &w = metro::wayDefs()[i]; m.wayBuilt[i] && w.kind != metro::WAY_HATCH && w.line == hall->line && (w.o > 0) == (side > 0) && w.s > hall->s0 - 15 && w.s < hall->s1 + 15) ways.push_back(&w);
  if (ways.empty()) return 0;
  const metro::WayDef &w = *ways[r.i((int)ways.size())];
  const float foot = w.s + w.down * metro::FOOT, flight = metro::FLIGHT, e = (float)side, o = w.o + r.r(-.5f, .5f), y = hall->ya;
  const metro::Gate *g = nullptr;
  const auto gates = metro::gates(*hall);
  for (const metro::Gate &q : gates)
    if (q.side == side && (!g || fabsf(q.mid() - foot) < fabsf(g->mid() - foot))) g = &q;
  if (!g) return 0;
  const float lane = g->lane(r.i(metro::GATE_N));
  int n = 0;
  auto add = [&](float s, float o_, float y_) { way[n++] = {s, y_, o_}; };
  add(w.s - w.down * 3.6f, o, CURB);  // out of sight from below
  add(w.s, o, CURB);
  add(w.s + w.down * flight, o, (CURB + y) / 2);
  add(w.s + w.down * (flight + metro::LANDING), o, (CURB + y) / 2);
  add(foot, o, y);
  add(foot + w.down * .8f, o, y);
  if ((g->mid() - foot) * w.down < 0) {  // the turnstiles are behind the stairs: round them, along the wall
    const float aside = w.o + e * (metro::WAY_HW + .75f);
    add(foot + w.down * .8f, aside, y);
    add(w.s - w.down * .7f, aside, y);
  }
  add(lane, e * (metro::FARE_O + 1.f), y);
  add(lane, e * (metro::FARE_O - .9f), y);
  return n;
}
float yawOf(vec3 d) { return atan2f(d.z, d.x); }
int serves(int stop, int side) {  // the train that stands at this platform
  for (size_t i = 0; i < metroTrains.train.size(); i++)
    if (const Metro::Train &t = metroTrains.train[i]; t.now.stands && t.now.here == stop && Metro::track(metroTrains.run[t.run].line, t.now) == side) return (int)i;
  return -1;
}
bool opened(const Metro::Train &t) { return t.now.stands && t.door[metroTrains.platform(t)] >= 1; }
float doorZ(const Metro::Train &t, int car) { return (metroTrains.platform(t) ? 1.f : -1.f) * (car & 1 ? -1.f : 1.f); }  // the side of a car's own z on which the platform lies
int further(const Metro::Train &t, Rng &r) {  // a stop ahead of it, sooner the closer
  const auto &S = metroTrains.run[t.run].stop;
  const int a = (int)(std::find(S.begin(), S.end(), t.now.next) - S.begin()), d = metro::map().stop[t.now.next].s > t.now.s ? 1 : -1, n = d > 0 ? (int)S.size() - a : a + 1;
  return S[a + d * std::min(r.i(n), r.i(n))];
}
}  // namespace

// ---- where they are --------------------------------------------------------------
vec3 MetroPeople::place(const Rider &q, float *yaw) const {
  if (q.inCar()) {
    const CarPose &c = metroTrains.train[q.train].car[q.car];
    if (yaw) *yaw = wrapPi(q.yaw + c.yaw);
    return c.world(q.at);
  }
  const metro::Frame f = metro::map().frame(q.line, q.at.x);
  if (yaw) *yaw = wrapPi(q.yaw + yawOf(f.d));
  vec3 p = f.p + f.r * q.at.z;
  p.y = q.at.y;
  return p;
}
bool MetroPeople::taken(int train, int car, int spot) const {
  for (const Rider &q : who)
    if (q.inCar() && q.train == train && q.car == car && q.spot == spot) return true;
  return false;
}
int MetroPeople::freeSpot(int train, int car) {
  const auto &v = TrainPlan::spots();
  int n = 0;
  for (const Rider &q : who) n += q.inCar() && q.train == train && q.car == car;
  if (n >= CAR_MAX) return -1;
  for (int k = 0; k < 24; k++) {
    const int i = r.i((int)v.size());
    if ((!v[i].seat && r.chance(.7f)) || taken(train, car, i)) continue;  // most would rather sit
    if (!metroTrains.bench(train * Metro::CARS + car, v[i]) || len(metroTrains.train[train].car[car].world(v[i].p) - hero.p) < .6f) continue;
    return i;
  }
  return -1;
}
void MetroPeople::scare(int train, int car) {
  for (Rider &q : who)
    if (q.inCar() && q.train == train && q.car == car) q.fear = std::max(q.fear, r.r(5, 9));
}
int MetroPeople::bodies() const {
  int n = 0;
  for (const Rider &q : who) n += q.npc >= 0;
  return n;
}
void MetroPeople::forget() {
  for (Rider &q : who) {
    if (q.npc >= 0 && life.npc[q.npc].on && life.npc[q.npc].id == q.npcId) life.drop(q.npc);
    q.npc = -1;
  }
}

// ---- their ways ------------------------------------------------------------------
// From the platform up to the hall. He goes up the flight that is closer.
void MetroPeople::toHall(Rider &q) {
  const auto v = flightsOf(q.stop, q.side);
  if (v.empty()) {
    q.wait = q.at;
    q.wayN = 0;
    return go(q, WALK, WAIT);
  }
  const Flight *f = &v[0];
  for (const Flight &g : v)
    if (fabsf(g.top - q.at.x) < fabsf(f->top - q.at.x)) f = &g;
  const float e = (float)q.side, lane = f->up + r.r(-.2f, .2f), past = f->past, y0 = f->yFoot, y1 = f->yTop;
  const bool beside = (q.at.x - f->top) * f->out < .9f;  // the flight lies between him and its foot
  q.wayN = 0;
  auto add = [&](float s, float o, float y) { q.way[q.wayN++] = {s, y, o}; };
  add(beside ? f->top - f->out * 1.2f : q.at.x, beside ? past : e * floorOf(q.line).mid, y0);
  if (beside) add(f->foot + f->out * .7f, past, y0);
  add(f->foot + f->out * .7f, lane, y0);
  add(f->foot, lane, y0);
  add(f->top, lane, y1);
  add(f->top - f->out * r.r(1.2f, 9.f), e * r.r(5.1f, 6.4f), y1);
  go(q, WALK, HALL);
}
// Out of the hall, and in again.
bool MetroPeople::toStreet(Rider &q) {
  vec3 w[10];
  const int n = entry(q.stop, q.side, r, w);
  if (!n) return false;
  q.wayN = 0;
  between(q, q.at, w[n - 1]);
  for (int i = n; i--;) q.way[q.wayN++] = w[i];
  go(q, WALK, GONE);
  return true;
}
void MetroPeople::fromStreet(Rider &q) {
  vec3 w[10];
  const int n = entry(q.stop, q.side, r, w);
  const auto v = flightsOf(q.stop, q.side);
  if (!n || v.empty()) return;
  const Flight *f = &v[0];
  for (const Flight &g : v)
    if (fabsf(g.top - w[n - 1].x) < fabsf(f->top - w[n - 1].x)) f = &g;
  q.at = w[0];
  q.wayN = 0;
  for (int i = 1; i < n; i++) q.way[q.wayN++] = w[i];
  const vec3 to{f->top - f->out * r.r(1.2f, 9.f), f->yTop, q.side * r.r(5.1f, 6.4f)};
  between(q, w[n - 1], to);
  q.way[q.wayN++] = to;
  q.out = false;
  go(q, WALK, HALL);
}
// Round the wells of the stairs when one of them lies between two places in the paid part.
void MetroPeople::between(Rider &q, vec3 a, vec3 b) {
  const float d = b.x > a.x ? 1.f : -1.f;
  auto v = flightsOf(q.stop, q.side);
  std::sort(v.begin(), v.end(), [&](const Flight &f, const Flight &g) { return (f.top - g.top) * d < 0; });
  for (const Flight &f : v) {
    const float s0 = std::min(f.foot, f.top) - .6f, s1 = std::max(f.foot, f.top) + .6f;
    if (std::max(a.x, b.x) < s0 || std::min(a.x, b.x) > s1) continue;
    q.way[q.wayN++] = {d > 0 ? s0 : s1, a.y, q.side * 3.3f};
    q.way[q.wayN++] = {d > 0 ? s1 : s0, a.y, q.side * 3.3f};
  }
}
// Up in the street: one of the crowd now. Somebody else will come down for him.
void MetroPeople::gone(Rider &q) {
  if (q.npc >= 0) {
    if (hero.p.y > -3) life.release(q.npc);
    else life.drop(q.npc);
  }
  q.npc = -1;
  q.look = citizenLook(r), q.pace = r.r(1.15f, 1.5f);
  q.st = GONE;
  q.train = q.spot = -1;
  q.sit = q.sp = 0;
  q.t = r.r(3, 50);
}
void MetroPeople::toPlatform(Rider &q) {
  const auto v = flightsOf(q.stop, q.side);
  if (v.empty()) return;
  const Flight *f = &v[0];
  for (const Flight &g : v)
    if (fabsf(g.top - q.at.x) < fabsf(f->top - q.at.x)) f = &g;
  const float e = (float)q.side, lane = f->down + r.r(-.2f, .2f), past = f->past, y0 = f->yFoot, y1 = f->yTop;
  for (int k = 0; k < 20; k++) {  // a place of his own on the platform, between the flights
    float s0 = metro::map().stop[q.stop].s - 30, s1 = s0 + 60;
    if (!f->belt)
      for (const Flight &g : v) (g.out < 0 ? s0 : s1) = g.top - g.out * 2.f;
    q.wait = {r.r(s0, s1), y0, e * r.r(floorOf(q.line).wait0, floorOf(q.line).wait1)};
    bool free = true;
    for (const Rider &o : who)
      if (&o != &q && o.stop == q.stop && o.side == q.side && (o.st == WAIT || o.st == WALK) && len(flat(o.wait - q.wait)) < 1.f) free = false;
    if (free) break;
  }
  q.wayN = 0;
  auto add = [&](float s, float o, float y) { q.way[q.wayN++] = {s, y, o}; };
  add(f->top - f->out * .5f, lane, y1);
  add(f->top, lane, y1);
  add(f->foot, lane, y0);
  add(f->foot + f->out * .7f, lane, y0);
  add(f->foot + f->out * .7f, past, y0);
  add(f->top - f->out * 1.2f, past, y0);
  q.way[q.wayN++] = q.wait;
  go(q, WALK, WAIT);
}
// To a door of the train that stands there. False: none he would reach in time.
bool MetroPeople::board(Rider &q) {
  const int k = serves(q.stop, q.side);
  if (k < 0) return false;
  const Metro::Train &t = metroTrains.train[k];
  if (!opened(t) || t.now.here != q.stop || t.now.since < 3.2f + q.t || t.now.left < Metro::CLOSE + 6) return false;
  float best = 9;
  int car = -1, door = 0;
  for (int c = 0; c < Metro::CARS; c++)
    for (int d = 0; d < TrainPlan::DOORS; d++) {
      float s, o;
      const vec3 p = t.car[c].world({TrainPlan::DOOR_X[d], 0, 0});
      if (!metro::map().locate(q.line, p.x, p.z, s, o)) continue;
      float L = fabsf(s - q.at.x);
      for (const Rider &w : who)
        if (&w != &q && w.train == k && w.car == c && w.door == d && (w.st == TO_DOOR || w.st == ENTER || w.st == LEAVE)) L += 2;  // rather not behind others
      if (L < best) best = L, car = c, door = d;
    }
  if (car < 0) return false;
  const vec3 p = t.car[car].world({TrainPlan::DOOR_X[door], 0, 0});
  float s, o;
  metro::map().locate(q.line, p.x, p.z, s, o);
  const float e = (float)q.side, pillar = roundf(s / COLUMN_STEP) * COLUMN_STEP;
  if (fabsf(s - pillar) < .55f) s = pillar + (s < pillar ? -.55f : .55f);
  q.train = k, q.car = car, q.door = door;
  q.wayN = 0;
  q.way[q.wayN++] = {s, q.at.y, e * floorOf(q.line).line};
  q.way[q.wayN++] = {s, q.at.y, e * floorOf(q.line).edge};
  go(q, TO_DOOR, ENTER);
  return true;
}
void MetroPeople::back(Rider &q) {  // from a door to where he waited
  q.wayN = 2;
  q.way[0] = {q.at.x, q.at.y, q.side * floorOf(q.line).line};
  q.way[1] = q.wait;
  go(q, WALK, WAIT);
}
// Off the floor of the car, or from just outside of it, to the measures of the line.
bool MetroPeople::ashore(Rider &q) {
  float yaw, s, o;
  const vec3 w = place(q, &yaw);
  if (!metro::map().locate(q.line, w.x, w.z, s, o)) return false;
  q.at = {s, w.y, o};
  q.yaw = wrapPi(yaw - yawOf(metro::map().frame(q.line, s).d));
  q.train = q.spot = -1;
  return true;
}
void MetroPeople::enter(Rider &q) {
  const Metro::Train &t = metroTrains.train[q.train];
  q.spot = opened(t) && t.now.here == q.stop && t.now.left > Metro::CLOSE + 1.8f ? freeSpot(q.train, q.car) : -1;
  if (q.spot < 0) {  // too late, or full
    q.train = -1;
    return back(q);
  }
  float yaw;
  const vec3 w = place(q, &yaw);
  const CarPose &c = t.car[q.car];
  const TrainPlan::Spot &p = TrainPlan::spots()[q.spot];
  q.at = c.local(w);
  q.at.y = TrainPlan::FLOOR;
  q.yaw = wrapPi(yaw - c.yaw);
  const float z = doorZ(t, q.car), x = TrainPlan::DOOR_X[q.door], aisle = z * r.r(.25f, .45f);
  q.wayN = 0;
  q.way[q.wayN++] = {x, TrainPlan::FLOOR, z * (TrainPlan::HW + .1f)};
  q.way[q.wayN++] = {x, TrainPlan::FLOOR, aisle};
  q.way[q.wayN++] = {p.p.x, TrainPlan::FLOOR, aisle};
  q.way[q.wayN++] = {p.p.x, TrainPlan::FLOOR, p.seat ? p.p.z - sgn(p.p.z) * .55f : p.p.z};
  q.off = further(t, r);
  go(q, ENTER, RIDE);
}
void MetroPeople::aboard(Rider &q, float dt) {
  const Metro::Train &t = metroTrains.train[q.train];
  const TrainPlan::Spot &p = TrainPlan::spots()[q.spot];
  const bool up = t.now.stands && t.now.here == q.off && opened(t) && t.now.left > Metro::CLOSE + 6.5f && t.now.since > 2 + q.t;
  q.sp = 0;
  q.yaw = lerpAng(q.yaw, p.yaw, 1 - expf(-6 * dt));
  if (q.npc < 0 && q.fear > 0) q.fear -= dt;
  if (p.seat) {  // off the bench and down between the seats when there is shooting, or when there is no bench any more
    const bool off = q.fear > .5f || !metroTrains.bench(q.train * Metro::CARS + q.car, p);
    q.sit = clampf(q.sit + (up ? -dt / .8f : off ? -dt / .35f : dt / .8f), 0, 1);
    q.at = {p.p.x, q.sit > 0 ? p.p.y : TrainPlan::FLOOR, p.p.z - (q.sit > 0 ? 0 : sgn(p.p.z) * .55f)};
  }
  if (!up || q.sit > 0) return;
  // to the nearest door
  const float z = doorZ(t, q.car), aisle = z * r.r(.2f, .4f);
  q.door = 0;
  for (int d = 1; d < TrainPlan::DOORS; d++)
    if (fabsf(TrainPlan::DOOR_X[d] - q.at.x) < fabsf(TrainPlan::DOOR_X[q.door] - q.at.x)) q.door = d;
  const float x = TrainPlan::DOOR_X[q.door] + r.r(-.25f, .25f);
  q.wayN = 0;
  q.way[q.wayN++] = {q.at.x, TrainPlan::FLOOR, aisle};
  q.way[q.wayN++] = {x, TrainPlan::FLOOR, aisle};
  q.way[q.wayN++] = {x, TrainPlan::FLOOR, z * (TrainPlan::HW + .5f)};
  go(q, LEAVE, HALL);
}
// Along his way. True at the end of it. Nobody walks through the player: they wait for him a moment, then squeeze past. But not in a door, where
// they would push him out.
bool MetroPeople::walk(Rider &q, float dt) {
  if (q.wayAt >= q.wayN) return true;
  const vec3 to = q.way[q.wayAt], d = to - q.at, f = flat(d);
  const float L = len(f), turn = L > .02f ? wrapPi(yawOf(f) - q.yaw) : 0;
  if (!q.inCar() && fabsf(d.y) > 2 && metro::lineDefs()[q.line].form == metro::TUBES && q.at.y < metro::MEZZ_Y + .01f && to.y < metro::MEZZ_Y + .01f) {  // on an escalator he stands
    for (const Rider &o : who)  // not on the step of another
      if (&o != &q && o.stop == q.stop && !o.inCar() && o.st != GONE && fabsf(o.at.z - q.at.z) < .5f && len(o.at - q.at) < .75f && dot(o.at - q.at, d) > 0 && o.wayAt < o.wayN && fabsf(o.way[o.wayAt].y - o.at.y) > .05f) {
        q.sp = 0;
        return false;
      }
    const float all = len(d), v = metro::BELT_V * dt;
    q.sp = 0;
    q.yaw = wrapPi(q.yaw + clampf(turn * 9 * dt, -7 * dt, 7 * dt));
    if (all <= v) q.at = to, q.wayAt++;
    else q.at += d * (v / all);
    return q.wayAt >= q.wayN;
  }
  float want = q.pace * lerp(.25f, 1.f, smooth(-.2f, .7f, cosf(turn)));
  const bool door = q.st == TO_DOOR || (q.inCar() && fabsf(q.at.z) > .5f);
  float yaw;
  const vec3 h = flat(hero.p - place(q, &yaw));
  if (q.npc >= 0 && len(h) < .85f && dot(h, yawDir(yaw)) > .2f && fabsf(hero.p.y - place(q).y) < 1 && (door || q.held < 2.5f))
    want = 0, q.held += dt;
  else
    q.held = std::max(0.f, q.held - dt * .4f);
  q.sp = damp(q.sp, want, 7, dt);
  q.yaw = wrapPi(q.yaw + clampf(turn * 9 * dt, -7 * dt, 7 * dt));
  const float go_ = q.sp * dt;
  if (L <= std::max(go_, .03f)) {
    q.at = to;
    q.wayAt++;
  } else
    q.at += d * (go_ / L);
  return q.wayAt >= q.wayN;
}
void MetroPeople::think(Rider &q, float dt) {
  switch (q.st) {
    case HALL:
      q.sp = 0;
      if ((q.t -= dt) > 0) return;
      if (q.out && toStreet(q)) return;
      if (q.npc < 0) q.look = citizenLook(r), q.pace = r.r(1.15f, 1.5f);  // somebody else
      return toPlatform(q);
    case WAIT:
      q.sp = 0;
      q.yaw = lerpAng(q.yaw, floorOf(q.line).track * q.side * PI / 2, 1 - expf(-3 * dt));  // looks at the track
      board(q);
      return;
    case WALK:
      if (!walk(q, dt)) return;
      if (q.then == GONE) return gone(q);
      q.st = q.then;
      q.t = q.st == HALL ? (q.out ? r.r(0, 1.5f) : r.r(5, 45)) : r.r(0, 5);
      return;
    case GONE:
      if ((q.t -= dt) <= 0) {
        fromStreet(q);
        if (q.st == GONE) q.t = 60;
        else if (hero.p.y > -3 && life.seen(place(q))) q.st = GONE, q.t = 5;  // not before his eyes
      }
      return;
    case TO_DOOR:
      if (walk(q, dt)) enter(q);
      return;
    case ENTER:
      if (const Metro::Train &t = metroTrains.train[q.train]; fabsf(q.at.z) > TrainPlan::HW + .05f && !(opened(t) && t.now.left > Metro::CLOSE + .7f)) {  // somebody held him up
        if (ashore(q)) back(q);
        return;
      }
      if (!walk(q, dt)) return;
      q.st = RIDE;
      q.sit = 0;
      q.t = r.r(0, 1.2f);
      return;
    case RIDE: return aboard(q, dt);
    case LEAVE: {
      const Metro::Train &t = metroTrains.train[q.train];
      if (q.wayAt == 2 && fabsf(q.at.z) < .6f && !(opened(t) && t.now.left > Metro::CLOSE + 1.5f)) {  // the doors are about to shut: on to the next stop
        const int spot = freeSpot(q.train, q.car);
        if (spot < 0) return;  // he stays by the door
        q.spot = spot;
        q.off = t.now.next;
        q.wayN = 2;
        q.wayAt = 0;
        const TrainPlan::Spot &p = TrainPlan::spots()[spot];
        q.way[0] = {p.p.x, TrainPlan::FLOOR, q.at.z};
        q.way[1] = {p.p.x, TrainPlan::FLOOR, p.seat ? p.p.z - sgn(p.p.z) * .55f : p.p.z};
        q.st = ENTER;
        return;
      }
      if (!walk(q, dt)) return;
      const int stop = t.now.here, side = Metro::track(q.line, t.now);
      if (!ashore(q)) return;
      q.stop = stop, q.side = side;
      const float s = q.at.x;
      const float pillar = roundf(s / COLUMN_STEP) * COLUMN_STEP;
      q.out = r.chance(.8f);
      toHall(q);
      const float clear = fabsf(s - pillar) < .72f ? pillar + (s < pillar ? -.72f : .72f) : s;  // round the column in front of the door, then across
      std::copy_backward(q.way, q.way + q.wayN, q.way + q.wayN + 2);
      q.wayN += 2;
      q.way[0] = {clear, q.at.y, q.side * floorOf(q.line).off};
      q.way[1] = {clear, q.at.y, q.side * floorOf(q.line).in};
      return;
    }
  }
}

// ---- their bodies -----------------------------------------------------------------
void MetroPeople::bodiesNear() {
  static std::vector<std::pair<float, int>> v;
  v.clear();
  const bool street = hero.p.y > -3;  // from there only who comes up or goes down a flight close by
  for (int i = 0; i < (int)who.size(); i++) {
    const vec3 d = place(who[i]) - hero.p;
    const float L = len(flat(d)) + 3 * fabsf(d.y);
    if (who[i].st == GONE || (street && (who[i].at.y < metro::MEZZ_Y - .5f || L > 45))) continue;
    if (L < (who[i].npc >= 0 ? 85 : 72)) v.push_back({L - (who[i].npc >= 0 ? 6 : 0), i});
  }
  std::sort(v.begin(), v.end());
  static std::vector<uint8_t> near;
  near.assign(who.size(), 0);
  for (size_t k = 0; k < v.size() && k < SHOW; k++) near[v[k].second] = 1;
  for (size_t i = 0; i < who.size(); i++)
    if (Rider &q = who[i]; q.npc >= 0 && !near[i]) life.drop(q.npc), q.npc = -1;
  for (size_t i = 0; i < who.size(); i++)
    if (Rider &q = who[i]; q.npc < 0 && near[i]) {
      float yaw;
      const vec3 p = place(q, &yaw);
      if ((q.npc = life.hire(q.look, p, yaw)) < 0) return;
      q.npcId = life.npc[q.npc].id;
      q.astray = false;
    }
}
// Puts the body where he is, or him where his body was thrown.
void MetroPeople::wear(Rider &q, float dt) {
  Life::Npc &n = life.npc[q.npc];
  if (n.hp <= 0) {  // he stays where he lies; somebody else takes his place
    life.release(q.npc);
    q.npc = -1;
    return gone(q);
  }
  if (n.rag >= 0 || n.mode != Life::M_PUPPET) {
    q.fear = 4;
    q.sp = q.sit = 0;
    q.astray = true;
    return;
  }
  if (q.fear > 0 && hero.aim < .3f) q.fear -= dt;
  if (hero.aim > .3f && hero.weapon >= WP_PISTOL && len(n.p - hero.p) < 14) q.fear = 5;
  float yaw;
  const vec3 p = place(q, &yaw);
  // knocked over: he walks back to where he was going
  const vec3 off = p - n.p;
  const float L = len(flat(off));
  if (L < .1f || L > 12) q.astray = false;
  const bool back = q.astray;
  if (back) {
    const vec3 d = flat(off) / L;
    n.v = d * std::min(L * 3, 1.5f);
    n.p += n.v * dt;
    n.p.y = p.y;
    n.yaw = lerpAng(n.yaw, yawOf(d), 1 - expf(-8 * dt));
  } else {
    n.p = p;
    n.yaw = yaw;
    n.v = yawDir(yaw) * q.sp;
  }
  n.a = q.sit;
  n.b = 1;
  n.pose = q.sit > 0 ? PK_SIT : q.fear > 0 && q.sp < .2f && !back ? PK_COWER : PK_NONE;
  n.react = damp(n.react, q.fear > 0 ? .8f : 0, 3, dt);
  // who stands in the player's way takes half a step aside
  if (q.sp < .2f && q.sit <= 0 && !back) {
    const vec3 h = flat(n.p - hero.p);
    if (const float d = len(h); d < .5f && d > .01f && fabsf(n.p.y - hero.p.y) < 1) n.p += h * ((.5f - d) / d);
  }
}
void MetroPeople::init() {
  if (!who.empty() || metroTrains.train.empty()) return;
  for (const Metro::Run &run : metroTrains.run) {
    for (int stop : run.stop)
      for (int side : {1, -1}) {
        const auto v = flightsOf(stop, side);
        // Where the line ends only one platform has trains.
        if (v.empty() || (metro::loops(run.line) && ((stop == run.stop.front() && side > 0) || (stop == run.stop.back() && side < 0)))) continue;
        for (int i = 0; i < PER_STOP; i++) {
          Rider q;
          q.look = citizenLook(r);
          q.pace = r.r(1.15f, 1.5f);
          q.line = run.line, q.side = side, q.stop = stop;
          const Flight &f = v[i / 3 % v.size()];
          q.at = {f.top - f.out * r.r(1.5f, 9), f.yTop, side * r.r(5.1f, 6.4f)};
          q.yaw = r.r(-PI, PI);
          q.t = r.r(2, 90);
          if (i % 3) toPlatform(q), q.at = q.wait, q.wayAt = q.wayN, q.st = WAIT, q.t = r.r(0, 5);
          who.push_back(q);
        }
      }
  }
  for (size_t k = 0; k < metroTrains.train.size(); k++) {
    const Metro::Train &t = metroTrains.train[k];
    const Metro::Run &run = metroTrains.run[t.run];
    for (int i = 0; i < PER_TRAIN; i++) {
      Rider q;
      q.car = i % Metro::CARS;
      if ((q.spot = freeSpot((int)k, q.car)) < 0) continue;
      q.look = citizenLook(r);
      q.pace = r.r(1.15f, 1.5f);
      q.line = run.line, q.stop = run.stop[0], q.train = (int)k;
      const TrainPlan::Spot &p = TrainPlan::spots()[q.spot];
      q.st = RIDE;
      q.at = p.p;
      q.yaw = p.yaw;
      q.sit = p.seat;
      q.off = further(t, r);
      who.push_back(q);
    }
  }
}
void MetroPeople::step(float dt) {
  init();
  for (Rider &q : who)  // has Life sent him away?
    if (q.npc >= 0 && !(life.npc[q.npc].on && life.npc[q.npc].id == q.npcId && life.npc[q.npc].puppet)) q.npc = -1, q.astray = false;
  if ((lookT -= dt) <= 0) {
    lookT = .2f;
    if (metro::inside(hero.p) || (hero.p.y > -7 && hero.p.y < 12 && metro::layers(hero.p + vec3{0, 1.6f, 0}).under)) bodiesNear();
    else if (bodies()) forget();
  }
  for (Rider &q : who) {
    const bool down = q.npc >= 0 && (life.npc[q.npc].rag >= 0 || life.npc[q.npc].hp <= 0);
    if (!down && !q.astray && !(q.fear > 0 && !q.inCar())) think(q, dt);
    if (q.npc >= 0) wear(q, dt);
  }
}
