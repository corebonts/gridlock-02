// Holds and props of the street scenes: the poses and the things in the hands of anglers, chess players, skaters, buskers and the rest.
// Both work from the snapshot alone, so replays show them. personSkel skips the pose hook for those diving, sitting down or in one of its whole-body poses.
// Who carries no dog has the place he looks at or reaches for in NpcS::pet: the dent, the shoulder, the arm.

// Bodies that bend, squat and kneel. The kneeling ones have the right knee on the ground: KNEEL upright, KNEEL_LOW sitting back on the heel to reach down.
static const PoseKey PO_STAND = {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
                     PO_BEND = {{0, -.13f, .875f, .24f, .56f, 0, .05f, .16f, .10f, 0, .12f, 0, -.12f, 0, .13f, 0, .20f, -.50f, .02f, .34f, -.36f, .02f, -.62f}},
                     PO_KNEES = {{0, -.17f, .850f, .30f, .62f, 0, 0, 0, .04f, 0, .15f, 0, .02f, 0, .16f, 0, .20f, -.46f, .0f, .20f, -.46f, .0f, -.55f}},
                     PO_SQUAT = {{0, -.16f, .400f, .10f, .34f, 0, 0, .10f, .12f, 0, .14f, 0, -.12f, 0, .15f, -.75f, .34f, -.30f, .02f, .40f, -.24f, .02f, -.20f}},
                     PO_KNEEL = {{0, 0, .505f, .02f, .14f, 0, .06f, .10f, .41f, 0, .13f, 0, -.57f, 0, .10f, -1.20f, .32f, -.34f, .0f, .38f, -.30f, -.02f, -.35f}},
                     PO_KNEEL_LOW = {{0, -.04f, .405f, .14f, .44f, 0, .06f, .14f, .43f, 0, .15f, 0, -.33f, 0, .10f, -1.20f, .36f, -.36f, .0f, .42f, -.34f, -.02f, -.55f}};
// Body b with the feet, and by `knee` the right knee, on the ground they are over: slopes, steps and kerbs.
static Skel planted(const NpcS &n, const Look &L, BodyIn b, float knee) {
  const float s = L.scale;
  auto rise = [&](vec3 at) {
    const vec3 g = n.p + (at - n.p) * s;
    return clampf((W.ground(g.x, g.z, n.p.y + .45f).y - n.p.y) / s, -.32f, .32f);
  };
  const float l = rise(b.anL), r = rise(b.anR);
  b.anL.y += l, b.toeL.y += l, b.anR.y += r, b.toeR.y += r;
  Skel k = solveBody(b);
  for (int i = 0; i < 3 && knee > .01f; i++) {
    const float e = n.p.y + rise(k.j[J_KNR]) + .065f - k.j[J_KNR].y;
    b.pelvis.y += e * knee;
    k = solveBody(b);
  }
  return sized(k, n.p, s);
}
#include "pastime_poses.inl"
#include "skater_spots.inl"
#include "skater_poses.inl"
#include "golf_poses.inl"
static void scenePose(const NpcS &n, const Look &L, const Snap &s, Skel &k, vec3 &lk) {  // lk: which way the head is turned
  if (n.hold < HD_ROD || n.phone < .01f) return;
  const float w = smooth(0, 1, n.phone), sc = L.scale, t = s.t;
  if (n.hold == HD_GOLF) return golferPose(n, L, k, lk, w);
  if (pastimePose(n, L, s, k, lk, w)) return;
  const vec3 F = yawDir(n.yaw), U{0, 1, 0}, Rt{-F.z, 0, F.x};
  const bool left = n.kit & KT_LEFT, busy = L.hold;
  vec3 *j = k.j;
  auto reach = [&](int q, vec3 h, float e, vec3 pole, vec3 palm) {
    const int a = q ? J_SHR : J_SHL, pm = q ? J_PMR : J_PML;
    const vec3 at = lerp(j[a + 2], h, e), was = j[pm] - j[a + 2];
    vec3 hand = at;
    j[a + 1] = ik2(j[a], hand, UARM * sc, FARM * sc, pole);
    j[a + 2] = hand;
    j[pm] = hand + lerp(was, palm, e);
  };
  auto sway = [&](vec3 d) {
    for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR}) j[q] += d;
  };
  switch (n.hold) {
    case HD_DENT:     // n.b 0: bends and feels along the dent, 1: hands on the knees, 2: down on his haunches
    case HD_KNEEL: {  // beside somebody on the ground, his hand going out to him
      const bool kneel = n.hold == HD_KNEEL;
      const int kind = (int)(n.b + .5f);
      const vec3 to = n.p + (n.pet - n.p) / sc;
      const float low = kneel ? smooth(.80f, .35f, to.y - n.p.y) : 0;
      const PoseKey key = kneel ? mixKey(PO_KNEEL, PO_KNEEL_LOW, low) : kind == 1 ? PO_KNEES : kind == 2 ? PO_SQUAT : PO_BEND;
      BodyIn b = poseBody(n.p, n.yaw, mixKey(PO_STAND, key, w), L);
      if (kneel) b.anR.y += .07f * sinf(PI * w), b.toeR.y += .07f * sinf(PI * w);
      const float e = smooth(.35f, 1, w), feel = sinf(t * 1.7f + n.id);
      b.look = norm(lerp(b.look, norm(n.pet - n.p - (b.pelvis - n.p) * sc - U * (.55f * sc)), e));
      if (kneel || kind != 1) {
        const vec3 sh = shoulderAt(b, 1), d = to + (kneel ? U * (.03f + .012f * feel) : Rt * (.09f * feel) + U * .02f) - sh;
        const float r = len(d);
        reachTo(b, 1, sh + d * (std::min(r, .53f) / std::max(r, .01f)), Rt * .7f - U * .5f - F * .3f, e, kneel ? U * -.05f + F * .03f : F * .06f);
        if (kneel && low > .3f) reachTo(b, 0, lerp(b.haL, to - U * .05f - Rt * .22f - F * .10f, .75f), -Rt * .8f - U * .4f, e * low, U * -.06f);
      }
      if ((!kneel || low <= .3f) && kind != 1)  // the other hand on the thigh
        reachTo(b, 0, b.pelvis - U * (kind == 2 || kneel ? -.05f : .22f) + F * (kind == 2 || kneel ? .34f : .24f) - Rt * .13f, -Rt * .8f - F * .4f, e, U * -.06f);
      if (kind == 1 && !kneel)
        for (int q = 0; q < 2; q++) {
          const vec3 o = Rt * (q ? 1.f : -1.f);
          reachTo(b, q, n.p + U * .56f + F * .13f + o * .15f, o * .9f - F * .2f, e, U * -.04f - F * .04f);
        }
      k = blendSkel(k, planted(n, L, b, kneel ? smooth(.55f, 1, w) : 0), smooth(0, .3f, w));
      lk = norm(k.j[J_LOOK] - k.j[J_HEAD]);
      break;
    }
    case HD_WHAT: {  // both arms out, palms up: look at this
      const float up = .5f + .5f * sinf(t * 5.2f + n.id), sh = smooth(.2f, .9f, sinf(t * 1.3f + n.id * .8f));
      sway((U * (.012f * up) - F * .035f) * w);
      for (int q = 0; q < 2; q++) {
        if ((q && left) || (!q && busy)) continue;
        const vec3 o = Rt * (q ? 1.f : -1.f), a = j[q ? J_SHR : J_SHL];
        reach(q, a + (F * (.27f + .04f * sh) + o * (.27f + .05f * up) + U * (-.17f + .10f * up + .10f * sh)) * sc, w, o * .5f - U - F * .2f, U * .06f + o * .03f);
      }
      lk = norm(lk + U * .10f);
      break;
    }
    case HD_HEAD:  // both hands on the head
      sway(F * (.03f * w));
      for (int q = 0; q < 2; q++) {
        if ((q && left) || (!q && busy)) continue;
        const vec3 o = Rt * (q ? 1.f : -1.f);
        reach(q, j[J_HEAD] + (U * .075f + o * .105f + F * .015f) * sc, w, o + F * .35f + U * .25f, o * -.05f - U * .03f);
      }
      lk = norm(lk - U * (.30f * w) + Rt * (.22f * w * sinf(t * 2.2f + n.id)));
      break;
    case HD_FIST: {  // shaken at somebody
      const int q = left ? 0 : 1;
      const vec3 o = Rt * (q ? 1.f : -1.f), a = j[q ? J_SHR : J_SHL];
      const float b = sinf(t * 15 + n.id), on = smooth(-.5f, .1f, sinf(t * 2.1f + n.id));
      sway(F * (.045f * w));
      reach(q, a + (F * (.27f + .05f * b * on) + U * (.13f + .05f * b * on) + o * .07f) * sc, w, o * .7f - U, o * -.112f);
      if (!(q ? busy : left)) reach(1 - q, j[J_PELVIS] - o * (.21f * sc) + (U * .07f + F * .02f) * sc, w, -o - F * .5f, o * .07f);
      break;
    }
    case HD_STEADY: {  // a hand under somebody's arm, the other at his back
      const float side = dot(n.pet - n.p, Rt) > 0 ? 1.f : -1.f;
      for (int q = 0; q < 2; q++) {
        if (q && left) continue;
        const vec3 a = j[q ? J_SHR : J_SHL], o = Rt * (q ? 1.f : -1.f), d = n.pet + ((q > 0) == (side > 0) ? U * .10f : U * -.10f) + o * .05f - a;
        const float r = len(d);
        reach(q, a + d * (std::min(r, .50f * sc) / std::max(r, .01f)), w, o * .5f - U, d * (.06f / std::max(r, .01f)));
      }
      break;
    }
    case HD_TUG: {  // the dog has other ideas
      const vec3 d = norm(flat(n.pet - n.p));
      const float jerk = .5f + .5f * sinf(t * 9 + n.id);
      sway(d * ((-.075f + .03f * jerk) * w));
      reach(0, j[J_SHL] + (d * (.44f + .03f * jerk) - U * .20f) * sc, w, -Rt * .5f - U, U * -.112f);
      if (!left) reach(1, j[J_HAL] - d * (.11f * sc) + U * .02f, w * .9f, Rt * .5f - U, U * -.112f);
      break;
    }
    case HD_BOARD:  // the board hangs from his hand by the nose
    {
      const vec3 hand = boardHand(j, F, Rt, sc);
      if (w < .97f) {  // a foot on the tail, and down a little to meet the nose
        const BoardUp b = boardUp(n.pet, yawDir(n.petYaw), U, F, Rt, hand, w);
        const float down = smooth(0, .16f, w) * smooth(.95f, .5f, w), foot = smooth(0, .12f, w) * smooth(.62f, .42f, w);
        sway(F * (.10f * down) - U * (.10f * down));
        j[J_PELVIS] -= U * (.05f * down), j[J_HIPL] -= U * (.05f * down), j[J_HIPR] -= U * (.05f * down);
        const vec3 tail = n.pet - yawDir(n.petYaw) * .33f - F * .02f + U * (ANKLE * sc + .10f * smooth(.3f, 0, w)), d = (tail - j[J_ANR]) * foot;
        j[J_ANR] += d, j[J_TOER] += d, j[J_SOR] += d;
        j[J_KNR] = ik2(j[J_HIPR], j[J_ANR], THIGH * sc, SHIN * sc, F + Rt * .25f);
        j[J_KNL] = ik2(j[J_HIPL], j[J_ANL], THIGH * sc, SHIN * sc, F - Rt * .2f);
        reach(1, lerp(hand + F * .10f, b.nose, smooth(.25f, .5f, w)), smooth(0, .4f, w), Rt * .6f - F * .5f, Rt * -.07f);
      } else
        reach(1, hand, w, Rt * .6f - F * .5f, Rt * -.07f);
      break;
    }
    case HD_DECK: {  // a foot on his board, rolling it to and fro
      const vec3 an = n.pet + U * (DECK_Y + ANKLE * sc + .012f), d = lerp(j[J_ANR], an, w) + U * (.09f * sinf(PI * w)) - j[J_ANR];
      j[J_ANR] += d, j[J_TOER] += d, j[J_SOR] += d;
      sway(-Rt * (.045f * w));
      for (int q : {J_PELVIS, J_HIPL, J_HIPR}) j[q] -= Rt * (.045f * w);
      j[J_KNR] = ik2(j[J_HIPR], j[J_ANR], THIGH * sc, SHIN * sc, F + Rt * .25f);
      j[J_KNL] = ik2(j[J_HIPL], j[J_ANL], THIGH * sc, SHIN * sc, F - Rt * .2f);
      break;
    }
    default:
      break;
  }
}
static void sceneProp(MB &b, const NpcS &n, const Look &L, const Skel &k, const Snap &s, bool fine) { pastimeProp(b, n, L, k, s, fine); }  // k: the skeleton after personSkel
