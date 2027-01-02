// How a golf ball flies, the game around it, and everything of it that is seen: see ext/ft_golf.inl.
#include "game.h"

namespace {
constexpr float BALL_R = .0214f, YARD = 1.0936f, PUTT_MU = .057f;
constexpr float DRAG = .0047f;       // of a golf ball, per metre
constexpr float ROLL = 5.f / 7.f;    // a rolling ball takes this much of a push
constexpr float SETTLE = .045f;      // below this it may come to rest, m/s
const Golf::Land &links() { return Golf::land(); }
bool course(vec3 p) { return Golf::inside(p.x, p.z); }
Golf::Lie lieAt(vec3 p) { return links().lie(p.x, p.z); }
// How it comes up again, how much the ground holds it while it lands, and how it slows a rolling ball.
struct Turf {
  float up, grip, roll;
};
Turf turf(Golf::Lie l) {
  switch (l) {
    case Golf::L_GREEN: return {.30f, .40f, PUTT_MU};
    case Golf::L_FRINGE: return {.30f, .42f, .13f};
    case Golf::L_TEE:
    case Golf::L_FAIRWAY: return {.36f, .38f, .27f};
    case Golf::L_SAND: return {0, 1.2f, 1.5f};
    case Golf::L_PATH: return {.60f, .18f, .09f};
    case Golf::L_PAVED: return {.64f, .18f, .09f};
    default: return {.22f, .55f, .60f};
  }
}
bool sand(Golf::Lie l) { return l == Golf::L_SAND; }
bool playable(Golf::Lie l) { return l <= Golf::L_PATH; }
std::string yards(float m) { return fmt("%d", (int)(m * YARD + .5f)); }
std::string feetOrYards(float m) { return m < 27 ? fmt("%d FT", std::max(1, (int)(m * 3.281f + .5f))) : yards(m) + " YDS"; }
const char *lieName(Golf::Lie l) {
  static const char *const N[] = {"ROUGH", "FAIRWAY", "FRINGE", "GREEN", "TEE", "SAND", "CART PATH", "WATER", "PAVING", "OUT OF BOUNDS"};
  return N[l];
}
vec3 leftOfTarget(float aim) { return yawDir(aim - PI / 2); }
constexpr float MARK[] = {-2327, -856, 4.5f, -2281, -828, 6, -2236, -860, 7, -2199, -838, 7};  // the targets on the range: x, z, radius
}  // namespace

const GolfClubDef GOLF_CLUB[GOLF_CLUBS] = {
    {"DRIVER", CLUB_WOOD, 206, 15, .0054f, .12f, 1.15f}, {"3 WOOD", CLUB_WOOD, 187, 17.5f, .0054f, .20f, 1.05f},
    {"5 IRON", CLUB_IRON, 160, 22, .0056f, .35f, .95f},     {"7 IRON", CLUB_IRON, 137, 27, .0056f, .50f, .85f},
    {"9 IRON", CLUB_IRON, 114, 33, .0052f, .65f, .75f},     {"PITCHING WEDGE", CLUB_IRON, 91, 39, .0046f, .85f, .65f},
    {"SAND WEDGE", CLUB_IRON, 64, 48, .0034f, 1, .6f},      {"PUTTER", CLUB_PUTTER, 20, 0, 0, 0, .3f},
};

// ---- the ball ----------------------------------------------------------------
void GolfBall::land(float y, vec3 n, Golf::Lie lie) {
  const Turf g = turf(lie);
  const float in = -dot(v, n);
  p.y = y;
  hard = std::max(hard, in);
  heard |= sand(lie) ? H_SAND : H_BOUNCE;
  vec3 along_ = v + n * in;
  const float s = len(along_), up = in * g.up / (1 + .035f * in);
  // the ground takes speed from it as it digs in, and with backspin more than it has
  const float take = g.grip * (in + up) * (1 + .5f * stop), left = std::max(s - take, -1.6f * stop * sat(in / 12));
  if (s > 1e-3f) along_ = along_ * (left / s);
  if (sand(lie)) along_ *= .3f;
  stop *= .45f, curve *= .3f, lift *= .4f;
  if (up < .5f) {
    fly = false;
    v = along_;
  } else
    v = along_ + n * up;
}
bool GolfBall::trees(vec3 from) {
  if (!course(p)) return false;
  bool hit = false, leaves = false;
  links().near(p.x, p.z, 7, [&](const Golf::Tree &t) {
    const float y = p.y - terrainY(t.x, t.z), dx = p.x - t.x, dz = p.z - t.z, d = sqrtf(dx * dx + dz * dz);
    if (y > t.h || y < -1) return;
    const float r = t.h * .027f + BALL_R;
    if (y < t.h * .7f && d < r + .02f) {
      const vec3 n = d > 1e-3f ? vec3{dx / d, 0, dz / d} : norm(::flat(from - p));
      const float in = -dot(v, n);
      p.x = t.x + n.x * (r + .03f), p.z = t.z + n.z * (r + .03f);
      if (in > 0) {
        v = (v + n * (1.4f * in)) * .65f;
        hard = std::max(hard, in);
        heard |= H_TRUNK;
        lift = curve = 0;
        hit = true;
      }
      return;
    }
    if (t.kind == 2) {
      const float u = (y - t.h * .1f) / (t.h * .9f);
      leaves |= u > 0 && d < t.h * .20f * (1 - u);
    } else {
      const float R0 = t.h * (t.kind ? .34f : .30f), H = t.h * (t.kind ? .25f : .33f), u = (y - t.h * (t.kind ? .72f : .64f)) / H;
      leaves |= d * d / (R0 * R0) + u * u < 1;
    }
  });
  if (leaves && fly) {
    v *= expf(-4 * DT);
    lift *= .96f, curve *= .96f;
    heard |= H_LEAVES;
  }
  return hit;
}
bool GolfBall::solids(vec3 from) {
  const vec3 o = from + vec3{0, BALL_R + .01f, 0}, e = p - from;
  const float L = len(e);
  if (L < 1e-5f) return false;
  const vec3 d = e * (1 / L);
  const float q = W.ray(o, d, L + BALL_R);
  if (q >= L + BALL_R) return false;
  const vec3 at = o + d * q;
  const Ground g = W.ground(at.x + d.x * .04f, at.z + d.z * .04f, at.y + .35f);
  vec3 n = norm(-d + vec3{0, 1e-4f, 0});
  if (v.y < 0 && g.id >= 0 && fabsf(g.y - at.y) < .2f)
    n = g.n;  // came down on top of something
  else {
    vec3 c = at, m{0, 0, 0};
    if (W.collide(c, .12f, 0, .1f, m) && len(::flat(m)) > .3f && dot(m, d) < 0) n = norm(::flat(m));
  }
  const float in = -dot(v, n);
  p = o + d * std::max(0.f, q - BALL_R) + n * .01f - vec3{0, BALL_R, 0};
  if (in > 0) {
    v = (v + n * (in * (n.y > .6f ? 1.4f : 1.5f))) * .82f;
    hard = std::max(hard, in);
    if (in > .6f) heard |= H_SOLID;
  }
  lift = curve = 0;
  if (!fly) fly = v.y > .3f;
  if (len(v) < .7f) still += .1f;  // lying on a roof or a table
  return true;
}
GolfBall::End GolfBall::step(float dt) {
  t += dt;
  const vec3 from = p;
  if (fly) {
    const float over = flat ? 0 : sat(.35f + (p.y - terrainY(p.x, p.z)) / 14);  // less wind near the ground
    const vec3 u = v - wind * over;
    const float s = len(u);
    vec3 a = vec3{0, -9.81f, 0} - u * (DRAG * s);
    if (s > 1) {
      const vec3 side = cross(u, vec3{0, 1, 0});
      if (len(side) > .1f) {
        const vec3 r = norm(side), up = cross(r, u * (1 / s));
        a += (up * lift + r * curve) * (s * s);
      }
    }
    const float fade = expf(-dt / 16);
    lift *= fade, curve *= fade;
    v += a * dt;
    p += v * dt;
  } else {
    const vec3 n = flat || !course(p) ? vec3{0, 1, 0} : links().normal(p.x, p.z), g{0, -9.81f, 0};
    const Turf f = turf(flat ? Golf::L_FAIRWAY : lieAt(p));
    const vec3 pull = (g - n * dot(g, n)) * ROLL;
    const float hold = f.roll * 9.81f * n.y * (flat || lieAt(p) != Golf::L_GREEN ? 1 + .05f * len(v) : 1);
    v -= n * dot(v, n);
    v += pull * dt;
    const float s = len(v);
    if (s < SETTLE && len(pull) < hold * 1.25f) return REST;
    v *= std::max(0.f, s - hold * dt) / std::max(s, 1e-6f);
    p += v * dt;
  }
  if (!flat) {
    trees(from);
    if (!dream && solids(from) && still > 2) return REST;
  }
  const float y = flat ? 0 : terrainY(p.x, p.z);
  // the cup
  if (hole >= 0 && !flat) {
    const vec2 c = cup, a{from.x, from.z}, e{p.x - from.x, p.z - from.z};
    const float l2 = e.x * e.x + e.y * e.y, k = l2 > 1e-9f ? sat(((c.x - a.x) * e.x + (c.y - a.y) * e.y) / l2) : 0;
    const vec2 q = a + e * k - c;
    const float d = sqrtf(Golf::Land::len2(q)), was = sqrtf(Golf::Land::len2(a - c)), s = sqrtf(l2) / dt;
    const float catch_ = s < 1.5f ? .11f : lerp(.11f, .045f, sat((s - 1.5f) / 1.1f));
    if (!fly && s < 2.6f && d < catch_) return p = {c.x, y, c.y}, CUP;
    if (!fly && s >= 1.5f && d < .085f && was > .085f) {  // round the edge and out again
      const float off = e.x * (c.y - a.y) - e.y * (c.x - a.x) > 0 ? .5f : -.5f;
      v = qrot(qaxis({0, 1, 0}, off * sat(1 - s / 6)), v) * .72f;
      heard |= H_LIP;
    }
    if (fly && p.y < y + 2.2f && d < .05f && was > .05f) {
      if (p.y < y + .12f && s < 9) return p = {c.x, y, c.y}, CUP;
      v = vec3{-v.x * .12f, v.y * .6f, -v.z * .12f};
      lift = curve = stop = 0;
      heard |= H_PIN;
    }
  }
  if (!flat && course(p)) {
    const float w = links().water(p.x, p.z);
    if (w > y && p.y < w) {
      p.y = w;
      heard |= H_SPLASH;
      hard = len(v);
      return WET;
    }
  }
  if (fly) {
    if (p.y <= y) {
      if (!flat && !course(p)) return p.y = y, LOST;
      const vec3 n = flat ? vec3{0, 1, 0} : links().normal(p.x, p.z);
      if (dot(v, n) < 0)
        land(y, n, flat ? Golf::L_FAIRWAY : lieAt(p));
      else
        p.y = y;
    }
  } else
    p.y = y;
  if (!flat) {
    const Golf::Lie l = lieAt(p);
    if (l == Golf::L_OUT && !fly) return LOST;
    if (playable(l) && l != Golf::L_WATER) dry = {p.x, y, p.z};
  }
  return t > 40 ? REST : MOVING;
}

