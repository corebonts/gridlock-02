#pragma once
// ============================================================================
//  4. THE MAP
//     Midtown on its real grid: 24th to 72nd Street, 12th Avenue to 1st, with
//     Broadway cutting across it, the Hudson, the bridge and the Palisades.
//     x runs east, z runs south, y up, metres. 47th Street is z = 0. This file
//     holds the numbers everything else agrees on: where roads, lanes, signals,
//     blocks, land and water are. No geometry is made here.
// ============================================================================

static const int AV_N = 14, ST_LO = 24, ST_SOUTH = 33, ST_POINT = 19, ST_HI = 72, ST_FULL = 65, ST_TIP = 78;  // avenues 12..1 (index 0..13), streets by their number
static const float AV_P = 176, ST_P = 76, AV_X0 = -440, CURB = .14f, WALK_AV = 5, WALK_ST = 5.5f;
static const float WATER_Y = -2.2f, SHORE_W = -478, SHORE_E = 1908, NJ_SHORE = -1270, NJ_TOP = -1375, NJ_Y = 40, NJ_LOW = 2, RIVERBED = -9;
// Keep the existing 8 m collision, 40 m pedestrian and 48 m lane cells aligned.
static constexpr int NJ_EXTENSION = 1200;
static constexpr float NJ_OLD_EDGE = -1960, AIRPORT_RD = -2140;
static constexpr int NORTH_EXTENSION = 1200, SOUTH_EXTENSION = 1200;
static constexpr float NJ_Z0 = -1410;
static const float MAP_X0 = -1860 - NJ_EXTENSION, MAP_X1 = 1990, MAP_Z0 = NJ_Z0 - NORTH_EXTENSION, NJ_Z1 = 1120, MAP_Z1 = NJ_Z1 + SOUTH_EXTENSION;  // the player is turned back here
enum Av { A12, A11, A10, A9, A8, A7, A6, A5, AMAD, APARK, ALEX, A3, A2, A1 };
static const char *AV_NAME[AV_N] = {"12 AV", "11 AV",      "10 AV",   "9 AV",         "8 AV", "7 AV", "AV OF THE AMERICAS",
                                    "5 AV",  "MADISON AV", "PARK AV", "LEXINGTON AV", "3 AV", "2 AV", "1 AV"};

// The two flanks step back together. The coastal park fills the remaining land.
static inline int streetInset(int n) {
  if (n < ST_SOUTH) return std::min(4, (ST_SOUTH - n) / 2);
  return n <= ST_FULL ? 0 : n <= 68 ? 1 : n <= 70 ? 2 : 4;
}
static inline int blockInset(int n) { return std::max(streetInset(n), streetInset(n + 1)); }
static inline bool streetNode(int i, int n) {
  int k = streetInset(n);
  return i >= k && i < AV_N - k && !(n >= 60 && n < 66 && i > A8 && i < A5);
}
static inline float avX(int i) { return AV_X0 + AV_P * i; }                            // centre line of an avenue
static inline float stZ(int n) { return (47 - n) * ST_P; }                             // centre line of a street
static inline float avHW(int i) { return i == A12 ? 13.f : i == APARK ? 11.f : 8.f; }  // half width of the roadway, kerb to centre
static inline float stHW(int n) { return n == 34 || n == 42 || n == 57 || n == 59 ? 9.f : 6.f; }
static inline int avDir(int i) {
  return i == A12 || i == APARK ? 0 : i == A10 || i == A8 || i == A6 || i == AMAD || i == A3 || i == A1 ? 1 : -1;
}                                                                                                        // 1 uptown (-z), -1 downtown (+z), 0 both
static inline int stDir(int n) { return stHW(n) > 7 || n <= ST_SOUTH || n >= ST_FULL ? 0 : n & 1 ? -1 : 1; }  // 1 eastbound (+x), -1 westbound, 0 both

// Broadway: a straight cut from Columbus Circle to Herald Square, one way downtown.
static const vec2 BWAY_A{264, -912}, BWAY_B{616, 988};
static const float BWAY_HW = 7, BWAY_WALK = 4.5f;
static inline float bwayX(float z) { return BWAY_A.x + (BWAY_B.x - BWAY_A.x) * (z - BWAY_A.y) / (BWAY_B.y - BWAY_A.y); }
static const vec2 BWAY_D = norm(BWAY_B - BWAY_A);  // heading downtown

// Central Park (its southern end) and its pond.
static const float PARK_X0 = 277, PARK_X1 = 779, PARK_Z0 = -1420, PARK_Z1 = -926;
static const vec2 POND{655, -1010};
static const float POND_R = 46, POND_Y = -.35f;
static inline bool inPark(float x, float z) { return x > PARK_X0 && x < PARK_X1 && z >= PARK_Z0 && z < PARK_Z1; }

// Analytical curved shorelines (exact twin in renderer.inl GLSL_COMMON) so terrain, meshes, foam, waves, boats, and map agree.
// Asymmetric northern headland tapering from 65th to a broad, rounded, off-center point at 78th.
static constexpr float TIP_X = 915;
static inline float northWestBank(float z) {
  float t = sat((stZ(ST_FULL) - z) / (stZ(ST_FULL) - stZ(ST_TIP)));
  float s = .48f * sqrtf(std::max(0.f, 1.f - t * t)) + .52f * (1.f - t * t * (3.f - 2.f * t));
  float env = sinf(PI * t) * (1.f - .15f * t);
  float wob = env * (-72.f * sinf(PI * t * 1.75f + .45f) + 46.f * sinf(PI * t * 3.35f - .75f) - 24.f * sinf(PI * t * 5.8f + .3f));
  return TIP_X + (-509.16455f - TIP_X) * s + wob;
}
static inline float northEastBank(float z) {
  float t = sat((stZ(ST_FULL) - z) / (stZ(ST_FULL) - stZ(ST_TIP)));
  float s = .36f * sqrtf(std::max(0.f, 1.f - t * t)) + .64f * (1.f - t * t * (2.65f - 1.65f * t));
  float env = sinf(PI * t) * (1.f - .15f * t);
  float wob = env * (88.f * sinf(PI * t * 1.45f - .65f) - 62.f * sinf(PI * t * 3.05f + .85f) + 28.f * sinf(PI * t * 5.2f - .4f));
  return TIP_X + (1916.59375f - TIP_X) * s + wob;
}
// Keep both piers at 33rd clear, then curve around the stepped grid.
// The western coves open onto the Hudson, with a shorter eastern point.
static constexpr float SOUTH_X = 590;
static inline float southBank(float z, bool east) {
  float t = sat((z - stZ(32)) / (stZ(ST_POINT) - stZ(32)));
  if (t >= 1) return SOUTH_X;
  float width = .45f * sqrtf(1 - t*t) + .55f * (1 - t*t*(3 - 2*t));
  float bend = east ? 65*sinf(11*t + .8f) + 28*sinf(26*t) : 58*sinf(13*t) - 42*sinf(25*t);
  return SOUTH_X + ((east ? 1909.68524f : SHORE_W) - SOUTH_X)*width + sinf(PI*t)*bend;
}
static inline float westShoreX(float z) {
  if (z < stZ(ST_FULL)) return northWestBank(z);
  if (z >= stZ(ST_SOUTH)) return southBank(z, false);
  float north = smooth(-912.f, -1000.f, z);
  float u = -912.f - z;
  float curveN = clampf(-22.f - 18.f * sinf(u * .0075f - .4f) - 10.f * sinf(u * .017f + .9f), -52.f, 0.f);
  return SHORE_W + north * curveN;
}
static inline float njShoreX(float z) {
  auto pin = [&](float a, float b, float pad) { return 1.f - smooth(a - pad, a, z) * smooth(b + pad, b, z); };
  float m = pin(-1345.f, -1290.f, 22.f) * pin(-700.f, -585.f, 28.f) * pin(-465.f, -335.f, 32.f) *
            pin(-235.f, -95.f, 28.f) * pin(55.f, 155.f, 28.f) * pin(265.f, 1020.f, 30.f);
  float wave = 24.f + 22.f * sinf(z * .0047f + .9f) + 12.f * sinf(z * .0115f - .4f) + 5.f * sinf(z * .026f + 1.7f);
  return NJ_SHORE + smooth(-1500, NJ_Z0, z) * smooth(1200, NJ_Z1, z) * m * clampf(wave, -4.f, 54.f);
}
static inline float eastShoreX(float z) {
  if (z < stZ(ST_FULL)) return northEastBank(z);
  if (z >= stZ(ST_SOUTH)) return southBank(z, true);
  float w = 16.f + 15.f * sinf(z * .0043f - .5f) + 7.f * sinf(z * .0108f + 1.2f);
  return SHORE_E + clampf(w * (.35f + .65f * smooth(420.f, -200.f, z)), 0.f, 38.f);
}
static inline float queensShoreX(float z) {
  return 2175.f + 36.f * sinf(z * .0038f + 1.4f) + 18.f * sinf(z * .0095f - .8f) + 8.f * sinf(z * .021f);
}
static inline float rooseveltCX(float z) { return 2046.f + 10.f * sinf(z * .0041f + .5f); }
static inline float rooseveltHW(float z) {
  if (z < -1560.f || z > -95.f) return 0.f;
  float t = smooth(-95.f, -260.f, z) * smooth(-1560.f, -1380.f, z);
  return t * (39.f + 6.f * sinf(z * .009f + .4f));
}
static inline bool onRoosevelt(float x, float z) {
  float hw = rooseveltHW(z);
  return hw > 1.f && fabsf(x - rooseveltCX(z)) < hw;
}
static constexpr float SHOAL_X = -1168.f, SHOAL_Z = -1235.f, SHOAL_RX = 16.f, SHOAL_RZ = 28.f;
static inline float northShoalR(float x, float z) {
  float dx = (x - SHOAL_X) / SHOAL_RX, dz = (z - SHOAL_Z) / SHOAL_RZ;
  float ang = atan2f(dz, dx);
  float wobble = 1.f + .16f * sinf(ang * 3.f + .7f) + .09f * cosf(ang * 5.f - 1.1f);
  return sqrtf(dx * dx + dz * dz) / wobble;
}
static inline bool onNorthShoal(float x, float z) {
  return fabsf(x - SHOAL_X) < SHOAL_RX * 1.3f && fabsf(z - SHOAL_Z) < SHOAL_RZ * 1.3f && northShoalR(x, z) < 1.f;
}
static inline float northShoalY(float x, float z) {
  float r = northShoalR(x, z);
  if (r >= 1.f) return RIVERBED;
  return lerp(WATER_Y - .6f, 1.55f, smooth(1.f, .18f, r));
}
static inline bool inRiver(float x, float z) {
  if (z <= stZ(ST_TIP) || z >= stZ(ST_POINT)) return x > njShoreX(z) && x < queensShoreX(z);
  bool hudson = x < westShoreX(z) && x > njShoreX(z) && !onNorthShoal(x, z);
  bool east = x > eastShoreX(z) && x < queensShoreX(z) && !onRoosevelt(x, z);
  return hudson || east;
}
static inline bool inRiver(float x) { return inRiver(x, 0.f); }

// The bridge: up the 57th Street corridor from 10th Avenue, over 11th and 12th, across the Hudson onto the cliff top.
static const float BR_Z = -760, BR_HW = 10, BR_OUT = 12.8f, BR_X0 = -98, BR_X1 = -470, BR_X2 = NJ_TOP, BR_Y1 = 28, BR_YM = 43, BR_TOWER_E = -590,
                   BR_TOWER_W = -1150, BR_TOWER_H = 118;
