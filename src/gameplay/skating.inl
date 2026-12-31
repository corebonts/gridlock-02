// ============================================================================
//  13. SKATING
//     120 Hz simulation. The skater is a point on the ground with a heading;
//     speed lives along the wheels, so ramps, carving and grinds all follow
//     from projecting gravity and velocity onto whatever is underneath.
// ============================================================================

static const float DT = 1.f / 120, GRAV = 11.2f, CRUISE_MAX = 6.2f, PUSH_MAX = 8.8f, SPIN_RATE = 7.6f, COMBO_T = 1.0f;
static const float STEP_UP = .16f, BUMP_UP = .26f, AIR_STEP = .24f,
                   SLAM = 6.0f;  // rolls over curbs, bumps up low pads, clips onto edges in the air, bails above this wall speed

struct Popup {
  std::string s;
  float t = 0, life = 1.6f;
  vec4 col;
  float size = 26;
};
struct FlipDef {
  Key k;
  const char *name;
  float roll, shove, pitch, dur;
  int pts;
};
static const FlipDef FLIPS[] = {{K_KICK, "Kickflip", 1, 0, 0, .44f, 100},       {K_HEEL, "Heelflip", -1, 0, 0, .44f, 100},
                                {K_SHOVE, "Pop Shove-It", 0, .5f, 0, .40f, 80}, {K_TRE, "360 Flip", 1, 1, 0, .56f, 300},
                                {K_HARD, "Hardflip", 1, -.5f, 0, .50f, 250},    {K_IMP, "Impossible", 0, 0, 1, .52f, 250}};
struct Gap {
  const char *name;
  vec3 a0, a1, b0, b1;
  int pts;
};  // take off inside a, land inside b
static const Gap GAPS[] = {{"Seven-Stair Gap", {-41, 1, 30.4f}, {-31, 3, 36}, {-41, 0, 18}, {-31, .4f, 28.7f}, 500},
                           {"Kicker Gap", {-10.2f, .06f, -1}, {-7, 2, 1.7f}, {-3.6f, -.1f, -1.2f}, {4, 1, 1.9f}, 400},
                           {"Kicker Gap", {-3.5f, .06f, -1}, {-.3f, 2, 1.7f}, {-15, -.1f, -1.2f}, {-6.9f, 1, 1.9f}, 400},
                           {"Bank Drop", {-28, 1, 30.4f}, {-9, 3, 36}, {-28, 0, 16}, {-9, .4f, 27.5f}, 350},
                           {"Terrace to Park", {-9, 1, 31}, {-5.5f, 3, 38.5f}, {-5.9f, 0, 29}, {4, .4f, 39}, 300},
                           {"Funbox Transfer", {15.3f, .3f, 22}, {19, 2.5f, 28}, {24.7f, 0, 22}, {34, 1.2f, 28}, 350},
                           {"Funbox Transfer", {24.6f, .3f, 22}, {28.5f, 2.5f, 28}, {9, 0, 22}, {18.9f, 1.2f, 28}, 350},
                           {"Loading Dock Drop", {39.5f, .9f, -11.5f}, {54, 2.5f, -9.4f}, {38, -.1f, -9.7f}, {56, .3f, 5}, 200},
                           {"Library Steps Gap", {773.5f, 1.2f, 438}, {777, 3.4f, 477}, {778.7f, -.1f, 434}, {796, .5f, 481}, 600},
                           {"Library Double Set", {755, 2.4f, 438}, {771.8f, 5, 477}, {778.7f, -.1f, 434}, {796, .5f, 481}, 1500},
                           {"Post Office Gap", {242, 1.6f, 1002}, {246, 3.2f, 1053}, {248.6f, -.1f, 998}, {268, .5f, 1057}, 700},
                           {"Post Office Double Set", {220, 3.3f, 1002}, {240.6f, 6, 1053}, {248.6f, -.1f, 998}, {268, .5f, 1057}, 2000},
                           {"Twelve Stair Gap", {718, 2, -174}, {752, 4.5f, -166.6f}, {715, -.1f, -163.7f}, {755, .5f, -146}, 900},
                           {"Twelve Stair Gap", {718, 2, -214}, {752, 4.5f, -206}, {715, -.1f, -234}, {755, .5f, -216.3f}, 900},
                           {"Rink Side Gap", {745.2f, 2, -187}, {756, 4.5f, -175}, {726, -.1f, -190}, {742.6f, .5f, -172}, 900},
                           {"Church Steps Gap", {807.6f, 1.3f, -288}, {818, 3.5f, -244}, {788, -.1f, -292}, {805.2f, .5f, -240}, 600},
                           {"Zoo Gate Gap", {768, 1.3f, -1120}, {777.8f, 3.5f, -1110}, {780.2f, -.1f, -1124}, {796, .5f, -1106}, 600},
                           {"Marble Steps Gap", {1341, 1, -500}, {1351, 3, -489}, {1338, -.1f, -487.5f}, {1354, .5f, -472}, 500},
                           {"Marble Steps Gap", {1356.9f, 1, -486}, {1368, 3, -474}, {1338, -.1f, -489}, {1355.4f, .5f, -471}, 500},
                           {"Arena Steps Gap", {379, 1, 1015.6f}, {391, 3, 1026}, {376, -.1f, 1000}, {394, .5f, 1014.1f}, 500},
                           {"Arena Steps Gap", {379, 1, 1029}, {391, 3, 1039.4f}, {376, -.1f, 1040.9f}, {394, .5f, 1055}, 500},
                           {"Angel Steps Gap", {529, 4.5f, -1172.6f}, {559, 7, -1160}, {526, 2.3f, -1191}, {562, 2.8f, -1176.6f}, 1000},
                           {"Angel Steps Gap", {531, 2.3f, -1192.6f}, {557, 4.5f, -1180}, {526, 1.2f, -1212}, {562, 1.8f, -1194.3f}, 500}};

