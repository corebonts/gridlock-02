#include "game.h"
// How the trains run, what is solid of them, and who rides along. What they look like is in train_art.cpp.

const std::vector<TrainPlan::Bench> &TrainPlan::benches() {
  static const std::vector<Bench> v = [] {
    std::vector<Bench> b;
    for (float side : {-1.f, 1.f}) {
      b.push_back({-HL + .22f, DOOR_X[0] - ARM_D, side});
      for (int i = 0; i + 1 < DOORS; i++) b.push_back({DOOR_X[i] + ARM_D, DOOR_X[i + 1] - ARM_D, side});
    }
    b.push_back({DOOR_X[DOORS - 1] + ARM_D, HL - .22f, -1});  // on the right is the cab
    return b;
  }();
  return v;
}
const std::vector<vec2> &TrainPlan::poles() {
  static const std::vector<vec2> v = {{-4.4f, 0}, {0, 0}, {4.4f, 0}};
  return v;
}

std::vector<vec4> TrainPlan::windows(int side) {
  std::vector<vec4> v;
  v.push_back({-HL + .25f, WIN0, DOOR_X[0] - DOOR_HW - SLIDE - .08f, WIN1});
  for (int i = 0; i + 1 < DOORS; i++) v.push_back({DOOR_X[i] + DOOR_HW + SLIDE + .08f, WIN0, DOOR_X[i + 1] - DOOR_HW - SLIDE - .08f, WIN1});
  const float x0 = DOOR_X[DOORS - 1] + DOOR_HW + SLIDE + .08f;
  v.push_back({side ? x0 + .1f : x0, WIN0, HL - .25f, WIN1});
  return v;
}
std::vector<vec4> TrainPlan::endWindows() { return {{-1.26f, WIN0 + .05f, -.58f, WIN1 + .02f}, {-.27f, WIN0, .27f, WIN1 + .06f}, {.58f, WIN0 + .05f, 1.26f, WIN1 + .02f}}; }
const std::vector<TrainPlan::Spot> &TrainPlan::spots() {
  static const std::vector<Spot> v = [] {
    std::vector<Spot> s;
    for (const Bench &b : benches()) {
      const int n = std::max(1, (int)((b.x1 - b.x0) / .56f)), at = (int)(&b - benches().data());
      for (int i = 0; i < n; i++) s.push_back({{lerp(b.x0, b.x1, (i + .5f) / n), SEAT_Y, b.side * (IW - .22f)}, -b.side * PI / 2, true, at});
    }
    for (vec2 p : poles())
      for (float x : {-.42f, .42f})
        for (float z : {-.34f, .34f}) s.push_back({{p.x + x, FLOOR, z}, atan2f(-z, -x), false});
    return s;
  }();
  return v;
}

// ---- the timetable -------------------------------------------------------------
float Metro::Run::ride(float d) {
  const float k = .5f / ACC + .5f / DEC, full = VMAX * VMAX * k;
  return d < full ? sqrtf(d / k) * (1 / ACC + 1 / DEC) : VMAX * (1 / ACC + 1 / DEC) + (d - full) / VMAX;
}
void Metro::Run::glide(float d, float t, float &x, float &v, float &a) {
  const float k = .5f / ACC + .5f / DEC, top = std::min(VMAX, sqrtf(d / k)), T = ride(d), t1 = top / ACC, t2 = T - top / DEC;
  t = clampf(t, 0, T);
  if (t < t1)
    a = ACC, v = a * t, x = v * t / 2;
  else if (t < t2)
    a = 0, v = top, x = top * t1 / 2 + top * (t - t1);
  else
    a = -DEC, v = DEC * (T - t), x = d - v * (T - t) / 2;
}
Metro::Run::At Metro::Run::at(float t) const {
  const auto &S = metro::map().stop;
  const int n = (int)stop.size(), all = 2 * (n - 1);
  t = fmodf(t, round);
  if (t < 0) t += round;
  At q;
  for (int i = 0; i < all; i++) {  // stop, ride, stop, ride... there and back
    const int from = i < n ? i : all - i, to = i + 1 < n ? i + 1 : all - i - 1;
    const float w = dwell(from), r = leg[std::min(from, to)], a = S[stop[from]].s, b = S[stop[to]].s;
    q.next = stop[to];
    q.leg = i;
    q.side = side ? side : i < n - 1 ? 1 : -1;
    if (t < w) {
      q.s = a;
      q.stands = true;
      q.since = t;
      q.left = w - t;
      q.here = stop[from];
      return q;
    }
    t -= w;
    if (t < r || i + 1 == all) {
      float x;
      glide(fabsf(b - a), t, x, q.v, q.a);
      const float way = b > a ? 1.f : -1.f;
      q.togo = r - t;
      q.s = a + x * way;
      q.v *= way;
      q.a *= way;
      return q;
    }
    t -= r;
  }
  return q;
}
CarPose Metro::pose(int line, int side, float s, int car) {
  const metro::Map &m = metro::map();
  const float mid = s + ((CARS - 1) * .5f - car) * metro::CAR_L;
  const metro::Frame a = m.frame(line, mid + TrainPlan::BOGIE), b = m.frame(line, mid - TrainPlan::BOGIE);
  const vec3 p = a.p + a.r * metro::trackAt(line, side, mid + TrainPlan::BOGIE), q = b.p + b.r * metro::trackAt(line, side, mid - TrainPlan::BOGIE), d = p - q;
  CarPose c;
  c.p = (p + q) * .5f;
  c.yaw = atan2f(d.z, d.x) + (car & 1 ? PI : 0);  // in pairs, cab to cab, and so a cab at both ends of the train
  c.c = cosf(c.yaw);
  c.s = sinf(c.yaw);
  return c;
}
int Metro::carAt(const Snap &s, vec3 p, CarPose *at) {
  for (int i = 0; i < TRAIN_N; i++) {
    const TrainS &t = s.train[i];
    if (t.id < 0) continue;
    for (int c = 0; c < CARS; c++)
      if (const CarPose q = pose(t, c); q.holds(p)) {
        if (at) *at = q;
        return i * CARS + c;
      }
  }
  return -1;
}

