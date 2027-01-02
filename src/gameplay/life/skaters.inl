// Skaters who are not the player: a few of them share a park, take turns on the lines of skater_spots.inl, rest at the side and watch each other. A rider follows
// his line and takes height and slope from the ground; he is no simulation like the player's own Skater. The bodies are in skater_poses.inl.
static constexpr float RUN_REST = 5,  // seconds that they leave a park to the player after his last combo
    RIDE_G = 9.8f, TRACK_STEP = .15f;
enum RideStage { RS_REST, RS_SIT, RS_FETCH, RS_LIFT, RS_HOME, RS_TO_LINE, RS_DOWN, RS_MOUNT, RS_ROLL, RS_OFF, RS_RUNOUT, RS_LEAVE, RS_RISE };
// REST, SIT: at his place by the side. FETCH: walks to his board. LIFT: takes it into his hand. HOME: carries it to his place. TO_LINE: carries it to where he
// starts. DOWN: puts it on the ground. MOUNT, OFF: steps on and off. RUNOUT: has jumped off and runs until he has lost his speed. LEAVE: goes home. RISE: gets up from where he sits
struct Track {
  std::vector<vec2> p;
  std::vector<int> cue;  // where a trick may start, as an index into p; the negative ones are on top of something
  bool closed = false;
  float length() const { return TRACK_STEP * (float)(closed ? p.size() : p.size() - 1); }
  vec2 at(float s) const;
  vec3 dir(float s) const {
    const vec2 a = at(s - .12f), b = at(s + .12f);
    return norm(vec3{b.x - a.x, 0, b.y - a.y});
  }
  float bend(float s) const { return wrapPi(toYaw(dir(s + .25f)) - toYaw(dir(s - .25f))) / .5f; }  // of the curve, 1/m, to the right above 0
  void lay(const std::vector<vec2> &q, bool closed_);
};
struct Ride {  // what a skater has to remember, by the slot of npc; good while id is his
  int id = -1, park = 0, line = -1, stage = RS_REST, spot = 0, trick = TK_NONE, next = TK_NONE, tricks = 0, deck = 0, laps = 0, style = 0;
  bool goofy = false, back = false, fails = false, eager = true, own = false, held = false;
  float s = 0, v = 0, t = 0, len = 1, push = 0, u = 0, dur = 1, low = 0, lowV = 0, dip = 0, lean = 0, nose = 0, vy = 0, y0 = 0, wait = 0, skill = .6f, wide = 0, stuck = 0, side = 0;
  vec3 brd, brdV, up{0, 1, 0}, body{0, 1, 0}, vel, goal;
  float brdYaw = 0;
  Track way;  // own: a stretch from his place to a line or back
} ride[NPC_N];
bool playerRun = false;  // the player is in a timed session or in the middle of a combo; set before every step
float runT = 0;          // how much longer they stay out of his way

bool skates(const Npc &n) const {
  const ptrdiff_t k = &n - npc;
  return k >= 0 && k < NPC_N && n.on && ride[k].id == n.id;
}
bool rolling(int i) const { return npc[i].on && ride[i].id == npc[i].id && npc[i].mode == M_SKATE && npc[i].rag < 0 && ride[i].stage == RS_ROLL; }
int skaters() const;
static const Track &lineOf(int park, int line);
const Track &trackOf(const Ride &q) const { return q.own ? q.way : lineOf(q.park, q.line); }
static vec3 parkAt(int k) { return {PARKS[k].x, PARKS[k].y, PARKS[k].z}; }
static float groundAt(float x, float z, float y) { return W.ground(x, z, y).y; }
static vec3 restAt(int park, int k);
static float floorOf(int k) { return restAt(k, PARKS[k].rest[1].sit ? 0 : 1).y; }
static vec3 parkMiddle(int park) { return parkAt(park) + (park ? vec3{0, 0, 0} : vec3{23, 0, 26}); }

// ---- what they say ----
#define TALK(name, ...)                                    \
  static const Lines &name() {                             \
    static const char *const v[] = {__VA_ARGS__};          \
    static const Lines l{v, (int)(sizeof v / sizeof *v)};  \
    return l;                                              \
  }
TALK(sayWheels, "Not on my sidewalk!", "Watch the cart!", "Those wheels! All day with those wheels!", "Hey, Evel Knievel! Slow it down!", "You want a hot dog or a hospital?")
TALK(sayProps, "Yeah, dude!", "So clean.", "Stomped it!", "Bolts!", "Finally!", "Do it switch!", "Shoulda been filming.", "That's going in the video.")
TALK(sayFell, "I'm good. I'm good.", "Ow. Elbow.", "I had that!", "My board shot out!", "One more. I almost had it.", "Landed on my pager.")
TALK(sayLounge, "My turn after him.", "New bearings. Listen to that.", "My mom thinks I'm at the library.", "You see that new video part?", "These shoes had soles last week.", "Who's got wax?",
     "Security's cool here. Mostly.", "I'm just resting. Shut up.", "Rail's still wet.")
TALK(sayMakeWay, "Heads up! Let him go!", "Clear it! He's got a line!", "Go, go, go!", "All yours, man!")
#undef TALK

// ---- who ----
static float skating_() { return between(gEnv.hour, 9.5f, 11.5f, 21.5f, 23.3f) * smooth(.28f, .15f, gEnv.rain); }
static Look riderLook(Rng &r);
bool spotFree(int park, int k, int but = -1) const;
int restSpot(int park, vec3 from, int but) const;
bool lineFree(int park, int line, int but) const;
void skaterStaff(bool now);

bool inLine(vec3 p, float pad) const;
bool crossesLine(vec3 a, vec3 b, float pad) const;
vec3 aside(const Npc &n) const;

void to(Ride &q, int stage_, float len_ = 1);
static void layWay(Npc &n) { n.wayN = n.wayAt = 0, n.st = 1, n.held = 0, n.think = 1; }
void settleDown(int i);
void home(int i);
static void perform(Ride &q, int k, float dur);
void letGo(int i, vec3 v);
bool stroll(int i, float dt, float reach, float pace);
void feet(int i, float dt, float turn = 6);

bool rollable(const Track &w, float y) const;
static void curve_(Track &w, vec3 a, vec3 da, vec3 b, vec3 db);
bool rollHome(int i, bool hurry);
bool startOf(int i, int line, vec3 &at_, float &s) const;

// ---- on the board ----
struct Feel {
  float y, slope;
  vec3 up;
};
static Feel feel(vec3 p, vec3 f);
float ahead(int i, float far_) const;
void bail(int i, bool hard);
static const Snap &gLastSnap();
NpcS shot_(int i) const;
void stomped(int i, bool good);
void roll(int i, float dt);
void loose(int i, float dt);

static float approachTo(float a, float b, float d) { return a < b ? std::min(b, a + d) : std::max(b, a - d); }
bool skate(int i, float dt, bool bailed);
void skaterStep(float dt);
void skateWrite(const Npc &n, NpcS &o) const;
void sceneWrite(const Npc &n, NpcS &o) const {  // the last word on what the snapshot says of him
  pastimeWrite(n, o);
  skateWrite(n, o);
  golfWrite(n, o);
}
void sceneDraw(MB &b, const Snap &s, const View &v) {  // what draw() does not: the boards
  pastimeDraw(b, s, v);
  boardsDraw(s, v);
  golfDraw(b, s, v);
}
void boardsDraw(const Snap &s, const View &v);
