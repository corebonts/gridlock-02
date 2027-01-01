// ============================================================================
//  18. MISSIONS
//      The story jobs, and the machinery they share:
//      the cast, talking scenes, mission cars, computer rivals and races.
// ============================================================================

enum CastId { C_DEX, C_MINA, C_MURRAY, C_LORRAINE, C_MO, C_VIC, C_CHIP, C_LOTT, C_BEA, C_DOT, C_FAY, C_FARE, C_RUTH, C_GUS, C_ROLES };
static const char *CAST_NAME[C_ROLES] = {"DEX", "MINA", "MURRAY", "LORRAINE", "MO", "VIC LAZLO", "CHIP", "PRESTON LOTT", "BEA", "DOT", "FAY", "FARE", "RUTH VEGA", "GUS MARINO"};
static Look castLook(int who, uint32_t seed = 0) {
  Rng r(100 + who);
  if (who == C_FARE) {
    Rng q(seed);
    return randomLook(q);
  }
  Look l = citizenLook(r);
  l.bag = l.hold = l.hatT = l.beard = l.wear = 0;
  l.phones = l.open = l.stripes = l.skirt = l.capBack = l.glasses = l.fem = false;
  l.longS = true;
  l.belly = 0;
  l.scale = 1;
  l.shoeT = 1;
  l.sole = rgb(0x1c1a18);
  switch (who) {
    case C_RUTH:
      l.fem = l.glasses = l.open = true;
      l.skin = rgb(0xb77b5c);
      l.topT = 3;
      l.top = rgb(0x254469);
      l.top2 = rgb(0xe4ddca);
      l.hairT = 5;
      l.hair = rgb(0x271815);
      l.pants = rgb(0x342f32);
      l.wear = WR_CAMERA | WR_POUCH;
      l.bagC = l.trim = rgb(0x433830);
      break;
    case C_GUS:
      l.skin = rgb(0xcf9472);
      l.topT = 2;
      l.top = rgb(0x87392e);
      l.hatT = 1;
      l.hat = l.trim = rgb(0x275838);
      l.hairT = 8;
      l.hair = rgb(0xa19788);
      l.beard = 3;
      l.belly = .9f;
      l.pants = rgb(0x403831);
      l.wear = WR_APRON;
      break;
    case C_MINA:
      l.fem = true;
      l.skin = rgb(0xb07a54);
      l.topT = 1;
      l.top = rgb(0xe8467c);
      l.pants = rgb(0x2a2c38);
      l.baggy = 1.3f;
      l.hatT = 1;
      l.hat = rgb(0xf5b52a);
      l.hairT = 1;
      l.hair = rgb(0x1a1210);
      l.shoeT = 0;
      l.shoe = rgb(0xf0ece0);
      l.sole = rgb(0xe8e0d0);
      l.scale = .95f;
      l.phones = true;
      break;
    case C_MURRAY:
      l.skin = rgb(0xd8a888);
      l.topT = 2;
      l.top = rgb(0x7a5a34);
      l.top2 = rgb(0xd8d0b8);
      l.open = true;
      l.pants = rgb(0x4a4238);
      l.hatT = 2;
      l.hat = rgb(0xf2b21a);
      l.hairT = 8;
      l.hair = rgb(0xb8b4ac);
      l.beard = 3;
      l.belly = .85f;
      l.shoe = rgb(0x2a1c14);
      l.glasses = true;
      break;
    case C_LORRAINE:
      l.fem = true;
      l.skin = rgb(0xe0b494);
      l.topT = 3;
      l.top = rgb(0x8a2a5a);
      l.pants = rgb(0x1c1a20);
      l.hairT = 5;
      l.hair = rgb(0xc8482a);
      l.shoe = rgb(0x18141a);
      l.wear = WR_SCARF;
      l.trim = rgb(0xe8c84a);
      l.glasses = true;
      l.scale = 1.02f;
      break;
    case C_MO:
      l.skin = rgb(0x6a4430);
      l.topT = 6;
      l.top = rgb(0x1a9a8a);
      l.trim = rgb(0xf0f0e8);
      l.pants = rgb(0x2a3a4a);
      l.hairT = 7;
      l.hair = rgb(0x120e0c);
      l.shoeT = 0;
      l.shoe = rgb(0xd8d8d0);
      l.bag = 4;
      l.bagC = rgb(0xe86a1a);
      l.wear = WR_SHORTS | WR_POUCH;
      break;
    case C_VIC:
      l.skin = rgb(0xdcb090);
      l.topT = 3;
      l.top = rgb(0xc8b080);
      l.pants = rgb(0x2c2826);
      l.hatT = 4;
      l.hat = rgb(0x3a2c24);
      l.hairT = 4;
      l.hair = rgb(0xd0ccc4);
      l.beard = 2;
      l.wear = WR_SCARF | WR_CAMERA;
      l.trim = rgb(0xa82a2a);
      l.shoe = rgb(0x3a2418);
      l.glasses = true;
      break;
    case C_CHIP:
      l.skin = rgb(0xe8bc9c);
      l.topT = 2;
      l.top = rgb(0xf5c518);
      l.pants = rgb(0x26282c);
      l.hatT = 7;
      l.hat = rgb(0xf5c518);
      l.wear = WR_VEST | WR_BELT;
      l.shoeT = 2;
      l.shoe = rgb(0xe8b81a);
      l.beard = 1;
      l.bulk = 1.15f;
      break;
    case C_LOTT:
      l.skin = rgb(0xecc4a8);
      l.topT = 4;
      l.top = rgb(0xe8e2d0);
      l.pants = rgb(0xe8e2d0);
      l.hairT = 8;
      l.hair = rgb(0xe8dcc0);
      l.wear = WR_TIE;
      l.trim = rgb(0xf5c518);
      l.shoe = rgb(0xf4f0e4);
      l.belly = .5f;
      break;
    case C_BEA:
    case C_DOT:
    case C_FAY:
      l.fem = true;
      l.skin = rgb(who == C_DOT ? 0x8a5a3c : 0xe8c4a8);
      l.topT = who == C_FAY ? 2 : 3;
      l.top = rgb(who == C_BEA ? 0x5a7ab8 : who == C_DOT ? 0xb84a6a : 0x6a9a5a);
      l.pants = rgb(0x54504a);
      l.hairT = who == C_DOT ? 9 : 5;
      l.hair = rgb(who == C_FAY ? 0xc8b8e0 : 0xe4e0dc);
      l.glasses = true;
      l.scale = .92f;
      l.wear = WR_SCARF;
      l.trim = rgb(0xf0e0c0);
      l.bag = 2;
      l.bagC = rgb(0xd8b0c0);
      l.shoe = rgb(0x6a4a3a);
      break;
    default:
      break;
  }
  static const struct {
    int face, cut, specs;
    float age;
    unsigned eye;
  } WHO[C_ROLES] = {{FC_DEX, 3, 0, .1f, 0x5a4526},          {FC_MINA, 1, 0, .05f, 0x3e2716},       {FC_MURRAY, 1, SP_WIRE, .9f, 0x6e7a7c},
                    {FC_LORRAINE, 2, SP_LARGE, .55f, 0x5d6a4a}, {FC_MO, 0, 0, .12f, 0x33200f},    {FC_VIC, 0, SP_PLASTIC, .85f, 0x4a2f1a},
                    {FC_CHIP, 1, 0, .25f, 0x5f7686},        {FC_LOTT, 0, 0, .65f, 0x73868e},       {FC_BEA, 3, SP_ROUND, .95f, 0x5f7686},
                    {FC_DOT, 0, SP_LARGE, .9f, 0x3e2716},   {FC_FAY, 3, SP_WIRE, .95f, 0x6e7a7c},  {},
                    {FC_RUTH, 1, SP_WIRE, .45f, 0x4a2f1a},  {FC_GUS, 1, 0, .8f, 0x57381d}};
  const auto &w = WHO[who];
  l.face = w.face;
  l.cut = w.cut;
  l.specs = w.specs;
  l.age = w.age;
  l.eye = rgb(w.eye);
  l.broad = l.seat = l.paunch = l.grey = 0;
  l.tone = {1, 1, 1};
  l.calm = who == C_MINA || who == C_MO ? .36f : who == C_CHIP || who == C_LORRAINE ? .58f : .78f;  // nobody is more colourful than Dex
  return l;
}

