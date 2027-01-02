#pragma once
// ============================================================================
//  4b. THE METRO MAP
//      Lines, stations, entrances and every room below the street, as plain data. The only place with metro coordinates: what draws it, what is
//      solid, the trains, the big map and the tests all read it from here. How to extend it: docs/METRO.md.
//
//      A place on a line is (s, o): s metres along it, o metres to the right of its middle, looking the way s grows.
//      Heights are absolute, like everywhere else (street = 0).
// ============================================================================
namespace metro {
// ---- what is written by hand -------------------------------------------------
// BOX: two tracks side by side in a shallow box. TUBES: two deep round tubes with the platform between them. WALK: a passage for people, no tracks.
enum Form { BOX, TUBES, WALK };
// Lines and stops are saved and shown by their number: add at the end, never reorder or remove.
enum LineId { LN_A, LN_B, LN_C, LN_HERALD, LN_N };

struct Knot {
  vec2 p;
  float r, y;
};  // a corner of the line on the map, the radius it is rounded with, and the height of the rails there
struct LineDef {
  const char *letter, *name;
  unsigned col;
  Form form;
  std::vector<Knot> knot;
};
static const float DEEP = -19, SHALLOW = -11.5f, MEZZ_Y = -6.4f, MEZZ_H = 3.f;
inline const std::vector<LineDef> &lineDefs() {
  static const std::vector<LineDef> v = {
      {"A", "BROADWAY LOCAL", 0xe0a21a, BOX,
       {{{616, -2085}, 0, SHALLOW}, {{616, -1650}, 150, SHALLOW}, {{264, -1330}, 150, SHALLOW}, {BWAY_A, 300, SHALLOW}, {BWAY_B, 300, SHALLOW}, {{616, 2034}, 0, SHALLOW}}},
      {"B", "42 ST CROSSTOWN", 0x7a3a9a, TUBES, {{{-412, 380}, 0, DEEP}, {{1822, 380}, 0, DEEP}}},
      {"C", "LEXINGTON", 0x2f7a4a, BOX, {{{1320, -1700}, 0, SHALLOW}, {{1320, 1618}, 0, SHALLOW}}},
      {"", "HERALD PASSAGE", 0x8a8a84, WALK, {{{614, 988}, 0, MEZZ_Y}, {{296, 988}, 0, MEZZ_Y}}},
  };
  return v;
}

enum StopFlag { ST_TERMINAL = 1, ST_CLOSED = 2 };  // CLOSED: trains pass through, nobody gets in from the street
// Stops with the same hub are one station: a fare once paid is good for all of it.
enum Look { LK_MOSAIC, LK_ARTS, LK_CIRCLE, LK_THEATER, LK_TIMES, LK_HERALD, LK_GHOST, LK_BRICK, LK_FERRY, LK_CONCRETE, LK_VAULT, LK_QUIET, LK_CREAM };
struct StopDef {
  const char *name, *sub;
  int line;
  vec2 at;      // the middle of its platforms
  float mezz;   // half the length of its mezzanine
  int hub, flags;
  Look look;
};
static const float PLAT = 40;  // half the length of every platform: a train of four cars is 74 m
inline const std::vector<StopDef> &stopDefs() {
  static const std::vector<StopDef> v = {
      {"70 St", "HAMILTON HEIGHTS", LN_A, {616, -1780}, 30, 0, ST_TERMINAL, LK_MOSAIC},
      {"63 St", "LINCOLN ARTS", LN_A, {264, -1212}, 30, 1, 0, LK_ARTS},
      {"59 St", "COLUMBUS CIRCLE", LN_A, {bwayX(-836), -836}, 42.5f, 2, 0, LK_CIRCLE},
      {"50 St", "THEATER DISTRICT", LN_A, {bwayX(-228), -228}, 30, 3, 0, LK_THEATER},
      {"42 St", "TIMES SQUARE", LN_A, {bwayX(270), 270}, 40, 4, 0, LK_TIMES},
      {"34 St", "HERALD SQUARE", LN_A, {bwayX(900), 900}, 40, 5, 0, LK_HERALD},
      {"30 St", "FUR MARKET", LN_A, {616, 1292}, 0, 6, ST_CLOSED, LK_GHOST},
      {"25 St", "SOUTH VILLAGE", LN_A, {616, 1634}, 30, 7, 0, LK_BRICK},
      {"Battery Point", "FERRIES * PROMENADE", LN_A, {616, 1985}, 30, 8, ST_TERMINAL, LK_FERRY},
      {"12 Av", "HUDSON PIERS", LN_B, {-352, 380}, 40, 9, ST_TERMINAL, LK_CONCRETE},
      {"42 St", "TIMES SQUARE", LN_B, {420, 380}, 40, 4, 0, LK_TIMES},
      {"Grand Central", "42 ST", LN_B, {1232, 380}, 40, 10, 0, LK_VAULT},
      {"1 Av", "TUDOR", LN_B, {1762, 380}, 40, 11, ST_TERMINAL, LK_QUIET},
      {"68 St", "LEXINGTON HOUSE", LN_C, {1320, -1634}, 30, 12, ST_TERMINAL, LK_CREAM},
      {"59 St", "LEXINGTON AV", LN_C, {1320, -912}, 30, 13, 0, LK_CREAM},
      {"53 St", "LEXINGTON AV", LN_C, {1320, -456}, 30, 14, 0, LK_CREAM},
      {"Grand Central", "42 ST", LN_C, {1320, 300}, 30, 10, 0, LK_VAULT},
      {"33 St", "LANTERN MARKET", LN_C, {1320, 1064}, 30, 15, 0, LK_CREAM},
      {"26 St", "SOUTH BANKS", LN_C, {1320, 1558}, 30, 16, ST_TERMINAL, LK_CREAM},
  };
  return v;
}

// Ways between the street and the station. at: the top step in the middle of the stairs, on the pavement. down: where they lead along the line, +1 the way s
// grows. HATCH: the lid of an emergency exit from the service gallery. HOUSE: stairs in a small headhouse on a paved pad of its own, for parks without pavement. `test_metro_map suggest` prints places that are free.
enum WayKind { WAY_STAIRS, WAY_HATCH, WAY_HOUSE };
struct WayDef {
  int line, hub;
  float s, o;
  int down;
  WayKind kind;
};
inline const std::vector<WayDef> &wayDefs() {
  static const std::vector<WayDef> v = {
#include "core/metro_ways.inc"
  };
  return v;
}

enum SpaceKind {
  SP_TUNNEL, SP_PLATFORM, SP_MEZZ, SP_PASSAGE,
  SP_STAIR, SP_ESCALATOR, SP_ENTRANCE, SP_HATCH,  // these four join two heights
  SP_GALLERY, SP_ADIT,                            // the service way beside the tracks, and its doors to them
  SP_FAN, SP_PUMP, SP_POWER, SP_SIGNAL, SP_STAFF, SP_STORE, SP_CAMP, SP_YARD,
  SPACE_N
};
static const char *const SP_NAME[] = {"tunnel", "platform", "mezzanine", "passage", "stair", "escalator", "entrance", "hatch", "gallery", "adit",
                                      "fan plant", "pump room", "power room", "signal room", "staff room", "store", "camp", "yard"};
static_assert(sizeof SP_NAME / sizeof *SP_NAME == SPACE_N, "a name for each kind");
inline bool climbs(int k) { return k == SP_STAIR || k == SP_ESCALATOR || k == SP_ENTRANCE || k == SP_HATCH; }

// ---- cross-sections ----------------------------------------------------------
static constexpr float CAR_L = 18.4f, CAR_HW = 1.525f, GAP = .075f, PLAT_H = 1.1f;  // a car, the gap at the platform edge, the platform above the rails
static const float BOX_TRACK = 2.1f, BOX_EDGE = BOX_TRACK + CAR_HW + GAP, BOX_WALL = 8.3f, BOX_HW = 4.9f, BOX_H = 4.6f, BOX_HALL_H = 3.4f;
static const float TUBE_TRACK = 5.6f, TUBE_EDGE = TUBE_TRACK - CAR_HW - GAP, TUBE_R = 2.7f, TUBE_H = 4.3f, TUBE_HALL_H = 4.f;
static const float GAL_0 = 8.9f, GAL_1 = 11.3f, GAL_H = 2.6f, GAL_STEPS = 2.8f;  // the service gallery of a box, on the right of the line
static const float FARE_O = 7.1f;                                // the fence with the turnstiles in a hall: the paid part lies between -FARE_O and FARE_O
static const float MEZZ_HW = 11.6f;                                // as wide as the street with its pavements, so that stairs come down straight into it
static const float BED = .45f;                                    // sleepers and ballast below the rails
static const float STEP = .17f, TREAD = .28f, LANDING = 1.4f;     // stairs
static const float WAY_HW = 1.f, WAY_OPEN = 4.4f, WAY_RUN = 12.3f, HATCH_L = 2.4f, HATCH_HW = .8f;  // WAY_OPEN: how much of the stairs lies open to the sky
static const float HOUSE_0 = -2.2f, HOUSE_1 = WAY_OPEN + 1.f, HOUSE_HW = 2.05f;  // the pad of a headhouse, along the stairs from the top step and to both sides
// An escalator: level ends, two belts at o = +-BELT_O. The right one as one goes up runs up, the other down.
static const float BELT_END = 1.2f, BELT_O = .85f, BELT_HW = .5f, BELT_V = .65f, BELT_RISE = .2f, BELT_TREAD = .34641f, WELL_HW = 1.7f;
static const int RISERS = 38;  // from the street to a hall: two flights with a landing between them
static const float FLIGHT = RISERS / 2 * TREAD, FOOT = 2 * FLIGHT + LANDING;  // FOOT: how far along the line it is to the lowest step
static inline float trackO(Form f, int dir) { return (f == TUBES ? TUBE_TRACK : BOX_TRACK) * (dir > 0 ? 1.f : -1.f); }  // trains keep to the right

// What there is once, or only here: passages that lead on, special rooms. s from a to b in metres from the middle of stop `stop` (an index into stopDefs).
struct RoomDef {
  SpaceKind kind;
  int stop;
  float a, b, o0, o1;
  const char *name;
};
inline const std::vector<RoomDef> &roomDefs() {
  static const std::vector<RoomDef> v = {
      {SP_PASSAGE, 4, 40, 113.5f, -2.5f, 2.5f, "TRANSFER TO B"},        // over the tracks; it ends inside the passage of the crosstown that comes to meet it
      {SP_PASSAGE, 10, 40, 84.5f, -3, 3, "TRANSFER TO A"},
      {SP_PASSAGE, 10, -136, -40, -3, 3, "PORT AUTHORITY PASSAGE"},
      {SP_MEZZ, 10, -166, -136, -MEZZ_HW, MEZZ_HW, "PORT AUTHORITY"},  // the hall at the end of it
      {SP_PASSAGE, 5, 40, 91, -2.5f, 2.5f, "TO HERALD PASSAGE"},
      {SP_PASSAGE, 11, 40, 91, -3, 3, "TRANSFER TO C"},
      {SP_PASSAGE, 16, 30, 83, -2.5f, 2.5f, "TRANSFER TO B"},
      {SP_SIGNAL, 4, -75, -52, -11.3f, -5.6f, "TIMES SQUARE TOWER"},    // where the signals of the whole line are set
      {SP_POWER, 5, 70, 100, -11.3f, -5.6f, "HERALD SUBSTATION"},
      {SP_CAMP, 6, 50, 70, -11.3f, -5.6f, "THE SLEEPERS' ROOM"},        // somebody lives behind the closed station
      {SP_SIGNAL, 14, 60, 76, -11.3f, -5.6f, "59 ST RELAY ROOM"},
      {SP_STORE, 0, -281, -251, -12.9f, -9.9f, "CAR REPAIR SHOP"},      // beside the yard: in front of the inspection pit
      {SP_STAFF, 0, -235, -223, -12.9f, -9.9f, "YARD CREW ROOM"},
  };
  return v;
}
// The stretch before the first platform of a line is its yard.
static const float YARD_END = 205;  // s on line A
static const float YARD_O0 = -9.6f, YARD_O1 = 8.3f;                            // a walk along the left wall, then four tracks
static const float YARD_TRACK[4] = {-6.1f, -2.1f, 2.1f, 6.1f};                 // the middle two are those of the line
static const float YARD_FAN_0 = 150, YARD_FAN_1 = 200;                         // where the outer tracks run into the others
static const float PIT_0 = 30, PIT_1 = 62, PIT_HW = .6f, PIT_Y = -1.35f;       // the inspection pit under the first track; its floor below the rails
// Where track i of the yard runs, as o.
inline float yardO(int i, float s) {
  const float w = sat((s - YARD_FAN_0) / (YARD_FAN_1 - YARD_FAN_0));
  return lerp(YARD_TRACK[i], YARD_TRACK[i < 2 ? 1 : 2], w * w * (3 - 2 * w));
}
// Cars that stand in the yard for good: their middle, and which way they look. Drawn by Metro, solid in the yard itself.
struct Parked {
  int track;
  float s;
  bool turned;
  int paint;
};
inline const std::vector<Parked> &parked() {
  static const std::vector<Parked> v = {{0, 46, false, 1}, {0, 108, true, 0}, {1, 62, false, 0}, {1, 80.4f, true, 0}, {1, 98.8f, false, 0}, {1, 117.2f, true, 0}};
  return v;
}
static const float WORK_0 = 12, WORK_1 = 55;  // the work train on the last track

// What is really there in the game: whole stretches, from just before one station to just behind another. Everything outside of them is a plan that
// nobody can see, fall into or hear. Add a row when a stretch is finished.
struct BuiltDef {
  int line;
  float s0, s1;
};
inline std::vector<BuiltDef> &builtDefs() {  // a test may fill it before it first asks for map()
  static std::vector<BuiltDef> v = {
      {LN_A, 0, 1e4f},  // the whole of line A, from the yard at its north end to Battery Point
      {LN_B, 0, 1e4f},  // the crosstown from 12 Av to 1 Av
  };
  return v;
}

// ---- what follows from it ------------------------------------------------------
struct Line {
  int id = 0;
  const LineDef *def = nullptr;
  std::vector<vec3> p;
  std::vector<float> d;  // points at most 8 m apart, y the rails; d: metres from the start
  float len = 0;
};
struct Frame {
  vec3 p, d, r;
};  // a point on the middle of the line at the height of the rails, the way s grows, and the right of that
struct Space {
  SpaceKind kind;
  int line, stop;
  float s0, s1, o0, o1, ya, yb, h;  // ya, yb: its floor at s0 and at s1. h: from there to the ceiling
  const char *name;
  int way;  // the WayDef of an entrance or a hatch, or -1
  bool built = false;  // part of builtDefs()
  float floor(float s) const { return s1 > s0 ? lerp(ya, yb, sat((s - s0) / (s1 - s0))) : ya; }
  bool holds(float s, float o, float pad = 0) const { return s >= s0 - pad && s <= s1 + pad && o >= o0 - pad && o <= o1 + pad; }
};
struct Stop {
  const StopDef *def = nullptr;
  float s = 0;
};

struct Map {
  std::vector<Line> line;
  std::vector<Stop> stop;
  std::vector<Space> space;

