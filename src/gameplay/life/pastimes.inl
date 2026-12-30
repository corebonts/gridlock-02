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
int doing(int act) const {  // act 0: any of them
  int c = 0;
  for (const Npc &n : folk()) c += n.on && pastime(n) && (!act || n.act == act);
  return c;
}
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
static float whim(vec3 p) {  // 0..1, always the same for this place
  uint32_t h = (uint32_t)(int)floorf(p.x * .7f) * 2654435761u ^ (uint32_t)(int)floorf(p.z * .7f) * 2246822519u;
  h ^= h >> 15;
  h *= 2654435761u;
  return (h >> 8 & 0xffff) / 65536.f;
}

// ---- where ----
void sceneSites(const Tile &t, float R) {  // places from the props and rails of a live tile, R around the player
  for (int i = t.prop0; i < t.prop0 + t.nprop; i++) {
    const Prop &q = W.props[i];
    if (q.kind != PR_RIVER_RAIL || q.broken || len(q.p - me) > R) continue;
    auto lot = [](int k) { return ((uint32_t)k * 2654435761u ^ (uint32_t)k * 40503u >> 7) >> 12 & 1023; };
    const int k = (int)floorf(q.p.z * .4f) + (q.p.x > 0 ? 5000 : 0);  // one bay in nine, and now and then a friend at the next one
    if (lot(k) >= 114 && lot(k - 1) >= 40) continue;
    vec3 out = side(yawDir(q.yaw));
    if (!inRiver(q.p.x + out.x * 1.6f, q.p.z + out.z * 1.6f)) out = -out;
    if (!inRiver(q.p.x + out.x * 1.6f, q.p.z + out.z * 1.6f) || !inRiver(q.p.x + out.x * 9, q.p.z + out.z * 9)) continue;
    vec3 p = q.p - out * RAIL_AT;
    p.y = W.ground(p.x, p.z, q.p.y + .4f).y;
    if (inRiver(p.x, p.z) || fabsf(p.y - q.p.y) > .25f || blocked(p, .22f) || net.find(p, 14) < 0) continue;
    sites.push_back({ST_FISH, p, toYaw(out)});
  }
}
static bool liveAt(vec3 p) {
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && t->dist(p) < .5f) return true;
  return false;
}
static constexpr int LAWNS = sizeof TAICHI_LAWNS / sizeof TAICHI_LAWNS[0], TABLES = sizeof CHESS_SEATS / sizeof CHESS_SEATS[0] / 2;
static vec3 taiSpot(int g, int j) {  // the leader in front, the others behind him in two loose rows
  static const vec2 at[TAI_MAX] = {{2.2f, .1f}, {-.1f, -1.2f}, {.1f, 1.25f}, {-2.3f, -2.3f}, {-2.5f, .1f}, {-2.2f, 2.35f}};
  const PastimeSpot &s = TAICHI_LAWNS[g];
  const vec3 F = yawDir(s.yaw), p = vec3{s.x, 0, s.z} + F * at[j].x + side(F) * at[j].y;
  return {p.x, W.ground(p.x, p.z, terrainY(p.x, p.z) + .7f).y, p.z};
}
static int taiSize(int g) { return 4 + (int)(whim({TAICHI_LAWNS[g].x, 0, TAICHI_LAWNS[g].z}) * 2.99f); }
void sceneSpots(float R) {  // places at fixed coordinates
  auto near_ = [&](const PastimeSpot &s) { return len(vec3{s.x - me.x, 0, s.z - me.z}) < R && liveAt({s.x, 0, s.z}); };
  for (const PastimeSpot &s : ANGLER_SPOTS)
    if (near_(s)) {
      const vec3 p{s.x, W.ground(s.x, s.z, std::max(terrainY(s.x, s.z), 0.f) + 1.2f).y, s.z};
      if (p.y > WATER_Y + .4f && !blocked(p, .2f)) sites.push_back({ST_FISH, p, s.yaw});
    }
  for (int k = 0; k < TABLES; k++) {
    const PastimeSpot &a = CHESS_SEATS[k * 2], &b = CHESS_SEATS[k * 2 + 1];
    if (!near_(a) || !near_(b)) continue;
    const float g = terrainY(a.x, a.z) + 1.4f;
    const vec3 p{a.x, W.ground(a.x, a.z, g).y, a.z}, q{b.x, W.ground(b.x, b.z, g).y, b.z}, m = (p + q) * .5f;
    const float top = W.ground(m.x, m.z, p.y + .7f).y - p.y;
    if (fabsf(p.y - q.y) > .03f || top < .25f || top > .48f) continue;  // the table is not there
    sites.push_back({ST_CHESS, p, a.yaw});
    sites.push_back({ST_CHESS, q, b.yaw});
  }
  for (int g = 0; g < LAWNS; g++)
    if (near_(TAICHI_LAWNS[g]))
      for (int j = 0; j < taiSize(g); j++) sites.push_back({ST_TAICHI, taiSpot(g, j), TAICHI_LAWNS[g].yaw});
}

