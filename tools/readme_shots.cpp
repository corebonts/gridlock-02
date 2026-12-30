// The pictures of the README: the banner with the menu's own logo, and the gallery. Run from the repository root with
//   ./tools/run_game_test.sh tools/readme_shots.cpp --dev -- <scene> [picture]
// The cameras are in tools/readme_shots.txt, so that they can be moved without compiling. Without a picture's name every
// camera of the scene is tried out small; with one, that picture is taken at twice its published size, to be scaled down.
// They go to linux/build/readme/ as PPM. The README has them as JPEG in docs/images/ (convert X.ppm -resize 50% -quality 86).
// The camera and the places of things are staged; everything in view is what the game draws, without the HUD.
// The README's banner is the exception: a retouched copy of the square's picture, with the lettering of the logo scene over it.
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static std::string wanted;  // the one picture to take at full size
static const int BANNER_W = 2400, BANNER_H = 800, PIC_W = 1600, PIC_H = 900;

static void run(int ticks, bool control = false) {
  for (int i = 0; i < ticks; i++) {
    game.tick(control);
    memset(game.in.hit, 0, sizeof game.in.hit);
    memset(game.in.rel, 0, sizeof game.in.rel);
  }
}
// Stands the player at p at this hour, with the hour held, and lets the street around him fill up.
static void place(vec3 p, float hour, float yaw = 0, int ticks = 900) {
  game.in = Input();
  W.stream(p, {}, true);
  player.toFoot(onLand(p), yaw);
  gEnv.hour = hour;
  gEnv.rate = gEnv.rain = gEnv.wet = gEnv.fog = 0;
  hero.heat = 0;
  life.me = {1e6f, 0, 1e6f};
  run(ticks);
}
static void lettering(int w, int h) {
  ink.begin(0, w, h);
  const float W_ = ink.W, H = ink.H, z = 204, x = 112, y = 300;
  ink.side(0, 0, W_ * .56f, H, Ink::C(Ink::NIGHT, .60f), Ink::C(Ink::NIGHT, 0));
  ink.grad(0, H - 340, W_, 340, Ink::C(Ink::NIGHT, 0), Ink::C(Ink::NIGHT, .40f));
  front.logo(x, y, z, 9);
  Hud::Fx f = Hud::ol(2.6f);
  f.track = .06f;
  ink.text(FN_CAPS, 32, x + 6, y + z * .60f + 68, Ink::C(Ink::PAPER), "MIDTOWN MANHATTAN.  ANY SET OF WHEELS.", -1, f);
  ink.flush();
}
static void pic(const std::string &name, vec3 eye, vec3 at, float fov) {
  if (!wanted.empty() && wanted != name) return;
  const bool banner = name.compare(0, 4, "hero") == 0;
  const int w = wanted.empty() ? banner ? 1200 : 960 : (banner ? BANNER_W : PIC_W) * 2, h = wanted.empty() ? banner ? 400 : 540 : (banner ? BANNER_H : PIC_H) * 2;
  W.stream(at, {}, true);
  game.shown = game.cur;
  game.shown.hour = gEnv.hour;
  View v;
  v.eye = eye;
  v.at = at;
  v.fov = fov;
  for (int i = 0; i < 4; i++) {  // the later ones have the reflections and the exposure of those before
    R.lite = false;
    R.scale = 1;
    R.gpuMs = 0;
    game.renderWorld(v, 0, w, h, 1);
  }
  if (banner) lettering(w, h);
  glFinish();
  mkdir("linux/build/readme", 0755);
  const std::string path = "linux/build/readme/" + name + ".ppm";
  const bool ok = linux_host::writePpmScreenshot(path, w, h);
  assert(ok && "run from the repository root");
  const bool bad = linux_host::drainGlErrors(name.c_str());
  assert(!bad);
}
// Forwards, to the right and up from p, for somebody who looks along yaw.
static vec3 off(vec3 p, float yaw, float f, float r, float u) { return p + yawDir(yaw) * f + yawDir(yaw + PI / 2) * r + vec3{0, u, 0}; }
// Takes every picture that readme_shots.txt has for this moment, seen from p and yaw.
static void moment(const std::string &stage, vec3 p, float yaw, int flags = 0) {
  game.cur.flags |= flags;
  FILE *f = fopen("tools/readme_shots.txt", "r");
  assert(f && "run from the repository root");
  char line[400], st[64], name[64];
  float hour, wet, e[3], a[3], fov;
  while (fgets(line, sizeof line, f))
    if (sscanf(line, "%63s %63s %f %f %f %f %f %f %f %f %f", st, name, &hour, &wet, &e[0], &e[1], &e[2], &a[0], &a[1], &a[2], &fov) == 11 && stage == st) {
      const Env was = gEnv;
      gEnv.hour = hour;
      gEnv.wet = wet;
      pic(name, off(p, yaw, e[0], e[1], e[2]), off(p, yaw, a[0], a[1], a[2]), fov);
      gEnv = was;
    }
  fclose(f);
}

