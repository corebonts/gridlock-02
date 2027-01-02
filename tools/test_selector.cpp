// The mission selector: what it offers, that a pick from the menu or at the school lines the plane up and starts the
// course, that gold and best times are recorded, and that they live through a save.
// Run from the repository root with
//   ./tools/run_game_test.sh tools/test_selector.cpp --dev
// Pictures of the screen go to linux/build/selector/ as PPM.
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static int bad = 0;
#define CHECK(x) \
  do {           \
    if (!(x)) printf("FAIL line %d: %s\n", __LINE__, #x), bad++; \
  } while (0)

// One frame the way the window runs it, with the menus.
static void frame() {
  W.stream(hero.p, hero.v, true);
  game.advance(DT, true);
  memset(game.in.hit, 0, sizeof game.in.hit);
  front.click = front.moved = false;
}
static void run(int n) {
  while (n--) frame();
}
static void press(Key k) {
  game.in.hit[k] = true;
  frame();
}
static void shot(const char *name, int w = 1280, int h = 720) {
  if (game.mode == Game::PAUSE) run(60);  // the page fades in
  game.shown = game.cur;
  View v;
  v.eye = hero.p + vec3{-12, 6, -12};
  v.at = hero.p;
  game.frozenValid = false;
  game.draw(v, DT, 0, w, h, 1);
  glFinish();
  mkdir("linux/build/selector", 0755);
  const bool ok = linux_host::writePpmScreenshot(std::string("linux/build/selector/") + name + ".ppm", w, h);
  assert(ok && "run from the repository root");
  CHECK(!linux_host::drainGlErrors(name));
}
static int item(int id) {
  auto it = front.items();
  for (int i = 0; i < (int)it.size(); i++)
    if (it[i].second == id) return i;
  return -1;
}
// Opens the pause menu and the flight school list from it.
static void openFromPause() {
  press(K_PAUSE);
  CHECK(game.mode == Game::PAUSE && item(9) >= 0);
  while (front.sel != item(9)) press(K_DOWN);
  press(K_OK);
  CHECK(front.page == Front::SELECT);
}
// Picks course with id `courseId` in the open list and presses the button.
static int rowOf(int courseId) {
  for (int i = 0; i < (int)front.list.rows.size(); i++)
    if (front.list.rows[i].id == courseId) return i;
  return -1;
}
static void pick(int courseId) {
  const int r = rowOf(courseId);
  CHECK(r >= 0);
  while (front.list.sel != r) press(K_DOWN);
  press(K_OK);
}
static void onFoot(vec3 p) {
  W.stream(p, {}, true);
  player.toFoot(onLand(p), 0);
}
static void checkLinedUp(int course) {
  const FlightDef &d = FLIGHTS[course];
  const bool heli = d.plane == VK_HELI;
  const vec3 startP = heli ? helipadSpot(d.startField) : AIRFIELD[d.startField];
  const float wantYaw = heli ? atan2f(d.rings[0].z - startP.z, d.rings[0].x - startP.x) : (d.rings[0].z > startP.z ? PI / 2 : -PI / 2);
  CHECK(game.mode == Game::PLAY && missions.cur == Missions::FLIGHT_SCHOOL && missions.cnt == course);
  const Vehicle *c = missions.mine();
  CHECK(c && c->kind == d.plane);
  if (!c) return;
  CHECK(len(flat(c->p - startP)) < 4);
  CHECK(fabsf(wrapPi(c->yaw() - wantYaw)) < .05f);
  CHECK(!c->wrecked && (int)missions.num[2] == 0 && missions.num[1] < 2);
  int planes = 0;  // the one flown before was taken away, not left on the runway
  for (auto &q : cars.v) planes += q.on && q.s().cls == VC_AIRCRAFT && q.driver == DR_PLAYER;
  CHECK(planes == 1);
}
// Ends the running course as if the last ring had just been flown, `secs` after the start.
static void finish(float secs) {
  const FlightDef &d = FLIGHTS[missions.cnt];
  missions.num[1] = secs - DT;
  missions.num[2] = (float)d.rings.size();
  if (d.landField >= 0) {
    Vehicle &c = cars.v[hero.veh];
    c.p = flightStrip(d.landField).at + vec3{0, 1, 0};
    c.v = {0, 0, 0};
    c.airborne = false;
  }
  game.in.lt = 1;  // brakes: a landing counts once she has all but stopped
  for (int i = 0; i < 1200 && missions.cur == Missions::FLIGHT_SCHOOL; i++) frame();
  game.in.lt = 0;
  CHECK(missions.cur < 0);
}

int main() {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(1600, 720);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.warm(0, 320, 180, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;
  gEnv.rate = gEnv.rain = gEnv.wet = gEnv.fog = 0;
  missions.done = (1u << DEF_N) - 1;
  onFoot(HOMES[0].arrival());
  run(30);

  // nothing flown: the menu does not offer the school
  press(K_PAUSE);
  CHECK(game.mode == Game::PAUSE && item(9) < 0);
  press(K_PAUSE);
  CHECK(game.mode == Game::PLAY);

  // flown before: one golded (0), one only passed (1), one passed from the other field (2)
  flights.done = 0b111;
  flights.gold = 0b001;
  flights.best[0] = 61.34f;
  flights.best[1] = 91.02f;
  openFromPause();
  Selector &s = front.list;
  CHECK((int)s.rows.size() == FLIGHT_N && s.golds() == 1);
  const int r0 = rowOf(0), r1 = rowOf(1), r2 = rowOf(2), r3 = rowOf(3);
  CHECK(r0 >= 0 && r1 >= 0 && r2 >= 0 && r3 >= 0);
  CHECK(s.rows[r0].medal == Selector::GOLD && s.rows[r1].medal == Selector::DONE && s.rows[r3].medal == Selector::NOT_DONE);
  CHECK(s.rows[r1].best == "91.1 s" && s.rows[r2].best == "--" && s.rows[r3].best.empty());
  CHECK(s.rows[r0].locked.empty() && s.rows[r2].locked.empty() && !s.rows[r3].locked.empty());
  CHECK(s.sel == r1);  // the first that still wants a gold
  shot("menu");
  shot("menu_narrow", 960, 720);
  pick(3);  // not flown: stays on the list
  CHECK(game.mode == Game::PAUSE && front.page == Front::SELECT && missions.cur < 0);
  shot("locked");
  for (int i = 0; i < FLIGHT_N - r3; i++) press(K_DOWN);  // wraps from the last course round to the first
  CHECK(s.sel == 0);
  press(K_PAUSE);
  CHECK(front.page == Front::HOME && front.sel == item(9));
  press(K_PAUSE);
  CHECK(game.mode == Game::PLAY);

  // replay from across the city, in the plane the course comes with
  openFromPause();
  pick(1);
  run(100);
  checkLinedUp(1);
  CHECK(flights.lastFlight == 1);

  // restart while flying it
  run(60);
  openFromPause();
  CHECK(front.list.rows[front.list.sel].id == 1);
  press(K_OK);
  run(100);
  checkLinedUp(1);

  // too slow for gold, then golded on a second go; the best time only ever gets better
  finish(FLIGHTS[1].goldTime + 5);
  CHECK(missions.cur < 0 && !(flights.gold >> 1 & 1) && fabsf(flights.best[1] - (FLIGHTS[1].goldTime + 5)) < .1f);
  openFromPause();
  CHECK(front.list.rows[front.list.sel].id == 1);  // straight back to the one just flown
  press(K_OK);
  run(100);
  checkLinedUp(1);
  finish(FLIGHTS[1].goldTime - 2);
  CHECK((flights.gold >> 1 & 1) && fabsf(flights.best[1] - (FLIGHTS[1].goldTime - 2)) < .1f);
  openFromPause();
  CHECK(front.list.rows[front.list.sel].id == 2 && front.list.rows[rowOf(1)].medal == Selector::GOLD);
  press(K_OK);
  run(100);
  finish(FLIGHTS[2].time - 1);
  CHECK(flights.best[1] < FLIGHTS[1].goldTime);

  // barred by the police and by a story job
  hero.heat = 3;
  openFromPause();
  CHECK(!front.list.rows[0].locked.empty());
  pick(0);
  CHECK(front.page == Front::SELECT && missions.cur < 0);
  press(K_PAUSE);
  press(K_PAUSE);
  hero.heat = 0;
  police.clear();

  // at the school, on foot or in a car: E opens the same list, every course of that field is open, and Back returns to the street
  flights.done = flights.gold = 0;
  flights.lastFlight = -1;
  std::fill(flights.best, flights.best + 32, 0.f);
  for (int field = 0; field < 2; field++) {
    if (hero.veh >= 0) cars.remove(hero.veh);
    const vec3 at = flightSchoolSpot(field);
    onFoot(at);
    if (field == 1) player.enter(cars.spawn(VK_CAB, onLand(at), 0, VM_SIM));
    missions.restT = 0;
    run(30);
    press(K_ACT);
    run(2);
    CHECK(game.mode == Game::PAUSE && front.page == Front::SELECT && front.direct);
    CHECK(front.list.sel == 0 && FLIGHTS[front.list.rows[0].id].startField == field);
    for (int i = 0; i < FLIGHT_N; i++) CHECK(front.list.rows[i].locked.empty() == (FLIGHTS[front.list.rows[i].id].startField == field));
    if (field == 0) shot("school", 1600, 720);
    press(K_PAUSE);
    CHECK(game.mode == Game::PLAY && missions.cur < 0);
    run(5);
  }
  // Stepping out of a car at the beacon on a gamepad must swap the cached prompt from X to RB
  {
    const bool prevPad = gGamepadActive;
    gGamepadActive = true;
    auto drawHud = [&] {
      game.shown = game.cur;
      View v;
      v.eye = hero.p + vec3{-12, 6, -12};
      v.at = hero.p;
      game.draw(v, DT, 0, 1280, 720, 1);
    };
    run(2);
    drawHud();
    CHECK(!hud.tipSet.empty() && !hud.tipSet[0].empty() && hud.tipSet[0][0].s == "X");
    const vec3 at = flightSchoolSpot(1);
    if (hero.veh >= 0) cars.remove(hero.veh);
    onFoot(at);
    run(2);
    drawHud();
    CHECK(!hud.tipSet.empty() && !hud.tipSet[0].empty() && hud.tipSet[0][0].s == "RB");
    gGamepadActive = prevPad;
  }
  press(K_ACT);
  run(2);
  pick(11);  // helicopter course at Palisade: spawns on the helipad, rotor ready
  run(100);
  checkLinedUp(11);
  CHECK(gDash.nextGoalOn && gDash.nextGoalN == 3 && beacons.rings.size() == 4);
  {
    // Capture live gameplay view showing the 4 rings ahead and 4 radar waypoint blips.
    const FlightDef &d = FLIGHTS[11];
    game.shown = game.cur;
    const vec3 p = cars.v[hero.veh].p;
    const vec3 fwd = norm(flat(d.rings[0] - p));
    View v;
    v.eye = p - fwd * 18.f + vec3{0, 6.f, 0};
    v.at = d.rings[0];
    game.frozenValid = false;
    game.draw(v, DT, 0, 1280, 720, 1);
    glFinish();
    mkdir("linux/build/selector", 0755);
    CHECK(linux_host::writePpmScreenshot("linux/build/selector/rings_4.ppm", 1280, 720));
    CHECK(!linux_host::drainGlErrors("rings_4"));
  }

  // Return to the Palisade school beacon and start a jet course (6) from there
  missions.quit("");
  if (hero.veh >= 0) cars.remove(hero.veh);
  onFoot(flightSchoolSpot(1));
  missions.restT = 0;
  run(30);
  press(K_ACT);
  run(2);
  pick(6);
  run(100);
  checkLinedUp(6);

  // only the school's plane counts: getting into another does not carry the course on
  const int lent = hero.veh;
  const vec3 there = cars.v[lent].p;
  onFoot(there + vec3{9, 0, 0});
  const int other = cars.spawn(VK_HUDSON, onLand(there + vec3{9, 0, 0}), 0, VM_SIM);
  player.enter(other);
  run(30);
  CHECK(missions.cur == Missions::FLIGHT_SCHOOL && gDash.task == "Get back into the Talon J-14!");
  for (int i = 0; i < 2400 && missions.cur >= 0; i++) frame();
  CHECK(missions.cur < 0 && missions.canRetry() && missions.againCourse == 6);

  // by touch or mouse, on a list longer than the screen, as more missions will make it
  run(100);
  Selector many;
  many.title = "LONG LIST";
  int started = -1;
  many.start = [&](int id) { started = id; };
  for (int i = 0; i < 13; i++) {
    Selector::Row r;
    r.id = 100 + i;
    r.name = fmt("ERRAND %d", i + 1);
    r.target = "60 s";
    if (i == 4) r.locked = "Not yet.";
    many.rows.push_back(r);
  }
  many.seek();
  front.openSelector(many, true);
  game.mode = Game::PAUSE;
  run(60);
  auto tap = [&](int id) {
    shot("long");  // drawing is what says where things can be hit
    for (auto &q : front.spots)
      if (q.id == id) {
        front.mouse = {q.x + q.w * .5f, q.y + q.h * .5f};
        front.click = true;
        frame();
        return;
      }
    CHECK(!"no such spot");
  };
  tap(Front::LIST_ROW + 4);
  CHECK(front.list.sel == 4 && started < 0);
  tap(Front::LIST_ROW + 4);  // locked: a second tap does nothing
  CHECK(game.mode == Game::PAUSE && started < 0);
  for (int i = 0; i < 8; i++) press(K_DOWN);
  shot("scrolled");
  CHECK(front.list.sel == 12 && front.listTop == 13 - Front::LIST_ROWS);
  press(K_DOWN);
  shot("long");
  CHECK(front.list.sel == 0 && front.listTop == 0);
  tap(Front::LIST_ROW + 2);
  CHECK(front.list.sel == 2 && started < 0);
  tap(Front::LIST_ROW + 2);
  CHECK(game.mode == Game::PLAY && started == 102);

  // a failed course is offered again: T lines up the same course again
  hero.heat = 0;
  police.clear();
  flights.lastFlight = -1;
  missions.flyCourse(5);
  run(100);
  checkLinedUp(5);
  CHECK(!missions.canRetry());
  missions.num[0] = DT / 2;  // out of time
  run(3);
  CHECK(missions.cur < 0 && missions.canRetry() && missions.againCourse == 5);
  press(K_T);
  run(100);
  checkLinedUp(5);
  CHECK(!missions.canRetry());

  // also after a crash that puts him in hospital, once he is out again
  run(60);
  hero.hurt(10);
  for (int i = 0; i < 2400 && (missions.cur >= 0 || hero.dead); i++) frame();
  run(200);
  CHECK(missions.cur < 0 && !hero.dead && missions.canRetry());
  press(K_T);
  run(100);
  checkLinedUp(5);

  // another side job drops the offer
  missions.num[0] = DT / 2;
  run(3);
  missions.sideBegin(Missions::AIR_COURIER, 0);
  CHECK(!missions.canRetry());
  missions.quit("");

  // records live through a save, and a save from before them loads with none
  flights.done = 0b11;
  flights.gold = 0b10;
  flights.best[0] = 77.25f;
  flights.best[1] = 70.5f;
  const std::string text = Saves::text(saves.take());
  SaveData d;
  CHECK(Saves::parse(text, d) && d.flights.gold == 2 && d.flights.best[0] == 77.25f && d.flights.best[1] == 70.5f);
  flights.gold = 0;
  flights.best[0] = flights.best[1] = 0;
  saves.apply(d);
  CHECK(flights.gold == 2 && flights.best[0] == 77.25f && flights.lastFlight == -1);
  SaveData old;
  CHECK(Saves::parse("GRIDLOCK 02 SAVE 1\njobs 0\ncash 40\nflights 0 1\nend\n", old) && old.flights.done == 3 && !old.flights.gold && old.flights.best[0] == 0);
  old.mend();
  saves.apply(old);
  CHECK(flights.done == 3 && !flights.gold && flights.best[1] == 0);

  W.shut();
  egl.shutdown();
  printf(bad ? "SELECTOR FAILED: %d\n" : "SELECTOR PASSED\n", bad);
  return bad != 0;
}
