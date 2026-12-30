// Street scenes: reactions, pastimes, skaters and buskers. Run from the repository root with
//   ./tools/run_game_test.sh tools/test_street_scenes.cpp --dev            every part
//   ./tools/run_game_test.sh tools/test_street_scenes.cpp --dev -- picture one part by its name
// Pictures go to linux/build/street-scenes/ as PPM; python3 tools/shot.py sheet <files> --out <png> makes them viewable.
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>
#include <map>

static const vec3 SQUARE{avX(A7) + 9, 1, stZ(43)}, SKATE_BLOCK{-10, 0, 10};  // Times Square, on the pavement

static void run(int ticks) {
  for (int i = 0; i < ticks; i++) game.tick(false);
}
// Stands the player at p at this hour, with the hour held, and has the crowd made anew around him.
static void place(vec3 p, float hour, float yaw = 0) {
  W.stream(p, {}, true);
  player.toFoot(onLand(p), yaw);
  gEnv.hour = hour;
  gEnv.rate = 0;
  life.me = {1e6f, 0, 1e6f};
}
template <class F>
static int count(F &&is) {
  int c = 0;
  for (const auto &n : life.folk()) c += n.on && is(n);
  return c;
}
static int people() {
  return count([](const Life::Npc &) { return true; });
}
[[maybe_unused]] static int inMode(int mode) {
  return count([&](const Life::Npc &n) { return n.mode == mode; });
}
[[maybe_unused]] static int inAct(int act) {
  return count([&](const Life::Npc &n) { return n.act == act; });
}
[[maybe_unused]] static int atSite(int kind) {
  return count([&](const Life::Npc &n) { return n.site >= 0 && n.site < (int)life.sites.size() && life.sites[n.site].kind == kind; });
}
// Heard by everybody on the next tick.
[[maybe_unused]] static void push(int type, vec3 p, float mag = 0, int who = -1, int by = -1) { gEvents.push(type, p, mag, who, by); }
// A picture of the scene as it stands after the last tick.
static void shot(const std::string &name, vec3 eye, vec3 at, int w = 1280, int h = 720) {
  const std::string dir = "linux/build/street-scenes";
  mkdir(dir.c_str(), 0755);
  mkdir((dir + "/batch1").c_str(), 0755);
  mkdir((dir + "/batch2").c_str(), 0755);
  W.stream(at, {}, true);
  game.shown = game.cur;
  View v;
  v.eye = eye;
  v.at = at;
  v.fov = .9f;
  for (int i = 0; i < 3; i++) game.renderWorld(v, 0, w, h, 1);
  glFinish();
  const std::string path = dir + "/" + name + ".ppm";
  const bool ok = linux_host::writePpmScreenshot(path, w, h);
  assert(ok && "run from the repository root");
  printf("  picture %s\n", path.c_str());
}

static double cpuUs() {
  timespec t{};
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
  return t.tv_sec * 1e6 + t.tv_nsec * 1e-3;
}
static double median(std::vector<double> v) {
  std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
  return v[v.size() / 2];
}
// The streets alone, traffic and people, so that step and draw of the crowd can be timed.
static void timed(const char *label, int ticks) {
  static Snap s;
  static Mesh m;
  View v;
  v.eye = hero.p + vec3{2, 5, 14};
  v.at = hero.p + vec3{-2, 1, -8};
  v.fov = .9f;
  R.resize(1280, 720);
  std::vector<double> step, draw, both;
  for (int i = 0; i < ticks; i++) {
    gTime += DT;
    gEvents.flip();
    traffic.step(DT, hero.p);
    cars.step(DT);
    double t = cpuUs();
    life.step(DT, hero.p, hero.v, false);
    const double a = cpuUs() - t;
    s.t = gTime;
    life.write(s);
    m.clear();
    MB b(&m);
    t = cpuUs();
    life.draw(b, s, v);
    const double d = cpuUs() - t;
    fx.step(s, DT);
    step.push_back(a);
    draw.push_back(d);
    both.push_back(a + d);
  }
  printf("  %s: median CPU per tick, life.step + life.draw %.0f us (step %.0f, draw %.0f)\n", label, median(both), median(step), median(draw));
}

static void healthy(const char *label) {
  printf("  %s: %d people, %zu sites, %d in scenes\n", label, people(), life.sites.size(), life.scenes());
  assert(people() > 10);
  assert(Game::fine(hero.p));
  for (const auto &n : life.folk()) assert(!n.on || (Game::fine(n.p) && Game::fine(n.v) && std::isfinite(n.yaw)));
  assert(life.scenes() <= Life::SCENE_MAX && life.rows() <= Life::ROW_MAX);
}
// The city as it was before the scenes: who is about and what he costs.
static void baseline() {
  const std::pair<const char *, vec3> spots[] = {{"times square", SQUARE}, {"skate block", SKATE_BLOCK}};
  for (auto &q : spots) {
    place(q.second, 14);
    run(1200);
    healthy(q.first);
    timed(q.first, 1200);
    healthy(q.first);
  }
}
static void picture() {
  place(SQUARE, 14);
  run(600);
  assert(people() > 10);
  shot("square", SQUARE + vec3{4, 6, 22}, SQUARE + vec3{-9, 1, -14});
}

// Car alarms of the parked cars. The made-up cars stand on the municipal airfield, where no traffic comes by.
static const vec3 APRON{-736, .2f, 365};

static uint32_t alarmGen(bool has) {
  static uint32_t k = 100000;  // far past the parking spaces of the city
  for (;;)
    if (const uint32_t g = Traffic::PARKED + ++k; (carAlarmSeconds(g) > 0) == has) return g;
}
static int kerbCar(int place_, bool has = true) {
  const int i = cars.spawn(VK_CAB, onLand(APRON + vec3{8.f, 0, -18.f + place_ * 6.f}), 0, VM_PARKED);
  assert(i >= 0);
  cars.v[i].gen = alarmGen(has);
  return i;
}
static bool lit(int i) { return cars.v[i].lights & Player::ALARM_LIGHTS; }
static int sounding() {
  int c = 0;
  for (const auto &a : player.alarms) c += a.id >= 0;
  return c;
}
static const Player::Alarm *alarmOf(int i) {
  for (const auto &a : player.alarms)
    if (a.id == i && a.gen == cars.v[i].gen) return &a;
  return nullptr;
}
static void knock(int i, float mag = 6) { push(EV_CRASH, cars.v[i].p, mag, i, DR_CIVIL); }
static void hush() {
  for (auto &a : player.alarms) Player::stopAlarm(a);
}

static void alarmChoice() {
  int with = 0;
  for (uint32_t i = 0; i < 10000; i++) {
    const float t = carAlarmSeconds(Traffic::PARKED + i);
    assert(t == carAlarmSeconds(Traffic::PARKED + i));
    assert(t == 0 || (t >= 9 && t <= 14));
    with += t > 0;
  }
  printf("  %d of 10000 parking spaces have a car with an alarm\n", with);
  assert(with > 3600 && with < 4400);
  const int i = kerbCar(0);
  Vehicle &c = cars.v[i];
  const Vehicle whole = c;
  assert(parkedStreetCar(c));
  auto refused = [&](void (*spoil)(Vehicle &)) {
    spoil(c);
    assert(!parkedStreetCar(c));
    knock(i);
    run(2);
    assert(!sounding() && !lit(i));
    c = whole;
  };
  refused([](Vehicle &v) { v.gen &= ~Traffic::PARKED; });
  refused([](Vehicle &v) { v.driver = DR_CIVIL; });
  refused([](Vehicle &v) { v.stolen = true; });
  refused([](Vehicle &v) { v.mission = true; });
  refused([](Vehicle &v) { v.wrecked = true; });
  refused([](Vehicle &v) { v.fireT = 1; });
  refused([](Vehicle &v) { v.kind = VK_BUS; });
  refused([](Vehicle &v) { v.kind = VK_BMX; });
  c = whole;
  knock(i, 2.5f);
  run(2);
  knock(i, 3);
  run(2);
  assert(!sounding() && !lit(i));  // a weak bump
  c.p.x += 100;
  knock(i);
  run(2);
  assert(!sounding());  // too far from the player to be heard
  c = whole;
  const int quiet = kerbCar(1, false);
  knock(quiet, 20);
  run(2);
  assert(!sounding() && !lit(quiet));
  cars.remove(i);
  cars.remove(quiet);
}
static void alarmRuns() {
  const int i = kerbCar(0);
  const float sec = carAlarmSeconds(cars.v[i].gen);
  knock(i, 3.5f);
  int ticks = 0, on = 0, off = 0;
  run(1);
  assert(sounding() == 1 && alarmOf(i));
  while (sounding()) {
    const int snap = game.cur.veh_[i].lights & Player::ALARM_LIGHTS;
    assert(snap == 0 || snap == Player::ALARM_LIGHTS);
    on += snap != 0;
    off += snap == 0;
    run(1);
    assert(++ticks < 20 * 120);
  }
  printf("  sounded %.2f s of %.2f, horn and lights on %.2f s, off %.2f s\n", ticks * DT, sec, on * DT, off * DT);
  assert(fabsf(ticks * DT - sec) < .05f);
  assert(on * DT > 3 && off * DT > 3);
  assert(!lit(i) && !(game.cur.veh_[i].lights & Player::ALARM_LIGHTS));
  run(120);
  assert(!lit(i));
  // a second time only extends
  knock(i);
  run(5 * 120);
  assert(alarmOf(i)->t < sec - 4.9f);
  knock(i);
  run(1);
  assert(sounding() == 1 && alarmOf(i)->t > sec - .02f);
  player.startAlarm(i, 2);
  assert(sounding() == 1 && alarmOf(i)->t > sec - .02f);
  // somebody takes the car, or it burns out
  for (bool wreck : {false, true}) {
    hush();
    player.startAlarm(i, 10);
    while (!lit(i)) run(1);
    cars.v[i].lights |= VL_HEAD;
    if (wreck)
      cars.v[i].wrecked = true, cars.v[i].fireT = 100;
    else
      cars.v[i].driver = DR_CIVIL;
    run(1);
    assert(!sounding() && !lit(i) && (cars.v[i].lights & VL_HEAD));
    cars.v[i].wrecked = false;
    cars.v[i].fireT = 0;
    cars.v[i].driver = DR_NONE;
    cars.v[i].lights = 0;
  }
  cars.remove(i);
}
static void alarmPool() {
  static_assert(Player::ALARM_N == 4, "");
  int c[5];
  for (int k = 0; k < 5; k++) c[k] = kerbCar(k);
  const float give[4] = {10, 8, 12, 11};
  for (int k = 0; k < 4; k++) player.startAlarm(c[k], give[k]);
  while (!lit(c[1])) run(1);
  player.startAlarm(c[4], 9);  // the one with the least time left gives way
  assert(sounding() == 4 && !alarmOf(c[1]) && !lit(c[1]) && alarmOf(c[4]));
  run(15 * 120);
  assert(!sounding());
  for (int k = 0; k < 5; k++) assert(!lit(c[k]));
  for (int round = 0; round < 2; round++) {  // all at once, then one after another
    for (int k = 0; k < 5; k++) {
      knock(c[k]);
      if (round) run(30);
    }
    int most = 0, taken = 0;
    for (int t = 0; t < 16 * 120; t++) {
      run(1);
      int n = 0;
      for (int k = 0; k < 5; k++) {
        n += lit(c[k]);
        assert(!lit(c[k]) || alarmOf(c[k]));
      }
      most = std::max(most, n);
      assert(sounding() <= 4);
      taken = std::max(taken, sounding());
    }
    printf("  five cars rammed %s: %d alarms taken, never more than %d lit\n", round ? "a quarter second apart" : "at once", taken, most);
    assert(taken == 4 && most <= 4 && !sounding());
    for (int k = 0; k < 5; k++) assert(!lit(c[k]));
  }
  for (int k = 0; k < 5; k++) cars.remove(c[k]);
}
static void alarmRemoved() {
  const int i = kerbCar(0);
  player.startAlarm(i, 10);
  while (!lit(i)) run(1);
  cars.remove(i);
  run(1);
  assert(!sounding());
  // the slot goes to another car before the next tick
  cars.v[i].on = true;
  player.startAlarm(i, 10);
  cars.remove(i);
  std::vector<int> filler;
  int n;
  while ((n = kerbCar(1 + (int)filler.size())) != i) filler.push_back(n);
  cars.v[n].lights = VL_HEAD | VL_LEFT;
  for (int t = 0; t < 2 * 120; t++) {
    run(1);
    assert(cars.v[n].lights == (VL_HEAD | VL_LEFT));
  }
  assert(!sounding());
  cars.remove(n);
  for (int f : filler) cars.remove(f);
}
static void alarmBreakIn() {
  const int i = kerbCar(2, false);  // a smashed window sets off any car
  Vehicle &c = cars.v[i];
  c.locked = true;
  const vec3 door = c.at({c.s().door.x, 0, -(c.s().half.z + .5f)});
  player.toFoot(onLand(door), 0);
  run(60);
  assert(player.nearVeh == i);
  game.in = Input();
  game.in.hit[K_ENTER] = true;
  game.tick(true);
  game.in = Input();
  int t = 0;
  while (!sounding()) {
    run(1);
    assert(++t < 10 * 120);
  }
  assert(sounding() == 1 && alarmOf(i) && alarmOf(i)->t > 13.9f && alarmOf(i)->t <= 14);
  bool horn = false;
  while (hero.veh != i) {
    horn |= (game.cur.veh_[i].lights & VL_HORN) != 0;
    run(1);
    assert(++t < 20 * 120);
  }
  run(2);
  assert(horn && !sounding() && !(c.lights & VL_HORN));
  printf("  break-in: 14 s alarm, ended when he took the wheel\n");
  place(APRON, 14);
  cars.remove(i);
}
// A real car driven into the side of a car the streets have parked.
static void alarmRammed() {
  place(SQUARE, 14);
  run(600);
  std::vector<int> spots;
  for (const auto &c : cars.v)
    if (parkedStreetCar(c) && carAlarmSeconds(c.gen) > 0 && len(flat(c.p - hero.p)) < 70) spots.push_back(c.id);
  printf("  %zu cars with an alarm at the kerb nearby\n", spots.size());
  for (int i : spots)
    for (float side : {1.f, -1.f}) {
      Vehicle &c = cars.v[i];
      if (!parkedStreetCar(c)) continue;
      hush();
      const vec3 from = c.right() * side;
      const vec3 p = c.p + from * (c.s().half.z + VEH[VK_CAB].half.x + 1.2f);
      const int r = cars.spawn(VK_CAB, p, atan2f(-from.z, -from.x), VM_SIM);
      assert(r >= 0);
      Vehicle &q = cars.v[r];
      q.v = q.fwd() * 12;
      for (float &w : q.wv) w = 12 / q.s().wheelR;
      int t = 0;
      float mag = 0;
      for (; t < 90 && !alarmOf(i); t++) {
        run(1);
        for (const Event &e : gEvents.now)
          if (e.type == EV_CRASH && e.who == i) mag = std::max(mag, e.mag);
      }
      if (!alarmOf(i)) {
        cars.remove(r);
        continue;
      }
      int sliding = 0, heard = 0;
      for (int k = 0; k < 120; k++) {
        const bool moving = c.mode == VM_SIM;
        run(1);
        sliding += moving;
        heard += moving && (game.cur.veh_[i].lights & VL_HORN);
      }
      printf("  rammed at %.1f m/s: alarm after %d ticks; in the next second it slid for %d ticks, horn on in %d of them\n", mag, t, sliding, heard);
      assert(mag > 3 && (!sliding || heard > 0 || sliding < 48));
      cars.remove(r);
      int lasted = 0;
      while (alarmOf(i)) {
        run(1);
        assert(++lasted < 16 * 120);
      }
      assert(!(cars.v[i].lights & Player::ALARM_LIGHTS));
      return;
    }
  assert(!"no parked car could be rammed");
}
static void alarms() {
  place(APRON, 14);
  run(240);
  hush();
  alarmChoice();
  alarmRuns();
  alarmPool();
  alarmRemoved();
  alarmBreakIn();
  alarmRammed();
  hush();
}

