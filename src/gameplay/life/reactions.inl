// What people do about what happens to them: drivers and car owners who complain, helpers, barking dogs and shouting vendors. Also what all scenes share.
static constexpr int SCENE_MAX = 12, PARK_SKATERS = 4, STREET_SKATERS = 2, ROW_MAX = 2;  // limits near the player. ROW: roadside arguments
static constexpr int KERB_MAX = 2, HELP_MAX = 2;        // owners of parked cars, helpers
static constexpr float ROW_TIME = 15, ROW_LONG = 24,    // seconds until a driver turns back to his car, and at which he is at its door at the latest
    KERB_CHANCE = .25f, KERB_LOUD = .5f, KERB_MAG = 4,  // that somebody nearby owns the parked car just rammed, with its alarm going, and how hard it takes
    HELP_CHANCE = .75f, DOG_CHANCE = .6f;               // that somebody helps if anybody can; that a dog minds boards
enum Role { RO_NONE, RO_DRIVER, RO_KERB, RO_VENDOR, RO_HELPER, RO_HELPED };
enum Stage { SG_OUT, SG_GO, SG_LOOK, SG_WOE, SG_TALK, SG_BACK, SG_IN, SG_KNEEL, SG_RISE, SG_WORD, SG_FIST };
// OUT: just stepped out, or just recognised his car. GO: on his way there. LOOK: at the damage. WOE: throws up his hands. TALK: to whoever did it, or to
// himself. BACK: to the door. IN: opens it. KNEEL, RISE, WORD: helper and helped. FIST: the vendor whose cart was only bumped
struct Bang {
  uint32_t gen = 0, foeGen = 0;
  int foe = -1;
  float t = -99, v = 0;
  vec3 at;
} bang[VEH_MAX];  // the last hard hit of each car: where in its own frame, and which car it was
vec3 dangerP;
float dangerT = -99, kerbT = -99;
uint32_t kerbGen = 0;

bool scenic(const Npc &n) const {  // in a new scene, or on his way back into it
  return (n.mode >= M_OWNER && n.mode <= M_ERRAND) || (n.act >= AC_FISH && n.act <= AC_BUSK) || n.role || skates(n);
}
int scenes() const {
  int c = 0;
  for (const Npc &n : folk()) c += n.on && scenic(n);
  return c;
}
int players(int role) const {
  int c = 0;
  for (const Npc &n : folk()) c += n.on && n.role == role;
  return c;
}
// Arguments on the road: two drivers who shout at each other are one.
int rows() const {
  int c = 0;
  for (int i = 0; i < NPC_N; i++) {
    const Npc &n = npc[i];
    if (!n.on || n.role != RO_DRIVER || n.mode != M_OWNER) continue;
    const int o = ownerOf(n.foeCar, n.foeGen);
    c += o < 0 || i < o || npc[o].mode != M_OWNER;
  }
  return c;
}
// No shots or explosions around here lately, and the police are not after anybody.
bool calm(vec3 p) const { return hero.heat <= 1 && !(gTime >= dangerT && gTime - dangerT < 12 && len(p - dangerP) < 80); }

