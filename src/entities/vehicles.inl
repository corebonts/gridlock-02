#include "entities/vehicle_types.h"

static void paintBikes() { paintBikesImpl(); }

Skel driverSkel(const VehS &o);
void applyDeadPose(Skel &k, const VehS &o, int seat);

struct Snap;
struct Garage {
  Vehicle v[VEH_MAX];
  Rng r{808};
  uint32_t gens = 0;
  void init(const std::function<void()> &pump = nullptr);
  int spawn(int kind, vec3 p, float yaw, VehMode m = VM_PARKED, vec3 col = {-1, 0, 0});
  void remove(int i) {
    if (i >= 0) v[i].on = false;
  }
  vec3 paintFor(int kind);
  int nearest(vec3 p, float maxD, const std::function<bool(const Vehicle &)> &ok = nullptr) const;
  void step(float dt);
  void write(Snap &s) const;
  void solve(float dt);
  void people(float dt);
  void blast(vec3 at, int i, int by, float power = 1.f, bool destruct = true);
  void explode(int i, int by = -1);
  void hurt(int i, vec3 p, vec3 dir, float amount, int by = -1);
  void breakPane(int i, int part, vec3 kick);  // glass that a bullet has gone through
  void draw(const Snap &s, const View &v);  // below, once Snap is known
};
SHARED Garage cars;
// ---- one instant of the world ------------------------------------------------
// Everything that moves is written into a Snap each tick. The live view and the replay both draw from interpolated Snaps, so a replay shows exactly what
// happened.

static const int NPC_N = 72, NPC_ALL = NPC_N + 26, BIRD_N = 20,
                 FAR_N = 320;  // people from NPC_N to NPC_ALL belong to the police module: officers and gangsters
enum SnapFlag {
  SNF_GROUND = 1,
  SNF_GRIND = 2,
  SNF_METAL = 4,
  SNF_WET = 8,
  SNF_BAIL = 16,
  SNF_MANUAL = 32,
  SNF_LAND = 64,
  SNF_BRAKE = 128,
  SNF_BOARD = 256,
  SNF_HIDE = 512
};  // BOARD: draw the skateboard. HIDE: the player is inside something closed
enum PMode {
  PM_FOOT,
  PM_BOARD,
  PM_CAR,
  PM_BIKE,
  PM_RAGDOLL,
  PM_SWIM,
  PM_ENTER,
  PM_GLIDE
};  // PM_BIKE: motorcycles and bicycles. PM_ENTER: climbing in or out, nobody steers. PM_GLIDE: paragliding after bailing from an aircraft or jumping from height
struct NpcS {
  vec3 p;
  float yaw = 0, phase = 0, speed = 0, react = 0, cheer = 0, phone = 0, talk = 0, clap = 0, gaze = 0;
  int16_t id = -1, pose = 0;
  float a = 0, b = 0;
  int16_t look = -1;
  int8_t hold = 0, kit = 0;
  vec3 pet;
  float petYaw = 0, petPh = 0;
  int16_t item = 0;
};  // id: which person (stable while they exist), -1 empty. pose: PoseKind, a and b its parameters. look: index into gWardrobe. hold, kit: what the hands do
    // and carry (HD_ and KT_ in 50c_hands.inc). pet: the dog on the leash
