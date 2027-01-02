#include "game.h"

// The body posture of one kind of bike in the rider's frame: hips, how far the back leans forward (radians from upright), and which way the knees go.
struct Posture {
  vec3 hip;
  float back;
  vec3 knee;
  float look;
};
static Posture mixPose(const Posture &a, const Posture &b, float t) {
  return {lerp(a.hip, b.hip, t), lerp(a.back, b.back, t), lerp(a.knee, b.knee, t), lerp(a.look, b.look, t)};
}
static bool closedCab(int kind) { return kind == VK_TRUCK || kind == VK_BUS || kind == VK_VAN; }  // upright seats and flat, bus-like wheels
struct WheelPose {
  vec3 c, n;
  float r;
};  // steering wheel: middle, axis towards the driver, radius, in the body frame
// Hanging parts swing from how the car moves between two drawn snapshots, so replays need nothing extra. One per slot of the pool.
struct Hang {
  uint32_t gen = 0;
  float t = 0;
  vec3 p, v;
  float a[VP_LAMP_L] = {}, w[VP_LAMP_L] = {};  // a, w: angle and speed of every hinge
  static bool hatch(int k) { return k == VK_COMPACT || k == VK_SUV; }
  static float rest(int k, int i);
  void step(const VehS &o, float now);
  mat4 pose(const VehS &o, int i) const;
};
// How much a box hides what the live camera follows, 0..1: the lens is about to go inside it, or it stands across the line of sight. top: its height at x
template <class F>
static float inTheWay(vec3 p, quat q, vec3 mid, vec3 half, const View &v, bool line, F top) {
  const quat u = qconj(q);
  const vec3 e = qrot(u, v.eye - p) - mid;
  auto out = [&](vec3 a) {
    return std::max(std::max(fabsf(a.x) - half.x, fabsf(a.z) - half.z), a.y > 0 ? a.y - (top(clampf(a.x, -half.x, half.x)) - mid.y) : -a.y - half.y);
  };
  float w = smooth(.40f, .10f, out(e)), deep = 1;
  if (line)
    for (float h : {0.f, v.low}) {
      const vec3 k = qrot(u, v.keep - vec3{0, h, 0} - p) - mid;
      for (int i = 1; i < 24; i++) deep = std::min(deep, out(lerp(e, k, i / 26.f)));
      if (v.low <= 0) break;
    }
  return std::max(w, smooth(-.04f, .14f, -deep));
}

