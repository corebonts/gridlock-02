// Dying or being arrested wipes the slate: nothing the player set off before brings the police after they are back. Run from the repository root with
//   ./tools/run_game_test.sh tools/test_respawn.cpp --dev
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static void run(float seconds) {
  for (int i = 0; i < int(seconds / DT); i++) game.tick(false);
}
// The same with no traffic near this car: a driver who bumps into it would rightly take over the blame.
static void runClear(float seconds, int id) {
  for (int i = 0; i < int(seconds / DT); i++) {
    for (auto &c : cars.v)
      if (c.on && c.id != id && !c.mission && len(c.p - cars.v[id].p) < 15) cars.remove(c.id);
    game.tick(false);
  }
}
static int park(int kind, vec3 p, int driver) {
  const int id = cars.spawn(kind, onLand(p), 0, VM_SIM);
  assert(id >= 0);
  cars.v[id].driver = driver;
  return id;
}

int main() {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  gStory = false;
  gLinuxNoAudio = true;
  linux_host::initLinuxFonts("");
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(640, 360);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.mode = Game::PLAY;
  front.title = false;

  const vec3 start{avX(A6) + 12, 0, stZ(47)};
  W.stream(start, {}, true);
  player.toFoot(onLand(start), 0);
  run(5);
  police.clear();
  const vec3 h = hero.p;

  // A police car with an officer in it, which needs no witness, is still burning when the player dies. A report is still on its way.
  const int cop = park(VK_POLICE, h + vec3{-16, 0, 0}, DR_COP);
  cars.v[cop].health = 0;
  cars.v[cop].blame = DR_PLAYER;
  cars.v[cop].fireT = 7.2f - 6;
  police.calls.push_back({4.8f, 1, 1, h});
  blasts.queue(h + vec3{0, 1, 30}, 1, 6, DR_PLAYER);
  gDestruct.throwCharge(h + vec3{0, 1, -30}, {});
  gDestruct.charges[0].fuse = 6;
  gDestruct.own(0, DR_PLAYER);
  hero.hurt(10);
  runClear(4.2f, cop);
  assert(!hero.dead && hero.hp == 1);
  assert(police.calls.empty() && !police.wanted());
  assert(cars.v[cop].on && !cars.v[cop].wrecked && cars.v[cop].blame == DR_NONE);
  assert(!blasts.q.empty() && blasts.q[0].by == DR_NONE);
  assert(gDestruct.charges[0].by == DR_NONE && !gDestruct.owned(0));
  run(4);
  assert(cars.v[cop].wrecked && blasts.q.empty());
  assert(!police.wanted());
  puts("PASS nothing set off before dying brings the police afterwards");

  hero.busted = true;
  hero.deadT = 0;
  police.calls.push_back({4.8f, 1, 1, hero.p});
  run(4.2f);
  assert(!hero.busted && police.calls.empty() && !police.wanted());
  puts("PASS an arrest wipes the slate too");
  // What the player does from now on counts as before.
  const int next = park(VK_POLICE, hero.p + vec3{10, 0, 0}, DR_COP);
  cars.explode(next, DR_PLAYER);
  run(.2f);
  assert(police.wanted());
  puts("PASS a new crime after respawning is still a crime");

  W.shut();
  egl.shutdown();
  return 0;
}
