#include "game.h"

const BikeTune BTUNE[4] = {{.98f, 7.5f, .50f, 8.8f, 1.45f, .74f, 2.4f, 5.4f, 9.0f, 14.5f},
                                  {.72f, 5.5f, .46f, 5.6f, 1.30f, .60f, 1.4f, 4.0f, 9.0f, 12.0f},
                                  {.78f, 8.0f, .62f, 3.8f, 1.35f, .66f, 1.9f, 4.8f, 8.0f, 11.5f},
                                  {.60f, 10.0f, .72f, 3.6f, 1.25f, .62f, 7.4f, 8.4f, 6.8f, 13.0f}};

struct WheelHit {
  float lift;
  vec3 n;
  int id, surf;
};                                                       // lift: how far the wheel has to rise to clear the ground, negative in the air
static WheelHit wheelProbe(vec3 hub, vec3 f, float R) {  // a wheel is round, so kerbs and stairs lift it before the axle gets there
  static const float A[] = {0, .45f, -.45f, .9f, -.9f, 1.25f, -1.25f};
  WheelHit o{-1e9f, {0, 1, 0}, -1, 0};
  for (float a : A) {
    vec3 p = hub + f * (R * sinf(a));
    Ground g = W.ground(p.x, p.z, hub.y + .04f);
    float l = g.y - (hub.y - R * cosf(a));
    if (l > o.lift) o = {l, g.n, g.id, g.surf};
  }
  return o;
}
static float bikeGrip(int surf) {
  float k = surf == SF_GRASS ? .62f : surf == SF_DIRT ? .72f : surf == SF_SAND ? .5f : surf == SF_METAL ? .85f : 1.f;
  return k * (1 - .28f * gEnv.wet * (surf == SF_WOOD ? 1.3f : 1));
}
static bool bikeNear(const Vehicle &c) { return len(c.p - hero.p) < 70; }  // close enough to hear and to see smoke
static void bikeSfx(const Vehicle &c, int s, float vol, float pitch = 1) { snd.at(s, c.p, vol, pitch); }
static float trackYaw(const Bike &b, vec3 v) { return len(flat(v)) > .6f ? atan2f(v.z, v.x) : b.yaw; }

// True when a change of speed this large takes the rider off. Whoever hits a bike only has to change its v; the next tick throws the rider and raises EV_BAIL.
static bool bikeThrows(const Vehicle &c, vec3 dv) { return len(dv) > (c.s().cls == VC_BICYCLE ? 3.2f : 4.5f); }
struct RailAt {
  int i;
  float s;
  vec3 p, d;
};                // a place on a rail: which one, how far along, where, and which way it runs
struct BikeSim {  // one tick of one bike
  Vehicle &c;
  Bike &b;
  const VehSpec &s;
  const BikeGeo &g;
  const BikeTune &t;
  const int k;
  const bool bmx, me;
  const float dt;
  float lost = 0;
  int over = -1;  // lost: speed that knocking things over cost this tick; over: the vehicle it hit hardest
  BikeSim(Vehicle &v, Bike &bb, float d)
      : c(v), b(bb), s(v.s()), g(BIKE[bikeIdx(v.kind)]), t(BTUNE[bikeIdx(v.kind)]), k(bikeIdx(v.kind)), bmx(k == 3), me(v.driver == DR_PLAYER), dt(d) {}
  bool hit(int key) const { return me && gBikeIn.id == c.id && gBikeIn.in.hit[key]; }
  bool down(int key) const { return me && gBikeIn.id == c.id && gBikeIn.in.down[key]; }
  vec3 F() const { return yawDir(b.yaw); }
  vec3 Rt() const { return {-sinf(b.yaw), 0, cosf(b.yaw)}; }
  float L() const { return s.axF - s.axR; }
  quat rot(float roll) const { return qmul(qmul(qaxis({0, 1, 0}, -b.yaw), qaxis({0, 0, 1}, b.th)), qaxis({1, 0, 0}, roll)); }
  void pose() {
    quat q = rot(b.ln + b.bank);
    b.blend = std::min(1.f, b.blend + dt * 4.5f);
    c.q = b.blend < 1 ? qlerp(b.q0, q, smooth(0, 1, b.blend)) : q;
  }
  void ease() {
    b.q0 = c.q;
    b.blend = 0;
  }

  // ---- the rider comes off ----
  void thrown(float mag, const char *why, vec3 kick, vec3 spin) {
    if (c.driver >= 0) {
      gEvents.push(EV_BAIL, c.p + vec3{0, .8f, 0}, mag, c.id, c.driver);
      if (me) bikeBail(why);
      if (dot(b.fling, b.fling) == 0) b.fling = c.v;
    }
    c.driver = DR_NONE;
    c.in = VehCtl();
    b.mode = BM_TUMBLE;
    b.sleep = 0;
    b.man = 0;
    b.vert = false;
    b.rail = -1;
    c.v += kick;
    c.w = spin;
    for (float &e : b.ex) e = 0;
    b.pose = 0;
    b.crank = 0;
    c.health = std::max(.05f, c.health - mag * .012f);
    bikeSfx(c, mag > 7 ? SX_CRASH : SX_BAIL, sat(mag / 14) * .7f + .25f);
    if (mag > 9 && k == 0) c.broken |= 1u << VP_LAMP_L;
  }
  void fall(float mag, const char *why) {
    vec3 f = F(), r = Rt();
    float sd = b.ln != 0 ? sgn(b.ln) : 1;
    thrown(mag, why, {0, .8f, 0}, f * (sd * 3.2f) + r * (sgn(b.thV) * std::min(3.f, fabsf(b.thV))) + vec3{0, -b.yawV * .4f, 0});
  }

  // Pushes the bike out of walls and other vehicles. Returns the speed it met them with, and the way out in n.
  float walls(vec3 &n, bool &jam) {
    float worst = 0;
    int met = 0;
    over = -1;
    vec3 f = F() * cosf(b.th);
    const float rad = bmx ? .22f : .28f, step = b.mode == BM_AIR ? .40f : bmx ? .24f : .37f;
    n = {0, 0, 0};
    vec3 vel = c.v;
    if (b.mode == BM_AIR && (fabsf(cosf(b.th)) < .5f || b.vert)) f = f * .3f;
    for (float x : {s.axF + s.wheelR - rad, 0.f, s.axR - s.wheelR + rad}) {
      vec3 q = c.p + f * x, q0 = q, w;
      q.y = c.p.y + x * sinf(b.th);
      if (b.mode == BM_AIR)
        q.y = std::max(q.y, c.p.y - .3f);
      else if (x != 0)
        for (float y = c.p.y, u = .16f;; u += .16f) {
          u = std::min(u, fabsf(x));
          Ground gr = W.ground(c.p.x + f.x * sgn(x) * u, c.p.z + f.z * sgn(x) * u, y + step);
          y = std::max(y - .16f, gr.y);
          if (u >= fabsf(x)) {
            q.y = std::max(q.y, y);
            break;
          }
        }  // stairs are climbed one at a time
      vec3 q1 = q;
      int who = -1;
      if (b.mode != BM_QUARTER && W.collide(q, rad, step, 1.35f, w, -1, &who)) {
        float vn = -dot(vel, w);
        int pi = W.sol[who].prop;
        if (pi >= 0 && gives(W.props[pi].kind, vn, s.mass)) {
          topple(pi, q + w * -rad + vec3{0, .5f, 0}, w, vn, vel, c.driver);
          float m = PROPS[W.props[pi].kind].mass;
          lost += vn * m / (m + s.mass);
        } else {
          vec3 d = flat(q - q1);
          c.p += d;
          if (vn > worst) {
            worst = vn;
            over = -1;
          }
          n += w;
          met++;
        }
      }
      for (auto &o : cars.v) {
        if (!o.on || o.id == c.id || fabsf(o.p.x - q0.x) > 7 || fabsf(o.p.z - q0.z) > 7) continue;
        const VehSpec &e = o.s();
        vec3 l = o.local(c.p + f * x + vec3{0, .4f, 0});
        if (l.y > e.cy + e.half.y * (o.s().cls == VC_CAR ? .85f : 1.f) || l.y < -1) continue;
        float dx = e.half.x + rad - fabsf(l.x), dz = e.half.z + rad - fabsf(l.z);
        if (dx <= 0 || dz <= 0) continue;
        vec3 w2 = dx < dz ? o.dir({sgn(l.x), 0, 0}) : o.dir({0, 0, sgn(l.z)});
        c.p += flat(w2) * std::min(dx, dz);
        float vn = -dot(vel - o.v, w2);
        if (vn > 0) {
          if (vn > worst) {
            worst = vn;
            over = o.id;
          }
          if (vn > 3 && c.driver >= 0) gEvents.push(EV_CRASH, q0, vn, o.id, c.driver);
          if (vn > 4 && e.cls == VC_CAR) {
            if (o.mode == VM_RAIL) {
              o.lane = -1;
              o.in = VehCtl();
              o.in.brk = 1;
            }
            o.mode = VM_SIM;
            o.idle = 0;
            vec3 at = q0 + vec3{0, .6f, 0} - w2 * rad;
            cars.hurt(o.id, at, -w2, std::min(.36f, vn * .0155f * std::min(1.f, .35f + s.mass / 260)), c.driver);
            o.w.y += dot(cross(at - o.p, w2 * -vn), vec3{0, 1, 0}) * s.mass / (e.mass * e.half.x * e.half.x * .6f);
          }
          if (o.mode == VM_SIM) o.v -= w2 * (vn * std::min(.6f, s.mass / e.mass));
        }
        n += w2;
      }
    }
    jam = met > 1 && len(n) < .7f;
    if (len(n) > .01f) n = norm(flat(n));
    return worst;  // jam: pushed from both ends at once
  }
  // A glancing blow is steered along, and he holds on through a harder one of those; a square one stops the bike or throws the rider.
  bool bump(vec3 &vel) {
    kickCones(c.p, c.v, c.driver);
    vec3 n;
    bool jam = false;
    lost = 0;
    float hit = walls(n, jam);
    if (lost > 0) {
      float v = len(vel);
      vel *= std::max(0.f, 1 - lost * 1.2f / std::max(v, 1.f));
      c.health = std::max(.05f, c.health - lost * .006f);
      if (lost > t.wall * .6f && c.driver >= 0) {
        c.v = vel;
        thrown(lost, "Slammed!", {0, 2.4f, 0}, Rt() * -3.f);
        return true;
      }
    }
    if (jam) vel *= expf(-14 * dt);
    if (len(n) < .5f) return false;
    float vn = dot(vel, n);
    if (vn < 0) vel -= n * (vn * 1.12f);
    if (hit <= 1.2f) return false;
    bikeSfx(c, hit > 4 ? SX_CRASH : SX_THUD, sat(hit / 12) * .8f + .1f);
    if (hit > 2.5f) {
      fx.sparks(c.p + n * -.4f + vec3{0, .5f, 0}, vel, (int)hit);
      if (c.driver >= 0) gEvents.push(EV_CRASH, c.p, hit, c.id, c.driver);
      c.health = std::max(.05f, c.health - hit * .006f);
    }
    if (hit > t.wall * (1 + .55f * sat(1 - hit / (len(b.lastV) * .6f + .1f))) && c.driver >= 0) {
      c.v = vel;
      b.fling = b.lastV * .72f + n * .6f;
      b.over = over;
      vec3 up{0, 2.2f + hit * .10f, 0};
      thrown(hit, "Slammed!", up, cross(vec3{0, 1, 0}, n) * -(hit * .35f) + vec3{0, sgn(cross(n, vel).y) * 2, 0});
      return true;
    }
    float a = atan2f(vel.z, vel.x), d = wrapPi(a - b.yaw);
    if (len(flat(vel)) > 1.5f && fabsf(d) < 1.2f) b.yaw += d * .5f;
    return false;
  }