void HelmetArt::init() {
  for (int q = 0; q < 2; q++) {
    Mesh o;
    BikeKit k(&o, q ? 1 : 2);
    k.paint();
    k.m.st.rough = .15f;
    auto dome = [&](float u, float v) {
      float a = (u - .5f) * TAU * .998f, y = lerp(-.115f, .150f, v), fl = sqrtf(std::max(0.f, 1 - powf((y - .015f) / .137f, 2))),
            r = std::max(.004f, .130f * powf(fl, .8f));
      if (y < -.02f) r = std::max(r, lerp(.094f, .128f, sat((y + .115f) / .095f)));
      float c = cosf(a), chin = smooth(.55f, 1, c) * smooth(.02f, -.05f, y) * .026f;
      return vec3{(r * 1.10f + chin) * c + .004f, y + .015f, -r * .97f * sinf(a)};
    };
    k.skin(34, 20, dome, true);
    k.m.st = S(0x1a2026, M_PLAIN, .05f);
    k.skin(
        16, 8,
        [&](float u, float v) {
          vec3 p = dome(.5f + (u - .5f) * .52f, lerp(.36f, .72f, v));
          vec3 n = norm(vec3{p.x, 0, p.z});
          return p + n * .0045f;
        },
        false);
    if (!q) {
      k.dark();
      for (float z : {-1.f, 1.f}) k.m.cyl({.012f, .055f, z * .124f}, {.012f, .055f, z * .134f}, .017f, .015f, 12);
    }
    shell[q].upload(o);
  }
}
float Hang::rest(int k, int i) {
  return i == VP_HOOD                         ? .07f
         : i == VP_TRUNK                      ? (hatch(k)        ? .10f
                                                 : k == VK_TRUCK ? .05f
                                                 : k == VK_VAN   ? .45f
                                                                 : .62f)
         : i >= VP_DOOR_FL && i <= VP_DOOR_RR ? .34f
                                              : 0;
}
void Hang::step(const VehS &o, float now) {
  float dt = now - t;
  if (o.gen != gen || dt < 0 || dt > .3f || len(o.p - p) > 8) {
    gen = o.gen;
    t = now;
    p = o.p;
    v = {};
    for (int i = 0; i < VP_LAMP_L; i++) {
      a[i] = rest(o.kind, i);
      w[i] = 0;
    }
    return;
  }
  if (dt < 1e-4f) return;
  vec3 vn = lerp(v, (o.p - p) / dt, 1 - expf(-18 * dt)), ac = (vn - v) / dt;
  v = vn;
  p = o.p;
  t = now;
  if (!o.loose) return;
  float al = len(ac);
  if (al > 45) ac = ac * (45 / al);
  quat iq = qconj(o.q);
  ac = qrot(iq, ac);
  float s = qrot(iq, v).x, ss = s * fabsf(s);
  for (int n = 0; n < 3; n++)
    for (int i = VP_HOOD; i <= VP_DOOR_RR; i++) {  // pendulum with wind, springs and stops
      if (!(o.loose >> i & 1)) continue;
      float &x = a[i], &u = w[i], q = 0, lo = .03f, hi = 1.15f, c = cosf(x), z = sinf(x), h = dt / 3;
      if (i == VP_HOOD) {
        q = -11 * c - ac.y * c + .030f * ss * (.3f + z) + sinf(now * 37) * .10f * std::min(20.f, fabsf(s));
        lo = .06f;
        hi = 1.05f;
      } else if (i == VP_TRUNK && (hatch(o.kind) || o.kind == VK_TRUCK)) {
        q = -11 * z + 1.3f * ac.x * c - .006f * ss * z;
        if (o.kind == VK_TRUCK) hi = .22f;
      } else if (i == VP_TRUNK && o.kind == VK_VAN)
        q = (rest(o.kind, i) - x) * 2 + 1.2f * ac.x * c;
      else if (i == VP_TRUNK) {
        q = (.66f - x) * 16 - ac.y * c - .016f * ss * z;
        hi = 1.0f;
      } else {
        float sg = i & 1 ? 1.f : -1.f;
        q = (rest(o.kind, i) - x) * 2.5f - 1.4f * (ac.x * z + ac.z * sg * c) - .011f * ss * z;
      }
      u += (q - 1.7f * u) * h;
      x += u * h;
      if (x < lo) {
        x = lo;
        u *= -.35f;
      }
      if (x > hi) {
        x = hi;
        u *= -.35f;
      }
    }
  for (int i : {VP_BUMP_F, VP_BUMP_R}) a[i] = .02f * sinf(now * 31 + i) * sat(fabsf(s) / 9) * (o.loose >> i & 1);
}
// Where a hanging part sits, relative to the body.
mat4 Hang::pose(const VehS &o, int i) const {
  const int k = o.kind;
  vec3 h = carArt.pivot[k][i];
  quat r;
  if (i <= VP_BUMP_R) {
    vec3 m = carArt.mid[k][i], z = carArt.size[k][i];
    float sg = o.gen >> i & 1 ? 1.f : -1.f, dr = asinf(clampf((m.y - z.y - .03f) / (2 * z.z), 0, .4f));
    h = {m.x, m.y + z.y * .6f, -sg * z.z * .9f};
    r = qmul(qaxis({1, 0, 0}, sg * (dr + a[i])), qaxis({0, 1, 0}, (i ? .05f : -.05f) * sg));
  }  // one end down on the road
  else if (i == VP_HOOD)
    r = qaxis({0, 0, 1}, a[i]);
  else if (i == VP_TRUNK)
    r = k == VK_VAN ? qaxis({0, 1, 0}, -a[i]) : qaxis({0, 0, 1}, -a[i]);
  else if (i <= VP_DOOR_RR)
    r = qaxis({0, 1, 0}, i & 1 ? a[i] : -a[i]);
  else
    r = qaxis({1, .3f, .2f}, .22f);
  return mTrans(h) * mQuat(r) * mTrans(-h);
}
// Joints of someone riding o. effort 0..1 leans the rider into it: pedalling hard, tucking down.
static Skel bikeSkel(const VehS &o, const Look &L, float effort) {
  const int k = bikeIdx(o.kind);
  const bool bmx = k == 3;
  const BikeRig g(o);
  const float *e = o.ex, w = smooth(0, 1, e[BX_POSE]), crouch = e[BX_CROUCH], back = e[BX_BACK];
  const int z = o.pose;
  BodyIn b;
  BikeFrame R0{o.p, o.q};
  static const Posture SIT[] = {{{-.245f, .905f, 0}, .80f, {.95f, .30f, .42f}, -.05f},
                                {{-.345f, .770f, 0}, .10f, {.35f, .90f, .42f}, 0},
                                {{-.270f, .865f, 0}, .16f, {.80f, .60f, .20f}, 0},
                                {{-.225f, .765f, 0}, .50f, {.95f, .35f, .30f}, 0}},
                       UP[] = {{{-.200f, 1.060f, 0}, .82f, {.95f, .20f, .50f}, 0},
                               {{-.260f, .930f, 0}, .28f, {.6f, .70f, .50f}, 0},
                               {{-.180f, 1.020f, 0}, .40f, {.9f, .40f, .30f}, 0},
                               {{-.170f, .985f, 0}, .66f, {.95f, .25f, .42f}, 0}},
                       TUCK[] = {{{-.300f, .895f, 0}, 1.20f, {.95f, .20f, .30f}, .10f},
                                 {{-.340f, .770f, 0}, .34f, {.4f, .9f, .3f}, 0},
                                 {{-.300f, .865f, 0}, .52f, {.8f, .6f, .1f}, 0},
                                 {{-.200f, .960f, 0}, .95f, {.95f, .25f, .30f}, 0}};
  Posture P = mixPose(SIT[k], UP[k], sat(e[BX_RISE]));
  P = mixPose(P, TUCK[k], std::max(e[BX_TUCK], bmx ? effort * .3f : effort * .6f));
  P.hip.y -= crouch * (bmx ? .17f : .06f);
  P.hip.x -= crouch * .05f;
  P.back += crouch * (bmx ? .30f : .10f);
  if (back > 0)
    P = mixPose(P, bmx ? Posture{{-.50f, .86f, 0}, .62f, {.9f, .3f, .4f}, .05f} : Posture{P.hip + vec3{-.10f, .06f, 0}, P.back * .55f + .12f, P.knee, .1f},
                back);
  else {
    P.hip.x += -back * .10f;
    P.hip.y += -back * .10f;
    P.back += -back * .12f;
  }
  float lean = o.lean, side = sgn(lean) * std::min(fabsf(lean) / .9f, 1.f), hang = bmx ? .03f : k == 0 ? .13f : .05f;
  P.hip.z += side * hang;
  float roll = bmx ? -side * .18f : side * (k == 0 ? .28f : .08f);  // sports riders hang off the inside; on a BMX the bike leans under the body
  vec3 grip[2] = {g.grip(0), g.grip(1)}, foot[2] = {g.foot(0), g.foot(1)};
  bool onBar[2] = {true, true}, onPeg[2] = {true, true};
  float toeUp = 0;
  vec3 look{1, -.10f + P.look - .10f * P.back, -o.steer * .5f + side * .35f};
  look.z = o.steer * .55f + side * .30f;
  const float ped = bmx ? sinf(e[BX_CRANK]) * (1 - sat(e[BX_RISE])) * .015f : 0;
  P.hip.z += ped;
  auto at = [&](vec3 a) { return R0.at(a); };
  vec3 kneeL{P.knee.x, P.knee.y, -P.knee.z}, kneeR = P.knee, elbow{-.35f, -.55f, .75f};
  if (k == 1) elbow = {-.2f, -.75f, .5f};
  if (k == 2) elbow = {-.35f, -.8f, .45f};
  auto put = [&](int q, vec3 a) {
    foot[q] = lerp(foot[q], at(a), w);
    if (w > .3f) onPeg[q] = false;
  };
  auto hand = [&](int q, vec3 a, float t) {
    grip[q] = lerp(grip[q], at(a), t);
    if (t > .3f) onBar[q] = false;
  };
  float arch = sinf(std::min(1.f, w) * PI * .5f);
  switch (w > 0 ? z : z >= BZ_BARSPIN ? z : 0) {
    case BZ_SUPERMAN:
      P = mixPose(P, {{-.62f, 1.22f, 0}, 1.42f, {-.1f, -1, .1f}, .25f}, w);
      put(0, {-1.42f, 1.30f, -.12f});
      put(1, {-1.38f, 1.22f, .14f});
      toeUp = -1.2f * w;
      kneeL = lerp(kneeL, {0, -1, -.1f}, w);
      kneeR = lerp(kneeR, {0, -1, .1f}, w);
      break;
    case BZ_CANCAN:
      P = mixPose(P, {{-.22f, bmx ? 1.02f : 1.06f, .05f}, .42f, {.8f, .5f, .3f}, .1f}, w);
      put(0, {.18f, bmx ? .98f : 1.08f, .58f * arch + .05f});
      kneeL = lerp(kneeL, {.3f, 1, .2f}, w);
      toeUp = .4f * w;
      break;
    case BZ_NACNAC:
      P = mixPose(P, {{-.20f, 1.12f, -.06f}, .52f, {.8f, .5f, .3f}, .15f}, w);
      put(1, {-.86f, .98f, -.44f * arch});
      kneeR = lerp(kneeR, {-.4f, -.6f, .5f}, w);
      toeUp = -.6f * w;
      break;
    case BZ_NOHAND:
      P = mixPose(P, {{bmx ? -.26f : -.30f, bmx ? .96f : 1.0f, 0}, -.06f, {.9f, .3f, .15f}, .3f}, w);
      for (int q = 0; q < 2; q++) hand(q, {-.12f, 1.62f, q ? .74f : -.74f}, w);
      break;
    case BZ_NOFOOT:
      P = mixPose(P, {{-.20f, 1.04f, 0}, .50f, {.4f, .6f, .9f}, 0}, w);
      put(0, {-.05f, .62f, -.66f});
      put(1, {-.05f, .62f, .66f});
      kneeL = lerp(kneeL, {.5f, 1, -.4f}, w);
      kneeR = lerp(kneeR, {.5f, 1, .4f}, w);
      break;
    case BZ_HEEL:
      P = mixPose(P, {{-.30f, 1.16f, 0}, .25f, {.2f, .5f, 1}, .1f}, w);
      put(0, {.42f, 1.24f, -.10f});
      put(1, {.42f, 1.24f, .10f});
      kneeL = lerp(kneeL, {.2f, .6f, -1.2f}, w);
      kneeR = lerp(kneeR, {.2f, .6f, 1.2f}, w);
      toeUp = .7f * w;
      break;
    case BZ_CLIFF:
      P = mixPose(P, {{-.02f, 1.62f, 0}, -.10f, {1, .2f, .3f}, .5f}, w);
      put(0, {g.g->grip.x - .02f, g.g->grip.y - .05f, -.20f});
      put(1, {g.g->grip.x - .02f, g.g->grip.y - .05f, .20f});
      kneeL = lerp(kneeL, {1, .3f, -.3f}, w);
      kneeR = lerp(kneeR, {1, .3f, .3f}, w);
      for (int q = 0; q < 2; q++) hand(q, {-.10f, 2.62f, q ? .34f : -.34f}, w);
      break;
    case BZ_LAZY:
      P = mixPose(P, {{-.36f, .93f, 0}, -1.10f, {.4f, 1, .4f}, 1.1f}, w);
      put(0, {g.g->grip.x - .10f, g.g->grip.y - .02f, -.20f});
      put(1, {g.g->grip.x - .10f, g.g->grip.y - .02f, .20f});
      kneeL = lerp(kneeL, {0, 1, -.4f}, w);
      kneeR = lerp(kneeR, {0, 1, .4f}, w);
      for (int q = 0; q < 2; q++) hand(q, {-.86f, 1.30f, q ? .10f : -.10f}, w);
      break;
    case BZ_BARSPIN: {
      float t = e[BX_BARS] / TAU, u = t - floorf(t), a = smooth(0, .16f, u) * smooth(1, .86f, u);
      P.back -= .25f * a;
      for (int q = 0; q < 2; q++) hand(q, {.08f, 1.16f, q ? .36f : -.36f}, a);
      break;
    }
    case BZ_WHIP: {
      float t = e[BX_WHIP] / TAU, u = t - floorf(t), a = smooth(0, .14f, u) * smooth(1, .84f, u);
      P = mixPose(P, {{-.22f, 1.18f, 0}, .85f, {.9f, .7f, .4f}, 0}, a);
      vec3 l = at({-.16f, .86f, -.17f}), r = at({-.10f, .84f, .17f});
      foot[0] = lerp(R0.at(bmx ? qrot(qaxis({0, 0, 1}, -e[BX_CRANK]), {-g.g->crankR, 0, 0}) + g.g->bb + vec3{0, 0, -.135f} : vec3{}), l, a);
      foot[1] = lerp(R0.at(qrot(qaxis({0, 0, 1}, -e[BX_CRANK]), {g.g->crankR, 0, 0}) + g.g->bb + vec3{0, 0, .135f}), r, a);
      break;
    }
    default:
      break;
  }
  if (float t = sat(-e[BX_KICK]); t > 0) {
    vec3 f = o.p + qrot(o.q, {bmx ? .02f : -.06f, 0, bmx ? -.24f : -.36f});
    f.y = o.p.y + .01f;
    foot[0] = lerp(foot[0], f, t);
    if (t > .5f) onPeg[0] = false;
    P.hip.z -= .035f * t;
    P.back *= 1 - .35f * t;
    kneeL = lerp(kneeL, {.9f, .2f, -.35f}, t);
    if (k == 0) P.hip.x += .02f * t;
    if (bmx) {
      P.hip = lerp(P.hip, {-.12f, .82f, -.05f}, t);
      P.back = lerp(P.back, .30f, t);
    }
  }
  vec3 up = R0.dir({0, 1, 0}), fw = R0.dir({1, 0, 0}), rt = R0.dir({0, 0, 1});
  auto dv = [&](vec3 a) { return fw * a.x + up * a.y + rt * a.z; };
  vec3 sp = norm(vec3{sinf(P.back), cosf(P.back), sinf(roll)});
  b.pelvis = at(P.hip);
  b.spine = dv(sp);
  b.up = norm(dv({sinf(P.back * .55f), cosf(P.back * .55f), roll * .5f}));
  b.hipR = b.shR = rt;
  b.shR = norm(rt + fw * (-o.steer * .30f - (z == BZ_XUP ? w * .35f : 0)));
  b.look = norm(dv(look));
  if (L.fem) b.shW = .165f;
  b.kneeL = dv(kneeL);
  b.kneeR = dv(kneeR);
  b.elbL = dv({elbow.x, elbow.y, -elbow.z});
  b.elbR = dv(elbow);
  for (int q = 0; q < 2; q++) {
    float s = q ? 1.f : -1.f;
    const BikeFrame &ff = onPeg[q] ? g.body : R0;
    vec3 fu = ff.dir({0, 1, 0}), fx_ = ff.dir({1, 0, 0}), fz = ff.dir({0, 0, 1});
    float ta = onPeg[q] ? (k == 0 ? -.40f : k == 1 ? .55f : bmx ? -.10f - .20f * sinf(e[BX_CRANK] + (q ? 0 : PI)) * (1 - sat(e[BX_RISE])) : 0) : toeUp;
    if (!q && e[BX_KICK] < -.5f) ta = 0;
    vec3 d = fx_ * cosf(ta) + fu * sinf(ta), u = fu * cosf(ta) - fx_ * sinf(ta);
    d = norm(d + fz * (s * .14f));
    vec3 an = foot[q] - d * (k == 1 && onPeg[q] ? .02f : .075f) + u * (ANKLE + .012f);
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = u;
    const BikeFrame &hf = onBar[q] ? g.bars : R0;
    vec3 pal = onBar[q] ? norm(hf.dir({k == 1 ? .35f : .30f, -.95f, 0})) : norm(hf.dir({.1f, .2f, s}));
    (q ? b.pmR : b.pmL) = onBar[q] ? pal * .125f : pal * .08f;
    (q ? b.haR : b.haL) = grip[q] - (onBar[q] ? pal * .055f : vec3{}) - (onBar[q] ? hf.dir({.035f, 0, 0}) : vec3{});
  }
  return solveBody(b);
}
// Where people sit in a car. seat 0 drives; 1 is beside the driver, 2 and 3 behind, and buses go on row by row.
static vec3 carSeat(const VehSpec &s, int seat) {
  vec3 a = s.seat;
  if (seat == 1)
    a.z = -a.z;
  else if (seat > 1) {
    a.x -= s.half.x > 5 ? .95f * (seat / 2) + .5f : s.half.x > 3.9f ? 2.6f : .88f;
    a.z = seat & 1 ? -a.z : a.z;
    a.y += .02f;
  }
  return a;
}
static WheelPose steeringWheel(int kind) {
  const VehSpec &s = VEH[kind];
  bool up = closedCab(kind);
  return {s.seat + vec3{up ? .40f : .46f, up ? .30f : .34f, 0}, norm(up ? vec3{-.62f, .78f, 0} : vec3{-.92f, .39f, 0}),
          kind == VK_BUS || kind == VK_TRUCK ? .235f : .185f};
}
Skel carSkel(const VehS &o, const Look &L, float effort, int seat) {
  const VehSpec &s = VEH[o.kind];
  BikeFrame R{o.p, o.q};
  BodyIn b;
  const bool cab = closedCab(o.kind), low = s.seat.y < .50f;
  vec3 h = carSeat(s, seat);
  float back = cab ? .02f : low ? -.38f : -.24f;
  if (seat > 1) back = -.18f;
  back += effort * .10f;
  vec3 fw = R.dir({1, 0, 0}), up = R.dir({0, 1, 0}), rt = R.dir({0, 0, 1});
  auto dv = [&](vec3 a) { return fw * a.x + up * a.y + rt * a.z; };
  b.pelvis = R.at(h + vec3{0, .09f, 0});
  b.spine = norm(dv({sinf(back), cosf(back), clampf(o.steer, -.5f, .5f) * .12f}));
  b.up = up;
  b.hipR = b.shR = rt;
  b.look = norm(dv({1, -.06f, seat ? .15f * sinf(gTime * .3f + (float)o.gen) : o.steer * .8f}));
  if (L.fem) b.shW = .165f;
  if (low || (!cab && L.scale > 1)) b.spine = norm(b.spine - fw * .05f);
  float gas = seat ? 0 : sat(o.rpm / 6000), reach = cab ? .42f : seat > 1 ? .44f : .60f, floor_ = h.y - (cab ? .36f : low ? .16f : .25f);
  for (int q = 0; q < 2; q++) {
    float z = q ? 1.f : -1.f;
    vec3 a = h + vec3{reach + (q ? .02f * gas : -.05f), 0, z * .12f};
    a.y = floor_ + ANKLE;
    (q ? b.anR : b.anL) = R.at(a);
    float t = seat > 1 || cab ? .1f : .5f - (q ? gas * .2f : 0);
    (q ? b.toeR : b.toeL) = R.at(a) + dv({cosf(t) * .15f, sinf(t) * .15f, z * .02f});
    (q ? b.upR : b.upL) = dv({-sinf(t), cosf(t), 0});
    (q ? b.kneeR : b.kneeL) = dv({.35f, 1, z * .18f});
    (q ? b.elbR : b.elbL) = dv({-.3f, -.8f, z * .6f});
  }
  if (seat == 0) {
    WheelPose w = steeringWheel(o.kind);
    vec3 u = norm(projPlane({0, 1, 0}, w.n)), r{0, 0, 1};
    float turn = clampf(o.steer * 2.4f, -1.35f, 1.35f);
    for (int q = 0; q < 2; q++) {
      float a = (q ? .95f : -.95f) + turn * .75f;
      vec3 d = u * cosf(a) + r * sinf(a), p = w.c + d * w.r;
      (q ? b.haR : b.haL) = R.at(p + d * .045f + w.n * .015f);
      (q ? b.pmR : b.pmL) = R.dir(norm(d * -1.f - w.n * .35f)) * .122f;
    }
  } else
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      (q ? b.haR : b.haL) = R.at(h + vec3{.30f, .20f, z * .11f});
      (q ? b.pmR : b.pmL) = dv({.02f, -1, z * -.1f}) * .07f;
    }
  Skel k = solveBody(b);
  if (seat >= 0 && seat < 2 && (o.dead >> seat & 1)) {
    const quat iq = qconj(o.q);
    for (auto &j : k.j) j = qrot(iq, j - o.p);
    applyDeadPose(k, o, seat);
    for (auto &j : k.j) j = o.p + qrot(o.q, j);
  }
  return k;
}
// Who is at the controls of a vehicle: the same person for as long as it exists.
Look driverLook(const VehS &o) {
  Rng r((int)(o.gen * 7919u % 1000003u));
  Look l = randomLook(r);
  if (o.driver == DR_COP) {
    l.topT = 2;
    l.top = rgb(0x16203a);
    l.top2 = rgb(0x24365c);
    l.pants = rgb(0x141a2c);
    l.shoeT = 2;
    l.shoe = rgb(0x141416);
    l.hatT = 2;
    l.hat = rgb(0x121a30);
    l.bag = 0;
  }
  if (l.topT == 3 && VEH[o.kind].cls != VC_CAR) l.topT = 2;
  l.hold = 0;
  l.skirt = false;
  if (l.bag == 2 || l.bag == 3) l.bag = 0;
  if (o.kind == VK_BMX) {
    l.bag = 4;
    l.bagC = rgb(r.chance(.5f) ? 0xd8a01c : 0xc8361e);
    if (l.topT > 2) l.topT = 1;
    l.hatT = r.chance(.6f) ? 2 : 1;
  }
  if (o.kind == VK_SPORTBIKE || o.kind == VK_CHOPPER) {
    l.topT = 2;
    l.open = false;
    l.top = o.kind == VK_CHOPPER ? rgb(0x1c1a1a) : o.col * .55f + vec3{.05f, .05f, .05f};
    l.top2 = rgb(0x26262a);
    l.bag = 0;
    l.shoeT = 2;
    l.shoe = rgb(0x17171a);
    l.phones = false;
  }
  return l;
}
// Draws everybody on two wheels except the player. b is the frame's dynamic mesh.
void drawRiders(MB &b, const Snap &s, const View &v) {
  vec3 f = norm(v.at - v.eye);
  for (int i = 0; i < VEH_MAX; i++) {
    const VehS &o = s.veh_[i];
    if (o.kind < 0 || o.driver < 0 || i == s.veh || VEH[o.kind].cls == VC_CAR) continue;
    vec3 d = o.p - v.eye;
    float L = len(d);
    if (L > 110 * std::min(2.f, 1.05f / v.fov) || (L > 5 && dot(d, f) < -2)) continue;
    bool lid = o.kind != VK_BMX;
    Look l = driverLook(o);
    Skel k = riderSkel(o, l, lid ? 0 : .5f);
    if (lid) {
      l.hatT = 0;
      l.hairT = 3;
    }
    drawPerson(b, k, l, lodFor(L));
    if (lid && !(o.gen % 5 == 0 && o.kind == VK_CHOPPER))
      drawHelmet(k, o.kind == VK_SCOOTER ? rgb(o.gen & 1 ? 0xeeeae0 : 0xc8362a) : o.kind == VK_CHOPPER ? rgb(0x18181a) : o.col, L > 14);
  }
}
// The helicopter, whoever flies it. turn: angle of the rotor; spin: 0 standing .. 1 at full speed; law: lettering and searchlight of the police.
void drawHeli(vec3 p, quat q, vec4 tint, float turn, float spin, float D, bool burnt, bool law) {
  const auto &g = carArt.lod[VK_HELI][D < 70 ? 0 : 1];
  const auto &h = carArt.husk[VK_HELI];
  const mat4 X = mTrans(p) * mQuat(q);
  auto part = [&](int i, const mat4 &x) { R.inst(burnt && h.part[i].n ? &h.part[i] : &g.part[i], x, tint); };
  R.inst(burnt ? &h.body : &g.body, X, tint);
  part(VP_BUMP_R, X);
  if (!burnt && D < 180) part(law ? VP_DOOR_RR : VP_DOOR_RL, X);
  const mat4 big = X * mTrans(HELI_MAST) * mQuat(qaxis({0, 1, 0}, fmodf(turn, TAU))), tail = X * mTrans(HELI_TAIL) * mQuat(qaxis({0, 0, 1}, fmodf(turn * 5, TAU)));
  part(VP_BUMP_F, big);
  part(VP_TRUNK, big);
  if (spin > .45f) part(VP_HOOD, big);
  part(spin > .45f ? VP_DOOR_FR : VP_DOOR_FL, tail);
}
void Garage::draw(const Snap &s, const View &vw) {
  static Hang hang[VEH_MAX + 1];
  const CarArt &A = carArt;
  const vec3 look = norm(vw.at - vw.eye);
  const float zoom = tanf(vw.fov * .5f) / .55f, night = gEnv.night();
  static const mat4 I;
  const std::vector<VehS> &more = farTraffic(s, vw);
  static std::vector<std::pair<float, int>> near;
  near.resize(VEH_MAX + more.size());
  int n = 0;
  for (int i = 0; i < VEH_MAX; i++)
    if (s.veh_[i].kind >= 0) {
      float d = len(s.veh_[i].p - vw.eye);
      if (d < 420) near[n++] = {d, i};
    }
  for (size_t i = 0; i < more.size(); i++) near[n++] = {len(more[i].p - vw.eye), VEH_MAX + (int)i};
  std::sort(near.begin(), near.begin() + n);
  int beams = 0, crews = 0, flashes = 0;
  static Mesh crew;
  crew.clear();
  MB cm(&crew);
  auto lampDot = [&](vec3 p, vec3 c, float r, float e) {
    if (r <= 1e-4f) return;
    vec3 d = p - vw.eye;
    float l = len(d);
    if (l < 1e-3f) return;
    p -= d * (std::min(.5f, r) / l);
    vec3 ax = fabsf(d.y) < l * .98f ? vec3{0, 1, 0} : vec3{1, 0, 0};
    vec3 s = norm(cross(d, ax)) * r, u = norm(cross(s, d)) * r;
    cm.st = S(c, M_GLOW, .5f, e);
    cm.quad(p - u, p + s, p + u, p - s);
  };
  for (int e = 0; e < n; e++) {
    const int at = near[e].second;
    const VehS &o = at < VEH_MAX ? s.veh_[at] : more[at - VEH_MAX];
    const float D = near[e].first, Z = D * zoom;
    const int k = o.kind;
    const VehSpec &sp = VEH[k];
    fx.under(o, D);
    R.thin = vw.live && D < 16 && at != s.veh ? (int)(3 * inTheWay(
                                                              o.p, o.q, {0, sp.cy, 0}, sp.half, vw, s.mode != PM_ENTER,
                                                              [&](float x) { return sp.cls == VC_CAR ? bodyTop(k, x) : sp.cy + sp.half.y; }) +
                                                      .5f)
                                              : 0;
    if (sp.cls == VC_AIRCRAFT) {
      R.thin = 0;
      const bool burnt = o.burn > .85f && A.husk[k].body.n;
      const auto &g = A.lod[k][D < 70 ? 0 : 1];
      const auto &h = A.husk[k];
      const mat4 model = mTrans(o.p) * mQuat(o.q);
      if (k == VK_HELI) {
        drawHeli(o.p, o.q, {o.col.x, o.col.y, o.col.z, 1}, o.spinF, o.burn > .85f ? 0 : sat(o.rpm / 6000), D, burnt, false);
        if (!burnt && o.rpm > 1200) {
          if (fmodf(s.t + (o.gen & 7) * .13f, 1.1f) < .10f) R.inst(&A.lit[k][LT_RED], model);
          if (night > .15f && D < 200) R.light(o.p + qrot(o.q, {3.05f, .45f, 0}), vec3{1, .96f, .86f} * (night * 9), 46, norm(qrot(o.q, {1, -.75f, 0})), .93f);
        }
        continue;
      }
      auto part = [&](int i, const mat4 &x) { R.inst(burnt && h.part[i].n ? &h.part[i] : &g.part[i], x); };
      R.inst(burnt ? &h.body : &g.body, model);
      if (k != VK_VIPER || o.ex[0] < .5f) part(VP_BUMP_R, model);
      const bool running = o.engine && !burnt && (o.driver >= 0 || o.rpm > 1200);  // nobody on board: still turning after he has jumped out
      if (k != VK_VIPER) {
        const mat4 prop = model * mTrans({sp.half.x + .04f, sp.cy, 0}) * mQuat(qaxis({1, 0, 0}, fmodf(o.spinF, TAU)));
        part(VP_BUMP_F, prop);
        part(running ? VP_HOOD : VP_TRUNK, prop);
      } else if (running) {
        const float heat = lerp(.35f, 1.f, sat(o.thr));
        R.inst(&A.lit[k][LT_BRAKE], model, {heat, heat, heat, 2});
        if (night > .15f && D < 160) R.light(o.p + qrot(o.q, {-sp.half.x - .9f, sp.cy, 0}), vec3{1, .42f, .13f} * (night * heat * 2.4f), 7);
      }
      if (running && fmodf(s.t + (o.gen & 7) * .13f, 1.1f) < .10f) R.inst(&A.lit[k][LT_RED], model);
      continue;
    }
    if (sp.cls == VC_BOAT) {
      R.thin = 0;
      const auto &g = A.lod[k][D < 55 ? 0 : 1];
      mat4 model = mTrans(o.p) * mQuat(o.q);
      R.inst(&g.body, model);
      if (g.part[VP_BUMP_F].n) {
        const float sc = k == VK_SKIFF ? 1.05f : .95f;
        R.inst(&g.part[VP_BUMP_F], model * mTrans({-sp.half.x - .44f * sc, -.22f * sc, 0}) * mQuat(qaxis({1, 0, 0}, o.spinF)));
      }
      continue;
    }
    if (sp.cls != VC_CAR) {
      drawBike(o, vw, D);
      if (night > .15f && sp.cls == VC_MOTO && D > 22 && D < 360) {
        const vec3 toEye = norm(vw.eye - o.p), bfwd = qrot(o.q, {1, 0, 0});
        if (dot(o.p - vw.eye, look) > 0) {
          const float farK = smooth(22.f, 45.f, D) * smooth(370.f, 300.f, D);
          if (o.lights & VL_HEAD && !(o.broken & 1u << VP_LAMP_L)) {
            const float faceF = smooth(.02f, .28f, dot(bfwd, toEye));
            if (faceF > 0)
              lampDot(o.p + qrot(o.q, {sp.half.x + .06f, .82f, 0}), rgb(0xfff3dc), std::max(.07f, D * .0015f * zoom) * farK * (.55f + .45f * faceF), .70f * night);
          }
          if (o.lights & (VL_HEAD | VL_BRAKE)) {
            const float faceR = smooth(.02f, .28f, -dot(bfwd, toEye));
            const bool brk = (o.lights & VL_BRAKE) != 0;
            if (faceR > 0)
              lampDot(o.p + qrot(o.q, {-sp.half.x - .06f, .65f, 0}), rgb(brk ? 0xff2214 : 0xb81014),
                      std::max(.05f, D * (brk ? .0013f : .0010f) * zoom) * farK * (.55f + .45f * faceR), (brk ? .40f : .12f) * night);
          }
        }
      }
      continue;
    }
    Hang &hg = hang[std::min(at, VEH_MAX)];
    hg.step(o, s.t);
    const mat4 X = mTrans(o.p) * mQuat(o.q);
    const uint32_t id = (o.gen * 2654435761u) >> 8;
    const vec3 fwd = qrot(o.q, {1, 0, 0}), up = qrot(o.q, {0, 1, 0}), rt = qrot(o.q, {0, 0, 1});
    const bool ahead = dot(o.p - vw.eye, look) > -sp.half.x - 1;
    // colour: sun-faded, dusty or freshly washed, and black once it has burned
    float dirt = (id & 255) / 255.f;
    dirt *= dirt * (k == VK_LIMO || k == VK_SPORT || o.isPolice() ? .06f : .20f);
    float char_ = sat(o.burn * 1.4f);
    vec3 c = lerp(lerp(o.col, vec3{.36f, .33f, .28f}, dirt), vec3{.030f, .026f, .024f}, char_ * .94f);
    vec4 tint{c.x, c.y, c.z, 1};
    // lamps burn at any distance
    const bool on = fmodf(s.t * 1.45f + (id & 15) / 16.f, 1.f) < .5f;
    const int L = char_ > .85f ? o.lights & VL_FIRE : o.lights;
    const uint32_t gone = o.broken;
    auto lit = [&](int m, int def = -1) {
      if (A.lit[k][m].n) R.inst(&A.lit[k][m], X, {1, 1, 1, 0}, def);
    };
    const vec3 *dn = o.dent >= 0 ? gDents.d[o.dent].d : nullptr;
    const int l = Z < 30 ? 0 : 1, row = dn && Z < 140 ? R.defRow(sp.half, sp.cy, dn) : -1;
    const bool lampL = !(gone >> VP_LAMP_L & 1), lampR = !(gone >> VP_LAMP_R & 1), lid = !((gone | o.loose) >> VP_TRUNK & 1) || k == VK_TRUCK;
    if (L & VL_HEAD) {
      if (lampL) lit(LT_HEAD_L, row);
      if (lampR) lit(LT_HEAD_R, row);
      if (lid) lit(LT_TAIL, row);
      if (k == VK_BUS) lit(LT_ROOF, row);
    }
    if (L & VL_BRAKE && lid) lit(LT_BRAKE, row);
    if (L & VL_REVERSE && lid) lit(LT_REV, row);
    if (L & VL_LEFT && on && lampL) lit(LT_IND_L, row);
    if (L & VL_RIGHT && on && lampR) lit(LT_IND_R, row);
    if (L & VL_TAXI) lit(LT_ROOF, row);
    const float fl = fmodf(s.t * 2.1f + (id & 7) / 8.f, 1.f);
    const bool strobe = fmodf(fl * 6, 1.f) < .55f;
    if (L & VL_SIREN && strobe) lit(fl < .5f ? LT_RED : LT_BLUE, row);
    if (L & VL_SIREN && (k == VK_POLICE || vehMeta(k).hasSiren) && flashes < 5) {
      flashes++;
      if (strobe) {
        const bool beacon = k >= VK_EXT_FIRST && vehMeta(k).isBeacon;
        const vec3 scol = beacon ? vec3{1.f, .62f, .06f} : (fl < .5f ? vec3{1, .08f, .06f} : vec3{.10f, .22f, 1});
        R.light(o.p + up * (sp.cy * 2 + .35f) + rt * (beacon ? 0.f : (fl < .5f ? -.35f : .35f)), scol * lerp(1.2f, 5.f, night), 17);
      }
    }
    if (night > .15f && D < 220 && beams < 24 && L & VL_HEAD && (lampL || lampR)) {
      const vec3 beamMid = o.p + fwd * 14 - vw.eye;
      const float beamFwd = dot(beamMid, look);
      if (beamFwd > -22 && (D < 24 || beamFwd > len(beamMid) * .35f)) {
        const auto &f = A.info[k];
        vec3 dir = norm(fwd - up * .075f), col = vec3{1, .87f, .63f} * (night * 5.4f);
        if (beams < 4 && lampL && lampR)
          for (float q : {-1.f, 1.f}) R.light(o.p + qrot(o.q, vec3{f.head.x + .06f, f.head.y, f.head.z * q}), col * .62f, 34, norm(dir + rt * (q * .06f)), .90f);
        else
          R.light(o.p + qrot(o.q, vec3{f.head.x + .06f, f.head.y,
                                       lampL && lampR ? 0
                                       : lampL        ? -f.head.z
                                                      : f.head.z}),
                  col * (lampL && lampR ? 1 : .6f), 34, dir, .88f);
        if (beams < 14 && D < 140)
          R.light(o.p + qrot(o.q, vec3{f.tail.x - .25f, f.tail.y, 0}), vec3{1, .05f, .03f} * (night * (L & VL_BRAKE ? 1.7f : .5f)), L & VL_BRAKE ? 5.f : 3.2f);
        beams++;
      }
    }
    if (night > .15f && ahead && D > 22 && D < 390 && (L & (VL_HEAD | VL_BRAKE))) {
      const auto &f = A.info[k];
      const vec3 toEye = norm(vw.eye - o.p);
      const float farK = smooth(22.f, 45.f, D) * smooth(390.f, 320.f, D);
      if (L & VL_HEAD && (lampL || lampR)) {
        const float faceF = smooth(.02f, .28f, dot(fwd, toEye));
        if (faceF > 0) {
          const float r = std::max(.08f, D * .0016f * zoom) * farK * (.55f + .45f * faceF);
          if (lampL) lampDot(o.p + qrot(o.q, vec3{f.head.x + .08f, f.head.y, -f.head.z}), rgb(0xfff3dc), r, .75f * night);
          if (lampR) lampDot(o.p + qrot(o.q, vec3{f.head.x + .08f, f.head.y, f.head.z}), rgb(0xfff3dc), r, .75f * night);
        }
      }
      if (lid) {
        const float faceR = smooth(.02f, .28f, -dot(fwd, toEye));
        if (faceR > 0) {
          const bool brk = (L & VL_BRAKE) != 0;
          const float r = std::max(.06f, D * (brk ? .0014f : .0011f) * zoom) * farK * (.55f + .45f * faceR);
          const float tz = f.tail.z > .05f ? f.tail.z : sp.half.z * .72f;
          for (float q : {-1.f, 1.f})
            lampDot(o.p + qrot(o.q, vec3{f.tail.x - .08f, f.tail.y, tz * q}), rgb(brk ? 0xff2214 : 0xb81014), r, (brk ? .40f : .12f) * night);
        }
      }
    }
    if (L & VL_FIRE && D < 160)
      R.light(o.p + up * (sp.cy + .5f) + fwd * (sp.half.x * .4f), vec3{1, .42f, .10f} * (2.6f + .7f * sinf(s.t * 23 + id) + .5f * sinf(s.t * 37)), 13);
    if (k == VK_BUS && L & VL_HEAD && night > .15f && D < 110)
      for (float x : {-3.2f, 1.6f}) R.light(o.p + qrot(o.q, vec3{x, 2.35f, 0}), vec3{.86f, 1, .88f} * (night * 1.3f), 4.2f);
    if (char_ > .85f && Z < 90) {  // a wreck that has burned out
      for (int i = -1; i < VP_N; i++) {
        const GpuMesh &h = i < 0 ? A.husk[k].body : A.husk[k].part[i];
        if (h.n && (i < 0 || !(gone >> i & 1))) R.inst(&h, i >= 0 && o.loose >> i & 1 ? X * hg.pose(o, i) : X, {1, 1, 1, 0}, row);
      }
      if (A.husk[k].guts.n && gone & (1u << VP_HOOD | 1u << VP_TRUNK)) R.inst(&A.husk[k].guts, X, {1, 1, 1, 0}, row);
      for (int i = 0; i < 4; i++)
        if (sp.hasWheel(i) && !(gone >> (VP_WHEEL_FL + i) & 1))
          R.inst(&A.husk[k].wheel, X * mTrans(CarArt::hub(k, i, o.susp[i]) - vec3{0, sp.wheelR * .12f, 0}) *
                                       mQuat(qmul(qaxis({1, 0, 0}, i & 1 ? .08f : -.08f), i & 1 ? quat() : qaxis({0, 1, 0}, PI))));
      continue;
    }
    const int lv = id >> 4 & 3;
    const GpuMesh *sign = k == VK_VAN && ((id >> 9 & 3) == 0 || o.law) ? nullptr : A.livery[k][lv].n ? &A.livery[k][lv] : nullptr;
    if (k == VK_MUSCLE && (gone | o.loose) >> VP_HOOD & 1) sign = nullptr;
    if (sign && Z < 260) {
      vec3 sc = k == VK_MUSCLE ? lerp(lv ? vec3{.05f, .05f, .055f} : vec3{.85f, .85f, .83f}, {.03f, .026f, .024f}, char_) : c;
      if (k == VK_MUSCLE && lv == (o.col.x + o.col.y + o.col.z < 1.2f)) sc = vec3{.9f, .9f, .9f} - sc;
      R.inst(sign, X, {sc.x, sc.y, sc.z, 1}, row);
    }
    if (Z > 140) {
      R.inst(&A.far[k], X, tint);
      continue;
    }

    // body: whole, or piece by piece
    const uint32_t PARTS = 0xff | 1u << VP_LAMP_L | 1u << VP_LAMP_R, PANES = 15u << VP_GLASS_F;
    const CarArt::Lod &g = A.lod[k][l];
    const int odd = l == 0 && k <= VK_SUV && k != VK_CAB && !o.law && (id >> 12 & 31) == 0 ? VP_DOOR_FL + (id >> 17 & 3) : -1;
    const bool apart = (gone | o.loose) & PARTS || odd >= 0 || fabsf(o.door) > .01f;  // odd: one door from the scrapyard in another colour
    if (l && Z > 60 && !apart && !(gone >> VP_WHEEL_FL & 15)) {
      R.inst(&A.mids[k], X, tint, row);
      continue;
    }
    const bool rearInLid = Hang::hatch(k) || k == VK_VAN;
    const int swung = fabsf(o.door) > .01f ? (o.door > 0 ? VP_DOOR_FL : VP_DOOR_FR) : -1;
    auto place = [&](int i) {
      if (i == swung) {
        vec3 h = A.pivot[k][i];
        return X * mTrans(h) * mQuat(qaxis({0, 1, 0}, -1.12f * o.door)) * mTrans(-h);
      }
      return o.loose >> i & 1 ? X * hg.pose(o, i) : X;
    };
    if (!apart)
      R.inst(&g.whole, X, tint, row);
    else {
      R.inst(&g.body, X, tint, row);
      for (int i = 0; i < VP_N; i++)
        if (g.part[i].n && !(gone >> i & 1)) R.inst(&g.part[i], place(i), i == odd ? vec4{.23f, .22f, .21f, 1} : tint, row);
      if (l == 0 && A.guts[k].n && ((gone | o.loose) >> VP_HOOD & 1 || (gone | o.loose) >> VP_TRUNK & 1 || !lampL || !lampR)) R.inst(&A.guts[k], X, tint, row);
    }
    // glass: whole, cracked or knocked out; a door takes its window along
    if (!apart && !((gone | o.loose) & PANES && l == 0)) {
      if (g.glass.n) R.inst(&g.glass, X, {1, 1, 1, 0}, row);
    } else {
      for (int i : {VP_LAMP_L, VP_LAMP_R})
        if (g.pane[i].n && !(gone >> i & 1)) R.inst(&g.pane[i], place(i), {1, 1, 1, 0}, row);
      for (int i = 0; i < 8; i++) {
        const GpuMesh &pn = i < 4 ? g.pane[VP_GLASS_F + i] : g.dpane[i - 4];
        int bit = i < 4 ? VP_GLASS_F + i : i & 1 ? VP_GLASS_RT : VP_GLASS_L, host = i >= 4 ? VP_DOOR_FL + i - 4 : i == 1 && rearInLid ? (int)VP_TRUNK : -1;
        if (!pn.n || (host >= 0 && gone >> host & 1)) continue;
        mat4 Y = host >= 0 ? place(host) : X;
        bool out = gone >> bit & 1;
        if (l || !out) R.inst(&pn, Y, {1, 1, 1, 0}, row);
        if (l == 0 && (out || o.loose >> bit & 1)) R.inst(out ? &A.shard[k][i] : &A.crack[k][i], Y, {1, 1, 1, 0}, row);
      }
    }
    // wheels: suspension, steering, spin, and pushed askew by a bent body
    const int ws = id % A.wheels[k];
    const bool customRim = o.wheelStyle >= 0 && o.wheelStyle < WS_N && A.customWheel[o.wheelStyle][0].n > 0;
    mat4 wScale;
    if (customRim) {
      wScale.m[0] = sp.wheelR / CUSTOM_WHEEL_REF_R;
      wScale.m[5] = sp.wheelR / CUSTOM_WHEEL_REF_R;
      wScale.m[10] = sp.wheelW / CUSTOM_WHEEL_REF_W;
    }
    const float spd = len(hg.v);
    for (int i = 0; i < 4; i++) {
      if (!sp.hasWheel(i) || gone >> (VP_WHEEL_FL + i) & 1) continue;
      vec3 h = CarArt::hub(k, i, o.susp[i]);
      float camber = 0, toe = i < 2 ? -o.steer : 0;
      if (dn) {
        vec3 m = latticeAt(sp, dn, h), t = latticeAt(sp, dn, h + vec3{0, .25f, 0}), b = latticeAt(sp, dn, h - vec3{0, .25f, 0}),
             q = latticeAt(sp, dn, h + vec3{.3f, 0, 0});
        h.x += clampf(m.x * .8f, -.45f, .45f);
        h.z += clampf(m.z, -.24f, .24f) * .7f;
        camber = clampf((t.z - b.z) * 1.2f, -.35f, .35f);
        toe += clampf((m.z - q.z) * 1.5f, -.3f, .3f);
      }
      const int wlod = Z > 20 ? 1 : spd > 13 ? 2 : 0;
      const GpuMesh *wm = customRim ? &A.customWheel[o.wheelStyle][wlod] : &A.wheel[k][ws][wlod];
      const GpuMesh *wmMid = customRim ? &A.customWheel[o.wheelStyle][1] : &A.wheel[k][ws][1];
      if (i > 1 && (k == VK_TRUCK || k == VK_BUS) && Z < 60) {
        mat4 tw = X * mTrans(h + vec3{0, 0, (i & 1 ? -1.f : 1.f) * (sp.wheelW + .03f)}) * mQuat(qaxis({0, 0, 1}, -o.spinR));
        R.inst(wmMid, customRim ? tw * wScale : tw);  // twin tyres
      }
      if (o.loose >> (VP_WHEEL_FL + i) & 1) camber += .10f * sinf(i < 2 ? o.spinF : o.spinR) + (i & 1 ? .14f : -.14f);
      mat4 wmX = X * mTrans(h) *
                 mQuat(qmul(qmul(qaxis({0, 1, 0}, toe), qaxis({1, 0, 0}, camber)),
                            qmul(qaxis({0, 0, 1}, -(i < 2 ? o.spinF : o.spinR)), i & 1 ? quat() : qaxis({0, 1, 0}, PI))));
      R.inst(wm, customRim ? wmX * wScale : wmX);
    }
    if (l || !ahead) continue;
    const auto &f = A.info[k];
    auto in = [&](vec3 p) { return X * mTrans(dn ? p + latticeAt(sp, dn, p) : p); };  // things inside move with the shell around them
    if (Z < 32) {
      mat4 sc;
      sc.m[0] = sc.m[5] = sc.m[10] = f.helmR;
      R.inst(&A.helm, in(f.helm) * mQuat(qmul(qaxis({0, 0, 1}, -f.helmTilt), qaxis({1, 0, 0}, -o.steer * 3))) * sc);
    }
    if (Z < 36)
      for (int q = 0; q < 2; q++) {
        int on_ = f.plateOn[q];
        if (on_ >= 0 && gone >> on_ & 1) continue;
        if (!q && k != VK_BUS && (id >> 20 & 15) == 0) continue;
        mat4 P = f.plate[q];
        if (dn) P = mTrans(latticeAt(sp, dn, {P.m[12], P.m[13], P.m[14]})) * P;
        R.inst(&A.plate[isTaxiKind(k) ? 14 + (id & 1) : id % 14], (on_ >= 0 && o.loose >> on_ & 1 ? X * hg.pose(o, on_) : X) * P);
      }
    // people: posed and steering close by, frozen stand-ins farther off, fares and passengers in the back
    if (Z > 40) continue;
    if (const uint16_t taken = Occupants::seats(o)) {
      const bool me = o.driver == DR_PLAYER, out = o.dead & 1;
      const int who = out ? o.deadKind : o.driver;
      auto still = [&](vec3 p, int seat) {  // a stand-in, fallen in varied ways if shot
        if (!(o.dead >> seat & 1)) return in(p);
        const float side = (sp.seat.z <= 0 ? -1.f : 1.f) * (seat == 1 ? -1.f : 1.f);
        uint8_t pose = seat < 2 ? o.deadPose[seat] : (uint8_t)0;
        float u = 1.f;
        if (seat < 2 && (o.deadPose[seat] || o.deadT[seat])) {
          const float dur = pose == DP_DOOR_OUT ? .42f : pose == DP_WINDOW_OUT ? .36f : pose == DP_WHEEL ? .32f : .38f;
          const float t = sat((o.deadT[seat] / 255.f) / dur);
          u = t < 1.f ? sat(t * t * (2.2f - 1.2f * t)) : 1.f;
        }
        if (!pose) {
          static const uint8_t REAR[] = {DP_WINDOW, DP_BACK, DP_CONSOLE, DP_WHEEL};
          pose = REAR[(id ^ (uint32_t)(seat * 73)) & 3];
          if (seat > 0 && pose == DP_WHEEL) pose = DP_CONSOLE;
        }
        quat r;
        if (pose == DP_WHEEL)
          r = qaxis({0, 0, 1}, -.62f * u);
        else if (pose == DP_BACK)
          r = qmul(qaxis({0, 0, 1}, .22f * u), qaxis({1, 0, 0}, ((id + seat) & 1 ? .18f : -.18f) * u));
        else if (pose == DP_CONSOLE)
          r = qmul(qaxis({0, 0, 1}, -.26f * u), qaxis({1, 0, 0}, -side * .55f * u));
        else if (pose == DP_WINDOW_HANG || pose == DP_WINDOW_OUT || pose == DP_DOOR_OUT)
          r = qmul(qaxis({0, 0, 1}, -.20f * u), qaxis({1, 0, 0}, side * .64f * u));
        else
          r = qmul(qaxis({0, 0, 1}, -.32f * u), qaxis({1, 0, 0}, side * .38f * u));
        return in(p) * mQuat(r);
      };
      vec3 hd = o.p + qrot(o.q, sp.seat + vec3{0, .7f, 0});
      if (me && !(s.flags & SNF_HIDE)) {
      } else if (len(hd - vw.eye) < .5f) {
      } else if (!(taken & 1)) {
      } else if (me || (Z < 13 && crews < 3)) {
        crews++;
        const Look look = me ? skaterLook(s.outfit) : CarArt::crewLook(o.gen, who);
        const Skel sit = driverSkel(o);
        Expr face = me ? dexFace(s, sit, vw.eye) : Z < 7 && !out && faceSeen(sit, vw.eye) ? aliveFace(s.t, (int)o.gen) : Expr();
        if (out) face.lids = 1;
        drawPerson(cm, sit, look, me || Z < 7 ? 0 : 1, face);
      } else
        R.inst(&A.sitter[0][who == DR_COP ? CarArt::CREW - 1 : id % (CarArt::CREW - 1)], still({sp.seat.x, std::min(sp.seat.y, f.roofY - .71f), sp.seat.z}, 0));
      if (taken & 2) {
        if ((o.dead & 2) && Z < 13 && crews < 3) {
          crews++;
          const Look pLook = CarArt::crewLook(o.gen ^ 0x5a5a5a5au, who == DR_GANG ? DR_GANG : DR_COP);
          const Skel pSit = passengerSkel(o, pLook, 1);
          Expr pFace;
          pFace.lids = 1;
          drawPerson(cm, pSit, pLook, Z < 7 ? 0 : 1, pFace);
        } else
          R.inst(&A.sitter[1][who == DR_GANG ? (id >> 7) % (CarArt::CREW - 1) : CarArt::CREW - 1], still({sp.seat.x, sp.seat.y, -sp.seat.z}, 1));
      }
      if (taken & 4 && isTaxiKind(k)) R.inst(&A.sitter[1][(id >> 3) % (CarArt::CREW - 1)], still(Occupants::fareSeat(o), 2));
      if (k == VK_BUS)
        for (int q = 0; q < 14; q++)
          if (taken >> (q + 2) & 1) R.inst(&A.sitter[1][(id + q * 5) % (CarArt::CREW - 1)], still(Occupants::busSeat(q), q + 2));
    }
  }
  R.thin = 0;
  if (!crew.i.empty()) {
    carArt.crew.upload(crew, true);
    R.inst(&carArt.crew, I);
  }
  for (auto &d : s.deb) {  // pieces that have come off
    if (d.mesh < 0 || len(d.p - vw.eye) > 130) continue;
    mat4 X = mTrans(d.p) * mQuat(d.q);
    if (R.thin = 0; vw.live && len(d.p - vw.eye) < 16) {
      const GpuMesh *m = d.mesh < PR_COUNT                                                                   ? &W.propMesh[d.mesh]
                         : d.mesh >= Debris::DEB_CAR_BASE && isCarKind((d.mesh - Debris::DEB_CAR_BASE) / VP_N)
                             ? &A.lod[(d.mesh - Debris::DEB_CAR_BASE) / VP_N][0].part[(d.mesh - Debris::DEB_CAR_BASE) % VP_N]
                             : nullptr;
      if (m && m->n && len(m->h) > .35f) R.thin = (int)(3 * inTheWay(d.p, d.q, m->c, m->h, vw, true, [&](float) { return m->c.y + m->h.y; }) + .5f);
    }
    if (d.mesh < Debris::DEB_CAR_BASE) {
      if (d.mesh < PR_COUNT) R.inst(&W.propMesh[d.mesh], X);
      continue;
    }
    int k = (d.mesh - Debris::DEB_CAR_BASE) / VP_N, i = (d.mesh - Debris::DEB_CAR_BASE) % VP_N;
    if (!isCarKind(k)) continue;
    vec4 t{d.col.x, d.col.y, d.col.z, 1};
    const int row = d.dent >= 0 && len(d.p - vw.eye) < 45 ? R.defRow(VEH[k].half, VEH[k].cy, gDents.d[d.dent].d) : -1;
    if (i >= VP_WHEEL_FL && i <= VP_WHEEL_RR) {
      R.inst(&A.wheel[k][0][0], X * mTrans(CarArt::hub(k, i - VP_WHEEL_FL, SUSP_REST)) * mQuat(i & 1 ? quat() : qaxis({0, 1, 0}, PI)));
      continue;
    }
    if (A.lod[k][0].part[i].n) R.inst(&A.lod[k][0].part[i], X, t, row);
  }
  R.thin = 0;
}

