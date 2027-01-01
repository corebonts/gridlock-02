// The collision grid gives the same answers as a plain search through all solids: after loading, moving on, collapse and with solids that move.
//   ./tools/run_game_test.sh tools/test_world_queries.cpp --dev
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>
#include <set>

static int bad = 0;
static void check(bool ok, const char *where, const char *what, vec3 p) {
  if (!ok && bad++ < 20) printf("FAIL  %s: %s at %.2f %.2f %.2f\n", where, what, p.x, p.y, p.z);
}
static float any(float a, float b) { return a + (b - a) * (rand() / (float)RAND_MAX); }

// Everything that is in the grid, which has to be exactly what the live tiles own and what was put in by itself.
static std::set<int> inGrid(const char *where) {
  std::set<int> in;
  for (auto &c : W.cell) in.insert(c.begin(), c.end());
  for (auto &t : W.tile)
    for (int i = t->sol0; t->state == Tile::LIVE && i < t->sol0 + t->nsol; i++) check(in.count(i), where, "a solid of a live tile is missing", {W.sol[i].cx, 0, W.sol[i].cz});
  for (auto &g : W.sSol.gap)
    for (int i = g.first; i < g.first + g.second; i++) check(!in.count(i), where, "a solid that is gone is still there", {W.sol[i].cx, 0, W.sol[i].cz});
  for (int i : in) check(i < W.sSol.top && W.mark.size() == W.sol.size(), where, "index out of range", {(float)i, 0, 0});
  return in;
}
static void compare(const char *where, vec3 mid) {
  const std::set<int> in = inGrid(where);
  for (int n = 0; n < 1500; n++) {
    const vec3 p = mid + vec3{any(-120, 120), any(-1, 30), any(-120, 120)};
    const Ground g = W.ground(p.x, p.z, p.y);
    float u, v, top = -1e9f;
    bool touch = false;
    for (int i : in) {
      const Solid &s = W.sol[i];
      if (W.cone(s)) continue;
      if (s.local(p.x, p.z, u, v) && s.top(u) <= p.y) top = std::max(top, s.top(u));
      vec2 w;
      touch |= s.y0 <= p.y + 1.8f && s.local(p.x, p.z, u, v, .4f) && s.top(clampf(u, -s.hx, s.hx)) > p.y + .4f && s.push(p.x, p.z, .4f, w);
    }
    check(g.id >= 0 ? g.y == top : g.y >= top, where, "ground", p);
    vec3 q = p, nn;
    check(W.collide(q, .4f, .4f, 1.8f, nn) == touch, where, "collide", p);

    const vec3 d = norm(vec3{any(-1, 1), any(-.3f, .3f), any(-1, 1)});
    float far = 90;
    for (int i : in)
      if (!W.sol[i].thin && W.sol[i].yb >= W.sol[i].y0) far = std::min(far, W.sol[i].hit(p, d, far));
    int who = -1;
    const float seen = W.ray(p, d, 90, false, &who);
    const bool slope = who >= 0 && (W.sol[who].t == SOL_WEDGE || W.sol[who].t == SOL_QUARTER);  // sampled along the ray, from what has been hit before
    check(fabsf(seen - far) < (slope ? .1f : .01f), where, "ray", p);

    const float r = any(.2f, 20);
    std::multiset<int> got;
    for (int i : W.list(p, r)) got.insert(i);
    for (int i : got) check(got.count(i) == 1, where, "near names a solid twice", p);
    for (int i : in) {
      const vec2 e = W.sol[i].reach();
      if (fabsf(W.sol[i].cx - p.x) < e.x + std::min(r, World::PAD) && fabsf(W.sol[i].cz - p.z) < e.y + std::min(r, World::PAD)) check(got.count(i), where, "near misses a solid", p);
    }
    if (n % 50) continue;
    // a question asked inside a question must not make the outer one skip anything
    std::set<int> outer;
    W.near(p.x, p.z, 20, [&](int i, const Solid &s) {
      outer.insert(i);
      W.list({s.cx, 0, s.cz}, 20);
      W.ray(p, d, 30);
      return false;
    });
    for (int i : W.list(p, 20)) check(outer.count(i), where, "a question inside a question hid a solid", p);
  }
  printf("%s: %zu solids compared, %d wrong so far\n", where, in.size(), bad);
}

int main() {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  srand(7);
  gStory = false;
  gLinuxNoAudio = true;
  linux_host::initLinuxFonts("");
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(320, 180);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.mode = Game::PLAY;
  front.title = false;

  const vec3 midtown{avX(3) + 10.5f, 0, -50}, park{600, 0, -1060};
  W.stream(midtown, {}, true);
  compare("midtown", midtown);
  W.stream(park, {}, true);
  compare("park", park);
  W.stream(midtown, {}, true);
  compare("back in midtown", midtown);

  Solid s{};
  s.t = SOL_BOX;
  s.hx = 3, s.hz = 9, s.cs = 1;
  s.y0 = 0, s.ya = s.yb = 4;
  s.cx = midtown.x, s.cz = midtown.z;
  const int id = W.addDynSolid(s);
  for (int k = 0; k < 40; k++) {
    s.cx += 7;
    s.cs = cosf(k * .3f), s.sn = sinf(k * .3f);
    W.updateDynSolid(id, s);
  }
  compare("a solid that moved", {s.cx, 0, s.cz});

  // the same tile built anew, as after a collapse
  Tile *t = nullptr;
  for (auto &q : W.tile)
    if (q->state == Tile::LIVE && q->kind == TK_BLOCK && q->nprop > 3 && (!t || q->dist(midtown) < t->dist(midtown))) t = q.get();
  assert(t);
  W.breakProp(t->prop0 + 1);
  const Prop broken = W.props[t->prop0 + 1];
  World::RebuildResult res;
  res.tileId = t->id;
  res.revision = t->requested;
  res.kit.reset(W.assemble(*t));
  W.applyTileRebuild(res);
  bool still = false;
  for (int i = t->prop0; i < t->prop0 + t->nprop; i++) still |= W.props[i].broken && len(W.props[i].p - broken.p) < .35f;
  check(still, "rebuilt tile", "a prop that was knocked down stands again", broken.p);
  compare("rebuilt tile", midtown);

  printf(bad ? "%d FAILED\n" : "all good\n", bad);
  if (bad) return 1;
  return 0;
}
