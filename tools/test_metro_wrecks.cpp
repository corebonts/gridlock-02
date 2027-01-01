// What can be broken in the metro: each kind of thing in a station goes by shots and by a blast, its solids, lights and edges with it, and it is still broken when
// one comes back. Nothing is broken through a floor.
//   run_game_test.sh tools/test_metro_wrecks.cpp --dev -- [shots|blast|maps]
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static int bad = 0;
#define CHECK(x, ...) \
  do { \
    if (!(x)) bad++, printf("FAIL " __VA_ARGS__), puts(""); \
  } while (0)

static void go(int stop, float s, float o, float up) {
  const metro::Stop &q = metro::map().stop[stop];
  hero.p = metro::map().world(q.def->line, q.s + s, o, up);
  W.stream(hero.p, {}, true);
  player.toFoot(hero.p, 0);
  game.tick(false);
  gDestruct.lastCamPos = hero.p;
}
template <class F>
static void fits(float r, F &&f) {
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE)
      for (Fitting &q : t->fits)
        if (len(q.c - hero.p) < r) f(*t, q);
}
static int gone(const Tile &t, const Fitting &f) {  // solids that are out of the way
  int n = 0;
  for (int i = 0; i < f.nsol; i++) n += W.sol[t.sol0 + f.sol0 + i].yb < W.sol[t.sol0 + f.sol0 + i].y0;
  return n;
}
static void shots() {
  int seen[FIT_N] = {};
  for (int stop : {3, 11}) {
    gDestruct.clear();
    const float y = metro::map().stop[stop].def->line == metro::LN_B ? metro::DEEP + metro::PLAT_H : metro::MEZZ_Y;
    go(stop, -20, 2.5f, y + .1f);
    struct One {
      vec3 c;
      FitKind k;
    };
    std::vector<One> broken;
    int had[FIT_N] = {};
    fits(60, [&](Tile &t, Fitting &f) {
      const int shots = (int)ceilf(FIT_HP[f.kind] / .35f);
      const vec3 side = f.kind == FIT_GATE ? vec3{0, 1, 0} : f.h.x > f.h.z ? vec3{0, 0, 1} : vec3{1, 0, 0};
      const vec3 from = f.c + side * (dot(f.h, side) + .5f);
      bool free = had[f.kind] < 2;
      fits(70, [&](Tile &, Fitting &q) { free &= &q == &f || q.down || fabsf(q.c.x - from.x) > q.h.x + .3f || fabsf(q.c.y - from.y) > q.h.y + .3f || fabsf(q.c.z - from.z) > q.h.z + .3f; });
      if (!free) return;  // enough of these, or something else stands before it
      had[f.kind]++;
      for (int i = 0; i < shots; i++) {
        CHECK(!f.down, "%s: a thing of kind %d went after %d of %d shots", metro::stopDefs()[stop].name, f.kind, i, shots);
        CHECK(gDestruct.shootFit(from, -side, 1, .351f, 0), "kind %d was not hit", f.kind);
        if (f.down) break;
      }
      CHECK(f.down, "kind %d still stands", f.kind);
      CHECK(gone(t, f) == f.nsol, "kind %d: %d of %d solids are gone", f.kind, gone(t, f), f.nsol);
      for (int i = 0; i < f.nlight; i++) CHECK(t.lights[f.light0 + i].p.y < -1e4f, "a broken lamp shines");
      CHECK(!f.wreck.mesh.v.empty() || f.kind == FIT_LAMP, "kind %d leaves nothing", f.kind);
      broken.push_back({f.c, f.kind});
      seen[f.kind]++;
    });
    for (int i = 0; i < 90; i++) {
      game.tick(false);
    }
    size_t pieces = gDestruct.pieces.size();
    CHECK(pieces > 3, "only %zu pieces fell", pieces);
    for (const auto &a : gDestruct.pieces) CHECK(a.p.y < -2 && a.p.y > -20, "a piece left the station: %.1f %.1f %.1f", a.p.x, a.p.y, a.p.z);
    auto count = [&](bool want) {
      int n = 0;
      for (const One &b : broken) fits(90, [&](Tile &t, Fitting &f) { n += len(f.c - b.c) < .01f && f.kind == b.k && f.down == want && gone(t, f) == (want ? f.nsol : 0); });
      return n;
    };
    // away and back again
    const vec3 here = hero.p;
    hero.p = {here.x, 1, here.z > 0 ? -1100.f : 900.f};
    W.stream(hero.p, {}, true);
    int left = 0;
    fits(1e9f, [&](Tile &, Fitting &f) { left += len(f.c - here) < 60; });
    CHECK(!left, "the station was not put away: %d things", left);
    hero.p = here;
    W.stream(hero.p, {}, true);
    CHECK(count(true) == (int)broken.size(), "%d of %zu are still broken after coming back", count(true), broken.size());
    for (const One &b : broken) {
      bool found = false;
      fits(90, [&](Tile &, Fitting &f) { found |= len(f.c - b.c) < .01f && f.kind == b.k && f.down; });
      CHECK(found, "kind %d at %.2f %.2f %.2f is whole again", b.k, b.c.x, b.c.y, b.c.z);
    }
    gDestruct.clear();
    CHECK(count(false) == (int)broken.size(), "%d of %zu were mended", count(false), broken.size());
  }
  for (int k = 0; k < FIT_N; k++) CHECK(seen[k], "no thing of kind %d anywhere", k);
}
static void blast() {
  gDestruct.clear();
  go(4, -20, 6.6f, -10.4f);  // on the platform, close to a column
  Fitting *col = nullptr;
  float best = 1e9f;
  fits(20, [&](Tile &, Fitting &f) {
    if (f.kind == FIT_COLUMN && f.c.y < metro::MEZZ_Y && len(f.c - hero.p) < best) best = len(f.c - hero.p), col = &f;
  });
  CHECK(col, "no column");
  if (!col) return;
  const vec3 at = col->c + vec3{.9f, -.8f, 0};
  gDestruct.onRocketHit(at, {0, 1, 0}, -1, 1.3f, false, 0);
  CHECK(col->down, "a rocket beside a column leaves it standing, %.1f hp", col->hp);
  int near = 0, through = 0;
  fits(20, [&](Tile &, Fitting &f) {
    near += f.down && f.c.y < metro::MEZZ_Y;
    through += f.down && f.c.y > metro::MEZZ_Y;
  });
  CHECK(near > 1, "only %d things broke", near);
  CHECK(!through, "%d things broke through the ceiling", through);
  for (int i = 0; i < 60; i++) game.tick(false);
  gDestruct.clear();
  // a charge on the street above does nothing below
  go(4, -20, 6.6f, -10.4f);
  gDestruct.onBlast({hero.p.x, .5f, hero.p.z}, 2.5f, 0, {0, 1, 0}, -1);
  int down = 0;
  fits(40, [&](Tile &, Fitting &f) { down += f.down; });
  CHECK(!down, "%d things broke under the street", down);
}
static void maps() {  // every stop that is open is on the one map and on the diagram of its line
  for (int i = 0; i < (int)metro::map().stop.size(); i++) {
    const metro::Stop &q = metro::map().stop[i];
    if (!metroOpen(q)) continue;
    const vec2 p = metroOnMap(i);
    CHECK(p.x > .03f && p.x < .97f && p.y > .03f && p.y < .97f, "%s is off the map: %.2f %.2f", q.def->name, p.x, p.y);
    const auto v = metroStops(q.def->line);
    CHECK(std::find(v.begin(), v.end(), i) != v.end(), "%s is not on the diagram of its line", q.def->name);
  }
  for (const metro::BuiltDef &b : metro::builtDefs())
    if (metroOpen(b.line)) CHECK(metroMaps.strip[b.line].z != 0, "line %s has no diagram", metro::lineDefs()[b.line].letter);
}

int main(int c, char **v) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const std::string only = c > 1 ? v[1] : "";
  linux_host::initLinuxFonts("");
  gLinuxNoAudio = true;
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(320, 180);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.warm(0, 320, 180, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;
  missions.done = (1u << DEF_N) - 1;
  gEnv.rate = 0;
  if (only.empty() || only == "shots") shots();
  if (only.empty() || only == "blast") blast();
  if (only.empty() || only == "maps") maps();
  printf("metro wrecks: %s\n", bad ? "FAILED" : "all good");
  assert(!bad);
  return 0;
}
