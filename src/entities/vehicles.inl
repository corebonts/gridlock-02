#include "entities/vehicle_types.h"

static void paintBikes() { paintBikesImpl(); }

static Skel driverSkel(const VehS &o) {
  Skel k = CarArt::sit(carArt.info[o.kind], VEH[o.kind].seat, o.steer * 3, false);
  vec3 push{0, 0, 0};
  if (o.dent >= 0) push = latticeAt(VEH[o.kind], gDents.d[o.dent].d, VEH[o.kind].seat);
  for (auto &j : k.j) j = o.p + qrot(o.q, j + push);
  return k;
}

struct Snap;
struct Garage {
  Vehicle v[VEH_MAX];
  Rng r{808};
  uint32_t gens = 0;
  void init(const std::function<void()> &pump = nullptr) {
    gDents.init();
    for (int i = 0; i < VEH_MAX; i++) v[i].id = i;
    carArt.init(pump);
  }
  int spawn(int kind, vec3 p, float yaw, VehMode m = VM_PARKED, vec3 col = {-1, 0, 0}) {  // returns the index, or -1 when the pool is full
    for (int i = 0; i < VEH_MAX; i++)
      if (!v[i].on) {
        Vehicle n;
        n.on = true;
        n.id = i;
        n.kind = kind;
        n.gen = ++gens;
        n.p = p;
        n.q = qaxis({0, 1, 0}, -yaw);
        n.mode = m;
        n.col = col.x < 0 ? paintFor(kind) : col;
        n.engine = m != VM_PARKED;
        v[i] = n;
        return i;
      }
    return -1;
  }
  void remove(int i) {
    if (i >= 0) v[i].on = false;
  }
  vec3 paintFor(int kind) {
    static const unsigned c[] = {0x23402f, 0xa9aeb2, 0x1b2436, 0xd8d6cc, 0x15161a, 0x7a1f24, 0x3c5a7a, 0x8a7a5a, 0x4a2a4a, 0x2a5a6a},
                          hot[] = {0xd8201a, 0xf2b01a, 0x1a4fd8, 0x101214, 0xf0f0ec, 0xf0641a, 0x1a9a4a};
    if (kind >= VK_EXT_FIRST) {
      const VehExtMeta &m = vehMeta(kind);
      if (m.paintMode == PAINT_FIXED) return rgb(m.fixedColors[r.i(std::max(1, m.fixedColorCount))]);
      if (m.paintMode == PAINT_HOT) return rgb(hot[r.i(7)]);
      return rgb(c[r.i(10)]);
    }
    if (kind == VK_CAB) return rgb(0xf2b21a);
    if (kind == VK_POLICE || kind == VK_BUS) return rgb(0xeef0f2);
    if (kind == VK_LIMO) return rgb(0x0c0d10);
    if (kind == VK_SPORT || kind == VK_MUSCLE || isBikeKind(kind)) return rgb(hot[r.i(7)]);
    return rgb(c[r.i(10)]);
  }
  int nearest(vec3 p, float maxD, const std::function<bool(const Vehicle &)> &ok = nullptr) const {  // by the distance to the body box
    int b = -1;
    float bd = maxD;
    for (auto &c : v)
      if (c.on && (!ok || ok(c))) {
        vec3 l = c.local(p), h = c.s().half;
        float d = len(vec3{std::max(0.f, fabsf(l.x) - h.x), std::max(0.f, fabsf(l.y - c.s().cy) - h.y), std::max(0.f, fabsf(l.z) - h.z)});
        if (d < bd) {
          bd = d;
          b = c.id;
        }
      }
    return b;
  }
  void step(float dt);
  void write(Snap &s) const;
  void solve(float dt);
  void people(float dt);
  void blast(vec3 at, int i, int by, float power = 1.f, bool destruct = true);
  void explode(int i, int by = -1);
  void hurt(int i, vec3 p, vec3 dir, float amount, int by = -1);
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
struct Snap {
  PlayerOutfit outfit;
  float t = 0, hour = 17;
  Skel sk;
  vec3 boardP;
  quat boardQ;
  vec3 pos, vel, up{0, 1, 0};
  float heading = 0, shake = 0;
  int flags = 0, mode = PM_BOARD, veh = -1, item = 0;
  vec3 aim, glide;  // item: what is in the player's hand (a Weapon), + 16 while the muzzle flashes; aim: where he points a gun, 0 when he does not; glide: {open, bank, pitch}
  NpcS npc[NPC_ALL];
  BirdS bird[BIRD_N];
  VehS veh_[VEH_MAX];
  DebS deb[DEB_N];
  RagS rag[RAG_ALL];
  FarS far[FAR_N];
  LawS law;
};
static float lerpAng(float a, float b, float t) { return a + wrapPi(b - a) * t; }
static void mixSnap(Snap &o, const Snap &a, const Snap &b, float t) {
  const Snap &n = t < .5f ? a : b;
  float jump = len(a.pos - b.pos) > 6 ? 1.f : t;
  o.t = lerp(a.t, b.t, t);
  o.hour = n.hour;
  for (int i = 0; i < J_N; i++) o.sk.j[i] = lerp(a.sk.j[i], b.sk.j[i], jump);
  o.boardP = lerp(a.boardP, b.boardP, jump);
  o.boardQ = qlerp(a.boardQ, b.boardQ, t);
  o.pos = lerp(a.pos, b.pos, jump);
  o.vel = lerp(a.vel, b.vel, t);
  o.up = norm(lerp(a.up, b.up, t));
  o.heading = lerpAng(a.heading, b.heading, t);
  o.shake = lerp(a.shake, b.shake, t);
  o.outfit = n.outfit;
  o.flags = n.flags;
  o.mode = n.mode;
  o.veh = n.veh;
  o.item = n.item;
  o.aim = lerp(a.aim, b.aim, t);
  o.glide = lerp(a.glide, b.glide, t);
  for (int i = 0; i < NPC_ALL; i++) {
    const NpcS &x = a.npc[i], &y = b.npc[i];
    NpcS &z = o.npc[i];
    float k = x.id != y.id || len(x.p - y.p) > 2 ? 1 : t;
    z = y;
    if (k < 1) {
      z.p = lerp(x.p, y.p, k);
      z.yaw = lerpAng(x.yaw, y.yaw, k);
      z.phase = lerp(x.phase, y.phase, k);
      z.speed = lerp(x.speed, y.speed, k);
      z.react = lerp(x.react, y.react, k);
      z.cheer = lerp(x.cheer, y.cheer, k);
      z.phone = lerp(x.phone, y.phone, k);
      z.talk = lerp(x.talk, y.talk, k);
      z.clap = lerp(x.clap, y.clap, k);
      z.gaze = lerp(x.gaze, y.gaze, k);
      z.a = lerp(x.a, y.a, k);
      z.b = lerp(x.b, y.b, k);
      z.pet = lerp(x.pet, y.pet, k);
      z.petYaw = lerpAng(x.petYaw, y.petYaw, k);
      z.petPh = lerp(x.petPh, y.petPh, k);
    }
  }
  for (int i = 0; i < FAR_N; i++) {
    const FarS &x = a.far[i], &y = b.far[i];
    o.far[i] = y;
    if (x.link == y.link && x.id == y.id && fabsf(x.s - y.s) < 2) o.far[i].s = lerp(x.s, y.s, t);
  }
  for (int i = 0; i < BIRD_N; i++) {
    const BirdS &x = a.bird[i], &y = b.bird[i];
    float k = len(x.p - y.p) > 3 ? 1 : t;
    o.bird[i] = {lerp(x.p, y.p, k), lerpAng(x.yaw, y.yaw, k), lerp(x.flap, y.flap, k), lerp(x.fly, y.fly, k), lerp(x.peck, y.peck, k)};
  }
  for (int i = 0; i < VEH_MAX; i++) {
    const VehS &x = a.veh_[i], &y = b.veh_[i];
    VehS &z = o.veh_[i];
    z = t < .5f && x.kind >= 0 ? x : y;
    if (x.kind < 0 || y.kind < 0 || x.gen != y.gen || len(x.p - y.p) > 4) continue;
    z.p = lerp(x.p, y.p, t);
    z.q = qlerp(x.q, y.q, t);
    z.steer = lerp(x.steer, y.steer, t);
    z.spinF = lerp(x.spinF, y.spinF, t);
    z.spinR = lerp(x.spinR, y.spinR, t);
    for (int k = 0; k < 4; k++) z.susp[k] = lerp(x.susp[k], y.susp[k], t);
    z.lean = lerp(x.lean, y.lean, t);
    for (int k = 0; k < 10; k++) z.ex[k] = lerp(x.ex[k], y.ex[k], t);
    z.rpm = lerp(x.rpm, y.rpm, t);
    z.burn = lerp(x.burn, y.burn, t);
  }
  for (int i = 0; i < DEB_N; i++) {
    const DebS &x = a.deb[i], &y = b.deb[i];
    o.deb[i] = y;
    if (x.mesh == y.mesh && len(x.p - y.p) < 3) {
      o.deb[i].p = lerp(x.p, y.p, t);
      o.deb[i].q = qlerp(x.q, y.q, t);
    }
  }
  {
    const LawS &x = a.law, &y = b.law;
    o.law = y;
    if (x.heli && y.heli && len(x.p - y.p) < 4) {
      o.law.p = lerp(x.p, y.p, t);
      o.law.beam = lerp(x.beam, y.beam, t);
      o.law.q = qlerp(x.q, y.q, t);
      o.law.rotor = lerp(x.rotor, y.rotor, t);
    }
  }
  for (int i = 0; i < RAG_ALL; i++) {
    const RagS &x = a.rag[i], &y = b.rag[i];
    o.rag[i] = y;
    if (x.npc == y.npc && y.npc >= 0 && len(x.k.j[0] - y.k.j[0]) < 3)
      for (int j = 0; j < J_N; j++) o.rag[i].k.j[j] = lerp(x.k.j[j], y.k.j[j], t);
  }
}

// The player, as every other system sees them. p, v and yaw are right in every mode.
enum Weapon { WP_FISTS, WP_BAT, WP_PISTOL, WP_SMG, WP_LAUNCHER, WP_CHARGE, WP_N };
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
  void ask(Ask what, vec3 a, vec3 b, float x = 0, float y = 0, float z = 0, int n = 0, vec3 c = {0, 0, 0}, float w = 0, float u = 0, int kind = 0) {
    if (past) return;
    if (log.empty()) log.resize(LOG);
    Call q{gTime, what, n, kind, (uint32_t)asked * 7919u + 17u, a, b, c, x, y, z, w, u};
    log[asked++ % LOG] = q;
    run(q);
  }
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
    ask(A_TYRE, p, v, k, surf == SF_GRASS || surf == SF_DIRT ? 1 : 0);
  }  // smoke off a sliding tyre, or dirt thrown up
  void dust(vec3 p, vec3 v, float k) { ask(A_DUST, p, v, k); }
  void exhaust(vec3 p, vec3 v, float k) { ask(A_EXHAUST, p, v, k); }
  void wake(vec3 p, vec3 v, float half) {
    ask(A_WAKE, p, v, half);
    vec3 d = norm(v), s{-d.z, 0, d.x};
    for (float q : {-1.f, 1.f}) foam(p + s * (q * half * r.r(.9f, 1.5f)) - d * r.r(0, 1.4f), r.r(.25f, .6f), .17f);
    foam(p - d * r.r(.6f, 2.2f) + s * (half * r.r(-.8f, .8f)), r.r(.4f, .9f), .11f);
  }                                                                                              // something ploughing through water at the surface
  void foam(vec3 p, float rad, float k) { mark(p + vec3{0, .02f, 0}, p, 0, k, SF_WATER, rad); }  // a patch of white water, gone after a few seconds
  void litter(vec3 p, float rad, float k, vec3 col) {
    if (past) return;
    mark(p, col, 0, k, SF_ASPHALT, rad);
    Mark &m = marks[(marked - 1) % MARKS];
    m.kind = 4;
    m.sb = col;
  }  // glass and bits of trim left lying where something was hit; col: its paint
  void geyser(vec3 p) {
    spout.push_back({p, gTime});
    if (spout.size() > 12) spout.erase(spout.begin());
  }  // a broken hydrant
  void run(const Call &q) {
    Rng keep = r;
    r = Rng(q.seed);
    vec3 p = q.a, v = q.b;
    float k = q.x;
    switch (q.what) {
      case A_BURST:
        spray(p, v, q.n, q.x, q.c, q.y, q.z, q.kind, q.u, q.w);
        break;
      case A_SMOKE: {
        float g = 1 - q.y * .93f;
        add(p, v, q.z, q.x * .34f, q.x, vec3{g, g * .985f, g * .96f}, lerp(.26f, .60f, q.y), VAPOUR, -.35f, .75f);
        break;
      }
      case A_FIRE:
        add(p, v, q.y, q.x * .7f, q.x * .28f, {1, .62f, .22f}, .9f, FLAME, -2.2f, .9f);
        shine(p + vec3{0, .3f, 0}, vec3{3.4f, 1.5f, .45f} * std::min(1.6f, q.x + .3f), 5 + 5 * q.x, .22f);
        break;
      case A_SPARKS: {
        float l = len(v);
        for (int i = 0; i < q.n; i++)
          add(p + r.dir() * .04f, v * r.r(.15f, .75f) + r.dir() * r.r(.6f, 2.2f + l * .22f) + vec3{0, r.r(.2f, 1.6f + l * .05f), 0}, r.r(.12f, .62f),
              r.r(.003f, .007f), .002f, {9, 5.2f, 2}, 1, SPARK, 9, .7f);
        break;
      }
      case A_SHARDS:
        for (int i = 0; i < q.n; i++)
          add(p + r.dir() * r.r(0, .25f), v * r.r(.3f, .8f) + r.dir() * r.r(.5f, 3.4f) + vec3{0, r.r(0, 1.6f), 0}, r.r(.7f, 1.6f), r.r(.006f, .017f),
              r.r(.006f, .014f), {.74f, .92f, .95f}, .92f, DROP, 9.8f, .25f);
        break;
      case A_SPLASH: {  // a crown of heavy drops, a column behind it, and mist
        const vec3 w{.88f, .94f, 1};
        float u = sqrtf(k);
        for (int i = 0; i < (int)(120 * k); i++) {
          float a = r.r(0, TAU), o = r.r(.2f, 1);
          add(p + vec3{cosf(a), 0, sinf(a)} * (o * (.5f + .6f * k)),
              vec3{cosf(a) * o * (1 + 1.5f * k), r.r(2, 6.5f) * u * (1.25f - .5f * o), sinf(a) * o * (1 + 1.5f * k)} + v * r.r(.1f, .5f), r.r(.7f, 1.6f),
              r.r(.012f, .05f), .03f, w, .75f, DROP, 9.8f, .3f);
        }
        for (int i = 0; i < (int)(26 * k); i++) {
          float a = r.r(0, TAU), o = r.r(0, 1);
          add(p + vec3{cosf(a) * o, .1f, sinf(a) * o} * (.3f + .5f * k),
              vec3{cosf(a) * o * k * 1.5f, r.r(2, 6.2f) * u, sinf(a) * o * k * 1.5f} + v * r.r(.1f, .4f), r.r(.6f, 1.3f), .22f + .10f * k, .7f + .5f * k, w,
              .34f, VAPOUR, 7, .8f);
        }
        break;
      }
      case A_BOOM: {
        for (int i = 0; i < 54; i++) {
          vec3 d = r.dir();
          d.y = fabsf(d.y) * .8f + .1f;
          add(p + d * .4f, d * (r.r(2, 11) * k), r.r(.35f, 1.05f), r.r(.6f, 1.2f) * k, r.r(1.2f, 2.4f) * k, {1, r.r(.5f, .72f), r.r(.16f, .34f)}, 1, FLAME, -2,
              2.6f);
        }
        for (int i = 0; i < 64; i++) {
          vec3 d = r.dir();
          d.y = fabsf(d.y);
          float g = r.r(.035f, .12f);
          add(p + d * .7f, d * (r.r(1, 4.6f) * k) + vec3{0, r.r(1.5f, 5.5f), 0}, r.r(2.2f, 6.0f), 1.0f * k, r.r(2.2f, 3.8f) * k, {g * 1.06f, g, g * .92f}, 1,
              VAPOUR, -.7f, 1.3f);
        }
        for (int i = 0; i < 30; i++) {
          float a = r.r(0, TAU);
          add({p.x + cosf(a), p.y - .5f, p.z + sinf(a)}, {cosf(a) * r.r(5, 12) * k, r.r(.2f, 1.2f), sinf(a) * r.r(5, 12) * k}, r.r(.8f, 1.9f), .5f,
              r.r(1.4f, 2.6f), {.60f, .56f, .50f}, .30f, VAPOUR, -.1f, 2.4f);
        }
        for (int i = 0; i < 130; i++) {
          vec3 d = r.dir();
          d.y = fabsf(d.y);
          add(p, d * r.r(4, 19) * k, r.r(.4f, 1.7f), r.r(.006f, .016f), .003f, {9, 4.6f, 1.6f}, 1, SPARK, 9, .5f);
        }
        shine(p + vec3{0, 1.6f, 0}, vec3{13, 6.2f, 2.2f} * k, 32 * k, .7f);
        break;
      }
      case A_FLASH:
        add(p + v * .07f, v * 2.5f, .055f, .10f, .17f, {1, .78f, .4f}, 1, FLAME, 0);
        add(p + v * .2f, v * 5.f, .045f, .05f, .10f, {1, .7f, .3f}, 1, FLAME, 0);
        add(p + v * .1f, v * 1.4f + vec3{0, .3f, 0}, .7f, .04f, .30f, {.75f, .74f, .72f}, .16f, VAPOUR, -.3f, 2);
        shine(p + v * .2f, {2.4f, 1.5f, .6f}, 5, .06f);
        break;
      case A_TYRE:
        if (q.y > .5f) {
          add(p + vec3{0, .1f, 0}, v + vec3{r.r(-.7f, .7f), r.r(.5f, 1.8f), r.r(-.7f, .7f)}, r.r(.7f, 1.6f), .16f, r.r(.7f, 1.5f), {.50f, .42f, .30f},
              .16f + .18f * k, VAPOUR, .2f, 1.6f);
          if (k > .4f) spray(p, v * 1.4f + vec3{0, 2, 0}, 3, 1.6f, {.16f, .12f, .07f}, 1, .018f, DROP, 9.8f, .8f);
        } else
          add(p + vec3{0, .10f, 0}, v + vec3{r.r(-.6f, .6f), r.r(.25f, .9f), r.r(-.6f, .6f)}, r.r(.8f, 1.9f), .20f, r.r(.9f, 1.8f), {.86f, .87f, .89f},
              .10f + .20f * k, VAPOUR, -.22f, 1.5f);
        break;
      case A_DUST:
        for (int i = 0; i < 5 + (int)(16 * k); i++)
          add(p + r.dir() * .3f, v + r.dir() * r.r(.4f, 2.4f) + vec3{0, .5f, 0}, r.r(.6f, 1.6f), .16f, r.r(.5f, 1.3f), {.66f, .62f, .56f}, .14f + .12f * k,
              VAPOUR, 0, 2.2f);
        break;
      case A_EXHAUST:
        add(p, v + r.dir() * (.2f + .35f * k), r.r(.5f, 1.1f), .05f, .25f + .55f * k, {.50f, .50f, .53f}, .040f - .010f * k, VAPOUR, -.35f, 1.4f);
        break;
      case A_WAKE: {
        float l = len(v);
        vec3 d = v / std::max(l, .1f), s{-d.z, 0, d.x};
        for (int i = 0; i < 6; i++) {
          float o = r.chance(.5f) ? 1.f : -1.f;
          add(p + d * r.r(-.2f, .5f) + s * (o * q.x), s * (o * r.r(.4f, 1.6f)) + d * l * .3f + vec3{0, r.r(.6f, 1.7f), 0}, r.r(.3f, .7f), r.r(.01f, .03f), .02f,
              {.9f, .95f, 1}, .7f, DROP, 9.8f);
        }
        break;
      }
    }
    r = keep;
  }
  void shine(vec3 p, vec3 c, float rad, float life) {
    for (Glow &g : glow)
      if (len(g.p - p) < 1.6f && g.r <= rad * 1.6f) {
        g = {lerp(g.p, p, .2f), lerp(g.c, c, .3f), std::max(g.r, rad), 0, life};
        return;
      }
    if (glow.size() < 24) glow.push_back({p, c, rad, 0, life});
  }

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
  void mark(vec3 a, vec3 b, float w, float k, int surf, float disc) {
    if (past) return;
    if (marks.empty()) marks.resize(MARKS);
    Mark m;
    m.a = a;
    m.b = b;
    m.ka = m.kb = k;
    m.t = gTime;
    m.kind = surf == SF_WATER ? 2 : surf == SF_GRASS || surf == SF_DIRT ? 1 : 0;
    m.disc = disc > 0;
    if (m.disc) {
      float y = m.kind == 2 ? a.y : W.ground(a.x, a.z, a.y + .3f).y + .02f;
      m.a = {a.x - disc, y, a.z};
      m.b = {a.x + disc, y, a.z};
      m.sa = m.sb = {0, 0, disc};
      if (m.kind != 2) m.kind = 3;
    } else {
      vec3 d = norm(b - a), s = norm(cross(d, vec3{0, 1, 0})) * (w * .5f);
      m.sa = m.sb = s;
      for (long i = marked - 1; i >= 0 && i > marked - 14; i--) {
        const Mark &o = marks[i % MARKS];
        if (len(o.b - a) < .004f && dot(o.sb, s) > 0) {
          m.sa = o.sb;
          m.ka = o.kb;
          break;
        }
      }
    }
    marks[marked++ % MARKS] = m;
  }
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
  void feet(const Skel &s, float d) {  // under a person: standing, in the air or lying down. d: distance to the eye
    if (d > 70) return;
    const vec3 l = s.j[J_SOL], r_ = s.j[J_SOR], m = (l + r_) * .5f, ch = s.j[J_CHEST];
    const float far = smooth(70, 45, d);
    float y = std::min(std::min(l.y, r_.y), s.j[J_PELVIS].y - .12f);
    Ground g = W.ground(m.x, m.z, y + .35f);
    const float h = std::max(0.f, y - g.y), k = far * expf(-2.2f * h);
    if (h > 2.5f) return;
    y = g.y + .012f;
    if (ch.y - g.y < .62f) {
      vec3 a = flat(s.j[J_HEAD] - m) * .5f;
      float L = len(a);
      if (L < .2f) a = {.2f, 0, 0}, L = .2f;
      const vec3 u = a / L;
      shade({(s.j[J_HEAD].x + m.x) * .5f, y, (s.j[J_HEAD].z + m.z) * .5f}, a, vec3{-u.z, 0, u.x} * .16f, .28f, .62f * k);
      return;
    }
    vec3 w = flat(r_ - l);
    const float W_ = len(w);
    const vec3 u = W_ > .02f ? w / W_ : vec3{1, 0, 0};
    shade({m.x, y, m.z}, u * (W_ * .5f + .06f), vec3{-u.z, 0, u.x} * .10f, .42f + .3f * h, .50f * k);
    if (d > 16) return;
    for (int q = 0; q < 2; q++) {
      const vec3 f = q ? r_ : l, t = flat(s.j[q ? J_TOER : J_TOEL] - f), n = len(t) > .02f ? norm(t) : vec3{1, 0, 0};
      shade({f.x + n.x * .05f, y + .002f, f.z + n.z * .05f}, n * .13f, vec3{-n.z, 0, n.x} * .035f, .075f, .55f * k * expf(-9 * std::max(0.f, f.y - g.y)));
    }
  }
  void under(const VehS &o, float d) {  // under a vehicle: a dark box as wide as its body, which loosens as it leaves the ground
    if (d > 150) return;
    const VehSpec &s = VEH[o.kind];
    const vec3 f = qrot(o.q, {1, 0, 0}), up = qrot(o.q, {0, 1, 0});
    vec3 c = o.p, n = up;
    float h = 0;
    const bool bike = s.cls != VC_CAR;
    if (d < 60) {
      const Ground g = W.ground(o.p.x, o.p.z, o.p.y + .6f);
      h = std::max(0.f, o.p.y - g.y);
      if (h > .10f || up.y < .85f || fabsf(o.p.y - g.y) < .10f) {
        c.y = g.y;
        n = h > .10f || up.y < .85f ? g.n : up;
        if (up.y < .5f) h = 0;
      }
    }
    if (h > 6 || n.y < .3f) return;
    const vec3 a = norm(projPlane(f, n)), b = cross(a, n);
    const float lie = 1 - fabsf(up.y), hx = s.half.x * (bike ? .80f : .95f), hz = bike ? lerp(.10f, .42f, lie) : lerp(s.half.z * .93f, s.half.y, lie);
    shade(c + n * .014f, a * hx, b * hz, (bike ? .40f : .55f + .25f * s.half.y) + .5f * h, (bike ? .60f : .86f) * expf(-.75f * h) * smooth(150, 100, d));
  }

  int rate(int k, float perSec, float dt) {
    acc[k] += perSec * dt;
    int n = (int)acc[k];
    acc[k] -= n;
    return n;
  }

  // Advances everything to the moment of s. During a replay s comes from the past: the requests logged for the time in between are played back.
  void step(const Snap &s, float dt) {
    if (dt <= 0) return;
    bool old = s.t < live - .004f;
    if (old != past) {
      past = old;
      ps.swap(kept);
      if (past) ps.clear();
      glow.clear();
      shown = 1e9f;
    }
    if (!past) {
      live = s.t;
      sim(s, dt);
      return;
    }
    if (s.t < shown || s.t > shown + .15f) {
      ps.clear();
      glow.clear();
      static Snap z;
      z = s;
      z.flags = 0;
      z.vel = {0, 0, 0};
      for (int i = 0; i < 75; i++) {
        z.t = s.t - (74 - i) / 30.f;
        again(z.t - 1 / 30.f, z.t);
        sim(z, 1 / 30.f);
      }
    } else {
      again(shown, s.t);
      sim(s, dt);
    }
    shown = s.t;  // after a cut, two and a half seconds of smoke are caught up with first
  }
  void again(float a, float b) {
    for (long i = std::max(0L, asked - LOG); i < asked; i++) {
      const Call &q = log[i % LOG];
      if (q.t > a && q.t <= b) run(q);
    }
  }
  // Use world positions and the replay clock, independent of tile loading order.
  void streetLeaves(const Snap &s, float dt) {
    for (int tick = int(floorf((s.t - dt) * 5)) + 1; tick <= int(floorf(s.t * 5)); ++tick) {
      const Prop *tree = nullptr;
      float best = -1;
      W.near(s.pos.x, s.pos.z, 26, [&](int, const Solid &solid) {
        if (solid.prop < 0) return false;
        const Prop &q = W.props[solid.prop];
        if (!streetTree(q.kind) || (q.broken && s.t >= q.brokenAt) || fabsf(q.p.y - s.pos.y) > 7) return false;
        vec3 d = q.p - s.pos;
        float weight = 1 - dot(d, d) / (26 * 26);
        if (weight <= 0) return false;
        Rng pick(uint32_t(tick) ^ (uint32_t(int(q.p.x * 10)) * 7919u + uint32_t(int(q.p.z * 10))));
        float score = weight * pick.f();
        if (score > best) tree = &q, best = score;
        return false;
      });
      if (!tree || ps.size() >= 5200) continue;
      const StreetTree &t = *streetTree(tree->kind);
      Rng wind(uint32_t(tick) * 173u + t.seed);
      float a = wind.r(0, TAU), radius = wind.r(.7f, 1.6f) * t.spread;
      vec3 p = tree->p + vec3{cosf(a) * radius, t.height * wind.r(.55f, .76f), sinf(a) * radius};
      vec3 v{wind.r(-.8f, .1f), -.5f, wind.r(-.4f, .3f)};
      ps.push_back({p, v, 11, 11, .05f, .05f, rgb(t.color) * wind.r(.68f, .95f), 1, LEAF, .45f, .65f, wind.r(0, 6)});
    }
  }
  void sim(const Snap &s, float dt) {
    for (auto &q : R.rip)
      if (q.w > 0) {
        q.z += dt;
        q.w -= dt * .55f;
      }
    size_t ng = 0;
    for (Glow &g : glow) {
      g.t += dt;
      if (g.t < g.life) glow[ng++] = g;
    }
    glow.resize(ng);
    for (const Spout &q : spout)
      if (s.t > q.t && s.t < q.t + 45 && len(q.p - s.pos) < 110) {  // the main under a broken hydrant blows for a while
        float k = smooth(45, 38, s.t - q.t);
        for (int i = rate(13, 330 * k, dt); i > 0; i--) {
          float a = r.r(0, TAU), o = r.r(0, 1.5f);
          add(q.p + vec3{0, r.r(.2f, 2.5f), 0}, {cosf(a) * o, r.r(6, 11.5f) * sqrtf(k), sinf(a) * o}, r.r(1.2f, 2.1f), r.r(.008f, .026f), .016f,
              {.90f, .95f, 1}, .75f, DROP, 9.8f, .35f);
        }
        for (int i = rate(14, 26 * k, dt); i > 0; i--) {
          float a = r.r(0, TAU);
          add(q.p + vec3{r.r(-.3f, .3f), r.r(1.5f, 5), r.r(-.3f, .3f)}, {cosf(a) * .8f, r.r(.5f, 2), sinf(a) * .8f}, r.r(.8f, 1.7f), .4f, 1.6f, {.92f, .96f, 1},
              .10f, VAPOUR, 1.6f, .8f);
        }
      }
    const vec3 water{.90f, .95f, 1.f}, steam{1.f, .985f, .965f};
    for (auto &e : W.emit) {
      if (len(e.p - s.pos) > 95) continue;
      if (e.kind == 0) {  // open hydrant: loose drops around the jet, mist, and the splash on the road
        for (int i = rate(0, 420, dt); i > 0; i--) {
          vec3 v{r.r(-.50f, .50f), r.r(1.2f, 2.6f), r.r(4.4f, 6.1f)};
          add(e.p + v * r.r(0, .3f), v, r.r(.7f, 1.05f), r.r(.003f, .010f), .008f, water, .7f, DROP, 9.8f, .2f);
        }
        for (int i = rate(13, 20, dt); i > 0; i--) {
          vec3 v{r.r(-.4f, .4f), r.r(.2f, .7f), r.r(.4f, 1.3f)};
          add(e.p + vec3{r.r(-.4f, .4f), r.r(-.35f, .0f), r.r(1.8f, 3.6f)}, v, r.r(.6f, 1.3f), .18f, .65f, water, .085f, VAPOUR, .2f, 1.2f);
        }
        for (int i = rate(14, 420, dt); i > 0; i--) {
          float a = r.r(0, TAU), q = sqrtf(r.f());
          add({e.p.x + cosf(a) * q * .50f, .03f, e.p.z + 3.05f + sinf(a) * q * .75f}, {cosf(a) * r.r(.1f, 1.3f), r.r(.6f, 2.2f), sinf(a) * .7f + r.r(0, 1.1f)},
              r.r(.2f, .45f), r.r(.003f, .009f), .006f, water, .75f, DROP, 9.8f);
        }
      }
      if (e.kind == 1) {  // fountain: spray off the plume, drops shaken from the rim jets, splashes in the pool
        for (int i = rate(1, 170, dt); i > 0; i--) {
          float a = r.r(0, TAU), q = r.r(.5f, 1.3f);
          add(e.p, {cosf(a) * q, r.r(2.5f, 3.4f), sinf(a) * q}, .95f, r.r(.006f, .012f), .010f, water, .8f, DROP, 9.8f);
        }
        for (int i = rate(3, 190, dt); i > 0; i--) {
          float a = TAU * r.i(10) / 10 + r.r(-.04f, .04f);
          vec3 q{cosf(a), 0, sinf(a)};
          add(vec3{e.p.x, .5f, e.p.z} + q * 3.0f, q * -r.r(1.2f, 1.6f) + vec3{0, r.r(3.9f, 4.4f), 0}, .9f, r.r(.005f, .011f), .010f, water, .8f, DROP, 9.8f);
        }
        for (int i = rate(2, 330, dt); i > 0; i--) {
          bool rim = r.chance(.6f);
          float a = rim ? TAU * r.i(10) / 10 + r.r(-.07f, .07f) : r.r(0, TAU), q = rim ? r.r(1.65f, 1.95f) : r.r(1.36f, 1.5f);
          add({e.p.x + cosf(a) * q, .44f, e.p.z + sinf(a) * q}, {r.r(-.5f, .5f), r.r(.6f, 1.7f), r.r(-.5f, .5f)}, r.r(.15f, .35f), r.r(.005f, .010f), .007f,
              water, .75f, DROP, 9.8f);
        }
        for (int i = rate(15, 5, dt); i > 0; i--) {
          float a = r.r(0, TAU);
          add({e.p.x + cosf(a) * 1.6f, .7f, e.p.z + sinf(a) * 1.6f}, {r.r(-.1f, .3f), .15f, r.r(-.2f, .2f)}, r.r(1, 2), .3f, .8f, water, .05f, VAPOUR, 0, .6f);
        }
      }
      if (e.kind == 2) {
        int k = 4 + (int)(&e - &W.emit[0]) % 4;
        float pulse = .76f + .24f * sinf(s.t * 1.4f + e.p.x * .27f + e.p.z * .43f);
        float cool = 1 - smooth(6, 11, s.hour) + smooth(16, 21, s.hour);
        for (int i = rate(k, 15 * pulse, dt); i > 0; i--) {
          float a = r.r(0, TAU), q = sqrtf(r.f()) * .34f;
          add(e.p + vec3{cosf(a) * q, -.05f, sinf(a) * q}, {cosf(a) * q * .6f + r.r(.0f, .5f), r.r(.6f, 2.3f), sinf(a) * q * .6f + r.r(-.25f, .1f)},
              r.r(1.2f, 4.2f), r.r(.08f, .16f), r.r(.7f, 1.5f), steam, .14f + .07f * cool, VAPOUR, -.05f, .45f);
        }
      }
      if (e.kind == 4 && len(e.p - s.pos) < 60)
        for (int i = (int)(70 * dt + r.f()); i > 0; i--) {
          float a = r.r(0, TAU), q = r.r(.2f, .7f);
          add(e.p + vec3{0, r.r(0, .9f), 0}, {cosf(a) * q, r.r(1.5f, 3.4f), sinf(a) * q}, r.r(.4f, .8f), r.r(.005f, .011f), .009f, water, .75f, DROP, 9.8f);
        }  // plain fountain plume
      if (e.kind == 3)
        for (int i = rate(8, 6, dt); i > 0; i--)
          add(e.p, {r.r(-.05f, .25f), r.r(.45f, .85f), r.r(-.1f, .1f)}, 2.0f, .06f, .50f, steam, .20f, VAPOUR, -.1f, .4f);
    }
    streetLeaves(s, dt);
    float sp = len(s.vel);
    if (s.flags & SNF_GRIND) {
      bool mt = s.flags & SNF_METAL;
      for (int i = rate(10, mt ? 260 : 60, dt); i > 0; i--) {
        vec3 v = s.vel * r.r(-.15f, .55f) + r.dir() * r.r(.4f, 1.9f) + vec3{0, r.r(.3f, 1.7f), 0};
        if (mt)
          add(s.boardP + vec3{0, .01f, 0} + r.dir() * .05f, v, r.r(.10f, .55f), r.r(.003f, .006f), .002f, {9.f, 5.2f, 2.0f}, 1, SPARK, 7.5f, .6f);
        else
          add(s.boardP, v * .4f, .7f, .03f, .20f, {.78f, .74f, .68f}, .24f, VAPOUR, .5f, 2);
      }
    }
    if ((s.flags & SNF_WET) && sp > 1) {  // rooster tail off the wheels, and rings in the puddle
      vec3 side = norm(cross(norm(s.vel), {0, 1, 0}));
      for (int i = rate(11, 60 * sp, dt); i > 0; i--) {
        float q = r.chance(.5f) ? 1.f : -1.f;
        add(s.boardP + side * q * .08f - norm(s.vel) * r.r(-.2f, .3f) + vec3{0, -.03f, 0},
            s.vel * r.r(.05f, .55f) + side * q * r.r(.1f, 1.5f) + vec3{0, r.r(.5f, 2.0f), 0}, r.r(.25f, .55f), r.r(.005f, .012f), .008f, water, .8f, DROP,
            9.8f);
      }
      trail += sp * dt;
      if (trail > .55f) {
        trail = 0;
        ripple(s.boardP.x, s.boardP.z);
      }
    }
    if ((s.flags & SNF_BRAKE) && sp > 2)
      for (int i = rate(12, 30, dt); i > 0; i--) add(s.boardP, s.vel * .2f + r.dir() * .3f, .6f, .05f, .32f, {.72f, .68f, .62f}, .18f, VAPOUR, -.1f, 2);
    size_t n = 0;
    for (auto &p : ps) {
      p.life -= dt;
      if (p.life <= 0) continue;
      p.v.y -= p.grav * dt;
      p.v *= expf(-p.drag * dt);
      if (p.kind == LEAF) {
        if (p.rot >= 100) {
          ps[n++] = p;
          continue;
        }
        p.v.x += sinf(p.life * 3 + p.rot) * dt * 1.2f;
        p.v.z += cosf(p.life * 2.6f + p.rot) * dt * 1.2f;
        p.v.y = std::max(p.v.y, -.9f);
      }
      p.p += p.v * dt;
      if (p.kind == LEAF && p.p.y < terrainY(p.p.x, p.p.z) + 2) {
        float g = W.ground(p.p.x, p.p.z, p.p.y + .1f).y + .012f;
        if (p.p.y < g) {
          p.p.y = g;
          p.v = {0, 0, 0};
          p.rot += 100;
          p.life = std::min(p.life, 6.f);
        }
      }  // settled leaves lie flat
      if (p.kind != VAPOUR && p.kind != LEAF && p.kind != FLAME) {
        if (!inUnderRiverTunnel(p.p)) {
          float g = terrainY(p.p.x, p.p.z) + .02f;
          if (p.p.y < g || p.p.y < waterY(p.p)) {
            if (p.kind != SPARK) continue;
            p.v.y = fabsf(p.v.y) * .4f;
            p.p.y = std::max(p.p.y, g);
          }
        }
      }
      ps[n++] = p;
    }
    ps.resize(n);
  }

  void quad(float d, const vec3 *k, const float (*q)[2], vec3 c, float a, int kind, float seed, float size) {
    Quad o;
    o.d = d;
    uint8_t col[4] = {MB::b8(c.x), MB::b8(c.y), MB::b8(c.z), MB::b8(a)};
    for (int i = 0; i < 4; i++) o.v[i] = {k[i].x, k[i].y, k[i].z, size, {col[0], col[1], col[2], col[3]}, q[i][0], q[i][1], (float)kind, seed};
    qs.push_back(o);
  }
  // A coherent stream: camera-facing strip along a ballistic arc. The shader scrolls streaks along it and breaks it up.
  void jet(const View &v, vec3 f, vec3 p0, vec3 v0, float T, float w0, float w1, float a, float seed, int seg) {
    vec3 pa, sa;
    float ta = 0;
    for (int i = 0; i <= seg; i++) {
      float t = T * i / seg;
      vec3 p = p0 + v0 * t + vec3{0, -4.9f * t * t, 0}, sd = norm(cross(v0 + vec3{0, -9.8f * t, 0}, p - v.eye)) * lerp(w0, w1, t / T);
      if (i) {
        vec3 k[4] = {pa - sa, pa + sa, p + sd, p - sd};
        float q[4][2] = {{-1, ta}, {1, ta}, {1, t}, {-1, t}};
        float d = dot((pa + p) * .5f - v.eye, f);
        if (d > .2f) quad(d, k, q, {.90f, .95f, 1.f}, a, JET, seed, w0);
      }
      pa = p;
      sa = sd;
      ta = t;
    }
  }
  void streams(const View &v, vec3 f) {
    for (auto &e : W.emit) {
      vec3 d = e.p - v.eye;
      float L = len(d);
      if (L > 110 || dot(d, f) < -5) continue;
      int hi = L < 30 ? 2 : 1;
      float T = gTime;
      if (e.kind == 0)
        for (int i = 0; i < 12; i++) {
          float q = (i - 5.5f) / 5.5f, h = sinf(i * 2.4f);
          vec3 u{q * .34f + sinf(T * 7 + i) * .03f, 1.95f + h * .34f + sinf(T * 9 + i * 1.7f) * .05f, 5.3f + cosf(i * 1.9f) * .40f};
          float t1 = (u.y + sqrtf(u.y * u.y + 19.6f * (e.p.y - .02f))) / 9.8f;
          jet(v, f, e.p, u, t1, .045f, .19f, .55f, i * .173f, 7 * hi);
        }
      if (e.kind == 4)
        for (int i = 0; i < 7; i++) {
          float a = TAU * i / 7, q = .16f + .12f * sinf(i * 2.7f);
          jet(v, f, e.p, {cosf(a) * q, 4.3f + .5f * sinf(i * 1.9f + T * 2.5f), sinf(a) * q}, .92f, .018f, .06f, .5f, i * .137f, 5 * hi);
        }
      if (e.kind == 1) {
        for (int i = 0; i < 13; i++) {
          float a = TAU * i / 13 + sinf(i * 5.f) * .2f, q = .80f + .32f * sinf(i * 2.7f);
          jet(v, f, e.p, {cosf(a) * q, 2.75f + .3f * sinf(i * 1.9f + T * 3), sinf(a) * q}, .70f, .020f, .050f, .62f, i * .137f, 6 * hi);
        }
        for (int i = 0; i < 10; i++) {
          float a = TAU * i / 10;
          vec3 q{cosf(a), 0, sinf(a)};
          jet(v, f, vec3{e.p.x, .47f, e.p.z} + q * 3.02f, q * -1.42f + vec3{0, 4.15f + .05f * sinf(T * 5 + i * 2.f), 0}, .85f, .016f, .040f, .72f,
              .5f + i * .091f, 7 * hi);
        }
        const int N = 20 * hi, V = 4;
        for (int i = 0; i < N; i++)
          for (int j = 0; j < V; j++) {  // the bowl overflowing
            vec3 k[4];
            float q[4][2];
            for (int c = 0; c < 4; c++) {
              float a = TAU * (i + (c == 1 || c == 2)) / N, t = .44f * (j + (c > 1)) / V, r2 = 1.27f + .34f * t;
              k[c] = {e.p.x + cosf(a) * r2, 1.355f - 4.9f * t * t, e.p.z + sinf(a) * r2};
              q[c][0] = a * 1.27f;
              q[c][1] = t;
            }
            vec3 m = (k[0] + k[2]) * .5f - v.eye;
            float dd = dot(m, f);
            if (dd > .2f) quad(dd, k, q, {.90f, .95f, 1.f}, .50f, SHEET, 0, .1f);
          }
      }
    }
    for (const Spout &q : spout) {
      float t = gTime - q.t;
      if (t < 0 || t > 45 || len(q.p - v.eye) > 100) continue;
      float k = smooth(45, 38, t);
      for (int i = 0; i < 11; i++) {
        float a = i * 2.4f + sinf(gTime * 3 + i), o = .25f + .55f * fabsf(sinf(i * 1.9f));
        jet(v, f, q.p + vec3{0, .05f, 0}, {cosf(a) * o, (10.5f + 1.6f * sinf(i * 1.3f + gTime * 6)) * sqrtf(k), sinf(a) * o}, .82f, .07f, .30f, .6f, i * .173f,
            10);
      }
    }
  }
  void emitQuads(const View &v) {  // everything translucent, sorted back to front
    R.parts.clear();
    qs.clear();
    vec3 f = norm(v.at - v.eye), rt = norm(cross(f, {0, 1, 0})), up = cross(rt, f);
    for (const Glow &g : glow) {
      float k = 1 - g.t / g.life;
      R.light(g.p, g.c * (k * (.85f + .15f * sinf(gTime * 31 + g.p.x))), g.r);
    }
    for (const Shade &q : shades) {
      const vec3 e = q.c - v.eye;
      const float L = len(e), A = len(q.a), B = len(q.b), ma = 1 + q.rim / A, mb = 1 + q.rim / B;
      if (dot(e, f) < -(A + B + q.rim)) continue;
      const vec3 a = q.a * ma, b = q.b * mb, m = q.c + vec3{0, L * .0006f, 0}, k[4] = {m - a - b, m + a - b, m + a + b, m - a + b};
      const float x = A * ma, z = B * mb, u[4][2] = {{-x, -z}, {x, -z}, {x, z}, {-x, z}};
      quad(0, k, u, {std::min(1.f, q.rim), 0, 0}, q.k, SHADE, B, A);
      for (int i : {0, 1, 2, 0, 2, 3}) R.parts.push_back(qs.back().v[i]);
    }
    shades.clear();
    for (long i = std::max(0L, marked - MARKS); i < marked; i++) {  // marks lie under everything else, so they go first
      const Mark &m = marks[i % MARKS];
      float age = gTime - m.t, last = m.kind == 2 ? 5.f : 150.f;
      vec3 c = (m.a + m.b) * .5f - v.eye;
      if (age < 0 || age > last || dot(c, c) > 95 * 95 || dot(c, f) < -4) continue;
      float k = std::min(1.f, 1.6f * (1 - age / last)), d = m.disc;
      static const vec3 col[4] = {{.030f, .030f, .034f}, {.15f, .11f, .07f}, {.9f, .95f, 1}, {.022f, .020f, .018f}};
      const bool bits = m.kind == 4;
      if (bits && dot(c, c) > 45 * 45) continue;
      float lift = len(c) * .0006f;
      const vec3 sb = bits ? m.sa : m.sb;
      vec3 q[4] = {m.a - m.sa, m.b - sb, m.b + sb, m.a + m.sa};
      for (vec3 &p : q) p.y += lift;
      const float u[4][2] = {{-1, d ? -1.f : 0.f}, {-1, d ? 1.f : 0.f}, {1, d ? 1.f : 0.f}, {1, d ? -1.f : 0.f}};
      quad(0, q, u, bits ? m.sb : col[m.kind], 1, bits ? CRUMBS : MARK, (float)(i % 97), 0);
      float ka = m.ka * k * (bits ? 1 : d ? .82f : .74f), kb = m.kb * k * (bits ? 1 : d ? .82f : .74f);
      Quad &o = qs.back();
      o.v[0].c[3] = o.v[3].c[3] = MB::b8(ka);
      o.v[1].c[3] = o.v[2].c[3] = MB::b8(kb);
      for (int n : {0, 1, 2, 0, 2, 3}) R.parts.push_back(o.v[n]);
    }
    qs.clear();
    streams(v, f);
    for (const Particle &p : ps) {
      float d = dot(p.p - v.eye, f);
      float t = 1 - p.life / p.max, s = lerp(p.s0, p.s1, sqrtf(t));
      const bool bigPlume = (p.kind == VAPOUR && s > 1.1f) || (p.kind == FLAME && s > .55f);
      const float maxD = bigPlume ? 460.f : 120.f;
      if (d < .15f || d > maxD) continue;
      vec3 a, b;
      float al = p.a * (p.kind == VAPOUR ? smooth(0, .12f, t) * (1 - t) * sat(d * .45f - .4f) : p.kind == LEAF ? sat(p.life) : 1 - t * t);
      if (bigPlume && d > 360.f) al *= smooth(460.f, 360.f, d);
      if (p.kind == DROP || p.kind == SPARK) {  // stretched along its motion on screen, never thinner than about a pixel
        float mn = d * (p.kind == SPARK ? .0011f : .0008f);
        if (s < mn) {
          al *= std::max(.35f, s / mn);
          s = mn;
        }
        vec3 q = projPlane(p.v, f);
        float l = len(q);
        if (l > .3f) {
          vec3 u = q / l;
          a = u * (s + l * (p.kind == SPARK ? .020f : .0065f));
          b = cross(f, u) * s;
        } else {
          a = rt * s;
          b = up * s;
        }
      } else if (p.kind == LEAF) {
        bool lie = p.rot >= 100;
        float r1 = lie ? p.rot * 7 : p.rot + p.life * 2.2f;
        if (lie) {
          a = vec3{cosf(r1), 0, sinf(r1)} * s;
          b = vec3{-sinf(r1), .25f, cosf(r1)} * s;
        } else {
          a = (rt * cosf(r1) + vec3{0, sinf(r1), 0}) * s;
          b = norm(cross(a, f) + f * sinf(r1 * 1.3f)) * s;
        }
      } else if (p.kind == FLAME) {
        al = p.a * sat(t * 12) * (1 - t) * (1 + .4f * t);
        a = rt * s;
        b = up * (s * 1.3f);
      } else {
        float r1 = p.rot + t * .5f;
        a = (rt * cosf(r1) + up * sinf(r1)) * s;
        b = (up * cosf(r1) - rt * sinf(r1)) * s;
      }
      vec3 k[4] = {p.p - a - b, p.p + a - b, p.p + a + b, p.p - a + b};
      static const float q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
      quad(d, k, q,
           p.kind == SPARK   ? lerp(p.c, {6, 1.5f, .3f}, t) * .1f
           : p.kind == FLAME ? p.c * lerp(vec3{1, 1, 1}, {.42f, .20f, .12f}, t)
                             : p.c,
           al, p.kind, p.rot, s);
    }
    ord.clear();
    for (int i = 0; i < (int)qs.size(); i++) ord.push_back({-qs[i].d, i});
    std::sort(ord.begin(), ord.end());
    for (auto &o : ord)
      for (int i : {0, 1, 2, 0, 2, 3}) R.parts.push_back(qs[o.second].v[i]);
  }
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
  bool nextGoalOn = false;
  vec3 nextGoal{0, 0, 0};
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
  void clearJob() {
    goalOn = false;
    nextGoalOn = false;
    goalCol = 0xffc531;
    goalAerial = false;
    goalDirect = false;
    task.clear();
    timer = -1;
    countName.clear();
    countMax = 0;
    meter = -1;
  }
};
SHARED Dash gDash;
// ---- motorcycles and the BMX: shape, moving parts and drawing ----------------
// A bike is drawn as a handful of rigid parts. BikeRig works out where each one is from the snapshot alone; the rider's hands and feet use the same numbers.


