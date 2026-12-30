// The bodies and the gear of people at their pastimes: anglers, chess players, pigeon feeders, joggers who stretch and tai chi groups.
// All of it comes from the snapshot. What each hold keeps in the fields of NpcS that it does not need for itself:
//   HD_ROD     a: how steep the rod is, b: how far it bends, below 0 how much it leans on the rail. pet: the end of the line. petYaw, petPh: from him to his
//              bucket, x and z. talk: how fast he winds. clap: the left hand, -1 at pet, 0 on the reel, 1 idle, 2 carries the bucket off. item: FI_ bits
//   HD_CHESS   petPh: half-moves played, the fraction is the one going on. pet: the middle of the board. petYaw: -1 head in hands, 0 over the board, 1 leaning
//              back. item: CH_ bits
//   HD_CRUMBS  petPh: handfuls thrown, the fraction is the one going on. pet: where they land
//   HD_STRETCH a: seconds into it, b: which exercise comes first
//   HD_TAICHI  nothing: the form goes by the clock of the snapshot
// Slots without a person (id -1) whose hold is set are things left behind: see Life::Left.

static vec3 rightHand(vec3 f) { return {-f.z, 0, f.x}; }
// A body on its feet, or with the feet still to be set: hips and chest turned (to the right) out of the heading, leaning forward and sideways.
static BodyIn stance(const NpcS &n, const Look &L, float hips, float chest, float h, float lean, float tip, vec3 off = {0, 0, 0}) {
  BodyIn b;
  const vec3 U{0, 1, 0}, F = yawDir(n.yaw), Rt = rightHand(F), Fh = yawDir(n.yaw + hips), Fc = yawDir(n.yaw + chest);
  b.shW = L.fem ? .158f : .185f;
  b.pelvis = n.p + F * off.x + U * (h + off.y) + Rt * off.z;
  b.up = norm(U + Fh * (lean * .35f) + rightHand(Fh) * (tip * .5f));
  b.spine = norm(U * cosf(lean) + Fc * sinf(lean) + rightHand(Fc) * tip);
  b.hipR = norm(projPlane(rightHand(Fh), b.up));
  b.shR = norm(projPlane(rightHand(Fc), b.spine));
  b.look = norm(Fc - U * .06f);
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f;
    (q ? b.haR : b.haL) = shoulderAt(b, q) + Fc * .06f - U * .50f + rightHand(Fc) * (o * .06f);
    (q ? b.elbR : b.elbL) = Fc * -.75f - U * .5f + rightHand(Fc) * (o * .5f);
  }
  return b;
}
// Foot q flat over `at`, pointing along d; pitch lifts the toe (above 0) or the heel.
static void setFoot(BodyIn &b, int q, vec3 at, vec3 d, float pitch = 0, float lift = 0) {
  const vec3 U{0, 1, 0}, dir = d * cosf(pitch) + U * sinf(pitch), up = U * cosf(pitch) - d * sinf(pitch);
  const float pv = pitch < 0 ? .13f : -.06f;
  const vec3 an = at + d * pv - dir * pv + up * ANKLE + U * lift;
  (q ? b.anR : b.anL) = an;
  (q ? b.toeR : b.toeL) = an + dir * .15f;
  (q ? b.upR : b.upL) = up;
  (q ? b.kneeR : b.kneeL) = d;
}
// The point t of the way from the shoulder as far as the arm reaches.
static vec3 within(vec3 sh, vec3 to, float r = .53f) {
  const vec3 d = to - sh;
  const float l = len(d);
  return l > r ? sh + d * (r / l) : to;
}

