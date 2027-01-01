// The planes and the helicopter (how that one flies: test_helicopter.cpp): whoever flies one sits in its cockpit, on the ground and in the air. Run from the repository root with
//   ./tools/run_game_test.sh tools/test_planes.cpp --dev                        the checks
//   linux/build/tests/test_planes-dev "" hudson                                 the checks of one plane, once built; the three can run side by side
//   ./tools/run_game_test.sh tools/test_planes.cpp --dev -- DIR [plane] [shot]  pictures of every plane into DIR, as PPM
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static const int W_ = 1280, H_ = 720;
static int bad = 0;
static void check(bool ok, const char *plane, const char *what) {
  printf("%s  %s: %s\n", ok ? "ok  " : "FAIL", plane, what);
  bad += !ok;
}
static void run(int ticks) {
  for (int i = 0; i < ticks; i++) {
    game.tick(true);
    memset(game.in.hit, 0, sizeof game.in.hit);
    memset(game.in.rel, 0, sizeof game.in.rel);
  }
}
// How many times the ray crosses the model, up to a distance.
static int walls(const Mesh &m, vec3 o, vec3 d, float far) {
  int n = 0;
  for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
    const vec3 a = m.v[m.i[i]].p, e = m.v[m.i[i + 1]].p - a, f = m.v[m.i[i + 2]].p - a, p = cross(d, f);
    const float det = dot(e, p);
    if (fabsf(det) < 1e-9f) continue;
    const vec3 s = o - a, q = cross(s, e);
    const float u = dot(s, p) / det, v = dot(d, q) / det, t = dot(f, q) / det;
    n += u >= 0 && v >= 0 && u + v <= 1 && t > 0 && t < far;
  }
  return n;
}
static void pilot(const Vehicle &c, const char *when) {
  const VehSpec &s = c.s();
  const Mesh &shell = carArt.shape[c.kind];
  const Skel &k = game.cur.sk;
  auto in = [&](int j) { return c.local(k.j[j]); };
  printf("%s %s: pelvis %.2f %.2f %.2f, head %.2f %.2f %.2f\n", s.name, when, in(J_PELVIS).x, in(J_PELVIS).y, in(J_PELVIS).z, in(J_HEAD).x, in(J_HEAD).y, in(J_HEAD).z);
  check(len(in(J_PELVIS) - s.seat) < .16f, s.name, "he sits on the seat");
  check(walls(shell, in(J_PELVIS), {0, -1, 0}, 3) > 0, s.name, "there is a floor under him");
  check(walls(shell, in(J_HEAD), {0, 1, 0}, 3) > 0, s.name, "there is a canopy or a roof over his head");
  bool shut = true;
  for (int j : {(int)J_HEAD, (int)J_PELVIS, (int)J_SHL, (int)J_SHR, (int)J_HAL, (int)J_HAR, (int)J_ANL, (int)J_ANR})
    for (float z : {-1.f, 1.f}) shut &= walls(shell, in(j), norm({.013f, .017f, z}), 3) > 0;
  check(shut, s.name, "head, trunk, hands and feet are between its sides");
}
static void shot(const std::string &path, vec3 eye, vec3 at, float fov) {
  View v;
  v.eye = eye;
  v.at = at;
  v.fov = fov;
  game.shown = game.cur;
  game.shown.hour = gEnv.hour;
  for (int i = 0; i < 3; i++) {
    R.lite = false;
    R.scale = 1;
    R.gpuMs = 0;
    game.renderWorld(v, 0, W_, H_, 1);
  }
  glFinish();
  const bool ok = linux_host::writePpmScreenshot(path, W_, H_);
  assert(ok);
  bad += linux_host::drainGlErrors(path.c_str());
}

// A take-off northwards, starting past the parked planes, with the stick pushed aside for a while: when = 0 during the roll, 1 as the wheels leave the
// ground. The plane has to survive it, and still turn properly once it is up.
static void takeOff(int kind, int when, float stick, float hold) {
  const VehSpec &s = VEH[kind];
  const vec3 p = AIRFIELD[0] + vec3{0, 0, 90};
  game.in = Input();
  W.stream(p, {}, true);
  player.toFoot(onLand(p + vec3{12, 0, 0}), -PI / 2);
  const int id = cars.spawn(kind, onLand(p), -PI / 2, VM_SIM);
  assert(id >= 0);
  Vehicle &c = cars.v[id];
  player.enter(id);
  run(10);
  game.in.down[K_UP] = true;
  for (int i = 0; i < 1200 && !c.wrecked && (when ? !c.airborne : len(c.v) < 14); i++) run(1);
  const float yaw0 = c.yaw();
  float bank = 0, low = 1e9f;
  game.in.lx = stick;
  for (int i = 0; i < int(hold / DT) && !c.wrecked; i++) {
    run(1);
    bank = std::max(bank, fabsf(c.bank));
    for (float a : {-1.f, 1.f}) low = std::min(low, c.at({0, s.cy, a * s.half.z}).y - AIRFIELD[0].y);
  }
  const float turned = fabsf(wrapPi(c.yaw() - yaw0));
  game.in.lx = 0;
  for (int i = 0; i < int(2 / DT) && !c.wrecked; i++) run(1);
  char what[160];
  snprintf(what, sizeof what, "stick %+.1f for %.1f s %s: turned %.0f deg, bank %.0f deg, lowest wingtip %.2f m", stick, hold,
           when ? "at lift-off" : "in the roll", turned * 57.3f, bank * 57.3f, low);
  check(!c.wrecked, s.name, what);
  if (when && !c.wrecked) {
    c.p.y = AIRFIELD[0].y + 60;
    game.in.lx = stick < 0 ? -1.f : 1.f;
    run(int(1 / DT));
    check(fabsf(c.bank) > (kind == VK_HUDSON ? .6f : .95f), s.name, "full bank higher up");
  }
  game.in = Input();
  player.toFoot(onLand(p + vec3{12, 0, 0}), -PI / 2);
  cars.remove(id);
}

