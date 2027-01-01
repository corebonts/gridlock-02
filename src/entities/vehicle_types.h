#pragma once
#include "core/core.h"
#include "entities/characters.h"

// ============================================================================
//  7. VEHICLES (shared types & declarations)
//     Heavy procedural car/bike mesh builders live in src/entities/vehicle_art.cpp.
// ============================================================================

enum VehKind {
  VK_CAB,
  VK_SEDAN,
  VK_COMPACT,
  VK_SPORT,
  VK_MUSCLE,
  VK_SUV,
  VK_LIMO,
  VK_POLICE,
  VK_VAN,
  VK_TRUCK,
  VK_BUS,
  VK_SPORTBIKE,
  VK_CHOPPER,
  VK_SCOOTER,
  VK_BMX,
#define GRIDLOCK_EXT_VEHICLE(id, slug, path) id,
#include "entities/ext/vehicles_registry.inc"
#undef GRIDLOCK_EXT_VEHICLE
  VK_N
};
static constexpr int VK_BASE_N = VK_BMX + 1;
static constexpr int VK_EXT_FIRST = VK_BASE_N;
static_assert(VK_BASE_N == 15, "Built-in vehicle indices must stay fixed for save compatibility");
static_assert(VK_N <= 64, "SaveData wanted bitmask supports up to 64 vehicle kinds");
inline bool isBikeKind(int kind) { return kind >= VK_SPORTBIKE && kind <= VK_BMX; }
inline bool isCarKind(int kind) { return kind >= 0 && kind < VK_N && !isBikeKind(kind); }
enum VehClass { VC_CAR, VC_MOTO, VC_BICYCLE, VC_AIRCRAFT, VC_BOAT };
struct VehSpec {
  const char *name;
  VehClass cls;
  vec3 half;
  float cy;                               // half: length, height, width halves of the body box; cy: height of its middle above the road
  float wheelR, wheelW, axF, axR, track;  // axle positions along x, half track
  float mass, power, vmax, grip, brake, steer, cgY,
      drive;  // kg, kW, m/s, tyre friction, brake g, max steer angle, centre of gravity, share of drive on the front axle
  int seats;
  vec3 seat, door;
  int value;  // seat: driver's hips; door: where a person stands to get in (left side is -z). value in dollars

  // Keep the four replay/part slots. A trike steers on slot 0 and leaves slot 1 unused.
  bool singleFront = false;
  bool hasWheel(int w) const { return !singleFront || w != 1; }
  float axleShare(int w) const { return singleFront && w < 2 ? (w == 0 ? 1.f : 0.f) : .5f; }
  int wheelSide(int w) const { return singleFront && w < 2 ? 0 : (w & 1 ? 1 : -1); }
  vec3 restHub(int w) const { return {w < 2 ? axF : axR, wheelR, wheelSide(w) * track}; }
};
#ifdef GRIDLOCK_TUNE
#define VEH_CONST
#else
#define VEH_CONST const
#endif
extern VEH_CONST VehSpec VEH[VK_N];  // only tune.txt ever writes to it
// The helicopter's two rotors in body axes, and the radius of the big one. Model, drawing and physics share them.
inline constexpr vec3 HELI_MAST{.80f, 3.02f, 0}, HELI_TAIL{-5.16f, 2.02f, -.26f};
inline constexpr float HELI_ROTOR = 5.1f;

struct Dent {
  vec3 d[LN];
};  // stored in a ring so that replays show the exact shape at any moment
struct DentPool {
  static const int N = 6000;
  std::vector<Dent> d;
  int at = 0;
  long puts = 0;
  void init() { d.resize(N); }
  int put(const vec3 *s) {
    int i = at;
    at = (at + 1) % N;
    puts++;
    memcpy(d[i].d, s, sizeof(Dent));
    return i;
  }
};
extern DentPool gDents;

