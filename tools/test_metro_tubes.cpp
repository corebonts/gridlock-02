// The deep line: its escalators carry the player up and down, and its passengers find from the street to the trains and back.
//   run_game_test.sh tools/test_metro_tubes.cpp --dev -- [belts|cabins|people]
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

static void belts() {
  const metro::Map &M = metro::map();
  for (const metro::Space &q : M.space) {
    if (q.kind != metro::SP_ESCALATOR || !q.built) continue;
    for (float o : {-metro::BELT_O, metro::BELT_O}) {
      const bool rises = metro::beltWay(q, o) > 0, up = q.yb > q.ya;
      const float lo = std::min(q.ya, q.yb), hi = std::max(q.ya, q.yb), foot = up ? q.s0 + metro::BELT_END : q.s1 - metro::BELT_END, head = up ? q.s1 - metro::BELT_END : q.s0 + metro::BELT_END, d = up ? 1.f : -1.f;
      const vec3 at = M.world(q.line, rises ? foot + d * .4f : head - d * .4f, o, rises ? lo + .25f : hi - .2f);
      W.stream(at, {}, true);
      player.toFoot(at, 0);
      float t = 0, s = 0, x = 0;
      for (; t < 60; t += DT) {
        game.tick(false);
        M.locate(q.line, hero.p.x, hero.p.z, s, x);
        if (rises ? (head - s) * d < .05f : (s - foot) * d < .05f) break;
      }
      CHECK(t < 50 && fabsf(hero.p.y - (rises ? hi : lo)) < .35f, "%s, belt %.1f, %s: after %.0f s at s %.1f of %.1f..%.1f, y %.2f", metro::stopDefs()[q.stop].name, o, rises ? "up" : "down", t, s, foot, head, hero.p.y);
      CHECK(fabsf(x - o) < .45f, "%s: pushed off the belt, o %.2f", metro::stopDefs()[q.stop].name, x);
      if (q.stop == 10) printf("  Grand Central, %s in %.0f s\n", rises ? "up" : "down", t);
    }
  }
}
// The cabin on each platform stops whoever walks into it, at its faces and at its corners.
static void cabins() {
  const metro::Map &M = metro::map();
  int n = 0;
  for (const metro::Space &q : M.space) {
    if (q.kind != metro::SP_STAFF || !q.built || q.stop < 0 || metro::lineDefs()[q.line].form != metro::TUBES) continue;
    n++;
    const float y = q.ya + 1.2f, sm = (q.s0 + q.s1) / 2;
    W.stream(M.world(q.line, sm, 0, q.ya + .1f), {}, true);
    const float from[8][4] = {{sm, -2.9f, sm, 0}, {sm, 2.9f, sm, 0}, {q.s0 - 1, 0, sm, 0}, {q.s1 + 1, 0, sm, 0},
                              {q.s0 - 1, -2.9f, q.s0 - .06f, -1.86f}, {q.s1 + 1, -2.9f, q.s1 + .06f, -1.86f}, {q.s0 - 1, 2.9f, q.s0 - .06f, 1.86f}, {q.s1 + 1, 2.9f, q.s1 + .06f, 1.86f}};
    for (const auto &f : from) {
      const vec3 a = M.world(q.line, f[0], f[1], y), b = M.world(q.line, f[2], f[3], y), d = norm(b - a);
      CHECK(W.ray(a, d, 8) < len(b - a) + .05f, "%s: one walks into the cabin from s %.1f o %.1f", metro::stopDefs()[q.stop].name, f[0] - sm, f[1]);
    }
  }
  CHECK(n == 4, "%d cabins", n);
}
static void people() {
  for (int i = 0; i < 5; i++) game.tick(false);
  int seen[8] = {}, on = 0, off = 0, rode[2] = {};
  std::vector<int> was(metroPeople.who.size(), -1);
  float far = 0;
  hero.p = metro::map().world(metro::LN_B, 1644, 2.5f, metro::DEEP + metro::PLAT_H);
  W.stream(hero.p, {}, true);
  player.toFoot(hero.p, 0);
  for (float t = 0; t < 900; t += DT) {
    metroTrains.step(DT);
    for (size_t i = 0; i < metroPeople.who.size(); i++) {
      const auto &q = metroPeople.who[i];
      if (q.line != metro::LN_B) continue;
      seen[q.st]++;
      if (was[i] >= 0 && was[i] != q.st) on += q.st == MetroPeople::RIDE, off += was[i] == MetroPeople::LEAVE && q.st == MetroPeople::WALK;
      if (!q.inCar() && q.st == MetroPeople::WALK && q.at.y < metro::MEZZ_Y - .3f && q.at.y > metro::DEEP + metro::PLAT_H + .3f) {  // on an escalator, and on its slope
        rode[q.then == MetroPeople::HALL]++;
        float best = 9;
        for (const MetroFlight &f : flightsOf(q.stop, q.side)) best = std::min(best, fabsf(q.at.y - lerp(f.yFoot, f.yTop, (q.at.x - f.foot) / (f.top - f.foot))) + std::max(0.f, fabsf(fabsf(q.at.z) - metro::BELT_O) - .3f));
        far = std::max(far, best);
      }
      was[i] = q.st;
    }
  }
  printf("  in 15 minutes %d got on, %d got off; farthest from the steps %.2f m\n", on, off, far);
  CHECK(on > 40 && off > 40, "hardly anybody rides: %d on, %d off", on, off);
  CHECK(rode[0] && rode[1], "nobody on the escalators (%d down, %d up)", rode[0], rode[1]);
  CHECK(far < .1f, "somebody floats %.2f m off the escalator", far);
  for (int k : {(int)MetroPeople::HALL, (int)MetroPeople::WAIT, (int)MetroPeople::GONE, (int)MetroPeople::RIDE}) CHECK(seen[k], "nobody is ever in state %d", k);
}
int main(int c, char **v) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const std::string part = c > 1 ? v[1] : "";
  gStory = false;
  gLinuxNoAudio = true;
  linux_host::initLinuxFonts("");
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(320, 180);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.warm(0, 320, 180, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;
  metroTrains.init();
  if (part.empty() || part == "belts") belts();
  if (part.empty() || part == "cabins") cabins();
  if (part.empty() || part == "people") people();
  printf(bad ? "metro tubes: %d problems\n" : "metro tubes: all good\n", bad);
  fflush(stdout);
  if (bad) _exit(1);
  return 0;
}