// ---- anglers -----------------------------------------------------------------
enum FishBits { FI_FISH = 1, FI_CAUGHT = 2, FI_PACKED = 4, FI_STYLE = 8 };  // a fish on the hook, one in the bucket, no line out; from FI_STYLE on: 0 both hands, 1 one hand, 2 leans on the rail
static constexpr float ROD = 2.6f, BUTT = .38f, RAIL_AT = .52f;               // of the rod before and behind the hand; how far the rail is in front of him
struct Rod {
  vec3 g, d, pull;
  float bend = 0;
  vec3 at(float s) const {
    const float k = std::max(0.f, s - .5f) / (ROD - .5f);
    return g + d * s + pull * (bend * .75f * k * k);
  }
  vec3 tip() const { return at(ROD); }
};
static vec3 bucketOf(const NpcS &n) { return {n.p.x + n.petYaw, n.p.y, n.p.z + n.petPh}; }
// Where the rod is, by the snapshot; g is where the right hand has to go.
static Rod rodOf(const NpcS &n, const Look &L) {
  const float sc = L.scale, rest = smooth(0, 1, -n.b), away = std::max(smooth(1, 2, n.clap), smooth(.12f, .5f, n.speed)), back = smooth(.9f, 1.9f, n.a),
              ten = sat(n.b);
  const vec3 F = yawDir(n.yaw), Rt = rightHand(F), U{0, 1, 0};
  Rod r;
  r.g = F * (.30f - .05f * ten) + Rt * .13f + U * (1.03f + .13f * ten);
  r.g = lerp(r.g, F * .05f + Rt * .25f + U * 1.50f, back);
  r.d = norm(F * cosf(n.a) + U * sinf(n.a) + Rt * (.05f + .10f * back));
  if (away > 0) {  // over the shoulder
    r.g = lerp(r.g, F * .20f + Rt * .17f + U * 1.24f, away);
    r.d = norm(lerp(r.d, norm(F * -.50f + U * .80f + Rt * .12f), away));
  }
  r.g = n.p + r.g * sc;
  if (rest > 0) {
    const vec3 bk = bucketOf(n), out = flat(n.pet - bk), W_ = len(out) > 2 ? norm(out) : F;
    const vec3 foot = bk + rightHand(W_) * .84f - W_ * .12f, d = norm(W_ * (RAIL_AT + .12f) + U * 1.11f);
    r.g = lerp(r.g, foot + d * BUTT, rest);
    r.d = norm(lerp(r.d, d, rest));
  }
  const vec3 to = norm(n.pet - r.g);
  r.pull = norm(projPlane(to, r.d));
  r.bend = lerp(.03f, 1, ten);
  return r;
}
static void anglerPose(const NpcS &n, const Look &L, const Snap &s, Skel &k, vec3 &lk, float w) {
  const float sc = L.scale, t = s.t, idle = sinf(t * .31f + n.id * 1.7f), away = smooth(1, 2, n.clap), still = 1 - smooth(.12f, .5f, n.speed),
              ws = w * (1 - away) * still, ten = sat(n.b), rest = smooth(0, 1, -n.b), back = smooth(.9f, 1.9f, n.a), c = std::min(n.clap, 1.f);
  const vec3 F = yawDir(n.yaw), U{0, 1, 0}, Rt = rightHand(F);
  const Rod rod = rodOf(n, L);
  auto body = [&](vec3 q) { return n.p + (q - n.p) / sc; };
  if (ws > .001f) {
    const vec3 to = body(n.pet);
    const float low = sat(-c) * smooth(.95f, .30f, to.y - n.p.y) * (len(flat(to - n.p)) < 1.2f), heave = ten * (.5f + .5f * sinf(t * 1.9f + n.id));
    BodyIn b = stance(n, L, .10f + .25f * back, .12f + .42f * back - .5f * low * (1 - rest), .942f - .045f * ten - .36f * low - .035f * rest,
                      .06f - .14f * ten - .06f * heave + .62f * low + .40f * rest - .10f * back + .06f * smooth(.55f, .30f, n.a) * (1 - rest) + .006f * sinf(t * 1.6f + n.id),
                      -.02f * idle, {-.09f * ten - .20f * low - .13f * rest - .03f * back + .02f, 0, .035f * idle});
    const float ahead = .06f + .035f * (n.id % 3) + .05f * std::max(ten, back);  // left foot forward
    setFoot(b, 0, n.p + F * (ahead + .03f) - Rt * .12f, norm(F - Rt * .16f));
    setFoot(b, 1, n.p - F * (ahead - .02f) + Rt * .14f, norm(F + Rt * .40f));
    // the right hand: on the rod, or on the rail while the rod leans there by itself
    const vec3 N = norm(cross(Rt, rod.d)), g = body(rod.g), rail = n.p + F * (RAIL_AT + .15f) + U * (1.115f / sc);
    vec3 r = within(shoulderAt(b, 1), lerp(g, rail + Rt * .06f, smooth(.45f, 1, rest)));
    reachTo(b, 1, r, Rt * (.75f + .3f * rest) - U * .8f - F * .2f, 1);
    if (rest < .6f)
      gripAlong(b, 1, rod.d);
    else
      b.pmR = -U * .07f - Rt * .03f;
    const vec3 reel = r + rod.d * .11f - N * .095f - Rt * .075f, on = reel + (rod.d * cosf(t * 9) + N * sinf(t * 9)) * .045f;
    const vec3 wind = lerp(lerp(reel + rod.d * .045f, on, sat(n.talk)), r - rod.d * .26f, smooth(1.0f, 1.6f, n.a));
    const int style = n.item / FI_STYLE % 4;
    const vec3 pocket = b.pelvis - Rt * .215f + F * .06f + U * .03f, fore = r + rod.d * .30f - Rt * .02f - N * .02f;
    const vec3 loose = lerp(style == 1 ? pocket : style == 0 ? fore : pocket, rail - Rt * .07f + U * .012f, rest);
    vec3 left = c >= 0 ? lerp(wind, loose, smooth(0, 1, c)) : lerp(wind, to + U * .03f, smooth(0, 1, -c));
    reachTo(b, 0, within(shoulderAt(b, 0), left), -Rt * (.75f + .3f * rest) - U * .8f - F * (.2f + .5f * sat(c) * (1 - rest)), 1,
            c < -.4f ? Rt * .06f - U * .03f : style == 1 && c > .6f && rest < .5f ? Rt * .06f : -U * .05f + Rt * .06f);
    // he looks where his line goes, or at what he has in his hand
    const vec3 eye = b.pelvis + b.spine * .62f, far_ = norm(n.pet - eye);
    const float mind = lerp(.55f, 1, std::max(ten, sat(-c)));
    vec3 v = norm(lerp(norm(F - U * .08f), far_, mind * (.75f + .25f * idle)));
    if (fabsf(n.gaze) > .05f) v = norm(lerp(v, lk, smooth(.05f, .35f, fabsf(n.gaze))));
    b.look = v;
    k = blendSkel(k, planted(n, L, b, 0), ws);
    lk = norm(lerp(lk, v, ws));
  }
  if (ws < .999f) {
    vec3 *j = k.j, h = lerp(j[J_HAR], rod.g, w * (1 - rest));
    h = within(j[J_SHR], h, .53f * sc);
    j[J_ELR] = ik2(j[J_SHR], h, UARM * sc, FARM * sc, Rt * .6f - U - F * .2f);
    j[J_HAR] = h;
    j[J_PMR] = h + lerp(vec3{0, -.07f, 0}, F * .02f - Rt * .105f, w);
    if (away > .5f) {  // the bucket pulls the other arm straight down
      vec3 e = lerp(j[J_HAL], j[J_SHL] - U * (.53f * sc) - Rt * .045f + F * .02f, smooth(.5f, 1, away));
      j[J_ELL] = ik2(j[J_SHL], e, UARM * sc, FARM * sc, -Rt * .4f - F);
      j[J_HAL] = e;
      j[J_PML] = e + Rt * .10f;
    }
  }
}
static void fishOn(MB &b, vec3 mouth, float t, vec3 toward, bool fine) {
  const float flap = sinf(t * 13) * (.5f + .5f * sinf(t * 2.3f));
  const vec3 ax = norm(vec3{0, -1, 0} + toward * (.12f + .20f * flap)), sd = norm(cross(ax, toward)), th = cross(sd, ax);
  const vec3 bk = rgb(0x47524a), be = rgb(0xc9ccc6);
  auto R = [&](float s, float w, float h, vec3 c) { return Ring{mouth + ax * s + th * (.02f * flap * s / .3f), sd * w, th * h, c, M_PLAIN, .3f}; };
  Ring r[] = {R(0, .008f, .010f, be), R(.06f, .024f, .040f, be), R(.15f, .028f, .052f, lerp(bk, be, .55f)), R(.25f, .018f, .034f, lerp(bk, be, .4f)), R(.32f, .007f, .012f, bk)};
  b.loft(r, 5, fine ? 8 : 5);
  const vec3 e = mouth + ax * .32f + th * (.02f * flap);
  Ring f[] = {{e, th * .008f, sd * .004f, bk, M_PLAIN, .4f}, {e + ax * .075f, th * .055f, sd * .002f, bk, M_PLAIN, .4f}};
  b.loft(f, 2, 6);
}
static void bucket(MB &b, vec3 p, int id, bool caught, float t, bool fine, vec3 F) {
  static const unsigned col[] = {0xd9d6cb, 0xc8652a, 0xd9d6cb, 0x3b5f86, 0x8d9290};
  const int seg = fine ? 14 : 7;
  b.st = S(col[(unsigned)id % 5], M_PLAIN, .55f);
  b.cyl(p + vec3{0, .008f, 0}, p + vec3{0, .335f, 0}, .125f, .150f, seg, false);
  b.cyl(p + vec3{0, .315f, 0}, p + vec3{0, .340f, 0}, .158f, .158f, seg, false);
  b.st = S(0x1d2a2c, M_PLAIN, .15f);
  b.cyl(p + vec3{0, .10f, 0}, p + vec3{0, .300f, 0}, .10f, .142f, seg);  // the water in it
  if (caught) {
    const vec3 e = p + vec3{.05f, .30f, .02f}, u = norm(vec3{.3f, 1, .1f}), s = yawDir(1.1f + .25f * sinf(t * 7) * smooth(.6f, .9f, sinf(t * .7f)));
    b.st = S(0x5a665c, M_PLAIN, .35f);
    b.cyl(e, e + u * .09f, .020f, .010f, 5, false);
    const vec3 w = norm(cross(u, s)), c = rgb(0x5a665c);
    Ring f[] = {{e + u * .085f, s * .008f, w * .004f, c, M_PLAIN, .35f}, {e + u * .165f, s * .055f, w * .002f, c, M_PLAIN, .35f}};
    b.loft(f, 2, 6);
  }
  if (fine) {  // its wire handle, folded down
    b.st = S(0xa8acb0, M_METAL, .3f, 0, .8f);
    const vec3 a = rightHand(F);
    vec3 q = p + a * .155f + vec3{0, .32f, 0};
    for (int i = 1; i <= 6; i++) {
      const float f = PI * i / 6;
      const vec3 e = p + a * (.155f * cosf(f)) - F * (.158f * sinf(f)) + vec3{0, .32f - .05f * sinf(f), 0};
      b.cyl(q, e, .004f, .004f, 4, false);
      q = e;
    }
  }
}
static void rodProp(MB &b, const Rod &r, int id, float turn, bool fine) {
  static const unsigned col[] = {0x24282a, 0x5a1f1a, 0x1f3a2c, 0x24304a, 0x6a4a24};
  b.st = S(0x3a2e24, M_RUBBER, .85f);
  b.cyl(r.g - r.d * BUTT, r.g + r.d * .24f, .0145f, .013f, fine ? 7 : 4);
  b.st = S(col[(unsigned)id % 5], M_PLAIN, .35f);
  const int N = fine ? 7 : 4;
  vec3 p = r.at(.20f);
  for (int i = 1; i <= N; i++) {
    const float s = lerp(.20f, ROD, (float)i / N), f = (float)i / N;
    const vec3 q = r.at(s);
    b.cyl(p, q, lerp(.0095f, .0032f, f - 1.f / N), lerp(.0095f, .0032f, f), fine ? 6 : 3, false);
    p = q;
  }
  const vec3 sd = norm(cross(r.d, vec3{0, 1, 0})), N_ = cross(sd, r.d), c = r.g + r.d * .11f - N_ * .085f;
  b.st = S(0x9aa0a4, M_METAL, .3f, 0, .8f);
  b.cyl(r.g + r.d * .11f - N_ * .01f, c, .008f, .008f, 4, false);
  b.cyl(c - r.d * .035f, c + r.d * .040f, .032f, .026f, fine ? 9 : 5);
  if (fine) {
    const vec3 h = c - sd * .040f, e = h + (r.d * cosf(turn) + N_ * sinf(turn)) * .045f;
    b.cyl(c, h, .005f, .005f, 4, false);
    b.cyl(h, e, .004f, .004f, 4, false);
    b.cyl(e, e - sd * .035f, .009f, .009f, 5);
  }
}
static void anglerProp(MB &b, const NpcS &n, const Look &L, const Skel &k, const Snap &s, bool fine) {
  const float rest = smooth(0, 1, -n.b), away = smooth(1.15f, 1.75f, n.clap);
  const vec3 F = yawDir(n.yaw);
  Rod r = rodOf(n, L);
  r.g = lerp(k.j[J_HAR], r.g, smooth(0, .5f, rest));
  rodProp(b, r, n.id, s.t * 9 * (n.talk > .1f), fine);
  if (!(n.item & FI_PACKED)) {
    const vec3 a = r.tip(), c = n.pet;
    const float D = len(c - a), sag = (1 - sat(n.b * 1.6f)) * std::min(.10f * D, .55f) * smooth(.3f, 2, D);
    b.st = S(0xc4ccd0, M_PLAIN, .35f);
    const int N = fine ? 7 : 3;
    vec3 p = a;
    for (int i = 1; i <= N; i++) {
      const float t = (float)i / N;
      const vec3 q = lerp(a, c, t) - vec3{0, sag * 4 * t * (1 - t), 0};
      b.cyl(p, q, fine ? .0022f : .0035f, fine ? .0022f : .0035f, 3, false);
      p = q;
    }
    if (n.item & FI_FISH)
      fishOn(b, c, s.t, F, fine);
    else {  // the float, red and white, and the hook under it
      const vec3 q = c + vec3{0, c.y < n.p.y - .4f ? .025f + .014f * sinf(s.t * 1.9f + n.id) : 0, 0};
      b.st = S(0xb82a20, M_PLAIN, .3f);
      b.ball(q + vec3{0, .012f, 0}, {.030f, .034f, .030f}, fine ? 8 : 5, 4);
      b.st = S(0xe8e4da, M_PLAIN, .3f);
      b.ball(q - vec3{0, .014f, 0}, {.027f, .030f, .027f}, fine ? 8 : 5, 4);
    }
  }
  const vec3 hand = k.j[J_HAL] - vec3{0, .40f, 0};
  bucket(b, lerp(bucketOf(n), hand, away), n.id, n.item & FI_CAUGHT, s.t, fine, F);
  if (away > .8f) {
    b.st = S(0xa8acb0, M_METAL, .3f, 0, .8f);
    for (float o : {-1.f, 1.f}) b.cyl(k.j[J_HAL], hand + vec3{0, .32f, 0} + F * (o * .155f), .004f, .004f, 4, false);
  }
}