struct FarS {
  int16_t link = -1, look = 0, id = 0;
  int8_t lat = 0;
  uint8_t kit = 0;
  float s = 0;
};  // somebody too far off to matter: s metres along a link of life.net, lat sixteenths of a metre to the right. kit: KT_ and FG_ bits in 50h_far.inc
struct BirdS {
  vec3 p;
  float yaw = 0, flap = 0, fly = 0, peck = 0;
};
struct RagS {
  int16_t npc = -1;
  Skel k;
};                                                 // a limp body: npc is the slot in Snap::npc it belongs to
static const int RAG_N = 10, RAG_ALL = RAG_N + 6;  // the last ones are the police module's too
struct LawS {
  vec3 p, beam;
  quat q;
  float rotor = 0;
  bool heli = false;
  struct Strip {
    vec3 p;
    float yaw = 0, half = 0;
  } strip[4];
};  // the police helicopter and where its light falls, and spike strips (half 0: none)
enum PoseKind {
  PK_NONE,
  PK_RAGDOLL,
  PK_COWER,
  PK_RUN,
  PK_AIM,
  PK_PUNCH,
  PK_SIT,
  PK_DRIVE,
  PK_HANDSUP,
  PK_FALLEN,
  PK_ENTER,
  PK_SKATE
};  // NpcS::pose. RAGDOLL: a = index into Snap::rag
// A metro train. The rest follows from the map, see Metro::pose.
static const int TRAIN_N = 4;
struct TrainS {
  float s = 0, v = 0, a = 0, door[2] = {0, 0};  // s: its middle along the line. v, a: speed and how that changes, + the way s grows. door: on the left and right of the line
  int16_t id = -1;
  int8_t line = 0, side = 1, paint = 0, ahead = 1;  // ahead: which way it goes or will go
};
struct Snap {
  PlayerOutfit outfit;
  float t = 0, hour = 17;
  Skel sk;
  vec3 boardP;
  quat boardQ;
  vec3 pos, vel, up{0, 1, 0};
  float heading = 0, shake = 0;
  int flags = 0, mode = PM_BOARD, veh = -1, item = 0;
  TrainS train[TRAIN_N];
  vec3 aim, glide;  // item: what is in the player's hand (a Weapon), + 16 while the muzzle flashes; aim: where he points a gun, 0 when he does not; glide: {open, bank, pitch}
  vec4 golf;  // the golf ball in play: where it is, and its size, 0 for none
  NpcS npc[NPC_ALL];
  BirdS bird[BIRD_N];
  VehS veh_[VEH_MAX];
  DebS deb[DEB_N];
  RagS rag[RAG_ALL];
  FarS far[FAR_N];
  LawS law;
};
static float lerpAng(float a, float b, float t) { return a + wrapPi(b - a) * t; }
void mixSnap(Snap &o, const Snap &a, const Snap &b, float t);

// The player, as every other system sees them. p, v and yaw are right in every mode.
enum Weapon { WP_FISTS, WP_BAT, WP_PISTOL, WP_SMG, WP_LAUNCHER, WP_CHARGE, WP_RIFLE, WP_N };
static constexpr int MAX_AMMO = 400;
struct Hero {
  PMode mode = PM_BOARD;
  vec3 p{-33, 0, -1}, v;
  float yaw = 0;
  int veh = -1;
  float hp = 1, armor = 0, stamina = 1;
  long cash = 40;
  float heat = 0;
  int weapon = WP_FISTS, ammo[WP_N] = {};
  bool has[WP_N] = {true};
  bool dead = false, busted = false;
  float deadT = 0, aim = 0;
  vec3 look{1, 0, 0};  // heat: 0..5 stars; look: where the camera points
  int stars() const { return (int)ceilf(heat - .01f); }
  bool riding() const { return mode == PM_CAR || mode == PM_BIKE; }
  void hurt(float a) {
    if (dead) return;
    float s = std::min(armor, a * .7f);
    armor -= s;
    hp -= a - s;
    if (hp <= 0) {
      hp = 0;
      dead = true;
      deadT = 0;
      gEvents.push(EV_WASTED, p);
    }
  }
};
SHARED Hero hero;
// ---- particles, tyre marks and everything else that glows, smokes or splashes ----
struct Particle {
  vec3 p, v;
  float life, max, s0, s1;
  vec3 c;
  float a;
  int kind;
  float grav, drag, rot;
};
struct Fx {
  enum { DROP, VAPOUR, SPARK, LEAF, JET, SHEET, FLAME, MARK, SHADE, CRUMBS };  // matches the particle shader
  std::vector<Particle> ps;
  Rng r{321};
  float acc[16] = {};
  int ripI = 0;
  float trail = 0;
  struct Quad {
    float d;
    PartV v[4];
  };
  std::vector<Quad> qs;
  std::vector<std::pair<float, int>> ord;
  void add(vec3 p, vec3 v, float life, float s0, float s1, vec3 c, float a, int kind, float grav, float drag = 0) {
    if (ps.size() < 5200) ps.push_back({p, v, life, life, s0, s1, c, a, kind, grav, drag, r.r(0, 6)});
  }
  void spray(vec3 p, vec3 dir, int n, float sp, vec3 c, float a, float s, int kind, float grav, float life) {
    for (int i = 0; i < n; i++)
      add(p + r.dir() * .05f, dir + r.dir() * sp * r.r(.3f, 1), life * r.r(.5f, 1), s * r.r(.6f, 1.2f), s * 1.8f, c, a, kind, grav, .8f);
  }
  void ripple(float x, float z) {
    R.rip[ripI & 7] = {x, z, 0, 1};
    ripI++;
  }

