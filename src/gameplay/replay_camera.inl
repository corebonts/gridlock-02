// ============================================================================
//  15. REPLAY + CAMERA
//     Every simulation tick is recorded. Z turns the last trick into a short
//     edit: the run is split into beats, each beat gets the clearest of many
//     planned camera moves, and time ramps in and out of slow motion.
// ============================================================================

// The last half minute of the world, tick by tick. Little of a Snap changes from one tick to the next, so every person, bird, vehicle, loose piece and limp
// body is stored on its own, when it has changed, in one ring of bytes; a tick is a table saying where the newest version of each lies. Whatever is far from
// the player is stored every fourth tick only. Everything in Snap before npc[] and after far[] is kept as it is, so new fields there need nothing here.
struct Recorder {
  static const int CAP = 120 * 30, CLUMP = 32, SLOTS = NPC_ALL + BIRD_N + VEH_MAX + DEB_N + RAG_ALL + FAR_N / CLUMP, FAR = 4;
  static const size_t BYTES = 30u << 20, HEAD = offsetof(Snap, npc), TAIL = offsetof(Snap, far) + sizeof(FarS) * FAR_N;
  static_assert(offsetof(Snap, bird) == HEAD + sizeof(NpcS) * NPC_ALL && offsetof(Snap, veh_) == offsetof(Snap, bird) + sizeof(BirdS) * BIRD_N &&
                    offsetof(Snap, deb) == offsetof(Snap, veh_) + sizeof(VehS) * VEH_MAX && offsetof(Snap, rag) == offsetof(Snap, deb) + sizeof(DebS) * DEB_N &&
                    offsetof(Snap, far) == offsetof(Snap, rag) + sizeof(RagS) * RAG_ALL,
                "the lists of a Snap must follow each other: npc, bird, veh_, deb, rag, far");
  struct Tick {
    uint64_t from;
    uint32_t head;
    long dents;
    float rain, wet, fog;
  };  // from: where in the ring this tick began. The rest is what a replay needs besides the Snap
  std::vector<uint8_t> ring;
  std::vector<uint32_t> tab;
  std::vector<Tick> tick_;
  Snap now, held;
  uint64_t pos = 0, born[SLOTS] = {};
  uint32_t last[SLOTS] = {};
  long count = 0,
       low = 0;  // now: the newest tick in full; held: the newest stored version of everything; tab: byte offset of each version, + 1 when it was far away
  template <class F>
  static void slots(F &&f) {
    int k = 0;
    auto run = [&](size_t at, size_t size, int n) {
      for (int i = 0; i < n; i++) f(k++, at + size * i, size, i);
    };
    run(HEAD, sizeof(NpcS), NPC_ALL);
    run(offsetof(Snap, bird), sizeof(BirdS), BIRD_N);
    run(offsetof(Snap, veh_), sizeof(VehS), VEH_MAX);
    run(offsetof(Snap, deb), sizeof(DebS), DEB_N);
    run(offsetof(Snap, rag), sizeof(RagS), RAG_ALL);
    run(offsetof(Snap, far), sizeof(FarS) * CLUMP, FAR_N / CLUMP);
  }
  static bool away(const Snap &s, int k, int i);
  static bool other(const Snap &a, const Snap &b, int k, int i) {
    return k < NPC_ALL ? a.npc[i].id != b.npc[i].id || a.npc[i].pose != b.npc[i].pose
                       : k >= NPC_ALL + BIRD_N && k < NPC_ALL + BIRD_N + VEH_MAX && (a.veh_[i].kind != b.veh_[i].kind || a.veh_[i].gen != b.veh_[i].gen);
  }  // somebody else has taken the slot
  uint32_t store(const uint8_t *p, size_t n, const uint8_t *more = nullptr, size_t m = 0);
  void push(const Snap &s);
  long oldest() const { return low; }
  long in(long i) const { return std::max(low, std::min(i, count - 1)); }
  const Tick &extra(long i) const { return tick_[in(i) % CAP]; }
  const Snap &head(long i) const { return *(const Snap *)&ring[tick_[in(i) % CAP].head]; }  // the player only: everything before npc[]
  template <class T>
  const T &item(long i, int k) const {
    return *(const T *)&ring[tab[in(i) % CAP * SLOTS + k] & ~1u];
  }
  const NpcS &npc(long i, int k) const { return item<NpcS>(i, k); }
  const VehS &veh(long i, int k) const { return item<VehS>(i, NPC_ALL + BIRD_N + k); }
  void load(Snap &o, long i, long far, const uint32_t *flag) const;
  const Snap &at(long i) const;
  void sample(double t, Snap &o) const;
};
SHARED Recorder recd;