static void drawBike(const VehS &o, const View &v, float dist) { bikeArt.draw(o, v, dist); }
// ---- vehicles as things to bump into, stand on and shoot at ----------------------
// A body is a box with a lower bonnet and boot. All of this works for cars on their side or roof as well.
static float bodyTop(int kind, float x) {  // height of the outside at x along the body, body frame
  const VehSpec &s = VEH[kind];
  float u = x / s.half.x, hi = s.cy + s.half.y, lo = s.cy + s.half.y * .27f;
  if (s.cls != VC_CAR) return s.cy + s.half.y * .3f;
  if (kind >= VK_EXT_FIRST) {
    switch (vehMeta(kind).hullPreset) {
      case HULL_BUS:
        return hi;
      case HULL_TRUCK:
        return u > .86f ? lo : hi;
      case HULL_VAN:
        return lerp(hi, lo, smooth(.62f, .84f, u));
      case HULL_LIMO:
        return lerp(lerp(hi, lo, smooth(.48f, .66f, u)), lo, smooth(-.62f, -.78f, u));
      case HULL_SUV:
      case HULL_HATCH:
        return lerp(hi, lo, smooth(.14f, .44f, u));
      default: {
        float f = lerp(hi, lo, smooth(.14f, .44f, u));
        return lerp(f, lo, smooth(-.46f, -.72f, u));
      }
    }
  }
  if (kind == VK_BUS) return hi;
  if (kind == VK_TRUCK) return u > .92f ? lo : hi;
  if (kind == VK_VAN) return lerp(hi, lo, smooth(.62f, .84f, u));
  if (kind == VK_LIMO) return lerp(lerp(hi, lo, smooth(.48f, .66f, u)), lo, smooth(-.62f, -.78f, u));
  float f = lerp(hi, lo, smooth(.14f, .44f, u));
  return kind == VK_SUV || kind == VK_COMPACT ? f : lerp(f, lo, smooth(-.46f, -.72f, u));
}
static bool carNear(const Vehicle &c, vec3 p, float r) {
  float R = c.s().half.x + r + .6f;
  vec3 d = c.p - p;
  return c.on && fabsf(d.x) < R && fabsf(d.z) < R && fabsf(d.y) < R + 1;
}
static vec3 carVel(const Vehicle &c, vec3 at) { return c.v + cross(c.w, at - c.cg()); }
// Pushes a ball out of a body. Returns the depth, 0 when it does not touch; n is the way out in the world.
static float carBall(const Vehicle &c, vec3 at, float r, vec3 &n) {
  const VehSpec &s = c.s();
  vec3 l = c.local(at), h = s.half;
  float top = bodyTop(c.kind, clampf(l.x, -h.x, h.x)), bot = s.cy - h.y, hz = s.cls == VC_CAR ? h.z : h.z * .6f;
  vec3 q{clampf(l.x, -h.x, h.x), clampf(l.y, bot, top), clampf(l.z, -hz, hz)}, d = l - q;
  float e = len(d);
  if (e >= r) return 0;
  if (e > 1e-4f) {
    n = c.dir(d / e);
    return r - e;
  }
  float px = h.x - fabsf(l.x), pz = hz - fabsf(l.z), py = top - l.y;
  if (py < pz && py < px) {
    n = c.up();
    return py + r;
  }
  if (pz < px) {
    n = c.right() * sgn(l.z);
    return pz + r;
  }
  n = c.fwd() * sgn(l.x);
  return px + r;
}
static float carRay(const Vehicle &c, vec3 o, vec3 d, float best) {  // distance along a ray to a body, or best
  const VehSpec &s = c.s();
  vec3 a = c.local(o), v = qrot(qconj(c.q), d), h = s.half;
  bool car = s.cls == VC_CAR;
  float belt = bodyTop(c.kind, h.x), hi = s.cy + h.y, bot = s.cy - h.y;
  auto box = [&](vec3 lo, vec3 up) {
    float t0 = 0, t1 = best;
    const float A[] = {a.x, a.y, a.z}, V[] = {v.x, v.y, v.z}, L[] = {lo.x, lo.y, lo.z}, U[] = {up.x, up.y, up.z};
    for (int i = 0; i < 3; i++) {
      if (fabsf(V[i]) < 1e-6f) {
        if (A[i] < L[i] || A[i] > U[i]) return;
        continue;
      }
      float x = (L[i] - A[i]) / V[i], y = (U[i] - A[i]) / V[i];
      if (x > y) std::swap(x, y);
      t0 = std::max(t0, x);
      t1 = std::min(t1, y);
    }
    if (t0 <= t1) best = std::min(best, t0);
  };
  box({-h.x, bot, car ? -h.z : -h.z * .6f}, {h.x, car ? belt : hi, car ? h.z : h.z * .6f});
  if (car && hi - belt > .1f) {
    float f = h.x, b = -h.x;
    while (f > 0 && bodyTop(c.kind, f) < hi - .15f) f -= .08f;
    while (b < 0 && bodyTop(c.kind, b) < hi - .15f) b += .08f;
    box({b, belt - .05f, -h.z * .86f}, {f, hi, h.z * .86f});
  }
  return best;
}
static float carsRay(vec3 o, vec3 d, float best, int *who = nullptr, int skip = -1) {
  for (auto &c : cars.v) {
    if (!c.on || c.id == skip) continue;
    vec3 e = c.p - o;
    float t = dot(e, d), R = c.s().half.x + 1.5f;
    if (t < -R || t > best + R || dot(e, e) - t * t > R * R) continue;
    float h = carRay(c, o, d, best);
    if (h < best) {
      best = h;
      if (who) *who = c.id;
    }
  }
  return best;
}
static float carsGround(vec3 p, float yMax, int *who, int skip = -1) {  // top of the highest body under a point and not above yMax, else far below
  float y = -1e9f;
  for (auto &c : cars.v)
    if (c.id != skip && carNear(c, p, .1f) && c.s().cls == VC_CAR) {
      float o = c.p.y + 6, t = carRay(c, {p.x, o, p.z}, {0, -1, 0}, 12), h;
      if (t >= 12) continue;
      if (c.up().y > .85f) {
        vec3 l = c.local({p.x, o - t, p.z});
        h = c.at({l.x, bodyTop(c.kind, l.x), l.z}).y;
      } else
        h = o - t;
      if (h <= yMax && h > y) {
        y = h;
        if (who) *who = c.id;
      }
    }
  return y;
}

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
  static const int (*bones())[2] {
    static const int C[33][2] = {{0, 1},   {1, 2},   {2, 3},   {3, 4},  {2, 4},  {1, 5},   {1, 8},   {2, 5},   {2, 8},   {5, 8},   {5, 6},
                                 {6, 7},   {8, 9},   {9, 10},  {0, 11}, {0, 14}, {11, 14}, {11, 12}, {12, 13}, {14, 15}, {15, 16}, {13, 17},
                                 {16, 18}, {12, 17}, {15, 18}, {5, 11}, {8, 14}, {5, 14},  {8, 11},  {1, 11},  {1, 14},  {1, 3},   {0, 2}};
    return C;
  }
  void start(const Skel &k, vec3 v, vec3 spin = {0, 0, 0}, int skipVeh = -1, float dt = 1 / 120.f) {
    const int(*C)[2] = bones();
    on = true;
    t = still = slam = 0;
    upT = -1;
    skip = skipVeh;
    over = -1;
    for (int i = 0; i < 33; i++) L[i] = len(k.j[C[i][0]] - k.j[C[i][1]]);
    for (int i = 0; i < J_N; i++) {
      p[i] = k.j[i];
      q[i] = p[i] - (v + cross(spin, k.j[i] - k.j[J_PELVIS])) * dt;
    }
  }
  void hit(vec3 at, vec3 dv, float dt = 1 / 120.f) {
    for (int i = 0; i < J_SOL; i++) q[i] -= dv * (dt * (.25f + .75f * expf(-dot(p[i] - at, p[i] - at) * 9)));
    still = 0;
  }  // a knock at a point: dv is the change of speed right there
  vec3 vel(float dt = 1 / 120.f) const { return ((p[0] - q[0]) + (p[1] - q[1])) * (.5f / dt); }
  bool settled() const { return still > .30f || t > 7; }
  bool standing() const { return upT > 1.30f; }
  void step(float dt) {
    t += dt;
    if (upT >= 0) {
      upT += dt;
      return;
    }
    const int(*C)[2] = bones();
    static const float RAD[J_SOL] = {.13f, .14f, .07f, .11f, .06f, .07f, .05f, .04f, .07f, .05f, .04f, .10f, .07f, .06f, .10f, .07f, .06f, .035f, .035f};
    const float g2 = 11.2f * dt * dt, vmax = 45 * dt;
    wet = false;
    for (int i = 0; i < J_SOL; i++) {
      vec3 v = (p[i] - q[i]) * .9992f;
      float l = len(v), wy = waterY(p[i]);
      if (l > vmax) v *= vmax / l;
      bool w = p[i].y < wy;
      if (w) {
        v *= .955f;
        wet = true;
      }
      if (l > RAD[i] * .8f && l > .02f) {
        float r = W.ray(p[i], v / l, l + RAD[i], true);
        if (r < l) v *= std::max(0.f, r - RAD[i] * .5f) / l;
      }
      q[i] = p[i];
      p[i] += v + vec3{0, w ? g2 * sat((wy - p[i].y) * 3) * .8f - g2 * .35f : -g2, 0};
    }
    auto apart = [&](int a, int b, float m) {
      vec3 d = p[b] - p[a];
      float l = len(d);
      if (l < m && l > 1e-5f) {
        d *= .5f * (l - m) / l;
        p[a] += d;
        p[b] -= d;
      }
    };
    auto hinge = [&](int a, int k, int c, vec3 f, float lim) {
      float e = lim - dot(p[k] - (p[a] + p[c]) * .5f, f);
      if (e > 0) {
        p[k] += f * (e * .4f);
        p[a] -= f * (e * .2f);
        p[c] -= f * (e * .2f);
      }
    };  // knees bend forward, elbows back
    for (int it = 0; it < 9; it++) {
      for (int i = 0; i < 33; i++) {
        vec3 &a = p[C[i][0]], &b = p[C[i][1]];
        vec3 d = b - a;
        float l = len(d);
        if (l < 1e-5f) continue;
        d *= .5f * (l - L[i]) / l;
        a += d;
        b -= d;
      }
      vec3 up = p[J_CHEST] - p[J_PELVIS], f = norm(cross(up, p[J_HIPR] - p[J_HIPL])), fc = norm(cross(p[J_NECK] - p[J_CHEST], p[J_SHR] - p[J_SHL]));
      hinge(J_HIPL, J_KNL, J_ANL, f, .01f);
      hinge(J_HIPR, J_KNR, J_ANR, f, .01f);
      hinge(J_SHL, J_ELL, J_HAL, -fc, -.04f);
      hinge(J_SHR, J_ELR, J_HAR, -fc, -.04f);
      for (int q_ : {(int)J_HIPL, (int)J_HIPR}) {
        float e = -.17f - dot(p[q_ + 1] - p[q_], f);
        if (e > 0) {
          p[q_ + 1] += f * (e * .5f);
          p[J_PELVIS] -= f * (e * .3f);
        }
      }  // hips do not fold backwards
      apart(J_HIPL, J_ANL, .36f);
      apart(J_HIPR, J_ANR, .36f);
      apart(J_CHEST, J_KNL, .32f);
      apart(J_CHEST, J_KNR, .32f);
      apart(J_CHEST, J_ANL, .50f);
      apart(J_CHEST, J_ANR, .50f);
      apart(J_ANL, J_ANR, .16f);
      apart(J_KNL, J_KNR, .16f);
      apart(J_SHL, J_HAL, .22f);
      apart(J_SHR, J_HAR, .22f);
      apart(J_HEAD, J_HAL, .17f);
      apart(J_HEAD, J_HAR, .17f);
      apart(J_CHEST, J_HAL, .19f);
      apart(J_CHEST, J_HAR, .19f);
      apart(J_PELVIS, J_HAL, .2f);
      apart(J_PELVIS, J_HAR, .2f);
      apart(J_HEAD, J_KNL, .24f);
      apart(J_HEAD, J_KNR, .24f);
    }
    const Vehicle *near[4];
    int nn = 0;
    for (auto &c : cars.v)
      if (nn < 4 && c.on && !((c.id == skip || c.id == over) && t < .5f) && carNear(c, p[0], 1.3f)) near[nn++] = &c;
    float fast = 0;
    for (int i = 0; i < J_SOL; i++) {  // contacts change the speed only by the impact, never by the push out
      vec3 &a = p[i], v = a - q[i], pn;
      float rd = RAD[i];
      Ground g = W.ground(a.x, a.z, a.y + .35f);
      int ramp = g.n.y < .999f ? g.id : -1;
      if (ramp < 0 && g.y > a.y - rd + .13f) g = W.ground(a.x, a.z, a.y - rd + .13f);
      auto touch = [&](vec3 nn_, float mu, vec3 cv) {
        v -= cv;
        float vn = dot(v, nn_);
        if (vn < 0) {
          slam = std::max(slam, -vn / dt);
          vec3 vt = v - nn_ * vn;
          float l = len(vt), cut = mu * (g2 - vn);
          v = vt * (l > cut ? 1 - cut / l : 0) - nn_ * (vn * .18f);
        }
        v += cv;
      };
      if (g.y + rd > a.y) {
        a.y = g.y + rd;
        touch(g.n, .55f, {0, 0, 0});
      }
      vec3 b = a;
      b.y -= rd;
      if (W.collide(b, rd, .12f, rd * 2, pn, ramp)) {
        a.x = b.x;
        a.z = b.z;
        touch(pn, .3f, {0, 0, 0});
      }
      for (int k = 0; k < nn; k++)
        if (float dp = carBall(*near[k], a, rd, pn); dp > 0) {
          const vec3 cv = carVel(*near[k], a) * dt;
          a += pn * std::min(dp, .02f + std::max(0.f, dot(cv - v, pn)));
          touch(pn, .35f, cv);
        }  // eased out of a body he lies in: the bones would turn a jump into speed
      q[i] = a - v;
      fast = std::max(fast, dot(v, v));
    }
    still = sqrtf(fast) < .55f * dt || (t > 1.3f && dot(vel(), vel()) < .3f * .3f) ? still + dt
            : wet && t > 1.2f                                                      ? still + dt * .5f
                                                                                   : std::max(0.f, still - dt);
    p[J_SOL] = p[J_ANL];
    p[J_SOR] = p[J_ANR];
    p[J_PML] = p[J_HAL];
    p[J_PMR] = p[J_HAR];
  }
  void rise() {  // on his back he sits up towards his feet, on his face he pushes himself up
    lie = raw();
    upT = 0;
    vec3 up = p[J_CHEST] - p[J_PELVIS], f = cross(up, p[J_HIPR] - p[J_HIPL]), h = flat(up);
    front = f.y < 0;
    if (len(h) < .08f) h = flat(front ? f : -f);
    if (len(h) < .01f) h = {1, 0, 0};
    h = norm(h);
    yaw = front ? atan2f(h.z, h.x) : atan2f(-h.z, -h.x);
    foot = p[J_PELVIS] + (front ? h * -.02f : h * -.42f);
    foot.y = p[J_PELVIS].y;
    vec3 n;
    W.collide(foot, .3f, .4f, 1.6f, n);
    for (auto &c : cars.v)
      if (carNear(c, foot, .5f))
        if (float d = carBall(c, foot + vec3{0, .5f, 0}, .32f, n); d > 0 && n.y < .7f) foot += norm(flat(n)) * d;
    foot.y = std::max(W.ground(foot.x, foot.z, p[J_PELVIS].y + .45f).y, carsGround(foot, p[J_PELVIS].y + .25f, nullptr));
  }
  Skel raw() const {
    Skel k;
    memcpy(k.j, p, sizeof k.j);
    return k;
  }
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
// COWER and HANDSUP: a is how far into it, 0..1. RUN: b > 0 throws the arms up in panic. AIM: a pitch of the gun, b recoil 0..1. PUNCH: a seconds into it, b 0
// jab, 1 cross, 2 hook, 3 kick, 4 bat. FALLEN: lying still, a varies it. The phase of anyone faster than a walk advances by speed * dt * TAU / strideOf(speed).
// cycle: see Manner; whoever moves by strideOf even when he walks passes strideOf(speed), the crowd nothing.
static Skel npcSkel(const NpcS &n, const Look &l, const Snap &s, float cycle = 0) {
  static const Clip *hits[] = {&CL_JAB, &CL_CROSS, &CL_HOOK, &CL_KICK, &CL_BAT};
  Move m;
  m.phase = n.phase;
  m.speed = n.speed;
  const bool load = loaded(l);  // a bag in the right hand stays down whatever the left one does
  Manner how;
  how.t = s.t, how.cycle = cycle, how.gaze = n.gaze, how.heed = std::max(sat(n.talk), sat(fabsf(n.gaze) * 3)), how.busy = n.kit ? 1 : n.hold ? smooth(0, 1, n.phone) : 0;
  switch (n.pose) {
    case PK_RAGDOLL: {
      int i = (int)(n.a + .5f);
      if (i >= 0 && i < RAG_ALL) return s.rag[i].k;
      break;
    }
    case PK_COWER: {
      PoseKey k = keyAt(CL_COWER, n.a);
      k.v[KP_Y] += .008f * sinf(s.t * 17 + n.id);
      BodyIn b = poseBody(n.p, n.yaw, k, l);
      if (load) {  // stood on the ground beside him
        const vec3 f = yawDir(n.yaw), o = cross(f, vec3{0, 1, 0});
        reachTo(b, 1, n.p + o * .31f + f * .12f + vec3{0, l.bag == 3 ? .335f : l.fem ? .355f : .405f, 0} / l.scale, o - f * .5f, 1);
        b.pmR = {};
      }
      return sized(solveBody(b), n.p, l.scale);
    }
    case PK_HANDSUP: {
      BodyIn b = poseBody(n.p, n.yaw, keyAt(CL_HANDSUP, .5f + .5f * sinf(s.t * .9f + n.id)), l);
      if (load) hangLoad(b, yawDir(n.yaw), l);
      return sized(solveBody(b), n.p, l.scale);
    }
    case PK_FALLEN:
      return clipSkel(n.p, n.yaw, CL_FALLEN, n.a, l);
    case PK_PUNCH: {
      const int blow = std::max(0, std::min(4, (int)(n.b + .5f)));
      BodyIn b = poseBody(n.p, n.yaw, keyAt(*hits[load && blow < 3 ? 0 : blow], n.a), l, 1);  // with the hand that is free
      if (load && blow < 4) hangLoad(b, yawDir(n.yaw), l);
      return sized(solveBody(b), n.p, l.scale);
    }
    case PK_SIT:
      return walkSkel(n.p, n.yaw, n.phase, 0, n.react, n.cheer, true, l, n.id, how);
    case PK_RUN: {
      BodyIn b = moveBody(n.p, n.yaw, m, l, s.t, n.id);
      if (n.b > .05f)
        for (int q = 0; q < (load ? 1 : 2); q++) {
          vec3 f = yawDir(n.yaw), o = cross(f, vec3{0, 1, 0}) * (q ? 1.f : -1.f), sh = shoulderAt(b, q);
          reachTo(b, q, sh + f * .16f + vec3{0, .34f + .05f * sinf(s.t * 14 + q * 2 + n.id), 0} + o * .10f, o - vec3{0, .5f, 0}, n.b);
        }
      if (load) hangLoad(b, yawDir(n.yaw), l), b.haR += yawDir(n.yaw) * (.10f * sinf(n.phase));
      return sized(solveBody(b), n.p, l.scale);
    }
    case PK_AIM: {
      m.crouch = n.cheer;
      m.steady = 1;
      BodyIn b = moveBody(n.p, n.yaw, m, l, s.t, n.id);
      vec3 f = yawDir(n.yaw);
      aimPose(b, f * cosf(n.a) + vec3{0, sinf(n.a), 0}, false, 1, n.b);
      if (load) hangLoad(b, f, l);
      return sized(solveBody(b), n.p, l.scale);
    }
    default:
      break;
  }
  return walkSkel(n.p, n.yaw, n.phase, n.speed, n.react, n.cheer, false, l, n.id, how);
}
