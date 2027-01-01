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
  cars.remove(i);
}
static void varieties() {
  // 1. All 7 DeadPose variants produce finite, distinct skeletons across sedan, low sports car, and bus.
  for (int kind : {VK_SEDAN, VK_SPORT, VK_BUS}) {
    const int i = car(kind, ROAD);
    Vehicle &c = cars.v[i];
    c.dead = 1;
    c.driver = DR_NONE;
    vec3 headPos[8] = {};
    for (uint8_t p = DP_WINDOW; p <= DP_WINDOW_OUT; p++) {
      c.deadPose[0] = p;
      c.deadT[0] = 1.f;
      Snap s;
      cars.write(s);
      const Skel sk = driverSkel(s.veh_[i]);
      for (int j = 0; j < J_N; j++) {
        assert(std::isfinite(sk.j[j].x) && std::isfinite(sk.j[j].y) && std::isfinite(sk.j[j].z));
      }
      headPos[p] = c.local(sk.j[J_HEAD]);
      if (p == DP_BACK) assert(headPos[p].y <= carArt.info[kind].roofY - .05f && "slumped back head stays under roof");
      if (p == DP_WINDOW_HANG) assert(fabsf(headPos[p].z) >= c.s().half.z - .05f && "window hang leans out over sill");
    }
    assert(len(headPos[DP_WHEEL] - headPos[DP_BACK]) > .35f && "wheel vs back poses are clearly distinct");
    assert(len(headPos[DP_CONSOLE] - headPos[DP_WINDOW]) > .35f && "console vs window poses are clearly distinct");
    assert(len(headPos[DP_WHEEL] - carArt.info[kind].helm) < .35f && "wheel slump puts head near steering wheel");
    cars.remove(i);
  }
  // 2. DP_WHEEL triggers stuck horn when head hits wheel (~0.24 s).
  {
    const int i = car(VK_SEDAN, ROAD);
    Vehicle &c = cars.v[i];
    c.dead = 1;
    c.driver = DR_NONE;
    c.deadPose[0] = DP_WHEEL;
    c.deadT[0] = 0;
    c.deadFlags[0] = 0;
    c.stuck = 0;
    run(40);
    assert(c.stuck > 0 && "DP_WHEEL sounds the horn once head hits wheel");
    cars.remove(i);
  }
  // 3. DP_DOOR_OUT swings the door open, ejects a dead ragdoll, and clears c.dead & 1.
  {
    const int i = car(VK_SEDAN, ROAD);
    Vehicle &c = cars.v[i];
    c.dead = 1;
    c.driver = DR_NONE;
    c.deadPose[0] = DP_DOOR_OUT;
    c.deadT[0] = 0;
    c.deadFlags[0] = 0;
    run(65);
    assert(c.door > .5f && "DP_DOOR_OUT swings driver door open");
    assert(!(c.dead & 1) && "DP_DOOR_OUT clears driver dead bit after falling out");
    int down = 0;
    for (const auto &n : life.folk()) down += n.on && n.hp <= 0 && len(n.p - c.p) < 6;
    assert(down >= 1 && "DP_DOOR_OUT leaves a dead body on the road");
    cars.remove(i);
  }
  // 4. DP_WINDOW_OUT shatters intact side glass if needed, ejects dead ragdoll, and clears c.dead & 1.
  {
    const int i = car(VK_SEDAN, ROAD + vec3{14, 0, 0});
    Vehicle &c = cars.v[i];
    c.dead = 1;
    c.driver = DR_NONE;
    c.deadPose[0] = DP_WINDOW_OUT;
    c.deadT[0] = 0;
    c.deadFlags[0] = 0;
    run(65);
    assert((c.broken >> VP_GLASS_L & 1) && "DP_WINDOW_OUT breaks side glass if intact");
    assert(!(c.dead & 1) && "DP_WINDOW_OUT clears driver dead bit after falling out");
    cars.remove(i);
  }
  // 5. Front passenger (seat 1) death posing and DP_DOOR_OUT (swings passenger door negative).
  {
    const int i = car(VK_POLICE, ROAD + vec3{28, 0, 0}, DR_COP);
    Vehicle &c = cars.v[i];
    c.mate = 1;
    c.dead = 2;
    c.deadPose[1] = DP_CONSOLE;
    c.deadT[1] = 1.f;
    Snap s;
    cars.write(s);
    const Skel psk = passengerSkel(s.veh_[i], CarArt::crewLook(c.gen, DR_COP), 1);
    assert(std::isfinite(psk.j[J_HEAD].x) && c.local(psk.j[J_HEAD]).z < c.s().seat.z * -1.f && "passenger console slump leans inward");
    c.deadPose[1] = DP_DOOR_OUT;
    c.deadT[1] = 0;
    c.deadFlags[1] = 0;
    run(65);
    assert(c.door < -.5f && "passenger DP_DOOR_OUT swings passenger door open");
    assert(!(c.dead & 2) && "passenger DP_DOOR_OUT clears passenger dead bit");
    cars.remove(i);
  }
  // 6. Random fatal shots across multiple cars produce more than 1 distinct death pose.
  {
    uint32_t seen = 0;
    for (int k = 0; k < 18; k++) {
      const int i = car(VK_SEDAN, ROAD + vec3{0, 0, -20});
      Vehicle &c = cars.v[i];
      const vec3 from = (k % 3 == 0) ? vec3{4, 1.25f, -.38f} : (k % 3 == 1) ? vec3{0, 1.35f, -5} : vec3{0, 1.35f, 5};
      fire(i, from, J_HEAD, 1.f);
      if (!(c.dead & 1)) printf("MISS k=%d from=(%.2f,%.2f,%.2f) wound=%d dead=%u\n", k, from.x, from.y, from.z, c.wound[0], c.dead);
      assert(c.dead & 1);
      seen |= 1u << c.deadPose[0];
      cars.remove(i);
    }
    int kinds = 0;
    for (int p = DP_WINDOW; p <= DP_WINDOW_OUT; p++) kinds += (seen >> p) & 1;
    assert(kinds >= 3 && "shots produce varied death poses, not just one");
  }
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
  const std::pair<const char *, void (*)()> parts[] = {{"window", window}, {"metal", metal}, {"fare", fare}, {"others", others}, {"squad", squad}, {"varieties", varieties}};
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
