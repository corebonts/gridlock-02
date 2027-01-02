// What can be broken in the metro: each kind of thing in a station goes by shots and by a blast, its solids, lights and edges with it, and it is still broken when
// one comes back. Nothing is broken through a floor. A train: bullets go through panes and steel and hit who sits behind, parts come off and travel along.
//   run_game_test.sh tools/test_metro_wrecks.cpp --dev -- [shots|blast|maps|train]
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

// A train that stands at a station with its doors open, the player beside it on the platform.
static int standing(int &car) {
  hero.p = metro::map().world(metro::LN_A, metro::map().stop[4].s + 8, 7, -10.4f);
  W.stream(hero.p, {}, true);
  player.toFoot(hero.p, 0);
  for (float t = 0; t < 400; t += DT) {
    metroTrains.step(DT);
    for (size_t i = 0; i < metroTrains.train.size(); i++)
      if (const auto &q = metroTrains.train[i]; q.now.stands && q.now.here == 4 && q.now.since > 4 && q.now.left > 9 && q.car[0].local(hero.p).y > 0)
        for (int c = 0; c < Metro::CARS; c++)
          if (fabsf(q.car[c].local(hero.p).x) < TrainPlan::HL) {
            car = c;
            return (int)i;
          }
  }
  return -1;
}
static void train() {
  using P = TrainPlan;
  const auto &part = P::parts();
  for (size_t i = 0; i < part.size(); i++) {
    CHECK(part[i].hi.x > part[i].lo.x && part[i].hi.y > part[i].lo.y && part[i].hi.z > part[i].lo.z, "part %zu has no size", i);
    if (part[i].kind == P::LEAF) CHECK(part[i].leaf == (int)i && part[i + 4 * P::DOORS].leaf == (int)i, "leaf %zu is not where leaf() says", i);
    if (part[i].kind != P::PANE) CHECK(!trainPart(0, (int)i).i.empty() && !trainPart(1, (int)i).i.empty(), "part %zu has no mesh", i);
  }
  CHECK(part[P::PANEL0].kind == P::PANEL && part[P::LAMP0].kind == P::LAMP && part[P::BENCH0].kind == P::BENCH && part.back().kind == P::VENT, "the order of the parts is not that of the constants");
  gDestruct.clear();
  int car = 0;
  const int k = standing(car);
  CHECK(k >= 0, "no train came");
  if (k < 0) return;
  auto &T = metroTrains.train[k];
  const int key = k * Metro::CARS + car;
  const CarPose &q = T.car[car];
  gDestruct.lastCamPos = hero.p;
  for (int i = 0; i < 40; i++) metroTrains.step(DT);
  auto fire = [&](vec3 a, vec3 b, float dmg) {  // in the measures of the car
    const vec3 o = q.world(a), d = norm(q.world(b) - o);
    return player.bullet(o, d, 30, dmg, DR_PLAYER, -1);
  };
  // glass: a star, then it falls out, and then there is nothing in the way
  const float e = sgn(q.local(hero.p).z), from = e * 4;  // the side of the platform
  const int pane = e > 0 ? 7 : 2;
  const P::Part &g = part[pane];
  const vec3 mid = (g.lo + g.hi) * .5f;
  auto shot = [&](float dmg) { return fire({mid.x + .3f, mid.y + .1f, from}, {mid.x + .3f, mid.y + .1f, 0}, dmg); };
  const float far = shot(.35f);
  CHECK(far > 4.6f, "the bullet stopped at the window after %.1f m", far);
  CHECK(metroTrains.hurt[key].mark.size() >= 2 && metroTrains.hurt[key].mark[0].glass, "no star in the glass");
  CHECK(metroTrains.stands(key, pane), "one pistol shot took the whole pane out");
  shot(.35f);
  CHECK(!metroTrains.stands(key, pane), "the pane still stands");
  const auto way = metroTrains.path(q.world({mid.x, mid.y, from}), q.turn({0, 0, -e}), 4);
  CHECK(way.empty(), "%zu things in the empty window", way.size());
  // steel: holes inside and outside, and a bullet that has lost some of its force
  const size_t marks = metroTrains.hurt[key].mark.size();
  const auto steel = metroTrains.path(q.world({mid.x - 1.1f, 1.9f, from}), q.turn({0, 0, -e}), 4);
  CHECK(steel.size() == 1 && steel[0].what == Metro::STEEL, "%zu things in the wall", steel.size());
  const float left = metroTrains.pierce(steel, q.world({mid.x - 1.1f, 1.9f, from}), q.turn({0, 0, -e}), 4, .35f, 0);
  CHECK(left < .3f && left > .1f && metroTrains.hurt[key].mark.size() == marks + 2, "%.2f left, %zu new marks", left, metroTrains.hurt[key].mark.size() - marks);
  for (const auto &m : metroTrains.hurt[key].mark) CHECK(fabsf(fabsf(m.p.z) - P::HW) < .2f || fabsf(m.p.z) < P::HW, "a mark hangs in the air at %.2f %.2f %.2f", m.p.x, m.p.y, m.p.z);
  // somebody in the car, seen from outside, is hit through the wall
  int hits = 0, tried = 0;
  for (int i = 0; i < NPC_ALL && tried < 4; i++) {
    const auto &n = life.npc[i];
    if (!n.on || n.rag >= 0) continue;
    const vec3 l = q.local(n.p);
    if (fabsf(l.x) > P::HL - .5f || fabsf(l.z) > P::IW || l.y < 0 || l.y > 2) continue;
    tried++;
    const float hp = n.hp;
    fire({l.x, l.y + .9f, e * 3.2f}, {l.x, l.y + .9f, l.z}, .7f);
    hits += life.npc[i].hp < hp || life.npc[i].rag >= 0 || !life.npc[i].on;
  }
  printf("  %d of %d passengers were hit through the side of the car\n", hits, tried);
  CHECK(tried > 0 && hits == tried, "%d of %d passengers were hit", hits, tried);
  // a blast beside a door
  gDestruct.onRocketHit(q.world({P::DOOR_X[1], 1.6f, e * 2.6f}), {0, 1, 0}, -1, 1.5f, false, 0);
  int gone[P::KINDS] = {};
  for (size_t i = 0; i < part.size(); i++) gone[part[i].kind] += !metroTrains.stands(key, (int)i);
  printf("  a rocket took %d panes, %d leaves, %d panels, %d lamps, %d benches\n", gone[P::PANE], gone[P::LEAF], gone[P::PANEL], gone[P::LAMP], gone[P::BENCH]);
  CHECK(gone[P::PANE] > 3 && gone[P::LEAF] > 1 && gone[P::PANEL] > 0, "too little came off");
  size_t pieces = gDestruct.pieces.size();
  CHECK(pieces > 2, "only %zu pieces fell", pieces);
  // nobody goes on sitting on a bench that is gone
  for (size_t i = 0; i < part.size(); i++)
    if (part[i].kind == P::BENCH) metroTrains.breakPart(key, (int)i, {0, 0, 0}, 0);
  for (int i = 0; i < 90; i++) metroTrains.step(DT);
  int sit = 0, there = 0;
  for (const auto &w : metroPeople.who)
    if (w.st == MetroPeople::RIDE && w.train == k && w.car == car) there++, sit += w.sit > 0;
  CHECK(!sit, "%d of %d sit in the air", sit, there);
  // one lies in the car and rides along
  gDestruct.clear();
  metroTrains.breakPart(key, P::LAMP0 + 1, {0, 0, 0}, 0);
  for (int i = 0; i < 200; i++) gDestruct.step(DT);
  const int id = gDestruct.pieces.back().id;
  for (float t = 0; t < 30; t += DT) metroTrains.step(DT);
  bool rides = false;
  for (const auto &a : gDestruct.pieces) rides |= a.id == id && T.car[car].holds(a.p, .2f);
  CHECK(rides && !T.now.stands, "what fell in the car did not ride along (%.0f m/s)", T.now.v);
  gDestruct.clear();
  CHECK(metroTrains.stands(key, pane) && metroTrains.path(T.car[car].world({mid.x, mid.y, from}), T.car[car].turn({0, 0, -e}), 4).size() == 1, "the train was not mended");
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
  if (only.empty() || only == "train") train();
  printf("metro wrecks: %s\n", bad ? "FAILED" : "all good");
  assert(!bad);
  return 0;
}