  // ---- taking off ----
  void toAir(bool pop) {
    b.mode = BM_AIR;
    b.airT = 0;
    b.vert = false;
    b.popped = pop;
    b.th0 = b.th;
    b.turn = 0;
    b.wOld = down(K_UP);
    b.sOld = down(K_DOWN);
    b.man = 0;
    b.barN = b.whipN = 0;
    b.yawV *= pop ? .3f : .15f;
    b.off = 0;
    b.rev = 0;
    b.ex[BX_BACK] *= .5f;
    if (me && (pop || c.v.y > 1.6f)) bikeCue(0);
    predict();
  }
  void hop(float ch) {
    float up = 2.9f + 2.4f * ch;
    c.v = F() * b.s + Rt() * b.vl + vec3{0, std::max(b.vy, 0.f) * .55f + up, 0};
    b.thV = 1.7f;
    toAir(true);
    b.crouch = 0;
    bikeSfx(c, SX_POP, .4f + .3f * ch, .8f);
  }
  void predict() {  // where and when the wheels come down
    vec3 p = c.p, v = c.v;
    const float h = .05f;
    b.tl = 3;
    b.slope = 0;
    b.railNear = false;
    RailAt ra;
    for (int i = 0; i < 60; i++) {
      vec3 q = p + v * h;
      if (me && bmx && v.y < 1 && i < 16 && !b.railNear) b.railNear = findRail(p, .9f, -.3f, .35f, ra);
      v.y -= BG * h;
      Ground gr = W.ground(q.x, q.z, std::max(p.y, q.y) + .3f);
      if (q.y <= gr.y && v.y < 0) {
        b.tl = i * h;
        vec3 f = F();
        b.slope = clampf(atan2f(-dot(gr.n, f), gr.n.y), -.8f, .8f);
        return;
      }
      p = q;
    }
  }

  // ---- both wheels (or one) on the road ----
  void roll() {
    const float ax[2] = {s.axF, s.axR}, tr[2] = {g.susF, g.susR}, R = s.wheelR, k2 = -s.axF * s.axR * (bmx ? 1.15f : 1.f), h = s.cgY;
    float ct = cosf(b.th), st = sinf(b.th), sumN = 0, tq = 0, push = 0;
    vec3 f = F(), r = Rt();
    WheelHit w[2];
    bool on[2];
    float mu = 0;
    for (int i = 0; i < 2; i++) {
      float hy = R - BIKE_SAG * tr[i], X = ax[i] * ct - hy * st;
      vec3 hub = c.p + f * X;
      hub.y = c.p.y + ax[i] * st + hy * ct;
      w[i] = wheelProbe(hub, f, R);
      float comp = std::max(0.f, w[i].lift), share = (i ? s.axF : -s.axR) / L(), sag = BIKE_SAG * tr[i], cv = clampf((comp - b.comp[i]) / dt, -5, 5);
      on[i] = comp > 0;
      float N = on[i] ? std::max(0.f, share * (BG / sag * comp + (cv < 0 ? 2.0f : 1.0f) * sqrtf(BG / sag) * cv) +
                                          std::max(0.f, comp - tr[i]) * (cv < 0 ? 300 : 1500) * share)
                      : 0;
      b.comp[i] = comp;
      // the rider shifts his weight, so a bump alone never tips the bike over
      float arm = X + h * st;
      if (!b.man && c.driver >= 0) arm = i ? std::min(arm, -.10f) : std::max(arm, .10f);
      float rn = 1 + arm * arm / k2;
      if (comp > tr[i] + .03f) {
        float e = comp - tr[i] - .03f;
        c.p.y += e / rn;
        b.th += e * arm / k2 / rn;
        float vn = b.vy + b.thV * arm;
        if (vn < 0) {
          float dv = -vn / rn;
          b.vy += dv;
          b.thV += dv * arm / k2;
        }
        b.comp[i] = tr[i] + .03f;
      }
      sumN += N;
      tq += N * arm / k2;
      float nf = dot(w[i].n, f) * w[i].n.y, lo = std::min(N, BG * share * 1.2f);
      push += (lo + (N - lo) * .4f) * nf;
      mu = std::max(mu, bikeGrip(w[i].surf));
      c.contact[i ? 2 : 0] = on[i];
    }
    bool gr = on[0] || on[1];
    if (!gr) mu = 0;
    b.vy = std::min(b.vy + (sumN - BG) * dt, .5f * fabsf(b.s) + 1.2f);
    if ((b.landT += dt) < .22f && w[0].n.y > .97f && w[1].n.y > .97f && gr) b.vy = std::min(b.vy, .7f);  // the rider soaks up a landing
    // engine, brakes and drag
    const VehCtl &in = c.in;
    const float bTurboPull = (c.modBits & MOD_TURBO) ? 1.18f : 1.0f;
    const float bTurboVmax = (c.modBits & MOD_TURBO) ? 1.15f : 1.0f;
    const float bTireGrip = (c.modBits & MOD_TIRES) ? 1.14f : 1.0f;
    mu *= bTireGrip;
    float sp = b.s, asp = fabsf(sp), a = 0, dec = 0;
    bool drive = on[1] && c.driver >= 0;
    if (drive && in.thr > 0) {
      a = std::min(s.power * bTurboPull * 1000 / s.mass / std::max(asp, bmx ? 3.f : 5.f), t.accel * bTurboPull) * in.thr * std::min(1.f, mu * 1.1f);
      if (sp > s.vmax * bTurboVmax) a = 0;
      if (b.man > 0) a *= .45f;
    } else if (drive && in.thr < 0 && sp > -1.6f)
      a = sp > .3f ? 0 : -2.5f;
    bool burn = !bmx && c.driver >= 0 && in.thr > .5f && (in.brk > .3f || in.hand) && asp < 2.2f && on[1];
    if (burn) {
      a = 0;
      sp = damp(sp, .4f, 6, dt);
    }
    const float bVmax = s.vmax * bTurboVmax;
    dec += (bmx ? .18f : in.thr > 0 ? .1f : .9f) + (s.power * bTurboPull * 1000 / s.mass / (bVmax * bVmax * bVmax)) * asp * asp;
    if (!burn)
      dec += (in.thr < 0 && sp > .3f ? .5f * s.brake * BG : 0) +
             in.brk * s.brake * BG * mu *
                 (b.man < 0   ? .55f
                  : b.man > 0 ? .30f
                              : .92f) +
             (in.hand ? .42f * BG * mu : 0);
    if (c.driver < 0) dec += 2.5f;
    for (int i = 0; i < 2; i++)
      if (on[i] && w[i].surf == SF_SAND) dec += 1.2f;
    if (!gr) dec = 0;
    sp += (a + push) * dt;
    float cut = std::min(fabsf(sp), dec * dt);
    if (!(burn && fabsf(sp) < .5f)) sp -= sgn(sp) * cut;
    if (gr) b.slope = 0;
    bool still = fabsf(sp) < .30f && in.thr == 0 && fabsf(push) < 5;
    if (still) sp = 0, b.vl *= .8f;
    // lean first, then the turn follows
    float dir = sgn(sp), lock = tanf(t.steer), gl = BG * t.turn, lim = std::min(t.lean * std::min(1.f, .45f + .55f * mu), atanf(sp * sp * lock / (L() * gl)));
    float want = in.steer * lim;
    if (in.hand && asp > 4) want *= .8f;
    if (c.driver < 0) want = 0;
    if (b.man) want *= .55f;
    want -= b.slip * .25f;
    b.lnV += (t.leanK * t.leanK * (want - b.ln) - 1.7f * t.leanK * b.lnV) * dt;
    b.ln += b.lnV * dt;
    float om = gl * tanf(b.ln) / std::max(asp, .6f) * dir, cap = asp * lock / L() * 1.1f;
    om = clampf(om, -cap, cap) * (1 + .22f * in.brk * sat(asp / 8 - .3f));
    if (!on[0] && !b.man) om *= .3f;
    if (!gr) om = b.yawV;
    // tyres: enough grip for any lean, unless the rear is locked or spinning; a slide settles at an angle that can be held
    bool lock2 = gr && asp > 3 && in.hand && !b.man;
    b.slid = lock2;
    if (lock2) {
      float k3 = in.steer * b.slip < 0 ? 1 - sat((fabsf(b.slip) - .45f) / .45f) : 1.f;
      om = om * k3 + (in.steer * 1.5f * sat(asp / 9) + b.ln * .4f) * k3;
    }
    if (burn) {
      om += in.steer * 2.3f;
      b.burn += dt;
    } else
      b.burn = 0;
    if (b.rev != 0) {
      float d = sgn(b.rev) * std::min(fabsf(b.rev), 8.5f * dt);
      b.rev -= d;
      om = d / dt;
    }
    b.yaw += om * dt;
    b.yawV = om;
    f = F();
    r = Rt();
    {
      float ca = cosf(om * dt), sa = sinf(om * dt), s2 = sp * ca + b.vl * sa, l2 = b.vl * ca - sp * sa;
      sp = s2;
      b.vl = l2;
    }
    b.slip = asp > 1.5f ? atan2f(b.vl, std::max(fabsf(sp), .1f)) : 0;
    if (gr) {
      float grip = b.rev != 0 ? .06f : lock2 ? .62f : fabsf(b.slip) > .25f ? .95f : 3.2f;
      float d = std::min(fabsf(b.vl), grip * s.grip * mu * BG * dt);
      b.vl -= sgn(b.vl) * d;
      if (!lock2 && b.rev == 0 && fabsf(b.slip) > .06f) {
        float al = b.slip * 3.4f * dt;
        b.yaw += al;
      }
    }
    if (gr && b.rev == 0 && c.driver >= 0 && fabsf(b.slip) > (bmx ? 1.0f : .72f) && len(vec2{sp, b.vl}) > (bmx ? 5.f : 9.f)) {
      c.v = f * sp + r * b.vl + vec3{0, b.vy, 0};
      float sl = b.slip;
      if (!lock2 && fabsf(sl) < 1.15f && !bmx && fabsf(sl) > .86f && len(c.v) > 14) {
        thrown(len(c.v), "High side!", {0, 3.4f, 0}, f * (sgn(sl) * -6.5f) + vec3{0, -sgn(sl) * 2, 0});
        return;
      }
      if (fabsf(sl) > 1.1f) {
        thrown(len(c.v) * .7f, "Low side!", {0, .3f, 0}, f * (sgn(sl) * 4.f));
        return;
      }
    }
    // wheelies and stoppies are a balancing act, like manuals on the board
    balance(sp, on);
    if (b.mode != BM_ROLL) return;
    if (!b.man) {
      float ac = (a - (gr && !still ? dec : 0) * dir);
      b.thV += (tq + ac * h / k2 * (bmx ? .10f : .16f)) * dt;
      if (on[1] && !on[0] && b.th > b.slope + .10f) b.thV -= (bmx ? 13.f : 8.f) * dt;
      if (on[0] && !on[1] && b.th < -.10f) b.thV += (bmx ? 13.f : 8.f) * dt;
    }
    if (!b.man && b.th > .8f) {
      b.thV -= (b.th - .8f) * 90 * dt;
      b.thV *= expf(-9 * dt);
    }
    b.thV *= expf(-(gr ? 1.6f : .1f) * dt);
    // the body moves about its centre of mass
    float cy = c.p.y + h * cosf(b.th) + b.vy * dt, st0 = sinf(b.th);
    b.th += clampf(b.thV, -12, 12) * dt;
    c.p.y = cy - h * cosf(b.th);
    c.p += f * (h * (sinf(b.th) - st0));
    b.th = clampf(b.th, -1.5f, 1.6f);
    b.s = sp;
    c.v = f * sp + r * b.vl + vec3{0, b.vy, 0};
    c.p += flat(c.v) * dt;
    b.bank = damp(b.bank, clampf(-dot((w[0].n + w[1].n) * .5f, r), -.6f, .6f) * -.55f * (gr ? 1.f : 0.f), 8, dt);
    if (bump(c.v)) return;
    b.s = dot(c.v, F());
    b.vl = dot(c.v, Rt());
    if (c.driver >= 0 && fabsf(b.th) > 1.45f) {
      fall(5, b.th > 0 ? "Looped it!" : "Over the bars!");
      return;
    }
    if (gr) {
      b.off = 0;
      Ground deep = W.ground(c.p.x, c.p.z, c.p.y + .5f);
      if (deep.y > c.p.y + .20f && !b.man) c.p.y = deep.y - .02f;
    } else if ((b.off += dt) > (b.vy > 1 ? .02f : .05f)) {
      toAir(false);
      return;
    }
    rollExtras(burn, lock2, w[1].surf, on);
    if (b.mode == BM_ROLL) quarterEntry(w);
  }
  void balance(float &sp, const bool *on) {
    bool key = c.in.lean > .5f && c.driver >= 0;
    if (!key) b.manKey = false;
    float asp = fabsf(sp);
    if (key && !b.manKey && !b.man && on[1] && sp > (bmx ? 1.5f : 2.5f) && b.rev == 0) {
      b.manKey = true;
      b.man = c.in.brk > .5f ? -1 : 1;
      b.mT = b.dist = 0;
      b.mBal = 0;
      b.mBalV = 0;
      b.wOld = down(K_UP);
      b.sOld = down(K_DOWN);
      if (me) {
        bikeCue(2);
        bikeTrick(bmx ? (b.man > 0 ? "Manual" : "Nose Manual") : b.man > 0 ? "Wheelie" : "Stoppie", bmx ? 80 : 100);
      }
    }
    if (!b.man) return;
    b.mT += dt;
    b.dist += asp * dt;
    b.wOld = b.wOld && down(K_UP);
    b.sOld = b.sOld && down(K_DOWN);
    float in_ = me ? (down(K_UP) && !b.wOld ? 1.f : 0) - (down(K_DOWN) && !b.sOld ? 1.f : 0) : -b.mBal * 2;
    if (bmx && me) in_ = -in_;
    if (b.man < 0)
      in_ = down(K_UP)                ? -1.f
            : down(K_DOWN) && !b.sOld ? 1.f
                                      : 0;  // gas lifts a motorcycle's front wheel and the brake drops it; on the BMX the rider leans back and forward
    float hard = .9f + b.mT * .16f, drift = sinf(b.mT * 2.1f + c.gen) * .5f + sinf(b.mT * 3.7f + 1) * .35f;
    b.mBalV = damp(b.mBalV, (b.mBal * 1.5f + drift * .55f) * hard, 6, dt);
    b.mBal += (b.mBalV + in_ * 2.2f) * dt;
    if (b.mT < .35f) b.mBal *= .97f;
    float target = b.man > 0 ? t.balance + b.mBal * .36f : -(bmx ? .48f : .56f) - b.mBal * .34f;
    b.thV += (62 * (target - b.th) - 14.5f * b.thV) * dt;
    if (b.man < 0 && !bmx) sp -= std::min(sp, 2.6f * dt);
    if (me) bikeHold(bmx ? 110 : 60 + asp * 7, dt);
    bool lost = b.mBal < -1, over = b.mBal > 1;
    if (over) {
      b.thV = b.man > 0 ? 3.5f : -3.5f;
      c.v = F() * sp + vec3{0, 1, 0};
      b.s = sp;
      thrown(3 + asp * .5f, b.man > 0 ? "Looped it!" : "Over the bars!", F() * (b.man > 0 ? -.5f : 1.f), Rt() * b.thV * 1.2f);
      return;
    }
    if (!key || lost || asp < (b.man < 0 ? .8f : bmx ? .8f : 1.8f) || (b.man > 0 ? !on[1] : !on[0])) {
      if (b.man > 0 && !on[1] && b.mT < .3f) return;
      if (me && !bmx && b.dist > 12) bikeTrick(fmt("%s %d ft", b.man > 0 ? "Wheelie" : "Stoppie", (int)(b.dist * 3.28f)), b.dist * 4);
      if (me && lost) bikeNote("Lost it");
      b.man = 0;
    }
  }
  void rollExtras(bool burn, bool lock2, int surf, const bool *on) {
    float asp = fabsf(b.s);
    if (bmx) {
      bool h = c.in.jump && c.driver >= 0;
      if (h)
        b.crouch = std::min(1.f, b.crouch + dt / .32f);
      else if (b.crouch > 0) {
        if (on[0] || on[1]) {
          hop(b.crouch);
          return;
        }
        b.crouch = 0;
      }
    }
    b.skidT += dt;
    vec3 rear = c.p + F() * s.axR + vec3{0, .06f, 0};
    bool skid = (lock2 && asp > 3) || (fabsf(b.slip) > .22f && asp > 3) || (c.in.brk > .9f && asp > 9 && !b.man);
    if (skid && b.skidT > .34f) {
      b.skidT = 0;
      bikeSfx(c, SX_SKID, bmx ? .12f : .30f, bmx ? 1.5f : 1.1f);
    }
    if (!bmx && bikeNear(c) && (burn || (skid && surf != SF_GRASS && surf != SF_SAND)))
      for (int n = fx.rate(6, burn ? 55 : 34, dt); n > 0; n--)
        fx.smoke(rear, F() * (burn ? -1.6f : b.s * .2f) + vec3{0, .7f, 0}, burn ? 1.1f : .7f, .12f, burn ? 1.8f : 1.1f);
    if (softGround(surf)) {
      if (asp > 4 && bikeNear(c))
        for (int n = fx.rate(7, asp * 1.2f, dt); n > 0; n--) fx.burst(rear, F() * -1.f + vec3{0, 1.2f, 0}, 1, .8f, {.30f, .22f, .14f}, .7f, .035f, 2, 9, .7f);
    }
    if (burn) {
      if (b.skidT > .3f) {
        b.skidT = 0;
        bikeSfx(c, SX_SKID, .28f, 1.25f);
      }
      if (me && b.burn > .5f) {
        if (b.burn - dt <= .5f) {
          bikeCue(2);
          bikeTrick("Burnout", 100);
        }
        bikeHold(90, dt);
      }
    }
    if (lock2 && fabsf(b.slip) > .18f) {
      b.slideD += len(vec2{b.s, b.vl}) * dt;
      if (me && b.slideD > 6) {
        if (!b.named) {
          b.named = true;
          bikeCue(2);
          bikeTrick("Powerslide", 80);
        }
        bikeHold(70, dt);
      }
    } else {
      if (me && b.named && b.slideD > 14) bikeTrick(fmt("Powerslide %d ft", (int)(b.slideD * 3.28f)), b.slideD * 5);
      b.slideD = 0;
      b.named = false;
    }
    if (!bmx && asp > 7 && fabsf(b.ln) > t.lean * .93f && bikeNear(c)) {
      for (int n = fx.rate(8, 40, dt); n > 0; n--) fx.sparks(c.at({-.25f, .1f, sgn(b.ln) * .3f}), c.v, 1);
      if ((b.scrape += dt) > .25f) {
        b.scrape = 0;
        bikeSfx(c, SX_SCRAPE, .10f, 1.3f);
      }
    }  // pegs touch down
  }