// ---- who ----
static Look elder(Rng &r) {  // sixty and up, dressed for the park
  Look l;
  do l = citizenLook(r);
  while (l.topT == 5 || l.hairT == 7 || l.hairT == 6);
  static const unsigned grey[] = {0xb9b5ac, 0x9a968e, 0xd0ccc4, 0x8a857c}, coat[] = {0x5a4a38, 0x4a5058, 0x3f4a3c, 0x6a5a48, 0x584048, 0x7a7060};
  l.hair = rgb(grey[r.i(4)]);
  l.top = rgb(coat[r.i(6)]);
  if (l.hairT == 2 || l.hairT == 4) l.hairT = l.fem ? 5 : 8;
  if (!l.fem && r.chance(.5f)) l.hairT = 8;
  if (!l.fem) l.hatT = r.chance(.45f) ? 4 : r.chance(.4f) ? 2 : 0, l.hat = l.top * .8f;
  l.bag = l.hold = 0;
  l.phones = false;
  l.glasses = r.chance(.6f);
  l.belly = l.fem ? l.belly : r.r(0, .8f);
  faceOf(l);
  return l;
}
static Look anglerLook(Rng &r) {
  static const unsigned coat[] = {0x4a5238, 0x5a4a32, 0x2f3d4a, 0x6a3a2a, 0x3a3f36, 0x7a6a4a}, pant[] = {0x3b4d6e, 0x4a4434, 0x33352f, 0x2a3650}, hat[] = {0x5a5a40, 0x2a3040, 0x7a6a4c, 0x6a2a22};
  Look l = r.chance(.45f) ? elder(r) : citizenLook(r);
  const bool wet = gEnv.rain > .25f;
  l.topT = r.chance(.45f) ? 2 : r.chance(.5f) ? 5 : 1;
  l.top = rgb(coat[r.i(6)]);
  l.top2 = l.top * 1.2f;
  l.pants = rgb(pant[r.i(4)]);
  l.hat = rgb(hat[r.i(4)]);
  l.hatT = r.chance(.45f) ? 3 : r.chance(.55f) ? 2 : r.chance(.6f) ? 1 : 0;
  if (wet) {  // slickers
    l.topT = 3;
    l.top = rgb(r.chance(.5f) ? 0xb08a24 : 0x4a5a3a);
    l.hatT = 5;
    l.hat = l.top;
  }
  l.open = l.skirt = l.stripes = l.phones = false;
  l.longS = true;
  l.wear = 0;
  l.baggy = 1.25f;
  l.shoeT = 2;
  l.shoe = rgb(0x4a3826);
  l.sole = rgb(0x1a1612);
  l.bag = l.hold = 0;
  faceOf(l);
  return l;
}
static Look taiLook(Rng &r) {
  static const unsigned top[] = {0xd8d4c8, 0x24304a, 0x7a2a2a, 0x2a2c30, 0x4a5a4a, 0x8a94a0}, pant[] = {0x1c1e24, 0x24304a, 0x3a3c40, 0x4a4438};
  Look l = r.chance(.75f) ? elder(r) : citizenLook(r);
  l.topT = r.chance(.5f) ? 6 : r.chance(.5f) ? 0 : 2;
  l.stripes = l.topT == 6;
  l.longS = true;
  l.top = rgb(top[r.i(6)]);
  l.top2 = l.top * 1.15f;
  l.pants = rgb(pant[r.i(4)]);
  l.open = l.skirt = l.phones = false;
  l.wear = 0;
  l.hatT = r.chance(.15f) ? 2 : 0;
  l.baggy = 1.4f;
  l.shoeT = 0;
  l.shoe = rgb(r.chance(.5f) ? 0xd8d4ca : 0x202226);
  l.bag = l.hold = 0;
  l.belly = std::min(l.belly, .3f);
  faceOf(l);
  return l;
}