void Metro::init() {
  if (ready) return;
  ready = true;
  const metro::Map &m = metro::map();
  for (const metro::BuiltDef &b : metro::builtDefs()) {
    if (metro::lineDefs()[b.line].form == metro::WALK) continue;
    Run r;
    r.line = b.line;
    for (size_t i = 0; i < m.stop.size(); i++)
      if (const auto &q = m.stop[i]; q.def->line == b.line && !(q.def->flags & metro::ST_CLOSED) && q.s - metro::PLAT > b.s0 && q.s + metro::PLAT < b.s1) r.stop.push_back((int)i);
    if (r.stop.size() < 2) continue;
    std::sort(r.stop.begin(), r.stop.end(), [&](int x, int y) { return m.stop[x].s < m.stop[y].s; });
    for (size_t i = 0; i < r.stop.size(); i++) r.round += r.dwell(i) * (i == 0 || i + 1 == r.stop.size() ? 1 : 2);
    for (size_t i = 1; i < r.stop.size(); i++) {
      r.leg.push_back(Run::ride(m.stop[r.stop[i]].s - m.stop[r.stop[i - 1]].s));
      r.round += 2 * r.leg.back();
    }
    const bool loop = metro::loops(b.line);
    for (int side : {1, -1}) {
      if (loop && side < 0) continue;
      r.side = loop ? 0 : side;
      const int n = loop ? std::max(1, (int)(r.round / HEADWAY)) : 1;
      for (int i = 0; i < n; i++) {
        Train t;
        t.run = (int)run.size();
        t.paint = (i + (side < 0)) & 1;
        t.t = loop ? r.round * i / n : side > 0 ? 0 : r.round * .5f;
        train.push_back(t);
      }
      run.push_back(r);
    }
  }
  for (Train &t : train) {
    const Run &r = run[t.run];
    t.now = r.at(t.t);
    for (int c = 0; c < CARS; c++) t.car[c] = pose(r.line, t.now.side, t.now.s, c);
  }
}

