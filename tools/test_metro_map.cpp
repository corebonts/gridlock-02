// The metro map fits together and fits under the city: no two rooms in the same rock, every platform can be walked to from the street, stairs come up on
// free pavement. Run from the repository root with
//   ./tools/run_game_test.sh tools/test_metro_map.cpp --dev                  (everything)
//   ./tools/run_game_test.sh tools/test_metro_map.cpp --dev -- map           (only the map itself, no city)
//   ./tools/run_game_test.sh tools/test_metro_map.cpp --dev -- suggest       (prints free places for stairs and hatches)
//   linux/build/tests/test_metro_map-dev draw [X Z R] > map.svg              (the whole network, or what lies around a point)
//   linux/build/tests/test_metro_map-dev ground X Z                          (heights of what is solid there)
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>
#include <map>
#include <set>

using namespace metro;
static int bad = 0;
static void fail(const std::string &s) {
  if (++bad <= 60) printf("FAIL %s\n", s.c_str());
}
static std::string nameOf(int i) {
  const Space &q = metro::map().space[i];
  return fmt("%s #%d (line %s, s %.0f..%.0f, o %.1f..%.1f%s%s)", SP_NAME[q.kind], i, lineDefs()[q.line].letter, q.s0, q.s1, q.o0, q.o1, q.name ? ", " : "", q.name ? q.name : "");
}
static bool tracks(int k) { return k == SP_TUNNEL || k == SP_YARD; }
// Rooms that may share a piece of space: stairs cut through what they join, and passages run into halls and into each other.
static bool mayMeet(int a, int b) {
  auto hall = [](int k) { return k == SP_MEZZ || k == SP_PASSAGE; };
  auto one = [&](int p, int q) {
    return (climbs(p) && p != SP_HATCH && (hall(q) || (q == SP_PLATFORM && p != SP_ENTRANCE))) || (p == SP_HATCH && q == SP_GALLERY) || (p == SP_STAFF && q == SP_PLATFORM);
  };
  return one(a, b) || one(b, a) || (hall(a) && hall(b));
}
static float top(const Space &q, float s) { return q.floor(s) + q.h; }
static float bottom(const Space &q, float s) { return q.floor(s) - (tracks(q.kind) ? BED : 0); }

// Every place of space i on a grid, as (s, o, world).
template <class F>
static void grid(const Space &q, float step, F &&f) {
  const int n = std::max(1, (int)ceilf((q.s1 - q.s0) / step)), m = std::max(1, (int)ceilf((q.o1 - q.o0) / step));
  for (int i = 0; i <= n; i++)
    for (int j = 0; j <= m; j++) {
      const float s = lerp(q.s0, q.s1, (float)i / n), o = lerp(q.o0, q.o1, (float)j / m);
      f(s, o, metro::map().world(q.line, s, o, 0));
    }
}