  // ---- effects other systems ask for ----
  // Each request goes into a log with its moment and its own random seed, so that the cinematic replay shows the same sparks again.
  enum Ask { A_BURST, A_SMOKE, A_FIRE, A_SPARKS, A_SHARDS, A_SPLASH, A_BOOM, A_FLASH, A_TYRE, A_DUST, A_EXHAUST, A_WAKE };
  struct Call {
    float t;
    int what, n, kind;
    uint32_t seed;
    vec3 a, b, c;
    float x, y, z, w, u;
  };
  static const int LOG = 16384;
  std::vector<Call> log;
  long asked = 0;
  float live = -1, shown = -1, at = 0;
  bool past = false;
  std::vector<Particle> kept;  // live: newest moment simulated; at: the moment being simulated; past: a replay is running and the live particles are kept aside
  struct Glow {
    vec3 p, c;
    float r, t, life;
  };
  std::vector<Glow> glow;  // light thrown by fire
  void ask(Ask what, vec3 a, vec3 b, float x = 0, float y = 0, float z = 0, int n = 0, vec3 c = {0, 0, 0}, float w = 0, float u = 0, int kind = 0);
  void burst(vec3 p, vec3 dir, int n, float sp, vec3 c, float a, float s, int kind, float grav, float life) {
    ask(A_BURST, p, dir, sp, a, s, n, c, life, grav, kind);
  }
  void smoke(vec3 p, vec3 v, float size, float dark, float life) { ask(A_SMOKE, p, v, size, dark, life); }  // one puff. dark: 0 steam .. 1 burning oil
  void fire(vec3 p, vec3 v, float size, float life) { ask(A_FIRE, p, v, size, life); }                      // one tongue of flame
  void sparks(vec3 p, vec3 v, int n) { ask(A_SPARKS, p, v, 0, 0, 0, n); }
  void shards(vec3 p, vec3 v, int n) { ask(A_SHARDS, p, v, 0, 0, 0, n); }  // broken glass
  void splash(vec3 p, float power, vec3 v = {0, 0, 0}) {
    ask(A_SPLASH, p, v, power);
    for (int i = 0; i < (int)(7 * power); i++) foam(p + vec3{r.r(-1, 1), 0, r.r(-1, 1)} * (.4f + .8f * power), r.r(.3f, .7f) * (.5f + .5f * power), .30f);
  }  // v: how fast it came in
  void explode(vec3 p, float power) {
    ask(A_BOOM, p, {0, 0, 0}, power);
    mark(p, {0, 0, 0}, 0, .9f, SF_ASPHALT, 2.4f * power);
  }
  void flash(vec3 p, vec3 d) { ask(A_FLASH, p, d); }  // gun muzzle
  void tyre(vec3 p, vec3 v, float k, int surf) {
    ask(A_TYRE, p, v, k, softGround(surf) ? 1 : 0);
  }  // smoke off a sliding tyre, or dirt thrown up
  void dust(vec3 p, vec3 v, float k) { ask(A_DUST, p, v, k); }
  void exhaust(vec3 p, vec3 v, float k) { ask(A_EXHAUST, p, v, k); }
  void wake(vec3 p, vec3 v, float half);
  void foam(vec3 p, float rad, float k) { mark(p + vec3{0, .02f, 0}, p, 0, k, SF_WATER, rad); }  // a patch of white water, gone after a few seconds
  void litter(vec3 p, float rad, float k, vec3 col);
  void geyser(vec3 p) {
    spout.push_back({p, gTime});
    if (spout.size() > 12) spout.erase(spout.begin());
  }  // a broken hydrant
  void run(const Call &q);
  void shine(vec3 p, vec3 c, float rad, float life);

  // ---- marks on the ground: tyre rubber, ruts, scorched road and foam. They carry their time, so a replay of the past does not show marks made later ----
  struct Mark {
    vec3 a, b, sa, sb;
    float ka, kb, t;
    int kind;
    bool disc;
  };
  static const int MARKS = 5000;
  std::vector<Mark> marks;
  long marked = 0;
  struct Spout {
    vec3 p;
    float t;
  };
  std::vector<Spout> spout;
  void mark(vec3 a, vec3 b, float w, float k, int surf, float disc);
  void skid(vec3 a, vec3 b, float w, float k, int surf = SF_ASPHALT) {
    mark(a, b, w, k, surf, 0);
  }  // tyre mark from a to b on the ground, k 0..1 darkness; joins onto the one that ended at a