// ---- chess -------------------------------------------------------------------
enum ChessBits { CH_PLY = 127, CH_GAME = 128, CH_BLACK = 512, CH_MODE = 1024 };  // two bits for the game, two for what they do: 0 play, 1 set up, 2 put away
// Three games that every player in the park knows by heart.
static const char *const CHESS_GAME[] = {
    "e2e4e7e5g1f3d7d6d2d4c8g4d4e5g4f3d1f3d6e5f1c4g8f6f3b3d8e7b1c3c7c6c1g5b7b5c3b5c6b5c4b5b8d7e1c1a8d8d1d7d8d7h1d1e7e6b5d7f6d7b3b8d7b8d1d8",
    "e2e4e7e5f2f4e5f4f1c4d8h4e1f1b7b5c4b5g8f6g1f3h4h6d2d3f6h5f3h4h6g5h4f5c7c6g2g4h5f6h1g1c6b5h2h4g5g6h4h5g6g5d1f3f6g8c1f4g5f6b1c3f8c5c3d5f6b2f4d6c5g1e4e5b2a1f1"
    "e2b8a6f5g7e8d8f3f6g8f6d6e7",
    "e2e4e7e5g1f3b8c6f1c4f8c5b2b4c5b4c2c3b4a5d2d4e5d4e1g1d4d3d1b3d8f6e4e5f6g6f1e1g8e7c1a3b7b5b3b5a8b8b5a4a5b6b1d2c8b7d2e4g6f5c4d3f5h5e4f6g7f6e5f6h8g8a1d1h5f3e1"
    "e7c6e7a4d7e8d7d3f5d7e8f5d7e8f8a3e7"};
