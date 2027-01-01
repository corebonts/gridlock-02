// Street and metro as two layers: holes in the pavement over the stairs, what hides what, and the quiet street above.
// Takes the stretch from 59 St to 50 St as built, whether the game does already or not.
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

using namespace metro;
static int bad = 0;
#define CHECK(x, ...) \
  do { \
    if (!(x)) bad++, printf("FAIL " __VA_ARGS__), puts(""); \
  } while (0)

// How many level faces near the height of the street lie over a point.
static int cover(const Mesh &m, float x, float z) {
  int n = 0;
  for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
    const vec3 a = m.v[m.i[i]].p, b = m.v[m.i[i + 1]].p, c = m.v[m.i[i + 2]].p;
    if (std::min({a.y, b.y, c.y}) < -.02f || std::max({a.y, b.y, c.y}) > CURB + .06f) continue;
    if (std::min({a.x, b.x, c.x}) > x || std::max({a.x, b.x, c.x}) < x || std::min({a.z, b.z, c.z}) > z || std::max({a.z, b.z, c.z}) < z) continue;
    auto side = [&](vec3 p, vec3 q) { return (q.x - p.x) * (z - p.z) - (q.z - p.z) * (x - p.x); };
    const float u = side(a, b), v = side(b, c), w = side(c, a);
    if (fabsf(u + v + w) < 1e-5f) continue;
    n += (u >= 0 && v >= 0 && w >= 0) || (u <= 0 && v <= 0 && w <= 0);
  }
  return n;
}
static float slab(const Kit &k, float x, float z) {
  float y = -99, u, v;
  for (const Solid &s : k.sol)
    if (s.yb < CURB + .06f && s.local(x, z, u, v)) y = std::max(y, s.top(u));
  return y;
}

