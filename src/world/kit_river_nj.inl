  // ---- the river, the bridge and New Jersey --------------------------------
  // A line through the world with distances and sideways vectors; roads, railings and cables are swept along it.
  struct Way {
    std::vector<vec3> p, s;
    std::vector<float> d;
    float len_ = 0;  // s: unit vector to the right of travel, stretched on the outside of bends so that offsets stay parallel
    explicit Way(std::vector<vec3> q) : p(std::move(q)) {
      size_t n = p.size();
      s.resize(n);
      d.assign(n, 0);
      for (size_t i = 0; i < n; i++) {
        vec3 a = i ? norm(flat(p[i] - p[i - 1])) : vec3{0, 0, 0}, b = i + 1 < n ? norm(flat(p[i + 1] - p[i])) : vec3{0, 0, 0};
        if (!i) a = b;
        if (i + 1 == n) b = a;
        vec3 t = norm(a + b);
        float k = 1 / std::max(.5f, dot(t, a));
        s[i] = vec3{-t.z, 0, t.x} * k;
        if (i) d[i] = d[i - 1] + len(p[i] - p[i - 1]);
      }
      len_ = d.back();
    }
    vec3 at(float q, vec3 *dir = nullptr) const;
    vec3 off(size_t i, float o, float y = 0) const { return p[i] + s[i] * o + vec3{0, y, 0}; }
    float dist(vec3 q, float *y = nullptr) const;
  };
  static void strut(MB &m, vec3 a, vec3 b, float w, float h, bool caps = false);
  // Single flat strip between two points, for things seen from afar.
  static void strip(MB &m, vec3 a, vec3 b, vec3 n, float w) {
    vec3 s = norm(cross(b - a, n)) * (w * .5f);
    m.quad(a - s, a + s, b + s, b - s);
  }
  int slope(vec3 a, vec3 b, float hw, float down, float up, int surf, bool thin = false, float grow = 0);
  void ribbon(const Way &w, size_t i0, size_t i1, float a, float b, float y, Finish f);
  void wall(const Way &w, size_t i0, size_t i1, float o, float th, float y0, float y1, Finish f, Finish cap);
  void stripe(const Way &w, float s0, float s1, float o, float wd, unsigned c, float dash = 0, float gap = 0, float y = .016f);
  static void plate(MB &m, vec3 a, vec3 b, vec3 c, vec3 d, float th);
  void panes(vec3 o, vec3 r, vec3 n, float w, int nx, int ny, float ww, float wh, float y0, float fh, int seed, unsigned trim = 0);
  static void hull(MB &m, float L, float B, float yd, float rake, Finish paint, unsigned boot, int n, float full = .66f, float sheer = 0, float stern = .8f);
  static void deckTop(MB &m, float L, float B, float y, float full, float stern, float sheer, int n);
  void hullSolid(vec3 p, float yaw, float L, float B, float y1, int surf = SF_METAL);
  // ---- the Hudson Bridge ----  steel towers, two pairs of cables, a stiffening truss, and the approach viaduct over W 57th Street
  static constexpr unsigned STEEL = 0x74868c, STEEL2 = 0x5d6f76;
  static constexpr float CAB_E = -463, CAB_W = -1352, TOWER_TOP = 116, CAB_GAP = .78f, CAB_R = .40f;
  static float cableY(float x);
  static float cableZ(float x) {
    float t = std::max(0.f, 1 - std::min(fabsf(x - BR_TOWER_E), fabsf(x - BR_TOWER_W)) / 110);
    return 14.3f + 1.9f * t * t * (3 - 2 * t);
  }  // how far from the centre line; the planes lean out to the towers
  static bool mouth(float s, float x) { return s > 0 ? x > -559 && x < -535 : x > -566 && x < -550; }  // where a ramp breaks through the side of the deck
  static bool merge(float s, float x) { return s < 0 && x > -590 && x <= -566; }  // no kerb here: cars from the ramp swing wide into the slow lane
  static float trussDepth(float x) { return x > BR_X1 ? 0.f : x > BR_TOWER_E ? 2.4f : 5.6f; }
  Way deckWay(float x0, float x1) const;
  void tower(float tx, bool fine);
  void ladder(vec3 p, float yaw, float h);
  void roadSignBoard(vec3 a, vec3 r, float h, vec4 uv, float depth = .10f);
  void gantry(float x, float y, float z0, float z1, const std::vector<std::pair<vec2, vec4>> &west, const std::vector<std::pair<vec2, vec4>> &east);
  void bridgeNear(float x0, float x1);
  void under(float x0, float x1, bool fine);
  void cables(float x0, float x1, bool fine);
  void anchorages(float x0, float x1, bool fine);
  void bridgeFar(float x0, float x1);
  // ---- the interchange beside the eastern tower ----
  void ramps(float z0, float z1, bool fine);
  // ---- the Manhattan side of the river: 12th Avenue, the promenade, the piers and what is tied up at them ----
  static constexpr float PROM = -466, KERB12 = -453;
  static float bikeX(float z) { return lerp(-457.4f, -466.5f, smooth(58, 26, fabsf(z - BR_Z))); }  // the bike path swings through the arch of the anchorage
  void pier(float x0, float x1, float z0, float z1, bool fine, Finish top, float y = CURB, bool curb = true);
  void stumps(float x0, float x1, float z0, float z1, int seed, bool fine);
  void shed(float x0, float x1, float z0, float z1, float y, float h, unsigned wall, unsigned roof, bool fine, bool flat_ = false);
  void docks(vec3 o, vec3 r, vec3 n, float w, int k, float dw, float dh, int tag = -1);
  void say(int k, vec3 a, vec3 r, float h, float emis = .05f) { sign(a, r, {0, h, 0}, tSay[k], emis); }
  void lawn(float x0, float x1, float z0, float z1, float y);
  void grove(float x, float y, float z, float h, unsigned leaf, int seed, bool fine);
  static unsigned fall(Rng &r) {
    static const unsigned c[] = {0x5f7a30, 0x6c8232, 0xb79a2a, 0xc8761c, 0xa8481f, 0x4f6e2c, 0xd0a030};
    return c[r.i(7)];
  }
  void jet(vec3 p, float yaw, int kind, bool fine);
  void helipad(vec3 c, float r, bool fine);
  void tourBoat(vec3 p, float yaw, float L, float B, int decks, unsigned hullC, unsigned band_, int name, bool fine);
  void container(MB &m, vec3 lo, bool alongX, unsigned c, int tag, float L = 12.2f);

  void carrier(bool fine);
  void submarine(vec3 p, bool fine);
  void airliner(vec3 p, float yaw, bool fine);
  void liner(bool fine);
  void landing(float x1, float zc, float L, bool fine);
  void terminal(bool fine);
  void drivingRange(bool fine);
  void lamps(float x, float z0, float z1, float step, float yaw = 0) {
    for (float z = z0; z < z1; z += step) prop(PR_LAMP, {x, 0, z}, yaw);
  }
  void heliport(bool fine);
  void ventTower(vec3 c, bool fine);
  void piers(int n, bool fine);
  static std::vector<vec2> openings(int n);
  void shore(int n, bool fine);
  void shoreNear(int n) {
    shore(n, true);
    extVignettesIn(VZ_SHORE, SHORE_W - 240, avX(A12), stZ(n + 1), stZ(n), true);
  }
  void shoreFar(int n) {
    shore(n, false);
    extVignettesIn(VZ_SHORE, SHORE_W - 240, avX(A12), stZ(n + 1), stZ(n), false);
  }
  // ---- New Jersey: the land ----  grid terrain, basalt columns, roads and pavements. Each call draws what lies inside one tile.
  struct Rect {
    float x0, x1, z0, z1;
    bool has(float x, float z) const { return x >= x0 && x < x1 && z >= z0 && z < z1; }
    bool meets(float a, float b, float c, float d) const { return a < x1 && b > x0 && c < z1 && d > z0; }
  };
  static void cutGround(std::vector<Rect> &ground, Rect cut);
  void ground_mesh(float x0, float x1, float z0, float z1, int nx, int nz, const std::function<float(float, float)> &h,
                   const std::function<Finish(vec3, vec3)> &tint, const std::function<bool(float, float)> &skip = nullptr);
  static Finish earth(vec3 p, vec3 n);
  static Finish dirt(vec3 p, vec3 n);
  void grass(float x0, float x1, float z0, float z1, float y, unsigned c = 0x687a40);
  void floor_(const Rect &t, const Rect &r, float y, Finish f);
  void board(vec3 a, vec3 r, vec3 u, vec4 uv, float emis);
  void slabIn(const Rect &t, float x0, float x1, float z0, float z1, float y, Finish top, bool fine, const Rect *bed = nullptr, Finish soil = Finish(),
              bool industrial = false);
  void street_(const Rect &t, vec3 a, vec3 b, float hw, const std::vector<float> &gaps, bool fine,
               std::vector<Rect> *ground = nullptr);
  void utility(vec3 p, float yaw, bool lampOn, int seed);
  void poleLine(const Rect &t, vec3 a, vec3 b, float yaw, int seed, const std::vector<float> &gaps);

  // ---- cliff and bank ----
  void columns(const Rect &t, bool fine);
  static float cliffFace(float z) { return fabsf(terrainY(brink(z) + 4.2f, z) - NJ_Y); }  // how far the land has fallen just east of the brink
  static bool hitsRoad(float x, float z, float r);
  void bank(const Rect &t, bool fine);
  void woods(const Rect &t, float x0, float x1, float z0, float z1, float y, float gap, bool fine);
  // ---- the quarry with its dirt track ----
  void quarry(const Rect &t, bool fine);
  void digger(vec3 p, float yaw);
  // ---- Palisade Heights ----  the town on the plateau
  void blk(vec3 lo, vec3 hi, Finish f, bool fine, int surf = SF_CONCRETE, int skip = 4);
  void clap(vec3 o, vec3 r, vec3 n, float w, float y0, float y1, unsigned c, bool fine, float gable = 0);
  static void roof2(MB &m, float x0, float x1, float z0, float z1, float y, float h, bool ridgeX, float ov, Finish f);
  void house(vec3 p, float yaw, int seed, bool fine);
  void lot(vec3 p, float yaw, float w, float D, int seed, bool fine);
  void homes(const Rect &t, Rect b, int id, bool fine, int faces = 15);
  void carPark(const Rect &t, Rect b, float y, float /*full*/, int /*seed*/, bool fine, std::vector<float> rowsZ);
  void poleSign(vec3 p, float yaw, float w, float h, vec4 uv, float up, bool fine);

  // ---- places with a name ----
  void tollPlaza(const Rect &t, bool fine);
  static constexpr float ARM_L = 3.7f;
  void tollArm();

  void gasStation(const Rect &t, vec3 c, bool fine);
  void motel(const Rect &t, vec3 c, bool fine);
  void diner(const Rect &t, vec3 c, bool fine);
  void carWash(const Rect &t, vec3 c, bool fine);
  void stripMall(const Rect &t, vec3 c, float w, bool fine);
  void mainStreet(const Rect &t, vec3 o, vec3 r, vec3 n, float L, int seed, bool fine);
  void church(const Rect &t, vec3 c, bool fine);
  void townTower(vec3 c, bool fine);
  void clinicBuilding(const Rect &t, vec3 c, bool fine);
  void policeStation(const Rect &t, vec3 c, bool fine);
  void fireHouse(const Rect &t, vec3 c, bool fine);
  void skatePark(const Rect &t, vec3 c, bool fine);
  void ballPark(const Rect &t, Rect b, bool fine);
  void bodyShop(const Rect &t, Rect b, bool fine);
  void overpass(const Rect &t, bool fine);
  void site(const Rect &t, bool fine);
  void lookout(const Rect &t, bool fine);
  void greenGantry(const Rect &t, bool fine);

