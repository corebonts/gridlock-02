// The transit police: an officer walks his round without leaving his floor, sees who jumps the turnstile, and gets to a suspect on any platform of the
// station by the stairs. And the lost property: every piece lies where one can stand, in a room that is built, and is found once.
//   run_game_test.sh tools/test_metro_police.cpp --dev -- [duty|fare|chase|relics]
// all-tests-shards: 2
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static int bad = 0;
#define CHECK(x, ...) \
  do { \
    if (!(x) && bad++ < 20) printf("FAIL " __VA_ARGS__), puts(""); \
  } while (0)
static const float PLATFORM = metro::SHALLOW + metro::PLAT_H;

static void ticks(float secs, const std::function<bool()> &each = [] { return true; }) {
  for (int i = 0, n = (int)(secs / DT); i < n; i++) {
    game.tick(true);
    std::fill(std::begin(game.in.hit), std::end(game.in.hit), false);
    if (!each()) return;
  }
}
static vec3 spot(float s, float o, float y) { return metro::map().world(metro::LN_A, s, o, y); }
static void stand(vec3 p) {
  game.in = Input();
  for (int k = 0; k < LAW_N; k++)
    if (police.a[k].on) police.drop(k);
  police.dutyStop = -1, police.calls.clear();
  W.stream(p, {}, true);
  hero.hp = 1, hero.dead = hero.busted = false, hero.heat = 0;
  police.clear();
  hero.p = p;
  metroTrains.place();
  player.toFoot(p, 0);
}
static Actor *cop(int stop, float s, float o, float y) {
  const int i = police.person(AR_COP, metro::map().world(metro::stopDefs()[stop].line, s, o, y), 0, WP_PISTOL);
  assert(i >= 0);
  police.a[i].stop = stop, police.a[i].side = o > 0 ? 1 : -1, police.a[i].job = Actor::BEAT;
  return &police.a[i];
}
static void duty() {
  int seen = 0;
  for (int stop : {2, 4, 7, 10, 12}) {
    const int line = metro::stopDefs()[stop].line;
    const bool tubes = metro::lineDefs()[line].form == metro::TUBES;
    const float mid = metro::map().stop[stop].s, floor = tubes ? metro::DEEP + metro::PLAT_H : PLATFORM;
    stand(metro::map().world(line, mid + 9, tubes ? -2.7f : -6.3f, floor + .02f));
    police.duty = 3, police.dutyStop = stop;
    float walked = 0;
    vec3 was[LAW_N];
    bool on[LAW_N] = {};
    ticks(25, [&] {
      for (int k = 0; k < LAW_N; k++) {
        const Actor &n = police.a[k];
        if (n.on && n.stop >= 0) {
          float s, o;
          const bool ok = metro::map().locate(line, n.p.x, n.p.z, s, o);
          CHECK(ok && fabsf(s - mid) < 16 && fabsf(o) > (tubes ? 1.9f : 4) && fabsf(o) < (tubes && n.p.y < metro::MEZZ_Y - 1 ? metro::TUBE_EDGE : metro::BOX_WALL), "an officer of %s at s %.1f o %.1f", metro::stopDefs()[stop].name, s - mid, o);
          CHECK(std::min(fabsf(n.p.y - metro::MEZZ_Y), fabsf(n.p.y - floor)) < .1f, "an officer %.2f high", n.p.y);
          if (on[k]) walked += len(n.p - was[k]);
          was[k] = n.p;
          seen += !on[k];
        }
        on[k] = n.on && n.stop >= 0;
      }
      return bad < 8;
    });
    printf("  %s: walked %.0f m\n", metro::stopDefs()[stop].name, walked);
    CHECK(walked > 8, "nobody walks a round in %s", metro::stopDefs()[stop].name);
  }
  printf("  %d officers came on duty\n", seen);
  stand({spot(metro::map().stop[2].s, 0, 0).x + 60, 1, spot(metro::map().stop[2].s, 0, 0).z});
  ticks(2);
  for (const Actor &n : police.a) CHECK(!(n.on && n.stop >= 0), "an officer is left behind below");
}
static void fare() {
  const int stop = 2;
  const metro::Space *hall = nullptr;
  for (const auto &q : metro::map().space)
    if (q.built && q.kind == metro::SP_MEZZ && q.stop == stop) hall = &q;
  const metro::Gate g = metro::gates(*hall)[0];
  auto jump = [&](bool watched) {
    stand(spot(g.lane(1), g.side * (metro::FARE_O + .6f), metro::MEZZ_Y + .02f));
    metroRider.rides = 0, metroRider.was = 1e9f, metroRider.seen = 1e9f;  // nobody in the booth looks up
    police.dutyStop = stop, police.duty = 0;
    if (watched) cop(stop, g.mid() + 5, g.side * 5.6f, metro::MEZZ_Y);
    ticks(.1f);
    hero.p = spot(g.lane(1), g.side * (metro::FARE_O + .1f), metro::MEZZ_Y + .6f), metroRider.was = metro::FARE_O + .1f;
    metroRider.fare(*hall);
    hero.p = spot(g.lane(1), g.side * (metro::FARE_O - .2f), metro::MEZZ_Y + .6f);
    metroRider.fare(*hall);
    return hero.stars();
  };
  const int seen = jump(true), alone = jump(false);
  CHECK(seen == 1, "%d stars for jumping the turnstile before an officer", seen);
  CHECK(alone == 0, "%d stars without one", alone);
  printf("  jumped before an officer: %d star, alone: %d\n", seen, alone);
}
static void chase() {
  // from where the officer stands to where the suspect does, both as (s, o) from the middle of the station
  struct Case {
    const char *name;
    float s, o, y, hs, ho, hy;
  };
  const Case all[] = {{"hall to platform", 0, 5.6f, metro::MEZZ_Y, 4, 6.3f, PLATFORM},           {"hall to the far platform", -6, 5.6f, metro::MEZZ_Y, 33, -6.5f, PLATFORM},
                      {"platform to hall", 2, 6.3f, PLATFORM, 0, -5.6f, metro::MEZZ_Y},          {"platform to platform", 30, 6.3f, PLATFORM, -5, -6.3f, PLATFORM},
                      {"along the platform, past the stairs", -34, -6.3f, PLATFORM, 34, -6.3f, PLATFORM}};
  const float T = metro::DEEP + metro::PLAT_H;
  const Case deep[] = {{"hall to platform", 0, 5.6f, metro::MEZZ_Y, 4, 2.7f, T},       {"platform to hall", 2, 2.7f, T, 0, -5.6f, metro::MEZZ_Y},
                       {"round the wells", -20, -2.7f, T, 15, 2.7f, T},                {"past the cabin", 20, 2.7f, T, 37, -2.7f, T},
                       {"across the hall", 12, 5.2f, metro::MEZZ_Y, 12, -5.2f, metro::MEZZ_Y}};
  for (int stop : {3, 4, 10, 12})
    for (const Case &c : metro::lineDefs()[metro::stopDefs()[stop].line].form == metro::TUBES ? deep : all) {
      const int line = metro::stopDefs()[stop].line;
      const float mid = metro::map().stop[stop].s;
      stand(metro::map().world(line, mid + c.hs, c.ho, c.hy + .02f));
      police.dutyStop = stop, police.duty = 0;
      Actor *n = cop(stop, mid + c.s, c.o, c.y);
      const int id = n->id;
      hero.heat = 1;
      police.spotted();
      float t = 0, best = 1e9f;
      vec3 last = n->p;
      ticks(50, [&] {
        t += DT;
        hero.heat = std::max(hero.heat, 1.f), hero.hp = 1;
        police.transitT = 9;  // no others
        police.last = hero.p, police.unseen = 0;
        if (n->on && n->id == id) last = n->p, best = std::min(best, len(n->p - hero.p));
        return !hero.busted && best > 1.2f;
      });
      float s, o;
      metro::map().locate(line, last.x, last.z, s, o);
      CHECK(best <= 1.25f, "%s, %s: after %.0f s still %.1f m away, at s %.1f o %.1f y %.1f", metro::stopDefs()[stop].name, c.name, t, best, s - mid, o, last.y);
      printf("  %s, %s: %.0f s\n", metro::stopDefs()[stop].name, c.name, t);
      hero.busted = false, hero.heat = 0;
    }
}
static void things() {
  relics.found = relics.seen = 0;
  for (int i = 0; i < RELIC_N; i++) {
    const vec3 p = relics.at()[i];
    CHECK(p.y > -50, "%s lies in no room", RELICS[i].name);
    if (p.y < -50) continue;
    stand(p + vec3{0, .05f, 0});
    vec3 q = p, nn;
    CHECK(!(W.collide(q, .29f, .43f, 1.62f, nn) && len(flat(q - p)) > .15f), "%s is inside of something", RELICS[i].name);
    CHECK(fabsf(W.ground(p.x, p.z, p.y + .5f).y - p.y) < .3f, "%s lies %.2f m off the floor", RELICS[i].name, p.y - W.ground(p.x, p.z, p.y + .5f).y);
    const int cash = hero.cash;
    ticks(.1f);
    CHECK(relics.found >> i & 1, "%s is not found", RELICS[i].name);
    CHECK(hero.cash >= cash + 200, "%s pays nothing", RELICS[i].name);
  }
  printf("  %d of %d things found\n", __builtin_popcountll(relics.found), RELIC_N);
  // the closed station shows itself to who walks on its platform
  metroRider.stops = 0;
  const float s = metro::map().stop[6].s;
  stand(spot(s, 6.3f, PLATFORM + .02f));
  ticks(.1f);
  CHECK(metroRider.stops >> 6 & 1, "30 St is not noticed");
}

int main(int c, char **v) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const std::string part = c > 1 ? v[1] : "";
  int shard = 0;
  sscanf(part.c_str(), "%d/2", &shard);
  auto want = [&](const char *n, int k) { return part == n || k == shard || part.empty(); };
  gStory = false;
  gLinuxNoAudio = true;
  linux_host::initLinuxFonts("");
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(320, 180);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.mode = Game::PLAY;
  metroTrains.init();
  if (want("duty", 1)) duty();
  if (want("fare", 1)) fare();
  if (want("chase", 2)) chase();
  if (want("relics", 1)) things();
  printf(bad ? "metro police: %d problems\n" : "metro police: all good\n", bad);
  fflush(stdout);
  if (bad) _exit(1);
  return 0;
}