static inline float bridgeY(float x) {  // deck height along the crossing
  if (x > BR_X0) return 0;
  if (x < BR_X2) return NJ_Y;
  if (x > BR_X1) {
    float u = (BR_X0 - x) / (BR_X0 - BR_X1);
    float e = .10f;
    float s = 1 / (1 - e);
    return BR_Y1 * (u < e ? s * u * u / (2 * e) : s * (u - e * .5f)) * (1 / (s * (1 - e * .5f)));
  }  // eases off the street, then a steady climb
  float u = (BR_X1 - x) / (BR_X1 - BR_X2), a = BR_Y1, b = NJ_Y, c = BR_YM;
  return lerp(a, b, u) + 4 * u * (1 - u) * (c - (a + b) * .5f);
}
// Would something h metres high standing at p poke into the viaduct above it?
static inline bool underDeck(vec3 p, float h) {
  float y = bridgeY(p.x);
  return p.x < BR_X0 && p.x > SHORE_W && fabsf(p.z - BR_Z) < BR_OUT + (h > 6.5f ? 3.f : .6f) && p.y < y - .3f && p.y + h > y - 2.4f;
}
// Where the roads of the interchange beside the eastern tower lie: a two-way ramp up from 12th Avenue at 52nd Street, which splits into the way off the bridge
// and the way onto it (under the deck, round a loop and in from the north).
static const vec3 RAMP_FOOT{-440, 0, -380}, RAMP_FORK{-496, 20.4f, -612}, BR_JOIN{-560, 0, BR_Z};
static const float RAMP_HW = 5.4f, SPUR_HW = 3.9f, TOLL_HW = 18, TOLL_X = -1490;
// Points every step metres along straight runs and arcs; pitch(s) gives the slope at each distance, and heights are scaled so the path ends at y1.
struct Tracer {
  std::vector<vec3> p;
  vec2 at;
  float dir;  // dir: heading, 0 = +x, turning right increases it
  Tracer(vec2 o, float d) : at(o), dir(d) { p.push_back({o.x, 0, o.y}); }
  Tracer &run(float L, float step = 4) {
    int n = std::max(1, (int)(L / step));
    for (int i = 0; i < n; i++) {
      at = at + vec2{cosf(dir), sinf(dir)} * (L / n);
      p.push_back({at.x, 0, at.y});
    }
    return *this;
  }
  Tracer &turn(float ang, float r, float step = 3) {
    int n = std::max(2, (int)(fabsf(ang) * r / step));
    for (int i = 0; i < n; i++) {
      float a = ang / n;
      dir += a * .5f;
      at = at + vec2{cosf(dir), sinf(dir)} * (2 * r * sinf(fabsf(a) * .5f));
      dir += a * .5f;
      p.push_back({at.x, 0, at.y});
    }
    return *this;
  }
  std::vector<vec3> climb(float y0, float y1, const std::function<float(vec3, float)> &pitch) {
    std::vector<float> h(p.size(), 0);
    float s = 0;
    for (size_t i = 1; i < p.size(); i++) {
      float L = len(p[i] - p[i - 1]);
      s += L;
      h[i] = h[i - 1] + L * pitch((p[i] + p[i - 1]) * .5f, s);
    }
    for (size_t i = 0; i < p.size(); i++) p[i].y = y0 + (y1 - y0) * h[i] / h.back();
    return p;
  }
};
// The road down the face of the Palisades: out of Pershing Road, a long leg north, two hairpins, and into River Road.
inline const std::vector<vec3> &cliffRoad() {
  static const std::vector<vec3> p = [] {
    Tracer t({-1420, 200}, 0);
    t.run(30).turn(-PI / 2, 24).run(124).turn(PI, 12, 2).run(98).turn(-PI, 12, 2).run(172).turn(PI / 2, 18);
    t.p.back() = {-1300, 0, -40};
    return t.climb(NJ_Y, NJ_LOW, [](vec3 q, float) {
      bool hair = q.z < 54 && q.x < -1341, hair2 = q.z > 148 && q.x > -1343 && q.x < -1317;
      return q.x < -1376 ? 0.f : hair || hair2 ? .040f : q.x < -1330 ? .104f * smooth(200, 180, q.z) + .02f : q.z > 10 ? .070f : q.z > -10 ? .03f : 0.f;
    });
  }();
  return p;
}
// The southern cliff road: out of Boulevard East south of the quarry, two smooth switchbacks, and into River Road by the South Port refinery wharf.
inline const std::vector<vec3> &cliffRoadSouth() {
  static const std::vector<vec3> p = [] {
    Tracer t({-1420, 820}, 0);
    t.run(30).turn(PI / 2, 24).run(130).turn(-PI, 12, 2).run(110).turn(PI, 12, 2).run(136).turn(-PI / 2, 18);
    t.p.back() = {-1300, 0, 1018};
    return t.climb(NJ_Y, NJ_LOW, [](vec3 q, float) {
      bool hair = q.z > 970 && q.x < -1341, hair2 = q.z < 868 && q.x > -1343 && q.x < -1317;
      return q.x < -1376 ? 0.f : hair || hair2 ? .040f : q.x < -1330 ? .104f * smooth(820, 842, q.z) + .02f : q.z < 996 ? .070f : q.z < 1012 ? .03f : 0.f;
    });
  }();
  return p;
}
inline const std::vector<vec3> &rampUp() {  // 12th Avenue to the fork
  static const std::vector<vec3> p = [] {
    Tracer t({RAMP_FOOT.x, RAMP_FOOT.z}, PI);
    t.run(30).turn(PI / 2, 26).run(RAMP_FOOT.z - 26 - RAMP_FORK.z);
    return t.climb(0, RAMP_FORK.y, [](vec3 q, float s) { return smooth(26, 50, s) * smooth(RAMP_FORK.z + 12, RAMP_FORK.z + 38, q.z); });
  }();
  return p;
}
static std::vector<vec3> bend(vec2 a, vec2 ta, vec2 tb, vec2 b) {
  std::vector<vec3> o;
  for (int i = 0; i <= 34; i++) {
    float t = i / 34.f, u = 1 - t;
    vec2 q = a * (u * u * u) + ta * (3 * u * u * t) + tb * (3 * u * t * t) + b * (t * t * t);
    o.push_back({q.x, 0, q.y});
  }
  return o;
}  // a smooth curve between two headings
// Gives a ramp its heights: it lies on the deck while within the bridge's width, and climbs evenly from there to height y, which it keeps for the last `level`
// metres.
static std::vector<vec3> hang(std::vector<vec3> v, float y, float level) {
  const float R_ = BR_HW + 4;
  bool front = fabsf(v[0].z - BR_Z) < R_;
  if (!front) std::reverse(v.begin(), v.end());
  std::vector<float> d(v.size(), 0);
  size_t k = 0;
  for (size_t i = 1; i < v.size(); i++) {
    d[i] = d[i - 1] + len(flat(v[i] - v[i - 1]));
    if (!k && fabsf(v[i].z - BR_Z) > R_) k = i;
  }
  float y0 = bridgeY(v[k].x), L = d.back() - d[k] - level;
  for (size_t i = 0; i < v.size(); i++) {
    float t = sat((d[i] - d[k]) / L), e = .10f;
    float s = 1 / (1 - e), c = t < e ? s * t * t / (2 * e) : t > 1 - e ? 1 - s * (1 - t) * (1 - t) / (2 * e) : s * (t - e * .5f);
    v[i].y = i <= k ? bridgeY(v[i].x) : lerp(y0, y, c);
  }
  if (!front) std::reverse(v.begin(), v.end());
  return v;
}
inline const std::vector<vec3> &rampOff() {
  static const std::vector<vec3> p = hang(bend({BR_JOIN.x, BR_JOIN.z}, {-532, -735}, {-506, -680}, {-499, RAMP_FORK.z}), RAMP_FORK.y, 24);
  return p;
}                                           // deck to fork: leaves the eastbound side
inline const std::vector<vec3> &rampOn() {  // fork to deck: under it, round, and into the westbound side
  static const std::vector<vec3> p = [] {
    std::vector<vec3> v;
    const float r = 30, z = -782;
    v.push_back({-493, 0, -776});
    for (int i = 0; i < 16; i++) {
      float a = PI / 2 * i / 16;
      v.push_back({-493 - r + r * cosf(a), 0, z - r * sinf(a)});
    }
    auto w = bend({-493 - r, z - r}, {-568, z - r}, {-564, -784}, {BR_JOIN.x, BR_JOIN.z});
    v.insert(v.end(), w.begin(), w.end());
    v = hang(v, RAMP_FORK.y, 0);
    std::vector<vec3> o;
    for (int i = 0; i < 28; i++) o.push_back({-493, RAMP_FORK.y, lerp(RAMP_FORK.z, -776, i / 28.f)});
    o.insert(o.end(), v.begin(), v.end());
    return o;
  }();
  return p;
}
static const float NJ_AV[3] = {-1420, -1560, -1740};
static const char *NJ_AV_NAME[3] = {"BOULEVARD EAST", "PALISADE AV", "BERGENLINE AV"};
static const float NJ_ST[10] = {-1060, -900, BR_Z, -600, -440, -280, -120, 40, 200, 400};
static const float NJ_ST_N[2] = {-1220, -1350};
static const float NJ_HW = 6.5f, RIVER_RD = -1300;
static constexpr int NJ_NORTH_ROWS = 5;
static constexpr float NJ_TILE_NORTH = -1500 - 135 * NJ_NORTH_ROWS;
// Columns of tiles west of NJ_OLD_EDGE: the map and what is seen of the land behind its wall.
static constexpr int NJ_WEST_COLS = (NJ_EXTENSION + 24 + 174) / 175;
static constexpr float NJ_TILE_WEST = NJ_OLD_EDGE - 175 * NJ_WEST_COLS;

// River Road continues north out of Hudson Cove. Shift gently onto the
// cliff shelf, climb once, then sweep west onto the plateau at street level.
inline const std::vector<vec3> &casinoClimb() {
  static const std::vector<vec3> p = [] {
    Tracer t({RIVER_RD, -1330}, -PI / 2);
    const float bend = acosf(.8f);
    t.run(30).turn(-bend, 115).turn(bend, 115).run(344).turn(-PI / 2, 48).run(26 - NJ_HW);
    t.p.back() = {NJ_AV[0] + NJ_HW, 0, -1890};  // exact seam with the junction
    t.p.push_back({NJ_AV[0], 0, -1890});
    return t.climb(NJ_LOW, NJ_Y, [](vec3 q, float) {
      return smooth(-1450, -1480, q.z) * smooth(-1830, -1800, q.z);
    });
  }();
  return p;
}

static const float YARD_X = -1150, YARD_Z0 = 470, YARD_Z1 = 700, OIL_X = -1190, OIL_Z0 = 770, OIL_Z1 = 990, PIT_X0 = -1812, PIT_X1 = -1580,
                   PIT_Z0 = 452, PIT_Z1 = 760, PIT_Y = 26, EDR_X = 1895,
                   EDR_HW = 7.4f;               // the export terminal & refinery wharf landfills; the quarry; the drive along the East River
static const float IND_WEST_X = -2460, IND_ST_M = 40, IND_ST_S = 800;  // western NJ Airpark industrial perimeter & cross streets
static const vec3 NJ_YARD{-1212, NJ_LOW, 612};  // stolen cars are delivered here

// Palisade Under-River Tunnel (33rd St / 11th Ave Manhattan -> Hudson riverbed -> NJ South Port / River Rd & South Cliff Rd)
// plus mid-river Maintenance Pump Room, Service Tunnel, and underground DIY Skate Park ("The Caisson").
static constexpr float TUN_Z = 1027.5f, TUN_Y = -17.2f, TUN_H = 6.6f, TUN_DIV_HW = .85f, TUN_BORE_HW = 6.25f;
static constexpr float TUN_BORE_OFF = TUN_DIV_HW + TUN_BORE_HW;            // 7.10 m bore centerline offset from TUN_Z
static constexpr float TUN_HW = TUN_DIV_HW + TUN_BORE_HW * 2.f;            // 13.35 m total half-width (26.7 m twin-bore interior)
static constexpr float TUN_E0 = -282.f, TUN_PORTAL_E = -384.f, TUN_FLAT_E = -520.f;
static constexpr float TUN_FLAT_W = -1035.f, TUN_NJ_X1 = -1150.f, TUN_PORTAL_W = -1212.f, TUN_W0 = -1290.f;
static constexpr float TUN_NJ_Z0 = 997.f, TUN_NJ_Z1 = 1060.f;
static constexpr float TUN_MAINT_X0 = -820.f, TUN_MAINT_X1 = -770.f, TUN_MAINT_Z0 = 980.f, TUN_MAINT_Z1 = TUN_Z - TUN_HW;
static constexpr float TUN_VALVE_X1 = -758.f, TUN_VALVE_Z0 = 988.f, TUN_VALVE_Z1 = 1002.f;
static constexpr float TUN_CORR_X0 = -803.f, TUN_CORR_X1 = -787.f, TUN_CORR_Z0 = 944.f, TUN_CORR_Z1 = 980.f;
static constexpr float TUN_SKATE_X0 = -836.f, TUN_SKATE_X1 = -754.f, TUN_SKATE_Z0 = 874.f, TUN_SKATE_Z1 = 944.f;
static constexpr float TUN_SKATE_Y = -19.5f, TUN_SKATE_CEIL = -9.5f;
static constexpr float TUN_SKATE_CX = (TUN_SKATE_X0 + TUN_SKATE_X1) * .5f, TUN_SKATE_CZ = (TUN_SKATE_Z0 + TUN_SKATE_Z1) * .5f;
static const vec3 SECRET_TAPE_POS{-795.f, -15.7f, 878.5f};

static inline float tunnelEase(float u) {
  u = sat(u);
  const float e = .10f, s = 1.f / (1.f - e);
  return u < e ? s * u * u / (2.f * e) : u > 1.f - e ? 1.f - s * (1.f - u) * (1.f - u) / (2.f * e) : s * (u - e * .5f);
}
static inline float tunnelZ(float x) { return lerp(TUN_Z, 1018.f, smooth(TUN_PORTAL_W, RIVER_RD + 10.f, x)); }
static inline float tunnelY(float x) {
  if (x >= TUN_E0) return 0.f;
  if (x > TUN_FLAT_E) return lerp(0.f, TUN_Y, tunnelEase((TUN_E0 - x) / (TUN_E0 - TUN_FLAT_E)));
  if (x >= TUN_FLAT_W) return TUN_Y;
  if (x > TUN_W0) {
    float u = (TUN_FLAT_W - x) / (TUN_FLAT_W - TUN_W0);
    return lerp(TUN_Y, NJ_LOW, tunnelEase(u * u * .45f + u * .55f));
  }
  return NJ_LOW;
}
static inline bool onTunnelQuay(float x, float z) { return x >= NJ_SHORE && x < TUN_NJ_X1 && z > TUN_NJ_Z0 && z < TUN_NJ_Z1; }
static inline bool onExportFill(float x, float z) { return x >= NJ_SHORE && x < YARD_X && z > YARD_Z0 && z < YARD_Z1; }
static inline bool onOilFill(float x, float z) { return x >= NJ_SHORE && x < OIL_X && z > OIL_Z0 && z < OIL_Z1; }
static inline bool onFill(float x, float z) { return onExportFill(x, z) || onOilFill(x, z) || onTunnelQuay(x, z); }
static inline bool inTunnelOpenCut(float x, float z) {
  if (x > TUN_PORTAL_E - .5f && x < TUN_E0 + .5f && fabsf(z - TUN_Z) < TUN_HW + .65f) return true;
  if (x > TUN_W0 - .5f && x < TUN_PORTAL_W + .5f && fabsf(z - tunnelZ(x)) < TUN_HW + .65f) return true;
  return false;
}
static inline bool inTunnelSkate(vec3 p) {
  return p.x >= TUN_SKATE_X0 - 2.f && p.x <= TUN_SKATE_X1 + 2.f && p.z >= TUN_SKATE_Z0 - 2.f && p.z <= TUN_SKATE_Z1 + 2.f && p.y >= TUN_SKATE_Y - 3.5f &&
         p.y <= TUN_SKATE_CEIL + .6f;
}
static inline bool inTunnelMaint(vec3 p) {
  if (p.y < TUN_Y - 4.f || p.y > TUN_Y + TUN_H + .6f) return false;
  if (p.x >= TUN_MAINT_X0 - 2.f && p.x <= TUN_MAINT_X1 + 2.f && p.z >= TUN_MAINT_Z0 - 2.f && p.z <= TUN_MAINT_Z1 + 2.5f) return true;
  if (p.x >= TUN_MAINT_X1 - 1.f && p.x <= TUN_VALVE_X1 + 2.f && p.z >= TUN_VALVE_Z0 - 2.f && p.z <= TUN_VALVE_Z1 + 2.f) return true;
  if (p.x >= TUN_CORR_X0 - 2.f && p.x <= TUN_CORR_X1 + 2.f && p.z >= TUN_CORR_Z0 - 2.f && p.z <= TUN_CORR_Z1 + 2.f) return true;
  return false;
}
static inline bool inUnderRiverTunnel(vec3 p) {
  if (inTunnelSkate(p) || inTunnelMaint(p)) return true;
  if (p.x >= TUN_W0 - 6.f && p.x <= TUN_E0 + 6.f) {
    float tz = tunnelZ(p.x);
    if (fabsf(p.z - tz) <= TUN_HW + 2.2f) {
      float ty = tunnelY(p.x);
      float top = (p.x < SHORE_W + 2.f && p.x > TUN_NJ_X1 - 2.f) ? std::min(ty + TUN_H + .35f, WATER_Y - 1.55f) : ty + TUN_H + .6f;
      if (p.y >= ty - 3.5f && p.y <= top) return true;
    }
  }
  return false;
}
static inline bool inPit(float x, float z) { return x > PIT_X0 && x < PIT_X1 && z > PIT_Z0 && z < PIT_Z1; }