// Joints of whoever drives or rides o; passengerSkel for anyone else on board.
Skel passengerSkel(const VehS &o, const Look &L, int seat) {
  if (VEH[o.kind].cls == VC_CAR) return carSkel(o, L, 0, seat);
  BikeFrame R{o.p, o.q};
  BodyIn b;
  int k = bikeIdx(o.kind);
  static const vec3 HIP[] = {{-.62f, 1.03f, 0}, {-.66f, .83f, 0}, {-.60f, .87f, 0}, {-.62f, .70f, 0}},
                    PEG[] = {{-.52f, .56f, .20f}, {-.36f, .36f, .24f}, {-.16f, .28f, .20f}, {-.46f, .28f, .17f}};
  vec3 h = HIP[k], fw = R.dir({1, 0, 0}), up = R.dir({0, 1, 0}), rt = R.dir({0, 0, 1});
  b.pelvis = R.at(h);
  b.spine = norm(up + fw * (k == 0 ? .45f : .18f));
  b.up = up;
  b.hipR = b.shR = rt;
  b.look = norm(fw + rt * .25f - up * .05f);
  if (L.fem) b.shW = .165f;
  for (int q = 0; q < 2; q++) {
    float z = q ? 1.f : -1.f;
    vec3 a = PEG[k];
    a.z *= z;
    vec3 an = R.at(a) + up * ANKLE - fw * .05f;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + fw * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = fw * .8f + up * .5f + rt * (z * .5f);
    (q ? b.elbR : b.elbL) = rt * z - up * .6f;
    (q ? b.haR : b.haL) = R.at({h.x + .42f, h.y + .20f, z * .13f});
    (q ? b.pmR : b.pmL) = rt * (z * -.07f) + fw * .04f;
  }
  return solveBody(b);  // arms round the rider's waist
}
Skel riderSkel(const VehS &o, const Look &L, float effort) { return isBikeKind(o.kind) ? bikeSkel(o, L, effort) : driverSkel(o); }
