// The helicopter: start-up, climbing and sinking with the triggers, flying with the stick, hovering, landing (on a roof too), getting out, crashing, and the
// ones that stand on the pads. Run from the repository root with
//   ./tools/run_game_test.sh tools/test_helicopter.cpp --dev
//   ./tools/run_game_test.sh tools/test_helicopter.cpp --dev -- DIR    also pictures into DIR, as PPM
//   linux/build/tests/test_helicopter-dev "" landing                      one part, once built; the parts can run side by side
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static const int W_ = 1280, H_ = 720;
static int bad = 0;
static std::string dir;
static void check(bool ok, const char *what, float v = 0) {
  printf("%s  %s (%.2f)\n", ok ? "ok  " : "FAIL", what, v);
  bad += !ok;
}
static void run(float seconds) {
  for (int i = 0; i < int(seconds / DT + .5f); i++) {
    game.tick(true);
    memset(game.in.hit, 0, sizeof game.in.hit);
    memset(game.in.rel, 0, sizeof game.in.rel);
  }
}
static void shot(const char *name, View v) {
  if (dir.empty()) return;
  game.shown = game.cur;
  game.shown.hour = gEnv.hour;
  for (int i = 0; i < 3; i++) {
    R.lite = false;
    R.scale = 1;
    R.gpuMs = 0;
    game.renderWorld(v, 0, W_, H_, 1);
  }
  glFinish();
  const bool ok = linux_host::writePpmScreenshot(dir + "/" + name + ".ppm", W_, H_);
  assert(ok);
  bad += linux_host::drainGlErrors(name);
}
static void look(const char *name, vec3 eye, vec3 at, float fov = .8f) {
  View v;
  v.eye = eye;
  v.at = at;
  v.fov = fov;
  shot(name, v);
}
static void chase(const char *name) {  // what the player sees
  View v;
  for (int i = 0; i < 90; i++) v = mcam.update(game.cur, 1 / 60.f);
  shot(name, v);
}
static vec3 land(vec3 p) {  // the ground there, once the city is
  W.stream(p, {}, true);
  return onLand(p);
}
static Vehicle &board(vec3 p, float yaw) {
  game.in = Input();
  W.stream(p, {}, true);
  for (auto &c : cars.v)
    if (c.on && len(flat(c.p - p)) < 25) cars.remove(c.id);
  player.toFoot(onLand(p + vec3{9, 0, 0}), yaw);
  hero.hp = 1;
  const int id = cars.spawn(VK_HELI, p, yaw, VM_PARKED);
  assert(id >= 0);
  cars.v[id].rpm = 0;
  cars.v[id].stand = 12;  // the one of Hudson Municipal: no second one comes to its pad
  player.enter(id);
  run(.1f);
  return cars.v[id];
}
static void leave(Vehicle &c) {
  game.in = Input();
  const int id = c.id;
  player.toFoot(onLand(AIRFIELD[0] + vec3{0, 0, 30}), 0);
  cars.remove(id);
}

