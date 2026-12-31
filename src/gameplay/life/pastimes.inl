// Pastimes at the river and in the parks: anglers, chess players, pigeon feeders, joggers who stretch and tai chi groups, with their places.
// The bodies and the gear are in pastime_poses.inl, which also tells what each of them keeps in the snapshot.
#include "pastime_spots.inl"
static constexpr int PASTIME_MAX = 8,                                         // of the SCENE_MAX: the rest is for what happens in the street
    ANGLER_MAX = 5, CHESS_MAX = 6, FEEDER_MAX = 2, STRETCH_MAX = 2, TAI_MAX = 6;
static constexpr float FISH_LUCK = .18f, GEAR_TIME = 240;                    // that a cast brings a fish; seconds that things left behind stay at most
enum FishStage { FS_WAIT, FS_NIBBLE, FS_FIGHT, FS_LAND, FS_SHOW, FS_STOW, FS_FREE, FS_REEL, FS_BAIT, FS_BACK, FS_THROW, FS_PACK, FS_GONE };
// NIBBLE: the tip twitches. LAND: out of the water and over the rail. STOW: into the bucket. FREE: back into the river. BACK, THROW: the cast. GONE: on his way
// home with everything on his shoulder
enum ChessMode { CM_PLAY, CM_SETUP, CM_PACK, CM_OVER };
struct Past {  // what somebody at a pastime has to remember, by the slot of npc; good while id is his
  int id = -1, act = AC_NONE, stage = 0, style = 0, foe = -1, game = 0, ply = 0, mode = 0;
  bool fish = false, caught = false, white = false, packed = false, quits = false;
  float t = 0, len = 1, held = 0, hand = 0, lean = 0, leanT = 0, u = 0, yaw = 0, pace = 1;
  vec3 home, a, b;  // home: his place. a: where the line goes in. b: where the hook was when it was let go
} past[NPC_N];
struct Left {
  int hold = HD_NONE, item = 0, id = 0;
  float t = 0, yaw = 0, ply = 0;
  vec3 p, pet;
} left_[10];  // gear that somebody dropped or left standing when he ran

static bool pastime(const Npc &n) { return n.act >= AC_FISH && n.act <= AC_TAICHI && !n.role; }
static int holdFor(int act) { return act == AC_FISH ? HD_ROD : act == AC_CHESS ? HD_CHESS : act == AC_CRUMBS ? HD_CRUMBS : act == AC_STRETCH ? HD_STRETCH : HD_TAICHI; }
int doing(int act) const;
bool roomFor(int more) const { return doing(0) + more <= PASTIME_MAX && scenes() + more <= SCENE_MAX; }

// ---- what they say ----
#define TALK(name, ...)                                    \
  static const Lines &name() {                             \
    static const char *const v[] = {__VA_ARGS__};          \
    static const Lines l{v, (int)(sizeof v / sizeof *v)};  \
    return l;                                              \
  }
TALK(sayFish, "Shh. They can hear you.", "Been here since five. Got a boot.", "It's not about the fish.", "My wife thinks I'm at the dentist.", "Tide's turning. Any minute now.",
     "You should've been here in '88.", "I don't eat 'em. I'm not crazy.", "Used a bagel once. Best day of my life.", "The stripers are running. Just not here.",
     "That's not a bite. That's a tire.", "Quietest spot in Manhattan.", "Keep your shadow off the water.")
TALK(sayBite, "Hey! HEY! I got one!", "Oh, he's a fighter!", "Come to papa!", "That's no tire!", "Easy... easy...", "Somebody get a net! Nobody's got a net?")
TALK(sayCatch, "Look at the size of 'im!", "Now THAT'S a striper!", "Who said there's nothing in this river?", "Take a good look, pal!", "Eleven inches! Call it twenty.",
     "He's got more teeth than my brother-in-law.")
TALK(sayFree, "Go on. Tell your friends.", "Back you go. I've read the signs.", "See you next year, buddy.", "You're too young. Get out of here.")
TALK(sayOther, "Would you look at that!", "What're you using? Worms?", "Beginner's luck.", "I warmed that one up for you.", "Mine was bigger.")
TALK(sayChess, "You sure about that?", "Take your time. I'm retired.", "I saw this in Leningrad.", "My grandson plays faster. He's four.", "Mm-hm. Mm-hm.", "Touch it, you move it.",
     "I'm thinking. This is what it looks like.", "Forty years, same opening.", "Don't tell me. Don't tell me.", "Your move, professor.")
