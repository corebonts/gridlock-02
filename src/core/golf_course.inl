// Palisade Heights Golf Club: nine holes on the plateau between Casino City and Bridge Plaza. Everything about its land is here: the holes, heights, water,
// what the grass is like where the ball lies, cart paths and trees. Picture, physics, map, people and the game read it from this file.
//
// Heights and lies are kept on one grid of 2 m, read with the diagonals of the mesh (NjLand::tri), so that what is drawn is what one stands on.
namespace Golf {
static constexpr float X0 = -3048, X1 = -2326, Z0 = -1468, Z1 = -792;  // the course
static constexpr float RX1 = -2164, RZ0 = -900;                       // the driving range beside it, up to Airport Road
static constexpr int HOLES = 9, STEP = 2, NX = int(RX1 - X0) / STEP + 1, NZ = int(Z1 - Z0) / STEP + 1;
static const float LAKE_Y = NJ_Y - 5, POND_Y5 = NJ_Y - .6f;  // the lake in the middle and the pond of the fifth
static constexpr float DRIVE_X = -2460, CIRCLE_Z = -838, CIRCLE_R = 15;  // the drive from Bridge Plaza and its turning circle
enum Lie : uint8_t { L_ROUGH, L_FAIRWAY, L_FRINGE, L_GREEN, L_TEE, L_SAND, L_PATH, L_WATER, L_PAVED, L_OUT };

struct Hole {
  const char *name;
  int par;
  vec2 p[3];          // tee, where it bends, middle of the green
  float y[3];         // heights there, above the plateau
  float gx, gz, tilt; // half axes of the green and how much it falls, m per m
  float fall;         // towards where, rad
  int side;           // of the cart path, seen from the tee: -1 left, 1 right
};
inline const Hole HOLE[HOLES] = {
    {"THE HANDSHAKE", 4, {{-2545, -845}, {-2700, -852}, {-2870, -835}}, {.6f, -2.2f, .4f}, 13, 10, .018f, 2.6f, 1},
    {"SOAPBOX", 3, {{-2915, -830}, {-2957, -892}, {-3000, -955}}, {2.2f, .6f, 4.4f}, 11, 10, .020f, 1.0f, 1},
    {"THE TURNPIKE", 5, {{-3010, -1000}, {-2980, -1210}, {-3005, -1425}}, {4.8f, -1.2f, 2.6f}, 13, 12, .022f, 1.4f, 1},
    {"HUMPBACK", 4, {{-2960, -1430}, {-2820, -1408}, {-2670, -1425}}, {3.2f, 7.5f, 1.6f}, 11, 11, .018f, .3f, 1},
    {"WISHING WELL", 3, {{-2625, -1435}, {-2545, -1418}, {-2465, -1400}}, {3.0f, -.2f, 1.6f}, 13, 10, .020f, 2.9f, 1},
    {"CASINO MILE", 4, {{-2400.6f, -1410.5f}, {-2395, -1240}, {-2370, -1070}}, {5.5f, 1.8f, .2f}, 11, 12, .018f, -1.4f, 1},
    {"THE LONG WAY HOME", 5, {{-2435, -1045}, {-2600, -1215}, {-2800, -1290}}, {.3f, -2.4f, 4.6f}, 14, 11, .024f, .6f, 1},
    {"LOOKOUT", 3, {{-2850, -1260}, {-2865, -1185}, {-2880, -1110}}, {11.5f, 5.5f, 1.2f}, 12, 11, .020f, 1.3f, -1},
    {"LAST CALL", 4, {{-2880, -1060}, {-2700, -985}, {-2530, -935}}, {3.6f, -3.2f, -1.2f}, 14, 11, .022f, 2.4f, 1},
};
// Bunkers: x, z, half length, half width, turned by. The land falls into them.
struct Bunker {
  float x, z, a, b, yaw;
};
inline const Bunker BUNKER[] = {
    {-2735, -829, 9, 5, .1f},     {-2748, -876, 8, 5, .5f},     {-2852, -817, 7, 4.5f, -.5f}, {-2856, -856, 6, 4.5f, .4f},
    {-2989, -931, 8, 4, .5f},     {-3021, -948, 5, 7.5f, .1f},  {-2981, -966, 5, 6.5f, -.2f}, {-3004, -975, 7, 4, .2f},
    {-2955, -1195, 5, 10, .1f},   {-3009, -1240, 5, 9, -.1f},   {-2982, -1410, 5, 8, .2f},    {-3016, -1402, 7, 4, .3f},  {-2960, -1330, 5, 8, 0},
    {-2786, -1386, 9, 5, .1f},    {-2688, -1408, 7, 4.5f, .4f}, {-2684, -1443, 7, 4, -.3f},   {-2652, -1412, 4.5f, 7, .1f},
    {-2486, -1385, 7, 4, -.3f},   {-2447, -1414, 4, 7, .2f},    {-2463, -1381, 8, 4, .1f},
    {-2372, -1222, 5, 9, .1f},    {-2390, -1087, 4, 7, .3f},    {-2351, -1083, 4.5f, 7, -.2f},
    {-2548, -1196, 9, 5, .8f},    {-2690, -1222, 10, 5, .4f},   {-2778, -1309, 8, 4, .2f},    {-2789, -1269, 7, 4.5f, .2f},
    {-2862, -1122, 4, 7, .2f},    {-2900, -1121, 5, 7, -.3f},   {-2880, -1092, 8, 4, 0},
    {-2760, -978, 9, 5, -.4f},    {-2716, -1016, 9, 4.5f, -.4f}, {-2552, -957, 7, 4, -.3f},   {-2545, -914, 7, 4, -.2f},
};
static constexpr vec2 LAKE{-2665, -1085}, POND5{-2548, -1420};
static constexpr vec4 CLUB{-2528, -2378, -928, -796};  // level ground of the clubhouse and its yard: x0, x1, z0, z1
static constexpr vec2 PRACTICE{-2418, -846};           // the practice green; its three cups are in Land::practice()
static constexpr float MAT_X = -2373, MAT_Z0 = -882, MAT_Z1 = -806;  // where one stands on the range, hitting east
static constexpr vec2 TERRACE[] = {{-2482, -898.5f}, {-2472.5f, -899}, {-2466, -898}, {-2454.5f, -899}, {-2448, -898.3f}, {-2437.5f, -898.8f}};  // its tables
static constexpr float TERRACE_Y = 40.45f;             // the floor there
static inline float terraceSeat(int table, int seat) { return table * 1.3f + seat * (PI - .5f); }  // a chair stands .85 m from the table in this direction
static constexpr float PATH_W = 1.35f;                 // half width of the cart paths
struct Tree {
  float x, z, h;
  int kind, seed;  // 0 broad, 1 tall, 2 fir
};

static inline bool inside(float x, float z) { return z > Z0 && z < Z1 && x > X0 && (x < X1 || (x < RX1 && z > RZ0)); }
// Distance to the edge of the grounds, above 0 inside.
static inline float rim(float x, float z) {
  const float a = std::min(std::min(x - X0, X1 - x), std::min(z - Z0, Z1 - z)), b = std::min(std::min(x - X0, RX1 - x), std::min(z - RZ0, Z1 - z));
  return std::max(a, b);
}
// How far outside an ellipse, in metres; roughly, and exact where it matters, at its edge.
static inline float oval(float x, float z, float a, float b) {
  const float q = sqrtf(x * x / (a * a) + z * z / (b * b));
  if (q < 1e-3f) return -std::min(a, b);
  const float g = sqrtf(x * x / (a * a * a * a) + z * z / (b * b * b * b)) / q;
  return std::max((q - 1) / g, -std::min(a, b));
}
static inline float lakeD(float x, float z) {  // a long body with two bays
  const float w = 5 * (landNoise(x * .045f, z * .045f) - .5f) + 3 * (landNoise(x * .13f, z * .13f) - .5f);
  const float a = oval(x - LAKE.x, z - LAKE.y, 84, 38), b = oval(x - LAKE.x - 62, z - LAKE.y - 18, 34, 25), c = oval(x - LAKE.x + 58, z - LAKE.y + 20, 42, 27);
  const float k = 14, m = std::min(a, std::min(b, c));
  return -k * logf(expf((m - a) / k) + expf((m - b) / k) + expf((m - c) / k)) + m + w;
}
static inline float pondD(float x, float z) { return oval(x - POND5.x, z - POND5.y, 30, 17) + 3 * (landNoise(x * .09f, z * .09f) - .5f); }

struct Land {
  std::vector<float> h, fair, green, tee, sand, path, lane, lake, pave, stream;  // lane: like path, but below 0 on its left. stream: height of the brook near it. heights, and distances that are above 0 inside (path: from its middle)
  std::vector<vec2> mid[HOLES];                              // the line of play
  float len[HOLES] = {};
  std::vector<std::vector<vec2>> way;  // cart paths
  std::vector<vec3> brook;             // from the pond to the lake, y the water
  struct Cross {
    vec2 p, d;  // where a path crosses the brook, and which way it runs
    float y;    // of the water
  };
  std::vector<Cross> culvert;
  std::vector<Tree> tree;
  std::vector<int> bin;  // of trees, 16 m: first index by cell, sorted
  static constexpr int BIN = 16, BNX = int(RX1 - X0) / BIN + 1, BNZ = int(Z1 - Z0) / BIN + 1;

