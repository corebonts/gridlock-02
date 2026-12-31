  // ---- city blocks: streets, sidewalks, lots, buildings --------------------
  // blockNear makes everything seen and touched up close; blockFar draws the same plan from more than 150 m away with a few thousand vertices.
  // ---- printed matter for the wider city: shop fascias, marquees, street names, road markings ----
  // trade: d deli, p pizza, r restaurant, b bar, y cafe, g grocer, s souvenirs, v video, e electronics, f fabric and wholesale, c clothes, h shoes, x
  // drugstore, o office services, j jeweller, l laundry, n hair and nails, t tickets, q smart shop, m odds and ends
  struct Fascia {
    char trade;
    const char *name, *sub;
    unsigned bg, fg, trim;
    int font, look;
  };  // look: 0 framed board, 1 raised letters on dark, 2 split colour, 3 stripes, 4 roundel, 5 plain with a rule
  static const std::vector<Fascia> &fascias();
  struct Show {
    const char *house, *title, *line;
    unsigned bg, fg, hot;
    int font;
  };  // theatres and what is on. None of these ever ran
  static const std::vector<Show> &shows();
  struct Inn {
    const char *name;
    unsigned bg, fg;
    int font;
  };
  static const std::vector<Inn> &inns();
  static const char *face(int k) {
    const char *f[] = {F_COND, F_FUTURA, F_IMPACT, F_ROCK, F_BRUSH, F_COPPER};
    return f[k];
  }

  inline static std::vector<vec4> tFascia, tShow, tHouse, tInn, tInnUp, tAvName;
  inline static vec4 tStName[ST_HI + 1], tBwayName, tArrow[3], tBusLane, tRail, tGrate, tPark, tRates, tBank, tGarage, tBoards[6], tFireHouse, tFreight,
      tNoPark, tOneWayL, tNewsTop, tCoffee, tMags, tStation[ST_HI - ST_LO + 1], tShed, tHoist, tAutoBody, tMenuBoard, tNumber[6];
  void paintCity() { pack(&Kit::city_); }
  void city_(Sheet &A);
  // Only a local scratch list during mesh generation. Never depend on which neighboring tile loaded first.
  struct Tenant { vec2 p; int art; };
  using Tenants = std::vector<Tenant>;
  static bool repeats(const Tenants *tenants, vec2 p, int art);
  static int dealShop(const char *trades, int &hand, int salt, int side, vec2 p, const Tenants *tenants);
  // ---- the street: kerbs, paint on the road, corner posts and everything that stands on the sidewalk ----
  bool farView = false;  // building the version seen from more than 150 m away
  void padPoly(const Poly &p, float y, Finish top, Finish side, float drop);

  // The outline of a pad with its corners named, wound so that walking along it keeps the block on the left hand and the road on the right (normal n points at
  // the road).
  struct Side {
    vec2 a, b, d, n;
    float L, walk;
    int av, st;
    bool bway;
  };  // av or st: which avenue or street it faces, -1 if none
  static Poly wound(Poly p) {
    if (polyArea(p) > 0) std::reverse(p.begin(), p.end());
    return p;
  }
  static Poly tidy(const Poly &p);
  static std::vector<Side> sides(const Poly &pad);
  static float walkDepth(vec2 n) { return fabsf(n.x) > .995f ? WALK_AV : fabsf(n.y) > .995f ? WALK_ST : BWAY_WALK; }

  // ---- corner posts and signals ----
  // Every signalled junction gets a mast arm on the far right corner for its avenue and street traffic, and one on the opposite corner when either road is
  // two-way. Otherwise two short poles repeat the signal.
  using SignalHead = KitSignalHead;  // p: middle of the housing (red .3 above it, green .3 below), n: the way it faces, phase: whose light it shows, walk: a WALK sign, for people going the
      // same way as that phase, post: foot of its pole
  struct Corner {
    int node;
    vec2 v, e0, e1;
    vec3 p;
    int sx, sz, kind;
    float yaw;
  };  // v: kerb corner, e0 e1: the ways along its two kerbs. kind: 0 plain, 1 mast arm, 2 mast arm mirrored, 3 short pole, 4 lamp with street names
  static std::vector<Corner> corners(const Block &b);
  static void signalHeads(int node, std::vector<SignalHead> &out);
  static void housing(MB &m, vec3 c, float yaw, bool walk);
  void mastArm(bool mirror);
  void shortSignal();
  void cornerLamp(const Corner &c);
  static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

  // ---- what stands where along the kerbs. Pure data, so the traffic system can ask for the legal parking spaces of any block ----
  using Spot = KitSpot;  // a parking space: centre of the car on the road, heading. want: 0 anything, 1 a cab stand, 2 trucks loading, 3 a parking lot stall
  using Item = KitItem;
  using Cut = KitCut;  // stretch of kerb lowered for a crossing or a driveway
  static bool stationAt(int av, int n) {
    return ((av == A8 || av == A7) && (n == 34 || n == 42 || n == 50 || n == 59)) || (av == A8 && (n == 50 || n == 63)) ||
           (av == A6 && (n == 34 || n == 42 || n == 47 || n == 57)) || (av == ALEX && (n == 33 || n == 42 || n == 51 || n == 59 || n == 63)) || (av == A5 && n == 53);
  }
  // ---- the plan: which building stands on which lot. Pure data from the block number, shared by the near and far versions ----
  using Use = KitUse;
  using Face = KitFace;  // a wall against a neighbour, over the back yards, on a side street, on an avenue or Broadway
  using Tier = KitTier;  // one stack of floors; heights above the sidewalk
  using Lot = KitLot;  // G: height of the ground floor, F: of the others, H: roof. style: M_FACADE style or M_CURTAIN tint. main: the avenue is its front

  static float centre(float x, float z) {
    float a = (x - 790) / 430, b = (z + 130) / 620;
    return expf(-a * a - b * b);
  }  // 1 in the middle of the business district, 0 by the rivers
  static int useOf(char c);
  static const char *avenueMix(int a, int n);
  static const char *middleMix(int i, int n);
  static std::vector<uint8_t> faces(const Poly &q, const std::vector<Side> &yard);
  static Lot makeLot(const Poly &raw, int use, const std::vector<Side> &yard, Rng &r);
  static float usual(int use) {
    static const float w[] = {7.6f, 6.4f, 19, 22, 30, 24, 28, 38, 27, 20, 18, 14, 30, 22, 17, 24, 10};
    return w[use];
  }  // usual width of a lot on the street
  static std::vector<Lot> plan(const Block &b);
  static void expose(std::vector<Lot> &out);
  static bool inside(const Poly &p, vec2 q);

  // ---- the ground floor, cut into modules along each street front ----
  enum ModKind { MD_WALL, MD_SHOP, MD_OLD, MD_DOOR, MD_STOOP, MD_LOBBY, MD_APT, MD_HOTEL, MD_DOCK, MD_THEATRE, MD_GARAGE, MD_BANK, MD_GATE, MD_FIRE };
  struct Module {
    int kind;
    float x, w;
    int art;
  };                                                                                    // art: which sign, show, hotel...
  static bool drives(int k) { return k == MD_GARAGE || k == MD_GATE || k == MD_FIRE; }  // needs a lowered kerb
  static const char *tradesAt(vec2 c, bool ave);
  static std::vector<Module> modules(const Lot &l, size_t e, int salt, Tenants *tenants = nullptr);
  // ---- building it: walls, ground floors, roofs. farView keeps the outline, colours and signs and drops the rest ----
  static vec3 alongOf(const MB &m) { return {m.X.m[0], 0, m.X.m[2]}; }
  // Cornices, copings and floors that follow two sides of a plot overlap in the corner square. Raising each run by a few millimetres according to the way it
  // heads keeps their faces apart, and clear of a roof or pavement at the plain height, so they do not flicker.
  static float cornerLift(vec2 d) { return .004f + .016f * fabsf(d.x) / std::max(len(d), 1e-4f); }
  static float cornerLift(const MB &m) { return cornerLift({m.X.m[0], m.X.m[2]}); }
  // The same for runs laid round a polygon, edge i of n heading d: neighbouring edges never share a height, whatever the angle between them.
  static float edgeLift(size_t i, size_t n, vec2 d) {
    const int odd = i + 1 == n && (n & 1) ? 2 : (int)(i & 1);
    return .004f + .007f * odd + .003f * fabsf(d.x) / std::max(len(d), 1e-4f);
  }
  void hold(const MB &m, vec3 lo, vec3 hi, int surf, bool thin = true);
  void edgeRail(const MB &m, vec3 a, vec3 b, int surf, const char *name) {
    if (!farView) rail({xform(m.X, a), xform(m.X, b)}, surf, name);
  }
  static void flatWall(MB &m, float x0, float x1, float y0, float y1, float z = 0) {
    if (x1 - x0 > .01f && y1 - y0 > .01f) m.quad({x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z});
  }
  static Finish wallOf(const Lot &l, float shade = 1) {
    return S(rgb(l.wall) * shade, l.mat == M_CURTAIN || (l.style >= 1 && l.style <= 5) ? M_STONE : M_BRICK, .9f, 0, .5f);
  }
  static void windows(MB &m, const Lot &l, float W, float x0, float x1, float y0, float y1, float z = 0);

  // ---- ground floor modules, each x0..x0+w wide and G high ----
  static Finish awningCloth(unsigned color, int stripe, int seed) {
    Rng fade(uint32_t(seed)*37u + stripe);
    return S(lerp(rgb(color), rgb(0xb9ac94), fade.r(.025f,.14f)), M_CLOTH, .9f);
  }
  // Both glass and the concrete under it carry the same hours (see shopLight).
  static constexpr float SHOP_WARM = .25f, SHOP_COOL = .5f, SHOP_LATE = .75f, SHOP_ALWAYS = 1.f;
  static void shopSpill(MB &m, float a, float b, float hours);
  static float shopWidthParam(float w) {
    float c = clampf(w, .5f, 24.7f);
    return std::min(1.f, ceilf(c * 255.f / 25.2f) / 255.f);
  }
  static void shopFrontFar(MB &m, float a, float b, float height, float u, float hours, bool shut, int art = -1);
  void shopLite(MB &m, float x0, float w, float G, int k, unsigned trim, int seed);
  void groundWall(MB &m, float x0, float w, const Lot &l, int seed);
  void tenementDoor(MB &m, float x0, float w, const Lot &l, int seed);
  void lobby(MB &m, float x0, float w, const Lot &l, int art);
  void canopyDoor(MB &m, float x0, float w, const Lot &l, int seed, float walk);
  void flagpole(MB &m, float x, float y, int k);
  void hotelDoor(MB &m, float x0, float w, const Lot &l, int k);
  void dock(MB &m, float x0, float w, const Lot &l, int seed);
  void gates(MB &m, float x0, float w, const Lot &l, int seed, bool sign);
  bool bayOpen = false;  // the garage being drawn can be driven into; the others have their shutter down
  static constexpr float BAY_D = 9, BAY_H = 4.4f, BAY_UP = 2.0f;
  void garageDoor(MB &m, float x0, float w, const Lot &l);
  void theatre(MB &m, float x0, float w, const Lot &l, int k);
  void bank(MB &m, float x0, float w, const Lot &l);
  void fireHouse(MB &m, float x0, float w, const Lot &l);

  void module(MB &m, const Lot &l, const Module &q, int seed, float walk);
  // ---- upper floors, roofs and lots without a building ----
  void escapeLite(MB &m, float x, float w, float base, int floors, float F, int seed);
  void waterTankFar(vec3 p, float s);
  void roof(const Lot &l, const Tier &t, bool top);
  static int garageBay(const Lot &q, int salt, float &a, float &b);
  void carveBay(const Poly &p, int e, float a, float b, float top);
  void raise(const Lot &l, int salt, int blockId = -1, int lotIdx = -1, Tenants *tenants = nullptr);
  void hoardingProp(int k);
  void roofHvacProp();
  void hoarding(vec2 a, vec2 b, float y, float w, int k);

  // ---- open ground: plazas, parking lots, building sites ----
  void granite(vec3 lo, vec3 hi, unsigned c, const char *name) {
    ledge(lo, hi, S(c, M_STONE, .35f, 0, 1), SF_CONCRETE, name, S(rgb(c) * 1.12f, M_STONE, .25f, 0, 1), false);
  }
  void plazaFurniture(const Lot &l, const Tier &t);
  void pocket(const Lot &l);
  void parkingLot(const Lot &l, int salt);
  static std::vector<Spot> stalls(const Lot &l);
  // Steel frame going up behind a plywood fence, with a tower crane.
  static Finish yelRail() { return S(0xe0a818, M_METAL, .5f); }
  void site(const Lot &l);
  // ---- the layout of every sidewalk: driveways, stops, posts, trees, parking ----
  enum { IT_SUBWAY = PR_COUNT, IT_VENT, IT_STEAM };
  using Street = KitStreet;                                                               // cut: one list per side, pads in order
  static float yawTo(vec2 f) { return atan2f(f.y, f.x); }                                 // yaw whose +x looks along f
  static float faceTo(vec2 f) { return atan2f(f.x, -f.y); }                               // yaw whose -z looks along f: benches and shelters
  static bool ramp57(const Side &s, float x) { return s.st == 57 && x < avX(A10) + 12; }  // the bridge approach runs over this stretch
  static Street furnish(const Block &b, const std::vector<Lot> &lots);
  static int newsKind(int k) { return k & 3 ? PR_NEWS2 + (k & 3) - 1 : PR_NEWSBOX; }
  static void kerbSpots(const Block &b, std::vector<Spot> &out);

  // ---- pavement ----
  void pavement(const Poly &pad, const std::vector<std::vector<Cut>> &cuts, size_t first, bool solidToo);
  void walks(const Block &b, bool solidToo);

  // ---- the roadway: asphalt and everything painted on it ----
  void roads(float x0, float x1, float z0, float z1);
  void median(vec3 c, float hl, float w);
  // ---- the block party's own block: what surrounds the old street, and how it looks from far away ----
  static std::vector<Lot> skateOld(int n);
  static std::vector<Lot> skateLots(int n);
  static std::vector<Spot> skateCars();
  void dress(vec3 o, vec3 r, float w, float H, unsigned wall, unsigned trim, int style, int seed);
  void skateEdges(int n);
  void keepHalf(bool north);
  void skateNear(const Block &b);
  void skateFar(const Block &b);
  void protoProp(int k);
  void farTree(vec3 p, unsigned leaf, float height = 7.5f, float spread = 1.f);
  void sidewalkLife(const Block &b, const std::vector<Lot> &lots);
  void posts(const Block &b);
  void openGround(const Lot &l, int salt);
  void cityBlock(const Block &b);
  void yards(const Block &b, const std::vector<Lot> &lots);
  void blockNear(const Block &b);
  void blockFar(const Block &b);

  void edge(bool north, int n, float x0, float x1, float z0, float z1) {
    headland(north, n, x0, x1, z0, z1);
  }
  void edgeNear(bool north, int i, float x0, float x1, float z0, float z1) { edge(north, i, x0, x1, z0, z1); }
  void edgeFar(bool north, int i, float x0, float x1, float z0, float z1) {
    farView = true;
    edge(north, i, x0, x1, z0, z1);
  }