// Somebody with a part to play. He keeps a short diary of where he was, so that replays show him there.
struct CastMember {
  struct Past {
    float t;
    vec3 p;
    float yaw, sp, ph;
  };
  bool on = false, vanish = false;
  int who = 0;
  Look look;
  vec3 p, to, home;
  float yaw = 0, face = 0, sp = 0, ph = 0, pace = 1.7f, stuck = 0;
  std::vector<Past> past;
  int tick = 0;
  void put(int w, vec3 at, float y, uint32_t seed = 0);
  void walk(vec3 q, float v = 1.7f, bool gone = false);
  bool there() const { return len(flat(to - p)) < .5f; }
  void step(float dt);
  void draw(MB &b, const Snap &s, const View &v, bool talking, bool near_) const;
};

// Somebody at the wheel of a mission car. Far from the player, where the streets are not loaded, the car glides along its route instead of being simulated, and
// one that is stuck out of sight gets free the same way.
struct Driver {
  Pilot ai;
  std::vector<vec3> way;
  size_t k = 0;
  bool ghost = false;
  float v = 0, ghostT = 0, still = 0;
  int tick = 0;
  bool land = true;
  static bool loaded(vec3 p);
  void drive(Vehicle &c, vec3 goal, vec3 goalV, float top, bool rude, float dt);
};

struct Race {
  struct Foe {
    int slot, at = 1, place = 0;
    float top;
    Driver d;
    bool in = false;
  };
  std::vector<vec3> gate;
  std::vector<Foe> foe;
  int at = 1, laps = 1, home = 0, place = 1;
  float t = 0, count = 3.6f, R = 10, liftT = 8;
  bool over = false;
  struct Mark {
    vec3 p, d;
    int at;
  };
  std::vector<Mark> trail;  // where the player drove, every eight meters, and the gate he was heading for
  vec3 g(int i) const { return gate[i % gate.size()]; }
  int last() const { return laps > 1 ? (int)gate.size() * laps : (int)gate.size() - 1; }
  float along(int i, vec3 p) const { return i * 1000.f - std::min(999.f, len(flat(g(i) - p))); }  // how far somebody is who makes for gate i
};