  // ---- quarter pipes: the wheels follow the curve ----
  void quarterEntry(const WheelHit *w) {
    int qi = -1;
    for (int i = 0; i < 2; i++)
      if (w[i].id >= 0 && W.sol[w[i].id].t == SOL_QUARTER) qi = w[i].id;
    if (qi < 0) {
      b.vq = -1;
      return;
    }
    const Solid &q = W.sol[qi];
    float u, v;
    q.local(c.p.x, c.p.z, u, v);
    if (fabsf(v) > q.hz || u > q.hx || u < -q.hx - s.axF - .15f) return;
    if (c.p.y > q.yb - .15f) return;
    b.mode = BM_QUARTER;
    b.vq = qi;
    b.man = 0;
    b.vp = c.p;
    b.vp.y = quarterTop(q, c.p);
    b.s = b.s / std::max(.4f, cosf(b.th));
    b.vl = 0;
    b.rev = 0;
    ease();
    b.blend = .45f;
  }
  static float quarterTop(const Solid &q, vec3 p) {
    float u, v;
    q.local(p.x, p.z, u, v);
    return u < -q.hx ? q.ya : q.top(u);
  }
  // Walks along the surface from p; past the coping it carries on straight. d is updated to the final direction.
  vec3 along(const Solid &q, vec3 p, vec3 &d, float dist) const {
    const int N = 6;
    float h = dist / N;
    for (int i = 0; i < N; i++) {
      float u, v, sl = 0;
      q.local(p.x, p.z, u, v);
      if (u > q.hx) {
        p += d * h;
        continue;
      }
      if (u > -q.hx) q.top(u, &sl);
      vec3 n = norm(vec3{-sl * q.cs, 1, -sl * q.sn});
      vec3 e = projPlane(d, n);
      if (len(e) > .01f) d = norm(e);
      p += d * h;
      q.local(p.x, p.z, u, v);
      if (u <= q.hx) p.y = u < -q.hx ? q.ya : q.top(u);
    }
    return p;
  }
  void quarter() {
    const Solid &q = W.sol[b.vq];
    float u, v, sl = 0;
    q.local(b.vp.x, b.vp.z, u, v);
    if (u > -q.hx) q.top(std::min(u, q.hx), &sl);
    vec3 o{q.cs, 0, q.sn}, n = norm(vec3{-sl * q.cs, 1, -sl * q.sn}), d = F();
    const VehCtl &in = c.in;
    d = norm(d + vec3{0, -dot(d, n) / std::max(n.y, .05f), 0});
    float asp = fabsf(b.s), steer = in.steer * lerp(1.f, .75f, sat(asp / 9));
    b.ln = damp(b.ln, steer * .45f * sat(asp / 3), 7, dt);
    float om = steer * std::min(3.4f, asp * tanf(t.steer) / L()) * sgn(b.s);
    vec3 rt = cross(d, n);
    om += dot(vec3{0, -1, 0}, rt) * 2.1f * sat(asp / 2) * sgn(b.s);
    d = norm(d + rt * (om * dt));
    b.yaw = atan2f(d.z, d.x);
    b.yawV = om;  // gravity swings the nose downhill
    float a = -BG * d.y + (in.thr > 0 && b.s < s.vmax ? std::min(s.power * 1000 / s.mass / std::max(asp, 3.f), t.accel) * in.thr * .9f : 0);
    b.s += a * dt;
    b.s -= sgn(b.s) * std::min(fabsf(b.s), (.15f + in.brk * s.brake * BG * .8f) * dt);
    vec3 e = d * sgn(b.s);
    vec3 p1 = along(q, b.vp, e, fabsf(b.s) * dt);
    vec3 vel = (p1 - b.vp) / dt;
    b.vp = p1;
    q.local(b.vp.x, b.vp.z, u, v);
    c.v = vel;
    if (fabsf(v) > q.hz) {
      c.p = b.vp;
      b.vy = vel.y;
      b.s = dot(vel, F());
      toAir(false);
      return;
    }
    if (u < -q.hx - s.axF - .2f) {
      b.mode = BM_ROLL;
      c.p = b.vp;
      b.th = 0;
      b.thV = 0;
      b.vy = 0;
      b.comp[0] = BIKE_SAG * g.susF;
      b.comp[1] = BIKE_SAG * g.susR;
      b.vq = -1;
      if (b.s < -.5f) b.rev = PI * (in.steer < 0 ? -1.f : 1.f);
      return;
    }
    if (bmx) {
      if (in.jump)
        b.crouch = std::min(1.f, b.crouch + dt / .32f);
      else if (b.crouch > 0 && dot(vel, o) > .5f && u > -q.hx * .2f) {
        float rise = 2 * BG * std::max(0.f, q.yb - b.vp.y), e2 = len(vel) * len(vel) - rise;
        if (e2 > 0) {
          float s2 = sqrtf(e2) + 1.9f * b.crouch;
          b.s = sqrtf(s2 * s2 + rise) * sgn(b.s);
        }
        b.crouch = 0;
        bikeSfx(c, SX_POP, .4f, .8f);
      } else if (!in.jump)
        b.crouch = 0;
    }
    if (u >= q.hx - .015f || b.vp.y > q.yb - .01f) {
      lip(q, vel, o);
      return;
    }
    vec3 df = d, dr = -d;
    vec3 pf = along(q, b.vp, df, s.axF), pr = along(q, b.vp, dr, -s.axR), ch = norm(pf - pr);
    c.p = pr + ch * -s.axR;
    b.th = asinf(clampf(ch.y, -1, 1));
    b.yaw = len(flat(ch)) > .05f ? atan2f(ch.z, ch.x) : b.yaw;
    float side = dot(norm(projPlane(n, ch)), Rt());
    b.bank = damp(b.bank, asinf(clampf(side, -1, 1)) * .9f, 10, dt);
    for (int i = 0; i < 2; i++) b.comp[i] = damp(b.comp[i], (i ? g.susR : g.susF) * std::min(.95f, BIKE_SAG + asp * asp / q.R * .012f), 14, dt);
    c.contact[0] = c.contact[2] = true;
    if (bump(c.v)) return;
  }
  void lip(const Solid &q, vec3 vel, vec3 o) {
    c.p = b.vp;
    c.v = vel;
    if (vel.y < 1.7f || down(K_DOWN)) {
      c.v = o * std::max(1.5f, dot(vel, o)) + vec3{0, std::max(vel.y * .9f, 2.4f), 0};
      b.th = std::min(b.th, 1.0f);
      toAir(true);
      ease();
      return;
    }
    float al = dot(vel, vec3{-q.sn, 0, q.cs});
    float side = c.in.steer != 0 ? sgn(c.in.steer) : fabsf(al) > .5f ? sgn(al) : 1.f;
    toAir(false);
    b.vert = true;
    b.airT = 0;
    b.vu = q.hx - .30f;
    b.psi = 0;
    b.psiV = side * .5f;
    b.chi = 0;
    b.slope = side;
    ease();
    if (me) bikeCue(0);
    bikeSfx(c, SX_CLANK, .3f);
  }
  void vertAir() {
    const Solid &q = W.sol[b.vq];
    vec3 o{q.cs, 0, q.sn}, sd{-q.sn, 0, q.cs};
    float u, v;
    b.airT += dt;
    c.v.y -= BG * dt;
    q.local(b.vp.x, b.vp.z, u, v);
    if (fabsf(v) > q.hz + .3f) {
      b.vert = false;
      b.yaw = trackYaw(b, c.v);
      b.th = -.3f;
      ease();
      return;
    }
    float dy = b.vp.y - q.top(b.vu), kk = c.v.y * c.v.y + 2 * BG * dy;
    b.tl = kk > 0 ? (c.v.y + sqrtf(kk)) / BG : 0;
    float now = dot(c.v, o);
    c.v += o * (damp(now, clampf((b.vu - u) / std::max(b.tl, .10f), -2.2f, 2.2f), 14, dt) - now);
    b.vp += c.v * dt;
    float st = c.in.steer;
    if (st != 0)
      b.psiV = damp(b.psiV, st * 7.6f, 6, dt);
    else {
      float a = b.psi + b.psiV * .22f, goal = PI * (2 * roundf((a - PI * b.slope) / TAU) + b.slope);
      b.psiV = damp(b.psiV, clampf((goal - b.psi) / std::max(.10f, b.tl * .85f), -8, 8), 9, dt);
    }
    b.psi += b.psiV * dt;
    flips(b.chi, 0);
    b.chi += b.thV * dt;
    b.turn = b.psi;
    vec3 U = norm(o * -1.f + vec3{0, .18f, 0}), E = norm(projPlane({0, 1, 0}, U)), S = norm(projPlane(sd, U)), f = E * cosf(b.psi) + S * sinf(b.psi);
    quat qv = qbasis(f, U);
    vec3 cg = b.vp + qrot(qv, {0, s.cgY, 0});
    qv = qmul(qv, qaxis({0, 0, 1}, b.chi));
    b.blend = std::min(1.f, b.blend + dt * 4);
    c.q = b.blend < 1 ? qlerp(b.q0, qv, smooth(0, 1, b.blend)) : qv;
    c.p = cg - qrot(c.q, {0, s.cgY, 0});
    airTricks();
    if (b.vp.y <= quarterTop(q, b.vp) + .01f && c.v.y < 0) {
      float imp = -c.v.y, e1 = fabsf(wrapPi(b.psi - PI)), e0 = fabsf(wrapPi(b.psi)), e2 = fabsf(wrapPi(b.chi));
      b.vert = false;
      b.vp.y = quarterTop(q, b.vp);
      if (std::min(e1, e0) > .95f || e2 > .95f || b.ex[BX_POSE] > .6f || trickOpen()) {
        b.yaw = atan2f(-o.z, -o.x);
        b.th = -1;
        thrown(imp, e2 > .95f ? "Under-rotated!" : "Hung up!", {0, 1, 0}, Rt() * (b.thV * .6f));
        return;
      }
      float clean = std::min(e1, e0) + e2;
      vec3 dn = o * -1.f;
      bool fakie = e0 < e1;
      b.yaw = atan2f(dn.z, dn.x) + (fakie ? PI : 0) + wrapPi(b.psi - (fakie ? 0 : PI)) * .6f;
      b.s = std::max(2.f, len(c.v)) * (clean > .5f ? .8f : .97f) * (fakie ? -1.f : 1.f);
      b.mode = BM_QUARTER;
      ease();
      b.blend = .3f;
      float n = roundf(fabsf(b.psi) / PI);
      landed(clean < .5f, imp * .4f, (int)n, (int)roundf(fabsf(b.chi) / TAU), b.chi > 0, true);
      b.th = -.9f;
      b.thV = 0;
      b.ln = 0;
    }
  }