static float landNoise(float x, float z) {  // smooth value noise, one bump per unit, 0..1
  int i = (int)floorf(x), j = (int)floorf(z);
  float u = x - i, v = z - j;
  u = u * u * (3 - 2 * u);
  v = v * v * (3 - 2 * v);
  auto h = [](int a, int b) {
    uint32_t q = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u;
    q = (q ^ (q >> 13)) * 1274126177u;
    return ((q ^ (q >> 16)) & 0xffff) / 65535.f;
  };
  return lerp(lerp(h(i, j), h(i + 1, j), u), lerp(h(i, j + 1), h(i + 1, j + 1), u), v);
}
// The brink of the cliff: x of the edge of the plateau. Straight where the bridge lands and where the cliff roads run below.
static float brink(float z) {
  if (fabsf(z - BR_Z) < 17) return NJ_TOP + 4;
  float k = smooth(215, 250, z) + smooth(25, -10, z) - (1 - smooth(18, 50, fabsf(z - BR_Z)));
  k *= smooth(800, 765, z) + smooth(1035, 1070, z);
  return NJ_TOP + (k > 0 ? sat(k) * (9 * (landNoise(z * .021f, 3.3f) - .5f) + 4 * (landNoise(z * .083f, 7.1f) - .5f)) : 0);
}
static float talusTop(float z) { return 16 + 9 * landNoise(z * .017f, 11.7f); }  // where the bare columns end and the fallen rock begins

// The motocross course on the quarry floor: a closed line with the height of the dirt above the floor at every half metre.
struct Course {
  std::vector<vec3> p;
  std::vector<vec2> gate;
  float len = 0;
};
inline const Course &njCourse() {
  static const Course c = [] {
    Course c;
    Tracer t({-1770, 700}, 0);  // start straight along the south wall, then switchbacks north and home down the west side
    t.run(120, .5f)
        .turn(-PI, 17, .5f)
        .run(96, .5f)
        .turn(PI, 16, .5f)
        .run(112, .5f)
        .turn(-PI, 17, .5f)
        .run(92, .5f)
        .turn(PI, 16, .5f)
        .run(96, .5f)
        .turn(-PI / 2, 15, .5f)
        .run(16, .5f)
        .turn(-PI / 2, 15, .5f)
        .run(137, .5f)
        .turn(-PI / 2, 15, .5f);
    float gap = t.at.y;
    t.run(std::max(1.f, 685 - gap), .5f).turn(-PI / 2, 15, .5f);
    c.p = t.p;
    c.len = c.p.size() * .5f;
    auto bump = [&](float s0, float up, float top, float down, float h, float dy = 0) {
      for (size_t i = 0; i < c.p.size(); i++) {
        float s = i * .5f - s0;
        if (s < 0 || s > up + top + down) continue;
        c.p[i].y += (s < up ? h * powf(s / up, 1.35f) : s < up + top ? h : h * (1 - smooth(0, 1, (s - up - top) / down))) + (s > up && s < up + top ? dy : 0);
      }
    };
    bump(34, 11, 9, 13, 2.6f);
    bump(74, 9, .5f, 6, 2.2f);
    bump(92, 6, .5f, 11, 2.0f);                                       // tabletop, then a double
    for (int k = 0; k < 11; k++) bump(196 + k * 6.f, 3, 0, 3, .75f);  // whoops
    bump(322, 12, 14, 14, 3.4f);
    bump(372, 8, .5f, 6, 1.9f);
    for (int k = 0; k < 3; k++) bump(492 + k * 19.f, 7, 1, 8, 1.6f);
    bump(640, 13, 10, 15, 3.8f);
    bump(700, 8, .5f, 7, 1.7f);
    bump(800, 9, .5f, 7, 2.4f);
    bump(819, 7, .5f, 12, 2.2f);
    for (int k = 0; k < 7; k++) bump(852 + k * 6.f, 3, 0, 3, .7f);
    for (float g = 6; g < c.len; g += 62) {
      vec3 q = c.p[(size_t)(g * 2)];
      c.gate.push_back({q.x, q.z});
    }
    return c;
  }();
  return c;
}
extern const std::vector<vec3> NJ_TRACK;  // gates of the motocross course, in order, start line first; it is a closed lap
// Jersey land that is not simply flat, on two grids: the cliff strip every 2 m and the quarry every metre. Meshes use the same points and diagonals, so wheels
// meet what the eye sees.
struct NjLand {
  static constexpr float CX0 = -1386, CZ0 = NJ_TILE_NORTH - 1;  // keep the existing even 2 m grid
  static const int CX = 41, CZ = int((1200 - CZ0) / 2) + 1, PX = 233, PZ = 309;
  std::vector<float> cliff, pit, rut;  // rut: distance from the middle of the dirt track
  static float tri(const std::vector<float> &g, int nx, int nz, float u, float v) {
    int i = std::max(0, std::min(nx - 2, (int)floorf(u))), j = std::max(0, std::min(nz - 2, (int)floorf(v)));
    u = sat(u - i);
    v = sat(v - j);
    float a = g[j * nx + i], b = g[j * nx + i + 1], c = g[(j + 1) * nx + i], d = g[(j + 1) * nx + i + 1];
    return u > v ? a + (b - a) * u + (d - b) * v : a + (d - c) * u + (c - a) * v;
  }
  float cliffY(float x, float z) const { return tri(cliff, CX, CZ, (x - CX0) * .5f, (z - CZ0) * .5f); }
  float pitY(float x, float z) const { return tri(pit, PX, PZ, x - PIT_X0, z - PIT_Z0); }
  static float talus(float x, float z) {
    float t = x - brink(z);
    if (t <= 0) return NJ_Y;
    float T = talusTop(z);
    if (t < 3) return lerp(NJ_Y, T, t / 3);
    float q = sat((t - 3) / (T * 1.35f));
    return NJ_LOW + (T - NJ_LOW) * powf(1 - q, 1.25f) + (1 - q) * sat(q * 8) * 2.2f * (landNoise(x * .22f, z * .22f) - .4f);
  }
  NjLand() {
    const auto &r = cliffRoad();
    size_t n = r.size(), h1 = 0, h2 = 0;
    for (size_t i = 0; i < n; i++) {
      if (r[i].x < -1340 && r[i].z < r[h1].z) h1 = i;
      if (r[i].x > -1343 && r[i].x < -1317 && r[i].z > r[h2].z - (r[h2].x < -1343 ? 1e4f : 0)) h2 = i;
    }
    const auto &rs = cliffRoadSouth();
    size_t ns = rs.size(), sh1 = 0, sh2 = 0;
    for (size_t i = 0; i < ns; i++) {
      if (rs[i].x < -1340 && rs[i].z > rs[sh1].z) sh1 = i;
      if (rs[i].x > -1343 && rs[i].x < -1317 && rs[i].z < rs[sh2].z + (rs[sh2].x < -1343 ? 1e4f : 0)) sh2 = i;
    }
    const auto &ascent = casinoClimb();
    const float S0 = NJ_HW + 1.7f;  // the level shelf the road needs
    auto blendRoad = [&](const std::vector<vec3> &rd, size_t c1, size_t c2, float x, float z, float y) {
      float W = 1 / 36.f, H = y * W;
      size_t cut[4] = {0, c1, c2, rd.size() - 1};
      for (int k = 0; k < 3; k++) {
        if (cut[k] == cut[k + 1]) continue;
        float bd = 1e9f, by = 0;
        for (size_t q = cut[k]; q < cut[k + 1]; q++) {
          vec3 a = rd[q], e = rd[q + 1] - a;
          float L2 = e.x * e.x + e.z * e.z;
          if (L2 < 1e-6f) continue;
          float t = sat(((x - a.x) * e.x + (z - a.z) * e.z) / L2), dx = x - a.x - e.x * t, dz = z - a.z - e.z * t, d = dx * dx + dz * dz;
          if (d < bd) {
            bd = d;
            by = a.y + e.y * t;
          }
        }
        // The new road has only one leg. Provide a continuous shelf under
        // both shoulders and blend the embankment back into the cliff.
        if (!c1 && !c2) return lerp(by - .04f, y, smooth(NJ_HW + 3.5f, 30.f, sqrtf(bd)));
        float d = std::max(0.f, sqrtf(bd) - S0), w = sat(1.4f - d / 40) / (d * d + .0004f);
        W += w;
        H += w * by;
      }
      return H / W;
    };
    cliff.resize(CX * CZ);
    for (int j = 0; j < CZ; j++)
      for (int i = 0; i < CX; i++) {
        float x = CX0 + i * 2, z = CZ0 + j * 2, y = talus(x, z);
        if (z >= ascent.back().z - 30 && z <= ascent.front().z + 30 && x > CX0)
          y = blendRoad(ascent, 0, 0, x, z, y);
        if (z > -80 && z < 230 && x > brink(z)) y = blendRoad(r, h1, h2, x, z, y);
        if (z > 790 && z < 1055 && x > brink(z)) y = blendRoad(rs, sh1, sh2, x, z, y);
        if (x > -1308) y = NJ_LOW;
        cliff[j * CX + i] = y;
      }
    pit.resize(PX * PZ);
    rut.resize(PX * PZ);
    std::vector<float> bd(PX * PZ, 1e9f), by(PX * PZ, 0);
    const auto &c = njCourse();
    for (auto &q : c.p) {
      int a = (int)(q.x - PIT_X0), b = (int)(q.z - PIT_Z0);
      for (int j = std::max(0, b - 9); j <= std::min(PZ - 1, b + 10); j++)
        for (int i = std::max(0, a - 9); i <= std::min(PX - 1, a + 10); i++) {
          float dx = PIT_X0 + i - q.x, dz = PIT_Z0 + j - q.z, d = dx * dx + dz * dz;
          if (d < bd[j * PX + i]) {
            bd[j * PX + i] = d;
            by[j * PX + i] = q.y;
          }
        }
    }
    for (int j = 0; j < PZ; j++)
      for (int i = 0; i < PX; i++) {
        float x = PIT_X0 + i, z = PIT_Z0 + j, w = 5 * landNoise(x * .05f, z * .05f),
              e = std::min(std::min(x - PIT_X0, PIT_X1 - x), std::min(z - PIT_Z0, PIT_Z1 - z)) - w;
        auto face = [](float a) { return smooth(0, 2.2f, a); };  // two benches cut into the rock, then the floor
        float d0 = sqrtf(bd[j * PX + i]);
        rut[j * PX + i] = d0;
        float y = NJ_Y - 7 * face(e - 3) - 7 * face(e - 14);
        float rx = x - (PIT_X0 + 12);
        if (fabsf(rx) < 9 && z < PIT_Z0 + 106)
          y = lerp(NJ_Y - 14 * smooth(4, 104, z - PIT_Z0), y, smooth(6, 9, fabsf(rx)));  // the haul road down from the north
        if (e > 17) y += .8f * (landNoise(x * .09f, z * .09f) - .5f) * sat((e - 17) / 6);
        float d = d0;
        if (d < 9) {
          float t = PIT_Y + .1f + by[j * PX + i];
          y = lerp(t, y, smooth(4.6f, 8.6f, d));
        }
        pit[j * PX + i] = y;
      }
    for (size_t k = 0; k + 12 < c.p.size(); k += 2) {  // banked walls on the outside of the bends
      vec3 a = c.p[k + 6] - c.p[k], b = c.p[k + 12] - c.p[k + 6];
      float t = cross(flat(a), flat(b)).y;
      if (fabsf(t) < .5f) continue;
      vec3 q = c.p[k + 6], o = norm(vec3{-a.z, 0, a.x}) * (t > 0 ? 1.f : -1.f);
      for (float s = 2; s < 8.5f; s += .5f)
        for (float f = -1; f <= 1; f += .5f) {
          vec3 g = q + o * s + norm(flat(a)) * f;
          int i = (int)roundf(g.x - PIT_X0), j = (int)roundf(g.z - PIT_Z0);
          if (i < 0 || j < 0 || i >= PX || j >= PZ) continue;
          float h = PIT_Y + .1f + q.y + 2.3f * powf(sat((s - 1.6f) / 4.4f), 1.7f) * smooth(8.5f, 7, s);
          pit[j * PX + i] = std::max(pit[j * PX + i], h);
        }
    }
  }
};
inline const NjLand &njLand() {
  static const NjLand l;
  return l;
}
#include "core/golf_course.inl"
static float njY(float x, float z) {
  float ns = njShoreX(z);
  if (x > ns) {
    if (onFill(x, z)) return NJ_LOW;
    if (onNorthShoal(x, z)) return northShoalY(x, z);
    return RIVERBED;
  }
  if (x > -1308) {
    if (ns > NJ_SHORE + 4.f && x > ns - 7.f && !onFill(x, z)) {
      float t = sat((x - (ns - 7.f)) / 7.f);
      return lerp(NJ_LOW, WATER_Y + .25f, t * t);
    }
    return NJ_LOW;
  }
  if (x > NjLand::CX0) return njLand().cliffY(x, z);
  return inPit(x, z) ? njLand().pitY(x, z) : Golf::inside(x, z) ? Golf::land().y(x, z) : NJ_Y;
}

static float parkHill(float x, float z) {
  float e = std::min(std::min(x - PARK_X0, PARK_X1 - x), std::min(PARK_Z1 - z, z - PARK_Z0));
  if (e <= 0) return 0;
  float f = smooth(0, 42, e), h = 2.3f + 2.0f * sinf(x * .023f + 1.1f) * sinf(z * .027f) + 1.2f * sinf(x * .049f + z * .033f) + .5f * sinf(x * .11f - z * .09f);
  float d = len(vec2{x, z} - POND);
  return lerp(CURB, h, f) * smooth(POND_R * .8f, POND_R + 26, d) - 1.6f * smooth(POND_R + 2, POND_R - 14, d);
}
// Both waterfront paths stay below the hills. The northern clearing is flat
// under the keeper's house and lamp. The lookout sits on a small rock shelf.
static inline float northwoodY(float x, float z) {
  if (z >= stZ(ST_HI) - 12) return 0;
  float edge = std::min(x - westShoreX(z), eastShoreX(z) - x);
  float h = (9 + 3.2f * sinf(.022f*x + .018f*z) + 2.4f * cosf(.035f*z - .015f*x))
            * smooth(18, 110, edge) * smooth(-1912, -2050, z) * smooth(-2260, -2150, z);
  return lerp(8.f, h, smooth(14, 53, len(vec2{x - 510, z + 2120})));
}
// Height of the land itself (no kerbs, decks or buildings).
static float terrainY(float x, float z) {
  float sw = westShoreX(z), se = eastShoreX(z);
  if ((z <= stZ(ST_TIP) || z >= stZ(ST_POINT)) && x > njShoreX(z) && x < queensShoreX(z)) return RIVERBED;
  if (x >= sw && x <= se) return inPark(x, z) ? parkHill(x, z) : northwoodY(x, z);
  if (x > se) return onRoosevelt(x, z) ? 1.2f : x >= queensShoreX(z) ? 0.4f : RIVERBED;
  return njY(x, z);
}
static inline bool terrainFlat(float x, float z) {
  float sw = westShoreX(z), se = eastShoreX(z);
  if (x >= sw && x <= se) return !inPark(x, z) && z >= stZ(ST_HI) - 12;
  if (x > se) return !onRoosevelt(x, z);
  if (x < NjLand::CX0) return !inPit(x, z) && !Golf::inside(x, z);
  return false;
}
static vec3 terrainN(float x, float z) {
  if (terrainFlat(x, z)) return {0, 1, 0};
  const float e = .4f;
  return norm(vec3{terrainY(x - e, z) - terrainY(x + e, z), 2 * e, terrainY(x, z - e) - terrainY(x, z + e)});
}
static inline float waterY(float x, float z) {
  if (Golf::inside(x, z)) return Golf::land().water(x, z);
  return inRiver(x, z) ? WATER_Y : len(vec2{x, z} - POND) < POND_R + 6 && inPark(x, z) ? POND_Y : -1e9f;
}  // surface height, or far below when there is none
static inline bool underground(vec3 p);  // metro_map.inl: the tunnel below and the metro
static inline float waterY(vec3 p) { return underground(p) ? -1e9f : waterY(p.x, p.z); }

