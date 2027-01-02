// The Palisade Heights Golf Club: its land, water and lines of play, the electric carts and where they are parked.
//   ./tools/run_game_test.sh tools/test_golf.cpp --dev [-- DIR|- [part]]
// With DIR, pictures go there as PPM.
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static int bad = 0;
#define CHECK(x, ...)                                                  \
  do {                                                                 \
    if (!(x)) printf("FAIL line %d: %s  ", __LINE__, #x), printf(" " __VA_ARGS__), puts(""), bad++; \
  } while (0)
static std::string dir;
static constexpr int W_ = 1280, H_ = 720;
static const Golf::Land &G() { return Golf::land(); }

static void run(float seconds) {
  for (int i = 0; i < int(seconds / DT + .5f); i++) {
    game.tick(true);
    memset(game.in.hit, 0, sizeof game.in.hit);
    memset(game.in.rel, 0, sizeof game.in.rel);
  }
}
static void look(const char *name, vec3 eye, vec3 at, float fov = .8f) {
  if (dir.empty()) return;
  View v;
  v.eye = eye, v.at = at, v.fov = fov;
  game.shown = game.cur;
  game.shown.hour = gEnv.hour;
  for (int i = 0; i < 3; i++) {
    R.lite = false, R.scale = 1, R.gpuMs = 0;
    game.renderWorld(v, 0, W_, H_, 1);
  }
  glFinish();
  const bool ok = linux_host::writePpmScreenshot(dir + "/" + name + ".ppm", W_, H_);
  assert(ok && "run from the repository root");
  bad += linux_host::drainGlErrors(name);
}
static void onFoot(vec3 p) {
  W.stream(p, {}, true);
  player.toFoot(onLand(p), 0);
  hero.hp = 1;
}

// The land is continuous, joins the plain around it without a step, and holds its water.
static void ground() {
  // the wider map must not push the far side out of a grid: stairs down to the metro near the East River
  for (float x : {1724.5f, 1799.5f})
    for (float z : {370.f, 390.f}) CHECK(openCut(x, z), "no metro stairs at %.0f %.0f", x, z);
  float step = 0;
  for (float x = Golf::X0 - 20; x < Golf::X1 + 20; x += 1.3f)
    for (float z = Golf::Z0 - 20; z < Golf::Z1 + 20; z += 1.3f) step = std::max(step, fabsf(terrainY(x + .1f, z) - terrainY(x, z)));
  CHECK(step < .16f, "a step of %.2f m in the land", step);
  CHECK(waterY({Golf::LAKE.x, 0, Golf::LAKE.y}) > terrainY(Golf::LAKE.x, Golf::LAKE.y) + 1, "the lake is dry");
  CHECK(waterY({Golf::POND5.x, 0, Golf::POND5.y}) > terrainY(Golf::POND5.x, Golf::POND5.y) + .5f, "the pond is dry");
  for (int k = 0; k < Golf::HOLES; k++) {
    const vec2 t = G().teeAt(k), c = G().cup(k);
    CHECK(G().lie(t.x, t.y) == Golf::L_TEE, "hole %d has no tee", k + 1);
    CHECK(G().lie(c.x, c.y) == Golf::L_GREEN, "hole %d: the cup is not on the green", k + 1);
    float s;
    CHECK(G().along(G().mid[k], c, &s) < 12, "hole %d ends away from its green", k + 1);
  }
}
// Nothing solid stands in the line of play or in the way of a cart, and what one sees is what one stands on.
static void clear() {
  auto check = [](vec2 p, const char *what, int k) {
    const float y = terrainY(p.x, p.y);
    const Ground g = W.ground(p.x, p.y, y + 1.2f);
    CHECK(fabsf(g.y - y) < .35f, "%s %d: %.2f instead of %.2f at %.0f, %.0f", what, k + 1, g.y, y, p.x, p.y);
    const float t = W.ray({p.x, y + 30, p.y}, {0, -1, 0}, 60);
    CHECK(t > 29, "%s %d: something %.1f m above the ground at %.0f, %.0f", what, k + 1, 30 - t, p.x, p.y);
  };
  for (int k = 0; k < Golf::HOLES; k++)
    for (const vec2 &p : G().mid[k]) {
      W.stream({p.x, terrainY(p.x, p.y), p.y}, {}, true);
      check(p, "hole", k);
    }
  for (size_t k = 0; k < G().way.size(); k++)
    for (size_t i = 0; i < G().way[k].size(); i += 3) {
      const vec2 p = G().way[k][i];
      if (G().water(p.x, p.y) > terrainY(p.x, p.y) - .3f) continue;  // a bridge
      W.stream({p.x, terrainY(p.x, p.y), p.y}, {}, true);
      check(p, "path", (int)k);
    }
}
// The club's carts stand where they were put, upright.
static void parked() {
  auto count = [](vec3 p, float r) {
    int n = 0;
    for (auto &c : cars.v)
      if (c.on && c.kind == VK_GOLFCART && len(flat(c.p - p)) < r) n++;
    return n;
  };
  const vec3 barn{-2405, NJ_Y, -903};
  onFoot(barn);
  run(4);
  const int n = count(barn, 26);
  printf("  %d carts at the barn\n", n);
  CHECK(n >= 7);
  for (auto &c : cars.v)
    if (c.on && c.kind == VK_GOLFCART) CHECK(!c.wrecked && qrot(c.q, {0, 1, 0}).y > .9f && len(c.v) < .3f, "a cart at %.1f, %.1f", c.p.x, c.p.z);
  look("carts_barn", {-2402, 42.6f, -899}, {-2410, 40.6f, -917});
  look("carts_yard", {-2416, 41.8f, -893.5f}, {-2421, 40.7f, -899.5f});
  int tees = 0;
  for (int k : {0, 1, 2, 4, 6, 7, 8}) {
    const vec2 t = G().teeAt(k);
    onFoot({t.x, 0, t.y});
    run(1.5f);
    const int m = count({t.x, 0, t.y}, 34);
    tees += m > 0;
    if (!m) printf("  no cart at tee %d\n", k + 1);
    if (k == 0) look("tee1", {t.x + 12, terrainY(t.x, t.y) + 4, t.y + 7}, {t.x - 4, terrainY(t.x, t.y), t.y - 6});
  }
  CHECK(tees >= 5, "carts at %d tees", tees);
}
// It drives every path from one end to the other, keeps its wheels down and reaches its own modest speed.
static void drive() {
  int id = -1;
  float top = 0;
  gEnv.hour = 4;  // without the members' carts in front
  for (size_t k = 0; k < G().way.size(); k++) {
    const auto &p = G().way[k];
    if (p.size() < 4) continue;
    const vec2 d = p[2] - p[0];
    const vec3 at{p[0].x, 0, p[0].y};
    onFoot(at);
    for (auto &c : cars.v)
      if (c.on) cars.remove(c.id);
    id = cars.spawn(VK_GOLFCART, onLand(at), atan2f(d.y, d.x), VM_PARKED);
    assert(id >= 0);
    player.enter(id);
    Vehicle &c = cars.v[id];
    float length = 0, t = 0, slow = 0;
    for (size_t i = 0; i + 1 < p.size(); i++) length += sqrtf(Golf::Land::len2(p[i + 1] - p[i]));
    size_t next = 1;
    for (; t < length / 3 + 15 && next + 1 < p.size(); t += DT) {
      while (next + 1 < p.size() && Golf::Land::len2(vec2{c.p.x, c.p.z} - p[next]) < 20) next++;
      const float want = atan2f(p[next].y - c.p.z, p[next].x - c.p.x), off = wrapPi(want - c.yaw());
      game.in.lx = clampf(off * 2.2f, -1, 1);
      game.in.rt = fabsf(off) > .7f ? .35f : 1;
      if (int(t / DT) % 60 == 0) W.stream(c.p, c.v, true);
      game.tick(true);
      hero.hp = 1;
      slow = len(c.v) < .5f ? slow + DT : 0;
      if (slow > 6) break;
      top = std::max(top, len(flat(c.v)));
      if (qrot(c.q, {0, 1, 0}).y < .6f) break;
    }
    CHECK(next + 1 >= p.size(), "path %d: stuck at point %d of %d, %.0f, %.0f (%.1f m/s, slope %.2f)", (int)k, (int)next, (int)p.size(), c.p.x, c.p.z, len(c.v), c.fwd().y);
    for (auto &o : cars.v)
      if (o.on && o.id != id && next + 1 < p.size() && len(o.p - c.p) < 4) printf("  a %s in the way at %.1f, %.1f\n", o.s().name, o.p.x, o.p.z);
    printf("  path %d: %.0f m in %.0f s\n", (int)k, length, t);
    game.in = Input();
  }
  printf("  top speed %.1f km/h\n", top * 3.6f);
  CHECK(top > 5.5f && top < 8.6f);
  if (id >= 0 && !dir.empty()) {
    const Vehicle &c = cars.v[id];
    look("driving", c.p + yawDir(c.yaw() + .7f) * 4.6f + vec3{0, 1.1f, 0}, c.p + vec3{0, .1f, 0});
  }
}

// ---- the game ----
static void press(int k) { game.in.hit[k] = true; }
static void tick1() {
  game.tick(true);
  if (!dir.empty()) {  // the camera follows from frame to frame
    View v;
    game.shown = game.cur;
    golf.film(v);
  }
  memset(game.in.hit, 0, sizeof game.in.hit);
  memset(game.in.rel, 0, sizeof game.in.rel);
}
static void wait(float s) {
  for (; s > 0; s -= DT) tick1();
}
// What the player sees, with the HUD.
static void screen(const char *name) {
  if (dir.empty()) return;
  for (int i = 0; i < 3; i++) {
    R.lite = false, R.scale = 1, R.gpuMs = 0;
    game.frame(1e-4f, 0, W_, H_, 1);
  }
  glFinish();
  const bool ok = linux_host::writePpmScreenshot(dir + "/" + name + ".ppm", W_, H_);
  assert(ok);
  bad += linux_host::drainGlErrors(name);
}
static bool until(int phase, float most) {
  for (float t = 0; t < most; t += DT) {
    if (golf.phase == phase || !golf.playing()) return golf.phase == phase;
    tick1();
  }
  return false;
}
// One stroke with the three presses. off: how late the last one comes, s.
static void stroke(float power, float off, const char *shot = nullptr) {
  run(.3f);
  press(K_OLLIE);
  tick1();
  CHECK(golf.phase == GolfGame::UP);
  while (golf.phase == GolfGame::UP && golf.meter < std::min(power, 1.07f)) tick1();
  if (shot) screen((std::string(shot) + "_up").c_str());
  press(K_OLLIE);
  tick1();
  const float rate = clampf(golf.power, .4f, 1.08f) / .9f;
  while (golf.phase == GolfGame::DOWN) {
    if (golf.club != GOLF_PUTTER && golf.miss > 8 && golf.t > .1f && golf.meter / rate <= DT - off) press(K_OLLIE);
    tick1();
  }
  CHECK(golf.phase == GolfGame::FLY);
}
static const char *const SWINGS[] = {"wood", "iron", "putt"};
static void swing() {
  for (int k = 0; k < 3; k++) {
    golf.end();
    onFoot({G().teeAt(0).x, 0, G().teeAt(0).y});
    golf.begin(GolfGame::ONE, 0);
    if (k == 2) golf.ball = onLand({G().cup(0).x + 6, NJ_Y + 3, G().cup(0).y + 2});
    golf.address();
    golf.club = k == 0 ? 0 : k == 1 ? 3 : GOLF_PUTTER;
    run(.8f);
    const vec3 p = hero.p, side = yawDir(hero.yaw);
    auto snap_ = [&](const char *what) {
      const std::string n = std::string(SWINGS[k]) + "_" + what;
      look((n + "_front").c_str(), p + side * 3.6f + vec3{0, 1.2f, 0}, p + vec3{0, 1.05f, 0}, .75f);
      look((n + "_line").c_str(), p - yawDir(golf.aim) * 3.6f + side * .4f + vec3{0, 1.3f, 0}, p + side * .3f + vec3{0, 1.05f, 0}, .75f);
    };
    snap_("0address");
    press(K_OLLIE);
    tick1();
    while (golf.phase == GolfGame::UP && golf.meter < .5f) tick1();
    snap_("1half");
    while (golf.phase == GolfGame::UP && golf.meter < .98f) tick1();
    snap_("2top");
    press(K_OLLIE);
    tick1();
    while (golf.phase == GolfGame::DOWN && golf.swing < 1.6f) {
      if (golf.meter < .02f) press(K_OLLIE);
      tick1();
    }
    snap_("3down");
    while (golf.phase == GolfGame::DOWN) {
      if (golf.meter < .02f) press(K_OLLIE);
      tick1();
    }
    snap_("4hit");
    while (golf.phase == GolfGame::FLY && golf.swing < 2.5f) tick1();
    snap_("5through");
    while (golf.phase == GolfGame::FLY && golf.swing < 3) tick1();
    snap_("6end");
  }
  golf.end();
}
// Every club goes as far as it says on the flat.
static void clubs() {
  for (int c = 0; c < GOLF_PUTTER; c++)
    for (float k : {.25f, .5f, 1.f}) {
      GolfBall b;
      const float a = GOLF_CLUB[c].loft * PI / 180, m = GOLF_CLUB[c].reach * k, s = GolfGame::speedFor(c, m);
      b.flat = b.fly = true;
      b.v = {cosf(a) * s, sinf(a) * s, 0};
      b.lift = GOLF_CLUB[c].lift, b.stop = GOLF_CLUB[c].stop;
      float top = 0, carry = 0;
      while (b.step(DT) == GolfBall::MOVING) {
        top = std::max(top, b.p.y);
        if (!carry && b.heard) carry = b.p.x;
      }
      if (k == 1) printf("  %-14s %.1f m/s, carry %.0f m, %.0f m in all, %.0f m high, %.1f s\n", GOLF_CLUB[c].name, s, carry, b.p.x, top, b.t);
      CHECK(fabsf(b.p.x - m) < 1 + m * .03f, "%s at %.0f%%: %.0f instead of %.0f m", GOLF_CLUB[c].name, k * 100, b.p.x, m);
      CHECK(top < 45 && b.t < 20);
    }
}
// Somebody who is no good at it: round the course within double par on every hole. skill 0: every press perfect.
static int round_(float skill, bool pictures) {
  golf.end();
  onFoot(GolfGame::shopAt());
  run(.2f);
  hero.cash = 1000;
  hero.heat = 0;
  golf.member = 0;
  const int rounds = golf.rounds;
  press(K_ACT);
  run(.1f);
  CHECK(golf.kind == GolfGame::ROUND && hero.cash == 1000 - GolfGame::FEE, "cash %ld", hero.cash);
  Rng r(5);
  int card[Golf::HOLES] = {}, wet = 0, guard = 0, was = 0;
  while (golf.playing() && guard++ < 260) {
    const int h = golf.hole;
    if (golf.phase == GolfGame::WALK) {
      press(K_T);
      if (!until(GolfGame::AIM, 4)) {
        CHECK(false, "hole %d: he does not get to the ball", h + 1);
        break;
      }
    }
    const float d = golf.toPin();
    if (golf.club != GOLF_PUTTER && d > golf.reach(golf.club) * 1.05f) {  // along the fairway
      float s;
      const vec2 b{golf.ball.x, golf.ball.z};
      G().along(G().mid[h], b, &s);
      s += golf.reach(golf.club) * .97f;
      for (size_t i = 0; i + 1 < G().mid[h].size(); i++) {
        const vec2 a = G().mid[h][i], e = G().mid[h][i + 1] - a;
        const float l = sqrtf(Golf::Land::len2(e));
        if (s <= l || i + 2 == G().mid[h].size()) {
          const vec2 to = a + e * std::min(1.f, s / l);
          golf.aim = atan2f(to.y - b.y, to.x - b.x);
          break;
        }
        s -= l;
      }
    }
    const float off = skill * r.r(-.09f, .09f), p = clampf(golf.need() * (1 + skill * r.r(-.09f, .09f)), .03f, 1.03f);
    if (pictures && golf.strokes == 0) wait(1), screen(fmt("aim%d", h + 1).c_str());
    const bool putt = golf.club == GOLF_PUTTER;
    if (pictures && putt && !was) wait(1), screen("putt"), was = 1;
    const vec3 from = golf.ball;
    const int club = golf.club, n = golf.strokes;
    stroke(p, off, pictures && h == 0 && golf.strokes == 0 ? "meter" : nullptr);
    float t = 0;
    for (; golf.phase == GolfGame::FLY && t < 60; t += DT) {
      if (pictures && golf.strokes == 1 && (h == 0 || h == 4)) {
        if (fabsf(t - .5f) < DT / 2) screen(fmt("fly%d_a", h + 1).c_str());
        if (fabsf(t - 3) < DT / 2) screen(fmt("fly%d_b", h + 1).c_str());
        if (fabsf(t - 5.5f) < DT / 2) screen(fmt("fly%d_c", h + 1).c_str());
      }
      game.in.down[K_OLLIE] = !pictures && t > .7f;
      tick1();
    }
    game.in.down[K_OLLIE] = false;
    CHECK(golf.phase == GolfGame::TOLD, "the ball never stops");
    CHECK(finite(golf.ball.x + golf.ball.y + golf.ball.z));
    wet += golf.strokes > n + 1;
    if (getenv("GOLF_LOG"))
      printf("    hole %d: %-14s %.0f%% off %+.2f, %.0f m to the pin, went %.0f m, %.1f s, %s, %.1f left\n", h + 1, GOLF_CLUB[club].name, p * 100, off, d, len(flat(golf.ball - from)), t, golf.told.c_str(), golf.toPin());
    if (golf.holed) {
      card[h] = golf.card[h];
      CHECK(card[h] <= Golf::HOLE[h].par * 2, "hole %d took %d", h + 1, card[h]);
      if (pictures && (h == 0 || h == 8)) wait(1.5f), screen(fmt("card%d", h + 1).c_str());
    }
    for (float w = 0; golf.phase == GolfGame::TOLD && golf.playing() && w < 8; w += DT) {
      if (golf.t > 1.1f) press(K_OLLIE);
      tick1();
    }
  }
  int n = 0;
  printf("  skill %.1f:", skill);
  for (int c : card) n += c, printf(" %d", c);
  printf("  = %d (par %d), %d penalties\n", n, GolfGame::par(), wet);
  CHECK(golf.rounds == rounds + 1, "the round was not finished");
  return n;
}
static void bot() {
  const int a = round_(0, !dir.empty());
  CHECK(a <= GolfGame::par() + 9, "without a mistake: %d", a);
}
static void duffer() { round_(1, false); }
// The same stroke gives the same shot, and pressing late sends it to the right, early to the left.
static void same() {
  vec3 end_[4];
  for (int i = 0; i < 4; i++) {
    golf.end();
    onFoot({G().teeAt(2).x, 0, G().teeAt(2).y});
    golf.begin(GolfGame::ONE, 2);
    golf.address();
    golf.wind = {0, 0, 0};
    stroke(.8f, i < 2 ? 0 : i == 2 ? .08f : -.08f);
    until(GolfGame::TOLD, 40);
    end_[i] = golf.shot.p;
  }
  golf.end();
  CHECK(len(end_[0] - end_[1]) < .01f, "%.2f m apart", len(end_[0] - end_[1]));
  const vec2 t = G().teeAt(2);
  const float yaw = G().teeYaw(2);
  auto right = [&](vec3 p) { return -(p.x - t.x) * sinf(yaw) + (p.z - t.y) * cosf(yaw); };
  printf("  straight %.1f, late %.1f, early %.1f m to the right\n", right(end_[0]), right(end_[2]), right(end_[3]));
  CHECK(right(end_[2]) > right(end_[0]) + 6 && right(end_[3]) < right(end_[0]) - 6);
}

// A bucket on the range, paid for, and three cups on the practice green.
static void range() {
  golf.end();
  onFoot(GolfGame::matAt(4));
  hero.cash = 100;
  golf.range = 0;
  run(.2f);
  press(K_ACT);
  run(.1f);
  CHECK(golf.kind == GolfGame::RANGE && hero.cash == 100 - GolfGame::BUCKET, "kind %d, cash %ld", golf.kind, hero.cash);
  wait(1);
  screen("range");
  for (int i = 0; i < GolfGame::BUCKET && golf.playing(); i++) {
    CHECK(golf.balls == GolfGame::BUCKET - i);
    golf.club = 2 + i % 5;
    stroke(1, 0);
    CHECK(until(GolfGame::TOLD, 30), "ball %d never stops", i);
    if (i == 1) screen("range_told");
    run(.6f);
    press(K_OLLIE);
    tick1();
  }
  CHECK(!golf.playing() && player.act != Player::A_GOLF, "he goes on after the last ball");
  printf("  %d points on the range\n", golf.range);
  onFoot({Golf::PRACTICE.x, 0, Golf::PRACTICE.y});
  run(.2f);
  press(K_ACT);
  wait(1);
  CHECK(golf.kind == GolfGame::GREEN);
  screen("practice");
  int n = 0;
  for (; n < 24 && golf.kind == GolfGame::GREEN && golf.sunk < 3; n++) {
    stroke(clampf(golf.need(), .03f, 1.03f), 0);
    CHECK(until(GolfGame::TOLD, 30));
    run(.6f);
    press(K_OLLIE);
    tick1();
    if (golf.phase == GolfGame::WALK) press(K_T), until(GolfGame::AIM, 4);
  }
  printf("  three cups in %d putts\n", n);
  CHECK(golf.sunk == 3);
  golf.end();
}

// The others on the course: they arrive, play their holes to the end, and nobody swims.
static void people(const char *name, vec3 at, float seconds) {
  Life &L = life;
    gEnv.hour = 11;
    onFoot({at.x, terrainY(at.x, at.z), at.z});
    wait(1);
    int jobs[7] = {}, most = 0, wet = 0, broken = 0, pics = 0, strokes = L.golfStrokes, holes = L.golfHoles, carts_ = 0;
    bool seenJob[7] = {};
    for (int s = 0; s < (int)(seconds * 2); s++) {
      run(.5f);
      most = std::max(most, L.golfers());
      int c = 0;
      for (const Vehicle &v : cars.v) c += v.on && v.stand >= Life::GOLF_STAND && v.stand < Life::GOLF_STAND + 2;
      carts_ = std::max(carts_, c);
      for (int i = 0; i < NPC_N; i++) {
        const auto *g = L.golferOf(i);
        if (!g || !g->job) continue;
        const Life::Npc &n = L.npc[i];
        if (!seenJob[g->job]) seenJob[g->job] = true;
        jobs[g->job]++;
        broken += !std::isfinite(n.p.x + n.p.y + n.yaw + g->ball.x + g->ball.y + g->aim);
        if (Golf::land().water(n.p.x, n.p.z) > n.p.y + .1f) {
          if (!wet++) printf("  WET job %d at %.0f %.0f stage %d\n", g->job, n.p.x, n.p.z, g->stage);
        }
        if (!dir.empty() && g->job != Life::GJ_STARTER && pics < 14) {
          static int shotOf[7][6];
          int &k = shotOf[g->job][g->stage];
          if (k < 2 && (k == 0 || s > 60)) {
            k++, pics++;
            char nm[64];
            snprintf(nm, sizeof nm, "p_%s_%d_%d_%d", name, g->job, g->stage, k);
            const vec3 F = yawDir(n.yaw), R_ = vec3{-F.z, 0, F.x};
            look(nm, n.p + F * 3.6f + R_ * 2.6f + vec3{0, 1.9f, 0}, n.p + vec3{0, .85f, 0}, .7f);
          }
        }
      }
    }
    printf("  %s: most %d, play %d range %d putt %d starter %d barn %d mower %d, strokes %d, holes %d, carts %d\n", name, most, jobs[1], jobs[2], jobs[3], jobs[4], jobs[5], jobs[6], L.golfStrokes - strokes,
           L.golfHoles - holes, carts_);
    for (const auto &p : L.golfParty)
      if (p.on) {
        printf("   party hole %d, %d people, turn %d teeing %d held %.0f:", p.hole + 1, p.n, p.turn, p.teeing, p.held);
        for (int j = 0; j < p.n; j++) printf(" [st %d, %d strokes, holed %d, to cup %.0f]", L.golfer[p.who[j]].stage, L.golfer[p.who[j]].strokes, L.golfer[p.who[j]].holed, sqrtf(Golf::Land::len2(Golf::land().cup(p.hole) - vec2{L.golfer[p.who[j]].ball.x, L.golfer[p.who[j]].ball.z})));
        printf("\n");
      }
    for (int i = 0; i < NPC_N; i++)
    if (const auto *g = L.golferOf(i); g && g->job == Life::GJ_MOWER) look("x_mower", L.npc[i].p + vec3{3.4f, .9f, 2.6f}, L.npc[i].p, .8f);
  for (const Vehicle &v : cars.v)
    if (v.on && v.stand >= Life::GOLF_STAND && v.stand < Life::GOLF_STAND + 2) {
      const vec3 F = yawDir(v.yaw());
      look(v.mate ? "x_cart2" : "x_cart1", v.p + F * 4.f + vec3{-F.z, .6f, F.x} * 2.4f, v.p, .9f);
    }
  if (!strcmp(name, "club")) {
    look("x_terrace", {-2468, 43.5f, -907}, {-2461, 40.8f, -897}, .9f);
    look("x_barnpath", {-2405, 43.5f, -893}, {-2425, 40, -880}, 1.f);
  }
  CHECK(most >= 3, "%s: only %d golfers", name, most);
    CHECK(!wet, "%s: %d times in the water", name, wet);
    CHECK(!broken, "%s: %d times not finite", name, broken);
    CHECK(L.golfStrokes - strokes >= 8, "%s: only %d strokes", name, L.golfStrokes - strokes);
}
static void club() { people("club", {-2446, 41, -893}, 75); }
static void hole1() { people("hole1", {G().cup(0).x + 22, 41, G().cup(0).y + 18}, 150); }
static void hole4() { people("hole4", {G().teeAt(3).x + 20, 41, G().teeAt(3).y + 24}, 150); }
// A ball that strikes one of them, a fright and the way back, a member's cart that is taken, and nobody there at night.
static void upset() {
  Life &L = life;
  gEnv.hour = 11;
  onFoot({-2392, 41, -858});
  wait(3);
  int who = -1;
  for (int i = 0; i < NPC_N; i++)
    if (const auto *g = L.golferOf(i); g && g->job == Life::GJ_RANGE) who = i;
  CHECK(who >= 0, "nobody on the range");
  if (who < 0) return;
  const int id = L.npc[who].id;
  GolfBall b;
  b.fly = true;
  b.p = L.npc[who].p + vec3{-.1f, 1.2f, 0};
  b.v = {28, -3, 0};
  const float hp = L.npc[who].hp;
  L.golfDanger(b, -1);
  CHECK(len(b.v) < 10, "the ball went through somebody");
  CHECK(L.npc[who].hp > hp - .2f, "a golf ball took %.2f", hp - L.npc[who].hp);
  L.flee(who, L.npc[who].p + vec3{0, 0, 2}, 4);
  wait(2);
  int left = 0;
  for (const auto &o : L.left_) left += o.hold == HD_GOLF;
  CHECK(left >= 1, "the bag vanished");
  look("y_left", L.golfer[who].bag + vec3{-3, 1.6f, 2.5f}, L.golfer[who].bag + vec3{0, .5f, 0}, .8f);
  float t = 0;
  for (; t < 60 && L.npc[who].on && L.npc[who].id == id && !Life::golfs(L.npc[who]); t += .5f) run(.5f);
  printf("  back after %.0f s: on %d mode %d act %d\n", t, L.npc[who].on, L.npc[who].mode, L.npc[who].act);
  CHECK(t < 60, "he never came back");
  // a cart
  for (int k = 0; k < 120; k++) {
    run(.5f);
    for (Vehicle &v : cars.v)
      if (v.on && v.stand >= Life::GOLF_STAND && v.stand < Life::GOLF_STAND + 2 && k < 200) {
        const int c = v.id;
        k = 200;
        onFoot(v.p + vec3{3, 0, 3});
        player.enter(c);
        run(2);
        CHECK(cars.v[c].on && hero.veh == c, "the cart is gone");
        CHECK(cars.v[c].stand < Life::GOLF_STAND, "it still drives by itself");
      }
  }
  onFoot({-2446, 41, -893});
  gEnv.hour = 23;
  wait(1);
  onFoot({-1700, 41, -700});
  wait(1);
  onFoot({-2446, 41, -893});
  wait(5);
  CHECK(!L.golfers(), "%d golfers at night", L.golfers());
}
int main(int argc, char **argv) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  if (argc > 1 && strcmp(argv[1], "-")) dir = argv[1];
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(W_, H_);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.warm(0, W_, H_, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;
  missions.done = (1u << DEF_N) - 1;  // or the story begins
  gEnv.hour = 15;
  gEnv.rate = gEnv.rain = gEnv.wet = gEnv.fog = 0;
  const std::string only = argc > 2 ? argv[2] : "";
  static const std::pair<const char *, void (*)()> PARTS[] = {{"ground", ground}, {"clear", clear}, {"parked", parked}, {"drive", drive}, {"clubs", clubs}, {"same", same}, {"bot", bot}, {"duffer", duffer}, {"range", range}, {"swing", swing}, {"club", club}, {"hole1", hole1}, {"hole4", hole4}, {"upset", upset}};
  for (auto &q : PARTS)
    if (only.empty() || only == q.first) {
      const auto t0 = std::chrono::steady_clock::now();
      printf("%s\n", q.first);
      q.second();
      printf("  %.1f s\n", std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count());
    }
  W.shut();
  egl.shutdown();
  printf(bad ? "GOLF FAILED: %d\n" : "GOLF PASSED\n", bad);
  assert(!bad);
  return 0;
}
