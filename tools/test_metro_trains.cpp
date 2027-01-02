// The trains of the metro: they keep to their timetable, one can board, ride, skate and get off without falling through or shaking, doors wait for whoever
// stands in them, a train that hits somebody throws them off the track, and a replay shows the same.
//   run_game_test.sh tools/test_metro_trains.cpp --dev -- [clock|ride|tubes|long|doors|queue|board|hit|replay]
// all-tests-shards: 4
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
using TP = TrainPlan;

static Metro::Train &train(int i) { return metroTrains.train[i]; }
static int side(const Metro::Train &t) { return metroTrains.platform(t); }
// The side of a car's own z on which its platform lies.
static float out(const Metro::Train &t, int c) { return (side(t) ? 1.f : -1.f) * (c & 1 ? -1.f : 1.f); }

static void frames(float secs, float fps, const std::function<bool(const View &)> &each) {
  for (int i = 0, n = (int)(secs * fps); i < n; i++)
    if (!each(game.advance(1 / fps, false))) return;
}
static void keys(bool walk, vec3 to = {}) {
  game.in = Input();
  if (!walk) return;
  const vec3 d = flat(to - hero.p);
  mcam.yaw = cam.yaw = atan2f(d.z, d.x);
  game.in.down[K_UP] = true;
}
static void stand(vec3 p, float yaw) {
  keys(false);
  game.mode = Game::PLAY;
  W.stream(p, {}, true);
  hero.hp = 1;
  hero.dead = false;
  hero.p = p;
  metroTrains.place();  // the floor of a car must be there before anybody stands on it
  player.toFoot(p, yaw);
  game.tick(false);
  mcam = ModeCam();
  mcam.yaw = cam.yaw = yaw;
}
// Winds a train's clock to shortly after it has come in at the given end (0 first stop, 1 last), and the others to their places behind it.
static void arrive(Metro::Train &t, int end) {
  const Metro::Run &r = metroTrains.run[t.run];
  float at = 0;
  if (end) {
    for (float l : r.leg) at += l;
    for (size_t i = 0; i + 1 < r.stop.size(); i++) at += r.dwell(i);
  }
  int n = 0, me = 0, k = -1;  // among the trains of the same run
  for (const Metro::Train &q : metroTrains.train) {
    if (&q == &t) me = n;
    n += q.run == t.run;
  }
  for (Metro::Train &q : metroTrains.train) {
    if (q.run != t.run) continue;
    k++;
    q.t = fmodf(at + .1f + r.round * ((k - me + n) % n) / n, r.round);
    q.door[0] = q.door[1] = 0;
    q.now = r.at(q.t);
    for (int c = 0; c < TP::CARS; c++) q.car[c] = Metro::pose(r.line, q.now.side, q.now.s, c);
  }
}

static void clockwork() {
  for (const Metro::Run &r : metroTrains.run) {
    Metro::Run::At a = r.at(0);
    int stops = 0;
    for (float t = DT; t < r.round * 1.02f; t += DT) {
      const Metro::Run::At b = r.at(t);
      CHECK(fabsf(b.s - a.s - (a.v + b.v) * DT / 2) < .002f, "jumps by %.4f m at %.2f s", b.s - a.s, t);
      CHECK(fabsf(b.v - a.v) < .02f, "speed jumps from %.3f to %.3f at %.2f s", a.v, b.v, t);
      if (b.stands && !a.stands) {
        stops++;
        CHECK(fabsf(b.s - metro::map().stop[b.here].s) < .01f, "stops %.3f m off", b.s - metro::map().stop[b.here].s);
      }
      if (bad > 5) return;
      a = b;
    }
    printf("  line %s: %zu stops, %.0f s there and back, %d arrivals, %zu trains\n", metro::lineDefs()[r.line].letter, r.stop.size(), r.round, stops, metroTrains.train.size());
  }
  CHECK(!metroTrains.run.empty(), "no trains");
}

