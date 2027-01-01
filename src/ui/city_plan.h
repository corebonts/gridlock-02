// ============================================================================
//  21. CITY PLAN
//      One drawing of the whole city as soft-edged polygons, built once from
//      gMap, turned and scaled on the GPU. The radar is a round window onto it,
//      the big map the same drawing with names, a legend and a pin.
// ============================================================================


struct Chart {
  struct V {
    float x, z, nx, nz, w, least, out;
    uint8_t c[4];
  };  // the corner moves along n by w metres, by `least` pixels at the least, and half a pixel in or out for the soft edge
  static constexpr unsigned WATER = 0x16384a, ROAD = 0x9b958d, WALK = 0x4b4850, LAND = 0x46444b, GREEN = 0x3c6334, SAND = 0x7d6c4a, WAY = 0xfbb51c,
                            HOT = 0xd9b98a;
  std::vector<V> vb;
  GLuint vao = 0, vbo = 0, rao = 0, rbo = 0;
  GLsizei n = 0, rn = 0;
  GLint metroAt = 0;  // the lines of the metro lie behind the city in the same buffer
  GLsizei metroN = 0;
  Prog prog;
  struct Part {
    vec2 c;
    float r;
    GLint first;
    GLsizei n;
  };
  std::vector<Part> part;
  std::vector<GLint> from;
  std::vector<GLsizei> many;
  struct Mark {
    const char *name;
    vec2 p;
    int tier;
  };
  std::vector<Mark> marks;
  std::vector<Blip> fixed;  // names on the big map; places that are always on it