static std::vector<std::vector<int>> walk, crawl;  // who can be walked to from where; crawl: also down onto the tracks and back
static void checkMap() {
  const Map &M = metro::map();
  const int n = (int)M.space.size();
  for (size_t i = 0; i < M.stop.size(); i++) {
    const Stop &t = M.stop[i];
    if (t.s < 0) {
      fail(fmt("stop %zu is not on its line", i));
      continue;
    }
    const Frame a = M.frame(t.def->line, t.s - PLAT), b = M.frame(t.def->line, t.s + PLAT);
    if (t.s - PLAT < 0 || t.s + PLAT > M.line[t.def->line].len) fail(fmt("the platform of stop %zu runs off the line", i));
    if (dot(a.d, b.d) < .99999f || fabsf(a.p.y - b.p.y) > .01f) fail(fmt("the platform of stop %zu is not straight and level", i));
    printf("  %-2s %-14s %-20s s %6.1f  at %7.1f %7.1f\n", lineDefs()[t.def->line].letter, t.def->name, t.def->sub, t.s, t.def->at.x, t.def->at.y);
  }
  for (auto &l : M.line) {
    if (l.def->form == WALK) continue;
    for (auto &k : l.def->knot)
      if (k.r > 0 && k.r < 120) fail("a curve too tight for a car of 18 m");
    for (size_t i = 1; i < l.p.size(); i++)
      if (fabsf(l.p[i].y - l.p[i - 1].y) > .041f * (l.d[i] - l.d[i - 1])) {
        fail("a slope steeper than 4%");
        break;
      }
  }
  // ---- who meets whom
  walk.assign(n, {});
  crawl.assign(n, {});
  auto join = [&](int i, int j, float fi, float fj) {
    const Space &a = M.space[i], &b = M.space[j];
    const float d = fabsf(fi - fj);
    const bool t = tracks(a.kind) || tracks(b.kind);
    if (!t && d < .25f) walk[i].push_back(j), walk[j].push_back(i);
    if (d < .25f || (t && d < 1.3f)) crawl[i].push_back(j), crawl[j].push_back(i);
  };
  for (int i = 0; i < n; i++)
    for (int j = i + 1; j < n; j++) {
      const Space &a = M.space[i], &b = M.space[j];
      if (a.line == b.line) {
        const float s0 = std::max(a.s0, b.s0), s1 = std::min(a.s1, b.s1), o0 = std::max(a.o0, b.o0), o1 = std::min(a.o1, b.o1);
        if (s1 < s0 - .05f || o1 < o0 - .05f) continue;
        if (s1 > s0 + .05f && o1 > o0 + .05f) {
          for (int k = 0; k <= 8; k++) {
            const float s = lerp(s0, s1, k / 8.f), gap = std::max(bottom(a, s) - top(b, s), bottom(b, s) - top(a, s));
            if (gap < .04f ? !mayMeet(a.kind, b.kind) : gap < .3f && !climbs(a.kind) && !climbs(b.kind)) {
              fail(fmt("%s and %s: %.2f m of rock between them", nameOf(i).c_str(), nameOf(j).c_str(), gap));
              break;
            }
          }
        }
        if (o1 > o0 + .5f || s1 > s0 + .5f)  // a side they have in common, wide enough for a door
          for (float s : {s0, s1}) {
            const float fa = a.floor(s), fb = b.floor(s);
            if (fabsf(fa - fb) < .25f || tracks(a.kind) || tracks(b.kind)) {
              join(i, j, fa, fb);
              break;
            }
          }
      } else {
        bool met = false, hit = false;
        float least = 9;
        if (len(flat(M.world(a.line, (a.s0 + a.s1) / 2, 0, 0) - M.world(b.line, (b.s0 + b.s1) / 2, 0, 0))) > (a.s1 - a.s0 + b.s1 - b.s0) / 2 + 30) continue;
        grid(a, 1, [&](float s, float, vec3 p) {
          float t, o;
          if (!M.locate(b.line, p.x, p.z, t, o) || !b.holds(t, o)) return;
          least = std::min(least, std::max(bottom(a, s) - top(b, t), bottom(b, t) - top(a, s)));
          hit = true;
          if (!met && fabsf(a.floor(s) - b.floor(t)) < .25f) met = true, join(i, j, a.floor(s), b.floor(t));
        });
        if (hit && least < .3f && !mayMeet(a.kind, b.kind)) fail(fmt("%s and %s: %.2f m of rock between them", nameOf(i).c_str(), nameOf(j).c_str(), least));
      }
    }
  auto reach = [&](const std::vector<std::vector<int>> &g, std::vector<int> from) {
    std::set<int> seen(from.begin(), from.end());
    while (!from.empty()) {
      const int i = from.back();
      from.pop_back();
      for (int j : g[i])
        if (seen.insert(j).second) from.push_back(j);
    }
    return seen;
  };
  // ---- stairs from the street end on a floor, not over the well of the next stairs
  for (int i = 0; i < n; i++)
    for (int j = 0; j < n; j++) {
      const Space &a = M.space[i], &b = M.space[j];
      if (a.kind != SP_ENTRANCE || (b.kind != SP_STAIR && b.kind != SP_ESCALATOR) || a.line != b.line) continue;
      const bool down = a.ya > a.yb;
      if (a.s0 - (down ? 0 : 1.4f) < b.s1 && a.s1 + (down ? 1.4f : 0) > b.s0 && a.o0 < b.o1 && a.o1 > b.o0) fail(nameOf(i) + " ends over " + nameOf(j));
    }
  // ---- from the street to every platform of the same station, and from the platforms into every last room
  std::map<int, int> ways;
  std::vector<int> street;
  for (int i = 0; i < n; i++)
    if (M.space[i].kind == SP_ENTRANCE) {
      const WayDef &w = wayDefs()[M.space[i].way];
      ways[w.hub]++;
      street.push_back(i);
      const auto r = reach(walk, {i});
      for (int j = 0; j < n; j++) {
        const Space &q = M.space[j];
        if (q.kind == SP_PLATFORM && stopDefs()[q.stop].hub == w.hub && !r.count(j)) fail(fmt("no way from %s to %s", nameOf(i).c_str(), nameOf(j).c_str()));
      }
    }
  for (auto &d : stopDefs())
    if (!(d.flags & ST_CLOSED) && ways[d.hub] < 2) fail(fmt("%s, %s has %d ways in, and needs 2", d.name, d.sub, ways[d.hub]));
  for (size_t l = 0; l < M.line.size(); l++) {
    std::vector<int> from;
    for (int i = 0; i < n; i++)
      if (M.space[i].line == (int)l && (M.space[i].kind == SP_PLATFORM || lineDefs()[l].form == WALK)) from.push_back(i);
    const auto r = reach(crawl, from);
    for (int i = 0; i < n; i++)
      if (M.space[i].line == (int)l && !r.count(i)) fail("nobody can get into " + nameOf(i));
  }
  // ---- under the land, and clear of the road tunnel
  for (int i = 0; i < n; i++) {
    const Space &q = M.space[i];
    bool told = false;
    grid(q, 3, [&](float s, float o, vec3 p) {
      if (told) return;
      const float land = inRiver(p.x, p.z) ? RIVERBED : terrainY(p.x, p.z);
      if (!climbs(q.kind) && top(q, s) > land - 1.2f) told = true, fail(fmt("%s comes out of the ground at %.0f %.0f (land %.1f)", nameOf(i).c_str(), p.x, p.z, land));
      for (float y = bottom(q, s) - 1; y < top(q, s) + 1 && !told; y += 1)
        if (inUnderRiverTunnel({p.x, y, p.z})) told = true, fail(nameOf(i) + " runs into the Palisade Tunnel");
      float t, u;
      if (!told && (!M.locate(q.line, p.x, p.z, t, u) || fabsf(t - s) > .6f || fabsf(u - o) > .1f)) told = true, fail(fmt("%s: s %.1f o %.1f comes back as s %.1f o %.1f", nameOf(i).c_str(), s, o, t, u));
    });
    const float s = (q.s0 + q.s1) / 2;
    if (!M.at(M.world(q.line, s, (q.o0 + q.o1) / 2, std::min(q.floor(s) + .5f, 0.f)))) fail("at() does not find " + nameOf(i));
  }
  if (M.at({440, 1, 100}) || M.at({-100, -11, -100}) || M.at({440, 30, 200})) fail("at() finds rooms in the street or in the rock");
  printf("  %zu lines, %zu stops, %d rooms, %zu ways in\n", M.line.size(), M.stop.size(), n, wayDefs().size());
}