  static Line trace(int id, const LineDef &def) {
    Line l;
    l.id = id;
    l.def = &def;
    auto &k = def.knot;
    std::vector<vec2> q;
    std::vector<size_t> mark;  // where each knot has come to lie among the points
    auto to = [&](vec2 b, float step) {
      if (q.empty()) return q.push_back(b);
      vec2 a = q.back();
      int n = std::max(1, (int)ceilf(metroLen(b - a) / step));
      if (metroLen(b - a) < .01f) return;
      for (int i = 1; i <= n; i++) q.push_back(a + (b - a) * ((float)i / n));
    };
    for (size_t i = 0; i < k.size(); i++) {
      if (i == 0 || i + 1 == k.size() || k[i].r <= 0) {
        to(k[i].p, 8);
        mark.push_back(q.size() - 1);
        continue;
      }
      const vec2 u = norm(k[i].p - k[i - 1].p), v = norm(k[i + 1].p - k[i].p);
      const float turn = atan2f(u.x * v.y - u.y * v.x, dot(u, v)), t = k[i].r * tanf(fabsf(turn) * .5f), side = turn < 0 ? -1.f : 1.f;
      const vec2 a = k[i].p - u * t, c = a + vec2{-u.y, u.x} * (k[i].r * side);
      to(a, 8);
      const size_t m0 = q.size();
      const int n = std::max(2, (int)ceilf(fabsf(turn) * k[i].r / 3));
      for (int j = 1; j <= n; j++) {
        const float w = turn * j / n, cs = cosf(w), sn = sinf(w);
        const vec2 e = a - c;
        q.push_back(c + vec2{e.x * cs - e.y * sn, e.x * sn + e.y * cs});
      }
      mark.push_back((m0 + q.size()) / 2);
    }
    l.d.assign(q.size(), 0);
    for (size_t i = 1; i < q.size(); i++) l.d[i] = l.d[i - 1] + metroLen(q[i] - q[i - 1]);
    l.len = l.d.back();
    size_t j = 0;
    for (size_t i = 0; i < q.size(); i++) {
      while (j + 2 < mark.size() && i > mark[j + 1]) j++;
      const float a = l.d[mark[j]], b = l.d[mark[j + 1]];
      l.p.push_back({q[i].x, lerp(k[j].y, k[j + 1].y, sat((l.d[i] - a) / std::max(b - a, .01f))), q[i].y});
    }
    return l;
  }
  static float metroLen(vec2 a) { return sqrtf(dot(a, a)); }

