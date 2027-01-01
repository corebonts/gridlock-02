// Walks through all of the metro that is built: every room, platform and flight of stairs can be reached on foot from the street, nobody falls out of
// it, and the player gets from the street at one station to the street at the next. Also counts what each piece costs, and keeps people out of the openings.
//   run_game_test.sh tools/test_metro_walk.cpp --dev -- [rooms|people|cost]
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>
#include <deque>
#include <unordered_map>

using namespace metro;
static int bad = 0;
#define CHECK(x, ...) \
  do { \
    if (!(x)) bad++, printf("FAIL " __VA_ARGS__), puts(""); \
  } while (0)

struct Node {
  vec3 p;
  int from;
};
static const float GRID = .2f, CLIMB = .43f;
static std::vector<Node> node;
static std::unordered_map<int64_t, int> seen;
static int64_t key(vec3 p) { return ((int64_t)roundf(p.x / GRID) + 60000) << 40 | ((int64_t)roundf(p.z / GRID) + 60000) << 16 | (int64_t)roundf((p.y + 40) / .6f); }

// From everywhere reached so far, on as far as the legs carry, within `reach` of where the city is loaded.
static void flood(vec3 mid, float reach) {
  std::deque<int> open;
  for (size_t i = 0; i < node.size(); i++)
    if (len(flat(node[i].p - mid)) < reach) open.push_back((int)i);
  while (!open.empty()) {
    const int i = open.front();
    open.pop_front();
    for (int k = 0; k < 8; k++) {
      const vec3 p = node[i].p, to = p + vec3{cosf(k * PI / 4), 0, sinf(k * PI / 4)} * (k & 1 ? GRID * 1.4142f : GRID);
      vec3 q = to, n;
      for (int j = 0; j < 3 && W.collide(q, .29f, CLIMB, 1.62f, n); j++) {}
      if (len(q - to) > .12f || W.collide(q, .28f, CLIMB, 1.62f, n) || len(flat(q - mid)) > reach) continue;
      const float y = W.ground(q.x, q.z, p.y + CLIMB + .02f).y;
      if (y < p.y - .45f) continue;  // an edge
      q.y = y;
      if (q.y > -.2f && !openCut(q.x, q.z)) {  // on the street: no need to walk through all of the city
        bool near_ = false;
        for (size_t w = 0; w < wayDefs().size(); w++)
          if (map().wayBuilt[w]) near_ |= len(flat(map().world(wayDefs()[w].line, wayDefs()[w].s, wayDefs()[w].o, 0) - q)) < 3;
        if (!near_) continue;
      }
      if (!seen.emplace(key(q), (int)node.size()).second) continue;
      open.push_back((int)node.size());
      node.push_back({q, i});
    }
  }
}
static int nearest(vec3 p, float up) {
  int b = -1;
  float best = 1e9f;
  for (size_t i = 0; i < node.size(); i++)
    if (const float d = len(flat(node[i].p - p)); d < best && fabsf(node[i].p.y - p.y) < up) best = d, b = (int)i;
  return best < 1.5f ? b : -1;
}