struct Def {
  const char *name;
  int who;
  vec3 at;
  float yaw;
  int need[3];
  long pay;
  bool phone;
  const char *call;
  // How many stars it may cost, how firmly they hold on to him, and how much of the traffic stays: races, films and errands
  // are left alone, and a chase needs some road.
  struct {
    float cap, grip, ease;
  } law;
  enum Script { BLOCK, COLD_FRONT } script = BLOCK;  // who runs the stages: Missions::script or coldFront
};
// ---- the jobs: who gives them, where he stands, what must be done before. Add at the end only: saves keep the place in the list ----
static const vec3 GLOBE{1584, 1, 368}, DINER{118, 1, -86}, CHANNEL9{-176, 1, 67};
static const Def DEF[] = {
    {"BLOCK PARTY", C_MINA, {-38, 1, 8.4f}, -PI / 2, {-1, -1, -1}, 100, true, nullptr, {0, 1, 1}},
    {"MURRAY'S BIG YELLOW HEART",
     C_MURRAY,
     {-77.2f, 1, 20},
     PI,
     {0, -1, -1},
     400,
     false,
     "Dex, a cabbie named Murray is crying on Tenth Avenue. It is scaring the pigeons. Go see what he wants.", {1, 6, .45f}},
    {"TENDER LOVING CHROME",
     C_LORRAINE,
     {-78.1f, 1, -27.7f},
     0,
     {1, -1, -1},
     2500,
     true,
     "This is a friend of Murray's. Do not talk. There is a pay phone on Tenth by 48th Street. Be next to it, hon.", {1, 5, .5f}},
    {"ZIP ZIP",
     C_MO,
     {253.5f, 1, 200},
     0,
     {1, -1, -1},
     700,
     false,
     "Yo, Dex? Mo, Zip Zip Couriers. Six guys called in sick, and I have four guys. Eighth Avenue and 44th. Bring legs.", {0, 1, .45f}},
    {"NO PARKING ANY TIME",
     C_MO,
     {429.5f, 1, 126},
     0,
     {3, -1, -1},
     2000,
     false,
     "It's Mo. The Boot Boys clamped my bikes. My BICYCLES, Dex. Meet me in Times Square. We settle this on the road.", {0, 1, .4f}},
    {"THUNDER AVENUE 3",
     C_VIC,
     {-280.5f, 1, 953.4f},
     0,
     {2, -1, -1},
     3000,
     false,
     "Dex? Vic Lazlo. Director. I saw you drive and I wept. 34th and Eleventh. Bring insurance, or do not mention insurance.", {0, 1, 1}},
    {"BUMPER CROP",
     C_LORRAINE,
     {-1646, 41, 161},
     PI,
     {2, -1, -1},
     4000,
     false,
     "Lorraine again, hon. That parking man, Lott, moved in next to my mother in Palisade Heights. Come see. I borrowed a bus.", {1, 3, 1}},
    {"THE WEDNESDAY BRIDGE CLUB",
     C_BEA,
     {98.6f, 1, -560},
     PI,
     {6, -1, -1},
     5000,
     false,
     "Hello dear, is this the driver? Three ladies need a lift to the bank and, a little later, very quickly, from it. Ninth and 54th.", {2, 6, .45f}},
    {"NINE TONS OF QUARTERS",
     C_MURRAY,
     {-77.2f, 1, 20},
     PI,
     {4, 7, -1},
     8000,
     false,
     "Kid, it's Murray. Every quarter from every meter in Manhattan is driving around in ONE van. I need you to sit down before I say the rest.", {2, 6, .4f}},
    {"CROSSTOWN",
     C_CHIP,
     {1800, 1, -771.6f},
     PI / 2,
     {4, -1, -1},
     5000,
     false,
     "This is Chip. Of the Boot Boys. Rematch. Real cars, First Avenue to the river. Loser writes the other guy's tickets.", {0, 1, .35f}},
    {"WATER LANDING",
     C_VIC,
     {-480, 1, 21.6f},
     -PI / 2,
     {5, -1, -1},
     6000,
     false,
     "Vic here. The studio wants a bigger ending. I have a sports car, an aircraft carrier, and a permit for a picnic. Pier 86.", {0, 1, 1}},
    {"THE LOT",
     C_MINA,
     {-38, 1, 8.4f},
     -PI / 2,
     {8, 9, 10},
     25000,
     false,
     "Dex, it's Mina. Lott has papers. Bulldozers on Monday: our block is a nine-floor garage. Everyone is here. Come home.", {4, 5, .45f}},
    {"PAPER TRAIL", C_RUTH, GLOBE, PI/2, {0,-1,-1}, 600, false,
     "Ruth Vega, Daily Globe. Bring your board to 42nd. I've got three envelopes and one deadline.", {0, 1, .65f}, Def::COLD_FRONT},
    {"COMPANY CAR", C_RUTH, GLOBE, PI/2, {12,-1,-1}, 1800, false,
     "Our inspector just expensed two lunches at opposite ends of town. Let's see where he has dinner.", {0, 1, .55f}, Def::COLD_FRONT},
    {"NO COMMENT", C_RUTH, GLOBE, PI/2, {13,-1,-1}, 3500, false,
     "Bring a steady hand to the Globe. My editor wants pictures. I want his job.", {1, 3, .45f}, Def::COLD_FRONT},
    {"HANDLE WITH CARE", C_GUS, DINER, PI/2, {0,-1,-1}, 800, false,
     "Gus at Ninth Market. You drive stick? Never mind. Coffee's on me at the Moonlight.", {0, 1, .4f}, Def::COLD_FRONT},
    {"COLD STORAGE", C_GUS, DINER, PI/2, {15,-1,-1}, 2400, false,
     "Found my shipping records. Somebody's keeping my missing load on ice in Jersey.", {1, 2, .5f}, Def::COLD_FRONT},
    {"MARKET PRICE", C_GUS, DINER, PI/2, {16,-1,-1}, 4500, false,
     "The contractor's moving the books. Get to the diner before those papers go in the river.", {2, 4, .3f}, Def::COLD_FRONT},
    {"BREAKING NEWS", C_RUTH, CHANNEL9, PI/2, {14,17,-1}, 10000, false,
     "Gus has the bills. I have the negatives. Channel 9 has five minutes before the weather. Meet us at the tower.", {2, 4, .3f}, Def::COLD_FRONT},
};
static const int DEF_N = sizeof DEF / sizeof *DEF;
struct Contact {
  const char *initials;
  unsigned color;
};
static Contact contact(int m) {
  if (m == 18) return {"9", 0xce302e};
  switch (DEF[m].who) {
    case C_MINA: return {"MI", 0xf3b22b};
    case C_MURRAY: return {"MU", 0xffe536};
    case C_LORRAINE: return {"L", 0x873cc2};
    case C_MO: return {"MO", 0xff842a};
    case C_VIC: return {"V", 0xff80b5};
    case C_BEA: return {"B", 0xcfadff};
    case C_CHIP: return {"C", 0xffad12};
    case C_RUTH: return {"R", 0x2266cf};
    case C_GUS: return {"G", 0x147044};
    default: return {"?", 0xffffff};
  }
}
static const char *contactName(int m) { return m == 18 ? "CHANNEL 9" : CAST_NAME[DEF[m].who]; }
// Places the jobs use.
static const vec3 AT_POUND{-184, 1, 121}, AT_MURRAY{-82.6f, 1, 26}, AT_GT{301, 1, -299.3f}, AT_COINS{-174.5f, 1, 124}, AT_OFFICE{1131, 1, -90},
    AT_BINGO{-101.5f, 1, -300}, AT_LIMO{136, 1, 117}, AT_BUS{-1651, 41, 172}, DECK_END{-698, 19, 46}, AT_TURN{-1560, 41, -440}, AT_CLIFF{-1384, 44, -440},
    AT_RIVER{-1250, 3, -440};