// ---- reactions: drivers, owners, helpers, dogs and vendors ----
struct TrafficTest {
  static Traffic::Agent *of(int car) {
    for (auto &a : traffic.ag)
      if (a.on && a.car == car) return &a;
    return nullptr;
  }
  static bool out(int car) {
    Traffic::Agent *a = of(car);
    return a && traffic.stepsOut(*a, true);
  }
  static void stayIn(float until = 1e9f) {
    for (auto &a : traffic.ag) a.calm = until;
  }
  static void stuck() {
    std::map<std::pair<int, int>, int> n;
    int k = 0;
    for (auto &a : traffic.ag)
      if (a.on && a.wait > 12) {
        n[{a.halt, a.st}]++;
        if (a.wait > 100 && k++ < 14)
          printf("      waits %.0f s: %s kind %d at %.0f %.0f, halt %d on lane %d, s %.1f of %.1f, link %d, st %d, v %.2f\n", a.wait, a.car >= 0 ? "car" : "far", a.kind, a.p.x, a.p.z, a.halt, a.plan[0], a.s, gMap.lane[a.plan[0]].len,
                 gMap.lane[a.plan[0]].link, a.st, a.v);
      }
    for (auto &q : n) printf("      %d halted by %d in state %d\n", q.second, q.first.first, q.first.second);
    for (auto &c : cars.v)
      if (c.on && c.mode == VM_SIM) printf("      loose car %d kind %d at %.0f %.0f driver %d health %.2f\n", c.id, c.kind, c.p.x, c.p.z, c.driver, c.health);
  }
  static bool place(int car) {
    const Traffic::Agent *a = of(car);
    return a && traffic.rowPlace(*a) && !gMap.lane[a->plan[0]].link;
  }
};
static const char *stageName(const Life::Npc &n) {
  static const char *const o[] = {"out", "go", "look", "woe", "talk", "back", "in", "kneel", "rise", "word", "fist"};
  if (n.rag >= 0) return "down";
  if (n.mode == Life::M_OWNER || n.mode == Life::M_HELP) return o[n.stage];
  return n.mode == Life::M_WALK ? "walk" : n.mode == Life::M_FLEE ? "flee" : n.mode == Life::M_FIGHT ? "fight" : n.mode == Life::M_CHASE ? "chase" : "other";
}
static bool sameLook(const Look &a, const Look &b) {
  return a.skin.x == b.skin.x && a.top.x == b.top.x && a.top.y == b.top.y && a.pants.x == b.pants.x && a.hair.x == b.hair.x && a.hairT == b.hairT && a.topT == b.topT &&
         a.fem == b.fem && a.scale == b.scale;
}
// Drivers of this very car: at the wheel, and on the street.
static int drivers(int car, uint32_t gen) {
  int c = cars.v[car].on && cars.v[car].gen == gen && cars.v[car].driver == DR_CIVIL;
  for (const auto &n : life.folk()) c += n.on && n.owns == car && n.ownGen == gen;
  return c;
}
// A car of the traffic on an ordinary street, near the player, with room behind it.
static int target(float R = 60) {
  int b = -1;
  float bd = R;
  for (auto &c : cars.v) {
    if (!c.on || c.mode != VM_RAIL || !TrafficTest::place(c.id) || len(c.v) > 5) continue;
    const float d = len(flat(c.p - hero.p));
    if (d > bd || Life::outSide(c) == 0) continue;
    const vec3 back = c.at({-c.s().half.x - 5, 0, 0});
    bool taken = false;
    for (auto &q : cars.v) taken |= q.on && q.id != c.id && len(flat(q.p - back)) < 5.4f;
    if (!taken && W.clear(c.p + vec3{0, 1, 0}, back + vec3{0, 1, 0})) bd = d, b = c.id;
  }
  return b;
}
static Rng tr{4711};
static int mine = -1;  // the player's car
static void giveBack() {
  if (mine >= 0) {
    if (hero.veh == mine) player.toFoot(Player::freeNear(cars.v[mine].at({0, 0, 3}), 1.5f), 0);
    cars.remove(mine);
  }
  mine = -1;
}
// The player drives into the back or, from the side, into the flank of a car.
static void ram(int car, float v, bool flank = false) {
  const Vehicle c = cars.v[car];
  const vec3 f = c.fwd();
  const vec3 dir = flank ? c.right() * -1.f : f, p = c.p - dir * ((flank ? c.s().half.z : c.s().half.x) + VEH[VK_SEDAN].half.x + .8f);
  giveBack();
  mine = cars.spawn(VK_SEDAN, p, atan2f(dir.z, dir.x), VM_SIM);
  assert(mine >= 0);
  Vehicle &m = cars.v[mine];
  hero.p = p;
  player.enter(mine);
  m.v = c.v + dir * v;
  for (float &w : m.wv) w = len(m.v) / m.s().wheelR;
}
static void tracer(int who, const char *tag) {
  static const char *was = nullptr;
  static int whom = -1;
  const auto &n = life.npc[who];
  const char *s = stageName(n);
  char far_[40] = "";
  if (n.owns >= 0) snprintf(far_, sizeof far_, ", %.1f m from his car", len(flat(n.p - cars.v[n.owns].p)));
  if (s != was || whom != who) printf("    %s %5.2f s: %s%s%s%s\n", tag, n.sceneT, s, far_, n.say && n.sayT > 0 ? ", " : "", n.say && n.sayT > 0 ? n.say : "");
  was = s;
  whom = who;
}
static vec3 beside(const vec3 a, float yaw, float dist, float h) { return a + yawDir(yaw) * dist + vec3{0, h, 0}; }
static bool shooting = false;  // pictures of the scenes
// From two sides at eye level, where neither walls nor cars nor people are in the way.
static void snap(const std::string &name, vec3 at, float yaw, float dist = 3.6f) {
  if (!shooting) return;
  auto blocked = [&](float a) {
    const vec3 e = beside(at, a, dist, 1.45f), to = at + vec3{0, 1, 0}, d = to - e;
    float bad = W.clear(e, to) ? 0 : 50;
    for (float t = 0; t < .8f; t += .1f)
      for (auto &c : cars.v)
        if (c.on) {
          const vec3 l = c.local(e + d * t), h = c.s().half;
          bad += fabsf(l.x) < h.x + .2f && fabsf(l.z) < h.z + .2f && l.y < 1.7f ? (t < .1f ? 30 : 2) : 0;
        }
    for (const auto &n : life.folk())
      if (n.on)
        for (float t = 0; t < .62f; t += .1f) bad += len(flat(n.p - e - d * t)) < .5f ? 3 : 0;
    return bad;
  };
  float first = yaw;
  for (int q = 0; q < 2; q++) {
    float best = 1e9f, a = yaw;
    for (int k = 0; k < 24; k++) {
      const float y = yaw + k * PI / 12, off = fabsf(wrapPi(y - first));
      if (q && off < 1) continue;
      const float b = blocked(y) + .01f * fabsf(wrapPi(y - yaw - (q ? 2.f : 0.f)));
      if (b < best) best = b, a = y;
    }
    if (!q) first = a;
    shot("batch1/" + name + (q ? "_b" : "_a"), beside(at, a, dist, 1.45f), at + vec3{0, .85f, 0});
  }
}
// The poses on their own, on the empty airfield: people of the square stand about there as models.
static void poses() {
  place(SQUARE, 14);
  run(600);
  std::vector<NpcS> cast;
  for (const NpcS &n : game.cur.npc)
    if (n.id >= 0 && !n.kit && n.pose == 0) cast.push_back(n);
  assert(cast.size() >= 8);
  shooting = true;
  place(APRON, 14);
  const int car = cars.spawn(VK_SEDAN, onLand(APRON + vec3{8, 0, 0}), 0, VM_PARKED);
  run(60);
  const Snap was = game.cur;
  struct Model {
    const char *name;
    int hold;
    float b, reach, h;
  };
  const Model models[] = {{"dent_bend", HD_DENT, 0, .55f, .62f}, {"dent_knees", HD_DENT, 1, .55f, .62f}, {"dent_squat", HD_DENT, 2, .55f, .62f}, {"what", HD_WHAT, 0, 1, .6f},
                          {"head", HD_HEAD, 0, 1, .6f},          {"fist", HD_FIST, 0, 1, .6f},           {"kneel", HD_KNEEL, 0, .62f, .20f},    {"kneel_high", HD_KNEEL, 0, .62f, .95f}};
  // feet and the right knee of somebody kneeling, on kerbs, slopes and stairs
  auto ground = [](vec3 at, vec3 centre) {
    W.stream(centre, {}, true);
    Rng q{99};
    float knee = 0, foot = 0, steep = 0;
    int c = 0, uneven = 0, bad = 0;
    NpcS n;
    n.id = 5;
    n.hold = HD_KNEEL;
    n.phone = 1;
    const Look L;
    for (int i = 0; i < 4000; i++) {
      n.p = centre + vec3{q.r(-40, 40), 0, q.r(-40, 40)};
      n.p.y = W.ground(n.p.x, n.p.z, at.y + 1.5f).y;
      n.yaw = q.r(-3, 3);
      n.pet = n.p + yawDir(n.yaw) * .62f + vec3{0, q.r(.1f, .9f), 0};
      const Skel sk = personSkel(n, L, game.cur);
      auto off = [&](vec3 j) { return j.y - W.ground(j.x, j.z, n.p.y + .45f).y; };
      const float dk = off(sk.j[J_KNR]) - .065f, df = std::max(fabsf(off(sk.j[J_SOL])), 0.f), rise = fabsf(W.ground(sk.j[J_KNR].x, sk.j[J_KNR].z, n.p.y + .45f).y - n.p.y);
      if (rise > .30f || fabsf(W.ground(sk.j[J_SOL].x, sk.j[J_SOL].z, n.p.y + .45f).y - n.p.y) > .30f) continue;  // no place to kneel
      c++;
      uneven += rise > .03f;
      steep = std::max(steep, rise);
      if (fabsf(dk) > .06f || df > .08f) {
        bad++;
        if (bad < 9) printf("    at %.2f %.2f %.2f yaw %.2f: knee %.3f off, ground there %.3f higher, foot %.3f\n", n.p.x, n.p.y, n.p.z, n.yaw, dk, W.ground(sk.j[J_KNR].x, sk.j[J_KNR].z, n.p.y + .45f).y - n.p.y, df);
        continue;
      }
      knee = std::max(knee, fabsf(dk)), foot = std::max(foot, df);
    }
    printf("  kneeling in %d places, %d uneven by up to %.2f m: knee at most %.3f m off the ground, front foot %.3f m, %d worse\n", c, uneven, steep, knee, foot, bad);
    assert(bad < c / 100);
  };
  ground(SQUARE, SQUARE);
  ground({500, 1, -1200}, {500, 1, -1200});
  W.stream(APRON, {}, true);
  int k = 0;
  for (const Model &m : models) {
    game.cur = was;
    const Vehicle &c = cars.v[car];
    const bool dent = m.hold == HD_DENT;
    NpcS n = cast[k++ % cast.size()];
    n.p = dent ? c.at({c.s().half.x + .55f, 0, .2f}) : APRON + vec3{-4, 0, 0};
    n.p = onLand(n.p);
    n.yaw = dent ? PI : 0;
    n.speed = n.gaze = n.react = n.cheer = n.talk = n.clap = 0;
    n.phone = 1;
    n.hold = (int8_t)m.hold;
    n.b = m.b;
    n.pet = n.p + yawDir(n.yaw) * m.reach + vec3{0, m.h, 0};
    game.cur.npc[60] = n;
    const float yaw = dent ? 0 : 0;
    for (int q = 0; q < 2; q++) shot(std::string("batch1/pose_") + m.name + (q ? "_b" : "_a"), beside(n.p, yaw + (q ? -.75f : 1.35f), 2.5f, 1.3f), n.p + vec3{0, .75f, 0}, 960, 720);
  }
  cars.remove(car);
}
static int hit(int tries, float speed, bool flank, uint32_t &gen, Look &look) {
  for (int k = 0; k < tries; k++) {
    int t = target();
    for (int i = 0; i < 40 && t < 0; i++) run(120), t = target();
    if (t < 0) {
      printf("  no target\n");
      run(120);
      continue;
    }
    gen = cars.v[t].gen;
    look = crewOf(cars.v[t]);
    ram(t, speed, flank);
    for (int i = 0; i < 6 * 120; i++) {
      run(1);
      hero.heat = 0;
      if (life.ownerOf(t, gen) >= 0) return t;
      if (!cars.v[t].on || cars.v[t].gen != gen) break;
    }
    {
      const Vehicle &c = cars.v[t];
      const Traffic::Agent *a = TrafficTest::of(t);
      printf("  no: car %d on %d same %d hitV %.2f blame %d health %.2f driver %d heat %.1f; agent %s, jam %.3f, calm %d, may %d, side %.0f, place %d\n", t, c.on, c.gen == gen,
             c.hitV, c.blame, c.health, c.driver, hero.heat, a ? a->st == Traffic::T_DRIVE ? "drives" : "stands" : "none", traffic.jam, life.calm(c.p), life.mayRow(c.p),
             Life::outSide(c), a ? TrafficTest::place(t) : -1);
    }
    hero.heat = 0;
  }
  assert(!"nobody ever got out");
  return -1;
}
// As place(), but with fresh traffic too: at the square it knots itself up after some minutes, see quiet().
static void anew(vec3 p, float hour) {
  place(SKATE_BLOCK + vec3{-300, 0, 0}, hour);
  run(2);
  place(p, hour);
}
static void rowPlayer(bool foot) {
  anew(SQUARE, 14);
  run(600);
  uint32_t gen = 0;
  Look look;
  const int t = hit(14, 9, false, gen, look);
  int o = life.ownerOf(t, gen);
  assert(sameLook(look, life.npc[o].look));
  printf("  hit at %.1f m/s, health %.2f; he gets out%s\n", cars.v[t].hitV, cars.v[t].health, foot ? ", the player gets out too" : "");
  if (foot) player.toFoot(Player::freeNear(cars.v[mine].at({0, 0, 2.2f}), 1.5f), 0);
  int ticks = 0, last = -1, seen = 0, held = 0;
  while ((o = life.ownerOf(t, gen)) >= 0) {
    const auto &n = life.npc[o];
    tracer(o, "driver");
    if (n.mode == Life::M_OWNER) {
      seen |= 1 << n.stage;
      const float at = n.stage == Life::SG_LOOK ? 2.2f : n.stage == Life::SG_WOE ? 1.2f : n.stage == Life::SG_TALK ? 3.2f : 99;
      if (n.stage != last && n.st > at) {
        last = n.stage;
        snap(std::string(foot ? "row_foot_" : "row_car_") + stageName(n), n.p, n.yaw + 1.1f);
      }
      if (n.stage == Life::SG_TALK && n.a > 0 && n.hold && n.phone > .9f && n.hold != held) {
        held = n.hold;
        printf("    hold %d, %.2f m from the player, facing %.2f off\n", n.hold, len(flat(n.p - hero.p)), wrapPi(n.yaw - Life::toYaw(hero.p - n.p)));
        snap(std::string(foot ? "row_foot_" : "row_car_") + "talk" + std::to_string(held), n.p, n.yaw + 1.1f);
      }
    }
    assert(drivers(t, gen) == 1);
    run(1);
    hero.heat = 0;
    assert(++ticks < 60 * 120);
  }
  assert(cars.v[t].on && cars.v[t].gen == gen && cars.v[t].driver == DR_CIVIL && drivers(t, gen) == 1);
  assert(sameLook(look, crewOf(cars.v[t])));
  const vec3 from = cars.v[t].p;
  giveBack();
  int moved_ = 0;
  while (cars.v[t].on && cars.v[t].gen == gen && len(cars.v[t].p - from) < 8 && moved_ < 60 * 120) run(1), moved_++;
  printf("  back at the wheel after %.1f s, 8 m further %.1f s later, door %.2f\n", ticks * DT, moved_ * DT, cars.v[t].door);
  assert(moved_ < 60 * 120);
  assert((seen & (1 << Life::SG_LOOK)) && (seen & (1 << Life::SG_BACK)));
}
// One car of the traffic runs into another. Returns the one in front, `back` the other.
static int pair(int &back, uint32_t &gf, uint32_t &gb, Look &lf, Look &lb) {
  for (int k = 0; k < 40; k++) {
    int t = target();
    for (int i = 0; i < 40 && t < 0; i++) run(120), t = target();
    int o = -1;
    for (auto &c : cars.v)
      if (t >= 0 && c.on && c.mode == VM_RAIL && c.id != t && c.kind != VK_BUS && VEH[c.kind].cls == VC_CAR && TrafficTest::place(c.id) && len(c.p - cars.v[t].p) > 9) o = c.id;
    if (o < 0) {
      run(120);
      continue;
    }
    Vehicle &a = cars.v[t], &b = cars.v[o];
    gf = a.gen, gb = b.gen;
    lf = crewOf(a), lb = crewOf(b);
    const vec3 f = a.fwd();
    b.p = a.p - f * (a.s().half.x + b.s().half.x + .6f);
    b.q = a.q;
    b.mode = VM_SIM;
    b.v = a.v + f * 9;
    b.w = {0, 0, 0};
    for (float &w : b.wv) w = len(b.v) / b.s().wheelR;
    back = o;
    for (int i = 0; i < 6 * 120; i++) {
      run(1);
      if (life.ownerOf(t, gf) >= 0 || life.ownerOf(o, gb) >= 0) return t;
    }
  }
  assert(!"no two drivers ever argued");
  return -1;
}
// What it costs to look for a way among the cars, once per walk.
static void ways() {
  anew(SQUARE, 14);
  run(600);
  std::vector<double> t;
  for (int k = 0; k < 400; k++) {
    Life::Npc n = life.npc[tr.i(NPC_N)];
    if (!n.on) continue;
    const vec3 to = n.p + yawDir(tr.r(-3, 3)) * tr.r(3, 40);
    const double t0 = cpuUs();
    const float rest = Life::wayTo(n, to);
    t.push_back(cpuUs() - t0);
    assert(rest >= 0 && n.wayN <= 8);
  }
  printf("  a way: median %.0f us, at most %.0f us\n", median(t), *std::max_element(t.begin(), t.end()));
}
static void rowTwo() {
  bool both = false;
  for (int k = 0; k < 6 && !both; k++) {
    anew(SQUARE, 14);
    run(400);
    int b = -1;
    uint32_t gf, gb;
    Look lf, lb;
    const int f = pair(b, gf, gb, lf, lb);
    printf("  two cars of the traffic, %.1f m/s\n", std::max(cars.v[f].hitV, cars.v[b].hitV));
    int ticks = 0, shots = 0, talks = 0;
    for (;; run(1)) {
      const int i = life.ownerOf(f, gf), j = life.ownerOf(b, gb);
      if (i >= 0) tracer(i, "front"), assert(sameLook(lf, life.npc[i].look));
      if (j >= 0 && i < 0) tracer(j, "back"), assert(sameLook(lb, life.npc[j].look));
      assert((!cars.v[f].on || cars.v[f].gen != gf || drivers(f, gf) == 1) && (!cars.v[b].on || cars.v[b].gen != gb || drivers(b, gb) == 1));
      if (i < 0 && j < 0) break;
      if (i >= 0 && j >= 0) {
        const auto &m = life.npc[i], &n = life.npc[j];
        if (m.mode == Life::M_OWNER && n.mode == Life::M_OWNER && m.stage == Life::SG_TALK && n.stage == Life::SG_TALK && m.a > 0 && n.a > 0) {
          both = true;
          if (talks > 240) assert(len(flat(m.p - n.p)) > .8f);
          if (++talks == 1) printf("    face to face, %.2f m apart\n", len(m.p - n.p));
          if (talks == 120 || talks == 420) snap(std::string("row_two_") + (shots++ ? "late" : "early"), (m.p + n.p) * .5f, Life::toYaw(m.p - n.p) + .9f, 3.4f);
        }
      }
      assert(++ticks < 70 * 120);
    }
    printf("  over after %.1f s, they argued %.1f s\n", ticks * DT, talks * DT);
    if (cars.v[f].on && cars.v[f].gen == gf && cars.v[f].driver == DR_CIVIL) assert(sameLook(lf, crewOf(cars.v[f])));
    if (cars.v[b].on && cars.v[b].gen == gb && cars.v[b].driver == DR_CIVIL) assert(sameLook(lb, crewOf(cars.v[b])));
  }
  assert(both);
}
// Something comes between: 0 he is floored and gets up again, 1 he is dead, 2 the player takes the car, 3 the player is gone, 4 shots.
static void rowSpoilt(int how) {
  static const char *const what[] = {"floored", "killed", "robbed", "left alone", "shot at"};
  anew(SQUARE, 14);
  run(600);
  uint32_t gen = 0;
  Look look;
  const int t = hit(20, 9, false, gen, look);
  for (int i = 0; i < 5 * 120; i++) run(1), hero.heat = 0;  // no police in this
  int o = life.ownerOf(t, gen);
  if (o < 0 || life.npc[o].mode != Life::M_OWNER) return rowSpoilt(how);
  const int id = life.npc[o].id;
  const vec3 p = life.npc[o].p, away = norm(flat(p - cars.v[t].p));
  printf("  the owner, %s, is %s\n", stageName(life.npc[o]), what[how]);
  giveBack();
  if (how != 2) player.toFoot(onLand(SQUARE), 0);  // out of the traffic's way
  if (how < 2) life.hit(o, p + vec3{0, 1.1f, 0}, away * 3.4f + vec3{0, .5f, 0}, how ? 3.f : .2f);
  if (how == 2) player.toFoot(cars.v[t].at({0, 0, 1.6f}), 0), run(1), player.enter(t);
  if (how == 3) place(SQUARE + vec3{0, 0, 210}, 14);
  int chased = 0, ticks = 0, back = -1, fetched = 0;
  Vehicle last = cars.v[t];
  for (; ticks < 75 * 120; ticks++) {
    if (how == 4 && ticks % 120 == 0 && ticks < 500) push(EV_SHOT, p + vec3{4, 1, 0}, 1, -1, DR_CIVIL);
    run(1);
    hero.heat = 0;
    o = life.ownerOf(t, gen);
    if (o >= 0) tracer(o, "owner");
    static int lost = 0;
    if (!ticks) lost = 0;
    if (cars.v[t].on && cars.v[t].gen == gen) {
      const Vehicle &c = cars.v[t];
      if (o < 0 && !lost++) printf("    nobody's car now, driver %d, %.1f s\n", c.driver, ticks * DT);
      last = c;
    } else if (last.on)
      printf("    gone after %.1f s: driver %d, %.1f m from the player, seen %d, abandoned %d; player dead %d mode %d at %.0f %.0f\n", ticks * DT, last.driver, len(last.p - hero.p), life.seen(last.p), last.abandoned, hero.dead, hero.mode, hero.p.x, hero.p.z), last.on = false;
    if (cars.v[t].on && cars.v[t].gen == gen) {
      assert(drivers(t, gen) <= 1);
      if (how != 1 && how != 2 && cars.v[t].driver == DR_CIVIL && back < 0) {
        assert(o < 0);
        back = ticks;
        fetched = !sameLook(look, crewOf(cars.v[t]));
        break;
      }
    }
    for (const auto &n : life.folk()) chased += n.on && n.id == id && n.mode == Life::M_CHASE;
    if (how == 2 && chased) break;
    if (how == 1 && o >= 0) assert(life.npc[o].hp <= 0 || life.npc[o].id != id);  // later somebody else takes it away
  }
  const bool there = cars.v[t].on && cars.v[t].gen == gen;
  printf("  %.1f s later: car %s, driver %d, chased %d, owner %d\n", ticks * DT, there ? "there" : "gone", there ? cars.v[t].driver : -9, chased, life.ownerOf(t, gen));
  if (how == 0) assert(back >= 0 && !fetched);
  if (how == 1) assert((o = life.ownerOf(t, gen)) < 0 || life.npc[o].id != id);
  if (how == 2) assert(chased && life.ownerOf(t, gen) < 0);
  if (how == 3) assert(!there || back >= 0);
  if (how == 4) assert(back >= 0 && !fetched);
  if (hero.veh == t) mine = t;
  giveBack();
}
static float pace() {  // mean speed of the traffic
  float v = 0;
  int c = 0;
  for (auto &q : cars.v)
    if (q.on && q.driver == DR_CIVIL && (q.mode == VM_RAIL || q.mode == VM_SIM)) v += len(q.v), c++;
  return c ? v / c : 0;
}
static float meanPace(int sec) {
  float s = 0;
  for (int i = 0; i < sec; i++) run(120), s += pace();
  return s / sec;
}
// 45 collisions around the square. stay: everybody keeps his seat, to compare the traffic. Returns its mean speed in the end.
static float rowMany(bool stay) {
  anew(SQUARE, 14);
  run(1200);
  const float before = meanPace(40);
  vec3 home0 = SQUARE;
  int idle = 0, crashes = 0, floored = 0, rowsMost = 0, scenesMost = 0, out = 0, ran = 0, home = 0, longest = 0;
  std::map<int, int> age;
  std::map<int, Life::Npc> was;
  std::map<int, std::pair<int, uint32_t>> car;
  auto watch = [&](int ticks) {
    for (int i = 0; i < ticks; i++) {
      if (stay) TrafficTest::stayIn();
      run(1);
      hero.heat = 0;
      rowsMost = std::max(rowsMost, life.rows());
      scenesMost = std::max(scenesMost, life.scenes());
      int rows = life.rows();
      for (const auto &n : life.folk()) rows -= n.on && n.role == Life::RO_DRIVER && n.mode == Life::M_OWNER && n.stage >= Life::SG_BACK;  // those who come back from running or a fight
      if (rows > Life::ROW_MAX || life.scenes() > Life::SCENE_MAX) printf("    %d rows, %d in scenes\n", rows, life.scenes());
      assert(rows <= Life::ROW_MAX && life.scenes() <= Life::SCENE_MAX);
      std::map<int, int> now;
      for (const auto &n : life.folk()) {
        if (!n.on || n.role != Life::RO_DRIVER) continue;
        assert(n.owns >= 0 && drivers(n.owns, n.ownGen) <= 1);
        now[n.id] = age.count(n.id) ? age[n.id] + 1 : 1;
        if (!age.count(n.id)) out++, car[n.id] = {n.owns, n.ownGen};
        longest = std::max(longest, now[n.id]);
        floored += n.rag >= 0 && was.count(n.id) && was[n.id].rag < 0;
        was[n.id] = n;
        if (now[n.id] == 60 * 120) printf("    after 60 s %s %s, %.1f m from his car, hp %.2f\n", n.keeps ? "still" : "with a wreck", stageName(n), len(n.p - cars.v[n.owns].p), n.hp);
        assert(now[n.id] < 95 * 120);
      }
      for (auto &q : age)
        if (!now.count(q.first)) {
          const auto c = car[q.first];
          const bool there = cars.v[c.first].on && cars.v[c.first].gen == c.second;
          there && cars.v[c.first].driver == DR_CIVIL ? home++ : ran++;
          const auto &w = was[q.first];
          const Vehicle &v = cars.v[c.first];
          if (shooting) printf("      %d after %4.1f s: %s, was %s for %.1f s, %.1f m from it, %.0f m from the player, hp %.2f, tries %d; car %s driver %d health %.2f fire %.1f\n", q.first, q.second * DT,
                 there && v.driver == DR_CIVIL ? "home" : "not", stageName(w), w.st, len(w.p - v.p), len(w.p - hero.p), w.hp, w.tries, there ? "there" : "gone", v.driver, v.health, v.fireT);
        }
      age = now;
    }
  };
  int spot = 0;
  while (crashes < 45) {
    if (const int s = crashes / 9; s != spot) {  // the queues at the square grow by themselves, see quiet()
      giveBack();
      watch(30 * 120);
      home0 = SQUARE + vec3{0, 0, s % 2 ? 330.f : 0.f};
      place(home0, 14);
      run(5 * 120);
      spot = s;
    }
    if (stay) TrafficTest::stayIn(0);
    const int t = target(50);
    if (t < 0) {
      assert(++idle < 400);
      watch(120);
      continue;
    }
    ram(t, tr.r(3, 14), tr.chance(.4f));
    crashes++;
    watch((int)(tr.r(2, 14) * 120));  // sometimes he stays, sometimes he makes off
    giveBack();
    player.toFoot(onLand(home0), 0);
    watch(120);
    if (crashes % 9 == 0) printf("    %d collisions: %d out, %d back at the wheel, %d not, jam %.3f\n", crashes, out, home, ran, traffic.jam);
  }
  giveBack();
  anew(SQUARE, 14);
  watch(60 * 120);
  const float after = meanPace(90);
  printf("  %d collisions: %d drivers got out, %d drove on, %d did not, %d were knocked down; at most %d rows, %d in scenes; the longest %.0f s; traffic %.2f m/s before, %.2f after\n", crashes, out, home, ran, floored, rowsMost,
         scenesMost, longest * DT, before, after);
  assert(age.empty() && (stay ? out < 8 : out > 20 && home > out * 3 / 4));
  return after;
}
static void rows() {
  const float v = rowMany(false), w = rowMany(true);
  printf("  traffic afterwards %.2f m/s, %.2f m/s when nobody gets out\n", v, w);
  assert(v > w * .7f);
}
// For comparison: how the traffic does over ten minutes without any of this. argv[2] "ram": with collisions after which everybody stays in his car.
static bool ramming = false;
static void quiet() {
  place(SQUARE, 14);
  run(1200);
  for (int k = 0; k < 60; k++) {
    if (ramming && k < 45) {
      TrafficTest::stayIn(0);
      const int t = target(50);
      TrafficTest::stayIn();
      if (t >= 0) ram(t, tr.r(3, 14), tr.chance(.4f));
    }
    for (int i = 0; i < 10 * 120; i++) {
      TrafficTest::stayIn();
      run(1);
      hero.heat = 0;
      if (i == 8 * 120) giveBack(), player.toFoot(onLand(SQUARE), 0);
    }
    if (k % 6 == 5) printf("  %d s: jam %.3f, pace %.2f\n", (k + 1) * 10, traffic.jam, pace());
  }
  TrafficTest::stuck();
}
static void row() {
  ways();
  rowPlayer(false);
  rowPlayer(true);
  rowTwo();
  for (int how = 0; how < 5; how++) rowSpoilt(how);
}

