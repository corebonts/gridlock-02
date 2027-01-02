// ============================================================================
//  14. THE PLAYER
//     On foot, in the water, climbing, fighting, getting into and out of
//     things, being knocked over. Owns every mode except skating itself, and
//     every change from one mode to another.
// ============================================================================

static void launchRocket(vec3 p, vec3 d);

static Look crewOf(const Vehicle &c) {
  if (c.s().cls == VC_CAR) return CarArt::crewLook(c.gen, c.driver);
  VehS o;
  o.gen = c.gen;
  o.kind = (int16_t)c.kind;
  o.driver = (int8_t)c.driver;
  o.col = c.col;
  return driverLook(o);
}  // the person seen at the controls, for when he is pulled out
struct Player {
  // ---- state ----
  enum Act { A_MOVE, A_AIR, A_LAND, A_ROLL, A_CLIMB, A_VAULT, A_FENCE, A_HIT, A_SIT, A_GOLF };
  enum Stage { S_WALK, S_SMASH, S_OPEN, S_PULL, S_IN, S_OUT };
  struct Ledge {
    vec3 edge, n, land;
    float h = 0;
    int car = -1;
    bool over = false;
  };
  Look look = skaterLook();
  Skel sk, loc, from;
  float mixT = 1, mixD = 0;
  Rng r{5150};  // sk: this tick's body; loc: the same in the frame of the player; from: what we are blending away from
  Act act = A_MOVE;
  const Clip *clip = nullptr;
  float clock = 0, actT = 0, actD = 0, sinceMode = 0, deckBuf = 0, shake = 0, phase = 0, vy = 0, visY = 0, lean = 0, acc = 0, idleT = 0, footL = 0, footR = 0,
        airT = 0, airTop = 0, windedT = 0, aimW = 0, kick = 0, fireT = 0, holdT = 0, flashT = 0, fadeT = 0, dip = 0, heldT = 0, poleT = 0, poleS = 0;
  vec3 hv, heldP;
  bool ground = true, queued = false, struck = false, board = true, sneaking = false;
  int combo = 0, idleClip = -1, plat = -1;
  uint32_t platGen = 0;
  vec3 platP, slope{0, 1, 0};
  Ledge lg;
  vec3 climb0;
  Ragdoll rag;
  int ignoreCar = -1;
  float ignoreT = 0;
  Stage stage = S_WALK;
  int target = -1;
  float stT = 0, side = 1, wire = 0, sitD = .48f, hornEmitT = 0;
  vec3 st0;
  bool jacked = false;
  uint8_t deadCarPose = 0;
  VehMode oldMode = VM_PARKED;
  static const int ALARM_N = 4, ALARM_LIGHTS = VL_LEFT | VL_RIGHT | VL_HORN;
  struct Alarm {
    int id = -1;
    uint32_t gen = 0;
    float t = 0;  // seconds left
  } alarms[ALARM_N];
  int nearVeh = -1;  // nearVeh: something he could get into from here, for the HUD. sitD: how long climbing in takes
  int lockNpc = -1, lockCar = -1;
  bool lockHeli = false;
  vec3 aimDir{1, 0, 0}, aimAt, camEye;
  bool aiming = false, lookBack = false;
  // The rifle's scope: 0 down, 1 near, 2 far. While it is up the camera is his eye, and there is no locking on.
  static constexpr float SCOPE_FOV[3] = {1.05f, .27f, .108f}, RIFLE_RANGE = 300;
  int scope = 0, hitNpc = -1;  // hitNpc: whom the last bullet() met, or -1
  bool scopeStays = false;     // raised without holding the aim button: it stays up until it is switched off
  vec3 scopeAt;                // what he was aiming at when he raised it
  void zoom(bool held);
  bool inScope(vec3 p, float r) const;
  void scopeView() const;
  GpuMesh gun[WP_N], clubs[CLUB_KINDS], glideWing;
  float glideT = 0, glideOpen = 0, glideBank = 0, glidePitch = 0, glideSpeed = 0;
  bool glidePopped = false;
  float turn = 0,
        mouseT = 0;  // aimAt: the point being aimed at; camEye: written by the camera; turn: aiming with the keys alone, left and right turn the camera

  static float axis(const Input &in, Key a, Key b);
  vec3 base() const { return hero.p + vec3{0, visY, 0}; }
  Skel world(const Skel &l) const { return moved(l, {0, 0, 0}, 0, base() + slide, hero.yaw); }
  void blend(float d);
  vec3 slide;  // where the body is still seen, relative to where he is
  void shift(vec3 p) {
    slide += hero.p - p;
    hero.p = p;
  }  // elsewhere at once, but the body is seen to slide there
  void go(Act a, float d = 0, float b = .12f);
  void mode(PMode m);

