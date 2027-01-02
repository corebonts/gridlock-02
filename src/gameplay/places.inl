// ============================================================================
//  17. THINGS TO FIND, PLACES TO GO
//      Pick-ups, lost tapes, stunt jumps, the spray shops, the surplus stall
//      and the safehouse, and the light that marks a spot in the street.
// ============================================================================

struct Keys {
  bool act = false, retry = false, ok = false;
};  // E, T and Return, pressed since the last tick
SHARED Keys gKeys;
static float len2(vec3 a) { return dot(a, a); }
mat4 mScale(float k);
static bool near2(vec3 a, vec3 b, float r, float h = 3) { return len2(flat(a - b)) < r * r && fabsf(a.y - b.y) < h; }
static vec3 onLand(vec3 p) {
  p.y = W.ground(p.x, p.z, p.y + .02f).y;
  return p;
}  // p.y comes in as the highest ground to stand on

// ---- a column of light over a ring on the ground, and an arrow that can be seen from far away ----
struct Beacon {
  vec3 p;
  float r;
  vec3 col;
  bool arrow;
};
struct AerialRing {
  vec3 p, dir;
  float r;
  vec3 col;
  float glow = 1.f;
};
struct Beacons {
  static constexpr float TAG = 777;
  std::vector<Beacon> list;
  std::vector<AerialRing> rings;
  void add(vec3 p, float r, unsigned col, bool arrow = true) { list.push_back({p, r, rgb(col), arrow}); }  // emptied before every tick
  void addRing(vec3 p, float r, vec3 dir, unsigned col, float glow = 1.f) {
    vec3 d = len2(dir) > 1e-4f ? norm(dir) : vec3{0, 0, -1};
    rings.push_back({p, d, r, rgb(col), glow});
  }
  // The light itself is additive, so it goes through the particles: put in for one frame, taken out at the start of the next.
  void clear() const {
    auto &ps = fx.ps;
    ps.erase(std::remove_if(ps.begin(), ps.end(), [](const Particle &p) { return p.rot == TAG; }), ps.end());
  }
  void draw(MB &b, const View &v, float t) const;
};
SHARED Beacons beacons;

// ---- painted signs of our own ----
static void syncOwnedTune(const Vehicle &c, unsigned hexCol, bool updateCol);
SHARED vec4 tSpraySign, tSurplus, tTapeLabel, tWanted, tLottSign, tMotors, tHospSign, tApothSign, tCopSign, tRedCross, tGreenCross;
void paintPlaces();