static constexpr int CHESS_GAMES = 3;
static int chessPlies(int game) { return (int)strlen(CHESS_GAME[game]) / 4; }
struct Men {
  int8_t sq[64] = {}, lost[2][16] = {};  // sq: 1 pawn 2 knight 3 bishop 4 rook 5 queen 6 king, below 0 black; file + 8 * rank. lost: of white and of black
  int nl[2] = {0, 0};
};
static void chessMove(int game, int ply, int &from, int &to) {
  const char *m = CHESS_GAME[game] + ply * 4;
  from = m[0] - 'a' + 8 * (m[1] - '1');
  to = m[2] - 'a' + 8 * (m[3] - '1');
}
static Men menAfter(int game, int ply) {
  static const int8_t back[] = {4, 2, 3, 5, 6, 3, 2, 4};
  Men o;
  for (int f = 0; f < 8; f++) o.sq[f] = back[f], o.sq[f + 8] = 1, o.sq[f + 48] = -1, o.sq[f + 56] = (int8_t)-back[f];
  for (int i = 0, n = std::min(ply, chessPlies(game)); i < n; i++) {
    int a, c;
    chessMove(game, i, a, c);
    if (const int8_t x = o.sq[c]) {
      const int q = x < 0;
      if (o.nl[q] < 16) o.lost[q][o.nl[q]++] = x;
    }
    o.sq[c] = o.sq[a];
    o.sq[a] = 0;
    if (abs(o.sq[c]) == 6 && abs(c - a) == 2) {  // castles
      const int r = c > a ? a + 3 : a - 4, d = (a + c) / 2;
      o.sq[d] = o.sq[r];
      o.sq[r] = 0;
    }
  }
  return o;
}
struct ChessAt {  // the board as one player sees it
  int game, ply, mode, len_;
  bool black;
  float u;
  vec3 c, F, Rt;  // F: away from white
  vec3 square(int q) const { return c + F * ((q / 8 - 3.5f) * .1f) + Rt * ((q % 8 - 3.5f) * .1f); }
  vec3 tray(bool blackMan, int i) const {  // what has been taken stands along the edge at the right hand of whoever took it
    const float o = blackMan ? 1.f : -1.f;
    return c + Rt * (o * .43f) + F * (o * (-.42f + .056f * i)) - vec3{0, .02f, 0};
  }
};
static ChessAt chessAt(const NpcS &n) {
  ChessAt o;
  o.ply = n.item & CH_PLY;
  o.game = std::min(n.item / CH_GAME & 3, CHESS_GAMES - 1);
  o.black = n.item & CH_BLACK;
  o.mode = n.item / CH_MODE & 3;
  o.len_ = chessPlies(o.game);
  o.u = sat(n.petPh - o.ply);
  o.c = n.pet;
  o.F = yawDir(n.yaw) * (o.black ? -1.f : 1.f);
  o.Rt = rightHand(o.F);
  return o;
}
// Where a man is while the move goes on: put down at .56, and then the one he takes is lifted off until .84.
static vec3 carried(vec3 a, vec3 c, float u, float u0, float u1) {
  const float t = smooth(u0, u1, u);
  return lerp(a, c, t) + vec3{0, .13f * smooth(0, .25f, t) * smooth(1, .75f, t), 0};
}
static void chessPose(const NpcS &n, const Look &L, const Snap &s, Skel &k, vec3 &lk, float w) {
  const float sc = L.scale, t = s.t;
  const ChessAt g = chessAt(n);
  const vec3 F = yawDir(n.yaw), Rt = rightHand(F), U{0, 1, 0};
  auto body = [&](vec3 q) { return n.p + (q - n.p) / sc; };
  const vec3 brd = body(n.pet);
  const float edge = dot(brd - n.p, F) - .46f / sc, top = brd.y - n.p.y - .02f, back = sat(n.petYaw), woe = sat(-n.petYaw), fid = sinf(t * .43f + n.id),
              gy = (W.ground(n.p.x + F.x * .34f, n.p.z + F.z * .34f, n.p.y - .05f).y - n.p.y) / sc;
  const bool dry = !(n.kit & KT_UMBRELLA);
  // his hand, when it is his move
  vec3 to;
  float hand = 0, both = 0;
  if (g.mode)
    both = smooth(0, .1f, g.u) * smooth(1, .9f, g.u);
  else if (g.ply < g.len_ && (g.ply & 1) == (int)g.black && g.u > 0) {
    int a, c;
    chessMove(g.game, g.ply, a, c);
    const Men m = menAfter(g.game, g.ply);
    const bool takes = m.sq[c] != 0;
    const vec3 lift{0, .125f, 0};
    to = body((g.u < .60f ? carried(g.square(a), g.square(c), g.u, .24f, .56f)
               : takes    ? carried(g.square(c), g.tray(!g.black, m.nl[!g.black]), g.u, .62f, .84f)
                          : g.square(c) + U * (.10f * smooth(.6f, .8f, g.u))) +
              lift);
    hand = smooth(0, .22f, g.u) * smooth(1, takes ? .86f : .72f, g.u);
  }
  const float base = lerp(lerp(.60f, .12f, back), .80f, woe) + .03f * fid;
  auto torso = [&](float f) {
    const float lean = base + std::min(f, 1.f) * std::max(.10f, 1.02f - base), up = clampf(f - 1, 0, 1), far_ = std::max(0.f, f - 2);  // the last bit for short arms and the far corner
    BodyIn b = stance(n, L, 0, .06f * fid * (1 - hand) - .22f * hand, .115f, lean, .02f * fid, {.03f + .30f * up + .22f * far_, .24f * up, 0});
    b.up = norm(U + F * (.62f * lean));
    return b;
  };
  float f = 0;
  if (hand > .01f) {
    auto near_ = [&](float m) { return len(to - shoulderAt(torso(m), 1)) <= .50f; };
    float lo = 0, hi = near_(2) ? 2 : 3;
    for (int i = 0; i < 9; i++) {
      const float m = (lo + hi) * .5f;
      (near_(m) ? hi : lo) = m;
    }
    f = hi * hand;
  }
  BodyIn b = torso(both > 0 ? .75f * both : f);
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, tuck = (n.id % 3 == q) * .14f;
    setFoot(b, q, n.p + F * (.33f - tuck) + Rt * (o * (.15f + .02f * (n.id % 2))) + U * gy, norm(F + Rt * (o * .25f)), tuck > 0 ? -.45f : 0);
    (q ? b.kneeR : b.kneeL) = norm(U + F * .5f + Rt * (o * .18f));
  }
  const vec3 sp = b.spine, nk = b.pelvis + sp * .36f + norm(sp + b.up * .5f) * .145f, hd = nk + norm(sp + U * .8f) * .14f, face = norm(brd - hd);
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f;
    const vec3 sh = shoulderAt(b, q), table = n.p + F * (edge + .05f) + Rt * (o * .13f) + U * (top + .035f), chin = hd + F * .085f - U * .095f + Rt * (o * .02f),
               crown = hd + Rt * (o * .105f) + U * .045f + F * .05f, fold = b.pelvis + sp * .27f + F * .20f - Rt * (o * .10f) - U * (q ? .02f : .06f),
               lap = b.pelvis + F * .30f + Rt * (o * .11f) + U * .10f;
    const bool chinned = (n.id % 2) == q;
    vec3 at = lerp(chinned ? chin : table, n.id % 3 ? fold : lap, smooth(.25f, 1, back)), pole = lerp(F * .7f - U * .8f + Rt * (o * .35f), Rt * (o * .8f) - U, back),
         pm = lerp(chinned ? -F * .05f + U * .03f : -U * .07f, -F * .05f - U * .04f, back);
    at = lerp(at, crown, smooth(.2f, 1, woe));
    pole = lerp(pole, F * .5f - U * .8f + Rt * (o * .6f), woe);
    if (woe > .5f) pm = Rt * (-o * .06f) - U * .03f;
    if (q && hand > 0) at = lerp(at, to, hand), pole = lerp(pole, Rt * .7f - U * .6f - F * .1f, hand), pm = lerp(pm, F * .02f - U * .085f, hand);
    if (both > 0) {
      const float a = t * 5.2f + q * 2.1f + n.id;
      const vec3 r = body(n.pet) - F * (.24f + .07f * sinf(a * .63f)) + Rt * (o * (.17f + .13f * sinf(a * .41f))) + U * (.10f + .045f * sinf(a));
      at = lerp(at, r, both), pole = lerp(pole, Rt * (o * .8f) - U * .6f, both), pm = lerp(pm, -U * .08f, both);
    }
    if (!q && !dry) at = b.pelvis + sp * .36f + F * .22f - Rt * .15f - U * .04f, pole = Rt * -.6f - U, pm = Rt * .09f;
    reachTo(b, q, within(sh, at), pole, 1, pm);
  }
  const float turned = std::max(smooth(.08f, .4f, fabsf(n.gaze)), back * .75f) * (1 - std::max(hand, both));
  b.look = norm(lerp(face, norm(lk + U * (.02f - .25f * woe)), turned));
  k = blendSkel(k, sized(solveBody(b), n.p, sc), w);
  lk = norm(lerp(lk, b.look, w));
}
static void man(MB &b, vec3 p, int kind, bool black, vec3 F, bool fine) {
  static const float H[] = {0, .062f, .082f, .092f, .072f, .112f, .125f}, B[] = {0, .026f, .029f, .029f, .031f, .033f, .034f};
  const float h = H[kind], r = B[kind];
  const vec3 U{0, 1, 0};
  b.st = S(black ? 0x2a201c : 0xd9c49a, M_PLAIN, .32f);
  if (!fine) {
    b.cyl(p, p + U * h, r, kind == 4 ? r * .8f : r * .35f, 4, kind == 4);
    return;
  }
  b.cyl(p, p + U * .010f, r, r * .92f, 9);
  b.cyl(p + U * .010f, p + U * (h * .72f), r * .72f, r * .42f, 9, false);
  switch (kind) {
    case 1:
      b.ball(p + U * (h - .012f), {.0165f, .0165f, .0165f}, 7, 5);
      break;
    case 2: {
      const vec3 a = p + U * (h * .62f);
      b.cyl(a - F * .006f, a + U * .030f - F * .002f, .016f, .013f, 6);
      b.cyl(a + U * .024f - F * .006f, a + U * .014f + F * .030f, .014f, .008f, 6);
      break;
    }
    case 3:
      b.ball(p + U * (h - .022f), {.016f, .024f, .016f}, 7, 5);
      break;
    case 4:
      b.cyl(p + U * (h * .72f), p + U * h, r * .70f, r * .78f, 9);
      break;
    default:
      b.cyl(p + U * (h * .72f), p + U * (h - .008f), r * .42f, r * .72f, 9);
      if (kind == 5)
        b.ball(p + U * h, {.009f, .009f, .009f}, 6, 4);
      else {
        b.box(p + U * (h + .008f), {.004f, .016f, .004f});
        b.box(p + U * (h + .012f), {.004f, .004f, .011f});
      }
  }
}
// Each player brings his own men.
static void chessProp(MB &b, const NpcS &n, bool fine) {
  const ChessAt g = chessAt(n);
  const Men m = menAfter(g.game, g.mode == 1 ? 0 : g.ply);
  const vec3 face = g.F * (g.black ? -1.f : 1.f);
  int a = -1, c = -1, shown = 0;
  if (!g.mode && g.ply < g.len_ && g.u > 0) chessMove(g.game, g.ply, a, c);
  const bool turn = (g.ply & 1) == (int)g.black, castles = a >= 0 && turn && abs(m.sq[a]) == 6 && abs(c - a) == 2;
  const int rook = castles ? c > a ? a + 3 : a - 4 : -1, rest = 16 - m.nl[g.black], limit = g.mode == 1 ? (int)(g.u * 17) : g.mode == 2 ? (int)((1 - g.u) * (rest + 1)) : 99;
  for (int q = 0; q < 64; q++) {
    const int x = m.sq[q];
    if (!x || (x < 0) != g.black || shown++ >= limit) continue;
    vec3 p = g.square(q);
    if (turn && q == a)
      p = carried(p, g.square(c), g.u, .24f, .56f);
    else if (!turn && q == c)
      p = carried(p, g.tray(g.black, m.nl[g.black]), g.u, .62f, .84f);
    else if (q == rook)
      p = carried(p, g.square((a + c) / 2), g.u, .60f, .80f);
    man(b, p, abs(x), g.black, face, fine);
  }
  if (g.mode != 2 || g.u < .5f)
    for (int i = 0; i < m.nl[g.black]; i++) man(b, g.tray(g.black, i), abs(m.lost[g.black][i]), g.black, face, fine);
}

