// Fixed-step assisted flight. Airspeed holds when the throttle is released.
static void fly(Vehicle& c, float dt) {
  if (c.wrecked) return;
  bool jet = c.kind == VK_VIPER, trainer = c.kind == VK_HUDSON;
  float lift = jet ? 36 : trainer ? 19 : 24, accel = jet ? 19 : trainer ? 6 : 9;
  float speed = len(c.v), yaw = c.yaw(), steer = c.in.steer;
  float throttle = c.driver == DR_PLAYER ? c.in.thr : 0;
  float brake = c.driver != DR_PLAYER || c.in.hand ? 1 : c.in.brk;
  speed = clampf(speed + dt * (accel * throttle - brake * (jet ? 40 : 19)), 0, c.s().vmax);
  vec3 f = c.fwd(), old = c.p;
  float ground = W.ground(old.x, old.z, old.y + 1).y;
  if (!c.airborne && speed >= lift && throttle > .1f) c.airborne = true;
  float bank = 0;
  if (c.airborne) {
    float turn = trainer ? .75f : 1.12f;
    vec3 ahead = old + f * (speed * 1.65f);
    if (ahead.x < MAP_X0 + 35 || ahead.x > MAP_X1 - 35 || ahead.z < MAP_Z0 + 35 || ahead.z > MAP_Z1 - 35) {
      steer = dot(c.right(), -old) > 0 ? 1 : -1;
      gDash.hint("AIRSPACE LIMIT - TURNING", .4f);
    }
    bank = steer * (trainer ? .68f : 1.03f);
    yaw += c.bank * turn * dt;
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
    yaw += dt * steer * 1.35f * sat(speed / 3);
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
  float step = speed * dt;
  for (float a : {-1.f, 0.f, 1.f}) {
    vec3 p = c.at({a == 0 ? c.s().half.x - .3f : 0, c.s().cy, a * c.s().half.z * .92f});
    int hitSol = -1;
    float wt = W.ray(p, f, step, true, &hitSol);
    bool hitWall = false;
    vec3 h = p + f * wt;
    if (wt < step) {
      float hg = W.ground(h.x, h.z, p.y + .5f).y;
      bool floorTouch = f.y < 0 && h.y <= hg + .15f && c.p.y >= hg - .2f && c.v.y >= -12 && fabsf(c.bank) <= .65f;
      hitWall = !floorTouch;
    }
    if (hitWall || carsRay(p, f, step, nullptr, c.id) < step) {
      if (speed > 9) {
        if (hitWall) gDestruct.onRocketHit(h, -f, hitSol, 2.3f, true);
        cars.explode(c.id, c.driver);
      }
      c.v = {};
      return;
    }
  }
  c.p += c.v * dt;
  c.p.x = clampf(c.p.x, MAP_X0 + 1, MAP_X1 - 1);
  c.p.z = clampf(c.p.z, MAP_Z0 + 1, MAP_Z1 - 1);
  ground = W.ground(c.p.x, c.p.z, old.y + .6f).y;
  if (c.p.y <= waterY(c.p.x, c.p.z)) {
    fx.splash(c.p, 2);
    cars.explode(c.id, c.driver);
    return;
  }
  if (c.p.y <= ground + .02f && c.v.y <= 0) {
    if (c.airborne && (c.v.y < -12 || fabsf(c.bank) > .65f)) {
      cars.explode(c.id, c.driver);
      return;
    }
    c.airborne = false;
    c.p.y = ground;
    c.pitch = c.bank = c.v.y = c.w.z = 0;
  } else if (c.p.y > ground + .6f)
    c.airborne = true;
  for (bool& wheel : c.contact) wheel = !c.airborne;
}