// ---- a way around cars ----
// What stands about within reach of a place, and a search on a small grid between it all, for those who walk among cars where no pavement leads them.
struct Yard {
  const Solid *sol[64];
  const Vehicle *car[24];
  int ns = 0, nc = 0;
  float y = 0;
  bool free(vec3 p, float pad) const {
    for (int k = 0; k < ns; k++) {
      float u, v;
      if (sol[k]->local(p.x, p.z, u, v, pad) && sol[k]->top(clampf(u, -sol[k]->hx, sol[k]->hx)) > y + .36f) return false;
    }
    for (int k = 0; k < nc; k++) {
      const vec3 q = car[k]->local({p.x, car[k]->p.y, p.z}), h = car[k]->s().half;
      if (fabsf(q.x) < h.x + pad && fabsf(q.z) < h.z + pad) return false;
    }
    return true;
  }
  bool open(vec3 a, vec3 b, float pad) const {
    const float L = len(flat(b - a));
    for (float t = .15f; t < L; t += .18f)
      if (!free(a + (b - a) * (t / L), pad)) return false;
    return true;
  }
};
static Yard yard(vec3 c, float R) {
  Yard y;
  y.y = c.y;
  W.near(c.x, c.z, R, [&](int, const Solid &s) {
    float u, v;
    if (y.ns < 64 && std::max(s.ya, s.yb) > c.y + .30f && s.y0 < c.y + 1.75f && s.local(c.x, c.z, u, v, R)) y.sol[y.ns++] = &s;
    return false;
  });
  for (auto &q : cars.v)
    if (y.nc < 24 && q.on && fabsf(q.p.y - c.y) < 3 && len(flat(q.p - c)) < R + q.s().half.x) y.car[y.nc++] = &q;
  return y;
}
static bool roomAt(vec3 p, float pad = .27f) { return yard(p, 1.f).free(p, pad); }
// Lays n's way to `to`, or as close as one can get. Returns how far from it that ends; within `reach` is good enough.
// floor: he had rather stay on ground of this height than climb over ramps and boxes.
static float wayTo(Npc &n, vec3 goal, float reach = .2f, float floor = -1e6f) {
  static constexpr int N = 33;
  static float cost[N * N];
  static int16_t from[N * N];
  static uint8_t st[N * N];  // 1 seen, 2 done, 3 taken by something
  static std::vector<std::pair<float, int>> heap;
  vec3 d = flat(goal - n.p);
  if (const float L = len(d); L > 20) d = d * (20 / L);  // as far as the grid goes, for a start
  const vec3 to = n.p + d;
  const float c = clampf(len(d) / 20, .34f, .72f);
  const int s0x = N / 2 - (int)lroundf(d.x * .5f / c), s0z = N / 2 - (int)lroundf(d.z * .5f / c), start = s0z * N + s0x;
  const vec3 o = n.p - vec3{s0x * c, 0, s0z * c};
  const Yard y = yard(o + vec3{N / 2 * c, 0, N / 2 * c}, N / 2 * c);
  auto at = [&](int k) { return o + vec3{k % N * c, 0, k / N * c}; };
  auto left = [&](int k) { return len(flat(to - at(k))); };
  auto raised = [&](vec3 p) { return floor > -1e5f && fabsf(W.ground(p.x, p.z, n.p.y + .45f).y - floor) > .05f; };
  auto open = [&](vec3 a, vec3 b) {
    if (!y.open(a, b, .27f)) return false;
    if (floor > -1e5f)
      for (float L = len(b - a), t = 0; t < L; t += .2f)
        if (raised(a + (b - a) * (t / L))) return false;
    return true;
  };
  memset(st, 0, sizeof st);
  heap.clear();
  cost[start] = 0;
  from[start] = -1;
  st[start] = 1;
  heap.push_back({-left(start), start});
  int best = start;
  float bd = left(start);
  while (!heap.empty()) {
    std::pop_heap(heap.begin(), heap.end());
    const int k = heap.back().second;
    heap.pop_back();
    if (st[k] == 2) continue;
    st[k] = 2;
    if (const float l = left(k); l < bd - .02f) bd = l, best = k;
    if (bd < std::max(reach, c * .6f)) break;
    for (int a = 0; a < 8; a++) {
      static const int DX[] = {1, -1, 0, 0, 1, 1, -1, -1}, DZ[] = {0, 0, 1, -1, 1, -1, 1, -1};
      const int x = k % N + DX[a], z = k / N + DZ[a], e = z * N + x;
      if (x < 0 || z < 0 || x >= N || z >= N || st[e] >= 2) continue;
      if (!st[e] && (!y.free(at(e), .29f) || fabsf(W.ground(at(e).x, at(e).z, n.p.y + .45f).y - n.p.y) > .45f)) {
        st[e] = 3;
        continue;
      }
      const float g = cost[k] + c * (a < 4 ? 1 : 1.414f) * (raised(at(e)) ? 6 : 1);
      if (st[e] && g >= cost[e]) continue;
      cost[e] = g;
      from[e] = (int16_t)k;
      st[e] = 1;
      heap.push_back({-(g + left(e)), e});
      std::push_heap(heap.begin(), heap.end());
    }
  }
  static std::vector<vec3> pt;
  pt.clear();
  for (int k = best; k >= 0; k = from[k]) pt.push_back(at(k));
  std::reverse(pt.begin(), pt.end());
  if (y.free(to, .27f) && (open(pt.back(), to) || (y.open(pt.back(), to, .27f) && raised(to))) && bd < 1.5f) pt.push_back({to.x, n.p.y, to.z});
  n.wayN = n.wayAt = 0;
  for (size_t i = 0; i + 1 < pt.size() && n.wayN < 8;) {
    size_t e = i + 1;
    while (e + 1 < pt.size() && open(pt[i], pt[e + 1])) e++;
    n.way[n.wayN++] = pt[e];
    i = e;
  }
  return len(flat(goal - pt.back()));
}
// Somebody drives through here in a moment.
bool coming(const Npc &n, vec3 p) const {
  for (auto &c : cars.v) {
    if (!c.on || c.id == n.owns || fabsf(c.p.x - p.x) > 32 || fabsf(c.p.z - p.z) > 32 || fabsf(c.p.y - p.y) > 3) continue;
    const vec3 v = flat(c.v);
    const float s = len(v);
    if (s < 1.8f) continue;
    const vec3 d = flat(p - c.p), f = v / s;
    const float ah = dot(d, f) - c.s().half.x;
    if (ah > -.6f && ah < s * 1.3f + 1 && fabsf(dot(d, side(f))) < c.s().half.z + .5f) return true;
  }
  return false;
}
// Along the way laid for him; true at its end. He lets cars pass first, but not for ever.
bool walk(Npc &n, float dt, float pace, float &speed) {
  while (n.wayAt < n.wayN && len(flat(n.way[n.wayAt] - n.p)) < (n.wayAt + 1 < n.wayN ? .22f : .09f)) n.wayAt++;
  if (n.wayAt >= n.wayN) return true;
  const vec3 d = flat(n.way[n.wayAt] - n.p);
  const float L = len(d), a = wrapPi(toYaw(d) - toYaw(n.dir));
  n.think = 1;  // no steering of his own
  n.dir = yawDir(toYaw(n.dir) + a * (n.sp < .3f ? 1 : 1 - expf(-14 * dt)));
  n.slow = clampf(cosf(a), .15f, 1);
  speed = n.wayAt + 1 < n.wayN ? pace : std::min(pace, L * 2.6f + .22f);
  if (n.held < 4 && !(n.wayAt == 0 && n.st < .1f) && coming(n, n.p + d * (std::min(L, .8f) / std::max(L, .01f))) && !coming(n, n.p)) {
    n.held += dt;
    speed = 0;
  }
  return false;
}
static void stage(Npc &n, int s) {
  n.stage = s;
  n.st = n.held = 0;
  n.wayN = n.wayAt = n.tries = 0;
  n.a = 0;
}
// Changes what his hands do: they come down first.
static void gesture(Npc &n, int hold, float &arm) {
  if (n.hold != hold && n.hold && n.phone > .07f)
    arm = 0;
  else {
    n.hold = hold;
    arm = hold ? 1 : 0;
  }
}
// Off to his ordinary day.
void done(Npc &n) {
  n.role = RO_NONE;
  n.owns = n.foeCar = n.foe = -1;
  n.keeps = false;
  resume(n);
  n.stopT = 30;
}
void act(int i, int role, int mode, int st) {
  Npc &n = npc[i];
  if (n.mode == M_SIT) unseat(n);
  part(i);
  if (!n.vendor) leave(n);
  n.role = role;
  n.mode = mode;
  n.act = AC_NONE;
  n.sceneT = n.t = n.dread = 0;
  n.b = 0;
  stage(n, st);
}