  float read(const std::vector<float> &g, float x, float z) const { return NjLand::tri(g, NX, NZ, (x - X0) / STEP, (z - Z0) / STEP); }
  float y(float x, float z) const { return read(h, x, z); }
  // The slope of the land as the ball feels it, smooth across the triangles.
  vec3 normal(float x, float z) const {
    const float e = 1.5f;
    return norm(vec3{y(x - e, z) - y(x + e, z), 2 * e, y(x, z - e) - y(x, z + e)});
  }
  static float along(const std::vector<vec2> &p, vec2 q, float *s = nullptr) {  // distance to a line; s: how far along it
    float best = 1e9f, at = 0, sum = 0;
    for (size_t i = 0; i + 1 < p.size(); i++) {
      const vec2 e = p[i + 1] - p[i], d = q - p[i];
      const float l2 = std::max(1e-6f, e.x * e.x + e.y * e.y), t = sat((d.x * e.x + d.y * e.y) / l2), l = sqrtf(l2), r = len2(d - e * t);
      if (r < best) best = r, at = sum + l * t;
      sum += l;
    }
    if (s) *s = at;
    return sqrtf(best);
  }
  static float len2(vec2 d) { return d.x * d.x + d.y * d.y; }
  vec2 teeAt(int k) const { return HOLE[k].p[0]; }
  vec2 cup(int k) const {  // a little off the middle, each its own way
    const Hole &q = HOLE[k];
    const float a = k * 2.4f + .7f;
    return q.p[2] + vec2{cosf(a) * q.gx * .36f, sinf(a) * q.gz * .36f};
  }
  float teeYaw(int k) const {
    const vec2 d = mid[k][3] - mid[k][0];
    return atan2f(d.y, d.x);
  }
  Lie lie(float x, float z) const {
    if (!inside(x, z)) return L_OUT;
    if (water(x, z) > y(x, z)) return L_WATER;
    if (read(pave, x, z) > 0) return L_PAVED;
    if (fabsf(read(lane, x, z)) < PATH_W && onLane(x, z)) return L_PATH;
    if (read(sand, x, z) > 0) return L_SAND;
    const float g = read(green, x, z);
    if (g > 0) return L_GREEN;
    if (g > -FRINGE) return L_FRINGE;
    if (read(tee, x, z) > 0) return L_TEE;
    return read(fair, x, z) > 0 ? L_FAIRWAY : L_ROUGH;
  }
  static constexpr float FRINGE = 1.8f;
  // The sign of `lane` also changes halfway between two stretches of path: there it jumps, by more than the corners of a triangle are apart.
  static bool lanes(float a, float b, float c) { return std::max(a, std::max(b, c)) - std::min(a, std::min(b, c)) < 3.1f; }
  bool onLane(float x, float z) const {  // the same triangles as in NjLand::tri()
    const float u = (x - X0) / STEP, v = (z - Z0) / STEP;
    const int i = std::max(0, std::min(NX - 2, (int)floorf(u))), j = std::max(0, std::min(NZ - 2, (int)floorf(v)));
    const int k = j * NX + i;
    return lanes(lane[k], lane[u - i > v - j ? k + 1 : k + NX], lane[k + NX + 1]);
  }
  // Water at (x, z), or far below.
  float water(float x, float z) const {
    if (read(lake, x, z) > -3.5f) return x > -2590 && x < -2500 && z < -1380 ? POND_Y5 : LAKE_Y;
    const float q = read(stream, x, z);
    return q > 0 ? q : -1e9f;
  }
  static vec2 practice(int i) { return PRACTICE + (i == 0 ? vec2{-7, 2} : i == 1 ? vec2{6, 4} : vec2{2, -5}); }
  // Across and along the line of play, for the stripes of the mower.
  vec2 mown(float x, float z) const {
    float best = 1e9f;
    vec2 o{x, z};
    for (int k = 0; k < HOLES; k++) {
      const auto &p = mid[k];
      float sum = 0;
      for (size_t i = 0; i + 1 < p.size(); i++) {
        const vec2 e = p[i + 1] - p[i], d = vec2{x, z} - p[i];
        const float l = sqrtf(len2(e)), t = (d.x * e.x + d.y * e.y) / l, c = clampf(t, 0, l), q = len2(d - e * (c / l));
        if (q < best) best = q, o = {(e.x * d.y - e.y * d.x) / l, sum + c};
        sum += l;
      }
    }
    return best < 60 * 60 ? o : vec2{x, z};
  }
  static float slab(float x, float z, float a, float b, float c, float d) { return std::min(std::min(x - a, b - x), std::min(z - c, d - z)); }
  static float pavedD(float x, float z) {  // how far inside the paving of the club's yard
    float e = slab(x, z, DRIVE_X - 5.5f, DRIVE_X + 5.5f, CIRCLE_Z, Z1 + 9);
    e = std::max(e, CIRCLE_R - sqrtf(len2({x - DRIVE_X, z - CIRCLE_Z})));
    for (vec4 q : {vec4{-2522, -2472, -852, -806}, vec4{-2494, -2426, -906, -870}, vec4{-2464, -2456, -872, -850}, vec4{-2424, -2386, -920, -896}})
      e = std::max(e, slab(x, z, q.x, q.y, q.z, q.w));
    return e;
  }
  // Nearest tree within r, or -1.
  template <class F>
  void near(float x, float z, float r, F f) const {
    const int a0 = std::max(0, int((x - r - X0) / BIN)), a1 = std::min(BNX - 1, int((x + r - X0) / BIN)), b0 = std::max(0, int((z - r - Z0) / BIN)),
              b1 = std::min(BNZ - 1, int((z + r - Z0) / BIN));
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i = bin[b * BNX + a]; i < bin[b * BNX + a + 1]; i++) f(tree[i]);
  }