// ---- numbers -----------------------------------------------------------------
int GolfGame::par() {
  int n = 0;
  for (const Golf::Hole &h : Golf::HOLE) n += h.par;
  return n;
}
int GolfGame::parSoFar() const {
  int n = 0;
  for (int i = 0; i < Golf::HOLES; i++) n += card[i] ? Golf::HOLE[i].par : 0;
  return n;
}
int GolfGame::total() const {
  int n = 0;
  for (int c : card) n += c;
  return n;
}
const char *GolfGame::called(int s, int p) {
  if (s == 1) return "HOLE IN ONE";
  switch (s - p) {
    case -3: return "ALBATROSS";
    case -2: return "EAGLE";
    case -1: return "BIRDIE";
    case 0: return "PAR";
    case 1: return "BOGEY";
    case 2: return "DOUBLE BOGEY";
    case 3: return "TRIPLE BOGEY";
  }
  return "HOLED OUT";
}
static void golfSpin(GolfBall &b, int club) {
  b.lift = GOLF_CLUB[club].lift;
  b.stop = GOLF_CLUB[club].stop;
}
float GolfGame::speedFor(int c, float m) {
  if (c == GOLF_PUTTER) return sqrtf(2 * PUTT_MU * 9.81f * std::max(0.f, m));
  constexpr int N = 26;
  struct Table {
    float d[GOLF_PUTTER][N];
    static float speed(int i) { return 1.5f + i * 3.1f; }
    Table() {  // every club tried out on a level fairway
      for (int k = 0; k < GOLF_PUTTER; k++)
        for (int i = 0; i < N; i++) {
          GolfBall b;
          const float a = GOLF_CLUB[k].loft * PI / 180, s = speed(i);
          b.flat = b.fly = true;
          b.v = {cosf(a) * s, sinf(a) * s, 0};
          golfSpin(b, k);
          while (b.step(DT) == GolfBall::MOVING) {}
          d[k][i] = std::max(b.p.x, i ? d[k][i - 1] + .01f : .01f);
        }
    }
  };
  static const Table T;
  const float *d = T.d[c];
  if (m <= d[0]) return Table::speed(0) * sqrtf(std::max(0.f, m) / d[0]);
  for (int i = 1; i < N; i++)
    if (m <= d[i]) return lerp(Table::speed(i - 1), Table::speed(i), (m - d[i - 1]) / (d[i] - d[i - 1]));
  return Table::speed(N - 1);
}
GolfBall GolfGame::launch(vec3 from, float aim, int club, float metres, float m, Golf::Lie l, vec3 wind, int hole, vec2 cup) {
  const GolfClubDef &c = GOLF_CLUB[club];
  const float s = speedFor(club, metres), up = c.loft * PI / 180;
  GolfBall b;
  b.p = b.dry = from;
  b.wind = wind;
  b.hole = hole;
  b.cup = cup;
  if (club == GOLF_PUTTER) {
    const vec3 n = links().normal(from.x, from.z), d = yawDir(aim);
    b.v = norm(d - n * dot(d, n)) * s;
    return b;
  }
  const float a = aim + m * c.wild * .055f;
  b.fly = true;
  b.v = (yawDir(a) * cosf(up) + vec3{0, sinf(up), 0}) * s;
  golfSpin(b, club);
  b.curve = m * c.wild * .0011f;
  if (l == Golf::L_ROUGH) b.stop *= .4f;
  return b;
}
int GolfGame::clubFor(Golf::Lie l, float d, float skill) {  // not the putter
  int k = GOLF_PUTTER - 1;
  while (k > (l == Golf::L_TEE ? 0 : 1) && GOLF_CLUB[k].reach * lieFactor(l, k) * skill < d) k--;
  return l == Golf::L_SAND ? std::max(k, GOLF_PUTTER - 2) : k;
}
vec2 GolfGame::pin() const {
  if (kind == RANGE) return {MARK[3], MARK[4]};
  if (kind == GREEN) return Golf::Land::practice(hole % 3);
  return links().cup(hole);
}
Golf::Lie GolfGame::lie() const { return kind == RANGE ? Golf::L_TEE : lieAt(ball); }
float GolfGame::lieFactor(Golf::Lie l, int c) {
  if (c == GOLF_PUTTER) return 1;
  switch (l) {
    case Golf::L_TEE: return 1;
    case Golf::L_FAIRWAY:
    case Golf::L_GREEN: return c == 0 ? .78f : 1;
    case Golf::L_FRINGE: return c == 0 ? .75f : .97f;
    case Golf::L_PATH:
    case Golf::L_PAVED: return c == 0 ? .72f : .95f;
    case Golf::L_SAND: return c == GOLF_PUTTER - 1 ? .85f : c == GOLF_PUTTER - 2 ? .65f : .45f;
    default: return c == 0 ? .55f : c == 1 ? .7f : .82f;
  }
}
float GolfGame::need() const {
  const vec2 c = pin();
  const float up = (course({c.x, 0, c.y}) ? terrainY(c.x, c.y) : ball.y) - ball.y, d = toPin();
  if (club != GOLF_PUTTER) return std::max(0.f, d + up) / reach(club);
  const float mu = turf(lie()).roll;  // from the fringe the first stretch costs more; he aims half a metre past the hole
  return std::max(.3f, (d + .5f) * lerp(1.f, mu / PUTT_MU, lie() == Golf::L_GREEN ? 0.f : .25f) + up * ROLL / PUTT_MU) / scale;
}