  // ---- in the air ----
  void flips(float ang, float level) {  // W and S turn the bike over; let go and it settles at the nearest level it can reach
    if (!down(K_UP)) b.wOld = false;
    if (!down(K_DOWN)) b.sOld = false;
    int want = down(K_DOWN) && !b.sOld ? 1 : down(K_UP) && !b.wOld ? -1 : 0;
    if (b.railNear && b.airT < 1.2f && fabsf(b.thV) < 3) want = 0;
    if (want && b.airT > .06f)
      b.thV = damp(b.thV, want * t.flip, 9, dt);
    else {
      float goal = level + TAU * roundf((ang + b.thV * .20f - level) / TAU);
      b.thV = damp(b.thV, clampf((goal - ang) / std::max(.12f, std::min(b.tl, .9f) * .7f), -t.flip, t.flip), 8, dt);
    }
  }
  bool trickOpen() const { return fabsf(b.barGo - b.ex[BX_BARS]) > .7f || fabsf(b.whipGo - b.ex[BX_WHIP]) > .7f; }
  void airTricks() {
    if (!me || b.airT < .04f) return;
    auto pace = [&](float left, float full) { return TAU / full * clampf(left / TAU * full / std::max(.05f, b.tl - .04f), 1, 1.4f); };
    if (bmx) {  // spins hurry a little to be done before the wheels touch, and do not start when they cannot be
      if (b.barAsk > 0 && b.barGo - b.ex[BX_BARS] < 3 && b.ex[BX_POSE] < .5f && b.tl > .29f) {
        b.barAsk = 0;
        b.barGo += TAU;
        bikeCue(1);
        bikeSfx(c, SX_WHOOSH, .45f, 1.2f);
      }
      if (b.whipAsk > 0 && b.whipGo - b.ex[BX_WHIP] < 3 && b.ex[BX_POSE] < .5f && b.tl > .40f) {
        b.whipAsk = 0;
        b.whipGo += TAU;
        bikeCue(1);
        bikeSfx(c, SX_WHOOSH, .5f, .85f);
      }
      spinUp(b.ex[BX_BARS], b.barGo, pace(b.barGo - b.ex[BX_BARS], .36f), b.barN, "Barspin", 200);
      spinUp(b.ex[BX_WHIP], b.whipGo, pace(b.whipGo - b.ex[BX_WHIP], .50f), b.whipN, "Tailwhip", 300);
    }
    static const struct {
      int key, pose;
      const char *name;
      float pts;
      bool bmx, moto;
    } T[] = {{K_SHOVE, BZ_TABLE, "Tabletop", 200, true, false},   {K_SHOVE, BZ_TABLE, "Whip", 200, false, true},
             {K_TRE, BZ_SUPERMAN, "Superman", 350, true, true},   {K_HARD, BZ_CANCAN, "Can-Can", 220, true, true},
             {K_IMP, BZ_NOHAND, "No-Hander", 260, true, true},    {K_INDY, BZ_XUP, "X-Up", 200, true, false},
             {K_INDY, BZ_CLIFF, "Cliffhanger", 420, false, true}, {K_METHOD, BZ_NOFOOT, "No-Footer", 200, true, false},
             {K_METHOD, BZ_LAZY, "Lazyboy", 450, false, true},    {K_KICK, BZ_HEEL, "Heel Clicker", 300, false, true},
             {K_HEEL, BZ_NACNAC, "Nac-Nac", 250, false, true}};
    int now = 0;
    bool free = b.barGo - b.ex[BX_BARS] < .1f && b.whipGo - b.ex[BX_WHIP] < .1f && (b.tl > .13f || b.airT + b.tl > 1.1f);
    if (free)
      for (auto &q : T)
        if ((bmx ? q.bmx : q.moto) && down(q.key) && (!b.hold || b.hold == q.pose)) {
          now = q.pose;
          if (b.hold != now) {
            b.hold = now;
            b.holdT = 0;
            b.named = false;
            bikeCue(1);
            bikeSfx(c, SX_WHOOSH, .35f);
          }
          b.pose = now;
          b.holdT += dt;
          if (!b.named && b.holdT > .16f) {
            b.named = true;
            bikeTrick(q.name, q.pts);
          }
          if (b.named) bikeHold(220, dt);
          break;
        }
    if (!now) b.hold = 0;
    b.ex[BX_POSE] = clampf(b.ex[BX_POSE] + (now ? dt / .20f : -dt / .17f), 0, 1);
  }
  void spinUp(float &a, float goal, float rate, int &n, const char *name, float pts) {
    if (goal - a < .001f) return;
    float a0 = a;
    a = std::min(goal, a + rate * dt);
    if (floorf(a / TAU + .001f) > floorf(a0 / TAU + .001f)) {
      n++;
      static const char *M[] = {"", "Double ", "Triple ", "Quad "};
      bikeTrick(std::string(M[std::min(n - 1, 3)]) + name, pts * n);
      bikeSfx(c, SX_CATCH, .45f);
    }
  }
  void air() {
    for (float &q : b.comp) q *= expf(-12 * dt);
    if (b.vert) {
      vertAir();
      return;
    }
    b.airT += dt;
    b.noGrind = std::max(0.f, b.noGrind - dt);
    if (me ? fmodf(b.airT, .04f) < dt : fmodf(b.airT, .2f) < dt)
      predict();
    else
      b.tl = std::max(0.f, b.tl - dt);
    vec3 cgL{0, s.cgY, 0}, cg = c.p + qrot(rot(b.ln + b.bank), cgL);
    c.v.y -= BG * dt;
    cg += c.v * dt;
    float st = c.driver >= 0 ? c.in.steer : 0, ty = trackYaw(b, c.v), per = bmx ? PI : TAU, back = bmx ? 1 : 1.7f;
    if (b.railNear && c.v.y < 1.5f && fabsf(b.yawV) < 2 && b.airT < 1.2f) st = 0;  // steering towards a rail picks the grind instead of a spin
    if (st != 0 && b.airT > .05f)
      b.yawV = damp(b.yawV, st * t.spin, bmx ? 7 : 4, dt);
    else {
      float a = b.yaw + b.yawV * .20f, goal = ty + per * roundf((a - ty) / per);
      b.yawV = damp(b.yawV, clampf((goal - b.yaw) / std::max(.12f, std::min(b.tl, 1.f) * .8f), -t.spin * back, t.spin * back), 8, dt);
    }
    b.yaw += b.yawV * dt;
    b.turn += b.yawV * dt;
    flips(b.th, (fabsf(wrapPi(b.yaw - ty)) > PI / 2 ? -b.slope : b.slope) + (b.popped && bmx ? .42f * smooth(.38f, .05f, b.airT) : 0));
    b.th += b.thV * dt;
    float lt = st * (bmx ? .28f : .42f) * sat(b.tl * 2 - .3f);
    b.lnV += (40 * (lt - b.ln) - 9 * b.lnV) * dt;
    b.ln += b.lnV * dt;
    b.bank = damp(b.bank, 0, 5, dt);
    c.p = cg - qrot(rot(b.ln + b.bank), cgL);
    airTricks();
    if (bmx && b.airT > .05f && !b.noGrind && c.v.y < 2 && seekRail()) return;
    vec3 v0 = c.v, ah = c.p + norm(flat(c.v) + F() * .01f) * .45f;
    if (len(flat(c.v)) > 1.5f) {
      Ground up = W.ground(ah.x, ah.z, c.p.y + .48f);
      if (up.y > c.p.y + .02f && up.y > W.ground(c.p.x, c.p.z, c.p.y + .2f).y + .08f) {
        c.p.y += (up.y + .02f - c.p.y) * std::min(1.f, 24 * dt);
        c.v.y = std::max(c.v.y, .9f);
      }
    }  // the wheels just make it over an edge
    if (bump(c.v)) return;
    if (bmx && len(c.v - v0) > .3f && wallRide(v0)) return;
    if (c.p.y < W.ground(c.p.x, c.p.z, c.p.y + 1).y - .25f && b.airT > .1f) {
      Ground gg = W.ground(c.p.x, c.p.z, c.p.y + 1);
      c.p.y = gg.y;
    }
    // touchdown
    vec3 f = F();
    float lift = 0;
    WheelHit best{};
    bool touch = false;
    for (int i = 0; i < 2; i++) {
      float hy = s.wheelR - BIKE_SAG * (i ? g.susR : g.susF);
      vec3 hub = c.p + qrot(rot(b.ln + b.bank), {i ? s.axR : s.axF, hy, 0});
      WheelHit w = wheelProbe(hub, f, s.wheelR);
      if (w.lift > 0 && dot(c.v, w.n) < .5f) {
        if (!touch || w.lift > lift) {
          lift = w.lift;
          best = w;
        }
        touch = true;
      }
    }
    vec3 head = c.p + qrot(rot(b.ln + b.bank), {-.05f, 1.30f, 0});
    bool dome = c.driver >= 0 && head.y < W.ground(head.x, head.z, std::max(head.y, c.p.y) + .3f).y + .10f;
    if (dome) {
      thrown(std::max(4.f, -c.v.y), "On your head!", {0, 1, 0}, Rt() * b.thV * .5f);
      return;
    }
    if (touch && b.airT > .03f) touchdown(best, lift);
  }
  void touchdown(const WheelHit &w, float lift) {
    vec3 f = F();
    float sl = atan2f(-dot(w.n, f), w.n.y), e = wrapPi(b.th - sl), e2 = fabsf(b.ln), d = wrapPi(b.yaw - trackYaw(b, c.v)), sp = len(flat(c.v)),
          imp = std::max(0.f, -dot(c.v, w.n));
    bool fakie = fabsf(d) > PI / 2;
    float ds = sp < 1.5f ? 0 : fakie ? PI - fabsf(d) : fabsf(d);
    const char *why = nullptr;
    if (c.driver >= 0 && b.airT < .28f && !b.popped) {
      if (fabsf(e) > .9f) b.th = sl + sgn(e) * .9f, b.thV *= .2f;
    } else if (c.driver >= 0) {
      if (e < -.95f)
        why = "Over the bars!";
      else if (e > 1.15f)
        why = "Looped it!";
      else if (e2 > .95f)
        why = "Low side!";
      else if (ds > .95f && sp > 3)
        why = "Sideways!";
      else if (fakie && !bmx && sp > 3)
        why = "Backwards!";
      else if (b.ex[BX_POSE] > .62f && b.hold != BZ_XUP)
        why = "Hands on the bars!";
      else if (trickOpen())
        why = "Didn't catch it!";
      else if (imp > t.drop)
        why = "Too high!";
    }
    if (why) {
      b.vy = c.v.y;
      thrown(std::max(4.f, std::max(imp, sp * .5f)), why, {0, 1.2f, 0}, Rt() * (e < 0 ? -4.f : b.thV * .7f) + f * (sgn(b.ln) * e2 * 3));
      return;
    }
    c.p.y += std::min(lift, .25f) * .5f;
    b.mode = BM_ROLL;
    b.landT = 0;
    int flip = (int)roundf(fabsf(b.th - b.th0) / TAU);
    bool back = b.th > b.th0;
    b.th = wrapPi(b.th);
    b.s = dot(c.v, f);
    b.vl = dot(c.v, Rt());
    b.vy = c.v.y;
    b.comp[0] = b.comp[1] = 0;
    b.off = 0;
    b.thV *= .3f;
    b.lnV = 0;
    b.man = 0;
    if (fakie && sp > 1) {
      b.rev = b.turn >= 0 ? fmodf(TAU - d, TAU) : -fmodf(TAU + d, TAU);
    }
    bool clean = fabsf(e) < .5f && ds < .5f && imp < t.drop * .7f;
    landed(clean, imp, (int)roundf(fabsf(b.turn) / PI), flip, back, false);
    if (me && c.in.lean > .5f) b.manKey = false;
  }
  void landed(bool clean, float imp, int halves, int flip, bool back, bool vert) {
    bikeSfx(c, SX_LAND, .25f + .5f * sat(imp / 9), bmx ? 1.f : .8f);
    if (imp > 3) fx.burst(c.p, c.v * .15f, (int)std::min(14.f, imp), .8f, {.7f, .66f, .6f}, .14f, .07f, 1, -.1f, .7f);
    if (imp > 6) bikeSfx(c, SX_THUD, .3f);
    if (b.airT > .9f) gEvents.push(EV_AIR, c.p, b.airT, c.id, c.driver);
    b.ex[BX_BARS] = b.ex[BX_WHIP] = b.barGo = b.whipGo = 0;
    b.hold = 0;
    if (!me) return;
    int deg = halves * 180;
    const char *fl = flip ? back ? "Backflip" : "Frontflip" : "";
    bool real = b.popped || b.airT > .45f;
    if (flip && vert)
      bikeTrick(std::string(flip > 1 ? "Double " : "") + (back ? "Flair" : "Front Flair"), 1100 * flip);
    else if (flip && halves >= 2)
      bikeTrick(fmt("%sCork %d", flip > 1 ? "Double " : "", deg), 900 * flip + 250 * halves);
    else if (flip)
      bikeTrick(std::string(flip > 2 ? "Triple " : flip > 1 ? "Double " : "") + fl, (bmx ? 700 : 900) * flip * flip);
    else if (b.barN && halves >= 2)
      bikeTrick("Truckdriver", 500);
    else if (b.whipN && halves >= 2)
      bikeTrick(fmt("%d Whip", deg), 250 * halves);
    else if (halves >= (vert ? 2 : 1) && real)
      bikeTrick(fmt("%d", deg), vert ? 180 * (halves - 1) : 100 * halves * (bmx ? 1.f : 2.5f));
    else if (vert && b.airT > .7f)
      bikeTrick("Air", 120);
    if (b.airT > 1.15f && !vert) bikeTrick(fmt("%.1f s Air", b.airT), b.airT * 160);
    if (vert || real || b.airT > .5f)
      bikeLand(clean);
    else
      bikeDown();
  }