// ---- owners of parked cars ----
static void owner() {
  int asked = 0, came = 0, loud = 0, loudCame = 0;
  static const float hours[] = {13, 15, 17};
  for (float h : hours) {
    place(SQUARE, h);
    run(900);
    for (auto &c : cars.v)
      if (parkedStreetCar(c) && Life::private_(c) && len(c.p - hero.p) < 45)
        for (int k = 0; k < 40; k++) {
          const auto keep = std::vector<Life::Npc>(life.npc, life.npc + NPC_N);
          life.kerbT = -99;
          const bool l = k & 1;
          life.rammed(c.id, 6, l);
          const bool got = life.ownerOf(c.id, c.gen) >= 0;
          (l ? loud : asked)++;
          (l ? loudCame : came) += got;
          std::copy(keep.begin(), keep.end(), life.npc);
        }
  }
  printf("  rammed: the owner came in %d of %d cases, with an alarm in %d of %d\n", came, asked, loudCame, loud);
  int seen = 0;
  for (int k = 0; k < 30 && seen < 2; k++) {
    const vec3 spot = k & 1 ? SQUARE : SQUARE + vec3{0, 0, -90};
    place(spot, 14);
    run(700);
    int t = -1;
    float bd = 45;
    for (auto &c : cars.v)
      if (parkedStreetCar(c) && Life::private_(c) && len(c.p - hero.p) < bd) bd = len(c.p - hero.p), t = c.id;
    if (t < 0) continue;
    const uint32_t gen = cars.v[t].gen;
    ram(t, 9);
    run(60);
    int o = life.ownerOf(t, gen);
    if (o < 0) {
      life.kerbT = -99;
      o = life.claim(t);
    }
    giveBack();
    if (o < 0) continue;
    player.toFoot(onLand(seen ? spot : Player::freeNear(cars.v[t].at({0, 0, 3}), 1.5f)), 0);  // the culprit is off
    const int id = life.npc[o].id;
    int ticks = 0, last = -1;
    Life::Npc old;
    for (; life.ownerOf(t, gen) == o && life.npc[o].id == id; ticks++) {
      const auto &n = life.npc[o];
      old = n;
      tracer(o, "owner");
      if (hero.dead) break;
      if (n.stage != last && n.st > (n.stage == Life::SG_OUT ? .6f : n.stage == Life::SG_TALK ? 3.2f : 1.5f)) last = n.stage, snap(std::string("owner") + char('1' + seen) + "_" + stageName(n), n.p, n.yaw + 1.1f);
      run(1);
      assert(ticks < 60 * 120);
    }
    if (life.npc[o].id != id) printf("  another one now: he was %s for %.2f s, %.1f m from the player, hp %.1f\n", stageName(old), old.st, len(old.p - hero.p), old.hp);
    printf("  walked on after %.1f s, now %s; his car %s, fire %.1f, driver %d, danger %.0f m away %.1f s ago\n", ticks * DT, stageName(life.npc[o]), !cars.v[t].on || cars.v[t].gen != gen ? "gone" : cars.v[t].wrecked ? "wrecked" : "there",
           cars.v[t].fireT, cars.v[t].driver, len(life.dangerP - life.npc[o].p), gTime - life.dangerT);
    if (cars.v[t].gen == gen && cars.v[t].on && !cars.v[t].wrecked && cars.v[t].fireT <= 0 && gTime - life.dangerT > 12) assert(ticks > 8 * 120 || life.npc[o].id != id);  // unless the crowd has let him go, out of sight
    assert(cars.v[t].driver == DR_NONE || cars.v[t].gen != gen);
    seen++;
  }
  assert(seen == 2);
}

