// Skaters who are not the player, drawn from the snapshot alone. What NpcS holds of one of them, besides who he is:
//   item      SKB_ bits: that he has a board, which deck, how he stands on it, and the trick that is going on
//   pet       the board, where its wheels touch; petYaw: which way his left foot points along it
//   petPh     tricks done so far, the fraction is the one going on
// and with PK_SKATE, while he stands on it:
//   yaw       which way his body faces: at a right angle to the board, his toes' side
//   a, b      x and z of the board's own up; react, talk: the same of the axis he balances around
//   phase     how far into a push, 0..1 and back again (SKB_BACK) for the next one
//   cheer     how far he leans into a turn, -1 left .. 1 right; clap: how low he crouches; phone: front wheels off the ground; gaze: his head, from the way he goes
// With HD_BOARD the board is on its way from where it lies into his hand, by NpcS::phone: his foot comes down on the tail, the nose jumps up, he catches it.
enum SkateBits { SKB_ON = 0x4000, SKB_DECK = 1, SKB_GOOFY = 8, SKB_TRICK = 16, SKB_BACK = 256 };  // three bits for the deck, four for the trick.
enum SkateTrick { TK_NONE, TK_MOUNT, TK_DISMOUNT, TK_STEPOFF, TK_OLLIE, TK_KICKFLIP, TK_HEELFLIP, TK_SHOVE };  // STEPOFF: jumps off and runs, p is him and no longer the board