  // ---- pegs on metal and stone ----
  bool findRail(vec3 at, float rad, float lo, float hi, RailAt &o) const {  // the nearest edge under the pegs
    float best = 1e9f;
    vec3 f = norm(flat(c.v));
    for (int i : W.railList(at, 2.f)) {
      const Rail &q = W.rails[i];
      if (i == b.lastRail && b.noGrind > 0) continue;
      for (size_t j = 1; j < q.p.size(); j++) {
        vec3 a = q.p[j - 1], e = q.p[j] - a;
        float Le = len(e);
        if (Le < .05f) continue;
        vec3 d = e / Le;
        float x = clampf(dot(at - a, d), 0, Le);
        vec3 p = a + d * x;
        float dy = at.y + s.wheelR - p.y, dx = len(flat(at - p));
        if (dy < lo || dy > hi || dx > rad || len(flat(d)) < .5f) continue;
        if (fabsf(dot(norm(flat(d)), f)) < .35f) continue;
        if (dx + fabsf(dy) < best) {
          best = dx + fabsf(dy);
          o = {i, q.d[j - 1] + x, p, d};
        }
      }
    }
    return best < 1e8f;
  }
  bool seekRail() {
    RailAt q;
    if (findRail(c.p, .46f, -.26f, .10f, q) && c.v.y < .6f) {
      grindOn(q);
      return true;
    }
    if (c.v.y < 1 && findRail(c.p, .95f, -.05f, 1.1f, q)) {
      vec3 off = flat(q.p - c.p);
      off = projPlane(off, norm(flat(q.d)));
      c.v += off * (9.f * dt);
      c.v.y -= 11 * dt;
    }
    return false;  // a little help lining up
  }
  void grindOn(const RailAt &q) {
    float along = dot(c.v, q.d);
    vec3 dd = q.d * sgn(along), rr{-dd.z, 0, dd.x};
    float a = wrapPi(b.yaw - atan2f(dd.z, dd.x));
    if (fabsf(a) > PI / 2) a = wrapPi(a + PI);
    const Rail &rl = W.rails[q.i];
    float off = dot(c.p - q.p, rr);
    b.gSide = rl.side ? (rl.side * sgn(along) > 0 ? -1.f : 1.f) : off >= 0 ? 1.f : -1.f;  // which side the bike hangs on
    b.mode = BM_GRIND;
    b.rail = q.i;
    b.gs = q.s;
    b.gv = std::max(2.8f, fabsf(along));
    b.gT = 0;
    b.bal = 0;
    b.balV = 0;
    b.snap = c.p;
    ease();
    int st = (int)c.in.steer;
    bool fw = down(K_UP) && !b.wOld, bk = down(K_DOWN);
    b.gType = fabsf(a) > .8f ? 5 : bk ? 1 : fw ? 2 : st && st * b.gSide < 0 ? 3 : st ? 4 : 0;
    static const char *N[] = {"Double Peg", "Icepick", "Toothpick", "Feeble", "Smith", "Sprocket Slide"};
    static const float P[] = {120, 220, 260, 200, 220, 240};
    if (me) {
      bikeCue(2);
      landedTurns();
      const bool again = bikeAgain(q.i);
      bikeTrick(N[b.gType], P[b.gType] * (again ? .5f : 1), !again);
    }
    bikeSfx(c, SX_CLANK, .6f, .9f);
    fx.sparks(q.p, c.v, 8);
    b.ex[BX_BARS] = b.ex[BX_WHIP] = b.barGo = b.whipGo = 0;
    b.hold = 0;
  }
  void landedTurns() {
    int h = (int)roundf(fabsf(b.turn) / PI);
    if (h >= 1 && b.airT > .2f) bikeTrick(fmt("%d In", h * 180), 90 * h);
    b.turn = 0;
  }
  void grind() {
    const Rail &q = W.rails[b.rail];
    vec3 d, p;
    if (q.p.size() > 1) p = q.at(b.gs, &d);
    if (q.p.size() < 2 || len(p - c.p) > 4) {
      offRail(0, {0, 0, 0}, false);
      return;
    }  // its street was unloaded, or something knocked the thing over
    float dir = 1;
    if (dot(d, yawDir(b.railYaw)) < 0 && b.gT > 0) dir = -1;
    if (b.gT <= 0) dir = sgn(dot(c.v, d));
    d = d * dir;
    b.railYaw = atan2f(d.z, d.x);
    b.gT += dt;
    b.gv += (-BG * d.y * .8f - .55f) * dt;
    b.gs += dir * b.gv * dt;
    vec3 rr = norm(cross(flat(d), vec3{0, 1, 0}));
    float hard = .8f + b.gT * .30f, drift = sinf(b.gT * 2.7f + c.gen + b.rail) * .5f + sinf(b.gT * 4.3f) * .3f;
    b.balV = damp(b.balV, (b.bal * 1.6f + drift * .5f) * hard, 6, dt);
    b.bal += (b.balV + (b.gT > .15f ? c.in.steer * 2.3f : 0)) * dt;
    if (me) bikeHold(140, dt);
    b.scrape += dt;
    bool metal = q.surf == SF_METAL;
    if (metal && bikeNear(c))
      for (int n = fx.rate(9, 46, dt); n > 0; n--) fx.sparks(p + rr * (b.gSide * .04f), d * (-b.gv * .3f), 1);
    static const float Y[] = {0, .06f, -.05f, -.22f, .20f, 1.35f}, T[] = {0, .52f, -.46f, .10f, -.10f, 0}, H[] = {-.225f, -.225f, -.225f, -.18f, -.18f, .02f};
    int g_ = b.gType;
    float out = b.gType == 5 ? 0 : .115f;
    b.yaw = atan2f(d.z, d.x) + Y[g_] * b.gSide;
    b.th = damp(b.th, asinf(clampf(d.y, -1, 1)) + T[g_], 12, dt);
    b.ln = b.bal * .38f + (g_ == 5 ? 0 : -b.gSide * .06f);
    b.bank = 0;
    b.lnV = b.thV = b.yawV = 0;
    b.s = b.gv;
    b.vl = 0;
    float px = g_ == 1 || g_ == 3 ? s.axR : g_ == 2 || g_ == 4 ? s.axF : 0;
    vec3 want = p + rr * (b.gSide * out);
    pose();
    vec3 peg = qrot(rot(b.ln), {px, s.wheelR + H[g_] + .225f, 0});
    want = want - peg + vec3{0, .02f, 0};
    if (g_ != 0 && g_ != 5) want += d * (px * cosf(b.th));
    float e = sat(b.gT / .10f);
    c.p = lerp(b.snap + d * (b.gv * b.gT), want, e);
    c.v = d * b.gv;
    c.contact[0] = c.contact[2] = false;
    if (c.in.jump)
      b.crouch = std::min(1.f, b.crouch + dt / .30f);
    else if (b.crouch > 0) {
      float ch = b.crouch;
      b.crouch = 0;
      offRail(2.6f + 2.4f * ch, rr * (c.in.steer * 1.6f + b.gSide * .5f), true);
      return;
    }
    if (fabsf(b.bal) > 1) {
      offRail(1.0f, rr * (sgn(b.bal) * 1.6f), false);
      if (b.gv > 7) {
        fall(b.gv * .6f, "Lost the grind!");
      }
      return;
    }
    if ((!q.closed && (b.gs <= 0 || b.gs >= q.total)) || b.gv < .9f) {
      offRail(1.3f, rr * (b.gSide * .4f), false);
      return;
    }
    vec3 v0 = c.v, n;
    bool jam;
    float hit = walls(n, jam);
    if (hit > 3 && dot(n, d) < -.5f) {
      if (hit > t.wall) {
        thrown(hit, "Slammed!", {0, 2, 0}, rr * -4.f);
        return;
      }
      c.v = v0 * .2f;
      offRail(1, rr * b.gSide, false);
    }
  }
  void offRail(float up, vec3 side, bool pop) {
    if (me) bikeCue(5);
    b.lastRail = b.rail;
    b.noGrind = pop ? .25f : .5f;
    b.rail = -1;
    c.v = c.v + side + vec3{0, up, 0};
    b.th = clampf(b.th, -.4f, .5f);
    b.s = dot(c.v, F());
    toAir(pop);
    ease();
    if (pop) bikeSfx(c, SX_POP, .5f, .85f);
  }

