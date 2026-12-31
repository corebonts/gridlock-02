// ./tools/run_game_test.sh tools/test_cold_front.cpp --dev
// Pass -- /existing/directory to capture gameplay and menu shots for tools/shot.py sheet.
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>
#include <set>

static auto &M = missions;
static std::string shots;

static void graph() {
  static_assert(DEF_N == 19 && Missions::TAXI > DEF_N);
  const unsigned req[] = {0, 1, 2, 2, 8, 4, 4, 64, 144, 16, 32, 1792, 1, 4096, 8192, 1, 32768, 65536, 147456};
  std::set<unsigned> states{0};
  int peak = 0;
  for (unsigned mask : states) {
    M.done = mask;
    std::set<std::string> seen;
    for (int i = 0; i < DEF_N; ++i) {
      bool ready = !(mask & (1u << i)) && (mask & req[i]) == req[i];
      assert(M.available(i) == ready);
      if (ready) {
        assert(seen.insert(contact(i).initials).second);
        states.insert(mask | (1u << i));
      }
    }
    peak = std::max(peak, (int)seen.size());
    assert(!seen.empty() || mask == (1u << DEF_N) - 1);
  }
  assert(states.size() == 817 && peak == 5);
  float suspicion = 0, exposure = 0;
  assert(ColdFront::tail(suspicion, 40, 10) && suspicion == 0);
  assert(!ColdFront::tail(suspicion, 5, 5));
  suspicion = 0;
  assert(!ColdFront::tail(suspicion, 120, 9));
  assert(!ColdFront::steady(exposure, true, 5, 4, "FRAMING"));
  assert(!ColdFront::steady(exposure, false, 5, 1, "FRAMING") && exposure == 0);
  Vehicle truck;
  float condition = 1, last = 1;
  truck.health = .8f;
  assert(ColdFront::cargo(condition, last, truck, 0, DT) && condition < .7f);
  assert(!ColdFront::cargo(condition, last, truck, 1.f / 420, 420));
  puts("PASS 817 campaign states, unique contacts, peak five");
}

