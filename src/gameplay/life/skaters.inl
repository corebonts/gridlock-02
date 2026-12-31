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
  vec2 at(float s) const {
    const int n = (int)p.size();
    float u = s / TRACK_STEP;
    if (closed) u -= floorf(u / n) * n;
    u = clampf(u, 0, closed ? n - .001f : n - 1.001f);
    const int i = (int)u, k = closed ? (i + 1) % n : i + 1;
    return p[i] + (p[k] - p[i]) * (u - i);
  }
  vec3 dir(float s) const {
    const vec2 a = at(s - .12f), b = at(s + .12f);
    return norm(vec3{b.x - a.x, 0, b.y - a.y});
  }
  float bend(float s) const { return wrapPi(toYaw(dir(s + .25f)) - toYaw(dir(s - .25f))) / .5f; }  // of the curve, 1/m, to the right above 0
  // Even steps along a smooth curve through the points.
  void lay(const std::vector<vec2> &q, bool closed_) {
    closed = closed_;
    p.clear();
    cue.clear();
    const int n = (int)q.size(), m = closed ? n : n - 1;
    vec2 was = q[0];
    float left = 0;
    p.push_back(was);
    for (int i = 0; i < m; i++) {
      auto k = [&](int j) { return closed ? q[(j + n) % n] : q[std::max(0, std::min(n - 1, j))]; };
      const vec2 a = k(i - 1), b = k(i), c = k(i + 1), d = k(i + 2);
      const float l0 = sqrtf(std::max(.01f, len(b - a))), l1 = sqrtf(std::max(.01f, len(c - b))), l2 = sqrtf(std::max(.01f, len(d - c)));  // centripetal: no loops where points are close
      const vec2 t0 = ((b - a) * (1 / l0) - (c - a) * (1 / (l0 + l1)) + (c - b) * (1 / l1)) * l1, t1 = ((c - b) * (1 / l1) - (d - b) * (1 / (l1 + l2)) + (d - c) * (1 / l2)) * l1;
      for (int j = 1; j <= 60; j++) {
        const float u = j / 60.f, u2 = u * u, u3 = u2 * u;
        const vec2 e = b * (2 * u3 - 3 * u2 + 1) + t0 * (u3 - 2 * u2 + u) + c * (3 * u2 - 2 * u3) + t1 * (u3 - u2);
        const float L = len(e - was);
        for (left += L; left >= TRACK_STEP; left -= TRACK_STEP) p.push_back(e + (was - e) * ((left - TRACK_STEP) / std::max(L, 1e-5f)));
        was = e;
      }
    }
    if (closed && p.size() > 2 && len(p.back() - p[0]) < TRACK_STEP * .5f) p.pop_back();
  }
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
int skaters() const {
  int c = 0;
  for (const Npc &n : folk()) c += skates(n);
  return c;
}
static const Track &lineOf(int park, int line) {
  static std::vector<Track> all;
  if (all.empty())
    for (const SkatePark &k : PARKS)
      for (int j = 0; j < k.lines; j++) {
        std::vector<vec2> q;
        for (int i = 0; i < k.line[j].n; i++) q.push_back({k.x + k.line[j].p[i].x, k.z + k.line[j].p[i].z});
        Track t;
        t.lay(q, true);
        for (int i = 0; i < k.line[j].n; i++)
          if (k.line[j].p[i].cue) {
            int b = 0;
            for (int e = 1; e < (int)t.p.size(); e++)
              if (len(t.p[e] - q[i]) < len(t.p[b] - q[i])) b = e;
            t.cue.push_back(k.line[j].p[i].cue == 2 ? -b : b);
          }
        all.push_back(t);
      }
  int k = line;
  for (int i = 0; i < park; i++) k += PARKS[i].lines;
  return all[k];
}
const Track &trackOf(const Ride &q) const { return q.own ? q.way : lineOf(q.park, q.line); }
static vec3 parkAt(int k) { return {PARKS[k].x, PARKS[k].y, PARKS[k].z}; }
static float groundAt(float x, float z, float y) { return W.ground(x, z, y).y; }
static vec3 restAt(int park, int k) {
  const SkateRest &o = PARKS[park].rest[k];
  const vec3 c = parkAt(park);
  return {c.x + o.x, groundAt(c.x + o.x, c.z + o.z, c.y + .7f), c.z + o.z};
}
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
static Look riderLook(Rng &r) {
  static int shade = 0;  // no two of the same colour side by side
  shade = (shade + 1 + r.i(3)) % 8;
  static const unsigned top[] = {0x26262b, 0x882636, 0x21533c, 0x33456a, 0xe3d5b9, 0x747643, 0x6a6f78, 0xa8752c}, pant[] = {0x3b4d6e, 0x2a3650, 0x26262b, 0x7a6a4a, 0x4a4434, 0x5a6d8e}, shoe[] = {0x26262a, 0xd8d4ca, 0x7a5a3a, 0x33456a}, hat[] = {0x26262b, 0xa82626, 0x1f3f7d, 0x35533a, 0x5a5e66};
  Look l = citizenLook(r);
  for (int k = 0; k < 30 && ((l.fem && r.chance(.7f)) || l.topT == 4 || l.topT == 3 || l.hairT == 8 || l.belly > .2f); k++) l = citizenLook(r);
  l.topT = r.chance(.45f) ? 1 : r.chance(.7f) ? 0 : 6;
  l.stripes = l.topT == 6;
  l.longS = l.topT || r.chance(.35f);
  l.top = rgb(top[shade]);
  l.top2 = l.longS && !l.topT ? rgb(0xd8d4c8) : l.top * 1.2f;
  l.pants = rgb(pant[r.i(6)]);
  l.baggy = r.r(1.4f, 1.6f);
  l.wear = r.chance(.2f) && gEnv.hour > 10 && gEnv.hour < 18 ? WR_SHORTS : 0;
  l.shoeT = r.chance(.75f) ? 0 : 3;
  l.shoe = rgb(shoe[r.i(4)]);
  l.sole = rgb(0xd8d4c8);
  l.hatT = r.chance(.35f) ? 1 : r.chance(.45f) ? 2 : 0;
  l.capBack = l.hatT == 2 && r.chance(.6f);
  l.hat = rgb(hat[r.i(5)]);
  l.bag = l.hold = 0;
  l.belly = 0;
  l.open = l.skirt = l.phones = l.glasses = false;
  l.beard = r.chance(.3f) ? r.chance(.5f) ? 1 : 3 : 0;
  l.scale = r.r(.94f, 1.02f);
  l.bulk = r.r(.92f, 1.f);
  faceOf(l);
  l.age = r.r(0, .15f);
  l.grey = l.paunch = 0;
  return l;
}
bool spotFree(int park, int k, int but = -1) const {
  const vec3 p = restAt(park, k);
  for (int i = 0; i < NPC_N; i++)
    if (i != but && npc[i].on && (len(flat(npc[i].p - p)) < .8f || (skates(npc[i]) && ride[i].park == park && ride[i].spot == k))) return false;
  return len(flat(me - p)) > 1;
}
int restSpot(int park, vec3 from, int but) const {  // a free one, not too far
  int b = -1;
  float bd = 1e9f;
  for (int k = 0; k < PARKS[park].rests; k++)
    if (runT > 0 && PARKS[park].rest[k].sit)
      continue;
    else if (const float d = len(flat(restAt(park, k) - from)); d < bd && spotFree(park, k, but) && !(runT > 0 && inLine(restAt(park, k), .3f))) bd = d, b = k;
  return b;
}
bool lineFree(int park, int line, int but) const {
  for (int i = 0; i < NPC_N; i++)
    if (i != but && skates(npc[i]) && ride[i].park == park && ride[i].line == line) return false;
  return true;
}
// Everybody whose park the player comes near to; now: in view as well.
void skaterStaff(bool now) {
  const float share = skating_();
  if (share < .1f || !calm(me) || ((playerRun || runT > 0) && !now)) return;
  for (int k = 0; k < PARK_N; k++) {
    if (len(parkMiddle(k) - me) > 88 || !liveAt(parkAt(k)) || !liveAt(parkMiddle(k))) continue;
    const int want = std::min(PARK_SKATERS, 1 + (int)(share * 3.2f));
    while (skaters() < want && scenes() < SCENE_MAX) {
      int free_ = 0;
      for (const Npc &n : folk()) free_ += !n.on;
      const int s = restSpot(k, parkMiddle(k), -1);
      if (free_ < 8 || s < 0) return;
      const vec3 p = restAt(k, s);
      if (!now && len(p - me) < 74 && seen(p)) return;
      const int i = settle(p, PARKS[k].rest[s].yaw, M_SKATE, AC_NONE);
      if (i < 0) return;
      Npc &n = npc[i];
      n.look = riderLook(r);
      n.lk = gWardrobe.put(n.look);
      n.gy = p.y;
      n.a = 0;
      n.want = 1.4f;
      Ride &q = ride[i];
      q = Ride();
      q.id = n.id;
      q.park = k;
      q.spot = s;
      q.deck = r.i(8);
      q.goofy = r.chance(.42f);
      q.skill = r.r(.45f, .95f);
      q.style = r.i(3);
      q.brd = p + yawDir(n.yaw) * .3f + side(yawDir(n.yaw)) * .1f;
      q.brdYaw = n.yaw;
      settleDown(i);
      q.len = r.r(.5f, 7);
      if (!now) break;
    }
    return;
  }
}

