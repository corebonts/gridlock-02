// High up, what is drawn holds a man up: parapets stop him at the edge of a roof (and a jump still clears them), cornices and the stepped tops of the
// towers catch him, and all of it goes with its building. Run from the repository root with
//   ./tools/run_game_test.sh tools/test_ledges.cpp --dev
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static int bad = 0;
static const float PARAPET = .95f, EX = 718, EZ = 1027.5f;  // Kit::PARAPET_SOLID and the axis of the Empire State
static void check(bool ok, const char *what, float v = 0) {
  printf("%s  %s (%.2f)\n", ok ? "ok  " : "FAIL", what, v);
  bad += !ok;
}
static void run(float seconds, bool jump = false) {
  for (int i = 0; i < int(seconds / DT + .5f); i++) {
    game.in.hit[K_OLLIE] = jump && i == 0;
    game.in.down[K_OLLIE] = jump;
    game.tick(true);
  }
  game.in.hit[K_OLLIE] = game.in.down[K_OLLIE] = false;
}
static void put(vec3 p, float yaw) {
  W.stream(p, {}, true);
  police.clear();
  hero.hp = 1;
  player.toFoot(p, yaw);
  mcam.yaw = yaw;
  mcam.pitch = 0;
}
// Dropped from 3 m above `top`, he comes to rest on it.
static void lands(const char *what, float x, float top, float z) {
  put({x, top + 3, z}, 0);
  run(2.5f);
  check(fabsf(hero.p.y - top) < .35f, what, hero.p.y - top);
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

  // The highest roof of an ordinary setback tower, and its west edge.
  const Block *block = nullptr;
  KitTier top{};
  for (auto &b : gMap.block) {
    if (b.special != BK_CITY) continue;
    for (auto &l : Kit::plan(b))
      if (l.tier.size() > 2 && l.tier.back().p.size() == 4 && l.tier.back().y1 > top.y1) top = l.tier.back(), block = &b;
  }
  assert(block);
  vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
  for (vec2 q : top.p) {
    lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
    hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
  }
  const float roof = CURB + top.y1, mz = (lo.y + hi.y) * .5f;
  const vec3 edge{lo.x + 2, roof, mz};
  printf("roof %.1f m up, west edge at x %.1f z %.1f\n", roof, lo.x, mz);

  put(edge, PI);
  game.in.down[K_UP] = true;
  run(3);
  check(fabsf(hero.p.y - roof) < .3f && hero.p.x > lo.x, "the parapet keeps him on the roof", hero.p.x - lo.x);
  run(.9f, true);
  run(1);
  check(hero.p.x < lo.x - .3f, "jumping, he gets up on it and off the roof", hero.p.x - lo.x);
  game.in.down[K_UP] = false;

  // The parapet is something to stand on from above, too.
  lands("he lands on top of the parapet", lo.x + .14f, roof + PARAPET, mz);

  // The Plaza hotel: the great cornice, 1.5 m out from the wall, and the top of its steep roof.
  lands("the hotel's cornice holds him", 690 - 1.f, 61.4f, -872);
  lands("the hotel's roof holds him", 714, 76.2f, -872);
  // The Empire State: the crown is wider to the north and south than its middle.
  lands("the crown of the Empire State holds him", EX, CURB + 303, EZ + 16.5f);
  lands("and so does the slab above it", EX - 19, CURB + 318.6f, EZ + 12);

  // The slopes of three low landmarks: Javits' glass crystal, the cathedral's slates and the roof over 43rd Street.
  lands("Javits holds him on its glass slope", -343, CURB + 44.5f, 836);
  lands("and on top of it", -316, CURB + 48, 836);
  lands("the cathedral's roof holds him at the ridge", 860, 37, -266);
  lands("the station's overpass holds him", 1230, 31.8f, 304.3f);

  // Every ledge and parapet belongs to a building, so none is left in the air when that comes down.
  for (const vec3 p : {edge, vec3{714, 0, -872}, vec3{EX, 0, EZ}, vec3{-316, 0, 836}, vec3{860, 0, -266}, vec3{1230, 0, 320}}) {
    W.stream(p, {}, true);
    int n = 0, loose = 0;
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE && t->kind == TK_BLOCK)
        for (int i = t->sol0; i < t->sol0 + t->nsol; i++)
          if (W.sol[i].bldFlags & SOL_TRIM) n++, loose += W.sol[i].structure < 0;
    check(n > 0 && loose == 0, "all ledges belong to a building", (float)loose);
  }

  printf(bad ? "%d FAILED\n" : "all passed\n", bad);
  return bad != 0;
}