// ---- helpers ----
static int victim() {  // somebody whom others can reach
  int b = -1, most = 0;
  for (int i = 0; i < NPC_N; i++) {
    const auto &n = life.npc[i];
    if (!life.idle(n) || n.mode != Life::M_WALK || len(n.p - hero.p) > 40) continue;
    int near_ = 0;
    for (const auto &m : life.folk()) near_ += life.idle(m) && m.guts >= .45f && len(m.p - n.p) < 11 && len(m.p - n.p) > 1.5f;
    if (near_ > most) most = near_, b = i;
  }
  return b;
}
static void helper() {
  int fallen = 0, came = 0, most = 0, risen = 0;
  for (int k = 0; k < 24; k++) {
    const bool dead = k % 6 == 5;
    if (k % 6 == 0) place(k % 12 ? SQUARE : SQUARE + vec3{0, 0, 60}, 14), run(700);
    run(240);
    hero.heat = 0;
    const int v = victim();
    if (v < 0) continue;
    auto &o = life.npc[v];
    const int id = o.id;
    o.hp = 1;
    life.hit(v, o.p + vec3{0, 1.2f, 0}, yawDir(o.yaw + tr.r(-3, 3)) * 3.2f + vec3{0, .6f, 0}, dead ? 2.f : .3f);
    fallen++;
    int h = -1, last = -1, ticks = 0;
    float kneeling = 0;
    for (; ticks < 45 * 120; ticks++) {
      run(1);
      hero.heat = 0;
      if (h < 0 && o.role == Life::RO_HELPED) {
        h = o.foe;
        came++;
        printf("  %s: somebody comes from %.1f m, %.1f s after the fall\n", dead ? "dead" : "down", len(life.npc[h].p - o.p), ticks * DT);
      }
      most = std::max(most, life.players(Life::RO_HELPER));
      assert(life.players(Life::RO_HELPER) <= Life::HELP_MAX);
      if (h < 0) {
        if (ticks > 8 * 120) break;
        continue;
      }
      const auto &n = life.npc[h];
      if (k < 8) tracer(h, "helper");
      if (n.role != Life::RO_HELPER) break;
      kneeling += n.stage == Life::SG_KNEEL ? DT : 0;
      if (n.stage != last && n.st > (n.stage == Life::SG_KNEEL ? 1.3f : n.stage == Life::SG_RISE ? .8f : 1.1f)) {
        last = n.stage;
        if (n.stage >= Life::SG_KNEEL && k < 6) {
          printf("    %s: %.2f m between them, the other %s\n", stageName(n), len(flat(n.p - o.p)), stageName(o));
          snap(std::string("help") + char('0' + k) + "_" + stageName(n), lerp(n.p, o.p, .4f), n.yaw + 1.2f, 3.f);
        }
      }
    }
    if (h < 0) continue;
    risen += o.on && o.id == id && o.rag < 0 && o.hp > 0;
    printf("  %s: over after %.1f s, knelt %.1f s\n", dead ? "dead" : "down", ticks * DT, kneeling);
    assert(ticks < 45 * 120);
    run(2);
    assert(life.npc[h].role == Life::RO_NONE && (o.id != id || o.role == Life::RO_NONE || life.npc[o.foe].foe == v));
  }
  printf("  %d fell, %d were helped, %d of them stood again, at most %d helpers at once\n", fallen, came, risen, most);
  assert(came >= 5 && risen > 0);
  // not while there is shooting
  place(SQUARE, 14);
  run(700);
  int v = victim();
  assert(v >= 0);
  life.hit(v, life.npc[v].p + vec3{0, 1.2f, 0}, yawDir(1) * 3 + vec3{0, .6f, 0}, .3f);
  push(EV_SHOT, life.npc[v].p + vec3{3, 1, 0}, 1, -1, DR_PLAYER);
  for (int i = 0; i < 6 * 120; i++) run(1), assert(!life.players(Life::RO_HELPER));
}