// ---- drivers and owners ----
void note(const Event &e) {
  const Vehicle &c = cars.v[e.who];
  Bang &b = bang[e.who];
  if (b.gen == c.gen && gTime >= b.t && gTime - b.t < 1.5f && b.v > e.mag) return;
  b = Bang();
  b.gen = c.gen;
  b.t = gTime;
  b.v = e.mag;
  b.at = c.local(e.p);
  float bd = 1.2f;
  for (auto &q : cars.v)
    if (q.on && q.id != e.who && fabsf(q.p.x - e.p.x) < 9 && fabsf(q.p.z - e.p.z) < 9) {
      const vec3 l = q.local(e.p), h = q.s().half;
      const float d = len(vec3{std::max(0.f, fabsf(l.x) - h.x), 0, std::max(0.f, fabsf(l.z) - h.z)});
      if (d < bd && fabsf(q.p.y - e.p.y) < 3) bd = d, b.foe = q.id, b.foeGen = q.gen;
    }
}
// Where the car has been hit, on its outside, about as high as a bumper.
vec3 dentOf(const Vehicle &c) const {
  const vec3 h = c.s().half;
  vec3 l = bang[c.id].gen == c.gen ? bang[c.id].at : vec3{h.x, 0, 0};
  l.x = clampf(l.x, -h.x, h.x);
  l.z = clampf(l.z, -h.z, h.z);
  if (h.x - fabsf(l.x) < h.z - fabsf(l.z))
    l.x = l.x < 0 ? -h.x : h.x;
  else
    l.z = l.z < 0 ? -h.z : h.z;
  l.y = .62f;
  return c.at(l);
}
static vec3 doorOf(const Vehicle &c, float sd) {
  const vec3 d = c.s().door;
  vec3 q = c.at({d.x - .30f, 0, sd * (c.s().half.z + .46f)});
  q.y = W.ground(q.x, q.z, c.p.y + .8f).y;
  return q;
}
static float homeSide(const Vehicle &c) { return c.s().door.z < 0 ? -1.f : 1.f; }
// Where he can step out: his own side, else the other, else 0.
static float outSide(const Vehicle &c) {
  for (float s : {homeSide(c), -homeSide(c)})
    if (const vec3 p = doorOf(c, s); roomAt(p) && fabsf(p.y - c.p.y) < .6f) return s;
  return 0;
}
int ownerOf(int car, uint32_t gen) const {
  if (car >= 0)
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && npc[i].owns == car && npc[i].ownGen == gen) return i;
  return -1;
}
// For the traffic: is the car that stands there somebody's? 0 nobody comes back for it, 1 he is about, 2 he is at the door and wants to drive on.
int owner(int car, uint32_t gen, int &who) const {
  who = ownerOf(car, gen);
  if (who < 0) return 0;
  const Npc &n = npc[who];
  if (n.hp <= 0 || (n.role == RO_DRIVER && !n.keeps)) return 0;
  if (n.role != RO_DRIVER) return 1;
  if (n.mode == M_OWNER && n.stage == SG_IN && n.st > .60f) return 2;
  const float L = len(flat(n.p - me));
  return n.rag < 0 && n.mode != M_DOWN && ((L > 60 && !seen(n.p) && !seen(cars.v[car].p)) || L > 140) ? 2 : 1;  // nobody sees how he gets in
}
// Who argues with the driver of this car, through the window or face to face. Nullptr: nobody.
const Npc *shouter(int car, uint32_t gen) const {
  for (const Npc &n : folk())
    if (n.on && n.mode == M_OWNER && n.stage < SG_BACK && n.sceneT < ROW_TIME && n.foeCar == car && n.foeGen == gen) return &n;
  return nullptr;
}
bool visited(int car, uint32_t gen) const { return shouter(car, gen); }
bool mayRow(vec3 p) const { return calm(p) && rows() < ROW_MAX && scenes() + 2 <= SCENE_MAX && len(p - me) < 80; }
// The driver of a car climbs out on side sd to see what has become of it. keeps: he will drive on in it. him: it was the player. Returns his slot or -1.
int getsOut(int car, float sd, const Look &k, bool keeps, bool him) {
  Vehicle &c = cars.v[car];
  const vec3 p = doorOf(c, sd);
  const int i = stepOut(p, toYaw(p - c.p), k, 1);
  if (i < 0) return -1;
  Npc &n = npc[i];
  n.guts = r.f();
  n.lines = nullptr;
  act(i, RO_DRIVER, M_OWNER, SG_OUT);
  own(i, car, keeps);
  n.meek = n.guts < .22f;
  const Bang &b = bang[car];
  if (b.gen == c.gen && b.foe >= 0) n.foeCar = b.foe, n.foeGen = b.foeGen;
  // Whoever is already shouting at him is the one he answers, also after a later knock from a third car: the two are one row.
  if (const Npc *s = shouter(car, c.gen)) n.foeCar = s->owns, n.foeGen = s->ownGen;
  n.foe = him ? PED_HERO : -1;
  n.want = r.r(1.5f, 1.9f);
  n.b = (float)r.i(3);
  look(n, him ? me + vec3{0, 1.2f, 0} : dentOf(c), 1.5f);
  c.door = sd * homeSide(c);
  if (him && !n.meek && n.guts > .90f && hero.veh < 0 && hero.weapon < WP_PISTOL && len(n.p - me) < 14) {  // a few want more than a word
    n.mode = M_FIGHT;
    n.a = 9;
    n.fuss = r.r(8, 14);
    speak(n, L_ANGRY, true);
    shout(n, .4f);
  }
  return i;
}
void own(int i, int car, bool keeps) {
  Npc &n = npc[i];
  n.role = RO_DRIVER;
  n.owns = car;
  n.ownGen = cars.v[car].gen;
  n.keeps = keeps;
  n.sceneT = 0;
}
// Something a passer-by may own: no cab, lorry or fire engine.
static bool private_(const Vehicle &c) {
  return c.kind != VK_CAB && c.kind != VK_LIMO && c.kind != VK_TRUCK && c.kind != VK_VAN && c.kind != VK_BUS && c.kind != VK_POLICE &&
         (c.kind < VK_EXT_FIRST || (vehMeta(c.kind).paintMode == PAINT_CIVIL && !vehMeta(c.kind).isHeavy && !vehMeta(c.kind).hasSiren));
}
// A parked car has been rammed. Now and then its owner is just walking by.
void rammed(int car, float mag, bool loud) {
  const Vehicle &c = cars.v[car];
  if (!private_(c)) return;
  if (mag < KERB_MAG || (kerbGen == c.gen && gTime >= kerbT && gTime - kerbT < 60) || ownerOf(car, c.gen) >= 0) return;
  kerbGen = c.gen;
  kerbT = gTime;
  if (!r.chance(loud ? KERB_LOUD : KERB_CHANCE) || players(RO_KERB) >= KERB_MAX || scenes() >= SCENE_MAX || !calm(c.p)) return;
  claim(car);
}
// Whoever is to drive a car away that nobody comes back for, and has to find a way to it.
void fetches(int i, int car) {
  act(i, RO_DRIVER, M_OWNER, SG_BACK);
  own(i, car, true);
  npc[i].want = std::max(npc[i].want, 1.5f);
}
int claim(int car) {
  const Vehicle &c = cars.v[car];
  int b = -1;
  float bd = 20;
  for (int i = 0; i < NPC_N; i++) {
    const Npc &n = npc[i];
    if (!idle(n) || n.mode != M_WALK || n.tourist || n.link < 0) continue;
    const float d = len(flat(n.p - c.p)) + (n.mate >= 0 ? 4 : 0);
    if (d > 3 && d < bd && W.clear(n.p + vec3{0, 1.6f, 0}, c.p + vec3{0, 1.7f, 0})) bd = d, b = i;
  }
  if (b < 0) return -1;
  Npc &n = npc[b];
  act(b, RO_KERB, M_OWNER, SG_OUT);
  n.owns = car;
  n.ownGen = c.gen;
  n.foe = PED_HERO;
  n.b = (float)r.i(3);
  n.meek = false;
  n.react = 1;
  look(n, c.p + vec3{0, .8f, 0}, 2);
  return b;
}
// On his own two feet, with free hands and nothing better to do.
bool idle(const Npc &n) const {
  return up(n) && !upset(n) && (!scenic(n) || pastime(n)) && !n.vendor && !n.puppet && !n.jog && n.post < 0 && n.car < 0 && !(n.kit & ~KT_LEFT) && !n.look.hold && n.want > 0 &&
         n.stun <= 0 && n.dread <= 0 && n.limp <= 0 && n.hp > .6f;
}
// What he says and does to somebody's face. at: who, dent: what he points at. turn: it is his to speak. u: seconds into it.
void argue(Npc &n, vec3 at_, vec3 dent, bool turn, float u, const Lines &l, float &face, float &arm, float &talk) {
  const float to = toYaw(at_ - n.p), dd = wrapPi(toYaw(dent - n.p) - to);
  look(n, at_, .15f);
  face = to;
  if (!turn) {
    gesture(n, (n.id + (int)n.sceneT / 4) % 3 == 0 ? HD_NONE : HD_FOLD, arm);
    return;
  }
  if (u > .1f && u < .4f) speak(n, l);
  const int kind = (n.id + (int)(n.sceneT / 3)) % 3;
  if (u < .9f)
    gesture(n, HD_NONE, arm), talk = 1;
  else if (kind == 0 && len(flat(dent - n.p)) > .7f) {  // there! He turns so that he can point at it with his right
    face = to + dd * (fabsf(dd) > .8f ? 1 - .7f / fabsf(dd) : 0);
    n.eye = dent;
    gesture(n, fabsf(wrapPi(n.yaw + n.gaze - to - dd)) < .35f || (n.hold == HD_POINT && n.phone > .3f) ? HD_POINT : HD_NONE, arm);
  } else
    gesture(n, kind == 1 || n.guts < .5f ? HD_WHAT : HD_FIST, arm);
}
void ownerMode(int i, float dt, float &speed, float &face, bool &turnTo, float &arm, float &talk) {
  Npc &n = npc[i];
  Vehicle &c = cars.v[n.owns];
  const vec3 dent = dentOf(c);
  const bool kerb = n.role == RO_KERB, him = n.foe == PED_HERO;
  const float late = kerb ? 21 : ROW_TIME + n.id % 4;
  if (n.stage < SG_BACK && (n.sceneT > late || !calm(n.p))) stage(n, SG_BACK);
  switch (n.stage) {
    case SG_OUT:
      if (kerb) {
        face = toYaw(c.p - n.p);
        n.eye = c.p + vec3{0, .8f, 0};
        n.eyeT = .3f;
        if (n.st - dt <= .35f && n.st > .35f) {
          speak(n, L_MYCAR, true);
          shout(n, .45f);
        }
        if (n.st > 1.1f) stage(n, SG_GO);
      } else {
        face = him ? toYaw(me - n.p) : toYaw(n.p - c.p);
        if (n.st > .75f + .15f * (n.id % 4)) stage(n, SG_GO);
      }
      break;
    case SG_GO:
      if (!kerb && c.door != 0) {  // slams it behind him
        c.door = n.st < .15f ? c.door : sgn(c.door) * std::max(0.f, fabsf(c.door) - dt * 4);
        if (c.door == 0) noiseAt(SX_DOOR, c.p, .55f);
      }
      if (!n.wayN && n.tries < 3) {
        wayTo(n, dent, .55f);
        n.tries++;
      }
      face = toYaw(dent - n.p);
      if (walk(n, dt, kerb ? 3.6f : n.meek ? 1.5f : 2.0f, speed) || n.tries >= 3 || n.st > 8) stage(n, SG_LOOK);
      turnTo = speed <= 0;
      break;
    case SG_LOOK:
      face = toYaw(dent - n.p);
      n.pet = dent;
      look(n, dent, .2f);
      gesture(n, len(flat(dent - n.p)) < 1.3f ? HD_DENT : n.b > .5f ? HD_HEAD : HD_WHAT, arm);
      if (n.st > 2.6f + .4f * (n.id % 4)) arm = 0;
      if (n.st - dt <= .9f && n.st > .9f) speak(n, L_DENT, true);
      if (n.st > 3.1f + .4f * (n.id % 4)) stage(n, n.meek && !kerb ? SG_BACK : SG_WOE);
      break;
    case SG_WOE: {
      const bool see = him ? len(n.p - me) < 24 : n.foeCar >= 0;
      face = toYaw((see && n.st > .5f ? him ? me : cars.v[n.foeCar].p : dent) - n.p);
      gesture(n, n.id % 3 == 0 ? HD_HEAD : HD_WHAT, arm);
      if (n.st > 1.9f) stage(n, SG_TALK);
      break;
    }
    case SG_TALK:
      confront(i, dt, dent, speed, face, turnTo, arm, talk);
      break;
    case SG_BACK: {
      if (!n.keeps) {  // the owner of a wreck or of a parked car leaves it where it is
        done(n);
        break;
      }
      const float sd = n.keeps ? outSide(c) : 0;
      gesture(n, HD_NONE, arm);
      if ((n.tries > 4 && len(flat(c.p - n.p)) < 6) || n.tries > 24 || n.sceneT > ROW_LONG + 26) {  // cannot get at it, or has better things to do
        if (sd != 0 && len(flat(doorOf(c, sd) - n.p)) < 4)
          stage(n, SG_IN);
        else
          done(n);
        break;
      }
      if (!n.wayN && (n.held -= dt) <= 0) {
        n.tries++;
        n.held = .8f;
        const float L = sd ? len(flat(doorOf(c, sd) - n.p)) : 0, rest = sd ? wayTo(n, doorOf(c, sd)) : 0;
        if (sd == 0 || (rest > .5f && rest > L - 1)) n.wayN = 0;  // far away he goes there bit by bit
        if (n.wayN) n.held = 0;
        n.mark = sd ? doorOf(c, sd) : c.p;
      }
      if (n.wayN && len(flat(n.mark - doorOf(c, sd ? sd : 1))) > .5f) n.wayN = 0;  // the car has been moved
      if (n.wayN && walk(n, dt, n.sceneT > ROW_LONG ? 3.2f : 1.9f, speed)) {
        if (len(flat(n.mark - n.p)) < .7f)
          stage(n, SG_IN);
        else
          n.wayN = 0;
      }
      turnTo = speed <= 0;
      face = toYaw(c.p - n.p);
      break;
    }
    case SG_IN: {
      const float sd = c.local(n.p).z < 0 ? -1.f : 1.f;
      face = toYaw(c.at({c.s().door.x + .5f, 0, 0}) - n.p);
      if (n.st - dt <= .1f && n.st > .1f) noiseAt(SX_DOOR, c.p, .5f);
      c.door = sd * homeSide(c) * smooth(.1f, .45f, n.st);
      gesture(n, HD_NONE, arm);
      if (n.st > 3) done(n);  // the traffic has not taken him
      break;
    }
    default:
      done(n);
  }
}
void confront(int i, float dt, vec3 dent, float &speed, float &face, bool &turnTo, float &arm, float &talk) {
  Npc &n = npc[i];
  const Vehicle &c = cars.v[n.owns];
  auto cry = [&](vec3 at_, float t) {  // he is getting away
    face = toYaw(at_ - n.p);
    gesture(n, HD_FIST, arm);
    if (n.st - dt <= .3f && n.st > .3f) speak(n, L_YOUDID), shout(n, .4f);
    if ((n.held += dt) < t) return;
    if (n.role == RO_KERB)  // nobody left to shout at: he stands there and laments
      n.foe = n.foeCar = -1, n.st = 0;
    else
      stage(n, SG_BACK);
  };
  auto approach = [&](vec3 to, float near_) {  // walks up to it, not far, and not after somebody who leaves
    if (len(flat(to - n.p)) < near_ || n.tries > 2) return true;
    if (!n.wayN) {
      n.tries++;
      n.mark = to;
      wayTo(n, to, near_);
    } else if (len(flat(n.mark - to)) > 1.3f)
      n.wayN = 0;
    if (!n.wayN || len(flat(n.p - c.p)) > 9) return true;
    const bool there = walk(n, dt, 1.7f, speed);
    turnTo = speed <= 0;
    if (there) n.tries = 9;
    return there;
  };
  if (n.foe == PED_HERO) {
    vec3 to = me, at_ = me;
    float near_ = 1.5f;
    if (hero.veh >= 0) {
      const Vehicle &q = cars.v[hero.veh];
      const vec3 seat = q.s().seat;
      at_ = q.at(seat);
      to = q.at({seat.x + .15f, 0, sgn(seat.z) * (q.s().half.z + .55f)});
      near_ = .25f;
    }
    if (hero.dead || len(at_ - n.p) > 15 || (spd > 3 && len(at_ - n.p) > 3.5f)) {
      cry(at_, 2.2f);
      return;
    }
    if (n.a <= 0) {
      if (!approach(to, near_)) return;
      n.a = 1;
    } else if (hero.veh < 0 && len(at_ - n.p) > 3 && spd < 1.5f && n.tries < 12)
      n.a = 0, n.tries = std::max(0, n.tries - 8), n.wayN = 0;
    argue(n, at_, dent, true, fmodf(n.st, 3.f), L_YOUDID, face, arm, talk);
    return;
  }
  if (n.foeCar < 0 || !cars.v[n.foeCar].on || cars.v[n.foeCar].gen != n.foeGen) {  // nobody to blame but himself
    face = toYaw(dent - n.p);
    look(n, dent, .2f);
    gesture(n, (int)(n.st / 2.5f) % 2 ? HD_HEAD : HD_NONE, arm);
    talk = n.hold ? 0 : 1;
    if (n.role == RO_KERB && n.st - dt <= 1 && n.st > 1) speak(n, L_MYCAR);
    if (n.st > (n.role == RO_KERB ? 9 : 5)) stage(n, SG_BACK);
    return;
  }
  const Vehicle &q = cars.v[n.foeCar];
  const int o = ownerOf(n.foeCar, n.foeGen);
  if (o >= 0) {
    Npc &m = npc[o];
    if (m.mode != M_OWNER || m.stage >= SG_BACK) {  // the last word
      if (n.held == 0) speak(n, L_ARGUE), n.held = .01f;
      face = toYaw(m.p - n.p);
      gesture(n, HD_NONE, arm);
      if ((n.held += dt) > 1.2f) stage(n, SG_BACK);
      return;
    }
    if (n.a <= 0) {
      if (!approach(m.p, 1.3f)) return;
      n.a = 1;
    } else if (len(m.p - n.p) > 2.4f && n.tries < 12 && m.a > 0)
      n.a = 0, n.tries = std::max(0, n.tries - 8), n.wayN = 0;
    if (const vec3 d = flat(n.p - m.p); len(d) < 1.05f && n.a > 0)  // not nose to nose
      for (float a : {0.f, .7f, -.7f, 1.4f, -1.4f})
        if (const vec3 u = yawDir(toYaw(d) + a); roomAt(n.p + u * .3f)) {
          n.think = 1;
          n.slow = 1;
          n.dir = u;
          speed = .7f;
          break;
        }
    const float T = 3.1f, u = fmodf(gTime + (i + o) * 1.7f, 2 * T);  // they take turns
    argue(n, m.p, (n.id + (int)(gTime / T)) % 2 ? dent : dentOf(q), (u < T) == (i < o) || m.stage != SG_TALK, u < T ? u : u - T, L_ARGUE, face, arm, talk);
    return;
  }
  if (q.driver < 0 || len(q.v) > 1.2f || len(q.p - n.p) > 12) {
    cry(q.p, 1.8f);
    return;
  }
  const vec3 seat = q.s().seat;
  if (n.a <= 0) {
    if (!approach(q.at({seat.x + .15f, 0, sgn(seat.z) * (q.s().half.z + .55f)}), .25f)) return;
    n.a = 1;
  }
  argue(n, q.at(seat), dent, true, fmodf(n.st, 3.4f), L_ARGUE, face, arm, talk);
}

