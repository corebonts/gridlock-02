// The camera stays with him in tight places: under a low roof it does not jump on top of it, on the stairs of a building site it does not look through the
// flight above, and nothing unseen hangs into the Palisade tunnel. Run from the repository root with
//   ./tools/run_game_test.sh tools/test_camera.cpp --dev
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static int bad = 0;
static void check(bool ok, const char *what, float v = 0) {
  printf("%s  %s (%.2f)\n", ok ? "ok  " : "FAIL", what, v);
  bad += !ok;
}
// Stands him at p and lets the camera settle, looking along yaw and down by pitch.
static View look(vec3 p, float yaw, float pitch) {
  W.stream(p, {}, true);
  police.clear();
  hero.hp = 1;
  player.toFoot(p, yaw);
  mcam = ModeCam();
  View v;
  for (int i = 0; i < 100; i++) {
    mcam.yaw = yaw, mcam.pitch = pitch, mcam.freeT = 100;
    v = game.advance(1 / 60.f, true);
  }
  return v;
}
// Up to `most` solids around a few blocks that `want` picks.
template <class F> static std::vector<Solid> find(int most, F &&want) {
  std::vector<Solid> out;
  for (float z = stZ(40); z >= stZ(60) && (int)out.size() < most; z -= 160)
    for (float x = -600; x <= 900 && (int)out.size() < most; x += 160) {
      W.stream({x, 0, z}, {}, true);
      int here = 0;
      for (int i : W.list({x, 0, z}, 110))
        if (here < 2 && (int)out.size() < most && want(W.sol[i])) out.push_back(W.sol[i]), here++;
    }
  return out;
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

  // Thin roofs about 3 m up: sidewalk sheds and the like.
  const auto roofs = find(8, [](const Solid &s) {
    if (s.thin || s.t != SOL_BOX || s.surf != SF_WOOD || std::min(s.hx, s.hz) < 1 || s.yb - s.y0 > .2f) return false;
    const float h = s.y0 - W.ground(s.cx, s.cz, s.y0 - .1f).y;
    vec3 p{s.cx, s.y0 - h + .02f, s.cz}, q = p, n;
    return h > 2.6f && h < 3.4f && !(W.collide(q, .3f, .4f, 1.7f, n) && len(q - p) > .05f);
  });
  int views = 0, over = 0;
  for (auto &s : roofs) {
    W.stream({s.cx, 0, s.cz}, {}, true);
    const vec3 p{s.cx, W.ground(s.cx, s.cz, s.y0 - .1f).y + .02f, s.cz};
    for (int a = 0; a < 6; a++)
      for (float pitch : {.35f, .6f}) {
        const View v = look(p, a * PI / 3, pitch);
        const vec3 head = hero.p + vec3{0, 1.45f, 0}, d = v.eye - head;
        const float L = len(d);
        views++;
        over += W.ray(head, d / L, L) < L - .08f;
      }
  }
  check(views > 40, "low roofs to stand under", views);
  check(!over, "views with a low roof between him and the camera", over);

  const auto stairs = find(12, [](const Solid &s) {
    return s.thin && s.t == SOL_BOX && fabsf(s.hx - .19f) < .005f && fabsf(s.hz - .62f) < .005f && fmodf(s.cx * 7.3f + s.cz * 3.1f + 1000, 5.f) < 1;
  });
  views = over = 0;
  for (auto &s : stairs)
    for (int a = 0; a < 6; a++)
      for (float pitch : {.14f, .45f, .8f}) {
        const vec3 p{s.cx, s.yb + .05f, s.cz};
        const View v = look(p, a * PI / 3, pitch);
        if (len(hero.p - p) > 1.5f) continue;
        const vec3 head = hero.p + vec3{0, 1.45f, 0};
        views++;
        over += ChaseCam::treads(head, v.eye) < .97f;
      }
  check(views > 100, "views on building site stairs", views);
  check(!over, "views with a flight of stairs between him and the camera", over);

  // Nothing solid hangs more than a step of the sloped ceiling below the ceiling that is seen.
  float worst = 0, where = 0;
  for (float x = TUN_PORTAL_E - 2; x > TUN_PORTAL_W; x -= 4)
    for (float dz : {-7.f, 7.f}) {
      const vec3 p{x, tunnelY(x) + 1, tunnelZ(x) + dz};
      W.stream(p, {}, true);
      const float low = TUN_H - 1 - W.ray(p, {0, 1, 0}, 12);
      if (low > worst) worst = low, where = x;
    }
  printf("      lowest at x %.0f\n", where);
  check(worst < .9f, "unseen solids below the tunnel ceiling", worst);
  return bad != 0;
}