// ---- pigeon feeding ----------------------------------------------------------
static void crumbsPose(const NpcS &n, const Look &L, const Snap &s, Skel &k, vec3 &lk, float w) {
  const float sc = L.scale, u = fmodf(n.petPh, 1.f), t = s.t;
  const vec3 F = yawDir(n.yaw), Rt = rightHand(F), U{0, 1, 0}, to = norm(flat(n.pet - n.p));
  const float dip = smooth(0, .16f, u) * smooth(.38f, .28f, u), wind = smooth(.28f, .42f, u) * smooth(.54f, .44f, u), fling = smooth(.45f, .56f, u) * smooth(1, .70f, u);
  vec3 *j = k.j;
  const vec3 bow = (F * (.085f + .03f * fling) - U * (.028f + .015f * fling) + Rt * (.012f * sinf(t * .5f + n.id))) * (w * sc);
  for (int q : {J_CHEST, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR}) j[q] += bow;
  for (int q : {J_NECK, J_HEAD}) j[q] += bow * 1.4f;
  const vec3 pv = j[J_PELVIS], bag = pv + (F * .29f - Rt * .07f + U * .125f) * sc, knee = pv + (F * .33f + Rt * .12f + U * .10f) * sc;
  auto reach = [&](int q, vec3 h, vec3 pole, vec3 palm) {
    const int a = q ? J_SHR : J_SHL, pm = q ? J_PMR : J_PML;
    const vec3 was = j[pm] - j[a + 2];
    vec3 e = within(j[a], lerp(j[a + 2], h, w), .53f * sc);
    j[a + 1] = ik2(j[a], e, UARM * sc, FARM * sc, pole);
    j[a + 2] = e;
    j[pm] = e + lerp(was, palm, w);
  };
  reach(0, bag - (Rt * .05f - U * .01f) * sc, -Rt * .8f - U * .6f, Rt * .085f);
  vec3 h = lerp(knee, bag + (U * .10f + Rt * .02f) * sc, dip);
  h = lerp(h, j[J_SHR] + (Rt * .10f - F * .02f - U * .40f) * sc, wind);
  h = lerp(h, j[J_SHR] + (to * .44f + Rt * .06f - U * .17f) * sc, fling);
  reach(1, h, Rt * .8f - U * .7f, lerp(vec3{0, -.075f, 0}, U * .05f + to * .05f, fling));
  lk = norm(lerp(lk, norm(lerp(norm(n.pet - j[J_HEAD]), norm(bag - j[J_HEAD]), dip * .8f)), w * (1 - smooth(.3f, .8f, fabsf(n.gaze)))));
}
static void crumbsProp(MB &b, const NpcS &n, const Skel &k, bool fine) {
  if (n.phone < .4f) return;
  const vec3 F = yawDir(n.yaw), Rt = rightHand(F), p = k.j[J_HAL] + Rt * .045f - vec3{0, .055f, 0};
  b.st = S(0x9a7850, M_PLAIN, .95f);
  Ring r[] = {{p, F * .052f, Rt * .040f, rgb(0x9c7a4e), M_PLAIN, .95f}, {p + vec3{0, .075f, 0}, F * .062f, Rt * .048f, rgb(0xae8a5c), M_PLAIN, .95f},
              {p + vec3{0, .165f, 0}, F * .054f, Rt * .043f, rgb(0xc09c6c), M_PLAIN, .95f}};
  b.loft(r, 3, fine ? 7 : 4);
}