void golfBallHeard(GolfBall &b) {
  if (!b.heard) return;
  const float q = sat(b.hard / 18);
  if (b.heard & GolfBall::H_BOUNCE && b.hard > 1) snd.at(SX_STEP_SOFT, b.p, .25f + .5f * q, 1.3f);
  if (b.heard & GolfBall::H_SAND) {
    snd.at(SX_GOLF_SAND, b.p, .3f + .4f * q, 1.1f);
    fx.burst(b.p, {0, 1.8f, 0}, 12, 1, rgb(0xe2cf9c), .8f, .045f, Fx::CRUMBS, 9.8f, .7f);
  }
  if (b.heard & GolfBall::H_TRUNK) snd.at(SX_STEP_WOOD, b.p, .7f + .5f * q, 1.25f);
  if (b.heard & GolfBall::H_SOLID) snd.at(SX_STEP, b.p, .5f + .5f * q, 1.5f);
  if (b.heard & GolfBall::H_PIN) snd.at(SX_STEP_METAL, b.p, .8f, 1.4f);
  if (b.heard & GolfBall::H_LIP) snd.at(SX_GOLF_CUP, b.p, .4f, 1.25f);
  if (b.heard & GolfBall::H_LEAVES && fabsf(fmodf(b.t, .12f)) < DT)
    fx.burst(b.p, {0, -.4f, 0}, 3, .7f, rgb(0xb0702a), .9f, .05f, Fx::LEAF, 1.2f, 2.2f);
  b.heard = 0, b.hard = 0;
}

// ---- the course of the game --------------------------------------------------
vec3 GolfGame::shopAt() { return onLand({-2460, NJ_Y + 1, -868.6f}); }
vec3 GolfGame::matAt(int i) { return {Golf::MAT_X, NJ_Y + .11f, -880.f + 8 * i}; }
static vec3 teeBall(int h) {
  const vec2 t = links().teeAt(h);
  return {t.x, terrainY(t.x, t.y), t.y};
}
static vec3 windOn(int hole, int round) {
  Rng r((unsigned)(hole * 7919 + round * 104729 + 17));
  const float a = r.r(0, TAU), s = (.5f + 4 * r.r(0, 1) * r.r(.4f, 1)) * (1 + .35f * gEnv.rain);
  return yawDir(a) * s;
}
void GolfGame::begin(Kind k, int h) {
  kind = k;
  phase = WALK;
  for (int &c : card) c = 0;
  strokes = balls = points = sunk = 0;
  quitT = sureT = 0;
  done = holed = false;
  if (k == RANGE) {
    hole = h;
    balls = 10;
    ball = matAt(h);
    wind = {0, 0, 0};
    address();
  } else if (k == GREEN) {
    hole = 0;
    ball = onLand({Golf::PRACTICE.x, NJ_Y + 1.5f, Golf::PRACTICE.y});
    wind = {0, 0, 0};
    address();
  } else
    tee(h);
}
void GolfGame::end() {
  if (player.act == Player::A_GOLF) player.golfDone();
  if (over()) mcam.yaw = cam.yaw = aim;
  kind = NONE;
  phase = WALK;
  quitT = sureT = 0;
  peek = done = false;
}
void GolfGame::tee(int h) {
  hole = h;
  strokes = 0;
  holed = false;
  ball = teeBall(h);
  wind = windOn(h, rounds);
  phase = WALK;
  club = 0;
}
// He takes his stand over the ball.
void GolfGame::address() {
  const vec2 c = pin();
  aim = atan2f(c.y - ball.z, c.x - ball.x);
  if (kind == RANGE) aim = 0;
  if (kind != RANGE && kind != GREEN && lie() == Golf::L_TEE) aim = links().teeYaw(hole);
  choose();
  phase = AIM;
  t = meter = power = miss = swing = size = 0;
  struck = peek = false;
  quitT = 0;
  stand();
}
void GolfGame::away() {
  player.golfDone();
  mcam.yaw = cam.yaw = aim;
  phase = WALK;
  peek = false;
  if (kind == RANGE || kind == GREEN) end();
}
void GolfGame::choose() {
  const float d = toPin();
  const Golf::Lie l = lie();
  if (kind == GREEN || l == Golf::L_GREEN || (l == Golf::L_FRINGE && d < 14))
    club = GOLF_PUTTER;
  else if (kind == RANGE)
    club = std::min(club, GOLF_PUTTER - 1);
  else if (l == Golf::L_TEE && Golf::HOLE[hole].par > 3)
    club = 0;
  else {
    const float up = terrainY(pin().x, pin().y) - ball.y;
    club = GOLF_PUTTER - 1;
    while (club > (l == Golf::L_TEE ? 0 : 1) && reach(club) < d + up) club--;
    if (l == Golf::L_SAND) club = std::max(club, GOLF_PUTTER - 2);
  }
  scale = 5;
  const float n = need() * 5;
  while (scale < 40 && n > scale * .8f) scale *= 2;
}
// Where he stands follows from where he aims.
void GolfGame::stand() {
  const float yaw = aim + PI / 2;
  const ClubKind k = GOLF_CLUB[club].kind;
  vec3 p = ball - yawDir(yaw) * CLUB_BALL[k];
  p.y = W.ground(p.x, p.z, ball.y + .6f).y;
  player.golf(p, yaw, k, swing, size);
}
void GolfGame::strike() {
  const GolfClubDef &c = GOLF_CLUB[club];
  const Golf::Lie l = lie();
  const bool putt = club == GOLF_PUTTER;
  const float bad_ = l == Golf::L_ROUGH ? 1.35f : l == Golf::L_SAND ? 1.25f : 1, over_ = std::max(0.f, power - 1) * 5;
  const float m = perfect ? 0 : clampf(miss * bad_ + (miss < 0 ? -over_ : over_), -2, 2);
  const float far_ = reach(club) * power * (1 - .11f * std::min(1.5f, fabsf(m)));
  const float s = speedFor(club, far_);
  const float a = aim + (putt ? 0 : m * c.wild * .055f);
  from = ball;
  shot = launch(ball, aim, club, far_, m, l, wind, kind == RANGE ? -1 : hole, pin());
  strokes++;
  if (kind == RANGE) balls--;
  struck = true;
  phase = FLY;
  t = 0;
  trail.clear();
  if (putt)
    snd.play(SX_GOLF_PUTT, .35f + .4f * sat(s / 4), 0, 1);
  else if (sand(l)) {
    snd.play(SX_GOLF_SAND, .8f, 0, 1);
    fx.burst(ball, yawDir(a) * 2.5f + vec3{0, 3, 0}, 26, 1.6f, rgb(0xe2cf9c), .8f, .05f, Fx::CRUMBS, 9.8f, .9f);
  } else {
    snd.play(club < 2 ? SX_GOLF_DRIVE : SX_GOLF_IRON, .45f + .5f * sat(power), 0, 1 - .05f * fabsf(m));
    if (l != Golf::L_TEE && club >= 2) fx.burst(ball, yawDir(a) * 3 + vec3{0, 2, 0}, 7, 1.1f, rgb(0x4d5a2a), .9f, .035f, Fx::CRUMBS, 9.8f, .9f);
  }
}
// A place to drop the ball near p, no nearer to the hole if that can be helped.
vec3 GolfGame::relief(vec3 p, vec2 to) {
  const float d0 = sqrtf(Golf::Land::len2(vec2{p.x, p.z} - to));
  for (int strict = 1; strict >= 0; strict--)
    for (float r = 0; r < 60; r += r < 6 ? .8f : 2.f)
      for (int k = 0; k < (r > 0 ? 16 : 1); k++) {
        const float a = TAU * k / 16 + r, x = p.x + cosf(a) * r, z = p.z + sinf(a) * r;
        const Golf::Lie l = Golf::inside(x, z) ? links().lie(x, z) : Golf::L_OUT;
        if (l > Golf::L_TEE || Golf::rim(x, z) < 3) continue;
        if (strict && sqrtf(Golf::Land::len2(vec2{x, z} - to)) < d0 - .5f) continue;
        bool room = true;
        links().near(x, z, 8, [&](const Golf::Tree &t) { room &= Golf::Land::len2({t.x - x, t.z - z}) > 2.2f; });
        const float y = terrainY(x, z);
        for (int i = 0; i < 4 && room; i++) room = links().water(x + yawDir(i * PI / 2).x, z + yawDir(i * PI / 2).z) < y;
        if (!room || W.ray({x, y + 4, z}, {0, -1, 0}, 3.9f) < 3.8f) continue;
        return {x, y, z};
      }
  return p;
}
void GolfGame::came(GolfBall::End e) {
  phase = TOLD;
  t = 0;
  toldSub.clear();
  toldCol = COL;
  last = sqrtf(len2(flat(shot.p - from)));
  const bool putt = club == GOLF_PUTTER;
  if (kind == RANGE) {
    int got = 0;
    for (int i = 0; i < 4; i++) {
      const float d = sqrtf(Golf::Land::len2({shot.p.x - MARK[i * 3], shot.p.z - MARK[i * 3 + 1]})), r = MARK[i * 3 + 2];
      if (d < r * 2) got = std::max(got, (i + 1) * (d < r * .4f ? 100 : d < r ? 50 : 25) / 4 * 4);
    }
    points += got;
    told = got ? fmt("+%d", got) : yards(last) + " YARDS";
    toldSub = got ? yards(last) + " yards" : "";
    if (got) snd.play(SX_CHECKPOINT, .5f);
    return;
  }
  if (e == GolfBall::CUP) {
    holed = true;
    ball = shot.p;
    snd.at(SX_GOLF_CUP, ball, .9f);
    if (kind == GREEN) {
      sunk++;
      told = "IN THE HOLE";
      toldSub = fmt("%d sunk", sunk);
      return;
    }
    const int p = Golf::HOLE[hole].par, d = strokes - p;
    told = called(strokes, p);
    toldSub = fmt("%d stroke%s on a par %d", strokes, strokes > 1 ? "s" : "", p);
    toldCol = d < 0 ? 0xffc531 : d == 0 ? COL : 0xf7f0de;
    card[hole] = strokes;
    if (!best[hole] || strokes < best[hole]) best[hole] = strokes;
    if (strokes == 1) aces++;
    if (d <= 0) snd.at(SX_APPLAUSE, ball + vec3{6, 1, 4}, d < 0 ? .8f : .5f);
    life.golfClap(ball, d <= 0);
    return;
  }
  if (e == GolfBall::WET || e == GolfBall::LOST) {
    strokes++;
    ball = kind == GREEN ? from : relief(shot.dry, pin());
    told = e == GolfBall::WET ? "IN THE WATER" : "OUT OF BOUNDS";
    toldSub = "One penalty stroke";
    toldCol = 0xe5361f;
    if (e == GolfBall::WET) {
      snd.at(SX_SPLASH, shot.p, .55f, 1.5f);
      fx.splash(shot.p, .28f, {0, 0, 0});
    }
  } else {
    ball = shot.p;
    const Golf::Lie l = lieAt(ball);
    if (ball.y > terrainY(ball.x, ball.z) + .25f || l > Golf::L_SAND) {
      const bool drop = ball.y > terrainY(ball.x, ball.z) + .25f || l != Golf::L_PATH;
      if (drop) {
        ball = relief(shot.dry, pin());
        toldSub = "Free drop";
      }
    }
    ball.y = terrainY(ball.x, ball.z);
    if (putt || lie() == Golf::L_GREEN)
      told = feetOrYards(toPin()) + " TO GO";
    else
      told = yards(last) + " YARDS", toldSub = toldSub.empty() ? lieName(lie()) : toldSub;
  }
  if (kind != GREEN && strokes >= Golf::HOLE[hole].par * 2 + 2) {  // nobody waits for ever
    holed = true;
    card[hole] = strokes;
    told = "PICKED UP";
    toldSub = fmt("%d strokes, that will do", strokes);
    toldCol = 0xe5361f;
  }
}
void GolfGame::next() {
  if (kind == RANGE) {
    if (balls > 0) {
      phase = AIM;
      t = meter = power = swing = size = 0;
      return stand();
    }
    const bool record = points > range;
    range = std::max(range, points);
    gDash.say(fmt("%d POINTS", points), record ? "Your best bucket so far" : fmt("Best bucket: %d", range), COL, 3.5f);
    return end();
  }
  if (kind == GREEN) {
    if (holed) {
      holed = false;
      hole = (hole + 1) % 3;
    }
    return address();
  }
  if (!holed) {
    if (len(ball - hero.p) < 9) return address();
    return away();
  }
  player.golfDone();
  mcam.yaw = cam.yaw = aim;
  phase = WALK;
  holed = false;
  if (kind == ONE) return end();
  if (hole + 1 < Golf::HOLES) {
    tee(hole + 1);
    gDash.say(fmt("HOLE %d", hole + 1), std::string(Golf::HOLE[hole].name) + fmt(", par %d", Golf::HOLE[hole].par), COL, 3);
  } else
    finished();
}
void GolfGame::finished() {
  const int n = total(), p = par();
  rounds++;
  long prize = 0;
  for (int i = 0; i < Golf::HOLES; i++) {
    const int d = card[i] - Golf::HOLE[i].par;
    prize += card[i] == 1 ? 1000 : d <= -2 ? 150 : d == -1 ? 50 : d == 0 ? 20 : 0;
  }
  const bool good = n <= p, record = !bestRound || n < bestRound;
  if (good) prize += 500;
  if (record) bestRound = n;
  const std::string by = n == p ? "level par" : fmt("%d %s par", abs(n - p), n > p ? "over" : "under");
  gDash.say(fmt("%d STROKES", n), by + (record && rounds > 1 ? ", your best round" : ""), COL, 4);
  if (prize) places.pay(prize, "Winnings at the golf club");
  if (good && !member) {
    member = 1;
    gDash.say("CLUB MEMBER", "No more green fees, and the carts are faster for you", 0xffc531, 4);
  }
  end();
}
// What can be begun where he stands.
void GolfGame::offers(bool able) {
  const vec3 h = hero.p;
  if (!course(h) || hero.mode != PM_FOOT) return;
  const vec3 shop = shopAt();
  if (len(h - shop) < 130) beacons.add(shop, .8f, COL, false);
  if (!able || player.act != Player::A_MOVE || hero.heat > 0) return;
  const std::string e = gTouchOsdAlpha > .25f ? "USE" : gGamepadActive ? "RB" : "E";
  auto offer = [&](vec3 p, float r, const std::string &what) {
    if (!near2(p, h, r, 2)) return false;
    gDash.hint(e + ": " + what, .2f);
    if (!gKeys.act) return false;
    gKeys.act = false;
    return true;
  };
  if (offer(shop, 1.8f, member ? "play nine holes, free for members" : fmt("play nine holes, $%d", FEE))) {
    if (member || places.spend(FEE)) {
      begin(ROUND, 0);
      gDash.say("HOLE 1", std::string(Golf::HOLE[0].name) + fmt(", par %d", Golf::HOLE[0].par), COL, 3);
    }
    return;
  }
  for (int i = 0; i < Golf::HOLES; i++)
    if (offer(teeBall(i), 4, fmt("play hole %d only, %s, par %d", i + 1, Golf::HOLE[i].name, Golf::HOLE[i].par))) {
      begin(ONE, i);
      return address();
    }
  for (int i = 0; i < 10; i++)
    if (matAt(i).z < Golf::MAT_Z1 && offer(matAt(i), 1.7f, fmt("ten balls on the range, $%d", BUCKET))) {
      if (places.spend(BUCKET)) begin(RANGE, i);
      return;
    }
  if (offer(onLand({Golf::PRACTICE.x, NJ_Y + 1.5f, Golf::PRACTICE.y}), 4, "practise your putting")) begin(GREEN, 0);
}