// ---- helpers ----
static vec3 shoulderOf(const Skel &k, vec3 from) { return len(k.j[J_SHL] - from) < len(k.j[J_SHR] - from) ? k.j[J_SHL] : k.j[J_SHR]; }
Skel lying(const Npc &n) const { return rag[n.rag].skel(n.look); }
// Whoever lies there waits a little for somebody who is on his way.
bool awaits(const Npc &n) const {
  if (n.role != RO_HELPED || n.foe < 0) return false;
  const Npc &h = npc[n.foe];
  return h.role == RO_HELPER && h.mode == M_HELP && h.foe >= 0 && &npc[h.foe] == &n && ((h.stage == SG_GO && h.sceneT < 8) || (h.stage == SG_KNEEL && h.st < 2.4f));
}
int rescue(int v) {
  Npc &o = npc[v];
  if (players(RO_HELPER) >= HELP_MAX || scenes() + 2 > SCENE_MAX || !calm(o.p) || len(o.p - me) > 60) return -1;
  const Skel k = lying(o);
  const vec3 chest = k.j[J_CHEST], ax = flat(k.j[J_NECK] - k.j[J_PELVIS]), u = len(ax) > .05f ? norm(ax) : yawDir(o.yaw);
  if (o.p.y < W.ground(chest.x, chest.z, chest.y + .4f).y - .2f || waterY(chest) > chest.y) return -1;
  int tried = 0;
  int no[3];
  while (tried < 3) {
    int b = -1;
    float bd = 13;
    for (int i = 0; i < NPC_N; i++) {
      const Npc &n = npc[i];
      if (!idle(n) || i == v || n.guts < .45f || (n.mode != M_WALK && n.mode != M_GAWK && n.mode != M_GO && !(n.mode == M_STAND && pastime(n))) || fabsf(n.p.y - o.p.y) > 1) continue;
      if (std::find(no, no + tried, i) != no + tried) continue;
      if (const float d = len(flat(n.p - chest)); d > .8f && d < bd) bd = d, b = i;
    }
    if (b < 0) return -1;
    no[tried++] = b;
    Npc &n = npc[b];
    const float s0 = dot(n.p - chest, side(u)) > 0 ? 1.f : -1.f;
    for (float s : {s0, -s0}) {
      vec3 to = chest + side(u) * (s * .74f) + u * .05f;
      to.y = o.p.y;
      if (wayTo(n, to) > .12f) continue;
      act(b, RO_HELPER, M_HELP, SG_GO);
      wayTo(n, to);
      n.mark = to;
      n.foe = v;
      o.foe = b;
      o.role = RO_HELPED;
      o.sceneT = 0;
      look(n, chest, 2);
      return b;
    }
  }
  return -1;
}
// Somebody lies there: does anybody care? Asked once each time.
void plight(int i) {
  Npc &n = npc[i];
  if (n.asked || n.role || n.puppet || n.mood || n.car >= 0) return;
  n.asked = true;
  if (r.chance(HELP_CHANCE)) rescue(i);
}
void helpMode(int i, float dt, float &speed, float &face, bool &turnTo, float &arm, float &talk) {
  Npc &n = npc[i];
  if (n.foe < 0 || !npc[n.foe].on || (npc[n.foe].role != RO_HELPER && npc[n.foe].role != RO_HELPED) || npc[n.foe].foe != i || !calm(n.p) || n.sceneT > 32) {
    if (n.hold && n.phone > .1f && calm(n.p) && n.sceneT < 40) {  // up from his knees first
      gesture(n, HD_NONE, arm);
      face = n.yaw;
      return;
    }
    done(n);
    return;
  }
  Npc &o = npc[n.foe];
  if (n.role == RO_HELPED) {  // back on his feet
    face = toYaw(o.p - n.p);
    look(n, o.p + vec3{0, 1.5f, 0}, .2f);
    talk = o.stage == SG_WORD && n.st > 1.4f ? .9f : 0;
    if (n.st - dt <= 1.5f && n.st > 1.5f) speak(n, L_HELPED, true);
    return;
  }
  const bool down = o.rag >= 0;
  const Skel k = down ? lying(o) : Skel();
  const vec3 sh = down ? shoulderOf(k, n.p + vec3{0, 1, 0}) : o.p;
  switch (n.stage) {
    case SG_GO:
      face = toYaw(sh - n.p);
      look(n, sh, .2f);
      if (!down || o.mode == M_FLEE) {
        done(n);
        break;
      }
      if (!n.wayN) {
        if (++n.tries > 3) {
          done(n);
          break;
        }
        wayTo(n, n.mark);
      }
      if (n.st - dt <= .4f && n.st > .4f) speak(n, L_HELP, true);
      if (walk(n, dt, 3.1f, speed)) {
        if (len(flat(sh - n.p)) < 1.15f)
          stage(n, SG_KNEEL);
        else {  // he has rolled on meanwhile
          const vec3 u = norm(flat(n.p - sh));
          n.mark = sh + u * .72f;
          n.wayN = 0;
        }
      }
      turnTo = speed <= 0;
      break;
    case SG_KNEEL:
      face = toYaw(sh - n.p);
      n.pet = sh;
      gesture(n, HD_KNEEL, arm);
      if (!down) {
        stage(n, SG_RISE);
        break;
      }
      if (o.hp <= 0) {
        if (n.st - dt <= 1.6f && n.st > 1.6f) speak(n, L_FETCHHELP, true), shout(n, .45f);
        if (n.st - dt <= 5.2f && n.st > 5.2f) speak(n, L_FETCHHELP, true);
        if (n.st > 9 + n.id % 4) arm = 0;
        if (n.st > 9.8f + n.id % 4) done(n);
      } else {
        if (n.st - dt <= 1.2f && n.st > 1.2f) speak(n, L_HELP, true);
        if (rag[o.rag].upT > .35f) stage(n, SG_RISE);
      }
      break;
    case SG_RISE:  // up together
    case SG_WORD: {
      const vec3 near_ = down ? lerp(shoulderOf(k, n.p + vec3{0, 1, 0}), k.j[J_CHEST], .1f) - vec3{0, .10f, 0}
                              : o.p + side(yawDir(o.yaw)) * (.19f * sgn(dot(n.p - o.p, side(yawDir(o.yaw))))) + vec3{0, 1.13f * o.look.scale, 0};
      n.pet = damp(n.pet, near_, 9, dt);
      face = toYaw(o.p - n.p);
      look(n, o.p + vec3{0, 1.5f, 0}, .2f);
      const float d = len(flat(o.p - n.p));
      if (n.hold == HD_KNEEL && n.phone > .07f)
        arm = 0;
      else {
        if (d > .74f && d < 3 && n.st < 6) {
          n.think = 1;
          n.slow = 1;
          n.dir = norm(flat(o.p - n.p));
          speed = std::min(1.1f, (d - .60f) * 2.5f);
        }
        if (n.stage == SG_RISE || n.st < 2.3f)
          gesture(n, HD_STEADY, arm);
        else
          gesture(n, HD_NONE, arm);
      }
      if (n.stage == SG_RISE) {
        if (!down && o.mode == M_HELP) stage(n, SG_WORD);
        if (n.st > 8) done(n);
        break;
      }
      talk = n.st > 2.9f ? .8f : 0;
      if (n.st - dt <= 3.1f && n.st > 3.1f) speak(n, L_HELP);
      if (n.st > 4.6f) {
        done(o);
        done(n);
      }
      break;
    }
    default:
      done(n);
  }
}

