// ============================================================================
//  9. DRIVING AND CRASHING
//     Rigid bodies on sprung wheels, wrapped in a lattice of nodes that
//     bends. A contact is a point with a depth: while the metal can still give
//     it only resists with the force the sheet yields at and the lattice takes
//     the depth; once it has folded up the contact turns hard. That is what
//     makes a crash take time and stop a car over half a metre of crumple.
// ============================================================================

static const float CAR_G = 11.5f;  // a little more than real, so that cars feel planted and fall quickly

// How each car drives, on top of its VehSpec.
struct Feel {
  float front, rear, lean, turn, hand, spin;
  int gears;
  float red, pull;
};  // tyre grip front and rear, share of cornering force that rolls the body, steering quickness, handbrake turn, wheelspin the engine may cause, gears, red
    // line, extra pull for the heavy ones
const Feel &feelOf(int kind);

// What a kind of vehicle is like from outside: where its skin is, how far each node may move and what it takes to bend it.
struct Hull {
  vec3 rest[LN], shape[LN], lo[LN], hi[LN], invI;
  float give[LN], top[LX], tuck, yield, R, low;
  int skin[LN],
      n = 0;  // rest: lattice nodes, shape: the same nodes pulled in to the real outline (bonnet, roof, sloping glass). lo, hi: limits of displacement
  void make(int kind);
};
struct Hulls {
  Hull h[VK_N];
  Hulls() {
    for (int k = 0; k < VK_N; k++) h[k].make(k);
  }
};
// Extension specs are initialized in vehicle_art.cpp. Build the hulls on first
// use so they have valid mass and dimensions regardless of object link order.
static const Hull &hullFor(int kind) {
  static const Hulls hulls;
  return hulls.h[kind];
}


// A vehicle as the collision code sees it during one tick: axes, mass and its skin in the world, bent as it is now.
struct Shell {
  Vehicle *c = nullptr;
  const Hull *h = nullptr;
  vec3 X, Y, Z, O, G, lo, hi, P[LN], i0, i1, i2, v0;
  float im = 0, work = 0, bang = 0, slide = 0;
  vec3 at, away, l0, l1, slideP, slideV, move;
  int foe = -1;
  bool deep = false;  // work: energy lost to metal per kilogram; bang: hardest closing speed this tick, at: where, away: which way is out of the other body
  void pose(Vehicle &v);
  void fix() {
    im = 0;
    i0 = i1 = i2 = {0, 0, 0};
  }  // stands like a rock
  void set(Vehicle &v);
  vec3 world(vec3 l) const { return O + X * l.x + Y * l.y + Z * l.z; }
  vec3 turnIn(vec3 a) const { return {dot(a, X), dot(a, Y), dot(a, Z)}; }
  vec3 local(vec3 p) const { return turnIn(p - O); }
  float roof(float x) const;
  vec3 vel(vec3 p) const { return c->v + cross(c->w, p - G); }
  vec3 spin(vec3 t) const { return {dot(i0, t), dot(i1, t), dot(i2, t)}; }
  void push(vec3 p, vec3 J) {
    c->v += J * im;
    c->w += spin(cross(p - G, J));
  }  // an impulse at a point
  float easy(vec3 p, vec3 n) const {
    vec3 r = cross(p - G, n);
    return im + dot(r, spin(r));
  }  // how easily that point moves along n, 1/kg
  bool inside(vec3 l, vec3 vl, float rad, vec3 &n, float &depth, bool sides = false, float over = 0, float under = 0) const;
};

// One contact. n points towards a. b is null when a touches the world.
struct Hit {
  Shell *a, *b;
  vec3 p, n;
  float depth;
  int na = -1, nb = -1, sol = -1;
  float grip = .25f, wide = 1;
  bool soft = false;
  float cap = 1e18f, e = 0, mn = 0, mt = 0, jn = 0, jt = 0, v0 = 0, vt = 0, left = 0, part = 1, mid = 0;
  bool level = false;
  vec3 t, an, bn, at, bt, ian, ibn, iat, ibt;
};  // na, nb: the lattice node that touches, -1 when the point lies between nodes; wide: how many nodes' worth of metal resists; left: depth the metal could
    // not take; part: a's share of the crumple; level: two upright cars push each other, mid: half way up the height they share