  // ---- contact shadows: the dark right under a thing that stands on the ground, whatever the light. Filled while people and vehicles are drawn, emptied by
  // emitQuads ----
  struct Shade {
    vec3 c, a, b;
    float rim, k;
  };
  std::vector<Shade> shades;
  void shade(vec3 c, vec3 a, vec3 b, float rim, float k) {
    if (k > .02f) shades.push_back({c, a, b, rim, k});
  }                                    // c: middle on the ground; a, b: half sizes along and across; rim: how far it fades out beyond them, metres; k: 0..1
  void feet(const Skel &s, float d);
  void under(const VehS &o, float d);

  int rate(int k, float perSec, float dt);

  void step(const Snap &s, float dt);
  void again(float a, float b);
  void streetLeaves(const Snap &s, float dt);
  void sim(const Snap &s, float dt);

  void quad(float d, const vec3 *k, const float (*q)[2], vec3 c, float a, int kind, float seed, float size);
  void jet(const View &v, vec3 f, vec3 p0, vec3 v0, float T, float w0, float w1, float a, float seed, int seg);
  void streams(const View &v, vec3 f);
  void emitQuads(const View &v);
};
SHARED Fx fx;
// ---- what the game tells the player --------------------------------------------
// Missions, police and other systems fill this in; the HUD draws it on the radar, the big map and the screen.
enum BlipIcon {
  BI_DOT,
  BI_GOAL,
  BI_MISSION,
  BI_COP,
  BI_CAR,
  BI_SPRAY,
  BI_GUN,
  BI_HOSPITAL,
  BI_PRECINCT,
  BI_JOB,
  BI_STUNT,
  BI_MONEY,
  BI_ENEMY,
  BI_FRIEND,
  BI_SKATE,
  BI_HOME,
  BI_PHARMACY,
  BI_FOR_SALE,
  BI_SPEED,
  BI_BOARD,
  BI_TAPE,
  BI_SECRET_TAPE,
  BI_METRO,
  BI_GOLF,
  BI_N
};
struct Blip {
  vec3 p;
  unsigned col;
  int icon;
  bool edge;
  const char *name;
  bool done = false;
  const char *initials = nullptr;
};  // edge: stays on the rim of the radar when it is far away; name: shown on the big map, may be null; done: cleared/won state
struct Dash {
  std::vector<Blip> blips;
  void blip(vec3 p, unsigned col, int icon = BI_DOT, bool edge = false, const char *name = nullptr, bool done = false) {
    if (blips.size() < 512) blips.push_back({p, col, icon, edge, name, done});
  }  // the list is emptied before every tick: add yours in step()
  bool goalOn = false;
  vec3 goal;
  static constexpr int NEXT_GOAL_MAX = 3;  // up to 3 preview waypoints after goal (4 waypoints shown total)
  bool nextGoalOn = false;
  vec3 nextGoal{0, 0, 0};
  int nextGoalN = 0;
  vec3 nextGoals[NEXT_GOAL_MAX]{};
  void addNextGoal(vec3 p) {
    if (!nextGoalOn) {
      nextGoalOn = true;
      nextGoal = p;
    }
    if (nextGoalN < NEXT_GOAL_MAX) nextGoals[nextGoalN++] = p;
  }
  unsigned goalCol = 0xffc531;  // active target accent (cab gold default, flight cyan, runway green)
  bool goalAerial = false;      // true for aerial hoops / flight courses (enables 3D vertical pitch)
  bool goalDirect = false;      // true for off-road / aerial courses (direct bearing & dashed map leg)
  bool pinOn = false;
  vec3 pin;  // where the job wants the player, and the pin he put on the map himself: the route line leads to the first one that is on
  bool search = false;
  vec3 searchAt;
  float searchR = 0, searchT = 0;  // the police have lost sight of the player and look for him in this circle; T: 0 just lost .. 1 given up
  std::string task;
  float timer = -1;
  std::string countName;
  int count = 0, countMax = 0;
  float meter = -1;
  std::string meterName;  // the job in one line; seconds left; "CARS 2/5"; a bar 0..1 (damage, trust)
  struct Big {
    std::string a, b;
    unsigned col;
    float dur;
  };
  struct Line {
    std::string who, text;
    float dur;
  };
  std::deque<Big> big;
  std::deque<Line> line;
  float bigT = 0, lineT = 0;
  std::string tip;
  float tipT = 0;             // queues: the HUD shows the front one and pops it
  std::string station, song;  // what is on the radio, shown when it changes
  void say(const std::string &a, const std::string &b = "", unsigned col = 0xffc020, float dur = 4) {
    if (big.size() < 6) big.push_back({a, b, col, dur});
  }  // MISSION PASSED / $500
  void talk(const std::string &who, const std::string &text, float dur = 0) {
    if (line.size() < 24) line.push_back({who, text, dur > 0 ? dur : 1.6f + text.size() * .055f});
  }  // subtitles, phone and pager
  void hint(const std::string &t, float dur = 5) {
    tip = t;
    tipT = dur;
  }  // "Press F to get in"
  void clearJob();
};
SHARED Dash gDash;
// ---- motorcycles and the BMX: shape, moving parts and drawing ----------------
// A bike is drawn as a handful of rigid parts. BikeRig works out where each one is from the snapshot alone; the rider's hands and feet use the same numbers.