// ---- dogs ----
static void dog() {
  int passes = 0, barks = 0, pictures = 0, missed = 0;
  float tight = 0;
  for (int k = 0; k < 14; k++) {
    if (k % 7 == 0) place(SQUARE + vec3{0, 0, k * 9.f}, 14), run(700);
    int b = -1;
    float bd = 40;
    for (int i = 0; i < NPC_N; i++) {
      const auto &n = life.npc[i];
      const float d = len(n.p - hero.p);
      if (life.idle(n) && n.mode == Life::M_WALK && n.mate < 0 && n.link >= 0 && d < bd) bd = d, b = i;
    }
    if (b < 0) continue;
    auto &n = life.npc[b];
    n.kit = KT_DOG;  // as populate() gives him one
    n.look.bag = n.look.hold = 0;
    n.lk = gWardrobe.put(n.look);
    n.pet = n.p + n.dir * .8f;
    n.petYaw = n.yaw;
    n.want = 1.1f;
    const int id = n.id;
    run(240);
    if (!n.on || n.id != id) continue;
    // past it, a metre and a half to the side
    const vec3 s = Life::side(n.dir);
    player.toFoot(onLand(n.pet + s * 1.6f - n.dir * 6.f), Life::toYaw(n.dir));
    player.toBoard();
    passes++;
    bool said = false;
    float nearest = 99;
    int tugs = 0;
    for (int t = 0; t < 5 * 120; t++) {
      if (t < 260 && hero.mode == PM_BOARD) sk8.vel = n.dir * 4.f + vec3{0, sk8.vel.y, 0};
      run(1);
      if (!n.on || n.id != id) break;
      if (n.bark > 0 && !said) said = true, barks++;
      if (hero.mode == PM_BOARD) nearest = std::min(nearest, len(hero.p - n.pet));
      tugs += n.hold == HD_TUG;
      if (n.bark > 0) {
        assert(len(flat(n.pet - n.p)) < 1.85f);
        tight = std::max(tight, len(flat(n.pet - n.p)));
      }
      if (tugs == 60 && pictures < 3) {
        pictures++;
        printf("    dog %.2f m from him, size %.2f, player %.1f m away, \"%s\"\n", len(flat(n.pet - n.p)), petSize(n.id), len(hero.p - n.pet), n.say ? n.say : "");
        snap(std::string("dog") + char('0' + pictures), lerp(n.p, n.pet, .5f), n.yaw + 1.4f, 3.f);
      }
    }
    if (said != Life::dogMinds(n)) printf("    no bark: on %d mode %d stun %.1f, nearest pass %.1f m\n", n.on && n.id == id, n.mode, n.stun, nearest);
    assert(!said || Life::dogMinds(n) || n.id != id);
    missed += !said && Life::dogMinds(n) && n.on && n.id == id && nearest < 3;
    player.toFoot(onLand(hero.p), 0);
    run(120);
    if (n.on && n.id == id) assert(n.hold != HD_TUG || n.bark > 0 || n.phone > 0);
  }
  printf("  %d passes, %d dogs barked, leash up to %.2f m\n", passes, barks, tight);
  assert(passes > 7 && missed <= 1 && barks >= passes / 4 && barks < passes);
}

// ---- vendors ----
static int seller(int &prop) {
  for (int i = 0; i < NPC_N; i++) {
    const auto &n = life.npc[i];
    if (!n.on || !n.vendor || n.mode != Life::M_STAND || n.role) continue;
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE && t->dist(n.home) < 2)
        for (int k = t->prop0; k < t->prop0 + t->nprop; k++)
          if ((W.props[k].kind == PR_HOTDOG || W.props[k].kind == PR_CART) && !W.props[k].broken && len(W.props[k].p - n.home) < 1.6f) {
            prop = k;
            return i;
          }
  }
  return -1;
}
// The player really drives into the stands, from whichever side there is room.
static void vendorRammed() {
  int hits[2] = {}, minded[2] = {}, broken[2] = {};
  static const vec3 at[] = {SQUARE, SQUARE + vec3{0, 0, 150}, SQUARE + vec3{0, 0, -160}, SQUARE + vec3{0, 0, 300}, SQUARE + vec3{250, 0, 0}, {60, 1, -200}};
  for (int k = 0; k < 18; k++) {
    place(at[k % 6], 13);
    run(600);
    int prop = -1, i = seller(prop);
    if (i < 0) continue;
    const vec3 h = life.npc[i].home;
    place(Player::freeNear(h + vec3{6, 0, 6}, 1.5f), 13);
    run(600);
    if ((i = seller(prop)) < 0 || len(life.npc[i].home - h) > 1) continue;
    const Prop q = W.props[prop];
    const float v = k < 6 ? 5 : k < 12 ? 9 : 14;
    vec3 dir;
    for (float a = 0; a < 6.2f && len(dir) < .5f; a += .3f) {
      const vec3 d = yawDir(a), from = q.p - d * 6.5f;
      bool ok = dot(d, norm(flat(q.p - h))) < .4f && fabsf(W.ground(from.x, from.z, q.p.y + 1).y - q.p.y) < .25f;
      for (float t = 2.4f; t < 8 && ok; t += .6f)
        for (float w : {-.9f, 0.f, .9f}) ok = ok && Life::roomAt(q.p - d * t + Life::side(d) * w, .1f);
      if (ok) dir = d;
    }
    if (len(dir) < .5f) {
      printf("  no way to a %s\n", q.kind == PR_CART ? "coffee cart" : "hot dog stand");
      continue;
    }
    const vec3 p = onLand(q.p - dir * 5);
    mine = cars.spawn(VK_SEDAN, p, atan2f(dir.z, dir.x), VM_SIM);
    player.enter(mine);
    Vehicle &m = cars.v[mine];
    m.v = dir * v;
    for (float &w : m.wv) w = v / m.s().wheelR;
    const int id = life.npc[i].id, kind = q.kind == PR_CART;
    bool did = false;
    float hard = 0;
    for (int t = 0; t < 3 * 120; t++) {
      run(1);
      hero.heat = 0;
      hard = std::max(hard, m.hitV);
      did |= life.npc[i].id == id && life.npc[i].role == Life::RO_VENDOR;
    }
    hits[kind]++;
    minded[kind] += did;
    broken[kind] += W.props[prop].broken;
    printf("  into a %s at %.0f m/s: hit %.1f, broken %d, he %s\n", kind ? "coffee cart" : "hot dog stand", v, hard, W.props[prop].broken, did ? stageName(life.npc[i]) : "does nothing");
    giveBack();
  }
  for (int k = 0; k < 2; k++) printf("  %s: %d rammed, %d broken, %d vendors minded\n", k ? "coffee carts" : "hot dog stands", hits[k], broken[k], minded[k]);
  assert(hits[0] + hits[1] > 3 && minded[0] + minded[1] >= hits[0] + hits[1] - 2);
}
static void vendor() {
  vendorRammed();
  for (int how = 0; how < 3; how++) {  // bumped, knocked over, blown up
    static const char *const what[] = {"bumped", "knocked over", "blown up"};
    int i = -1, prop = -1;
    static const vec3 at[] = {SQUARE, SQUARE + vec3{0, 0, 150}, SQUARE + vec3{0, 0, -160}, SQUARE + vec3{0, 0, 300}, SQUARE + vec3{250, 0, 0}, {0, 1, 0}, {60, 1, -200}};
    for (int k = how; k < 7 + how && i < 0; k++) {
      place(at[k % 7], 13);
      run(700);
      i = seller(prop);
      if (i < 0) continue;
      place(Player::freeNear(life.npc[i].home + vec3{4, 0, 4}, 1.5f), 13);
      run(600);
      i = seller(prop);
      if (i >= 0 && len(life.npc[i].p - hero.p) > 9) i = -1;
    }
    assert(i >= 0);
    auto &n = life.npc[i];
    const int id = n.id;
    const vec3 home = n.home;
    const Prop q = W.props[prop];
    printf("  his %s is %s\n", q.kind == PR_CART ? "cart" : "hot dog stand", what[how]);
    snap(std::string("vendor") + char('0' + how) + "_before", n.p, n.yaw + .7f, 3.4f);
    if (how == 0) {
      int car = -1;
      for (auto &c : cars.v)
        if (c.on && c.driver == DR_CIVIL) car = c.id;
      assert(car >= 0);
      push(EV_CRASH, home + vec3{.8f, .5f, 0}, 3, car, DR_CIVIL);
    } else
      topple(prop, q.p + vec3{0, .6f, 0}, {1, 0, 0}, how == 1 ? 7.f : 16.f, {7, 0, 0}, DR_PLAYER);
    int last = -1, ticks = 0, fled = 0;
    float far = 0;
    run(1);
    if (how == 0 && n.role != Life::RO_VENDOR) printf("  no reaction: id %d was %d, role %d mode %d barkCd %.1f rag %d dread %.1f\n", n.id, id, n.role, n.mode, n.barkCd, n.rag, n.dread);
    assert(how == 0 ? n.role == Life::RO_VENDOR : !n.vendor);
    for (; ticks < 70 * 120; ticks++) {
      if (!n.on || n.id != id) break;
      tracer(i, "vendor");
      fled += n.mode == Life::M_FLEE || n.dread > 0 || n.rag >= 0;
      far = std::max(far, len(n.p - home));
      if (how) {
        assert(n.act != Life::AC_VEND && (n.hold != HD_TONGS || (ticks < 80 && n.phone < 1.01f - ticks * .012f)));  // the tongs sink with his arm
        for (const auto &m : life.folk()) assert(!m.on || m.site < 0 || life.sites[m.site].kind != Life::ST_VEND || len(life.sites[m.site].p - home) > 2);
      }
      if (n.mode == Life::M_OWNER && n.stage != last && n.st > 1.4f) {
        last = n.stage;
        snap(std::string("vendor") + char('0' + how) + "_" + stageName(n), n.p, n.yaw + .7f, 3.4f);
      }
      if (n.role != Life::RO_VENDOR && !fled) break;
      if (n.role != Life::RO_VENDOR && n.mode == Life::M_WALK) break;
      run(1);
      hero.heat = 0;
    }
    printf("  %.1f s later: %s, serving %d, fled %.1f s, %.1f m off\n", ticks * DT, n.on && n.id == id ? stageName(n) : "gone", n.on && n.vendor, fled * DT, far);
    assert(ticks < 70 * 120);
    if (how == 0) {
      run(120);
      assert(n.vendor && n.mode == Life::M_STAND && n.act == Life::AC_VEND);
    } else {
      run(30 * 120);
      for (const auto &m : life.folk()) assert(!m.on || !m.vendor || len(m.home - home) > 1.6f);  // nobody sells sausages out of thin air
    }
  }
}