// ---- a tick --------------------------------------------------------------------
// Is somebody standing in a doorway?
bool Metro::blocked(const Train &t) const {
  if (hero.dead) return false;
  for (const CarPose &c : t.car) {
    const vec3 l = c.local(hero.p);
    if (fabsf(l.x) > TrainPlan::HL || l.y < TrainPlan::FLOOR - .4f || l.y > TrainPlan::DOOR_TOP || fabsf(l.z) < TrainPlan::IW - .36f || fabsf(l.z) > TrainPlan::HW + .30f) continue;
    for (float x : TrainPlan::DOOR_X)
      if (fabsf(l.x - x) < TrainPlan::DOOR_HW + .1f) return true;
  }
  return false;
}
bool Metro::clear(const Train &t) const {
  const int legs = 2 * ((int)run[t.run].stop.size() - 1);
  for (const Train &q : train)
    if (&q != &t && q.run == t.run && ((!q.now.stands && q.now.leg == t.now.leg) || (q.now.stands && q.now.leg == (t.now.leg + 1) % legs))) return false;
  return true;
}
static void carryBody(Ragdoll &r, const Carry &k) {
  for (int i = 0; i < J_N; i++) {
    r.p[i] = k.point(r.p[i]);
    r.q[i] = k.point(r.q[i]);
    r.lie.j[i] = k.point(r.lie.j[i]);
  }
  r.foot = k.point(r.foot);
  r.yaw += k.turn;
}
void Metro::carry(const Train &t, const CarPose *old) {
  for (int c = 0; c < CARS; c++) {
    const CarPose &a = old[c];
    const Carry k(a, t.car[c]);
    if (a.holds(hero.p)) {
      if (hero.mode == PM_BOARD) {
        Skater &q = sk8;
        for (Skater::Safe &g : q.trail)
          if (a.holds(g.p)) g.p = k.point(g.p), g.yaw += k.turn;
        for (vec3 *p : {&q.pos, &q.takeoff, &q.snapO, &q.bpos, &q.loose.p}) *p = k.point(*p);
        for (vec3 *v : {&q.vel, &q.up, &q.n, &q.body, &q.look, &q.loose.v, &q.loose.w}) *v = k.dir(*v);
        for (float *y : {&q.yaw, &q.gYaw, &q.aimYaw}) *y = wrapPi(*y + k.turn);
        for (int i = 0; i < J_N; i++) {
          q.rp[i] = k.point(q.rp[i]);
          q.rq[i] = k.point(q.rq[i]);
          q.sk.j[i] = k.point(q.sk.j[i]);
        }
        for (quat *g : {&q.qv, &q.bq, &q.loose.q}) *g = k.spin(*g);
      }
      Player &q = player;
      hero.p = k.point(hero.p);
      hero.v = k.dir(hero.v);
      hero.yaw = wrapPi(hero.yaw + k.turn);
      for (vec3 *p : {&q.heldP, &q.climb0, &q.lg.edge, &q.lg.land, &q.aimAt}) *p = k.point(*p);
      for (vec3 *v : {&q.hv, &q.slide, &q.lg.n, &q.aimDir}) *v = k.dir(*v);
      carryBody(q.rag, k);
      for (auto &j : q.sk.j) j = k.point(j);
      hero.look = k.dir(hero.look);
    }
    for (auto &n : life.npc)
      if (n.on && a.holds(n.p)) {
        n.p = k.point(n.p);
        n.yaw = wrapPi(n.yaw + k.turn);
        if (n.rag >= 0 && n.rag < RAG_N) carryBody(life.rag[n.rag], k);
      }
    for (Vehicle &v : cars.v)
      if (v.on && a.holds(v.p + vec3{0, .05f, 0})) {
        v.p = k.point(v.p);
        v.v = k.dir(v.v);
        v.w = k.dir(v.w);
        v.q = k.spin(v.q);
      }
    for (auto &v : gDestruct.pieces)  // what has come off and lies on the floor
      if (a.holds(v.p)) {
        v.p = k.point(v.p);
        v.v = k.dir(v.v);
        v.w = k.dir(v.w);
        v.q = k.spin(v.q);
        v.sample(gTime);
      }
  }
}
// Nobody stops a train by standing in front of it.
void Metro::strike(Train &t) {
  const float v = t.now.v;
  if (fabsf(v) < 1.5f || struck > 0 || hero.dead) return;
  const int nose = v > 0 ? 0 : CARS - 1;
  const CarPose &c = t.car[nose];
  const vec3 l = c.local(hero.p);  // the cab of the first and of the last car looks out of the train
  if (fabsf(l.z) > TrainPlan::HW + .22f || l.y < -1.2f || l.y > TrainPlan::ROOF) return;
  if (l.x > TrainPlan::HL - .7f && l.x < TrainPlan::HL + .36f + fabsf(v) * DT) {
    const vec3 f = c.turn({1, 0, 0}), out = c.turn({0, 0, l.z < 0 ? -1.f : 1.f});
    const float s = fabsf(v);
    struck = 1.2f;
    hero.hurt(std::max(0.f, s - 2) * .13f);
    player.shake = 1;
    gEvents.push(EV_PED_HIT, hero.p, s, -2, -1);
    snd.play(SX_CRASH, .4f + s * .03f, 0, .8f);
    player.thrown(f * (s * 1.12f + 1) + out * (1 + s * .12f) + vec3{0, 1.5f + s * .12f, 0}, cross(f, vec3{0, 1, 0}) * -(1 + s * .25f));
  } else if (l.x > 0 && l.x < 95 && l.y < .9f && t.horn <= 0) {
    t.horn = 2.6f;
    snd.at(SX_TRAIN_HORN, c.world({TrainPlan::HL, 2, 0}), 1);
  }
}
// What the signs in the car say.
void Metro::tell(const Train &t) const {
  const Run &r = run[t.run];
  const metro::LineDef &l = metro::lineDefs()[r.line];
  const metro::StopDef &n = metro::stopDefs()[t.now.next];
  gDash.say(fmt("NEXT STOP: %s", n.name), t.now.stands ? fmt("%s train, leaves in %d s", l.letter, std::max(1, (int)ceilf(t.now.left))) : std::string(n.sub), l.col, 3.2f);
}
// The door that the player hears best.
vec3 Metro::doorNear(const Train &t, int side) const {
  vec3 at;
  float best = 1e9f;
  for (int c = 0; c < CARS; c++)
    for (float x : TrainPlan::DOOR_X)
      if (const vec3 p = t.car[c].world({x, 2, (side ? 1.f : -1.f) * (c & 1 ? -1.f : 1.f) * TrainPlan::HW}); len(p - hero.p) < best) best = len(p - hero.p), at = p;
  return at;
}
void Metro::step(float dt) {
  init();
  struck -= dt;
  int in = -1, inCar = -1;
  for (size_t i = 0; i < train.size(); i++) {
    Train &t = train[i];
    const Run &r = run[t.run];
    const int d = platform(t);
    CarPose old[CARS];
    std::copy(t.car, t.car + CARS, old);
    const bool stood = t.now.stands;
    t.horn -= dt;
    bool open = t.now.stands && t.now.since > .8f && t.now.left > CLOSE;
    if (t.now.stands && !open && t.now.since > 1 && t.door[d] > .02f && blocked(t)) {
      t.t -= CLOSE + 1.2f - t.now.left;  // they open once more, and the train is late
      open = true;
    }
    if (open && t.door[d] < .01f) snd.at(SX_TRAIN_DOOR, doorNear(t, d), .55f);
    if (!open && t.now.stands && t.door[d] >= 1) snd.at(SX_TRAIN_CHIME, doorNear(t, d), .5f);
    t.door[d] = clampf(t.door[d] + (open ? dt : -dt) / DOOR_T, 0, 1);
    if (!(t.now.stands && t.now.left > CLOSE && t.now.left < CLOSE + .1f && !clear(t))) t.t += dt;  // otherwise it waits with open doors
    if (t.t > r.round) t.t -= r.round;
    Run::At now = r.at(t.t);
    if (stood && !now.stands && t.door[d] > 0) {  // not before they are shut
      t.t -= dt;
      now = t.now;
    }
    t.now = now;
    if (!stood || !now.stands) {
      for (int c = 0; c < CARS; c++) t.car[c] = pose(r.line, now.side, now.s, c);
      carry(t, old);
    }
    for (int c = 0; c < CARS; c++)
      if (t.car[c].holds(hero.p)) in = (int)i, inCar = c;
    if (in == (int)i && !hero.dead && (aboard != in || (stood && !now.stands))) tell(t);
    strike(t);
  }
  aboard = in;
  aboardCar = inCar;
  if (hero.mode == PM_FOOT && player.ground && !hero.dead) {  // an escalator takes him along
    float s, o;
    if (const metro::Space *q = metro::escalator(hero.p, s, o)) {
      hero.p += metro::map().frame(q->line, s).d * (metro::beltWay(*q, o) * (q->yb > q->ya ? 1.f : -1.f) * metro::BELT_V * .866f * dt);
      hero.p.y = std::max(hero.p.y, W.ground(hero.p.x, hero.p.z, hero.p.y + .4f).y);
    }
  }
  if ((int)gTime != (int)(gTime - dt)) workshop();
  place();
  metroPeople.step(dt);
}
bool Metro::skip() {
  static constexpr float BEFORE = 6;
  if (aboard < 0) return false;
  Train &t = train[aboard];
  if (t.now.stands || t.now.togo < BEFORE + 1) return false;
  const Run &r = run[t.run];
  CarPose old[CARS];
  std::copy(t.car, t.car + CARS, old);
  gEnv.hour = fmodf(gEnv.hour + gEnv.rate * (t.now.togo - BEFORE) / 60, 24.f);
  t.t += t.now.togo - BEFORE;
  t.now = r.at(t.t);
  for (int c = 0; c < CARS; c++) t.car[c] = pose(r.line, t.now.side, t.now.s, c);
  carry(t, old);
  W.stream(hero.p, {}, true);
  place();
  return true;
}