  // ---- riding along a wall ----
  bool wallRide(vec3 v0) {
    vec3 n = norm(c.v - v0);
    n = flat(n);
    if (len(n) < .7f || !down(K_OLLIE) || b.vert || b.airT < .08f) return false;
    n = norm(n);
    vec3 al = projPlane(v0, n);
    al = flat(al);
    float sp = len(al);
    if (sp < 3.2f || c.p.y < W.ground(c.p.x, c.p.z, c.p.y).y + .35f) return false;
    vec3 p = c.p + vec3{0, .6f, 0};
    if (W.ray(p, -n, 1.6f, true) > 1.5f) return false;
    b.mode = BM_WALL;
    b.wn = n;
    b.wallT = 0;
    b.yaw = atan2f(al.z, al.x);
    c.v = norm(al) * sp + vec3{0, std::max(v0.y, 1.4f), 0};
    ease();
    bikeCue(2);
    bikeTrick("Wall Ride", 300);
    bikeSfx(c, SX_CURB, .6f);
    return true;
  }
  void wall() {
    b.wallT += dt;
    c.v.y -= BG * .42f * dt;
    vec3 n = b.wn, p = c.p + n * .4f + vec3{0, .25f, 0};
    float d = W.ray(p, -n, 1.4f, true);
    c.p += c.v * dt;
    bikeHold(260, dt);
    quat q = qbasis(norm(c.v + vec3{0, .4f, 0}), norm(n + vec3{0, .35f, 0}));
    b.blend = std::min(1.f, b.blend + dt * 7);
    c.q = qlerp(b.q0, q, smooth(0, 1, b.blend));
    Ground gr = W.ground(c.p.x, c.p.z, c.p.y + .1f);
    if (d < 1.3f) c.p += -n * (std::min(d - .42f, .06f));
    bool go = !down(K_OLLIE);
    if (go || d > 1.3f || b.wallT > 1.1f || c.p.y < gr.y + .1f) {
      vec3 out = n * (go ? 3.0f : 1.6f) + vec3{0, go ? 3.2f : .6f, 0};
      c.v += out;
      b.yaw = atan2f(c.v.z, c.v.x);
      b.th = 0;
      b.ln = 0;
      b.thV = b.lnV = 0;
      b.noGrind = 0;
      toAir(go);
      ease();
      if (go) bikeSfx(c, SX_POP, .5f, .85f);
    }
  }