// ---- blocks ----------------------------------------------------------------
// Block (i, n) lies between avenues i and i+1 and between street n+1 (north) and street n (south).
enum Special {
  BK_CITY,
  BK_SKATE,
  BK_TIMES,
  BK_EMPIRE,
  BK_HERALD,
  BK_GARDEN,
  BK_POST,
  BK_BRYANT,
  BK_ROCK,
  BK_MOMA,
  BK_PATRICK,
  BK_CENTRAL,
  BK_CHRYSLER,
  BK_CITICORP,
  BK_PLAZA,
  BK_CARNEGIE,
  BK_PORTAUTH,
  BK_JAVITS,
  BK_LEVER,
  BK_CIRCLE,
  BK_PARK,
  BK_HELMSLEY,
  BK_EXT_START,
#define GRIDLOCK_EXT_LANDMARK(id, slug, av, st, avSpan, stSpan, label, tier) id,
#include "world/ext/landmarks_registry.inc"
#undef GRIDLOCK_EXT_LANDMARK
};
#include "world/ext/world_ext_api.h"
#include "core/casino_city.inl"
enum District { DS_HELLS, DS_THEATER, DS_GARMENT, DS_MIDTOWN, DS_EAST, DS_TURTLE, DS_UPPER, DS_PIERS, DS_PARK, DS_JERSEY, DS_BRIDGE, DS_RIVER, DS_HAMILTON, DS_NORTHWOOD, DS_EAST_RIVER, DS_TUNNEL, DS_LANTERN, DS_FREIGHT, DS_SOUTH, DS_BATTERY };
static const char *DS_NAME[] = {"HELL'S KITCHEN", "THEATER DISTRICT", "GARMENT DISTRICT",     "MIDTOWN",       "MIDTOWN EAST", "TURTLE BAY", "UPPER SIDE",
                                "HUDSON PIERS",   "CENTRAL PARK",     "PALISADE HEIGHTS, NJ", "HUDSON BRIDGE", "HUDSON RIVER",
                                "HAMILTON HEIGHTS", "NORTHWOOD PARK", "EAST RIVER", "PALISADE TUNNEL",
                                "LANTERN DISTRICT", "HUDSON FREIGHT", "SOUTH VILLAGE", "BATTERY PROMENADE"};
typedef std::vector<vec2> Poly;  // convex, counter-clockwise seen from above with x right and z down the page (interior on the left of each edge in x,-z)
struct Block {
  int id, i, n;
  float x0, x1, z0, z1;
  std::vector<Poly> pad;
  int special;
};  // x0..z1: kerb rectangle. pad: its kerb outline, split in two where Broadway passes

static float polyArea(const Poly &p) {
  if (p.size() < 3) return 0;
  double a = 0;
  const double ox = p[0].x, oy = p[0].y;
  for (size_t k = 1; k + 1 < p.size(); k++) {
    double ax = p[k].x - ox, ay = p[k].y - oy;
    double bx = p[k + 1].x - ox, by = p[k + 1].y - oy;
    a += ax * by - bx * ay;
  }
  return (float)(a * .5);
}
static Poly clipPoly(const Poly &p, vec2 o, vec2 n) {  // keeps the side where dot(q - o, n) >= 0
  Poly r;
  for (size_t k = 0; k < p.size(); k++) {
    vec2 a = p[k], b = p[(k + 1) % p.size()];
    float da = dot(a - o, n), db = dot(b - o, n);
    if (da >= 0) r.push_back(a);
    if (da * db < 0) r.push_back(a + (b - a) * (da / (da - db)));
  }
  return r;
}
// Moves every edge inwards by its own distance d(edge outward normal).
static Poly insetPoly(const Poly &p, const std::function<float(vec2)> &d) {
  float s = polyArea(p) > 0 ? 1.f : -1.f;
  Poly r = p;
  for (size_t k = 0; k < p.size(); k++) {
    vec2 a = p[k], e = norm(p[(k + 1) % p.size()] - a), in{-e.y * s, e.x * s};
    r = clipPoly(r, a + in * d(in * -1.f), in);
    if (r.size() < 3) return {};
  }
  return r;
}
static int specialAt(int i, int n) {
  if (i == A10 && (n == 46 || n == 47)) return BK_SKATE;
  if ((i == A8 || i == A7) && n >= 42 && n <= 46) return BK_TIMES;
  if (i == A6 && n == 33) return BK_EMPIRE;
  if (i == A7 && n == 34) return BK_HERALD;
  if (i == A8 && n == 33) return BK_GARDEN;
  if (i == A9 && n == 33) return BK_POST;
  if (i == A6 && (n == 40 || n == 41)) return BK_BRYANT;
  if (i == A6 && n >= 48 && n <= 50) return BK_ROCK;
  if (i == A6 && n == 53) return BK_MOMA;
  if (i == A5 && n == 50) return BK_PATRICK;
  if (i == APARK && (n == 42 || n == 43)) return BK_CENTRAL;
  if ((i == AMAD || i == APARK) && n == 45) return BK_HELMSLEY;
  if (i == ALEX && n == 42) return BK_CHRYSLER;
  if (i == ALEX && n == 53) return BK_CITICORP;
  if (i == A6 && n == 58) return BK_PLAZA;
  if (i == A7 && n == 56) return BK_CARNEGIE;
  if (i == A9 && (n == 40 || n == 41)) return BK_PORTAUTH;
  if (i == A12 && n >= 34 && n <= 37) return BK_JAVITS;
  if (i == APARK && (n == 52 || n == 53)) return BK_LEVER;
  if (i == A8 && n == 58) return BK_CIRCLE;
  if (i >= A8 && i <= A6 && n >= 59 && n < 66) return BK_PARK;
  if (int ext = extLandmarkSpecialAt(i, n); ext != BK_CITY) return ext;
  return BK_CITY;
}
static int districtAt(vec3 p) {
  if (inUnderRiverTunnel(p) && p.y < -1.f) return DS_TUNNEL;
  if (p.x < njShoreX(p.z) || onFill(p.x, p.z)) return DS_JERSEY;
  if (fabsf(p.z - BR_Z) < 16 && p.x < BR_X0 && p.y > 4) return DS_BRIDGE;
  if (p.z <= stZ(ST_TIP)) return p.x < TIP_X ? DS_RIVER : DS_EAST_RIVER;
  if (p.z >= stZ(ST_POINT)) return p.x < SOUTH_X ? DS_RIVER : DS_EAST_RIVER;
  if (p.x > eastShoreX(p.z)) return DS_EAST_RIVER;
  if (p.x < westShoreX(p.z)) return p.z >= stZ(ST_FULL) && p.z <= stZ(32) && p.y > -1 ? DS_PIERS : DS_RIVER;
  if (p.z < stZ(ST_HI) - stHW(ST_HI)) return DS_NORTHWOOD;
  if (p.z <= stZ(68)) return DS_HAMILTON;
  if (inPark(p.x, p.z)) return DS_PARK;
  if (p.z > stZ(ST_LO) + stHW(ST_LO)) return DS_BATTERY;
  if (p.z > stZ(34) && p.z < stZ(29) && p.x >= avX(A5) && p.x < avX(ALEX)) return DS_LANTERN;
  if (p.z > stZ(34) && p.z < stZ(29) && p.x < avX(A9) && p.x > avX(A12)) return DS_FREIGHT;
  if (p.z > stZ(ST_SOUTH)) return DS_SOUTH;
  if (p.x < avX(A12) + 14) return DS_PIERS;
  float n = 47 - p.z / ST_P;
  if (n > 59) return DS_UPPER;
  if (p.x < avX(A8)) return n < 41 ? DS_GARMENT : DS_HELLS;
  if (p.x < avX(A6)) return n < 40 ? DS_GARMENT : DS_THEATER;
  if (p.x < avX(APARK)) return DS_MIDTOWN;
  return p.x > avX(A3) && n < 51 && n > 40 ? DS_TURTLE : DS_EAST;
}

// ---- roads, lanes and signals ----------------------------------------------
enum RoadKind { RK_AVENUE, RK_STREET, RK_BROADWAY, RK_BRIDGE, RK_JERSEY, RK_TUNNEL };
struct Road {
  const char *name;
  RoadKind kind;
  std::vector<vec3> p;
  float hw;
  std::vector<float> fwd, back;
  float spd;
  int n0, n1;
};  // one stretch between two junctions. fwd/back: lane offsets from the centre line, measured to the right of each lane's own heading, inner lane first
struct Lane {
  std::vector<vec3> p;
  std::vector<float> d;
  float len = 0, spd = 12;
  int road = -1, idx = 0, n0 = -1, n1 = -1, phase = 0, left = -1, right = -1, turn = 0;
  bool link = false;
  std::vector<int> next;
};  // link: a path across a junction. turn: -1 left, 0 straight, 1 right, 2 U
struct Junction {
  vec3 p;
  float rx = 8, rz = 6, off = 0;
  bool signal = false;
  std::vector<int> in, out;
};
enum Signal { SG_GREEN, SG_YELLOW, SG_RED };

struct RoadMap {
  std::vector<Junction> node;
  std::vector<Road> road;
  std::vector<Lane> lane;
  std::vector<Block> block;
  int blockIndex[AV_N - 1][ST_HI];  // -1 outside the tapered grid
  int grid[AV_N][ST_HI + 1], join = -1;  // join: where the ramps meet the bridge
  std::vector<std::vector<int>> bin;
  static constexpr float BIN = 48;
  static const int BX = 82 + NJ_EXTENSION / 48, BZ = 54 + (NORTH_EXTENSION + SOUTH_EXTENSION) / 48;  // lanes hashed by where they pass

  static void seal(Lane &l) {
    l.d.assign(l.p.size(), 0);
    for (size_t k = 1; k < l.p.size(); k++) l.d[k] = l.d[k - 1] + len(l.p[k] - l.p[k - 1]);
    l.len = l.d.back();
  }
  vec3 at(int id, float s, vec3 *dir = nullptr) const {
    const Lane &l = lane[id];
    s = clampf(s, 0, l.len);
    size_t k = 1;
    while (k + 1 < l.p.size() && l.d[k] < s) k++;
    vec3 e = l.p[k] - l.p[k - 1];
    float L = l.d[k] - l.d[k - 1];
    if (dir) *dir = norm(e);
    return l.p[k - 1] + e * (L > 1e-4f ? (s - l.d[k - 1]) / L : 0);
  }
  static int binOf(float x, float z) {
    int a = (int)floorf((x - MAP_X0) / BIN), b = (int)floorf((z - MAP_Z0) / BIN);
    return a < 0 || b < 0 || a >= BX || b >= BZ ? -1 : b * BX + a;
  }
  // Nearest lane to a point; dir (optional) prefers lanes heading that way. Links are skipped unless asked for.
  int nearest(vec3 p, float *s = nullptr, vec3 dir = {0, 0, 0}, bool links = false, float maxD = 30) const {
    int best = -1;
    float bd = maxD, bs = 0;
    for (int dz = -1; dz <= 1; dz++)
      for (int dx = -1; dx <= 1; dx++) {
        int b = binOf(p.x + dx * BIN, p.z + dz * BIN);
        if (b < 0) continue;
        for (int id : bin[b]) {
          const Lane &l = lane[id];
          if (l.link && !links) continue;
          for (size_t k = 1; k < l.p.size(); k++) {
            vec3 e = l.p[k] - l.p[k - 1];
            float L2 = dot(e, e);
            if (L2 < 1e-6f) continue;
            float t = sat(dot(p - l.p[k - 1], e) / L2);
            float d = len(p - (l.p[k - 1] + e * t));
            if (dot(dir, dir) > 0 && dot(norm(e), dir) < .2f) d += 14;
            if (d < bd) {
              bd = d;
              best = id;
              bs = l.d[k - 1] + sqrtf(L2) * t;
            }
          }
        }
      }
    if (s) *s = bs;
    return best;
  }
  // Lanes passing within r of a point.
  void around(vec3 p, float r, std::vector<int> &out, bool links = false) const {
    static std::vector<uint32_t> seen;
    static uint32_t stamp = 0;
    seen.resize(lane.size(), 0);
    stamp++;
    out.clear();
    int a0 = (int)floorf((p.x - r - MAP_X0) / BIN), a1 = (int)floorf((p.x + r - MAP_X0) / BIN), b0 = (int)floorf((p.z - r - MAP_Z0) / BIN),
        b1 = (int)floorf((p.z + r - MAP_Z0) / BIN);
    for (int b = std::max(0, b0); b <= std::min(BZ - 1, b1); b++)
      for (int a = std::max(0, a0); a <= std::min(BX - 1, a1); a++)
        for (int id : bin[b * BX + a])
          if (seen[id] != stamp && (links || !lane[id].link)) {
            seen[id] = stamp;
            out.push_back(id);
          }
  }

  // ---- signals: a 44 s cycle, avenues first, set off along each avenue the way it runs, so a platoon can ride the greens ----
  static constexpr float CYCLE = 44, G_AV = 22, G_ST = 14, YEL = 3, ALLRED = 1;
  Signal light(int nd, int phase, float t) const {
    const Junction &j = node[nd];
    if (!j.signal) return SG_GREEN;
    float q = fmodf(t + j.off, CYCLE);
    if (q < 0) q += CYCLE;
    if (phase == 1) q -= G_AV + YEL + ALLRED;
    if (q < 0) return SG_RED;
    float g = phase ? G_ST : G_AV;
    return q < g ? SG_GREEN : q < g + YEL ? SG_YELLOW : SG_RED;
  }
  // May people cross in front of traffic of this phase, and will they make it? (the other phase has the green)
  bool walk(int nd, int phase, float t, float need = 7) const {
    return light(nd, phase, t) == SG_RED && light(nd, 1 - phase, t) == SG_GREEN && light(nd, 1 - phase, t + need) != SG_RED;
  }