static vec3 rightOf(vec3 d) { return {-d.z, 0, d.x}; }

// ---- something worth seeing again ----
enum BeatKind { BT_LEAP, BT_HIT, BT_MISS, BT_SLIDE, BT_BOOM, BT_THROWN, BT_FALL, BT_SPLASH, BT_RIDE, BT_COLLAPSE };
struct Beat {
  int kind;
  long a, t, b;
  float mag = 0;
  vec3 p;
  int veh = -1, with = -1;
  long launchT = -1;
  vec3 approach{0, 0, 0};
  float radius = 4.3f;
  int hits = 1;
  bool fromAir = false;
};  // a..b: recorded ticks it lasts, t: the instant that matters; p: where; veh: the vehicle it is about, -1 the player with whatever he rides; with: the other
    // vehicle
struct Moment {
  int id = 0;
  float worth = 0;
  std::string title, tag;
  bool bad = false, trick = false;
  TrickRec rec;
  std::vector<Beat> beat;
  long t1 = 0;
};  // trick: scored by the skateboard's combo, rec says when; tag: what it was worth, in words

// Values planned every few ticks and read back through a cubic B-spline, so camera moves never show a corner.
struct Curve {
  static const int STEP = 6;
  double t0 = 0;
  std::vector<vec3> v;
  vec3 k(int i) const { return v[std::max(0, std::min(i, (int)v.size() - 1))]; }
  vec3 at(double t) const;
  void soften(int r, int passes);
};

// Whom the cameras follow: the player and whatever he rides, one vehicle, or a place.
struct Star {
  int veh = -1;
  vec3 at, dir{1, 0, 0};
  float k = 1;
  int sub = -3;
};  // veh: -1 the player, -2 a place; sub: whoever draws the eye away from that place
struct Body {
  vec3 c, v;
  float k, rest;
  int veh;
};  // middle, speed, size (1: a man on a board), height of the middle above the ground at rest, vehicle slot or -1
Body bodyAt(const Star &w, long i);
// Somebody's recorded path, smoothed: middle of the body, direction of travel, ground below and size.
struct Motion {
  Star who;
  Curve body, dir, dir3, floor, size, calm;
  double a = 0, b = 0;  // calm: the path as a helicopter would fly it
  bool air = false;
  void build(double a_, double b_, const Star &w);
  vec3 dirAt(double t) const { return norm(dir.at(t)); }
  vec3 dir3At(double t) const {
    vec3 v = dir3.at(t);
    return len(v) > .02f ? norm(v) : dirAt(t);
  }
  float k(double t) const { return size.at(t).x; }
};

enum ShotT {
  SH_LEAD,
  SH_ORBIT,
  SH_KERB,
  SH_DOLLY,
  SH_FOLLOW,
  SH_CRANE,
  SH_LONG,
  SH_HELI,
  SH_TOP,
  SH_NOSE,
  SH_WHEEL,
  SH_CABIN
};  // the last three are bolted to a vehicle
struct Ramp {
  double a, b;
  float s, in = 18, out = 20;
};  // time runs at speed s between two ticks, easing in before and out after
struct Shot {
  ShotT type;
  int who = 0;
  double a, b;
  float speed = 1, side = 1, pace = 1, a0 = 0, a1 = 0, w = 0, fov = 1, tall = 3, dof = 0, shake = 0;
  vec3 fix, dir;
  Curve eye, aim;
  std::vector<Ramp> ramp;
  bool flash = false, whip = false;
  int v = 0;
};
struct Replay {
  bool on = false;
  TrickRec rec;
  std::string tag;
  std::vector<Shot> shots;
  size_t cur = 0;
  double t = 0;
  float shotT = 0, total = 0, jolt = 9, joltK = 1, back = 9;
  int variant = 0, shown = -1, clipIdx = 0, clipCount = 1;
  bool manualSlow = false;
  Snap snap;
  vec3 eye, at;
  float seed = 0;
  long started = -1;
  bool film = false;  // film: action rather than skate video, so less tape and more lens
  std::vector<Ramp> slow;
  std::deque<Motion> cast;
  std::vector<std::pair<long, float>> bump;
  bool wide = false;
  float worn[12][9] = {};  // worn: how often each move was used on this moment already, so that asking again shows it anew

