#include "game.h"
// Part of Life, see life/golfers.inl.
namespace {
const Golf::Land &turfOf() { return Golf::land(); }
vec3 onTurf(float x, float z) { return {x, terrainY(x, z), z}; }
vec2 xz(vec3 p) { return {p.x, p.z}; }
float gap2(vec2 a, vec2 b) { return sqrtf(Golf::Land::len2(a - b)); }
}  // namespace
#define TALK(name, ...)                                    \
  static const Lines &name() {                             \
    static const char *const v[] = {__VA_ARGS__};          \
    static const Lines l{v, (int)(sizeof v / sizeof *v)};  \
    return l;                                              \
  }
TALK(golfIdle, "I'm only here for the sandwich.", "My doctor said walk. He didn't say happy.", "I told the office I'm in Hartford.", "These shoes cost more than my car.",
     "What do you want on this one, a nickel a hole?", "I had a lesson. It made me worse.", "You can see Manhattan from here. Nobody looks.", "He counts like he does his taxes.",
     "I used to hate this. I still do.", "Nice day for it. If you like suffering.")
TALK(golfGood, "Oh, that's pretty!", "Look at THAT!", "Where's that been all day?", "Somebody call my father-in-law!", "You could putt that in the dark!", "Now he'll talk about it till Christmas.")
TALK(golfBad, "I meant to do that.", "Sun was in my eyes.", "That's a provisional.", "New clubs. Six hundred dollars.", "Don't say anything.", "It's the wind.", "Mulligan. I'm taking a mulligan.")
TALK(golfWet, "And that's the lake again.", "That was a brand new ball!", "There's a fish with a headache.", "I should buy shares in that pond.")
TALK(golfSunk, "In the hole!", "Pay up, gentlemen.", "And THAT is how it's done.", "Write it down before I wake up!", "Never in doubt.")
TALK(golfFore, "FORE!", "Fore! FORE!", "HEADS UP!")
TALK(golfStruck, "Ow! Who hit that?!", "I've been SHOT! By a BALL!", "You're supposed to yell FORE!", "My lawyer plays here, pal!")
TALK(golfTurf, "Get that thing off the grass!", "That's a GREEN, you lunatic!", "Carts stay on the PATH!", "They mow that with SCISSORS!", "I'm telling the starter!", "Do you know what that grass COSTS?")
TALK(golfLine, "You're standing in my line.", "Hey. Hey! I'm hitting here.", "Step aside, would you?", "Any day now, pal.")
TALK(golfThrough, "Go ahead, play through.", "You first. We're in no hurry.", "Go on, we'll learn something.")
TALK(golfRange, "Two hundred balls. One good one.", "Keep the head down. Keep the head down.", "The one-fifty sign had it coming.", "It's all in the hips. My hips are fifty-eight.")
TALK(golfPutts, "It breaks left. It always breaks left.", "Gimme.", "Went right around it!", "On the carpet at home they all go in.")
TALK(golfStarter, "Welcome to Palisade Heights. Shirts have collars here.", "Tee times are at the desk, sir.", "Pro shop's open. So is the bar.", "The seventh runs along the lake. Bring extra balls.",
     "Carts stay on the path, please.")
TALK(golfBarn, "They're all charged. Twenty miles, if you don't floor it.", "Bring it back with four wheels.", "Last fella parked his in the lake.", "Key's in it. Nobody steals a golf cart.")
#undef TALK