int main() {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const std::vector<BuiltDef> pilot = {{LN_A, 1290, 2110}};
  builtDefs() = pilot;
  const Map &M = map();
  std::vector<int> stairs;
  for (size_t i = 0; i < wayDefs().size(); i++)
    if (M.wayBuilt[i] && wayDefs()[i].kind != WAY_HATCH) stairs.push_back((int)i);
  CHECK(stairs.size() == 7, "%zu stairs on the stretch, not 7", stairs.size());

  gStory = false;
  gLinuxNoAudio = true;
  linux_host::initLinuxFonts("");
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(320, 180);
  assert(ok);
  gGlesCaps.init();
  game.init();

  // ---- the holes: all gone inside, everything as before outside
  int points = 0, holes = 0, moved = 0;
  for (int w : stairs) {
    const WayDef &d = wayDefs()[w];
    const vec3 mid = M.world(d.line, d.s + d.down * WAY_OPEN / 2, d.o, 0);
    for (auto &t : W.tile) {
      if (t->kind == TK_WATER || t->kind == TK_METRO || mid.x < t->x0 - 4 || mid.x > t->x1 + 4 || mid.z < t->z0 - 4 || mid.z > t->z1 + 4) continue;
      Kit now, was;
      W.buildNear(*t, now);
      builtDefs().clear();
      W.buildNear(*t, was);
      builtDefs() = pilot;
      size_t stay = 0;
      for (const Prop &q : was.props) {
        bool off = false;
        for (int o : stairs) off |= q.p.y < 1 && !fixedPost(q.kind) && M.inTheWay(o, q.p.x, q.p.z);
        stay += !off;
      }
      for (const Prop &q : now.props) CHECK(q.p.y > 1 || fixedPost(q.kind) || !M.inTheWay(w, q.p.x, q.p.z), "way %d: a %s stands over it", w, PROPS[q.kind].name);
      CHECK(now.props.size() == stay, "way %d: %zu props instead of %zu", w, now.props.size(), stay);
      moved += (int)(was.props.size() - stay);
      for (float a = -1.03f; a < WAY_OPEN + 1; a += .19f)
        for (float b = -2.01f; b < 2.1f; b += .17f) {
          const vec3 p = M.world(d.line, d.s + d.down * a, d.o + b, 0);
          const float in = std::min({a, WAY_OPEN - a, WAY_HW - fabsf(b)});
          if (fabsf(in) < .02f) continue;
          points++;
          const int c0 = cover(was.mesh, p.x, p.z), c1 = cover(now.mesh, p.x, p.z);
          const float s0 = slab(was, p.x, p.z), s1 = slab(now, p.x, p.z);
          if (in > 0) {
            holes += c0 > 0 && s0 > -.02f;  // there was something to cut
            CHECK(c1 == 0 && s1 < -9, "way %d: %d faces and a slab at %.2f over the stairs (%.2f %.2f)", w, c1, s1, a, b);
            CHECK(openCut(p.x, p.z), "way %d: openCut() says closed", w);
          } else {
            CHECK((c0 > 0) == (c1 > 0) && fabsf(s0 - s1) < .002f, "way %d: beside the stairs %d faces became %d, slab %.2f became %.2f (%.2f %.2f)", w, c0, c1, s0, s1, a, b);
            CHECK(!openCut(p.x, p.z), "way %d: openCut() says open beside it", w);
          }
        }
    }
  }
  CHECK(moved > 0, "nothing had to make room, though trees stood there");
  CHECK(points > 5000 && holes > 1500, "only %d points looked at, %d of them over stairs", points, holes);

  // ---- the ground of the running world
  {
    const WayDef &d = wayDefs()[stairs[0]];
    const vec3 in = M.world(d.line, d.s + d.down * 2.f, d.o, 0), by = M.world(d.line, d.s - d.down * 1.f, d.o, 0);
    W.stream(in, {}, true);
    const float y = W.ground(in.x, in.z, 1).y;
    CHECK(y > -1.6f && y < -.6f, "two metres into the stairs the ground is at %.2f", y);
    CHECK(fabsf(W.ground(by.x, by.z, 1).y - CURB) < .02f, "no pavement in front of the stairs: %.2f", W.ground(by.x, by.z, 1).y);
  }

  // ---- what is below ground, and how high it is
  const float rail = SHALLOW;
  const vec3 deep = M.world(LN_A, 1700, 0, rail + 1), street = M.world(LN_A, 1700, 0, 1.6f), unbuilt = M.world(LN_A, 2800, 0, rail + 1);
  CHECK(underground(deep) && waterY(deep) < -1e8f, "the tunnel is not underground");
  CHECK(!underground(street) && !underground(M.world(LN_A, 1700, 0, -.1f)), "the street is underground");
  CHECK(!underground(unbuilt), "a tunnel that nobody has built is there already");
  CHECK(ceilingY(deep) < 0 && ceilingY(deep) > deep.y && ceilingY(street) > 1e8f, "ceilings: %.1f, %.1f", ceilingY(deep), ceilingY(street));
  CHECK(underground({-800, TUN_Y + 1, TUN_Z + TUN_BORE_OFF}) && !inside({-800, TUN_Y + 1, TUN_Z + TUN_BORE_OFF}), "the Palisade Tunnel has got lost");

  // ---- who sees whom
  const WayDef &d = wayDefs()[stairs[0]];
  const Layers top = layers(M.world(d.line, d.s - d.down * 2.f, d.o, 1.7f)), foot = layers(M.world(d.line, d.s + d.down * (WAY_RUN + 1), d.o, MEZZ_Y + 1.6f)),
               tube = layers(deep), far = layers({1320, 1.7f, 900});
  CHECK(top.street && top.under, "at the top of the stairs");
  CHECK(foot.street && foot.under, "at the foot of the stairs");
  CHECK(!tube.street && tube.under, "in the tunnel");
  CHECK(far.street && !far.under, "far away in the street");
  W.draw(deep, {0, 0, 1});
  int city = 0, lamps = 0;
  for (auto &t : W.tile)
    if (t->kind != TK_METRO)
      for (const GpuMesh *m : R.statics) city += m == &t->mesh || m == &t->far;
  for (const Light &l : R.lights) lamps += l.p.y > -1;
  CHECK(!city && !lamps && !R.statics.empty(), "%d pieces of the city and %d of its lamps are drawn in the tunnel", city, lamps);
  const int ver = R.statVer;
  W.draw(street, {0, 0, 1});
  CHECK(R.statics.size() > 50 && R.statVer != ver, "the street is not drawn");

  // ---- through the holes of the stairs: whatever a straight line through one reaches is drawn, and little else
  {
    auto at = [&](float u, float side, float y) { return M.world(d.line, d.s + d.down * u, d.o + side, y); };
    const vec3 eyes[] = {at(-4, 0, 1.7f), at(-9, 2, 3.2f), at(2, 5, 1.7f), at(7, -1, 3), at(-1, 0, .7f), at(1, 0, .1f), at(3, 0, -1), at(WAY_RUN, 0, MEZZ_Y + 1.7f)};
    int lost = 0, kept = 0, all = 0;
    for (const vec3 &e : eyes) {
      const bool low = inside(e);
      R.insts.clear();
      R.lights.clear();
      W.draw(e, {0, 0, 1});
      int wrong = 0;
      for (auto &t : W.tile)
        for (const GpuMesh *m : R.statics) wrong += (t->kind == TK_METRO) != low && (m == &t->mesh || m == &t->far);
      CHECK(!wrong && !R.statics.empty() && !R.beyond.empty() && !R.holes.empty(), "%d pieces of the other side count as this one; %zu holes", wrong, R.holes.size());
      for (float u = .1f; u < WAY_OPEN; u += .4f)
        for (float side = -.95f; side < 1; side += .19f)
          for (float far : {.5f, 2.f, 8.f}) {
            const vec3 h = at(u, side, CURB), q = h + norm(h - e) * far;
            lost += (h.y - e.y) * (low ? 1 : -1) > 0 && R.unseen(q, .01f);
          }
      if (fabsf(e.y - CURB) > .6f)
        for (float x = -40; x < 40; x += 4)
          for (float z = -40; z < 40; z += 4, all++) kept += !R.unseen(vec3{e.x + x, low ? 4.f : -5.f, e.z + z}, .5f);
    }
    CHECK(!lost, "%d points that show through the stairs are not drawn", lost);
    CHECK(kept * 5 < all, "%d of %d points behind the pavement are drawn", kept, all);
    W.draw(eyes[0], {0, 0, 1});
    int deep_ = 0, high = 0;
    for (const Light &l : R.lights) (inside(l.p) ? deep_ : high) += inside(l.p) != l.deep ? 1000 : 1;
    CHECK(deep_ > 0 && deep_ < 1000 && high < 1000, "lamps of the metro are not told from those of the street: %d, %d", deep_, high);
  }

  // ---- the street grows quiet, and comes back
  W.stream(deep, {}, true);
  auto run = [&](vec3 p, int n) {
    for (int i = 0; i < n; i++) {
      gTime += DT;
      life.step(DT, p, {}, false);
    }
  };
  const vec3 walk = M.world(LN_A, 1700, 9, CURB);
  run(walk, 240);
  const float in0 = life.wantIn, far0 = life.wantFar;
  run(deep, 240);
  CHECK(life.below && life.wantIn < in0 * .5f && life.wantFar == 0, "the crowd above stays: %.0f and %.0f", life.wantIn, life.wantFar);
  run(walk, 240);
  CHECK(!life.below && life.wantIn > in0 * .9f && life.wantFar > far0 * .9f, "the crowd does not come back: %.0f of %.0f", life.wantIn, in0);

  printf("  %zu stairs, %d points, %d of them cut open, %d things moved away\n", stairs.size(), points, holes, moved);
  printf(bad ? "metro layers: %d problems\n" : "metro layers: all good\n", bad);
  fflush(stdout);
  if (bad) _exit(1);
  return 0;
}