// ---- pastimes: anglers, chess, pigeon feeders, stretching, tai chi ----
static const vec3 PROMENADE{westShoreX(-350) + 9, .14f, -350}, LANDING{1079, .14f, -2277.6f}, TABLES{484, 3.5f, -1036.2f}, LAWN{588, .2f, -928};
static const NpcS &shownAs(int i) { return game.cur.npc[i]; }
static Skel skelOf(int i) { return personSkel(shownAs(i), life.npc[i].look, game.cur); }
static int leftThings() {
  int c = 0;
  for (const auto &o : life.left_) c += o.hold != HD_NONE;
  return c;
}
// Nobody keeps a rod or a chess pose who is not at it any more, and nobody in a pastime is anywhere he should not be.
static void tidy() {
  static const int hold[] = {HD_ROD, HD_CHESS, HD_CRUMBS, HD_STRETCH, HD_TAICHI};
  assert(life.scenes() <= Life::SCENE_MAX);
  for (int i = 0; i < NPC_N; i++) {
    const auto &n = life.npc[i];
    if (!n.on) continue;
    assert(Game::fine(n.p) && Game::fine(n.v) && std::isfinite(n.yaw) && std::isfinite(n.petPh) && Game::fine(n.pet));
    const bool held = std::find(hold, hold + 5, n.hold) != hold + 5, ran = n.mode == Life::M_FLEE || n.mode == Life::M_COWER || n.mode == Life::M_HANDS || n.rag >= 0 || n.mode == Life::M_FIGHT;
    if (held && ran) printf("    hold %d in mode %d, rag %d, act %d\n", n.hold, n.mode, n.rag, n.act);
    assert(!held || !ran);
    if (n.act == Life::AC_FISH || n.act == Life::AC_TAICHI) assert(!inRiver(n.p.x, n.p.z) || W.ground(n.p.x, n.p.z, n.p.y + .4f).y > WATER_Y + .5f);
  }
}
static void calmRun(int ticks) {
  for (int i = 0; i < ticks; i++) {
    run(1);
    hero.heat = 0;
    if (i % 12 == 0) tidy();
  }
}
static void look2(const std::string &name, vec3 at, float yaw, float dist, float h = 1.5f, float up = .95f) {
  if (shooting) shot("batch2/" + name, at + yawDir(yaw) * dist + vec3{0, h, 0}, at + vec3{0, up, 0});
}
static int firstOf(int act, int nth = 0) {
  for (int i = 0; i < NPC_N; i++)
    if (life.npc[i].on && life.npc[i].act == act && life.pastime(life.npc[i]) && nth-- == 0) return i;
  return -1;
}

// The coordinates and the scripts that the scenes go by.
static void spots() {
  for (const auto &s : Life::ANGLER_SPOTS) {
    W.stream({s.x, 1, s.z}, {}, true);
    const Ground g = W.ground(s.x, s.z, 1.3f);
    const vec3 F = yawDir(s.yaw);
    const float rail = W.ray({s.x, g.y + .93f, s.z}, F, 2, true);
    printf("  angler at %.2f %.2f: ground %.2f, rail %.2f m ahead, water %d\n", s.x, s.z, g.y, rail, inRiver(s.x + F.x * 3, s.z + F.z * 3));
    assert(g.y > WATER_Y + 1 && inRiver(s.x + F.x * 3, s.z + F.z * 3) && inRiver(s.x + F.x * 9, s.z + F.z * 9) && rail > .3f && rail < .7f);
  }
  place(LANDING, 7);
  run(60);
  for (const auto &s : Life::ANGLER_SPOTS)
    assert(count([&](const Life::Npc &n) { return n.act == Life::AC_FISH && len(vec2{n.p.x - s.x, n.p.z - s.z}) < .2f && fabsf(n.p.y - .14f) < .05f; }) == 1);
  const int seats = sizeof Life::CHESS_SEATS / sizeof Life::CHESS_SEATS[0];
  assert(seats % 2 == 0);
  for (int k = 0; k < seats; k += 2) {
    const auto &a = Life::CHESS_SEATS[k], &b = Life::CHESS_SEATS[k + 1];
    W.stream({a.x, 1, a.z}, {}, true);
    const float y = W.ground(a.x, a.z, terrainY(a.x, a.z) + 1.4f).y, z = W.ground(b.x, b.z, terrainY(b.x, b.z) + 1.4f).y, m = W.ground((a.x + b.x) / 2, (a.z + b.z) / 2, y + .7f).y;
    const vec3 d{b.x - a.x, 0, b.z - a.z};
    printf("  seats at %.1f %.1f: tops %.2f and %.2f above the ground, table %.2f above them\n", a.x, a.z, y - terrainY(a.x, a.z), z - terrainY(b.x, b.z), m - y);
    assert(fabsf(y - z) < .03f && m - y > .25f && m - y < .48f && dot(norm(d), yawDir(a.yaw)) > .99f && dot(norm(d), yawDir(b.yaw)) < -.99f);
  }
  for (int g = 0; g < Life::LAWNS; g++) {
    const auto &s = Life::TAICHI_LAWNS[g];
    W.stream({s.x, 1, s.z}, {}, true);
    float lo = 1e9f, hi = -1e9f;
    int shut = 0;
    for (int j = 0; j < Life::TAI_MAX; j++) {
      const vec3 p = Life::taiSpot(g, j), F = yawDir(s.yaw);
      for (float a = -.3f; a < 1.3f; a += .2f) {
        const vec3 q = p + F * a;
        const float y = W.ground(q.x, q.z, p.y + .5f).y;
        lo = std::min(lo, y), hi = std::max(hi, y);
        shut += Life::blocked(vec3{q.x, y, q.z}, .3f);
      }
    }
    printf("  lawn at %.0f %.0f for %d: rises %.2f m, %d places blocked\n", s.x, s.z, Life::taiSize(g), hi - lo, shut);
    assert(hi - lo < .5f && !shut);
  }
  for (int g = 0; g < CHESS_GAMES; g++)
    for (int p = 0; p < chessPlies(g); p++) {  // a man of the right colour, onto a square that is free or the other's
      int a, c;
      chessMove(g, p, a, c);
      const Men m = menAfter(g, p);
      assert(m.sq[a] && (m.sq[a] < 0) == (p & 1) && (!m.sq[c] || (m.sq[c] < 0) != (m.sq[a] < 0)) && abs(m.sq[c]) != 6);
    }
}

static void anglerLine(const char *when) {
  const vec3 a = hero.p;
  if (!shooting) return;
  const int i = firstOf(Life::AC_FISH);
  if (i >= 0) look2(std::string("fish_") + when, life.npc[i].p, life.npc[i].yaw + 2.2f, 4.2f, 1.7f);
  (void)a;
}
static void anglers() {
  for (vec3 at : {PROMENADE, LANDING}) {
    const bool pier = at.x > 0;
    place(at, 7);
    run(240);
    const int n0 = inAct(Life::AC_FISH);
    printf("  %s at seven: %d places, %d anglers, %d people\n", pier ? "the landing" : "the promenade", (int)std::count_if(life.sites.begin(), life.sites.end(), [](const Life::Site &s) { return s.kind == Life::ST_FISH; }), n0, people());
    assert(n0 >= (pier ? 4 : 2) && n0 <= Life::ANGLER_MAX);
    if (pier) anglerLine("landing_day");
    std::map<int, int> stages;
    std::map<int, bool> pic;
    float grip = 0, sink = 0;
    int fish = 0;
    for (int t = 0; t < 150 * 120; t++) {
      run(1);
      hero.heat = 0;
      if (t % 6) continue;
      tidy();
      for (int i = 0; i < NPC_N; i++) {
        const auto &n = life.npc[i];
        if (!n.on || n.act != Life::AC_FISH) continue;
        const auto &q = life.past[i];
        const Ground g = W.ground(n.p.x, n.p.z, n.p.y + .4f);
        const vec3 F = yawDir(q.yaw);
        assert(fabsf(g.y - n.p.y) < .12f && g.y > WATER_Y + .8f);
        assert(inRiver(n.p.x + F.x * 3, n.p.z + F.z * 3) && dot(yawDir(n.yaw), F) > .6f);
        stages[q.stage]++;
        const NpcS &o = shownAs(i);
        const Skel k = skelOf(i);
        const Rod r = rodOf(o, n.look);
        if (o.phone > .99f && o.b > -.01f && !n.stun && n.sp < .1f) {
          const float d = len(k.j[J_HAR] - r.g);
          if (d > .08f && d > grip) printf("    stage %d: hand %.2f m off the rod, a %.2f b %.2f\n", q.stage, d, o.a, o.b);
          grip = std::max(grip, d);
        }
        sink = std::max(sink, fabsf(std::min(k.j[J_SOL].y, k.j[J_SOR].y) - n.p.y));
        assert(len(o.pet - n.p) < 25);
        static const char *const nm[] = {"wait", "nibble", "fight", "land", "show", "stow", "free", "reel", "bait", "back", "throw", "pack", "gone"};
        const int style = q.style + (q.stage ? 0 : 20);
        if (shooting && !pic[q.stage * 100 + style] && q.t > q.len * (q.stage == Life::FS_THROW ? .22f : q.stage == Life::FS_BACK ? .8f : .55f) && len(n.p - hero.p) < 40) {
          pic[q.stage * 100 + style] = true;
          if (!pic[q.stage + 5000 + (q.stage ? 0 : style)]) {
            pic[q.stage + 5000 + (q.stage ? 0 : style)] = true;
            look2(std::string("fish_") + (pier ? "p_" : "") + nm[q.stage] + std::to_string(q.style) + "_a", n.p, q.yaw - .95f, 2.7f, 1.45f);
            look2(std::string("fish_") + (pier ? "p_" : "") + nm[q.stage] + std::to_string(q.style) + "_b", n.p, q.yaw + 2.2f, 3.1f, 1.6f);
          }
        }
      }
      if (t == 40 * 120 || t == 80 * 120)
        for (int i = 0; i < NPC_N; i++)
          if (life.npc[i].on && life.npc[i].act == Life::AC_FISH && life.past[i].stage == Life::FS_WAIT) {
            life.past[i].stage = Life::FS_NIBBLE, life.past[i].t = 0, life.past[i].len = 1.5f, fish++;  // a bite
            break;
          }
    }
    printf("  stages seen:");
    for (auto &q : stages) printf(" %d:%d", q.first, q.second);
    printf("; hand at most %.3f m off the rod, a foot always within %.3f m of the ground, %d bites given\n", grip, sink, fish);
    assert(grip < .10f && sink < .05f && stages.size() >= 9);
  }
  // hours: few at noon, hardly any at night; and they pack up
  place(PROMENADE, 7);
  run(240);
  const int early = inAct(Life::AC_FISH);
  gEnv.hour = 13;
  int gone = 0;
  for (int t = 0; t < 110 * 120; t++) {
    run(1);
    hero.heat = 0;
    if (t % 30 == 0) tidy();
    for (int i = 0; i < NPC_N; i++)
      if (life.npc[i].on && life.npc[i].hold == HD_ROD && life.past[i].stage == Life::FS_GONE && life.npc[i].act != Life::AC_FISH && life.npc[i].sp > .5f && !gone++) look2("fish_home_a", life.npc[i].p, life.npc[i].yaw + .9f, 3), look2("fish_home_b", life.npc[i].p, life.npc[i].yaw - 2.2f, 3);
  }
  printf("  %d at seven, %d left at one o'clock, on the way home for %d ticks\n", early, inAct(Life::AC_FISH), gone);
  assert(inAct(Life::AC_FISH) < early && gone > 0);
  place(PROMENADE, 2);
  run(240);
  assert(!inAct(Life::AC_FISH));
}

