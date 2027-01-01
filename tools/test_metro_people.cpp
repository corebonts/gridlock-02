// Taking the metro: the turnstile takes the fare once and only on the way in, one can sit in a car and on a platform and is carried along, the skip comes out
// shortly before the next stop with everybody aboard, and the passengers wait, board, sit and get off without passing through walls or being left in a door.
//   run_game_test.sh tools/test_metro_people.cpp --dev -- [fare|sit|skip|crowd|hall|hurt]
// all-tests-shards: 4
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
using TP = TrainPlan;
using MP = MetroPeople;

static void ticks(float secs, const std::function<bool()> &each = [] { return true; }) {
  for (int i = 0, n = (int)(secs / DT); i < n; i++) {
    game.tick(true);
    std::fill(std::begin(game.in.hit), std::end(game.in.hit), false);
    if (!each()) return;
  }
}
static void stand(vec3 p, float yaw) {
  game.in = Input();
  W.stream(p, {}, true);
  hero.hp = 1, hero.dead = false, hero.heat = 0;
  hero.p = p;
  metroTrains.place();
  player.toFoot(p, yaw);
  game.tick(false);
}
static void head(vec3 to) {
  const vec3 d = flat(to - hero.p);
  mcam.yaw = cam.yaw = atan2f(d.z, d.x);
  game.in.down[K_UP] = true;
}
static vec3 spot(float s, float o, float y) { return metro::map().world(0, s, o, y); }
static void wind(float t) {  // the clock of the first train; the others follow in their places
  const int n = (int)metroTrains.train.size();
  for (int i = 0; i < n; i++) {
    Metro::Train &q = metroTrains.train[i];
    const Metro::Run &r = metroTrains.run[q.run];
    q.t = fmodf(t + r.round * i / n, r.round), q.now = r.at(q.t), q.door[0] = q.door[1] = 0;
    for (int c = 0; c < TP::CARS; c++) q.car[c] = Metro::pose(r.line, q.now.side, q.now.s, c);
  }
}