static const vec3 DROPS[] = {{626.5f, 1, 40}, {781.5f, 1, -114}, {978.4f, 1, -118}, {1157, 1, -566}, {870, 1, -771}};
static const float DROP_T[] = {145, 110, 85, 150, 135};
// What Murray sells, one thing at a time. It waits at the barricade outside home, and there is another one whenever he comes back without it.
static const struct {
  int kind;
  long price;
  unsigned col;
  const char *line;
} STOCK[] = {
    {VK_SPORTBIKE, 3000, 0x1c5ad8, "Never raced. It says so on the trophy. It's outside your place."},
    {VK_MUSCLE, 7000, 0xe8641a, "It gets nine miles to the gallon. Downhill. It's outside your place."},
    {VK_SPORT, 14000, 0x17181c, "Black, quiet, and the radio only plays the police. It's outside your place."},
    {VK_BUS, 40000, 0xf5b52a, "A bus. You bought a BUS. Kid, I have never been so proud. It's outside your place."},
};
static const int STOCK_N = sizeof STOCK / sizeof *STOCK;
static const vec3 FLEET[] = {{-1676, 41, 128}, {-1692, 41, 128}, {-1708, 41, 128}, {-1676, 41, 157}, {-1692, 41, 157}, {-1716, 41, 143}};
static const std::vector<vec3> RUN_BIKES = {{440, 1, 166},    {440, 1, 330},     {352, 1, 375},     {0, 1, 375},       {-350, 1, 375},
                                            {-434, 1, 260},   {-434, 1, -38},    {-434, 1, -330},   {-499, 22, -600},  {-640, 36, -766},
                                            {-960, 44, -766}, {-1290, 43, -766}, {-1385, 41, -766}, {-1425, 41, -690}, {-1425, 41, -590}};
static const std::vector<vec3> RUN_CARS = {{1804, 1, -763}, {1584, 1, -765}, {1232, 1, -765}, {880, 1, -765}, {792, 1, -646}, {792, 1, -266}, {792, 1, 38},
                                           {792, 1, 330},   {704, 1, 375},   {352, 1, 375},   {0, 1, 375},    {-350, 1, 375}, {-434, 1, 260}, {-434, 1, 86}};