  void put(vec2 p, vec2 q, float w, float least, float out, vec4 c);
  void fill(const Poly &q, vec4 c);
  void rect(float x0, float z0, float x1, float z1, vec4 c) { fill({{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}, c); }
  void disc(float x, float z, float r, vec4 c, float ry = -1);
  void band(const std::vector<vec2> &p, float hw, float least, vec4 c);
  void dashedBand(const std::vector<vec2> &p, float dashLen, float gapLen, float hw, float least, vec4 c);
  static std::vector<vec2> flatten(const std::vector<vec3> &p, float ext = 0);

  void build();
  void special(const Block &b);
  void cut(vec2 at, float r);
  void init();

  // ---- views ----
  struct Eye {
    vec2 at{0, 0};
    float k = 1, a = 0;
    vec2 mid{0, 0};
    vec2 to(vec2 w) const;
    vec2 back(vec2 q) const;
  };                                        // world point `at` lands on `mid`, k canvas units to the metre, turned by a
  void render(const Eye &e, float round, bool metro);
  void metroLines();

  // ---- foot & skate navigation: bidirectional roads + pedestrian paths (parks, plazas, bridge walkways, arcades) ----
  struct FootNav {
    struct Edge {
      int a = 0, b = 0;
      float cost = 0, weight = 1.f;
      std::vector<vec3> pts;
      std::vector<float> cum;
    };
    struct Adj {
      int to = -1, edge = -1;
      float cost = 0;
    };
    struct Node {
      vec3 p;
      bool road = false;
      std::vector<Adj> out;
    };
    struct Hit {
      int eid = -1;
      float s = 0, score = 1e18f;
      vec3 pt;
    };
    std::vector<Node> node;
    std::vector<Edge> edge;
    static constexpr float CELL = 40.f;
    static const int CX = 100 + NJ_EXTENSION / 40, CZ = 66 + (NORTH_EXTENSION + SOUTH_EXTENSION) / 40;
    std::vector<std::vector<int>> cell;
    std::once_flag built;

    static int cellOf(float x, float z);
    void addEdge(int a, int b, std::vector<vec3> pts, float weight);
    bool nearHop(int a, int b) const;
    void build();
    void ensure() { std::call_once(built, [this] { build(); }); }

    Hit projectEdge(int eid, vec3 p, float yWeight) const;
    std::vector<Hit> snap(vec3 p, float yWeight, int maxCand = 4) const;
    static void pushUnique(std::vector<vec3> &out, vec3 p) {
      if (out.empty() || len(flat(out.back() - p)) > 0.35f) out.push_back(p);
    }
    static vec3 evalEdge(const Edge &e, float s);
    static void appendSlice(std::vector<vec3> &out, const Edge &e, float s0, float s1);
    std::vector<vec3> route(vec3 from, vec3 to);
  };
  FootNav footNav;

  // ---- the way to go: worked out beside the frame, since it can take milliseconds ----
  std::vector<vec3> way, nextWay;
  std::future<std::vector<vec3>> job, nextJob;
  float wayT = 9;
  vec3 wayTo{1e9f, 0, 0}, wayAsk{1e9f, 0, 0};
  vec3 nextFrom{1e9f, 0, 0}, nextTo{1e9f, 0, 0}, nextAskFrom{1e9f, 0, 0}, nextAskTo{1e9f, 0, 0};
  bool wayFoot = true, wayAskFoot = true, wayDirect = false, nextDirect = false;
  size_t wayAt = 0;
  bool footMode(int m) const { return m == PM_FOOT || m == PM_BOARD || (m != PM_CAR && m != PM_BIKE && wayAskFoot); }
  std::vector<vec3> footRoute(vec3 from, vec3 to) { return footNav.route(from, to); }
  void routing(float dt, vec3 from, vec3 head, bool foot);

  // ---- smart route-following query for the 3D compass ----
  enum NextTurn { NT_NONE = 0, NT_STRAIGHT, NT_LEFT, NT_RIGHT, NT_UTURN };
  struct CompassNav {
    bool active = false;
    bool aerial = false;
    bool isPin = false;
    bool turnSoon = false;
    bool hasNext = false;
    int nextTurn = NT_NONE;
    vec3 aimPos{0, 0, 0};
    vec3 targetPos{0, 0, 0};
    vec3 nextPos{0, 0, 0};
    float distM = 0.f;
    unsigned col = WAY;
  };
  CompassNav compassNav(const Snap &s) const;

  static int iconOf(int b);
  static bool pale(unsigned c);
  void blip(float x, float y, const Blip &b, float t, float sz, float dy = 0, float a = 1);
  void nextGoalBlip(float x, float y, unsigned col, float sz, float dy = 0, float a = 1);
  float zoom = 150, lead = 0;
  double clock = 0;
  void radar(const Snap &s, const View &v, float dt, float cx, float cy, float r, float a);

  // ---- the big map ----
  vec2 look{0, 0}, cur{640, 360};
  float mag = .3f, magTo = .3f, openT = 0;
  bool drag = false, moved = false;
  vec2 grabAt{0, 0}, grabLook{0, 0};
  Eye eye;
  std::string flash;
  float flashT = 9;
  struct Box {
    float x, y, w, h;
  };
  enum LegAct {
    LA_NONE = 0,
    LA_PAN_UP,
    LA_PAN_DOWN,
    LA_PAN_LEFT,
    LA_PAN_RIGHT,
    LA_ZOOM_OUT,
    LA_ZOOM_IN,
    LA_OK,
    LA_TRAVEL,
    LA_CYCLE,
    LA_DELIVER,
    LA_RESET,
    LA_BACK
  };
  struct LegHit {
    Box b;
    int act;
  };
  std::vector<LegHit> legHits;
  bool legPress = false;
  int legHeld = LA_NONE;
  float legHoldT = 0;
  struct TravelDest {
    const char *name;
    vec3 blipP, landP;
    float yaw;
    int icon;
    unsigned col;
    bool home;
  };
  std::vector<Box> used, travelBoxes;
  Box travelPanel{0, 0, 0, 0}, deliverBox{0, 0, 0, 0};
  int travelHover = -1, travelIdx = -1;
  bool deliverHover = false;
  static bool inBox(vec2 p, const Box &b) { return p.x >= b.x && p.x < b.x + b.w && p.y >= b.y && p.y < b.y + b.h; }
  int legendAt(vec2 p) const;
  static bool legRepeatable(int a) { return a >= LA_PAN_UP && a <= LA_ZOOM_IN; }
  void legNudge(int act);
  void legHoldStep(int act, float dt);
  static std::vector<TravelDest> travelDests();
  static const char *travelBlock();
  int travelAtCur(const std::vector<TravelDest> &dests) const;
  bool travelTo(const TravelDest &d);
  bool room(float x, float y, float w, float h, bool keep = true);
  float least() const { return std::max(ink.H / (MAP_Z1 - MAP_Z0 + 60), ink.W / (MAP_X1 - MAP_X0 + 260)); }
  void open(vec3 p);
  int steer(float dt, vec2 mv, float zm, float wheel, vec2 mouse, bool mouseMoved, bool press, bool click, bool ok, bool travel = false, bool cycle = false,
            bool deliver = false);
  Eye view() const;
  void name(Face f, float sz, vec2 at, vec4 c, const std::string &s, float rot, float track, float pad = 3, bool must = false, float ol = 2);
  void big(const Snap &s, float dt);
};
SHARED Chart chart;