// ---- filling the places ----
int begin(int k, int mode, int act, const Look &look_) {  // somebody new for sites[k]
  Site &s = sites[k];
  const int i = settle(s.p, s.yaw, mode, act);
  if (i < 0) return -1;
  Npc &n = npc[i];
  n.look = look_;
  n.lk = gWardrobe.put(n.look);
  n.site = k;
  s.who = i;
  n.was = n.p;
  n.gy = n.p.y;
  n.pet = n.p;
  n.hold = holdFor(act);
  n.phone = 1;
  Past &q = past[i] = Past();
  q.id = n.id;
  q.act = act;
  q.home = s.p;
  q.yaw = s.yaw;
  for (Left &o : left_)
    if (len(o.p - s.p) < 1.3f) o.hold = HD_NONE;
  return i;
}
void toWater(Past &q) {  // the next cast
  for (int k = 0; k < 8; k++) {
    const vec3 p = q.home + yawDir(q.yaw + r.r(-.30f, .30f)) * r.r(5.5f, 10.5f) * (1 - .06f * k), w{p.x, WATER_Y, p.z};
    if (inRiver(w.x, w.z) && waterY(w) > -50 && W.clear(q.home + yawDir(q.yaw) * 1.6f + vec3{0, 1.9f, 0}, w + vec3{0, .15f, 0})) {
      q.a = w;
      return;
    }
  }
  const vec3 p = q.home + yawDir(q.yaw) * 4.5f;
  q.a = {p.x, WATER_Y, p.z};
}
void startFishing(int k) {
  const int i = begin(k, M_STAND, AC_FISH, anglerLook(r));
  if (i < 0) return;
  Npc &n = npc[i];
  Past &q = past[i];
  n.kit = KT_LEFT;
  q.style = r.i(3);
  // nothing to lean on: no rail, or not where the arms expect it
  const vec3 F = yawDir(q.yaw);
  const float d = W.ray(q.home + vec3{0, .93f, 0}, F, 1.2f, true);
  if (q.style == 2 && fabsf(d + .05f - RAIL_AT) > .09f) q.style = r.i(2);
  toWater(q);
  n.pet = q.a;
  q.stage = FS_WAIT;
  q.len = r.r(6, 40);
  q.t = r.r(0, q.len * .7f);
  q.hand = 1;
  q.caught = r.chance(.25f);
  n.a = .44f;
  n.b = q.style == 2 ? -1.f : 0.f;
}
void startChess(int k, bool now) {
  int two[2];
  for (int j = 0; j < 2; j++) {
    Look l;
    for (int q = 0; q < 12; q++) {  // two who are easy to tell apart
      l = r.chance(.7f) ? elder(r) : citizenLook(r);
      l.bag = l.hold = 0;
      l.phones = false;
      if (l.topT == 4) l.topT = 3, faceOf(l);  // a jacket does not follow somebody who leans over a table so far
      if (!j) break;
      const Look &o = npc[two[0]].look;
      if (len(l.top - o.top) > .10f && (l.fem != o.fem || l.hairT != o.hairT || l.hatT != o.hatT) && len(l.hair - o.hair) > .04f) break;
    }
    two[j] = begin(k + j, M_SIT, AC_CHESS, l);
    if (two[j] < 0) {
      if (j) drop(two[0]);
      return;
    }
  }
  const vec3 a = npc[two[0]].p, b = npc[two[1]].p, m = (a + b) * .5f, c{m.x, W.ground(m.x, m.z, a.y + .7f).y + .02f, m.z};
  const int w = r.i(2), game = r.i(CHESS_GAMES), ply = now || r.chance(.7f) ? r.i(chessPlies(game)) : 0;
  const float pace = r.chance(.4f) ? .45f : r.r(.8f, 1.3f);
  for (int j = 0; j < 2; j++) {
    Npc &n = npc[two[j]];
    Past &q = past[two[j]];
    n.pet = q.a = c;
    n.a = 1;
    q.foe = two[1 - j];
    q.white = j == w;
    q.game = game;
    q.ply = ply;
    q.pace = pace;
    q.len = r.r(1, 5);
    q.leanT = r.r(0, 4);
    n.petPh = (float)ply;
  }
}
void startTai(int g) {
  for (int j = 0; j < taiSize(g); j++) {
    const vec3 p = taiSpot(g, j);
    for (size_t k = 0; k < sites.size(); k++)
      if (sites[k].kind == ST_TAICHI && sites[k].who < 0 && len(flat(sites[k].p - p)) < .1f) {
        const int i = begin((int)k, M_STAND, AC_TAICHI, taiLook(r));
        if (i < 0) return;
        Npc &n = npc[i];
        if (!j) n.id = ids = (ids + 6 - ids % 6) & 0x7fff, past[i].id = n.id;  // the leader: see taiLag
        n.p += taiOff(gTime - taiLag(n.id), past[i].yaw, n.look.scale);
        n.home = n.p;
        break;
      }
  }
}
void sceneStaff(bool now) {  // fills them; now: in view as well
  const int free_ = NPC_N - (int)std::count_if(npc, npc + NPC_N, [](const Npc &n) { return n.on; });
  if (free_ < 3 && !now) {  // the street needs the room: one of them is sent home, out of sight
    int b = -1;
    float bd = 30;
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && pastime(npc[i]) && len(npc[i].p - me) > bd && !seen(npc[i].p)) bd = len(npc[i].p - me), b = i;
    if (b >= 0) drop(b);
    return;
  }
  if (!calm(me) || free_ < 9) return;
  struct Offer {
    float d;
    int what, k;
  };
  std::vector<Offer> o;
  auto open = [&](vec3 p) {
    const float d = len(p - me);
    return d < 82 && !crowded(p, .7f) && (now || d > 74 || !seen(p)) && calm(p);
  };
  const float fish = fishing(), chess = chessing(), tai = taiing();
  int table = 0;
  for (size_t k = 0; k < sites.size(); k++) {
    const Site &s = sites[k];
    if (s.kind == ST_FISH) {
      if (s.who < 0 && s.cool <= 0 && whim(s.p) * .9f < fish - .05f && open(s.p)) o.push_back({len(s.p - me), ST_FISH, (int)k});
    } else if (s.kind == ST_CHESS) {
      if (table++ & 1 || k + 1 >= sites.size()) continue;
      const Site &z = sites[k + 1];
      if (s.who < 0 && z.who < 0 && s.cool <= 0 && z.cool <= 0 && .10f + .8f * whim(s.p) < chess && open(s.p) && open(z.p)) o.push_back({len(s.p - me), ST_CHESS, (int)k});
    }
  }
  for (int g = 0; g < LAWNS && tai > .3f; g++) {
    bool ok = false, all = true;
    for (int j = 0; j < taiSize(g); j++) {
      const vec3 p = taiSpot(g, j);
      for (const Site &s : sites)
        if (s.kind == ST_TAICHI && len(flat(s.p - p)) < .1f) ok = true, all = all && s.who < 0 && s.cool <= 0 && open(s.p);
    }
    if (ok && all) o.push_back({len(vec3{TAICHI_LAWNS[g].x - me.x, 0, TAICHI_LAWNS[g].z - me.z}), ST_TAICHI, g});
  }
  std::sort(o.begin(), o.end(), [](const Offer &a, const Offer &b) { return a.d < b.d; });
  for (const Offer &q : o) {
    if (q.what == ST_FISH && doing(AC_FISH) < ANGLER_MAX && roomFor(1))
      startFishing(q.k);
    else if (q.what == ST_CHESS && doing(AC_CHESS) < CHESS_MAX && roomFor(2))
      startChess(q.k, now);
    else if (q.what == ST_TAICHI && !doing(AC_TAICHI) && roomFor(taiSize(q.k)))
      startTai(q.k);
    else
      continue;
    if (!now) break;
  }
  for (int k = 0; k < (now ? 30 : 1); k++) feeder(now);
}