struct Combo {
  bool on = false;
  std::vector<std::string> names;
  float base = 0;
  int mult = 0;
  float timer = 0;
  int rail = -1;
};
struct TrickRec {
  bool valid = false, bail = false;
  long t0 = 0, t1 = 0;
  std::string title;
  long pts = 0;
  struct Ev {
    long t;
    int type;
  };
  std::vector<Ev> ev;
};  // ev: 0 pop 1 flip 2 grind 3 land 4 bail 5 grind end

enum SkState { SK_GROUND, SK_AIR, SK_GRIND, SK_BAIL };
struct Skater {
  vec3 pos{-33, 0, -1}, vel, up{0, 1, 0}, n{0, 1, 0};
  float yaw = 0;
  int stance = 1;
  SkState st = SK_GROUND;
  Rng r{99};
  float steer = 0, crouch = 0, pushT = -1, airT = 0, spin = 0, spinV = 0, visY = 0, landT = 9, landAmt = 0, tl = 1, bailT = 0, fade = 1, pitchV = 0, wet = 0,
        brakeT = 0, airTop = 0;
  bool charging = false, vert = false, boardRev = false, popped = false, align = false, stopped = false;
  vec3 takeoff;
  const FlipDef *flip = nullptr, *flipBuf = nullptr;
  float flipT = 0, flipDur = 0, flipBufT = 0, popBufT = 0;
  int flipN = 0, airTricks = 0, bare = 0;
  float grabT = 0;
  int grab = 0;
  bool grabScored = false;
  float grabW = 0;
  float catchT = 9;
  int rail = -1, lastRail = -1, gType = 0, wantMod = 0, vertQ = -1;
  float gs = 0, gv = 0, gdir = 1, bal = 0, balV = 0, gT = 0, gYaw = 0, noGrind = 0, vertU = 0, aimYaw = 0;
  vec3 snapO, press;
  bool manual = false, manDead = false, manNew = true, manW = false, manS = false;
  float mBal = 0, mBalV = 0, mT = 0, tired = 0;  // tired: balance seconds already spent in this combo
  int tow = -1, towCan = -1, towN = 0;
  uint32_t towGen = 0;
  float towT = 0, towU = 0, towV = 0, towA = 0, towD = 0, towYaw = 0, towBuf = 0, towOff = 9;
  vec3 towP;  // tow: the car held on to by its rear bumper, towCan: the one within reach. U, V: how far to the side and how fast, A: arm stretched out, D:
              // metres pulled, N: milestones passed, P: the hand
  int over = -1, hops = 0;  // the kind of vehicle this jump has passed above; how often it has bounced off bodywork
  struct Safe {
    vec3 p;
    float yaw;
  };
  std::vector<Safe> trail;
  float safeT = 0, resetT = 9;  // recent spots on open ground, newest last
  Combo cb;
  long score = 0, best = 0, shown = 0;
  std::vector<Popup> pops;
  std::string banner;
  float bannerT = 9;
  int bannerKind = 0;
  std::vector<std::string> recent, spots;
  TrickRec rec, last;
  long tick = 0;
  float lastBankT = 99, idle = 0;
  float shake = 0;
  Pose pose = restPose();
  quat qv, bq;
  vec3 bpos;
  Skel sk;
  vec3 body{0, 1, 0}, look{1, 0, 0};
  vec3 rp[J_N], rq[J_N];
  struct {
    vec3 p, v, w;
    quat q;
  } loose;