// ---- the street above ----------------------------------------------------------
struct Sheet {
  std::vector<Solid> sol;
  std::vector<std::pair<vec3, int>> prop;  // that nobody moves out of the way of a staircase
};
static std::vector<Sheet> sheets;
static void city() {
  const Map &M = metro::map();
  std::vector<int> need;
  for (size_t i = 0; i < W.tile.size(); i++) {
    const Tile &t = *W.tile[i];
    if (t.kind == TK_WATER || t.kind == TK_JERSEY || t.kind == TK_AIRFIELD) continue;
    bool on = false;
    for (auto &l : M.line)
      for (vec3 p : l.p) on |= t.dist(p) < 20;
    if (on) need.push_back((int)i);
  }
  sheets.resize(need.size());
  std::mutex mx;
  World::parallel((int)need.size(), [&](int i) {
    const Tile &t = *W.tile[need[i]];
    Kit k;
    World::buildNear(t, k);
    Sheet &o = sheets[i];
    std::vector<Kit::Item> mine;
    if (t.kind == TK_BLOCK)
      if (const Block &b = gMap.block[t.a]; true) mine = Kit::furnish(b, b.special == BK_CITY ? Kit::plan(b) : std::vector<Kit::Lot>()).item;
    for (auto &s : k.sol) {
      bool stairs = false;  // today's painted stairs make room for real ones
      for (auto &q : mine) stairs |= q.kind == PR_COUNT /* Kit::IT_SUBWAY */ && len(flat(q.p - vec3{s.cx, 0, s.cz})) < 3.2f && s.yb < 1.3f && s.yb > .5f;
      if (!stairs) o.sol.push_back(s);
    }
    for (auto &q : k.props) {
      bool moves = false;
      for (auto &m : mine) moves |= m.kind == q.kind && len(flat(m.p - q.p)) < .05f;
      if (!moves) o.prop.push_back({q.p, q.kind});
    }
    for (auto &v : k.mesh.v)
      if (v.p.y < -.5f)
        if (const Space *q = M.at(v.p, .3f); q && !climbs(q->kind)) {
          std::lock_guard<std::mutex> l(mx);
          fail(fmt("the city reaches down into %s at %.1f %.1f %.1f", nameOf((int)(q - M.space.data())).c_str(), v.p.x, v.p.y, v.p.z));
          break;
        }
  });
}
static std::vector<std::pair<vec3, std::string>> marks;
static void findMarks() {
  for (auto &d : DEF) marks.push_back({d.at, d.name});
  for (auto &p : PICKS) marks.push_back({p.p, "a pickup"});
  for (auto &h : HOMES) marks.push_back({h.p, h.name});
  for (auto &b : SPRAY) marks.push_back({b.p, b.name});
  for (auto &b : APOTH) marks.push_back({b.p, b.name});
}
// What is wrong with a way in, or nothing. It needs pavement under all of it, nothing in it, and room to walk past on the side of the houses.
static std::string trouble(const WayDef &w) {
  const Map &M = metro::map();
  const bool lid = w.kind == WAY_HATCH, house = w.kind == WAY_HOUSE;
  const float hw = lid ? HATCH_HW : house ? HOUSE_HW : WAY_HW + .22f, a = lid ? 0 : house ? HOUSE_0 - .5f : -1.4f, b = lid ? HATCH_L : house ? HOUSE_1 : WAY_OPEN + .25f, side = w.o < 0 ? -1.f : 1.f, past = lid ? 0 : 1.5f;
  const int n = (int)ceilf((b - a) / .35f), m = (int)ceilf((hw * 2 + past) / .35f);
  for (auto &k : marks)
    if (float s, o; M.locate(w.line, k.first.x, k.first.z, s, o, 20)) {
      const float u = (s - w.s) * w.down;
      if (u > a - 1.3f && u < b + 1.3f && fabsf(o - w.o) < hw + 1.3f) return "in the way of " + k.second;
    }
  const vec3 mid = M.world(w.line, w.s + w.down * (a + b) / 2, w.o, 0);
  for (auto &q : sheets)
    for (auto &p : q.prop)
      if (len(flat(p.first - mid)) < 6)
        if (float s, o; M.locate(w.line, p.first.x, p.first.z, s, o)) {
          const float u = (s - w.s) * w.down;
          if (u > a - .3f && u < b + .3f && fabsf(o - w.o) < hw + .3f) return fmt("a %s stands in it", PROPS[p.second].name);
        }
  std::vector<const Solid *> by;
  for (auto &q : sheets)
    for (auto &s : q.sol)
      if (const vec2 r = s.reach(); fabsf(s.cx - mid.x) < r.x + 6 && fabsf(s.cz - mid.z) < r.y + 6) by.push_back(&s);
  if (house) {  // level ground, and the sea not too near
    if (fabsf(terrainY(mid.x, mid.z)) > .1f || mid.x < westShoreX(mid.z) + 12 || mid.x > eastShoreX(mid.z) - 12 || mid.z > stZ(ST_POINT) - 12) return "no level ground";
    const int d = districtAt({mid.x, 1, mid.z});
    if (d != DS_BATTERY && d != DS_NORTHWOOD && d != DS_PARK) return "not a park";
    for (auto &c : coastalWays())
      for (vec2 q : c.p)
        if (len(q - vec2{mid.x, mid.z}) < c.w * .5f + 3.6f) return "a path runs here";
  }
  for (int i = 0; i <= n; i++)
    for (int j = 0; j <= m; j++) {
      const float u = lerp(a, b, (float)i / n), v = lerp(-hw, hw + past, (float)j / m);
      const vec3 p = M.world(w.line, w.s + w.down * u, w.o + side * v, 0);
      bool paved = house;
      for (const Solid *s : by) {
        float x, z;
        if (!s->local(p.x, p.z, x, z)) continue;
        if (s->t == SOL_WEDGE && s->yb < CURB + .02f) {
          if (v <= hw) return "a lowered kerb";
          continue;
        }
        const float y = s->top(x);
        if (fabsf(y - CURB) < .012f) paved = true;
        else if (y > CURB + .05f && s->y0 < 2.5f) return v > hw ? "no room to walk past" : "something stands there";
      }
      if (!paved) return "no pavement";
    }
  return "";
}
static void checkWays() {
  std::vector<std::string> out(wayDefs().size());
  World::parallel((int)out.size(), [&](int i) { out[i] = trouble(wayDefs()[i]); });
  for (size_t i = 0; i < out.size(); i++) {
    const WayDef &w = wayDefs()[i];
    const vec3 p = metro::map().world(w.line, w.s, w.o, 0);
    for (const Space &h : metro::map().space)  // whoever comes down needs room in front of the last step
      if (const float foot = w.s + w.down * WAY_RUN; w.kind != WAY_HATCH && h.kind == SP_MEZZ && h.line == w.line && foot > h.s0 - 2 && foot < h.s1 + 2)
        if (const float left = w.down > 0 ? h.s1 - foot : foot - h.s0; left < 1.5f) fail(fmt("way %zu (line %s) ends %.1f m before the wall of the hall", i, lineDefs()[w.line].letter, left));
    if (!out[i].empty()) fail(fmt("way %zu (line %s, %.1f %.1f): %s", i, lineDefs()[w.line].letter, p.x, p.z, out[i].c_str()));
    if (w.kind != WAY_HATCH) {
      vec3 in = metro::map().world(w.line, w.s + w.down * 2.f, w.o, 0), off = metro::map().world(w.line, w.s - w.down * 1.f, w.o, 0);
      if (!metro::map().openCut(in.x, in.z) || metro::map().openCut(off.x, off.z)) fail(fmt("way %zu: openCut() is wrong", i));
    }
  }
}
static void suggest() {
  const Map &M = metro::map();
  struct Job {
    int line, hub;
    float s0, s1;
    WayKind kind;
    std::string title;
  };
  std::vector<Job> jobs;
  for (auto &q : M.space) {
    if (q.kind == SP_MEZZ) {
      const int hub = q.stop >= 0 ? stopDefs()[q.stop].hub : stopDefs()[5].hub;
      for (int h = 0; h < 2; h++) jobs.push_back({q.line, hub, h ? (q.s0 + q.s1) / 2 : q.s0, h ? q.s1 : (q.s0 + q.s1) / 2, WAY_STAIRS, q.name ? q.name : "hall"});
    }
    if (q.kind == SP_GALLERY && lineDefs()[q.line].form == BOX)
      for (float s = q.s0 + 60; s < q.s1 - 40; s += 280) jobs.push_back({q.line, -1, s - 60, s + 60, WAY_HATCH, "exit"});
  }
  std::vector<std::string> out(jobs.size());
  World::parallel((int)jobs.size(), [&](int i) {
    const Job &q = jobs[i];
    std::map<std::string, int> why;
    for (float side : {1.f, -1.f}) {
      if (q.kind == WAY_HATCH && side < 0) break;
      // Nearest to a street corner first, as real ones are.
      auto corner = [&](float s) {
        const vec3 p = M.world(q.line, s, 0, 0);
        const bool ns = fabsf(M.frame(q.line, s).d.z) > .7f;
        return q.kind == WAY_HATCH ? fabsf(s - (q.s0 + q.s1) / 2) : fabsf(remainderf(ns ? p.z : p.x - AV_X0, ns ? ST_P : AV_P));
      };
      std::vector<float> at;
      for (float s = ceilf(q.s0 * 2) / 2; s <= q.s1; s += .5f) at.push_back(s);
      std::stable_sort(at.begin(), at.end(), [&](float a, float b) { return corner(a) < corner(b); });
      bool got = false;
      for (WayKind kind : {q.kind, q.kind == WAY_STAIRS ? WAY_HOUSE : q.kind})
        for (float s : at)
          for (int down : {1, -1})
            for (float o = q.kind == WAY_HATCH ? GAL_0 + HATCH_HW : 8.3f; o <= (q.kind == WAY_HATCH ? GAL_1 - HATCH_HW : MEZZ_HW - WAY_HW) + .01f && !got; o += .1f) {
              const WayDef w{q.line, q.hub, s, roundf(o * side * 100) / 100, down, kind};
              const float end = s + down * (q.kind == WAY_HATCH ? HATCH_L : WAY_RUN), a = std::min(s, end), b = std::max(s, end);
              bool in = false, cut = false;  // stairs come down inside of a hall, a hatch beside everything that lies above the gallery
              for (auto &h : M.space) {
                if (h.line != q.line) continue;
                in |= h.kind == (q.kind == WAY_HATCH ? SP_GALLERY : SP_MEZZ) && a >= h.s0 && b <= h.s1 && (q.kind != WAY_HATCH || fabsf(h.floor(a) - M.frame(h.line, a).p.y) < .1f);  // not where the gallery is raised beside a platform
                cut |= q.kind == WAY_HATCH && h.kind == SP_MEZZ && a < h.s1 + 2 && b > h.s0 - 2;
                cut |= q.kind != WAY_HATCH && (h.kind == SP_STAIR || h.kind == SP_ESCALATOR) && a - (down < 0 ? 1.4f : 0) < h.s1 && b + (down > 0 ? 1.4f : 0) > h.s0 && w.o - WAY_HW < h.o1 && w.o + WAY_HW > h.o0;
              }
              if (!in || cut) continue;
              const std::string t = trouble(w);
              if (!t.empty()) {
                why[t]++;
                continue;
              }
              const vec3 p = M.world(w.line, w.s, w.o, 0);
              out[i] += fmt("{%d, %d, %.1ff, %.2ff, %d, %s},  // %s, %.0f %.0f\n", w.line, w.hub, w.s, w.o, w.down, w.kind == WAY_HATCH ? "WAY_HATCH" : w.kind == WAY_HOUSE ? "WAY_HOUSE" : "WAY_STAIRS", q.title.c_str(), p.x, p.z);
              got = true;
            }
      if (!got) {
        out[i] += fmt("// nothing free: %s line %s s %.0f..%.0f side %+.0f:", q.title.c_str(), lineDefs()[q.line].letter, q.s0, q.s1, side);
        for (auto &w : why) out[i] += fmt(" %s (%d)", w.first.c_str(), w.second);
        out[i] += "\n";
      }
    }
  });
  for (auto &s : out) fputs(s.c_str(), stdout);
}