  // ---- on its own: a rigid body on a dozen contact points ----
  void tumble() {
    if (b.sleep > .6f) {
      c.v = c.w = {0, 0, 0};
      return;
    }
    const vec3 I{.10f, .42f, .40f};
    const float R = s.wheelR;
    const vec3 P[] = {{s.axF, 0, 0},
                      {s.axF + R, R, 0},
                      {s.axF, 2 * R, 0},
                      {s.axR, 0, 0},
                      {s.axR - R, R, 0},
                      {s.axR, 2 * R, 0},
                      {g.grip.x, g.grip.y, g.grip.z + .05f},
                      {g.grip.x, g.grip.y, -g.grip.z - .05f},
                      {-.15f, bmx ? .28f : g.foot.y, bmx ? .20f : s.half.z * .75f},
                      {-.15f, bmx ? .28f : g.foot.y, bmx ? -.20f : -s.half.z * .75f},
                      {s.seat.x - .2f, s.seat.y, 0},
                      {.1f, s.seat.y + .05f, 0},
                      {0, .12f, 0}};
    c.v.y -= BG * dt;
    c.v *= expf(-.05f * dt);
    c.w *= expf(-.35f * dt);
    float cy = s.cgY * .9f;
    vec3 cg = c.at({0, cy, 0}) + c.v * dt;
    float wl = len(c.w);
    if (wl > 14) c.w *= 14 / wl;
    c.q = qnorm(qmul(qaxis(norm(c.w + vec3{0, 1e-6f, 0}), len(c.w) * dt), c.q));
    int touch = 0;
    float worst = 0;
    auto invI = [&](vec3 x) {
      vec3 l = qrot(qconj(c.q), x);
      return qrot(c.q, vec3{l.x / I.x, l.y / I.y, l.z / I.z});
    };
    for (int it = 0; it < 2; it++)
      for (const vec3 &q : P) {
        vec3 r = qrot(c.q, q - vec3{0, cy, 0}), p = cg + r;
        Ground gr = W.ground(p.x, p.z, std::max(p.y, cg.y) + .25f);
        float pen = gr.y - p.y;
        if (pen <= 0) continue;
        touch++;
        cg.y += pen * (it ? .3f : .5f);
        vec3 n = gr.n, vr = c.v + cross(c.w, r);
        float vn = dot(vr, n);
        if (vn < 0) {
          worst = std::max(worst, -vn);
          float rn = 1 + dot(cross(invI(cross(r, n)), r), n), j = -vn * (vn < -2 ? 1.22f : 1.f) / rn;
          vec3 J = n * j, vt = vr - n * vn;
          float tl = len(vt);
          if (tl > .01f) {
            vec3 td = vt / tl;
            float rt = 1 + dot(cross(invI(cross(r, td)), r), td);
            J -= td * std::min(tl / rt, j * .55f + BG * dt * .16f);
          }
          c.v += J;
          c.w += invI(cross(r, J));
        }
      }
    for (float x : {0.f, s.axF, s.axR}) {
      vec3 p = cg + qrot(c.q, {x, x != 0 ? R - cy : 0, 0}) - vec3{0, .3f, 0}, p0 = p, n;
      if (!W.collide(p, x != 0 ? R * .9f : .34f, .25f, .7f, n)) continue;
      cg.x += p.x - p0.x;
      cg.z += p.z - p0.z;
      float vn = dot(c.v, n);
      if (vn < 0) {
        c.v -= n * (vn * 1.3f);
        c.w = c.w * .8f + cross(vec3{0, 1, 0}, n) * (vn * -.4f);
        worst = std::max(worst, -vn);
      }
    }
    vec3 ba = cg - qrot(c.q, {0, cy, 0});
    float top = std::max(W.ground(cg.x, cg.z, cg.y + .8f).y, W.ground(ba.x, ba.z, ba.y + .8f).y);
    bool stuck = top > cg.y - .05f;
    if (stuck) {
      cg.y += std::min(top - cg.y + .05f, 4 * dt);
      c.v.y = std::max(c.v.y, 0.f);
    }  // never left inside something
    c.p = cg - qrot(c.q, {0, cy, 0});
    b.scrape += dt;
    float sp = len(c.v);
    if (worst > 2.2f && b.scrape > .12f) {
      b.scrape = 0;
      bikeSfx(c, worst > 5 ? SX_CRASH : SX_CLANK, sat(worst / 10) * .6f + .1f, bmx ? 1.4f : 1);
    }
    if (touch && sp > 3 && !bmx && bikeNear(c))
      for (int i = fx.rate(10, sp * 5, dt); i > 0; i--) fx.sparks(cg - vec3{0, .3f, 0}, c.v, 1);
    b.still = sp < .5f ? b.still + dt : 0;
    if (touch && sp < 1.5f && b.still < 3 && c.dir({0, 1, 0}).y < -.45f) {
      c.w += c.dir({1, 0, 0}) * ((c.dir({0, 0, 1}).y < 0 ? -1.f : 1.f) * (bmx ? 60 : 26) * dt);
      b.sleep = 0;
      return;
    }  // bars and saddle are no place to come to rest, unless it is wedged there
    if (b.still > 3 || (touch && !stuck && sp < .5f && len(c.w) < .8f)) {
      b.sleep += dt;
      c.v *= .92f;
      c.w *= .90f;
    } else
      b.sleep = 0;
    if (c.p.y < W.ground(c.p.x, c.p.z, cg.y + .3f).y - 1.2f) {
      c.p.y = W.ground(c.p.x, c.p.z, 200).y + .3f;
      c.v = c.w = {0, 0, 0};
    }
  }

  // ---- everything the drawing needs that is not physics ----
  void dress() {
    float asp = fabsf(b.s), still = c.driver >= 0 && asp < .9f && b.mode == BM_ROLL ? 1.f : 0;
    bool air_ = b.mode == BM_AIR;
    auto &e = b.ex;
    e[BX_KICK] = damp(e[BX_KICK], b.mode == BM_TUMBLE ? 0 : c.driver < 0 ? 1.f : still * -1.f, 9, dt);
    e[BX_CROUCH] = damp(e[BX_CROUCH], air_ ? .12f + .5f * sat(1 - b.tl * 3) : std::max(b.crouch, sat((b.comp[1] / g.susR - .45f) * 1.3f) * .6f), 14, dt);
    e[BX_BACK] = damp(e[BX_BACK], b.man > 0 ? 1.f : b.man < 0 ? -.8f : c.in.brk > .5f && asp > 3 ? .25f : 0, 8, dt);
    bool pedal = bmx && b.mode == BM_ROLL && c.in.thr > 0 && c.driver >= 0 && !b.man && b.crouch <= 0;
    e[BX_RISE] = damp(e[BX_RISE],
                      bmx                                      ? (pedal && asp > 8.5f           ? .85f
                                                                  : b.mode != BM_ROLL || !pedal ? (asp > 1.2f || b.mode != BM_ROLL ? 1.f : 0)
                                                                  : asp < 4                     ? 1.f
                                                                                                : .45f)
                      : air_                                   ? .8f
                      : b.mode == BM_ROLL && fabsf(b.vy) > .7f ? .5f
                                                               : 0,
                      7, dt);
    e[BX_TUCK] = damp(e[BX_TUCK], bmx || b.man ? 0 : sat((asp - 16) / 18) * (c.in.brk > 0 ? 0 : 1.f), 3, dt);
    if (bmx) {
      float level = PI * roundf(b.crank / PI);
      if (pedal)
        b.crank += std::max(3.5f, asp / s.wheelR / 2.5f) * dt;
      else
        b.crank = damp(b.crank, level, 9, dt);
      e[BX_CRANK] = b.crank;
    }
    if (b.pose == BZ_TABLE)
      e[BX_TABLE] = smooth(0, 1, e[BX_POSE]) * (b.yawV < -.5f || c.in.steer < 0 ? -1.f : 1.f);
    else
      e[BX_TABLE] = damp(e[BX_TABLE], 0, 12, dt);
    if (b.pose == BZ_XUP) e[BX_BARS] = smooth(0, 1, e[BX_POSE]) * 2.5f;
    if (!air_) {
      e[BX_POSE] = std::max(0.f, e[BX_POSE] - dt / .15f);
      if (b.pose == BZ_XUP && e[BX_POSE] <= 0) e[BX_BARS] = 0;
    }
    if (e[BX_POSE] <= 0) b.pose = b.barGo - e[BX_BARS] > .1f ? BZ_BARSPIN : b.whipGo - e[BX_WHIP] > .1f ? BZ_WHIP : 0;
    float vis = c.driver < 0 ? .28f
                : asp > .8f  ? atanf(b.yawV * L() / std::max(asp, 1.2f) * sgn(b.s)) - b.lnV * .05f * sat(asp / 6) - b.slip * .5f
                             : c.in.steer * .45f;
    if (air_ || b.mode == BM_GRIND) vis = c.in.steer * .15f;
    c.steer = damp(c.steer, clampf(vis, -t.steer, t.steer), 14, dt);
    c.lean = b.ln + b.bank;
    b.cam = lerpAng(b.cam,
                    len(flat(c.v)) > 2 && b.mode != BM_TUMBLE ? atan2f(c.v.z, c.v.x) + (b.mode == BM_ROLL && b.s < 0 && !b.rev ? PI : 0)
                    : b.mode == BM_ROLL                       ? b.yaw
                                                              : b.cam,
                    1 - expf(-(b.vert ? 1.f : 7.f) * dt));
    bool burn = b.burn > 0;
    c.spin[0] += b.s / s.wheelR * dt;
    c.spin[2] += (burn ? 45.f : b.slid ? 0 : b.s / s.wheelR + (air_ && !bmx ? c.in.thr * 20 : 0)) * dt;
    c.spin[1] = c.spin[0];
    c.spin[3] = c.spin[2];
    c.susp[0] = c.susp[1] = sat(b.comp[0] / g.susF);
    c.susp[2] = c.susp[3] = sat(b.comp[1] / g.susR);
    c.slip[2] = burn ? 1 : fabsf(b.slip);
    c.thr = std::max(0.f, c.in.thr);
    if (!bmx) {
      static const float GR[] = {.24f, .40f, .56f, .72f, .87f, 1.02f};
      int n = k == 2 ? 1 : k == 1 ? 5 : 6;
      float f = k == 2 ? sat(asp / s.vmax) : asp / s.vmax;
      int gear = 0;
      while (gear + 1 < n && f > GR[gear + 6 - n] * .92f) gear++;
      if (gear + 1 != c.gear) {
        if (gear + 1 > c.gear && me) bikeSfx(c, SX_SHIFT, .16f, 1.2f);
        c.gear = gear + 1;
      }
      float hi = k == 0   ? 11500.f
                 : k == 1 ? 5600.f
                          : 8200.f,
            lo = k == 1 ? 850.f : 1300.f,
            want = burn   ? hi * .85f
                   : air_ ? lo + (hi - lo) * (.35f + .6f * c.thr)
                          : lo + (hi - lo) * std::min(1.f, k == 2 ? .35f * c.thr + f * .6f : f / GR[gear + 6 - n]);
      c.rpm = damp(c.rpm, c.engine ? want : 0, 9, dt);
    }
    c.lights = (c.in.brk > .1f || (c.in.hand && !bmx) ? VL_BRAKE : 0) | ((gEnv.lamps() || (c.engine && !bmx)) && c.driver >= 0 && !bmx ? VL_HEAD : 0) |
               (c.in.horn ? VL_HORN : 0);
  }