  void place(vec3 p, float yaw);
  void toFoot(vec3 p, float yaw);
  void toBoard();
  void sit(vec3 seat, float yaw);  // on a bench, seat: its top. He stays until he is told to go somewhere
  void standUp();
  // Over a golf ball, or swinging at it, until golfDone(); who calls it says where he stands and how far the swing is, see golfBody().
  void golf(vec3 p, float yaw, ClubKind club, float s, float size);
  void golfDone();
  ClubKind golfClub = CLUB_IRON;
  float golfS = 0, golfSize = 1;
  vec3 golfShaft{0, -1, 0};
  void leaveBoard();
  void enter(int i);
  void takeWheel();
  void exit() {
    if (hero.veh >= 0) beginExit();
  }
  void thrown(vec3 v, vec3 spin = {0, 0, 0}, int skip = -1);

  // ---- the world around a standing man ----
  static float floorAt(vec3 p, float yMax) { return std::max(W.ground(p.x, p.z, yMax).y, carsGround(p, yMax, nullptr)); }
  static bool roomAt(vec3 p, int skip = -1);
  static vec3 freeNear(vec3 p, float yMax);
  float cast(vec3 o, vec3 d, float best, int *sol, int *car) const;
  // Looks for the top edge of whatever stands in the way: reach metres ahead, no higher than hi above the feet. Fences have holes for the toes and may be
  // higher.
  static bool fence(int sol) {
    return sol >= 0 && W.sol[sol].thin && std::min(W.sol[sol].hx, W.sol[sol].hz) < .1f && std::max(W.sol[sol].hx, W.sol[sol].hz) > 1;
  }
  bool findLedge(vec3 d, float reach, float hi, Ledge &o) const;
  // Up to TALL he gets his hands on the edge straight away; higher things are scrambled up first. Returns how far the pull over the edge is, and in k the
  // scramble, 1 when that is done.
  static constexpr float TALL = 2.6f, SCR = .40f;
  float climbT(float &k) const;
  void startClimb(const Ledge &l);
  void climbing(float dt);

  void fall();
  void landed(float imp);
  bool meetCars();
  void walkOn(float dt);
  void steerBody(vec3 want, float top, float dt, bool strafe);
  vec3 wish(const Input &in) const;
  void onFoot(const Input &in, float dt);
  const Clip &idler() const {
    static const Clip *c[] = {&CL_STRETCH, &CL_WATCH, &CL_SHAKE};
    return *c[idleClip];
  }
  void step_(float v);

  void swim0();
  void swimming(const Input &in, float dt);
  bool climbOut(vec3 d);

  // ---- fists, bat and guns ----
  float lungeV = 0, stow = 0, stowT = 0;  // stow: the board is under his arm at 0 and on his back at 1
  vec3 chestOf(int i) const;
  bool gunOut() const { return hero.weapon >= WP_PISTOL; }
  bool twoHandGun() const { return hero.weapon == WP_SMG || hero.weapon == WP_LAUNCHER || hero.weapon == WP_RIFLE; }
  bool pick(vec3 o, vec3 d, float range, float cone, int &npc, int &car) const;
  vec3 muzzle() const;
  void arms(const Input &in, float dt);
  float clipHit = 0;
  void swing(bool leg);
  void blow();
  void shoot();

  void softSpot(int i, vec3 at, vec3 d);

  float bullet(vec3 o, vec3 d, float range, float dmg, int by, int self);

  // ---- getting in and out ----
  vec3 stallP;
  float stallT = 0;
  bool swapped = false;  // where he last made headway on his way to a door
  static bool twoWheels(const Vehicle &c) { return isBikeKind(c.kind); }
  static bool openCab(const Vehicle &c) { return twoWheels(c) || (c.kind >= VK_EXT_FIRST && vehMeta(c.kind).openCab); }
  float homeSide(const Vehicle &c) const { return c.s().door.z < 0 ? -1.f : 1.f; }
  vec3 doorLocal(const Vehicle &c, float sd) const {
    const VehSpec &s = c.s();
    return twoWheels(c) ? vec3{s.seat.x + .05f, 0, sd * (s.half.z * .5f + .42f)} : vec3{s.door.x - .42f, 0, sd * (s.half.z + .34f)};
  }
  vec3 doorSpot(const Vehicle &c, float sd) const;
  int canEnter() const;
  void beginEnter(int i);
  void stopEnter();
  void giveUp();
  static Skel headFirst(Skel k, vec3 right);
  Skel seated(const Vehicle &c, const Look &look) const;
  static PoseKey mirrored(PoseKey k);
  vec3 handle(const Vehicle &c, float open) const;
  Skel ducking(const Vehicle &c, float yaw) const;
  void entering(const Input &in, float dt);
  void emptyOut(const Vehicle &c, float sd);
  void stopEnterOf(int i) {
    target = i;
    stopEnter();
  }
  float exitSide(const Vehicle &c) const;
  void beginExit();
  void leaving();
  float closeT = 0;
  int closing = -1;
  void bailOut();