// ---- vendors ----
// His cart has been knocked over: no more sausages, and nobody queues for them.
void cartGone(int i, vec3 cart) {
  Npc &n = npc[i];
  n.vendor = false;
  n.site = -1;
  for (Site &s : sites)
    if ((s.kind == ST_VEND || s.kind == ST_COUNTER) && len(s.p - n.home) < 3) {
      const int k = s.who;
      s.who = -1;
      s.cool = 1e9f;  // until the next survey, which leaves it out
      if (k >= 0 && k != i && npc[k].on) {
        Npc &m = npc[k];
        m.site = -1;
        if (m.mode == M_GO || m.mode == M_ACT) resume(m), startle(m, n.p, .7f);
      }
    }
  n.pet = cart;
  n.mark = n.home + norm(flat(n.home - cart)) * .55f;  // a step back from the wreckage
  n.role = RO_VENDOR;
  n.sceneT = 0;
  if (up(n) && !upset(n) && n.dread <= 0) act(i, RO_VENDOR, M_OWNER, SG_WOE);
}
void cartHit(int i, vec3 from) {
  Npc &n = npc[i];
  if (n.role || !up(n) || upset(n) || n.barkCd > 0) return;
  act(i, RO_VENDOR, M_OWNER, SG_FIST);
  n.barkCd = 5;
  n.react = .8f;
  n.eye = from;
  n.foe = len(me - from) < 5 ? PED_HERO : -1;
}
static bool cartBroken(vec3 home, vec3 &cart) {
  bool any = false;
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && t->dist(home) < 2)
      for (int k = t->prop0; k < t->prop0 + t->nprop; k++) {
        const Prop &q = W.props[k];
        if ((q.kind == PR_HOTDOG || q.kind == PR_CART) && len(q.p - home) < 1.6f) {
          if (!q.broken) return false;
          any = true;
          cart = q.p;
        }
      }
  return any;
}
void vendorMode(int i, float dt, float &speed, float &face, bool &turnTo, float &arm, float &talk) {
  Npc &n = npc[i];
  const vec3 cart = n.pet;
  const vec3 him = n.foe == PED_HERO && len(me - n.p) < 14 ? me : n.eye;
  switch (n.stage) {
    case SG_FIST:
      face = toYaw(him - n.p);
      look(n, him, .2f);
      gesture(n, n.st < 3 ? HD_FIST : HD_NONE, arm);
      if (n.st - dt <= .25f && n.st > .25f) speak(n, L_CART, true), shout(n, .5f);
      if (n.st > 3.6f) {
        const float yaw = n.site >= 0 && n.site < (int)sites.size() ? sites[n.site].yaw : n.yaw;
        n.role = RO_NONE;
        resume(n);
        n.face = yaw;
      }
      break;
    case SG_GO:  // back to it after he ran
      if (!n.wayN) {
        if (n.tries++ < 3)
          wayTo(n, n.mark, .8f);
        else
          stage(n, SG_WOE);
      }
      if (n.stage == SG_GO && walk(n, dt, 2, speed)) stage(n, SG_WOE);
      turnTo = speed <= 0;
      break;
    case SG_WOE:
      face = toYaw(cart - n.p);
      look(n, cart, .2f);
      gesture(n, HD_WHAT, arm);
      if (n.st - dt <= .4f && n.st > .4f) speak(n, L_CARTGONE, true), shout(n, .5f);
      if (n.st > 2.6f) stage(n, SG_TALK);
      break;
    case SG_TALK: {
      const float u = fmodf(n.st, 9.f);
      const bool him_ = len(me - n.p) < 9 && u > 5.5f;
      face = toYaw((him_ ? me : cart) - n.p);
      look(n, him_ ? me + vec3{0, 1.4f, 0} : cart, .2f);
      gesture(n, u < 3 ? HD_HEAD : u < 5.5f ? HD_NONE : him_ ? HD_FIST : HD_WHAT, arm);
      talk = u > 3.5f && u < 5.5f ? 1.f : 0.f;
      if (fmodf(n.st, 4.5f) - dt <= 3.6f && fmodf(n.st, 4.5f) > 3.6f) speak(n, him_ ? L_CART : L_CARTGONE);
      if (n.sceneT > 17 + n.id % 5) done(n);
      break;
    }
    default:
      done(n);
  }
}

