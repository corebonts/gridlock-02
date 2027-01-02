// Walks through all of the metro that is built: every room, platform and flight of stairs can be reached on foot from the street, nobody falls out of
// it, and the player gets from the street at one station to the street at the next. Also counts what each piece costs, keeps people out of the openings,
// and finds things without a solid and ground or water over the stairs.
//   run_game_test.sh tools/test_metro_walk.cpp --dev -- [north|south|people|cost|open]
// all-tests-shards: 4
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
      const vec3 p = node[i].p, step = vec3{cosf(k * PI / 4), 0, sinf(k * PI / 4)} * (k & 1 ? GRID * 1.4142f : GRID);
      const vec3 to = p + step * (key(p + step) == key(p) ? 1.4f : 1.f);  // on the edge between two cells of the grid one step may not leave its own
      vec3 q = to, n;
      for (int j = 0; j < 3 && W.collide(q, .29f, CLIMB, 1.62f, n); j++) {}
      if (len(q - to) > .12f || W.collide(q, .28f, CLIMB, 1.62f, n) || len(flat(q - mid)) > reach) continue;
      const float y = W.ground(q.x, q.z, p.y + CLIMB + .02f).y;
      if (fabsf(y - p.y) > .3f) continue;  // an edge, or the side of a ramp. The same both ways, because paths are walked back as well
      q.y = y;
      if (q.y > -.2f && !openCut(q.x, q.z)) {  // on the street: no need to walk through all of the city
        bool near_ = false;
        for (size_t w = 0; w < wayDefs().size(); w++)
          if (map().wayBuilt[w]) near_ |= len(flat(map().world(wayDefs()[w].line, wayDefs()[w].s, wayDefs()[w].o, 0) - q)) < 3;
        if (!near_) continue;
      }
      if (seen.count(key(q))) continue;
      const vec3 by = vec3{-step.z, 0, step.x} * (.15f / len(step));  // not along the very edge of a ramp or a bench
      if (std::min(W.ground(q.x + by.x, q.z + by.z, y + CLIMB).y, W.ground(q.x - by.x, q.z - by.z, y + CLIMB).y) < y - .45f) continue;
      seen.emplace(key(q), (int)node.size());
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