// ---- every tick --------------------------------------------------------------
void GolfGame::early(float) {}
void GolfGame::step(float dt, bool able, bool roaming) {
  if (kind == NONE) {
    if (roaming) offers(able);
    return;
  }
  const vec3 h = hero.p;
  if (!roaming || hero.dead || hero.busted) return end();
  if (h.x < Golf::X0 - 400 || h.x > Golf::RX1 + 400 || h.z < Golf::Z0 - 400 || h.z > Golf::Z1 + 400) {
    gDash.say("ROUND ABANDONED", "You left the golf club", 0xe5361f, 3);
    return end();
  }
  sureT = std::max(0.f, sureT - dt);
  if (over()) {
    if (!able || hero.mode != PM_FOOT || player.act != Player::A_GOLF) {  // somebody interrupted him
      if (phase == FLY) {
        GolfBall::End e = GolfBall::MOVING;
        for (int i = 0; i < 9000 && e == GolfBall::MOVING; i++) e = shot.step(DT);
        came(e == GolfBall::MOVING ? GolfBall::REST : e);
      }
      if (phase == TOLD && holed) return next();
      phase = WALK;
      peek = false;
      if (kind == RANGE || kind == GREEN) end();
      return;
    }
    return over(dt);
  }
  if (holed) return next();
  // on the way to the ball
  const bool near_ = near2(ball, h, 2.4f, 2), foot = hero.mode == PM_FOOT && able && player.act == Player::A_MOVE;
  gDash.blip(ball, COL, BI_GOLF, true, "YOUR BALL");
  beacons.add(ball, .35f, COL, !near_);
  const bool touch = gTouchOsdAlpha > .25f;
  if (hero.heat > 0) return gDash.hint("No golf with the police after you", .2f);
  if (near_ && foot) {
    gDash.hint(std::string(touch ? "USE" : gGamepadActive ? "RB" : "E") + ": play the ball", .2f);
    if (gKeys.act) {
      gKeys.act = false;
      address();
    }
  } else if (able && gKeys.retry && !places.busy()) {
    gKeys.retry = false;
    places.dip([this] {
      if (kind == NONE || phase != WALK) return;
      if (hero.mode == PM_ENTER) player.stopEnter();
      if (hero.veh >= 0) {
        Vehicle &c = cars.v[hero.veh];
        c.driver = DR_NONE;
        c.in = VehCtl();
        c.in.hand = true;
      }
      W.stream(ball, {0, 0, 0}, true);
      player.toFoot(onLand(ball + leftOfTarget(aim) * .8f + vec3{0, .5f, 0}), aim);
      mcam.init = false;
      address();
    });
  }
}
// Over the ball: the keys are his.
void GolfGame::over(float dt) {
  const Input &in = game.in;
  t += dt;
  const bool hit = in.hit[K_OLLIE] || in.hit[K_OK] || in.hit[K_FIRE], putt = club == GOLF_PUTTER;
  gKeys.act = gKeys.retry = gKeys.ok = false;
  if (in.hit[K_RESET] && phase != FLY) {
    if (sureT > 0) {
      gDash.say(kind == ROUND ? "ROUND OVER" : "THANKS FOR PLAYING", "", COL, 2);
      return end();
    }
    sureT = 3;
  }
  switch (phase) {
    case AIM: {
      if (in.hit[K_ENTER] || in.hit[K_ACT]) return away();
      float turn = (in.down[K_RIGHT] ? 1 : 0) - (in.down[K_LEFT] ? 1 : 0);
      if (fabsf(in.lx) > .15f) turn = in.lx * fabsf(in.lx);
      quitT = turn != 0 ? std::min(1.f, quitT + dt * 1.2f) : 0;  // slow at first, for fine work
      aim = wrapPi(aim + turn * lerp(.05f, putt ? .5f : .75f, quitT * quitT) * dt + in.mx * (putt ? .0006f : .0010f));
      const int pick = in.hit[K_DOWN] ? 1 : in.hit[K_UP] ? -1 : 0;
      if (pick) {
        if (putt && ((pick < 0 && scale < 40) || (pick > 0 && scale > 5)))
          scale *= pick < 0 ? 2 : .5f;
        else if (kind != GREEN)
          club = std::clamp(club + pick, 0, kind == RANGE ? GOLF_PUTTER - 1 : GOLF_PUTTER);
        snd.play(SX_CLICK, .4f, 0, 1.2f);
      }
      peek = in.down[K_T];
      if (hit && !peek && t > .25f) {
        phase = UP;
        t = 0;
        meter = power = miss = 0;
        perfect = false;
        snd.play(SX_CLICK, .4f);
      }
      swing = size = 0;
      break;
    }
    case UP: {
      const float T = putt ? 1.5f : 1.25f, top = 1.08f, u = t / T;
      meter = u < top ? u : 2 * top - u;
      swing = 1, size = std::max(0.f, meter);
      if (hit && meter > .02f) {
        power = meter;
        phase = DOWN;
        t = 0;
        miss = 9;  // not pressed yet
        snd.play(SX_CLICK, .4f, 0, 1.3f);
      } else if (meter <= 0) {  // thought better of it
        phase = AIM;
        t = swing = size = 0;
      }
      break;
    }
    case DOWN: {
      const float rate = putt ? power / .3f : clampf(power, .4f, 1.08f) / .9f, was = meter;
      meter -= rate * dt;
      const float s = meter / rate;  // seconds until the club is down
      if (!putt && hit && miss > 8 && t > .1f) {
        miss = clampf(-s / .11f, -1.5f, 1.5f);  // early: hook, late: slice
        perfect = fabsf(s) < .026f;
      }
      if (!putt && miss > 8 && s < -.16f) miss = 1.5f;
      size = power;
      const float down = .28f;
      swing = s > down ? 1 : std::min(1.97f, 2 - sat(s / down));
      if (was > 0 && meter <= 0) snd.play(SX_SWING, putt ? 0 : .35f * sat(power), 0, club < 2 ? 1.1f : 1);
      if (putt ? meter <= 0 : meter <= 0 && miss < 8) {
        if (putt) miss = 0;
        meter = std::max(meter, -.12f);
        strike();
      }
      break;
    }
    case FLY: {
      swing = std::min(3.f, 2 + t / (putt ? .6f : .48f));
      for (int k = in.down[K_OLLIE] && t > .6f ? 4 : 1; k-- > 0;) {
        const GolfBall::End e = shot.step(dt);
        golfBallHeard(shot);
        if (e != GolfBall::MOVING) {
          came(e);
          break;
        }
      }
      break;
    }
    case TOLD: {
      swing = std::min(3.f, swing + dt * 2);
      const bool sheet = holed && (kind == ROUND || kind == ONE);
      if (t > (sheet ? 6.5f : 2.1f) || (hit && t > (sheet ? 1.f : .4f))) return next();
      break;
    }
    case WALK: return;
  }
  stand();
}

