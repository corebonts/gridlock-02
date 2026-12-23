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
  float pitch = 0, bank = 0;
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
    pitch = c.in.lean * (trainer ? .65f : .98f);
    if (old.y - ground < 9 && throttle > .1f && pitch >= 0) pitch = std::max(.29f, pitch);
    if (speed < lift * .85f) pitch = std::min(pitch, -.21f);
    if (old.y > 430) pitch = std::min(pitch, -.25f);
  } else
    yaw += dt * steer * 1.35f * sat(speed / 3);
  c.pitch = damp(c.pitch, pitch, 4, dt);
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
    if (W.ray(p, f, step, true) < step || carsRay(p, f, step, nullptr, c.id) < step) {
      if (speed > 9) cars.explode(c.id, c.driver);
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
    if (c.airborne && (c.v.y < -10 || fabsf(c.bank) > .65f || speed > lift * 1.85f)) {
      cars.explode(c.id, c.driver);
      return;
    }
    c.airborne = false;
    c.p.y = ground;
    c.pitch = c.bank = c.v.y = 0;
  } else if (c.p.y > ground + .6f)
    c.airborne = true;
  for (bool& wheel : c.contact) wheel = !c.airborne;
}