struct Missions {
  enum { TAXI = 100,  // well after the story jobs; never saved
         VIGIL, STREET, CROSS, TRICKS, AIR_COURIER, FLIGHT_SCHOOL, DELIVERY, FIREFIGHTER };
  static_assert(DEF_N <= 32, "done and told keep a bit for each story job");
  static int vehicleJob(const Vehicle &c);
  bool roadShift() const { return cur == TAXI || cur == VIGIL || cur == DELIVERY || cur == FIREFIGHTER; }
  float deadline = 0, progress = 0;
  bool dispatchStop(const Vehicle &c, float minDist, float maxDist);
  void dispatch(float dt);
  int cur = -1, st = 0;
  float t = 0, total = 0;
  bool fresh = false, enter = false;
  uint32_t done = 0;
  int failed = -1;
  float failT = 0, restT = 0;
  bool story = false;
  int calls = 0;
  struct Slot {
    int i = -1;
    uint32_t gen = 0;
  };
  Slot car[12];
  CastMember act[8];
  Race race;
  Driver drv[8];
  float num[8] = {}, nurseHp = 0, tipT = 0, stuckT = 0;
  int nurseV = -1, pull = -1;
  std::vector<int> goons;
  vec3 mark[4];
  int cnt = 0;
  Rng r{2002};
  // a talking scene: the player stands still, the camera cuts between the speakers
  struct Beat {
    int who;
    const char *text;
  };
  std::vector<Beat> scene;
  size_t beat = 0;
  float beatT = 0, beatD = 0;
  int with = 0;
  std::function<void()> after;
  bool own = false, rerun = false, face = false;  // rerun: a second try, which skips the opening scene. face: the camera is about to turn to the next goal
  struct Call {
    float t;
    int who;
    const char *text;
  };
  std::vector<Call> call;
  float ring = 0;
  Look dex;

  void init() {
    places.init();
    Features::init();
  }
  void next(int s = -1);
  void say(int who, const char *s) { gDash.talk(CAST_NAME[who], s); }
  void phone(int who, const char *s, float in = 0) { call.push_back({in, who, s}); }
  void task(const std::string &s) { gDash.task = s; }
  void goal(vec3 p, const std::string &s, float R = 3, bool light = true, unsigned col = 0xffc531);
  static void hint_(const std::string &s, float d = 5) { gDash.hint(s, d); }
  vec3 mine_right() const { return hero.riding() && hero.veh >= 0 ? cars.v[hero.veh].right() : vec3{0, 0, 1}; }
  void noGoal(const std::string &s);
  bool at(vec3 p, float R) const { return near2(p, hero.p, R, 5); }
  bool driving(int kind) const { return hero.riding() && hero.veh >= 0 && cars.v[hero.veh].kind == kind; }
  Vehicle *mine() const { return hero.riding() && hero.veh >= 0 ? &cars.v[hero.veh] : nullptr; }
  Vehicle *veh(int k) const {
    const Slot &s = car[k];
    return s.i >= 0 && cars.v[s.i].on && cars.v[s.i].gen == s.gen ? &cars.v[s.i] : nullptr;
  }
  bool lost(int k) const { return car[k].i >= 0 && !veh(k); }
  bool aboard(int k) const { return hero.riding() && hero.veh >= 0 && veh(k) && hero.veh == car[k].i; }
  Vehicle *need(int k, int kind, vec3 p, float yaw, vec3 col = {-1, 0, 0});
  static void tough(Vehicle *c, float f, float &last);
  void nurse(float f);
  bool dead(int k) const { return car[k].i >= 0 && (!veh(k) || veh(k)->wrecked || veh(k)->health < .1f); }
  static vec3 nearSpray();
  float rammed(int k) const;
  void show(int k, unsigned col, int icon, const char *name = nullptr) {
    if (Vehicle *c = veh(k)) gDash.blip(c->p, col, icon, true, name);
  }
  bool atWheel(int k, const char *what);
  void talk(int slot, std::vector<Beat> b, std::function<void()> then = nullptr);
  bool talking() const { return !scene.empty(); }
  bool keys(const Input &in);
  bool reach(int i) const;

  // The last good moment of a long job: T goes back to it, in the same car.
  struct Save {
    int m = -1, st = 0, kind = 0, cnt = 0;
    vec3 p, col;
    float yaw = 0, heat = 0, health = 1, num[8] = {};
    int slot = 0;
  } save;
  void keep(int slot = 0);
  void resume();
  void begin(int m, bool place, bool again = false);
  int goon(vec3 p, float yaw, float hp = .35f);
  void clean();
  void finale();
  void park(int kind, unsigned col);
  void fetch(size_t i);
  static void applyModToVeh(Vehicle &c, uint16_t packed);
  int deliverOwnedRide(vec3 nearPos, bool cycleNext, const char *bannerTitle = "MURRAY'S DELIVERY");
  void outfitReward(unsigned before) const {
    if (Outfits::earned(done, beaten) & ~before)
      gDash.say("WARDROBE UNLOCKED", "New gear at any safe house", 0xffc020, 2.5f);
  }
  void pass(const char *last = nullptr);
  void fail(const std::string &why);
  bool available(int m) const;

  void raceStart(std::vector<vec3> gates, int laps, float R, bool lanes = true);
  void raceFoe(int slot, float top);
  void regate();
  int raceStep(float dt, const char *what);

