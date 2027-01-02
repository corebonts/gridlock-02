#include "game.h"
// The board under a skater. What the class looks like is in skating.inl.
void Skater::animate() {
  const float s = len(vel), sg = (float)stance;
  const bool reg = stance > 0, air = st == SK_AIR;
  const int fr = reg ? P_LX : P_RX, bk = reg ? P_RX : P_LX, fa = reg ? P_ALX : P_ARX, ba = reg ? P_ARX : P_ALX;  // front and back foot and arm in the pose
  const vec3 u = up, F = norm(projPlane(yawDir(boardYaw()), u));
  if (fade < DT * 3.5f) rig = Rig();  // fresh start after a respawn

  // ---- board
  float pit = 0, roll = 0;
  if (air && popped) pit = (flip ? .92f : 1.30f) * pitchV * smooth(-.012f, .05f, airT) - .13f * smooth(.22f, .42f, airT) * smooth(.10f, .30f, tl);
  if (manual) pit = .27f + mBal * .10f;
  if (st == SK_GRIND) pit = gType == 1 ? .26f : gType == 2 ? -.26f : gType == 5 ? .10f : 0;
  pit *= sg;
  roll = st == SK_GROUND ? steer * .13f * sat(s / 3) * sg : st == SK_GRIND ? bal * .20f : 0;
  qv = qlerp(qv, qmul(qmul(qbasis(F, u), qaxis({0, 0, 1}, pit)), qaxis({1, 0, 0}, roll)), 1 - expf(-30 * DT));
  vec3 base = pos + vec3{0, visY, 0};
  if (manual) base += u * sinf(fabsf(pit)) * .215f;
  if (st == SK_GRIND) {
    base -= u * (gType == 0 ? .045f : gType <= 2 ? .045f - sinf(.26f) * .215f : DECK_Y - .020f);
    if (gType == 5) base -= F * (sg * .27f);
  }
  if (air && popped && airT < .3f) {  // the tail snaps off the ground instead of sinking into it
    float low = 0;
    for (float x : {-1.f, 1.f})
      for (vec3 q : {vec3{x * .39f, DECK_Y + .035f, 0}, vec3{x * .215f, 0, 0}}) low = std::min(low, dot(qrot(qv, q), u));
    base += u * std::max(0.f, -low - std::max(0.f, pos.y - W.ground(pos.x, pos.z, pos.y + .22f).y));
  }
  auto ramp = [&](float &x, bool on) {
    x = clampf(x + (on && tl > .19f ? DT : -DT) / .20f, 0, 1);
    return smooth(0, 1, x);
  };
  const float gi = ramp(rig.indy, air && grab == 1), gm = ramp(rig.method, air && grab == 2);
  quat dq = qv;
  vec3 side = qrot(qv, {0, 0, 1});
  if (gi + gm > .001f) {
    dq = qmul(qmul(qv, qaxis({0, 1, 0}, sg * (.30f * gm - .12f * gi))), qmul(qaxis({0, 0, 1}, sg * .16f * gi), qaxis({1, 0, 0}, 1.10f * gm - .24f * gi)));
    base += side * (-.20f * gm) + u * (.10f * gm);
  }
  bpos = base;
  bq = dq;
  float fp = 0, fe = 0;
  if (flip) {  // the board turns under the feet, then waits for them
    fp = sat(flipT / flipDur);
    float a = sat(fp / .86f);
    fe = lerp(a, smooth(0, 1, a), .5f) * flipN;
    rig.twirl = fe = std::max(fe, rig.twirl);
    quat f =
        qmul(qaxis({0, 1, 0}, -TAU * flip->shove * fe * sg), qmul(qaxis({0, 0, 1}, TAU * flip->pitch * fe * sg), qaxis({1, 0, 0}, -TAU * flip->roll * fe)));
    vec3 ctr{0, DECK_Y, 0}, off{0, -.07f * sinf(PI * a), 0};
    if (flip->pitch != 0) {
      ctr = {-.20f * sg, DECK_Y + .02f, 0};
      off = {0, .03f * sinf(PI * a), .17f * smooth(0, .22f, a) * smooth(1, .78f, a)};
    }
    bq = qmul(qv, f);
    bpos = base + qrot(qv, ctr + off) - qrot(bq, ctr);
  } else
    rig.twirl = 0;
  if (boardRev) bq = qmul(bq, qaxis({0, 1, 0}, PI));

  // ---- body targets
  Pose t = restPose();
  float k = 13;
  auto set = [&](int foot, float x, float y, float z, float yaw, float pitch = 0, float rl = 0) {
    t[foot] = x * sg;
    t[foot + 1] = y;
    t[foot + 2] = z;
    t[foot + 3] = yaw * sg;
    t[foot + 4] = pitch;
    t[foot + 5] = rl * sg;
  };
  auto arm = [&](int a, float fwd, float upw, float out) {
    t[a] = fwd * sg;
    t[a + 1] = upw;
    t[a + 2] = out;
  };
  set(fr, .20f, 0, 0, .50f);
  set(bk, -.25f, 0, 0, .06f);
  t[P_TWIST] = .55f * sg;
  t[P_HIPTW] = .12f * sg;
  if (st == SK_GROUND) {
    float v = sat(s / 8), ln = sat(s / 5), c = fabsf(steer) * ln, toe = steer * sg;
    t[P_CROUCH] = .15f + .08f * v + .15f * c + .16f * (1 - n.y);
    t[P_BEND] = .20f + .12f * v + .08f * c + (toe > 0 ? .10f : -.06f) * c;
    t[P_TWIST] += steer * .30f;
    t[P_SHZ] = toe * ln * .035f;
    arm(fa, .17f + .10f * c, -.43f + .24f * c, .12f);
    arm(ba, -.15f - .10f * c, -.44f + .24f * c, .09f);
    if (s < .3f && !charging) {
      float b = sinf(tick * .016f);
      t[P_CROUCH] = .075f + .008f * b;
      t[P_BEND] = .13f;
      t[P_TWIST] = .42f * sg;
      arm(fa, .07f, -.505f + .004f * b, .09f);
      arm(ba, -.06f, -.505f + .004f * b, .08f);
    }
    if (crouch > .02f) {
      float w = smooth(0, .35f, crouch);
      set(fr, lerp(.20f, .09f, w), 0, -.01f, .40f);
      set(bk, lerp(-.25f, -.315f, w), 0, .0f, .02f, -.10f * w);
      t[P_CROUCH] = std::max(t[P_CROUCH], .24f + .50f * crouch);
      t[P_BEND] = .24f + .56f * crouch;
      t[P_TWIST] = lerp(.55f, .32f, w) * sg;
      arm(fa, .20f, lerp(-.43f, -.40f, w), .16f);
      arm(ba, -.26f, lerp(-.44f, -.34f, w), -.02f);
    }
    if (landT < .45f) {
      float a = landAmt * powf(1 - landT / .45f, 1.4f);
      t[P_CROUCH] = std::max(t[P_CROUCH], .22f + .56f * a);
      t[P_BEND] += .42f * a;
      t[fa] += .16f * a * sg;
      t[ba] -= .16f * a * sg;
      t[fa + 1] += .32f * a;
      t[ba + 1] += .30f * a;
      k = 24;
    }
    if (towA > .01f) {
      float w = towA;
      t[P_CROUCH] = lerp(t[P_CROUCH], .46f, w);
      t[P_BEND] = lerp(t[P_BEND], .34f, w);
      t[P_TWIST] = lerp(t[P_TWIST], .95f * sg, w);
      t[P_SHX] = -.10f * w * sg;
      arm(ba, -.34f, lerp(-.40f, -.16f, w), .16f);
    }
    if (manual) {
      set(fr, .18f, 0, 0, .42f);
      set(bk, -.315f, 0, 0, .05f);
      t[P_CROUCH] = .30f;
      t[P_BEND] = .30f;
      t[P_SHX] = -.12f * sg;
      arm(fa, .43f, -.10f + mBal * .22f, .10f);
      arm(ba, -.40f, -.10f - mBal * .22f, .06f);
    }
  }
  if (air) {
    float tuck = popped || vert ? smooth(.03f, .20f, airT) * smooth(.03f, .22f, tl) : .30f * smooth(0, .15f, airT), big = sat((airT + tl - .75f) / .5f);
    t[P_CROUCH] = lerp(.17f, .66f - .06f * big, tuck);
    t[P_BEND] = .20f + .42f * tuck;
    t[P_TWIST] = .42f * sg + clampf(spinV * .09f, -.6f, .6f);
    float in = .10f * sat(fabsf(spinV) / 6);
    arm(fa, .31f - in, lerp(-.30f, -.19f, tuck), .20f);
    arm(ba, -.36f + in, lerp(-.26f, .02f, tuck), .0f);
    k = 19;
    set(fr, .215f, 0, 0, .46f);
    set(bk, -.265f, 0, 0, .05f);
    if (popped && airT < .26f && !flip) {  // pop, drag the side of the front shoe up the grip, level out
      float d = smooth(.02f, .17f, airT);
      set(fr, lerp(.09f, .255f, d), .012f * sinf(PI * d), 0, .34f, -.10f, .62f * sinf(PI * sat(d * .9f + .1f)));
      set(bk, -.315f, 0, 0, .03f, -.50f * smooth(.13f, .03f, airT));
      if (airT < .06f) {
        t[P_CROUCH] = .06f;
        t[P_BEND] = .22f;
        arm(fa, .30f, -.10f, .20f);
        arm(ba, -.32f, -.02f, .10f);
        k = 30;
      } else
        k = 22;
    }
    if (flip) {
      float l = powf(std::max(0.f, sinf(PI * sat(fp / .93f))), .65f), kick = smooth(.02f, .20f, fp) * smooth(.62f, .34f, fp);
      t[P_CROUCH] = .60f;
      t[P_BEND] = .52f;
      float fy = .20f * l, by = .165f * l, fx = .215f, fz = 0, bx = -.265f, bz = 0, fpt = -.12f * l, bpt = -.16f * l, frl = 0;
      if (flip->roll > 0) {
        fz = -.17f * kick;
        fx += .13f * kick;
        fpt -= .45f * kick;
        frl = .35f * kick;
      }
      if (flip->roll < 0) {
        fz = .20f * kick;
        fx += .12f * kick;
        fpt += .38f * kick;
      }
      if (flip->shove > 0) {
        bz = -.17f * kick;
        by += .03f * kick;
        bpt -= .3f * kick;
      }
      if (flip->shove < 0) {
        bz = .12f * kick;
        fx += .05f * kick;
        fy += .05f * l;
      }
      if (flip->pitch != 0) {
        by = .055f * l;
        fy = .30f * l;
        fx = .30f;
        bpt = -.35f * l;
        t[P_CROUCH] = .52f;
      }
      set(fr, fx, fy, fz, .40f, fpt, frl);
      set(bk, bx, by, bz, .05f, bpt);
      float sway = sinf(PI * fp);
      arm(fa, .30f + .06f * sway, -.20f + .05f * sway, .20f);
      arm(ba, -.33f - .05f * sway, -.02f + .10f * sway, -.03f);
      k = 30;
    } else if (catchT < .16f) {
      t[P_CROUCH] = std::min(t[P_CROUCH], .50f);
      k = 30;
    }
    if (gi > .01f) {
      t[P_CROUCH] = lerp(t[P_CROUCH], .88f, gi);
      t[P_BEND] = lerp(t[P_BEND], .95f, gi);
      t[P_TWIST] = lerp(t[P_TWIST], .12f * sg, gi);
      arm(fa, .44f, .22f, .02f);
      k = 18;
    }
    if (gm > .01f) {
      t[P_CROUCH] = lerp(t[P_CROUCH], .70f, gm);
      t[P_BEND] = lerp(t[P_BEND], -.10f, gm);
      t[P_SHZ] = .30f * gm;
      t[P_TWIST] = lerp(t[P_TWIST], .30f * sg, gm);
      arm(ba, -.36f, .32f, .12f);
      k = 18;
    }
    if (tl < .15f && airT > .15f) {
      t[P_CROUCH] = .20f;
      t[P_BEND] = .26f;
      k = 22;
    }
  }
  if (st == SK_GRIND) {
    float w = bal * .34f;
    t[P_CROUCH] = .40f + .26f * crouch;
    t[P_BEND] = .36f + .20f * crouch;
    arm(fa, .40f, -.18f - w * sg, .14f);
    arm(ba, -.42f, -.10f + w * sg, .02f);
    if (gType == 1) {
      t[P_SHX] = -.13f * sg;
      set(bk, -.30f, 0, 0, .05f);
    }
    if (gType == 2) {
      t[P_SHX] = .13f * sg;
      set(fr, .27f, 0, 0, .45f);
    }
    if (gType >= 3) {
      bool ahead = dot(side, vel) > 0;
      t[P_TWIST] = (ahead ? .10f : .85f) * sg;
      t[P_HIPTW] = (ahead ? 0 : .3f) * sg;
      t[P_CROUCH] = .46f + .2f * crouch;
      t[P_BEND] = ahead ? .22f : .40f;
      if (gType == 5) {
        t[P_SHX] = .20f * sg;
        set(fr, .29f, 0, 0, .35f);
        set(bk, -.16f, 0, 0, .05f);
      }
    }
    if (landT < .3f) t[P_CROUCH] = std::max(t[P_CROUCH], .64f * (1 - landT));
  }

  // ---- the pushing or braking foot leaves the board; while it is planted it is pinned to the ground, not to the skater
  bool braking = st == SK_GROUND && brakeT > 0 && s > .2f, pushing = st == SK_GROUND && pushT >= 0;
  auto local = [&](vec3 w) { return qrot(qconj(qv), w - base) - vec3{0, DECK_Y, 0}; };
  float pin = 0;
  vec3 pinP;
  if (pushing) {
    if (rig.lastPush < 0) {
      rig.cycled = false;
      rig.down = false;
    }
    if (pushT < rig.lastPush) {
      rig.cycled = true;
      rig.down = false;
    }
    const float c0 = rig.cycled ? .18f : .25f, c1 = c0 + std::min(.28f, .76f / std::max(s, .5f)), a = pushT;
    float fwd;  // fwd: how far the pushing leg is in front, -1..1
    if (a < c0) {
      float q = smooth(rig.cycled ? 0 : .10f, c0, a);
      fwd = lerp(rig.cycled ? 0.f : -.6f, 1, q);
      set(bk, lerp(-.12f, .36f, q), lerp(-.01f, -DECK_Y, powf(q, 2.5f)), .20f, 1.36f, .16f * q);
      k = 26;
    } else if (a < c1) {
      float q = (a - c0) / (c1 - c0);
      fwd = 1 - 2 * q;
      if (!rig.down) {
        rig.down = true;
        rig.plant = base + qrot(qv, {pose[bk], 0, pose[bk + 2]});
        rig.plant.y = W.ground(rig.plant.x, rig.plant.z, pos.y + .25f).y;
      }
      pin = 1;
      pinP = local(rig.plant);
      set(bk, .3f, 0, .2f, 1.36f, lerp(.10f, 0, sat(q * 4)) - .75f * powf(sat((q - .35f) / .65f), 1.5f));
      k = 26;
    } else {
      if (rig.down) {
        rig.down = false;
        rig.vel[bk] *= .3f;
      }
      float q = smooth(c1, c1 + .14f, a), b = smooth(.56f, .78f, a);
      fwd = lerp(-1, 0, b);
      set(bk, lerp(lerp(-.42f, -.52f, q), -.12f, b), lerp(lerp(-DECK_Y, .05f, q), .0f, b), .20f, 1.30f, lerp(-1.05f, -.25f, b));
      k = 20;
    }
    float dn = smooth(c0 - .08f, c0, a) * smooth(c1 + .12f, c1, a);
    set(fr, .17f, 0, -.01f, 1.12f);
    t[P_CROUCH] = .20f + .10f * dn;
    t[P_BEND] = .44f + .08f * dn;
    t[P_TWIST] = (1.20f + .18f * fwd) * sg;
    t[P_HIPTW] = (1.15f - .14f * fwd) * sg;
    t[P_SHX] = .20f * sg;
    t[P_SHZ] = .065f;
    arm(fa, .10f + .30f * fwd, -.42f + .05f * fabsf(fwd), -.15f);
    arm(ba, .10f - .30f * fwd, -.42f + .05f * fabsf(fwd), .17f);
    rig.lastPush = a;
  } else {
    rig.lastPush = -1;
    rig.down = false;
  }
  if (braking) {
    set(bk, -.10f, -DECK_Y, .215f, 1.25f, .14f);
    set(fr, .17f, 0, -.01f, .95f);
    t[P_CROUCH] = .34f;
    t[P_SHX] = .06f * sg;
    t[P_SHZ] = .07f;
    t[P_BEND] = .24f;
    t[P_TWIST] = 1.0f * sg;
    t[P_HIPTW] = .95f * sg;
    arm(fa, .24f, -.30f, .02f);
    arm(ba, -.22f, -.24f, .26f);
    k = 15;
  }

  // critically damped springs: every joint eases in as well as out
  for (int i = 0; i < P_GRAB; i++) {
    float w = k * (i >= P_ALX ? (pushing ? .80f : 1.25f) : i >= P_LX && (pushing || flip) ? 2.3f : 1.9f);
    if (pin > 0 && (i == bk || i == bk + 1 || i == bk + 2)) {
      float to = i == bk ? pinP.x : i == bk + 1 ? damp(pose[i], pinP.y, 45, DT) : pinP.z;
      rig.vel[i] = (to - pose[i]) / DT;
      pose[i] = to;
      continue;
    }
    rig.vel[i] = (rig.vel[i] + w * w * (t[i] - pose[i]) * DT) / (1 + 2 * w * DT);
    pose[i] += rig.vel[i] * DT;
  }
  pose[P_GRAB] = (gi > gm ? gi : gm > 0 ? -gm : -smooth(.3f, 1, towA)) * sg;
  if (tow < 0) towA = damp(towA, 0, 12, DT);
  for (int q : {(int)P_LX, (int)P_RX}) {
    float z = fabsf(pose[q + 2]), in = smooth(.18f, .12f, z) * smooth(.52f, .44f, fabsf(pose[q]));
    pose[q + 1] = std::max(pose[q + 1], lerp(-DECK_Y, 0, in));
    if (st != SK_GROUND) pose[q + 1] = std::max(pose[q + 1], 0.f);
  }  // a foot steps over the edge of the deck, never through it

  // ---- balance axis: square to the ground along the roll, upright and leaning into the turn across it
  vec3 rt = norm(cross(yawDir(yaw), vec3{0, 1, 0})), fw = fwd(), want;
  if (st == SK_GROUND) {
    vec3 v{0, 1, 0};
    want = norm(v - fw * (dot(v, fw) * .94f * sat(s / 3)) + rt * (steer * .40f * sat(s / 6)));
  } else
    want = st == SK_GRIND ? norm(up + rt * bal * .50f) : vert ? up : norm(up + vec3{0, .8f, 0});
  rig.bodyV = (rig.bodyV + (want - body) * (22.f * 22 * DT)) / (1 + 44 * DT);
  body = norm(body + rig.bodyV * DT);
  vec3 gp = bpos + qrot(dq, {(gi > gm ? -.03f : .05f) * sg, DECK_Y, gi > gm ? .103f : -.103f});
  if (gi + gm < .01f && towA > .01f) gp = towP;
  sk = skaterSkel(pose, base, dq, body, look, gp);
}
void Skater::beginRec() {
  if (!cb.on && !(rec.valid && st == SK_AIR)) {
    rec = TrickRec();
    rec.valid = true;
    rec.t0 = tick;
  }
}
std::string Skater::comboTitle() const {
  std::string t;
  for (size_t i = 0; i < cb.names.size() && i < 6; i++) t += (i ? " + " : "") + cb.names[i];
  if (cb.names.size() > 6) t += " ...";
  return t;
}
// The same trick again within the last few is worth less each time, and its third showing in a combo adds no multiplier.
void Skater::trick(const std::string &name, float pts, bool fresh) {
  if (!cb.on) {
    cb = Combo();
    cb.on = true;
    tired = 0;
    bare = 0;
  }
  float k = std::max(.4f, powf(.82f, (float)std::count(recent.begin(), recent.end(), name)));
  recent.push_back(name);
  if (recent.size() > 14) recent.erase(recent.begin());
  int p = std::max(5, (int)lroundf(pts * k / 5) * 5);
  cb.base += p;
  if (fresh && std::count(cb.names.begin(), cb.names.end(), name) < 2) cb.mult++;
  cb.names.push_back(name);
  cb.timer = COMBO_T;
  popup(name + "  +" + std::to_string(p), {1, .95f, .82f, 1}, 26);
}
void Skater::bank() {
  if (!cb.on) return;
  long v = (long)cb.base * std::max(1, cb.mult);
  score += v;
  best = std::max(best, v);
  int m = cb.mult;
  lastBankT = 0;
  last.title = rec.title = comboTitle();
  last.pts = rec.pts = v;
  if (v >= 100) {
    const char *w = v >= 20000 ? "LEGENDARY!  " : v >= 8000 ? "UNREAL!  " : v >= 2500 ? "SICK!  " : v >= 900 ? "SOLID!  " : v >= 300 ? "NICE!  " : "";
    banner = m > 1 ? fmt("%s%s x %d = %s", w, commas((long)cb.base).c_str(), m, commas(v).c_str()) : fmt("%s+%s", w, commas(v).c_str());
    bannerT = 0;
    bannerKind = v >= 2500 ? 2 : 1;
  }
  if (v >= 300) snd.play(SX_BANK, .5f, 0, v >= 2500 ? 1.19f : 1);
  if (v >= 1500)
    life.cheer(pos, sat(v / 6000.f + .3f));
  else if (v >= 100)
    life.admire(pos);
  cb = Combo();
  manNew = true;
}
void Skater::saveRec(bool bail, const char *why) {
  if (!rec.valid) return;
  rec.t1 = tick;
  rec.bail = bail;
  rec.title = comboTitle();
  if (rec.title.empty()) rec.title = why;
  rec.pts = (long)cb.base * std::max(1, cb.mult);
  last = rec;
}
int Skater::quarterAt(vec3 p) {
  int r = -1;
  W.near(p.x, p.z, .1f, [&](int i, const Solid &o) {
    float u, v;
    if (o.t == SOL_QUARTER && o.local(p.x, p.z, u, v)) {
      r = i;
      return true;
    }
    return false;
  });
  return r;
}
// Push p out of walls. Overlap that this tick's motion did not cause (a riser just dropped off) eases out instead of jumping.
bool Skater::walls(vec3 &p, float rad, float step, float h, vec3 &wn, int ignore) const {
  vec3 q = p;
  if (!W.collide(q, rad, step, h, wn, ignore)) return false;
  vec3 d = q - p;
  float l = len(d), mx = .015f + 1.2f * DT * std::max(0.f, -dot(vel, wn));
  if (l > mx) d *= mx / l;
  p += d;
  return true;
}
void Skater::toAir(bool pop) {
  st = SK_AIR;
  if (tow >= 0) towOff = 0;
  towBuf = 0;
  tow = towCan = over = -1;
  hops = 0;
  airT = 0;
  spin = 0;
  spinV = 0;
  popped = pop;
  airTricks = 0;
  grabT = 0;
  grab = 0;
  grabScored = false;
  takeoff = pos;
  airTop = pos.y;
  vert = false;
  align = false;
  manual = false;
  manNew = true;
  pushT = -1;
  catchT = 9;
  flipBuf = nullptr;
  popBufT = 0;
  charging = false;
  crouch = 0;
  tl = 1;
}
void Skater::pop(float c) {
  beginRec();
  bool slope = n.y > .75f;
  float vy = lerp(3.55f, 5.35f, sat(c));
  vec3 nn = n;
  int si = W.ground(pos.x, pos.z, pos.y + .1f).id;
  if (si >= 0 && W.sol[si].t == SOL_QUARTER &&
      dot(vel, vec3{W.sol[si].cs, 0, W.sol[si].sn}) >
          .8f) {  // popping anywhere on the way up a transition keeps its speed, turned upwards, and adds height at the lip
    const Solid &q = W.sol[si];
    vec3 o{q.cs, 0, q.sn};
    float k = dot(vel, o), rise = 2 * GRAV * std::max(0.f, q.yb - pos.y), e = k * k + vel.y * vel.y - rise, b = vy * .45f;
    vel -= o * k;
    vel.y = e > 0 ? sqrtf((sqrtf(e) + b) * (sqrtf(e) + b) + rise) : sqrtf(std::max(0.f, e + rise)) + b * .5f;
  } else {
    vel += slope ? norm(n * .35f + vec3{0, .65f, 0}) * vy : vec3{0, vy * .5f, 0};
    if (slope) vel.y = std::max(vel.y, 1.5f);
  }
  toAir(true);
  launchVert(nn, si);
  event(0);
  pitchV = 1;
  snd.play(SX_POP, .55f + .35f * c, 0, r.r(.94f, 1.06f));
}
// Leaving a quarter pipe upwards: stay over the transition and come back down on it.
bool Skater::launchVert(vec3 nn, int si) {
  if (si < 0 || W.sol[si].t != SOL_QUARTER) return false;
  const Solid &q = W.sol[si];
  float u, v;
  q.local(pos.x, pos.z, u, v, .3f);
  vec3 o{q.cs, 0, q.sn};
  if (vel.y < .8f || dot(vel, o) < -1.5f) return false;
  vec3 al = projPlane(vel, o);
  float ap = pos.y + vel.y * vel.y / (2 * GRAV);
  if (popped && len(flat(al)) > 3.2f && ap > q.yb - .45f && ap < q.yb + .15f)
    vel.y = sqrtf(2 * GRAV * std::max(.05f, q.yb + .16f - pos.y));  // a carve that nearly makes the coping gets there
  vert = true;
  vertQ = si;
  up = nn;
  vertU = pos.y + vel.y * vel.y / (2 * GRAV) > q.yb + .12f ? q.hx - .34f : std::max(-q.hx, u - .25f);
  return true;
}
void Skater::vertPath(bool toDeck) {  // steer the drift so the way down meets the ramp just under the lip (or the deck, holding S)
  const Solid &q = W.sol[vertQ];
  float u, v;
  q.local(pos.x, pos.z, u, v);
  if (fabsf(v) > q.hz) {
    vert = false;
    return;
  }
  float t1 = vertU;
  if (toDeck && vertU > 0 && airTop > q.yb + .1f) t1 = q.hx + .5f;
  vec3 o{q.cs, 0, q.sn};
  float dy = pos.y - q.top(t1), k = vel.y * vel.y + 2 * GRAV * dy, t = k > 0 ? (vel.y + sqrtf(k)) / GRAV : 0, now = dot(vel, o);
  vel += o * (damp(now, clampf((t1 - u) / std::max(t, .10f), -2.2f, 2.2f), 14, DT) - now);
}
void Skater::startFlip(const FlipDef &f) {
  flip = &f;
  flipT = 0;
  flipDur = f.dur;
  flipN = 1;
  event(1);
  snd.play(SX_WHOOSH, .5f);
}
void Skater::flipKey(const FlipDef &f) {  // airborne key press: start, extend to a double or triple, or keep it for the next pop
  if (!flip) {
    if (tl < f.dur * .40f) {
      flipBuf = &f;
      flipBufT = .3f;
    } else
      startFlip(f);
    return;
  }
  float ext = f.dur * .62f;
  if (flip == &f && flipN < 3 && flipT < flipDur * .75f && flipDur + ext - flipT < tl * 1.3f) {
    flipN++;
    flipDur += ext;
    event(1);
    snd.play(SX_WHOOSH, .5f, 0, 1.15f);
  }
}
void Skater::endFlip() {
  if (!flip) return;
  if (fmodf(fabsf(flip->shove) * flipN * 2, 2) > .5f) boardRev = !boardRev;
  const char *mul[] = {"", "", "Double ", "Triple "};
  trick(std::string(mul[flipN]) + flip->name, flip->pts * (flipN == 1 ? 1.f : flipN == 2 ? 2.4f : 4.2f));
  airTricks++;
  flip = nullptr;
  catchT = 0;
  snd.play(SX_CATCH, .5f);
}
// ---- bail ----
void Skater::bail(const char *why) {
  if (st == SK_BAIL) return;
  bool fresh = !cb.on && st != SK_AIR;
  beginRec();
  if (fresh) rec.t0 = std::max(0L, tick - 50);
  event(4);
  saveRec(true, why);
  st = SK_BAIL;
  tow = -1;
  bailT = 0;
  vec3 v = vel;
  if (len(v) > 10) v = norm(v) * 10;
  vec3 h = flat(v) + yawDir(yaw) * .01f, ax = norm(cross(vec3{0, 1, 0}, h));
  float tum = 1.0f + .32f * std::min(len(h), 7.f);
  for (int i = 0; i < J_N; i++) {
    rp[i] = sk.j[i];
    vec3 rel = sk.j[i] - sk.j[J_PELVIS], q = v * .85f + cross(ax, rel) * tum + vec3{0, .7f, 0} + r.dir() * .3f;
    rq[i] = rp[i] - q * DT;
  }
  loose.p = bpos;
  loose.q = bq;
  loose.v = v * .7f + vec3{r.r(-1.2f, 1.2f), 1.8f, r.r(-1.2f, 1.2f)};
  loose.w = r.dir() * 7;
  if (cb.on && cb.base >= 50) popup("COMBO LOST", {1, .35f, .25f, 1}, 24);
  cb = Combo();
  banner = why;
  bannerT = 0;
  bannerKind = 3;
  flip = nullptr;
  grab = 0;
  manual = false;
  charging = false;
  rail = -1;
  snd.play(SX_BAIL, .9f);
  shake = .5f;
  vel = {0, 0, 0};
}
// Somebody in the way, `to` from here: a shoulder at an angle costs speed, only a head-on hit at speed puts him on the ground.
void Skater::bump(vec3 to) {
  const float v = len(vel);
  const vec3 f = norm(flat(vel) + yawDir(yaw) * .01f), rt{-f.z, 0, f.x};
  const float side = dot(norm(to + f * .001f), rt), ah = dot(norm(to + f * .001f), f);
  if (st != SK_AIR && (fabsf(side) > .45f || v < 4.2f || ah < .3f)) {
    if (st == SK_GRIND) {
      gv *= .8f;
      bal += .25f * sgn(side);
      return;
    }
    vel *= .72f;
    yaw -= sgn(side) * .22f;
    if (tow < 0) vel = fwd() * len(vel);
    if (v > 2) popup("Excuse me!", {1, .9f, .6f, 1}, 20, 1);
    snd.play(SX_CURB, .4f, 0, .7f);
    shake = std::max(shake, .1f);
    return;
  }
  if (v > 3.2f)
    bail("Watch the people!");
  else
    vel *= .4f;
}
void Skater::ragdoll() {
  static const int C[][2] = {{0, 1},   {1, 2},   {2, 3},   {3, 4},  {2, 4},  {1, 5},   {1, 8},   {2, 5},   {2, 8},   {5, 8},   {5, 6},
                             {6, 7},   {8, 9},   {9, 10},  {0, 11}, {0, 14}, {11, 14}, {11, 12}, {12, 13}, {14, 15}, {15, 16}, {13, 17},
                             {16, 18}, {12, 17}, {15, 18}, {5, 11}, {8, 14}, {5, 14},  {8, 11},  {1, 11},  {1, 14},  {1, 3},   {0, 2}};
  static const float RAD[J_N] = {.13f, .14f, .07f, .11f, .06f, .07f, .05f, .04f, .07f, .05f, .04f, .10f, .07f, .06f, .10f, .07f, .06f, .035f, .035f};
  static float L[33];
  if (bailT < DT * 1.5f)
    for (int i = 0; i < 33; i++) L[i] = len(sk.j[C[i][0]] - sk.j[C[i][1]]);
  float g2 = GRAV * DT * DT, keep = bailT > 1.0f ? .982f : .9990f, vmax = 12 * DT;
  for (int i = 0; i < J_N; i++) {
    vec3 v = (rp[i] - rq[i]) * keep;
    float l = len(v);
    if (l > vmax) v *= vmax / l;
    bool wtr = inWater(rp[i]);
    if (wtr) v *= .95f;
    rq[i] = rp[i];
    rp[i] += v + vec3{0, wtr ? g2 * .5f : -g2, 0};
  }
  auto minD = [&](int a, int b, float m) {
    vec3 d = rp[b] - rp[a];
    float l = len(d);
    if (l < m && l > 1e-5f) {
      d *= .5f * (l - m) / l;
      rp[a] += d;
      rp[b] -= d;
    }
  };
  auto hinge = [&](int a, int k, int c, vec3 f, float lim) {
    float e = lim - dot(rp[k] - (rp[a] + rp[c]) * .5f, f);
    if (e > 0) {
      rp[k] += f * (e * .4f);
      rp[a] -= f * (e * .2f);
      rp[c] -= f * (e * .2f);
    }
  };  // knees bend forward, elbows back
  for (int it = 0; it < 10; it++) {
    for (int i = 0; i < 33; i++) {
      vec3 &a = rp[C[i][0]], &b = rp[C[i][1]];
      vec3 d = b - a;
      float l = len(d);
      if (l < 1e-5f) continue;
      d *= .5f * (l - L[i]) / l;
      a += d;
      b -= d;
    }
    vec3 f = norm(cross(rp[J_CHEST] - rp[J_PELVIS], rp[J_HIPR] - rp[J_HIPL]));
    hinge(J_HIPL, J_KNL, J_ANL, f, .01f);
    hinge(J_HIPR, J_KNR, J_ANR, f, .01f);
    vec3 fc = norm(cross(rp[J_NECK] - rp[J_CHEST], rp[J_SHR] - rp[J_SHL]));
    hinge(J_SHL, J_ELL, J_HAL, -fc, -.04f);
    hinge(J_SHR, J_ELR, J_HAR, -fc, -.04f);
    minD(J_HIPL, J_ANL, .36f);
    minD(J_HIPR, J_ANR, .36f);
    minD(J_CHEST, J_KNL, .32f);
    minD(J_CHEST, J_KNR, .32f);
    minD(J_CHEST, J_ANL, .50f);
    minD(J_CHEST, J_ANR, .50f);
    minD(J_ANL, J_ANR, .16f);
    minD(J_KNL, J_KNR, .16f);
    minD(J_SHL, J_HAL, .22f);
    minD(J_SHR, J_HAR, .22f);
    minD(J_HEAD, J_HAL, .17f);
    minD(J_HEAD, J_HAR, .17f);
    minD(J_CHEST, J_HAL, .19f);
    minD(J_CHEST, J_HAR, .19f);
    minD(J_PELVIS, J_HAL, .2f);
    minD(J_PELVIS, J_HAR, .2f);
    minD(J_HEAD, J_KNL, .24f);
    minD(J_HEAD, J_KNR, .24f);
  }
  const Vehicle *body_[4];
  int nb = 0;
  for (auto &c : cars.v)
    if (nb < 4 && carNear(c, pos, 1.4f)) body_[nb++] = &c;
  for (int i = 0; i < J_N; i++) {  // contacts change the velocity only by the impact, never by the push out
    vec3 &p = rp[i], v = p - rq[i], pn;
    float rd = RAD[i];
    Ground g = W.ground(p.x, p.z, p.y + .35f);
    int ramp = g.n.y < .999f ? g.id : -1;
    if (ramp < 0 && g.y > p.y - rd + .13f) g = W.ground(p.x, p.z, p.y - rd + .13f);
    auto touch = [&](vec3 nn, float mu) {
      float vn = dot(v, nn);
      if (vn >= 0) return;
      vec3 vt = v - nn * vn;
      float l = len(vt), cut = mu * (g2 - vn);
      v = vt * (l > cut ? 1 - cut / l : 0) - nn * (vn * .18f);
    };
    if (g.y + rd > p.y) {
      p.y = g.y + rd;
      touch(g.n, .62f);
    }
    vec3 b = p;
    b.y -= rd;
    if (W.collide(b, rd, .12f, rd * 2, pn, ramp)) {
      p.x = b.x;
      p.z = b.z;
      touch(pn, .3f);
    }
    for (int k = 0; k < nb; k++)
      if (float dp = carBall(*body_[k], p, rd, pn); dp > 0) {
        vec3 cv = carVel(*body_[k], p) * DT;
        p += pn * std::min(dp, .06f);
        v -= cv;
        touch(pn, .35f);
        v += cv;
      }
    rq[i] = p - v;
    sk.j[i] = p;
  }
  pos = rp[J_PELVIS];
  tumbleBoard();
}
// The dropped board is a small rigid body: wheels, nose, tail and deck corners are its contact points.
void Skater::tumbleBoard() {
  static const vec3 K[] = {{.215f, 0, .09f},  {.215f, 0, -.09f},   {-.215f, 0, .09f},    {-.215f, 0, -.09f},   {.40f, .135f, 0},
                           {-.40f, .135f, 0}, {.24f, .115f, .10f}, {.24f, .115f, -.10f}, {-.24f, .115f, .10f}, {-.24f, .115f, -.10f}};
  const vec3 com{0, .085f, 0};
  vec3 &p = loose.p, &v = loose.v, &w = loose.w;
  quat &q = loose.q;
  v.y -= GRAV * DT;
  p += v * DT;
  float wl = len(w);
  if (wl > 14) {
    w *= 14 / wl;
    wl = 14;
  }
  if (wl > 1e-3f) {
    vec3 c = p + qrot(q, com);
    q = qnorm(qmul(qaxis(w / wl, wl * DT), q));
    p = c - qrot(q, com);
  }
  v *= .9993f;
  w *= .997f;
  int hits = 0;
  float lift = 0;
  auto invI = [&](vec3 t) {
    vec3 l = qrot(qconj(q), t);
    return qrot(q, l * vec3{70, 15, 16});
  };
  for (int i = 0; i < 10; i++) {
    vec3 a = qrot(q, K[i] - com), x = p + qrot(q, K[i]);
    Ground g = W.ground(x.x, x.z, x.y + .15f);
    float pen = g.y - x.y;
    if (pen <= 0) continue;
    hits++;
    lift = std::max(lift, pen);
    vec3 rel = v + cross(w, a);
    float vn = dot(rel, g.n);
    if (vn >= 0) continue;
    float j = -vn * (vn < -.8f ? 1.32f : 1) / (1 + dot(cross(invI(cross(a, g.n)), a), g.n));
    if (vn < -1.6f) snd.play(SX_CURB, .3f, 0, r.r(1.2f, 1.6f));
    v += g.n * j;
    w += invI(cross(a, g.n * j));
    rel = v + cross(w, a);
    vec3 vt = projPlane(rel, g.n), roll = qrot(q, {1, 0, 0});
    if (i < 4 && qrot(q, {0, 1, 0}).y > .7f) vt = vt - roll * (dot(vt, roll) * .985f);
    float l = len(vt);
    if (l < 1e-4f) continue;
    vec3 t = vt / l;
    float jt = std::min(.55f * j, l / (1 + dot(cross(invI(cross(a, t)), a), t)));
    v -= t * jt;
    w -= invI(cross(a, t * jt));
  }
  p.y += lift * .6f;
  vec3 bu = qrot(q, {0, 1, 0}), bx = qrot(q, {1, 0, 0});
  if (hits && fabsf(bu.y) < .6f && fabsf(bx.y) < .5f)
    w += bx * (dot(cross(bu, vec3{0, bu.y > .15f ? 1.f : -1.f, 0}), bx) * 48 * DT);  // balanced on its edge it topples
  if (bailT > .2f)
    for (int j : {J_PELVIS, J_CHEST, J_HEAD, J_KNL, J_KNR, J_ANL, J_ANR}) {
      vec3 c = p + bx * clampf(dot(rp[j] - p, bx), -.35f, .35f), d = flat(c - rp[j]);
      float l = len(d);
      if (l < .19f && l > 1e-3f && fabsf(c.y - rp[j].y) < .25f) {
        p += d * (std::min(.19f - l, .012f) / l);
        v += d * (4 * DT / l);
      }
    }  // and it slides out from under him
  if (hits && bu.y < -.5f) {
    v *= .965f;
    w *= .965f;
  }  // grip tape drags
  if (hits >= 2 && len(v) < .5f && len(w) < 1.6f) {
    v *= .93f;
    w *= .90f;
  }
  vec3 b = p, pn;
  if (inWater(p)) {
    v *= .96f;
    w *= .95f;
    v.y += GRAV * DT * 1.25f;
  }
  if (W.collide(b, .16f, .12f, .2f, pn)) {
    p.x = b.x;
    p.z = b.z;
    float vn = dot(v, pn);
    if (vn < 0) v -= pn * (vn * 1.35f);
  }
  bpos = p;
  bq = q;
}
void Skater::respawn(vec3 p, float y) {
  pos = p;
  pos.y = W.ground(p.x, p.z, p.y + .5f).y;
  vel = {0, 0, 0};
  yaw = y;
  st = SK_GROUND;
  up = n = body = {0, 1, 0};
  stance = 1;
  flip = flipBuf = nullptr;
  popBufT = 0;
  crouch = 0;
  charging = false;
  stopped = false;
  steer = 0;
  vert = false;
  manual = manDead = false;
  manNew = true;
  rail = lastRail = -1;
  pose = restPose();
  boardRev = false;
  visY = 0;
  landT = 9;
  pushT = -1;
  qv = qbasis(yawDir(boardYaw()), up);
  fade = 0;
  cb = Combo();
  rec = TrickRec();
  airT = 0;
  spin = spinV = 0;
  grab = 0;
  grabW = 0;
  look = yawDir(yaw);
  trail.assign(1, {pos, yaw});
  safeT = 0;
  tow = towCan = -1;
  towA = towBuf = 0;
  towOff = 9;
  animate();
}
// The sidewalk nearest to p: where R puts someone who is stuck. False if there is no street within 90 m.
bool Skater::sidewalk(vec3 &p, float &y) {
  float s0;
  int l = gMap.nearest(p, &s0, {0, 0, 0}, false, 90);
  if (l < 0) return false;
  for (float ds : {0.f, 6.f, -6.f, 14.f, -14.f, 26.f, -26.f}) {
    vec3 d, c = gMap.at(l, s0 + ds, &d), r{-d.z, 0, d.x};
    for (float side : {1.f, -1.f})
      for (float o = 2; o < 22; o += .5f) {
        vec3 q = c + r * (side * o), a, n;
        q.y = W.ground(q.x, q.z, c.y + 1.2f).y;
        float up = q.y - c.y;
        if (up > .5f || up < -.5f) break;
        if (up < .08f) continue;
        q += r * (side * 1.6f);
        q.y = W.ground(q.x, q.z, c.y + .8f).y;
        a = q;
        if (q.y - c.y < .08f || W.collide(a, .35f, .1f, 1.7f, n)) break;
        p = q;
        y = atan2f(d.z, d.x);
        return true;
      }
  }
  return false;
}
void Skater::respawnNear() {  // go back about a second along the way here, facing open ground
  Safe s{pos, yaw};
  for (int i = (int)trail.size() - 1; i >= 0; i--) {
    s = trail[i];
    if ((int)trail.size() - i >= 4 && len(flat(s.p - pos)) > 2.6f) break;
  }
  if (waterY(s.p) > s.p.y) sidewalk(s.p, s.yaw);
  float bd = -1, by = s.yaw;
  for (float a : {0.f, .5f, -.5f, 1.f, -1.f, 1.6f, -1.6f, 2.4f, -2.4f, PI}) {
    float d = W.ray(s.p + vec3{0, .3f, 0}, yawDir(s.yaw + a), 9, true);
    if (d > bd + 1) {
      bd = d;
      by = s.yaw + a;
    }
    if (d > 7) break;
  }
  respawn(s.p, wrapPi(by));
}
// If this jump is clearly aimed at an edge, bend the flight gently so the board comes down on it with some of it left to grind. Returns the time to contact.
float Skater::seekRail() {
  float sp = len(flat(vel));
  if (sp < 1.6f) return 9;
  vec3 f = flat(vel) / sp, acc;
  float bc = 1.7f, bt = 9;
  for (int i : W.railList(pos, 9)) {
    const Rail &q = W.rails[i];
    for (size_t k = 1; k < q.p.size(); k++) {
      vec3 a = q.p[k - 1], e = q.p[k] - a;
      float L = q.d[k] - q.d[k - 1];
      if (L < .01f) continue;
      vec3 d = e / L, m = pos - a;
      if (dot(m, m) > (L + 9) * (L + 9) || fabsf(dot(f, d)) < .80f * len(flat(d)) || !edgeOk((int)i, a.y)) continue;
      float vd = dot(vel, d), lo = std::min(.2f, L * .5f), hi = std::max(L - .35f, L * .5f);
      for (float t = .07f; t < 1; t += .07f) {
        if (vel.y - GRAV * t - vd * d.y > .3f) continue;
        vec3 P = pos + vel * t + vec3{0, -.5f * GRAV * t * t, 0};
        float u = clampf(dot(P - a, d), lo, hi), left = vd > 0 ? q.total - q.d[k - 1] - u : q.d[k - 1] + u;
        vec3 c = a + d * u, er = c - P;
        if (er.y > .8f || er.y < -1.3f || len(flat(er)) > reach(q, P - c, d, .8f)) continue;
        float w = 2 / (t * t), ah = w * len(flat(er)), ay = w * er.y;
        if (ah > 9 || ay > 4.5f || ay < -13) continue;
        float cost = ah / 9 + fabsf(ay) / 13 + t * .3f + (q.closed ? 0 : .7f * (1 - std::min(1.f, left / std::min(3.f, q.total * .75f))));
        if (cost < bc) {
          bc = cost;
          bt = t;
          acc = er * w;
        }
      }
    }
  }
  if (bt < 9) vel += acc * DT;
  return bt;
}
bool Skater::tryGrind() {
  float bc = 1e9f, bs = 0;
  int bi = -1;
  vec3 bd;
  for (int i : W.railList(pos, 9)) {
    const Rail &q = W.rails[i];
    for (size_t k = 1; k < q.p.size(); k++) {
      vec3 a = q.p[k - 1], e = q.p[k] - a;
      float L = q.d[k] - q.d[k - 1];
      if (L < .01f) continue;
      vec3 d = e / L;
      float t = dot(pos - a, d);
      if (t < -.25f || t > L + .1f || !edgeOk((int)i, a.y)) continue;
      t = clampf(t, 0, L);
      vec3 c = a + d * t;
      float dy = pos.y - c.y, dx = len(flat(pos - c)), al = fabsf(dot(vel, d));
      if (dy < -AIR_STEP || dy > .10f || dx > reach(q, pos - c, d, q.surf == SF_METAL ? .50f : .42f)) continue;
      if (vel.y - dot(vel, d) * d.y > .5f || al < (vert ? 3.2f : 1.3f) || al < (vert ? .62f * len(vel) : .57f * len(flat(vel)))) continue;
      float cost = dx + fabsf(dy) * .5f;
      if (cost < bc) {
        bc = cost;
        bi = (int)i;
        bs = q.d[k - 1] + t;
        bd = d;
      }
    }
  }
  if (bi < 0) return false;
  if (flip) {
    if (flipT < flipDur * .72f) return false;
    endFlip();
  }
  scoreSpin();
  gdir = dot(vel, bd) >= 0 ? 1.f : -1.f;
  float ry = atan2f(bd.z * gdir, bd.x * gdir), a = wrapPi(yaw - ry);
  if (fabsf(a) > PI / 2) {
    fakie();
    a = wrapPi(yaw - ry);
  }
  startGrind(bi, bs, a);
  return true;
}
void Skater::startGrind(int bi, float bs, float a) {
  const Rail &q = W.rails[bi];
  vec3 d, c = q.at(bs, &d);
  beginRec();
  rail = bi;
  gs = bs;
  gv = std::max(2.6f, fabsf(dot(vel, d)));
  gT = tired * .6f;
  bare = 0;
  bal = r.r(-.06f, .06f);
  balV = 0;
  st = SK_GRIND;
  vert = false;
  grab = 0;
  flipBuf = nullptr;
  snapO = pos - c;
  charging = false;
  crouch = 0;
  bool slide = fabsf(a) > .72f;
  static const char *nm[] = {"50-50 Grind", "5-0 Grind", "Nosegrind", "Boardslide", "Lipslide", "Noseslide"};
  static const float pt[] = {100, 150, 150, 160, 220, 180};
  gType = slide ? (wantMod < 0 ? 4 : wantMod > 0 ? 5 : 3) : (wantMod < 0 ? 1 : wantMod > 0 ? 2 : 0);
  gYaw = slide ? sgn(a) * PI / 2 : 0;
  visY += seat(gType);
  const bool again = cb.on && cb.rail == bi;
  trick(nm[gType], pt[gType] * (again ? .5f : 1), !again || !cb.mult);
  cb.rail = bi;
  airTricks++;
  event(2);
  bool mt = q.surf == SF_METAL;
  snd.play(mt ? SX_CLANK : SX_SCRAPE, .7f, 0, r.r(.9f, 1.1f));
  landT = 0;
  landAmt = .4f;
  if (q.name && std::find(spots.begin(), spots.end(), q.name) == spots.end()) {
    spots.push_back(q.name);
    cb.base += 250;
    popup(std::string("New spot: ") + q.name + "  +250", {.45f, 1, .75f, 1}, 22, 2.2f);
  }
}
bool Skater::nextRail(vec3 end, vec3 d) {  // two barriers set end to end are ground as one
  for (int i : W.railList(pos, 9)) {
    const Rail &q = W.rails[i];
    if ((int)i == rail || q.closed) continue;
    for (int e = 0; e < 2; e++) {
      vec3 qd, p = q.at(e ? q.total : 0, &qd);
      if (e) qd = -qd;
      if (dot(qd, d) > .93f && len(p - end) < .5f && fabsf(p.y - end.y) < .12f) {
        snapO += end - p;
        rail = cb.rail = (int)i;
        gdir = e ? -1.f : 1.f;
        gs = e ? q.total : 0;
        snd.play(q.surf == SF_METAL ? SX_CLANK : SX_SCRAPE, .4f);
        return true;
      }
    }
  }
  return false;
}
void Skater::leaveRail(float hop, float side) {
  visY -= seat(gType);
  vec3 d, p = W.rails[rail].at(gs, &d);
  d = d * gdir;
  vel = d * gv + norm(cross(d, vec3{0, 1, 0})) * side;
  vel.y = std::max(vel.y, vel.y * .3f) + hop;
  pos = p + snapO + vec3{0, .02f, 0} + flat(d) * .03f;
  lastRail = rail;
  noGrind = hop > 2 ? .22f : .45f;
  rail = -1;
  n = up = {0, 1, 0};
  event(5);
  float c = crouch;
  toAir(hop > 2);
  crouch = c * .5f;
  align = true;
}
void Skater::popOut(float hop) {
  leaveRail(hop, steer * 1.9f);
  event(0);
  pitchV = 1;
  snd.play(SX_POP, .7f);
}
int Skater::scoreSpin() {
  float deg = fabsf(spin) * 180 / PI;
  int k = (int)((deg + 60) / 180) * 180;
  if (k >= 180) {
    static const float pt[] = {0, 100, 350, 800, 1400, 2200, 3200};
    bool fs = (spin < 0) == (stance > 0);
    trick(fmt("%s %d", fs ? "Frontside" : "Backside", k), pt[std::min(6, k / 180)]);
    airTricks++;
  }
  spin = 0;
  return k;
}
void Skater::land(const Ground &g) {
  vec3 nn = g.n;
  float vn = dot(vel, nn);
  vec3 tv = vel - nn * vn;
  float imp = -vn, before = cb.base;
  const char *why = nullptr;
  if (flip) {
    if (flipT < flipDur * .78f)
      why = "Didn't catch it!";
    else
      endFlip();
  }
  float ts = len(tv), off = 0;
  bool fak = false;
  if (ts > 1.3f) {
    float c = clampf(dot(norm(projPlane(yawDir(yaw), nn)), tv) / ts, -1, 1);
    fak = c < 0;
    off = acosf(fabsf(c));
  }
  if (!why && off > 1.10f) why = "Sideways landing!";
  if (!why && imp > 11.8f) why = "Too much air!";
  setY(g.y);
  if (why) {
    bail(why);
    return;
  }
  grab = 0;
  int sp = scoreSpin();
  if (fak) fakie();
  if (ts > 1.3f) yaw += wrapPi(yawOn(tv, nn) - yaw);
  bool sketchy = off > .60f, named = false;
  auto in = [](vec3 p, vec3 a, vec3 b) { return p.x >= a.x && p.x <= b.x && p.y >= a.y && p.y <= b.y && p.z >= a.z && p.z <= b.z; };
  for (auto &q : GAPS)
    if (in(takeoff, q.a0, q.a1) && in(pos, q.b0, q.b1)) {
      trick(q.name, (float)q.pts);
      airTricks++;
      named = true;
    }
  if (const float drop = takeoff.y - pos.y, far_ = len(flat(pos - takeoff)); !named && !vert && !hops && g.n.y > .9f) {
    if (drop > 1.8f) trick(drop > 3.4f ? "Leap of Faith" : "Big Drop", drop > 3.4f ? 600.f : 250.f), airTricks++;
    if (popped && far_ > 9) trick(far_ > 13 ? "Airmail" : "Long Haul", far_ > 13 ? 500.f : 200.f), airTricks++;
  }  // no name, still worth something
  if (over >= 0 && !hops) {
    trick(std::string("Over a ") + VEH[over].name, over == VK_BUS || over == VK_TRUCK ? 1000.f : over == VK_LIMO || over == VK_VAN ? 500.f : 300.f);
    airTricks++;
  }
  over = -1;
  if (airTricks == 0) {
    float over = vert ? airTop - W.sol[vertQ].yb : 0;
    if (over > .9f)
      trick("Big Air", 120);
    else if (over > .25f)
      trick("Lip Air", 50);
    else if (popped && airT > .3f)
      trick(airT > 1.25f ? "Big Ollie" : "Ollie", airT > 1.25f ? 120.f : 25.f);
  }
  if (cb.on) {
    cb.timer = std::max(.35f, COMBO_T - .18f * bare++);
    if (sketchy) /* hopping from trick to trick gets tighter; a grind or manual resets it */ {
      cb.base *= .8f;
      popup("Sketchy", {1, .7f, .3f, 1}, 20, 1);
    } else if (off < .16f && (sp >= 360 || cb.base - before >= 400)) {
      cb.base += 50;
      popup("Clean landing  +50", {.55f, 1, .7f, 1}, 20, 1);
    }
  }
  n = up = nn;
  st = SK_GROUND;
  vel = norm(projPlane(yawDir(yaw), nn)) * (ts * (sketchy ? .72f : .985f));
  landT = 0;
  landAmt = sat(imp / 7);
  snd.play(SX_LAND, .35f + .5f * landAmt, 0, r.r(.95f, 1.05f));
  shake = std::max(shake, landAmt * .12f);
  event(3);
  if (cb.on) saveRec(false);
  vert = false;
  lastRail = -1;
  noGrind = 0;
  fx.burst(pos + vec3{0, .03f, 0}, vel * .15f, (int)(8 * landAmt) + 2, .7f, {.7f, .66f, .6f}, .12f, .06f, 1, -.1f, .7f);
  if (g.surf == SF_WOOD) snd.play(SX_CURB, .4f, 0, .7f);
}
// ---- skitching: a hand on somebody's bumper (or the rear of a metro train) ----
// Train tow handles live above any vehicle index so `tow >= 0` and `towCan >= 0` work identically in HUD/touch/map code.
static constexpr int TOW_TRAIN = 100000;
static bool isTrainTow(int id) { return id >= TOW_TRAIN; }
static int trainTowIdx(int id) { return (id - TOW_TRAIN) / TrainPlan::CARS; }
static int trainTowCar(int id) { return (id - TOW_TRAIN) % TrainPlan::CARS; }
static int trainTailDir(const Metro::Train &t) {
  if (fabsf(t.now.v) > .05f) return t.now.v > 0 ? 1 : -1;
  return t.now.next >= 0 && metro::map().stop[t.now.next].s < t.now.s ? -1 : 1;
}
static std::string trainTowName(const Metro::Train &t) {
  const Metro::Run &r = metroTrains.run[t.run];
  return fmt("%s Train Skitch", metro::lineDefs()[r.line].letter);
}
static const struct {
  float d;
  const char *n;
  float p;
} TOW_MILE[] = {{120, "Free Ride", 200}, {300, "Crosstown Express", 500}, {700, "Rush Hour Royalty", 1200}};