int main(int argc, char **argv) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const std::string dir = argc > 1 ? argv[1] : "", only = argc > 2 ? argv[2] : "", one = argc > 3 ? argv[3] : "";
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(W_, H_);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.warm(0, W_, H_, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;
  for (int kind : {VK_HUDSON, VK_FALCON, VK_VIPER, VK_HELI}) {
    const std::string slug = vehSlug(kind);
    if (!only.empty() && only != slug) continue;
    const VehSpec &s = VEH[kind];
    const vec3 p = AIRFIELD[0] + vec3{0, 0, 40};
    const float yaw = -PI / 2;
    game.in = Input();
    W.stream(p, {}, true);
    gEnv.hour = 15.5f;
    gEnv.rate = gEnv.rain = gEnv.wet = gEnv.fog = 0;
    player.toFoot(onLand(p + vec3{12, 0, 0}), yaw);
    run(5);
    const int id = cars.spawn(kind, onLand(p), yaw, VM_SIM);
    assert(id >= 0);
    Vehicle &c = cars.v[id];
    run(2);
    const float D = std::max(s.half.x, s.half.z);
    auto pic = [&](const char *name, vec3 e, vec3 a, float fov) {
      if (dir.empty() || (!one.empty() && one != name)) return;
      shot(dir + "/" + slug + "-" + name + ".ppm", c.at(e), c.at(a), fov);
    };
    const vec3 mid{0, s.cy, 0};
    pic("parked", {D * 1.25f, s.cy + D * .5f, -D * 1.35f}, mid, .75f);
    pic("side", {0, s.cy + .3f, -D * 2.3f}, mid, .7f);
    pic("top", {-D * .2f, D * 2.3f, .01f}, {0, 0, 0}, .75f);
    pic("nose", {s.half.x + 3.2f, s.cy + .5f, -2.6f}, {s.half.x * .3f, s.cy, 0}, .8f);
    player.enter(id);
    run(10);
    pilot(c, "parked");
    pic("pilot", s.seat + vec3{1.7f, 1.05f, -2.1f}, s.seat + vec3{0, .4f, 0}, .75f);
    // the fixed cameras of the replay, see mount() in replay.cpp
    if (!dir.empty())
      for (int v = 0; v < 3; v++) {
        Shot q;
        q.type = SH_CABIN, q.v = v, q.side = 1;
        vec3 e, a;
        Replay::mount(q, game.cur.veh_[id], e, a);
        pic(("cabin" + std::to_string(v)).c_str(), c.local(e), c.local(a), 1.0f);
      }
    c.airborne = true;
    c.p = p + vec3{-60, 90, 0};
    c.v = yawDir(yaw) * s.vmax * .7f;
    c.rpm = 6000;
    game.in.down[K_UP] = true;
    game.in.rt = .8f;
    game.in.ly = kind == VK_HELI ? 1.f : 0.f;
    run(50);
    game.in.down[K_RIGHT] = true;
    game.in.lx = .5f;
    run(35);
    check(c.airborne && !c.wrecked, s.name, "it flies");
    pilot(c, "in a turn");
    pic("chase", {-s.half.x - 10, s.cy + 4, 0}, {60, s.cy, 0}, 1.0f);
    pic("rear", {-D * 1.3f, s.cy + D * .5f, -D * 1.0f}, mid, .8f);
    pic("below", {D * .9f, s.cy - D * .8f, D * 1.1f}, mid, .8f);
    pic("front", {D * 1.25f, s.cy + D * .45f, D * .9f}, mid, .8f);
    gEnv.hour = 21.5f;
    pic("night", {-D * 1.3f, s.cy + D * .3f, -D * 1.1f}, mid, .8f);
    game.in = Input();
    player.toFoot(onLand(p + vec3{12, 0, 0}), yaw);
    cars.remove(id);
    // A crash throws the pilot out and spoils what comes after it in the same run, so the rest is skipped. One case by itself: its number as [shot].
    const int before = bad;
    for (int k = 0; kind != VK_HELI && dir.empty() && k < 12 && bad == before; k++) {
      static const float STICK[] = {.3f, 1, 1}, HOLD[] = {.5f, .25f, 1};
      if (one.empty() || atoi(one.c_str()) == k) takeOff(kind, k / 3 % 2, (k < 6 ? -1 : 1) * STICK[k % 3], HOLD[k % 3]);
    }
  }
  W.shut();
  egl.shutdown();
  printf(bad ? "PLANES FAILED: %d\n" : "PLANES PASSED\n", bad);
  return bad != 0;
}