  int addNode(vec3 p, float rx, float rz, bool sig) {
    Junction j;
    j.p = p;
    j.rx = rx;
    j.rz = rz;
    j.signal = sig;
    j.off = p.z / 13.f + (fabsf(p.x) > 1200 ? 9 : 0);
    node.push_back(j);
    return (int)node.size() - 1;
  }
  // Lays a stretch of road between two junctions and its lanes, trimmed back to the stop lines.
  void addRoad(const char *name, RoadKind k, std::vector<vec3> p, float hw, std::vector<float> fwd, std::vector<float> back, float spd, int a, int b) {
    Road r{name, k, std::move(p), hw, std::move(fwd), std::move(back), spd, a, b};
    int id = (int)road.size();
    road.push_back(r);
    const Road &q = road.back();
    auto trim = [&](std::vector<vec3> v, int na, int nb) {
      auto cut = [&](std::vector<vec3> &w, int nd) {
        const Junction &j = node[nd];
        while (w.size() > 2 && fabsf(w[1].x - j.p.x) < j.rx + 4 && fabsf(w[1].z - j.p.z) < j.rz + 4) w.erase(w.begin());
        vec3 d = w[1] - w[0];
        float L = len(d);
        d = d / L;
        float t = std::min(fabsf(d.x) > .01f ? (j.rx + 4.2f) / fabsf(d.x) : 1e9f, fabsf(d.z) > .01f ? (j.rz + 4.2f) / fabsf(d.z) : 1e9f);
        w[0] += d * std::min(t, L * .45f);
      };
      cut(v, na);
      std::reverse(v.begin(), v.end());
      cut(v, nb);
      std::reverse(v.begin(), v.end());
      return v;
    };
    for (int s = 0; s < 2; s++) {
      const auto &of = s ? q.back : q.fwd;
      std::vector<vec3> c = q.p;
      int na = a, nb = b;
      if (s) {
        std::reverse(c.begin(), c.end());
        std::swap(na, nb);
      }
      int first = (int)lane.size();
      for (size_t k2 = 0; k2 < of.size(); k2++) {
        Lane l;
        l.road = id;
        l.idx = (int)k2;
        l.n0 = na;
        l.n1 = nb;
        l.spd = spd;
        std::vector<vec3> v = c;
        for (size_t m = 0; m < c.size(); m++) {
          vec3 d = norm(flat(c[std::min(m + 1, c.size() - 1)] - c[m ? m - 1 : 0]));
          v[m] = c[m] + vec3{-d.z, 0, d.x} * of[k2];
        }
        std::vector<vec3> t = trim(v, na, nb);
        std::vector<vec3> fine;
        for (size_t m = 0; m + 1 < t.size(); m++) {
          vec3 e = t[m + 1] - t[m];
          int n = std::max(1, (int)(len(e) / 24));
          for (int z = 0; z < n; z++) fine.push_back(t[m] + e * ((float)z / n));
        }
        fine.push_back(t.back());
        l.p = fine;
        vec3 d = norm(flat(t.back() - t[t.size() - 2]));
        l.phase = fabsf(d.z) >= fabsf(d.x) ? 0 : 1;
        seal(l);
        if (k2) {
          l.left = first + (int)k2 - 1;
          lane[first + k2 - 1].right = first + (int)k2;
        }
        node[na].out.push_back((int)lane.size());
        node[nb].in.push_back((int)lane.size());
        lane.push_back(l);
      }
    }
  }
  // Fastest way by car from a to b as points along the lanes, ends included. A few milliseconds: ask when the goal changes or every second or so, not every
  // tick. Empty when there is none.
  std::vector<vec3> route(vec3 a, vec3 b, vec3 heading = {0, 0, 0}) const {
    float sa = 0, sb = 0;
    int la = nearest(a, &sa, heading, true, 60), lb = nearest(b, &sb, {0, 0, 0}, false, 60);
    std::vector<vec3> out;
    if (la < 0) la = nearest(a, &sa, {0, 0, 0}, true, 90);
    if (la < 0 || lb < 0) return out;
    std::vector<float> best(lane.size(), 1e9f);
    std::vector<int> from(lane.size(), -1);
    typedef std::pair<float, int> Q;
    std::vector<Q> h;
    auto push = [&](float c, int id) {
      h.push_back({-c, id});
      std::push_heap(h.begin(), h.end());
    };
    auto cost = [&](int id) {
      const Lane &l = lane[id];
      return l.len / std::max(4.f, l.spd) + (l.link ? 1.f + (l.turn == 2 ? 9 : l.turn != 0) : 0);
    };
    bool direct = la == lb && sb >= sa;
    if (!direct) {
      best[la] = 0;
      push(0, la);
      while (!h.empty()) {
        std::pop_heap(h.begin(), h.end());
        float c = h.back().first;
        int id = h.back().second;
        h.pop_back();
        if (-c > best[id]) continue;
        if (id == lb && id != la) break;
        auto relax = [&](int n, float w) {
          if (n < 0) return;
          float d = -c + w;
          if (d < best[n] || (n == lb && n == la && from[n] < 0 && d > 0)) {
            best[n] = n == la ? best[n] : d;
            from[n] = id;
            if (n != la) push(d, n);
          }
        };
        for (int n : lane[id].next) relax(n, cost(id));
        if (!lane[id].link) {
          relax(lane[id].left, 1.5f);
          relax(lane[id].right, 1.5f);
        }
      }
      if (from[lb] < 0) return out;
    }
    std::vector<int> ids{lb};
    if (!direct)
      for (int id = from[lb]; id >= 0 && ids.size() < 4000; id = from[id]) {
        ids.push_back(id);
        if (id == la) break;
      }
    std::reverse(ids.begin(), ids.end());
    out.push_back(a);
    for (size_t k = 0; k < ids.size(); k++) {
      const Lane &l = lane[ids[k]];
      bool side = k + 1 < ids.size() && (ids[k + 1] == l.left || ids[k + 1] == l.right);
      float s0 = k ? 0 : sa, s1 = ids[k] == lb && k + 1 == ids.size() ? sb : l.len;
      if (side) s1 = std::max(s0, l.len * .4f);
      for (size_t j = 0; j < l.p.size(); j++)
        if (l.d[j] >= s0 && l.d[j] <= s1) out.push_back(l.p[j]);
    }
    out.push_back(b);
    return out;
  }
  void link(int a, int b, int nd, int turn) {
    Lane l;
    l.link = true;
    l.turn = turn;
    l.n0 = l.n1 = nd;
    l.road = lane[b].road;
    l.phase = lane[a].phase;
    l.idx = lane[b].idx;
    l.spd = turn == 0 ? lane[a].spd : turn == 2 ? 4.f : 6.5f;
    vec3 p0 = lane[a].p.back(), p1 = lane[b].p[0], d0 = norm(p0 - lane[a].p[lane[a].p.size() - 2]), d1 = norm(lane[b].p[1] - p1);
    float L = len(p1 - p0), k = turn == 0 ? L * .33f : L * .52f;
    if (turn == 2) {  // the end of a road: swing out to the right, then round in a circle a real car can follow
      vec3 n{-d0.z, 0, d0.x}, mid = (p0 + p1) * .5f;
      float R = std::max(4.9f, L * .5f), F = std::max(6.f, dot(node[nd].p - mid, d0) - 2);
      vec3 c = mid + d0 * F, A = c + n * R, B = c - n * R;
      auto curve = [&](vec3 a, vec3 e, vec3 da, vec3 de, int m, int first) {
        float h = len(e - a) * .4f;
        for (int i = first; i <= m; i++) {
          float t = (float)i / m, u = 1 - t;
          l.p.push_back(a * (u * u * u) + (a + da * h) * (3 * u * u * t) + (e - de * h) * (3 * u * t * t) + e * (t * t * t));
        }
      };
      curve(p0, A, d0, d0, 6, 0);
      for (int i = 1; i < 10; i++) {
        float a = PI * i / 10;
        l.p.push_back(c + n * (cosf(a) * R) + d0 * (sinf(a) * R));
      }
      curve(B, p1, d0 * -1.f, d1, 6, 0);
      seal(l);
      l.next = {b};
      lane[a].next.push_back((int)lane.size());
      lane.push_back(l);
      return;
    }
    const vec3 rc{264, 0, -912};
    if (len(node[nd].p - rc) < 1) {  // the rotary: everybody goes counter-clockwise round the column
      auto ang = [&](vec3 p) { return atan2f(p.z - rc.z, p.x - rc.x); };
      float a0 = ang(p0), sw = a0 - ang(p1), ring = l.idx == 0 ? 6.3f : 8.9f;  // between the column and the crossings, off both
      while (sw <= 0) sw += TAU;
      l.spd = 6.5f;
      const float in = std::min(.6f, sw * .3f), a1 = a0 - in, a2 = a0 - sw + in;
      auto at = [&](float a) { return rc + vec3{cosf(a), 0, sinf(a)} * ring; };
      auto way = [](float a) { return vec3{sinf(a), 0, -cosf(a)}; };
      auto bend = [&](vec3 p, vec3 q, vec3 dp, vec3 dq) {
        const float h = len(q - p) * .38f;
        for (int i = 0; i < 6; i++) {
          const float t = i / 6.f, u = 1 - t;
          l.p.push_back(p * (u * u * u) + (p + dp * h) * (3 * u * u * t) + (q - dq * h) * (3 * u * t * t) + q * (t * t * t));
        }
      };  // curve in, round, curve out
      bend(p0, at(a1), d0, way(a1));
      for (int i = 0, m = std::max(1, (int)((a1 - a2) / .25f)); i < m; i++) l.p.push_back(at(a1 + (a2 - a1) * i / m));
      bend(at(a2), p1, way(a2), d1);
      l.p.push_back(p1);
      seal(l);
      l.next = {b};
      lane[a].next.push_back((int)lane.size());
      lane.push_back(l);
      return;
    }
    int n = turn == 0 ? 3 : 9;
    for (int i = 0; i <= n; i++) {
      float t = (float)i / n, u = 1 - t;
      l.p.push_back(p0 * (u * u * u) + (p0 + d0 * k) * (3 * u * u * t) + (p1 - d1 * k) * (3 * u * t * t) + p1 * (t * t * t));
      if (nd == join && fabsf(l.p.back().z - BR_Z) < BR_HW + 4) l.p.back().y = bridgeY(l.p.back().x);
    }
    seal(l);
    l.next = {b};
    lane[a].next.push_back((int)lane.size());
    lane.push_back(l);
  }
  void connect() {  // allowed movements across every junction
    for (int nd = 0; nd < (int)node.size(); nd++)
      for (int a : std::vector<int>(node[nd].in)) {
        struct C {
          int b, turn;
        };
        std::vector<C> c;
        vec3 da;
        at(a, lane[a].len, &da);
        int na = (int)(lane[a].right < 0), nl = (int)(lane[a].left < 0);
        for (int b : node[nd].out) {
          vec3 db;
          at(b, 0, &db);
          float ang = atan2f(da.x * db.z - da.z * db.x, dot(flat(da), flat(db)));
          if (road[lane[b].road].n0 == road[lane[a].road].n0 && lane[b].road == lane[a].road) {
            c.push_back({b, 2});
            continue;
          }
          int t = fabsf(ang) < .62f ? 0 : ang > 0 ? 1 : -1;
          if (fabsf(ang) > 2.8f) t = 2;
          if (nd == join && ((t != 0 && t != 1) || road[lane[a].road].hw + road[lane[b].road].hw < BR_HW)) continue;
          c.push_back({b, t});
        }
        for (int pass = 0; pass < 3 && lane[a].next.empty(); pass++)
          for (auto &q : c) {
            const Lane &lb = lane[q.b];
            bool ok = q.turn == 0    ? (lb.idx == lane[a].idx || (lane[a].idx > lb.idx && lb.right < 0))
                      : q.turn == 1  ? na && lb.right < 0
                      : q.turn == -1 ? nl && lb.left < 0
                                     : false;
            vec3 pa = lane[a].p.back();
            const RoadKind ka = road[lane[a].road].kind, kb = road[lb.road].kind;
            if (q.turn == 0 && ka != kb && (ka == RK_BROADWAY || kb == RK_BROADWAY)) {
              vec3 dv = da;
              if (kb != RK_BROADWAY) at(q.b, 0, &dv);
              const bool rt = dot(lb.p[0] - pa, vec3{-dv.z, 0, dv.x}) > 0;
              ok = kb == RK_BROADWAY ? (rt ? na : nl) : (rt ? lb.left : lb.right) < 0;
            }
            ok &= dot(lb.p[0] - pa, da) > 1.5f;  // from Broadway to the avenue beside it, or back, by the lanes next to each other, so that nobody cuts across
            if (pass == 1) ok = q.turn != 2 && (q.turn == 1 ? lb.right < 0 : q.turn == -1 ? lb.left < 0 : lb.right < 0);
            if (pass == 2) ok = q.turn == 2 && lb.left < 0;
            if (ok) link(a, q.b, nd, q.turn);
          }
      }
  }
  void build() {
    for (auto &g : grid)
      for (int &v : g) v = -1;
    for (int i = 0; i < AV_N; i++)
      for (int n = ST_LO; n <= ST_HI; n++) {
        if (!streetNode(i, n)) continue;
        grid[i][n] = addNode({avX(i), 0, stZ(n)}, avHW(i), stHW(n), !(n == 57 && i < A10));
        if (avDir(i) < 0) node[grid[i][n]].off = -stZ(n) / 13.f;
      }
    std::vector<int> bw(ST_HI + 1, -1);
    for (int n = 34; n <= 59; n++) {
      float x = bwayX(stZ(n));
      int near = -1;
      for (int i = 0; i < AV_N; i++)
        if (fabsf(x - avX(i)) < 27) near = i;
      bw[n] = near >= 0 ? grid[near][n] : addNode({x, 0, stZ(n)}, BWAY_HW + 1, stHW(n), true);
      if (near < 0) node[bw[n]].off = -stZ(n) / 13.f;
    }
    int tunE = addNode({avX(A11), 0, TUN_Z}, avHW(A11), 10.f, true);
    node[tunE].off = -TUN_Z / 13.f;
    const std::vector<float> one3 = {-3.5f, 0, 3.5f}, two2 = {-1.8f, 1.8f};
    for (int i = 0; i < AV_N; i++)
      for (int n = ST_LO; n < ST_HI; n++) {
        int s = grid[i][n], u = grid[i][n + 1];
        if (s < 0 || u < 0) continue;
        if (i == A11 && n == 33) {
          addRoad(AV_NAME[i], RK_AVENUE, {node[u].p, node[tunE].p}, avHW(i), one3, {}, 13.5f, u, tunE);
          addRoad(AV_NAME[i], RK_AVENUE, {node[tunE].p, node[s].p}, avHW(i), {2.0f, 5.2f}, {2.2f}, 13.5f, tunE, s);
          continue;
        }
        vec3 a = node[s].p, b = node[u].p;
        int d = avDir(i);
        float v = i == A12 ? 19.f : 13.5f;
        if (d == 0) {
          std::vector<float> o = i == A12 ? std::vector<float>{3.1f, 6.6f, 10.1f} : std::vector<float>{3.3f, 6.7f};
          addRoad(AV_NAME[i], RK_AVENUE, {a, b}, avHW(i), o, o, v, s, u);
        } else if (d > 0)
          addRoad(AV_NAME[i], RK_AVENUE, {a, b}, avHW(i), one3, {}, v, s, u);
        else
          addRoad(AV_NAME[i], RK_AVENUE, {b, a}, avHW(i), one3, {}, v, u, s);
      }
    static char names[ST_HI + 1][16];
    for (int n = ST_LO; n <= ST_HI; n++) {
      snprintf(names[n], 16, "%d ST", n);
      std::vector<std::pair<float, int>> k;
      for (int i = 0; i < AV_N; i++)
        if (grid[i][n] >= 0) k.push_back({avX(i), grid[i][n]});
      if (n <= 59 && n >= 34 && bw[n] >= 0) {
        bool own = true;
        for (auto &q : k) own &= q.second != bw[n];
        if (own) k.push_back({node[bw[n]].p.x, bw[n]});
      }
      std::sort(k.begin(), k.end());
      for (size_t q = 0; q + 1 < k.size(); q++) {
        float x0 = k[q].first, x1 = k[q + 1].first;
        if ((n == 47 && x0 == avX(A10)) || (n == 41 && x0 == avX(A6))) continue;
        if (n == 57 && x1 <= avX(A10) + 1) continue;
        if (x1 - x0 > AV_P + 1) continue;
        vec3 a = node[k[q].second].p, b = node[k[q + 1].second].p;
        int d = stDir(n);
        float hw = stHW(n), v = hw > 7 ? 13.f : 10.f;
        if (d == 0) {
          std::vector<float> o = hw > 7 ? std::vector<float>{1.9f, 5.2f} : std::vector<float>{1.8f};
          addRoad(names[n], RK_STREET, {a, b}, hw, o, o, v, k[q].second, k[q + 1].second);
        } else if (d > 0)
          addRoad(names[n], RK_STREET, {a, b}, hw, two2, {}, v, k[q].second, k[q + 1].second);
        else
          addRoad(names[n], RK_STREET, {b, a}, hw, two2, {}, v, k[q + 1].second, k[q].second);
      }
    }
    for (int n = 59; n > 34; n--) {
      int a = bw[n], b = bw[n - 1];
      if (a < 0 || b < 0 || a == b) continue;
      vec3 pa = node[a].p, pb = node[b].p;
      auto snap = [&](int nd, float z) {
        return vec3{bwayX(z), 0, z};
        (void)nd;
      };
      addRoad("BROADWAY", RK_BROADWAY, {snap(a, pa.z), snap(b, pb.z)}, BWAY_HW, {-1.9f, 1.9f}, {}, 11.f, a, b);
    }
    // the crossing and New Jersey
    int nj[3][10];
    for (int i = 0; i < 3; i++)
      for (int k = 0; k < 10; k++)
        nj[i][k] = addNode({NJ_AV[i], NJ_Y, NJ_ST[k]}, NJ_HW + 1, i < 2 && k == 2 ? BR_HW + 1 : NJ_HW + 1,
                           (i == 0 && (k == 2 || k == 8)) || (i == 1 && k == 2) || (i == 2 && (k == 2 || k == 5)));
    const std::vector<float> three = {2.1f, 5.2f, 8.3f}, one = {1.9f};
    join = addNode({BR_JOIN.x, bridgeY(BR_JOIN.x), BR_Z}, 13, BR_HW, false);
    std::vector<vec3> dk, dw;
    for (float x = avX(A10); x > BR_JOIN.x + 1; x -= 20) dk.push_back({x, bridgeY(x), BR_Z});
    dk.push_back(node[join].p);
    for (float x = BR_JOIN.x; x > NJ_AV[0]; x -= 20) dw.push_back({x, bridgeY(x), BR_Z});
    dw.push_back({NJ_AV[0], NJ_Y, BR_Z});
    addRoad("HUDSON BRIDGE", RK_BRIDGE, dk, BR_HW, three, three, 24.f, grid[A10][57], join);
    addRoad("HUDSON BRIDGE", RK_BRIDGE, dw, BR_HW, three, three, 24.f, join, nj[0][2]);
    int fork = addNode(RAMP_FORK, 9, 9, false);
    addRoad("WEST SIDE RAMP", RK_BRIDGE, rampUp(), RAMP_HW, one, one, 13.f, grid[A12][52], fork);
    addRoad("WEST SIDE RAMP", RK_BRIDGE, rampOff(), SPUR_HW, {0}, {}, 12.f, join, fork);
    addRoad("BRIDGE RAMP", RK_BRIDGE, rampOn(), SPUR_HW, {0}, {}, 12.f, fork, join);
    for (int i = 0; i < 3; i++)
      for (int k = 0; k + 1 < 10; k++)
        addRoad(NJ_AV_NAME[i], RK_JERSEY, {node[nj[i][k]].p, node[nj[i][k + 1]].p}, NJ_HW, one, one, 13.f, nj[i][k], nj[i][k + 1]);
    static const char *NS[10] = {"PLEASANT AV", "HIGHWOOD AV", "BRIDGE PLAZA", "HIGHPOINT AV", "DUER PL",
                                 "LIBERTY PL",  "OAK ST",      "MAPLE ST",     "PERSHING RD",  "EDGEWATER ST"};
    for (int k = 0; k < 10; k++)
      for (int i = 0; i < 2; i++) {
        bool toll = k == 2 && i == 0;
        std::vector<float> o = toll ? std::vector<float>{8.8f, 14.2f} : one;
        addRoad(NS[k], RK_JERSEY, {node[nj[i][k]].p, node[nj[i + 1][k]].p}, toll ? TOLL_HW : NJ_HW, o, o, 12.f, nj[i][k], nj[i + 1][k]);
      }
    // Northern NJ plateau extension (Crestview Av & North Bluff Rd)
    int njN[3][2];
    for (int i = 0; i < 3; i++)
      for (int k = 0; k < 2; k++) njN[i][k] = addNode({NJ_AV[i], NJ_Y, NJ_ST_N[k]}, NJ_HW + 1, NJ_HW + 1, false);
    for (int i = 0; i < 3; i++) {
      addRoad(NJ_AV_NAME[i], RK_JERSEY, {node[njN[i][1]].p, node[njN[i][0]].p}, NJ_HW, one, one, 12.f, njN[i][1], njN[i][0]);
      addRoad(NJ_AV_NAME[i], RK_JERSEY, {node[njN[i][0]].p, node[nj[i][0]].p}, NJ_HW, one, one, 13.f, njN[i][0], nj[i][0]);
    }
    static const char *NS_N[2] = {"CRESTVIEW AV", "NORTH BLUFF RD"};
    for (int k = 0; k < 2; k++)
      for (int i = 0; i < 2; i++)
        addRoad(NS_N[k], RK_JERSEY, {node[njN[i][k]].p, node[njN[i + 1][k]].p}, NJ_HW, one, one, 11.f, njN[i][k], njN[i + 1][k]);
    int rN = addNode({RIVER_RD, NJ_LOW, -1330}, 7, 7, false), r0 = addNode({RIVER_RD, NJ_LOW, -1000}, 7, 7, false),
        r1 = addNode({RIVER_RD, NJ_LOW, -40}, 7, 7, false), r2 = addNode({RIVER_RD, NJ_LOW, 560}, 7, 7, false),
        r3 = addNode({YARD_X - 22, NJ_LOW, 560}, 7, 7, false), r4 = addNode({RIVER_RD, NJ_LOW, 860}, 7, 7, false),
        r5 = addNode({RIVER_RD, NJ_LOW, 1018}, 8, 9, true), rOil = addNode({OIL_X - 22, NJ_LOW, 860}, 7, 7, false);
    addRoad("RIVER RD", RK_JERSEY, {node[rN].p, node[r0].p}, NJ_HW, one, one, 13.f, rN, r0);
    addRoad("RIVER RD", RK_JERSEY, {node[r0].p, node[r1].p}, NJ_HW, one, one, 14.f, r0, r1);
    addRoad("RIVER RD", RK_JERSEY, {node[r1].p, node[r2].p}, NJ_HW, one, one, 14.f, r1, r2);
    addRoad("TERMINAL RD", RK_JERSEY, {node[r2].p, node[r3].p}, NJ_HW, one, one, 9.f, r2, r3);
    addRoad("RIVER RD", RK_JERSEY, {node[r2].p, node[r4].p}, NJ_HW, one, one, 14.f, r2, r4);
    addRoad("RIVER RD", RK_JERSEY, {node[r4].p, node[r5].p}, NJ_HW, one, one, 13.f, r4, r5);
    addRoad("REFINERY WHARF", RK_JERSEY, {node[r4].p, node[rOil].p}, NJ_HW, one, one, 9.f, r4, rOil);
    addRoad("PERSHING RD", RK_JERSEY, cliffRoad(), NJ_HW, one, one, 11.f, nj[0][8], r1);
    // Palisade Under-River Tunnel: twin bores from 11th Ave / 33rd St under the Hudson to NJ River Rd / South Cliff Rd
    {
      std::vector<vec3> tp;
      for (float x = avX(A11); x > RIVER_RD + 1.f; x -= 16.f) tp.push_back({x, tunnelY(x), tunnelZ(x)});
      tp.push_back(node[r5].p);
      addRoad("PALISADE TUNNEL", RK_TUNNEL, tp, TUN_HW, {4.6f, 9.6f}, {4.6f, 9.6f}, 21.f, tunE, r5);
    }
    // Palisade Airpark Industrial District, Airport Rd, Foundry Blvd & South Cliff Rd (complete NJ driving loop)
    int apN = addNode({AIRPORT_RD, NJ_Y, -1270}, 7, 7, false),
        bpAir = addNode({AIRPORT_RD, NJ_Y, BR_Z}, 8, 8, true),
        bpWest = addNode({IND_WEST_X, NJ_Y, BR_Z}, 8, 8, false),
        apGate = addNode({AIRPORT_RD, NJ_Y, BR_Z + 460}, 7, 7, false),
        apFrt = addNode({AIRPORT_RD, NJ_Y, IND_ST_M}, 7, 7, false),
        apPer = addNode({AIRPORT_RD, NJ_Y, NJ_ST[8]}, 7, 7, false),
        apEdg = addNode({AIRPORT_RD, NJ_Y, NJ_ST[9]}, 7, 7, false),
        apFnd = addNode({AIRPORT_RD, NJ_Y, IND_ST_S}, 7, 7, false),
        wpFrt = addNode({IND_WEST_X, NJ_Y, IND_ST_M}, 7, 7, false),
        wpEdg = addNode({IND_WEST_X, NJ_Y, NJ_ST[9]}, 7, 7, false),
        wpFnd = addNode({IND_WEST_X, NJ_Y, IND_ST_S}, 7, 7, false),
        fndBg = addNode({NJ_AV[2], NJ_Y, IND_ST_S}, 7, 7, false),
        fndBe = addNode({NJ_AV[0], NJ_Y, IND_ST_S}, 7, 7, false),
        beCliff = addNode({NJ_AV[0], NJ_Y, 820}, 7, 7, false);
    addRoad("BRIDGE PLAZA", RK_JERSEY, {node[nj[2][2]].p, node[bpAir].p}, 8.f, one, one, 15.f, nj[2][2], bpAir);
    addRoad("BRIDGE PLAZA", RK_JERSEY, {node[bpAir].p, node[bpWest].p}, 8.f, one, one, 14.f, bpAir, bpWest);
    addRoad("AIRPORT RD", RK_JERSEY, {node[apN].p, node[bpAir].p}, NJ_HW, one, one, 13.f, apN, bpAir);
    addRoad("AIRPORT RD", RK_JERSEY, {node[bpAir].p, node[apGate].p}, NJ_HW, one, one, 14.f, bpAir, apGate);
    addRoad("AIRPORT RD", RK_JERSEY, {node[apGate].p, node[apFrt].p}, NJ_HW, one, one, 14.f, apGate, apFrt);
    addRoad("AIRPORT RD", RK_JERSEY, {node[apFrt].p, node[apPer].p}, NJ_HW, one, one, 13.f, apFrt, apPer);
    addRoad("AIRPORT RD", RK_JERSEY, {node[apPer].p, node[apEdg].p}, NJ_HW, one, one, 13.f, apPer, apEdg);
    addRoad("AIRPORT RD", RK_JERSEY, {node[apEdg].p, node[apFnd].p}, NJ_HW, one, one, 13.f, apEdg, apFnd);
    addRoad("FREIGHT AVE", RK_JERSEY, {node[apFrt].p, node[wpFrt].p}, NJ_HW, one, one, 12.f, apFrt, wpFrt);
    addRoad("AIRPARK LOOP", RK_JERSEY, {node[bpWest].p, node[wpFrt].p}, NJ_HW, one, one, 13.f, bpWest, wpFrt);
    addRoad("AIRPARK LOOP", RK_JERSEY, {node[wpFrt].p, node[wpEdg].p}, NJ_HW, one, one, 12.f, wpFrt, wpEdg);
    addRoad("AIRPARK LOOP", RK_JERSEY, {node[wpEdg].p, node[wpFnd].p}, NJ_HW, one, one, 12.f, wpEdg, wpFnd);
    addRoad("PERSHING RD", RK_JERSEY, {node[nj[2][8]].p, node[apPer].p}, NJ_HW, one, one, 13.f, nj[2][8], apPer);
    addRoad("EDGEWATER ST", RK_JERSEY, {node[nj[2][9]].p, node[apEdg].p}, NJ_HW, one, one, 13.f, nj[2][9], apEdg);
    addRoad("EDGEWATER ST", RK_JERSEY, {node[apEdg].p, node[wpEdg].p}, NJ_HW, one, one, 12.f, apEdg, wpEdg);
    addRoad("FOUNDRY BLVD", RK_JERSEY, {node[wpFnd].p, node[apFnd].p}, NJ_HW, one, one, 13.f, wpFnd, apFnd);
    addRoad("FOUNDRY BLVD", RK_JERSEY, {node[apFnd].p, node[fndBg].p}, NJ_HW, one, one, 13.f, apFnd, fndBg);
    addRoad("FOUNDRY BLVD", RK_JERSEY, {node[fndBg].p, node[fndBe].p}, NJ_HW, one, one, 14.f, fndBg, fndBe);
    addRoad("BOULEVARD EAST", RK_JERSEY, {node[nj[0][9]].p, node[fndBe].p}, NJ_HW, one, one, 14.f, nj[0][9], fndBe);
    addRoad("BOULEVARD EAST", RK_JERSEY, {node[fndBe].p, node[beCliff].p}, NJ_HW, one, one, 12.f, fndBe, beCliff);
    addRoad("SOUTH CLIFF RD", RK_JERSEY, cliffRoadSouth(), NJ_HW, one, one, 11.f, beCliff, r5);
    // the drive along the East River, joined to the city at 65th, 59th, 42nd and 34th Streets
    {
      static const int st[4] = {65, 59, 42, 34};
      int e[4], end = addNode({EDR_X, 0, 1060}, 7, 7, false);
      const std::vector<float> two = {2.0f, 5.4f};
      for (int k = 0; k < 4; k++) {
        e[k] = addNode({EDR_X, 0, stZ(st[k])}, EDR_HW, stHW(st[k]), true);
        addRoad(names[st[k]], RK_STREET, {node[grid[A1][st[k]]].p, node[e[k]].p}, stHW(st[k]), one, one, 9.f, grid[A1][st[k]], e[k]);
      }
      int seq[5] = {e[0], e[1], e[2], e[3], end};
      for (int k = 0; k < 4; k++) addRoad("EAST RIVER DR", RK_STREET, {node[seq[k]].p, node[seq[k + 1]].p}, EDR_HW, two, two, 17.f, seq[k], seq[k + 1]);
    }
    // Append the bluff streets after the original roads to preserve road IDs.
    {
      namespace cc = CasinoCity;
      int gridNJ[cc::NZ + 1][cc::NX + 1];
      auto street = [&](const char *name, int a, int b, float speed) {
        addRoad(name, RK_JERSEY, {node[a].p, node[b].p}, NJ_HW, one, one, speed, a, b);
      };
      for (int j = 0; j <= cc::NZ; ++j)
        for (int i = 0; i <= cc::NX; ++i) {
          int id = gridNJ[j][i] = addNode({cc::X[i], NJ_Y, cc::Z[j]}, NJ_HW + 1, NJ_HW + 1, cc::signal(i, j));
          if (i) street(cc::streets[j], gridNJ[j][i - 1], id, j == 1 ? 14.f : 11.f);
          if (j) street(cc::avenues[i], gridNJ[j - 1][i], id, 12.f);
        }
      addRoad("OCEAN CITY DR", RK_JERSEY, casinoClimb(), NJ_HW, one, one, 14.f, rN, gridNJ[1][cc::NX]);
      for (int i = 0; i < 3; ++i) street(NJ_AV_NAME[i], gridNJ[cc::NZ][cc::NX - i], njN[i][1], 13.f);
      int west = addNode({cc::X[1], NJ_Y, cc::airportZ}, 7, 7, false);
      street(cc::avenues[1], gridNJ[cc::NZ][1], west, 13.f);
      street(cc::avenues[1], west, apN, 13.f);
      const int club = addNode({Golf::DRIVE_X, NJ_Y, Golf::CIRCLE_Z}, 8, Golf::CIRCLE_R, false);
      addRoad("CLUBHOUSE DR", RK_JERSEY, {node[bpWest].p, node[club].p}, 5.5f, one, one, 8.f, bpWest, club);
    }
    connect();
    bin.assign(BX * BZ, {});
    for (int id = 0; id < (int)lane.size(); id++) {
      int last = -1;
      const Lane &l = lane[id];
      for (float s = 0; s <= l.len + 6; s += 6) {
        vec3 p = at(id, s);
        int b = binOf(p.x, p.z);
        if (b >= 0 && b != last && std::find(bin[b].begin(), bin[b].end(), id) == bin[b].end()) bin[b].push_back(id);
        last = b;
      }
    }
    // Append the new rows so seeds derived from existing block IDs stay stable.
    for (int row = 0; row < ST_HI - ST_LO; ++row) {
      int n = row < ST_HI - ST_SOUTH ? ST_SOUTH + row : ST_HI - 1 - row;
      for (int i = 0; i + 1 < AV_N; i++) {
        blockIndex[i][n] = -1;
        if (i < blockInset(n) || i + 1 >= AV_N - blockInset(n)) continue;
        Block b;
        blockIndex[i][n] = b.id = (int)block.size();
        b.i = i;
        b.n = n;
        b.x0 = avX(i) + avHW(i);
        b.x1 = avX(i + 1) - avHW(i + 1);
        b.z0 = stZ(n + 1) + stHW(n + 1);
        b.z1 = stZ(n) - stHW(n);
        b.special = specialAt(i, n);
        if (b.special == BK_BRYANT) {
          b.z0 = stZ(42) + stHW(42);
          b.z1 = stZ(40) - stHW(40);
        }
        Poly r = {{b.x0, b.z0}, {b.x1, b.z0}, {b.x1, b.z1}, {b.x0, b.z1}};
        vec2 nn{-BWAY_D.y, BWAY_D.x};  // nn points west of Broadway
        float xa = bwayX(b.z0), xb = bwayX(b.z1);
        if (n >= 34 && n <= 58 && std::max(xa, xb) + BWAY_HW > b.x0 && std::min(xa, xb) - BWAY_HW < b.x1) {
          for (float s : {1.f, -1.f}) {
            Poly q = clipPoly(r, vec2{xa, b.z0} + nn * (s * BWAY_HW), nn * s);
            if (q.size() >= 3 && fabsf(polyArea(q)) > 30) b.pad.push_back(q);
          }
        } else
          b.pad.push_back(r);
        block.push_back(b);
      }
    }
  }
  const Block *blockAt(float x, float z) const {
    int i = (int)floorf((x - AV_X0) / AV_P), n = (int)floorf(47 - z / ST_P);
    if (i < 0 || i >= AV_N - 1 || n < ST_LO || n >= ST_HI) return nullptr;
    return blockIndex[i][n] < 0 ? nullptr : &block[blockIndex[i][n]];
  }
  // Street name under a point, for the HUD.
  const char *nameAt(vec3 p) const {
    int l = nearest(p, nullptr, {0, 0, 0}, false, 26);
    return l < 0 ? "" : road[lane[l].road].name;
  }
};
extern RoadMap gMap;