// ---- finding contacts --------------------------------------------------------
struct Contacts {
  std::vector<Hit> hit;
  std::vector<int> near;
  static bool holds(const Solid &s, vec3 p) {
    float u, v;
    return p.y > s.y0 && s.local(p.x, p.z, u, v) && p.y < s.top(u);
  }
  bool wayOut(int id, vec3 p, vec3 v, vec3 from, vec3 &n, float &depth) const;
  void add(Shell &a, Shell *b, vec3 p, vec3 n, float depth, int na, int nb, float grip, int sol = -1, float wide = 1);
  void world(Shell &s);
  void pair(Shell &a, Shell &b);
  bool knock(Shell &s, int id, int from);  // street furniture: true when it gave way
};

// ---- bending -----------------------------------------------------------------
float dent(Vehicle &c, int node, vec3 at, vec3 m, float depth, float &full);

// ---- noises, wreckage and broken parts ---------------------------------------
static void noiseAt(int sfx, vec3 p, float vol, float pitch = 1) { snd.at(sfx, p, std::min(vol, 1.2f), pitch); }


// Loose pieces on the road: torn-off car parts and knocked-down street furniture.
struct Debris {
  struct Bit {
    bool on = false, still = false;
    int mesh = -1, dent = -1;
    long dentAt = 0;
    vec3 col, c, v, w, h, off;
    quat q;
    float m = 10, t = 0, rest = 0;
  };
  Bit b[DEB_N];
  Rng r{606};  // c: middle, h: half size, off: from the mesh's origin to its middle
  void add(int mesh, vec3 origin, quat q, vec3 off, vec3 h, float m, vec3 v, vec3 w, vec3 col, int dent);
  static constexpr int DEB_CAR_BASE = 256;
  static_assert(PR_COUNT <= DEB_CAR_BASE, "prop debris IDs must stay below DEB_CAR_BASE");
  void prop(int id, vec3 v, vec3 hitAt);
  void step(float dt);
  void kick(const Shell &s);
  void write(Snap &s) const;
};
SHARED Debris debris;


// ---- impulses ----------------------------------------------------------------
void resolve(std::vector<Hit> &hits, float dt);

bool gives(int kind, float v, float m, float *lim = nullptr);
void topple(int pi, vec3 at, vec3 n, float v, vec3 vc, int by);

// Delayed secondary explosions, prop-blasting, and airfield fuel-farm chain reactions.
struct BlastSys {
  struct Pending {
    vec3 p;
    float power, delay;
    int skip, by;
  };
  static constexpr int TANK_N = 14;  // 0..3: airfield fuel farms, 4..9: South Port Oil Refinery tanks, 10..13: North Turnpike bulk fuel tanks
  std::vector<Pending> q;
  float tankCool[TANK_N] = {}, tankFire[TANK_N] = {};
  int tankBy[TANK_N] = {};
  int pumpBurst = 0;
  float pumpBurstT = 0;
  vec3 pumpBurstP{};

  static vec3 tankPos(int idx);
  static float tankRadius(int idx) { return idx < 4 ? 5.8f : idx < 10 ? 11.8f : 8.8f; }
  void clear();
  void disown();
  void queue(vec3 p, float power, float delay, int by, int skip = -1) {
    if (q.size() < 32) q.push_back({p, power, std::max(0.f, delay), skip, by});
  }
  void notePump(vec3 p, int by);
  void detonate(vec3 p, float power, int skip, int by, bool destruct = true);
  void blastProps(vec3 at, float radius, float power, int by);
  void checkFuelFarms(vec3 at, float radius, int by);
  void step(float dt);
};
SHARED BlastSys blasts;

void topple(int pi, vec3 at, vec3 n, float v, vec3 vc, int by);
void kickCones(vec3 p, vec3 v, int by);

// ---- driving -----------------------------------------------------------------

// ---- damage ------------------------------------------------------------------
void shed(Vehicle &c, float bang, vec3 out);
void aftermath(Vehicle &c);
void upkeep(Vehicle &c, float dt);

// ---- one tick of every vehicle -----------------------------------------------
void bikeWrite(const Vehicle &c, VehS &o);
void fly(Vehicle &c, float dt);       // see flight.inl
void bikeStep(Vehicle &c, float dt);  // motorcycles and bicycles, see bikes.cpp
void bikeWake(Vehicle &c);            // knocks a parked unoccupied bike straight into tumble on impact
struct Crash {
  std::vector<Shell> sh;
  std::vector<int> act;
  Contacts con;
};
SHARED Crash crash;