// The car or train whose rear is within reach and not much faster or slower than the board.
int Skater::bumper() const {
  int b = -1;
  float bd = 9;
  for (auto &c : cars.v) {
    if (!c.on || c.wrecked || c.driver == DR_NONE || c.driver == DR_PLAYER || c.s().cls != VC_CAR || fabsf(c.p.x - pos.x) > 9 || fabsf(c.p.z - pos.z) > 9 ||
        c.up().y < .85f || c.speed() < -.5f)
      continue;
    vec3 l = c.local(pos), h = c.s().half;
    float gap = -h.x - l.x, off = std::max(0.f, fabsf(l.z) - h.z);
    if (gap < -.4f || gap > 2.6f || off > .8f || fabsf(l.y) > .7f || len(flat(c.v - vel)) > 6.5f || dot(fwd(), c.fwd()) < .3f) continue;
    float d = gap + off * 2;
    if (d < bd) {
      bd = d;
      b = c.id;
    }
  }
  if (pos.y < -3.f) {
    for (size_t ti = 0; ti < metroTrains.train.size(); ti++) {
      const Metro::Train &t = metroTrains.train[ti];
      const int ci = trainTailDir(t) > 0 ? TrainPlan::CARS - 1 : 0;
      const CarPose &c = t.car[ci];
      if (fabsf(c.p.x - pos.x) > 14 || fabsf(c.p.z - pos.z) > 14) continue;
      const vec3 l = c.local(pos), tfwd = c.turn({-1, 0, 0}), tv = tfwd * fabsf(t.now.v);
      const float gap = l.x - TrainPlan::HL, off = std::max(0.f, fabsf(l.z) - TrainPlan::HW);
      if (gap < -.2f || gap > 2.8f || off > .8f || l.y < -.8f || l.y > .7f || len(flat(tv - vel)) > 8.f || dot(fwd(), tfwd) < .3f) continue;
      const float d = gap + off * 2;
      if (d < bd) {
        bd = d;
        b = TOW_TRAIN + (int)ti * TrainPlan::CARS + ci;
      }
    }
  }
  return b;
}
const char *Skater::towName(int kind) {
  if (kind >= VK_EXT_FIRST) return vehMeta(kind).towLabel;
  switch (kind) {
    case VK_CAB:
      return "Taxi Skitch";
    case VK_BUS:
      return "Bus Skitch";
    case VK_TRUCK:
    case VK_VAN:
      return "Truck Skitch";
    case VK_LIMO:
      return "Limo Skitch";
    case VK_POLICE:
      return "Cop Car Skitch";
    default:
      return "Skitch";
  }
}
void Skater::grabOn(int i) {
  beginRec();
  tow = i;
  towCan = -1;
  stopped = false;
  towT = towV = towA = towD = towBuf = 0;
  towN = 0;
  pushT = -1;
  bare = 0;
  if (isTrainTow(i)) {
    const int ti = trainTowIdx(i), ci = trainTowCar(i);
    const Metro::Train &t = metroTrains.train[ti];
    const CarPose &c = t.car[ci];
    towGen = (uint32_t)ti;
    towU = clampf(-c.local(pos).z, -1.22f, 1.22f);
    towYaw = wrapPi(c.yaw + PI);
    if (dot(yawDir(yaw), c.turn({-1, 0, 0})) < 0) fakie();
    trick(trainTowName(t), 300.f);
    event(2);
    snd.play(SX_CLANK, .55f, 0, .72f);
    return;
  }
  const Vehicle &c = cars.v[i];
  towGen = c.gen;
  towU = clampf(c.local(pos).z, -c.s().half.z, c.s().half.z);
  towYaw = c.yaw();
  if (dot(yawDir(yaw), c.fwd()) < 0) fakie();
  trick(towName(c.kind), c.kind == VK_POLICE ? 400.f : c.kind == VK_BUS || c.kind == VK_LIMO ? 200.f : 150.f);
  event(2);
  snd.play(SX_CLANK, .5f, 0, .8f);
}
// Coming down on a roof or a bonnet: the board takes off again.
void Skater::hop(Vehicle &c, vec3 cv) {
  vel.y = std::max(vel.y, cv.y + clampf((cv.y - vel.y) * .5f, 2.7f, 3.8f));
  airTop = pos.y;
  if (!vert) vel += projPlane(flat(cv), yawDir(yaw)) * .3f;
  if (++hops <= 3) {
    trick(hops == 1 ? "Car Hop" : hops == 2 ? "Double Hop" : "Triple Hop", 120.f * hops);
    airTricks++;
  }
  event(0);
  snd.play(SX_CLANK, .5f, 0, .55f);
  shake = std::max(shake, .12f);
  if (hops == 1) cars.hurt(c.id, pos, {0, -1, 0}, .02f, DR_PLAYER);
}
void Skater::letGo(const char *why) {
  if (tow < 0) return;
  tow = -1;
  towOff = 0;
  event(5);
  if (cb.on) {
    cb.timer = why ? .5f : COMBO_T;
    saveRec(false);
  }
  snd.play(SX_CATCH, .4f);
  if (why) popup(why, {1, .7f, .3f, 1}, 20, 1.2f);
}
// The car or train does the work. A and D swing across its tail, every bend throws outwards, and past the corner of the bumper the hand slips.
void Skater::towed(bool release) {
  if (isTrainTow(tow)) {
    const int ti = trainTowIdx(tow), ci = trainTowCar(tow);
    if (ti < 0 || ti >= (int)metroTrains.train.size()) {
      letGo("Lost the train");
      return;
    }
    const Metro::Train &t = metroTrains.train[ti];
    const CarPose &c = t.car[ci];
    const float sv = ci == 0 ? -t.now.v : t.now.v;
    if (sv < -.2f) {
      letGo("Lost the train");
      return;
    }
    if (release) {
      letGo();
      return;
    }
    const vec3 tfwd = c.turn({-1, 0, 0}), tright = c.turn({0, 0, -1}), tv = tfwd * sv;
    const float tyaw = wrapPi(c.yaw + PI), hw = 1.22f, lim = 1.32f, v = std::max(0.f, sv), rate = wrapPi(tyaw - towYaw) / DT;
    towYaw = tyaw;
    towT += DT;
    towV += (steer * 4.8f + towU / lim * 1.5f * sat(v / 8) + sinf(towT * 1.9f + (float)(towGen & 7)) * .9f * sat(v / 10) - clampf(rate * v, -9, 9) * .62f -
             towV * 2.4f) *
            DT;
    towU += towV * DT;
    if (v < 1.5f) towU = clampf(towU, -hw, hw);
    bal = clampf(towU / lim, -1.05f, 1.05f);
    if (fabsf(bal) > 1) {
      vel += tright * towV;
      letGo("Lost the train");
      return;
    }
    const vec3 goal = c.world({TrainPlan::HL + .90f, 0, -towU}), er = flat(goal - pos);
    const float l = len(er);
    if (l > 3.2f || (towT > 1.2f && l > 1.7f)) {
      letGo("Lost the train");
      return;
    }
    towA = damp(towA, l < .7f ? 1.f : .25f, 10, DT);
    const vec3 vw = flat(tv) + er * (std::min(l * 7, 5.5f) / std::max(l, .01f));
    vel = damp(vel, vw, 16, DT);
    if (len(flat(vel)) > 1)
      yaw += wrapPi(atan2f(vel.z, vel.x) - yaw) * (1 - expf(-9 * DT));
    else
      yaw += wrapPi(tyaw - yaw) * (1 - expf(-3 * DT));
    towP = c.world({TrainPlan::HL + .11f, TrainPlan::SKIRT - .08f, -clampf(towU, -hw, hw)});
    towD += v * DT;
    if (v > 2) {
      if (!cb.on) {
        beginRec();
        trick(trainTowName(t), 150);
        event(2);
      }
      cb.base += (30 + 9 * std::min(v, 16.f)) / (1 + towT * .07f) * DT;
      cb.timer = COMBO_T;
      tired = 0;
    }
    if (towN < 3 && towD > TOW_MILE[towN].d) {
      trick(TOW_MILE[towN].n, TOW_MILE[towN].p);
      towN++;
    }
    return;
  }
  const Vehicle &c = cars.v[tow];
  const vec3 h = c.s().half;
  if (!c.on || c.gen != towGen || c.wrecked || c.up().y < .8f || c.speed() < -.8f) {
    letGo("Lost the bumper");
    return;
  }
  if (release) {
    letGo();
    return;
  }
  const float lim = h.z + .42f, v = len(flat(c.v)), rate = wrapPi(c.yaw() - towYaw) / DT;
  towYaw = c.yaw();
  towT += DT;
  towV += (steer * 4.8f + towU / lim * 1.5f * sat(v / 8) + sinf(towT * 1.9f + (float)(towGen & 7)) * .9f * sat(v / 10) - clampf(rate * v, -9, 9) * .62f -
           towV * 2.4f) *
          DT;
  towU += towV * DT;
  if (v < 1.5f) towU = clampf(towU, -h.z, h.z);
  bal = clampf(towU / lim, -1.05f, 1.05f);
  if (fabsf(bal) > 1) {
    vel += c.right() * towV;
    letGo("Lost the bumper");
    return;
  }
  vec3 goal = c.at({-h.x - .80f, 0, towU}), er = flat(goal - pos);
  float l = len(er);
  if (l > 3.2f || (towT > 1.2f && l > 1.7f)) {
    letGo("Lost the bumper");
    return;
  }
  towA = damp(towA, l < .7f ? 1.f : .25f, 10, DT);
  vec3 vw = flat(c.v) + er * (std::min(l * 7, 5.5f) / std::max(l, .01f));
  vel = damp(vel, vw, 16, DT);
  if (len(flat(vel)) > 1)
    yaw += wrapPi(atan2f(vel.z, vel.x) - yaw) * (1 - expf(-9 * DT));
  else
    yaw += wrapPi(c.yaw() - yaw) * (1 - expf(-3 * DT));
  float y = bodyTop(c.kind, -h.x * .98f);
  towP = c.at({-h.x + .05f, std::min(y - .17f, .95f), clampf(towU, -h.z + .16f, h.z - .16f)});
  towD += v * DT;
  if (v > 2) {
    if (!cb.on) {
      beginRec();
      trick(towName(c.kind), 100);
      event(2);
    }
    cb.base += (30 + 9 * std::min(v, 16.f)) / (1 + towT * .07f) * DT;
    cb.timer = COMBO_T;
    tired = 0;
  }
  if (towT >= 3 && towT - DT < 3 && (c.driver == DR_COP || c.kind == VK_POLICE)) {
    police.crime(1, 1, pos, true);
    gDash.talk("RADIO", "Unit nine, you have a skateboarder. No, ON you.");
  }
  if (const float nag = 9 + (towGen % 5); towT >= nag && towT - DT < nag && c.driver == DR_CIVIL && c.kind != VK_POLICE) {
    static const char *say[] = {"Hey! HEY! This look like a ski lift to you?!",
                                "There's a kid on my bumper. There's a KID on my BUMPER!",
                                "I'm chargin' you for the ride, pal!",
                                "Get off! That's a lease!",
                                "What am I, a tow truck?!",
                                "My insurance does not cover you!"};
    gDash.talk(isTaxiKind(c.kind) ? "CABBIE" : c.kind == VK_BUS ? "BUS DRIVER" : "DRIVER", say[towGen % 6]);
    noiseAt(SX_HORN, c.p + vec3{0, 1, 0}, .6f, 1);
  }
  if (towN < 3 && towD > TOW_MILE[towN].d) {
    trick(TOW_MILE[towN].n, TOW_MILE[towN].p);
    towN++;
  }
}
// ---- per-state updates ----
void Skater::ground_(const Input &in, bool active) {
  Ground g = W.ground(pos.x, pos.z, pos.y + STEP_UP);
  n = g.n;
  vec3 F = fwd();
  vel += projPlane(vec3{0, -GRAV, 0}, n) * DT;
  float s = dot(vel, F);
  if (s < -.25f) {
    fakie();
    F = -F;
    s = -s;
  }
  if (n.y < .985f && s < 2.2f) {
    vec3 dn = norm(flat(n));
    float d = wrapPi(atan2f(dn.z, dn.x) - yaw);
    if (fabsf(d) > PI / 2) d = wrapPi(d + PI);
    yaw += d * sat((1 - n.y) * 6) * 3.f * DT * (1 - std::max(0.f, s) / 2.2f);
  }
  const bool braking = active && (in.gamepad ? (in.lt > .25f || in.ly < -.35f) : in.down[K_DOWN]);
  if (tow >= 0) {
    towed(in.hit[K_ACT] || braking);
    // Coast along the actual direction of travel, even when swinging out of a turn.
    if (tow < 0 && len(flat(vel)) > .2f) {
      yaw = yawOn(vel, n);
      F = fwd();
    }
    s = len(vel);
  } else {
    towOff += DT;
    // A press buys half a second of reach. Holding extends only an unused press.
    const bool ready = active && !braking && towOff > .5f;
    if (!ready)
      towBuf = 0;
    else if (in.hit[K_ACT])
      towBuf = .5f;
    else if (!in.down[K_ACT])
      towBuf = std::max(0.f, towBuf - DT);
    towCan = ready ? bumper() : -1;
    if (towCan >= 0 && towBuf > 0) grabOn(towCan);
  }
  const bool held = tow >= 0;
  bool brake = braking && !manual && !held;
  if (brake && s < .20f) stopped = true;
  if (stopped && active && !brake && (in.down[K_OLLIE] || in.rt > .25f || (in.gamepad ? in.ly > .35f : in.down[K_UP]) || s > .6f)) stopped = false;
  float rate = lerp(3.0f, 1.65f, sat(s / 9)) * (manual ? .6f : brake ? 1.35f : 1.f);
  if (!held) yaw += steer * rate * DT;
  F = fwd();
  const bool wantOllie = active && in.down[K_OLLIE];
  if (wantOllie) {
    charging = true;
    crouch = std::min(1.f, crouch + DT / .38f);
    pushT = -1;
  }
  const bool manualPush = active && (in.gamepad ? in.rt > .25f : in.down[K_UP]) && !wantOllie && !manual && !held && !brake;
  const bool autoCruise = active && !stopped && !wantOllie && !manual && !held && !brake;
  if (wantOllie && !brake && !manual && !held && n.y > .8f) {
    if (s < PUSH_MAX) s = std::min(PUSH_MAX, s + (4.2f + 7.2f * (1.f - s / PUSH_MAX)) * DT);
  } else if (manualPush && s < PUSH_MAX && n.y > .8f) {
    if (pushT < 0 || pushT > .78f) pushT = pushT < 0 ? .10f : 0;
    float w = pushT > .18f && pushT < .48f ? 1.f : 0;
    if (pushT >= .18f && pushT - DT < .18f) snd.play(SX_PUSH, .35f, 0, r.r(.9f, 1.1f));
    s += (1.6f + 13.f * w) * (1 - s / PUSH_MAX) * DT;
  } else if (autoCruise && n.y > .8f && s < CRUISE_MAX) {
    bool kick = s < CRUISE_MAX - .8f;
    if (kick && (pushT < 0 || pushT > .78f)) pushT = pushT < 0 ? .10f : 0;
    float w = pushT > .18f && pushT < .48f ? 1.f : 0;
    if (pushT >= .18f && pushT - DT < .18f) snd.play(SX_PUSH, .30f, 0, r.r(.9f, 1.1f));
    float accel = kick ? (1.8f + 11.f * w) * (1 - s / (CRUISE_MAX + .8f)) : 2.8f;
    s = std::min(CRUISE_MAX, s + accel * DT);
  }
  if (pushT >= 0) {
    pushT += DT;
    bool keepPush = manualPush || (autoCruise && s < CRUISE_MAX - .8f);
    if (pushT > .78f && !keepPush) pushT = -1;
  }
  float drag = .16f + .0055f * s * s + (manual ? .25f : 0) + (wet > .5f ? .6f : 0);
  if (brake) {
    drag += 8.5f;
    brakeT = .1f;
    pushT = -1;
  }
  brakeT -= DT;
  if (!held) {
    float floorS = 0;
    if (!brake && n.y > .8f) {
      if (wantOllie && !manual)
        floorS = std::min(s, PUSH_MAX);
      else if (autoCruise && s >= CRUISE_MAX)
        floorS = CRUISE_MAX;
    }
    s = fabsf(s) > drag * DT ? s - sgn(s) * drag * DT : 0;
    if (floorS > 0 && s < floorS) s = floorS;
    vel = F * s;
  }
  // pop / buffered tricks
  flipBufT -= DT;
  const FlipDef *fl = flipBufT > 0 ? flipBuf : nullptr;
  flipBuf = nullptr;
  for (auto &f : FLIPS)
    if (in.hit[f.k]) fl = &f;
  if (fl) {
    pop(std::max(crouch, .62f));
    startFlip(*fl);
    return;
  }
  if (charging && !in.down[K_OLLIE]) {
    pop(crouch);
    return;
  }
  if (popBufT > 0) {
    pop(.4f);
    return;
  }
  // manual
  if (!in.down[K_MANUAL]) manDead = false;
  if (in.down[K_MANUAL] && !manDead && !held && s > 1.2f) {
    if (!manual) {
      manual = true;
      mBalV = 0;
      mT = tired * .6f;
      bare = 0;
      mBal = r.r(-.06f, .06f);
      manW = in.down[K_UP];
      manS = in.down[K_DOWN];
      if (manNew) {
        beginRec();
        trick("Manual", 80);
        event(2);
        manNew = false;
      }
    }
  } else if (manual) {
    manual = false;
    if (cb.on) {
      cb.timer = COMBO_T;
      saveRec(false);
    }
  }
  if (manual) {
    manW = manW && in.down[K_UP];
    manS = manS && in.down[K_DOWN];
    mT += DT;
    tired += DT;
    float in_ = (in.down[K_UP] && !manW ? 1.f : 0) - (in.down[K_DOWN] && !manS ? 1.f : 0);
    mBalV = damp(mBalV, wobble(mBal, mT, 3.1f), 6, DT);
    mBal += (mBalV + in_ * 2.1f) * DT;
    if (cb.on) {
      cb.base += 110 * stale() * DT;
      cb.timer = COMBO_T;
    }
    if (fabsf(mBal) > 1) {
      manual = false;
      manDead = true;
      vel *= .7f;
      popup("Lost the manual", {1, .7f, .3f, 1}, 20, 1);
      if (cb.on) {
        cb.timer = .4f;
        saveRec(false);
      }
    }
  }
  // move: roll over curbs, bump up single low steps, slide along or bounce off walls (pushing against one turns the board around), slam when too fast
  vec3 p = pos + vel * DT, dir = norm(flat(vel)), a = p + dir * .27f, wn;
  float step = STEP_UP;
  Ground hi = W.ground(a.x, a.z, pos.y + BUMP_UP);
  if (s > 1.4f && n.y > .985f && hi.y > pos.y + STEP_UP) {
    vec3 b = p + dir * .62f;
    if (W.ground(b.x, b.z, pos.y + .6f).y < hi.y + .05f) step = BUMP_UP;
  }
  const bool wantDrive = manualPush || autoCruise || (wantOllie && !brake && !manual && !held);
  vec3 away;
  for (int i = 0; i < 2 && walls(p, .22f, step, 1.5f, wn, deckOf(g.id)); i++) {
    away += wn;
    float vn = dot(vel, wn);
    if (vn < -SLAM) {
      pos = p;
      bail("Slammed!");
      return;
    }
    if (vn < 0) {
      vel -= wn * (vn * 1.22f);
      if (vn < -.8f) snd.play(SX_CURB, .4f);
      vec3 t = flat(vel);
      float d = wrapPi(atan2f(t.z, t.x) - yaw);
      if (len(t) > .4f && fabsf(d) < 1.4f)
        yaw += d * .25f;
      else if (wantDrive && vn < -.4f)
        yaw += d < 0 ? -.2f : .2f;
    }
  }
  press = damp(press, away, 8, DT);
  if (wantDrive && s < 1.8f && len(flat(vel)) < .4f && len(away) > .3f && len(press) > .02f) {  // out of a corner, or off along a single wall
    float d = wrapPi(atan2f(press.z, press.x) - yaw);
    if (dot(norm(press), norm(away)) > .95f) d -= sgn(d) * std::min(fabsf(d), .95f);
    yaw += clampf(d * 3, -3.2f, 3.2f) * DT;
  }
  Ground g2 = W.ground(p.x, p.z, pos.y + step);
  float yb = pos.y + vel.y * DT - .5f * GRAV * DT * DT, drop = pos.y - g2.y;
  bool flatish = n.y > .985f && g2.n.y > .985f, lip = deckOf(g.id) >= 0 && g2.id != g.id && vel.y > 2.0f;
  if (lip || (g2.y < yb - .045f && !(flatish && drop < .19f))) {
    vec3 nn = n;
    pos = lip ? vec3{pos.x, std::max(pos.y, yb), pos.z} : vec3{p.x, std::max(yb, g2.y), p.z};
    beginRec();
    toAir(false);
    if (launchVert(nn, g.id)) {
      event(0);
      snd.play(SX_CLANK, .3f);
    } else if (vel.y > 1)
      snd.play(SX_CURB, .4f, 0, .8f);
    return;
  }
  float pop_ = pos.y + vel.y * DT - g2.y;
  if (fabsf(pop_) > .03f) {
    visY += pop_;
    snd.play(SX_CURB, .25f + .3f * sat(s / 6));
    if (pop_ < 0) vel *= pop_ < -STEP_UP ? .84f : .95f;
  }
  pos = {p.x, g2.y, p.z};
  if (dot(g2.n, n) < .9999f) {
    float sp = dot(vel, fwd());
    vec3 h = flat(vel);
    if (deckOf(g.id) >= 0 && g2.id != g.id && n.y < .8f && g2.n.y > .985f && sp > .3f) {
      float l = len(h);
      yaw = l > .05f ? atan2f(h.z, h.x) : yaw;
      sp = std::max(l, std::min(sp, 1.6f));
    }  // tipping over the lip keeps the real direction of travel
    n = g2.n;
    vel = held ? projPlane(vel, n) : fwd() * sp;
  }
  up = norm(damp(up, n, 22, DT));
  safeT += DT;
  if (safeT > .25f && n.y > .99f && s > .5f && g2.surf != SF_WOOD) {
    safeT = 0;
    trail.push_back({pos, yaw});
    if (trail.size() > 16) trail.erase(trail.begin());
  }
}
void Skater::air_(const Input &in) {
  airT += DT;
  vel.y -= GRAV * DT;
  airTop = std::max(airTop, pos.y);
  noGrind = std::max(0.f, noGrind - DT);
  if (vert) vertPath(in.down[K_DOWN]);
  wantMod = in.down[K_UP] ? 1 : in.down[K_DOWN] ? -1 : 0;
  float rt = vert ? 9 : seekRail();
  // spin with A / D; let go and the board lines itself up for the landing
  spinV = damp(spinV, steer * SPIN_RATE, 11, DT);
  yaw += spinV * DT;
  spin += spinV * DT;
  bool idle_ = fabsf(steer) < .3f;
  if (!idle_)
    align = false;
  else if ((align || tl < .45f) && len(vel) > .8f) {
    float d = wrapPi(aimYaw - yaw);
    if (fabsf(d) > PI * (align ? .55f : .5f)) d = wrapPi(d + PI);
    d *= 1 - expf(-6.5f * DT);
    yaw += d;
    if (!align) spin += d;
  }
  // flips and grabs
  flipBufT -= DT;
  popBufT -= DT;
  if (in.down[K_OLLIE])
    charging = true;
  else if (charging) {
    charging = false;
    popBufT = .16f;
  }
  if (!grab)
    for (auto &f : FLIPS)
      if (in.hit[f.k]) flipKey(f);
  if (flip) {
    flipT += DT * clampf((flipDur - flipT) / std::max(tl - .03f, .05f), 1, 1.35f);
    if (flipT >= flipDur) endFlip();
  }
  catchT += DT;
  int gk = in.down[K_INDY] ? 1 : in.down[K_METHOD] ? 2 : 0;
  if (gk && !flip && airT > .06f && (tl > .16f || grab)) {
    if (!grab) {
      grab = gk;
      grabT = 0;
    }
    grabT += DT;
    if (!grabScored && grabT > .12f) {
      grabScored = true;
      trick(grab == 1 ? "Indy Grab" : "Method", grab == 1 ? 120.f : 160.f);
      airTricks++;
    }
    if (grabScored) cb.base += 260 * DT;
    if (tl < .10f) grab = 0;
  } else
    grab = 0;
  // move
  vec3 p = pos + vel * DT, wn;
  int qi = vert ? vertQ : quarterAt(p);
  for (int i = 0; i < 2 && walls(p, .20f, AIR_STEP, 1.4f, wn, deckOf(qi)); i++) {
    float vn = dot(vel, wn);
    if (vn < -SLAM) {
      pos = p;
      bail("Slammed!");
      return;
    }
    if (vn < 0) vel -= wn * (vn * 1.15f);
  }
  // Keep airborne skaters inside underground tunnel / caisson ceiling clearance.
  if (const float top = ceilingY(p) - 1.9f; p.y > top) {
    p.y = top;
    if (vel.y > 0) vel.y = 0;
  }
  pos = p;
  if (airT > .07f && tryGrind()) return;
  // time to touch down and the surface there
  tl = 1.2f;
  vec3 ln{0, 1, 0}, q = pos, v = vel;
  for (int i = 0; i < 24; i++) {
    v.y -= GRAV * .05f;
    q += v * .05f;
    Ground g = W.ground(q.x, q.z, q.y + .35f);
    if (q.y <= g.y) {
      tl = (i + .5f) * .05f;
      ln = g.n;
      break;
    }
  }
  if (rt < tl) {
    tl = rt;
    ln = {0, 1, 0};
  }
  aimYaw = yawOn(projPlane(v, ln), ln);
  up = norm(lerp(up, ln, vert ? 1 - expf(-9 * DT) : sat(DT / std::max(tl, .05f) * 1.6f)));
  Ground g = W.ground(pos.x, pos.z, pos.y + AIR_STEP + .01f);
  if (pos.y <= g.y + .002f) {
    if (vel.y <= 0 || dot(vel, g.n) < 0)
      land(g);
    else
      setY(g.y);
  }
  if (pos.y < -30) bail("Lost");
}
void Skater::grind_(const Input &in) {
  const Rail &q = W.rails[rail];
  vec3 d;
  if (q.p.size() < 2 || len(q.at(gs) + snapO - pos) > 3) {
    rail = -1;
    event(5);
    toAir(false);
    return;
  }  // a car has knocked it over
  gT += DT;
  tired += DT;
  q.at(gs, &d);
  d = d * gdir;
  gv += -GRAV * d.y * DT - (q.surf == SF_METAL ? .45f : 1.0f) * DT;
  gs += gv * gdir * DT;
  snapO = damp(snapO, {0, 0, 0}, 16, DT);
  pos = q.at(gs, &d) + snapO;
  d = d * gdir;
  vel = d * gv;
  yaw += wrapPi(atan2f(d.z, d.x) + gYaw - yaw) * (1 - expf(-16 * DT));
  n = up = norm(cross(cross(d, vec3{0, 1, 0}), d));
  cb.base += (gType >= 3 ? 190 : 150) * stale() * DT;
  cb.timer = COMBO_T;
  balV = damp(balV, wobble(bal, gT, (float)rail), 6, DT);
  bal += (balV + steer * 2.4f) * DT;
  if (fabsf(bal) > 1) {
    vel += norm(cross(d, vec3{0, 1, 0})) * sgn(bal) * 2.f;
    bail("Lost balance!");
    return;
  }
  if (!q.closed && (gs <= 0 || gs >= q.total) && !nextRail(q.at(gs), d)) {
    if (W.ray(pos + vec3{0, .5f, 0}, norm(flat(d)), 1.6f, true) < 1.5f) gv = std::min(gv, SLAM * .85f);
    leaveRail(1.1f, 0);
    return;
  }
  if (gv < .6f) {
    leaveRail(.8f, 1.2f * sgn(bal));
    return;
  }
  for (auto &f : FLIPS)
    if (in.hit[f.k]) {
      popOut(4.5f);
      startFlip(f);
      return;
    }
  if (in.down[K_OLLIE]) {
    charging = true;
    crouch = std::min(1.f, crouch + DT / .3f);
  } else if (charging)
    popOut(lerp(3.6f, 5.0f, crouch));
}
void Skater::step(const Input &in, bool active) {
  tick++;
  float dw = (in.down[K_RIGHT] ? 1.f : 0) - (in.down[K_LEFT] ? 1.f : 0);
  float want = fabsf(in.lx) > fabsf(dw) ? in.lx : dw;
  steer = damp(steer, want, 13, DT);
  landT += DT;
  bannerT += DT;
  lastBankT += DT;
  visY = damp(visY, 0, 16, DT);
  shake = damp(shake, 0, 5, DT);
  fade = std::min(1.f, fade + DT * 3.2f);
  pitchV = damp(pitchV, 0, 7.5f, DT);
  for (auto &p : pops) p.t += DT;
  while (!pops.empty() && pops[0].t > pops[0].life) pops.erase(pops.begin());
  resetT += DT;
  if (in.hit[K_RESET]) {
    vec3 p = pos;
    float y = yaw;
    if (resetT < 2.5f && sidewalk(p, y))
      respawn(p, y);
    else
      respawnNear();
    resetT = 0;
    return;
  }                     // R: back a second; twice: to the street
  if (st == SK_BAIL) {  // the recording follows the tumble; any skate key gets up early
    bailT += DT;
    ragdoll();
    if (bailT < 1.3f && last.bail) last.t1 = tick;
    if (bailT > .9f && bailT < 1.9f)
      for (int k = K_UP; k <= K_MANUAL; k++)
        if (in.hit[k]) bailT = 1.9f;
    if (bailT > 1.9f) fade = std::max(0.f, fade - DT * 8);
    if (bailT > 2.2f) respawnNear();
    return;
  }
  if (st == SK_GROUND)
    ground_(in, active);
  else if (st == SK_AIR)
    air_(in);
  else if (st == SK_GRIND)
    grind_(in);
  if (st == SK_BAIL) return;
  if (st == SK_GROUND && cb.on && !manual) {
    cb.timer -= DT * (charging ? .45f : 1);
    if (cb.timer <= 0) bank();
  }
  // puddles, and the fountain
  wet = 0;
  for (auto &q : R.pud) {
    if (q.r < .1f) continue;
    float dx = pos.x - q.x, dz = (pos.z - q.z) / q.sq;
    if (dx * dx + dz * dz < q.r * q.r * .8f && pos.y < .2f && st == SK_GROUND) wet = 1;
  }
  vec3 fd = flat(pos - W.fountain);
  if (len(fd) < W.fountainR - .55f && pos.y < W.fountainY && len(fd) < 8 && st != SK_GRIND) {
    snd.play(SX_SPLASH, 1);
    fx.burst({pos.x, W.fountainY, pos.z}, {0, 2.6f, 0}, 160, 2.3f, {.86f, .93f, 1}, .6f, .04f, 0, 9.8f, 1.1f);
    bail("Went for a swim!");
    return;
  }
  if (const float wy = waterY(pos); pos.y < wy - .25f) {
    snd.play(SX_SPLASH, 1);
    fx.splash({pos.x, wy, pos.z}, std::min(3.f, 1 + len(vel) * .12f));
    vel *= .5f;
    bail("Went for a swim!");
    return;
  }
  kickCones(pos, vel, DR_PLAYER);
  animate();
  look = norm(damp(look, norm(flat(vel) + yawDir(yaw) * .5f) + vec3{0, st == SK_AIR ? -.35f : -.10f, 0}, 9, DT));
}
void Skater::write(Snap &s) const {
  s.sk = sk;
  s.boardP = bpos;
  s.boardQ = bq;
  s.pos = pos;
  s.vel = vel;
  s.up = up;
  s.heading = yaw;
  int f = 0;
  if (st == SK_GROUND) f |= SNF_GROUND;
  if (st == SK_GRIND) {
    f |= SNF_GRIND;
    if (W.rails[rail].surf == SF_METAL) f |= SNF_METAL;
  }
  if (wet > .5f) f |= SNF_WET;
  if (st == SK_BAIL) f |= SNF_BAIL;
  if (manual) f |= SNF_MANUAL;
  if (landT < .02f) f |= SNF_LAND;
  if (brakeT > 0) f |= SNF_BRAKE;
  s.flags = f;
}