// ---- anglers ----
NpcS shown(const Npc &n, const Past &q) const {
  NpcS o;
  o.p = n.p;
  o.yaw = n.yaw;
  o.a = n.a;
  o.b = n.b;
  o.pet = n.pet;
  o.petYaw = n.petYaw;
  o.petPh = n.petPh;
  o.clap = q.hand;
  o.speed = n.sp;
  return o;
}
void next(Past &q, int stage_, float len_) {
  q.stage = stage_;
  q.t = 0;
  q.len = len_;
}
static vec3 bucketAt(const Past &q) { return q.home - side(yawDir(q.yaw)) * .46f + yawDir(q.yaw) * .02f; }
void fish(int i, float dt, float &face, float &arm, float &talk) {
  Npc &n = npc[i];
  Past &q = past[i];
  const vec3 F = yawDir(q.yaw), Rt = side(F), U{0, 1, 0}, bk = bucketAt(q);
  face = q.yaw;
  arm = 1;
  n.cheer = n.clap = 0;
  n.petYaw = bk.x - n.p.x;
  n.petPh = bk.z - n.p.z;
  if (q.held <= 0 || q.stage != FS_WAIT) q.t += dt;
  const Rod rod = rodOf(shown(n, q), n.look);
  const vec3 tip = rod.tip(), palm = n.p + (F * .33f - Rt * .11f + U * 1.17f) * n.look.scale, over{tip.x, WATER_Y, tip.z};
  const float u = sat(q.t / q.len);
  float a = .44f, b = 0, hand = 0, ra = 4, rb = 5;
  vec3 pet = n.pet;
  auto drift = [&](vec3 to, float rate) { pet = damp(pet, to, rate, dt); };
  switch (q.stage) {
    case FS_WAIT: {
      const float jig = q.style < 2 ? smooth(.90f, .97f, sinf(gTime * .47f + n.id * 1.9f)) : 0;  // lifts it a little now and then
      a = .42f + .02f * sinf(gTime * .6f + n.id) + .22f * jig;
      b = q.style == 2 ? -1.f : .05f + .10f * jig;
      hand = 1;
      drift(q.a, 3);
      if (q.style == 0 && fmodf(q.t, 11) < 1.6f) hand = 0;  // takes up the slack
      if (q.t > q.len) {
        const bool home = fishing() < whim(q.home) * .9f - .16f || gEnv.rain > .8f;
        q.quits = home;
        if (!home && r.chance(FISH_LUCK))
          next(q, FS_NIBBLE, r.r(1.1f, 2.2f));
        else
          next(q, FS_REEL, .55f * len(flat(q.a - q.home)) + r.r(.5f, 1.5f));
      }
      break;
    }
    case FS_NIBBLE: {
      const float tw = std::max(0.f, sinf(q.t * 11)) * (sinf(q.t * 3.7f) > -.2f);
      a = .42f;
      b = q.style == 2 ? lerp(-1.f, 0.f, smooth(.15f, .6f, u)) : .12f + .40f * tw;
      rb = 16;
      hand = 0;
      look(n, q.a, .3f);
      pet = q.a - U * (.10f * tw);
      if (q.t > q.len) {
        next(q, FS_FIGHT, r.r(4.2f, 7));
        q.fish = true;
        speak(n, sayBite(), true);
        neighbours(n, 7, 4);
      }
      break;
    }
    case FS_FIGHT: {
      const float pull = .5f + .5f * sinf(q.t * 2.1f + n.id);
      a = .78f + .38f * pull;
      b = .55f + .35f * (1 - pull) + .08f * sinf(q.t * 17);
      ra = 5;
      rb = 12;
      talk = pull < .55f ? 1.f : 0.f;
      const vec3 in = lerp(q.a, over + F * .3f, u * u * .9f + .1f * u) + Rt * (1.3f * sinf(q.t * 1.7f) * (1 - u));
      drift({in.x, WATER_Y + .02f, in.z}, 6);
      if (fmodf(q.t, .62f) < dt) fx.splash({pet.x, WATER_Y, pet.z}, .07f), fx.foam({pet.x, WATER_Y, pet.z}, .3f, .3f);
      if (q.t > q.len) q.b = pet, fx.splash({pet.x, WATER_Y, pet.z}, .12f), next(q, FS_LAND, 1.7f);
      break;
    }
    case FS_LAND:
      a = 1.15f;
      b = .42f;
      pet = lerp(q.b, palm - U * .02f, smooth(0, 1, u)) + U * (1.5f * u * (1 - u));
      hand = u > .55f ? -1.f : 0.f;
      if (q.t > q.len) {
        next(q, FS_SHOW, r.r(2.6f, 4.2f));
        speak(n, sayCatch(), true);
        neighbours(n, 9, 4);
        for (Npc &m : folk())
          if (&m != &n && m.on && m.act == AC_FISH && len(m.p - n.p) < 9 && r.chance(.5f)) {
            m.sayT = 0;
            speak(m, sayOther());
            break;
          }
      }
      break;
    case FS_SHOW:  // turns it this way and that, towards whoever looks on
      a = 1.05f;
      b = .16f;
      hand = -1;
      drift(palm + Rt * (.05f * sinf(q.t * 1.4f)) + U * (.05f * sinf(q.t * .9f)), 8);
      if (len(me - n.p) < 9) face = q.yaw + clampf(wrapPi(toYaw(me - n.p) - q.yaw), -.7f, .7f);
      if (q.t > q.len) {
        q.b = pet;
        if (q.caught || r.chance(.4f)) {
          next(q, FS_FREE, 1.5f);
          speak(n, sayFree(), true);
        } else
          next(q, FS_STOW, 1.8f);
      }
      break;
    case FS_STOW:
      a = 1.0f;
      hand = -1;
      pet = lerp(q.b, bk + U * .50f + F * .02f, smooth(0, .7f, u));
      if (q.fish && u > .85f) q.fish = false, q.caught = true;
      if (q.t > q.len) next(q, FS_BAIT, r.r(2.2f, 3.6f));
      break;
    case FS_FREE: {
      a = 1.0f;
      hand = u < .42f ? -1.f : 0.f;
      const float f = smooth(.42f, 1, u);
      const vec3 in = q.home + F * 2.3f;
      if (u < .42f)
        drift(palm + F * .22f - U * .10f, 7), q.b = pet;
      else if (q.fish)
        pet = lerp(q.b, vec3{in.x, WATER_Y - .1f, in.z}, (u - .42f) / .58f) + U * (2.2f * f * (1 - f));
      if (q.t > q.len) {
        q.fish = false;
        fx.splash({in.x, WATER_Y, in.z}, .14f);
        fx.foam({in.x, WATER_Y, in.z}, .4f, .4f);
        next(q, FS_BAIT, r.r(2.4f, 3.6f));
      }
      break;
    }
    case FS_REEL: {
      a = .70f + .05f * sinf(q.t * 2);
      b = .20f;
      talk = u < .97f ? 1.f : 0.f;
      const vec3 in = lerp(q.a, over, sat(u / .80f));
      drift(u < .80f ? vec3{in.x, WATER_Y, in.z} : lerp(over, tip - U * .9f, smooth(.80f, 1, u)), 9);
      if (q.t > q.len) next(q, q.quits ? FS_PACK : FS_BAIT, q.quits ? 2.6f : r.r(2.2f, 4));
      break;
    }
    case FS_BAIT: {
      a = 1.12f;
      hand = -1;
      drift(palm + U * (.012f * sinf(q.t * 9)), 5);
      look(n, palm, .2f);
      if (q.t > q.len) next(q, FS_BACK, .95f), toWater(q);
      break;
    }
    case FS_BACK:
      a = 2.05f;
      ra = 6;
      drift(tip - U * .40f - F * .10f, 9);
      if (q.t > q.len) q.b = pet, next(q, FS_THROW, 1.25f);
      break;
    case FS_THROW: {
      a = .40f;
      ra = 13;
      if (q.t < .13f)
        drift(tip - U * .15f, 20), q.b = pet;
      else {
        const float f = sat((q.t - .13f) / (q.len - .13f));
        pet = lerp(q.b, q.a, f) + U * (5.2f * f * (1 - f));
      }
      if (q.t > q.len) {
        fx.splash(q.a, .05f);
        fx.foam(q.a, .22f, .30f);
        next(q, FS_WAIT, r.r(14, 46));
      }
      break;
    }
    case FS_PACK:  // hook on the rod, rod on the shoulder, bucket in the hand
      q.packed = q.t > .5f;
      a = 1.15f;
      hand = q.t < 1.5f ? -1.f : 2.f;
      drift(q.t < .5f ? palm : bk + U * .36f, 6);
      if (q.t > q.len) {
        resume(n);
        n.hold = HD_ROD;
        n.stopT = 1e9f;
        q.stage = FS_GONE;
        return;
      }
      break;
    default:
      break;
  }
  if (q.style == 2 && q.stage != FS_WAIT && q.stage != FS_NIBBLE && n.b < 0) rb = 7;
  n.pet = pet;
  n.a = damp(n.a, a, ra, dt);
  n.b = damp(n.b, b, rb, dt);
  q.hand = damp(q.hand, hand, 5.5f, dt);
}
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
void chessMood(int i, bool mine) {  // how he sits while he thinks, or waits
  Past &q = past[i];
  const float u = r.f();
  q.lean = mine ? (u < .70f ? 0 : u < .88f ? .35f : -.35f) : (u < .40f ? 1 : u < .75f ? .15f : .6f);
  q.leanT = r.r(3, 9);
}
void chessTurn(int w, float dt) {  // w: white, who keeps the clock for both
  Past &q = past[w], &z = past[q.foe];
  Npc *man_[2] = {&npc[w], &npc[q.foe]};
  Past *at_[2] = {&q, &z};
  const int plies = chessPlies(q.game), turn = q.ply & 1;
  const bool stop = q.held > 0 || z.held > 0;
  if (!stop) q.t += dt;
  switch (q.mode) {
    case CM_PLAY: {
      if (q.u <= 0 && q.t < q.len) break;
      if (stop && q.u <= 0) break;
      int a, c;
      chessMove(q.game, q.ply, a, c);
      const Men m = menAfter(q.game, q.ply);
      const int took = abs(m.sq[c]);
      q.u += dt / ((took ? 2.5f : 1.9f) * (q.pace < .6f ? .72f : 1.f));
      if (q.u < 1) break;
      q.u = 0;
      q.t = 0;
      q.ply++;
      q.len = (q.ply < 8 ? r.r(1.2f, 3) : r.chance(.2f) ? r.r(9, 17) : r.r(3, 8)) * q.pace;
      chessMood(turn ? q.foe : w, false);
      chessMood(turn ? w : q.foe, true);
      if (took > 1) {
        at_[1 - turn]->lean = took > 3 ? -1.f : -.5f;
        at_[1 - turn]->leanT = r.r(1.8f, 3.2f);
        at_[turn]->lean = 1;
        at_[turn]->leanT = r.r(2.5f, 5);
        if (r.chance(.5f))
          speak(*man_[turn], sayTakes());
        else
          speak(*man_[1 - turn], sayLost());
      }
      if (q.ply >= plies) {
        q.mode = CM_OVER;
        q.len = r.r(6, 9);
        at_[1 - turn]->lean = -1;
        at_[1 - turn]->leanT = 4.5f;
        at_[turn]->lean = 1;
        at_[turn]->leanT = 9;
        man_[turn]->sayT = 0;
        speak(*man_[turn], sayMate(), true);
      }
      break;
    }
    case CM_OVER:
      if (q.t > q.len) q.mode = CM_PACK, q.t = 0, q.quits = chessing() < .12f || gEnv.rain > .65f;
      break;
    case CM_PACK:
      q.u = sat(q.t / 2.6f);
      if (q.t < 2.7f) break;
      if (q.quits) {
        for (int k = 0; k < 2; k++) at_[k]->packed = true, man_[k]->t = 1, man_[k]->fuss = .01f;  // and up they get
        break;
      }
      q.game = (q.game + 1 + r.i(CHESS_GAMES - 1)) % CHESS_GAMES;
      q.mode = CM_SETUP;
      q.u = q.t = 0;
      q.ply = 0;
      break;
    case CM_SETUP:
      q.u = sat(q.t / 3.4f);
      if (q.t < 3.6f) break;
      q.mode = CM_PLAY;
      q.u = q.t = 0;
      q.len = r.r(1, 3);
      break;
  }
  z.mode = q.mode, z.game = q.game, z.ply = q.ply, z.u = q.u, z.quits = q.quits;
}
void chess(int i, float dt, float &arm) {
  Npc &n = npc[i];
  Past &q = past[i];
  arm = n.a > .95f ? 1.f : 0.f;
  n.cheer = n.clap = 0;
  if (gEnv.rain > .3f && !(n.kit & KT_UMBRELLA) && n.a >= 1) n.kit |= KT_UMBRELLA | KT_LEFT;
  if (gEnv.rain > .85f && q.mode == CM_PLAY && q.u <= 0) q.mode = CM_OVER, q.t = 0, q.len = 1;
  if (!facing(i)) {  // his partner has run, or been carried off
    q.lean = .8f;
    if (n.fuss <= 0 && (q.leanT += dt) > 7) n.t = 1, n.fuss = .01f;
  } else {
    if ((q.leanT -= dt) < 0) chessMood(i, (q.ply & 1) != (int)q.white);
    const Npc &o = npc[q.foe];
    if (q.lean > .5f && n.eyeT <= 0 && fmodf(gTime + n.id, 7) < 2.4f) look(n, o.p + vec3{0, .8f, 0}, .2f);
    if (len(me - n.p) < 2.6f && spd < .4f && hero.veh < 0 && (int)(gTime * .1f + n.id) % 3 == 0) look(n, me + vec3{0, 1.5f, 0}, .3f);
  }
  n.petYaw = damp(n.petYaw, q.held > 0 ? 1.f : q.lean, 2.6f, dt);
  n.petPh = q.ply + q.u;
}