  static float rate(double q, const std::vector<Ramp> &r, float pace = 1);
  static float playLen(double a, double b, const std::vector<Ramp> &r, float pace = 1);
  float playLen(double a, double b) const { return playLen(a, b, slow); }

  // ---- planning a camera move ----
  static bool bolted(ShotT t) { return t >= SH_NOSE; }
  static void mount(const Shot &s, const VehS &o, vec3 &e, vec3 &a);
  vec3 eyeAt(const Shot &s, double q) const;
  vec3 aimAt(const Shot &s, double q) const;
  vec3 ideal(const Shot &s, double q) const;
  void bake(Shot &s) const;
  static bool boxed(const VehS &o, vec3 e, vec3 p, float pad);
  static bool screened(vec3 e, vec3 p, long i, int self);
  static bool stuck(vec3 e, long i, int self);
  float judge(const Shot &s) const;
  float lens(const Shot &s, double q, vec3 e) const;
  void add(int who, std::vector<ShotT> types, double a, double b, double key, const std::vector<Ramp> &ramp, float pace = 1, bool flash = false);

  int actor(double a, double b, const Star &w);
  bool start(const Moment &m, int var = 0, bool sameCut = false);
  bool restart();
  static bool jump(long i) { return len(flat(recd.head(i).pos - recd.head(i - 1).pos)) > .7f + len(recd.head(i).vel) / 60; }  // a respawn
  bool editTrick(const TrickRec &tr);
  bool editBeats(const Moment &m);

  bool step(float dt, float &sdt);
  View view();
};
SHARED Replay replay;

// ---- the live camera ----
// What a camera keeps from one picture to the next, moved along with the metro car the player is in.
struct RideAlong {
  int car = -1;
  CarPose at;
  template <class F>
  void step(const Snap &s, F &&move) {  // move(const Carry &)
    CarPose now;
    const int i = Metro::carAt(s, s.pos, &now), id = i < 0 ? -1 : s.train[i / Metro::CARS].id * Metro::CARS + i % Metro::CARS;
    if (id >= 0 && id == car) move(Carry(at, now));
    car = id;
    at = now;
  }
};
struct ChaseCam {
  RideAlong along;
  float yaw = 0, yawV = 0, dist = 4.4f, height = 1.7f, fov = 1.05f;
  vec3 tgt, eye;
  int mode = 0;
  bool init = false;
  float titleT = 0, blend = 0, boom = 9, lift = 0, dodge = 0, dodgeTo = 0, hid = 0, clear = 0;
  void snapTo(const Snap &s) {
    yaw = s.heading;
    init = false;
  }
  static bool post(vec3 a, vec3 b);
  static void aside(vec3 &e, vec3 b, vec3 rt);
  static float traffic(vec3 o, vec3 d, float L, float pad, int skip = -1);
  static float fence(vec3 a, vec3 b);
  static float treads(vec3 a, vec3 b);
  static float floorUnder(vec3 e, float yMax, float head);
  View update(const Snap &s, const Skater &k, float dt, bool title);
};
SHARED ChaseCam cam;
// ---- cameras on foot, in the water, at the wheel and at the end ------------------
// Everything hangs on a pivot near the body or the roof of the car. The mouse turns the camera around it; left alone, it swings in behind by itself.
struct ModeCam {
  RideAlong along;
  float flightYaw = 0, flightTilt = 0, flightPitch = 0;
  float climb = 0, tightT = 0, dodge = 0, dodgeTo = 0, hid = 0, yaw = 0, pitch = .14f, dist = 4, fov = 1.05f, freeT = 0, roll = 0, side = .34f, revT = 0,
        back = 0, over = 0, lift = 0, blend = 1, clock = 0;
  vec3 eye, piv, oldEye, oldAt, relEye, relAt;
  float oldFov = 1, seat = 0, seen = 0, spin = 0, hd0 = 0, clear = 0;
  bool init = false;
  bool through = false;
  int mode = 0, was = -1;  // mode: C key, 0 normal 1 far 2 close. lift: looking down on him when his back is to a wall. climb: looking over the car behind his.
                           // dodge: a step sideways when something slim hides him. over: seconds since it all ended
  // Keep a small horizontal component for the camera and character right vectors.
  static constexpr float skyLimit = -1.56f;
  vec3 forward() const {
    return yawDir(yaw) * cosf(pitch) - vec3{0, sinf(pitch), 0};
  }
  void look(float mx, float my);
  static float room(vec3 o, vec3 d, float L);
  float parked(vec3 o, vec3 d, float L, int skip) const;
  View update(const Snap &s, float dt);
};
SHARED ModeCam mcam;
// ---- cars against people -----------------------------------------------------
// ---- tricks on two wheels ----------------------------------------------------
// The bikes score through the skateboard's combo, so the same popups, banners, multipliers and Z replays work for both. The replay finds its way by TrickRec,
// counted in recorded ticks.
static void stuntTick() { sk8.tick = recd.count + 1; }
static void bikeNote(const char *s) { sk8.popup(s, {1, .7f, .3f, 1}, 20, 1); }
void bikeCue(int ev);
void bikeTrick(const std::string &name, float pts, bool fresh);
bool bikeAgain(int rail);
void bikeDown();
void bikeHold(float ptsPerSec, float dt);
void bikeLand(bool clean);
void bikeBail(const char *why);
// Once per tick, before anything moves. Keeps the combo clock and the messages running while the player is off the board, and the replay's clock true in every
// mode.
static void stuntWatch(float dt);
void stuntStep(float dt);