// ---- out of the player's way ----
// p is where the player will be within two seconds if he goes on as he does, or too close to him. pad: how much more room.
bool inLine(vec3 p, float pad) const {
  if (hero.dead || fabsf(p.y - me.y) > 4) return false;
  const vec3 d = flat(p - me);
  const float L = len(d);
  if (L < 1.6f + pad) return true;
  if (spd < .8f) return false;
  const vec3 f = flat(mv) / spd;
  const float ah = dot(d, f);
  return ah > 0 && ah < spd * 2.2f + 2 && fabsf(dot(d, side(f))) < 1.3f + pad + .10f * ah;
}
// The straight way from a to b crosses it.
bool crossesLine(vec3 a, vec3 b, float pad) const {
  const float L = len(flat(b - a));
  for (float t = 0; t <= L; t += .4f)
    if (inLine(a + (b - a) * (t / std::max(L, .01f)), pad)) return true;
  return false;
}
// The way out of his line on foot, zero when there is none to be got out of.
vec3 aside(const Npc &n) const {
  if (!inLine(n.p, .35f)) return {0, 0, 0};
  const vec3 d = flat(n.p - me), f = spd > .8f ? flat(mv) / spd : norm(d + vec3{.01f, 0, 0}), s = side(f);
  vec3 u = spd > .8f ? s * (dot(d, s) >= 0 ? 1.f : -1.f) : f;
  auto open = [&](vec3 e) { return !blocked(n.p + e * .5f, .24f) && !blocked(n.p + e, .24f); };
  if (!open(u))
    for (float a : {.7f, -.7f, 1.3f, -1.3f})
      if (const vec3 e = yawDir(toYaw(u) + a); open(e)) return e;
  return u;
}

// ---- on his feet ----
void to(Ride &q, int stage_, float len_ = 1) {
  q.stage = stage_;
  q.t = 0;
  q.len = len_;
  q.stuck = 0;
}
static void layWay(Npc &n) { n.wayN = n.wayAt = 0, n.st = 1, n.held = 0, n.think = 1; }
void settleDown(int i) {  // arrives at his place
  Npc &n = npc[i];
  Ride &q = ride[i];
  q.style = r.i(3);
  q.line = -1;
  to(q, PARKS[q.park].rest[q.spot].sit ? RS_SIT : RS_REST, r.r(5, 16) * (runT > 0 ? .6f : 1.f));
  n.face = PARKS[q.park].rest[q.spot].yaw;
  n.v = {0, 0, 0};
}
void home(int i) {  // walks to a place at the side
  Npc &n = npc[i];
  Ride &q = ride[i];
  q.line = -1;
  if (const int k = restSpot(q.park, n.p, i); k >= 0) q.spot = k;
  layWay(n);
  to(q, RS_HOME);
}
// The trick counter moves on; what he does on the board from now on is k, for dur seconds.
static void perform(Ride &q, int k, float dur) {
  if (q.u > 0) q.tricks = (q.tricks + 1) % 1000;
  q.trick = k;
  q.dur = dur;
  q.u = 0;
}
void letGo(int i, vec3 v) {  // the board goes on by itself
  Ride &q = ride[i];
  q.brdV = flat(v);
  q.held = false;
  q.push = 0;
  q.back = false;
}
// Walks to q.goal, true when he is there.
bool stroll(int i, float dt, float reach, float pace) {
  Npc &n = npc[i];
  Ride &q = ride[i];
  if (len(flat(q.goal - n.p)) < reach) {
    n.v = damp(n.v, {0, 0, 0}, 12, dt);
    return true;
  }
  float speed = 0;
  if ((n.wayN == 0 || n.wayAt >= n.wayN) && (tick + i) % 20 == 0) n.wayN = n.wayAt = 0, wayTo(n, q.goal, reach * .6f, floorOf(q.park));
  if (n.wayN && walk(n, dt, pace, speed)) speed = 0;
  if (speed > 0 && runT > 0 && !inLine(n.p, .2f) && inLine(n.p + n.dir * .8f, .4f)) speed = 0;  // lets him pass
  n.v = damp(n.v, n.dir * (speed * n.slow), 7, dt);
  if (speed > .2f) n.face = toYaw(n.v);
  if (len(n.v) < .1f) q.stuck += dt;
  return false;
}
void feet(int i, float dt, float turn = 6) {  // moves him over the ground
  Npc &n = npc[i];
  const vec3 was = n.p;
  n.slide = damp(n.slide, {0, 0, 0}, 5.2f, dt);
  n.p += (n.v + n.slide) * dt;
  if (dot(n.v, n.v) + dot(n.slide, n.slide) > .01f) {
    const vec3 in_ = n.p;
    vec3 nn;
    W.collide(n.p, .23f, .34f, 1.7f, nn);
    // He may have stopped a little inside something, unchecked while he stood: he comes out over a few ticks, not in one.
    const float out = len(flat(n.p - in_));
    if (out > .05f) n.p = lerp(in_, n.p, .05f / out);
  }
  n.gy = groundAt(n.p.x, n.p.z, n.p.y + .45f);
  n.p.y = n.p.y < n.gy ? damp(n.p.y, n.gy, 16, dt) : std::max(n.gy, n.p.y - std::max(.4f, (n.p.y - n.gy) * 9) * dt);
  const float sp = len(flat(n.p - was)) / dt;
  n.sp = damp(n.sp, sp > 12 ? 0 : sp, 14, dt);
  if (n.sp < .04f) n.sp = 0;
  stride(n, dt);
  n.yaw = wrapPi(n.yaw + wrapPi(n.face - n.yaw) * (1 - expf(-turn * dt)));
}