// ---- printing for vehicles ---------------------------------------------------
// Plates, liveries, badges, dials and cracked glass, painted once into the shared atlas before the meshes are built.
struct CarSigns {
  static const int PLATES = 16;
  inline static vec4 plate[PLATES], cabDoor, cabRoof[2], cabMedal, cabAd[3], copDoor, copRear, copRoof, truck[4], truckRear, van[4], busAd[4], busDest[3],
      busNum, dials, radio, crack, shard, badge[8];
  static std::string serial(Rng &r, const char *f) {
    std::string s;
    for (; *f; f++) s += *f == 'A' ? (char)"ABCDEFGHJKLMNPRSTUVWXYZ"[r.i(23)] : *f == '0' ? (char)('0' + r.i(10)) : *f;
    return s;
  }
  static void paint() {
    Rng r(2002);
    auto &A = gAtlas;
    for (int i = 0; i < 4; i++)
      truck[i] = A.add(800, 360, [&](Paint &p) {  // box truck sides
        if (i == 0) {
          p.all(0xf4f2ea);
          p.poly(0x2f6a34, {{0, 0}, {800, 0}, {800, 70}, {420, 130}, {0, 84}});
          p.poly(0xe8b820, {{0, 84}, {420, 130}, {800, 70}, {800, 90}, {420, 156}, {0, 106}});
          p.text("CARUSO & SONS", F_ROCK, 92, 400, 262, 0xa81e1e, 740);
          p.text("FANCY PRODUCE  -  HUNTS POINT, BRONX  -  SINCE 1931", F_HELV, 26, 400, 190, 0x2a2a28, 740);
          for (int k = 0; k < 9; k++) {
            p.disc(k % 3 == 0 ? 0xd2341e : k % 3 == 1 ? 0xe58a1a : 0x9ab82a, 90 + k * 40, 62 + (k % 2) * 16, 24);
            p.disc(0xffffff, 82 + k * 40, 72 + (k % 2) * 16, 6, 5, .5f);
          }
          p.text("TEL 718-555-0144", F_COND, 40, 640, 44, 0xffffff, 280);
        } else if (i == 1) {
          p.all(0x14305c);
          p.poly(0xd8242a, {{0, 0}, {800, 0}, {800, 116}, {0, 72}});
          p.poly(0xffffff, {{0, 72}, {800, 116}, {800, 130}, {0, 86}});
          p.text("FIVE BOROUGH", F_IMPACT, 118, 400, 268, 0xffffff, 740);
          p.text("MOVING & STORAGE", F_IMPACT, 62, 400, 178, 0xf2c21c, 700);
          p.text("5 BOROUGHS - 1 LOW RATE", F_COND, 40, 250, 34, 0xffffff, 400);
          p.text("212-555-0170", F_COND, 62, 630, 52, 0xffffff, 300);
        } else if (i == 2) {
          p.all(0xf2f4f6);
          for (int k = 0; k < 26; k++) p.disc(0x9ad0ea, 30 + r.f() * 740, 20 + r.f() * 120, 8 + r.f() * 22, -1, .5f);
          p.text("POLAR BRAND", F_FUTURA, 104, 400, 262, 0x1a5aa8, 740, 0, 0xffffff, 6);
          p.text("ICE CUBES  -  BLOCK ICE  -  DRY ICE", F_HELV, 36, 400, 180, 0x1a5aa8, 700);
          p.poly(0x2a7ac0, {{0, 0}, {800, 0}, {800, 40}, {560, 88}, {260, 60}, {0, 96}});
          p.text("KEEPING NEW YORK COOL", F_COND, 40, 400, 28, 0xffffff, 700);
        } else {
          p.all(0xe9e6dc);
          p.fill(0x5a2a16, 0, 0, 800, 104);
          p.fill(0xd89a30, 0, 104, 800, 12);
          p.text("Nonna Rosa's", F_BRUSH, 150, 400, 256, 0x7a1f16, 720);
          p.text("BREAD & ROLLS BAKED EVERY NIGHT", F_COPPER, 40, 400, 160, 0x3a2416, 720);
          p.text("ARTHUR AVENUE", F_COPPER, 52, 400, 52, 0xf2e2b8, 700);
        }
        if (i != 1) {
          unsigned tc[] = {0x18181a, 0x2a58c0, 0xb02a86, 0x1f8a4a};
          for (int k = 0; k < 2; k++)
            if (r.chance(.75f))
              p.text(r.chance(.5f)   ? "KROM"
                     : r.chance(.5f) ? "DUSK 5"
                                     : "ZEN2",
                     F_MARK, r.r(34, 64), r.r(110, 690), r.r(26, 60), tc[r.i(4)], 200, 0, 0, 0, r.r(-.15f, .15f));
        }
      });  // no box truck in this city stays clean for long
    for (int i = 0; i < 4; i++)
      busAd[i] = A.add(900, 190, [&](Paint &p) {
        if (i == 0) {
          p.all(0x101014);
          p.poly(0xd41e2c, {{520, 0}, {900, 0}, {900, 190}, {620, 190}});
          p.text("MIDNIGHT FARE", F_IMPACT, 104, 270, 112, 0xffffff, 480);
          p.text("IN THEATERS OCTOBER 18", F_COND, 34, 270, 38, 0xf2c21c, 460);
          p.text("HE KEPT THE METER RUNNING", F_COND, 40, 745, 96, 0xffffff, 250);
        } else if (i == 1) {
          p.all(0xf2b81c);
          p.text("ZIP COLA", F_FUTURA, 128, 250, 98, 0xb0141c, 460, 0, 0xffffff, 10);
          p.text("wake up, New York.", F_MARK, 64, 680, 98, 0x1a1a1a, 380);
        } else if (i == 2) {
          p.all(0x1c6ab8);
          p.text("BUZZLINE", F_HELV, 88, 240, 114, 0xffffff, 420);
          p.text("PAY AS YOU GO WIRELESS", F_COND, 34, 240, 44, 0xcfe8ff, 420);
          p.text("1000 NIGHT MINUTES. FREE.", F_COND, 58, 670, 96, 0xf2f050, 400);
        } else {
          p.all(0xf4f0e6);
          p.fill(0x7a1a4a, 0, 0, 20, 190);
          p.fill(0x7a1a4a, 880, 0, 20, 190);
          p.text("THE UNDERSTUDY", F_COPPER, 86, 450, 118, 0x7a1a4a, 800);
          p.text("A NEW MUSICAL  -  NOW IN PREVIEWS  -  W 45 ST", F_HELV, 30, 450, 44, 0x2a2a2a, 800);
        }
      });
    for (int i = 0; i < 4; i++)
      van[i] = A.add(500, 196, [&](Paint &p) {  // lettering only: the paint shows through
        if (i == 0) {
          p.text("BIG APPLE", F_IMPACT, 62, 250, 150, 0xc02018, 470, 0, 0xffffff, 5);
          p.text("LOCK & KEY - 24 HOURS", F_HELV, 34, 250, 92, 0x18181a, 470);
          p.text("212-555-0119", F_COND, 58, 250, 38, 0x18181a, 470);
        } else if (i == 1) {
          p.text("Hester St. Flowers", F_BRUSH, 78, 250, 138, 0x2a6a3a, 480);
          p.disc(0xd84a6a, 70, 50, 24);
          p.disc(0xf2c21c, 70, 50, 9);
          p.disc(0xe07a2a, 430, 50, 24);
          p.disc(0xf6e6a0, 430, 50, 9);
          p.text("WEDDINGS - EVENTS", F_HELV, 26, 250, 52, 0x22402a, 300);
        } else if (i == 2) {
          p.fill(0x1c5aa0, 0, 118, 500, 58);
          p.text("KOWALSKI PLUMBING", F_COND, 52, 250, 147, 0xffffff, 470);
          p.text("SEWER - DRAIN - BOILER", F_HELV, 32, 250, 84, 0x1c3a5a, 470);
          p.text("NYC LIC. 0772", F_HELV, 22, 250, 38, 0x1c3a5a, 470);
        } else {
          p.text("Metro Dispatch", F_FUTURA, 62, 250, 134, 0x18181a, 480);
          p.poly(0xe05a1a, {{20, 74}, {480, 74}, {466, 92}, {6, 92}});
          p.text("SAME DAY COURIER", F_HELV, 36, 250, 42, 0x18181a, 470);
        }
      });
    for (int i = 0; i < PLATES; i++)
      plate[i] = A.add(192, 96, [&](Paint &p) {  // New York 1986 white and 2001 blue bands, New Jersey fade, taxi and commercial
        bool nj = i == 5 || i == 10 || i == 13, taxi = i >= 14, old = i % 3 == 0;
        if (nj) {
          for (int k = 0; k < 96; k++) {
            vec3 c = lerp(rgb(0xf2d868), rgb(0xf6f2dc), k / 95.f);
            p.col(c);
            CGContextFillRect(p.g, CGRectMake(0, k, 192, 1));
          }
          p.text("NEW JERSEY", F_HELV, 17, 96, 84, 0x18181a, 150);
          p.text("Garden State", F_HELV, 13, 96, 10, 0x18181a, 150);
          p.text(serial(r, "AAA00A").c_str(), F_COND, 54, 96, 47, 0x18181a, 170);
        } else if (taxi) {
          p.all(0xf2b41c);
          p.text("NEW YORK", F_HELV, 17, 96, 84, 0x18181a, 150);
          p.text("T & L C", F_HELV, 13, 96, 10, 0x18181a, 150);
          p.text(serial(r, "0A00A").c_str(), F_COND, 54, 96, 47, 0x18181a, 170);
        } else if (old) {
          p.all(0xf4f2ec);
          p.text("NEW YORK", F_HELV, 18, 96, 84, 0xb01c24, 160);
          p.text(serial(r, "A0A 000").c_str(), F_COND, 52, 96, 40, 0x14285a, 172);
          p.poly(0xb01c24, {{92, 54}, {100, 54}, {96, 66}});
        } else {
          p.all(0xf2f2ee);
          p.fill(0x1c3a7a, 0, 72, 192, 24);
          p.fill(0x1c3a7a, 0, 0, 192, 18);
          p.fill(0xe0a828, 0, 69, 192, 3);
          p.text("NEW YORK", F_HELV, 18, 96, 84, 0xffffff, 160);
          p.text("THE EMPIRE STATE", F_HELV, 11, 96, 9, 0xffffff, 170);
          p.text(serial(r, "AAA 0000").c_str(), F_COND, 48, 96, 44, 0x14285a, 176);
        }
        p.frame(nj ? 0x6a6040 : 0x8a8a88, 1, 2);
        for (float x : {26.f, 166.f}) p.disc(0x3a3a3a, x, 86, 4);
      });
    crack = A.add(400, 256, [&](Paint &p) {
      CGContextClearRect(p.g, CGRectMake(0, 0, p.w, p.h));
      for (int c = 0; c < 2; c++) {
        vec2 o = c ? vec2{270, 150} : vec2{130, 110};
        for (int k = 0; k < 22; k++) {
          float a = TAU * k / 22 + r.r(-.1f, .1f), x = o.x, y = o.y, w = 2.6f;
          for (int s = 0; s < 9; s++) {
            float L = r.r(12, 30), nx = x + cosf(a) * L, ny = y + sinf(a) * L;
            p.line(0xe4ecec, x, y, nx, ny, w);
            x = nx;
            y = ny;
            a += r.r(-.25f, .25f);
            w *= .84f;
          }
        }
        for (int q = 1; q < 6; q++)
          for (int k = 0; k < 22; k++) {
            float a = TAU * k / 22, b = TAU * (k + 1) / 22, R = q * q * 4.2f + 8 + r.r(-3, 3);
            if (r.chance(.85f)) p.line(0xd4dede, o.x + cosf(a) * R, o.y + sinf(a) * R, o.x + cosf(b) * R, o.y + sinf(b) * R, 1.6f);
          }
        p.disc(0xf2f6f6, o.x, o.y, 11, 9, .9f);
      }
    });
    shard = A.add(400, 256, [&](Paint &p) {  // what stays in the frame when a window is gone
      CGContextClearRect(p.g, CGRectMake(0, 0, p.w, p.h));
      for (int e = 0; e < 4; e++) {
        bool h = e < 2;
        float L = h ? 400.f : 256.f;
        for (float a = 0; a < L;) {
          float w = r.r(12, 46), d = r.chance(.35f) ? r.r(3, 8) : r.r(10, 42);
          auto P = [&](float t, float q) { return h ? vec2{t, e ? 256 - q : q} : vec2{e == 3 ? 400 - q : q, t}; };
          vec2 x = P(a, 0), y = P(a + w, 0), z = P(a + w * r.r(.2f, .8f), d);
          p.poly(r.chance(.5f) ? 0x5f7a72 : 0x8aa49c, {{x.x, x.y}, {y.x, y.y}, {z.x, z.y}});
          a += w * r.r(.6f, 1.f);
        }
      }
    });
    dials = A.add(320, 110, [&](Paint &p) {
      p.all(0x0c0d0e);
      auto dial = [&](float x, float y, float R, int n, float a0, const char *u) {
        p.disc(0x151719, x, y, R);
        for (int i = 0; i <= n; i++) {
          float a = lerp(3.9f, -.76f, (float)i / n);
          p.line(i % 2 ? 0x8a9298 : 0xe8ecec, x + cosf(a) * R * .80f, y + sinf(a) * R * .80f, x + cosf(a) * R * .94f, y + sinf(a) * R * .94f,
                 i % 2 ? 1.f : 2.2f);
        }
        p.line(0xe8501c, x, y, x + cosf(a0) * R * .78f, y + sinf(a0) * R * .78f, 2.6f);
        p.disc(0x2a2c2e, x, y, R * .14f);
        p.text(u, F_HELV, R * .22f, x, y - R * .45f, 0xb8c0c4);
      };
      dial(98, 54, 48, 14, 3.9f, "MPH");
      dial(214, 54, 48, 8, 3.7f, "RPM");
      dial(292, 80, 24, 4, 1.6f, "F");
      dial(292, 28, 24, 4, 2.2f, "C");
      dial(24, 28, 22, 4, 2.0f, "V");
      dial(24, 80, 22, 4, 1.2f, "OIL");
    });
    radio = A.add(160, 110, [&](Paint &p) {
      p.all(0x151618);
      p.fill(0x0a0b0c, 8, 62, 144, 40);
      p.fill(0x123a30, 40, 72, 80, 22);
      p.text("97.1", F_VCR, 18, 80, 83, 0x46f0b0);
      p.disc(0x2c2e30, 22, 82, 11);
      p.disc(0x2c2e30, 138, 82, 11);
      for (int i = 0; i < 6; i++) p.fill(0x34373a, 12 + i * 23.5f, 42, 19, 11);
      p.fill(0x0a0b0c, 8, 6, 144, 28);
      for (int i = 0; i < 3; i++) {
        p.disc(0x34373a, 34 + i * 46, 20, 11);
        p.line(0xd0d4d8, 34 + i * 46, 20, 34 + i * 46 + (i - 1) * 6, 29, 2);
      }
    });
    cabDoor = A.add(420, 200, [&](Paint &p) {
      p.text("NYC TAXI", F_COND, 74, 210, 158, 0x141414, 400);
      p.fill(0x141414, 30, 118, 360, 4);
      p.text("$2.00 INITIAL CHARGE", F_HELV, 25, 210, 98, 0x141414, 380);
      p.text("30c PER 1/5 MILE", F_HELV, 25, 210, 68, 0x141414, 380);
      p.text("20c PER 90 SEC STOPPED", F_HELV, 25, 210, 38, 0x141414, 380);
    });
    cabMedal = A.add(150, 70, [&](Paint &p) { p.text("7V36", F_COND, 66, 75, 35, 0x141414, 144); });
    for (int i = 0; i < 2; i++)
      cabRoof[i] = A.add(270, 80, [&](Paint &p) {
        p.all(0xf6f2e2);
        const char *no[] = {"7V36", "2K81"};
        p.text(no[i], F_COND, 74, 135, 40, 0x141414, 150);
        p.text("OFF", F_HELV, 21, 32, 52, 0xb03a1c, 56);
        p.text("DUTY", F_HELV, 21, 32, 28, 0xb03a1c, 56);
        p.text("OFF", F_HELV, 21, 238, 52, 0xb03a1c, 56);
        p.text("DUTY", F_HELV, 21, 238, 28, 0xb03a1c, 56);
      });
    for (int i = 0; i < 3; i++)
      cabAd[i] = A.add(330, 100, [&](Paint &p) {
        if (i == 0) {
          p.all(0x8a1424);
          p.text("CLUB VELOUR", F_FUTURA, 50, 165, 62, 0xf6d88a, 310);
          p.text("27TH & 11TH - LADIES FREE", F_COND, 26, 165, 22, 0xffffff, 310);
        } else if (i == 1) {
          p.all(0x18181c);
          p.text("THE UNDERSTUDY", F_COPPER, 40, 165, 62, 0xf2c21c, 310);
          p.text("NOW IN PREVIEWS", F_COND, 28, 165, 24, 0xffffff, 310);
        } else {
          p.all(0xf2f2ee);
          p.text("zip cola", F_FUTURA, 72, 165, 52, 0xb0141c, 310);
        }
      });
    copDoor = A.add(560, 200, [&](Paint &p) {
      p.text("POLICE", F_FUTURA, 96, 330, 140, 0x12306e, 440);
      p.text("CITY OF NEW YORK", F_HELV, 30, 330, 80, 0x12306e, 420);
      p.text("MIDTOWN WEST  -  CALL 911", F_HELV, 22, 330, 42, 0x12306e, 420);
      p.poly(0x12306e, {{18, 160}, {58, 178}, {98, 160}, {94, 84}, {58, 36}, {22, 84}});
      p.poly(0xe0b440, {{27, 153}, {58, 167}, {89, 153}, {86, 88}, {58, 48}, {30, 88}});
      p.disc(0x12306e, 58, 112, 23);
      p.text("NY", F_COPPER, 25, 58, 112, 0xf2e2a8);
    });
    copRear = A.add(400, 72, [&](Paint &p) { p.text("POLICE   0418", F_COND, 58, 200, 36, 0x12306e, 390); });
    copRoof = A.add(260, 110, [&](Paint &p) { p.text("0418", F_COND, 104, 130, 55, 0x18181a, 250); });
    busDest[0] = A.add(520, 74, [&](Paint &p) {
      p.all(0x080808);
      p.text("M42  CROSSTOWN - PIERS", F_VCR, 34, 260, 37, 0xffa81c, 500);
    });
    busDest[1] = A.add(520, 74, [&](Paint &p) {
      p.all(0x080808);
      p.text("M11  9 AV - ABINGDON SQ", F_VCR, 34, 260, 37, 0xffa81c, 500);
    });
    busDest[2] = A.add(520, 74, [&](Paint &p) {
      p.all(0x080808);
      p.text("M104  BROADWAY - 41 ST", F_VCR, 34, 260, 37, 0xffa81c, 500);
    });
    busNum = A.add(330, 74, [&](Paint &p) {
      p.text("METRO TRANSIT", F_HELV, 36, 165, 50, 0x14357a, 320);
      p.text("5127", F_COND, 28, 165, 16, 0x14357a, 100);
    });
    truckRear = A.add(300, 100, [&](Paint &p) {
      p.text("HOW'S MY DRIVING?", F_COND, 36, 150, 74, 0x18181a, 290);
      p.text("555-0100  UNIT 27", F_HELV, 24, 150, 32, 0x18181a, 290);
    });
    static const char *bn[] = {"SOVEREIGN", "Senator", "pico 1.6", "VESPER", "BANDIT", "TAMARACK", "Regent", "IRONHORSE"};
    static const char *bf[] = {F_COPPER, F_BRUSH, F_HELV, F_FUTURA, F_IMPACT, F_FUTURA, F_BRUSH, F_IMPACT};
    for (int i = 0; i < 8; i++) badge[i] = A.add(190, 40, [&](Paint &p) { p.text(bn[i], bf[i], i == 1 || i == 6 ? 40 : 30, 95, 20, 0xdfe3e6, 182); });
  }
};
// ---- printing for the police: the helicopter, the armoured trucks, the barriers ----
struct LawSigns {
  inline static vec4 side, tail;
  static void paint() {
    side = gAtlas.add(620, 150, [](Paint &p) { p.text("POLICE", F_FUTURA, 132, 310, 34, 0xf2f4f8, 600); });
    tail = gAtlas.add(300, 110, [](Paint &p) { p.text("AIR 4", F_HELV, 84, 150, 28, 0xf2f4f8, 280); });
  }
};