// ---- what is solid ---------------------------------------------------------------
// One car, in its own measures. door[0] is the side with z < 0. Always the same number of pieces: an open door is a piece that is out of the way.
void Metro::parts(std::vector<Solid> &out, const float door[2], int gone) {
  using P = TrainPlan;
  auto add = [&](SolidType t, float x0, float x1, float z0, float z1, float y0, float y1, int surf, bool thin = false, bool there = true) {
    Solid s{};
    s.t = t;
    s.cx = (x0 + x1) / 2;
    s.cz = (z0 + z1) / 2;
    s.hx = (x1 - x0) / 2;
    s.hz = (z1 - z0) / 2;
    s.cs = 1;
    s.y0 = there ? y0 : 1e6f;
    s.ya = s.yb = there ? y1 : -1e6f;
    s.surf = surf;
    s.thin = thin;
    out.push_back(s);
  };
  add(SOL_BOX, -P::HL, P::HL, -P::HW - .08f, P::HW + .08f, P::FLOOR - .22f, P::FLOOR, SF_CONCRETE);  // the sill reaches over the gap to the platform
  add(SOL_BOX, -P::HL + .2f, P::HL - .2f, -1.3f, 1.3f, .15f, P::FLOOR - .22f, SF_METAL);
  add(SOL_BOX, -P::HL, P::HL, -P::HW, P::HW, P::CEIL, P::ROOF, SF_METAL);
  for (int k = 0; k < 2; k++) {
    const float z0 = k ? P::IW : -P::HW, z1 = k ? P::HW : -P::IW;
    for (int i = 0; i <= P::DOORS; i++)
      add(SOL_BOX, i ? P::DOOR_X[i - 1] + P::DOOR_HW : -P::HL, i < P::DOORS ? P::DOOR_X[i] - P::DOOR_HW : P::HL, z0, z1, P::FLOOR, P::CEIL, SF_METAL);
    for (int d = 0; d < P::DOORS; d++)
      add(SOL_BOX, P::DOOR_X[d] - P::DOOR_HW, P::DOOR_X[d] + P::DOOR_HW, z0, z1, P::FLOOR, P::CEIL, SF_METAL, false, door[k] < .62f && !(gone >> (k * P::DOORS + d) & 1));
  }
  for (float e : {-1.f, 1.f}) add(SOL_BOX, e < 0 ? -P::HL : P::HL - .1f, e < 0 ? -P::HL + .1f : P::HL, -P::IW, P::IW, P::FLOOR, P::CEIL, SF_METAL);
  add(SOL_BOX, P::CAB_X, P::HL - .1f, P::CAB_Z, P::IW, P::FLOOR, P::CEIL, SF_METAL);
  for (const P::Bench &b : P::benches())
    add(SOL_BOX, b.x0, b.x1, b.side < 0 ? -P::IW : P::IW - P::SEAT_D, b.side < 0 ? -P::IW + P::SEAT_D : P::IW, P::FLOOR, P::SEAT_Y, SF_METAL);
  for (vec2 q : P::poles()) add(SOL_CYL, q.x - .03f, q.x + .03f, q.y - .03f, q.y + .03f, P::FLOOR, P::CEIL, SF_METAL, true);
}
void Metro::set(Hull &h, const Want *w, bool whole) {
  if (!w) {
    if (h.key >= 0)
      for (int i : h.id) {
        Solid s = W.sol[i];
        s.y0 = 1e6f;
        s.ya = s.yb = -1e6f;
        W.updateDynSolid(i, s);
      }
    h.key = -1;
    return;
  }
  if (h.key == w->key && h.at.p.x == w->at.p.x && h.at.p.z == w->at.p.z && h.at.yaw == w->at.yaw && h.door[0] == w->door[0] && h.door[1] == w->door[1] && h.gone == w->gone) return;
  h.key = w->key;
  h.at = w->at;
  h.door[0] = w->door[0];
  h.door[1] = w->door[1];
  h.gone = w->gone;
  static std::vector<Solid> v;
  v.clear();
  if (whole)
    parts(v, w->door, w->gone);
  else {
    Solid s{};
    s.t = SOL_BOX;
    s.hx = metro::CAR_L / 2;
    s.hz = TrainPlan::HW;
    s.cs = 1;
    s.y0 = .15f;
    s.ya = s.yb = TrainPlan::ROOF;
    s.surf = SF_METAL;
    v.push_back(s);
  }
  for (size_t i = 0; i < v.size(); i++) {
    Solid s = v[i];
    const vec3 p = h.at.world({s.cx, 0, s.cz});
    s.cx = p.x;
    s.cz = p.z;
    s.cs = h.at.c;
    s.sn = h.at.s;
    s.bldFlags = SOL_TRAIN;
    s.y0 += p.y;
    s.ya += p.y;
    s.yb += p.y;
    if (i < h.id.size())
      W.updateDynSolid(h.id[i], s);
    else
      h.id.push_back(W.addDynSolid(s));
  }
}
void Metro::solids(std::vector<Want> &cars, vec3 who) {
  auto apart = [&](const Want &w) {
    const vec3 l = w.at.local(who);
    return std::max(fabsf(l.x) - TrainPlan::HL, 0.f) + std::max(fabsf(l.z) - TrainPlan::HW, 0.f);
  };
  std::sort(cars.begin(), cars.end(), [&](const Want &a, const Want &b) { return apart(a) < apart(b); });
  size_t near = 0;
  while (near < cars.size() && near < NEAR_N && apart(cars[near]) < 6) near++;
  auto deal = [&](Hull *h, int n, size_t a, size_t b, bool whole) {  // whoever had a place keeps it
    std::vector<uint8_t> done(cars.size());
    for (int i = 0; i < n; i++) {
      const Want *mine = nullptr;
      for (size_t k = a; k < b; k++)
        if (h[i].key == cars[k].key) mine = &cars[k], done[k] = 1;
      if (!mine) set(h[i], nullptr, whole);
      else set(h[i], mine, whole);
    }
    for (size_t k = a; k < b; k++)
      for (int i = 0; i < n && !done[k]; i++)
        if (h[i].key < 0) set(h[i], &cars[k], whole), done[k] = 1;
  };
  deal(full, NEAR_N, 0, near, true);
  deal(block, TRAIN_N * CARS, near, std::min(cars.size(), near + TRAIN_N * CARS), false);
}
// For whoever is above ground there are none.
void Metro::place() {
  std::vector<Want> v;
  if (hero.p.y < -3)
    for (size_t i = 0; i < train.size(); i++)
      for (int c = 0; c < CARS; c++) {
        const Train &t = train[i];
        if (len(flat(t.car[c].p - hero.p)) < 90) v.push_back({(int)i * CARS + c, t.car[c], {t.door[c & 1], t.door[~c & 1]}, gaps((int)i * CARS + c)});
      }
  solids(v, hero.p);
}
void Metro::show(const Snap &s) {
  std::vector<Want> v;
  if (s.pos.y < -3)
    for (const TrainS &t : s.train)
      for (int c = 0; c < CARS && t.id >= 0; c++)
        if (const CarPose q = pose(t, c); len(flat(q.p - s.pos)) < 90) v.push_back({t.id * CARS + c, q, {t.door[c & 1], t.door[~c & 1]}, gaps(t.id * CARS + c)});
  solids(v, s.pos);
}
void Metro::write(Snap &s) const {
  // Those that are close keep their place in the list for as long as they are.
  static int slot[TRAIN_N] = {-1, -1, -1, -1};
  auto far = [&](int i) { return len(flat(train[i].car[1].p - hero.p)); };
  for (int &k : slot)
    if (k >= 0 && (k >= (int)train.size() || far(k) > 420)) k = -1;
  for (int &k : slot) {
    if (k >= 0) continue;
    for (int i = 0; i < (int)train.size(); i++)
      if (far(i) < 400 && std::find(slot, slot + TRAIN_N, i) == slot + TRAIN_N && (k < 0 || far(i) < far(k))) k = i;
  }
  for (int i = 0; i < TRAIN_N; i++) {
    TrainS &o = s.train[i];
    if (slot[i] < 0) continue;
    const Train &t = train[slot[i]];
    const Run &r = run[t.run];
    o = {t.now.s, t.now.v, t.now.a, {t.door[0], t.door[1]}, (int16_t)slot[i], (int8_t)r.line, (int8_t)t.now.side, (int8_t)t.paint, 1};
    if (t.now.next >= 0 && metro::map().stop[t.now.next].s < t.now.s) o.ahead = -1;
  }
}