  Frame frame(int id, float s) const {
    const Line &l = line[id];
    s = clampf(s, 0, l.len);
    size_t i = std::upper_bound(l.d.begin(), l.d.end(), s) - l.d.begin();
    i = std::max<size_t>(1, std::min(i, l.d.size() - 1));
    const vec3 e = l.p[i] - l.p[i - 1], d = norm(flat(e));
    return {l.p[i - 1] + e * ((s - l.d[i - 1]) / std::max(l.d[i] - l.d[i - 1], 1e-4f)), d, {-d.z, 0, d.x}};
  }
  // The world from a place on a line, at an absolute height.
  vec3 world(int id, float s, float o, float y) const {
    const Frame f = frame(id, s);
    vec3 p = f.p + f.r * o;
    p.y = y;
    return p;
  }
  // And back: the nearest point of the line within `reach`. False when there is none, or the point lies beyond one of its ends.
  bool locate(int id, float x, float z, float &s, float &o, float reach = 14) const {
    const Line &l = line[id];
    float best = reach * reach;
    bool hit = false;
    auto test = [&](int i) {
      const vec3 a = l.p[i - 1], e = l.p[i] - a;
      const float L2 = e.x * e.x + e.z * e.z, t = ((x - a.x) * e.x + (z - a.z) * e.z) / L2, u = sat(t), dx = x - a.x - e.x * u, dz = z - a.z - e.z * u;
      if ((i == 1 && t < -.001f) || (i + 1 == (int)l.p.size() && t > 1.001f)) return;
      const float q = dx * dx + dz * dz;
      if (q >= best) return;
      best = q;
      hit = true;
      const float L = sqrtf(L2);
      s = l.d[i - 1] + L * u;
      o = (e.x * (z - a.z) - e.z * (x - a.x)) / L;
    };
    const int c = cellOf(x, z);
    if (c >= 0)
      for (const Ref &r : cell[c])
        if (r.line == id) test(r.seg);
    return hit;
  }
  // The space a point is in, or null for rock, street and sky. Cheap above ground.
  const Space *at(vec3 p, float pad = 0) const { return find(p, pad, pad, pad, false); }
  // The same with a margin of its own to the sides, below the floor and above the ceiling, and if wanted only among what is built.
  const Space *find(vec3 p, float side, float below, float above, bool builtOnly) const {
    if (p.y > CURB + .05f || p.y < DEEP - 2 - below) return nullptr;
    const int c = cellOf(p.x, p.z);
    if (c < 0 || cell[c].empty()) return nullptr;
    int seen = -1;
    for (const Ref &r : cell[c]) {
      float s, o;
      if (r.line == seen) continue;
      seen = r.line;
      if (!locate(r.line, p.x, p.z, s, o)) continue;
      for (int i : near_[r.line][bucket(r.line, s)]) {
        const Space &q = space[i];
        if (builtOnly && !q.built) continue;
        const float f = q.floor(s);
        if (q.holds(s, o, side) && p.y >= f - below - (q.kind == SP_TUNNEL || q.kind == SP_YARD ? BED : 0) && p.y <= f + q.h + above) return &q;
      }
    }
    return nullptr;
  }
  // Where the pavement is open over a flight of stairs: no ground at street level.
  bool openCut(float x, float z, bool builtOnly = false) const {
    const int c = cellOf(x, z);
    if (c < 0) return false;
    for (int w : cut[c]) {
      const WayDef &d = wayDefs()[w];
      float s, o;
      if (builtOnly && !wayBuilt[w]) continue;
      if (d.kind != WAY_HATCH && locate(d.line, x, z, s, o) && fabsf(o - d.o) < WAY_HW && (s - d.s) * d.down > 0 && (s - d.s) * d.down < WAY_OPEN) return true;
    }
    return false;
  }
  std::vector<uint8_t> wayBuilt;
  // Too close to an open flight of stairs for anything that stands on the pavement.
  bool inTheWay(int w, float x, float z) const {
    const WayDef &d = wayDefs()[w];
    float s, o;
    if (!locate(d.line, x, z, s, o)) return false;
    const float u = (s - d.s) * d.down;
    if (d.kind == WAY_HOUSE) return u > HOUSE_0 - .6f && u < HOUSE_1 + .4f && fabsf(o - d.o) < HOUSE_HW + .4f;
    return u > -1.4f && u < WAY_OPEN + .8f && fabsf(o - d.o) < WAY_HW + .8f;
  }
  // The corners of the hole that a flight of stairs leaves in the pavement.
  Poly hole(int w) const {
    const WayDef &d = wayDefs()[w];
    Poly p;
    for (int k = 0; k < 4; k++) {
      const vec3 q = world(d.line, d.s + (k == 1 || k == 2 ? d.down * WAY_OPEN : 0), d.o + (k < 2 ? -WAY_HW : WAY_HW), 0);
      p.push_back({q.x, q.z});
    }
    return p;
  }

