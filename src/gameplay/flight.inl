// Fixed-step assisted flight. Airspeed holds when the throttle is released.
// Abandoned airborne aircraft glide forward, bleed speed, stall nose-down, and crash on impact.
void fly(Vehicle& c, float dt) {
  if (c.wrecked) {
    if (!c.airborne) return;
    c.v.y -= CAR_G * dt;
    c.v *= 1.f - .18f * dt;
    float lw = len(c.w);
    if (lw > 1e-4f) c.q = qnorm(qmul(qaxis(c.w / lw, lw * dt), c.q));
    vec3 old = c.p;
    c.p += c.v * dt;
    c.p.x = clampf(c.p.x, MAP_X0 + 1, MAP_X1 - 1);
    c.p.z = clampf(c.p.z, MAP_Z0 + 1, MAP_Z1 - 1);
    float wy = waterY(c.p.x, c.p.z);
    if (c.p.y <= wy) {
      fx.splash({c.p.x, wy, c.p.z}, 2.4f);
      noiseAt(SX_SPLASH, c.p, .9f);
      c.p.y = wy - .5f;
      c.v = c.w = {};
      c.airborne = false;
      for (bool& wheel : c.contact) wheel = true;
      return;
    }
    float ground = W.ground(c.p.x, c.p.z, old.y + 1.f).y;
    if (c.p.y <= ground + .05f) {
      c.p.y = ground;
      if (len(c.v) > 8.f) {
        noiseAt(SX_CRASH, c.p, 1.0f, .75f);
        fx.sparks(c.p + vec3{0, .5f, 0}, -c.v * .3f, 18);
      }
      c.v = c.w = {};
      c.airborne = false;
    }
    for (bool& wheel : c.contact) wheel = !c.airborne;
    return;
  }
  if (c.kind == VK_HELI) {
    flyHeli(c, dt);
    return;
  }
  const bool jet = c.kind == VK_VIPER, trainer = c.kind == VK_HUDSON;
  const bool unmanned = c.abandoned && c.driver == DR_NONE;
  const int by = c.driver == DR_NONE ? c.blame : c.driver;
  const float lift = jet ? 36 : trainer ? 19 : 24, accel = jet ? 19 : trainer ? 6 : 9;
  float speed = len(c.v), yaw = c.yaw(), steer = c.in.steer;
  vec3 f = c.fwd(), old = c.p;
  float ground = W.ground(old.x, old.z, old.y + 1).y;
  float bank = 0;

  if (unmanned && c.airborne) {
    c.abandonT += dt;
    const float drag = jet ? 4.8f : trainer ? 2.4f : 3.4f;
    const float qdrag = jet ? .00045f : .00060f;
    const float grav = -9.81f * sinf(c.pitch);
    speed = clampf(speed + dt * (grav - drag - qdrag * speed * speed), 4.f, c.s().vmax);
    const float stall = sat((lift * 1.15f - speed) / std::max(6.f, lift * .75f));
    const float turn = trainer ? .75f : 1.12f;
    vec3 ahead = old + f * (speed * 1.65f);
    bool nearEdge = ahead.x < MAP_X0 + 60 || ahead.x > MAP_X1 - 60 || ahead.z < MAP_Z0 + 60 || ahead.z > MAP_Z1 - 60;
    if (nearEdge) {
      steer = dot(c.right(), -old) > 0 ? 1.f : -1.f;
      bank = steer * .65f;
      c.pitch -= .55f * dt;
    } else {
      const float bias = fabsf(c.bank) > .12f ? sgn(c.bank) : ((c.gen & 1) ? 1.f : -1.f);
      bank = bias * lerp(.10f, .62f, stall);
    }
    c.bank = damp(c.bank, bank, 2.5f, dt);
    yaw += c.bank * turn * dt;
    const float targetPitch = lerp(-.18f, -.85f, std::max(stall, sat((c.abandonT - 2.f) / 8.f)));
    const float noseRate = .22f + .55f * stall;
    if (c.pitch > targetPitch) c.pitch = std::max(targetPitch, c.pitch - noseRate * dt);
    c.pitch = clampf(c.pitch, -1.05f, .72f);
    c.w.z = 0;
    c.q = qmul(qaxis({0, 1, 0}, -yaw), qmul(qaxis({0, 0, 1}, c.pitch), qaxis({1, 0, 0}, c.bank)));
    f = c.fwd();
    c.v = f * speed + vec3{0, -stall * (jet ? 10.f : 7.f), 0};
    c.thr = damp(c.thr, 0.f, 1.4f, dt);
    c.rpm = damp(c.rpm, speed * (jet ? 18.f : 32.f), 2.5f, dt);
    c.engine = c.rpm > 1200.f;
    c.spin[0] += dt * c.rpm * .105f;
    if (c.abandonT > .5f && stall > .15f && debris.r.chance((4.f + 10.f * stall) * dt))
      fx.smoke(c.at({-c.s().half.x * .6f, c.s().cy, 0}), c.v * .15f + vec3{0, 1.2f, 0}, .7f + .6f * stall, .55f, 1.6f);
  } else {
    float throttle = c.driver == DR_PLAYER ? c.in.thr : 0;
    float brake = c.driver != DR_PLAYER || c.in.hand ? 1 : c.in.brk;
    speed = clampf(speed + dt * (accel * throttle - brake * (jet ? 40 : 19)), 0, c.s().vmax);
    if (!c.airborne && speed >= lift && throttle > .1f) c.airborne = true;
    if (c.airborne) {
      float turn = trainer ? .75f : 1.12f;
      vec3 ahead = old + f * (speed * 1.65f);
      if (ahead.x < MAP_X0 + 35 || ahead.x > MAP_X1 - 35 || ahead.z < MAP_Z0 + 35 || ahead.z > MAP_Z1 - 35) {
        steer = dot(c.right(), -old) > 0 ? 1 : -1;
        if (c.driver == DR_PLAYER) gDash.hint("AIRSPACE LIMIT - TURNING", .4f);
      }
      // Close to the ground the wings only bank as far as the lower tip stays clear of it. The rudder makes up for a part of the lost turn.
      float floorY = std::max(ground, waterY(old.x, old.z));
      for (float a : {-1.f, 1.f}) {
        const vec3 tip = c.at({0, 0, a * c.s().half.z});
        floorY = std::max(floorY, std::max(W.ground(tip.x, tip.z, old.y + 1).y, waterY(tip.x, tip.z)));
      }
      const float room = asinf(clampf((old.y - floorY + c.s().cy - .55f) / c.s().half.z, .05f, 1.f));
      const float wanted = steer * (trainer ? .68f : 1.03f);
      bank = clampf(wanted, -room, room);
      if (fabsf(c.bank) > room) c.bank = damp(c.bank, clampf(c.bank, -room, room), 20, dt);
      yaw += (c.bank + (wanted - bank) * .25f) * turn * dt;
      speed = std::max(speed, lift * .67f);
      float maxPitch = jet ? .72f : trainer ? .50f : .62f;
      float pitchRate = jet ? .75f : trainer ? .52f : .65f;
      c.w.z = damp(c.w.z, c.in.lean * pitchRate, 7.5f, dt);
      c.pitch = clampf(c.pitch + c.w.z * dt, -maxPitch, maxPitch);
      if (fabsf(c.pitch) >= maxPitch && c.pitch * c.w.z > 0) c.w.z = 0;
      if (old.y - ground < 9 && throttle > .1f && c.in.lean >= 0 && c.pitch < .22f)
        c.pitch = std::min(.22f, c.pitch + pitchRate * dt);
      if (speed < lift * .85f && c.pitch > -.21f)
        c.pitch = std::max(-.21f, c.pitch - pitchRate * .7f * dt);
      // Ease into the 430 m ceiling so climbing levels off instead of bouncing.
      if (old.y > 390) {
        float cap = maxPitch * sat((430 - old.y) / 40);
        if (old.y > 430) cap = -std::min(.25f, (old.y - 430) * .01f);
        if (c.pitch > cap) {
          c.pitch = damp(c.pitch, cap, 3.f, dt);
          if (c.w.z > 0) c.w.z = 0;
        }
      }
    } else {
      // The nose wheel turns sharply at walking pace and gently in the take-off roll.
      yaw += dt * steer * std::min(1.35f * sat(speed / 3), 6.f / std::max(speed, 1.f));
      c.pitch = damp(c.pitch, 0.f, 4.f, dt);
      c.w.z = 0;
    }
    c.bank = damp(c.bank, bank, 5, dt);
    c.q = qmul(qaxis({0, 1, 0}, -yaw), qmul(qaxis({0, 0, 1}, c.pitch), qaxis({1, 0, 0}, c.bank)));
    f = c.fwd();
    c.v = f * speed;
    c.thr = speed / c.s().vmax;
    c.rpm = 950 + 5200 * c.thr;
    c.spin[0] += dt * c.rpm * .105f;
  }

  const float moveSp = len(c.v);
  const vec3 moveDir = moveSp > .1f ? c.v / moveSp : f;
  const float step = moveSp * dt;
  for (float a : {-1.f, 0.f, 1.f}) {
    vec3 p = c.at({a == 0 ? c.s().half.x - .3f : 0, c.s().cy, a * c.s().half.z * .92f});
    int hitSol = -1;
    float wt = W.ray(p, moveDir, step, true, &hitSol);
    bool hitWall = false;
    vec3 h = p + moveDir * wt;
    if (wt < step) {
      float hg = W.ground(h.x, h.z, p.y + .5f).y;
      bool floorTouch = !unmanned && moveDir.y < 0 && h.y <= hg + .15f && c.p.y >= hg - .2f && c.v.y >= -12 && fabsf(c.bank) <= .65f;
      hitWall = !floorTouch;
    }
    if (hitWall || carsRay(p, moveDir, step, nullptr, c.id) < step) {
      if (moveSp > 9 || unmanned) {
        if (hitWall) gDestruct.onRocketHit(h, -moveDir, hitSol, 2.3f, true, by);
        cars.explode(c.id, by);
        if (c.airborne) {
          c.v = moveDir * (moveSp * .16f) + vec3{0, -3.f, 0};
          c.w = {debris.r.r(-2.f, 2.f), debris.r.r(-1.5f, 1.5f), debris.r.r(-2.f, 2.f)};
        } else {
          c.v = {};
        }
      } else {
        c.v = {};
      }
      return;
    }
  }
  c.p += c.v * dt;
  c.p.x = clampf(c.p.x, MAP_X0 + 1, MAP_X1 - 1);
  c.p.z = clampf(c.p.z, MAP_Z0 + 1, MAP_Z1 - 1);
  ground = W.ground(c.p.x, c.p.z, old.y + .6f).y;
  if (c.p.y <= waterY(c.p.x, c.p.z)) {
    fx.splash(c.p, 2.6f);
    c.p.y = waterY(c.p.x, c.p.z) - .5f;
    c.airborne = false;
    c.v = c.w = {};
    cars.explode(c.id, by);
    return;
  }
  if (c.p.y <= ground + .02f && c.v.y <= 0) {
    if (unmanned || (c.airborne && (c.v.y < -12 || fabsf(c.bank) > .65f))) {
      c.p.y = ground;
      c.airborne = false;
      c.v = c.w = {};
      cars.explode(c.id, by);
      return;
    }
    c.airborne = false;
    c.p.y = ground;
    c.pitch = c.bank = c.v.y = c.w.z = 0;
  } else if (c.p.y > ground + .6f)
    c.airborne = true;
  for (bool& wheel : c.contact) wheel = !c.airborne;
}