inline vec3 latticeRest(const VehSpec &s, int i, int j, int k) {
  return {lerp(-s.half.x, s.half.x, (float)i / (LX - 1)), s.cy + lerp(-s.half.y, s.half.y, (float)j / (LY - 1)),
          lerp(-s.half.z, s.half.z, (float)k / (LZ - 1))};
}
inline vec3 latticeAt(const VehSpec &s, const vec3 *d, vec3 p) {  // displacement at a point of the undeformed body; the vertex shader does the same
  float x = clampf((p.x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f), y = clampf(((p.y - s.cy) / s.half.y * .5f + .5f) * (LY - 1), 0, LY - 1.001f),
        z = clampf((p.z / s.half.z * .5f + .5f) * (LZ - 1), 0, LZ - 1.001f);
  int i = (int)x, j = (int)y, k = (int)z;
  x -= i;
  y -= j;
  z -= k;
  vec3 o{0, 0, 0};
  for (int c = 0; c < 8; c++) {
    int a = c & 1, b = c >> 1 & 1, e = c >> 2;
    o += d[((i + a) * LY + j + b) * LZ + k + e] * ((a ? x : 1 - x) * (b ? y : 1 - y) * (e ? z : 1 - z));
  }
  return o;
}

// Where a wheel sits. susp is 0 with the wheel hanging, SUSP_REST standing still and 1 at the bump stop; d is the lattice (or null). Physics and drawing both
// use this, so a bent axle looks and steers alike.
inline constexpr float SUSP_REST = .42f;
float suspTravel(int kind);
inline vec3 wheelHub(int kind, int w, float susp, const vec3 *d) {
  const VehSpec &s = VEH[kind];
  vec3 h = s.restHub(w);
  if (d) {
    vec3 b = latticeAt(s, d, h);
    h += vec3{b.x * .8f, b.y * .3f, b.z * .8f};
  }
  h.y += (susp - SUSP_REST) * suspTravel(kind);
  return h;
}
inline void wheelBend(int kind, int w, const vec3 *d, float &toe,
                      float &camber) {  // toe turns the wheel about its upright (positive to the right), camber leans its top towards +z
  const VehSpec &s = VEH[kind];
  vec3 h = s.restHub(w);
  auto z = [&](float x, float y) { return latticeAt(s, d, {h.x + x, h.y + y, h.z}).z; };
  toe = clampf((z(.5f, 0) - z(-.5f, 0)) * .9f, -.32f, .32f);
  camber = clampf((z(0, .5f) - z(0, 0)) * 1.1f, -.42f, .42f);
}

enum VehPart {
  VP_BUMP_F,
  VP_BUMP_R,
  VP_HOOD,
  VP_TRUNK,
  VP_DOOR_FL,
  VP_DOOR_FR,
  VP_DOOR_RL,
  VP_DOOR_RR,
  VP_GLASS_F,
  VP_GLASS_R,
  VP_GLASS_L,
  VP_GLASS_RT,
  VP_WHEEL_FL,
  VP_WHEEL_FR,
  VP_WHEEL_RL,
  VP_WHEEL_RR,
  VP_LAMP_L,
  VP_LAMP_R,
  VP_N
};                                            // *_FL: front, left (-z)
enum VehMode { VM_PARKED, VM_RAIL, VM_SIM };  // asleep at the kerb; placed by the traffic system along a lane; full physics
enum VehLight { VL_HEAD = 1, VL_BRAKE = 2, VL_LEFT = 4, VL_RIGHT = 8, VL_REVERSE = 16, VL_SIREN = 32, VL_HORN = 64, VL_FIRE = 128, VL_TAXI = 256 };
struct VehCtl {
  float thr = 0, brk = 0, steer = 0, lean = 0;
  bool hand = false, horn = false, jump = false;
};  // thr -1..1 (negative reverses), steer -1..1 (positive turns right), lean -1..1 forward/back on two wheels
enum VehMod : uint8_t {
  MOD_TURBO = 1,
  MOD_TIRES = 2,
  MOD_RAM = 4,
  MOD_SUSP = 8
};
enum WheelStyle {
  WS_COVER,
  WS_POLICE,
  WS_FIVE,
  WS_MULTI,
  WS_AERO,
  WS_MUSCLE,
  WS_EXOTIC,
  WS_SIX,
  WS_TRUCK,
  WS_LIMO,
  WS_BUS,
  WS_N
};
inline const char *wheelStyleName(int ws) {
  static const char *names[WS_N] = {
      "HUBCAPS",    "STEELIES",  "FIVE-SPOKE", "MULTI-SPOKE", "AERO TURBINE", "MUSCLE MAG",
      "EXOTIC",     "SIX-SPOKE", "HEAVY DUTY", "WHITEWALL",   "FLEET STEEL"};
  return (ws >= 0 && ws < WS_N) ? names[ws] : "STOCK";
}
inline uint16_t packRideMod(uint8_t modBits, int8_t wheelStyle) {
  int enc = (wheelStyle >= 0 && wheelStyle < WS_N) ? (int)wheelStyle + 1 : 0;
  return (uint16_t)((modBits & 0x0fu) | ((uint16_t)(enc & 0xff) << 8));
}
inline uint8_t unpackModBits(uint16_t packed) { return (uint8_t)(packed & 0x0fu); }
inline int8_t unpackWheelStyle(uint16_t packed) {
  int ws = ((packed >> 8) & 0xff) - 1;
  return (ws >= 0 && ws < WS_N) ? (int8_t)ws : (int8_t)-1;
}
inline constexpr float CUSTOM_WHEEL_REF_R = 0.35f, CUSTOM_WHEEL_REF_W = 0.24f;

enum DriverKind { DR_NONE = -1, DR_PLAYER = 0, DR_CIVIL = 1, DR_COP = 2, DR_RACER = 3, DR_GANG = 4 };
enum DeadPose : uint8_t {
  DP_NONE = 0,
  DP_WINDOW = 1,       // slumped sideways against the door/glass (inside cabin)
  DP_WHEEL = 2,        // pitched forward onto the steering wheel (driver only; triggers horn)
  DP_BACK = 3,         // slumped back against the headrest, chin up, hands in lap
  DP_CONSOLE = 4,      // collapsed inward across center console / toward middle of cab
  DP_WINDOW_HANG = 5,  // draped half-out over the broken side window sill, arm dangling outside
  DP_DOOR_OUT = 6,     // door swings open, body leans out and tumbles onto the road as ragdoll
  DP_WINDOW_OUT = 7,   // pitches head/shoulders out through the broken side window onto the road
};
struct Vehicle {  // PARKED and RAIL cars turn into SIM ones when something hits them, and a driverless SIM car that has come to rest goes back to PARKED
  float pitch = 0, bank = 0, cooldown = 0, abandonT = 0;
  int stand = -1;
  bool airborne = false, port = false, abandoned = false;
  bool on = false;
  int kind = 0, id = 0;
  VehMode mode = VM_PARKED;
  uint32_t gen = 0;
  vec3 p, v, w;
  quat q;
  VehCtl in;
  vec3 col{.5f, .1f, .1f};  // p: the point on the road under the middle of the body box; q turns body axes (+x nose, +y up, +z right) into the world; v, w:
                            // velocity and spin of the centre of mass, world frame
  float steer = 0, rpm = 900, thr = 0, spin[4] = {}, susp[4] = {SUSP_REST, SUSP_REST, SUSP_REST, SUSP_REST}, slip[4] = {};
  bool contact[4] = {};
  bool handSlide = false;  // player handbrake slide, until the rear axle grips again
  int gear = 1;
  float lean = 0;  // spin: wheel angle in radians; susp: 0 hanging .. 1 bottomed out
  float health = 1, fuel = 1, burn = 0, hitT = 9;
  uint32_t broken = 0, loose = 0;
  int lights = 0;
  bool engine = false, siren = false, wrecked = false, locked = false, stolen = false, mission = false,
       law = false;  // broken: bit per VehPart gone; loose: hanging on; law: police livery & lightbar on SUV/van
  vec3 d[LN], dv[LN], set[LN];
  bool soft = false;
  int dent = -1;
  long dentAt = 0;
  int driver = -1;
  uint16_t dead = 0;       // bit per seat: whoever sat there was shot and slumps in it still (gameplay/occupants.inl)
  int8_t deadKind = 1;     // the DriverKind of the one who was shot at the wheel
  int8_t mate = -1;        // somebody beside the driver: 0 no, 1 yes, -1 as the kind of car has it
  uint8_t wound[16] = {};  // per seat, 100 is the end
  uint8_t deadPose[2] = {};   // DeadPose for front seats (0 driver, 1 passenger)
  uint8_t deadFlags[2] = {};  // per-seat one-shot flags (bit 0: horn/door/shatter triggered)
  float deadT[2] = {};        // seconds elapsed since front seat occupant died
  float deadThr = 0, deadSteer = 0, deadDriveT = 0;  // involuntary pedal/steering drift after driver shot
  int lane = -1;
  float laneS = 0, door = 0;
  float idle = 0;  // driver: -1 nobody, 0 the player, else a DriverKind; set: how far each node has bent for good; dent: newest shape in gDents, -1 when
                   // undamaged; door: driver's door, 0 shut .. 1 wide open, below 0 the same on the passenger side; idle: seconds at rest
  float wv[4] = {}, toe[4] = {}, hitV = 0, crushT = 0, shiftT = 0, flipT = 0, fireT = 0, wetT = 0, sndT[3] = {}, exh = 0;
  vec3 mark[4];
  int marking = 0, blame = DR_NONE;
  uint8_t pin[LN] = {};  // wv: wheel spin, rad/s; toe: bent axles; hitV: closing speed of the last hit and hitT the seconds since; fireT: seconds in flames;
                         // pin: nodes something is pressing on this tick; blame: the kind of driver who last hurt it
  float boil = 0,
        stuck = 0;  // boil: seconds of steam left in a burst radiator, below 0 once it is empty; stuck: seconds a horn goes on by itself after a crash
  uint8_t modBits = 0, boughtMods = 0;
  int8_t wheelStyle = -1;
  const VehSpec &s() const { return VEH[kind]; }
  bool isPolice() const { return kind == VK_POLICE || law; }
  const char *displayName() const { return law ? (kind == VK_VAN ? "Police Van" : "Police SUV") : s().name; }
  vec3 dir(vec3 a) const { return qrot(q, a); }
  vec3 at(vec3 a) const { return p + qrot(q, a); }
  vec3 fwd() const { return qrot(q, {1, 0, 0}); }
  vec3 up() const { return qrot(q, {0, 1, 0}); }
  vec3 right() const { return qrot(q, {0, 0, 1}); }
  vec3 local(vec3 a) const { return qrot(qconj(q), a - p); }
  float yaw() const {
    vec3 f = fwd();
    return atan2f(f.z, f.x);
  }
  float speed() const { return dot(v, fwd()); }
  vec3 cg() const { return at({0, s().cgY, 0}); }
};
inline constexpr int VEH_MAX = 200, PED_HERO = 1000;

struct VehS {
  vec3 p;
  quat q;
  vec3 col;
  float steer = 0, spinF = 0, spinR = 0, susp[4] = {}, lean = 0, rpm = 0, burn = 0, slide = 0, door = 0,
        ex[10] = {};  // burn: 0 clean .. 1 burnt out (flames show while VL_FIRE is lit); slide: tyres sliding, 0..1
  float thr = 0;
  int8_t gear = 0;
  bool engine = false;  // for the ears: thr -1..1, gear -1 when the car runs on rails and has none
  int16_t kind = -1, dent = -1, pose = 0;
  uint32_t gen = 0, broken = 0, loose = 0;
  int lights = 0;
  int8_t driver = -1, deadKind = 1, mate = -1;
  uint16_t dead = 0;
  uint8_t deadPose[2] = {};
  uint8_t deadT[2] = {};  // 0..255 -> 0..1.0 s collapse progress for front seats
  uint8_t modBits = 0;
  int8_t wheelStyle = -1;
  bool law = false;
  bool isPolice() const { return kind == VK_POLICE || law; }
};
struct DebS {
  vec3 p;
  quat q;
  int16_t mesh = -1, dent = -1;
  vec3 col;
};  // a flying piece: mesh >= 0 is a PropKind, 100 + kind * VP_N + part is a car part. p, q place the mesh as it is modelled: a prop by its foot, a car part in
    // the body frame of its car. dent: the shape a car part was torn off in, for inst()
inline constexpr int DEB_N = 40;

enum CarLit {
  LT_HEAD_L,
  LT_HEAD_R,
  LT_TAIL,
  LT_BRAKE,
  LT_IND_L,
  LT_IND_R,
  LT_REV,
  LT_ROOF,
  LT_RED,
  LT_BLUE,
  LT_N
};                 // meshes that glow, drawn over the lamps while they are on

struct CarArt {
  static const int CREW = 7;  // seated stand-ins: six civilians and a police officer
  struct Lod {
    GpuMesh whole, glass, body, part[VP_N], pane[VP_N], dpane[4];
  };  // whole and glass: everything in one piece, for cars that are still in one piece
  struct Husk {
    GpuMesh body, guts, wheel, part[VP_N];
  } husk[VK_N];  // burnt out: bare, rusting metal and ash
  Lod lod[VK_N][2];
  GpuMesh far[VK_N], mids[VK_N], guts[VK_N], lit[VK_N][LT_N], wheel[VK_N][3][3], customWheel[WS_N][3], helm, plate[CarSigns::PLATES], livery[VK_N][4], crack[VK_N][8], shard[VK_N][8],
      sitter[2][CREW], crew;
  Mesh shape[VK_N];
  vec3 pivot[VK_N][VP_N], mid[VK_N][VP_N], size[VK_N][VP_N];
  struct Info {
    vec3 helm, head, tail;
    float helmR, helmTilt, floorY, roofY;
    mat4 plate[2];
    int plateOn[2];
  } info[VK_N];
  int wheels[VK_N] = {};
  static void wheelsFor(int k, std::vector<int> &w);
  void init(const std::function<void()> &pump = nullptr);
  static Mesh printed(Mesh a, bool across, vec4 uv);
  static Mesh burnt(Mesh a, bool plane = false);
  static Mesh road(Mesh a, float r);
  static Skel sit(const Info &f, vec3 hip, float steer, bool ride);
  static Look crewLook(uint32_t gen, int driver);
  static vec3 hub(int k, int i, float susp);
};
extern CarArt carArt;

enum BikePart {
  BP_BODY,
  BP_BARS,
  BP_LEGS,
  BP_ARM,
  BP_WHEEL_F,
  BP_WHEEL_R,
  BP_CRANK,
  BP_PEDAL,
  BP_STAND,
  BP_HEADLAMP,
  BP_TAILLAMP,
  BP_N
};  // LEGS: the half of the fork that slides with the front wheel. ARM: the rear swingarm
enum BikeX {
  BX_BARS,
  BX_WHIP,
  BX_CRANK,
  BX_TABLE,
  BX_POSE,
  BX_CROUCH,
  BX_RISE,
  BX_BACK,
  BX_TUCK,
  BX_KICK,
  BX_N
};  // VehS::ex. BARS, WHIP, CRANK: extra bar, frame and crank angles. TABLE: bike laid flat, -1..1. POSE: how far into pose VehS::pose. CROUCH, RISE (off the
    // seat), BACK (hips over the rear wheel), TUCK, KICK (stand down): 0..1
inline constexpr float BIKE_SAG = .34f;  // share of the suspension used up by standing still

// Fixed points of each bike in its own frame, metres. head and rake give the steering axis; grip and foot are the right-hand ones, straight ahead.
struct BikeGeo {
  vec3 head;
  float rake;
  vec3 grip, foot, pivot, bb;
  float crankR, susF, susR;
};
extern const BikeGeo BIKE[4];
inline int bikeIdx(int kind) { return kind >= VK_SPORTBIKE && kind <= VK_BMX ? kind - VK_SPORTBIKE : 0; }

struct BikeFrame {  // a rigid placement; at() takes points of the straight, unladen bike
  vec3 p;
  quat q;
  vec3 at(vec3 a) const { return p + qrot(q, a); }
  vec3 dir(vec3 a) const { return qrot(q, a); }
  BikeFrame turn(vec3 c, quat r) const {
    quat n = qmul(q, r);
    return {p + qrot(q, c) - qrot(n, c), n};
  }
  BikeFrame shift(vec3 d) const { return {p + qrot(q, d), q}; }
  mat4 mat() const { return mTrans(p) * mQuat(q); }
};
struct BikeRig {
  const BikeGeo *g;
  const VehSpec *s;
  vec3 axis;
  BikeFrame base, body, bars, legs, arm, wheelF, wheelR, crank;  // axis: steering axis, pointing up; base: the bike without tail whips
  explicit BikeRig(const VehS &o) {
    g = &BIKE[bikeIdx(o.kind)];
    s = &VEH[o.kind];
    const vec3 Z{0, 0, 1}, X{1, 0, 0};
    axis = {-sinf(g->rake), cosf(g->rake), 0};
    base = {o.p, o.q};
    if (o.ex[BX_KICK] > 0) base = base.turn({0, 0, 0}, qaxis(X, -.19f * o.ex[BX_KICK]));
    if (float t = o.ex[BX_TABLE]; t != 0) base = base.turn({.05f, .80f, 0}, qmul(qaxis({0, 1, 0}, .35f * t), qaxis(X, 1.25f * t)));
    body = base.turn(g->head, qaxis(axis, o.ex[BX_WHIP]));
    bars = base.turn(g->head, qaxis(axis, -(o.steer + o.ex[BX_BARS])));
    legs = bars.shift(axis * ((o.susp[0] - BIKE_SAG) * g->susF));
    vec3 af{s->axF, s->wheelR, 0}, ar{s->axR, s->wheelR, 0};
    wheelF = legs.turn(af, qaxis(Z, -fmodf(o.spinF, TAU)));
    arm = body.turn(g->pivot, qaxis(Z, -(o.susp[2] - BIKE_SAG) * g->susR / std::max(.2f, g->pivot.x - s->axR)));
    wheelR = arm.turn(ar, qaxis(Z, -fmodf(o.spinR, TAU)));
    crank = body.turn(g->bb, qaxis(Z, -o.ex[BX_CRANK]));
  }
  vec3 grip(int right) const {
    vec3 a = g->grip;
    if (!right) a.z = -a.z;
    return bars.at(a);
  }
  vec3 pedal(int right) const {
    return crank.at(g->bb + vec3{right ? g->crankR : -g->crankR, 0, right ? .135f : -.135f});
  }  // where the ball of the foot goes on the BMX
  vec3 foot(int right) const {
    if (g->crankR > 0) return pedal(right);
    vec3 a = g->foot;
    if (!right) a.z = -a.z;
    return body.at(a);
  }
};

struct BikeKit {  // mesh helpers. q: 2 close up, 1 across the street, 0 far off
  MB m;
  int q;
  BikeKit(Mesh *o, int lod) : m(o), q(lod) {}
  int n(int hi) const { return q == 2 ? hi : q ? std::max(5, hi / 2) : std::max(4, hi / 4); }
  void st(unsigned c, Mat t = M_PLAIN, float r = .5f, float p = 0) { m.st = S(c, t, r, 0, p); }
  void chrome() { st(0xdfe3e6, M_METAL, .14f, 1); }
  void steel() { st(0xa9aeb2, M_METAL, .34f, .85f); }
  void dark() { st(0x2b2d31, M_METAL, .42f, .35f); }
  void rubber() { st(0x17171a, M_RUBBER, .85f); }
  void plastic() { st(0x18181b, M_PLAIN, .48f); }
  void paint(float k = 1) { m.st = S(vec3{k, k, k}, M_CARPAINT, .28f); }

  void rev(vec3 c, const std::vector<vec2> &pr, int seg);
  void pipe(const std::vector<vec3> &p, float r0, float r1, int seg, int sub = 5, bool caps = true);
  void bar(vec3 a, vec3 b, float r, int seg = 8);
  void hull(const std::vector<vec4> &r, int seg, float pw = .8f, float z = 0);
  void decal(const std::vector<vec4> &r, float pw, vec2 rear, vec2 front, float h, vec4 uv, bool flip = false);
  template <class F>
  void skin(int nu, int nv, F P, bool inside = true) {
    Finish out = m.st;
    nu = n(nu);
    nv = n(nv);
    for (int side = 0; side < (inside && q ? 2 : 1); side++) {
      if (side) m.st = S(0x141416, M_PLAIN, .8f);
      uint32_t base = (uint32_t)m.out->v.size();
      const float e = .01f;
      for (int j = 0; j <= nv; j++)
        for (int i = 0; i <= nu; i++) {
          float u = (float)i / nu, v = (float)j / nv;
          vec3 p = P(u, v), du = P(std::min(1.f, u + e), v) - P(std::max(0.f, u - e), v), dv = P(u, std::min(1.f, v + e)) - P(u, std::max(0.f, v - e)),
               nn = norm(cross(du, dv));
          if (side) {
            nn = -nn;
            p += nn * .004f;
          }
          m.vert(p, nn, {p.x, p.y});
        }
      for (int j = 0; j < nv; j++)
        for (int i = 0; i < nu; i++) {
          uint32_t v = base + j * (nu + 1) + i;
          m.tri(v, v + 1, v + nu + 2);
          m.tri(v, v + nu + 2, v + nu + 1);
        }
    }
    m.st = out;
  }
  void rbox(vec3 c, vec3 h, float r, float pitch = 0);
  void bolt(vec3 c, float s, float r = .006f);
  void sticker(vec3 a, vec3 r, vec3 u, vec4 uv, vec3 tint = {1, 1, 1});
  void tyre(vec3 c, float r, float hw, float rim, bool wall = false);
  void rimRing(vec3 c, float r, float hw);
  void disc(vec3 c, float r, float r0, unsigned carrier);
  void cast(vec3 c, float r, float hw, unsigned col, int spokes);
  void wire(vec3 c, float r, float hw, int spokes, float hub, float hubW);
  void chain(vec3 a, float ra, vec3 b, float rb, float z);
  void sprocket(vec3 c, float r, int teeth, unsigned col);
  void lever(vec3 g, float s, float rx);
  void mirror(vec3 a, vec3 c, float w, float h, bool round);
  void blinker(vec3 a, vec3 c);
  void plate(vec3 c, float tilt);
  static vec4 tPlate, tShuriken, t900, tNight, tCiao, tBmx, tRace, tFlame;
};

void paintBikesImpl();

struct BikeArt {
  GpuMesh part[4][BP_N][3];
  int verts[4][3] = {};
  void init();
  static void sport(BikeKit *k);
  static void chopper(BikeKit *k);
  static void scooter(BikeKit *k);
  static void bmx(BikeKit *k);
  void draw(const VehS &o, const View &v, float dist);
};
extern BikeArt bikeArt;

#include "entities/ext/veh_ext_api.h"