// ---- dogs ----
// Something on small loud wheels comes past within R of p: the player on his board, or one of the skaters. at_: the nearest.
bool boardNear(vec3 p, float R, vec3 &at_) const {
  bool any = false;
  auto test = [&](vec3 q, float v) {
    const float d = len(flat(q - p));
    if (v < 1.2f || fabsf(q.y - p.y) > 1.5f || d > R) return;
    R = d;
    at_ = q;
    any = true;
  };
  if (hero.mode == PM_BOARD) test(me, spd);
  for (int i = 0; i < NPC_N; i++)
    if (rolling(i)) test(npc[i].p, ride[i].v);
  return any;
}
static bool dogMinds(const Npc &n) { return (n.id * 37 + 11) % 100 < (int)(DOG_CHANCE * 100); }
// The dog goes for it as far as the leash lets him. False when he has nothing of the kind in mind.
bool dogPulls(Npc &n, float dt) {
  n.barkCd -= dt;
  vec3 at_;
  if (n.bark <= 0) {
    if (n.barkCd > 0 || !dogMinds(n) || !up(n) || upset(n) || !boardNear(n.pet, 5.5f, at_)) return false;
    n.bark = r.r(2.4f, 4);
    n.barkIn = r.r(.05f, .25f);
    n.barkCd = r.r(16, 34);
    if (r.chance(.6f)) speak(n, r.chance(.25f) ? L_DOG : L_PULL);
  }
  if (!up(n) || upset(n) || !boardNear(n.pet, 11, at_)) n.bark = std::min(n.bark, .3f);
  n.bark -= dt;
  const float z = petSize(n.id);
  if (boardNear(n.pet, 14, at_)) n.petYaw += wrapPi(toYaw(at_ - n.pet) - n.petYaw) * (1 - expf(-9 * dt)), n.from = at_;
  if ((n.barkIn -= dt) <= 0) {
    n.barkIn = r.chance(.3f) ? r.r(.55f, .9f) : r.r(.24f, .38f);
    noiseAt(SX_BARK, n.pet, .20f + .16f * z, (1.62f - .62f * z) * r.r(.95f, 1.05f));
    n.petV = 1.3f;                                   // a lunge
    n.slide += norm(flat(n.pet - n.p)) * (.30f * z);  // and he feels it in the arm
  }
  const float leash_ = 1.62f - .33f * z;
  const vec3 d = flat(n.pet - n.p), u = norm(flat(n.from - n.p)), g = n.p + u * leash_;
  n.petV = damp(n.petV, 0, 7, dt);
  const vec3 mv_ = flat(g - n.pet);
  const float L = len(mv_), v = std::min(L * 6, 3.4f);
  if (L > .01f) n.pet += mv_ * (std::min(v * dt, L) / L);
  n.pet += u * ((n.petV - .45f) * dt * (len(d) < leash_ + .05f ? .8f : 0));
  if (const vec3 e = flat(n.pet - n.p); len(e) > leash_ + .1f) n.pet = vec3{n.p.x, n.pet.y, n.p.z} + e * ((leash_ + .1f) / len(e));
  vec3 nn;
  if ((tick + n.id) % 4 == 0) {
    W.collide(n.pet, .17f, .3f, .6f, nn);
    n.pet.y = damp(n.pet.y, W.ground(n.pet.x, n.pet.z, n.p.y + .5f).y, 14, dt * 4);
  }
  n.petPh += (v + n.petV * 1.5f) * dt * 7.6f / z;
  return true;
}
// Whoever is at the other end of the leash.
void dogHeld(Npc &n, float &speed, float &face, bool &turnTo, float &arm) {
  if (n.bark > 0 && (n.hold == HD_NONE || n.hold == HD_TUG)) {
    speed *= .1f;
    turnTo = true;
    face = toYaw(n.pet - n.p);
    if (n.eyeT < .1f) look(n, n.pet, .2f);
    gesture(n, HD_TUG, arm);
  } else if (n.hold == HD_TUG)
    gesture(n, HD_NONE, arm);
}