// ---- stretching --------------------------------------------------------------
static constexpr float STRETCH_EACH = 5.2f;
static constexpr int STRETCHES = 5;
static void stretchPose(const NpcS &n, const Look &L, const Snap &s, Skel &k, vec3 &lk, float w) {
  static const PoseKey HAM = {{0, -.13f, .905f, .22f, .72f, 0, .06f, .10f, .33f, 0, .10f, .42f, -.10f, 0, .12f, 0, .16f, -.50f, -.10f, .20f, -.50f, -.12f, -.75f}},
                       CALF = {{0, .05f, .800f, .16f, .10f, 0, .05f, 0, .44f, 0, .10f, 0, -.52f, 0, .12f, -.10f, .30f, -.38f, -.12f, .30f, -.38f, -.10f, -.10f}},
                       QUAD = {{0, .02f, .948f, .03f, .02f, .05f, 0, -.05f, .03f, 0, .05f, 0, -.24f, .47f, .09f, -1.25f, .16f, -.18f, .36f, .06f, -.50f, .06f, -.03f}},
                       TWIST = {{0, 0, .935f, 0, .04f, 0, 0, 0, .02f, 0, .17f, 0, -.02f, 0, .17f, 0, .30f, -.10f, -.02f, .30f, -.10f, -.02f, .02f}};
  const float a = std::max(0.f, n.a), u = fmodf(a, STRETCH_EACH), e = smooth(0, 1.0f, u) * smooth(STRETCH_EACH, STRETCH_EACH - .9f, u), bob = sinf(s.t * 3.1f + n.id);
  const int kind = ((int)(a / STRETCH_EACH) + (int)(n.b + .5f)) % STRETCHES;
  const vec3 F = yawDir(n.yaw), Rt = rightHand(F), U{0, 1, 0};
  PoseKey key = PO_STAND;
  if (kind == 0)
    key = keyAt(CL_STRETCH, clampf(u / STRETCH_EACH * 3.2f, 0, 3.2f));
  else {
    PoseKey to = kind == 1 ? QUAD : kind == 2 ? HAM : kind == 3 ? CALF : TWIST;
    if (kind == 2) to.v[KP_BEND] += .035f * bob;
    if (kind == 3) to.v[KP_Y] += .012f * bob;
    if (kind == 4) to.v[KP_STW] = .75f * sinf((u - .6f) * 2.5f), to.v[KP_HTW] = to.v[KP_STW] * .22f;
    key = mixKey(PO_STAND, to, e);
  }
  BodyIn b = poseBody(n.p, n.yaw, key, L);
  if (kind == 1) {  // the heel in the right hand
    b.toeR = b.anR + norm(F * -.30f + U * .95f) * .15f;
    b.upR = norm(lerp(U, -F, e));
    b.kneeR = norm(F * .5f - U * .9f);
    if (e > .05f) reachTo(b, 1, within(shoulderAt(b, 1), b.toeR - U * .03f), Rt * .5f - F, e, F * .07f);
  }
  if (kind == 2 || kind == 3)
    for (int q = 0; q < 2; q++) reachTo(b, q, within(shoulderAt(b, q), kind == 2 ? b.anL + U * .20f + F * .05f + Rt * (q ? .05f : -.05f) : b.anL + F * .02f + U * .46f + Rt * (q ? .06f : -.05f)), Rt * (q ? .9f : -.9f) - F * .3f, e, kind == 2 ? -F * .06f : -U * .06f);
  k = blendSkel(k, planted(n, L, b, 0), w);
  lk = norm(lerp(lk, b.look, w * .8f));
}