// ---- what lies about ----
enum PickKind { PU_TAPE, PU_FOOD, PU_ARMOR, PU_BAT, PU_PISTOL, PU_SMG, PU_LAUNCHER, PU_BRIBE, PU_CASH, PU_MEDKIT, PU_CHARGE, PU_RIFLE, PU_N };
// The Weapon that is picked up, or 0.
static int gunOf(int kind) {
  return kind >= PU_BAT && kind <= PU_LAUNCHER ? kind - PU_BAT + WP_BAT : kind == PU_CHARGE ? WP_CHARGE : kind == PU_RIFLE ? WP_RIFLE : 0;
}
static const unsigned PICK_COL[PU_N] = {0xff5fa2, 0x5fe07a, 0x4aa8ff, 0xffa24a, 0xffa24a, 0xff6a3a, 0xeb8130, 0xffd84a, 0x7af08a, 0xf45a5a, 0xc86428, 0xff6a3a};
struct Pick {
  int kind;
  vec3 p;
  long price;
};  // price 0: free, comes back after a while. p.y: highest ground
// ---- where everything is ----
// y is always the highest ground a thing may stand on: it is put down on whatever lies below that. `placescheck` walks to every one of these.
static const Pick PICKS[] = {
    {PU_FOOD, {30, 1, 40}, 0},
    {PU_ARMOR, {-291, 1, -62}, 0},
    {PU_BRIBE, {-43.4f, 1, 272.4f}, 0},
    {PU_BAT, {-62, 1, 7.6f}, 0},
    {PU_BRIBE, {-172, 1, 126}, 0},
    {PU_PISTOL, {-600, 10, -262}, 0},
    {PU_BRIBE, {-650, 10, -284}, 0},
    {PU_ARMOR, {-1212, 3, 580}, 0},
    {PU_SMG, {-1262, 3, 690}, 0},
    {PU_FOOD, {-1392, 41, -556}, 0},
    {PU_BRIBE, {-1700, 41, -800}, 0},
    {PU_BRIBE, {-1690, 41, 82}, 0},
    {PU_BAT, {-1588, 41, -330}, 0},
    {PU_ARMOR, {-1222, 3, -878}, 0},
    {PU_BRIBE, {-1293, 3, -1006}, 0},
    {PU_FOOD, {532, 1, -1040}, 0},
    {PU_PISTOL, {500, 2, -985}, 0},
    {PU_BRIBE, {556, 3, -1180}, 0},
    {PU_ARMOR, {319, 1, 655}, 0},
    {PU_BRIBE, {6, 1, 116}, 0},
    {PU_BRIBE, {-20, 1, -178}, 0},
    {PU_BRIBE, {978, 1, 392}, 0},
    {PU_BRIBE, {1861, 1, 30}, 0},
    {PU_FOOD, {1868, 1, 380}, 0},
    {PU_SMG, {1900, 1, -1000}, 0},
    {PU_BRIBE, {-870, 43, -748.6f}, 0},
    {PU_BRIBE, {440, 1, 200}, 0},
    // on the tables of the surplus stalls
    {PU_CHARGE, {-78.6f, 1, 39.8f}, 800},
    {PU_SMG, {-78.6f, 1, 40.3f}, 1500},
    {PU_BAT, {-78.6f, 1, 40.8f}, 40},
    {PU_LAUNCHER, {-78.6f, 1, 41.3f}, 3000},
    {PU_RIFLE, {-78.6f, 1, 41.8f}, 5000},
    {PU_PISTOL, {-78.6f, 1, 42.3f}, 220},
    {PU_ARMOR, {-78.6f, 1, 42.8f}, 250},
    // free demolition satchels in Hell's Kitchen & Midtown
    {PU_CHARGE, {-62, 1, 10.5f}, 0},
    {PU_CHARGE, {30, 1, 44}, 0},
    // full-heal medkits at the 4 hospitals
    {PU_MEDKIT, {-76.6f, 1, -888}, 0},
    {PU_MEDKIT, {1836.6f, 1, 961}, 0},
    {PU_MEDKIT, {979.4f, 1, 345}, 0},
    {PU_MEDKIT, {-1545.2f, 41, -180}, 0},
    // full-heal medkits at the 3 neighborhood apothecaries
    {PU_MEDKIT, {76.6f, 1, 114}, 0},
    {PU_MEDKIT, {275.4f, 1, 722}, 0},
    {PU_MEDKIT, {1331.4f, 1, -570}, 0},
    // body armor vests beside the 4 police stations
    {PU_ARMOR, {172.0f, 1, -542.2f}, 0},
    {PU_ARMOR, {172.0f, 1, 901.8f}, 0},
    {PU_ARMOR, {1404.0f, 1, -314.2f}, 0},
    {PU_ARMOR, {-1725.2f, 41, -185.0f}, 0},
};
static const int PICK_N = sizeof PICKS / sizeof *PICKS;

struct Booth {
  const char *name;
  vec3 p;
  float yaw;
};  // yaw: the way its front looks
static const Booth SPRAY[] = {{"NO QUESTIONS AUTO PAINT", {-298.6f, CURB, -52}, 0},
                              {"NO QUESTIONS, SOUTH", {312, CURB, 649.5f}, PI / 2},
                              {"NO QUESTIONS, NEW JERSEY", {-1724.4f, NJ_Y, 177}, 0}};
static const int SPRAY_N = 3;
static const Booth APOTH[] = {{"HELL'S KITCHEN APOTHECARY", {75.0f, CURB, 114}, 0},
                              {"GARMENT DISTRICT PHARMACY", {277.0f, CURB, 722}, PI},
                              {"BEEKMAN APOTHECARY", {1333.0f, CURB, -570}, PI}};