// ---- what is seen ------------------------------------------------------------
void GolfGame::show(Snap &s) const {
  s.golf = {0, 0, 0, 0};
  if (kind == NONE || holed) return;
  const vec3 p = phase == FLY || (phase == TOLD && kind == RANGE) ? shot.p : ball;
  s.golf = {p.x, p.y, p.z, 1};
}
bool GolfGame::film(View &v) const {
  if (!over()) {
    camOf = WALK;
    return false;
  }
  const bool putt = club == GOLF_PUTTER;
  const float now = game.shown.t, dt = camOf == WALK ? 0 : clampf(now - camT, 0, .1f);
  const vec3 d = yawDir(aim), U{0, 1, 0}, r{-d.z, 0, d.x};
  const vec4 g = game.shown.golf;
  const vec3 b = phase == FLY && g.w > 0 ? vec3{g.x, g.y, g.z} : phase == TOLD && !holed && kind != RANGE ? shot.p : phase == TOLD ? shot.p : ball;
  vec3 e, a;
  float f = .85f, glide = 7;
  if (phase == AIM && peek) {  // a look at where it would come down
    const float m = putt ? toPin() : std::min(reach(club), toPin() + 25);
    vec3 q = ball + d * m;
    q.y = terrainY(q.x, q.z);
    e = q - d * (putt ? 4.f : 24.f) + U * (putt ? 2.f : 13.f), a = q + U * .5f;
    glide = 4;
  } else if (phase <= DOWN) {
    e = ball - d * (putt ? 3.3f : kind == RANGE ? 4.4f : 5.8f) + U * (putt ? 1.35f : kind == RANGE ? 1.5f : 1.75f) + r * (putt ? .25f : .55f);
    a = ball + d * (putt ? 3.f : 14.f) + U * (putt ? .15f : kind == RANGE ? -.75f : .35f);  // the ball stays above the meter
  } else if (putt || len(shot.p - from) < 6) {
    vec3 w = flat(b - from);
    const float along_ = std::max(0.f, dot(w, d));
    e = from + d * std::max(-3.3f, along_ - 3.0f) + U * 1.25f + r * .25f + U * (putt ? 0 : .5f);
    e.y = std::max(e.y, terrainY(e.x, e.z) + 1.1f);
    a = b + d * (putt ? 1.2f : 6.f) + U * .2f;
    glide = phase == FLY && t < .5f ? 9 : 3.5f;
  } else {  // behind the ball and a little above; it gets away from the camera and the camera catches up as it comes down
    const vec3 w = len(flat(shot.v)) > 3 ? norm(flat(shot.v)) : norm(flat(b - from));
    const float off = lerp(9.f, 6.f, sat((t - 3) / 4));
    e = b - w * off + U * 2.6f, a = b + w * 2;
    glide = phase == FLY ? 2.6f * smooth(.45f, 1.1f, t) : 2.3f;  // it stays with him for the strike
    f = .9f;
  }
  e.y = std::max(e.y, terrainY(e.x, e.z) + (putt ? .8f : 1.1f));
  if (course(e)) e.y = std::max(e.y, links().water(e.x, e.z) + .9f);
  if (phase <= DOWN && !peek) {  // not inside what is behind him
    const vec3 o = ball + U * 1.5f, w = e - o;
    const float l = len(w), q = W.ray(o, w * (1 / l), l + .25f);
    if (q < l + .25f) e = o + w * (std::max(.8f, q - .25f) / l);
  }
  const bool cut = camOf == WALK || len(e - eye) > 260;
  eye = cut ? e : lerp(eye, e, 1 - expf(-glide * dt));
  at = cut ? a : lerp(at, a, 1 - expf(-glide * 1.7f * dt));
  fov = cut ? f : damp(fov, f, 4, dt);
  eye.y = std::max(eye.y, terrainY(eye.x, eye.z) + .6f);
  camT = now;
  camOf = phase;
  const float fade = v.fade;
  v = View();
  v.eye = eye, v.at = at, v.fov = fov, v.fade = fade;
  return true;
}
void golfBallArt(MB &b, vec3 p, const View &v) {  // larger than it is when far away, or nobody would see it
  const vec3 U{0, 1, 0};
  const float d = len(p - v.eye), r = std::max(BALL_R, std::min(.6f, d * .0017f * v.fov));
  b.X = mat4();
  b.st = S(0xf6f6f2, M_PLAIN, .35f, d > 30 ? .25f : .05f);
  b.ball(p + U * r, {r, r, r}, d < 8 ? 16 : 8, d < 8 ? 10 : 6);
  if (d < 25) fx.shade(p + U * .01f, {r * .8f, 0, 0}, {0, 0, r * .8f}, r * .8f, .5f);
}
void GolfGame::draw(MB &b, const Snap &s, const View &v) const {
  if (s.golf.w <= 0) return;
  const vec3 p{s.golf.x, s.golf.y, s.golf.z}, U{0, 1, 0};
  const float d = len(p - v.eye);
  if (d > 600) return;
  golfBallArt(b, p, v);
  const float r = std::max(BALL_R, std::min(.6f, d * .0017f * v.fov));
  if (replay.on || !playing()) return;
  // the line it draws in the air
  if (phase == FLY && club != GOLF_PUTTER) {
    if (trail.empty() || len(trail.back() - p) > .5f) trail.push_back(p + U * r);
    while (trail.size() > 90) trail.pop_front();
    for (size_t i = 1; i < trail.size(); i++) {
      const vec3 q = trail[i - 1], w = trail[i], e = w - q, n = cross(e, v.eye - w);
      if (len(n) < 1e-4f) continue;
      const float k = (float)i / trail.size(), h = len(w - v.eye) * .0012f * k;
      const vec3 o = norm(n) * h;
      b.st = S({1, 1, .92f}, M_GLOW, .5f, .03f + .22f * k * k);
      b.quad(q - o, w - o, w + o, q + o);
      b.quad(q + o, w + o, w - o, q - o);
    }
  }
  if (phase > DOWN || phase == WALK) return;
  const vec3 D = yawDir(aim), R_{-D.z, 0, D.x};
  auto ground = [&](vec3 q, float up) {
    q.y = terrainY(q.x, q.z) + up;
    return q;
  };
  auto tile = [&](vec3 c, vec3 x, vec3 z) { b.quadFacing(c - x - z, c + x - z, c + x + z, c - x + z, U); };
  if (club != GOLF_PUTTER) {
    const float m = reach(club);
    const vec3 q = ground(p + D * m, .08f);
    const float R0 = clampf(m * .018f, 1.f, 3.2f), w = .12f + len(q - v.eye) * .0009f;
    b.st = S(0xffe27a, M_GLOW, .5f, .55f);
    for (int i = 0; i < 28; i++) {
      const float a0 = TAU * i / 28, a1 = TAU * (i + 1) / 28;
      b.quadFacing(ground(q + yawDir(a0) * R0, .08f), ground(q + yawDir(a1) * R0, .08f), ground(q + yawDir(a1) * (R0 + w), .08f), ground(q + yawDir(a0) * (R0 + w), .08f), U);
    }
    return;
  }
  // the line of the putt, with a bar at each quarter of its power, and beads that run down the slope
  b.st = S(0xffe27a, M_GLOW, .5f, .5f);
  for (float m = .5f; m < scale; m += scale / 40) {
    const vec3 q = ground(p + D * m, .012f);
    if (course(q) && lieAt(q) != Golf::L_WATER) tile(q, R_ * .012f, D * (scale / 150));
  }
  for (int i = 1; i <= 4; i++) tile(ground(p + D * (scale * .25f * i), .012f), R_ * .16f, D * .012f);
  const vec2 c = pin();
  const vec3 to = flat(vec3{c.x, 0, c.y} - p);
  const float L = len(to);
  if (L < .5f || L > 45) return;
  const vec3 x = norm(to), z{-x.z, 0, x.x};
  const float cell = clampf(L / 14, .45f, 1.1f);
  for (float u = -cell; u < L + 1.6f; u += cell)
    for (int k = -3; k <= 3; k++) {
      const vec3 o = p + x * u + z * (k * cell);
      if (!course(o) || lieAt(o) != Golf::L_GREEN) continue;
      const vec3 n = links().normal(o.x, o.z), w{n.x, 0, n.z};
      const float g = len(w);
      if (g < .003f) continue;
      const float ph = fmodf(s.t * (.25f + g * 14) + (k * 7 + (int)(u / cell) * 3) * .13f, 1.f);
      const vec3 dn = w * (1 / g), q = ground(o + dn * ((ph - .5f) * cell * .8f), .014f), sd{-dn.z, 0, dn.x};
      const float a = sinf(ph * PI), hot = sat((g - .012f) / .045f);
      b.st = S(lerp(vec3{.55f, .85f, 1}, vec3{1, .35f, .2f}, hot), M_GLOW, .5f, .18f + .5f * a);
      tile(q, dn * (.022f + .9f * g) * (.4f + .6f * a), sd * .011f);
    }
}

