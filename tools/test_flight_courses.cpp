// The Flight School courses can be flown: a simple pilot steers each one through the real controls, physics and collision solids.
// Run from the repository root with
//   ./tools/run_game_test.sh tools/test_flight_courses.cpp --dev                  every course in its own plane
//   linux/build/tests/test_flight_courses-dev 4 [speed]                           one course (0..7), once built
// A crash leaves the pilot in hospital and spoils what comes after it in the same run, so read only the first FAIL and rerun the rest one at a time.
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static void run(int ticks) {
  for (int i = 0; i < ticks; i++) {
    W.stream(hero.p, hero.v, true);  // the game does this once a frame; without it the city ahead is missing
    game.tick(true);
    memset(game.in.hit, 0, sizeof game.in.hit);
    memset(game.in.rel, 0, sizeof game.in.rel);
  }
}

// cruise: the speed the pilot holds on straights.
static bool fly(int course, float cruise) {
  const FlightDef &d = FLIGHTS[course];
  const int kind = d.plane;
  const vec3 field = AIRFIELD[d.startField];
  const float yaw = d.rings[0].z > field.z ? PI / 2 : -PI / 2;
  game.in = Input();
  W.stream(field, {}, true);
  player.toFoot(onLand(field + vec3{12, 0, 0}), yaw);
  run(5);
  const int id = cars.spawn(kind, onLand(field), yaw, VM_SIM);
  assert(id >= 0);
  Vehicle &c = cars.v[id];
  player.enter(id);
  run(10);
  missions.flights = 0;
  missions.sideBegin(Missions::FLIGHT_SCHOOL, course);
  const FlightStrip strip = d.landField >= 0 ? flightStrip(d.landField) : FlightStrip{};
  int idx = 0;
  bool linedUp = false;
  float t = 0;
  for (; t < d.time + 5 && !c.wrecked && !(missions.flights >> course & 1) && missions.cur == Missions::FLIGHT_SCHOOL; t += DT) {
    idx = (int)missions.num[2];
    const int n = (int)d.rings.size();
    vec3 aim;
    float want = cruise;
    bool final = false;
    if (idx < n) {
      // follow the straight line from the last ring to this one, and slow down before a sharp corner
      const vec3 g = d.rings[idx], a = idx ? d.rings[idx - 1] : c.p;
      const vec3 leg = flat(g - a);
      const float L = std::max(len(leg), 1.f), along = dot(flat(c.p - a), leg) / L;
      const float s = clampf(along + 30, 0, L);
      aim = idx ? a + (g - a) * (s / L) : g;
      // a turn of more than 35 degrees within the next 90 m, however many rings it is spread over, is a corner
      float ahead = len(flat(g - c.p));
      for (int i = idx; i + 1 < n && ahead < 90; ahead += len(flat(d.rings[i + 1] - d.rings[i])), i++)
        if (dot(norm(flat(c.fwd())), norm(flat(d.rings[i + 1] - d.rings[i]))) < .8f) want = kind == VK_HUDSON ? 13 : 24;  // the trainer turns half as fast
      if (kind == VK_VIPER) want = std::max(want, 31.f);
    } else {  // cut the throttle at the near end of the strip and set her down, along its long side
      const bool alongX = strip.hx > strip.hz;
      const float half = alongX ? strip.hx : strip.hz;
      const vec3 g = d.rings.back(), axis = alongX ? vec3{1, 0, 0} : vec3{0, 0, 1};
      const vec3 run_ = axis * sgn(dot(strip.at - g, axis));
      aim = strip.at + run_ * half;
      want = kind == VK_VIPER ? 33 : 24;  // the jet drops its nose below 31 m/s
      final = dot(c.p - strip.at, run_) > -half - 15;
      // the last leg comes in against the landing direction: fly out, turn, and come back down the middle of the strip
      if (dot(g - d.rings[n - 2], run_) < 0) {
        const vec3 out = strip.at - run_ * (half + 260);
        linedUp = linedUp || len(flat(out - c.p)) < 60;
        const float along = dot(c.p - strip.at, run_);
        // on the way back it holds a glide slope down to the near end of the strip
        aim = linedUp ? strip.at + run_ * std::min(along + 70, half) + vec3{0, clampf((-half - along - 70) * .12f, 0, 30), 0} : out + vec3{0, 30, 0};
        final = linedUp && along > -half - 15;
        if (!linedUp) want = 30;
      }
    }
    const vec3 to = aim - c.p;
    const float err = wrapPi(atan2f(to.z, to.x) - c.yaw());
    if (fabsf(err) > .3f) want = std::min(want, 27.f);
    game.in.lx = clampf(err * 3.f, -1.f, 1.f);
    const float climb = final ? -.2f : atan2f(to.y, std::max(len(flat(to)), 12.f));
    game.in.ly = c.airborne ? -clampf((climb - c.pitch) * 6.f, -1.f, 1.f) : 0.f;
    const float speed = len(c.v);
    const bool down = idx >= n && !c.airborne;
    game.in.rt = !down && !final && speed < want ? 1.f : 0.f;
    game.in.lt = down || speed > want + 3 ? 1.f : 0.f;
    run(1);
    assert(dot(c.p - hero.p, c.p - hero.p) < 100 || c.wrecked);
  }
  const bool ok = (missions.flights >> course & 1) != 0 && !c.wrecked;
  printf("%s  %-22s %-7s %5.1f s (limit %.0f, gold %.0f), ring %d/%zu", ok ? "ok  " : "FAIL", d.name, vehSlug(kind), t, d.time, d.goldTime,
         (int)missions.num[2], d.rings.size());
  if (ok) printf("\n");
  else printf("  %s at %.0f %.1f %.0f\n", c.wrecked ? "crashed" : "stopped", c.p.x, c.p.y, c.p.z);
  missions.cur = -1;
  game.in = Input();
  player.toFoot(onLand(field + vec3{12, 0, 0}), yaw);
  cars.remove(id);
  run(5);
  return ok;
}

int main(int argc, char **argv) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const int only = argc > 1 ? atoi(argv[1]) : -1;
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(320, 180);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.warm(0, 320, 180, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;
  gEnv.rate = gEnv.rain = gEnv.wet = gEnv.fog = 0;
  int bad = 0;
  for (int course = std::max(only, 0); course < (only < 0 ? FLIGHT_N : std::min(only + 1, FLIGHT_N)); course++)
    bad += !fly(course, argc > 2 ? (float)atof(argv[2]) : 40.f);
  W.shut();
  egl.shutdown();
  printf(bad ? "FLIGHT COURSES FAILED: %d\n" : "FLIGHT COURSES PASSED\n", bad);
  return bad != 0;
}