static void chess() {
  place(TABLES, 14, -PI / 2);
  run(120);
  const int c = inAct(Life::AC_CHESS);
  printf("  %d chess players\n", c);
  assert(c == 4);
  if (shooting) {
    const int i = firstOf(Life::AC_CHESS);
    const vec3 m = life.npc[i].pet;
    look2("chess_day_a", m - vec3{0, .8f, 0}, .15f, 2.9f, 1.5f, .85f);
    look2("chess_day_b", m - vec3{0, .8f, 0}, .9f, 2.4f, 1.9f, .8f);
    look2("chess_day_c", {484, m.y - .8f, m.z}, .9f, 7, 2.2f, .8f);
  }
  std::map<int, int> moves;
  std::map<int, bool> pic;
  float off = 0, seat = 0;
    float lean0 = 9, lean1 = -9;
  for (int t = 0; t < 240 * 120; t++) {
    run(1);
    hero.heat = 0;
    if (t % 4) continue;
    if (t % 12 == 0) tidy();
    assert(inAct(Life::AC_CHESS) == 4);
    for (int i = 0; i < NPC_N; i++) {
      const auto &n = life.npc[i];
      if (!n.on || n.act != Life::AC_CHESS) continue;
      const auto &q = life.past[i];
      assert(n.mode == Life::M_SIT && n.a >= 1 && life.facing(i));
      const auto &o = life.npc[q.foe];
      const auto &z = life.past[q.foe];
      assert(q.white != z.white && len(n.p - o.p) > 1.9f && len(n.p - o.p) < 2.1f && dot(yawDir(n.yaw), norm(flat(o.p - n.p))) > .99f);
      assert(q.ply == z.ply && q.game == z.game && q.mode == z.mode);
      const NpcS &s = shownAs(i);
      const Skel k = skelOf(i);
      const float up = k.j[J_PELVIS].y - n.p.y - .115f;
      assert(up < .27f);  // he half rises for a man at the far side
      if (q.u <= 0) seat = std::max(seat, fabsf(up));
      lean0 = std::min(lean0, n.petYaw), lean1 = std::max(lean1, n.petYaw);
      const ChessAt g = chessAt(s);
      if (!g.mode && g.ply < g.len_ && (g.ply & 1) == (int)g.black && g.u > .24f && g.u < .56f) {
        moves[i * 1000 + g.game * 200 + g.ply]++;
        int a, b;
        chessMove(g.game, g.ply, a, b);
        const float d = len(k.j[J_HAR] - carried(g.square(a), g.square(b), g.u, .24f, .56f));
        if (d > .20f && d > off) printf("    hand %.2f m from the man it moves: %c%c%c%c, scale %.2f\n", d, CHESS_GAME[g.game][g.ply * 4], CHESS_GAME[g.game][g.ply * 4 + 1], CHESS_GAME[g.game][g.ply * 4 + 2], CHESS_GAME[g.game][g.ply * 4 + 3], n.look.scale);
        off = std::max(off, d);
        if (shooting && pic.size() < 3 && g.u > .4f && !pic[a] ) pic[a] = true, look2("chess_move" + std::to_string(pic.size()), g.c - vec3{0, .8f, 0}, .5f + pic.size(), 2.2f, 1.6f, .85f);
      }
      if (shooting && g.mode == 1 && g.u > .5f && !pic[1001]) pic[1001] = true, look2("chess_setup", g.c - vec3{0, .8f, 0}, .5f, 2.2f, 1.6f, .85f);
      if (shooting && n.petYaw < -.9f && !pic[1002]) pic[1002] = true, look2("chess_woe", g.c - vec3{0, .8f, 0}, n.yaw + .7f, 2.3f, 1.5f, .85f);
      if (shooting && n.petYaw > .95f && !pic[1003]) pic[1003] = true, look2("chess_back", g.c - vec3{0, .8f, 0}, n.yaw - .7f, 2.3f, 1.5f, .85f);
    }
    if (t == 100 * 120)  // on to the end of a game
      for (int i = 0; i < NPC_N; i++)
        if (life.npc[i].on && life.npc[i].act == Life::AC_CHESS && life.past[i].white) life.past[i].ply = chessPlies(life.past[i].game) - 2;
  }
  printf("  %zu moves in four minutes, the hand at most %.2f m from the man, hips at most %.3f m off the seat, posture %.1f to %.1f\n", moves.size(), off, seat, lean0, lean1);
  assert(moves.size() > 30 && off < .22f && seat < .06f && lean0 < -.5f && lean1 > .7f);
  gEnv.hour = 23;  // they finish their game, or give it up, and go
  int t = 0;
  for (auto &q : life.past)
    if (q.act == Life::AC_CHESS) q.ply = chessPlies(q.game) - 1;
  while (inAct(Life::AC_CHESS) && t < 60 * 120) calmRun(12), t += 12;
  printf("  at eleven at night they have left after %.0f s\n", t * DT);
  assert(t < 60 * 120 && !leftThings());
}

static void feeding() {
  static const vec3 benches[] = {TABLES + vec3{0, 0, 0}, {484, 2, -1110}, {592, 1, -925}, {1075, 1, -2280}, PROMENADE, {avX(A7) + 9, 1, stZ(43)}, {550, 1, -1250}, {700, 1, -1000}, {420, 1, -1000}};
  int found = 0, birds = 0, eaten = 0;
  for (vec3 at : benches) {
    place(at, 11);
    run(240);
    int i = -1;
    for (int t = 0; t < 40 * 120 && i < 0; t += 60) calmRun(60), i = firstOf(Life::AC_CRUMBS);
    if (i < 0) {
      printf("  nobody with crumbs at %.0f %.0f, %d on seats\n", at.x, at.z, atSite(Life::ST_SEAT));
      continue;
    }
    found++;
    const vec3 to = life.npc[i].pet;
    const int id = life.npc[i].id;
    int most = 0, peck = 0, t = 0;
    bool pic = false;
    for (; t < 40 * 120 && life.npc[i].on && life.npc[i].id == id && life.npc[i].act == Life::AC_CRUMBS; t += 6) {
      calmRun(6);
      int near_ = 0;
      for (const auto &b : life.bird) near_ += b.st == 0 && len(b.p - to) < 2.6f, peck += b.st == 0 && len(b.p - to) < 2.6f && b.peck > 0;
      most = std::max(most, near_);
      const float u = fmodf(life.npc[i].petPh, 1.f);
      if (shooting && !pic && u > .54f && u < .66f && near_ > 3) {
        pic = true;
        look2("feed" + std::to_string(found) + "_a", life.npc[i].p - vec3{0, .4f, 0}, life.npc[i].yaw + .8f, 3.6f, 1.5f, .6f);
        look2("feed" + std::to_string(found) + "_b", life.npc[i].p - vec3{0, .4f, 0}, life.npc[i].yaw - 1.2f, 3.4f, 1.4f, .6f);
      }
      if (len(life.npc[i].p - hero.p) > 60) break;
    }
    printf("  crumbs at %.0f %.0f for %.0f s: up to %d pigeons, pecking %d\n", to.x, to.z, t * DT, most, peck);
    birds = std::max(birds, most);
    eaten += peck > 0;
    if (found >= 3 && birds >= 5) break;
  }
  assert(found >= 2 && birds >= 4 && eaten);
}

static void stretching() {
  int got = 0, back = 0;
  std::map<int, bool> pic;
  for (vec3 at : {PROMENADE, vec3{592, 1, -925}, vec3{484, 2, -1050}, vec3{700, 1, -1200}}) {
    place(at, 8);
    run(120);
    std::map<int, int> who;
    int joggers = 0;
    for (int t = 0; t < 100 * 120; t += 6) {
      calmRun(6);
      for (int i = 0; i < NPC_N; i++) {
        const auto &n = life.npc[i];
        if (!n.on) continue;
        joggers += n.jog;
        if (n.act == Life::AC_STRETCH && n.mode == Life::M_ACT) {
          if (!who[n.id]++) got++, printf("    %d stretches at %.1f %.1f for %.0f s\n", n.id, n.p.x, n.p.z, n.fuss);
          const Skel k = skelOf(i);
          if (n.t > 1) assert(fabsf(std::min(k.j[J_SOL].y, k.j[J_SOR].y) - n.p.y) < .10f);
          const int kind = ((int)(n.t / STRETCH_EACH) + (int)n.b) % STRETCHES;
          if (shooting && !pic[kind] && fmodf(n.t, STRETCH_EACH) > 2.2f && len(n.p - hero.p) < 40) pic[kind] = true, look2("stretch" + std::to_string(kind) + "_a", n.p, n.yaw + .7f, 2.8f, 1.3f, .85f), look2("stretch" + std::to_string(kind) + "_b", n.p, n.yaw - 1.6f, 2.8f, 1.3f, .85f);
        } else if (who.count(n.id) && who[n.id] > 0 && n.jog && n.mode == Life::M_WALK && n.sp > 1.8f) {
          assert(n.hold == HD_NONE || n.phone < .5f);
          back++, who[n.id] = -100000;
        }
      }
    }
    printf("  at %.0f %.0f: %.1f joggers on average, %zu stretched\n", at.x, at.z, joggers / (100 * 120 / 6.f), who.size());
    if (got >= 5 && back >= 3) break;
  }
  printf("  %d stretched, %d went on running\n", got, back);
  assert(got >= 2 && back >= 1);
}