static void rooms() {
  const Map &M = map();
  std::vector<int> ways;
  for (size_t i = 0; i < wayDefs().size(); i++)
    if (M.wayBuilt[i] && wayDefs()[i].kind != WAY_HATCH) ways.push_back((int)i);
  auto top = [&](int w) { return M.world(wayDefs()[w].line, wayDefs()[w].s - wayDefs()[w].down * .7f, wayDefs()[w].o, CURB); };
  for (const BuiltDef &b : builtDefs()) {
    node.clear();
    seen.clear();
    // One flight of stairs is where it starts. Nothing else is given.
    int first = -1;
    for (int w : ways)
      if (wayDefs()[w].line == b.line && (first < 0 || wayDefs()[w].s < wayDefs()[first].s)) first = w;
    node.push_back({top(first), -1});
    std::vector<float> stops;
    for (float s = wayDefs()[first].s; s > b.s0; s -= 110) stops.push_back(s);
    for (float s = wayDefs()[first].s + 110; s < b.s1 + 60; s += 110) stops.push_back(std::min(s, b.s1));
    for (float s : stops) {
      const vec3 c = M.world(b.line, s, 0, 0);
      W.stream(c, {}, true);
      flood(c, 125);
    }
    printf("  %zu places to stand\n", node.size());
    for (const Space &q : M.space) {
      if (!q.built || q.line != b.line || q.kind == SP_HATCH) continue;
      const float s = (q.s0 + q.s1) / 2, f = q.floor(s);
      bool in = false;
      float s_, o_;
      for (const Node &n : node)
        if (fabsf(n.p.y - f) < 4 && M.locate(b.line, n.p.x, n.p.z, s_, o_) && q.holds(s_, o_, -.1f) && fabsf(n.p.y - q.floor(s_)) < 1.3f) {
          in = true;
          break;
        }
      CHECK(in, "nobody gets into the %s %s (line %s, s %.0f..%.0f, o %.1f..%.1f)", SP_NAME[q.kind], q.name ? q.name : "", lineDefs()[q.line].letter, q.s0, q.s1, q.o0, q.o1);
    }
    // Nobody stands in the rock or beside the rooms.
    int lost = 0;
    for (const Node &n : node)
      if (n.p.y < -1 && !inside(n.p + vec3{0, .5f, 0}) && !lost++) printf("FAIL one can stand in the rock at %.1f %.1f %.1f\n", n.p.x, n.p.y, n.p.z);
    bad += lost > 0;
    // The player himself, from the first stairs to all the others.
    for (int w : ways) {
      if (w == first || wayDefs()[w].line != b.line) continue;
      const int e = nearest(top(w), .3f);
      CHECK(e >= 0, "no way up to the street by stairs %d", w);
      if (e < 0) continue;
      std::vector<vec3> path;
      for (int i = e; i >= 0; i = node[i].from) path.push_back(node[i].p);
      std::reverse(path.begin(), path.end());
      vec3 at = path[0];
      W.stream(at, {}, true);
      player.toFoot(at, 0);
      size_t i = 0;
      float still = 0, off = 0;
      const int most = (int)(path.size() * GRID * 1.5f / 2.5f / DT) + 600;
      int t = 0;
      for (; t < most && i < path.size(); t++) {
        while (i < path.size() && len(flat(path[i] - hero.p)) < .3f) i++, still = 0;
        if (i == path.size()) break;
        const vec3 v = flat(path[i] - hero.p), was = hero.p;
        player.steerBody(norm(v), 2.5f, DT, false);
        player.walkOn(DT);
        gTime += DT;
        off = std::max(off, fabsf(hero.p.y - path[i].y));
        still += len(hero.p - was) < .002f ? DT : 0;
        if (len(flat(hero.p - at)) > 40) W.stream(at = hero.p, {}, true);
        if (off > 1.2f || still > 3) break;
      }
      CHECK(i == path.size(), "stairs %d: stuck or fallen after %zu of %zu steps at %.2f %.2f %.2f, %.2f m off in height", w, i, path.size(), hero.p.x, hero.p.y, hero.p.z, off);
      if (i == path.size()) printf("  walked to stairs %d: %.0f m in %.0f s\n", w, path.size() * GRID, t * DT);
    }
  }
}
static void people() {
  const Map &M = map();
  for (size_t w = 0; w < wayDefs().size(); w++) {
    const WayDef &d = wayDefs()[w];
    if (!M.wayBuilt[w] || d.kind == WAY_HATCH || (w % 3) != 2) continue;
    const vec3 me = M.world(d.line, d.s - d.down * 9, d.o, CURB);
    W.stream(me, {}, true);
    hero.p = me;
    int in = 0, people_ = 0, near_ = 0;
    for (int t = 0; t < 120 * 40; t++) {
      gTime += DT;
      life.step(DT, me, {}, false);
      if (t % 60) continue;
      for (const auto &n : life.npc)
        if (n.on) {
          people_++;
          near_ += len(flat(n.p - me)) < 16;
          if (fabsf(n.p.y - CURB) < 7 && openPavement(n.p.x, n.p.z)) {
            if (in++ < 8) printf("  somebody at %.1f %.2f %.1f, mode %d, act %d, link %d, site %d, slide %.1f\n", n.p.x, n.p.y, n.p.z, (int)n.mode, (int)n.act, n.link, n.site, len(n.slide));
          }
        }
    }
    CHECK(near_ > 20, "way %zu: nobody about (%d)", w, near_);
    CHECK(in == 0, "way %zu: %d times somebody stood on the open stairs as if there were a pavement (of %d near by)", w, in, near_);
  }
}
static void cost() {
  for (auto &t : W.tile)
    if (t->kind == TK_METRO) {
      Kit n, f;
      W.buildNear(*t, n);
      W.buildFar(*t, f);
      const size_t tn = n.mesh.i.size() / 3, tf = f.mesh.i.size() / 3;
      printf("  s %4.0f..%4.0f  near %6zu  far %5zu triangles, %3zu solids, %2zu lights\n", t->s0, t->s1, tn, tf, n.sol.size(), n.lights.size());
      CHECK(tn <= 75000 && tf <= 6000 && n.sol.size() <= 300 && n.lights.size() <= 36, "too much at s %.0f", t->s0);
    }
  // A patch of ground takes 16 lamps, and the rest is dark.
  for (const Space &q : map().space)
    if (q.built && (q.kind == SP_MEZZ || q.kind == SP_PLATFORM)) {
      int most = 0;
      for (float s = q.s0 + 2; s < q.s1; s += 7) {
        const vec3 p = map().world(q.line, s, (q.o0 + q.o1) / 2, q.ya + 1.6f);
        if (s < q.s0 + 3) W.stream(p, {}, true);
        R.lights.clear();
        R.insts.clear();
        W.draw(p, {0, 0, 1});
        int n = 0;
        for (const Light &l : R.lights) n += len(flat(l.p - p)) < l.r + 3.5f;
        most = std::max(most, n);
      }
      printf("  %s %s: at most %d lamps at one place\n", q.name, SP_NAME[q.kind], most);
    }
}

int main(int c, char **v) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const std::string part = c > 1 ? v[1] : "";
  gStory = false;
  gLinuxNoAudio = true;
  linux_host::initLinuxFonts("");
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(320, 180);
  assert(ok);
  gGlesCaps.init();
  game.init();
  if (part.empty() || part == "cost") cost();
  if (part.empty() || part == "rooms") rooms();
  if (part.empty() || part == "people") people();
  printf(bad ? "metro walk: %d problems\n" : "metro walk: all good\n", bad);
  fflush(stdout);
  if (bad) _exit(1);
  return 0;
}