static void bodies(int line, float from, float to);
// The places between s `from` and `to` of each line, starting with the first stairs there and nothing else. Two pieces that share the stairs of a
// station show together that the whole line hangs together.
static void rooms(float from, float to) {
  const Map &M = map();
  auto top = [&](int w) { return M.world(wayDefs()[w].line, wayDefs()[w].s - wayDefs()[w].down * .7f, wayDefs()[w].o, CURB); };
  for (const BuiltDef &b : builtDefs()) {
    std::vector<int> ways;
    for (size_t i = 0; i < wayDefs().size(); i++)
      if (const WayDef &w = wayDefs()[i]; M.wayBuilt[i] && w.kind != WAY_HATCH && w.line == b.line && w.s > from && w.s < to) ways.push_back((int)i);
    std::stable_sort(ways.begin(), ways.end(), [](int p, int q) { return wayDefs()[p].s < wayDefs()[q].s; });
    CHECK(!ways.empty(), "no stairs between s %.0f and %.0f", from, to);
    if (ways.empty()) continue;
    const float lo = std::max(b.s0, from), hi = std::min({b.s1, to, M.line[b.line].len}), s0 = wayDefs()[ways[0]].s;
    node.clear();
    seen.clear();
    node.push_back({top(ways[0]), -1});
    std::vector<float> stops;
    for (float s = s0; s > lo; s -= 110) stops.push_back(s);
    for (float s = s0 + 110; s < hi + 60; s += 110) stops.push_back(std::min(s, hi));
    for (float s : stops) {
      const vec3 c = M.world(b.line, s, 0, 0);
      W.stream(c, {}, true);
      flood(c, 125);
    }
    printf("  %zu places to stand\n", node.size());
    for (const Space &q : M.space) {
      const float s = (q.s0 + q.s1) / 2, f = q.floor(s);
      if (!q.built || q.line != b.line || q.kind == SP_HATCH || s < lo || s > hi) continue;
      if (q.kind == SP_STAFF && lineDefs()[q.line].form == TUBES && fabsf(q.o0) < TUBE_EDGE) continue;  // a closed cabin in the middle of a platform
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
    bodies(b.line, lo, hi);
    if (b.line == LN_A && from > 1000 && M.stop[10].def->line == LN_B)  // the transfer at 42 St
      CHECK(nearest(M.world(LN_B, M.stop[10].s, 3, MEZZ_Y), .3f) >= 0, "no way on foot from line A to line B at 42 St");
    // The player himself, down each flight of stairs and up the next.
    auto back = [&](int i) {
      std::vector<int> v;
      for (; i >= 0; i = node[i].from) v.push_back(i);
      std::reverse(v.begin(), v.end());
      return v;  // from the first stairs to there
    };
    int at_ = 0;
    for (size_t k = 1; k < ways.size(); k++) {
      const int w = ways[k], e = nearest(top(w), .3f);
      CHECK(e >= 0, "no way up to the street by stairs %d", w);
      if (e < 0) continue;
      const std::vector<int> u = back(at_), v = back(e);
      size_t same = 0;
      while (same < u.size() && same < v.size() && u[same] == v[same]) same++;
      std::vector<vec3> path;
      for (size_t i = u.size(); i-- > same;) path.push_back(node[u[i]].p);
      for (size_t i = same - 1; i < v.size(); i++) path.push_back(node[v[i]].p);
      vec3 at = path[0];
      W.stream(at, {}, true);
      player.toFoot(at, 0);
      size_t i = 0;
      float still = 0, off = 0;
      int again = 0;
      const int most = (int)(path.size() * GRID * 1.5f / 2.5f / DT) + 600;
      int t = 0;
      for (; t < most && i < path.size(); t++) {
        while (i < path.size() && len(flat(path[i] - hero.p)) < .16f) i++, still = 0;
        if (i == path.size()) break;
        const vec3 d = flat(path[i] - hero.p), was = hero.p;
        player.steerBody(norm(d), 2.5f, DT, false);
        player.walkOn(DT);
        gTime += DT;
        off = std::max(off, fabsf(hero.p.y - path[i].y));
        still += len(hero.p - was) < .002f ? DT : 0;
        if (len(flat(hero.p - at)) > 40) W.stream(at = hero.p, {}, true);
        if (still > 1 && off < .6f && again < 5) again++, i = i > 15 ? i - 15 : 0, still = 0;  // caught beside a low ramp: three metres back, and on
        if (off > 1.2f || still > 3) break;
      }
      CHECK(i == path.size(), "to stairs %d: stuck or fallen after %zu of %zu steps at %.2f %.2f %.2f, %.2f m off in height", w, i, path.size(), hero.p.x, hero.p.y, hero.p.z, off);
      if (i == path.size()) printf("  walked on to stairs %d: %.0f m in %.0f s\n", w, path.size() * GRID, t * DT);
      at_ = e;
    }
  }
}
// Wherever one can stand, nothing that is drawn may run through the body: that would be a thing without a solid.
static void bodies(int line, float from, float to) {
  static const float C = .1f, LOW = .6f, HIGH = 1.5f;
  auto cell = [](float x, float z) { return (int64_t)floorf(x / C) << 32 ^ (int64_t)(uint32_t)(int)floorf(z / C); };
  std::unordered_map<int64_t, std::vector<float>> feet;
  for (const Node &n : node)
    if (n.p.y < -4) feet[cell(n.p.x, n.p.z)].push_back(n.p.y);  // the stairs to the street have their own walls and rails close by
  std::map<std::tuple<int, int, int>, int> hit;
  for (auto &t : W.tile) {
    if (t->kind != TK_METRO || t->a != line || t->s1 < from || t->s0 > to) continue;
    Kit k;
    W.buildNear(*t, k);
    for (size_t i = 0; i + 2 < k.mesh.i.size(); i += 3) {
      const vec3 a = k.mesh.v[k.mesh.i[i]].p, u = k.mesh.v[k.mesh.i[i + 1]].p - a, v = k.mesh.v[k.mesh.i[i + 2]].p - a;
      if (a.y + std::max({0.f, u.y, v.y}) < -11.8f + LOW || a.y + std::min({0.f, u.y, v.y}) > MEZZ_Y + HIGH) continue;  // rails and sleepers are most of it
      const int n = std::max(1, (int)ceilf(std::max({len(u), len(v), len(u - v)}) / .09f));
      for (int p = 0; p <= n; p++)
        for (int q = 0; q + p <= n; q++) {
          const vec3 x = a + u * ((float)p / n) + v * ((float)q / n);
          const auto e = feet.find(cell(x.x, x.z));
          if (e == feet.end()) continue;
          for (float y : e->second)
            if (x.y > y + LOW && x.y < y + HIGH) {
              float s, o;
              if (map().locate(line, x.x, x.z, s, o)) hit[{(int)floorf(s), (int)floorf(o), (int)roundf(y)}]++;
              break;
            }
        }
    }
  }
  // The arms of a turnstile give way, one climbs through a ladder's shaft, and a lamp or a handle may brush a shoulder.
  for (auto i = hit.begin(); i != hit.end();) {
    const float s = std::get<0>(i->first) + .5f, o = std::get<1>(i->first) + .5f;
    bool fine = i->second < 110;
    for (const Space &q : map().space) {
      if (!q.built || q.line != line) continue;
      fine |= q.kind == SP_HATCH && q.holds(s, o, 1.2f);
      if (q.kind == SP_MEZZ && std::get<2>(i->first) == (int)roundf(q.ya))
        for (const Gate &g : gates(q)) fine |= fabsf(o - g.side * FARE_O) < 1.2f && s > g.s - 1 && s < g.s + GATE_N * GATE_W + 1;
    }
    i = fine ? hit.erase(i) : std::next(i);
  }
  for (auto &[w, n] : hit) printf("  through the body at s %d, o %d, floor %d: %d points\n", std::get<0>(w), std::get<1>(w), std::get<2>(w), n);
  CHECK(hit.empty(), "one can walk through things at %zu places", hit.size());
}
// Nothing may lie over the stairs: no lawn, no street, and not the sheet of water that runs on below the land.
static void open() {
  const Map &M = map();
  for (auto &t : W.tile) {
    if (t->kind == TK_METRO) continue;
    std::vector<size_t> ways;
    for (size_t w = 0; w < wayDefs().size(); w++) {
      const vec3 p = M.world(wayDefs()[w].line, wayDefs()[w].s, wayDefs()[w].o, 0);
      if (M.wayBuilt[w] && wayDefs()[w].kind != WAY_HATCH && p.x > t->x0 - 8 && p.x < t->x1 + 8 && p.z > t->z0 - 8 && p.z < t->z1 + 8) ways.push_back(w);
    }
    if (ways.empty()) continue;
    Kit k;
    if (t->kind == TK_WATER) W.buildFar(*t, k);
    else W.buildNear(*t, k);
    for (size_t w : ways) {
      const WayDef &d = wayDefs()[w];
      int over = 0;
      for (float u = .3f; u < (t->kind == TK_WATER ? WAY_RUN : WAY_OPEN - .1f); u += .5f)
        for (float e : {-.8f, 0.f, .8f}) {
          const vec3 p = M.world(d.line, d.s + d.down * u, d.o + e, 0);
          for (size_t i = 0; i + 2 < k.mesh.i.size(); i += 3) {
            const vec3 a = k.mesh.v[k.mesh.i[i]].p, b = k.mesh.v[k.mesh.i[i + 1]].p, c = k.mesh.v[k.mesh.i[i + 2]].p;
            if (std::min({a.y, b.y, c.y}) > CURB + .1f || std::max({a.y, b.y, c.y}) < MEZZ_Y) continue;
            if (std::min({a.x, b.x, c.x}) > p.x || std::max({a.x, b.x, c.x}) < p.x || std::min({a.z, b.z, c.z}) > p.z || std::max({a.z, b.z, c.z}) < p.z) continue;
            auto turn = [&](vec3 q, vec3 r) { return (r.x - q.x) * (p.z - q.z) - (r.z - q.z) * (p.x - q.x); };
            const float x = turn(a, b), y = turn(b, c), z = turn(c, a);
            over += (x > 0 && y > 0 && z > 0) || (x < 0 && y < 0 && z < 0);
          }
        }
      CHECK(!over, "way %zu: something of tile kind %d lies over the stairs at %d points", w, (int)t->kind, over);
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
    // Once in a while the crowd shoves somebody down the steps, who then walks up again.
    int in = 0, people_ = 0, near_ = 0;
    std::vector<int> who;  // he takes some seconds for it, so people count and not looks
    for (int t = 0; t < 120 * 40; t++) {
      gTime += DT;
      life.step(DT, me, {}, false);
      if (t % 60) continue;
      for (const auto &n : life.npc)
        if (n.on) {
          people_++;
          near_ += len(flat(n.p - me)) < 16;
          if (fabsf(n.p.y - CURB) < 7 && openPavement(n.p.x, n.p.z)) {
            if (std::find(who.begin(), who.end(), n.id) == who.end()) who.push_back(n.id);
            if (in++ < 8) printf("  somebody at %.1f %.2f %.1f, mode %d, act %d, link %d, site %d, slide %.1f\n", n.p.x, n.p.y, n.p.z, (int)n.mode, (int)n.act, n.link, n.site, len(n.slide));
          }
        }
    }
    CHECK(near_ > 20 || d.kind == WAY_HOUSE, "way %zu: nobody about (%d)", w, near_);
    CHECK(who.size() <= 1 && in <= 15, "way %zu: %zu people stood on the open stairs as if there were a pavement, for %d s", w, who.size(), in);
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
      CHECK(tn <= 75000 && tf <= 6000 && n.sol.size() <= 360 && n.lights.size() <= 44, "too much at s %.0f", t->s0);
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
  int shard = 0;
  sscanf(part.c_str(), "%d/4", &shard);
  auto want = [&](const char *n, int k) { return part == n || k == shard || part.empty(); };
  gStory = false;
  gLinuxNoAudio = true;
  linux_host::initLinuxFonts("");
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(320, 180);
  assert(ok);
  gGlesCaps.init();
  game.init();
  if (want("cost", 1)) cost();
  if (want("open", 1)) open();
  if (want("north", 2)) rooms(-1, 2030);
  if (want("south", 3)) rooms(1990, 1e9f);
  if (want("people", 4)) people();
  printf(bad ? "metro walk: %d problems\n" : "metro walk: all good\n", bad);
  fflush(stdout);
  if (bad) _exit(1);
  return 0;
}