// ---- the screen --------------------------------------------------------------
static vec4 K(unsigned h, float a = 1) { return Ink::C(h, a); }
void GolfGame::holeMap(float x, float y, float w, float h) const {
  struct Run {
    float x, y, w;
    uint8_t l;
  };
  static std::vector<Run> run;
  static int of = -1;
  constexpr float C = 3.5f;
  const auto &mid = links().mid[hole];
  const vec2 a = mid.front(), b = mid.back();
  const float l = sqrtf(Golf::Land::len2(b - a));
  const vec2 up = (b - a) * (1 / l), rt{-up.y, up.x};
  float lo = -18, hi = 18;
  for (const vec2 &q : mid) {
    const float s = (q.x - a.x) * rt.x + (q.y - a.y) * rt.y;
    lo = std::min(lo, s - 16), hi = std::max(hi, s + 16);
  }
  const float k = std::min(h / (l + 44), w / (hi - lo)), ox = x + w * .5f - (lo + hi) * .5f * k, oy = y + h - 20 * k;
  auto put = [&](vec3 p) {
    const vec2 q{p.x - a.x, p.z - a.y};
    return vec2{clampf(ox + (q.x * rt.x + q.y * rt.y) * k, x + 3, x + w - 3), clampf(oy - (q.x * up.x + q.y * up.y) * k, y + 3, y + h - 3)};
  };
  if (of != hole) {
    of = hole;
    run.clear();
    for (float j = 0; j + C <= h + .1f; j += C) {
      int was = -1;
      for (float i = 0; i + C <= w + .1f; i += C) {
        const float s = (x + i + C * .5f - ox) / k, t_ = (oy - (y + j + C * .5f)) / k;
        const vec2 q = a + rt * s + up * t_;
        int c = Golf::inside(q.x, q.y) ? links().lie(q.x, q.y) : Golf::L_OUT;
        if (c == Golf::L_FRINGE) c = Golf::L_FAIRWAY;
        if (c == Golf::L_ROUGH) {
          bool tree = false;
          links().near(q.x, q.y, 4, [&](const Golf::Tree &o) { tree |= Golf::Land::len2({o.x - q.x, o.z - q.y}) < 12; });
          if (tree) c = 20;
        }
        if (c == was)
          run.back().w += C;
        else
          run.push_back({i, j, C, (uint8_t)c});
        was = c;
      }
    }
  }
  ink.box(x - 5, y - 5, w + 10, h + 10, 8, K(0x1b2a18, .9f));
  for (const Run &q : run) {
    static const unsigned COLS[] = {0x4b6b33, 0x6f9a45, 0x6f9a45, 0xa4cf68, 0x8dbb55, 0xe0cf98, 0xa9a294, 0x4a7fa0, 0x8b8880, 0x2a3a22};
    ink.box(x + q.x, y + q.y, q.w + .4f, C + .4f, 0, K(q.l < 10 ? COLS[q.l] : 0x2f4a24, .96f));
  }
  const vec2 c = pin(), t2 = put({c.x, 0, c.y}), me = put(phase == FLY ? shot.p : ball);
  if (phase <= DOWN && club != GOLF_PUTTER) {
    const vec2 to = put(ball + yawDir(aim) * reach(club));
    ink.line(me, to, 1.6f, K(0xffe27a, .9f));
    ink.ring(to.x, to.y, 4, 1.4f, K(0xffe27a));
  }
  ink.line(t2, t2 - vec2{0, 11}, 1.6f, K(Ink::PAPER));
  ink.poly({t2 - vec2{0, 11}, t2 + vec2{7, -8.5f}, t2 - vec2{0, 6}}, K(Ink::STOP));
  ink.disc(me.x, me.y, 3.4f, K(0xffffff), 1.2f, K(Ink::NIGHT));
}
void GolfGame::meterBar() const {
  const bool putt = club == GOLF_PUTTER, touch = gTouchOsdAlpha > .25f;
  const float w = std::min(460.f, ink.W - (touch ? 620 : 120)), h = 20, x = (ink.W - w) * .5f, y = ink.H - (touch ? 66 : 104);
  const float zero = putt ? 0 : .13f, unit = w * (1 - zero) / 1.08f;
  auto X = [&](float m) { return x + w * zero + m * unit; };
  ink.plate(x - 14, y - 34, w + 28, h + 62, .74f, 10);
  // the club and how it lies
  const float f = lieFactor(lie(), club), R = reach(club);
  ink.text(FN_STEN, 21, x, y - 17, K(Ink::CAB), putt ? "PUTTER" : GOLF_CLUB[club].name);
  ink.text(FN_CAPS, 12.5f, x + w, y - 17, K(f < .9f ? 0xff9a6a : Ink::PAPER), std::string(lieName(lie())) + (f < .99f ? fmt("  %d%%", (int)(f * 100 + .5f)) : ""), 1);
  ink.text(FN_DIN, 17, x + w * .5f, y - 17, K(Ink::PAPER), putt ? feetOrYards(scale) : yards(R) + " YDS", 0);
  ink.box(x, y, w, h, 5, K(0x24262c, .95f));
  if (!putt) {  // where the third press belongs
    ink.box(X(-.12f), y, .24f * unit, h, 3, K(0x8a6a22));
    ink.box(X(-.055f), y, .11f * unit, h, 2, K(0xc8932a));
    ink.box(X(-.024f), y, .048f * unit, h, 2, K(Ink::GO));
  }
  ink.box(X(1), y, .08f * unit, h, 3, K(Ink::STOP, .75f));
  const float fill = phase == UP ? meter : phase >= DOWN ? power : 0;
  if (fill > 0) ink.box(X(0), y + 3, std::max(1.f, fill * unit), h - 6, 2, K(fill > 1 ? Ink::STOP : 0xf0e6c8, .9f));
  for (int i = 1; i <= 4; i++) {
    ink.box(X(i * .25f) - .8f, y, 1.6f, h, 0, K(Ink::PAPER, .55f));
    const float m = R * i * .25f;
    ink.text(FN_DIN, 13, X(i * .25f), y + h + 13, K(Ink::PAPER, .85f), putt ? (scale < 27 ? fmt("%d'", (int)(m * 3.281f + .5f)) : yards(m)) : yards(m), 0);
  }
  const float n = need();
  if (kind != RANGE && n < 1.08f) {  // as much as the pin needs in still air
    const float q = X(n);
    ink.poly({{q - 6, y - 7}, {q + 6, y - 7}, {q, y + 2}}, K(0xffe27a));
    ink.line({q, y}, {q, y + h}, 1.6f, K(0xffe27a, .85f));
  }
  if (phase == UP || phase == DOWN || (phase == FLY && t < 1)) ink.box(X(meter) - 2, y - 4, 4, h + 8, 1.5f, K(0xffffff), {0, 0, 0, -1}, 1, K(Ink::NIGHT));
  if (phase == FLY && !putt && t < 1.8f) {
    const char *say = perfect ? "PERFECT" : fabsf(miss) < .5f ? "GOOD" : miss < 0 ? "HOOK" : "SLICE";
    ink.text(FN_STEN, 30, ink.W * .5f, y - 62, K(perfect ? Ink::GO : fabsf(miss) < .5f ? Ink::PAPER : 0xff9a6a, sat((1.8f - t) * 3)), say, 0, Hud::ol(2.4f, Ink::NIGHT, 1.5f));
  }
}
void GolfGame::keysRow() const {
  if (gTouchOsdAlpha > .25f) return;
  const bool pad = gGamepadActive, putt = club == GOLF_PUTTER;
  std::vector<KeyRow> r;
  if (phase == AIM) {
    r = {{pad ? "A" : "SPACE", "Swing"}, {pad ? "LS" : "A D", "Aim"}, {pad ? "UP DOWN" : "W S", putt ? "Range" : "Club"}, {pad ? "X" : "T", "Look ahead"}, {pad ? "B" : "F", kind == RANGE || kind == GREEN ? "Done" : "Step away"}};
    if (kind == ROUND || kind == ONE) r.push_back({pad ? "L3" : "R", sureT > 0 ? "Again to give up" : "Give up"});
  } else if (phase == UP)
    r = {{pad ? "A" : "SPACE", "Set the power"}};
  else if (phase == DOWN && !putt)
    r = {{pad ? "A" : "SPACE", "On the green line"}};
  else if (phase == FLY)
    r = {{pad ? "A" : "SPACE", "Faster"}};
  else
    return;
  ::hud.strip(ink.W * .5f, ink.H - 24, ink.W - 60, r);
}
void GolfGame::cardSheet(float a) const {
  Ink::Dim dm(ink, a);
  const float cw = 46, name = 92, w = name + cw * Golf::HOLES + 64, x = (ink.W - w) * .5f, y = ink.H * .5f - 40, rh = 27;
  ink.shade(x, y, w, rh * 4 + 14, 6, 26, K(0x000000, .6f));
  ink.box(x, y, w, rh * 4 + 14, 6, K(0xf3ecd6));
  ink.box(x, y, w, rh + 2, 6, K(0x1f4a2c));
  ink.text(FN_STEN, 14, x + 12, y + rh * .5f + 1, K(0xf3ecd6), "HOLE");
  ink.text(FN_CAPS, 12.5f, x + 12, y + rh * 1.5f + 4, K(0x4a4638), "YARDS");
  ink.text(FN_CAPS, 12.5f, x + 12, y + rh * 2.5f + 4, K(0x4a4638), "PAR");
  ink.text(FN_CAPS, 12.5f, x + 12, y + rh * 3.5f + 4, K(0x1f4a2c), "YOU");
  float all = 0;
  for (int i = 0; i <= Golf::HOLES; i++) {
    const bool sum = i == Golf::HOLES;
    const float cx = x + name + cw * i + (sum ? 32 : cw * .5f), L = sum ? all : links().len[i] * YARD;
    if (!sum) all += L;
    if (!sum && i == hole) ink.box(cx - cw * .5f, y + rh + 2, cw, rh * 3 + 12, 0, K(0xffe27a, .45f));
    ink.box(cx - (sum ? 32 : cw * .5f), y + rh + 2, 1, rh * 3 + 12, 0, K(0x4a4638, .3f));
    const int p = sum ? par() : Golf::HOLE[i].par, n = sum ? total() : card[i];
    ink.text(FN_STEN, 14, cx, y + rh * .5f + 1, K(0xf3ecd6), sum ? "OUT" : fmt("%d", i + 1), 0);
    ink.text(FN_DIN, 13.5f, cx, y + rh * 1.5f + 4, K(0x4a4638), fmt("%d", (int)(L + .5f)), 0);
    ink.text(FN_DIN, 15, cx, y + rh * 2.5f + 4, K(0x4a4638), fmt("%d", p), 0);
    if (!n) continue;
    const float Y = y + rh * 3.5f + 4;
    const int d = n - p;
    if (!sum && d < 0) ink.ring(cx, Y, 11.5f, 1.6f, K(0xc22a20));
    if (!sum && d < -1) ink.ring(cx, Y, 8.5f, 1.4f, K(0xc22a20));
    if (!sum && d > 0) ink.box(cx - 10.5f, Y - 10.5f, 21, 21, 1, K(0xf3ecd6, 0), {0, 0, 0, -1}, 1.5f, K(0x2b4f8a));
    ink.text(FN_MARK, 20, cx, Y, K(0x24304a), fmt("%d", n), 0);
  }
  for (int i = 2; i < 4; i++) ink.box(x + 8, y + rh * i + 3, w - 16, 1, 0, K(0x4a4638, .3f));
}
bool GolfGame::hud(const Snap &, float) const {
  if (kind == NONE || replay.on) return false;
  const bool touch = gTouchOsdAlpha > .25f;
  auto score = [&] {
    const int d = total() - parSoFar();
    return d ? fmt("%+d", d) : std::string("E");
  };
  const vec2 c = pin();
  if (phase == WALK) {  // on his way: the rest of the HUD stays
    const float w = 190, x = ink.W - 28 - w, y = ::hud.cornerY + 12;
    ink.plate(x, y, w, 62, .74f, 8);
    ink.icon(IC_FLAG, x + 20, y + 20, 20, K(COL));
    ink.text(FN_STEN, 17, x + 38, y + 20, K(Ink::CAB), fmt("HOLE %d", hole + 1));
    ink.text(FN_CAPS, 12.5f, x + w - 12, y + 20, K(Ink::PAPER), fmt("PAR %d", Golf::HOLE[hole].par), 1);
    ink.text(FN_BODY, 14, x + 12, y + 44, K(Ink::PAPER), fmt("Ball: %s", yards(len(flat(ball - hero.p))).c_str()) + " yds");
    ink.text(FN_BODY, 14, x + w - 12, y + 44, K(Ink::PAPER, .8f), fmt("Strokes: %d", strokes), 1);
    if (!touch) {
      const float q = 13, kw = ink.keysW(gGamepadActive ? "DPAD" : "T", q);
      ink.plate(x + w - kw - 110, y + 70, kw + 110, 28, .66f, 8);
      ink.keys(x + w - kw - 98, y + 84, gGamepadActive ? "DPAD" : "T", q);
      ink.text(FN_BODY, 14, x + w - 12, y + 84, K(Ink::PAPER), "Skip to ball", 1);
    }
    return false;
  }
  // hole, upper left
  const float x = 28, y = touch ? 84 : 26, w = 214;
  ink.plate(x, y, w, kind == RANGE || kind == GREEN ? 62 : 84, .76f, 9);
  ink.box(x, y, 5, kind == RANGE || kind == GREEN ? 62 : 84, 2, K(COL));
  if (kind == RANGE) {
    ink.text(FN_STEN, 20, x + 16, y + 20, K(Ink::CAB), "DRIVING RANGE");
    ink.text(FN_BODY, 15, x + 16, y + 44, K(Ink::PAPER), fmt("Balls: %d", balls));
    ink.text(FN_BODY, 15, x + w - 12, y + 44, K(Ink::PAPER), fmt("Points: %d", points), 1);
  } else if (kind == GREEN) {
    ink.text(FN_STEN, 20, x + 16, y + 20, K(Ink::CAB), "PRACTICE GREEN");
    ink.text(FN_BODY, 15, x + 16, y + 44, K(Ink::PAPER), fmt("Sunk: %d", sunk));
  } else {
    const Golf::Hole &q = Golf::HOLE[hole];
    ink.text(FN_STEN, 26, x + 16, y + 23, K(Ink::CAB), fmt("%d", hole + 1));
    ink.fit(FN_CAPS, 13.5f, x + 42, y + 16, K(Ink::PAPER), q.name, w - 52);
    ink.text(FN_BODY, 13.5f, x + 42, y + 34, K(Ink::PAPER, .8f), fmt("Par %d, %d yards", q.par, (int)(links().len[hole] * YARD + .5f)));
    const int now = strokes + (phase <= DOWN);
    ink.text(FN_BODY, 15, x + 16, y + 62, K(Ink::PAPER), phase == TOLD && holed ? fmt("Strokes: %d", strokes) : fmt("Stroke %d", now));
    if (kind == ROUND) ink.text(FN_STEN, 17, x + w - 12, y + 62, K(total() < parSoFar() ? 0xff8a6a : Ink::PAPER), score(), 1);
    holeMap(x + 5, y + 99, 126, std::min(210.f, ink.H - y - 99 - (touch ? 250 : 130)));
  }
  // wind and distance, upper right
  {
    const float X = ink.W - 28 - 150, Y = touch ? 84 : 26, mph = len(wind) * 2.237f;
    ink.plate(X, Y, 150, kind == RANGE ? 40 : 84, .76f, 9);
    if (kind != RANGE) {
      ink.icon(IC_FLAG, X + 20, Y + 22, 20, K(Ink::STOP));
      ink.text(FN_STEN, 21, X + 138, Y + 22, K(Ink::PAPER), feetOrYards(phase == FLY ? sqrtf(Golf::Land::len2(c - vec2{shot.p.x, shot.p.z})) : holed ? 0 : toPin()), 1);
      const float up = (terrainY(c.x, c.y) - ball.y) * 3.281f;
      if (fabsf(up) >= 1 && phase <= DOWN && kind != GREEN) ink.text(FN_BODY, 12.5f, X + 138, Y + 42, K(Ink::PAPER, .75f), fmt("%d ft %s", (int)(fabsf(up) + .5f), up > 0 ? "up" : "down"), 1);
    }
    const float wy = kind == RANGE ? Y + 20 : Y + 63;
    if (mph > .5f) {
      const vec3 f = flat(at - eye);
      const float a = atan2f(wind.z, wind.x) - atan2f(f.z, f.x);  // 0: away from him, which is up on the screen
      const vec2 d{sinf(a), -cosf(a)}, n{-d.y, d.x}, m{X + 24, wy};
      ink.line(m - d * 12, m + d * 6, 3, K(0x9fd0ff));
      ink.poly({m + d * 14, m + d * 3 + n * 7, m + d * 3 - n * 7}, K(0x9fd0ff));
    }
    ink.text(FN_BODY, 14, X + 138, wy, K(Ink::PAPER), mph > .5f ? fmt("Wind %d mph", std::max(1, (int)(mph + .5f))) : "No wind", 1);
  }
  if (phase <= DOWN || (phase == FLY && t < 1.2f)) {
    Ink::Dim q(ink, phase == FLY ? sat((1.2f - t) * 4) : 1);
    meterBar();
  }
  if (phase == TOLD) {
    const float a = sat(t * 5), cy = holed && kind != GREEN ? ink.H * .5f - 130 : ink.H * .26f;
    Ink::Dim q(ink, a);
    ink.text(FN_STEN, 46, ink.W * .5f, cy, K(toldCol), told, 0, Hud::ol(3, Ink::NIGHT, 2));
    if (!toldSub.empty()) ink.text(FN_BODY, 20, ink.W * .5f, cy + 36, K(Ink::PAPER), toldSub, 0, Hud::ol(2, Ink::NIGHT, 1));
    if (holed && (kind == ROUND || kind == ONE)) cardSheet(sat((t - .7f) * 4));
  }
  if (sureT > 0 && phase != FLY)
    ink.text(FN_STEN, 20, ink.W * .5f, ink.H * .36f, K(Ink::CAB), touch ? "PRESS QUIT AGAIN TO GIVE UP" : fmt("PRESS %s AGAIN TO GIVE UP", gGamepadActive ? "L3" : "R"), 0, Hud::ol(2, Ink::NIGHT, 1));
  keysRow();
  return true;
}
std::vector<FeatureStat> GolfGame::stats() const {
  int good = 0;
  for (int i = 0; i < Golf::HOLES; i++) good += best[i] && best[i] <= Golf::HOLE[i].par;
  std::vector<FeatureStat> r = {{"Golf holes at par", fmt("%d / %d", good, Golf::HOLES), (float)good / Golf::HOLES, COL, "GOLF HOLES AT PAR"}};
  if (rounds) r.push_back({"Best round of golf", fmt("%d (par %d)", bestRound, par()), -1, COL});
  if (aces) r.push_back({"Holes in one", fmt("%d", aces), -1, COL});
  if (range) r.push_back({"Best bucket on the range", fmt("%d points", range), -1, COL});
  return r;
}