TALK(sayTakes, "Thank you very much!", "That's mine.", "Oh, you didn't see that?", "And he's off the board!", "Come here, you.")
TALK(sayLost, "I meant to do that.", "Oy.", "That was my good knight!", "Where'd that come from?", "Fine. FINE.", "It's a sacrifice.")
TALK(sayMate, "And that's mate, my friend.", "Checkmate! Set 'em up again!", "Good game. Coffee's on you.", "Read it and weep!")
TALK(sayWatch, "You play? Five bucks a game.", "Hey, no helping him.", "Watch and learn, kid.", "You're in my light.")
TALK(sayFeed, "Not you. You had yours.", "Come on, sweetheart. There's plenty.", "That's Harold. He's got a bad foot.", "It's rye. They like the rye.", "One at a time! Animals.",
     "The sign says don't. The sign never fed anybody.", "You're getting fat, Louie.")
TALK(sayStretch, "Ow, ow, ow. Good.", "Marathon's in three weeks. I hate it.", "Two more. Maybe one more.", "This used to be easy.", "I'm not resting. I'm stretching.", "Somebody kick-start my knees.")
TALK(sayTai, "Breathe.", "Slowly. The bus will wait.", "Sink the shoulders.", "Like pushing a cloud.")
#undef TALK
static const Lines &sayOf(int act) { return act == AC_FISH ? sayFish() : act == AC_CHESS ? sayChess() : act == AC_CRUMBS ? sayFeed() : act == AC_STRETCH ? sayStretch() : sayTai(); }

// ---- when ----
static float between(float h, float a, float b, float c, float d) { return smooth(a, b, h) * smooth(d, c, h); }
static float fishing() {  // mostly mornings and evenings; a few sit it out in the rain
  const float h = gEnv.hour;
  return std::max(std::max(between(h, 4.6f, 6, 9.5f, 11.5f), between(h, 15.3f, 17, 20.5f, 22.8f)), .22f * between(h, 9, 10, 17, 18)) * (1 - .55f * smooth(.2f, .5f, gEnv.rain));
}
static float chessing() { return between(gEnv.hour, 8.3f, 10.8f, 19.2f, 21.2f) * smooth(.75f, .55f, gEnv.rain); }
static float taiing() { return between(gEnv.hour, 5.4f, 6.0f, 9.2f, 10.2f) * smooth(.45f, .30f, gEnv.rain); }
static float feeding() { return between(gEnv.hour, 7, 8.5f, 17.5f, 19) * smooth(.30f, .15f, gEnv.rain); }
static float whim(vec3 p);

void sceneSites(const Tile &t, float R);
static bool liveAt(vec3 p);
static constexpr int LAWNS = sizeof TAICHI_LAWNS / sizeof TAICHI_LAWNS[0], TABLES = sizeof CHESS_SEATS / sizeof CHESS_SEATS[0] / 2;
static vec3 taiSpot(int g, int j);
static int taiSize(int g) { return 4 + (int)(whim({TAICHI_LAWNS[g].x, 0, TAICHI_LAWNS[g].z}) * 2.99f); }
void sceneSpots(float R);

static Look elder(Rng &r);
static Look anglerLook(Rng &r);
static Look taiLook(Rng &r);

int begin(int k, int mode, int act, const Look &look_);
void toWater(Past &q);
void startFishing(int k);
void startChess(int k, bool now);
void startTai(int g);
void sceneStaff(bool now);

NpcS shown(const Npc &n, const Past &q) const;
void next(Past &q, int stage_, float len_);
static vec3 bucketAt(const Past &q) { return q.home - side(yawDir(q.yaw)) * .46f + yawDir(q.yaw) * .02f; }
void fish(int i, float dt, float &face, float &arm, float &talk);
// Those at the same pastime close by look up.
void neighbours(const Npc &n, float R, float t) {
  for (Npc &m : folk())
    if (&m != &n && up(m) && !upset(m) && len(m.p - n.p) < R) look(m, n.p + vec3{0, 1.2f, 0}, t * r.r(.6f, 1.1f));
}

// ---- chess ----
bool facing(int i) const {  // is his partner still there?
  const Past &q = past[i];
  return q.foe >= 0 && npc[q.foe].on && npc[q.foe].act == AC_CHESS && past[q.foe].id == npc[q.foe].id && past[q.foe].foe == i;
}
void chessMood(int i, bool mine);
void chessTurn(int w, float dt);
void chess(int i, float dt, float &arm);

bool feedAt(const Npc &n, vec3 &at_) const;
bool mayFeed(int i, vec3 &to) const;
void feeder(bool now);
void feast(vec3 p, bool now = false);
bool feasted(vec3 p) const;
int sceneNest(vec3 *h, int n);
void crumbs(int i, float dt, float &arm);

void warmUp();
void stretch(Npc &n, float &arm);

void taichi(int i, float dt, float &face, float &arm);

void sceneAct(int i, float dt, float &face, float &arm, float &talk);
void leaveBehind(const Npc &n, const Past &q);
void pastimeHear(const Event &e);
void pastimeStep(float dt);
void pastimeWrite(const Npc &n, NpcS &o) const;
void sceneLeft(Snap &s) const;
void pastimeDraw(MB &b, const Snap &s, const View &v);