int Life::golfers() const {
  int c = 0;
  for (int i = 0; i < NPC_N; i++) c += npc[i].on && golfer[i].job && golfer[i].id == npc[i].id;
  return c;
}
// ---- who ----
Look Life::golferLook(Rng &r) {
  static const unsigned shirt[] = {0xe0d9c4, 0x1f3a5c, 0x7a1f28, 0x2f5a3c, 0xd2b24a, 0x6f8fb0, 0xb8604a, 0x3a3c46, 0xc9c4b4}, pant[] = {0xb7a47c, 0x8d7f60, 0x23283a, 0x5b5f62, 0xcfc6ae, 0x3f4a38},
                        cap[] = {0xeeeae0, 0x1c2a4a, 0x2a4f34, 0x8a2420, 0xc8b88c};
  Look l;
  do l = r.chance(.5f) ? elder(r) : citizenLook(r);
  while (l.hairT == 7 || l.hairT == 6);
  const bool cold = gEnv.rain > .15f || r.chance(.35f);
  l.topT = cold ? (r.chance(.6f) ? 2 : 6) : 0;
  l.longS = cold || r.chance(.4f);
  l.top = rgb(shirt[r.i(9)]);
  l.top2 = l.top * .8f;
  l.stripes = false;
  l.pants = rgb(pant[r.i(6)]);
  l.hatT = r.chance(.68f) ? 2 : r.chance(.3f) ? 3 : 0;
  l.hat = rgb(cap[r.i(5)]);
  l.capBack = l.open = l.skirt = l.phones = false;
  l.wear = 0;
  l.baggy = 1.12f;
  l.shoeT = 1;
  l.shoe = rgb(r.chance(.55f) ? 0xe8e4da : 0x3a2618);
  l.sole = rgb(0x8a7a60);
  l.bag = l.hold = 0;
  faceOf(l);
  return l;
}
Look Life::clubLook(Rng &r, int job) {  // the staff wear the green of the club
  Look l = job == GJ_STARTER ? elder(r) : citizenLook(r);
  if (l.hairT == 7 || l.hairT == 6) l.hairT = 0;
  const bool keeper = job == GJ_MOWER;
  l.topT = job == GJ_STARTER ? 4 : keeper ? 2 : 0;
  l.top = rgb(keeper ? 0x55603c : 0x1f4a34);
  l.top2 = rgb(0xe6e0cc);
  l.trim = rgb(0xc9a23a);
  l.pants = rgb(job == GJ_STARTER ? 0x8d8772 : keeper ? 0x4a4434 : 0xb7a47c);
  l.longS = job != GJ_BARN;
  l.hatT = job == GJ_STARTER ? 0 : 2;
  l.hat = rgb(keeper ? 0x8a7a4c : 0x1f4a34);
  l.capBack = l.open = l.skirt = l.phones = l.stripes = false;
  l.wear = job == GJ_BARN ? WR_POUCH : job == GJ_STARTER ? WR_TIE : 0;
  l.shoeT = keeper ? 2 : 1;
  l.shoe = rgb(0x3a2a1c);
  l.bag = l.hold = 0;
  faceOf(l);
  return l;
}
// ---- where ----
vec3 Life::fairwayAt(int hole, float s, float side_, vec3 *dir) {  // s metres from the tee, side_ metres to the right
  const auto &m = turfOf().mid[hole];
  for (size_t i = 0; i + 1 < m.size(); i++) {
    const vec2 e = m[i + 1] - m[i];
    const float l = sqrtf(Golf::Land::len2(e));
    if (s <= l || i + 2 == m.size()) {
      const vec2 u = e * (1 / l), p = m[i] + u * std::min(s, l + 20) + vec2{-u.y, u.x} * side_;
      if (dir) *dir = {u.x, 0, u.y};
      return onTurf(p.x, p.y);
    }
    s -= l;
  }
  return onTurf(m[0].x, m[0].y);
}
bool Life::dryWay(vec3 a, vec3 b) {
  const float L = len(flat(b - a));
  for (float s = 2; s < L; s += 3) {
    const vec3 p = lerp(a, b, s / L);
    if (turfOf().water(p.x, p.z) > terrainY(p.x, p.z) - .05f) return false;
  }
  return true;
}
// Sets out for `to`: in a straight line, or along the cart path when there is water in between. Who has put his bag down fetches it before he goes far.
void Life::golfWalk(int i, vec3 to) {
  Npc &n = npc[i];
  Golfer &g = golfer[i];
  const bool green = turfOf().read(turfOf().green, to.x, to.z) > -2;
  if (g.down && !green && len(flat(to - g.bag)) > 7) {
    to = g.bag + norm(flat(n.p - g.bag) + vec3{.01f, 0, 0}) * .5f;
    if (len(flat(n.p - g.bag)) < .8f) g.down = false;
  }
  g.detour -= DT;
  if (g.detour > 0 && len(flat(to - g.want)) < 1) {
    if (len(flat(g.step - to)) > .01f && len(flat(n.p - g.step)) > 1.5f) {
      n.home = g.step;
      return;
    }
    if (len(flat(g.step - to)) < .01f) {
      n.home = to;
      return;
    }
  }
  g.want = to;
  g.detour = .8f;
  g.step = to;
  if (!dryWay(n.p, to)) {
    const auto &w = turfOf().way[0];
    const int N = (int)w.size();
    int a = 0, b = 0;
    float da = 1e9f, db = 1e9f;
    for (int k = 0; k < N; k++) {
      const float u = gap2(w[k], xz(n.p)), v = gap2(w[k], xz(to));
      if (u < da) da = u, a = k;
      if (v < db) db = v, b = k;
    }
    const int ahead = (b - a + N) % N;
    const int dir = ahead < N / 2 ? 1 : -1;
    int k = a;
    for (float s = 0; s < 7 && k != b;) {
      const int q = (k + dir + N) % N;
      s += gap2(w[k], w[q]);
      k = q;
    }
    if (da > 9) k = a;
    g.step = onTurf(w[k].x, w[k].y);
  }
  n.home = g.step;
}
// ---- filling the course ----
int Life::newGolfer(vec3 p, float yaw, int job, const Look &k) {
  const int i = settle(p, yaw, M_STAND, AC_GOLF);
  if (i < 0) return -1;
  Npc &n = npc[i];
  n.look = k;
  n.lk = gWardrobe.put(n.look);
  n.was = n.p;
  n.gy = n.p.y;
  n.hold = HD_GOLF;
  Golfer &g = golfer[i] = Golfer();
  g.id = n.id;
  g.job = job;
  g.skill = r.r(.74f, 1.f);
  g.want = g.step = p;
  g.ball = g.bag = p;
  return i;
}
bool Life::startParty(bool now) {
  int q = 0;
  while (q < GOLF_PARTIES && golfParty[q].on) q++;
  const int room = std::min(GOLF_MAX - golfers(), SCENE_MAX - scenes());
  if (q >= GOLF_PARTIES || room < 2) return false;
  struct At {
    int hole;
    float s;
  };
  std::vector<At> o;
  for (int k = 0; k < Golf::HOLES; k++) {
    bool taken = golf.playing() && golf.kind <= GolfGame::ONE && golf.hole == k;
    for (const GolfParty &p : golfParty) taken |= p.on && p.hole == k;
    if (taken) continue;
    for (float s = 0; s < turfOf().len[k] - 2; s += 24) {
      const float d = len(flat(fairwayAt(k, s, 0) - me));
      if (now ? d > 26 && d < 120 : d > GOLF_IN + 4 && d < GOLF_IN + 34) o.push_back({k, s});
    }
  }
  if (o.empty()) return false;
  const At a = o[r.i((int)o.size())];
  const float L = turfOf().len[a.hole];
  GolfParty &p = golfParty[q] = GolfParty();
  p.hole = a.hole;
  p.teeing = a.s < 20;
  p.wait = r.r(.5f, 3);
  const int many = std::min(room, r.chance(.35f) ? 2 : r.chance(.6f) ? 3 : 4);
  const vec2 cup = turfOf().cup(a.hole);
  for (int j = 0; j < many; j++) {
    vec3 dir, at = fairwayAt(a.hole, std::max(0.f, a.s - 12 - j * .7f), (j - many * .5f) * 1.7f + .8f, &dir);
    if (p.teeing) at = fairwayAt(a.hole, 0, 3.2f + j * .8f) - dir * (1.f + j);
    if (turfOf().water(at.x, at.z) > at.y - .1f) at = GolfGame::relief(at, xz(at));
    const int i = newGolfer(at, toYaw(dir), GJ_PLAY, golferLook(r));
    if (i < 0) break;
    Golfer &g = golfer[i];
    g.party = q;
    g.seat = p.n;
    p.who[p.n++] = i;
    if (!p.teeing) {
      vec3 b = a.s > L - 30 ? onTurf(cup.x + r.r(-6, 6), cup.y + r.r(-6, 6)) : fairwayAt(a.hole, std::min(L, a.s + r.r(-14, 24)), r.r(-11, 11));
      if (turfOf().lie(b.x, b.z) > Golf::L_SAND) b = GolfGame::relief(b, cup);
      g.ball = b;
      g.teed = true;
      g.strokes = a.s > L - 30 ? Golf::HOLE[a.hole].par - 2 : 1 + (int)(a.s / 170);
    }
  }
  return p.on = p.n > 0;
}
void Life::golfStaff(bool now) {
  if (!Golf::inside(me.x, me.z) && Golf::rim(me.x, me.z) < -60) return;
  const float busy = golfing();
  const int free_ = NPC_N - (int)std::count_if(npc, npc + NPC_N, [](const Npc &n) { return n.on; });
  if (busy < .08f || free_ < 9 || !calm(me)) return;
  auto room = [&] { return golfers() < GOLF_MAX && scenes() < SCENE_MAX; };
  auto open = [&](vec3 p) {
    const float d = len(p - me);
    return d < GOLF_IN + 24 && d > 3 && !crowded(p, 1) && (now || d > GOLF_IN - 6 || !seen(p));
  };
  auto has = [&](int job, int spot) {
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && golfer[i].id == npc[i].id && golfer[i].job == job && golfer[i].spot == spot) return true;
    return false;
  };
  auto count_ = [&](int job) {
    int c = 0;
    for (int i = 0; i < NPC_N; i++) c += npc[i].on && golfer[i].id == npc[i].id && golfer[i].job == job;
    return c;
  };
  auto put = [&](vec3 p, float yaw, int job, int spot) {
    if (!room() || has(job, spot) || !open(p)) return -1;
    const int i = newGolfer(p, yaw, job, job == GJ_RANGE || job == GJ_PUTT ? golferLook(r) : clubLook(r, job));
    if (i >= 0) golfer[i].spot = spot, golfer[i].rest = r.r(0, 4);
    return i;
  };
  put(onLand(GolfGame::shopAt() + vec3{2.6f, 0, 1.0f}), PI / 2 - .3f, GJ_STARTER, 0);
  put(onTurf(-2404, -898.5f), -PI / 2, GJ_BARN, 0);
  if (!count_(GJ_MOWER) && room())
    for (int tries = now ? 20 : 2; tries-- > 0 && !count_(GJ_MOWER);) {
      const int k = r.i(Golf::HOLES);
      bool taken = golf.playing() && golf.hole == k;
      for (const GolfParty &p : golfParty) taken |= p.on && p.hole == k;
      const float s = r.r(95, std::max(96.f, turfOf().len[k] - 45));
      if (taken || turfOf().len[k] < 200) continue;
      vec3 dir, p = fairwayAt(k, s, -7, &dir);
      if (turfOf().lie(p.x, p.z) != Golf::L_FAIRWAY) continue;
      if (const int i = put(p, toYaw(dir), GJ_MOWER, k); i >= 0) {
        npc[i].puppet = true, npc[i].mode = M_PUPPET, npc[i].pose = PK_SIT, npc[i].a = 1;
        golfer[i].aim = 0, golfer[i].far_ = s;
        npc[i].p = p + vec3{0, MOWER_SEAT, 0};
      }
    }
  const int range = (int)(busy * 2.6f + .5f), putting = busy > .5f ? 2 : 1;
  for (int k = 0; k < 10 && count_(GJ_RANGE) < range; k++) {
    const int m = (k * 7 + (int)(gEnv.hour * 1.3f)) % 10;
    if (golf.kind == GolfGame::RANGE && golf.hole == m) continue;
    const vec3 b = GolfGame::matAt(m);
    put(onLand(b + vec3{-.6f, .4f, -1.1f}), PI / 2, GJ_RANGE, m);
  }
  if (golf.kind != GolfGame::GREEN)
    for (int k = 0; k < putting; k++) {
      const int i = put(onTurf(Golf::PRACTICE.x + (k ? 4 : -5), Golf::PRACTICE.y + (k ? 5 : -4)), k ? -PI / 2 : PI / 2, GJ_PUTT, k);
      if (i >= 0) golfer[i].ball = onTurf(npc[i].p.x, npc[i].p.z), golfer[i].club = k * 2;
    }
  if (r.chance(now ? 1.f : .3f * busy)) startParty(now);
  if (now && r.chance(busy)) startParty(now);
}
// ---- a stroke ----
void Life::golfPlan(int i) {  // which club, and the first idea of where to
  Npc &n = npc[i];
  Golfer &g = golfer[i];
  g.tries = 0;
  g.best = 1e9f;
  g.trying = true;
  const Golf::Lie l = turfOf().lie(g.ball.x, g.ball.z);
  vec2 to;
  if (g.job == GJ_RANGE) {
    if (!g.strokes || g.strokes % 4 == 0) g.club = r.i(GOLF_PUTTER - 1);
    g.aimB = g.aimT = r.r(-.10f, .10f);
    g.farB = g.farT = GOLF_CLUB[g.club].reach * g.skill * r.r(.8f, 1.f);
    g.trying = false;
    return;
  }
  const bool practice = g.job == GJ_PUTT;
  const int hole = practice ? 0 : golfParty[g.party].hole;
  to = practice ? Golf::Land::practice(g.club % 3) : turfOf().cup(hole);
  float d = gap2(to, xz(g.ball));
  if (practice || l == Golf::L_GREEN || (l == Golf::L_FRINGE && d < 14)) {
    if (!practice) g.club = GOLF_PUTTER;
    g.aimT = atan2f(to.y - g.ball.z, to.x - g.ball.x);
    g.farT = d + .4f;
  } else {
    const int top = l == Golf::L_TEE ? (Golf::HOLE[hole].par > 3 ? 0 : 1) : 1;
    const float most = GOLF_CLUB[top].reach * GolfGame::lieFactor(l, top) * g.skill;
    if (d > most + 15) {  // along the fairway first
      float s;
      turfOf().along(turfOf().mid[hole], xz(g.ball), &s);
      const vec3 p = fairwayAt(hole, std::min(s + most * .96f, turfOf().len[hole] - 45), 0);
      to = xz(p);
      d = gap2(to, xz(g.ball));
    }
    const float up = terrainY(to.x, to.y) - g.ball.y;
    g.club = GolfGame::clubFor(l, d + up, g.skill);
    g.aimT = atan2f(to.y - g.ball.z, to.x - g.ball.x);
    g.farT = std::min(std::max(4.f, d + up), GOLF_CLUB[g.club].reach * GolfGame::lieFactor(l, g.club) * g.skill);
  }
  g.aimB = g.aimT, g.farB = g.farT;
  g.aim = g.aimT;
  (void)n;
  g.trial = GolfGame::launch(g.ball, g.aimT, g.job == GJ_PUTT ? GOLF_PUTTER : g.club, g.farT, 0, l, {0, 0, 0}, hole, practice ? Golf::Land::practice(g.club % 3) : turfOf().cup(hole));
  g.trial.dream = true;
}
// He pictures the stroke: the ball is tried out a few steps at a time, and the next try corrects the last.
void Life::golfDream(int i, int steps) {
  Golfer &g = golfer[i];
  if (!g.trying) return;
  const bool practice = g.job == GJ_PUTT, putt = practice || g.club == GOLF_PUTTER;
  const int hole = practice ? 0 : golfParty[g.party].hole;
  const vec2 cup = practice ? Golf::Land::practice(g.club % 3) : turfOf().cup(hole);
  GolfBall::End e = GolfBall::MOVING;
  while (steps-- > 0 && e == GolfBall::MOVING) e = g.trial.step(DT);
  if (e == GolfBall::MOVING) return;
  const vec2 end = xz(g.trial.p), from = xz(g.ball);
  float bad = e == GolfBall::CUP ? 0 : gap2(end, cup);
  const float d0 = gap2(from, cup);
  if (e == GolfBall::WET || e == GolfBall::LOST) bad += 300;
  if (!putt && turfOf().lie(end.x, end.y) == Golf::L_SAND) bad += 18;
  if (bad < g.best) g.best = bad, g.aimB = g.aimT, g.farB = g.farT;
  g.tries++;
  if (putt) {
    if (e == GolfBall::CUP || g.tries > 7) {
      g.trying = false;
      return;
    }
    const vec2 f{cosf(g.aimT), sinf(g.aimT)}, off = cup - end;
    const float along = off.x * f.x + off.y * f.y, across = -off.x * f.y + off.y * f.x;
    g.farT = clampf(g.farT + (along + .35f) * .85f, .2f, d0 * 2.5f + 2);
    g.aimT += clampf(across / std::max(1.f, d0) * .85f, -.4f, .4f);
  } else {
    static const float AIM[] = {-.09f, .09f, 0, -.2f, .2f, 0}, FAR[] = {1, 1, .8f, .95f, .95f, .6f};
    const float hoped = std::max(0.f, d0 - g.farB);
    if (bad < hoped + 30 || g.tries > 6) {
      g.trying = false;
      return;
    }
    const float aim0 = g.aim, far0 = g.tries == 1 ? g.farT : g.size;
    if (g.tries == 1) g.size = g.farT;
    g.aimT = aim0 + AIM[g.tries - 1], g.farT = far0 * FAR[g.tries - 1];
  }
  const Golf::Lie l = turfOf().lie(g.ball.x, g.ball.z);
  g.trial = GolfGame::launch(g.ball, g.aimT, practice ? GOLF_PUTTER : g.club, g.farT, 0, l, {0, 0, 0}, hole, cup);
  g.trial.dream = true;
}
bool Life::lineClear(int i) const {  // nobody in front of the club, or right where the ball goes
  const Golfer &g = golfer[i];
  const vec3 D = yawDir(g.aim), R_ = side(D);
  auto in = [&](vec3 p, float far_) {
    const vec3 d = p - g.ball;
    const float a = dot(d, D), c = fabsf(dot(d, R_));
    return a > -1.6f && a < far_ && c < 1.3f + std::max(0.f, a) * .05f && fabsf(d.y) < 9;
  };
  const float reach = g.club == GOLF_PUTTER || g.job == GJ_PUTT ? g.farB + 1 : 70;
  if (in(me, reach)) return false;
  for (int k = 0; k < NPC_N; k++)
    if (k != i && npc[k].on && in(npc[k].p, std::min(reach, 55.f))) return false;
  return true;
}
// From the walk to the ball until it has come to rest.
void Life::golfSwing(int i, float dt, float &face, float &arm) {
  Npc &n = npc[i];
  Golfer &g = golfer[i];
  const int club = g.job == GJ_PUTT ? GOLF_PUTTER : g.club;
  const bool putt = club == GOLF_PUTTER;
  const ClubKind kind = GOLF_CLUB[club].kind;
  const float yaw = wrapPi(g.aim + PI / 2);
  vec3 at = g.ball - yawDir(yaw) * (CLUB_BALL[kind] * n.look.scale);
  at.y = n.p.y;
  g.t += dt;
  switch (g.stage) {
    case GS_GO: {
      golfDream(i, 30);
      golfWalk(i, at);
      if (len(flat(n.p - at)) < .55f) {
        if (!g.down && !putt) g.bag = onTurf(n.p.x, n.p.z) - yawDir(yaw) * 1.1f + yawDir(g.aim) * -.9f, g.down = true;
        g.stage = GS_LINE;
        g.t = g.swing = 0;
        g.len = putt ? r.r(2.2f, 4.2f) : r.r(2, 3.6f);
      }
      return;
    }
    case GS_LINE: {
      golfDream(i, 60);
      if (!g.trying) g.aim += clampf(wrapPi(g.aimB - g.aim), -.5f * dt, .5f * dt);
      n.home = at;
      face = yaw;
      arm = 1;
      n.p.x = damp(n.p.x, at.x, 5, dt), n.p.z = damp(n.p.z, at.z, 5, dt);
      g.swing = putt ? 0 : .07f * smooth(0, .3f, sinf(g.t * 2.6f) * smooth(.6f, 1, g.t));  // a waggle
      g.size = putt ? clampf(.28f + g.farB / 16, .3f, .9f) : clampf(g.farB / (GOLF_CLUB[club].reach * g.skill), .35f, 1.f);
      if (g.t < g.len || g.trying || fabsf(wrapPi(g.aimB - g.aim)) > .004f || fabsf(wrapPi(n.yaw - yaw)) > .05f) return;
      if (!lineClear(i)) {
        if (g.t > g.len + 2 && golfSay <= 0 && len(me - n.p) < 20) speak(n, golfLine()), golfSay = 5;
        if (g.t < g.len + (putt ? 9 : 14)) return;
      }
      g.stage = GS_SWING;
      g.t = 0;
      return;
    }
    case GS_SWING: {
      const float up = putt ? .7f : .95f, down = putt ? .32f : .28f, was = g.swing;
      n.home = at;
      n.p.x = at.x, n.p.z = at.z;
      face = yaw;
      arm = 1;
      g.swing = g.t < up ? g.t / up : g.t < up + .06f ? 1 : std::min(2.f, 1 + (g.t - up - .06f) / down);
      if (was < 1.5f && g.swing >= 1.5f && !putt) noiseAt(SX_SWING, n.p, .3f);
      if (g.swing < 2) return;
      const Golf::Lie l = g.job == GJ_RANGE ? Golf::L_TEE : turfOf().lie(g.ball.x, g.ball.z);
      const float err = 1.35f - g.skill, m = putt ? 0 : clampf(r.r(-1, 1) * r.r(.1f, 1.f) * 2.6f * err, -1.6f, 1.6f);
      const float aim = g.aimB + (putt ? r.r(-.07f, .07f) * err : 0), far_ = g.farB * (1 + r.r(-.22f, .18f) * err);
      const int hole = g.job == GJ_PLAY ? golfParty[g.party].hole : g.job == GJ_PUTT ? 0 : -1;
      const vec2 cup = g.job == GJ_PUTT ? Golf::Land::practice(g.club % 3) : turfOf().cup(std::max(0, hole));
      g.shot = GolfGame::launch(g.ball, aim, club, far_, m, l, {0, 0, 0}, hole, cup);
      g.flying = true;
      g.strokes++;
      golfStrokes++;
      const float loud = sat(far_ / 120);
      noiseAt(putt ? SX_GOLF_PUTT : l == Golf::L_SAND ? SX_GOLF_SAND : club < 2 ? SX_GOLF_DRIVE : SX_GOLF_IRON, g.ball, putt ? .5f : .5f + .5f * loud);
      if (!putt && l != Golf::L_TEE && len(me - n.p) < 40)
        fx.burst(g.ball, yawDir(aim) * 2.6f + vec3{0, 2.4f, 0}, 7, 1.1f, rgb(l == Golf::L_SAND ? 0xe2cf9c : 0x4d5a2a), .8f, .04f, Fx::CRUMBS, 9.8f, .8f);
      if (!putt && fabsf(m) > .9f) speak(n, golfFore(), true), shout(n, .4f);
      g.stage = GS_HOLD;
      g.t = 0;
      return;
    }
    case GS_HOLD:
      n.home = {n.p.x, n.p.y, n.p.z};
      face = yaw;
      g.swing = std::min(3.f, 2 + g.t / (putt ? .6f : .48f));
      arm = g.t < (putt ? 1.2f : 2.4f) ? 1.f : 0.f;
      if (arm < .5f) look(n, g.shot.p, .3f);
      if (!g.flying && g.t > (putt ? 1.6f : 2.9f)) g.stage = GS_IDLE, g.t = 0;
      return;
    default: return;
  }
}
// Every ball in the air or rolling.
void Life::golfFlight(int i, float dt) {
  Npc &n = npc[i];
  Golfer &g = golfer[i];
  const GolfBall::End e = g.shot.step(dt);
  golfDanger(g.shot, i);
  golfBallHeard(g.shot);
  if (e == GolfBall::MOVING) return;
  g.flying = false;
  if (e == GolfBall::WET) {
    noiseAt(SX_SPLASH, g.shot.p, .55f, 1.5f);
    fx.splash(g.shot.p, .28f, {0, 0, 0});
  }
  if (e == GolfBall::CUP) noiseAt(SX_GOLF_CUP, g.shot.p, .8f);
  if (g.job == GJ_RANGE) return;
  const vec2 cup = g.shot.cup;
  const float d = gap2(xz(g.shot.p), cup), was = gap2(xz(g.ball), cup);
  const bool near_ = len(n.p - me) < 24 && golfSay <= 0;
  if (e == GolfBall::WET || e == GolfBall::LOST) {
    g.ball = GolfGame::relief(g.shot.dry, cup);
    g.strokes++;
    if (near_) speak(n, e == GolfBall::WET ? golfWet() : golfBad()), golfSay = 6;
    return;
  }
  g.ball = g.shot.p;
  if (g.ball.y > terrainY(g.ball.x, g.ball.z) + .25f || turfOf().lie(g.ball.x, g.ball.z) > Golf::L_SAND) g.ball = GolfGame::relief(g.shot.dry, cup);
  g.ball.y = terrainY(g.ball.x, g.ball.z);
  if (e == GolfBall::CUP) {
    g.holed = true;
    n.cheer = was > 5 ? .6f : .15f;
    if (near_) speak(n, golfSunk()), golfSay = 5;
    if (was > 6) golfClap(n.p, true);
  } else if (near_ && r.chance(.6f)) {
    const bool good = was > 30 ? d < was * .12f || was - d > 150 : d < .6f;
    if (good || was - d < was * .35f) {
      golfSay = 6;
      if (good)
        for (Npc &m : folk())
          if (&m != &n && up(m) && golfs(m) && !upset(m) && len(m.p - n.p) < 9) {
            speak(m, golfGood());
            break;
          }
      if (!good) speak(n, golfBad());
    }
  }
}
// Whoever is where a ball comes down flinches, and somebody it strikes has something to say about it.
void Life::golfDanger(const GolfBall &b, int hitter) {
  const float h = b.p.y - terrainY(b.p.x, b.p.z), v = len(b.v);
  if (v < 5 || h > 26) return;
  if (b.fly && b.v.y < -1 && ((tick + hitter) & 15) == 0) {
    const vec3 to = b.p + b.v * (h / std::max(3.f, -b.v.y));
    for (int k = 0; k < NPC_N; k++) {
      Npc &m = npc[k];
      if (k == hitter || !up(m) || upset(m) || m.puppet || len(flat(m.p - to)) > 9) continue;
      startle(m, b.p, .9f);
      if (golfSay <= 0) golfSay = 4, speak(m, golfFore(), true), shout(m, .35f);
    }
  }
  if (h > 2) return;
  for (int k = 0; k < NPC_N; k++) {
    Npc &m = npc[k];
    if (k == hitter || !up(m) || m.puppet || gTime - hitT[k] < 2 || len(flat(m.p - b.p)) > .30f || b.p.y < m.p.y || b.p.y > m.p.y + 1.8f * m.look.scale) continue;
    hit(k, b.p, flat(b.v) * std::min(.075f, 2.9f / v), .03f);
    if (up(m)) speak(m, golfStruck(), true);
    noiseAt(SX_STEP_SOFT, b.p, .9f, .9f);
    GolfBall &q = const_cast<GolfBall &>(b);
    q.v = {-b.v.x * .2f, std::min(1.5f, fabsf(b.v.y) * .2f), -b.v.z * .2f};
    q.lift = q.curve = 0;
    return;
  }
}
// ---- a party ----
// Where somebody waits while another plays: out of the line, facing the one at the ball.
vec3 Life::golfPlace(const GolfParty &p, int i) const {
  const Golfer &g = golfer[i];
  const vec2 cup = turfOf().cup(p.hole);
  const int t = p.turn;
  const vec3 ball = t >= 0 ? golfer[t].ball : g.ball;
  const float aim = t >= 0 ? golfer[t].aim : turfOf().teeYaw(p.hole);
  const vec3 D = yawDir(aim), R_ = side(D);
  const vec3 pin = onTurf(cup.x, cup.y);
  if (p.teeing) {
    const vec3 o = onTurf(turfOf().teeAt(p.hole).x, turfOf().teeAt(p.hole).y), T = yawDir(turfOf().teeYaw(p.hole));
    return onTurf(o.x - T.x * (1.2f + g.seat * .9f) + side(T).x * (3.4f + g.seat * .5f), o.z - T.z * (1.2f + g.seat * .9f) + side(T).z * (3.4f + g.seat * .5f));
  }
  if (len(flat(ball - pin)) < 16) {  // round the green, behind or beside the one who putts
    const float a = aim + PI + (g.seat - p.n * .5f + .5f) * .8f + (g.seat & 1 ? .55f : -.55f);
    const vec3 q = pin + yawDir(a) * (len(flat(ball - pin)) * .35f + 3.4f);
    return onTurf(q.x, q.z);
  }
  const vec3 mine = g.holed ? pin : g.ball;
  if (dot(mine - ball, D) < 1 && len(flat(mine - ball)) > 3) {
    const vec3 q = mine - yawDir(atan2f(cup.y - mine.z, cup.x - mine.x)) * 2.2f;
    return onTurf(q.x, q.z);
  }
  const vec3 q = ball + R_ * (4.2f + g.seat * .8f) - D * (1.4f + g.seat * 1.1f);
  return onTurf(q.x, q.z);
}
void Life::golfRound(GolfParty &p, int which, float dt) {
  // who is still with us
  int n_ = 0;
  bool all = true, near_ = false;
  for (int j = 0; j < p.n; j++) {
    const int i = p.who[j];
    if (i < 0 || !npc[i].on || golfer[i].id != npc[i].id || npc[i].hp <= 0 || golfer[i].party != which) {
      if (p.turn == i) p.turn = -1;
      continue;
    }
    golfer[i].seat = n_;
    p.who[n_++] = i;
    all &= golfs(npc[i]) && up(npc[i]) && !upset(npc[i]);
    near_ |= len(flat(npc[i].p - me)) < GOLF_OUT;
  }
  p.n = n_;
  const bool closed = golfing() < .05f;
  if (closed && near_) {  // the last light: they go home when nobody looks
    near_ = false;
    for (int j = 0; j < p.n; j++) near_ |= len(npc[p.who[j]].p - me) < GOLF_IN && seen(npc[p.who[j]].p);
  }
  if (!p.n || !near_) {
    for (int j = 0; j < p.n; j++) drop(p.who[j]);
    p.on = false;
    return;
  }
  if (!all) {  // somebody has run off or lies on the ground: the others wait for a while
    p.held += dt;
    if (p.held > 45)
      for (int j = 0; j < p.n; j++)
        if (!golfs(npc[p.who[j]])) golfer[p.who[j]].job = GJ_NONE, golfer[p.who[j]].party = -1;
    if (p.turn >= 0 && !golfs(npc[p.turn])) golfer[p.turn].stage = GS_IDLE, p.turn = -1;
    if (p.turn < 0) return;
  } else
    p.held = 0;
  // the player is on this hole: he may go first
  const bool his = golf.playing() && golf.kind <= GolfGame::ONE && golf.hole == p.hole && !golf.holed;
  if (his && p.turn < 0 && (p.blocked += dt) < 150) {
    for (int j = 0; j < p.n; j++) {
      Npc &n = npc[p.who[j]];
      if (len(n.p - golf.ball) < 130) look(n, golf.phase == GolfGame::FLY ? golf.shot.p : me + vec3{0, 1.2f, 0}, .3f);
      if (golfSay <= 0 && len(n.p - me) < 14) speak(n, golfThrough()), golfSay = 20;
    }
    return;
  }
  if (!his) p.blocked = 0;
  if (p.turn >= 0) {
    if (golfer[p.turn].stage == GS_IDLE && !golfer[p.turn].flying) p.turn = -1, p.wait = r.r(.3f, 1);
    return;
  }
  if ((p.wait -= dt) > 0) return;
  const vec2 cup = turfOf().cup(p.hole);
  const float ty = turfOf().teeYaw(p.hole);
  if (p.teeing) {
    for (int q = 0; q < GOLF_PARTIES; q++)  // those ahead finish the hole first
      if (q != which && golfParty[q].on && golfParty[q].hole == p.hole && (!golfParty[q].teeing || q < which)) return;
    int best = -1;
    for (int j = 0; j < p.n && best < 0; j++)
      if (!golfer[p.who[j]].teed) best = p.who[j];
    if (best >= 0) {
      Golfer &g = golfer[best];
      const vec3 o = onTurf(turfOf().teeAt(p.hole).x, turfOf().teeAt(p.hole).y);
      if (len(flat(npc[best].p - o)) > 14) return;  // they are still on their way from the last green
      const vec3 b = o + side(yawDir(ty)) * ((g.seat - 1.5f) * .7f) - yawDir(ty) * .6f;
      g.ball = onTurf(b.x, b.z);
      g.teed = true;
      g.holed = false;
      g.strokes = 0;
      g.stage = GS_GO;
      golfPlan(best);
      p.turn = best;
      return;
    }
    p.teeing = false;
  }
  int best = -1;
  float far_ = -1;
  for (int j = 0; j < p.n; j++) {
    Golfer &g = golfer[p.who[j]];
    if (!g.holed && g.strokes >= Golf::HOLE[p.hole].par + 5) g.holed = true;  // picked up
    const float d = gap2(xz(g.ball), cup);
    if (!g.holed && d > far_) far_ = d, best = p.who[j];
  }
  if (best >= 0) {
    golfer[best].stage = GS_GO;
    golfPlan(best);
    p.turn = best;
    return;
  }
  // on to the next hole; after the ninth they start again
  golfHoles++;
  p.hole = (p.hole + 1) % Golf::HOLES;
  p.teeing = true;
  p.wait = 2;
  for (int j = 0; j < p.n; j++) {
    Golfer &g = golfer[p.who[j]];
    g.teed = g.holed = false;
    g.strokes = 0;
  }
}
// ---- what each of them does ----
void Life::golfAct(int i, float dt, float &face, float &arm, float &talk) {
  Npc &n = npc[i];
  Golfer &g = golfer[i];
  arm = 0;
  if (g.id != n.id || !g.job) {
    resume(n);
    return;
  }
  n.hold = HD_GOLF;
  const bool chat = fmodf(gTime * .13f + n.id * .37f, 1.f) < .35f;
  switch (g.job) {
    case GJ_PLAY: {
      if (g.stage) {
        golfSwing(i, dt, face, arm);
        break;
      }
      const GolfParty &p = golfParty[g.party];
      const vec3 to = golfPlace(p, i);
      const bool held = p.blocked > 0;
      if (!held) golfWalk(i, to);
      const float d = len(flat(to - n.p));
      const vec3 watch = p.turn >= 0 ? (golfer[p.turn].flying ? golfer[p.turn].shot.p : npc[p.turn].p + vec3{0, 1, 0}) : onTurf(turfOf().cup(p.hole).x, turfOf().cup(p.hole).y);
      if (d < 1.2f || held) {
        if (p.turn != i && p.turn >= 0) face = toYaw(npc[p.turn].p - n.p), look(n, watch, .3f);
        if (chat && p.turn < 0) talk = 1;
      }
      const float gr = turfOf().read(turfOf().green, n.p.x, n.p.z);
      if (!g.down && ((d < .8f && n.sp < .2f) || gr > -2.6f)) g.down = true, g.bag = onTurf(n.p.x, n.p.z) - yawDir(n.yaw) * .55f + side(yawDir(n.yaw)) * .45f;
      if (golfSay <= 0 && p.turn != i && len(n.p - me) < 12 && r.chance(dt * .05f)) speak(n, golfIdle()), golfSay = 7;
      break;
    }
    case GJ_RANGE: {
      if (g.stage) {
        golfSwing(i, dt, face, arm);
        break;
      }
      const vec3 b = GolfGame::matAt(g.spot);
      const bool his = golf.kind == GolfGame::RANGE && golf.hole == g.spot;
      n.home = onLand(b + vec3{-.5f, .4f, his ? -4.5f : -.9f});
      if (!g.down) g.down = true, g.bag = onLand(b + vec3{-1.7f, .4f, -1.5f});
      face = his ? 0 : PI / 2;
      if (his || golfing() < .05f || (g.rest -= dt) > 0) break;
      g.ball = b;
      g.rest = r.r(2, 6);
      golfPlan(i);
      g.aim = g.aimB;
      g.stage = GS_GO;
      if (golfSay <= 0 && len(n.p - me) < 10 && r.chance(.3f)) speak(n, golfRange()), golfSay = 8;
      break;
    }
    case GJ_PUTT: {
      if (g.stage) {
        golfSwing(i, dt, face, arm);
        break;
      }
      n.home = n.p;
      if (!g.down) g.down = true, g.bag = onTurf(Golf::PRACTICE.x - 11 + g.spot * 21, Golf::PRACTICE.y + 8);
      if (golf.kind == GolfGame::GREEN || (g.rest -= dt) > 0) break;
      if (g.holed) {
        g.club = (g.club + 1) % 3;  // here: which of the cups
        g.holed = false;
      }
      g.rest = r.r(.6f, 2);
      golfPlan(i);
      g.stage = GS_GO;
      if (golfSay <= 0 && len(n.p - me) < 9 && r.chance(.3f)) speak(n, golfPutts()), golfSay = 8;
      break;
    }
    case GJ_BARN:  // from one cart to the next
      if ((g.rest -= dt) < 0) {
        static const vec2 AT[] = {{-2404, -898.5f}, {-2409, -900}, {-2398, -900.5f}, {-2414, -897}};
        g.spot = 0;
        const vec2 q = AT[r.i(4)];
        g.want = onLand({q.x, n.p.y + .5f, q.y});
        g.rest = r.r(9, 22);
      }
      n.home = g.want;
      if (len(flat(n.home - n.p)) < .3f) face = -PI / 2;
      [[fallthrough]];
    default:
      if (len(me - n.p) < 6) {
        look(n, me + vec3{0, 1.4f, 0}, .4f);
        if (g.job == GJ_STARTER) face = toYaw(flat(me - n.p));
        if (golfSay <= 0 && hero.veh < 0) speak(n, g.job == GJ_STARTER ? golfStarter() : golfBarn()), golfSay = 14;
      }
  }
}
// The greenkeeper goes up and down the fairway, a width further over each time.
void Life::golfMower(int i, float dt) {
  Npc &n = npc[i];
  Golfer &g = golfer[i];
  const int k = g.spot;
  const float a = 92, b = turfOf().len[k] - 42, W_ = 1.9f;
  const int lane = (int)g.aim;  // 0..8, then back over the next day's
  const bool fwd = !(lane & 1);
  const float off = -7.6f + (lane % 9) * W_;
  n.a = 1;
  n.hold = HD_GOLF;
  n.phone = 1;
  n.pose = PK_SIT;
  float s;
  turfOf().along(turfOf().mid[k], xz(n.p), &s);
  if (fwd ? s > b : s < a) g.aim = (float)((lane + 1) % 18);
  const vec3 to = fairwayAt(k, clampf(s + (fwd ? 4.5f : -4.5f), a - 6, b + 6), off);
  const float turn = wrapPi(toYaw(to - n.p) - n.yaw);
  float want = fabsf(turn) > .7f ? 1.1f : 2.1f;
  const vec3 F = yawDir(n.yaw);
  auto inWay = [&](vec3 p) {
    const vec3 d = p - n.p;
    return dot(d, F) > 0 && dot(d, F) < 4.2f && fabsf(dot(d, side(F))) < 1.5f && fabsf(d.y) < 3;
  };
  if (inWay(me)) want = 0;
  for (const Npc &m : folk())
    if (&m != &n && m.on && inWay(m.p)) want = 0;
  g.size = approachTo(g.size, want, 1.6f * dt);
  n.yaw = wrapPi(n.yaw + clampf(turn, -1, 1) * sat(g.size) * 1.1f * dt);
  const vec3 p = n.p + yawDir(n.yaw) * (g.size * dt);
  n.v = yawDir(n.yaw) * g.size;
  n.p = {p.x, terrainY(p.x, p.z) + MOWER_SEAT, p.z};
  n.home = n.p;
  if (hero.mode == PM_FOOT && hero.veh < 0) {  // he cannot walk through it
    const vec3 d = flat(me - n.p);
    if (const float L = len(d); L < .95f && fabsf(me.y - n.p.y) < 1.6f) {
      const vec3 o = norm(d + vec3{.001f, 0, 0}) * (.95f - L);
      hero.p.x += o.x, hero.p.z += o.z;
    }
  }
  if (!calm(n.p)) {
    golfLost(i);
    n.puppet = false;
    n.p.y -= MOWER_SEAT;
    n.p += side(F) * .9f;
    n.mode = M_STAND;
    g.job = GJ_NONE;
    flee(i, dangerP, 10);
  }
}
// Two members drive round the whole course in their carts. They are ordinary vehicles: they can be stopped, pushed and taken.
void Life::golfCarts() {
  const auto &w = turfOf().way[0];
  const int N = (int)w.size();
  bool have[(int)GOLF_CARTS] = {};
  for (Vehicle &c : cars.v) {
    if (!c.on || c.stand < GOLF_STAND || c.stand >= GOLF_STAND + (int)GOLF_CARTS) continue;
    const float d = len(flat(c.p - me));
    if (c.driver != DR_CIVIL || c.stolen || c.wrecked) {  // it is somebody else's now
      c.stand = -1;
      continue;
    }
    if (d > 210) {
      cars.remove(c.id);
      continue;
    }
    have[c.stand - GOLF_STAND] = true;
    int k = 0;
    float best = 1e9f;
    for (int q = 0; q < N; q++)
      if (const float u = Golf::Land::len2(w[q] - xz(c.p)); u < best) best = u, k = q;
    for (float s = 0; s < 4.2f;) {
      const int q = (k + 1) % N;
      s += gap2(w[k], w[q]);
      k = q;
    }
    const float off = wrapPi(atan2f(w[k].y - c.p.z, w[k].x - c.p.x) - c.yaw()), v = dot(c.v, yawDir(c.yaw()));
    float want = fabsf(off) > .6f ? 2.f : 4.4f;
    const vec3 F = yawDir(c.yaw());
    auto inWay = [&](vec3 p, float wide) {
      const vec3 e = p - c.p;
      const float a = dot(e, F);
      if (a < .5f || a > 8 || fabsf(dot(e, side(F))) > wide || fabsf(e.y) > 2.5f) return;
      want = std::min(want, std::max(0.f, (a - 3.2f) * .9f));
    };
    inWay(me, 1.5f);
    for (const Npc &m : folk())
      if (m.on) inWay(m.p, 1.2f);
    for (const Vehicle &o : cars.v)
      if (o.on && o.id != c.id) inWay(o.p, 1.9f);
    c.in.steer = clampf(off * 2.2f, -1, 1);
    c.in.thr = want > v ? clampf((want - v) * .6f + .25f, 0, 1) : 0;
    c.in.brk = want < v - .8f || want < .1f ? .6f : 0;
    c.in.hand = false;
    if (want < .2f && v < .3f && golfSay <= 0 && golfHorn <= 0 && len(me - c.p) < 7) golfHorn = 6, c.in.horn = true;
    if (golfHorn < 5.6f) c.in.horn = false;
  }
  if ((tick & 63) || golfing() < .2f) return;
  int room = 0;
  for (const Vehicle &c : cars.v) room += !c.on;
  for (int q = 0; q < (int)GOLF_CARTS; q++) {
    if (have[q] || room < 16) continue;
    const int k = r.i(N);
    const vec3 p = onTurf(w[k].x, w[k].y);
    const float d = len(flat(p - me));
    if (d < GOLF_IN || d > GOLF_IN + 40 || !tileReady(p)) continue;
    bool clear = true;
    for (const Vehicle &c : cars.v) clear &= !c.on || len(c.p - p) > 14;
    if (!clear || crowded(p, 5)) continue;
    const vec2 e = w[(k + 2) % N] - w[k];
    const int id = cars.spawn(VK_GOLFCART, onLand(p), atan2f(e.y, e.x), VM_SIM);
    if (id < 0) return;
    Vehicle &c = cars.v[id];
    c.stand = GOLF_STAND + q;
    c.driver = DR_CIVIL;
    c.engine = true;
    c.mate = q == 0;
    room--;
  }
}
void Life::golfLost(int i) {  // his bag, or the mower, stays where it is
  Golfer &g = golfer[i];
  const Npc &n = npc[i];
  if (g.left || g.job == GJ_STARTER || g.job == GJ_BARN) return;
  Left *o = &left_[0];
  for (Left &k : left_)
    if (k.hold == HD_NONE || (o->hold != HD_NONE && k.t > o->t)) o = &k;
  *o = Left();
  o->hold = HD_GOLF;
  o->id = n.id;
  o->yaw = n.yaw;
  if (g.job == GJ_MOWER)
    o->item = GI_MOWER, o->p = onTurf(n.p.x, n.p.z);
  else
    o->item = GI_BAG | GI_DOWN | (n.id & 7) * GI_HUE, o->p = g.down ? g.bag : onTurf(n.p.x, n.p.z);
  o->pet = o->p;
  g.left = true;
}
void Life::golfStep(float dt) {
  golfSay -= dt;
  golfHorn -= dt;
  const bool here = Golf::rim(me.x, me.z) > -GOLF_OUT;
  for (int i = 0; i < NPC_N; i++) {
    Npc &n = npc[i];
    Golfer &g = golfer[i];
    if (g.id < 0) continue;
    if (!n.on || n.id != g.id) {
      g = Golfer();
      continue;
    }
    if (!g.job) continue;
    if (g.flying) golfFlight(i, dt);
    if (golfs(n) && n.rag < 0) {
      if (g.job == GJ_MOWER) {
        golfMower(i, dt);
        if (!golfs(n)) continue;
      }
      if (g.job != GJ_PLAY && ((tick + i) & 31) == 0) {
        const float d = len(n.p - me);
        if (d > GOLF_OUT || ((golfing() < .05f || d > GOLF_IN + 30) && !seen(n.p))) drop(i);
      }
      continue;
    }
    // something has come between: he ran, fell or fought. When it is over he comes back for his things.
    if (!g.left) golfLost(i);
    if (n.hold == HD_GOLF) n.hold = HD_NONE;
    g.stage = GS_IDLE;
    if (g.job == GJ_MOWER) {
      n.puppet = false;
      g.job = GJ_NONE;
      continue;
    }
    const bool well = up(n) && !upset(n) && n.hp > 0 && (n.mode == M_STAND || n.mode == M_WALK) && !n.role && calm(n.p) && n.dread <= 0;
    g.away = well ? g.away + dt : 0;
    if (g.away < 4) continue;
    g.away = 0;
    g.left = false;
    n.mode = M_STAND;
    n.act = AC_GOLF;
    n.home = n.goal = n.p;
    if (g.job == GJ_STARTER) n.home = onLand(GolfGame::shopAt() + vec3{2.6f, 0, 1.0f});
    for (Left &o : left_)
      if (o.hold == HD_GOLF && o.id == n.id) g.down = true, g.bag = o.p, o.hold = HD_NONE;
  }
  if (!here) return;
  for (int q = 0; q < GOLF_PARTIES; q++)
    if (golfParty[q].on) golfRound(golfParty[q], q, dt);
  golfCarts();
  if (golf.phase == GolfGame::FLY && golf.playing()) golfDanger(golf.shot, -1);
  // driving and skating over the lawn
  if ((tick & 31) == 0 && golfSay <= 0 && spd > 2.5f && (hero.veh >= 0 || hero.mode == PM_BOARD) && Golf::inside(me.x, me.z)) {
    const Golf::Lie l = turfOf().lie(me.x, me.z);
    if (l >= Golf::L_FAIRWAY && l <= Golf::L_SAND)
      for (Npc &n : folk())
        if (golfs(n) && up(n) && !upset(n) && len(n.p - me) < 24) {
          look(n, me + vec3{0, 1, 0}, 3);
          speak(n, golfTurf(), true);
          if (l == Golf::L_GREEN) shout(n, .4f);
          golfSay = 7;
          break;
        }
  }
}
void Life::golfClap(vec3 at, bool good) {  // those who have seen it
  for (Npc &n : folk())
    if (golfs(n) && up(n) && !upset(n) && !n.puppet && len(n.p - at) < 40 && !golfer[&n - npc].stage) {
      if (good) n.clap = 1;
      look(n, at + vec3{0, 1, 0}, 2.5f);
    }
}
// ---- what is seen ----
void Life::golfWrite(const Npc &n, NpcS &o) const {
  const int i = (int)(&n - npc);
  const Golfer &g = golfer[i];
  if (g.id != n.id || !g.job) return;
  if (!golfs(n) || n.rag >= 0) {  // the ball lies where it was
    return;
  }
  o.hold = HD_GOLF;
  o.a = g.swing;
  o.b = g.size;
  int f = (n.id & 7) * GI_HUE;
  if (g.job == GJ_MOWER) {
    o.item = (int16_t)GI_MOWER;
    o.a = 1;
    return;
  }
  if (g.job == GJ_STARTER || g.job == GJ_BARN) {
    o.item = 0;
    o.phone = 0;
    return;
  }
  const int club = g.job == GJ_PUTT ? GOLF_PUTTER : g.club;
  const bool green = g.job == GJ_PUTT || turfOf().read(turfOf().green, n.p.x, n.p.z) > -3;
  f |= GOLF_CLUB[green && !g.stage ? GOLF_PUTTER : club].kind;
  if (g.stage || green) f |= GI_HAND;
  if (g.flying || (g.job == GJ_PLAY ? g.teed && !g.holed : g.job == GJ_PUTT ? true : g.stage && g.stage < GS_HOLD)) f |= GI_BALL;
  f |= GI_BAG | (g.down ? GI_DOWN : 0);
  o.item = (int16_t)f;
  o.pet = g.flying ? g.shot.p : g.ball;
  o.petYaw = g.bag.x - n.p.x;
  o.petPh = g.bag.z - n.p.z;
}
static void golfBagArt(MB &b, vec3 p, vec3 up, vec3 f, int hue, bool stands, bool fine) {  // p: the middle of its bottom
  static const unsigned col[] = {0x1f2a44, 0x6a1f24, 0x1f4a34, 0x2a2a2e, 0xb08a34, 0x45627e, 0xd6d0c0, 0x5a3a22};
  const vec3 c = rgb(col[hue & 7]), U = norm(up), F = norm(f - U * dot(f, U)), R_ = cross(F, U);
  b.X = mat4();
  const int N = fine ? 12 : 7;
  b.st = S(0x17181a, M_RUBBER, .6f);
  b.cyl(p, p + U * .05f, .125f, .125f, N);
  b.st = S(c, M_CLOTH, .7f);
  b.cyl(p + U * .05f, p + U * .80f, .118f, .122f, N, false);
  b.st = S(c * .6f, M_CLOTH, .7f);
  b.cyl(p + U * .80f, p + U * .87f, .135f, .135f, N);
  if (fine) {  // pockets and the handle
    mat4 X = b.X;
    b.X = mTrans(p) * mQuat(qbasis(F, U));
    b.st = S(c * .8f, M_CLOTH, .75f);
    b.box({.115f, .26f, 0}, {.05f, .15f, .085f});
    b.box({.105f, .60f, 0}, {.035f, .11f, .07f});
    b.X = X;
  }
  Rng q((unsigned)hue * 77 + 5);
  for (int i = 0; i < (fine ? 9 : 5); i++) {
    const float a = i * 2.4f, e = .035f + .05f * (i % 3) * .5f, h = .96f + .16f * q.f();
    const vec3 o = F * (cosf(a) * e) + R_ * (sinf(a) * e), t = p + U * h + o * 1.25f;
    b.st = S(0xa8acb0, M_METAL, .3f, 0, .8f);
    if (fine) b.cyl(p + U * .86f + o, t, .006f, .006f, 4, false);
    const vec3 s = norm(F * cosf(a * 1.7f) + R_ * sinf(a * 1.7f));
    if (i < 2) {  // covers on the woods
      b.st = S(i ? c : c * 1.3f, M_CLOTH, .9f);
      b.ball(t + s * .02f, {.045f, .05f, .042f}, fine ? 8 : 5, fine ? 6 : 4);
    } else
      b.cyl(t, t + s * .075f + U * .015f, .012f, .020f, 5);
  }
  if (stands)
    for (float s : {-1.f, 1.f}) {
      b.st = S(0x202224, M_METAL, .4f, 0, .6f);
      const vec3 g = p + U * .74f + F * .10f;
      vec3 to = p + flat(F) * .52f + R_ * (.20f * s);
      to.y = p.y;
      b.cyl(g, to, .008f, .008f, 4, false);
    }
}
static void mowerArt(MB &b, vec3 p, float yaw, float roll, bool fine) {  // a greens mower with three cutting reels
  const vec3 F0 = yawDir(yaw), n = norm(vec3{terrainY(p.x - .5f, p.z) - terrainY(p.x + .5f, p.z), 1, terrainY(p.x, p.z - .5f) - terrainY(p.x, p.z + .5f)});
  const vec3 F = norm(F0 - n * dot(F0, n));
  const mat4 X = mTrans(p) * mQuat(qbasis(F, n));
  b.X = X;
  const int N = fine ? 14 : 8;
  const Finish paint = S(0x2f6a34, M_PAINT, .35f, 0, .1f), dark = S(0x1e2022, M_METAL, .5f, 0, .5f), rubber = S(0x141414, M_RUBBER, .8f);
  auto wheel = [&](float x, float z, float R_, float w) {
    b.st = rubber;
    b.cyl({x, R_, z - w}, {x, R_, z + w}, R_, R_, N);
    b.st = S(0xd9c23a, M_PAINT, .4f);
    b.cyl({x, R_, z - w - .006f}, {x, R_, z + w + .006f}, R_ * .5f, R_ * .5f, N);
  };
  wheel(.42f, -.52f, .23f, .11f), wheel(.42f, .52f, .23f, .11f), wheel(-.78f, 0, .22f, .12f);
  b.st = dark;
  b.box({-.15f, .31f, 0}, {.68f, .045f, .20f});
  b.box({.42f, .25f, 0}, {.05f, .04f, .42f});
  b.st = paint;
  b.box({-.52f, .53f, 0}, {.30f, .17f, .30f});  // the battery case behind the seat
  b.box({.62f, .42f, 0}, {.05f, .16f, .17f});
  b.st = dark;
  b.box({.34f, .20f, 0}, {.26f, .018f, .36f});  // the footboard
  b.st = S(0x1a1a1c, M_CLOTH, .6f);
  b.box({.02f, MOWER_SEAT - .06f, 0}, {.22f, .055f, .23f});
  b.box({-.21f, MOWER_SEAT + .16f, 0}, {.04f, .20f, .22f});
  b.st = dark;
  b.cyl({.60f, .55f, 0}, {.42f, MOWER_SEAT + .32f, 0}, .018f, .018f, 6, false);
  b.st = rubber;
  const vec3 wc{.40f, MOWER_SEAT + .34f, 0}, wx = norm(vec3{.5f, .86f, 0});
  for (int i = 0; i < (fine ? 14 : 8); i++) {
    const int M = fine ? 14 : 8;
    const float a = TAU * i / M, c = TAU * (i + 1) / M;
    b.cyl(wc + wx * (cosf(a) * .15f) + vec3{0, 0, sinf(a) * .15f}, wc + wx * (cosf(c) * .15f) + vec3{0, 0, sinf(c) * .15f}, .012f, .012f, 5, false);
  }
  for (vec2 q : {vec2{.98f, -.50f}, vec2{.98f, .50f}, vec2{-.18f, 0}}) {  // the reels, with the boxes for the grass
    const float H = .32f;
    b.st = dark;
    for (float s : {-H, H}) b.box({q.x, .13f, q.y + s}, {.13f, .10f, .012f});
    for (int i = 0; i < 5; i++) {
      const float a = roll + TAU * i / 5;
      b.st = S(0xb6babd, M_METAL, .3f, 0, .8f);
      b.cyl({q.x + cosf(a) * .085f, .115f + sinf(a) * .085f, q.y - H + .01f}, {q.x + cosf(a + .7f) * .085f, .115f + sinf(a + .7f) * .085f, q.y + H - .01f}, .007f, .007f, 4, false);
    }
    if (q.x > 0) {
      b.st = paint;
      b.box({q.x + .26f, .18f, q.y}, {.13f, .10f, H});
      b.st = dark;
      b.cyl({q.x - .1f, .22f, q.y}, {.55f, .32f, q.y * .4f}, .02f, .02f, 6, false);
    }
  }
  b.X = mat4();
}
void Life::golfDraw(MB &b, const Snap &s, const View &v) {
  const vec3 f = norm(v.at - v.eye), U{0, 1, 0};
  for (int i = 0; i < NPC_N; i++) {
    const NpcS &n = s.npc[i];
    if (n.hold != HD_GOLF || !n.item) continue;
    if (n.item & GI_BALL && (len(n.pet - v.eye) < 220 && dot(n.pet - v.eye, f) > 0)) golfBallArt(b, n.pet, v);
    const vec3 d = n.p - v.eye;
    const float L = len(d);
    if (L > 120 || dot(d, f) < -4) continue;
    const int hue = n.item / GI_HUE & 7;
    const vec3 F = yawDir(n.yaw), R_ = side(F);
    if (n.item & GI_MOWER) {
      const vec3 p = n.id < 0 ? n.p : n.p - U * MOWER_SEAT;
      mowerArt(b, p, n.yaw, n.id < 0 ? 0 : s.t * 9, L < 14);
      continue;
    }
    if (n.item & GI_DOWN && n.item & GI_BAG) {
      vec3 p = n.id < 0 ? n.p : n.p + vec3{n.petYaw, 0, n.petPh};
      p.y = W.ground(p.x, p.z, n.p.y + .9f).y;
      const vec3 a = yawDir(hue * 1.3f + .4f);
      if (len(p - v.eye) < 120) golfBagArt(b, p, U * .90f + a * .36f, a, hue, true, L < 12);
    }
    if (n.id < 0 || n.pose > PK_NONE || L > 75) continue;
    const Look &l = gWardrobe[n.look];
    if (!(n.item & GI_HAND) && (n.item & GI_DOWN || !(n.item & GI_BAG))) continue;
    const Skel k = personSkel(n, l, s);
    if (n.item & GI_BAG && !(n.item & GI_DOWN)) {  // across his back, with the strap over the right shoulder
      const vec3 m = (k.j[J_CHEST] + k.j[J_PELVIS]) * .5f - F * (.25f + .05f * l.belly) - U * .06f, a = norm(R_ * .62f + U * .78f);
      golfBagArt(b, m - a * .42f, a, -F, hue, false, L < 12);
      b.st = S(0x202224, M_CLOTH, .8f);
      const vec3 top = m + a * .30f, low = m - a * .22f, sh = k.j[J_SHR] + U * .075f - R_ * .05f;
      b.cyl(top, sh - F * .06f, .018f, .018f, 5, false);
      b.cyl(sh - F * .06f, sh + F * .07f, .018f, .018f, 5, false);
      b.cyl(sh + F * .07f, k.j[J_CHEST] + F * .14f + R_ * .16f - U * .12f, .018f, .018f, 5, false);
      b.cyl(k.j[J_CHEST] + F * .14f + R_ * .16f - U * .12f, low + R_ * .1f, .018f, .018f, 5, false);
    }
    if (n.item & GI_HAND) {
      vec3 shaft;
      golferBody(n, l, shaft);
      const vec3 hang = norm(F * .50f - U * .86f);
      player.drawItem(k, Player::ITEM_CLUB + std::min(n.item & GI_CLUB, 2), norm(lerp(hang, shaft, smooth(.1f, .8f, n.phone))));
    }
  }
  b.X = mat4();
}