static constexpr float RIDE_PUSH = .78f;  // seconds that a push takes
static vec3 deckSide(vec3 d) { return {-d.z, 0, d.x}; }
static vec3 boardHand(const vec3 *j, vec3 F, vec3 Rt, float sc) { return j[J_HIPR] + (Rt * .135f + F * .03f - vec3{0, .115f, 0}) * sc; }
struct BoardUp {
  vec3 p, nose;
  quat q;
};
// The board on its way up, w 0 .. 1: f, u how it lies, F, Rt his front and right, hand where he holds it in the end. nose: what his hand goes for.
static BoardUp boardUp(vec3 pet, vec3 f, vec3 u, vec3 F, vec3 Rt, vec3 hand, float w) {
  const float a = 1.36f * smooth(.06f, .50f, w), m = smooth(.40f, 1, w);
  const vec3 ax = f * cosf(a) + u * sinf(a), top = u * cosf(a) - f * sinf(a), p = pet - f * .37f + u * (.03f * sinf(a)) + ax * .37f, e = norm(vec3{0, 1, 0} + F * .22f);
  BoardUp o;
  o.q = qlerp(qbasis(ax, top), qbasis(e, -Rt), m);  // nose up, wheels to the outside
  o.p = lerp(p, hand - e * .33f + Rt * (.035f + DECK_Y), m);
  o.nose = o.p + qrot(o.q, {.35f, DECK_Y, 0});
  return o;
}
static vec3 upOf(float x, float z) { return norm(vec3{x, sqrtf(std::max(.01f, 1 - x * x - z * z)), z}); }
struct RidePose {
  vec3 base, board, body, F;
  quat q, bq;  // base, q: what the feet stand on. board, bq: the board itself, which may be turning under them
  float u = 0, sg = 1, air = 0, flip = 0;
  int trick = 0;
};  // u: how far into the trick
static RidePose rideOf(const NpcS &n) {
  RidePose o;
  o.trick = n.item / SKB_TRICK & 15;
  o.u = clampf(n.petPh - floorf(n.petPh + 1e-4f), 0, 1);
  if (o.trick >= TK_OLLIE && o.u <= 0) o.trick = TK_NONE;
  o.sg = n.item & SKB_GOOFY ? -1.f : 1.f;
  const vec3 up = upOf(n.a, n.b), f = yawDir(n.petYaw);
  o.F = norm(f - vec3{0, dot(f, up) / std::max(up.y, .1f), 0});
  const bool air = o.trick >= TK_OLLIE;
  const float u = o.u, nose = .30f * sat(n.phone);
  float pit = nose;
  if (air) pit = (o.trick == TK_OLLIE ? .62f : .46f) * smooth(0, .10f, u) * smooth(.50f, .18f, u) - .09f * smooth(.50f, .68f, u) * smooth(.96f, .80f, u);
  o.air = air ? smooth(0, .10f, u) * smooth(1, .88f, u) : 0;
  o.q = qmul(qmul(qbasis(o.F, up), qaxis({0, 0, 1}, pit * o.sg)), qaxis({1, 0, 0}, air ? 0 : n.cheer * .13f * o.sg));
  o.base = n.pet;
  if (!air)
    o.base += up * (sinf(nose) * .215f);  // on the back wheels
  else if (u < .4f) {  // the tail snaps off the ground instead of sinking into it
    float low = 0;
    for (float x : {-1.f, 1.f})
      for (vec3 q : {vec3{x * .39f, DECK_Y + .035f, 0}, vec3{x * .215f, 0, 0}}) low = std::min(low, dot(qrot(o.q, q), up));
    o.base += up * std::max(0.f, -low - std::max(0.f, n.pet.y - W.ground(n.pet.x, n.pet.z, n.pet.y + .22f).y));
  }
  o.board = o.base;
  o.bq = o.q;
  if (o.trick >= TK_KICKFLIP) {
    const float a = sat((u - .10f) / .62f), e = lerp(a, smooth(0, 1, a), .5f);
    o.flip = a > 0 && a < 1 ? sinf(PI * a) : 0;
    const quat t = o.trick == TK_SHOVE ? qaxis({0, 1, 0}, -PI * e * o.sg) : qaxis({1, 0, 0}, TAU * e * (o.trick == TK_KICKFLIP ? -1.f : 1.f));
    const vec3 c{0, DECK_Y, 0};
    o.bq = qmul(o.q, t);
    o.board = o.base + qrot(o.q, c + vec3{0, -.07f * sinf(PI * a), 0}) - qrot(o.bq, c);
  }
  o.body = upOf(n.react, n.talk);
  return o;
}
static vec3 standBy(vec3 board, float petYaw) { return board - deckSide(yawDir(petYaw)) * .30f; }  // beside it, on his heels' side
static Skel riderSkel(const NpcS &n, const Look &L, const Snap &s) {
  RidePose o = rideOf(n);
  const float sg = o.sg, v = n.speed, u = o.u, t0 = s.t, low = sat(n.clap), lean = n.cheer * sg;
  const bool reg = sg > 0, onoff = o.trick == TK_MOUNT || o.trick == TK_DISMOUNT || o.trick == TK_STEPOFF;
  const int fr = reg ? P_LX : P_RX, bk = reg ? P_RX : P_LX, fa = reg ? P_ALX : P_ARX, ba = reg ? P_ARX : P_ALX;
  Pose t = restPose();
  auto set = [&](int foot, float x, float y, float z, float yaw, float pitch = 0, float rl = 0) {
    const float k[] = {x * sg, y, z, yaw * sg, pitch, rl * sg};
    for (int i = 0; i < 6; i++) t[foot + i] = k[i];
  };
  auto mix = [&](int foot, float w, float x, float y, float z, float yaw, float pitch = 0, float rl = 0) {
    const float k[] = {x * sg, y, z, yaw * sg, pitch, rl * sg};
    for (int i = 0; i < 6; i++) t[foot + i] = lerp(t[foot + i], k[i], w);
  };
  auto arm = [&](int a, float w, float fwd, float upw, float out) {
    t[a] = lerp(t[a], fwd * sg, w), t[a + 1] = lerp(t[a + 1], upw, w), t[a + 2] = lerp(t[a + 2], out, w);
  };
  auto to = [&](int k, float x, float w) { t[k] = lerp(t[k], x, w); };
  // rolling: never quite still, arms out in turns and on slopes, ready to pop when he is low
  const float fast = sat(v / 7), c = sat(fabsf(n.cheer)), live = sinf(t0 * 1.9f + n.id) + .6f * sinf(t0 * 3.1f + n.id * 2.3f), ready = smooth(.30f, .62f, low), up = sat(c * .8f + low * .5f + n.phone * .8f);
  set(fr, lerp(.20f, .09f, ready), 0, -.01f * ready, lerp(.50f, .40f, ready));
  set(bk, lerp(-.25f, -.315f, ready), 0, 0, .05f, -.10f * ready);
  t[P_CROUCH] = std::min(.90f, .13f + .06f * fast + .10f * c + .68f * low + .010f * live);
  t[P_BEND] = .18f + .12f * fast + (lean > 0 ? .10f : -.05f) * c + .46f * low;
  t[P_TWIST] = (lerp(.62f, .32f, ready) + .22f * lean + .03f * live) * sg;
  t[P_HIPTW] = .12f * sg;
  t[P_SHZ] = lean * .035f;
  t[P_SHX] = -.09f * n.phone * sg;
  arm(fa, 1, .17f + .16f * up + .02f * live, -.44f + .30f * up + .02f * live, .13f);
  arm(ba, 1, -.16f - .18f * up + .015f * live, -.45f + .33f * up - .02f * live, .07f);
  // a push: the back foot reaches forward, stays where it is on the ground while he rolls past it, and swings back up
  const float x = sat(n.item & SKB_BACK ? 1 - n.phase : n.phase);
  if (!onoff && o.trick < TK_OLLIE && x > 0 && x < 1) {
    const float a = x * RIDE_PUSH, c0 = .25f, c1 = c0 + std::min(.26f, .74f / std::max(v, .8f)), w = smooth(0, .16f, a) * smooth(RIDE_PUSH, RIDE_PUSH - .16f, a), gone = .36f - v * (c1 - c0);
    float fwd;
    if (a < c0) {
      const float q = smooth(.06f, c0, a);
      fwd = lerp(-.4f, 1, q);
      mix(bk, w, lerp(-.14f, .36f, q), lerp(-.01f, -DECK_Y, powf(q, 2.5f)), .20f, 1.36f, .16f * q);
    } else if (a < c1) {
      const float q = (a - c0) / (c1 - c0);
      fwd = 1 - 2 * q;
      set(bk, .36f - v * (a - c0), -DECK_Y, .20f, 1.36f, lerp(.16f, 0, sat(q * 4)) - .75f * powf(sat((q - .35f) / .65f), 1.5f));
    } else {
      const float q = smooth(c1, c1 + .13f, a), b = smooth(c1 + .05f, RIDE_PUSH - .06f, a);
      fwd = lerp(-1, 0, b);
      mix(bk, w, lerp(lerp(gone, gone - .12f, q), -.14f, b), lerp(lerp(-DECK_Y, .05f, q), 0.f, b), .20f * (1 - smooth(.7f, 1, b)), 1.30f, lerp(-1.0f, -.2f, b));
    }
    const float dn = smooth(c0 - .10f, c0, a) * smooth(c1 + .14f, c1, a);
    mix(fr, w, .17f, 0, -.01f, 1.12f);
    to(P_CROUCH, .20f + .10f * dn, w);
    to(P_BEND, .42f + .08f * dn, w);
    to(P_TWIST, (1.18f + .18f * fwd) * sg, w);
    to(P_HIPTW, (1.12f - .14f * fwd) * sg, w);
    to(P_SHX, .20f * sg, w);
    to(P_SHZ, .065f, w);
    arm(fa, w, .10f + .30f * fwd, -.42f + .05f * fabsf(fwd), -.12f);
    arm(ba, w, .10f - .30f * fwd, -.42f + .05f * fabsf(fwd), .17f);
  }
  if (o.trick >= TK_OLLIE) {  // the spring up, knees to the chest, legs out again for the ground
    const float pop = smooth(0, .07f, u) * smooth(.24f, .12f, u), tuck = smooth(.10f, .38f, u) * smooth(.94f, .66f, u), w = o.air, d = smooth(.06f, .30f, u), f = o.flip;
    to(P_CROUCH, lerp(lerp(.20f, .64f, tuck), .06f, pop), w);
    to(P_BEND, .22f + .36f * tuck, w);
    to(P_TWIST, .42f * sg, w);
    arm(fa, w, .31f, lerp(-.28f, -.10f, std::max(tuck, pop)), .20f);
    arm(ba, w, -.36f, lerp(-.24f, .06f, std::max(tuck, pop)), .0f);
    mix(fr, w, lerp(.09f, .24f, d), .012f * sinf(PI * d), 0, .40f, -.08f, .50f * sinf(PI * d) * (1 - f));
    mix(bk, w, lerp(-.315f, -.265f, d), 0, 0, .04f, -.45f * smooth(.24f, .06f, u));
    if (f > 0) {
      const float l = powf(f, .65f), a = sat((u - .10f) / .62f), kick = smooth(0, .22f, a) * smooth(.66f, .36f, a), side = o.trick == TK_KICKFLIP ? -.17f : o.trick == TK_HEELFLIP ? .20f : 0.f;
      t[fr + 1] = .20f * l;
      t[bk + 1] = .165f * l;
      t[fr + 2] = side * kick;
      t[fr] += .12f * kick * sg * (side != 0);
      t[fr + 4] += (side < 0 ? -.45f : .35f) * kick * (side != 0);
      if (o.trick == TK_SHOVE) t[bk + 2] = -.17f * kick, t[bk + 4] -= .3f * kick;
    }
  }
  vec3 base = o.base;
  if (o.trick == TK_STEPOFF) base = n.p;
  const float go = n.petYaw + (reg ? 0 : PI) + n.gaze;
  const vec3 look = yawDir(go) + vec3{0, -.16f - .25f * o.air, 0};
  Skel k = skaterSkel(t, base, o.q, o.body, look, base);
  const vec3 deck = base + qrot(o.q, {0, DECK_Y, 0});
  if (L.scale != 1)
    for (vec3 &j : k.j) j = deck + (j - deck) * L.scale;
  if (!onoff) return k;
  const float w = o.trick == TK_MOUNT ? u : 1 - u;
  const bool off = o.trick == TK_STEPOFF;
  Skel w_ = walkSkel(n.p, n.yaw, off ? n.phase : 0, off ? v : 0, 0, 0, false, L, n.id);
  k = blendSkel(w_, k, smooth(0, 1, w));
  for (vec3 &j : k.j) j.y += .05f * sinf(PI * w) * (off ? .4f : 1.f);
  return k;
}