static void taichi() {
  for (int g = 0; g < Life::LAWNS; g++) {
    const auto &s = Life::TAICHI_LAWNS[g];
    place(vec3{s.x + 3, .5f, s.z + 8}, 7, -PI / 2);
    run(60);
    const int c = inAct(Life::AC_TAICHI);
    printf("  lawn %d: %d of %d\n", g, c, Life::taiSize(g));
    assert(c == Life::taiSize(g) && c >= 4 && c <= 6);
  }
  place(vec3{Life::TAICHI_LAWNS[0].x + 3, .5f, Life::TAICHI_LAWNS[0].z + 8}, 7, -PI / 2);
  run(60);
  std::map<int, vec3> foot[2], hand;
  double same = 0, moved = 0, slide = 0;
  int c = 0;
  float worst = 0, fast = 0, ground = 0;
  std::map<int, float> firstUp;
  std::vector<std::vector<float>> rise(NPC_N);
  for (int t = 0; t < 57 * 120; t++) {
    run(1);
    hero.heat = 0;
    if (t % 6) continue;
    tidy();
    for (int i = 0; i < NPC_N; i++) {
      const auto &n = life.npc[i];
      if (!n.on || n.act != Life::AC_TAICHI) continue;
      const Skel k = skelOf(i);
      const float sc = n.look.scale;
      rise[i].push_back((k.j[J_HAL].y - n.p.y) / sc);
      const vec3 F = yawDir(life.past[i].yaw);
      const TaiNow now = taiAt(gTime - taiLag(n.id));
      for (int q = 0; q < 2; q++) {
        const vec3 p = k.j[q ? J_SOR : J_SOL];
        const float lift = q ? now.liftR : now.liftL;
        ground = std::max(ground, fabsf(p.y - n.p.y - lift * sc));
        if (foot[q].count(i) && lift <= 0) slide = std::max(slide, (double)len(flat(p - foot[q][i])) / .05), c++;
        if (lift > 0)
          foot[q].erase(i);
        else
          foot[q][i] = p;
      }
      if (hand.count(i)) {
        const float v = len(k.j[J_HAR] - hand[i]) / .05f;
        fast = std::max(fast, v), moved += v;
        worst = std::max(worst, v);
      }
      hand[i] = k.j[J_HAR];
      (void)F;
    }
    if (shooting && t % 720 == 360) look2("tai_" + std::string(1, char('a' + t / 720)), {Life::TAICHI_LAWNS[0].x, life.me.y - .1f, Life::TAICHI_LAWNS[0].z}, .75f, 7.2f, 1.9f, .8f);
  }
  // hand heights of all members, one against the other
  int pairs = 0;
  double low = 1;
  for (int a = 0; a < NPC_N; a++)
    for (int b = a + 1; b < NPC_N; b++) {
      if (rise[a].size() < 800 || rise[b].size() < 800) continue;
      double ma = 0, mb = 0, ab = 0, aa = 0, bb = 0;
      const size_t n = std::min(rise[a].size(), rise[b].size());
      for (size_t i = 0; i < n; i++) ma += rise[a][i] / n, mb += rise[b][i] / n;
      for (size_t i = 0; i < n; i++) ab += (rise[a][i] - ma) * (rise[b][i] - mb), aa += (rise[a][i] - ma) * (rise[a][i] - ma), bb += (rise[b][i] - mb) * (rise[b][i] - mb);
      const double r = ab / sqrt(aa * bb);
      low = std::min(low, r), same += r, pairs++;
    }
  printf("  %d pairs move together: correlation %.3f on average, %.3f at least; hands up to %.2f m/s; a standing foot slides %.3f m/s at most and is within %.3f m of the ground\n", pairs, same / pairs, low, fast, slide, ground);
  assert(pairs >= 6 && low > .97 && fast < 1.2f && slide < .10 && ground < .08f);
  gEnv.hour = 11;
  int t = 0;
  while (inAct(Life::AC_TAICHI) && t < 70 * 120) calmRun(12), t += 12;
  printf("  at eleven they are done after %.0f s\n", t * DT);
  assert(t < 70 * 120);
}

// Every pastime, spoilt in every way.
static void spoilt() {
  struct Scene {
    const char *name;
    int act;
    vec3 at;
    float hour;
  };
  const Scene scenes_[] = {{"anglers", Life::AC_FISH, PROMENADE, 7}, {"chess", Life::AC_CHESS, TABLES, 14}, {"tai chi", Life::AC_TAICHI, LAWN, 7}, {"crumbs", Life::AC_CRUMBS, {592, 1, -925}, 11}, {"stretching", Life::AC_STRETCH, {700, 1, -1200}, 8}};
  static const char *const what[] = {"a shot", "a car", "an explosion", "a punch", "police", "the player leaves"};
  for (const Scene &s : scenes_)
    for (int how = 0; how < 6; how++) {
      place(s.at, s.hour);
      run(240);
      int i = firstOf(s.act);
      for (int k = 0; k < 150 && i < 0; k++) calmRun(60), i = firstOf(s.act);
      if (s.act == Life::AC_STRETCH)
        for (int k = 0; k < 400 && (i < 0 || life.npc[i].mode != Life::M_ACT); k++) calmRun(30), i = firstOf(s.act);
      if (i < 0) {
        printf("  %s: nobody\n", s.name);
        assert(!"nobody at this pastime");
      }
      const int before = inAct(s.act), id = life.npc[i].id;
      const vec3 p = life.npc[i].p;
      int ran = 0, left = 0, looked = 0;
      if (how == 0) push(EV_SHOT, p + vec3{3, 1, 1}, 1, -1, DR_CIVIL);
      if (how == 1) {
        life.hit(i, p + vec3{0, .8f, 0}, yawDir(life.npc[i].yaw + 1.6f) * 6.f + vec3{0, 1.5f, 0}, .25f);
        push(EV_PED_HIT, p, 6, i, DR_CIVIL);
      }
      if (how == 2) push(EV_EXPLODE, p + vec3{6, .5f, 2}, 1, -1, DR_CIVIL);
      if (how == 3) life.hit(i, p + vec3{0, 1.3f, 0}, yawDir(life.npc[i].yaw + 2.6f) * 1.6f, .03f);
      if (how == 5) {
        place(SKATE_BLOCK, s.hour);
        calmRun(300);
        assert(!inAct(s.act) || s.act == Life::AC_STRETCH || s.act == Life::AC_CRUMBS);
        place(s.at, s.hour);
        calmRun(300);
        printf("  %s, %s: %d before, %d when he is back\n", s.name, what[how], before, inAct(s.act));
        assert(inAct(s.act) > 0 || s.act == Life::AC_STRETCH || s.act == Life::AC_CRUMBS);
        continue;
      }
      for (int t = 0; t < 12 * 120; t++) {
        if (how == 0 && t < 360 && t % 60 == 0) push(EV_SHOT, p + vec3{3, 1, 1}, 1, -1, DR_CIVIL);
        if (how == 4) hero.heat = t < 600 ? 2.5f : 0;
        run(1);
        if (how != 4) hero.heat = 0;
        if (t % 4 == 0) tidy();
        left = std::max(left, leftThings());
        const auto &n = life.npc[i];
        if (n.on && n.id == id) ran |= n.mode == Life::M_FLEE || n.mode == Life::M_COWER || n.rag >= 0;
        for (int j = 0; j < NPC_N; j++) looked += life.npc[j].on && life.npc[j].act == s.act && j != i && life.past[j].held > 0;
        if (t == 200 && how < 2 && s.act <= Life::AC_CHESS) look2(std::string("spoilt_") + s.name + char('0' + how), p, life.npc[i].yaw + 1, 5, 2.2f, .6f);
      }
      const int after = inAct(s.act);
      // and in time it is as before
      int t = 0;
      if (how < 3) {
        place(SKATE_BLOCK, s.hour);
        calmRun(60);
        assert(!leftThings());
        place(s.at, s.hour);
        calmRun(240);
      }
      for (; t < 60 * 120 && !inAct(s.act); t += 60) calmRun(60);
      printf("  %s, %s: %d before, he %s, others looked for %d ticks, things left behind %d, %d after 12 s, %d later\n", s.name, what[how], before, ran ? "ran or fell" : "stayed", looked, left, after, inAct(s.act));
      if (how == 0 || how == 1 || how == 2) assert(ran);
      if ((how < 3) && (s.act == Life::AC_FISH || s.act == Life::AC_CHESS)) assert(left > 0);
    }
}

// The limit holds everywhere, and what the scenes cost.
static void limits() {
  int most = 0;
  std::map<std::string, int> full;
  for (vec3 at : {PROMENADE, TABLES, LAWN, vec3{484, 2, -985}, LANDING}) {
    for (float hour : {7.f, 9.f, 14.f, 18.f}) {
      place(at, hour);
      calmRun(600);
      most = std::max(most, life.scenes());
      assert(life.doing(0) <= Life::PASTIME_MAX && inAct(Life::AC_FISH) <= Life::ANGLER_MAX && inAct(Life::AC_CHESS) <= Life::CHESS_MAX && inAct(Life::AC_TAICHI) <= Life::TAI_MAX);
      printf("  %.0f %.0f at %.0f: %d people, %d in scenes, fishing %d chess %d crumbs %d stretching %d tai chi %d\n", at.x, at.z, hour, people(), life.scenes(), inAct(Life::AC_FISH), inAct(Life::AC_CHESS), inAct(Life::AC_CRUMBS), inAct(Life::AC_STRETCH), inAct(Life::AC_TAICHI));
    }
  }
  printf("  never more than %d in scenes\n", most);
}
static void cost() {
  struct At {
    const char *name;
    vec3 p;
    float hour;
  };
  for (const At &q : {At{"times square", SQUARE, 14}, At{"promenade", PROMENADE, 7}, At{"chess tables", TABLES, 14}, At{"tai chi lawn", LAWN, 7}}) {
    place(q.p, q.hour);
    run(600);
    healthy(q.name);
    timed(q.name, 900);
    if (!life.doing(0)) continue;
    for (int i = 0; i < NPC_N; i++)
      if (life.npc[i].on && life.pastime(life.npc[i])) life.drop(i);
    for (auto &z : life.sites)
      if (z.kind >= Life::ST_FISH) z.cool = 1e6f;
    timed("the same without them", 900);
  }
}
// Every scene by day, at dusk and in the rain, for people to look at.
static void gallery() {
  shooting = true;
  struct Time {
    const char *name;
    float hour, rain;
  };
  for (const Time &t : {Time{"day", 8.4f, 0}, Time{"dusk", 18.6f, 0}, Time{"rain", 9, .5f}}) {
    gEnv.rain = t.rain;
    gEnv.wet = t.rain > 0 ? .8f : 0;
    for (int k = 0; k < 4; k++) {
      static const char *const nm[] = {"promenade", "landing", "chess", "taichi"};
      const vec3 at[] = {PROMENADE, LANDING, TABLES, LAWN};
      static const int act[] = {Life::AC_FISH, Life::AC_FISH, Life::AC_CHESS, Life::AC_TAICHI};
      place(at[k], k == 2 && t.hour < 10 ? 12 : t.hour);
      for (int q = 0; q < 400; q++) run(1), gEnv.rain = t.rain;
      printf("  %s, %s: %d\n", nm[k], t.name, inAct(act[k]));
      const int i = firstOf(act[k]);
      if (i < 0) continue;
      const auto &n = life.npc[i];
      const float y = n.yaw;
      if (k < 2) look2(std::string("all_") + nm[k] + "_" + t.name, n.p, y + 2.4f, 6.5f, 2.1f, 1.f);
      if (k == 2) look2(std::string("all_") + nm[k] + "_" + t.name, n.pet - vec3{0, .8f, 0}, .7f, 3.4f, 1.9f, .85f);
      if (k == 3) look2(std::string("all_") + nm[k] + "_" + t.name, {Life::TAICHI_LAWNS[0].x, n.p.y, Life::TAICHI_LAWNS[0].z}, .6f, 7.5f, 1.9f, .85f);
    }
  }
  gEnv.rain = gEnv.wet = 0;
}

int main(int argc, char **argv) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const std::pair<const char *, void (*)()> parts[] = {{"baseline", baseline}, {"picture", picture}, {"alarms", alarms}, {"row", row}, {"rows", rows}, {"owner", owner}, {"helper", helper}, {"dog", dog}, {"vendor", vendor}, {"poses", poses}, {"spots", spots}, {"anglers", anglers}, {"chess", chess}, {"feeding", feeding}, {"stretching", stretching}, {"taichi", taichi}, {"spoilt", spoilt}, {"limits", limits}, {"cost", cost}, {"gallery", gallery}, {"quiet", quiet}};
  const std::string only = argc > 1 ? argv[1] : "";
  ramming = argc > 2 && !strcmp(argv[2], "ram");
  shooting = argc > 2 && !strcmp(argv[2], "shots");
  bool known = only.empty();
  for (auto &p : parts) known |= only == p.first;
  if (!known) {
    fprintf(stderr, "no part called %s\n", only.c_str());
    return 1;
  }
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(1280, 720);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.warm(0, 1280, 720, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;
  for (auto &p : parts)
    if (only.empty() ? p.second != quiet : only == p.first) {
      printf("== %s\n", p.first);
      p.second();
      printf("PASS %s\n", p.first);
    }
  W.shut();
  egl.shutdown();
}