// ---- moments worth a replay --------------------------------------------------
// Watches the player, his car and the news of every tick for jumps, crashes, drifts, near misses, falls, explosions and arrests that went wrong. Things that
// follow each other closely become one moment with several beats; Z shows the best recent one. Style at the wheel scores through the skateboard's combo and
// pays cash.
struct Moments {
  std::deque<Moment> kept;
  Moment now;
  bool open = false;
  int ids = 0, seen = -1;
  long last = 0;
  float cueT = 0;  // now: the one still going on; last: the tick of its newest beat; seen: the last one a hint was given for
  struct Air {
    bool on = false;
    long t0 = 0, topT = 0, land = -1;
    vec3 p0;
    float y0 = 0, top = 0, roll = 0, flip = 0, turn = 0, off = 0, down = 0;
    int veh = -1;
    bool hurt = false;
  } air;
  struct Slide {
    bool on = false;
    long t0 = 0, best = 0;
    float dist = 0, ang = 0, turn = 0, rest = 0;
  } slide;
  struct Pass {
    uint32_t gen = 0;
    float gap = 9;
    long t = 0;
    float rel = 0;
    bool on = false, face = false;
  } pass[VEH_MAX];
  struct Drop {
    bool on = false;
    long t0 = 0;
    float top = 0, y = 0;
  } fall;
  struct StrikeNote {
    long tick = -1, launchT = -1;
    vec3 launchP{}, hitP{}, approach{};
    int owner = -1;
    bool fromAir = false, hitBld = false, hitHeli = false;
  };
  StrikeNote strikes[24]{};
  int strikeN = 0;
  float hitT = 9, health[VEH_MAX] = {}, roll = 0;
  uint32_t hits[8] = {};
  int nhit = 0, misses = 0;
  float missT = 9;
  PMode mode = PM_BOARD;
  long trickT = -1;
  bool trickBail = false;
  TrickRec seenRec;

  void noteStrike(long launchT, vec3 launchP, vec3 hitP, vec3 approach, int owner, bool fromJet, bool hitBld, bool hitHeli) {
    bool air = fromJet || (hero.riding() && hero.veh >= 0 && cars.v[hero.veh].s().cls == VC_AIRCRAFT);
    strikes[strikeN++ % 24] = {recd.count > 0 ? recd.count - 1 : 0, launchT, launchP, hitP, approach, owner, air, hitBld, hitHeli};
  }
  const StrikeNote *matchStrike(long t, vec3 p, float maxDist = 42.f, long maxTicks = 260) const;

  static std::string money(long v) { return "$" + commas(v); }
  static std::string a_(int kind);
  void close();
  void beat(const Beat &q, float worth, const std::string &title, const std::string &tag = "", bool bad = false);
  Beat *lastOf(int kind, long since);
  static void pay(long cash, const std::string &a, const std::string &b, unsigned col = 0xffc020);
  static void style(const std::string &name, float pts);

  static float gapOf(const Vehicle &a, const Vehicle &b);

  void news(float dt);
  void flight(float dt);
  void drift(float dt);
  void near(float dt);
  void drop();
  void tricks();
  void step(float dt);
  float scoreOf(const Moment &m) const;
  const Moment *best() const;
  std::vector<Moment> recent();
  int bestIndex(const std::vector<Moment> &list) const;
  Moment ride();
};
SHARED Moments moments;
static void stuntWatch(float dt) { moments.step(dt); }
