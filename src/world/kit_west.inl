  // ---- landmarks and the park ----------------------------------------------
  // Return true when a block is one of ours, false to leave it to the ordinary city builder.
  // ---- the west side: Times Square and its theatres, Herald Square, the arena, the post office, the bus terminal, the Empire State, Bryant Park and the
  // library, the convention center ---- Every builder makes the near and the far version from the same numbers, so the swap between them cannot be seen; `nr`
  // adds solids, ledges, props and relief.
  struct WWall {
    vec3 o, r, n;
    float w;
  };  // a straight wall seen from outside: lower left corner at the pavement, direction along it, outward normal, length
  static Poly wRect(float x0, float x1, float z0, float z1) { return {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}; }
  static Poly wCut(const Poly &p, float x0, float x1, float z0, float z1) {
    return clipPoly(clipPoly(clipPoly(clipPoly(p, {x0, 0}, {1, 0}), {x1, 0}, {-1, 0}), {0, z0}, {0, 1}), {0, z1}, {0, -1});
  }
  static Poly wIn(const Poly &p, float d) {
    return insetPoly(p, [d](vec2) { return d; });
  }
  static Poly wLine(const Poly &pad) {
    return insetPoly(pad, [](vec2 n) { return fabsf(n.x) > .995f ? WALK_AV : fabsf(n.y) > .995f ? WALK_ST : BWAY_WALK; });
  }  // building line behind the sidewalks
  static bool wHas(const Poly &p, vec2 q);
  static WWall wSide(vec2 a, vec2 b, float y = CURB);
  static std::vector<WWall> wWalls(const Poly &p, float y = CURB);
  static WWall wFace(const Poly &p, vec2 n);
  MB wAt(const WWall &w) { return facade(w.o, w.r, w.n); }
  static vec3 wPt(const WWall &w, float x, float y, float z) { return w.o + w.r * x + vec3{0, y, 0} + w.n * z; }
  static Finish wStyle(int st, unsigned c) {
    return st < 10 ? S(c, M_FACADE, .9f, 0, st / 8.f) : S(c, M_CURTAIN, .1f, 0, (st - 10) / 8.f);
  }  // 0..7 a masonry wall with windows, 10.. a glass curtain wall
  void wSkin(const WWall &w, float y0, float y1, Finish f, int seed, float x0 = 0, float x1 = -1);
  void wPiers(const WWall &w, float y0, float y1, float bay, float half, float d, Finish f, float x0 = 0, float x1 = -1);
  void wBelt(const WWall &w, float y, float h, float d, Finish f);
  enum { WM_NOSOLID = 1, WM_PLAINTOP = 2, WM_PIERS = 4, WM_CORNICE = 8 };
  void wMass(const Poly &p, float y0, float y1, Finish f, int seed, bool nr, int k = 0, unsigned trim = 0xb0a894, vec3 shops = {0, 0, 0});
  void wRoof(const Poly &p, float y, int seed, bool nr, bool tank = false);

  // ---- signs ----
  static Finish wVideo(int ch, float em = .30f) { return S(0xffffff, M_SCREEN, .5f, em, (ch & 15) / 16.f); }
  void wBoard(const WWall &w, float x, float y, float W, float H, vec4 uv, float em, bool nr, float out = .6f,
              int video = -1);
  void wSigns(const WWall &w, float x0, float x1, float y0, float y1, int seed, bool nr, float maxW = 15);
  void wName(const WWall &w, float cx, float y, float h, vec4 uv, float em, float z = .12f);
  void wBlade(const WWall &w, float x, float y, float h, float d, vec4 uv, bool nr,
              unsigned edge = 0x8a1a1a);
  static void wBulbs(MB &m, vec3 a, vec3 b, vec3 up, float step, float s = .07f);
  void wMarquee(const WWall &w, float cx, float W, int show, bool nr, float D = 4.1f);
  void wGlass(const WWall &w, float x0, float x1, int kind, bool nr, float h = 4.3f, unsigned trim = 0x2c3034, bool posh = false);
  void wShops(const WWall &w, float x0, float x1, int seed, bool nr, int open = 0);
  void wLamp(vec3 p, vec3 c, float r) { lights.push_back({p, c, r, {0, 0, 0}, 0}); }

  // ---- masonry ----
  static void wArch(MB &m, float cx, float y, float w, float h, Finish glass, Finish trim, float d, float uSeed = 0, int bars = 2);
  static void wColumn(MB &m, vec3 p, float r, float h, Finish f, int seg = 14);
  void wBalustrade(vec3 a, vec3 b, Finish f, float h = .95f, bool rl = true,
                   const char *nm = "Stone Balustrade");
  static void wFigure(MB &m, vec3 p, float yaw, float h, Finish f, int pose = 0);
  void wSteps(vec3 p, float yaw, int n, float rise, float tread, float hw, Finish f, bool nose = true);
  void wHubba(vec3 a, vec3 b, float hw, float lift, Finish f, const char *nm = "Hubba Ledge");
  void wSlope(vec3 a, vec3 b, float hw, Finish top, Finish side, int surf, bool nr, float thick = -1);
  void wBeam(MB &m, vec3 a, vec3 b, float w, float h);
  void wFlag(vec3 p, float h, int seed);

  // ---- streets around our blocks ----
  void wKerb(const Block &b, bool trees = false);
  void wStreet(const Block &b, bool nr, bool trees = false);

  // ---- printed art of the west side: billboards, theatre boards, names in stone and neon. Every brand and show is made up ----
  inline static vec4 twWide[16], twTall[12], twShow[16], twBlade[8], twTick[2], twName[10], twCarve[3], twWin[4], twDoor[2], twWork[4], twGate, twClock, twYear,
      twBus[3], twBag, twPort, twCup, twFlag, twPosh[8];
  static void wGrad(Paint &p, unsigned lo, unsigned hi, float x, float y, float w, float h, int n = 48) {
    for (int i = 0; i < n; i++) p.fill(hex(mix3(lo, hi, (i + .5f) / n)), x, y + h * i / n, w, h / n + 1);
  }
  static void wCity(Paint &p, unsigned c, unsigned lit, float y, float h, int seed);
  static void wBottle(Paint &p, float x, float y, float s, unsigned c, unsigned lab);
  static void wShoe(Paint &p, float x, float y, float s, unsigned a, unsigned b);
  static void wFace(Paint &p, float x, float y, float s, unsigned skin, unsigned hair, unsigned lip);
  void paintWest();
  // ---- Times Square: ten blocks around the crossing of Broadway and 7th Avenue ----
  enum WLotKind { WL_SIGN, WL_OLD, WL_OFFICE, WL_THEATER_N, WL_THEATER_S, WL_HOTEL, WL_CLOCK, WL_FINS, WL_CORNER };
  struct WLot {
    float x0, x1, f0, f1, ph, h, in;
    int st;
    unsigned col;
    int k;
  };  // f0..f1: share of the block's depth, north to south; ph: podium height, in: how far the tower stands back from it; st: see wStyle
  static const std::vector<WLot> &timesLots(int i, int n);
  void theatre(const Poly &p, float side, float H, int show, int seed, bool stone, bool nr);
  void oldBlock(const Poly &p, const WLot &l, int seed, float ave, bool nr);
  void wPlaza(float x0, float x1, float z0, float z1, int seed);
  void timesLot(const Block &b, const Poly &in, const WLot &l, int seed, float ave, float sq, bool nr);
  static Poly tickerPoly();
  void tickerTower(bool nr);
  void timesIsland(const Poly &pad, int n, bool nr);
  void timesBlock(const Block &b, bool nr);
  static void westLive(MB &b, vec3 eye);
  // ---- 34th Street: the store on Herald Square, the arena, the post office, the Empire State; and the bus terminal ----
  static constexpr float WE_X = 718, WE_Z = 1027.5f;  // axis of the Empire State
  // Stages of the tower: half width east-west, half depth, foot and head above the pavement.
  struct WStage {
    float hx, hz, y0, y1;
  };
  static const std::vector<WStage> &empireStages();
  static void wCrown(MB &m, bool glow);
  inline static GpuMesh wGlowMesh;
  void empire(const Block &b, bool nr);

  // ---- the department store that fills a whole block, and the little square in front of it ----
  void herald(const Block &b, bool nr);

  // ---- the round arena behind its office slab ----
  void wOvalSolid(float x, float z, float a, float b, float y0, float y1);
  void arena(const Block &b, bool nr);

  // ---- the post office: twenty columns' worth of granite over a full-width flight of steps, and a truck run straight through the mail hall ----
  void postOffice(const Block &b, bool nr);

  // ---- the bus terminal: two wings joined over 41st Street, steel X-trusses, a ramp up to rooftop parking and a gap to jump between the roofs ----
  void wTruss(const WWall &w, float x0, float x1, float y0, float y1, float bay, bool nr, float out = .9f);
  void busTerminal(const Block &b, bool nr);
  // ---- the park behind the library: one double block from 42nd to 40th. Tile 41 owns the library and the north half of the park, tile 40 the south half ----
  void wLion(vec3 p, float yaw, Finish f);
  static void wChair(MB &m, vec3 p, float yaw);
  void wTable(float x, float z, float y, int seed, bool open);
  void wKiosk(float x, float z, float y, int k);
  void wCarousel(float x, float z, float y);
  void library(bool nr);
  void bryant(const Block &b0, bool nr);

  // ---- the glass hall along the river: one building over four blocks, with 35th, 36th and 37th Street running underneath it ----
  static constexpr float CV_X0 = -418, CV_X1 = -278, CV_Z0 = 696, CV_Z1 = 941;
  void wLattice(const WWall &w, float y0, float y1, float cell, bool nr);
  void convention(const Block &b, bool nr);
  bool westNear(const Block &b) { return west(b, true); }
  bool westFar(const Block &b) { return west(b, false); }
  bool west(const Block &b, bool nr);