static void flying() {
  const vec3 o = land(AIRFIELD[0] + vec3{0, 0, 40});
  Vehicle &c = board(o, -PI / 2);
  game.in.rt = 1;
  run(1);
  check(!c.airborne, "the rotor has to get going first", c.rpm);
  run(4);
  check(c.airborne && c.p.y > o.y + 12, "the right trigger climbs", c.p.y - o.y);
  check(len(flat(c.p - o)) < 1, "straight up", len(flat(c.p - o)));
  run(3);
  game.in.rt = 0;
  run(2);
  const float y = c.p.y;
  run(3);
  check(fabsf(c.p.y - y) < .3f, "it holds its height with the triggers released", c.p.y - y);
  game.in.ly = 1;
  run(1);
  check(c.pitch < -.1f, "it leans forward to speed up", c.pitch);
  run(5);
  const vec3 f = yawDir(c.yaw());
  check(dot(c.v, f) > 35, "stick forward: fast ahead", dot(c.v, f));
  check(fabsf(c.p.y - y) < 1, "level", c.p.y - y);
  chase("chase");
  const float yaw = c.yaw();
  game.in.lx = .6f;
  run(1);
  check(wrapPi(c.yaw() - yaw) > .3f && c.bank > .15f, "stick right: it banks and turns right", wrapPi(c.yaw() - yaw));
  check(dot(norm(flat(c.v)), yawDir(c.yaw())) > .97f, "and goes where the nose points");
  look("turn", c.at({9, 2, 7}), c.at({0, 1.4f, 0}));
  look("below", c.at({6, -5, -7}), c.at({0, 1.4f, 0}));
  game.in.lx = game.in.ly = 0;
  game.in.down[K_OLLIE] = true;
  run(5);
  check(len(c.v) < 1, "the hand brake hovers", len(c.v));
  game.in.down[K_OLLIE] = false;
  game.in.ly = -1;
  run(3);
  check(dot(c.v, yawDir(c.yaw())) < -8, "stick back: backwards", dot(c.v, yawDir(c.yaw())));
  leave(c);
}
static void landing() {
  const vec3 o = land(helipadSpot(0));
  Vehicle &c = board(o, -PI / 2);
  game.in.rt = 1;
  run(7);
  game.in.rt = 0;
  game.in.lt = 1;
  run(20);
  check(!c.airborne && !c.wrecked && c.health > .99f, "the left trigger held all the way down lands it unhurt", c.health);
  check(fabsf(c.p.y - o.y) < .05f && len(flat(c.p - o)) < 2, "on the pad");
  game.in.lt = 0;
  run(.5f);
  game.in.hit[K_ENTER] = true;
  run(.2f);
  check(hero.mode == PM_FOOT && c.driver == DR_NONE, "he gets out");
  check(c.rpm > 3000 && c.mode == VM_SIM, "the rotor runs down by itself", c.rpm);
  run(8);
  check(c.rpm <= 0 && c.mode == VM_PARKED && !c.wrecked, "and stands");
  check(player.canEnter() == c.id, "he can get in again");
  leave(c);
}
static void roof() {  // down onto the roof of Hangar 2, which has a stepped collider
  const vec3 h = AIRFIELD[0] + vec3{60, 0, 82};
  Vehicle &c = board(land(AIRFIELD[0] + vec3{0, 0, 40}), 0);
  c.p = h + vec3{0, 25, 0};
  c.rpm = 6000;
  c.airborne = true;
  game.in.lt = 1;
  run(15);
  check(!c.airborne && !c.wrecked && c.p.y > h.y + 5, "it lands on a roof", c.p.y - h.y);
  leave(c);
}
static void low() {  // stepping out a hand above the ground
  const vec3 o = land(AIRFIELD[0] + vec3{0, 0, 40});
  Vehicle &c = board(o, 0);
  c.p.y += 1;
  c.rpm = 6000;
  c.airborne = true;
  run(.5f);
  game.in.hit[K_ENTER] = true;
  run(.1f);
  check(hero.mode == PM_FOOT, "out of a low hover onto his feet");
  run(6);
  check(!c.airborne && !c.wrecked, "it settles on the ground without him");
  leave(c);
}
static void bail() {
  Vehicle &c = board(land(AIRFIELD[0] + vec3{0, 0, 40}), 0);
  c.p.y += 90;
  c.rpm = 6000;
  c.airborne = true;
  run(.5f);
  game.in.hit[K_ENTER] = true;
  run(.1f);
  check(hero.mode == PM_GLIDE && c.abandoned, "high up he jumps with the glider");
  check(c.local(hero.p).y < 2.2f, "below the rotor", c.local(hero.p).y);
  for (int i = 0; i < 80 && !c.wrecked; i++) run(.25f);  // the wreck is taken away once he is far off
  check(c.wrecked, "nobody flies it: it crashes");
  run(2);  // it came down on the pad: its explosion would hit the next one there
  leave(c);
}
static void crashes() {
  const vec3 h = AIRFIELD[0] + vec3{60, 0, 82};
  for (float sp : {4.f, 40.f}) {  // into the front of Hangar 2, slowly and fast
    Vehicle &c = board(land(AIRFIELD[0] + vec3{0, 0, 40}), 0);
    c.p = h + vec3{-45, 3.5f, 15.2f};
    c.rpm = 6000;
    c.airborne = true;
    c.v = {sp, 0, 0};
    game.in.ly = sp > 10 ? 1.f : .12f;
    run(sp > 10 ? 3 : 7);
    if (sp > 10)
      check(c.wrecked, "fast into a wall is the end of it", c.health);
    else
      check(!c.wrecked && c.health > .5f && c.health < 1 && c.p.x < h.x - 11, "slowly it only scrapes the rotor", c.health);
    leave(c);
    run(2);
  }
  Vehicle &c = board(land(AIRFIELD[0] + vec3{0, 0, 40}), 0);
  c.p = AIRFIELD[0] + vec3{-80, 12, 0};
  c.rpm = 6000;
  c.airborne = true;
  game.in.lt = 1;
  bool ruined = false;  // looked at right away: once the wreck is gone its place may belong to another car
  for (int i = 0; i < 100 && !ruined; i++) run(.1f), ruined = c.kind == VK_HELI && c.wrecked;
  check(ruined, "water ruins it");
  leave(c);
}
static void pads() {
  auto count = [](vec3 p) {
    int n = 0;
    for (auto &c : cars.v) n += c.on && c.kind == VK_HELI && len(flat(c.p - p)) < 2 && fabsf(c.p.y - p.y) < .5f;
    return n;
  };
  for (auto &c : cars.v)
    if (c.on && c.kind == VK_HELI) cars.remove(c.id);
  for (int i = 0; i < AirTraffic::HELIS; i++) {
    const AirTraffic::Pad q = AirTraffic::pad(i);
    game.in = Input();
    W.stream(q.p, {}, true);
    player.toFoot(onLand(q.p + yawDir(q.yaw + .9f) * 9), q.yaw);
    run(1);
    check(count(q.p) == 1, "one helicopter on its pad", (float)i);
    const Ground g = W.ground(q.p.x, q.p.z, q.p.y + 1);
    check(fabsf(g.y - q.p.y) < .03f, "its skids are on the ground", g.y - q.p.y);
    bool clear = true;
    for (int k = 0; k < 16; k++) {
      vec3 s = q.p + vec3{cosf(k * TAU / 16), 0, sinf(k * TAU / 16)} * HELI_ROTOR + vec3{0, .5f, 0}, n;
      clear &= !W.collide(s, .3f, .2f, 30, n);
    }
    check(clear, "nothing in reach of its rotor, or above it");
    const vec3 f = yawDir(q.yaw), r{-f.z, 0, f.x};
    look(("pad" + std::to_string(i)).c_str(), q.p + f * 10 - r * 9 + vec3{0, 5, 0}, q.p + vec3{0, 1.3f, 0});
  }
}
static void police4() {  // the police fly the same model
  const vec3 o = land(AIRFIELD[0] + vec3{0, 0, 40});
  player.toFoot(o, 0);
  run(.2f);
  LawS &l = game.cur.law;
  l.heli = true;
  l.p = o + vec3{0, 12, 0};
  l.q = qaxis({0, 1, 0}, .4f);
  l.beam = o + vec3{20, 0, 4};
  l.rotor = 1;
  look("police", l.p + qrot(l.q, {7, 1.5f, -8}), l.p + vec3{-1, 1.2f, 0}, .75f);
  gEnv.hour = 21.5f;
  look("police-night", l.p + qrot(l.q, {7, 1.5f, -8}), l.p + vec3{-1, 1.2f, 0}, .75f);
  gEnv.hour = 15.5f;
  l.heli = false;
}

int main(int argc, char **argv) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  if (argc > 1) dir = argv[1];
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(W_, H_);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.warm(0, W_, H_, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;
  gEnv.hour = 15.5f;
  gEnv.rate = gEnv.rain = gEnv.wet = gEnv.fog = 0;
  const std::string only = argc > 2 ? argv[2] : "";
  static const std::pair<const char *, void (*)()> PARTS[] = {{"flying", flying}, {"landing", landing}, {"roof", roof}, {"low", low}, {"pads", pads}, {"police", police4}, {"bail", bail}, {"crashes", crashes}};
  for (auto &q : PARTS)
    if (only.empty() || only == q.first) q.second();
  W.shut();
  egl.shutdown();
  printf(bad ? "HELICOPTER FAILED: %d\n" : "HELICOPTER PASSED\n", bad);
  return bad != 0;
}