static const int APOTH_N = 3;
static const Booth STALL[] = {{"SAL'S SURPLUS", {-78.6f, CURB, 41.6f}, 0}};
static const Booth WANTED{"ADOPTION LIST", {-1221, NJ_LOW, 604}, 0}, MOTORS{"MURRAY'S MOTORS", {-77, 1, 31.5f}, PI};

// Plywood ramps somebody left where the ground ends, all of one size: p on the ground under the middle, yaw the way up.
static const vec3 RAMP_SIZE{5.5f, 2.3f, 3};  // half length, height at the lip, half width
static const struct Plywood {
  vec3 p;
  float yaw;
} RAMPS[] = {{{-1277, 2, -984}, 0},      {{-1384, 40, -548}, 0}, {{1908, CURB, 380}, 0},  {{-694, CURB, 8}, PI},
             {{-1738, 40, 441}, PI / 2}, {{606, .9f, -1020}, 0}, {{-1263.6f, 2, 590}, 0}, {{-1182, 2, 694.4f}, PI / 2},
             {{-1156, NJ_LOW, 900}, 0},  {{-2076, NJ_Y + CURB, 300}, 0}};

// Unique jumps: take-off within r of p while heading along yaw; d: metres to fly. wet: coming down in the river counts.
struct Jump {
  const char *name;
  vec3 p;
  float r, yaw, d;
  bool wet;
  bool barge = false;
  float required() const { return d * .9f - .5f; }
};
static const Jump JUMPS[] = {
    {"34TH ST GAP", {-352, 9, 961}, 14, PI, 40, false},
    {"ROOF TO ROOF", {184, 14, 466}, 12, -PI / 2, 20, false},
    {"THE MAIL RUN", {241, 5, 1027.5f}, 14, 0, 14, false},
    {"UNFINISHED BUSINESS", {1153.4f, 10, 369}, 10, 1.905f, 14, false},
    {"TERRACE LEAP", {546, 6, -1174}, 13, -PI / 2, 15, false},
    {"WHALE ROCK", {513, 4, -958}, 9, 0, 12, false},
    {"CATAPULT", {-698, 20, 45}, 16, PI, 40, true},
    {"TERMINAL SPEED", {-690, 13, -273}, 10, PI, 22, true},
    {"DEAD END FLYOVER", {-1806, 54, -622}, 10, -PI / 2, 30, false},
    {"DUER DILIGENCE", {brink(-440) + .6f, NJ_Y + 3.4f, -440}, 10, 0, 45, true},
    {"EXPORT QUALITY", {-1182, 5, 700}, 8, PI / 2, 14, true},
    {"END OF THE ROAD", {-1271, 5, -984}, 8, 0, 14, true},
    {"LOOKOUT BELOW", {-1378, 43, -548}, 8, 0, 40, true},
    {"FORTY-SECOND AND OUT", {1913, 3, 380}, 9, 0, 14, true},
    {"SHORT PIER, LONG DRIVE", {-700, 3, 8}, 8, PI, 14, true},
    {"QUARRY LEAP", {-1738, 43, 447}, 8, PI / 2, 40, false},
    {"DUCK, DUCK, DEX", {612, 4, -1020}, 8, 0, 14, true},
    {"PICNIC TABLE", {-47, 1, .8f}, 3, 0, 4.5f, false},
    {"HEIGHTS FUNBOX", {-1510.5f, 42, 170.5f}, 3, 0, 5, false},
    {"EIGHT CARS, ONE DEX", {-1242, NJ_LOW + 3.2f, 628}, 6, 0, 19, false},
    // Appended indices 20..21 (preserves existing save.txt bit indices 0..19!)
    {"TANKER LAUNCH", {-1150, NJ_LOW + 3, 900}, 9, 0, 14, true},
    {"AIRPARK OVERPASS", {-2070, NJ_Y + 3, 300}, 9, 0, 16, false},
    // Save bits 22..24. Anchors are the high edges of the plywood ramps.
    {"HEAVY LIFT", {528, CURB + 3.15f, -1786}, 6, 0, 18, false},
    {"SPECIAL DELIVERY", {704, CURB + 2.5f, 1634}, 6, PI, 16, false},
    {"DRIVING RANGE", {-690, CURB + 2.6f, 781}, 6, PI, 14, false, true},
};
static const int JUMP_N = sizeof JUMPS / sizeof *JUMPS;

