// The Palisade Heights Golf Club: its land, water and lines of play, the electric carts and where they are parked.
//   ./tools/run_game_test.sh tools/test_golf.cpp --dev [-- DIR|- [part]]
// With DIR, pictures go there as PPM.
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static int bad = 0;
#define CHECK(x, ...)                                                  \
  do {                                                                 \
    if (!(x)) printf("FAIL line %d: %s  ", __LINE__, #x), printf(" " __VA_ARGS__), puts(""), bad++; \
  } while (0)
static std::string dir;
static constexpr int W_ = 1280, H_ = 720;
static const Golf::Land &G() { return Golf::land(); }

static void run(float seconds) {
  for (int i = 0; i < int(seconds / DT + .5f); i++) {
    game.tick(true);
    memset(game.in.hit, 0, sizeof game.in.hit);
    memset(game.in.rel, 0, sizeof game.in.rel);
  }
}
static void look(const char *name, vec3 eye, vec3 at, float fov = .8f) {
  if (dir.empty()) return;
  View v;
  v.eye = eye, v.at = at, v.fov = fov;
  game.shown = game.cur;
  game.shown.hour = gEnv.hour;
  for (int i = 0; i < 3; i++) {
    R.lite = false, R.scale = 1, R.gpuMs = 0;
    game.renderWorld(v, 0, W_, H_, 1);
  }
  glFinish();
  const bool ok = linux_host::writePpmScreenshot(dir + "/" + name + ".ppm", W_, H_);
  assert(ok && "run from the repository root");
  bad += linux_host::drainGlErrors(name);
}
static void onFoot(vec3 p) {
  W.stream(p, {}, true);
  player.toFoot(onLand(p), 0);
  hero.hp = 1;
}

// The land is continuous, joins the plain around it without a step, and holds its water.
static void ground() {
  float step = 0;
  for (float x = Golf::X0 - 20; x < Golf::X1 + 20; x += 1.3f)
    for (float z = Golf::Z0 - 20; z < Golf::Z1 + 20; z += 1.3f) step = std::max(step, fabsf(terrainY(x + .1f, z) - terrainY(x, z)));
  CHECK(step < .16f, "a step of %.2f m in the land", step);
  CHECK(waterY({Golf::LAKE.x, 0, Golf::LAKE.y}) > terrainY(Golf::LAKE.x, Golf::LAKE.y) + 1, "the lake is dry");
  CHECK(waterY({Golf::POND5.x, 0, Golf::POND5.y}) > terrainY(Golf::POND5.x, Golf::POND5.y) + .5f, "the pond is dry");
  for (int k = 0; k < Golf::HOLES; k++) {
    const vec2 t = G().teeAt(k), c = G().cup(k);
    CHECK(G().lie(t.x, t.y) == Golf::L_TEE, "hole %d has no tee", k + 1);
    CHECK(G().lie(c.x, c.y) == Golf::L_GREEN, "hole %d: the cup is not on the green", k + 1);
    float s;
    CHECK(G().along(G().mid[k], c, &s) < 12, "hole %d ends away from its green", k + 1);
  }
}
// Nothing solid stands in the line of play or in the way of a cart, and what one sees is what one stands on.
static void clear() {
  auto check = [](vec2 p, const char *what, int k) {
    const float y = terrainY(p.x, p.y);
    const Ground g = W.ground(p.x, p.y, y + 1.2f);
    CHECK(fabsf(g.y - y) < .35f, "%s %d: %.2f instead of %.2f at %.0f, %.0f", what, k + 1, g.y, y, p.x, p.y);
    const float t = W.ray({p.x, y + 30, p.y}, {0, -1, 0}, 60);
    CHECK(t > 29, "%s %d: something %.1f m above the ground at %.0f, %.0f", what, k + 1, 30 - t, p.x, p.y);
  };
  for (int k = 0; k < Golf::HOLES; k++)
    for (const vec2 &p : G().mid[k]) {
      W.stream({p.x, terrainY(p.x, p.y), p.y}, {}, true);
      check(p, "hole", k);
    }
  for (size_t k = 0; k < G().way.size(); k++)
    for (size_t i = 0; i < G().way[k].size(); i += 3) {
      const vec2 p = G().way[k][i];
      if (G().water(p.x, p.y) > terrainY(p.x, p.y) - .3f) continue;  // a bridge
      W.stream({p.x, terrainY(p.x, p.y), p.y}, {}, true);
      check(p, "path", (int)k);
    }
}
// The club's carts stand where they were put, upright.
static void parked() {
  auto count = [](vec3 p, float r) {
    int n = 0;
    for (auto &c : cars.v)
      if (c.on && c.kind == VK_GOLFCART && len(flat(c.p - p)) < r) n++;
    return n;
  };
  const vec3 barn{-2405, NJ_Y, -903};
  onFoot(barn);
  run(4);
  const int n = count(barn, 26);
  printf("  %d carts at the barn\n", n);
  CHECK(n >= 7);
  for (auto &c : cars.v)
    if (c.on && c.kind == VK_GOLFCART) CHECK(!c.wrecked && qrot(c.q, {0, 1, 0}).y > .9f && len(c.v) < .3f, "a cart at %.1f, %.1f", c.p.x, c.p.z);
  look("carts_barn", {-2402, 42.6f, -899}, {-2410, 40.6f, -917});
  look("carts_yard", {-2416, 41.8f, -893.5f}, {-2421, 40.7f, -899.5f});
  int tees = 0;
  for (int k : {0, 1, 2, 4, 6, 7, 8}) {
    const vec2 t = G().teeAt(k);
    onFoot({t.x, 0, t.y});
    run(1.5f);
    const int m = count({t.x, 0, t.y}, 34);
    tees += m > 0;
    if (!m) printf("  no cart at tee %d\n", k + 1);
    if (k == 0) look("tee1", {t.x + 12, terrainY(t.x, t.y) + 4, t.y + 7}, {t.x - 4, terrainY(t.x, t.y), t.y - 6});
  }
  CHECK(tees >= 5, "carts at %d tees", tees);
}
// It drives every path from one end to the other, keeps its wheels down and reaches its own modest speed.
static void drive() {
  int id = -1;
  float top = 0;
  for (size_t k = 0; k < G().way.size(); k++) {
    const auto &p = G().way[k];
    if (p.size() < 4) continue;
    const vec2 d = p[2] - p[0];
    const vec3 at{p[0].x, 0, p[0].y};
    onFoot(at);
    for (auto &c : cars.v)
      if (c.on) cars.remove(c.id);
    id = cars.spawn(VK_GOLFCART, onLand(at), atan2f(d.y, d.x), VM_PARKED);
    assert(id >= 0);
    player.enter(id);
    Vehicle &c = cars.v[id];
    float length = 0, t = 0, slow = 0;
    for (size_t i = 0; i + 1 < p.size(); i++) length += sqrtf(Golf::Land::len2(p[i + 1] - p[i]));
    size_t next = 1;
    for (; t < length / 3 + 15 && next + 1 < p.size(); t += DT) {
      while (next + 1 < p.size() && Golf::Land::len2(vec2{c.p.x, c.p.z} - p[next]) < 20) next++;
      const float want = atan2f(p[next].y - c.p.z, p[next].x - c.p.x), off = wrapPi(want - c.yaw());
      game.in.lx = clampf(off * 2.2f, -1, 1);
      game.in.rt = fabsf(off) > .7f ? .35f : 1;
      if (int(t / DT) % 60 == 0) W.stream(c.p, c.v, true);
      game.tick(true);
      hero.hp = 1;
      slow = len(c.v) < .5f ? slow + DT : 0;
      if (slow > 6) break;
      top = std::max(top, len(flat(c.v)));
      if (qrot(c.q, {0, 1, 0}).y < .6f) break;
    }
    CHECK(next + 1 >= p.size(), "path %d: stuck at point %d of %d, %.0f, %.0f (%.1f m/s, slope %.2f)", (int)k, (int)next, (int)p.size(), c.p.x, c.p.z, len(c.v), c.fwd().y);
    for (auto &o : cars.v)
      if (o.on && o.id != id && next + 1 < p.size() && len(o.p - c.p) < 4) printf("  a %s in the way at %.1f, %.1f\n", o.s().name, o.p.x, o.p.z);
    printf("  path %d: %.0f m in %.0f s\n", (int)k, length, t);
    game.in = Input();
  }
  printf("  top speed %.1f km/h\n", top * 3.6f);
  CHECK(top > 5.5f && top < 8.6f);
  if (id >= 0 && !dir.empty()) {
    const Vehicle &c = cars.v[id];
    look("driving", c.p + yawDir(c.yaw() + .7f) * 4.6f + vec3{0, 1.1f, 0}, c.p + vec3{0, .1f, 0});
  }
}

int main(int argc, char **argv) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  if (argc > 1 && strcmp(argv[1], "-")) dir = argv[1];
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(W_, H_);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.warm(0, W_, H_, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;
  gEnv.hour = 15;
  gEnv.rate = gEnv.rain = gEnv.wet = gEnv.fog = 0;
  const std::string only = argc > 2 ? argv[2] : "";
  static const std::pair<const char *, void (*)()> PARTS[] = {{"ground", ground}, {"clear", clear}, {"parked", parked}, {"drive", drive}};
  for (auto &q : PARTS)
    if (only.empty() || only == q.first) {
      const auto t0 = std::chrono::steady_clock::now();
      printf("%s\n", q.first);
      q.second();
      printf("  %.1f s\n", std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count());
    }
  W.shut();
  egl.shutdown();
  printf(bad ? "GOLF FAILED: %d\n" : "GOLF PASSED\n", bad);
  assert(!bad);
  return 0;
}