  // ---- making it ----
  static std::vector<vec2> bend(vec2 a, vec2 m, vec2 b, int n) {  // a soft curve through m
    const vec2 c = m * 2.f - (a + b) * .5f;
    std::vector<vec2> o;
    for (int i = 0; i <= n; i++) {
      const float t = (float)i / n;
      o.push_back(a * ((1 - t) * (1 - t)) + c * (2 * t * (1 - t)) + b * (t * t));
    }
    return o;
  }
  static std::vector<vec2> soft(std::vector<vec2> p, int times) {  // Chaikin: corners cut, ends kept
    while (times--) {
      std::vector<vec2> o{p[0]};
      for (size_t i = 0; i + 1 < p.size(); i++) {
        o.push_back(p[i] * .75f + p[i + 1] * .25f);
        o.push_back(p[i] * .25f + p[i + 1] * .75f);
      }
      o.push_back(p.back());
      p = o;
    }
    return p;
  }
  // Calls f(index, x, z) for the points of the grid in a rectangle.
  template <class F>
  static void over(float a, float b, float c, float d, F f) {
    const int i0 = std::max(0, int((a - X0) / STEP)), i1 = std::min(NX - 1, int((b - X0) / STEP) + 1), j0 = std::max(0, int((c - Z0) / STEP)),
              j1 = std::min(NZ - 1, int((d - Z0) / STEP) + 1);
    for (int j = j0; j <= j1; j++)
      for (int i = i0; i <= i1; i++) f(j * NX + i, X0 + i * STEP, Z0 + j * STEP);
  }
  static float half(int k, float s, float L) {  // half width of the fairway, s metres from the tee; below 0 none
    const Hole &q = HOLE[k];
    const float from = q.par == 3 ? L - 34 : q.par == 4 ? 72 : 88;
    if (s < from) return -(from - s);
    const float w = 12.5f + 3.5f * sinf(s * .031f + k * 1.7f) + 2 * sinf(s * .083f + k) - 5 * smooth(L - 60, L - 12, s), u = std::max(0.f, 1 - (s - from) / 12);
    return w * sqrtf(1 - u * u);
  }
  Land() {
    h.assign(NX * NZ, NJ_Y);
    for (auto *g : {&fair, &green, &tee, &sand, &lake, &pave}) g->assign(NX * NZ, -60.f);
    stream.assign(NX * NZ, -1e7f);
    path.assign(NX * NZ, 60.f);
    lane = path;
    for (int k = 0; k < HOLES; k++) {
      mid[k] = bend(HOLE[k].p[0], HOLE[k].p[1], HOLE[k].p[2], 22);
      for (size_t i = 0; i + 1 < mid[k].size(); i++) len[k] += sqrtf(len2(mid[k][i + 1] - mid[k][i]));
    }
    std::vector<float> gap(NX * NZ, 1e9f);  // distance to the nearest line of play
    // rolling land between the holes, and the holes in the valleys
    std::vector<float> want(NX * NZ, 0.f), mass(NX * NZ, 0.f);
    for (int k = 0; k < HOLES; k++) {
      const Hole &q = HOLE[k];
      float a = 1e9f, b = -1e9f, c = 1e9f, d = -1e9f;
      for (vec2 p : mid[k]) a = std::min(a, p.x), b = std::max(b, p.x), c = std::min(c, p.y), d = std::max(d, p.y);
      over(a - 60, b + 60, c - 60, d + 60, [&](int i, float x, float z) {
        float s;
        const float e = along(mid[k], {x, z}, &s), t = s / len[k];
        gap[i] = std::min(gap[i], e);
        if (e > 58) return;
        const float u = t < .5f ? smooth(0, .5f, t) : smooth(.5f, 1, t), yy = t < .5f ? lerp(q.y[0], q.y[1], u) : lerp(q.y[1], q.y[2], u);
        const float w = powf(sat(1 - e / 58), 3) + 1e-5f;
        want[i] += yy * w;
        mass[i] += w;
        fair[i] = std::max(fair[i], half(k, s, len[k]) - e - (t >= 1 ? 99 : 0));
      });
    }
    over(X0, RX1, Z0, Z1, [&](int i, float x, float z) {
      const float e = gap[i];
      float roll = 5.2f * (landNoise(x * .0135f, z * .0135f) - .42f) + 2.2f * (landNoise(x * .034f + 9, z * .034f) - .5f);
      const float ridge = 4.6f * smooth(20, 42, e) * (.45f + 1.1f * landNoise(x * .02f + 31, z * .02f + 4));
      const float line = mass[i] > 0 ? want[i] / mass[i] + 1.1f * (landNoise(x * .03f + 5, z * .03f + 2) - .5f) : roll;
      h[i] = lerp(line, roll + ridge + .5f * line * smooth(57, 34, e), smooth(10, 46, e));
    });
    // level ground for the club, then greens and tees, shaped by hand
    over(CLUB.x - 34, RX1, CLUB.z - 34, Z1, [&](int i, float x, float z) {
      const float a = std::max(0.f, std::max(CLUB.x - x, x - CLUB.y)), b = std::max(0.f, CLUB.z - z);
      h[i] = lerp(0, h[i], smooth(0, 32, sqrtf(a * a + b * b)));
    });
    for (int k = 0; k < HOLES; k++) {
      const Hole &q = HOLE[k];
      const vec2 g = q.p[2];
      over(g.x - 40, g.x + 40, g.y - 40, g.y + 40, [&](int i, float x, float z) {
        const float ux = x - g.x, uz = z - g.y, e = oval(ux, uz, q.gx, q.gz) + .9f * sinf(atan2f(uz, ux) * 3 + k);
        green[i] = std::max(green[i], -e);
        const float u = (ux * cosf(q.fall) + uz * sinf(q.fall)), v = (-ux * sinf(q.fall) + uz * cosf(q.fall));
        const float top = q.y[2] + .35f - q.tilt * u + .16f * sinf(v * .30f + k) * sinf(u * .22f);
        h[i] = lerp(top, h[i], smooth(1.5f, 15, e));
      });
      const float yaw = teeYaw(k), co = cosf(yaw), si = sinf(yaw);
      const vec2 t = q.p[0];
      over(t.x - 26, t.x + 26, t.y - 26, t.y + 26, [&](int i, float x, float z) {
        const float u = (x - t.x) * co + (z - t.y) * si, v = -(x - t.x) * si + (z - t.y) * co;
        const float e = std::max(fabsf(u) - 7.5f, fabsf(v) - 4.5f), r = e > 0 ? sqrtf(len2({std::max(0.f, fabsf(u) - 7.5f), std::max(0.f, fabsf(v) - 4.5f)})) : e;
        tee[i] = std::max(tee[i], -r - .6f);
        h[i] = lerp(q.y[0] + .45f, h[i], smooth(1, 12, r));
      });
    }
    // the range falls gently away from its mats
    over(X0, RX1, Z0, Z1, [&](int i, float x, float z) {
      const float r = std::max(CLUB.y - x, RZ0 + 12 - z);
      if (r < 20) {
        const float u = x - CLUB.y, top = -.9f * smooth(8, 70, u) + .5f * sinf(u * .05f) * smooth(20, 60, u) * smooth(Z1 - 6, Z1 - 30, z);
        h[i] = lerp(top, h[i], smooth(0, 16, r));
        if (u > 10) fair[i] = std::max(fair[i], std::min(std::min(u - 10, RX1 - 10 - x), std::min(z - RZ0 - 12, Z1 - 10 - z)));
      }
      h[i] *= smooth(0, 26, rim(x, z));
      if (x > CLUB.x - 8 && z > CLUB.z) pave[i] = std::max(-60.f, pavedD(x, z));
    });
    over(PRACTICE.x - 24, PRACTICE.x + 24, PRACTICE.y - 20, PRACTICE.y + 20, [&](int i, float x, float z) {
      const float ux = x - PRACTICE.x, uz = z - PRACTICE.y, e = oval(ux, uz, 12, 8.5f) + .7f * sinf(atan2f(uz, ux) * 3);
      green[i] = std::max(green[i], -e);
      h[i] += .22f * smooth(3, -6, e) + .07f * sinf(ux * .4f) * cosf(uz * .35f) * smooth(4, -4, e);
    });
    // water
    over(X0, X1, Z0, Z1, [&](int i, float x, float z) {
      for (int w = 0; w < 2; w++) {
        const float e = w ? pondD(x, z) : lakeD(x, z), Y = (w ? POND_Y5 : LAKE_Y) - NJ_Y;
        if (e > 40) continue;
        lake[i] = std::max(lake[i], -e);
        const float in = Y + .30f - .17f * std::max(0.f, -e);
        h[i] = e < 0 ? std::max(in, Y - 2.1f) : lerp(Y + .30f, h[i], smooth(0, w ? 14 : 30, e));
      }
    });
    const std::vector<vec2> bk = soft({{-2548, -1404}, {-2552, -1380}, {-2530, -1345}, {-2556, -1305}, {-2540, -1265}, {-2572, -1225}, {-2582, -1180}, {-2622, -1150}, {-2640, -1118}}, 2);
    for (size_t i = 0; i < bk.size(); i++) brook.push_back({bk[i].x, lerp(POND_Y5 - .05f, LAKE_Y + .02f, powf((float)i / (bk.size() - 1), .8f)), bk[i].y});
    over(-2665, -2505, -1410, -1110, [&](int i, float x, float z) {
      float s;
      const float e = along(bk, {x, z}, &s);
      if (e > 28) return;
      const float y = at(s).y - NJ_Y;
      if (e < 6.5f && lake[i] < 1) stream[i] = y + NJ_Y;
      if (lake[i] > -1) return;
      const float bank = y - .32f + .8f * smooth(1.2f, 4, e);
      h[i] = lerp(bank, std::max(h[i], bank), smooth(1.5f, 28, e));
    });
    paths();
    // bunkers last: they are cut into what is there
    for (const Bunker &b : BUNKER) {
      const float co = cosf(b.yaw), si = sinf(b.yaw);
      over(b.x - 14, b.x + 14, b.z - 14, b.z + 14, [&](int i, float x, float z) {
        const float u = (x - b.x) * co + (z - b.z) * si, v = -(x - b.x) * si + (z - b.z) * co;
        const float e = oval(u, v, b.a, b.b) + .8f * sinf(atan2f(v, u) * 3 + b.x);
        if (e > 4) return;
        sand[i] = std::max(sand[i], -e);
        h[i] += .25f * smooth(4, 1, e) - 1.15f * smooth(.4f, -2.6f, e);
      });
    }
    grade();
    for (float &v : h) v += NJ_Y;
    plant();
  }
  vec3 at(float s) const {  // a point of the brook
    for (size_t i = 0; i + 1 < brook.size(); i++) {
      const float l = sqrtf(len2({brook[i + 1].x - brook[i].x, brook[i + 1].z - brook[i].z}));
      if (s <= l) return lerp(brook[i], brook[i + 1], s / l);
      s -= l;
    }
    return brook.back();
  }
  // Moves a path off greens, tees, sand and water, and keeps it smooth.
  std::vector<vec2> clear(std::vector<vec2> p) const {
    std::vector<vec2> q;  // a point each 4 m
    float left = 0;
    for (size_t i = 0; i + 1 < p.size(); i++) {
      const float l = sqrtf(len2(p[i + 1] - p[i]));
      for (; left < l; left += 4) q.push_back(p[i] + (p[i + 1] - p[i]) * (left / l));
      left -= l;
    }
    q.push_back(p.back());
    auto push = [](vec2 &a, vec2 c, float r) {
      const vec2 d = a - c;
      const float l = sqrtf(len2(d));
      if (l < r) a = a + d * ((r - l) / std::max(l, .1f) * .6f);
    };
    for (int n = 0; n < 160; n++) {
      if (n < 150)
        for (vec2 &a : q) {
          for (const Hole &o : HOLE) push(a, o.p[2], std::max(o.gx, o.gz) + 7), push(a, o.p[0], 12.5f);
          for (const Bunker &b : BUNKER) push(a, {b.x, b.z}, std::max(b.a, b.b) + 4.5f);
        }
      for (size_t i = 1; i + 1 < q.size(); i++)
        if (q[i].x < CLUB.x - 12 || q[i].y < CLUB.z - 12) q[i] = q[i] * .5f + (q[i - 1] + q[i + 1]) * .25f;
    }
    return q;
  }
  // The land under a path rises and falls gently, and crosses the brook on a culvert.
  void grade() {
    for (const auto &w : way) {
      std::vector<float> y;
      for (vec2 a : w) y.push_back(read(h, a.x, a.y));
      for (size_t i = 0; i < w.size(); i++) {
        for (size_t j = 0; j + 1 < brook.size(); j++) {
          const float e = along({{brook[j].x, brook[j].z}, {brook[j + 1].x, brook[j + 1].z}}, w[i]);
          if (e < 9) y[i] = std::max(y[i], brook[j].y - NJ_Y + 1.25f);
          const vec2 a{brook[j].x, brook[j].z}, b = vec2{brook[j + 1].x, brook[j + 1].z} - a;
          if (i + 1 == w.size()) continue;
          const vec2 c = w[i + 1] - w[i], o = a - w[i];
          const float q = c.x * b.y - c.y * b.x, t = (o.x * b.y - o.y * b.x) / q, v = (o.x * c.y - o.y * c.x) / q;
          if (t >= 0 && t < 1 && v >= 0 && v < 1) culvert.push_back({w[i] + c * t, c * (1 / sqrtf(len2(c))), brook[j].y});
        }
      }
      for (int n = 0; n < 24; n++)
        for (size_t i = 1; i + 1 < w.size(); i++) y[i] = lerp(y[i], (y[i - 1] + y[i + 1]) * .5f, .5f);
      std::vector<float> d(h.size(), 1e9f), t(h.size(), 0);
      for (size_t i = 0; i + 1 < w.size(); i++) {
        const vec2 a = w[i], b = w[i + 1];
        over(std::min(a.x, b.x) - 8, std::max(a.x, b.x) + 8, std::min(a.y, b.y) - 8, std::max(a.y, b.y) + 8, [&](int q, float x, float z) {
          float s;
          const float e = along({a, b}, {x, z}, &s);
          if (e < d[q]) d[q] = e, t[q] = lerp(y[i], y[i + 1], s / std::max(.01f, sqrtf(len2(b - a))));
        });
      }
      for (size_t i = 0; i < h.size(); i++)
        if (d[i] < 8) h[i] = lerp(t[i], h[i], std::max(smooth(2.2f, 7, d[i]), smooth(-5, -1, std::max(green[i], tee[i]))));
    }
  }
  void paths() {
    std::vector<vec2> all{{-2405, -896}, {-2420, -868}, {-2452, -862}, {-2500, -860}, {-2532, -862}};  // from the cart barn past the clubhouse
    for (int k = 0; k < HOLES; k++) {
      const size_t n = mid[k].size();
      for (size_t i = 0; i < n; i += 3) {
        const vec2 a = mid[k][i ? i - 1 : 0], b = mid[k][std::min(n - 1, i + 1)], d = b - a, r = vec2{-d.y, d.x} * (1 / sqrtf(len2(d)));
        const float t = (float)i / (n - 1);
        all.push_back(mid[k][i] + r * (HOLE[k].side * lerp(11.f, 25.f, smooth(0, .25f, t))));
      }
    }
    all.push_back({-2500, -912});
    all.push_back({-2440, -914});
    all.push_back({-2405, -900});
    way.push_back(clear(soft(all, 3)));
    for (const auto &w : way)
      for (size_t i = 0; i + 1 < w.size(); i++) {
        const vec2 a = w[i], b = w[i + 1];
        over(std::min(a.x, b.x) - 8, std::max(a.x, b.x) + 8, std::min(a.y, b.y) - 8, std::max(a.y, b.y) + 8,
             [&](int q, float x, float z) {
               const float o = along({a, b}, {x, z});
               if (o < path[q]) path[q] = o, lane[q] = (b.x - a.x) * (z - a.y) < (b.y - a.y) * (x - a.x) ? -o : o;
             });
      }
  }
  void plant() {
    std::vector<Tree> all;
    for (float z = Z0 + 5; z < Z1 - 4; z += 9.5f)
      for (float x = X0 + 5; x < RX1 - 4; x += 9.5f) {
        Rng r((unsigned)(int)(x * 7) * 73856093u ^ (unsigned)(int)(z * 7) * 19349663u);
        const float a = x + r.r(0, 9), b = z + r.r(0, 9), edge = rim(a, b);
        if (edge < 3.5f) continue;
        if (a > CLUB.x - 4 && b > CLUB.z - 4 && edge > 11) continue;  // the yard and the range are planted by hand
        if (fabsf(a - DRIVE_X) < 13 && b > CLUB.z - 40) continue;  // the way in
        if (read(fair, a, b) > -7 || read(green, a, b) > -13 || read(tee, a, b) > -9 || read(sand, a, b) > -5 || read(path, a, b) < 3.2f || read(lake, a, b) > -6) continue;
        float line = 1e9f;
        bool play = false;
        for (int k = 0; k < HOLES; k++) {
          float s;
          const float e = along(mid[k], {a, b}, &s);
          line = std::min(line, e);
          play |= e < 17;
        }
        if (play) continue;
        const float wood = landNoise(a * .026f + 3, b * .026f + 8);
        const float dense = std::max(smooth(26, 40, line) * (.35f + .65f * smooth(.34f, .55f, wood)), smooth(22, 8, edge) * .85f) + .10f;
        if (!r.chance(dense)) continue;
        if (b < -1120 && b > -1410 && a < -2500 && a > -2670) {  // off the brook
          bool wet = false;
          for (const vec3 &q : brook) wet |= len2({q.x - a, q.z - b}) < 30;
          if (wet) continue;
        }
        bool close = false;  // no trunk inside another
        for (const Tree &o : all) close |= len2({o.x - a, o.z - b}) < 7;
        if (close) continue;
        const bool low = fabsf(a + 2340) < 85 && b > -900;  // below the approach to the airfield
        const int kind = r.chance(.16f) ? 2 : r.chance(.25f) ? 1 : 0;
        const float t = kind == 2 ? r.r(8, 15) : r.r(7.5f, 12) + 5 * wood;
        int seed = r.i(4096);
        for (const vec2 q : {vec2{-2480, -800}, vec2{-2482, -1016}, vec2{-2773, -951}, vec2{-2844, -1304}}) seed += len2(q - vec2{a, b}) < 49;  // these grew two limbs in one plane
        all.push_back({a, b, low ? std::min(t, 7.5f) : t, kind, seed});
      }
    bin.assign(BNX * BNZ + 1, 0);
    auto cell = [](const Tree &t) { return std::min(BNZ - 1, int((t.z - Z0) / BIN)) * BNX + std::min(BNX - 1, int((t.x - X0) / BIN)); };
    std::stable_sort(all.begin(), all.end(), [&](const Tree &a, const Tree &b) { return cell(a) < cell(b); });
    for (const Tree &t : all) bin[cell(t) + 1]++;
    for (size_t i = 1; i < bin.size(); i++) bin[i] += bin[i - 1];
    tree = std::move(all);
  }
};
inline const Land &land() {
  static const Land l;
  return l;
}
}  // namespace Golf