// The rooms around a point as a picture (SVG), north up, seen from above. No radius: the whole network.
static void draw(float x, float z, float r) {
  static const char *col[SPACE_N] = {"#5b6470", "#e9c46a", "#8ecae6", "#a9d6e5", "#e76f51", "#e76f51", "#d62828", "#2a9d8f", "#9aa0a6", "#c3c7cb",
                                  "#b5838d", "#457b9d", "#bc6c25", "#9b5de5", "#90be6d", "#90be6d", "#ff70a6", "#6d597a"};
  const Map &M = metro::map();
  const float x0 = x - r, z0 = z - r, w = r * 2;
  printf("<svg xmlns='http://www.w3.org/2000/svg' viewBox='%.0f %.0f %.0f %.0f' width='1400' height='1400' font-family='sans-serif'>\n", x0, z0, w, w);
  printf("<rect x='%.0f' y='%.0f' width='%.0f' height='%.0f' fill='#a8c5d6'/>\n<path fill='#f3efe6' d='M", x0, z0, w, w);
  std::string e;
  for (float q = stZ(ST_TIP); q <= stZ(ST_POINT); q += 12) printf("%.0f %.0f ", westShoreX(q), q), e = fmt("%.0f %.0f ", eastShoreX(q), q) + e;
  printf("%sZ'/>\n", e.c_str());
  for (auto &b : gMap.block)
    for (auto &p : b.pad) {
      printf("<polygon fill='%s' points='", b.special == BK_PARK ? "#cfe3bf" : b.special == BK_CITY ? "#e2dccf" : "#d3c6ae");
      for (vec2 q : p) printf("%.1f,%.1f ", q.x, q.y);
      puts("'/>");
    }
  auto shape = [&](const Space &q) {
    printf("<polygon fill='%s' fill-opacity='%.2f' stroke='#222' stroke-width='%.2f' points='", col[q.kind], q.kind == SP_MEZZ || q.kind == SP_PASSAGE ? .45f : .9f, r < 300 ? .15f : 0.f);
    const int n = std::max(1, (int)((q.s1 - q.s0) / 6));
    for (int k = 0; k <= n; k++) {
      const vec3 p = M.world(q.line, lerp(q.s0, q.s1, (float)k / n), q.o0, 0);
      printf("%.1f,%.1f ", p.x, p.z);
    }
    for (int k = n; k >= 0; k--) {
      const vec3 p = M.world(q.line, lerp(q.s0, q.s1, (float)k / n), q.o1, 0);
      printf("%.1f,%.1f ", p.x, p.z);
    }
    printf("'><title>%s</title></polygon>\n", SP_NAME[q.kind]);
  };
  if (r < 900)
    for (int pass = 0; pass < 3; pass++)
      for (auto &q : M.space)
        if ((q.kind == SP_MEZZ || q.kind == SP_PASSAGE ? 1 : climbs(q.kind) ? 2 : 0) == pass) shape(q);
  const float big = r / 50;
  for (auto &l : M.line) {
    if (r >= 900) {
      printf("<polyline fill='none' stroke='#%06x' stroke-width='%.1f' points='", l.def->col, l.def->form == WALK ? 10.f : 26.f);
      for (vec3 p : l.p) printf("%.1f,%.1f ", p.x, p.z);
      puts("'/>");
    }
  }
  for (auto &t : M.stop) {
    const vec3 p = M.world(t.def->line, t.s, 0, 0);
    if (fabsf(p.x - x) > r || fabsf(p.z - z) > r) continue;
    if (r >= 900) printf("<circle cx='%.0f' cy='%.0f' r='24' fill='%s' stroke='#111' stroke-width='9'/>\n", p.x, p.z, t.def->flags & ST_CLOSED ? "#888" : "#fff");
    for (int front = 0; front < 2; front++)  // the white edge first: not every viewer knows paint-order
      printf("<text x='%.0f' y='%.0f' font-size='%.1f' font-weight='bold' fill='%s' stroke='%s' stroke-width='%.1f'>%s %s</text>\n", p.x + (r >= 900 ? 42 : 16), p.z + big * (t.def->line == LN_B ? 1.4f : .35f), big,
             front ? "#111" : "#fff", front ? "none" : "#fff", big * .2f, lineDefs()[t.def->line].letter, t.def->name);
  }
  puts("</svg>");
}