// ---- ways of his own ----
// Can he roll along there: level, nothing in the way, and out of the player's line.
bool rollable(const Track &w, float y) const {
  const vec2 a = w.p.front(), b = w.p.back();
  const vec3 m{(a.x + b.x) * .5f, y, (a.y + b.y) * .5f};
  const Yard g = yard(m, w.length() * .5f + 1.5f);
  for (size_t i = 0; i < w.p.size(); i++) {
    const vec3 p{w.p[i].x, y, w.p[i].y};
    if (!g.free(p, .42f)) return false;
    // Level under all of the board, so that no wheel catches the edge of anything beside the way.
    const vec3 f = w.dir(i * TRACK_STEP), t = side(f);
    for (const vec3 o : {vec3{0, 0, 0}, f * .23f, f * -.23f, t * .14f, t * -.14f})
      if (fabsf(groundAt(p.x + o.x, p.z + o.z, y + .5f) - y) > .035f) return false;
    if (runT > 0 && inLine(p, .5f)) return false;
    if (i % 6 == 0)
      for (const Npc &n : folk())
        if (n.on && n.mode != M_SKATE && len(flat(n.p - p)) < .7f) return false;
    if (i > 2 && i + 3 < w.p.size() && fabsf(w.bend(i * TRACK_STEP)) > .85f) return false;
  }
  return true;
}
static void curve_(Track &w, vec3 a, vec3 da, vec3 b, vec3 db) {
  const float k = len(flat(b - a)) * 1.1f;
  std::vector<vec2> q;
  for (int i = 0; i <= 12; i++) {
    const float u = i / 12.f, u2 = u * u, u3 = u2 * u;
    const vec3 p = a * (2 * u3 - 3 * u2 + 1) + da * (k * (u3 - 2 * u2 + u)) + b * (3 * u2 - 2 * u3) + db * (k * (u3 - u2));
    q.push_back({p.x, p.z});
  }
  w.lay(q, false);
}
// From the line to a place at the side, if there is a good way from right here.
bool rollHome(int i, bool hurry) {
  Npc &n = npc[i];
  Ride &q = ride[i];
  const vec3 f = trackOf(q).dir(q.s);
  Track w;
  for (int k = 0; k < PARKS[q.park].rests; k++) {
    if (!spotFree(q.park, k, i) || (hurry && PARKS[q.park].rest[k].sit)) continue;
    const SkateRest &o = PARKS[q.park].rest[k];
    const vec3 p = restAt(q.park, k) + yawDir(o.yaw) * (o.sit ? 1.1f : .4f), d = flat(p - n.p);
    const float L = len(d);
    if (L < 2.5f || L > (hurry ? 24.f : 14.f) || dot(d, f) < 0) continue;
    for (float e : {1.f, -1.f}) {
      const vec3 along = side(yawDir(o.yaw)) * e;
      if (dot(along, d) < 0) continue;
      curve_(w, n.p, f, p, norm(along + d / L));
      if (!rollable(w, n.p.y)) continue;
      q.way = w;
      q.own = true;
      q.s = 0;
      q.spot = k;
      q.line = -1;
      q.next = TK_NONE;
      q.wide = 0;
      return true;
    }
  }
  return false;
}
// The nearest place on a line to put the board down: level, straight, with room ahead and without the player about.
bool startOf(int i, int line, vec3 &at_, float &s) const {
  const Npc &n = npc[i];
  const Track &w = lineOf(ride[i].park, line);
  const float y0 = PARKS[ride[i].park].y;
  float bd = 1e9f;
  for (float a = 0; a < w.length(); a += .6f) {
    const vec2 p = w.at(a), e = w.at(a + 2.5f);
    const vec3 g{p.x, groundAt(p.x, p.y, y0 + .5f), p.y};
    const float d = len(flat(g - n.p));
    if (d > bd || fabsf(w.bend(a)) > .3f || fabsf(w.bend(a + 1.5f)) > .4f || fabsf(groundAt(e.x, e.y, y0 + .8f) - g.y) > .03f || fabsf(g.y - floorOf(ride[i].park)) > .06f) continue;
    if (len(flat(me - g)) < 4) continue;
    bd = d, at_ = g, s = a;
  }
  return bd < 1e8f;
}