  // ---- scoring ----
  void popup(const std::string &s, vec4 c, float size = 26, float life = 1.5f) {
    pops.push_back({s, 0, life, c, size});
    if (pops.size() > 5) pops.erase(pops.begin());
  }
  void event(int type) {
    if (rec.valid) rec.ev.push_back({tick, type});
  }
  void beginRec();
  std::string comboTitle() const;
  void trick(const std::string &name, float pts, bool fresh = true);
  void bank();
  void saveRec(bool bail, const char *why = "Ollie");

  // ---- helpers ----
  float boardYaw() const { return yaw + (stance < 0 ? PI : 0); }
  vec3 fwd() const { return norm(projPlane(yawDir(yaw), n)); }
  static float yawOn(vec3 t, vec3 nn) {
    vec3 h = nn.y > .15f ? t - nn * (t.y / nn.y) : t;
    return atan2f(h.z, h.x);
  }  // the heading whose projection on the plane nn runs along t
  void fakie() {
    yaw = wrapPi(yaw + PI);
    stance = -stance;
  }
  void setY(float y) {
    visY += pos.y - y;
    pos.y = y;
  }  // move the physics point, let the picture catch up
  static int quarterAt(vec3 p);
  bool walls(vec3 &p, float rad, float step, float h, vec3 &wn, int ignore) const;
  static int deckOf(int q) {
    return q >= 0 && W.sol[q].t == SOL_QUARTER ? q + 1 : -1;
  }  // a quarter pipe's platform is the next solid; it must not act as a wall while riding up
  void toAir(bool pop);
  void pop(float c);
  bool launchVert(vec3 nn, int si);
  void vertPath(bool toDeck);
  void startFlip(const FlipDef &f);
  void flipKey(const FlipDef &f);
  void endFlip();

  void bail(const char *why);
  void bump(vec3 to);
  bool inWater(vec3 p) const { return (p.y < W.fountainY && len(flat(p - W.fountain)) < W.fountainR - .5f) || p.y < waterY(p); }
  void ragdoll();
  void tumbleBoard();
  void respawn(vec3 p, float y);
  static bool sidewalk(vec3 &p, float &y);
  void respawnNear();

  // ---- grinding ----
  // An edge can take the board from further away on the outside than from its own top surface.
  static float reach(const Rail &q, vec3 off, vec3 d, float out) { return q.side && dot(off, cross(d, vec3{0, 1, 0})) * q.side > 0 ? q.in : out; }
  bool edgeOk(int i, float y) const {
    return !(i == lastRail && noGrind > 0) && (popped || align || vert || y < takeoff.y - .12f);
  }  // rolling off a ledge must not catch that ledge
  float seekRail();
  bool tryGrind();
  void startGrind(int bi, float bs, float a);
  bool nextRail(vec3 end, vec3 d);
  void leaveRail(float hop, float side);
  static float seat(int type) {
    return type == 0 ? .045f : type <= 2 ? -.010f : .083f;
  }  // how far animate() sinks the board onto the edge; absorbed so entry and exit do not jump
  void popOut(float hop);
  int scoreSpin();
  void land(const Ground &g);

  int bumper() const;
  static const char *towName(int kind);
  void grabOn(int i);
  void hop(Vehicle &c, vec3 cv);
  void letGo(const char *why = nullptr);
  void towed(bool release);

  void ground_(const Input &in, bool active);
  float stale() const { return std::min(1.f, 5 / std::max(tired, 5.f)); }  // balancing on and on pays less and less
  // Balance drift: nearly calm for the first two seconds, a real fight after four.
  float wobble(float b, float t, float ph) const {
    float k = std::max(0.f, t - 1.2f);
    return b * (.45f + .34f * k) + (sinf(t * 2.7f + ph) * .55f + sinf(t * 5.9f + ph * 2) * .35f) * (.16f + .17f * k);
  }
  void air_(const Input &in);
  void grind_(const Input &in);
  void step(const Input &in, bool active = true);

  void animate();  // poses board and body, defined below
  void write(Snap &s) const;
};
SHARED Skater sk8;