static void fare() {
  // a gate: where the fence lets somebody through
  const metro::Space *hall = nullptr;
  for (const auto &q : metro::map().space)
    if (q.built && q.kind == metro::SP_MEZZ && !hall) hall = &q;
  const float y = hall->ya;
  float gate = 0;
  W.stream(spot((hall->s0 + hall->s1) / 2, 0, y), {}, true);
  for (float s = hall->s0 + 3; s < hall->s1 - 3 && !gate; s += .2f) {
    bool open = true;
    for (float o = metro::FARE_O - 1.1f; o < metro::FARE_O + 1.1f; o += .1f) {
      vec3 p = spot(s, o, y), n;
      open &= !W.collide(p, .29f, .43f, 1.62f, n);
    }
    if (open) gate = s;
  }
  CHECK(gate, "no gate in the fence");
  if (!gate) return;
  auto pass = [&](float from, float to, bool hop) {
    stand(spot(gate, from, y + .02f), 0);
    bool up = false;
    ticks(3, [&] {
      float s, o;
      metro::map().locate(0, hero.p.x, hero.p.z, s, o);
      head(spot(gate, to, y));
      if (hop && !up && fabsf(fabsf(o) - metro::FARE_O) < .8f) game.in.hit[K_OLLIE] = game.in.down[K_OLLIE] = up = true;
      return fabsf(o - to) > .15f;
    });
    game.in = Input();
    float s, o;
    metro::map().locate(0, hero.p.x, hero.p.z, s, o);
    CHECK(fabsf(o - to) < .3f, "did not get through the gate: %.2f, going for %.2f (s %.1f, y %.2f)", o, to, s, hero.p.y);
  };
  metroRider.rides = 0, hero.cash = 10;
  pass(9, 5.6f, false);
  CHECK(hero.cash == 7 && metroRider.rides == 1, "first ride: $%ld left, %d rides, '%s'", (long)hero.cash, metroRider.rides, gDash.tip.c_str());
  pass(5.6f, 9, false);
  CHECK(hero.cash == 7 && metroRider.rides == 1, "the way out costs something");
  pass(9, 5.6f, false);
  CHECK(hero.cash == 7 && metroRider.rides == 0, "second ride: $%ld left, %d rides", (long)hero.cash, metroRider.rides);
  hero.cash = 2;
  pass(9, 5.6f, false);
  CHECK(hero.cash == 2 && metroRider.rides == 0, "took money that is not enough");
  int caught = 0;
  hero.cash = 100;
  for (int i = 0; i < 24; i++) {
    metroRider.seen = 0;
    for (int k = 0; k < LAW_N; k++)  // only the clerk in the booth here: an officer sees it every time, which test_metro_police checks
      if (police.a[k].on) police.drop(k);
    police.duty = 0, police.transitT = 9;
    pass(9, 5.6f, true);
    caught += hero.heat > 0;
  }
  printf("  gate at s %.1f, jumped 24 times, caught %d times, $%ld left\n", gate, caught, (long)hero.cash);
  CHECK(caught > 0 && caught < 14, "caught %d of 24 times", caught);
  hero.heat = 0;
}
static void sit() {
  wind(0);
  const int c = 1;
  metroTrains.step(DT);
  int k = -1;
  for (size_t i = 0; i < TP::spots().size() && k < 0; i++)
    if (TP::spots()[i].seat && !metroPeople.taken(0, c, (int)i)) k = (int)i;
  const TP::Spot s = TP::spots()[k];
  Metro::Train &t = metroTrains.train[0];
  auto seat = [&] { return t.car[c].world(s.p); };
  stand(t.car[c].world({s.p.x, TP::FLOOR + .02f, s.p.z - sgn(s.p.z) * .6f}), 0);
  ticks(.5f);
  CHECK(gDash.tip.find("sit down") != std::string::npos, "no prompt at a seat, but '%s'", gDash.tip.c_str());
  game.in.hit[K_ACT] = true;
  ticks(1);
  CHECK(player.act == Player::A_SIT, "does not sit");
  float worst = 0, body = 0;
  ticks(38, [&] {
    worst = std::max(worst, len(hero.p - seat()));
    if (metroTrains.train[0].now.v > 3) body = std::max(body, len(player.sk.j[J_PELVIS] - hero.p));
    return true;
  });
  CHECK(!t.now.stands && metroTrains.aboard == 0, "the train has not left");
  CHECK(worst < .02f, "slides %.3f m off the seat", worst);
  CHECK(body < .3f, "the body is %.2f m from the seat", body);
  CHECK(!metroPeople.taken(0, c, k), "somebody sat down on him");
  game.in.down[K_UP] = true;
  ticks(.3f);
  game.in = Input();
  ticks(.6f);
  CHECK(player.act == Player::A_MOVE && fabsf(t.car[c].local(hero.p).y - TP::FLOOR) < .05f, "does not get up: act %d, %.2f above the floor", player.act, t.car[c].local(hero.p).y - TP::FLOOR);
  // on a platform
  int found = 0;
  const auto rails = W.rails;  // a copy: the city goes on loading meanwhile
  for (const Rail &q : rails)
    if (q.name && !strcmp(q.name, "Platform Bench") && !found) {
      const vec3 u = norm(flat(q.p[1] - q.p[0])), n{-u.z, 0, u.x}, mid = (q.p[0] + q.p[1]) * .5f;
      for (float e : {-1.f, 1.f}) {
        const vec3 p = mid + n * (e * .5f);
        if (found || !metro::inside(p + vec3{0, .5f, 0}) || W.ground(p.x, p.z, p.y).y > p.y - .3f) continue;
        stand({p.x, p.y - .47f, p.z}, 0);
        if (len(flat(hero.p - p)) > .1f) continue;
        ticks(.3f);
        game.in.hit[K_ACT] = true;
        ticks(1);
        if (player.act == Player::A_SIT && fabsf(hero.p.y - q.p[0].y) < .05f && metro::map().at(hero.p)) found = 1;
      }
    }
  CHECK(found, "cannot sit on any bench of a platform");
  printf("  sat in a moving car, %.4f m off the seat; platform bench %s\n", worst, found ? "ok" : "no");
}
static void skip() {
  wind(0);
  Metro::Train &t = metroTrains.train[0];
  stand(t.car[1].world({0, TP::FLOOR + .02f, .6f}), 0);
  ticks(40, [&] { return t.now.stands || t.now.v < 6; });
  const vec3 l = t.car[1].local(hero.p);
  int with = 0;
  for (const auto &q : metroPeople.who) with += q.inCar() && q.train == 0;
  const float togo = t.now.togo;
  game.in.hit[K_T] = true;
  ticks(1.5f);
  int still = 0;
  for (const auto &q : metroPeople.who) still += q.inCar() && q.train == 0;
  CHECK(t.now.togo < 7 && togo > 12, "no skip: %.1f s to go, before %.1f", t.now.togo, togo);
  CHECK(metroTrains.aboard == 0 && len(t.car[1].local(hero.p) - l) < .1f, "the skip leaves him behind: %.2f m", len(t.car[1].local(hero.p) - l));
  CHECK(with == still, "%d passengers before, %d after", with, still);
  const int trips = metroRider.trips;
  ticks(10);
  CHECK(t.now.stands && metroRider.trips == trips + 1, "does not arrive, or the ride does not count");
  game.in = Input();
  printf("  skipped %.0f s with %d others aboard\n", togo - 6, with);
}
// Two round trips of everybody, watched from a platform or from a hall.
static void crowd(bool up) {
  const metro::Map &m = metro::map();
  const Metro::Run &r = metroTrains.run[0];
  const metro::Stop &st = m.stop[r.stop[std::min<size_t>(2, r.stop.size() - 1)]];
  const float y = -10.4f;
  wind(0);
  stand(spot(st.s + 3, up ? 1.8f : 6, up ? -6.38f : y + .02f), 0);
  std::vector<vec3> was;
  std::map<int, int> into, off;
  std::vector<int> state;
  float fast = 0, deep = 0;
  int hallMost = 0, most = 0, n = 0, inWall = 0, looked = 0, doorway = 0;
  ticks(200, [&] {
    auto &who = metroPeople.who;
    if (was.empty()) was.resize(who.size()), state.assign(who.size(), -1);
    most = std::max(most, metroPeople.bodies());
    int hall = 0;
    for (const auto &q : who) hall += !q.inCar() && q.st != MP::GONE && fabsf(q.at.y + 6.4f) < .1f;
    hallMost = std::max(hallMost, hall);
    for (size_t i = 0; i < who.size(); i++) {
      const auto &q = who[i];
      if (state[i] >= 0 && state[i] != q.st) into[q.st]++;
      const bool same = state[i] == q.st;
      state[i] = q.st;
      if (q.inCar()) {
        const Metro::Train &t = metroTrains.train[q.train];
        if (fabsf(q.at.z) > TP::IW && !t.now.stands) doorway++;
        CHECK(fabsf(q.at.x) < TP::HL && fabsf(q.at.z) < TP::HW + .6f, "a passenger at %.1f %.1f in the car", q.at.x, q.at.z);
      }
      if (same && !q.inCar()) fast = std::max(fast, len(q.at - was[i]));
      was[i] = q.at;
      if (q.npc < 0 || n % 30) continue;
      const Life::Npc &b = life.npc[q.npc];
      if (b.rag >= 0) continue;
      if (q.inCar())  // cars further off are one solid block
        if (const vec3 l = metroTrains.train[q.train].car[q.car].local(hero.p); std::max(fabsf(l.x) - TP::HL, 0.f) + std::max(fabsf(l.z) - TP::HW, 0.f) > 5) continue;
      looked++;
      vec3 p = b.p, nn;
      if (q.sit <= 0 && W.collide(p, .12f, .45f, 1.5f, nn) && len(p - b.p) > .1f) {
        inWall++;
        if (inWall < 9) printf("  in a wall: state %d at s %.1f o %.1f y %.1f, %.2f m deep, way %d/%d\n", q.st, q.at.x, q.at.z, q.at.y, len(p - b.p), q.wayAt, q.wayN);
      }
      if (q.sit > 0) continue;
      const float h = b.p.y - std::max(W.ground(b.p.x + .1f, b.p.z + .1f, b.p.y + .35f).y, W.ground(b.p.x - .1f, b.p.z - .1f, b.p.y + .35f).y);  // not in the seam of two floors
      if (fabsf(h) > .3f && fabsf(h) > deep) printf("  off the floor: state %d at s %.1f o %.1f y %.1f, %.2f m, way %d/%d\n", q.st, q.at.x, q.at.z, q.at.y, h, q.wayAt, q.wayN);
      deep = std::max(deep, fabsf(h));
    }
    n++;
    return bad < 20;
  });
  printf("  %zu people, at most %d with a body; walked up %d, to the platform %d, boarded %d, rode %d, got off %d\n", metroPeople.who.size(), most, into[MP::HALL], into[MP::WAIT], into[MP::ENTER], into[MP::RIDE], into[MP::LEAVE]);
  printf("  in walls %d of %d looks, at most %.3f m in a tick, at most %.2f m off the floor, in a door of a moving train %d\n", inWall, looked, fast, deep, doorway);
  printf("  out to the street %d, in the hall at most %d\n", into[MP::GONE], hallMost);
  CHECK(into[MP::GONE] > 20, "only %d reach the street", into[MP::GONE]);
  CHECK(into[MP::ENTER] > 15 && into[MP::LEAVE] > 15 && into[MP::HALL] > 10, "nobody travels");
  CHECK(most > 8 && most <= MP::SHOW, "%d bodies", most);
  CHECK(fast < .04f, "somebody jumps by %.2f m", fast);
  CHECK(inWall < looked / 100, "people in walls");
  CHECK(deep < .3f, "feet %.2f m off the floor", deep);
  CHECK(!doorway, "somebody stands in the door of a moving train");
  // and away: no bodies are left behind
  stand({spot(st.s, 0, 0).x + 60, 1, spot(st.s, 0, 0).z}, 0);
  ticks(1);
  CHECK(metroPeople.bodies() == 0, "%d bodies left behind", metroPeople.bodies());
}
static void hurt() {  // knocked over, and up again
  const float y = -10.4f;
  const metro::Stop &st = metro::map().stop[metroTrains.run[0].stop[0]];
  wind(40);
  stand(spot(st.s + 3, -6, y + .02f), 0);
  ticks(1);
  int k = -1;
  for (size_t i = 0; i < metroPeople.who.size(); i++)
    if (const auto &q = metroPeople.who[i]; q.st == MP::WAIT && q.npc >= 0 && (k < 0 || len(life.npc[q.npc].p - hero.p) < len(life.npc[metroPeople.who[k].npc].p - hero.p))) k = (int)i;
  CHECK(k >= 0, "nobody waits");
  if (k < 0) return;
  const int n = metroPeople.who[k].npc;
  life.hit(n, life.npc[n].p + vec3{0, 1.1f, 0}, vec3{4, 1, 2}, .2f);
  ticks(.2f);
  const bool fell = life.npc[n].rag >= 0;
  ticks(14);
  const auto &q = metroPeople.who[k];
  CHECK(fell, "does not fall");
  CHECK(q.npc == n && life.npc[n].rag < 0, "does not get up");
  CHECK(metro::inside(life.npc[n].p), "fell out of the station");
  printf("  knocked over: %s, back on his feet %s\n", fell ? "yes" : "no", life.npc[n].rag < 0 ? "yes" : "no");
}

int main(int c, char **v) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const std::string part = c > 1 ? v[1] : "";
  int shard = 0;
  sscanf(part.c_str(), "%d/4", &shard);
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
  if (want("fare", 1)) fare();
  if (want("sit", 2)) sit();
  if (want("skip", 2)) skip();
  if (want("crowd", 3)) crowd(false);
  if (want("hall", 4)) crowd(true);
  if (want("hurt", 1)) hurt();
  printf(bad ? "metro people: %d problems\n" : "metro people: all good\n", bad);
  fflush(stdout);
  if (bad) _exit(1);
  return 0;
}
