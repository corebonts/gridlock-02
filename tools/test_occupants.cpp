// Shooting people in vehicles: through the glass and in the open. Run with ./tools/run_game_test.sh tools/test_occupants.cpp --dev
// A part name as argument runs that one.
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static const vec3 ROAD{avX(A6), 0, stZ(47)};

static void run(int ticks) {
  for (int i = 0; i < ticks; i++) game.tick(false);
}
static int car(int kind, vec3 p, int driver = DR_CIVIL) {
  const int i = cars.spawn(kind, p, 0, VM_SIM);
  assert(i >= 0);
  cars.v[i].driver = driver;
  return i;
}
// One bullet from beside (z) or ahead of (x) the one in that seat, at his head or chest.
static void fire(int i, vec3 from, int joint, float dmg = .35f) {
  Snap s;
  cars.write(s);
  const VehS &o = s.veh_[i];
  const Skel k = cars.v[i].s().cls == VC_CAR ? driverSkel(o) : riderSkel(o, driverLook(o), 0);
  const vec3 at = k.j[joint], eye = cars.v[i].at(from);
  player.bullet(eye, norm(at - eye), 90, dmg, DR_PLAYER, -1);
}
static void window() {
  const int i = car(VK_SEDAN, ROAD);
  Vehicle &c = cars.v[i];
  assert(Occupants::seats(VehS()) == 0);
  fire(i, {0, 1.4f, -6}, J_CHEST);
  assert(c.broken & (1u << VP_GLASS_L | 1u << VP_GLASS_RT) && "the window bursts");
  assert(c.wound[0] > 0 && c.wound[0] < 100 && !c.dead && "one pistol bullet in the chest wounds");
  fire(i, {0, 1.4f, -6}, J_HEAD);
  assert(c.dead & 1 && c.driver == DR_NONE && "a head shot kills");
  c.driver = DR_CIVIL;
  run(2);
  assert(c.driver == DR_NONE && "nobody drives it while he sits there");
  vec3 at;
  assert(!Occupants::aimPoint(i, c.at({0, 1.4f, -6}), at));
  player.enter(i);
  assert(!c.dead && c.driver == DR_PLAYER && "he is put out when the player takes the wheel");
  int down = 0;
  for (const auto &n : life.folk()) down += n.on && n.hp <= 0 && len(n.p - c.p) < 5;
  assert(down == 1);
  player.toFoot(onLand(ROAD + vec3{0, 0, 8}), 0);
  cars.remove(i);
}
static void fare() {
  for (int kind : {VK_CAB, VK_OLDCAB}) {
    VehS o;
    o.kind = (int16_t)kind;
    o.driver = DR_CIVIL;
    o.mate = 0;
    assert(Occupants::seats(o) == 5 && "a taken cab has somebody in the back");
    o.lights = VL_TAXI;
    assert(Occupants::seats(o) == 1 && "a free one has not");
    assert(carArt.lit[kind][LT_ROOF].n && "and lights its roof lamp");
  }
}
static void metal() {
  const int i = car(VK_SEDAN, ROAD);
  Vehicle &c = cars.v[i];
  Snap s;
  cars.write(s);
  const vec3 chest = driverSkel(s.veh_[i]).j[J_CHEST];
  vec3 from = c.at({0, .3f, -6});  // low, through the door
  player.bullet(from, norm(chest - vec3{0, .3f, 0} - from), 90, .35f, DR_PLAYER, -1);
  assert(!c.wound[0] && "the door stops it");
  fire(i, {0, 7, -1}, J_HEAD);
  assert(!c.wound[0] && "the roof stops it");
  cars.remove(i);
}
static void others() {
  // a police bullet does not go looking for people, a job's car is spared, a biker is hit in the open
  int i = car(VK_SEDAN, ROAD);
  cars.v[i].mission = true;
  fire(i, {0, 1.4f, -6}, J_HEAD);
  assert(!cars.v[i].dead && cars.v[i].driver == DR_CIVIL);
  cars.remove(i);
  i = car(VK_SPORTBIKE, ROAD);
  fire(i, {0, 1.4f, -6}, J_HEAD);
  assert(cars.v[i].driver == DR_NONE && !cars.v[i].dead);
  run(240);
  cars.remove(i);
}
static void squad() {
  const int i = police.gang(VK_SEDAN, ROAD, 0, 2, WP_PISTOL);
  assert(i >= 0);
  fire(i, {0, 1.4f, -6}, J_HEAD);
  int u = 0;
  while (police.u[u].car != i || !police.u[u].on) u++;
  assert(cars.v[i].dead & 1 && police.u[u].crew == 1);
  for (int t = 0; t < 1200 && police.u[u].crew; t++) run(1);
  assert(police.u[u].crew == 0 && cars.v[i].dead & 1 && "the other one gets out, the dead one stays");
}
int main(int argc, char **argv) {
  const std::string only = argc > 1 ? argv[1] : "";
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(1280, 720);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.warm(0, 1280, 720, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;
  W.stream(ROAD, {}, true);
  player.toFoot(onLand(ROAD + vec3{0, 0, 8}), 0);
  const std::pair<const char *, void (*)()> parts[] = {{"window", window}, {"metal", metal}, {"fare", fare}, {"others", others}, {"squad", squad}};
  for (auto &p : parts)
    if (only.empty() || only == p.first) {
      printf("== %s\n", p.first);
      p.second();
      printf("PASS %s\n", p.first);
    }
  W.shut();
  egl.shutdown();
  return 0;
}