// Hudson pier and the new plateau beyond the old city limits.
static const vec3 AIRFIELD[] = {{-736, CURB, 365}, {AIRPORT_RD - 200, NJ_Y + .06f, BR_Z + 460}};
static inline vec3 aircraftStand(int field, int bay) {
  const float offset[] = {17, -17, -33};
  return AIRFIELD[field] + vec3{offset[bay] * (field ? -1.f : 1.f), 0, 119};
}
static inline vec3 airfieldDispatch(int field) {
  return AIRFIELD[field] + vec3{field ? -45.5f : 45.5f, 0, field ? -12.f : 36.f};
}
static inline vec3 flightSchoolSpot(int field, int tier) {  // beside Hangar 2; tier 1: the advanced courses
  return AIRFIELD[field] + vec3{field ? -44.f : 44.f, 0, (field ? 68.f : 82.f) - tier * 23.f};
}
static inline vec3 airfieldServiceStand(int field, int slot) {
  // slot 0: Fuel Tanker by the fuel farm; slot 1: Ramp Tug by the dispatch / Hangar 1 apron.
  const float s = field ? -1.f : 1.f;
  if (slot == 0) return AIRFIELD[field] + vec3{s * 46.f, 0, field ? 116.f : 122.f};
  return AIRFIELD[field] + vec3{s * 45.f, 0, field ? -46.f : -56.f};
}

// The helicopter's pad: on the far shoulder of the runway, behind the parked planes and out of their way.
static inline vec3 helipadSpot(int field) { return AIRFIELD[field] + vec3{field ? 33.5f : -33.5f, 0, 157}; }

static const vec3 AIR_PARK[] = {AIRFIELD[0] + vec3{73, 0, -24}, AIRFIELD[1] + vec3{92, 0, 36}};
static const vec3 AIR_SPOT[] = {AIR_PARK[0] + vec3{0, .8f, 10}, AIR_PARK[1] + vec3{0, .8f, -13}};
static const vec3 CARRIER_STERN{-488, 15, 46};
static const float CARRIER_LENGTH = 214;
static vec3 carrierStand(int bay) { return CARRIER_STERN + vec3{-44, 0, bay ? 6.f : -7.f}; }
static float carrierHeading(int bay) { return PI + (bay ? .055f : -.055f); }