// Waits on the platform, boards by a door, rides, gets off at the next stop.
static void ride(int i, int end, int car, float fps, bool stroll) {
  Metro::Train &t = train(i);
  arrive(t, end);
  const int c = car;
  const float z = out(t, c);
  const vec3 wait = t.car[c].world({TP::DOOR_X[1], TP::FLOOR + .02f, z * (TP::HW + 1.3f)}), in = t.car[c].world({TP::DOOR_X[1], TP::FLOOR, 0});
  stand(wait, 0);
  CHECK(fabsf(hero.p.y - (metro::lineDefs()[metroTrains.run[t.run].line].form == metro::TUBES ? metro::DEEP : metro::SHALLOW) - metro::PLAT_H) < .2f, "the platform is at %.2f", hero.p.y);
  frames(3, fps, [&](const View &) { return t.door[side(t)] < 1; });
  CHECK(t.door[side(t)] >= 1, "the doors stay shut");
  frames(4, fps, [&](const View &) { return keys(true, in), fabsf(t.car[c].local(hero.p).z) > .25f; });
  keys(false);
  CHECK(fabsf(t.car[c].local(hero.p).z) < .4f, "could not board: %.2f from the middle", t.car[c].local(hero.p).z);
  frames(1, fps, [&](const View &) { return true; });
  // on the way
  vec3 was = t.car[c].local(hero.p);
  float drift = 0, sink = 0, top = 0, jerk = 0, far = 0;
  vec3 e0, e1;
  int n = 0, still = 0;
  const int from = t.now.here;
  frames(110, fps, [&](const View &v) {
    const TrainS *q = nullptr;
    for (const TrainS &s : game.shown.train)
      if (s.id == i) q = &s;
    CHECK(q, "the train is missing from the picture");
    if (!q) return false;
    if (stroll && !t.now.stands) keys(true, t.car[c].world({n / (int)(fps * 2) & 1 ? 5.f : -5.f, TP::FLOOR, .3f}));
    const CarPose p = Metro::pose(*q, c);
    const vec3 l = p.local(game.shown.pos), e = p.local(v.eye);
    still = t.now.stands ? 0 : still + 1;
    if (still > fps) {  // a second after the start: before that the camera may be looking in from the platform
      if (!stroll) drift = std::max(drift, len(l - was));
      sink = std::max(sink, fabsf(l.y - TP::FLOOR));
      CHECK(metroTrains.aboard == i, "no longer aboard at s %.1f, %.2f %.2f %.2f in the car", t.now.s, l.x, l.y, l.z);
      if (still > fps * 3) jerk = std::max(jerk, len(e - e1 * 2 + e0));
      far = std::max(far, len(v.eye - game.shown.pos));
      CHECK(p.holds(v.eye, .1f), "the camera is outside the car: %.2f %.2f %.2f", e.x, e.y, e.z);
    }
    e0 = e1, e1 = e;
    top = std::max(top, fabsf(t.now.v));
    n++;
    return bad < 6 && !(t.now.stands && t.now.here != from && t.door[side(t)] >= 1);
  });
  keys(false);
  CHECK(t.now.stands && t.now.here != from, "did not arrive");
  CHECK(drift < .03f, "slid %.3f m along the floor while standing", drift);
  CHECK(sink < .03f, "left the floor by %.3f m", sink);
  CHECK(stroll || jerk < .01f, "the camera shakes by %.4f m", jerk);
  const vec3 off = t.car[c].world({TP::DOOR_X[1], TP::FLOOR, out(t, c) * (TP::HW + 1.5f)}), mid = t.car[c].world({TP::DOOR_X[1], TP::FLOOR, 0});
  frames(6, fps, [&](const View &) { return keys(true, mid), len(flat(mid - hero.p)) > .25f; });
  frames(4, fps, [&](const View &) { return keys(true, off), len(flat(off - hero.p)) > .3f; });
  keys(false);
  CHECK(fabsf(t.car[c].local(hero.p).z) > TP::HW + .35f && fabsf(t.car[c].local(hero.p).y - TP::FLOOR) < .1f && metroTrains.aboard < 0,  // a column may stand where he is going
        "could not get off: %.2f %.2f %.2f in the car, door %.1f, going for %.2f %.2f", t.car[c].local(hero.p).x, t.car[c].local(hero.p).y, t.car[c].local(hero.p).z, t.door[side(t)], t.car[c].local(off).x, t.car[c].local(off).z);
  printf("  train %d car %d at %.0f pictures a second%s: top speed %.1f m/s, drift %.4f, off the floor %.4f, camera shake %.5f, camera %.1f m away\n", i, c, fps, stroll ? ", walking about" : "", top, drift, sink, jerk, far);
}
static void doors() {
  Metro::Train &t = train(0);
  arrive(t, 0);
  const float z = out(t, 1);
  const vec3 sill = t.car[1].world({TP::DOOR_X[2], TP::FLOOR + .02f, z * (TP::HW - .02f)}), away = t.car[1].world({TP::DOOR_X[2], TP::FLOOR + .02f, z * (TP::HW + 2)});
  stand(away, 0);
  frames(3, 60, [&](const View &) { return t.door[side(t)] < 1; });
  player.toFoot(sill, 0);
  const float s = t.now.s;
  float least = 1;
  frames(Metro::DWELL_END + 12, 60, [&](const View &) { return least = std::min(least, t.door[side(t)]), true; });
  const vec3 l = t.car[1].local(hero.p);
  CHECK(t.now.stands && t.now.s == s, "it left with somebody in the door: %.2f %.2f %.2f in the car, mode %d, act %d, dead %d", l.x, l.y, l.z, (int)hero.mode, (int)player.act, hero.dead);
  CHECK(least > .3f, "a door went through the one standing in it (%.2f open)", least);
  player.toFoot(away, 0);
  frames(9, 60, [&](const View &) { return t.now.stands; });
  CHECK(!t.now.stands && t.door[side(t)] == 0, "it does not leave once the door is free");
  printf("  the doors waited, at their narrowest %.2f open\n", least);
}
// Nobody else gets closer than that, also when somebody holds a door for minutes.
static void queue() {
  arrive(train(0), 0);
  Metro::Train &t = train(0);
  const Metro::Run &r = metroTrains.run[t.run];
  const int n = (int)metroTrains.train.size();
  stand({0, 1, 0}, 0);
  float least = 1e9f;
  for (int i = 0; i < (int)(700 / DT); i++) {
    if (i < 400 / DT && t.now.stands && t.now.left < 8) t.t -= DT;  // held
    metroTrains.step(DT);
    for (int a = 0; a < n; a++)
      for (int b = 0; b < a; b++)
        if (train(a).run == train(b).run && metro::trackAt(r.line, train(a).now.side, train(a).now.s) * metro::trackAt(r.line, train(b).now.side, train(b).now.s) > 0) least = std::min(least, fabsf(train(a).now.s - train(b).now.s));
  }
  CHECK(n < 2 || least > 76, "two trains on a track, %.0f m apart", least);
  printf("  %d trains, never closer than %.0f m on a track, with one of them held for 400 s\n", n, least);
}
static void board() {
  Metro::Train &t = train(1);
  arrive(t, 1);
  stand(t.car[2].world({0, TP::FLOOR + .02f, .55f}), t.car[2].yaw);
  frames(3, 60, [&](const View &) { return true; });
  player.toBoard();
  vec3 was;
  float worst = 0, low = 0;
  int n = 0, falls = 0;
  frames(60, 60, [&](const View &) {
    const vec3 l = t.car[2].local(hero.p);
    const float d = len(flat(l - was));
    if (n++ > 60) {
      if (d > .5f) falls++;  // he rode into the end of the car and gets up further back
      else if (sk8.st != SK_BAIL) worst = std::max(worst, d);  // whoever falls, falls as he likes
      low = std::min(low, l.y - TP::FLOOR);
    }
    was = l;
    CHECK(metroTrains.aboard == 1 && hero.mode == PM_BOARD, "off the board or the train at s %.1f: %.2f %.2f %.2f, mode %d", t.now.s, l.x, l.y, l.z, (int)hero.mode);
    return bad < 6;
  });
  CHECK(worst < .14f, "the board jumps %.3f m within a picture", worst);
  CHECK(low > -.05f, "the board sinks %.2f m into the floor", low);
  CHECK(falls < 40, "fell %d times in a minute", falls);
  printf("  a minute on the board: at most %.3f m a picture, %d falls at the ends of the car\n", worst, falls);
}
static void hit() {
  Metro::Train &t = train(0);
  const Metro::Run &r = metroTrains.run[t.run];
  arrive(t, 0);
  t.t += Metro::DWELL_END + 12;
  game.tick(false);
  const float o = metro::trackO(metro::lineDefs()[r.line].form, 1);
  const vec3 p = metro::map().world(r.line, t.now.s + (t.now.v > 0 ? 90 : -90), o, 0);
  stand({p.x, metro::map().world(r.line, t.now.s + 90, o, 0).y - 11.5f, p.z}, 0);
  const float y = hero.p.y;
  bool struck = false;
  float low = y, high = y, after = 0;
  frames(14, 60, [&](const View &) {
    struck |= metroTrains.struck > 0;
    low = std::min(low, hero.p.y), high = std::max(high, hero.p.y);
    return !(hero.dead && (after += 1 / 60.f) > 1.5f);
  });
  CHECK(struck, "the train went through somebody on the track");
  CHECK(low > y - 1.f && high < y + 4.3f, "thrown out of the tunnel: %.1f .. %.1f around %.1f", low, high, y);
  CHECK(metro::inside(hero.p + vec3{0, .4f, 0}), "lies in the rock at %.1f %.1f %.1f", hero.p.x, hero.p.y, hero.p.z);
  printf("  hit: health %.2f, lies at %.1f %.1f %.1f\n", hero.hp, hero.p.x, hero.p.y, hero.p.z);
  hero.hp = 1, hero.dead = false;
}
static void again() {
  Metro::Train &t = train(0);
  arrive(t, 0);
  stand(t.car[1].world({0, TP::FLOOR + .02f, .4f}), 0);
  frames(44, 60, [&](const View &) { return true; });
  const vec3 l0 = t.car[1].local(hero.p);
  const long end = recd.count - 1;
  moments.beat({BT_LEAP, end - 1100, end - 900, end - 500, 5, hero.p}, 9, "IN THE TRAIN", "", false);
  moments.close();
  game.startReplay();
  CHECK(game.mode == Game::REPLAY, "no replay");
  int n = 0;
  float worst = 0, step = 0, s = 0;
  for (; n < 60 * 20 && game.mode == Game::REPLAY; n++) {
    game.advance(1 / 60.f, false);
    if (game.mode != Game::REPLAY) break;
    CarPose c;
    const int k = Metro::carAt(game.shown, game.shown.pos, &c);
    CHECK(k >= 0 && game.shown.train[k / TP::CARS].id == 0 && k % TP::CARS == 1, "the replay leaves the player beside the train");
    if (k < 0) break;
    worst = std::max(worst, len(c.local(game.shown.pos) - l0));
    if (n) step = std::max(step, fabsf(game.shown.train[k / TP::CARS].s - s));
    s = game.shown.train[k / TP::CARS].s;
  }
  if (game.mode == Game::REPLAY) game.endReplay();
  CHECK(n > 60, "the replay is too short: %d pictures", n);
  CHECK(worst < .03f, "in the replay the player slides %.3f m through the car", worst);
  printf("  replay of %d pictures: %.4f m apart, the train moves at most %.2f m a picture\n", n, worst, step);
}
// Skitching behind a metro train: grab the rear anticlimber on the trackbed, get pulled into the tunnel, balance, and release cleanly.
static void skitch(int i) {
  Metro::Train &t = train(i);
  arrive(t, 0);
  const Metro::Run &r = metroTrains.run[t.run];
  // Advance to 1.5s before departure so doors are closing and the train is about to pull out.
  t.t = fmodf(t.t + std::max(0.f, t.now.left - 1.5f), r.round);
  t.now = r.at(t.t);
  t.door[0] = t.door[1] = 0;
  for (int c = 0; c < TP::CARS; c++) t.car[c] = Metro::pose(r.line, t.now.side, t.now.s, c);
  const int dir = t.now.next >= 0 && metro::map().stop[t.now.next].s < t.now.s ? -1 : 1;
  const int tail = dir > 0 ? TP::CARS - 1 : 0;
  const CarPose &c = t.car[tail];
  const vec3 behind = c.world({TP::HL + 1.2f, -.25f, 0});
  const float tyaw = wrapPi(c.yaw + PI);
  stand(behind, tyaw);
  player.toBoard();
  sk8.vel = {};
  sk8.stopped = true;
  game.tick(true);
  CHECK(hero.mode == PM_BOARD && sk8.st == SK_GROUND, "not on board behind train %d", i);
  CHECK(sk8.towCan >= 0, "cannot grab rear of train %d (pos=%.1f %.1f %.1f car=%.1f %.1f %.1f)", i, sk8.pos.x, sk8.pos.y, sk8.pos.z, c.p.x, c.p.y, c.p.z);
  // Press E to grab on.
  game.in = Input();
  game.in.hit[K_ACT] = game.in.down[K_ACT] = true;
  game.tick(true);
  game.in = Input();
  CHECK(sk8.tow >= 0, "failed to grab rear of train %d", i);
  // Ride behind the train for 14 seconds while counter-steering to stay centered.
  float peakV = 0, maxErr = 0;
  bool kept = true, bailed = false;
  frames(14, 60, [&](const View &) {
    game.in = Input();
    if (sk8.towU > .12f) game.in.down[K_LEFT] = true;
    else if (sk8.towU < -.12f) game.in.down[K_RIGHT] = true;
    if (sk8.tow < 0) kept = false;
    if (sk8.st == SK_BAIL) bailed = true;
    peakV = std::max(peakV, len(flat(sk8.vel)));
    const vec3 goal = t.car[tail].world({TP::HL + .90f, 0, -sk8.towU});
    maxErr = std::max(maxErr, len(flat(goal - sk8.pos)));
    return kept && !bailed;
  });
  CHECK(kept && !bailed, "lost train %d while skitching (kept=%d bailed=%d st=%d tow=%d)", i, kept, bailed, sk8.st, sk8.tow);
  CHECK(peakV > 10.f, "train %d did not pull skater up to speed (peak %.2f m/s)", i, peakV);
  CHECK(sk8.towD > 50.f, "train %d skitch distance too short (%.1f m)", i, sk8.towD);
  CHECK(sk8.cb.on && sk8.cb.base > 200.f, "train %d skitch did not score combo (on=%d base=%.1f)", i, sk8.cb.on, sk8.cb.base);
  // Release with E and verify clean coasting.
  game.in = Input();
  game.in.hit[K_ACT] = game.in.down[K_ACT] = true;
  game.tick(true);
  game.in = Input();
  CHECK(sk8.tow < 0, "did not release train %d on K_ACT", i);
  frames(1.5f, 60, [&](const View &) { return sk8.st != SK_BAIL; });
  CHECK(sk8.st != SK_BAIL, "bailed right after releasing train %d", i);
  printf("  skitch train %d (line %s): peak %.1f m/s, pulled %.1f m, maxErr %.2f m, combo %.0f\n", i, metro::lineDefs()[r.line].letter, peakV, sk8.towD, maxErr, sk8.cb.base);
}

