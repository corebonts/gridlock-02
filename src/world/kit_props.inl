  // ---- collision ----
  int solid(SolidType t, vec3 c, vec3 h, float yaw, float y0, float ya, float yb, int surf, bool thin = false);
  int solidBox(vec3 lo, vec3 hi, int surf, bool thin = false) {
    vec3 c = (lo + hi) * .5f;
    return solid(SOL_BOX, c, (hi - lo) * .5f, 0, lo.y, hi.y, hi.y, surf, thin);
  }
  int solidPoly(const Poly &p, float y0, float y1, int surf, bool thin = false);
  static constexpr float PARAPET_SOLID = .95f;  // how high a roof parapet stops a man: a jump from the roof still clears it
  void trimSolid(vec2 a, vec2 b, float in, float out, float ext, float y0, float y1);
  void slopeSolid(float x0, float x1, float z0, float z1, float y0, float y1, float in, float inz);
  Ground ground(float x, float z, float yMax) const;
  Rail &rail(std::vector<vec3> p, int surf, const char *name, bool closed = false);

  void edges();
  void settle();

  // ---- small building blocks ----
  MB mb() { return MB(&mesh); }
  void slab(vec3 lo, vec3 hi, Finish s, int surf, bool thin = false);
  void ledge(vec3 lo, vec3 hi, Finish s, int surf, const char *name, Finish cap, bool capMetal = true);
  void pipeRail(vec3 a, vec3 b, float r, Finish s, const char *name, float postEvery, bool square = false);
  void sign(vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0, vec3 tint = {1, 1, 1}, bool opaque = false);

  void prop(int kind, vec3 p, float yaw = 0);
  void tileRun(int kind, vec3 a, vec3 b, float step, float yawOff = 0);

  // ---- street furniture (local frame: +x forward, +z right, y up) ----
  // ---- shape helpers ----
  using Fuv = std::function<vec3(float, float)>;
  static void patch(MB &m, int nu, int nv, const Fuv &f, vec4 r = {0, 0, 1, 1});
  static void lathe(MB &m, vec3 c, vec3 d, const std::vector<vec2> &p, int seg);
  static void decal(MB &m, vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0, vec3 tint = {1, 1, 1}) {
    m.st = S(tint, M_SIGN, .55f, emis);
    m.quadUV(a, a + r, a + r + u, a + u, uv);
  }
  static float tab(const std::vector<vec2> &t, float x);

  inline static vec4 tPolice, tTaxi, tPlate, tMail, tNews[4], tPay, tOneWay, tMetro, tBus, tAds[8], tTags[8], tPosters[12], tMural, tGraf, tGhost[3], tBoard,
      tHot, tWork, tMenu, tCabDoor, tPoliceDoor, tVan, tTruck, tBlade[8], tPole[2], tBanner, tBanner2, tDock, tSteel, tFlag, tDJ, tShuttle, tChalk[2], tCrown,
      tFresh, tMeter, tCD, tHydro;
  static vec3 mix3(unsigned a, unsigned b, float t) { return lerp(rgb(a), rgb(b), t); }
  static unsigned hex(vec3 c) { return (unsigned)(sat(c.x) * 255) << 16 | (unsigned)(sat(c.y) * 255) << 8 | (unsigned)(sat(c.z) * 255); }
  static void banded(Paint &p, const char *s, const char *font, float size, float x, float y, unsigned lo, unsigned hi, float maxW, float rot,
                     int n = 14);
  static void star(Paint &p, unsigned c, float x, float y, float r, int n = 5, float in = .42f, float rot = PI / 2);
  static void weather(Paint &p, int nx, int ny, int seed, float amt);
  // Signs collected and packed tightly, tallest first, into whole sheets of the atlas. A painting function runs once to measure, once per sheet to paint, and
  // once more to hand out the UVs.
  struct Sheet {
    struct Item {
      int w, h, page, x, y;
    };
    static const int W = 2040;
    std::vector<Item> it;
    std::vector<int> high;
    std::vector<vec4> uv;
    size_t k = 0;
    int pass = -1;
    Paint *to = nullptr;
    vec4 add(int w, int h, const std::function<void(Paint &)> &fn);
    void layout(int first);
  };
  void pack(void (Kit::*paint)(Sheet &));
  void paintProps() { pack(&Kit::props_); }
  void props_(Sheet &A);

  void lamp(float x, float z, float yaw);
  void hydrant(float x, float z, float yaw);
  void mailbox(float x, float z, float yaw);
  void newsbox(float x, float z, float yaw, int k);
  void trash(float x, float z);
  void payphone(float x, float z, float yaw);
  void bench(float x, float z, float yaw, const char *name = "Park Bench");
  void picnic(float x, float z, float yaw);
  void tree(float x, float z, float h, unsigned leaf, int seed, bool pit = true, int leaves = 620, float spread = 1.f);
  void planter(vec3 lo, vec3 hi, const char *name, int seed);
  void cone(float x, float z);
  void sawhorse(float x, float z, float yaw);
  void jersey(float x, float z, float yaw, float L, unsigned col, int tag);
  void kicker(float x, float z, float yaw, float L, float w, float h, float by = 0);
  void quarter(float x, float z, float yaw, float L, float w, float h, float deck, const char *name,
               float by = CURB);
  void fenceBay(float L, float h, bool withRail);
  void fence(vec3 a, vec3 b, float h) {
    int k = h <= 1.5f ? PR_FENCE_LO : h <= 2.7f ? PR_FENCE_MD : h <= 3.8f ? PR_FENCE_HI : PR_BACKSTOP;
    tileRun(k, a, b, 3.0f);
  }
  void picketBay();
  void woodFenceBay();
  void hoardingBay();
  void ironFenceBay(float h);
  void stoopRailProp();
  void riverRailBay();
  void cliffRailBay();
  void timberRailBay();
  void bollardProp(float r, float h, unsigned col);
  void lanternProp();
  void roofPoleProp();
  void floodPoleProp();
  void precinctLampProp();
  void boxPlanterProp();
  void parkSignProp();
  void parkBoothProp();
  void chairProp();
  void cafeTableProp(bool umb);
  void cratesProp();
  void hoopProp();
  void basketballCourt(float cx, float cz, float y, bool alongZ, bool fine);
  void bleacherProp();
  void binocularsProp();
  void crashBarrelProp();
  void tireWallProp();
  void gasPumpProp();
  void busShelter(float x, float z, float yaw);
  static void cartWheel(MB &m, vec3 h, float q);
  void hotdog(float x, float z, float yaw);
  void dumpster(float x, float z, float yaw, unsigned c, int tag);
  void manhole(float x, float z, bool steam);
  void steamStack(float x, float z);
  void subway(float x0, float x1, float z0, float z1);
  void boombox(vec3 p, float yaw);

  // ---- block-party dressing and kerb clutter ----
  static std::vector<vec3> sag(vec3 a, vec3 b, float drop, int n);
  void wire(const std::vector<vec3> &p, float r, unsigned c = 0x15161a);
  void stringLights(vec3 a, vec3 b, float drop);
  void pennants(vec3 a, vec3 b, float drop, int seed);
  void banner(vec3 a, vec3 r, float h, vec4 uv);
  void sneakers(vec3 p, unsigned c, int seed);
  void meter(float x, float z, float yaw);
  void curbDelivery(int kind);
  void garbage(float x, float z, int n, int seed, float r0 = .55f);
  void crate(MB &m, vec3 p, float yaw, unsigned c, int fill = 0);
  void bikeRack(float x, float z, float yaw, int bikes);
  // ---- fixtures of the wider city, built at the origin with y = 0 on the sidewalk ----
  void signPost();
  void shedBay();
  void newsstand();
  void foodCart();
  void roundPlanter();
  void vent(vec3 p, float yaw);
  void station(vec3 p, float yaw);
  void djSet(float x, float z, float yaw);
  void popTent(float x, float z, float yaw);
  void roadSign(float x, float z, float yaw);
  void sidewalkSale(float x, float z, float yaw);
  void couch(float x, float z, float yaw);
  void aFrame(float x, float z, float yaw, vec4 uv);
  void fruitStand(float x, float z, float w);
  void gumball(float x, float z, unsigned c);
  void polePennant(float x, float z, float y, float side, int k);
  void laundry(vec3 a, vec3 b, int seed);
  // Flat artwork on the pavement.
  void groundArt(vec3 c, vec3 r, vec3 u, vec4 uv, float y = .006f) {
    sign({c.x - (r.x + u.x) * .5f, c.y + y, c.z - (r.z + u.z) * .5f}, r, u, uv, 0, {.92f, .92f, .92f});
  }

  // ---- vehicles ----  Parked and moving ones share these meshes. Local +x is the nose; origin on the ground.
  struct CarSpec {
    std::vector<vec2> top, wid;
    float y0, wf, wr, r, ra, belt, zb, roof, zr, a0, a1, c0, c1, bulge, crown;
  };  // top/wid: hood-roofline height and half width along x; a/c: windscreen and rear glass x at belt and roof
  static const CarSpec &carSpec(int kind);
  void car(MB &m, int kind, MB *pane = nullptr, unsigned tint = 0);
  static void gapRear(MB &m, float x0, bool sd);
  void truckBody(MB &m);
  void parked(float x, float z, float yaw, int kind, unsigned tint = 0);
  // ---- buildings ----  facade frame: local x = along the wall, y = up, z = out toward the viewer
  struct BStyle {
    unsigned wall, trim;
    Mat mat;
    int floors;
    float bay;
    int kind;
    bool escape;
    bool tower;
  };  // kind 0 tenement, 1 cast iron, 2 limestone, 3 warehouse
  static const int WIN_N = 22;
  inline static std::vector<vec4> tShop, tNeon;
  inline static vec4 tGate, tWin[WIN_N];
  static const std::vector<Shop> &shops();
  static int shopIndex(int seed, int district = -1);
  static int shopArt(int k) {
    if (k >= 23) return shops()[k].display;
    return k == 21 ? 15 : k == 22 ? 21 : k;
  }
  static char roomKind(int si) {
    return si < 23 ? "sscnsscwcsssbcscssbsbcs"[si] : shops()[si].interior;
  }
  void paintShops() { pack(&Kit::shops_); }
  void shops_(Sheet &A);
  void paintWindows(Sheet &A);
  MB facade(vec3 o, vec3 r, vec3 n);

  void windowAt(MB &m, float x, float y, float w, float h, int kind, unsigned trim, int bay, float floorY, Rng &r,
                int hash);
  static void acUnit(MB &m, float cx, float y, float zb);
  static void foliage(MB &m, vec3 c, vec3 h, int n, Rng &r, float size, float flower = 0);
  static void vine(MB &m, float x, float y, float w, float h, int n, int seed);
  struct Op {
    float x, w;
    int t;
  };  // opening in a wall: 0 window, 1 bricked up, 2 boarded, 3 glass block
  void band(MB &m, float xa, float xb, float y, float F, float sill, float wh, const std::vector<Op> &ops, unsigned trim, int kind, Rng &r, int hash);
  void gateTags(MB &m, float x, float y, float w, float h, float z, int k);
  static void downpipe(MB &m, float x, float y0, float y1);
  void fireEscape(MB &m, float x, float w, float base, int floors, float fh, int seed = 1);
  static void dish(MB &m, vec3 p, float r, float a);
  void waterTower(vec3 p, float s);
  void bladeSign(MB &m, float x, float y, float w, float h, vec4 uv, unsigned edge);
  static void racks(MB &m, vec3 o, vec3 u, vec3 n, float L, float H, float iw, float step, const unsigned *pal, int np, Rng &r);
  static void shopRoom(MB &m, float a, float b, int si, Rng &r, int open);
  void storefront(MB &m, float x0, float w, int k, float h, unsigned trim, Rng &r, bool gated,
                  int open = 0);
  void stoop(MB &m, vec3 o, float x0, float w, float h, const BStyle &b, Rng &r);
  void building(vec3 o, vec3 r, vec3 n, float w, BStyle b, std::vector<int> shopIdx, int seed, float depth = 16, int skip = 0);
  void partyWall(MB &m, float w, unsigned col, const std::vector<const char *> &rows, int seed);
  void steelDoor(MB &m, float x, float y0);
  void rollGate(MB &m, float x, float y0, float w, float h, vec4 uv, int tag = -1);
  void barWindow(MB &m, float x, float y, float w, float h, int k);
  void meters(MB &m, float x, float y);
  void billboard(vec3 c, float w, float h, float yaw, int ad, float leg = 2.f);
  void scaffold(float x0, float x1, float z0, float z1);
  // ---- the layout ----
  void line(float x0, float z0, float x1, float z1, float w, unsigned c, float y = .004f);
  void put(int kind, float x, float z, float yaw = 0, float y = CURB) { prop(kind, {x, y, z}, yaw); }
  void ground_();
  void plaza();
  void park();
  void streetPad(float x0, float x1, float z0, float z1);
  void puddles();
  void street();
  void city();
  void flanks();
  static void floods(MB &m, float a, float b, float y, int n);
  void backs();