// ---- pigeon feeding ----
bool feedAt(const Npc &n, vec3 &at_) const {
  const vec3 F = yawDir(n.yaw);
  at_ = n.p + F * 2.4f;
  const Ground g = W.ground(at_.x, at_.z, n.p.y + .3f);
  at_.y = g.y;
  return fabsf(g.y - n.p.y + .45f) < .35f && g.n.y > .96f && openGround(at_) && openGround(at_ + side(F) * .7f) && openGround(at_ - side(F) * .7f) && !blocked(n.p + F * 1.3f, .2f);
}
bool mayFeed(int i, vec3 &to) const {
  const Npc &n = npc[i];
  if (!n.on || n.mode != M_SIT || n.act != AC_REST || n.a < 1 || n.kit || n.role || n.site < 0 || sites[n.site].kind != ST_SEAT || len(n.p - me) > 55 || upset(n) || n.dread > 0) return false;
  if (n.link < 0 || at(n.link).kind == WalkNet::CROSS || at(n.link).kind == WalkNet::DECK || past[i].id == n.id || n.look.hold || n.look.bag > 1) return false;
  for (const Npc &m : folk())
    if (m.on && m.act == AC_CRUMBS && len(m.p - n.p) < 9) return false;
  return feedAt(n, to) && calm(n.p);
}
void feeder(bool now) {  // one of those on the benches gets out a bag of crumbs
  if (doing(AC_CRUMBS) >= FEEDER_MAX || !roomFor(1) || !r.chance(feeding() * (now ? .06f : .05f))) return;
  vec3 to;
  int i = -1;
  for (int k = 0, from = r.i(NPC_N); k < NPC_N && i < 0; k++)
    if (mayFeed((from + k) % NPC_N, to)) i = (from + k) % NPC_N;
  if (i < 0) return;
  Npc &n = npc[i];
  if (now || !seen(n.p)) n.look = elder(r), n.lk = gWardrobe.put(n.look);
  n.act = AC_CRUMBS;
  n.hold = HD_CRUMBS;
  n.phone = now ? 1.f : 0.f;
  n.pet = to;
  n.petPh = 0;
  Past &q = past[i] = Past();
  q.id = n.id;
  q.act = AC_CRUMBS;
  q.a = q.b = to;
  q.home = n.p;
  q.yaw = n.yaw;
  q.len = r.r(.5f, 2);
  q.pace = r.r(80, 200);
  if (now)
    for (int k = 0; k < 4; k++) feast(to, true);
}
// Crumbs land at p. The nearest birds hurry over, some of those further off come flying.
void feast(vec3 p, bool now = false) {
  int come = 3;
  auto spot_ = [&] {
    for (int k = 0; k < 8; k++) {
      vec3 q = p + yawDir(r.r(0, TAU)) * (1.25f * sqrtf(r.f()));
      q.y = W.ground(q.x, q.z, p.y + .4f).y;
      if (fabsf(q.y - p.y) < .25f && openGround(q)) return q;
    }
    return p;
  };
  for (Bird &b : bird) {
    const float d = b.st < 0 ? 1e9f : len(b.p - p);
    if (b.st == 0 && d < 5) {
      b.home = {p.x, b.home.y, p.z};
      if (d > .5f && r.chance(.75f)) {
        const vec3 u = norm(flat(spot_() - b.p));
        if (openGround(b.p + u * .4f)) b.v = u * r.r(.5f, .85f), b.t = std::min(d / .7f, 1.8f), b.peck = 0;
      }
      continue;
    }
    if (b.st == 1 || !come || (b.st == 0 && d > 60) || (d < 1e8f && feasted(b.p))) continue;
    if (!now && !r.chance(.35f)) continue;
    come--;
    if (b.st < 0) {  // out of the trees
      if (!now && !r.chance(.5f)) continue;
      const vec3 from = p + yawDir(r.r(0, TAU)) * r.r(18, 26);
      b = Bird();
      b.p = from + vec3{0, r.r(9, 14), 0};
      b.v = norm(flat(p - from)) * 4.f;
    } else
      b.v = norm(flat(p - b.p)) * 2.f + vec3{0, r.r(2.6f, 3.8f), 0};
    b.home = p;
    b.tgt = spot_();
    b.t = r.r(.1f, .9f);
    b.st = 1;
    b.scare = -1;
    b.peck = 0;
    if (now) b.p = b.home = b.tgt, b.st = 0, b.fly = 0, b.v = {0, 0, 0}, b.yaw = r.r(0, 6);
  }
}
bool feasted(vec3 p) const {  // already at somebody's crumbs
  for (const Npc &n : folk())
    if (n.on && n.act == AC_CRUMBS && len(n.pet - p) < 3) return true;
  return false;
}
int sceneNest(vec3 *h, int n) {  // for nest(): flocks belong where they are fed
  for (const Npc &q : folk())
    if (q.on && q.act == AC_CRUMBS && n < 3) h[n++] = q.pet;
  return n;
}
void crumbs(int i, float dt, float &arm) {
  Npc &n = npc[i];
  Past &q = past[i];
  n.cheer = n.clap = 0;
  q.pace -= dt;
  const bool stop = q.pace < 0 || feeding() < .05f;
  arm = n.a > .95f && (!stop || q.u > 0) ? 1.f : 0.f;
  if (stop && q.u <= 0 && n.phone < .06f) {  // the bag is empty
    n.act = AC_REST;
    n.hold = HD_NONE;
    q.act = AC_NONE;  // once is enough
    return;
  }
  if (q.held > 0 && q.u <= 0) return;
  if (q.u <= 0) {
    if (stop || (q.t += dt) < q.len) return;
    q.t = 0;
    q.len = r.r(1.3f, 4);
    q.b = q.a + side(yawDir(n.yaw)) * r.r(-.7f, .7f) + yawDir(n.yaw) * r.r(-.5f, .5f);
    q.b.y = q.a.y;
  }
  const float u0 = q.u;
  q.u += dt / 2.1f;
  n.pet = damp(n.pet, q.b, 5, dt);
  if (u0 < .54f && q.u >= .54f) {
    const vec3 F = norm(flat(n.pet - n.p)), from = n.p + F * .50f + vec3{0, .58f, 0};
    const float far_ = len(flat(n.pet - from)), T = .46f;
    if (len(n.p - me) < 40) {
      fx.burst(from, F * (far_ / T) + vec3{0, (n.pet.y - from.y) / T + 4.9f * T, 0}, 9, .55f, {.80f, .66f, .42f}, 1, .010f, Fx::DROP, 9.8f, .62f);
      fx.litter(n.pet, .42f, .55f, {.80f, .70f, .50f});
    }
    feast(n.pet);
  }
  if (q.u >= 1) q.u = 0, q.ply = (q.ply + 1) % 100;
  n.petPh = q.ply + q.u;
}