// ---- on the board ----
struct Feel {
  float y, slope;
  vec3 up;
};
static Feel feel(vec3 p, vec3 f) {  // under the four wheels
  const vec3 t = side(f);
  auto g = [&](vec3 o) { return groundAt(p.x + o.x, p.z + o.z, p.y + .65f); };
  const float a = g(f * .215f), b = g(f * -.215f), c = g(t * .1f), d = g(t * -.1f);
  return {(a + b) * .5f, (a - b) / .43f, norm(cross(t * .2f + vec3{0, c - d, 0}, f * .43f + vec3{0, a - b, 0}))};
}
// Somebody or something on the stretch ahead of him. Returns how far off it is.
float ahead(int i, float far_) const {
  const Npc &n = npc[i];
  const Ride &q = ride[i];
  const Track &w = trackOf(q);
  for (float a = .5f; a < far_; a += .35f) {
    const vec2 e = w.at(q.s + a);
    const vec3 p{e.x, n.p.y, e.y};
    if (hero.veh < 0 && fabsf(me.y - p.y) < 2 && len(flat(me + flat(mv) * (a / std::max(q.v, 1.f)) - p)) < 1.05f) return a;
    if (len(flat(me - p)) < 1.05f && fabsf(me.y - p.y) < 2) return a;
    for (int k = 0; k < NPC_N; k++)
      if (k != i && npc[k].on && fabsf(npc[k].p.y - p.y) < 1.6f && len(flat(npc[k].p + flat(npc[k].v) * (a / std::max(q.v, 1.f)) - p)) < .72f) return a;
    if (carAt(p, .5f) >= 0) return a;
  }
  return 1e9f;
}
void bail(int i, bool hard) {
  Npc &n = npc[i];
  Ride &q = ride[i];
  const vec3 f = trackOf(q).dir(q.s), v = f * q.v;
  const float s = r.chance(.5f) ? 1.f : -1.f;
  if (hard && calm(n.p)) {
    NpcS o = shot_(i);
    const Skel k = riderSkel(o, n.look, gLastSnap());
    const int g = limp(i);
    n.rag = g;
    n.mood = false;
    n.mode = M_WALK;
    n.by = -1;
    n.asked = true;  // his friends have seen worse
    n.stun = n.dread = n.downT = n.cheer = n.clap = 0;
    n.from = n.p - f;
    rag[g].start(k, v * .9f + vec3{0, .4f, 0}, side(f) * (-2.2f * s));
    noiseAt(SX_BAIL, n.p, .5f, r.r(.95f, 1.08f));
    speak(n, sayFell(), true);
    to(q, RS_FETCH);
  } else {
    q.goal = f;
    n.v = v * .92f;
    n.dir = f;
    n.face = toYaw(f);
    n.sp = q.v;
    perform(q, TK_STEPOFF, .24f);
    to(q, RS_RUNOUT, r.r(.7f, 1.f));
    noiseAt(SX_CLANK, n.p, .25f, r.r(1.f, 1.15f));
    if (r.chance(.35f)) speak(n, sayFell());
  }
  q.brdYaw = wrapPi(q.brdYaw + r.r(-.4f, .4f));
  letGo(i, yawDir(toYaw(f) + s * (hard ? r.r(.6f, 1.0f) : r.r(.15f, .7f))) * (q.v * (hard ? r.r(1.f, 1.3f) : r.r(.7f, 1.1f))));  // out from under him
  for (int k = 0; k < NPC_N; k++)
    if (k != i && npc[k].on && len(npc[k].p - n.p) < 14 && up(npc[k]) && skates(npc[k])) look(npc[k], n.p, 2.5f), npc[k].react = std::max(npc[k].react, .5f);
}
// The snapshot of the last tick: riderSkel wants the time from it.
static const Snap &gLastSnap() {
  static Snap s;
  s.t = gTime;
  return s;
}
NpcS shot_(int i) const {
  NpcS o;
  const Npc &n = npc[i];
  o.id = (int16_t)n.id;
  o.p = n.p;
  o.yaw = n.yaw;
  o.phase = n.phase;
  o.speed = n.sp;
  o.gaze = n.gaze;
  skateWrite(n, o);
  return o;
}
void stomped(int i, bool good) {  // a landed trick: his friends say something, now and then a passer-by stops
  Npc &n = npc[i];
  Ride &q = ride[i];
  if (!good) return;
  bool said = false;
  for (int k = 0; k < NPC_N; k++) {
    Npc &m = npc[k];
    if (k == i || !skates(m) || m.mode != M_SKATE || (ride[k].stage != RS_REST && ride[k].stage != RS_SIT) || len(m.p - n.p) > 26) continue;
    look(m, n.p, 2);
    if (r.chance(.5f) && m.hypeT <= 0) m.hype = r.r(.3f, .8f), m.hypeT = r.r(.1f, .5f), m.lines = &sayProps();
    said = true;
  }
  if (said && r.chance(.3f)) noiseAt(SX_CHEER, n.p, .10f, r.r(1.f, 1.1f));
  if (q.trick >= TK_KICKFLIP && r.chance(.12f)) gather(n.p, 24, .10f, L_LOOK);
}
void roll(int i, float dt) {
  Npc &n = npc[i];
  Ride &q = ride[i];
  const Track &w = trackOf(q);
  const float L = w.length();
  const vec3 f = w.dir(q.s), was = n.p;
  const bool flying = q.trick >= TK_OLLIE;
  Feel g = feel({n.p.x, flying ? std::max(n.p.y, q.y0) : n.p.y, n.p.z}, f);
  const float bend = w.bend(q.s), slope = g.slope;
  auto level = [&](float a) {
    const vec2 e = w.at(q.s + a);
    return fabsf(groundAt(e.x, e.y, n.p.y + .7f) - n.p.y) < .04f;
  };
  // ---- speed
  if (!flying) {
    const bool flat_ = fabsf(slope) < .04f && level(1.2f) && level(2.4f);
    const float target = q.own ? 3.2f : PARKS[q.park].line[q.line].v;
    float acc = -RIDE_G * slope / sqrtf(1 + slope * slope) - .12f - .009f * q.v * q.v, brake = 0, cap = 99;
    if (flat_)
      for (float a = 0; a < 2; a += .4f) {
        const float k = fabsf(w.bend(q.s + a));
        if (k > .1f) cap = std::min(cap, sqrtf(5.f / k + 2 * 1.8f * a));
      }
    if (q.own) cap = std::min(cap, sqrtf(.04f + 2 * 1.5f * std::max(0.f, L - q.s - .1f)));
    const bool steep = fabsf(slope) > .12f;
    if (!steep) {
      if (const float a = ahead(i, 1.2f + q.v * .9f); a < 90) {
        cap = std::min(cap, sqrtf(2 * 3.6f * std::max(0.f, a - 1.2f)));
        q.next = TK_NONE;
      }
      if (runT > 0 && !inLine(n.p, .2f)) {  // stops short of his line
        for (float a = .6f; a < 1.2f + q.v * q.v / 6; a += .4f) {
          const vec2 e = w.at(q.s + a);
          if (inLine({e.x, n.p.y, e.y}, .4f)) {
            cap = std::min(cap, sqrtf(2 * 4.2f * std::max(0.f, a - .5f)));
            break;
          }
        }
      }
    }
    if (q.v > cap) brake = std::min(5.f, (q.v - cap) * 9);
    if (q.v > target - .15f) q.eager = false;  // two or three pushes, then he lets it run
    if (q.v < target - 1.1f) q.eager = true;
    bool soon = false;  // a trick is coming up: no more pushes
    if (!q.own && runT <= 0 && q.v > 2.6f)
      for (int c : w.cue)
        if (const float d = fmodf(abs(c) * TRACK_STEP - q.s + L, L); d < q.v * 1.35f) soon = true;
    if (q.push <= 0 && flat_ && brake <= 0 && q.eager && !soon && q.v < cap - .35f && q.next == TK_NONE && fabsf(bend) < .45f && q.nose < .2f && q.low < .3f && (!q.own || L - q.s > 3.5f)) {
      q.push = 1e-4f;
    }
    if (q.push > 0) {
      const float a0 = q.push * RIDE_PUSH;
      q.push += dt / RIDE_PUSH;
      const float a = q.push * RIDE_PUSH;
      if (a0 < .25f && a >= .25f) noiseAt(SX_PUSH, n.p, .26f, r.r(.9f, 1.1f));
      if (a > .25f && a < .45f) acc += 5.4f;
      if (q.push >= 1) q.push = 0, q.back = !q.back;
    }
    q.nose = damp(q.nose, brake > .8f && q.push <= 0 ? .55f : slope * sgn(q.v) > -.3f && g.up.y < .84f && fabsf(bend) > .75f && (q.laps + q.id) % 2 ? .9f : 0.f, 9, dt);
    q.v = std::max(steep ? 1.25f : 0.f, q.v + (acc - brake) * dt);
  }
  // ---- along the line
  const float s0 = q.s;
  q.s += q.v * dt / sqrtf(1 + (flying ? 0 : slope * slope));
  if (w.closed && q.s >= L) q.s -= L, q.laps++;
  const vec2 e = w.at(q.s);
  const vec3 nf = w.dir(q.s);
  q.wide = q.own ? 0 : q.wide;
  n.p.x = e.x + side(nf).x * q.wide;
  n.p.z = e.y + side(nf).z * q.wide;
  g = feel({n.p.x, flying ? std::max(n.p.y, q.y0) : n.p.y, n.p.z}, nf);
  // ---- tricks
  if (!q.own && !flying && runT <= 0)
    for (int c : w.cue) {
      const float at_ = abs(c) * TRACK_STEP, d = fmodf(at_ - q.s + L, L), d0 = fmodf(at_ - s0 + L, L), prep = q.v * .45f + .05f;
      if (d < prep && d0 >= prep && q.push <= 0 && q.v > 2.f && q.nose < .2f && q.next == TK_NONE && r.chance(.80f)) {
        q.next = c < 0 || r.chance(.38f) ? TK_OLLIE : r.chance(.60f) ? TK_KICKFLIP : r.chance(.5f) ? TK_HEELFLIP : TK_SHOVE;
        q.fails = r.chance((1 - q.skill) * (q.next == TK_OLLIE ? .18f : .55f));
      }
      if (d0 < 1 && d > L - 1 && q.next != TK_NONE) {
        q.vy = r.r(2.5f, 2.9f) + (q.next == TK_OLLIE ? 0 : .15f);
        q.y0 = n.p.y;
        float T = .1f;  // until the ground comes up again
        for (; T < 1.1f; T += .01f) {
          const vec2 z = w.at(q.s + q.v * T);
          if (q.y0 + q.vy * T - .5f * RIDE_G * T * T <= groundAt(z.x, z.y, q.y0 + .5f)) break;
        }
        perform(q, q.next, T);
        q.next = TK_NONE;
        noiseAt(SX_POP, n.p, .42f, r.r(.94f, 1.08f));
      }
    }
  float dip = q.next != TK_NONE ? .62f : 0;
  if (q.trick >= TK_OLLIE) {
    q.u += dt / q.dur;
    const float t = q.u * q.dur;
    n.p.y = std::max(q.y0 + q.vy * t - .5f * RIDE_G * t * t, g.y);
    if (q.u >= 1) {
      n.p.y = g.y;
      const bool good = !q.fails;
      noiseAt(SX_LAND, n.p, .40f, r.r(.95f, 1.06f));
      q.lowV += 4.4f;
      if (good) stomped(i, true);
      perform(q, TK_NONE, 1);
      if (!good) {
        bail(i, r.chance(.38f) && q.v > 2.4f);
        return;
      }
    }
  } else
    n.p.y = g.y;
  // ---- the body goes with what he feels: gravity against the change of his speed
  const vec3 vel = (n.p - was) / dt, a = (vel - q.vel) / dt;
  q.vel = vel;
  const bool air = q.trick >= TK_OLLIE;
  vec3 want = air ? vec3{0, 1, 0} : a * .8f + vec3{0, RIDE_G, 0};
  const float load = len(want);
  if (want.y < 1 || load > 60) want = g.up * RIDE_G;
  if (!air) want = norm(want) * .5f + g.up * .35f + vec3{0, .15f, 0} + side(nf) * (.5f * clampf(bend * q.v * q.v / RIDE_G, -.6f, .6f) * g.up.y);
  q.body = norm(damp(q.body, norm(want), 9, dt));
  q.up = norm(damp(q.up, air ? norm(g.up + vec3{0, .5f, 0}) : g.up, air ? 6 : 40, dt));
  q.lean = damp(q.lean, clampf(bend * q.v * q.v / 6.f, -1, 1), 7, dt);
  if (!air) dip = std::max(dip, .34f * smooth(.96f, .70f, g.up.y));  // low on the transitions
  q.lowV += ((dip - q.low) * 170 - q.lowV * 21) * dt;
  q.low = clampf(q.low + q.lowV * dt, 0, .95f);
  // ---- which way everything points
  const float go = toYaw(nf);
  q.brdYaw = q.goofy ? wrapPi(go + PI) : go;
  n.yaw = n.face = wrapPi(q.brdYaw + PI / 2);
  n.dir = nf;
  n.v = nf * q.v;
  n.sp = q.v;
  q.brd = n.p;
  const vec2 h = w.at(q.s + 1.6f + q.v * .4f);
  float gz = wrapPi(toYaw(vec3{h.x - n.p.x, 0, h.y - n.p.z}) - go);
  if (n.eyeT > 0 && !air && q.next == TK_NONE) gz = wrapPi(toYaw(n.eye - n.p) - go);
  n.gaze = damp(n.gaze, clampf(gz, -1.2f, 1.2f), 6, dt);
}
// The board without him: rolls on until it stops, and does not go through anything.
void loose(int i, float dt) {
  Ride &q = ride[i];
  auto h = [&](float x, float z) { return groundAt(q.brd.x + x, q.brd.z + z, q.brd.y + .3f); };
  const vec3 down{h(-.15f, 0) - h(.15f, 0), 0, h(0, -.15f) - h(0, .15f)};
  if (const float m = len(down) / .3f; m > .06f && m < 2) q.brdV += down * (RIDE_G / .3f / (1 + m * m) * dt);  // back down the ramp
  const float v = len(q.brdV);
  if (v < .05f) {
    q.brdV = {0, 0, 0};
    return;
  }
  const float l = std::max(0.f, v - 2.2f * dt);
  q.brdV *= l / v;
  q.brd += q.brdV * dt;
  vec3 nn;
  if (W.collide(q.brd, .16f, .12f, .4f, nn) && dot(q.brdV, nn) < 0) q.brdV = (q.brdV - nn * (1.5f * dot(q.brdV, nn))) * .6f, noiseAt(SX_CLANK, q.brd, .12f + .04f * v, 1.1f);
  const float g = groundAt(q.brd.x, q.brd.z, q.brd.y + .3f);
  q.brd.y = q.brd.y < g ? g : std::max(g, q.brd.y - 3.5f * dt);
}

