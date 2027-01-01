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
int scenes() const;
int players(int role) const;
int rows() const;
// No shots or explosions around here lately, and the police are not after anybody.
bool calm(vec3 p) const { return hero.heat <= 1 && !(gTime >= dangerT && gTime - dangerT < 12 && len(p - dangerP) < 80); }

// ---- a way around cars ----
// What stands about within reach of a place, and a search on a small grid between it all, for those who walk among cars where no pavement leads them.
struct Yard {
  const Solid *sol[64];
  const Vehicle *car[24];
  int ns = 0, nc = 0;
  float y = 0;
  bool free(vec3 p, float pad) const;
  bool open(vec3 a, vec3 b, float pad) const;
};
static Yard yard(vec3 c, float R);
static bool roomAt(vec3 p, float pad = .27f) { return yard(p, 1.f).free(p, pad); }
static float wayTo(Npc &n, vec3 goal, float reach = .2f, float floor = -1e6f);
bool coming(const Npc &n, vec3 p) const;
bool walk(Npc &n, float dt, float pace, float &speed);
static void stage(Npc &n, int s);
static void gesture(Npc &n, int hold, float &arm);
void done(Npc &n);
void act(int i, int role, int mode, int st);

void note(const Event &e);
vec3 dentOf(const Vehicle &c) const;
static vec3 doorOf(const Vehicle &c, float sd);
static float homeSide(const Vehicle &c) { return c.s().door.z < 0 ? -1.f : 1.f; }
static float outSide(const Vehicle &c);
int ownerOf(int car, uint32_t gen) const;
int owner(int car, uint32_t gen, int &who) const;
const Npc *shouter(int car, uint32_t gen) const;
bool visited(int car, uint32_t gen) const { return shouter(car, gen); }
bool mayRow(vec3 p) const { return calm(p) && rows() < ROW_MAX && scenes() + 2 <= SCENE_MAX && len(p - me) < 80; }
int getsOut(int car, float sd, const Look &k, bool keeps, bool him);
void own(int i, int car, bool keeps);
// Something a passer-by may own: every car, whatever its paint, but no cab, lorry, fire engine or company car.
static bool private_(const Vehicle &c) {
  if (c.kind >= VK_EXT_FIRST) {
    const VehExtMeta &m = vehMeta(c.kind);
    return c.s().cls == VC_CAR && !m.isService && !m.isTaxi && !m.isHeavy && !m.hasSiren;
  }
  return c.kind != VK_CAB && c.kind != VK_LIMO && c.kind != VK_TRUCK && c.kind != VK_VAN && c.kind != VK_BUS && c.kind != VK_POLICE;
}
void rammed(int car, float mag, bool loud);
void fetches(int i, int car);
int claim(int car);
// On his own two feet, with free hands and nothing better to do.
bool idle(const Npc &n) const {
  return up(n) && !upset(n) && (!scenic(n) || pastime(n)) && !n.vendor && !n.puppet && !n.jog && n.post < 0 && n.car < 0 && !(n.kit & ~KT_LEFT) && !n.look.hold && n.want > 0 &&
         n.stun <= 0 && n.dread <= 0 && n.limp <= 0 && n.hp > .6f;
}
void argue(Npc &n, vec3 at_, vec3 dent, bool turn, float u, const Lines &l, float &face, float &arm, float &talk);
void ownerMode(int i, float dt, float &speed, float &face, bool &turnTo, float &arm, float &talk);
void confront(int i, float dt, vec3 dent, float &speed, float &face, bool &turnTo, float &arm, float &talk);

// ---- helpers ----
static vec3 shoulderOf(const Skel &k, vec3 from) { return len(k.j[J_SHL] - from) < len(k.j[J_SHR] - from) ? k.j[J_SHL] : k.j[J_SHR]; }
Skel lying(const Npc &n) const { return rag[n.rag].skel(n.look); }
bool awaits(const Npc &n) const;
int rescue(int v);
void plight(int i);
void helpMode(int i, float dt, float &speed, float &face, bool &turnTo, float &arm, float &talk);

void cartGone(int i, vec3 cart);
void cartHit(int i, vec3 from);
static bool cartBroken(vec3 home, vec3 &cart);
void vendorMode(int i, float dt, float &speed, float &face, bool &turnTo, float &arm, float &talk);

bool boardNear(vec3 p, float R, vec3 &at_) const;
static bool dogMinds(const Npc &n) { return (n.id * 37 + 11) % 100 < (int)(DOG_CHANCE * 100); }
bool dogPulls(Npc &n, float dt);
void dogHeld(Npc &n, float &speed, float &face, bool &turnTo, float &arm);

void sceneHear(const Event &e);
void sceneStep(float dt);
void sceneMode(int i, float dt, float &speed, float &face, bool &turnTo, float &arm, float &talk);