static void tick(float dt = DT) {
  gDash.blips.clear();
  M.step(dt);
}
static void markers(std::set<std::string> expected) {
  for (auto &b : gDash.blips)
    if (b.icon == BI_MISSION) {
      assert(b.name && strchr(b.name, '$') && b.initials && expected.erase(b.initials));
    }
  assert(expected.empty());
}
static void capture(const char *name) {
  if (shots.empty()) return;
  for (auto size : {std::pair<int, int>{1280, 720}, {800, 360}}) {
    int w = size.first, h = size.second;
    game.frame(1.f / 60, 0, w, h, 1);
    assert(linux_host::writePpmScreenshot(shots + "/" + name + std::to_string(w) + ".ppm", w, h));
  }
}
static void place(vec3 p) {
  W.stream(p, {}, true);
  hero.p = onLand(p);
  hero.v = {};
  if (M.mine()) {
    M.mine()->p = hero.p;
    M.mine()->v = {};
  }
}
static void board(int slot) {
  if (M.mine()) M.mine()->driver = DR_NONE;
  assert(M.veh(slot));
  player.enter(M.car[slot].i);
  tick();
}
static void start(int id) {
  assert(M.available(id));
  printf("Testing %s\n", DEF[id].name);
  if (M.mine()) M.mine()->driver = DR_NONE;
  gDash.big.clear();
  W.stream(DEF[id].at, {}, true);
  player.toFoot(onLand(DEF[id].at + vec3{0, 0, 1.5f}), -PI / 2);
  M.restT = 0;
  tick();
  assert(M.cur == id);
  tick();
  assert(M.talking());
  tick();
  if (id == 12 || id == 15 || id == 18) {
    hud.sceneA = 1;
    gDash.lineT = 1;
    capture(contact(id).initials);
  }
  while (M.talking()) M.sceneStep(10);
  tick();
  markers({});
  if (id != 12) {
    if (id == 15 || id == 18) {
      hud.sceneA = 0;
      capture(id == 15 ? "truck" : "van");
    }
    board(0);
    assert(M.st == 2);
  }
}
static void done(int id) {
  assert(M.cur == -1 && (M.done >> id & 1));
  for (auto &c : cars.v)
    if (c.on && c.id != hero.veh && !c.mission) cars.remove(c.id);
}
static void globeJobs() {
  using namespace ColdFront;
  assert(!gMap.route(marketCar, gate).empty() && !gMap.route(gate, apron).empty());
  assert(!gMap.route(apron, marketCar).empty() && !gMap.route(pressCar, views[0]).empty());
  assert(!gMap.route(studioVan, gate).empty());
  start(12);
  player.toBoard();
  for (vec3 p : envelopes) {
    place(p);
    tick();
  }
  done(12);
  start(13);
  tick();
  assert(M.veh(1) && gDash.meterName == "SUSPICION");
  for (vec3 p : {vec3{-264, 1, 380}, gate}) {
    place(p + vec3{35, 0, 0});
    M.veh(1)->p = p;
    tick();
  }
  done(13);
  start(14);
  for (vec3 p : views) {
    place(p);
    tick(3);
    assert(gDash.meterName == "FRAMING");
    tick(3);
  }
  tick();
  place(pressCar);
  tick(6);
  done(14);
}
static void marketJobs() {
  using namespace ColdFront;
  start(15);
  place(gate);
  tick();
  for (int x = -264; x <= -88; ++x) {
    vec3 n, q = onLand({(float)x, 1, 1028});
    assert(!W.collide(q, 1.28f, .32f, 4, n));
  }
  if (!shots.empty()) {
    M.mine()->q = qaxis({0, 1, 0}, 0);
    mcam.yaw = cam.yaw = 0;
    capture("bay");
  }
  for (float x : {-220.f, -175.f}) {
    place({x, 1, 1028});
    tick();
    assert(!M.num[2]);
    M.mine()->v = -M.mine()->fwd();
    tick();
    assert(M.num[2]);
    M.mine()->v = {};
    tick();
  }
  assert(M.st == 5);
  M.mine()->wrecked = true;
  tick();
  assert(M.failed == 15 && M.save.st == 5);
  gKeys.retry = true;
  tick();
  tick(.5f);
  assert(M.cur == 15 && M.st == 5 && M.aboard(0) && !M.dead(0));
  tick(.7f);
  place(marketCar);
  tick();
  done(15);
  start(16);
  place(gate);
  tick();
  place({-800, TUN_Y + 1, TUN_Z - TUN_BORE_OFF});
  assert(inUnderRiverTunnel(hero.p) && fabsf(hero.p.y - TUN_Y) < .1f);
  tick();
  place(apron);
  for (int x = (int)apron.x; x <= freezer.x; ++x) {
    vec3 n, q = onLand({(float)x, 41, freezer.z});
    assert(!W.collide(q, 1.28f, .32f, 4, n));
  }
  place(freezer + vec3{-12, 0, 0});
  tick();
  board(1);
  place(marketCar);
  tick();
  done(16);
  start(17);
  place({-440, 1, 770});
  tick();
  assert(M.veh(2));
  M.veh(2)->health = .4f;
  tick();
  board(1);
  tick();
  place(crane);
  tick();
  place(marketCar);
  tick(6);
  done(17);
}
static void crossover() {
  using namespace ColdFront;
  start(18);
  place({-264, 1, 152});
  tick();
  place({-110, 1, 1028});
  tick();
  assert(M.st == 4 && M.veh(1));
  place(crane + vec3{9, 0, 0});
  M.mine()->q = qaxis({0, 1, 0}, -PI);
  for (int i = 0; i < 30 * 120 && M.st == 4 && M.cur == 18; i++) {
    gTime += DT;
    cars.step(DT);
    tick();
  }
  assert(M.cur == 18 && M.st == 5);
  tick(26);
  tick();
  place(studioVan);
  tick(6);
  tick(.5f);
  assert(M.talking() && M.st == 7);
  while (M.talking()) M.sceneStep(10);
  done(18);
}
int main(int argc, char **argv) {
  setbuf(stdout, nullptr);
  graph();
  if (argc > 1) shots = argv[1];
  gStory = false;
  gLinuxNoAudio = true;
  linux_host::initLinuxFonts("");
  linux_host::HeadlessEgl egl;
  assert(egl.init(1280, 720));
  gGlesCaps.init();
  game.init();
  game.warm(0, 1280, 720, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;
  M.done = M.told = 0;
  M.begin(0, false);
  M.pass();
  tick();
  markers({"MU", "R", "G"});
  M.done = 7;
  tick();
  markers({"MO", "V", "L", "R", "G"});
  capture("radar");
  game.mode = Game::PAUSE;
  front.openMap(true);
  chart.open(GLOBE);
  chart.openT = 1;
  front.pageT = 1;
  capture("map");
  for (auto &b : gDash.blips)
    if (b.initials) {
      chart.open(b.p);
      gDash.pinOn = false;
      assert(chart.steer(DT, {}, 0, 0, {}, false, false, false, true) == 1);
      assert(gDash.pinOn && len(flat(gDash.pin - b.p)) < .1f);
    }
  gDash.pinOn = false;
  front.go(Front::STATS);
  front.pageT = 1;
  front.statTab = 1;
  capture("progress");
  game.mode = Game::PLAY;
  for (int i = 0; i < 3; i++) {
    M.begin(12, false);
    hero.dead = i == 0;
    hero.busted = i == 1;
    if (i == 2) {
      M.st = 1;
      front.openPause();
      front.sel = 5;
      assert(front.items()[front.sel].second == 8);
      Input in;
      in.hit[K_OK] = true;
      assert(front.steer(in, DT) == Front::NOTHING);
      assert(front.steer(in, DT) == Front::RESUME);
    }
    tick();
    hero.dead = hero.busted = false;
    assert(M.cur < 0 && M.available(12));
  }
  SaveData old;
  assert(Saves::parse(fmt("GRIDLOCK 02 SAVE 1\njobs 0 1 2 3 4 5 6 7 8 9 10 11\ncash 32000\nrides %d 0x0c0d10\nend\n", VK_LIMO), old));
  saves.apply(old);
  tick();
  markers({"R", "G"});
  assert(M.owns.size() == 1 && M.owns[0].first == VK_LIMO && M.roll < 0);
  long cash = hero.cash;
  globeJobs();
  marketJobs();
  crossover();
  assert(hero.cash == cash + 23600 && M.owns.size() == 2 && M.garage == VK_WAGON && M.roll < 0);
  SaveData reload;
  assert(Saves::parse(Saves::text(saves.take()), reload));
  saves.apply(reload);
  assert(M.done == (1u << 19) - 1 && M.garage == VK_WAGON && M.garageCol == 0x164431);
  M.begin(18, false);
  M.pass();
  assert(M.owns.size() == 2);
  saves.apply(SaveData{});
  shots.clear();
  auto original = [](int m) {
    assert(M.available(m));
    M.begin(m, false);
    M.pass();
  };
  original(0);
  marketJobs();
  original(1);
  globeJobs();
  original(2);
  crossover();
  assert(M.roll < 0 && M.garage == VK_WAGON);
  for (int m = 3; m <= 11; ++m) original(m);
  assert(M.roll == 0 && M.garage == VK_LIMO && M.owns.size() == 2);
  W.shut();
  egl.shutdown();
  puts("PASS scripted objectives, failures, checkpoint, mixed order, rewards and save reload");
  return 0;
}