  // ---- what is on offer while nothing is running ----
  CastMember host[DEF_N];
  uint32_t told = 0;
  float callT = 0, awake = -1, bell = 0, rangT = -9, giftT = 0;
  Slot gift, delivered;
  bool giftGone = false;
  int bought = 0, garage = VK_SPORT;
  unsigned garageCol = 0xd8201a;
  uint16_t garageMod = 0;
  std::vector<std::pair<int, unsigned>> owns;
  std::vector<uint16_t> ownMods;
  size_t pick = 0;
  bool pitched = false;
  float roll = -1;
  int dawn = 24;
  std::vector<int> wanted;
  long shift = 0;
  int streak = 0, level = 0;
  float best = 0;
  uint32_t beaten = 0, raced = 0, flights = 0;
  uint32_t flightGold = 0;    // a bit for each course flown within its gold time
  float flightBest[32] = {};  // seconds; 0: none on record
  int lastFlight = -1;        // the course flown last, since the game was started
  int desk = -1;              // set while he asks at a Flight School: field * 2 + tier, for Game::menu
  void flyCourse(int n);
  // A failed course is offered again while failT runs.
  int againCourse = -1;
  bool canRetry() const { return failT > 0 && (failed >= 0 || againCourse >= 0); }  // what T and its pad button are for
  int airJobs = 0;
  std::string where;
  void coldFront(float dt);
  void script(float dt);
  void side(float dt);
  void offers(float dt);
  void idle(float dt);
  void sideBegin(int kind, int n = 0);
  void cancelStory();
  void quit(const std::string &why);
  vec3 kerb(vec3 c, float r0, float r1);
  void taxi(float dt);
  void vigil(float dt);
  void street(float dt);
  void cross(float dt);
  void tricks(float dt);
  void airCourier(float dt);
  void flightSchool(float dt);
  void yard();
  void step(float dt);
  void sceneStep(float dt);
  void look(vec3 to);
  vec3 headOf(int who, vec3 *f = nullptr) const;
  static vec3 game_head();
  void overhear(float t) const;
  void film(View &v) const;
  void draw(MB &b, const Snap &s, const View &v);
};
SHARED Missions missions;
static void syncOwnedTune(const Vehicle &c, unsigned hexCol, bool updateCol) {
  if (missions.owns.empty()) return;
  if (missions.ownMods.size() < missions.owns.size()) missions.ownMods.resize(missions.owns.size(), 0);
  int idx = -1;
  const bool isSlot = (c.id == missions.gift.i && c.gen == missions.gift.gen) ||
                      (c.id == missions.delivered.i && c.gen == missions.delivered.gen);
  if (isSlot && missions.pick < missions.owns.size() && missions.owns[missions.pick].first == c.kind) {
    idx = (int)missions.pick;
  } else if (missions.pick < missions.owns.size() && missions.owns[missions.pick].first == c.kind) {
    idx = (int)missions.pick;
  } else {
    for (size_t i = 0; i < missions.owns.size(); i++)
      if (missions.owns[i].first == c.kind) {
        idx = (int)i;
        break;
      }
  }
  if (idx < 0) return;
  const uint16_t packed = packRideMod(c.modBits, c.wheelStyle);
  missions.ownMods[idx] = packed;
  if (updateCol) missions.owns[idx].second = hexCol;
  if ((size_t)idx == missions.pick) {
    missions.garageMod = packed;
    if (updateCol) missions.garageCol = hexCol;
  }
}
static int safehouseOwnedCount() { return (int)missions.owns.size(); }
static const char *safehouseNextRideName() {
  if (missions.owns.empty()) return "";
  size_t idx = missions.owns.size() > 1 ? (missions.pick + 1) % missions.owns.size() : missions.pick % missions.owns.size();
  return VEH[missions.owns[idx].first].name;
}
static int safehouseSummonRide(vec3 nearPos, bool cycleNext) {
  return missions.deliverOwnedRide(nearPos, cycleNext, "SAFEHOUSE GARAGE");
}
inline bool gStory = true;  // gStory: the first call comes by itself

// ---- work for anybody, any time: cab fares, police work, races, laps, tricks and the export list ----

struct RaceDef {
  const char *name;
  int kind;
  float top;
  int laps;
  long purse;
  float yaw;
  std::vector<vec3> gate;
};  // kind: the vehicle everybody rides
static const RaceDef RACES[] = {
    {"HIGHWAY ROBBERY", VK_MUSCLE, 24, 1, 1500, -PI / 2, {{-434, 1, 720}, {-434, 1, 420}, {-434, 1, 120}, {-434, 1, -110}, {-434, 1, -340}}},
    {"THE THEATER LOOP",
     VK_SPORT,
     22,
     1,
     2500,
     -PI / 2,
     {{264, 1, 116}, {264, 1, -340}, {264, 1, -640}, {352, 1, -756}, {440, 1, -640}, {440, 1, -340}, {440, 1, 38}, {352, 1, 152}}},
    {"PALISADES PLUNGE",
     VK_SPORTBIKE,
     22.5f,
     1,
     2500,
     PI / 2,
     {{-1423, 41, -560}, {-1423, 41, -200}, {-1423, 41, 90}, {-1423, 41, 180}, {-1300, 3, -60}, {-1300, 3, -500}, {-1300, 3, -960}}},
    {"MESSENGERS' BALL",
     VK_BMX,
     9.6f,
     1,
     900,
     PI / 2,
     {{792, 1, -490}, {792, 1, -266}, {792, 1, 38}, {704, 1, 152}, {616, 1, 114}, {616, 1, -190}, {704, 1, -228}, {792, 1, -190}, {792, 1, 38}}},
};
static const int RACE_N = sizeof RACES / sizeof *RACES;
struct TrickDef {
  const char *name;
  vec3 p;
  float r, time;
  long score, pay;
};
static const TrickDef SPOTS[] = {{"THE BLOCK", {-24, 1, 6.6f}, 75, 60, 8000, 400},     {"BRYANT PARK", {600, 1, 392}, 90, 60, 9000, 500},
                                 {"THE BOWL", {527, 1.6f, -1001}, 45, 60, 12000, 700}, {"FIREHOUSE", {-1574, 41, -362}, 40, 60, 15000, 900},
                                 {"RINK SIDE", {776, 1, -196}, 60, 60, 8000, 600},     {"PIER PRESSURE", {-470, 1, 640}, 70, 60, 6000, 500},
                                 {"HOME PLATE", {-1500, 41, 300}, 60, 60, 15000, 800}, {"UPTOWN MARBLE", {1350, 1, -482}, 60, 60, 12000, 800},
                                 {"HUDSON AIR PARK", AIR_SPOT[0], 42, 60, 8000, 500},
                                 {"PALISADE AIR PARK", AIR_SPOT[1], 48, 60, 10000, 650},
                                 {"THE CAISSON", {TUN_SKATE_CX, TUN_SKATE_Y + 1.2f, TUN_SKATE_CZ}, 44, 60, 12000, 900}};