// ---- joggers who stretch ----
void warmUp() {  // one of them stops at the edge of the path
  if (doing(AC_STRETCH) >= STRETCH_MAX || !roomFor(1) || gEnv.rain > .5f) return;
  const int i = r.i(NPC_N);
  Npc &n = npc[i];
  if (!n.on || !n.jog || n.mode != M_WALK || n.link < 0 || !up(n) || n.role || n.dread > 0 || n.cool > 0 || n.limp > 0 || n.t < 14 || len(n.p - me) > 70 || !calm(n.p)) return;
  const auto &l = at(n.link);
  if (l.kind != WalkNet::PATH && l.kind != WalkNet::DRIVE && l.kind != WalkNet::PIER && l.kind != WalkNet::PLAZA) return;
  if (!r.chance(.45f)) return;
  const float s = dot(n.p - l.p, l.d) + 3.2f;
  if (s > l.len - .5f) return;
  const float e = n.lat >= 0 ? l.hi : l.lo;
  const vec3 g = l.p + l.d * s + side(l.d) * e;
  if (blocked(g, .4f) || crowded(g, 1.1f, i)) return;
  n.mode = M_GO;
  n.act = AC_STRETCH;
  n.goal = {g.x, n.p.y, g.z};
  n.face = toYaw(side(l.d) * (e >= 0 ? -1.f : 1.f)) + r.r(-.7f, .7f);
  n.fuss = STRETCH_EACH * (3 + r.i(3)) - .1f;
  n.t = 0;
  n.think = 0;
}
void stretch(Npc &n, float &arm) {
  n.cheer = n.clap = 0;
  n.hold = HD_STRETCH;
  n.a = n.t;
  n.b = (float)(n.id % STRETCHES);
  arm = n.t < n.fuss - .5f ? 1.f : 0.f;
}