struct Places {
  GpuMesh mesh[PU_N], booth, door, stall, board, easel, ramp, hospPortal, apothPortal, copPortal;
  struct CopSlot {
    int i = -1;
    uint32_t gen = 0;
  };
  CopSlot copCar[Player::REFUGE_N];
  float back[PICK_N] = {};
  bool jump[JUMP_N] = {};
  int jumps = 0;
  float clock = 0;
  struct Coin {
    vec3 p, v;
    long amt;
    float t;
  };
  std::vector<Coin> coins;
  Rng r{1977};
  // the spray shop / street tuning bay at work, and the dip to black that hides what must not be seen
  int spray = -1;
  float sprayT = 0;
  uint32_t sprayed = 0;
  bool freebie = false;
  bool tuneOpen = false;
  int tuneBooth = -1, tuneSel = 0;
  std::string tuneMsg;
  float tuneMsgT = 0;
  float dipT = -1;
  std::function<void()> dipDo;
  long spent = 0, earned = 0;
  int hues = 0;
  // the jump he is in the middle of
  int fly = -1;
  float airT = 0, landT = -1;
  vec3 from, camAt;
  bool camOn = false;
  float flyD = 0;
  long fly0 = 0;
  bool wasUp = false;
  int flyVeh = -2, approach = -1, armed = -1;
  uint32_t flyGen = 0;
  float armT = 0, settleT = 0, bounceT = 0;
  vec3 previous, touchdown, rolled;
  long touchTick = 0;
  // breaking things for money
  float rageT = 0;
  int rage = 0;
  long rageSum = 0;

  static void solid(vec3 c, vec3 h, float yaw, bool ramp = false);

  void init();
  void makePicks();
  void makePortals();
  void makeRamp();
  void makeBooth();
  void makeStall();

  void pay(long d, const char *why = nullptr);
  bool spend(long d);
  void dip(std::function<void()> f);
  float dark() const { return dipT < 0 ? 0 : dipT < .5f ? smooth(0, .4f, dipT) : 1 - smooth(.55f, 1.05f, dipT); }
  bool busy() const { return spray >= 0 || tuneOpen || featuresBusy() || (dipT >= 0 && dipT < .6f); }  // nobody drives just now

  void closeTune();

  static constexpr int TUNE_ITEM_N = 6;
  static const int *customRimCycle(int &count);
  bool tuneBuy(int idx);

  static void mend(Vehicle &c);
  void sprayStep(float dt);
  float shutter() const { return spray < 0 ? 0 : smooth(0, .7f, sprayT) - smooth(2.6f, 3.1f, sprayT); }

  void take(int kind);
  static const char *label(int kind) {
    static const char *n[] = {"Tape", "Hot dog", "Vest", "Bat", "Pistol", "Submachine gun", "Rocket launcher", "Bribe", "Cash", "Medkit", "Satchel charge", ".50 rifle"};
    return n[kind];
  }
  bool full(int kind) const {
    return kind == PU_FOOD || kind == PU_MEDKIT ? hero.hp > .99f : kind == PU_ARMOR ? hero.armor > .99f : kind == PU_BRIBE ? hero.heat <= 0 : false;
  }
  void step(float dt);
  void breakage(float dt);
  static bool airborne();
  void resetJump();
  void finishJump(const char *failure = nullptr);
  std::string jumpHint() const;
  void trackRamp(vec3 p, vec3 v, float dt);
  void flying(float dt);
  void land();

  void item(MB &b, const View &v, int kind, vec3 p, float t, bool lying) const;
  void draw(MB &b, const Snap &s, const View &v);
  void film(View &v) const;
  static vec3 game_at() { return hero.p + vec3{0, .8f, 0}; }
};
SHARED Places places;