  Map() {
    for (size_t i = 0; i < lineDefs().size(); i++) line.push_back(trace((int)i, lineDefs()[i]));
    cell.resize((size_t)CX * CZ);
    cut.resize(cell.size());
    for (auto &l : line)
      for (size_t i = 1; i < l.p.size(); i++) spread(l.p[i - 1], l.p[i], 15, [&](int c) { cell[c].push_back({l.id, (int)i}); });
    for (auto &d : stopDefs()) {
      float s = 0, o = 0;
      const bool ok = locate(d.line, d.at.x, d.at.y, s, o);
      stop.push_back({&d, ok ? s : -1});
    }
    for (int i = 0; i < (int)line.size(); i++) dig(i);
    for (auto &r : roomDefs()) room(r);
    for (size_t i = 0; i < wayDefs().size(); i++) way((int)i);
    for (const BuiltDef &b : builtDefs())  // what runs on past the end of a built stretch is there up to that end
      for (float cut : {b.s0, b.s1})
        for (size_t i = 0, n = space.size(); i < n; i++) {
          Space &q = space[i];
          if (q.line != b.line || (q.kind != SP_TUNNEL && q.kind != SP_YARD && q.kind != SP_GALLERY) || cut < q.s0 + .5f || cut > q.s1 - .5f) continue;
          Space rest = q;
          rest.ya = q.yb = q.floor(cut);
          rest.s0 = q.s1 = cut;
          space.push_back(rest);
        }
    wayBuilt.assign(wayDefs().size(), 0);
    for (Space &q : space)
      for (const BuiltDef &b : builtDefs())
        if (const float m = (q.s0 + q.s1) / 2; q.line == b.line && m > b.s0 && m < b.s1) {
          q.built = true;
          if (q.way >= 0) wayBuilt[q.way] = 1;
        }
    near_.resize(line.size());
    for (auto &l : line) near_[l.id].resize((size_t)(l.len / BUCKET) + 2);
    for (size_t i = 0; i < space.size(); i++)
      for (int b = bucket(space[i].line, space[i].s0 - 1); b <= bucket(space[i].line, space[i].s1 + 1); b++) near_[space[i].line][b].push_back((int)i);
    for (size_t i = 0; i < wayDefs().size(); i++) {
      const WayDef &d = wayDefs()[i];
      spread(world(d.line, d.s, d.o, 0), world(d.line, d.s + d.down * WAY_OPEN, d.o, 0), 2, [&](int c) { cut[c].push_back((int)i); });
    }
  }

