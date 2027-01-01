// Assisted helicopter flight, called by fly() in flight.inl. Triggers climb and sink, the stick leans it forward and back and turns it. With hands off it holds
// its height and drifts to a hover; the hand brake stops it on the spot. Sinking slows down near the ground, so that a landing needs no finesse: what wrecks
// it is hitting things fast, water, and being left alone in the air.
static constexpr float HELI_RPM = 6000;
static void heliLost(Vehicle& c, int by) {
  c.w = {debris.r.r(-1.f, 1.f), debris.r.r(-2.5f, 2.5f), debris.r.r(-1.f, 1.f)};
  cars.explode(c.id, by);
}
// Keeps hull and rotor out of what stands around, at the place it has moved to. Returns how hard it hit, m/s; n: away from the obstacle.
static float heliTouch(Vehicle& c, vec3 old, vec3& n, bool& rotor) {
  struct Probe {
    vec3 at;
    float r, step, height;
  };
  static const Probe HULL[] = {{{2.9f, 0, 0}, .95f, .6f, 1.7f}, {{1.2f, 0, 0}, 1.1f, .6f, 2.4f}, {{-.6f, 0, 0}, 1.0f, .6f, 2.4f}, {{-2.6f, 1.3f, 0}, .4f, 0, .8f}, {{-4.9f, 1.1f, 0}, .7f, 0, 1.8f}};
  float hard = 0;
  auto probe = [&](vec3 local, float r, float step, float height, bool blades) {
    vec3 p = c.at(local), q = p, m;
    if (!W.collide(q, r, step, height, m)) return;
    const vec3 push = flat(q - p);
    const float l = len(push);
    if (l > .8f) {  // it came from above or below: back to where there was room
      c.p = old;
      hard = std::max(hard, len(c.v));
      n = len(c.v) > .1f ? -norm(c.v) : vec3{0, 1, 0};
      c.v *= -.25f;
    } else {
      c.p += push;
      const float vn = dot(c.v, m);
      if (vn < 0) {
        if (-vn > hard) n = m;
        hard = std::max(hard, -vn);
        c.v -= m * (vn * 1.25f);
      }
    }
    rotor |= blades;
  };
  for (const Probe& q : HULL) probe(q.at, q.r, q.step, q.height, false);
  for (int i = 0; i < 8; i++) {
    const float a = TAU * i / 8, r = HELI_ROTOR - .5f;
    probe(HELI_MAST + vec3{cosf(a) * r, -.15f, sinf(a) * r}, .5f, 0, .3f, true);
  }
  // what hangs above: bridges, awnings, ceilings
  const float up = (c.p.y - old.y) + .5f;
  if (c.p.y > old.y && W.ray(old + vec3{0, HELI_MAST.y, 0}, {0, 1, 0}, up, true) < up) {
    hard = std::max(hard, c.v.y);
    n = {0, -1, 0};
    c.p.y = old.y;
    c.v.y = std::min(0.f, -.3f * c.v.y);
    rotor = true;
  }
  return hard;
}
static void flyHeli(Vehicle& c, float dt) {
  const bool flown = c.driver == DR_PLAYER && c.health > 0, lost = c.airborne && (c.abandoned || c.health <= 0);
  const int by = c.driver == DR_NONE ? c.blame : c.driver;
  const vec3 old = c.p;
  c.cooldown = std::max(0.f, c.cooldown - dt);
  auto groundAt = [&](float yMax) {  // the highest spot under the skids
    float g = -1e9f;
    for (float x : {-1.1f, .7f, 2.4f})
      for (float z : {-1.f, 1.f}) {
        const vec3 q = c.at({x, 0, z * c.s().track});
        g = std::max(g, W.ground(q.x, q.z, yMax).y);
      }
    return g;
  };
  // ---- the rotor: a few seconds to get going, longer to run down ----
  c.engine = flown || (c.airborne && !lost);
  c.rpm = c.engine ? std::min(HELI_RPM, c.rpm + HELI_RPM / 2.6f * dt) : std::max(0.f, c.rpm - HELI_RPM / (lost ? 14.f : 6.f) * dt);
  c.spin[0] += dt * 39 * c.rpm / HELI_RPM;
  const float power = c.rpm / HELI_RPM, up = flown ? c.in.thr - c.in.brk : 0;
  float yaw = c.yaw();
  const float ground = groundAt(old.y + 1), sea = waterY(old.x, old.z), room = old.y - std::max(ground, sea);

  if (!c.airborne) {
    c.v = c.w = {};
    c.p.y = ground;
    c.pitch = damp(c.pitch, 0.f, 6, dt);
    c.bank = damp(c.bank, 0.f, 6, dt);
    c.steer = 0;
    c.thr = std::max(0.f, up) * .5f;
    if (flown && power > .82f && up > .08f) c.airborne = true;
    if (c.driver == DR_NONE && c.rpm <= 0 && c.mode == VM_SIM) c.mode = VM_PARKED;
  }
  if (c.airborne) {
    const float fwd = flown ? -c.in.lean : 0, steer = flown ? c.in.steer : 0;
    const bool stop = flown && c.in.hand;
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x};
    float vf = dot(c.v, f), vs = dot(c.v, r), vy = c.v.y;
    if (lost) {  // nobody at the stick, or nothing left to fly with: round and round, down
      c.abandonT += dt;
      c.steer = damp(c.steer, 2.6f, .6f, dt);
      vy = std::max(-24.f, vy - 5.5f * dt);
      c.pitch = damp(c.pitch, -.30f, 1, dt);
      c.bank = damp(c.bank, .34f, 1, dt);
      vf = damp(vf, 6.f, .5f, dt);
      vs = damp(vs, 0.f, .6f, dt);
      if (debris.r.chance(9 * dt)) fx.smoke(c.at({-.9f, 2.5f, 0}), vec3{0, 1.5f, 0}, 1.1f, .8f, 1.9f);
    } else {
      // Forward speed follows the stick; letting go coasts, the brake or the other way bites.
      const float top = c.s().vmax, want = fwd >= 0 ? fwd * top : fwd * 15;
      const bool held = fabsf(fwd) > .06f;
      const float rate = stop ? 1.5f : held ? (vf * (want - vf) < 0 ? 1.1f : .55f) : .38f, most = stop || vf * want < 0 ? 13.f : 9.5f;
      const float af = clampf(((held && !stop ? want : 0.f) - vf) * rate, -most, most);
      vf += af * dt;
      vs = damp(vs, 0.f, stop ? 2.2f : 1.5f, dt);
      // Height: what is asked for, less of it close to the ground on the way down. At 430 m the air is too thin.
      float climb = up > 0 ? up * 13 : up * std::min(14.f, 1.4f + std::max(0.f, room) * .36f);
      if (!flown) climb = -lerp(1.2f, 4.f, sat(room / 10));
      climb = std::min(climb, (430 - old.y) * .6f);
      vy = damp(vy, climb, up == 0 ? 2.6f : vy < climb && up < 0 ? 5.f : 1.9f, dt);  // the flare is quick
      // The nose follows the force, a turn leans into itself.
      const float sp = fabsf(vf);
      c.steer = damp(c.steer, steer * lerp(1.45f, .85f, sat(sp / top)), steer == 0 ? 5.f : 3.2f, dt);
      const float low = sat(.25f + room / 3);  // near the ground it stays nearly level
      c.pitch = damp(c.pitch, clampf(-af * .034f - vf * .0038f, -.48f, .38f) * low, 3.2f, dt);
      c.bank = damp(c.bank, clampf(c.steer * (.06f + vf * .0135f), -.72f, .72f) * low, 3.4f, dt);
      if (flown) {  // the edge of the map turns it back
        vec3 in{0, 0, 0};
        if (old.x < MAP_X0 + 40) in.x = 1;
        if (old.x > MAP_X1 - 40) in.x = -1;
        if (old.z < MAP_Z0 + 40) in.z = 1;
        if (old.z > MAP_Z1 - 40) in.z = -1;
        if (in.x != 0 || in.z != 0) {
          gDash.hint("AIRSPACE LIMIT", .4f);
          vf += dot(in, f) * 45 * dt;
          vs += dot(in, r) * 45 * dt;
        }
      }
    }
    // The velocity turns with the nose, as it does with the pedals trimmed.
    yaw += c.steer * dt;
    f = yawDir(yaw), r = {-f.z, 0, f.x};
    c.v = f * vf + r * vs + vec3{0, vy, 0};
    c.thr = sat(.45f + .55f * up);
    c.p += c.v * dt;
  }
  c.p.x = clampf(c.p.x, MAP_X0 + 1, MAP_X1 - 1);
  c.p.z = clampf(c.p.z, MAP_Z0 + 1, MAP_Z1 - 1);
  c.q = qmul(qaxis({0, 1, 0}, -yaw), qmul(qaxis({0, 0, 1}, c.pitch), qaxis({1, 0, 0}, c.bank)));
  if (c.airborne) {
    // ---- what it can hit ----
    const float sp = len(c.v);
    vec3 n{0, 1, 0};
    bool rotor = false;
    float hard = heliTouch(c, old, n, rotor);
    if (sp > .5f) {
      const vec3 d = c.v * (1 / sp), nose = c.at({1.2f, c.s().cy, 0});
      const float reach = 2.2f + sp * dt;
      int who = -1;
      if (carsRay(nose, d, reach, &who, c.id) < reach && who >= 0) {
        const vec3 away = norm(nose - cars.v[who].at({0, cars.v[who].s().cy, 0}));
        const float vn = -dot(c.v - cars.v[who].v, away);
        if (vn > 0) {
          hard = std::max(hard, vn);
          n = away;
          c.v += away * (vn * 1.15f);
          c.p = old;
        }
      }
    }
    if (hard > 1.5f || (rotor && hard > 0)) {
      if (lost || hard > 15) {
        gDestruct.onRocketHit(c.at({1.2f, c.s().cy, 0}) - n * 2, n, -1, 1.6f, true, by);
        heliLost(c, by);
        return;
      }
      if (c.cooldown <= 0) {
        c.cooldown = .35f;
        const vec3 at = rotor ? c.at(HELI_MAST) - n * HELI_ROTOR : c.at({1.2f, 1.2f, 0}) - n * 1.2f;
        fx.sparks(at, n * 4, rotor ? 22 : 12);
        noiseAt(rotor ? SX_RICO : SX_CRASH, at, clampf(.35f + hard * .06f, 0, 1), rotor ? .7f : 1.1f);
        c.health = std::max(0.f, c.health - (rotor ? .03f : .01f) - .40f * sat((hard - 2.5f) / 12.5f));
      }
    }
    // ---- water and ground ----
    const float wy = waterY(c.p.x, c.p.z), g = groundAt(std::max(old.y, c.p.y) + .6f);
    if (c.p.y <= wy && g < wy) {
      fx.splash({c.p.x, wy, c.p.z}, 2.6f);
      c.p.y = wy - .5f;
      c.airborne = false;
      c.v = c.w = {};
      cars.explode(c.id, by);
      return;
    }
    if (c.p.y <= g + .02f && c.v.y <= 0) {
      c.p.y = g;
      c.airborne = false;
      if (lost || c.v.y < -11) {
        c.v = {};
        heliLost(c, by);
        return;
      }
      if (len(flat(c.v)) > 9 || c.v.y < -4) {  // put down in a hurry
        noiseAt(SX_CRASH, c.p, .4f, 1.2f);
        fx.sparks(c.p + vec3{0, .1f, 0}, -c.v * .2f, 14);
        c.health = std::max(0.f, c.health - .06f - .01f * len(flat(c.v)));
      } else if (c.v.y < -1)
        noiseAt(SX_LAND, c.p, .4f, .8f);
      c.v = c.w = {};
    }
  }
  // the wash of the rotor: dust off the ground, rings on the water
  const float under = c.p.y - std::max(ground, sea);
  if (power > .6f && under < 9 && len(c.p - hero.p) < 120 && debris.r.chance(7 * power * (1 - under / 9) * dt)) {
    const float a = debris.r.r(0, TAU), d = debris.r.r(3.5f, 7.f);
    const vec3 o{cosf(a), 0, sinf(a)}, p = flat(c.at(HELI_MAST)) + o * d;
    if (sea > ground)
      fx.splash({p.x, sea, p.z}, .35f, o * 3);
    else
      fx.dust({p.x, ground + .15f, p.z}, o * 5, .1f);
  }
  for (bool& wheel : c.contact) wheel = !c.airborne;
}