static const int SPOT_N = sizeof SPOTS / sizeof *SPOTS;
struct FlightDef {
  const char *name, *brief;
  int plane;  // the VK_* the school lends for this course; its gold time is set for that plane
  int startField, landField;  // landField >= 0: a flightStrip() to land on after the final ring
  float time, goldTime;
  long pay;
  std::vector<vec3> rings;
  float gate = 20;  // how close to the middle of a ring the plane has to pass
};
// Where a course can end: the two airfields and the deck of USS Vigilance, clear of its island and of the planes parked at the stern.
struct FlightStrip {
  vec3 at;
  float hx, hz;
  const char *name;
};
static FlightStrip flightStrip(int i) {
  if (i == 2) return {CARRIER_STERN + vec3{-132, 0, 0}, 80, 16, "USS Vigilance"};
  return {AIRFIELD[i], 44, 182, i ? "Palisade Airfield" : "Hudson Municipal"};
}
static const FlightDef FLIGHTS[] = {
    {"HUDSON RIVER SLALOM",
     "Weave up the Hudson, duck under the bridge, and bank back over the river.",
     VK_HUDSON,
     0,
     -1,
     110,
     68,
     1200,
     {{-760, 42, 40}, {-840, 38, -280}, {-870, 22, -620}, {-870, 18, -760}, {-920, 48, -1040}, {-760, 56, -540}, {-740, 36, -60}}},
    {"MIDTOWN SKYLINE TOUR",
     "Climb over Hell's Kitchen, thread past Midtown and Central Park, then drop back to the Hudson.",
     VK_HUDSON,
     0,
     -1,
     130,
     84,
     1800,
     {{-520, 72, 120}, {-140, 118, -80}, {320, 148, -280}, {620, 136, -720}, {520, 115, -1060}, {-60, 108, -960}, {-680, 68, -420}}},
    {"PALISADE APPROACH TEST",
     "Fly the pattern over the plateau, line up on the glide slope, and touch down cleanly on Palisade Airfield.",
     VK_HUDSON,
     1,
     1,
     120,
     76,
     1600,
     {{-2340, 92, -680}, {-2080, 108, -560}, {-2040, 104, -100}, {-2220, 92, 140}, {-2340, 74, 160}, {-2340, 56, -30}}},
    {"TWO-STATE BRIDGE RUN",
     "Cross from New Jersey, swoop under the Hudson Bridge, skim past USS Vigilance, and land at Hudson Municipal.",
     VK_FALCON,
     1,
     0,
     135,
     88,
     2400,
     {{-2020, 88, -580}, {-1520, 74, -740}, {-1230, 55, -920}, {-920, 22, -760}, {-660, 32, -420}, {-620, 34, 40}, {-736, 22, 620}}},
    // Advanced courses, two to a field like the four above. Saves hold a bit for each course, so new ones go at the end.
    {"SIXTH AVENUE CANYON",
     "Up Sixth Avenue between the towers, around over the park and back down Madison. Stay off the glass.",
     VK_FALCON,
     0,
     -1,
     200,
     120,
     3000,
     {{-620, 70, 700}, {-80, 120, 960}, {360, 110, 930}, {616, 85, 760}, {616, 40, 480}, {616, 22, 230},
      {616, 55, -30}, {616, 24, -300}, {616, 45, -600}, {616, 80, -900}, {660, 135, -1050}, {800, 170, -1110},
      {930, 140, -1010}, {968, 75, -830}, {968, 28, -620}, {968, 60, -340}, {968, 24, -60}, {968, 40, 230},
      {968, 110, 500}},
     11},
    {"NEEDLE THREADER",
     "Corkscrew up the broadcast mast, then thread the Midtown towers.",
     VK_FALCON,
     0,
     -1,
     200,
     110,
     3500,
     {{-420, 100, 200}, {-176, 135, 133}, {-81, 180, 38}, {-176, 230, -57}, {-271, 280, 38}, {-176, 330, 133},
      {40, 300, -40}, {200, 220, -320}, {346, 125, -404}, {530, 120, -402}, {714, 120, -384}, {770, 120, -372},
      {794, 120, -296}, {872, 120, -258}, {928, 118, -240}, {957, 112, -220}, {967, 105, -188}, {968, 95, -110},
      {971, 115, 30}, {971, 120, 54}, {964, 120, 71}, {946, 120, 79}, {874, 120, 77}, {814, 120, 79},
      {797, 120, 72}, {789, 120, 54}, {791, 120, 34}, {787, 118, 17}, {775, 116, 5}, {756, 115, -1},
      {700, 115, -1}, {642, 112, -3}, {621, 110, 4}, {613, 106, 24}, {614, 100, 110}, {614, 120, 240},
      {614, 140, 370}, {616, 165, 520}},
     13},
    {"BRIDGE WEAVE",
     "Under the Hudson Bridge, over the top and under again. Watch the cables.",
     VK_VIPER,
     1,
     -1,
     170,
     90,
     4000,
     {{-1600, 70, -560}, {-1000, 16, -620}, {-1000, 14, -760}, {-1000, 20, -880}, {-935, 55, -950}, {-870, 80, -870},
      {-870, 82, -760}, {-870, 55, -640}, {-805, 25, -570}, {-740, 12, -660}, {-740, 12, -760}, {-740, 16, -880},
      {-830, 30, -970}, {-1000, 22, -960}, {-1060, 12, -860}, {-1060, 12, -760}, {-1060, 18, -640}},
     12},
    {"CARRIER QUALIFICATION",
     "Under the bridge, skim the river, then put her down on the deck of USS Vigilance.",
     VK_VIPER,
     1,
     2,
     150,
     80,
     4500,
     {{-1600, 75, -640}, {-1230, 55, -920}, {-1020, 18, -880}, {-1000, 12, -760}, {-920, 8, -560}, {-1040, 8, -360},
      {-920, 8, -180}, {-1060, 14, -60}, {-1000, 26, 40}, {-880, 26, 46}, {-780, 22, 46}},
     12}};