// ---- tai chi ----
void taichi(int i, float dt, float &face, float &arm) {
  Npc &n = npc[i];
  Past &q = past[i];
  const float t = gTime - taiLag(n.id);
  face = q.yaw;
  n.cheer = n.clap = 0;
  if (q.held > 0) {
    n.home = n.p;
    arm = 0;
    return;
  }
  if (taiing() < .15f && fmodf(t, TAI_TIME) < 1) {  // the round is over, and so is the morning
    resume(n);
    n.stopT = r.r(1, 9);
    return;
  }
  const vec3 to = q.home + taiOff(t, q.yaw, n.look.scale), d = flat(to - n.p);
  n.home = {to.x, n.p.y, to.z};
  const bool there = len(d) < .15f && n.stun <= 0 && len(n.slide) < .05f;
  if (there) n.p.x = to.x, n.p.z = to.z;
  arm = there && fabsf(wrapPi(q.yaw - n.yaw)) < .3f ? 1.f : 0.f;
  look(n, to + yawDir(q.yaw) * 9, 0);
}

// ---- for all of them ----
void sceneAct(int i, float dt, float &face, float &arm, float &talk) {  // somebody standing or sitting somewhere with an act of his own
  Npc &n = npc[i];
  if (!pastime(n)) return;
  n.hold = holdFor(n.act);
  switch (n.act) {
    case AC_FISH:
      fish(i, dt, face, arm, talk);
      break;
    case AC_CHESS:
      chess(i, dt, arm);
      break;
    case AC_CRUMBS:
      crumbs(i, dt, arm);
      break;
    case AC_STRETCH:
      stretch(n, arm);
      break;
    case AC_TAICHI:
      taichi(i, dt, face, arm);
      break;
    default:
      break;
  }
}
void leaveBehind(const Npc &n, const Past &q) {
  Left *o = &left_[0];
  for (Left &k : left_)
    if (k.hold == HD_NONE || (o->hold != HD_NONE && k.t > o->t)) o = &k;
  *o = Left();
  o->id = q.id;
  o->yaw = q.yaw;
  o->p = q.home;
  if (q.act == AC_FISH) {
    o->hold = HD_ROD;
    o->item = q.caught ? FI_CAUGHT : 0;
    o->pet = bucketAt(q);
    if (q.stage == FS_GONE) {  // on his way home with it
      o->p = {n.p.x, W.ground(n.p.x, n.p.z, n.p.y + .4f).y, n.p.z};
      o->yaw = n.yaw;
      o->pet = o->p - side(yawDir(n.yaw)) * .4f;
    }
  } else {
    o->hold = HD_CHESS;
    o->item = q.ply | q.game * CH_GAME | (q.white ? 0 : CH_BLACK) | (q.mode == CM_SETUP ? CM_SETUP * CH_MODE : 0);
    o->ply = q.ply + (q.u > .55f || q.mode == CM_SETUP ? q.u : 0);
    o->pet = q.a;
  }
}
void pastimeHear(const Event &e) {  // they stop and look when something happens close by
  float R = 0;
  if (e.type == EV_PED_HIT || e.type == EV_WASTED) R = 16;
  if (e.type == EV_CRASH && e.mag > 5) R = 10 + e.mag;
  if (e.type == EV_PUNCH || (e.type == EV_SPLASH && e.mag > 1)) R = 12;
  if (R <= 0) return;
  for (int i = 0; i < NPC_N; i++)
    if (Npc &n = npc[i]; n.on && pastime(n) && len(n.p - e.p) < R) {
      if (past[i].held <= 0) past[i].held = r.r(2.5f, 5.5f);
      look(n, e.p + vec3{0, .7f, 0}, past[i].held);
    }
}
void pastimeStep(float dt) {
  if (tick % 30 == 0) warmUp();
  for (Left &o : left_)
    if (o.hold) {
      o.t += dt;
      const float d = len(o.p - me);
      if (o.t > GEAR_TIME || d > 110 || ((tick & 63) == 0 && (d > 40 || o.t > 50) && !seen(o.p))) o.hold = HD_NONE;
    }
  for (int i = 0; i < NPC_N; i++) {
    Npc &n = npc[i];
    Past &q = past[i];
    if (!n.on || n.id != q.id) {
      if (q.id >= 0) q = Past();
      if (!n.on) continue;
    }
    if (n.kit & KT_LEFT && !(n.kit & KT_UMBRELLA) && n.look.bag != 2 && n.look.bag != 3 && n.act != AC_FISH && n.hold != HD_ROD) n.kit &= ~KT_LEFT;
    const bool busy = pastime(n), off = q.act == AC_FISH && q.stage == FS_GONE && n.mode != M_FLEE && n.rag < 0 && !n.role && !upset(n) && n.hold == HD_ROD;
    if (q.act && !off && n.act != q.act) {  // something has come between: what he had in his hands stays where it is
      if (q.act == AC_FISH || (q.act == AC_CHESS && !q.packed && q.mode != CM_PACK)) leaveBehind(n, q);
      q.act = AC_NONE;
    }
    if (off) {
      q.hand = damp(q.hand, 2, 6, dt);
      const vec3 bk = bucketAt(q);
      n.petYaw = q.hand < 1.9f ? bk.x - n.p.x : 0;
      n.petPh = q.hand < 1.9f ? bk.z - n.p.z : 0;
      n.a = .8f;
      n.b = 0;
      n.pet = n.p;
      continue;
    }
    if (n.hold >= HD_ROD && n.hold <= HD_TAICHI && (!busy || n.hold != holdFor(n.act))) n.hold = HD_NONE, n.phone = 0;
    if (!busy || n.act == AC_STRETCH) {
      if (busy && !calm(n.p) && n.mode == M_ACT) resume(n);
      continue;
    }
    if (q.held > 0) q.held -= dt;
    if (q.act != n.act || n.site < 0 || (n.act != AC_TAICHI && n.act != AC_CRUMBS && n.act != AC_CHESS && len(flat(n.home - q.home)) > .3f)) {  // cannot get back to his place
      if (n.mode == M_SIT)
        n.t = 1, n.fuss = .01f;
      else
        resume(n);
      continue;
    }
    if ((tick + i) % 12 == 0 && up(n) && !upset(n)) {
      const float ago = gTime - dangerT, d = len(n.p - dangerP);
      if (ago >= 0 && ago < 6 && d < 46 && n.dread <= 0) {  // nobody goes on by himself when the others run
        n.dread = r.r(.05f, .9f);
        n.from = dangerP;
        n.fuss = r.r(8, 12);
        n.lines = &L_GUN;
      } else if (ago >= 0 && ago < 8 && d < 120)
        q.held = std::max(q.held, 2.f), look(n, dangerP, 2);
      else if (hero.heat > 1 && len(me - n.p) < 32)
        q.held = std::max(q.held, 1.f), look(n, me + vec3{0, 1.2f, 0}, 1);
    }
    if (n.act == AC_CHESS && q.white && facing(i)) chessTurn(i, dt);
    if (n.sayT <= 0 && q.held <= 0 && len(n.p - me) < 13 && r.chance(dt * .035f)) {
      speak(n, n.act == AC_CHESS && len(me - n.p) < 3 && spd < .5f && r.chance(.5f) ? sayWatch() : sayOf(n.act));
      if (n.sayT > 0) neighbours(n, 4.5f, 2.5f);
    }
    if (n.act == AC_CRUMBS)
      for (Bird &b : bird)
        if (b.st == 0 && b.t < dt * 1.5f && len(b.p - n.pet) < 1.1f && r.chance(.7f)) b.t = r.r(.6f, 1.7f), b.pt = 0, b.peck = std::max(b.peck, .01f), b.v = {0, 0, 0};
  }
}
void pastimeWrite(const Npc &n, NpcS &o) const {
  const Past &q = past[&n - npc];
  if (q.id != n.id) return;
  if (o.hold == HD_ROD) {
    o.clap = q.hand;
    o.item = (int16_t)((q.fish ? FI_FISH : 0) | (q.caught ? FI_CAUGHT : 0) | (q.packed ? FI_PACKED : 0) | q.style * FI_STYLE);
  } else if (o.hold == HD_CHESS)
    o.item = (int16_t)(q.ply | q.game * CH_GAME | (q.white ? 0 : CH_BLACK) | (q.mode == CM_OVER ? 0 : q.mode) * CH_MODE);
}
void sceneLeft(Snap &s) const {  // things left behind go into slots of the snapshot that nobody uses
  int i = 0;
  for (const Left &o : left_) {
    if (!o.hold) continue;
    while (i < NPC_N && npc[i].on) i++;
    if (i >= NPC_N) return;
    NpcS &n = s.npc[i++];
    n.hold = (int8_t)o.hold;
    n.item = (int16_t)o.item;
    n.kit = (int8_t)(o.id % 5);
    n.p = o.p;
    n.yaw = o.yaw;
    n.pet = o.pet;
    n.a = o.t;
    if (o.hold == HD_CHESS)
      n.petPh = o.ply;
    else
      n.petYaw = o.pet.x - o.p.x, n.petPh = o.pet.z - o.p.z;
  }
}
void pastimeDraw(MB &b, const Snap &s, const View &v) {
  for (int i = 0; i < NPC_N; i++) {
    const NpcS &n = s.npc[i];
    if (n.id >= 0 || !n.hold) continue;
    const vec3 d = n.p - v.eye;
    const float L = len(d);
    if (L < 60 && dot(d, v.at - v.eye) > -3) leftProp(b, n, s, L < 8);
  }
}