#include "world/ext/casino_blocks.inl"
#include "world/ext/golf_blocks.inl"

  // ---- everything on one tile of the Jersey side ----
  void jersey(const Rect &t, bool fine);
  void jerseyNear(float x0, float x1, float z0, float z1) {
    jersey({x0, x1, z0, z1}, true);
    extVignettesIn(VZ_JERSEY, x0, x1, z0, z1, true);
  }
  void jerseyFar(float x0, float x1, float z0, float z1) {
    jersey({x0, x1, z0, z1}, false);
    extVignettesIn(VZ_JERSEY, x0, x1, z0, z1, false);
  }
  // ---- small playable-ready watercraft (motorboats, center-console skiffs, daysailers, jet skis) ----
  // Player height is ~1.75 m, WATER_Y = -2.2 m. Local +x = bow, x = 0 = stern, +z = starboard.
  enum SmallBoatKind { SB_RUNABOUT = 0, SB_SKIFF = 1, SB_SAILBOAT = 2, SB_JETSKI = 3, SB_N = 4 };

  static float smallHullW(float t, float B, float full, float stern) {
    float q = t < full ? 0.f : (t - full) / (1.f - full);
    return B * .5f * powf(std::max(0.f, 1.f - q * q), .72f) * lerp(stern, 1.f, smooth(0.f, .16f, t));
  }

  static void smallHull(MB &m, float L, float B, float gunY, float soleY, float draft, float rake, float sheer, float full, float stern,
                        float deckStart, float aftDeck, float coamW, unsigned hullC, unsigned stripeC, unsigned bootC, unsigned deckC, unsigned soleC,
                        int segs);

  static void outboardMotor(MB &m, float transomY, unsigned cowlC, unsigned bandC, float scale = 1.f);

  static void steeringHelm(MB &m, vec3 c, float r = .17f);

  static void lifeRing(MB &m, vec3 c, bool alongX, float r = .22f);

  static void boatHardware(MB &m, float L, float B, float gunY, float sheer, float full, float stern, bool sternPole);

  static void boatNameDecals(MB &m, float L, float B, float gunY, float sheer, float full, float stern, int nameIdx, unsigned hullC, bool onTransom);

  void smallBoat(vec3 p, float yaw, int kind, int seed, bool fine);

  void sailBoat(vec3 p, float yaw, float /*L*/, int seed, bool fine) { smallBoat(p, yaw, -1, seed, fine); }
  void crane(vec3 p, float H, float reach, bool fine);
  void yard(const Rect &t, bool fine);
  void lowBank(const Rect &t, bool fine);
  void boxcar(vec3 p, unsigned c, int name);
  void gabled(MB &m, Rng &r, vec3 p);
  void noiseWall(const Rect &t, bool fine);
  void horizon();

  // ---- the East River front ----
  void east(int n, bool fine);
  void council(int n, bool fine);
  void fountainAt(vec3 c);
  void eastNear(int n) {
    east(n, true);
    extVignettesIn(VZ_EAST, avX(A1), SHORE_E, stZ(n + 1), stZ(n), true);
  }
  void eastFar(int n) {
    east(n, false);
    extVignettesIn(VZ_EAST, avX(A1), SHORE_E, stZ(n + 1), stZ(n), false);
  }
  // ---- printed matter: two atlas pages ----
  inline static vec4 tGreen[16], tLine[4], tStars, tSay[64], tTown[34], tRoad[8];
  static void highway(Paint &p, unsigned bg, std::vector<std::pair<const char *, float>> lines, const char *foot = nullptr);
  static void arrow(Paint &p, unsigned c, float x, float y, float s, float a);
  inline static vec4 tStop;
  void paintJersey();
  void stopSignProp();
  void waterFar();
  static void extraSpots(std::vector<Spot> &out);
