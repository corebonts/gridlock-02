// Auto-aim only locks onto targets the player can actually see: not through
// tunnel ceilings or street ground from underground, not through walls or
// thin stair flights / roofs on another level, not off-screen, and an active
// lock drops once the target goes out of sight.
//   ./tools/run_game_test.sh tools/test_auto_aim.cpp --dev
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static int bad = 0;
static void check(bool ok, const char *what) {
  printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
  bad += !ok;
}

static void clearActors() {
  for (int i = 0; i < NPC_ALL; i++) {
    life.npc[i].on = false;
    life.npc[i].rag = -1;
  }
  for (auto &c : cars.v) c.on = false;
  police.clear();
}

static int putNpc(vec3 p) {
  int i = 0;
  auto &n = life.npc[i];
  n = {};
  n.on = true;
  n.p = p;
  n.rag = -1;
  return i;
}

static int putCar(vec3 p) {
  int id = 0;
  Vehicle &c = cars.v[id];
  c = Vehicle();
  c.id = id;
  c.kind = VK_CAB;
  c.on = true;
  c.p = p;
  c.v = {0, 0, 0};
  c.w = {0, 0, 0};
  return id;
}

static void setupView(vec3 p, float yaw, vec3 camOffset, vec3 lookDir) {
  W.stream(p, {}, true);
  hero.hp = 1;
  hero.weapon = WP_PISTOL;
  hero.has[WP_PISTOL] = true;
  hero.ammo[WP_PISTOL] = 30;
  player.toFoot(p, yaw);
  player.camEye = p + camOffset;
  hero.look = norm(lookDir);
  mcam.fov = 1.05f;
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

  // 1. Visible NPC and car on a clear street are picked normally.
  {
    clearActors();
    const vec3 p{avX(A6), 0, stZ(46)};
    setupView(p, 0.f, {-3.f, 1.8f, 0.f}, {1.f, 0.f, 0.f});
    const int n0 = putNpc(p + vec3{14.f, 0.f, 0.f});
    int npc = -1, car = -1;
    const vec3 eye = hero.p + vec3{0, 1.45f, 0};
    check(player.pick(eye, {1, 0, 0}, 42, .55f, npc, car) && npc == n0, "picks visible NPC on clear street");

    clearActors();
    const int c0 = putCar(p + vec3{16.f, .5f, 0.f});
    check(player.pick(eye, {1, 0, 0}, 42, .55f, npc, car) && car == c0, "picks visible car on clear street");
  }

  // 2. Underground in the Palisade Tunnel / open cut: must not lock onto street NPC or car above.
  {
    clearActors();
    const float tx = -395.f, tz = TUN_Z - TUN_BORE_OFF;
    const vec3 p{tx, tunnelY(tx), tz};
    setupView(p, 0.f, {-3.f, 1.8f, 0.f}, {1.f, 0.f, 0.f});
    const vec3 streetNpc{tx + 12.f, CURB, tz - 18.f};  // 34th St sidewalk above tunnel
    putNpc(streetNpc);
    putCar({tx + 16.f, .5f, tz});  // car on the street directly over the tunnel
    const vec3 eye = hero.p + vec3{0, 1.45f, 0};
    check(!W.clear(eye, streetNpc + vec3{0, 1.15f, 0}), "W.clear blocks sight from tunnel through ground to street above");
    int npc = -1, car = -1;
    check(!player.pick(eye, {1, 0, 0}, 42, .2f, npc, car), "does not auto-aim from tunnel onto street NPC/car above");
  }

  // 3. Different level under a roof slab (West Side Bus Depot bay vs rooftop court above).
  {
    clearActors();
    const Block *depot = nullptr;
    for (const auto &b : gMap.block)
      if (b.special == BK_EXT_WEST_DEPOT) depot = &b;
    assert(depot != nullptr);
    const vec3 p{(depot->x0 + depot->x1) * .5f, CURB + .02f, (depot->z0 + depot->z1) * .5f};
    setupView(p, 0.f, {-2.5f, 1.8f, 0.f}, {1.f, 0.f, 0.f});
    putNpc(p + vec3{10.f, 7.1f, 0.f});   // on the rooftop court above the 6m ceiling slab
    putCar(p + vec3{12.f, 7.6f, 0.f});
    const vec3 eye = hero.p + vec3{0, 1.45f, 0};
    int npc = -1, car = -1;
    check(!player.pick(eye, {1, 0, 0}, 42, .2f, npc, car), "does not auto-aim through roof slab onto upper level");
  }

  // 4. Different level separated by a thin stair landing/tread (thin=true horizontal slab).
  {
    clearActors();
    const vec3 p{avX(A6), 0, stZ(46)};
    setupView(p, 0.f, {-3.f, 1.8f, 0.f}, {1.f, .25f, 0.f});
    // Add a thin metal landing between player and upper-level NPC (same dimensions as building site landings).
    Solid slab;
    slab.t = SOL_BOX;
    slab.cx = p.x + 6.f;
    slab.cz = p.z;
    slab.hx = 2.0f;
    slab.hz = 2.0f;
    slab.cs = 1.f;
    slab.sn = 0.f;
    slab.y0 = 2.7f;
    slab.ya = slab.yb = 3.0f;
    slab.surf = SF_METAL;
    slab.thin = true;
    const int sid = W.addDynSolid(slab);
    putNpc(p + vec3{12.f, 3.2f, 0.f});
    const vec3 eye = hero.p + vec3{0, 1.45f, 0};
    int npc = -1, car = -1;
    check(!player.pick(eye, norm(vec3{1.f, .25f, 0.f}), 42, .2f, npc, car), "does not auto-aim through thin stair landing");
    slab.y0 = 1e6f;
    slab.ya = slab.yb = -1e6f;
    W.updateDynSolid(sid, slab);
  }

  // 5. Off-screen target on a higher level: rejected when looking straight ahead, picked when looking up.
  {
    clearActors();
    const vec3 p{avX(A6), 0, stZ(46)};
    setupView(p, 0.f, {-3.f, 1.8f, 0.f}, {1.f, 0.f, 0.f});
    const int n0 = putNpc(p + vec3{8.f, 10.f, 0.f});
    const vec3 eye = hero.p + vec3{0, 1.45f, 0};
    int npc = -1, car = -1;
    check(!player.pick(eye, {1, 0, 0}, 42, .2f, npc, car), "does not auto-aim at off-screen high-level NPC");
    hero.look = norm((p + vec3{8.f, 11.15f, 0.f}) - player.camEye);
    check(player.pick(eye, hero.look, 42, .55f, npc, car) && npc == n0, "picks high-level NPC once camera looks up at them");
  }

  // 6. Existing lock drops immediately when target moves behind a wall.
  {
    clearActors();
    const vec3 p{avX(A6), 0, stZ(46)};
    setupView(p, 0.f, {-3.f, 1.8f, 0.f}, {1.f, 0.f, 0.f});
    const int n0 = putNpc(p + vec3{14.f, 0.f, 0.f});
    Input in;
    in.hit[K_Q] = true;
    in.down[K_Q] = true;
    player.arms(in, 1 / 60.f);
    check(player.lockNpc == n0, "acquires lock on visible NPC with K_Q");

    // Put a solid wall between player and NPC, hold K_Q for next tick.
    Solid wall;
    wall.t = SOL_BOX;
    wall.cx = p.x + 7.f;
    wall.cz = p.z;
    wall.hx = .5f;
    wall.hz = 4.f;
    wall.cs = 1.f;
    wall.sn = 0.f;
    wall.y0 = 0.f;
    wall.ya = wall.yb = 4.f;
    wall.surf = SF_CONCRETE;
    wall.thin = false;
    const int wid = W.addDynSolid(wall);
    in.hit[K_Q] = false;
    player.arms(in, 1 / 60.f);
    check(player.lockNpc == -1, "drops lock once target is occluded by a wall");

    // Car behind the same wall is also never picked.
    clearActors();
    putCar(p + vec3{14.f, .5f, 0.f});
    int npc = -1, car = -1;
    check(!player.pick(hero.p + vec3{0, 1.45f, 0}, {1, 0, 0}, 42, .2f, npc, car), "does not auto-aim at car behind wall");
    wall.y0 = 1e6f;
    wall.ya = wall.yb = -1e6f;
    W.updateDynSolid(wid, wall);
  }

  return bad != 0;
}
