#include "game.h"
// Is something slim (lamp post, trunk, phone booth) standing between two points?
bool ChaseCam::post(vec3 a, vec3 b) {
  vec3 e = flat(b - a);
  float L2 = dot(e, e) + 1e-4f;
  for (int si : W.list((a + b) * .5f, len(e) * .5f + 1)) {
    const Solid &s = W.sol[si];
    if (!s.thin || std::max(s.hx, s.hz) > .5f || s.yb < 1.5f) continue;
    vec3 c = flat(vec3{s.cx, 0, s.cz} - a);
    float k = sat(dot(c, e) / L2);
    if (k > .04f && len(c - e * k) < std::max(s.hx, s.hz) + .10f && lerp(a.y, b.y, k) < s.yb) return true;
  }
  return false;
}
// Slides the lens around trunks and posts instead of through them. b: the way it looks, rt: its right.
void ChaseCam::aside(vec3 &e, vec3 b, vec3 rt) {
  for (int ti : W.list(e, 1.2f)) {
    const Solid &t = W.sol[ti];
    float r = std::max(t.hx, t.hz) + .30f;
    if (!t.thin || r > .8f || t.yb < e.y || t.y0 > e.y) continue;
    vec3 c = flat(vec3{t.cx - e.x, 0, t.cz - e.z});
    float al = dot(c, b), la = dot(c, rt), half = sqrtf(std::max(0.f, r * r - al * al));
    if (fabsf(la) < half) e += rt * ((la > 0 ? -1.f : 1.f) * (half - fabsf(la)));
  }
}
// How far one can see from o towards d before a vehicle is in the way.
float ChaseCam::traffic(vec3 o, vec3 d, float L, float pad, int skip) {
  float t = L;
  for (auto &c : cars.v)
    if (c.on && c.id != skip && carNear(c, o + d * (L * .5f), L * .5f + 1)) t = std::min(t, carRay(c, o, d, t + pad) - pad);
  return t;
}
// How far along a..b (0..1) the first fence panel stands.
float ChaseCam::fence(vec3 a, vec3 b) {
  float best = 1;
  vec3 e = b - a;
  for (int si : W.list((a + b) * .5f, len(e) * .5f + 1)) {
    const Solid &s = W.sol[si];
    if (!s.thin || std::max(s.hx, s.hz) <= .5f || s.yb < 1.5f) continue;
    float ox = a.x - s.cx, oz = a.z - s.cz, u[2] = {ox * s.cs + oz * s.sn, -ox * s.sn + oz * s.cs},
          d[2] = {e.x * s.cs + e.z * s.sn, -e.x * s.sn + e.z * s.cs}, h[2] = {s.hx, s.hz}, t0 = 0, t1 = best;
    for (int i = 0; i < 2; i++) {
      float q = fabsf(d[i]) < 1e-5f ? 1e-5f : d[i], p0 = (-h[i] - u[i]) / q, p1 = (h[i] - u[i]) / q;
      t0 = std::max(t0, std::min(p0, p1));
      t1 = std::min(t1, std::max(p0, p1));
    }
    if (float y = a.y + e.y * t0; t0 > 0 && t0 < t1 && y < s.yb + .1f && y > s.y0 - .1f) best = t0;
  }
  return best;
}
// How far along a..b (0..1) the first stair tread or landing over his head stands. They are thin, so rays go through them like through a rail, but from
// above they hide him like a floor.
float ChaseCam::treads(vec3 a, vec3 b) {
  vec3 e = b - a;
  float L = len(e), best = L;
  if (L < .01f) return 1;
  for (int si : W.list((a + b) * .5f, L * .5f + 1)) {
    const Solid &s = W.sol[si];
    if (s.thin && s.t == SOL_BOX && s.surf == SF_METAL && s.y0 > a.y && s.yb - s.y0 < .31f && std::min(s.hx, s.hz) > .15f && std::max(s.hx, s.hz) > .55f)
      best = std::min(best, s.hit(a, e / L, best));
  }
  return best / L;
}
// The surface the lens must stay above: the highest one up to yMax that is not wholly over his head. A roof is not a floor, however close under it the
// camera is; taking it for one put the camera on top of it.
float ChaseCam::floorUnder(vec3 e, float yMax, float head) {
  Ground g = W.ground(e.x, e.z, yMax);
  while (g.id >= 0 && W.sol[g.id].y0 > head) g = W.ground(e.x, e.z, std::min(W.sol[g.id].y0, g.y) - .01f);
  return g.y;
}
View ChaseCam::update(const Snap &s, const Skater &k, float dt, bool title) {
  along.step(s, [&](const Carry &q) {
    tgt = q.point(tgt);
    eye = q.point(eye);
    yaw = wrapPi(yaw + q.turn);
  });
  float sp = len(flat(s.vel));
  bool bail = s.flags & SNF_BAIL;
  vec3 o = bail ? s.sk.j[J_PELVIS] + vec3{0, .3f, 0} : s.pos + vec3{0, .95f, 0};
  if (init && len(o - tgt) > 3) init = false;
  if (!init) {
    yaw = s.heading;
    yawV = lift = dodge = dodgeTo = 0;
    boom = 9;
  }
  // heading: a damped spring towards the direction of travel, held still over the lip of a quarter pipe
  float want = sp > 1.2f && !bail ? atan2f(s.vel.z, s.vel.x) : s.heading,
        w = bail || k.vert   ? 0
            : k.st == SK_AIR ? 3.f
                             : lerp(4.4f, 6.4f, sat(sp / 6)),
        dd = wrapPi(want - yaw);
  if (fabsf(dd) > 2.6f && fabsf(yawV) > .1f) dd = fabsf(dd) * sgn(yawV);
  if (w > 0)
    yawV += (w * w * clampf(dd, mode == 1 ? -.7f : -.9f, mode == 1 ? .7f : .9f) - 2 * w * yawV) * dt;
  else
    yawV = damp(yawV, 0, 6, dt);
  yaw = wrapPi(yaw + yawV * dt);
  vec3 ld = flat(s.vel) * .10f;
  float ll = len(ld);
  if (ll > .01f) ld = ld * (std::max(0.f, std::min(ll, W.ray(o, ld / ll, ll + .3f) - .3f)) / ll);
  vec3 q = o + ld;
  tgt =
      init ? vec3{damp(tgt.x, q.x, 14, dt), damp(tgt.y, q.y, k.st == SK_AIR ? 6.f + std::max(0.f, -s.vel.y) * 1.5f : 9.f, dt), damp(tgt.z, q.z, 14, dt)} : q;
  float D = mode == 0   ? 4.1f + sp * .11f
            : mode == 1 ? 6.4f + sp * .12f
                        : 2.9f,
        H = (mode == 0   ? 1.12f
             : mode == 1 ? 2.2f
                         : -.35f) +
            (k.st == SK_AIR ? .22f : 0);
  if (bail) H = std::max(H, .7f);
  {
    vec3 q2 = o - yawDir(yaw + dodge) * D;
    H = std::min(H, std::min(W.ray(o, {0, 1, 0}, 5), W.ray({q2.x, o.y, q2.z}, {0, 1, 0}, 5)) - .45f);
  }  // duck under scaffolds
  dist = init ? damp(dist, D, 4, dt) : D;
  height = init ? damp(height, H, 4, dt) : H;
  // step sideways when something slim hides the skater for more than a moment
  vec3 hip = s.sk.j[J_PELVIS] + vec3{0, .12f, 0};
  auto room = [&](vec3 e) {
    float L = len(e - o), m = L, f = fence(o, e);
    vec3 rt = rightOf(norm(flat(e - o)));
    for (float x : {0.f, .3f, -.3f}) {
      vec3 g = e + rt * x - o;
      float l = len(g);
      m = std::min(m, (std::min(W.ray(o, g / l, l + .35f), traffic(o, g / l, l + .35f, 0)) - .35f) / l * L);
    }
    return f < 1 ? std::min(m, f * L - .3f) : m;
  };
  auto cut = [&](vec3 e) {
    if (post(o, e) || room(e) < 1.8f) return true;
    vec3 d = e - hip;
    float L = len(d);
    return bail && W.ray(hip, d / L, L) < L - .1f;
  };
  auto place = [&](float off) { return tgt - yawDir(yaw + off) * dist + vec3{0, height + lift, 0}; };
  if (room(place(dodge)) < 2.3f || fabsf(dodge) > .9f) dodge = wrapPi(dodge - yawV * dt);  // boxed in: stay put while he turns
  hid = cut(place(dodge)) ? hid + dt : 0;
  if (hid > (room(place(dodge)) < 1.4f ? .02f : .10f)) {
    bool ok = false;
    for (float a : {.14f, -.14f, .26f, -.26f, .40f, -.40f, .58f, -.58f, .8f, -.8f}) {
      vec3 e = place(a), d = e - o;
      float L = len(d);
      if (!cut(e) && W.ray(o, d / L, L) >= L - .1f) {
        dodgeTo = a;
        ok = true;
        break;
      }
    }
    float best = 9;
    if (!ok)
      for (float a = -2.5f; a < 2.6f; a += .25f)
        if (vec3 e = place(a); fabsf(a - dodge) + .5f * fabsf(a) < best && !post(o, e) && room(e) > 2.3f) {
          best = fabsf(a - dodge) + .5f * fabsf(a);
          dodgeTo = a;
        }  // back against a wall: look along it
    clear = 0;
  } else if (!cut(place(0)) && (fabsf(dodge) > .9f || !cut(place(dodge * .5f)))) {
    clear += dt;
    if (clear > .35f) dodgeTo = 0;
  }
  dodge = damp(dodge, dodgeTo, std::max(fabsf(dodge), fabsf(dodgeTo)) > .9f ? 7.f : dodgeTo != 0 ? 5.f : 2.2f, dt);
  // rise over cars, barriers and ramp decks, then shorten the boom in front of real walls
  vec3 b = yawDir(yaw + dodge), rt = rightOf(b), e0 = tgt - b * dist + vec3{0, height, 0};
  float need = 0;
  for (float u : {.3f, .45f, .6f, .75f, .9f, 1.f, 1.08f}) {
    vec3 p = lerp(o, e0, u);
    need = std::max(need, o.y + (std::max(floorUnder(p, o.y + 1.1f, o.y), carsGround(p, o.y + 1.1f, nullptr)) + .24f - o.y) / std::min(u, 1.f) - e0.y);
  }
  need = std::min(need, 2.3f);
  lift = init ? damp(lift, need, need > lift ? 9.f : 2.5f, dt) : need;
  vec3 e = e0 + vec3{0, lift, 0}, d = e - o;
  float L = len(d), lim = std::max(room(e), .30f);
  boom = !init ? lim : lim < boom ? damp(boom, lim, 26, dt) : damp(boom, lim, boom < 2 ? 7.f : 3.2f, dt);
  boom = std::min(boom, lim + .12f);
  if (boom < L) e = o + d * (boom / L) + vec3{0, 1.05f * (1 - boom / L) * (1 - boom / L), 0};
  e.y = std::max(e.y, floorUnder(e, std::min(e.y + .4f, o.y + 1.1f), o.y) + .28f);
  init = true;
  aside(e, b, rt);
  {
    vec3 q = e - vec3{0, .35f, 0}, no;
    if (W.collide(q, .42f, 0, .7f, no)) e.x = q.x, e.z = q.z;
  }  // not with the lens along a wall
  fov = damp(fov, (mode == 2 ? 1.36f : 1.0f) + sp * .021f, 4, dt);
  vec3 a = tgt + b * 1.2f + vec3{0, -.05f, 0};
  float n = gTime * 41, sh = k.shake > .01f ? k.shake * .09f : 0;
  if (k.st == SK_GROUND) sh += .004f * sat((sp - 5) / 4);
  e += vec3{sinf(n), sinf(n * 1.3f + 1), sinf(n * 1.1f + 2)} * sh;
  View v;
  v.roll = -clampf(yawV, -2, 2) * .012f * sat(sp / 5);
  titleT += dt;
  blend = damp(blend, title ? 1 : 0, title ? 60 : 3.2f, dt);
  if (blend > .002f) {  // title: low three-quarter view, skater on the right third, lettering room on the left
    float q = .52f + sinf(titleT * .13f) * .10f, asp = ui.W / ui.H;
    vec3 c = s.pos + vec3{0, .98f, 0}, te = c + vec3{cosf(q), 0, -sinf(q)} * 3.7f + vec3{0, -.42f + .10f * sinf(titleT * .17f), 0}, tf = norm(c - te);
    vec3 ta = c - rightOf(norm(flat(tf))) * (3.7f * tanf(.5f) * asp * .40f) + vec3{0, .10f, 0};
    float m = smooth(0, 1, blend);
    e = lerp(e, te, m);
    a = lerp(a, ta, m);
    fov = lerp(fov, 1.f, m);
  }
  replay.back += dt;
  eye = e;
  v.eye = e;
  v.at = a;
  v.fov = fov;
  v.fade = k.fade * smooth(0, .2f, replay.back + .02f);
  v.focus = 5;
  v.keep = o;
  v.live = blend < .5f;
  return v;
}
void ModeCam::look(float mx, float my) {
  if (hero.mode == PM_CAR && hero.veh >= 0 && cars.v[hero.veh].s().cls == VC_AIRCRAFT) {
    if (mx != 0 || my != 0) {
      flightYaw = wrapPi(flightYaw + mx * .0032f);
      flightTilt = clampf(flightTilt - my * .0028f, -.8f, .8f);
      freeT = 1.1f;
    }
    return;
  }
  if (mx == 0 && my == 0) return;
  float k = player.scope ? .6f * mcam.fov / .88f : player.aimW > .5f ? .6f : 1;  // the same hand moves the picture as far at every zoom
  yaw = wrapPi(yaw + mx * TUNE("camera.look.x", .0032f) * k);
  pitch = clampf(pitch + my * TUNE("camera.look.y", .0028f) * k,
                 hero.mode == PM_FOOT && player.gunOut() ? skyLimit : hero.mode == PM_GLIDE ? -.95f : std::min(-.75f, pitch),
                 hero.mode == PM_GLIDE ? 1.30f : 1.25f);
  freeT = 1.6f;
}
// How far the camera may stand from o towards d: feelers to the four sides keep the near plane out of walls, and samples along the way out of quays.
float ModeCam::room(vec3 o, vec3 d, float L) {
  vec3 r = norm(cross(d, vec3{0, 1, 0})), u = cross(r, d), e = o + d * L;
  float m = L;
  for (int i = 1; i <= 8; i++) {
    vec3 a = o + d * (L * i / 8);
    if (!underground(a) && !openCut(a.x, a.z) && terrainY(a.x, a.z) > a.y + 1.1f) {
      m = L * (i - 1) / 8;
      break;
    }
  }
  for (vec3 q : {vec3{0, 0, 0}, r * .20f, r * -.20f, u * .16f, u * -.16f}) {
    vec3 a = e + q - o;
    float l = len(a);
    m = std::min(m, (W.ray(o, a / l, l + .22f) - .22f) / l * L);
  }
  float f = ChaseCam::fence(o, e);
  if (f < 1) m = std::min(m, f * L - .25f);
  f = ChaseCam::treads(o, e);
  if (f < 1) m = std::min(m, f * L - .25f);
  return std::max(m, .10f);
}
float ModeCam::parked(vec3 o, vec3 d, float L, int skip) const {
  float t = L;
  for (auto &c : cars.v)
    if (c.on && c.id != skip && dot(c.v, c.v) < 4 && carNear(c, o + d * (L * .5f), L * .5f + 1)) t = std::min(t, carRay(c, o, d, t + .3f) - .3f);
  return std::max(t, .2f);
}
View ModeCam::update(const Snap &s, float dt) {
  along.step(s, [&](const Carry &q) {
    for (vec3 *p : {&piv, &eye, &oldEye, &oldAt}) *p = q.point(*p);
    relEye = q.dir(relEye);
    relAt = q.dir(relAt);
    yaw = wrapPi(yaw + q.turn);
  });
  const VehS *vs = (s.mode == PM_CAR || s.mode == PM_BIKE) && s.veh >= 0 && s.veh_[s.veh].kind >= 0 ? &s.veh_[s.veh] : nullptr;
  const bool ended = hero.dead || hero.busted;
  clock += dt;
  freeT -= dt;
  over = ended ? over + dt : 0;
  const float sp = len(flat(s.vel)), big = vs ? VEH[vs->kind].half.x : 0, tall = vs ? VEH[vs->kind].half.y : 0;
  if (vs && VEH[vs->kind].cls == VC_AIRCRAFT) {
    View v;
    vec3 f = qrot(vs->q, {1, 0, 0}), p = vs->p + vec3{0, VEH[vs->kind].cy, 0};
    float planePitch = asinf(clampf(f.y, -1.f, 1.f));
    if (vs->kind == VK_HELI) planePitch = clampf(planePitch * .2f - .10f + s.vel.y * .006f, -.25f, .1f);  // it leans to move: the horizon stays put, the ground in view
    if (was != 99) {
      flightPitch = planePitch;
      was = 99;
    }
    flightPitch = damp(flightPitch, planePitch, 2.8f, dt);
    if (freeT <= 0) {
      flightYaw = damp(flightYaw, 0, 5, dt);
      flightTilt = damp(flightTilt, 0, 5, dt);
    }
    float yaw0 = atan2f(f.z, f.x);
    vec3 cf = qrot(qaxis({0, 1, 0}, -yaw0), qrot(qaxis({0, 0, 1}, flightPitch), {1, 0, 0}));
    vec3 right = qrot(qaxis({0, 1, 0}, -yaw0), {0, 0, 1});
    cf = qrot(qaxis({0, 1, 0}, -flightYaw), qrot(qaxis(right, flightTilt), cf));
    vec3 back = vec3{0, 4, 0} - cf * (big + 10);
    v.eye = p + norm(back) * std::max(.5f, W.ray(p, norm(back), len(back)) - .3f);
    v.at = p + cf * 95;
    v.fov = 1 + sat(sp / 160) * .25f;
    v.roll = qrot(vs->q, {0, 0, 1}).y * .15f;
    piv = p;
    eye = oldEye = v.eye;
    oldAt = v.at;
    fov = v.fov;
    player.camEye = v.eye;
    return v;
  }
  if (player.scope && s.mode == PM_FOOT && !ended) {
    static constexpr int SCOPE = 98;
    View v;
    eye = s.pos + vec3{0, player.sneaking ? 1.15f : 1.60f, 0};
    if (was != SCOPE) {  // up to the eye: still on what he was aiming at
      const vec3 d = norm(player.scopeAt - eye);
      if (len(flat(d)) > .02f) yaw = atan2f(d.z, d.x);
      pitch = clampf(-asinf(clampf(d.y, -1.f, 1.f)), skyLimit, 1.25f);
      fov = Player::SCOPE_FOV[player.scope];
      was = SCOPE;
    }
    fov = damp(fov, Player::SCOPE_FOV[player.scope], 18, dt);
    yaw = wrapPi(yaw + player.turn * 2.0f * dt * fov);
    // His breath moves the barrel: less when he crouches, more on the move.
    const float sway = TUNE("camera.scope.sway", .0016f) * (player.sneaking ? .4f : 1) * (1 + 2 * sat(sp));
    yaw += sway * .9f * cosf(clock * .9f) * dt;
    pitch = clampf(pitch + sway * 1.5f * cosf(clock * 1.5f + 1) * dt, skyLimit, 1.25f);
    const vec3 f = forward();
    v.eye = eye;
    v.at = eye + f + vec3{0, .055f * player.kick * fov / .27f, 0};  // the kick lifts the picture, and it comes back down
    v.fov = fov;
    v.fade = 1 - player.black();
    v.roll = s.shake * .05f * sinf(clock * 43);
    v.keep = piv = s.pos + vec3{0, 1.52f, 0};
    init = true;
    seen = gTime;
    blend = 1;
    dodge = dodgeTo = lift = 0;
    oldEye = eye;
    oldAt = eye + f;
    player.camEye = eye;
    return v;
  }
  const bool bike = vs && (VEH[vs->kind].cls == VC_MOTO || VEH[vs->kind].cls == VC_BICYCLE);
  const bool boat = vs && VEH[vs->kind].cls == VC_BOAT;
  vec3 o = vs                     ? vs->p + vec3{0, VEH[vs->kind].cy + tall * .55f + (bike ? .55f : boat ? .65f : .25f), 0}
           : s.mode == PM_RAGDOLL ? lerp(s.sk.j[J_PELVIS] + vec3{0, .55f, 0}, s.sk.j[J_HEAD] + vec3{0, .1f, 0}, .5f)
           : s.mode == PM_GLIDE   ? s.pos + vec3{0, 2.2f, 0}
           : s.mode == PM_SWIM    ? s.pos + vec3{0, 1.75f, 0}
                                  : s.pos + vec3{0, 1.52f, 0};
  const int kind = (vs ? 1 + mode : s.mode == PM_ENTER ? 0 : 10 + mode) + (ended ? 100 : 0);
  const float gap = gTime - seen;
  seen = gTime;
  if (!init || len(o - piv) > 8 + sp * dt * 2) {
    piv = o;
    init = true;
    if (gap < .2f || len(cam.eye - o) > 14) {
      blend = 1;
      yaw = s.heading;
      pitch = .15f;
      lift = 0;
      dist = 3.5f;
    } else
      blend = 0, relEye = cam.eye - o, relAt = {0, 0, 0}, oldFov = cam.fov;
    was = kind;
  }
  if (gap > .2f && blend >= 1 && len(cam.eye - o) < 14) {
    piv = o;
    blend = 0;
    relEye = cam.eye - o;
    relAt = {0, 0, 0};
    oldFov = cam.fov;
    was = kind;
  }
  if (kind != was) {
    blend = 0;
    relEye = oldEye - piv;
    relAt = oldAt - piv;
    oldFov = fov;
    was = kind;
  }  // coming from the skate camera, or from another of these
  const float fall = 2 * std::max(0.f, -s.vel.y - 6);
  piv = vs ? vec3{damp(piv.x, o.x, 34, dt), damp(piv.y, o.y, 13 + fall, dt), damp(piv.z, o.z, 34, dt)}
           : vec3{damp(piv.x, o.x, 20, dt), damp(piv.y, o.y, 11 + fall, dt), damp(piv.z, o.z, 20, dt)};
  replay.back += dt;
  View v;
  v.fade = (1 - player.black()) * smooth(0, .2f, replay.back + .02f);
  vec3 F = yawDir(s.heading);
  float D, wantFov = 1.05f, wantSide = 0, wantRoll = 0, vy = yaw;
  bool hood = false;
  if (vs) {
    seat += dt;
    if (seat < 4 && freeT < 0 && sp <= 1.2f && !ended)
      yaw = wrapPi(yaw + clampf(wrapPi(s.heading - yaw) * (1 - expf(-2.6f * dt)), -2.4f * dt, 2.4f * dt) *
                             smooth(0, .5f, seat));  // just got in: round to the back of it
    const float up = qrot(vs->q, {0, 1, 0}).y, fw = dot(s.vel, F);
    spin = damp(spin, fabsf(wrapPi(s.heading - hd0)) / std::max(dt, 1e-3f), 6, dt);
    hd0 = s.heading;
    const bool tumble = up < .55f || spin > 3.2f;
    revT = fw < -2.2f && !tumble ? revT + dt : fw > .5f || sp < .3f ? 0 : revT;
    back = damp(back, revT > .8f ? 1 : 0, 5, dt);
    if (freeT < 0 && sp > (tumble ? 4.f : 1.2f) && !ended) {
      float a = revT > .8f ? s.heading + PI
                           : lerpAng(s.heading, atan2f(s.vel.z, s.vel.x),
                                     tumble   ? 1.f
                                     : sp > 4 ? .5f
                                              : 0.f),
            d = wrapPi(a - yaw), q = 3.0f * dt;
      yaw = wrapPi(yaw + clampf(d * (1 - expf(-(tumble ? 1.8f : 2.2f + sp * .10f) * dt)), -q, q));
      pitch = damp(pitch, bike ? .15f : .13f + big * .012f, 2, dt);
    }
    D = (bike ? TUNE("camera.bike.dist", 3.3f) : boat ? TUNE("camera.boat.dist", 3.8f) + big * 1.45f : TUNE("camera.car.dist", 3.0f) + big * 1.25f) * (mode == 1 ? 1.65f : 1);
    if (big > 3.5f) D += (big - 3.5f) * .6f;
    wantFov = TUNE("camera.car.fov", 1.02f) + TUNE("camera.car.fov_speed", .30f) * smooth(8, 48, sp);
    D *= 1 - .10f * smooth(8, 48, sp);
    if (bike) wantRoll = vs->lean * .38f;
    vy = yaw;
    if (player.lookBack) vy = s.heading + (revT > .8f ? 0 : PI);
    hood = mode == 2 && !ended;
  } else {
    seat = back = revT = 0;
    const bool aim = player.aiming && s.mode == PM_FOOT;
    D = mode == 1 ? TUNE("camera.foot.far", 5.4f) : mode == 2 ? TUNE("camera.foot.close", 2.3f) : TUNE("camera.foot.dist", 3.5f);
    wantSide = mode == 1 ? .1f : .32f;
    if (sp > 5 && s.mode == PM_FOOT) {
      D += .35f;
      wantFov = 1.12f;
    }
    if (s.mode == PM_SWIM) {
      D += .6f;
      if (freeT < 0 && !ended) pitch = damp(pitch, .30f, 1.5f, dt);
    }
    if (s.mode == PM_GLIDE) {
      D = mode == 1 ? 8.5f : mode == 2 ? 4.8f : 6.4f;
      wantSide = 0;
      wantFov = 1.08f + .08f * smooth(12.f, 22.f, sp);
      wantRoll = -s.glide.y * .18f;
      if (freeT < 0 && !ended) {
        float d = wrapPi(s.heading - yaw);
        yaw = wrapPi(yaw + clampf(d * (1.f - expf(-2.6f * dt)), -2.8f * dt, 2.8f * dt));
        pitch = damp(pitch, .16f, 1.8f, dt);
      }
    }
    if (s.mode == PM_RAGDOLL) {
      D = std::max(D, 4.2f);
      wantSide = 0;
    }
    if (s.mode == PM_ENTER) {
      D = 4.6f;
      wantSide = 0;
    }
    if (aim) {
      D = player.gunOut() ? 1.9f : 2.9f;
      wantSide = .52f;
      wantFov = player.gunOut() ? .88f : 1.0f;
      yaw = wrapPi(yaw + player.turn * 2.0f * dt);
      if (player.lockHeli) {
        vec3 d = player.aimAt - piv;
        float horizontal = len(flat(d));
        if (horizontal > 1.f) yaw = lerpAng(yaw, atan2f(d.z, d.x), 1 - expf(-8 * dt));
        pitch = damp(pitch, std::max(skyLimit, -atan2f(d.y, horizontal)), 8, dt);
        freeT = -1;
      } else if (player.lockNpc >= 0 || player.lockCar >= 0) {
        vec3 d = player.aimAt - piv;
        yaw = lerpAng(yaw, atan2f(d.z, d.x) - .10f, 1 - expf(-7 * dt));
        pitch = damp(pitch, clampf(.10f - d.y / std::max(1.f, len(flat(d))), -.5f, .7f), 6, dt);
        freeT = -1;
      }
    } else if (freeT < 0 && !ended && sp > .5f && s.mode != PM_RAGDOLL && s.mode != PM_GLIDE) {
      float d = wrapPi(atan2f(s.vel.z, s.vel.x) - yaw);
      yaw = wrapPi(yaw + sinf(d) * smooth(-.97f, -.3f, cosf(d)) * 1.45f * sat(sp / 3.5f) * dt);
      pitch = damp(pitch, .15f, .8f, dt);
    }
    vy = yaw;
    if (player.lookBack) vy = s.heading + PI;
    vec3 rt{-sinf(vy), 0, cosf(vy)};
    vec3 hip = piv - vec3{0, .75f, 0};
    if (!aim && wantSide > .2f && parked(hip, rt, 1.6f, -1) < 1.5f && parked(hip, rt * -1.f, 1.6f, -1) > 1.5f)
      wantSide = -.75f;  // beside a car it looks over the other shoulder. Walking towards the camera leaves it alone, walking across it brings it round
  }
  if (ended) {
    yaw = wrapPi(yaw + .22f * dt);
    pitch = damp(pitch, hero.busted ? .22f : .62f, .9f, dt);
    D = (vs ? 5 + big * 1.6f : hero.busted ? 3.4f : 3.6f) + over * .45f;
    wantSide = 0;
    wantFov = .95f;
    vy = yaw;
    v.sat = lerp(1.04f, .12f, smooth(.1f, 1.6f, over));
    hood = false;
  }
  fov = damp(fov, wantFov, 4, dt);
  side = damp(side, wantSide, 6, dt);
  roll = damp(roll, wantRoll, 5, dt);
  vec3 at;
  if (hood) {  // on the bonnet, or over the bars; looks out of the back with V
    const VehSpec &q = VEH[vs->kind];
    float x = bike ? .30f : q.half.x * .30f, y = bike ? q.seat.y + .78f : bodyTop(vs->kind, x) + .24f;
    if (!bike && bodyTop(vs->kind, q.half.x * .9f) > q.cy + q.half.y * .6f) {
      x = q.half.x + .08f;
      y = q.cy + q.half.y * .45f;
    }
    float sg = player.lookBack ? -1.f : 1.f;
    if (sg < 0 && !bike) x = -q.half.x * .82f, y = std::max(y, bodyTop(vs->kind, x) + .3f);
    eye = vs->p + qrot(vs->q, {x, y, 0});
    vec3 f = qrot(vs->q, {sg, 0, 0});
    float a = freeT > 0 ? wrapPi(yaw - s.heading) : 0;
    f = qrot(qaxis({0, 1, 0}, -a), f);
    at = eye + f * 6 - vec3{0, freeT > 0 ? pitch * 3 : .35f, 0};
    v.up = norm(lerp(vec3{0, 1, 0}, qrot(vs->q, {0, 1, 0}), .85f));
    if (freeT < 0) yaw = s.heading;
    dist = 2;
  } else {
    {
      vec3 q = piv - yawDir(vy + dodgeTo) * dist + vec3{0, dist * sinf(pitch), 0};
      hid = ChaseCam::post(piv, q) && freeT < 0 ? hid + dt : 0;
      if (hid > (sp > 6 ? .45f : .2f)) {
        hid = 0;
        for (float a : {.15f, -.15f, .28f, -.28f, .42f, -.42f, .6f, -.6f})
          if (vec3 e = piv - yawDir(vy + a) * dist + vec3{0, dist * sinf(pitch), 0}; !ChaseCam::post(piv, e) && room(piv, norm(e - piv), dist) > dist * .8f) {
            dodgeTo = a;
            clear = 0;
            break;
          }
      } else if (dodgeTo != 0 && ((clear += dt) > .7f || freeT > 0) && !ChaseCam::post(piv, piv - yawDir(vy) * dist + vec3{0, dist * sinf(pitch), 0}))
        dodgeTo = 0;
      dodge = damp(dodge, dodgeTo, 3.5f, dt);
      vy += dodge;
    }
    auto away = [&](float p) { return vec3{-cosf(vy) * cosf(p), sinf(p), -sinf(vy) * cosf(p)}; };
    vec3 d = away(pitch), rt{-sinf(vy), 0, cosf(vy)}, p0 = piv;
    if (fabsf(side) > .02f) {
      vec3 q = rt * sgn(side);
      float l = fabsf(side);
      p0 += q * std::max(0.f, std::min(l, W.ray(piv, q, l + .3f) - .3f));
    }
    float R = room(p0, d, D);
    const bool gunAim = s.mode == PM_FOOT && player.aiming && player.gunOut();
    if (gunAim) lift = 0;
    else if (!vs) {
      lift = damp(lift, smooth(1.7f, .5f, R) * std::max(0.f, 1.05f - pitch), 6, dt);
      if (lift > .02f) {
        d = away(pitch + lift);
        R = room(p0, d, D);
      }
    }
    if (s.mode == PM_SWIM && R < 1.8f && freeT < 0)
      for (int i = 1; i < 14; i++) {
        float a = (i + 1) / 2 * (i & 1 ? .45f : -.45f);
        if (room(piv, qrot(qaxis({0, 1, 0}, -a), d), D) < D * .6f) continue;
        yaw = wrapPi(yaw + sgn(a) * (R < .8f ? 5.f : 2.f) * dt);
        break;
      }  // under a quay wall it turns to where there is room
    if (!vs)
      R = std::min(R, parked(p0, d, D, s.mode == PM_ENTER ? player.target : -1));
    else {  // looks over a parapet or whatever drives behind him, or keeps in front of it when it is as tall as a bus. The second, lower line keeps the whole
            // car in sight above a bonnet
      auto open = [&](float p) {
        vec3 q = away(p);
        float t = ChaseCam::traffic(p0, q, D, .5f, s.veh);
        if (t > .8f) t = std::min(t, ChaseCam::traffic(p0 - vec3{0, .5f, 0}, q, D, .5f, s.veh));
        return std::min(room(p0, q, D), t);
      };
      float want = 0, r0 = open(pitch);
      const bool sunk = ChaseCam::traffic(p0, d, D, .1f, s.veh) < .25f;
      tightT = r0 < D * .75f ? tightT + dt : 0;
      if (sunk)
        want = 1.05f;
      else if (r0 < D * .75f && (tightT > .12f || climb > .05f)) {
        float most = r0;
        for (float a = .08f; a < .9f && pitch + a < 1.25f; a += .08f) {
          float r = open(pitch + a);
          if (r > most + .25f) most = r, want = a;
          if (r > D * .9f) break;
        }
      }
      climb = damp(climb, want, want > climb ? 6.f : 1.5f, dt);
      if (climb > .01f) d = away(pitch + climb);
      const float free_ = room(p0, d, D), seen_ = open(pitch + climb);
      if (seen_ < free_ * .55f)
        through = true;
      else if (seen_ > free_ * .8f)
        through = false;
      R = sunk || through ? free_ : seen_;  // sunk: a bus stands on top of him, only from high up is there anything to see. through: no way around the car
                                            // behind, so it stays where it is and that car is drawn thin
    }
    dist = R < dist ? damp(dist, R, 26, dt) : damp(dist, R, 3.5f, dt);
    float L = std::min(dist, R);
    eye = p0 + d * L;
    const bool inTun = underground(eye) || openCut(eye.x, eye.z);
    float land = inTun ? -1e9f : terrainY(eye.x, eye.z), g = std::max(ChaseCam::floorUnder(eye, eye.y + .5f, piv.y), land > piv.y + .9f && !vs ? -1e9f : land) + .24f,
          w = waterY(eye) + .22f;
    ChaseCam::aside(eye, flat(d) * -1.f, rt);
    eye.y = std::max(eye.y, std::max(g, w));
    at = p0 + vec3{0, vs ? .12f + tall * .1f : .06f, 0} - d * .5f;
    // Ground clearance can move the camera. Preserve the firing angle after that correction.
    if (gunAim) at = eye - d;
    v.roll = roll;
  }
  oldEye = eye;
  oldAt = at;
  v.eye = eye;
  v.at = at;
  v.fov = fov;
  if (blend < 1) {
    blend = std::min(1.f, blend + dt / .55f);
    float w = smooth(0, 1, blend);
    v.eye = lerp(piv + relEye, eye, w);
    v.at = lerp(piv + relAt, at, w);
    v.fov = lerp(oldFov, fov, w);
    vec3 e = v.eye - piv;
    float l = len(e);
    if (l > .3f && !hood) v.eye = piv + e * (std::min(l, std::max(.3f, W.ray(piv, e / l, l + .2f) - .2f)) / l);
    oldEye = v.eye;
    oldAt = v.at;
  }
  float k = s.shake * s.shake * .5f + s.shake * .12f + (vs ? .004f * smooth(26, 55, sp) : 0);
  if (k > .0005f) {
    vec3 j{sinf(clock * 61) + sinf(clock * 37.f), sinf(clock * 53 + 1) + sinf(clock * 31.f), sinf(clock * 47 + 2)};
    v.eye += j * (k * .13f);
    v.at += vec3{j.z, j.x, j.y} * (k * .10f);
    v.roll += sinf(clock * 43) * k * .06f;
  }
  if (ended) v.dof = .4f, v.focus = len(piv - v.eye);
  player.camEye = v.eye;
  v.keep = piv;
  v.low = vs && !bike ? .3f + tall * .7f : .5f;
  v.live = !hood;
  return v;
}