int main(int argc, char **argv) {
  metro::builtDefs().clear();  // the plan against the city as it is without a metro: what is built would be in its own way
  setvbuf(stdout, nullptr, _IOLBF, 0);
  const std::string what = argc > 1 ? argv[1] : "";
  if (what == "draw") {
    gMap.build();
    const bool all = argc < 5;
    draw(all ? 700 : (float)atof(argv[2]), all ? -110 : (float)atof(argv[3]), all ? 2350 : (float)atof(argv[4]));
    fflush(stdout);
    _exit(0);
  }
  if (what != "suggest" && what != "ground") checkMap();
  if (what != "map") {
    gStory = false;
    gLinuxNoAudio = true;
    linux_host::initLinuxFonts("");
    linux_host::HeadlessEgl egl;
    const bool ok = egl.init(320, 180);
    assert(ok);
    gGlesCaps.init();
    game.init();
    findMarks();
    city();
    if (what == "ground") {  // heights of what is solid around a point: ground X Z
      const float x = (float)atof(argv[2]), z = (float)atof(argv[3]);
      W.stream({x, 1, z}, {}, true);
      for (float b = z - 56; b <= z + 56; b += 4) {
        printf("%6.0f ", b);
        for (float a = x - 64; a <= x + 64; a += 8) printf("%6.2f", W.ground(a, b, 3).y);
        puts("");
      }
      fflush(stdout);
      _exit(0);
    }
    if (what == "suggest") {
      suggest();
      fflush(stdout);
      _exit(0);
    }
    checkWays();
  }
  printf(bad ? "metro map: %d problems\n" : "metro map: all good\n", bad);
  fflush(stdout);
  if (bad) _exit(1);
  return 0;
}