static void drawBike(const VehS &o, const View &v, float dist) { bikeArt.draw(o, v, dist); }
// ---- vehicles as things to bump into, stand on and shoot at ----------------------
float bodyTop(int kind, float x);
bool carNear(const Vehicle &c, vec3 p, float r);
static vec3 carVel(const Vehicle &c, vec3 at) { return c.v + cross(c.w, at - c.cg()); }
float carBall(const Vehicle &c, vec3 at, float r, vec3 &n);
float carRay(const Vehicle &c, vec3 o, vec3 d, float best);
float carsRay(vec3 o, vec3 d, float best, int *who = nullptr, int skip = -1);
float carsGround(vec3 p, float yMax, int *who, int skip = -1);

// ---- limp bodies -----------------------------------------------------------------
// The joints of a Skel as Verlet particles held together by the length of the bones, with bending limits for knees, elbows and hips.
// start() from whatever pose the body is in; step() until settled(); then rise() and keep stepping until standing().
struct Ragdoll {
  vec3 p[J_N], q[J_N];
  float L[33] = {}, t = 0, still = 0, slam = 0, upT = -1;
  int skip = -1, over = -1;
  bool on = false, front = false, wet = false;
  vec3 foot;
  float yaw = 0;
  Skel lie;  // slam: hardest knock so far, m/s. skip: a vehicle that is ignored for the first moments. foot, yaw: where he stands up
  static const int (*bones())[2];
  void start(const Skel &k, vec3 v, vec3 spin = {0, 0, 0}, int skipVeh = -1, float dt = 1 / 120.f);
  void hit(vec3 at, vec3 dv, float dt = 1 / 120.f) {
    for (int i = 0; i < J_SOL; i++) q[i] -= dv * (dt * (.25f + .75f * expf(-dot(p[i] - at, p[i] - at) * 9)));
    still = 0;
  }  // a knock at a point: dv is the change of speed right there
  vec3 vel(float dt = 1 / 120.f) const { return ((p[0] - q[0]) + (p[1] - q[1])) * (.5f / dt); }
  bool settled() const { return still > .30f || t > 7; }
  bool standing() const { return upT > 1.30f; }
  void step(float dt);
  void rise();
  Skel raw() const;
  Skel skel(const Look &l) const {
    if (upT < 0) return raw();
    return blendSkel(lie, clipSkel(foot, yaw, front ? CL_UPFRONT : CL_UPBACK, upT + .06f, l), smooth(0, .42f, upT));
  }
};

// The faces that go with the poses, in gameplay/faces.inl
static bool faceSeen(const Skel &k, vec3 eye);
static Expr aliveFace(float t, int id);
static Expr npcFace(const NpcS &n, const Skel &k, const Snap &s, vec3 eye, int lod);
static Expr dexFace(const Snap &s, const Skel &k, vec3 eye);
// ---- the pose of a passer-by, a policeman or anybody else in Snap::npc -----------
Skel npcSkel(const NpcS &n, const Look &l, const Snap &s, float cycle = 0);