// Dex on his board: 50 ticks of crouching, an ollie, and after six ticks the key of a trick; without a key he rolls.
static void skate(vec3 p, float yaw, float speed, int key) {
  game.in = Input();
  player.toFoot(onLand(p), yaw);
  player.toBoard();
  sk8.vel = yawDir(yaw) * speed;
  hero.look = yawDir(yaw);
  cam.yaw = yaw;
  if (key < 0) return run(70, true);
  game.in.down[K_OLLIE] = game.in.hit[K_OLLIE] = true;
  run(50, true);
  game.in.down[K_OLLIE] = false;
  game.in.rel[K_OLLIE] = true;
  run(6, true);
  game.in.down[key] = game.in.hit[key] = true;
}
static void tricks(const std::string &stage, vec3 p, float yaw, float hour) {
  place(p + yawDir(yaw + PI / 2) * 13, hour, yaw);
  skate(p, yaw, 6, -1);
  moment(stage + "-roll", sk8.pos, yaw);
  for (int key : {(int)K_KICK, (int)K_INDY}) {
    skate(p, yaw, 6, key);
    for (int k = 1; k <= 4; k++) {
      run(11, true);
      moment(stage + (key == K_KICK ? "-kick" : "-indy") + std::to_string(k), sk8.pos, yaw);
    }
  }
}
static void square() { tricks("square", {avX(A7) + 5, 0, stZ(45)}, -PI / 2, 18.3f); }
static void party() { tricks("party", {-20, 0, 2}, 0, 16.5f); }
static void skyline() {
  place({-420, 0, -300}, 18.4f, 0, 300);
  moment("skyline", {}, 0);
}
// Dex on a motorbike with the police behind him and something blowing up behind them.
static void chase() {
  const float yaw = -PI / 2;
  const vec3 p{avX(A6), 0, stZ(45)};
  place(p + vec3{12, 0, 0}, 18.2f, yaw);
  for (auto &c : cars.v)
    if (c.on && fabsf(c.p.x - p.x) < 9 && c.p.z > p.z - 60 && c.p.z < p.z + 70) cars.remove(c.id);
  const int b = cars.spawn(VK_SPORTBIKE, onLand(p), yaw, VM_SIM);
  assert(b >= 0);
  player.enter(b);
  hero.heat = 3.5f;
  police.unit(VK_POLICE, onLand(off(p, yaw, -10, -3.0f, 0)), yaw, 2, Squad::CHASE);
  police.unit(VK_POLICE, onLand(off(p, yaw, -13, 2.6f, 0)), yaw + .06f, 2, Squad::CHASE);
  police.unit(VK_SUV, onLand(off(p, yaw, -21, -.4f, 0)), yaw, 2, Squad::CHASE);
  const int w = cars.spawn(VK_SEDAN, onLand(off(p, yaw, -20, 5.5f, 0)), yaw + .5f, VM_SIM);
  cars.v[b].v = yawDir(yaw) * 17;
  for (auto &u : police.u)
    if (u.on) cars.v[u.car].v = yawDir(yaw) * 17;
  game.in.down[K_UP] = true;
  game.in.rt = .6f;
  run(70, true);
  if (w >= 0) blasts.detonate(cars.v[w].p + vec3{0, .8f, 0}, 1.6f, -1, DR_PLAYER, false);
  run(20, true);
  for (int k = 1; k <= 4; k++) {
    moment("chase" + std::to_string(k), hero.p, yaw);
    run(14, true);
  }
}
// A cab down Seventh Avenue into Times Square after the rain.
static void night() {
  const vec3 p{avX(A7) - 2, 0, stZ(48) + 14};
  const float yaw = PI / 2;
  place(p + vec3{-10, 0, 0}, 21.3f, yaw);
  gEnv.wet = .8f;
  for (auto &c : cars.v)
    if (c.on && len(flat(c.p - p)) < 14) cars.remove(c.id);
  const int b = cars.spawn(VK_CAB, onLand(p), yaw, VM_SIM);
  assert(b >= 0);
  player.enter(b);
  cars.v[b].v = yawDir(yaw) * 9;
  game.in.down[K_UP] = true;
  game.in.rt = .4f;
  for (int k = 1; k <= 3; k++) {
    run(60, true);
    moment("night" + std::to_string(k), cars.v[b].p, yaw);
  }
}
static void flying() {
  const float yaw = -PI / 2;
  const vec3 p{-740, 105, 420};
  place({-430, 0, 300}, 18.2f, 0, 200);
  const int b = cars.spawn(VK_VIPER, p, yaw, VM_SIM);
  assert(b >= 0);
  player.enter(b);
  Vehicle &c = cars.v[b];
  c.airborne = true;
  c.p = p;
  c.q = qaxis({0, 1, 0}, -yaw);
  c.v = yawDir(yaw) * 70;
  game.in.down[K_UP] = true;
  game.in.rt = .8f;
  run(60, true);
  // The pilot is hidden: he sits too low and would show under the fuselage, while the canopy is opaque.
  moment("flying1", c.p, c.yaw(), SNF_HIDE);
  game.in.down[K_RIGHT] = true;
  game.in.lx = .7f;
  run(50, true);
  moment("flying2", c.p, c.yaw(), SNF_HIDE);
  run(40, true);
  moment("flying3", c.p, c.yaw(), SNF_HIDE);
}
static void settle() {  // the walls with their holes are built on other threads
  gDestruct.publish();
  for (int i = 0; i < 8000; i++) {
    gDestruct.pollRebuilds();
    gDestruct.publish();
    bool done = gDestruct.dirtyTiles.empty();
    for (auto &t : W.tile) done &= t->requested == t->applied;
    if (done) return;
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  assert(!"the broken walls were not ready in time");
}
static void rockets() {
  const vec3 p{avX(A6), 2, stZ(46)};
  place(p + vec3{-11, 0, 30}, 16.6f, 0);
  float z = 0, best = 60;  // the nearest tall front on the east side
  for (float dz = -35; dz <= 35; dz += 5) {
    int id = -1;
    const float d = W.ray({p.x, 36, p.z + dz}, {1, 0, 0}, 60, true, &id);
    if (id >= 0 && d < best && W.sol[id].bldFlags & 1) best = d, z = p.z + dz;
  }
  assert(best < 60);
  const vec3 first{p.x + best, 34, z};
  for (int k = -3; k <= 3; k++) {
    const vec3 o{p.x, 34 + k * 5.f, z + k * 3.f};
    int id = -1;
    const float d = W.ray(o, {1, 0, 0}, 60, true, &id);
    if (id >= 0) gDestruct.onRocketHit(o + vec3{d, 0, 0}, {-1, 0, 0}, id, 1.75f, true);
  }
  settle();
  fx.explode(first + vec3{-.8f, 5, -4}, 1.6f);
  for (int k = 1; k <= 5; k++) {
    run(k == 1 ? 25 : 45);
    if (k == 2) fx.explode(first + vec3{-.8f, -6, 6}, 1.7f);
    settle();
    moment("rockets" + std::to_string(k), {first.x, 0, first.z}, 0);
  }
}
static void casino() {
  place({-1925, 40, -1740}, 18.9f, 0, 600);
  moment("casino", {}, 0);
}
// The banner's lettering alone, on black and on white: the difference gives its transparency, to lay it over any other picture.
static void logo() {
  mkdir("linux/build/readme", 0755);
  for (int white = 0; white < 2; white++) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, BANNER_W * 2, BANNER_H * 2);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(white, white, white, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    lettering(BANNER_W * 2, BANNER_H * 2);
    glFinish();
    const bool ok = linux_host::writePpmScreenshot(white ? "linux/build/readme/logo-white.ppm" : "linux/build/readme/logo-black.ppm", BANNER_W * 2, BANNER_H * 2);
    assert(ok && "run from the repository root");
  }
}
static void people() {
  const vec3 tables{484, 3.5f, -1036.2f};
  place(tables, 15.5f, -PI / 2, 500);
  for (const auto &n : life.npc)
    if (n.on && n.act == Life::AC_CHESS) {
      moment("chess", n.pet - vec3{0, .8f, 0}, n.yaw);
      break;
    }
  const vec3 sq{avX(A7) + 9, 1, stZ(43)};
  place(sq, 16.5f);
  moment("pavement", onLand(sq), 0);
}

int main(int argc, char **argv) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const std::pair<const char *, void (*)()> scenes[] = {{"square", square}, {"party", party}, {"skyline", skyline}, {"chase", chase}, {"night", night}, {"flying", flying}, {"rockets", rockets}, {"casino", casino}, {"people", people}, {"logo", logo}};
  const std::string scene = argc > 1 ? argv[1] : "";
  wanted = argc > 2 ? argv[2] : "";
  void (*go)() = nullptr;
  for (auto &s : scenes)
    if (scene == s.first) go = s.second;
  if (!go) {
    fprintf(stderr, "scenes:");
    for (auto &s : scenes) fprintf(stderr, " %s", s.first);
    fprintf(stderr, "\n");
    return 1;
  }
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(BANNER_W * 2, PIC_H * 2);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.warm(0, 1280, 720, 1, [](float) {});
  game.mode = Game::PLAY;
  front.title = false;
  missions.done = (1u << DEF_N) - 1;  // no lights over the people who have a job for him
  go();
  W.shut();
  egl.shutdown();
}