// ---- tai chi -----------------------------------------------------------------
// One round of the form, in metres from where he began and out of the direction he began in. Between two keys only one foot moves.
struct TaiKey {
  float t, px, pz, h, turn, lx, lz, la, rx, rz, ra, l[3], r[3];
};  // weight forward and to the right, height of the hips, turn of the chest; left and right foot: forward, right, how far turned out (to the right); hands from below
    // the hips, along the chest: forward, up, right
static const TaiKey TAI[] = {
    {0, 0, 0, .945f, 0, 0, -.09f, -.12f, 0, .09f, .12f, {.07f, .80f, -.24f}, {.07f, .80f, .24f}},
    {2.6f, 0, .02f, .925f, 0, 0, -.21f, -.06f, 0, .09f, .12f, {.09f, .80f, -.25f}, {.09f, .80f, .25f}},                       // steps apart
    {5.8f, 0, -.05f, .915f, 0, 0, -.21f, -.06f, 0, .13f, .12f, {.50f, 1.33f, -.19f}, {.50f, 1.33f, .19f}},                    // the arms float up
    {8.6f, 0, -.04f, .845f, 0, 0, -.21f, -.06f, 0, .13f, .12f, {.36f, .95f, -.18f}, {.36f, .95f, .18f}},                      // and press down
    {11.6f, 0, .09f, .850f, .42f, .04f, -.10f, -.06f, 0, .13f, .45f, {.27f, .90f, .06f}, {.31f, 1.27f, .02f}},                // holds a ball
    {15.4f, .33f, -.10f, .820f, -.20f, .56f, -.18f, -.10f, 0, .13f, .55f, {.51f, 1.32f, -.06f}, {.08f, .84f, .30f}},          // parts the horse's mane
    {18.2f, .30f, -.09f, .850f, -.55f, .56f, -.18f, -.45f, .40f, .04f, .10f, {.30f, 1.27f, -.02f}, {.27f, .90f, -.08f}},      // a ball on the other side
    {22.0f, .84f, .10f, .820f, .20f, .56f, -.18f, -.55f, 1.06f, .19f, .10f, {.08f, .84f, -.30f}, {.51f, 1.32f, .06f}},        // and again
    {25.4f, .94f, .15f, .880f, .10f, 1.12f, -.05f, -.05f, 1.06f, .19f, .35f, {.10f, .84f, -.28f}, {.20f, 1.66f, .27f}},       // the crane spreads its wings
    {29.0f, .58f, -.12f, .835f, -.40f, .46f, -.20f, -.45f, 1.06f, .19f, .10f, {.04f, 1.02f, -.26f}, {.54f, 1.33f, .02f}},     // steps back, the palm pushes
    {32.6f, .10f, .11f, .835f, .40f, .46f, -.20f, -.10f, -.04f, .20f, .45f, {.54f, 1.33f, -.02f}, {.04f, 1.02f, .26f}},       // and with the other
    {35.6f, -.02f, .13f, .840f, .55f, 0, -.22f, -.08f, -.04f, .20f, .20f, {.30f, .93f, .04f}, {.36f, 1.38f, .12f}},           // hands like clouds
    {37.4f, 0, 0, .830f, .05f, 0, -.22f, -.08f, -.04f, .20f, .12f, {.33f, 1.12f, -.06f}, {.33f, 1.14f, .22f}},
    {39.2f, .01f, -.12f, .840f, -.55f, 0, -.22f, -.20f, -.04f, .20f, .10f, {.36f, 1.38f, -.12f}, {.30f, .93f, -.04f}},
    {41.0f, 0, 0, .830f, -.05f, 0, -.22f, -.12f, -.04f, .20f, .12f, {.33f, 1.14f, -.22f}, {.33f, 1.12f, .06f}},
    {42.8f, -.02f, .12f, .840f, .55f, 0, -.22f, -.08f, -.04f, .20f, .20f, {.30f, .93f, .04f}, {.36f, 1.38f, .12f}},
    {45.8f, 0, 0, .850f, 0, 0, -.22f, -.08f, 0, .20f, .10f, {.33f, 1.25f, .05f}, {.37f, 1.22f, -.05f}},                       // crosses the wrists
    {49.2f, 0, .06f, .915f, 0, 0, -.22f, -.08f, 0, .20f, .10f, {.30f, 1.00f, -.17f}, {.30f, 1.00f, .17f}},
    {52.0f, 0, .02f, .945f, 0, 0, -.02f, -.12f, 0, .20f, .12f, {.07f, .80f, -.24f}, {.07f, .80f, .24f}},                      // and closes
    {54.0f, 0, 0, .945f, 0, 0, -.09f, -.12f, 0, .09f, .12f, {.07f, .80f, -.24f}, {.07f, .80f, .24f}}};