  void run() {
    if (b.gen != c.gen) {
      b = Bike();
      b.gen = c.gen;
      b.yaw = b.cam = c.yaw();
      b.s = dot(c.v, F());
      b.vl = dot(c.v, Rt());
      b.vy = c.v.y;
      b.lastV = c.v;
      b.lastP = c.p;
      b.lastQ = c.q;
      b.comp[0] = BIKE_SAG * g.susF;
      b.comp[1] = BIKE_SAG * g.susR;
      b.crank = PI;
      if (c.driver < 0 && len(c.v) > .6f) {
        b.mode = BM_TUMBLE;
        b.sleep = 0;
        if (len(c.w) < .5f) c.w = F() * (sgn(b.vl != 0 ? b.vl : 1.f) * 3.5f);
      } else if (c.driver >= 0 && (fabsf(b.vl) > 3.2f || fabsf(b.vy) > 2.5f || len(c.w) > 3.5f)) {
        thrown(len(c.v), "Knocked off!", {0, 1, 0}, len(c.w) > .5f ? c.w : F() * (sgn(b.vl != 0 ? b.vl : 1.f) * 4));
      }
    }
    if (len(c.p - b.lastP) > 2 || fabsf(c.q.x * b.lastQ.x + c.q.y * b.lastQ.y + c.q.z * b.lastQ.z + c.q.w * b.lastQ.w) < .9995f) {
      b.yaw = c.yaw();
      if (b.mode != BM_TUMBLE) {
        b.mode = BM_ROLL;
        b.th = 0;
        b.ln = 0;
        b.thV = b.lnV = 0;
        b.man = 0;
        b.vert = false;
        b.rail = -1;
        b.off = 0;
      }
    }  // somebody moved it
    vec3 dv = c.v - b.lastV;
    if (len(dv) > .01f || len(c.w - b.lastW) > 2) {
      if (b.mode == BM_TUMBLE)
        b.sleep = 0;
      else {
        b.s += dot(dv, F());
        b.vl += dot(dv, Rt());
        b.vy += dv.y;
        if (c.driver < 0 && (len(dv) > .8f || len(c.w - b.lastW) > 2.5f)) {
          b.mode = BM_TUMBLE;
          b.sleep = 0;
          if (len(c.w) < .8f) c.w = F() * (sgn(dot(dv, Rt()) != 0 ? dot(dv, Rt()) : 1.f) * 3.5f);
        } else if (bikeThrows(c, dv) || len(c.w - b.lastW) > 4)
          thrown(len(dv), "Knocked off!", {0, 1, 0}, len(c.w) > .5f ? c.w : F() * (sgn(dot(dv, Rt())) * 4));
      }
    }  // somebody hit it
    if (b.mode == BM_TUMBLE && c.driver >= 0) {
      b.fling = {0, 0, 0};
      b.over = -1;
      if (b.sleep > .1f || len(c.v) < 2) {
        b.yaw = c.yaw();
        b.mode = BM_ROLL;
        b.th = b.ln = b.thV = b.lnV = b.bank = b.s = b.vl = b.vy = 0;
        const float lie = W.ground(c.p.x, c.p.z, c.p.y + 1).y;
        c.p.y = clampf(c.p.y, lie, lie + .18f);
        c.v = c.w = {0, 0, 0};
        b.comp[0] = BIKE_SAG * g.susF;
        b.comp[1] = BIKE_SAG * g.susR;
        ease();
      }
    }  // picked up again
    if (c.driver < 0 && b.mode != BM_TUMBLE) {
      b.rest += dt;
      if (b.rest > .30f && (len(c.v) > 2.2f || b.mode != BM_ROLL)) {
        c.w = F() * 1.5f;
        b.mode = BM_TUMBLE;
        b.sleep = 0;
      }
    } else
      b.rest = 0;
    bool asleep = c.driver < 0 && b.mode == BM_ROLL && fabsf(b.s) < .05f && fabsf(b.vy) < .05f && b.off <= 0 && b.restill > .6f;
    if (c.driver < 0 && b.mode == BM_ROLL && fabsf(b.s) < .05f)
      b.restill += dt;
    else
      b.restill = 0;
    b.barAsk = hit(K_KICK) ? .22f : b.barAsk - dt;
    b.whipAsk = hit(K_HEEL) ? .22f : b.whipAsk - dt;  // a tap just before take-off still counts
    if (!asleep) switch (b.mode) {
        case BM_ROLL:
          roll();
          break;
        case BM_QUARTER:
          quarter();
          break;
        case BM_AIR:
          air();
          break;
        case BM_GRIND:
          grind();
          break;
        case BM_WALL:
          wall();
          break;
        default:
          tumble();
      }
    if (b.mode != BM_TUMBLE) {
      if (!(b.mode == BM_AIR && b.vert) && b.mode != BM_WALL) pose();
      c.w = {0, -b.yawV, 0};
    }
    dress();
    water();
    if (!(fabsf(c.p.x) < 1e5f && fabsf(c.p.y) < 1e5f && fabsf(c.p.z) < 1e5f && fabsf(c.q.w) <= 1.01f && fabsf(b.s) < 1e4f)) {
      const vec3 at = b.lastP;
      b = Bike();
      b.gen = c.gen;
      c.p = at;
      c.v = c.w = {0, 0, 0};
      c.q = quat();
    }
    b.lastP = c.p;
    b.lastV = c.v;
    b.lastW = c.w;
    b.lastQ = c.q;
  }
  void water() {
    float wy = waterY(c.p);
    if (c.p.y > wy - .15f) return;
    if (c.driver >= 0) {
      fx.splash({c.p.x, wy, c.p.z}, 3);
      bikeSfx(c, SX_SPLASH, .8f);
      gEvents.push(EV_SPLASH, c.p, len(c.v), c.id, c.driver);
      thrown(len(c.v), "Splash!", {0, 0, 0}, {.5f, 0, .5f});
    }
    c.engine = false;
    c.v *= expf(-2.5f * dt);
    c.w *= expf(-2 * dt);
    if (c.p.y < wy - 6) c.v = {0, 0, 0};
  }
};
// Turns the player's keys into controls. Call once per tick for the bike being ridden.
VehCtl bikeCtl(const Input &in, const Vehicle &c) {
  VehCtl k;
  // On gamepad, triggers exclusively control gas/pedal (RT) and brake/reverse (LT)
  // so Left Stick Y stays free for wheelie/manual balance and air flips.
  float gas = in.gamepad ? in.rt : std::max(in.down[K_UP] ? 1.f : 0.f, in.rt);
  float brk = in.gamepad ? in.lt : std::max(in.down[K_DOWN] ? 1.f : 0.f, in.lt);
  bool w = gas > .05f, s = brk > .05f;
  float sp = c.speed();
  k.thr = w ? gas : 0;
  if (s) {
    if (sp > .8f || w)
      k.brk = c.s().cls == VC_BICYCLE && gBikes[c.id].man > 0 ? 0 : brk;
    else
      k.thr = -.6f * brk;
  }
  float ds = (in.down[K_RIGHT] ? 1.f : 0) - (in.down[K_LEFT] ? 1.f : 0);
  k.steer = fabsf(in.lx) > fabsf(ds) ? in.lx : ds;
  k.horn = in.down[K_HORN];
  k.lean = in.down[K_MANUAL] || in.down[K_X] ? 1.f : 0;
  if (c.s().cls == VC_BICYCLE)
    k.jump = in.down[K_OLLIE];
  else
    k.hand = in.down[K_OLLIE];
  gBikeIn.in = in;
  gBikeIn.id = c.id;
  return k;
}
void bikeWake(Vehicle &c) {
  Bike &b = gBikes[c.id];
  if (b.gen != c.gen) {
    b = Bike();
    b.gen = c.gen;
    b.yaw = b.cam = c.yaw();
    b.lastP = c.p;
    b.lastQ = c.q;
    b.lastV = c.v;
    b.lastW = c.w;
    b.crank = PI;
  }
  b.mode = BM_TUMBLE;
  b.sleep = 0;
  b.still = 0;
}
int bikeFlags(const Vehicle &c) {  // Snap::flags for whoever rides it
  const Bike &b = gBikes[c.id];
  if (b.gen != c.gen) return SNF_GROUND;
  int f = b.mode == BM_ROLL || b.mode == BM_QUARTER ? SNF_GROUND : 0;
  if (b.mode == BM_GRIND) f |= SNF_GRIND | (b.rail >= 0 && W.rails[b.rail].surf == SF_METAL ? SNF_METAL : 0);
  if (b.mode == BM_WALL) f |= SNF_GRIND;
  if (b.man) f |= SNF_MANUAL;
  if (b.mode == BM_TUMBLE) f |= SNF_BAIL;
  if (c.in.brk > .1f) f |= SNF_BRAKE;
  return f;
}
void bikeWrite(const Vehicle &c, VehS &o) {
  Bike &b = gBikes[c.id];
  if (c.mode == VM_SIM && b.gen == c.gen) {
    for (int i = 0; i < BX_N; i++) o.ex[i] = b.ex[i];
    o.pose = (int16_t)b.pose;
    return;
  }
  const VehSpec &s = c.s();
  o.susp[0] = o.susp[1] = o.susp[2] = o.susp[3] = BIKE_SAG;
  if (c.mode == VM_PARKED) {
    o.ex[BX_KICK] = 1;
    o.steer = .30f;
    return;
  }
  float yaw = c.yaw(), sp = len(c.v);
  if (b.gen != c.gen) {
    b = Bike();
    b.gen = c.gen;
    b.railYaw = yaw;
  }
  float om = clampf(wrapPi(yaw - b.railYaw) * 120, -3, 3);
  b.railYaw = yaw;
  b.railLean = damp(b.railLean, atanf(sp * om / BG) * .9f, 5, 1 / 120.f);
  b.yaw = yaw;
  b.s = sp;
  b.lastP = c.p;
  b.lastQ = c.q;
  b.lastV = c.v;
  o.lean = b.railLean;  // on rails: the lean follows from how fast the lane turns
  o.q = qmul(c.q, qaxis({1, 0, 0}, b.railLean));
  o.steer = atanf(om * (s.axF - s.axR) / std::max(sp, 2.f));
  if (s.cls == VC_BICYCLE) {
    o.ex[BX_CRANK] = c.spin[2] / 2.5f;
    o.ex[BX_RISE] = sp > 6 ? .4f : 0;
  } else
    o.ex[BX_TUCK] = sat((sp - 18) / 18);
  o.ex[BX_KICK] = -sat(1.2f - sp);
}
// The whole snapshot entry of a bike, for whoever needs its rider before the garage writes its own.
VehS bikeSnap(const Vehicle &c) {
  VehS o;
  o.p = c.p;
  o.q = c.q;
  o.col = c.col;
  o.steer = c.steer;
  o.spinF = c.spin[0];
  o.spinR = c.spin[2];
  for (int k = 0; k < 4; k++) o.susp[k] = c.susp[k];
  o.lean = c.lean;
  o.rpm = c.rpm;
  o.kind = (int16_t)c.kind;
  o.gen = c.gen;
  o.broken = c.broken;
  o.lights = c.lights;
  o.driver = (int8_t)c.driver;
  bikeWrite(c, o);
  return o;
}

void bikeStep(Vehicle &c, float dt) {
  BikeSim(c, gBikes[c.id], dt).run();
  if (gBikeIn.id == c.id) memset(gBikeIn.in.hit, 0, sizeof gBikeIn.in.hit);
}
