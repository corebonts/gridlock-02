// The Flight School courses can be flown: a simple pilot steers each one (planes and helicopters) through the real
// controls, physics and collision solids.
// Run from the repository root with
//   ./tools/run_game_test.sh tools/test_flight_courses.cpp --dev                  every course in its own aircraft
//   linux/build/tests/test_flight_courses-dev 4 [speed]                           one course (0..FLIGHT_N-1), once built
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

// cruise: the speed the pilot holds on straights (0 = aircraft-default fast cruise).
static bool fly(int course, float cruise) {
  const FlightDef &d = FLIGHTS[course];
  const int kind = d.plane;
  const bool heli = kind == VK_HELI;
  const vec3 field = heli ? helipadSpot(d.startField) : AIRFIELD[d.startField];
  const float yaw = heli ? atan2f(d.rings[0].z - field.z, d.rings[0].x - field.x) : (d.rings[0].z > field.z ? PI / 2 : -PI / 2);
  const float baseCruise = cruise > 0 ? cruise : (kind == VK_VIPER ? 115.f : kind == VK_FALCON ? 78.f : kind == VK_HUDSON ? 56.f : 58.f);
  game.in = Input();
  W.stream(field, {}, true);
  player.toFoot(onLand(field + vec3{heli ? (d.startField ? -8.f : 8.f) : 12.f, 0, 0}), yaw);
  run(5);
  for (auto &q : cars.v)
    if (q.on && len(flat(q.p - field)) < 14.f) cars.remove(q.id);
  const int id = cars.spawn(kind, onLand(field), yaw, VM_SIM);
  assert(id >= 0);
  Vehicle &c = cars.v[id];
  if (heli) c.rpm = 6000.f;
  player.enter(id);
  run(10);
  flights.done = 0;
  missions.sideBegin(Missions::FLIGHT_SCHOOL, course);
  const FlightStrip strip = d.landField >= 0 ? flightStrip(d.landField) : FlightStrip{};
  int idx = 0;
  bool linedUp = false, hurtLogged = false;
  float t = 0;
  for (; t < d.time + 5 && !c.wrecked && !(flights.done >> course & 1) && missions.cur == Missions::FLIGHT_SCHOOL; t += DT) {
    if (!hurtLogged && c.health < .95f) {
      printf("  [damage] course %d t=%.1fs ring %d/%zu hp=%.2f at %.0f %.1f %.0f\n", course, t, (int)missions.num[2], d.rings.size(), c.health, c.p.x, c.p.y, c.p.z);
      hurtLogged = true;
    }
    idx = (int)missions.num[2];
    const int n = (int)d.rings.size();
    if (heli) {
      const bool landing = idx >= n;
      const vec3 target = landing ? strip.at : d.rings[idx];
      const vec3 to = target - c.p;
      const float hd = len(flat(to));
      const float err = wrapPi(atan2f(to.z, to.x) - c.yaw());
      game.in.lx = clampf(err * 2.4f, -1.f, 1.f);
      if (!c.airborne) {
        game.in.rt = 1.f;
        game.in.lt = 0.f;
        game.in.ly = 0.f;
        game.in.down[K_OLLIE] = false;
      } else if (landing) {
        const float wantY = hd > 22 ? strip.at.y + clampf(hd * .18f, 6.f, 22.f) : strip.at.y - 2.f;
        const float dy = wantY - c.p.y;
        game.in.rt = dy > 1.2f ? clampf(dy * .15f, .1f, 1.f) : 0.f;
        game.in.lt = dy < -1.0f ? clampf(-dy * .18f, .1f, 1.f) : 0.f;
        const float sp = len(flat(c.v));
        const float wantSp = hd > 120 ? 44.f : hd > 45 ? 24.f : hd > 14 ? 9.f : hd > 4 ? 3.5f : 0.f;
        if (hd < 8.f && sp > 3.5f) {
          game.in.down[K_OLLIE] = true;
          game.in.ly = 0.f;
        } else {
          game.in.down[K_OLLIE] = false;
          const float align = cosf(err);
          game.in.ly = align > .2f ? clampf((wantSp - sp) * .15f + (wantSp / 58.f), -1.f, 1.f) : -.5f;
          if (hd < 5.f) game.in.ly = 0.f;
        }
      } else {
        // Aim smoothly through rings; slow before sharp corners or steep drops.
        float wantSp = baseCruise;
        if (idx + 1 < n) {
          const vec3 d0 = norm(flat(d.rings[idx] - c.p));
          const vec3 d1 = norm(flat(d.rings[idx + 1] - d.rings[idx]));
          const float cang = dot(d0, d1);
          if (hd < 110 && cang < .65f) wantSp = std::min(wantSp, 32.f);
          if (hd < 75 && cang < .25f) wantSp = std::min(wantSp, 20.f);
        } else if (d.landField >= 0 && hd < 130) {
          wantSp = std::min(wantSp, 28.f);
        }
        if (fabsf(err) > .45f) wantSp = std::min(wantSp, 22.f);
        const float sp = len(flat(c.v));
        const float dy = to.y;
        // Climb clear of the airfield apron right after liftoff before pushing hard forward.
        const bool lifting = idx == 0 && c.p.y < field.y + 12.f;
        const float needVy = lifting ? 12.f : clampf(dy / std::max(.6f, hd / std::max(sp, 18.f)), -13.f, 13.f);
        const float vyErr = needVy - c.v.y;
        game.in.rt = vyErr > .6f ? clampf(vyErr * .18f, .1f, 1.f) : 0.f;
        game.in.lt = vyErr < -.6f ? clampf(-vyErr * .18f, .1f, 1.f) : 0.f;
        game.in.down[K_OLLIE] = false;
        if (lifting) wantSp = std::min(wantSp, 14.f);
        game.in.ly = cosf(err) > 0 ? clampf(wantSp / 58.f + (wantSp - sp) * .08f, -1.f, 1.f) : -.6f;
      }
      run(1);
      assert(dot(c.p - hero.p, c.p - hero.p) < 100 || c.wrecked);
      continue;
    }

    vec3 aim;
    float want = baseCruise;
    bool final = false;
    if (idx < n) {
      // follow the straight line from the last ring to this one, and slow down before a sharp corner
      const vec3 g = d.rings[idx], a = idx ? d.rings[idx - 1] : c.p;
      const vec3 leg = flat(g - a);
      const float L = std::max(len(leg), 1.f), along = dot(flat(c.p - a), leg) / L;
      const float s = clampf(along + 35, 0, L);
      aim = idx ? a + (g - a) * (s / L) : g;
      // a turn of more than 35 degrees within the next 130 m, however many rings it is spread over, is a corner
      float ahead = len(flat(g - c.p));
      const float look = kind == VK_VIPER ? 180.f : 110.f;
      for (int i = idx; i + 1 < n && ahead < look; ahead += len(flat(d.rings[i + 1] - d.rings[i])), i++) {
        const float cang = dot(norm(flat(c.fwd())), norm(flat(d.rings[i + 1] - d.rings[i])));
        if (cang < .8f) want = std::min(want, kind == VK_HUDSON ? 22.f : kind == VK_FALCON ? 36.f : 55.f);
        if (cang < .4f) want = std::min(want, kind == VK_HUDSON ? 14.f : kind == VK_FALCON ? 26.f : 38.f);
      }
      if (kind == VK_VIPER) want = std::max(want, 32.f);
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
    if (fabsf(err) > .35f) want = std::min(want, kind == VK_VIPER ? 45.f : 30.f);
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
  const bool ok = (flights.done >> course & 1) != 0 && !c.wrecked;
  const bool gold = ok && t <= d.goldTime;
  printf("%s %2d %-24s %-7s %5.1f s (gold %3.0f%s, limit %3.0f), ring %d/%zu", ok ? "ok  " : "FAIL", course, d.name, vehSlug(kind), t, d.goldTime,
         gold ? "*" : " ", d.time, (int)missions.num[2], d.rings.size());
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
    bad += !fly(course, argc > 2 ? (float)atof(argv[2]) : 0.f);
  W.shut();
  egl.shutdown();
  printf(bad ? "FLIGHT COURSES FAILED: %d\n" : "FLIGHT COURSES PASSED\n", bad);
  return bad != 0;
}