static float approachTo(float a, float b, float d) { return a < b ? std::min(b, a + d) : std::max(b, a - d); }
// ---- a turn ----
bool skate(int i, float dt, bool bailed) {  // a whole turn in place of person(); true when the player ran into him
  Npc &n = npc[i];
  Ride &q = ride[i];
  if (q.id != n.id) {
    resume(n);
    return false;
  }
  q.t += dt;
  const vec3 d = flat(n.p - me);
  const bool on = q.stage == RS_ROLL || q.stage == RS_MOUNT || q.stage == RS_OFF, idle_ = q.stage == RS_REST || q.stage == RS_SIT;
  // ---- frightened, or run into
  if (hero.aim > .3f && !hero.dead && aimedAt(n) && n.dread <= 0) n.dread = .3f, n.from = me, n.fuss = 9, n.lines = &L_GUN;
  if (n.dread > 0 && (n.dread -= dt) <= 0) {
    const Lines *l = n.lines;
    if (q.stage == RS_SIT || q.stage == RS_RISE) n.p = restAt(q.park, q.spot) + yawDir(n.yaw) * .55f, n.p.y = groundAt(n.p.x, n.p.z, n.p.y + .2f);
    if (on) letGo(i, n.v);
    perform(q, TK_NONE, 1);
    n.phone = 0;
    flee(i, n.from, n.fuss);
    if (r.chance(.5f)) speak(n, l ? *l : L_FLEE);
    return false;
  }
  if (n.hypeT > 0 && (n.hypeT -= dt) <= 0 && idle_) {
    if (r.chance(.6f))
      n.cheer = std::max(n.cheer, n.hype);
    else
      n.clap = 1;
    if (r.chance(.45f)) speak(n, n.lines ? *n.lines : sayProps());
  }
  bool hit_ = false;
  if (!bailed && hero.veh < 0 && hero.mode != PM_RAGDOLL && !hero.dead && n.stun <= 0 && len(d) < .47f && fabsf(me.y - n.p.y) < 1.2f && spd > (hero.mode == PM_BOARD ? 1.1f : 3.4f) && q.stage != RS_SIT && q.stage != RS_RISE) {
    hit_ = true;
    n.stun = 1;
    n.slide = norm(d + flat(mv) * .1f) * std::min(4.f, 2 + spd * .25f);
    speak(n, L_BUMP, true);
    if (q.stage == RS_ROLL && q.trick < TK_OLLIE) bail(i, false);
  }
  // ---- hands and head
  float arm = 0, gz = 0;
  int hold = HD_NONE;
  n.a = damp(n.a, q.stage == RS_SIT ? 1.f : 0.f, runT > 0 ? 9 : 5, dt);
  if (q.stage == RS_SIT && n.a > .97f) n.a = 1;
  n.b = 0;
  n.react = damp(n.react, 0, 2.2f, dt);
  n.talk = damp(n.talk, 0, 4, dt);
  if (q.trick != TK_NONE && q.trick < TK_OLLIE) {
    q.u += dt / q.dur;
    if (q.u >= 1) perform(q, TK_NONE, 1);
  }
  const vec3 step = aside(n);
  const bool must = (runT > 0 || spd > 3) && len(step) > 0;
  switch (q.stage) {
    case RS_REST:
    case RS_RISE:
    case RS_SIT: {
      const vec3 p = restAt(q.park, q.spot);
      const float yaw = PARKS[q.park].rest[q.spot].yaw;
      if (q.stage != RS_REST) {
        n.p = p;
        n.yaw = n.face = yaw;
        n.v = {0, 0, 0};
        n.sp = 0;
        q.brd = p + yawDir(yaw) * .62f + side(yawDir(yaw)) * .42f;
        q.brd.y = groundAt(q.brd.x, q.brd.z, p.y - .2f);
        q.brdYaw = wrapPi(yaw + PI / 2 + .2f);
        q.held = false;
        if (q.stage == RS_RISE) {
          if (n.a < .03f) {
            n.p = p + yawDir(yaw) * .55f;
            n.p.y = groundAt(n.p.x, n.p.z, p.y - .1f);
            n.a = 0;
            layWay(n);
            to(q, RS_FETCH);
          }
          break;
        }
        if (runT > 0 && len(d) < 16 && q.t > .1f * (n.id % 5)) {  // off the ledge, he may want to grind it
          to(q, RS_RISE);
          break;
        }
      } else {
        if (must)
          n.v = damp(n.v, step * 2.8f, 9, dt), n.face = toYaw(n.v), q.held = true, q.goal = p, layWay(n), to(q, RS_HOME);
        else {
          n.v = damp(n.v, {0, 0, 0}, 9, dt);
          n.face = yaw + .22f * sinf(gTime * .13f + n.id);
          if (q.style == 0) {  // a foot on his board
            q.held = false;
            hold = HD_DECK;
            arm = n.sp < .1f && q.t > .8f ? 1.f : 0.f;
            const vec3 f = yawDir(n.yaw);
            if (arm > 0 && n.phone < .02f) q.side = 0;
            q.side = .05f * sinf(q.t * 1.7f) * n.phone;
            q.brd = damp(q.brd, n.p + f * (.27f + q.side) + side(f) * .10f, 14, dt);
            q.brd.y = groundAt(q.brd.x, q.brd.z, n.p.y + .3f);
            q.brdYaw += wrapPi(n.yaw - q.brdYaw) * (1 - expf(-10 * dt));
          } else if (q.style == 1)
            q.held = true, hold = HD_BOARD, arm = 1;
          else if (q.t > .7f)
            hold = HD_NONE;
        }
      }
      if (n.eyeT <= 0 && (tick + i) % 40 == 0) {  // watches whoever rides, the player first
        int b = -1;
        for (int k = 0; k < NPC_N; k++)
          if (k != i && rolling(k) && len(npc[k].p - n.p) < 34) b = b < 0 || r.chance(.5f) ? k : b;
        if (hero.mode == PM_BOARD && spd > 1.5f && len(d) < 34)
          look(n, me, .5f);
        else if (b >= 0)
          look(n, npc[b].p, .5f);
      }
      if (n.sayT <= 0 && len(d) < 13 && r.chance(dt * .04f)) speak(n, sayLounge());
      if (runT > 0) {
        q.len = std::max(q.len, q.t + r.r(1, 6));
        break;
      }
      if (q.t > q.len) {
        if (skating_() < .08f) {
          to(q, q.stage == RS_SIT ? RS_RISE : q.held ? RS_LEAVE : RS_FETCH);
          break;
        }
        int l = r.i(PARKS[q.park].lines), busy = 0;
        for (int k = 0; k < NPC_N; k++) busy += skates(npc[k]) && ride[k].line >= 0;
        vec3 g;
        float s;
        q.len = q.t + r.r(1, 3);
        for (int k = 0; k < PARKS[q.park].lines; k++, l = (l + 1) % PARKS[q.park].lines)
          if (busy < 2 && lineFree(q.park, l, i) && startOf(i, l, g, s)) {
            q.line = l;
            q.goal = g;
            q.s = s;
            q.own = false;
            layWay(n);
            to(q, q.stage == RS_SIT ? RS_RISE : q.held ? RS_LIFT : RS_FETCH);
            break;
          }
      }
      break;
    }
    case RS_FETCH:
      loose(i, dt);
      q.held = false;
      q.goal = q.brd - side(yawDir(q.brdYaw)) * .30f;
      if (must)
        n.v = damp(n.v, step * 3.2f, 9, dt), n.face = toYaw(n.v), layWay(n);
      else if (runT > 0 && inLine(q.goal, .3f))
        n.v = damp(n.v, {0, 0, 0}, 9, dt);  // it can wait
      else if (stroll(i, dt, .28f, n.limp > 0 ? .9f : 1.7f) || (q.t > 14 && len(flat(q.brd - n.p)) < 1.6f))
        to(q, RS_LIFT);
      if (q.t > 30) q.brd = n.p, q.brdV = {0, 0, 0};
      look(n, q.brd, .2f);
      break;
    case RS_LIFT:
      loose(i, dt);
      n.v = damp(n.v, {0, 0, 0}, 12, dt);
      if (!q.held) n.face = wrapPi(q.brdYaw + PI / 2);
      if (n.phone > 0) hold = HD_BOARD, arm = 1;
      if (n.sp < .2f && (q.held || (fabsf(wrapPi(n.face - n.yaw)) < .12f && len(q.brdV) < .05f) || q.t > 2)) q.held = true, hold = HD_BOARD, arm = 1;
      if (n.phone > .93f && q.held) {
        layWay(n);
        if (skating_() < .08f)
          to(q, RS_LEAVE);
        else if (q.line >= 0 && runT <= 0) {
          float s;
          if (startOf(i, q.line, q.goal, s)) q.s = s;
          to(q, RS_TO_LINE);
        } else
          home(i);
      }
      break;
    case RS_HOME:
      q.held = true;
      hold = HD_BOARD;
      arm = 1;
      q.goal = restAt(q.park, q.spot) + (PARKS[q.park].rest[q.spot].sit ? yawDir(PARKS[q.park].rest[q.spot].yaw) * .55f : vec3{0, 0, 0});
      if (PARKS[q.park].rest[q.spot].sit) q.goal.y = n.p.y;
      if (must)
        n.v = damp(n.v, step * 3.2f, 9, dt), n.face = toYaw(n.v), layWay(n);
      else if (stroll(i, dt, .14f, runT > 0 ? 2.f : 1.4f) || (q.stuck > 6 && len(flat(q.goal - n.p)) < 1.2f))
        settleDown(i);
      else if (q.stuck > 5 || q.t > 45)
        home(i);
      break;
    case RS_TO_LINE:
      q.held = true;
      hold = HD_BOARD;
      arm = 1;
      if (runT > 0) {
        home(i);
        break;
      }
      if (must)
        n.v = damp(n.v, step * 2.8f, 9, dt), n.face = toYaw(n.v), layWay(n);
      else if (stroll(i, dt, .16f, 1.55f)) {
        const float y = toYaw(lineOf(q.park, q.line).dir(q.s));
        q.brdYaw = q.goofy ? wrapPi(y + PI) : y;
        to(q, RS_DOWN);
      } else if (q.t > 40)
        home(i);
      break;
    case RS_DOWN: {  // the board goes down in front of him, across the way he faces
      const vec2 e = lineOf(q.park, q.line).at(q.s);
      const vec3 b{e.x, groundAt(e.x, e.y, n.p.y + .4f), e.y}, f = yawDir(q.brdYaw), at_ = standBy(b, q.brdYaw);
      if (runT > 0) {
        home(i);
        break;
      }
      n.v = flat(at_ - n.p) * 5;
      n.face = wrapPi(q.brdYaw + PI / 2);
      hold = HD_BOARD;
      arm = q.t > .35f && fabsf(wrapPi(n.face - n.yaw)) < .15f ? 0.f : 1.f;
      q.held = true;
      q.brd = b;
      if (q.t > .5f && n.phone < .02f && len(flat(at_ - n.p)) < .03f && fabsf(wrapPi(n.face - n.yaw)) < .05f && !inLine(b + trackOf(q).dir(q.s) * 1.5f, 1) && ahead(i, 3) > 90) {
        q.held = false;
        q.up = q.body = {0, 1, 0};
        q.v = 0;
        q.vel = {0, 0, 0};
        q.low = q.lowV = q.lean = q.nose = q.push = 0;
        q.back = false;
        q.laps = 0;
        q.wide = 0;
        q.next = TK_NONE;
        perform(q, TK_MOUNT, .55f);
        to(q, RS_MOUNT);
      } else if (q.t > 9)
        home(i);
      (void)f;
      break;
    }
    case RS_MOUNT:
    case RS_OFF: {
      const float u = q.stage == RS_MOUNT ? (q.trick == TK_MOUNT ? q.u : 1) : q.trick == TK_DISMOUNT ? 1 - q.u : 0;
      const vec3 a = standBy(q.brd, q.brdYaw);
      n.p = lerp(vec3{a.x, groundAt(a.x, a.z, q.brd.y + .3f), a.z}, q.brd, smooth(0, 1, u));
      n.v = {0, 0, 0};
      n.sp = 0;
      n.yaw = n.face = wrapPi(q.brdYaw + PI / 2);
      n.gaze = damp(n.gaze, 0, 6, dt);
      if (q.stage == RS_MOUNT && u >= 1)
        to(q, RS_ROLL, 1 + (int)(r.f() * 2.4f)), n.p = q.brd;
      else if (q.stage == RS_OFF && u <= 0) {
        n.gy = n.p.y;
        n.phone = 0;
        to(q, RS_LIFT);
      }
      n.stun -= 0;
      break;
    }
    case RS_ROLL: {
      const bool air = q.trick >= TK_OLLIE;
      const Track &w = trackOf(q);
      const bool level = q.up.y > .985f && !air;
      if (level && !q.own && q.push <= 0) {
        if ((runT > 0 || q.laps >= (int)q.len || skating_() < .08f) && (tick + i) % 5 == 0 && q.next == TK_NONE) {
          if (!rollHome(i, runT > 0) && q.laps > (int)q.len + 1) q.v = std::max(0.f, q.v - .4f);
        }
      }
      if (must && level && q.v < 6.5f) {  // no time for anything else: off the board, and out of there
        n.v = step * 3.4f;
        q.brdYaw = q.goofy ? wrapPi(toYaw(w.dir(q.s)) + PI) : toYaw(w.dir(q.s));
        perform(q, TK_STEPOFF, .24f);
        n.dir = step;
        n.face = toYaw(step);
        q.goal = step;
        letGo(i, norm(w.dir(q.s) * .4f + step) * std::max(3.4f, q.v));
        to(q, RS_RUNOUT, .9f);
        break;
      }
      if (q.own && q.s >= w.length() - .25f && q.v < .9f) {
        q.v = 0;
        perform(q, TK_DISMOUNT, .5f);
        to(q, RS_OFF);
        break;
      }
      q.wait = q.v < .15f ? q.wait + dt : 0;
      if (q.wait > (runT > 0 ? .15f : 2.2f) && !air && level && q.push <= 0) {  // somebody stands there for good
        q.line = -1;
        q.wait = q.v = 0;
        perform(q, TK_DISMOUNT, .5f);
        to(q, RS_OFF);
        break;
      }
      roll(i, dt);
      n.stun -= dt;
      return hit_;
    }
    case RS_RUNOUT:
      loose(i, dt);
      if (must) q.goal = step;
      n.v = damp(n.v, must ? q.goal * 3.4f : vec3{0, 0, 0}, must ? 7 : 2.6f, dt);
      if (len(n.v) > .5f) n.face = toYaw(n.v);
      if (q.t > q.len && !must && n.sp < .9f) to(q, RS_FETCH), layWay(n);
      break;
    case RS_LEAVE:
      if (!q.held || n.phone < .9f) {
        q.held = true;
        hold = HD_BOARD;
        arm = 1;
        n.v = damp(n.v, {0, 0, 0}, 9, dt);
        break;
      }
      resume(n);  // from here on he is one of the crowd, with a board in his hand
      n.hold = HD_BOARD;
      n.stopT = 1e6f;
      return hit_;
    default:
      home(i);
  }
  // ---- the pose
  if (hold != n.hold && n.phone > .02f)  // what the hand did comes to an end first
    arm = 0;
  else
    n.hold = hold;
  if (n.cheer > .1f && n.hold == HD_BOARD) n.cheer = std::min(n.cheer, .9f);
  n.phone = n.hold == HD_BOARD ? approachTo(n.phone, arm, dt / .75f) : damp(n.phone, arm, 7, dt);
  if (arm <= 0 && n.phone < .02f) n.phone = 0;
  if (arm >= 1 && n.phone > .98f) n.phone = 1;
  if (q.stage != RS_MOUNT && q.stage != RS_OFF && q.stage != RS_SIT && q.stage != RS_RISE) feet(i, dt, q.stage == RS_RUNOUT ? 12 : 7);
  if (q.held && q.stage != RS_DOWN && q.stage != RS_LIFT && n.phone >= 1) {  // under his hand, should he drop it
    const vec3 at_ = n.p + yawDir(n.yaw) * .30f;
    q.brd = {at_.x, groundAt(at_.x, at_.z, n.p.y + .4f), at_.z};
    q.brdYaw = wrapPi(n.yaw - PI / 2);
    q.brdV = {0, 0, 0};
  }
  if (q.stage != RS_MOUNT && q.stage != RS_OFF) {
    if (n.eyeT > 0) gz = wrapPi(toYaw(n.eye - n.p) - n.yaw);
    if (n.eyeT <= 0 && idle_) gz = .5f * sinf(gTime * .31f + n.id) * smooth(.2f, .8f, sinf(gTime * .17f + n.id * 2.3f));
    if (fabsf(gz) > 2.1f) gz = 0;
    n.gaze = damp(n.gaze, clampf(gz, -1.15f, 1.15f), 5, dt);
  }
  return hit_;
}
// Before anybody's turn: whether they make way, and what became of those who were taken off their board by something else.
void skaterStep(float dt) {
  if (skaters() == 0) {
    runT = 0;
    return;
  }
  const bool was = runT > 0;
  bool here = false;
  for (int k = 0; k < PARK_N; k++) here |= len(flat(parkMiddle(k) - me)) < 42;
  runT = playerRun && here ? RUN_REST : std::max(0.f, runT - dt);
  if (runT > 0 && !was)
    for (int i = 0; i < NPC_N; i++)
      if (rolling(i) && len(npc[i].p - me) < 22) {
        speak(npc[i], sayMakeWay());
        break;
      }
  for (int i = 0; i < NPC_N; i++) {
    Npc &n = npc[i];
    Ride &q = ride[i];
    if (q.id < 0) continue;
    if (!n.on || n.id != q.id) {
      q.id = -1;
      continue;
    }
    if (n.mode == M_SKATE && n.rag < 0) continue;
    if (q.stage == RS_LEAVE) {
      if (n.hold != HD_BOARD) n.hold = n.mode == M_WALK && n.rag < 0 && n.phone < .05f ? (int)HD_BOARD : n.hold;
      q.brd = n.p + side(yawDir(n.yaw)) * .3f;
      q.brdYaw = n.yaw;
      continue;
    }
    if (q.stage != RS_FETCH) {  // knocked down, or gone
      if (q.stage == RS_ROLL) letGo(i, trackOf(q).dir(q.s) * q.v);
      q.held = false;
      q.line = -1;
      q.brd.y = groundAt(q.brd.x, q.brd.z, q.brd.y + .3f);
      perform(q, TK_NONE, 1);
      to(q, RS_FETCH);
    }
    q.t = 0;
    loose(i, dt);
    if (n.rag < 0 && n.hp > 0 && (n.mode == M_WALK || n.mode == M_STAND) && !n.role && n.dread <= 0 && calm(n.p) && n.stun <= 0) {
      if (len(flat(n.p - q.brd)) < 60) {
        part(i);
        leave(n);
        n.mode = M_SKATE;
        n.act = AC_NONE;
        n.hold = HD_NONE;
        n.phone = n.a = n.b = 0;
        layWay(n);
      } else if (!seen(q.brd))
        q.id = -1;
    }
  }
}
void skateWrite(const Npc &n, NpcS &o) const {
  const Ride &q = ride[&n - npc];
  if (q.id != n.id) return;
  if (q.stage == RS_LEAVE && n.mode != M_SKATE && n.hold != HD_BOARD) return;
  const bool on = n.mode == M_SKATE && n.rag < 0 && (q.stage == RS_ROLL || q.stage == RS_MOUNT || q.stage == RS_OFF || (q.stage == RS_RUNOUT && q.trick == TK_STEPOFF));
  o.item = (int16_t)(SKB_ON | q.deck * SKB_DECK | (q.goofy ? SKB_GOOFY : 0) | q.trick * SKB_TRICK | (q.back ? SKB_BACK : 0));
  o.pet = q.brd;
  o.petYaw = q.brdYaw;
  o.petPh = (float)q.tricks + std::min(q.u, .9995f);
  if (n.rag < 0 && n.mode == M_SKATE && (q.stage == RS_SIT || q.stage == RS_RISE)) o.pose = PK_SIT, o.speed = 0;
  if (!on) return;
  o.pose = PK_SKATE;
  o.hold = HD_NONE;
  o.a = q.up.x;
  o.b = q.up.z;
  o.react = q.body.x;
  o.talk = q.body.z;
  o.cheer = q.lean;
  o.clap = q.low;
  o.phone = q.nose;
  if (q.trick != TK_STEPOFF) o.phase = q.back ? 1 - q.push : q.push;
}
void sceneWrite(const Npc &n, NpcS &o) const {  // the last word on what the snapshot says of him
  pastimeWrite(n, o);
  skateWrite(n, o);
}
void sceneDraw(MB &b, const Snap &s, const View &v) {  // what draw() does not: the boards
  pastimeDraw(b, s, v);
  boardsDraw(s, v);
}
// Every board: under its rider, in his hand, or wherever it rolled when he fell off.
void boardsDraw(const Snap &s, const View &v) {
  for (int i = 0; i < NPC_N; i++) {
    const NpcS &n = s.npc[i];
    if (n.id < 0 || !(n.item & SKB_ON)) continue;
    const vec3 d = n.pet - v.eye;
    if (len(d) > 95 || dot(d, norm(v.at - v.eye)) < -3) continue;
    vec3 p;
    quat q;
    if (n.pose == PK_SKATE && (n.item / SKB_TRICK & 15) != TK_STEPOFF) {
      const RidePose o = rideOf(n);
      p = o.board, q = o.bq;
    } else {
      const vec3 f = yawDir(n.petYaw), t = side(f);
      auto y = [&](vec3 a) { return groundAt(n.pet.x + a.x, n.pet.z + a.z, n.pet.y + .30f); };
      const vec3 u = norm(cross(t * .2f + vec3{0, clampf(y(t * .1f) - y(t * -.1f), -.2f, .2f), 0}, f * .43f + vec3{0, clampf(y(f * .215f) - y(f * -.215f), -.5f, .5f), 0}));
      p = n.pet;
      q = qbasis(f - vec3{0, dot(f, u) / std::max(u.y, .1f), 0}, u);
      if (n.hold == HD_BOARD && n.pose != PK_RAGDOLL && n.phone > 0) {
        const Skel k = personSkel(n, gWardrobe[n.look], s);
        const BoardUp o = boardUp(n.pet, qrot(q, {1, 0, 0}), u, yawDir(n.yaw), side(yawDir(n.yaw)), k.j[J_HAR], smooth(0, 1, n.phone));
        p = o.p, q = o.q;
      }
    }
    R.inst(&boardMesh[n.item / SKB_DECK & 7], mTrans(p) * mQuat(q));
  }
}