 private:
  struct Ref {
    int line, seg;
  };
  static constexpr float CELL = 32, BUCKET = 20;
  static constexpr int CX = (3850 + NJ_EXTENSION) / 32 + 2, CZ = 156;  // from MAP_X0 to MAP_X1
  std::vector<std::vector<Ref>> cell;
  std::vector<std::vector<int>> cut;
  std::vector<std::vector<std::vector<int>>> near_;  // [line][piece of BUCKET metres]: the spaces there
  static int cellOf(float x, float z) {
    const int a = (int)floorf((x - MAP_X0) / CELL), b = (int)floorf((z - MAP_Z0) / CELL);
    return a < 0 || b < 0 || a >= CX || b >= CZ ? -1 : b * CX + a;
  }
  int bucket(int l, float s) const { return (int)(clampf(s, 0, line[l].len) / BUCKET); }
  template <class F>
  static void spread(vec3 a, vec3 b, float pad, F &&f) {  // every cell a piece of line comes near to
    const int x0 = (int)floorf((std::min(a.x, b.x) - pad - MAP_X0) / CELL), x1 = (int)floorf((std::max(a.x, b.x) + pad - MAP_X0) / CELL),
              z0 = (int)floorf((std::min(a.z, b.z) - pad - MAP_Z0) / CELL), z1 = (int)floorf((std::max(a.z, b.z) + pad - MAP_Z0) / CELL);
    for (int z = std::max(z0, 0); z <= std::min(z1, CZ - 1); z++)
      for (int x = std::max(x0, 0); x <= std::min(x1, CX - 1); x++) f(z * CX + x);
  }
  float railY(int l, float s) const { return frame(l, s).p.y; }
  Space &add(SpaceKind k, int l, int st, float s0, float s1, float o0, float o1, float ya, float yb, float h, const char *name = nullptr) {
    space.push_back({k, l, st, s0, s1, o0, o1, ya, yb, h, name, -1});
    return space.back();
  }
  // At the height of the rails, cut where the slope changes.
  void alongRails(SpaceKind k, int l, float s0, float s1, float o0, float o1, float up, float h) {
    const Line &q = line[l];
    float a = s0;
    auto slope = [&](size_t i) { return (q.p[i].y - q.p[i - 1].y) / std::max(q.d[i] - q.d[i - 1], 1e-3f); };
    for (size_t i = 1; i + 1 < q.p.size(); i++)
      if (q.d[i] > a + .5f && q.d[i] < s1 - .5f && fabsf(slope(i) - slope(i + 1)) > 1e-3f) {
        add(k, l, -1, a, q.d[i], o0, o1, railY(l, a) + up, q.p[i].y + up, h);
        a = q.d[i];
      }
    if (s1 > a) add(k, l, -1, a, s1, o0, o1, railY(l, a) + up, railY(l, s1) + up, h);
  }
  // A whole line: platforms with their stairs and mezzanine, the tunnels between, and what stands beside them.
  void dig(int l) {
    const Form f = line[l].def->form;
    if (f == WALK) {
      const float e = line[l].len - 30;  // it ends in a hall as wide as the street, where stairs come down
      add(SP_PASSAGE, l, -1, 0, e, -2.5f, 2.5f, railY(l, 0), railY(l, e), MEZZ_H, line[l].def->name);
      add(SP_MEZZ, l, -1, e, line[l].len, -MEZZ_HW, MEZZ_HW, railY(l, e), railY(l, line[l].len), MEZZ_H, line[l].def->name);
      return;
    }
    std::vector<int> on;
    for (size_t i = 0; i < stop.size(); i++)
      if (stop[i].def->line == l && stop[i].s >= 0) on.push_back((int)i);
    std::sort(on.begin(), on.end(), [&](int a, int b) { return stop[a].s < stop[b].s; });
    float from = 0;
    if (l == LN_A) {
      alongRails(SP_YARD, l, 0, YARD_END, YARD_O0, YARD_O1, 0, BOX_H + .4f);
      doorway(l, 64, YARD_O1, GAL_0);  // the service gallery begins here
      from = YARD_END;
    }
    for (int i : on) {
      tunnel(l, from, stop[i].s - PLAT, i == on.front());
      station(i);
      from = stop[i].s + PLAT;
    }
    tunnel(l, from, line[l].len, true);
    if (f == BOX) {  // the gallery runs at the height of the rails, and up a few steps at that of the platforms beside a station
      float g = l == LN_A ? 60 : 2;
      for (int i : on) {
        const float a = stop[i].s - PLAT, b = stop[i].s + PLAT, y = railY(l, stop[i].s), up = y + PLAT_H;
        alongRails(SP_GALLERY, l, g, a - GAL_STEPS, GAL_0, GAL_1, 0, GAL_H);
        add(SP_GALLERY, l, -1, a - GAL_STEPS, a, GAL_0, GAL_1, y, up, GAL_H);
        add(SP_GALLERY, l, -1, a, b, GAL_0, GAL_1, up, up, GAL_H);
        add(SP_GALLERY, l, -1, b, b + GAL_STEPS, GAL_0, GAL_1, up, y, GAL_H);
        g = b + GAL_STEPS;
      }
      alongRails(SP_GALLERY, l, g, line[l].len - 2, GAL_0, GAL_1, 0, GAL_H);
    }
  }
  void tunnel(int l, float a, float b, bool end) {
    if (b <= a) return;
    if (line[l].def->form == TUBES) {
      for (float c : {-TUBE_TRACK, TUBE_TRACK}) alongRails(SP_TUNNEL, l, a, b, c - TUBE_R, c + TUBE_R, 0, TUBE_H);
      // Between the tubes, with a few steps up to the platform at either end.
      const float g0 = a > 0 ? a + GAL_STEPS : a, g1 = b < line[l].len - .01f ? b - GAL_STEPS : b;
      if (g0 > a) add(SP_GALLERY, l, -1, a, g0, -1.5f, 1.5f, railY(l, a) + PLAT_H, railY(l, g0), GAL_H);
      alongRails(SP_GALLERY, l, g0, g1, -1.5f, 1.5f, 0, GAL_H);
      if (g1 < b) add(SP_GALLERY, l, -1, g1, b, -1.5f, 1.5f, railY(l, g1), railY(l, b) + PLAT_H, GAL_H);
      for (float s = a + std::min(30.f, (b - a) * .5f); s < b - 2; s += 60)
        for (float c : {-1.f, 1.f}) doorway(l, s, c > 0 ? 1.5f : -TUBE_TRACK + TUBE_R, c > 0 ? TUBE_TRACK - TUBE_R : -1.5f);
      return;
    }
    alongRails(SP_TUNNEL, l, a, b, -BOX_HW, BOX_HW, 0, BOX_H);
    for (float s = a + 20; s < b - 10; s += 60) doorway(l, s, BOX_HW, GAL_0);
    if (end) return;
    // On the left, in order: air, water, power. A short stretch has to do with fewer.
    const float L = b - a;
    const struct {
      SpaceKind k;
      float at, half;
    } plant[] = {{SP_FAN, .5f, 8}, {SP_PUMP, .25f, 4}, {SP_POWER, .75f, 5}};
    for (auto &q : plant) {
      const float s = a + L * q.at;
      if (L < 60 + 120 * (&q - plant) || taken(l, s - q.half - 1, s + q.half + 1, -GAL_1, -BOX_HW)) continue;
      add(q.k, l, -1, s - q.half, s + q.half, -GAL_1, -5.6f, railY(l, s), railY(l, s), q.k == SP_FAN ? 4.4f : 3.f);
      doorway(l, s, -5.6f, -BOX_HW);
    }
  }
  void doorway(int l, float s, float o0, float o1) { add(SP_ADIT, l, -1, s - .6f, s + .6f, o0, o1, railY(l, s), railY(l, s), 2.2f); }
  bool taken(int l, float s0, float s1, float o0, float o1) const {  // by one of the rooms written above
    for (auto &r : roomDefs()) {
      const Stop &t = stop[r.stop];
      if (t.def->line == l && r.kind != SP_PASSAGE && r.kind != SP_MEZZ && t.s + r.a < s1 && t.s + r.b > s0 && r.o0 < o1 && r.o1 > o0) return true;
    }
    return false;
  }
  void station(int i) {
    const StopDef &d = *stop[i].def;
    const int l = d.line;
    const float s = stop[i].s, a = s - PLAT, b = s + PLAT, y = railY(l, s), py = y + PLAT_H;
    const bool open = !(d.flags & ST_CLOSED);
    if (line[l].def->form == TUBES) {
      for (float c : {-1.f, 1.f}) add(SP_TUNNEL, l, i, a, b, c > 0 ? TUBE_EDGE : -TUBE_TRACK - TUBE_R, c > 0 ? TUBE_TRACK + TUBE_R : -TUBE_EDGE, y, y, TUBE_H);
      add(SP_PLATFORM, l, i, a, b, -TUBE_EDGE, TUBE_EDGE, py, py, TUBE_HALL_H, d.name);
      add(SP_STAFF, l, i, b - 7, b - 1, -1.8f, 1.8f, py, py, 2.6f);  // a cabin on the platform
      const float run = (MEZZ_Y - py) / tanf(PI / 6) + 2.4f;         // escalators, and level ground at both ends
      for (float c : {-1.f, 1.f}) add(SP_ESCALATOR, l, i, std::min(s + c * 3, s + c * (3 + run)), std::max(s + c * 3, s + c * (3 + run)), -1.7f, 1.7f, c > 0 ? py : MEZZ_Y, c > 0 ? MEZZ_Y : py, 2.6f);
    } else {
      add(SP_TUNNEL, l, i, a, b, -BOX_EDGE, BOX_EDGE, y, y, BOX_H);
      for (float c : {-1.f, 1.f}) add(SP_PLATFORM, l, i, a, b, c > 0 ? BOX_EDGE : -BOX_WALL, c > 0 ? BOX_WALL : -BOX_EDGE, py, py, BOX_HALL_H, d.name);
      for (float u : {-24.f, 24.f}) add(SP_ADIT, l, i, s + u - .6f, s + u + .6f, BOX_WALL, GAL_0, py, py, 2.2f);
      add(SP_STAFF, l, i, s - 12, s - 2, -GAL_1, -GAL_0, py, py, 2.6f);
      add(SP_POWER, l, i, s + 2, s + 10, -GAL_1, -GAL_0, py, py, 2.6f);
      for (float u : {-7.f, 6.f}) add(SP_ADIT, l, i, s + u - .6f, s + u + .6f, -GAL_0, -BOX_WALL, py, py, 2.2f);
      if (open) {
        const float run = (MEZZ_Y - py) / STEP * TREAD;
        for (float c : {-1.f, 1.f})
          for (float u : {-1.f, 1.f}) {  // two flights to each platform, free-standing, clear of the stairs from the street, up towards the middle
            const float foot = s + u * (d.mezz - 6), head = foot - u * run;
            add(SP_STAIR, l, i, std::min(foot, head), std::max(foot, head), c > 0 ? 4.9f : -6.9f, c > 0 ? 6.9f : -4.9f, u > 0 ? MEZZ_Y : py, u > 0 ? py : MEZZ_Y, 2.4f);
          }
      }
    }
    if (open) add(SP_MEZZ, l, i, s - d.mezz, s + d.mezz, -MEZZ_HW, MEZZ_HW, MEZZ_Y, MEZZ_Y, MEZZ_H, d.name);
  }
  void room(const RoomDef &r) {
    const Stop &t = stop[r.stop];
    const int l = t.def->line;
    if (r.kind == SP_PASSAGE || r.kind == SP_MEZZ) {
      add(r.kind, l, r.stop, t.s + r.a, t.s + r.b, r.o0, r.o1, MEZZ_Y, MEZZ_Y, MEZZ_H, r.name);
      return;
    }
    const float m = t.s + (r.a + r.b) * .5f;
    add(r.kind, l, r.stop, t.s + r.a, t.s + r.b, r.o0, r.o1, railY(l, m), railY(l, m), 3.2f, r.name);
    const float left = l == LN_A && m < YARD_END ? YARD_O0 : -BOX_HW;
    doorway(l, m, r.o1 < 0 ? r.o1 : BOX_HW, r.o1 < 0 ? left : r.o0);
  }
  void way(int i) {
    const WayDef &d = wayDefs()[i];
    const float e = d.s + d.down * (d.kind == WAY_HATCH ? HATCH_L : WAY_RUN), low = d.kind == WAY_HATCH ? railY(d.line, d.s) : MEZZ_Y, hw = d.kind == WAY_HATCH ? HATCH_HW : WAY_HW;
    Space &q = add(d.kind == WAY_HATCH ? SP_HATCH : SP_ENTRANCE, d.line, -1, std::min(d.s, e), std::max(d.s, e), d.o - hw, d.o + hw, d.down > 0 ? CURB : low, d.down > 0 ? low : CURB, 2.4f);
    q.way = i;
  }
};
inline const Map &map() {
  static const Map m;
  return m;
}

// Trains run down on the right track and back on the other. Behind the first and the last open stop of what is built they change over: from the side where
// they came in to their own. In a box only: between tubes there is no way across.
static const float SWITCH_0 = 46, SWITCH_1 = 88;  // from the middle of that stop
inline vec2 turns(int line) {                     // s of the two
  static const std::vector<vec2> v = [] {
    std::vector<vec2> r(lineDefs().size(), {1e9f, -1e9f});
    for (const BuiltDef &b : builtDefs())
      for (const Stop &q : map().stop)
        if (q.def->line == b.line && !(q.def->flags & ST_CLOSED) && q.s - PLAT > b.s0 && q.s + PLAT < b.s1) r[b.line] = {std::min(r[b.line].x, q.s), std::max(r[b.line].y, q.s)};
    return r;
  }();
  return v[line];
}
inline bool loops(int line) { return lineDefs()[line].form == BOX; }
// Where a train bound for `dir` (+1: s grows) runs, as o.
inline float trackAt(int line, int dir, float s) {
  const float t = trackO(lineDefs()[line].form, dir);
  if (!loops(line)) return t;
  const vec2 e = turns(line);
  const float u = ((dir > 0 ? s - e.x : e.y - s) - SWITCH_0) / (SWITCH_1 - SWITCH_0), w = sat(u);
  return t * (2 * w * w * (3 - 2 * w) - 1);
}
// Where a switch is: nothing may stand between the tracks there.
inline bool switches(int line, float s) {
  if (!loops(line)) return false;
  const vec2 e = turns(line);
  const float d = std::min(fabsf(s - e.x - (SWITCH_0 + SWITCH_1) / 2), fabsf(e.y - s - (SWITCH_0 + SWITCH_1) / 2));
  return e.x < e.y && d < (SWITCH_1 - SWITCH_0) / 2 - 3;
}

// Which way the belt at o of an escalator runs: +1 up, -1 down.
inline float beltWay(const Space &q, float o) { return (q.yb > q.ya ? o : -o) > 0 ? 1.f : -1.f; }

// Where the fence of a hall has its turnstiles: for each flight to the street the free place closest to its foot, clear of all stairs.
static const float GATE_W = .86f;
static const int GATE_N = 4;
struct Gate {
  int side;    // the sign of o
  float s;     // where the first of its GATE_N lanes begins
  float mid() const { return s + GATE_N * GATE_W / 2; }
  float lane(int i) const { return s + (i + .5f) * GATE_W; }
};
inline std::vector<Gate> gates(const Space &q) {
  static const float width = GATE_N * GATE_W;
  std::vector<Gate> v;
  for (int e : {-1, 1}) {
    const float lo = e > 0 ? FARE_O : q.o0, hi = e > 0 ? q.o1 : -FARE_O;
    std::vector<vec2> busy;
    std::vector<float> feet;
    for (const Space &p : map().space) {
      if (p.line != q.line || p.s1 < q.s0 || p.s0 > q.s1) continue;
      if (p.kind == SP_ENTRANCE && p.o1 > lo && p.o0 < hi) {
        const WayDef &w = wayDefs()[p.way];
        const float u0 = w.s + w.down * (FLIGHT + LANDING - .3f), u1 = w.s + w.down * (FOOT + .1f);
        busy.push_back({std::min(u0, u1), std::max(u0, u1)});
        feet.push_back(w.s + w.down * (FOOT + .9f));
      }
      if (p.kind == SP_STAIR && (p.o0 > 0) == (e > 0)) busy.push_back({p.s0 - .5f, p.s1 + .5f});
    }
    std::sort(busy.begin(), busy.end(), [](vec2 a, vec2 b) { return a.x < b.x; });
    std::vector<vec2> room;
    float at = q.s0 + .6f;
    for (vec2 b : busy) {
      if (b.x > at) room.push_back({at, std::min(b.x, q.s1 - .6f)});
      at = std::max(at, b.y);
    }
    if (at < q.s1 - .6f) room.push_back({at, q.s1 - .6f});
    for (float f : feet) {
      float best = 1e9f, where = 0;
      for (vec2 r : room)
        if (r.y - r.x > width + .3f)
          if (const float c = clampf(f, r.x + width / 2 + .12f, r.y - width / 2 - .12f); fabsf(c - f) < best) best = fabsf(c - f), where = c;
      bool twice = false;
      for (const Gate &g : v) twice |= g.side == e && fabsf(g.mid() - where) < width + .5f;
      if (best < 1e8f && !twice) v.push_back({e, where - width / 2});
    }
  }
  return v;
}

// ---- what the engine asks ------------------------------------------------------
// All of it is about what is built, and costs next to nothing while nothing is.
static const float ROOM_SIDE = 1.2f, ROOM_BELOW = 3.5f, ROOM_ABOVE = .6f;  // bodies reach into walls and floors a little
inline const Space *room(vec3 p) {
  if (p.y > -.35f || builtDefs().empty()) return nullptr;
  return map().find(p, ROOM_SIDE, ROOM_BELOW, ROOM_ABOVE, true);
}
inline bool inside(vec3 p) { return room(p) != nullptr; }
// The escalator under somebody's feet. Platform and hall reach into its room, so room() does not tell.
inline const Space *escalator(vec3 p, float &s, float &o) {
  static const std::vector<const Space *> v = [] {
    std::vector<const Space *> r;
    for (const Space &q : map().space)
      if (q.kind == SP_ESCALATOR && q.built) r.push_back(&q);
    return r;
  }();
  if (p.y > MEZZ_Y + 1) return nullptr;
  for (const Space *q : v)
    if (map().locate(q->line, p.x, p.z, s, o) && s > q->s0 + BELT_END && s < q->s1 - BELT_END && fabsf(fabsf(o) - BELT_O) < BELT_HW)
      if (const float y = lerp(q->ya, q->yb, (s - q->s0 - BELT_END) / (q->s1 - q->s0 - 2 * BELT_END)); fabsf(p.y - y) < .7f) return q;
  return nullptr;
}
inline bool openPavement(float x, float z) { return !builtDefs().empty() && map().openCut(x, z, true); }
// Whether real stairs lead down close by.
inline bool served(float x, float z) {
  if (builtDefs().empty()) return false;
  for (size_t i = 0; i < wayDefs().size(); i++)
    if (const WayDef &w = wayDefs()[i]; map().wayBuilt[i] && w.kind != WAY_HATCH)
      if (len(flat(map().world(w.line, w.s, w.o, 0) - vec3{x, 0, z})) < 70) return true;
  return false;
}
// The ceiling above a point in a room.
inline float ceiling(vec3 p) {
  const Space *q = room(p);
  float s, o;
  return q && map().locate(q->line, p.x, p.z, s, o) ? q->floor(s) + q->h : 1e9f;
}
// Street and metro hide each other: both only need to be there for an eye close to a flight of stairs.
struct Layers {
  bool street = true, under = true;
  int key() const { return street * 2 + under; }
};
static const float SEE_DOWN = 90, HEAR_UP = 16;  // metres from the stairs: how far off one looks into them, and hears the street from below
// `ears`: who listens instead of looking. Sound comes round corners; daylight is only seen by who stands at the foot of a flight and looks up.
inline Layers layers(vec3 eye, bool ears = false) {
  Layers l;
  if (builtDefs().empty()) return l;
  const Map &m = map();
  float d = 1e9f;
  bool up = false;
  for (size_t i = 0; i < wayDefs().size(); i++) {
    const WayDef &w = wayDefs()[i];
    if (!m.wayBuilt[i] || w.kind == WAY_HATCH) continue;
    const vec3 a = m.world(w.line, w.s, w.o, 0), e = m.world(w.line, w.s + w.down * WAY_RUN, w.o, 0) - a, q = flat(eye - a);
    d = std::min(d, len(q - e * sat(dot(q, e) / dot(e, e))));
    // The line from the edge of the opening under the lowest edge of the shaft comes down at 23 degrees and spreads by a fourth to the sides.
    const vec3 u = norm(flat(e));
    up |= dot(q, u) > -1 && dot(q, u) < WAY_RUN + 7 && fabsf(u.x * q.z - u.z * q.x) < WAY_HW + 2.2f;
  }
  if (inside(eye))
    l.street = (ears ? d < HEAR_UP : up) && eye.y > MEZZ_Y - .5f;
  else
    l.under = d < SEE_DOWN;
  return l;
}
// The open stairs near an eye, as holes through which the renderer shows the other side of the pavement.
inline void holes(vec3 eye, std::vector<Renderer::Hole> &out) {
  const Map &m = map();
  for (size_t i = 0; i < wayDefs().size(); i++) {
    const WayDef &w = wayDefs()[i];
    if (!m.wayBuilt[i] || w.kind == WAY_HATCH) continue;
    const float mid = WAY_OPEN / 2, a = WAY_OPEN / 2 + .3f, b = WAY_HW + .3f;  // a little wider than it is
    const vec3 c = m.world(w.line, w.s + w.down * mid, w.o, CURB);
    if (len(flat(c - eye)) > SEE_DOWN) continue;
    vec3 q[4];
    Renderer::Hole h{{}, c, {.1f, .5f, .1f}};
    for (int k = 0; k < 4; k++) {
      q[k] = m.world(w.line, w.s + w.down * mid + (k == 1 || k == 2 ? a : -a), w.o + (k < 2 ? -b : b), CURB);
      h.h.x = std::max(h.h.x, fabsf(q[k].x - c.x));
      h.h.z = std::max(h.h.z, fabsf(q[k].z - c.z));
    }
    if (fabsf(eye.y - CURB) < .6f && len(flat(c - eye)) < a + 1.5f)
      h.h = h.h + vec3{4, 4, 4};  // an eye in the hole or at its rim sees both sides
    else
      h.cull = Cull(eye, q);
    out.push_back(h);
  }
}
}  // namespace metro

// ---- below ground anywhere -----------------------------------------------------
// The Palisade Tunnel and the metro. Ask these, not one of the two, wherever the land is not the floor.
static inline bool underground(vec3 p) { return inUnderRiverTunnel(p) || metro::inside(p); }
static inline bool openCut(float x, float z) { return inTunnelOpenCut(x, z) || metro::openPavement(x, z); }
// How high a head may go here; 1e9 under the sky.
static inline float ceilingY(vec3 p) {
  if (inTunnelSkate(p)) return TUN_SKATE_CEIL;
  if (inUnderRiverTunnel(p)) return inTunnelOpenCut(p.x, p.z) ? 1e9f : tunnelY(p.x) + TUN_H;
  return metro::openPavement(p.x, p.z) ? 1e9f : metro::ceiling(p);
}
