// The golf club's people: parties that play the holes with real balls, others on the range and the practice green, the starter, the cart attendant and the
// greenkeeper on a mower. The guests on the terrace are ordinary people on ordinary seats. What they look like: golf_poses.inl and golfDraw.
static constexpr int GOLF_MAX = 11, GOLF_PARTIES = 2;                       // of them near the player: they count among the SCENE_MAX
static constexpr float GOLF_IN = 138, GOLF_OUT = 190, GOLF_CARTS = 2;       // out of sight beyond the first, sent home beyond the second
static constexpr int GOLF_STAND = 320;                                      // Vehicle::stand of the carts that members drive round the course
enum GolfJob { GJ_NONE, GJ_PLAY, GJ_RANGE, GJ_PUTT, GJ_STARTER, GJ_BARN, GJ_MOWER };
enum GolfStage { GS_IDLE, GS_GO, GS_LINE, GS_SWING, GS_HOLD };
struct Golfer {
  int id = -1, job = GJ_NONE, party = -1, seat = 0, stage = GS_IDLE, club = 0, strokes = 0, spot = 0, tries = 0;
  bool holed = false, teed = false, down = false, flying = false, trying = false, left = false, parked = false;
  float t = 0, len = 1, away = 0, aim = 0, far_ = 0, size = 0, swing = 0, skill = 1, rest = 0, detour = 0, aimT = 0, farT = 0, best = 1e9f, aimB = 0, farB = 0;
  vec3 ball, bag, want, step;
  GolfBall shot, trial;  // trial: the stroke as he pictures it while he stands over the ball
} golfer[NPC_N];          // good while id is his
struct GolfParty {
  bool on = false, teeing = true;
  int hole = 0, n = 0, turn = -1, who[4] = {-1, -1, -1, -1};
  float wait = 0, held = 0, blocked = 0;
} golfParty[GOLF_PARTIES];
float golfSay = 0, golfHorn = 0;
int golfHoles = 0, golfStrokes = 0;  // played to the end so far, for the test

static bool golfs(const Npc &n) { return n.act == AC_GOLF; }
const Golfer *golferOf(int i) const { return npc[i].on && golfer[i].id == npc[i].id ? &golfer[i] : nullptr; }
int golfers() const;
static float golfing() { return between(gEnv.hour, 5.9f, 7.4f, 16.6f, 18.1f) * smooth(.75f, .25f, gEnv.rain); }
static Look golferLook(Rng &r);
static Look clubLook(Rng &r, int job);
static vec3 fairwayAt(int hole, float s, float side_, vec3 *dir = nullptr);
static bool dryWay(vec3 a, vec3 b);

int newGolfer(vec3 p, float yaw, int job, const Look &k);
bool startParty(bool now);
void golfStaff(bool now);
void golfPlan(int i);
void golfDream(int i, int steps);
bool lineClear(int i) const;
void golfSwing(int i, float dt, float &face, float &arm);
void golfWalk(int i, vec3 to);
void golfAct(int i, float dt, float &face, float &arm, float &talk);
void golfRound(GolfParty &p, int which, float dt);
vec3 golfPlace(const GolfParty &p, int i) const;
void golfFlight(int i, float dt);
void golfDanger(const GolfBall &b, int hitter);
void golfMower(int i, float dt);
void golfCarts();
void golfLost(int i);
void golfStep(float dt);
void golfClap(vec3 at, bool good);
void golfWrite(const Npc &n, NpcS &o) const;
void golfDraw(MB &b, const Snap &s, const View &v);