  void driving(const Input &in, float dt);

  bool canDeployGlide() const;
  void deployGlide();
  void bailAircraft(int idx);
  void gliding(const Input &in, float dt);

  void limp(const Input &in, float dt);
  // The end of the road: hospital or police station.
  struct Refuge {
    vec3 p;
    float yaw;
    const char *name;
    vec3 wall;
    float faceYaw;
    bool portal;
    vec3 cruiser;
    float cruiserYaw;
  };
  static constexpr int REFUGE_N = 4;
  static const Refuge *refuges(bool law);
  static const Refuge &refuge(vec3 p, bool law);
  float black() const { return fadeT; }  // 0 clear .. 1 black, for the camera
  static void cleanSlate();
  void ending(float dt);
  static Vehicle *alarmCar(const Alarm &a);
  static void stopAlarm(Alarm &a) {
    if (Vehicle *c = alarmCar(a)) c->lights &= ~ALARM_LIGHTS;
    a = Alarm();
  }
  void startAlarm(int car, float seconds);
  void alarmLights() const;
  void stepAlarms(float dt);
  void events();
  void aboard(const Input &in);
  void offBail();

  void step(const Input &in, float dt);

  BodyIn standing(float dt);
  BodyIn swimmer() const;
  BodyIn glider() const;
  void pose(float dt);
  Skel doorway(const Vehicle &c) const;
  void hold(BodyIn &b) const;
  // Where the carried skateboard is: under the arm, or across the back when both hands are busy.
  mutable bool put = false;  // the board is with the car or strapped to the bike, and stays there when he is thrown off
  bool carried(vec3 &p, quat &q) const;

  void makeGuns();
  void drawItem(const Skel &k, int item, vec3 aim = {0, 0, 0});
  static constexpr int ITEM_CLUB = 8;  // Snap::item from here on: a golf club, a ClubKind; aim is the way its shaft points
  void makeClubs();
  void drawClub(const Skel &k, ClubKind club, vec3 shaft);
  void makeGlideWing();
  void drawGlide(MB &b, const Snap &s);
  void draw(MB &b, const Snap &s, const View &v);
  void sight(const View &v, float a = 1) const;
  void write(Snap &s) const;
};
SHARED Player player;
// How people on foot are seen by a driver (police and gangsters act in police.cpp)
static float pilotRisk(int slot, vec3 &p, vec3 &v) {
  if (slot > NPC_ALL) return -1;
  if (slot == NPC_ALL) {
    if (hero.mode != PM_FOOT && hero.mode != PM_BOARD && hero.mode != PM_RAGDOLL) return 0;
    p = hero.p;
    v = hero.v;
    return .45f;
  }
  const auto &n = life.npc[slot];
  if (!n.on) return 0;
  p = n.p;
  v = n.rag >= 0 ? vec3{0, 0, 0} : n.v;
  return n.rag >= 0 ? .7f : .32f;
}
// ---- pose the board and the body from the simulation state ----
// Extra state that only the picture depends on; the physics never reads it.
SHARED struct Rig {
  float vel[P_N] = {};
  vec3 plant, bodyV;
  bool down = false, cycled = false;
  float lastPush = -1, indy = 0, method = 0, twirl = 0;
} rig;
// ---- the harbour in motion ---------------------------------------------------
// River traffic, buoys, gulls and the lights of the crossing. Everything here is a function of gTime and gEnv alone, so a replay shows it as it was.
struct Harbor {
  enum { RING, FERRY, TUG, BARGE, TANKER, BUOY_R, BUOY_G, N };
  GpuMesh mesh[N];
  bool built = false;
  struct Run {
    int mesh;
    float x, z0, v, L, B;
  };  // v: metres a second along +z
  static constexpr int RUN_N = 6;
  static const Run *runs();
  int hullSol[RUN_N] = {-1, -1, -1, -1, -1, -1};
  int cabinSol[RUN_N] = {-1, -1, -1, -1, -1, -1};
  int bargeSol = -1;
  void step();
  void build();
  static void bulb(MB &b, vec3 p, vec3 eye, vec3 c, float r, float e);
  void wake(MB &b, vec3 p, float dir, float B, float v);
  void gulls(MB &b, vec3 eye);
  void draw(MB &b, const View &v);
};
SHARED Harbor harbor;

// Real, stealable vehicles left standing in the lots, yards and stunt spots across the river and along the piers; the traffic system only parks at kerbs.
struct Lots {
  struct Spot {
    int kind;
    float x, z, y, yaw, step;
  };  // y: highest ground to stand on. step: spacing of the stalls tried along x when the first is taken
  struct Held {
    int car = -1;
    uint32_t gen = 0;
    bool gone = false;
  };
  std::vector<Spot> spot;
  std::vector<Held> held;
  int tick = 0;
  void init();
  bool place(const Spot &s, vec3 &p) const;
  void step(vec3 c);
};
SHARED Lots lots;