// ---- for all of them ----
void sceneHear(const Event &e) {  // every event of the tick, after hear() has dealt with it
  pastimeHear(e);
  if (e.type == EV_SHOT || e.type == EV_EXPLODE) {
    dangerP = e.p;
    dangerT = gTime;
  } else if (e.type == EV_CRASH && e.who >= 0 && e.who < VEH_MAX) {
    note(e);
    if (e.mag > 1.8f)
      for (int i = 0; i < NPC_N; i++)
        if (npc[i].on && npc[i].vendor && len(e.p - npc[i].home) < 2.6f) cartHit(i, cars.v[e.who].p);
  } else if (e.type == EV_PROP && e.who >= 0 && e.who < (int)W.props.size()) {
    const Prop &q = W.props[e.who];
    if (q.kind == PR_HOTDOG || q.kind == PR_CART)
      for (int i = 0; i < NPC_N; i++)
        if (npc[i].on && npc[i].vendor && len(npc[i].home - q.p) < 1.6f) cartGone(i, q.p);
  }
}
void sceneStep(float dt) {
  pastimeStep(dt);
  skaterStep(dt);
  for (int i = 0; i < NPC_N; i++) {
    Npc &n = npc[i];
    if (!n.on) continue;
    if (n.rag < 0)
      n.asked = false;
    else if (rag[n.rag].upT < 0 && (rag[n.rag].settled() || rag[n.rag].t > 2.2f))
      plight(i);
    if (n.vendor) {
      if (!(n.kit & KT_DOG)) n.barkCd -= dt;
      if (vec3 b; (tick + i) % 12 == 0 && n.barkCd <= 0 && n.mode == M_STAND && !n.role && up(n) && boardNear(n.p, 4.5f, b)) {
        n.barkCd = r.r(20, 45);
        look(n, b, 2.5f);
        if (r.chance(.6f)) speak(n, sayWheels());
      }
      if (vec3 cart; (tick + i) % 40 == 0 && cartBroken(n.home, cart)) cartGone(i, cart);
    }
    if (!n.role) continue;
    n.sceneT += dt;
    if ((n.hp <= 0 && n.role != RO_HELPED) || (n.vendor && n.mode != M_OWNER)) {
      n.role = RO_NONE;
      n.owns = -1;
      continue;
    }
    if (n.role == RO_HELPED) {
      if (n.foe < 0 || npc[n.foe].role != RO_HELPER || npc[n.foe].foe != i) {  // left to himself
        n.role = RO_NONE;
        if (n.mode == M_HELP) resume(n);
        continue;
      }
      if (n.rag < 0 && calm(n.p)) n.dread = 0;
    }
    if (n.role == RO_DRIVER || n.role == RO_KERB) {
      const Vehicle &c = cars.v[std::max(0, n.owns)];
      const bool gone = n.owns < 0 || !c.on || c.gen != n.ownGen;
      if (!gone && hero.veh == n.owns) {  // and now he takes it as well
        const int car = n.owns;
        n.role = RO_NONE;
        n.owns = -1;
        n.keeps = false;
        if (n.rag >= 0 || n.mode == M_DOWN)
          n.car = car;
        else if (!upset(n) && len(n.p - c.p) < 45) {
          n.car = car;
          n.mode = M_CHASE;
          n.hold = HD_NONE;
          n.t = n.a = n.b = 0;
          n.fuss = 6 + 12 * n.guts;
          speak(n, robbed(car), true);
          shout(n, .5f);
        } else if (n.mode == M_OWNER)
          resume(n);
        continue;
      }
      if (gone || c.wrecked || c.fireT > 0 || c.driver >= 0 || n.sceneT > 80) {
        if (n.mode == M_OWNER) {
          done(n);
          if (!gone && (c.fireT > 0 || c.wrecked)) n.dread = .2f, n.from = c.p, n.fuss = 7, n.lines = &L_BOOM;
        }
        n.role = RO_NONE;
        n.owns = -1;
        continue;
      }
    }
    if (n.mode == M_OWNER || n.mode == M_HELP || n.rag >= 0 || n.dread > 0) continue;
    if (n.mode != M_WALK && n.mode != M_STAND) {
      if (n.sceneT > 80 || n.mode == M_DOWN) n.role = RO_NONE, n.owns = -1;
      continue;
    }
    // something has come between: he ran, fell or fought, and is himself again
    if (n.role == RO_DRIVER && n.keeps && len(n.p - cars.v[n.owns].p) < 60) {
      if (!calm(n.p) || !calm(cars.v[n.owns].p)) continue;
      const float t = n.sceneT;
      act(i, RO_DRIVER, M_OWNER, SG_BACK);
      n.sceneT = std::min(t, ROW_LONG);
      n.limp = 0;
    } else if (n.role == RO_KERB && n.sceneT < 18 && len(n.p - cars.v[n.owns].p) < 30 && calm(n.p)) {
      const float t = n.sceneT;
      act(i, RO_KERB, M_OWNER, SG_GO);
      n.sceneT = t;
    } else if (n.role == RO_VENDOR && n.sceneT < 45 && len(n.p - n.mark) < 40) {
      if (!calm(n.p)) continue;
      const vec3 m = n.mark;
      act(i, RO_VENDOR, M_OWNER, SG_GO);
      n.mark = m;
    } else if (n.role == RO_HELPED && n.hp > 0 && n.foe >= 0 && npc[n.foe].role == RO_HELPER && npc[n.foe].foe == i && npc[n.foe].mode == M_HELP) {
      const int o = n.foe;
      act(i, RO_HELPED, M_HELP, SG_WORD);
      n.foe = o;
    } else {
      n.role = RO_NONE;
      n.owns = -1;
    }
  }
}
void sceneMode(int i, float dt, float &speed, float &face, bool &turnTo, float &arm, float &talk) {  // the turn of somebody M_OWNER, M_HELP or M_ERRAND
  Npc &n = npc[i];
  n.st += dt;
  turnTo = true;
  if (n.role == RO_HELPER || n.role == RO_HELPED)
    helpMode(i, dt, speed, face, turnTo, arm, talk);
  else if (n.role == RO_VENDOR)
    vendorMode(i, dt, speed, face, turnTo, arm, talk);
  else if (n.role)
    ownerMode(i, dt, speed, face, turnTo, arm, talk);
  else
    resume(n);
}