int main(int c, char **v) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const std::string part = c > 1 ? v[1] : "";
  int shard = 0;
  sscanf(part.c_str(), "%d/4", &shard);
  auto want = [&](const char *n, int k) { return part == n || k == shard || (part.empty() && k > 0); };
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
  if (want("clock", 1)) clockwork();
  if (want("ride", 2)) {
    ride(0, 0, 1, 60, false);
    ride(1, 1, 2, 30, false);
    ride(0, 1, 3, 120, true);
  }
  if (want("tubes", 3))  // the shuttles of the crosstown, one in each tube
    for (int i = 0, n = 0; i < (int)metroTrains.train.size(); i++)
      if (metro::lineDefs()[metroTrains.run[metroTrains.train[i].run].line].form == metro::TUBES) ride(i, n & 1, 1 + n, 60, n == 1), n++;
  if (want("long", -1))
    for (int i = 0; i < 9; i++) ride(i & 1, i / 2 & 1, i % TP::CARS, 60, i % 3 == 2);
  if (want("doors", 1)) doors();
  if (want("queue", 4)) queue();
  if (want("board", 3)) board();
  if (want("hit", 1)) hit();
  if (want("replay", 4)) again();
  if (want("skitch", 4)) {
    skitch(0);
    for (int i = 0; i < (int)metroTrains.train.size(); i++)
      if (metro::lineDefs()[metroTrains.run[metroTrains.train[i].run].line].form == metro::TUBES) {
        skitch(i);
        break;
      }
  }
  printf(bad ? "metro trains: %d problems\n" : "metro trains: all good\n", bad);
  fflush(stdout);
  if (bad) _exit(1);
  return 0;
}