static const int FLIGHT_N = sizeof FLIGHTS / sizeof *FLIGHTS;
// What Lorraine can ask for: road vehicles that turn up in the city and can be driven to the yard,
// so nothing that flies or floats. Each round draws LIST_N of them.
enum AdopteeGroup { AG_CAR, AG_BIKE, AG_RARE };
static const struct {
  int kind;
  const char *what;
  AdopteeGroup group;
} LIST[] = {{VK_SPORT, "a sporty one (Vesper GT)", AG_CAR},
            {VK_LIMO, "a long one (limousine)", AG_CAR},
            {VK_MUSCLE, "a loud one (Bandit 427)", AG_CAR},
            {VK_POLICE, "something with a siren", AG_CAR},
            {VK_CHOPPER, "two wheels, big heart (Night Shift)", AG_BIKE},
            {VK_VAN, "a van. any van", AG_CAR},
            {VK_BUS, "a bus (long story)", AG_CAR},
            {VK_TRUCK, "a truck. with a hat", AG_CAR},
            {VK_SEDAN, "a sensible Senator", AG_CAR},
            {VK_COMPACT, "a little Pico", AG_CAR},
            {VK_SUV, "a big Tamarack", AG_CAR},
            {VK_CAB, "a yellow cab", AG_CAR},
            {VK_SPORTBIKE, "a fast bike", AG_BIKE},
            {VK_SCOOTER, "a scooter", AG_BIKE},
            {VK_COUPE, "a Kestrel coupe", AG_CAR},
            {VK_WAGON, "a Briarwood wagon", AG_CAR},
            {VK_PICKUP, "a pickup", AG_CAR},
            {VK_BUCKET_TRUCK, "a bucket truck", AG_CAR},
            {VK_PARKS, "a Parks Ranger", AG_CAR},
            {VK_METER, "a meter cart", AG_CAR},
            {VK_INSPECTOR, "a City Inspector", AG_CAR},
            {VK_FUELTRUCK, "an airport tanker", AG_RARE},
            {VK_AIRTUG, "an airport Follow-Me", AG_RARE},
            {VK_TRIKE, "a Lucky Pear trike", AG_RARE}};
static const int LIST_N = 8;

// Whether this vehicle is what she means by the entry, beyond being exactly that kind.
static bool adoptable(int asked, const Vehicle &c) {
  if (c.kind == asked) return true;
  if (asked == VK_POLICE) return c.law || c.kind == VK_AMBULANCE || c.kind == VK_FIRETRUCK;
  if (asked == VK_CAB) return isTaxiKind(c.kind);
  return asked == VK_VAN && c.kind == VK_MAILVAN;
}

// A new round: no more than one two-wheeler and one hard find among them.
static std::vector<int> drawAdoptees(Rng &q) {
  const int n = sizeof LIST / sizeof *LIST;
  int order[n], used[3] = {};
  for (int i = 0; i < n; i++) order[i] = i;
  std::vector<int> out;
  for (int i = 0; i < n && (int)out.size() < LIST_N; i++) {
    std::swap(order[i], order[i + q.i(n - i)]);
    const auto &e = LIST[order[i]];
    if (e.group != AG_CAR && used[e.group]) continue;
    used[e.group]++;
    out.push_back(e.kind);
  }
  return out;
}
static const vec3 LAP_AT{-1771, 27, 694};
