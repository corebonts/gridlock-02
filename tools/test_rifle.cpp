// The .50 rifle: with plain aiming, through the scope, through doors and people, and at those too far off to have a body.
// Run with ./tools/run_game_test.sh tools/test_rifle.cpp --dev   A part name as argument runs that one.
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static const vec3 ROAD{avX(A6), 0, stZ(47)};

static void frames(int n) {
  for (int i = 0; i < n; i++) {
    game.advance(1 / 60.f);
    memset(game.in.hit, 0, sizeof game.in.hit);
  }
}
static void tap(Key k) {
  game.in.hit[k] = true;
  frames(1);
}
static void ready(vec3 p = ROAD, float yaw = -PI / 2) {
  game.in = Input();
  player.toFoot(onLand(p), yaw);
  mcam.yaw = yaw;
  mcam.pitch = 0;
  hero.has[WP_RIFLE] = hero.has[WP_PISTOL] = true;
  hero.ammo[WP_RIFLE] = 50;
  hero.weapon = WP_RIFLE;
  hero.heat = 0;
  hero.hp = 1;
  player.fireT = 0;
  frames(30);
}
// Looks at a point through the scope.
static void look(vec3 at) {
  const vec3 d = norm(at - player.camEye);
  mcam.yaw = atan2f(d.z, d.x);
  mcam.pitch = -asinf(d.y);
  hero.look = d;
}
static int person(vec3 p) {
  const int i = life.eject(onLand(p), 0, randomLook(life.r), nullptr, {0, 0, 0}, -1);
  assert(i >= 0);
  auto &n = life.npc[i];
  if (n.rag >= 0) life.rag[n.rag].upT = -1;
  n.hp = 1;
  return i;
}
static void zoom() {
  ready();
  assert(!player.scope);
  tap(K_V);
  assert(!player.scope && "without aiming V looks back");
  game.in.down[K_AIM] = true;
  frames(40);
  assert(player.aiming && !player.scope && fabsf(mcam.fov - .88f) < .03f && "plain aiming");
  const vec3 was = norm(player.aimAt - player.camEye);
  tap(K_V);
  frames(20);
  assert(player.scope == 1 && fabsf(mcam.fov - Player::SCOPE_FOV[1]) < .01f);
  assert(dot(was, hero.look) > .98f && "it opens on what he aimed at");
  tap(K_ZOOM);
  frames(20);
  assert(player.scope == 2 && fabsf(mcam.fov - Player::SCOPE_FOV[2]) < .01f);
  game.in.down[K_AIM] = false;
  frames(2);
  assert(!player.scope && "letting go lowers it");
  frames(60);
  assert(mcam.fov > .8f);
  tap(K_ZOOM);  // the touch button: no aim button held
  frames(30);
  assert(player.scope == 1 && player.aiming);
  tap(K_ZOOM), tap(K_ZOOM);
  assert(!player.scope);
  tap(K_ZOOM);
  tap(K_3);
  frames(2);
  assert(hero.weapon == WP_PISTOL && !player.scope && "another gun has no scope");
  tap(K_ZOOM);
  assert(!player.scope);
  tap(K_7);
  assert(hero.weapon == WP_RIFLE);
  // pad: LT and R3 raise the scope, and do not touch the free aim of the other guns
  linux_host::LinuxInput pad;
  pad.rawLt = 1;
  pad.gpDown[GP_R3] = true;
  pad.pump(DT);
  assert(game.in.hit[K_ZOOM] && !pad.map.freeAim);
  game.in = Input();
}
static void shot() {
  ready();
  game.in.down[K_AIM] = true;
  frames(30);
  const int n = hero.ammo[WP_RIFLE];
  tap(K_FIRE);
  frames(2);
  assert(hero.ammo[WP_RIFLE] == n - 1);
  tap(K_FIRE);
  frames(2);
  assert(hero.ammo[WP_RIFLE] == n - 1 && "the bolt has to be worked first");
  frames(100);
  tap(K_ZOOM);
  frames(10);
  tap(K_FIRE);
  frames(2);
  assert(hero.ammo[WP_RIFLE] == n - 2 && "and through the scope");
}
static void door() {
  ready(ROAD + vec3{0, 0, 30});
  for (bool heavy : {false, true}) {
    const int i = cars.spawn(VK_SEDAN, ROAD, 0, VM_SIM);
    assert(i >= 0);
    Vehicle &c = cars.v[i];
    c.driver = DR_CIVIL;
    Snap s;
    cars.write(s);
    const vec3 chest = driverSkel(s.veh_[i]).j[J_CHEST], from = c.at({0, .3f, -6});
    player.bullet(from, norm(chest - vec3{0, .1f, 0} - from), 90, heavy ? 3 : .35f, DR_PLAYER, -1);
    assert((c.dead & 1) == heavy && "the door stops a pistol, not the rifle");
    cars.remove(i);
  }
}
// Two in a row, shot through the scope with the trigger.
static void through() {
  ready();
  const vec3 f = yawDir(-PI / 2);
  for (auto &c : cars.v)
    if (c.on && len(c.p - ROAD) < 60) cars.remove(c.id);
  for (auto &n : life.npc)
    if (n.on && len(n.p - ROAD) < 40) life.drop((int)(&n - life.npc));
  const int a = person(ROAD + f * 24), b = person(ROAD + f * 26);
  tap(K_ZOOM);
  frames(3);
  auto mid = [&](int i) { return life.npc[i].rag >= 0 ? player.chestOf(i) : life.npc[i].p + vec3{0, 1, 0}; };
  const vec3 eye = player.camEye, d = norm(mid(a) - eye);
  const float L = len(mid(a) - eye);
  float t = player.bullet(eye, d, Player::RIFLE_RANGE, 3, DR_PLAYER, -1);
  printf("at %.1f of %.1f m: person %d, wanted %d\n", t, L, player.hitNpc, a);
  assert(player.hitNpc == a && t < L + .5f && life.npc[a].hp <= 0);
  look(mid(b));
  frames(1);
  look(mid(b));
  player.fireT = 0;
  tap(K_FIRE);
  frames(2);
  assert(life.npc[b].hp <= 0 && "what is in the cross hairs is hit");
}
// Somebody who is only a figure, beyond where people have bodies.
static void distance() {
  int tried = 0, hit = 0;
  float most = 0;
  for (int st : {47, 45, 42, 50, 40, 53}) {
    if (tried >= 6) break;
    ready({avX(A6), 0, stZ(st)});
    frames(240);
    for (int i = 0; i < FAR_N && tried < 6; i++) {
      const auto &g = life.fig[i];
      if (g.link < 0 || g.mate >= 0) continue;
      const vec3 p = life.spot(life.at(g.link), g.s, g.lat) + vec3{0, 1, 0}, eye = player.camEye, d = norm(p - eye);
      const float D = len(p - eye);
      if (D < life.rIn || W.ray(eye, d, D, true) < D) continue;
      for (int c = -1; carsRay(eye, d, D + 1, &c) < D + 1 && c >= 0; c = -1) cars.remove(c);
      tried++;
      const float t = player.bullet(eye, d, Player::RIFLE_RANGE, 3, DR_PLAYER, -1);
      const int k = player.hitNpc;  // he, or somebody in front of him
      printf("%.0f m: person %d at %.0f m\n", D, k, t);
      if (k < 0) continue;
      const int id = life.npc[k].id;
      assert(life.npc[k].hp <= 0 && t < D + 1);
      hit++;
      most = std::max(most, t);
      if (!player.scope) tap(K_ZOOM);
      for (int q = 0; q < 120; q++) {  // he keeps watching
        look(player.chestOf(k));
        frames(1);
      }
      assert(life.npc[k].on && life.npc[k].id == id && "the body stays to be seen");
      tap(K_ZOOM), tap(K_ZOOM);
    }
  }
  printf("figures: %d tried, %d hit, the farthest at %.0f m\n", tried, hit, most);
  fflush(stdout);
  assert(tried >= 4 && hit * 4 >= tried * 3 && most > 40);
}
static void saved() {
  SaveData d;
  SaveIn old{"ammo", " 0 1 34 90 5 4"}, guns{"guns", " 0 2 5"};
  d.each(old);
  d.each(guns);
  d.mend();
  assert(!d.ammo[WP_RIFLE] && !(d.guns >> WP_RIFLE & 1) && (d.guns >> WP_CHARGE & 1) && "an old file has no rifle");
  hero.weapon = WP_RIFLE;
  hero.has[WP_RIFLE] = true;
  hero.ammo[WP_RIFLE] = 7;
  const SaveData now = saves.take();
  assert(now.weapon == WP_RIFLE && now.guns >> WP_RIFLE & 1 && now.ammo[WP_RIFLE] == 7);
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
  const std::pair<const char *, void (*)()> parts[] = {{"zoom", zoom}, {"shot", shot}, {"door", door}, {"through", through}, {"distance", distance}, {"saved", saved}};
  for (auto &p : parts)
    if (only.empty() || only == p.first) {
      printf("== %s\n", p.first);
      fflush(stdout);
      p.second();
      printf("PASS %s\n", p.first);
    }
  W.shut();
  egl.shutdown();
  return 0;
}
