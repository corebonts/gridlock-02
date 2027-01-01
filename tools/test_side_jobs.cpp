// Run with ./tools/run_game_test.sh tools/test_side_jobs.cpp --dev
#include "src/gridlock.cpp"
#include <cassert>

static void tick(bool press = false) {
  Input in;
  in.hit[K_ACT] = press;
  in.down[K_ACT] = true;  // holding Use alone must never start or cancel a shift
  gDash.blips.clear();
  missions.keys(in);
  missions.step(DT);
}

static void start(int kind, int job) {
  if (hero.veh >= 0) cars.remove(hero.veh);
  hero.p = {avX(A6), 0, stZ(47)};
  hero.veh = cars.spawn(kind, hero.p, -PI / 2, VM_SIM);
  assert(hero.veh >= 0);
  hero.mode = PM_CAR;
  cars.v[hero.veh].driver = DR_PLAYER;
  missions.restT = 0;
  tick();
  assert(missions.cur < 0);
  tick(true);
  assert(missions.cur == job);
}

static void arrive() {
  assert(gDash.goalOn && gDash.timer > 0);
  hero.p = cars.v[hero.veh].p = gDash.goal;
}

int main() {
  gStory = false;
  gMap.build();
  W.cell.resize(W.GX * W.GZ);
  W.rcell.resize(W.GX * W.GZ);
  start(VK_SEDAN, -1);
  for (int kind : {VK_CAB, VK_OLDCAB}) {
    start(kind, Missions::TAXI);
    tick();
    assert(missions.cur == Missions::TAXI && cars.v[hero.veh].lights & VL_TAXI);  // free, and the roof lamp says so
    // A passenger leaving after a timeout must not trigger another fare timer.
    missions.st = 1;
    missions.enter = false;
    missions.num[0] = DT;
    tick();
    assert(missions.st == 2);
    tick();
    assert(gDash.timer < 0 && !gDash.goalOn);
    tick(true);
    assert(missions.cur < 0);
  }
  start(VK_POLICE, Missions::VIGIL);
  tick(true);
  assert(missions.cur < 0);
  for (int kind : {VK_VAN, VK_MAILVAN, VK_TRUCK}) {
    start(kind, Missions::DELIVERY);
    long cash = hero.cash;
    tick();
    arrive();
    for (int i = 0; i < 130; ++i) tick();
    assert(missions.st == 1 && hero.cash == cash);
    arrive();
    for (int i = 0; i < 130; ++i) tick();
    assert(missions.streak == 1 && hero.cash > cash && missions.st == 0);
    tick(true);
    assert(missions.cur < 0 && !gDash.goalOn);
  }
  start(VK_FIRETRUCK, Missions::FIREFIGHTER);
  long cash = hero.cash;
  tick();
  arrive();
  for (int i = 0; i < 500; ++i) tick();
  assert(hero.cash == cash && missions.progress == 0);
  cars.v[hero.veh].in.hand = true;
  for (int i = 0; i < 500; ++i) tick();
  assert(missions.streak == 1 && hero.cash > cash);
  missions.deadline = DT;
  tick();
  assert(missions.cur < 0 && !gDash.goalOn);
  start(VK_VAN, Missions::DELIVERY);
  hero.mode = PM_FOOT;
  for (int i = 0; i < 970; ++i) tick();
  assert(missions.cur < 0);
  puts("Side jobs passed");
  return 0;
}