static constexpr int TAI_N = sizeof TAI / sizeof TAI[0];
static constexpr float TAI_TIME = 54;
struct TaiNow {
  TaiKey k;
  float liftL, liftR;
};
// The leader is a breath ahead; the others follow with their eyes on him.
static float taiLag(int id) { return .10f + .07f * (id * 5 % 6); }
static TaiNow taiAt(float t) {
  t -= TAI_TIME * floorf(t / TAI_TIME);
  int i = 1;
  while (i < TAI_N - 1 && TAI[i].t < t) i++;
  const TaiKey &a = TAI[i - 1], &b = TAI[i], &z = TAI[i > 1 ? i - 2 : TAI_N - 2], &y = TAI[i + 1 < TAI_N ? i + 1 : 1];
  const float h = b.t - a.t, u = (t - a.t) / h, u2 = u * u, u3 = u2 * u, hz = i > 1 ? a.t - z.t : TAI[TAI_N - 1].t - TAI[TAI_N - 2].t, hy = i + 1 < TAI_N ? y.t - b.t : TAI[1].t;
  TaiNow o;
  constexpr int N = sizeof(TaiKey) / sizeof(float);
  const float *A = &a.t, *B = &b.t, *Z = &z.t, *Y = &y.t;
  float *O = &o.k.t;
  for (int k = 1; k < N; k++) {
    float ma = (B[k] - Z[k]) / (h + hz), mb = (Y[k] - A[k]) / (hy + h);
    if ((A[k] - Z[k]) * (B[k] - A[k]) <= 0) ma = 0;
    if ((B[k] - A[k]) * (Y[k] - B[k]) <= 0) mb = 0;
    O[k] = A[k] * (2 * u3 - 3 * u2 + 1) + ma * h * (u3 - 2 * u2 + u) + B[k] * (3 * u2 - 2 * u3) + mb * h * (u3 - u2);
  }
  o.k.t = t;
  // a foot moves while the weight is on the other, and is down before the weight comes over
  auto foot = [&](int k, float &lift) {
    const float d = sqrtf((B[k] - A[k]) * (B[k] - A[k]) + (B[k + 1] - A[k + 1]) * (B[k + 1] - A[k + 1])), s = smooth(.10f, .62f, u);
    for (int q = 0; q < 3; q++) O[k + q] = lerp(A[k + q], B[k + q], s);
    lift = sat(d / .10f) * (.045f + .05f * std::min(d, .7f)) * sinf(PI * s);
  };
  foot(5, o.liftL);
  foot(8, o.liftR);
  // and while a foot is in the air the hips wait over the other one
  if (o.liftL > 0) o.k.pz += sat(o.liftL / .05f) * .06f;
  if (o.liftR > 0) o.k.pz -= sat(o.liftR / .05f) * .06f;
  return o;
}
// How far somebody of this size has gone from where he began, along the way he faces.
static vec3 taiOff(float t, float yaw, float scale) {
  const TaiNow o = taiAt(t);
  const vec3 F = yawDir(yaw);
  return (F * o.k.px + rightHand(F) * o.k.pz) * scale;
}
static BodyIn taiBody(const NpcS &n, const Look &L, float t) {
  const TaiNow o = taiAt(t);
  const TaiKey &q = o.k;
  const float deep = .62f + .13f * (n.id % 4);  // some sink lower than others
  const vec3 F = yawDir(n.yaw), Rt = rightHand(F), U{0, 1, 0}, at = n.p - F * q.px - Rt * q.pz;
  BodyIn b = stance(n, L, q.turn * .55f, q.turn, lerp(.945f, q.h, deep), .045f, 0);
  setFoot(b, 0, at + F * q.lx + Rt * q.lz, yawDir(n.yaw + q.la), o.liftL > .004f ? -.25f * sat(o.liftL / .05f) : 0, o.liftL);
  setFoot(b, 1, at + F * q.rx + Rt * q.rz, yawDir(n.yaw + q.ra), o.liftR > .004f ? -.25f * sat(o.liftR / .05f) : 0, o.liftR);
  const vec3 C = yawDir(n.yaw + q.turn), Cr = rightHand(C);
  vec3 lead;
  for (int s = 0; s < 2; s++) {
    const float *h = s ? q.r : q.l, sg = s ? 1.f : -1.f;
    const vec3 p = n.p + C * h[0] + Cr * h[2] + U * (h[1] - (.945f - lerp(.945f, q.h, deep)) * .5f);
    const float push = smooth(.38f, .52f, h[0]) * smooth(1.12f, 1.26f, h[1]), high = smooth(1.45f, 1.6f, h[1]), still = smooth(.20f, .10f, h[0]);
    vec3 pm = norm(-U * (1 - push) * (1 - high) + C * (push + .9f * high) + Cr * (-sg * (.25f + .8f * still))) * .068f;
    reachTo(b, s, within(shoulderAt(b, s), p, .52f), Cr * (sg * .75f) - U * .65f - C * .15f, 1, pm);
    lead += (p - n.p - U) * (.3f + h[0] + std::max(0.f, h[1] - 1.1f));
  }
  b.look = norm(C + norm(flat(lead) + C * .4f) * .7f - U * .06f);
  return b;
}
static void taichiPose(const NpcS &n, const Look &L, const Snap &s, Skel &k, vec3 &lk, float w) {
  const BodyIn b = taiBody(n, L, s.t - taiLag(n.id));
  k = blendSkel(k, planted(n, L, b, 0), w);
  lk = norm(lerp(lk, b.look, w));
}

// ---- all of them -------------------------------------------------------------
static bool pastimePose(const NpcS &n, const Look &L, const Snap &s, Skel &k, vec3 &lk, float w) {
  switch (n.hold) {
    case HD_ROD:
      anglerPose(n, L, s, k, lk, w);
      return true;
    case HD_CHESS:
      if (n.pose == PK_SIT) chessPose(n, L, s, k, lk, w);
      return true;
    case HD_CRUMBS:
      if (n.pose == PK_SIT) crumbsPose(n, L, s, k, lk, w);
      return true;
    case HD_STRETCH:
      stretchPose(n, L, s, k, lk, w);
      return true;
    case HD_TAICHI:
      taichiPose(n, L, s, k, lk, w);
      return true;
    default:
      return false;
  }
}
static void pastimeProp(MB &b, const NpcS &n, const Look &L, const Skel &k, const Snap &s, bool fine) {
  if (n.pose != PK_NONE && n.pose != PK_SIT) return;
  if (n.hold == HD_ROD)
    anglerProp(b, n, L, k, s, fine);
  else if (n.hold == HD_CHESS)
    chessProp(b, n, fine);
  else if (n.hold == HD_CRUMBS)
    crumbsProp(b, n, k, fine);
}
// What somebody has dropped or left standing when he ran. a: seconds since.
static void leftProp(MB &b, const NpcS &n, const Snap &s, bool fine) {
  if (n.hold == HD_CHESS) {
    chessProp(b, n, fine);
    return;
  }
  if (n.hold != HD_ROD) return;
  const vec3 F = yawDir(n.yaw), Rt = rightHand(F), U{0, 1, 0};
  const float f = smooth(0, .45f, n.a);
  Rod r;
  r.d = norm(lerp(norm(F * .8f + U * .6f), norm(-Rt + F * .06f + U * .004f), f));
  r.g = n.p + Rt * .30f - F * .02f + U * lerp(1.0f, .03f, f * f);
  r.pull = U;
  rodProp(b, r, n.kit, 0, fine);
  bucket(b, bucketOf(n), n.kit, n.item & FI_CAUGHT, s.t, fine, F);
}
