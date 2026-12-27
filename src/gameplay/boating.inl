// Fixed-step small watercraft physics:
// - 3D multi-swell harbor waves (exact match with VS_SCENE in renderer.inl)
// - Vertical buoyancy + gravity so fast craft skip and catch brief air off crests
// - World-space momentum + yaw angular inertia + hydrodynamic stern slide (no go-kart rails)

static inline bool boatWaterAt(float x, float z, float& wy) {
  wy = waterY(x, z);
  return wy > -50.f && terrainY(x, z) < wy + .05f;
}

// Exact CPU twin of asymmetric 5-wave harbor swells in renderer.inl VS_SCENE
static inline float riverWaveAt(float x, float z, float baseY) {
  if (baseY > -1.0f) {
    // Gentle ripples on Central Park Pond
    return .022f * sinf(x * .35f + z * .28f + gTime * 1.4f);
  }
  const float t = gTime;
  const float shoalD = std::max((northShoalR(x, z) - 1.f) * 18.f, 0.f);
  const float rHW = rooseveltHW(z);
  const float roosD = rHW > .01f ? std::max(fabsf(x - rooseveltCX(z)) - rHW, 0.f) : 999.f;
  float openH = clampf(std::min(x - (njShoreX(z) + 14.f), (westShoreX(z) - 14.f) - x) / 55.f, 0.f, 1.f) * clampf(shoalD / 24.f, 0.f, 1.f);
  const float openE = clampf(std::min(x - (eastShoreX(z) + 12.f), (queensShoreX(z) - 12.f) - x) / 42.f, 0.f, 1.f) * clampf(roosD / 22.f, 0.f, 1.f);
  if (z <= stZ(ST_TIP) || z >= stZ(ST_POINT)) {
    vec2 tip = z > 0 ? vec2{SOUTH_X, stZ(ST_POINT)} : vec2{TIP_X, stZ(ST_TIP)};
    float gap = std::min(len(vec2{x,z} - tip), std::min(x - njShoreX(z), queensShoreX(z) - x));
    openH = sat((gap - 14) / 55);
  }
  const float swMod = .74f + .26f * sinf(x * .013f + z * .011f) * cosf(z * .0085f - t * .16f);
  const float wa = lerp(.22f, 1.f, std::max(openH, openE)) * swMod;
  const float warp = .35f * sinf(x * .031f - z * .027f + t * .32f);
  const float p1 = x * .125f + z * .085f + t * 1.55f + warp;
  const float p2 = -x * .175f + z * .155f + t * 2.05f + 1.3f - warp * .7f;
  const float p3 = x * .065f - z * .215f + t * 2.45f + 2.7f;
  const float p4 = x * .24f + z * .19f - t * 2.85f + .6f;
  const float p5 = -x * .09f - z * .135f + t * 1.32f + 4.1f;
  return (.21f * sinf(p1) + .14f * sinf(p2) + .095f * sinf(p3) + .055f * sinf(p4) + .075f * sinf(p5)) * wa;
}

static void boatStep(Vehicle& c, float dt) {
  if (c.wrecked) return;
  const VehSpec& s = c.s();
  const bool jetski = c.kind == VK_JETSKI;
  const bool runabout = c.kind == VK_RUNABOUT;
  const bool skiff = c.kind == VK_SKIFF;
  const bool sail = c.kind == VK_SAILBOAT;
  const bool row = c.kind == VK_ROWBOAT;

  float wy = WATER_Y;
  const bool onWater = boatWaterAt(c.p.x, c.p.z, wy);
  if (!onWater) wy = waterY(c.p.x, c.p.z) > -50.f ? waterY(c.p.x, c.p.z) : c.p.y;
  const bool pond = wy > -1.0f;

  float yaw = c.yaw();
  const bool driven = c.driver == DR_PLAYER || c.driver >= 0;
  const float thr = driven ? clampf(c.in.thr, -1.f, 1.f) : 0.f;
  const float brk = driven ? clampf(c.in.brk, 0.f, 1.f) : 0.f;
  const bool anchor = !driven || c.in.hand;
  const float steerIn = driven ? clampf(c.in.steer, -1.f, 1.f) : 0.f;
  c.steer = damp(c.steer, steerIn, jetski ? 6.5f : sail ? 3.2f : 4.5f, dt);

  vec3 f{cosf(yaw), 0, sinf(yaw)}, rt{-sinf(yaw), 0, cosf(yaw)};
  vec3 horiz{c.v.x, 0, c.v.z};
  const float spNow = len(horiz);

  // Sample 3D water surface at bow, stern, port, starboard for true wave-riding
  const float hBow = wy + riverWaveAt(c.p.x + f.x * s.half.x * .85f, c.p.z + f.z * s.half.x * .85f, wy);
  const float hStern = wy + riverWaveAt(c.p.x - f.x * s.half.x * .85f, c.p.z - f.z * s.half.x * .85f, wy);
  const float hPort = wy + riverWaveAt(c.p.x - rt.x * s.half.z * .85f, c.p.z - rt.z * s.half.z * .85f, wy);
  const float hStbd = wy + riverWaveAt(c.p.x + rt.x * s.half.z * .85f, c.p.z + rt.z * s.half.z * .85f, wy);
  const float surfY = (hBow + hStern + hPort + hStbd) * .25f;
  const float waveSlopeP = atan2f(hBow - hStern, std::max(1.2f, s.half.x * 1.7f));
  const float waveSlopeR = atan2f(hPort - hStbd, std::max(.8f, s.half.z * 1.7f));

  // Vertical buoyancy vs. gravity (allows Wave-Race-style crest hops & splashdowns!)
  const float sub = surfY - c.p.y;
  const bool wasAir = c.airborne;
  if (sub > -.04f) {
    // In the water: buoyant restoring spring + vertical hydrodynamic damping
    const float kBuoy = jetski ? 28.f : runabout ? 24.f : skiff ? 22.f : sail ? 18.f : 26.f;
    const float kDamp = jetski ? 4.8f : runabout ? 4.5f : skiff ? 4.6f : sail ? 4.2f : 5.5f;
    c.v.y += (sub * kBuoy - c.v.y * kDamp) * dt;
    // Riding up a steep wave face at speed imparts upward launch velocity
    if (spNow > 7.f && waveSlopeP > .02f && !pond) {
      c.v.y += waveSlopeP * spNow * (jetski ? 1.55f : runabout ? 1.15f : .65f) * dt;
    }
    if (wasAir && c.v.y < -1.4f && c.sndT[1] <= 0) {
      fx.splash({c.p.x, surfY, c.p.z}, clampf(-c.v.y * .32f, .45f, 1.35f));
      noiseAt(SX_SPLASH, c.p, clampf(-c.v.y * .22f, .35f, .85f));
      c.sndT[1] = .35f;
    }
    c.airborne = false;
  } else {
    // Briefly airborne off a wave crest
    c.v.y -= 9.8f * dt;
    if (sub < -.14f) c.airborne = true;
  }
  c.p.y = clampf(c.p.y + c.v.y * dt, wy - .85f, wy + 2.2f);
  const float inWaterK = c.airborne ? .12f : 1.f;

  // Per-craft hydrodynamic parameters (realistic momentum, stern slide, and rudder/jet feel)
  const float accel = jetski ? 12.8f : runabout ? 9.2f : skiff ? 6.8f : sail ? 4.0f : 3.9f;
  const float revMax = s.vmax * (row ? .55f : sail ? .25f : .35f);
  const float yawMax = jetski ? 2.15f : runabout ? 1.55f : skiff ? 1.32f : sail ? .92f : 1.35f;
  const float yawResp = jetski ? 4.6f : runabout ? 3.2f : skiff ? 2.8f : sail ? 1.9f : 3.6f;
  const float latDrag = jetski ? 1.45f : runabout ? 1.65f : skiff ? 2.10f : sail ? 2.85f : 2.50f;
  const float fwdDrag = jetski ? .40f : runabout ? .36f : skiff ? .42f : sail ? .28f : .60f;

  // Yaw angular velocity with hydrodynamic inertia (rudder / jet-nozzle authority)
  float vf0 = dot(horiz, f);
  float steerAuth = 0.f;
  if (jetski) {
    // Water-jet PWC: strong carve under throttle, wider coast when off-gas
    steerAuth = (.30f + .70f * std::max(fabsf(thr), sat(fabsf(vf0) / 8.f) * .55f)) * (.45f + .55f * sat(spNow / 4.f));
  } else if (row) {
    steerAuth = .75f + .25f * sat(spNow / 2.f);
  } else {
    // Rudder / outboard: needs water flow or prop wash for full turn authority
    steerAuth = (.28f + .72f * sat(std::max(spNow, fabsf(thr) * 5.f) / 4.5f));
  }
  float revSign = vf0 < -.6f ? -1.f : 1.f;
  float targetYawW = c.steer * yawMax * steerAuth * revSign * inWaterK;
  c.w.y = damp(c.w.y, targetYawW, anchor ? 6.f : yawResp, dt);
  yaw = wrapPi(yaw + c.w.y * dt);
  f = {cosf(yaw), 0, sinf(yaw)};
  rt = {-sinf(yaw), 0, cosf(yaw)};

  // Decompose EXISTING world velocity into the NEW hull frame (preserves water drift / stern slide!)
  float vf = dot(horiz, f);
  float vl = dot(horiz, rt);

  // Longitudinal propulsion along bow direction (reduced when prop/jet is airborne)
  if (thr > .02f) {
    float eff = 1.f - .32f * sat(vf / s.vmax);
    vf += accel * thr * eff * inWaterK * dt;
  } else if (thr < -.02f) {
    vf += accel * .55f * thr * inWaterK * dt;
  }
  if (brk > .02f) {
    if (vf > .4f)
      vf = std::max(0.f, vf - accel * 1.05f * brk * inWaterK * dt);
    else if (vf < -.4f)
      vf = std::min(0.f, vf + accel * 1.05f * brk * inWaterK * dt);
    else if (thr == 0.f)
      vf = std::max(-revMax, vf - accel * .45f * brk * inWaterK * dt);
  }

  // Hydrodynamic forward & lateral drag (low latDrag gives authentic water carving & stern swing!)
  if (anchor) {
    vf = damp(vf, 0.f, c.driver == DR_PLAYER ? 3.8f : 2.2f, dt);
    vl = damp(vl, 0.f, 3.6f, dt);
  } else {
    float quad = fwdDrag / std::max(3.f, s.vmax);
    vf -= vf * (fwdDrag * .32f + quad * fabsf(vf)) * inWaterK * dt;
    // Slight turning drag when carving sideways through water
    vf -= sgn(vf) * fabsf(vl) * .18f * inWaterK * dt;
    vl = damp(vl, 0.f, latDrag * inWaterK, dt);
  }
  vf = clampf(vf, -revMax, s.vmax);
  horiz = f * vf + rt * vl;

  vec3 next = c.p + horiz * dt;

  // Map harbor boundary check
  if (c.driver == DR_PLAYER && (next.x < MAP_X0 + 18 || next.x > MAP_X1 - 18 || next.z < MAP_Z0 + 18 || next.z > MAP_Z1 - 18)) {
    next.x = clampf(next.x, MAP_X0 + 18, MAP_X1 - 18);
    next.z = clampf(next.z, MAP_Z0 + 18, MAP_Z1 - 18);
    horiz *= .35f;
    gDash.hint("HARBOR LIMIT", .4f);
  }

  // Shore, pier, piling & seawall collision using hull perimeter probes
  const float probeR = std::max(.45f, s.half.z * .82f);
  bool bumped = false;
  vec3 push{0, 0, 0};
  const float samples[4][2] = {{s.half.x * .82f, 0}, {-s.half.x * .78f, 0}, {0, s.half.z * .85f}, {0, -s.half.z * .85f}};
  for (int i = 0; i < 4; i++) {
    vec3 pt = next + f * samples[i][0] + rt * samples[i][1];
    float pwy = wy;
    if (!boatWaterAt(pt.x, pt.z, pwy)) {
      vec3 inward = norm(c.p - pt);
      push += vec3{inward.x, 0, inward.z} * .35f;
      bumped = true;
    }
    vec3 colPt{pt.x, wy + .35f, pt.z}, n{0, 0, 0};
    if (W.collide(colPt, probeR * .75f, .05f, 1.35f, n)) {
      push += vec3{colPt.x - pt.x, 0, colPt.z - pt.z};
      vec3 fn = norm(vec3{n.x, 0, n.z});
      float vn = dot(horiz, fn);
      if (vn < 0) horiz -= fn * (vn * 1.25f);
      bumped = true;
    }
  }
  if (bumped) {
    float pl = len(push);
    if (pl > .001f) {
      vec3 pn = push / pl;
      next += pn * std::min(pl, .6f);
      float vn = dot(horiz, pn);
      if (vn < 0) horiz -= pn * (vn * 1.3f);
      horiz *= .72f;
    }
    if (spNow > 2.6f && c.sndT[0] <= 0) {
      fx.splash({c.p.x, surfY, c.p.z}, .7f);
      noiseAt(SX_SPLASH, c.p, .55f);
      c.sndT[0] = .45f;
    }
  }

  // Soft boat-to-boat separation
  for (Vehicle& o : cars.v) {
    if (!o.on || o.id == c.id || o.s().cls != VC_BOAT) continue;
    vec3 d = flat(next - o.p);
    float dist = len(d);
    float minD = std::max(s.half.z, s.half.x * .62f) + std::max(o.s().half.z, o.s().half.x * .62f);
    if (dist > .001f && dist < minD) {
      vec3 n = d / dist;
      next += n * ((minD - dist) * .55f);
      float vn = dot(horiz - o.v, n);
      if (vn < 0) {
        horiz -= n * (vn * .65f);
        if (o.driver == DR_NONE) o.v += n * (vn * .35f);
      }
    }
  }

  // Final safety: never move onto dry land
  float nwy = wy;
  if (boatWaterAt(next.x, next.z, nwy)) {
    c.p.x = next.x;
    c.p.z = next.z;
    wy = nwy;
  } else {
    horiz *= -.25f;
  }

  // Pitch & roll: real 3D wave slope + planing bow rise + inward carve lean / sailboat heel
  const float sp = len(horiz);
  const float speedFrac = sat(sp / std::max(1.f, s.vmax));
  float planingPitch = (jetski ? .16f : runabout ? .14f : skiff ? .09f : 0.f) * sat(vf / std::max(1.f, s.vmax)) * (thr > .1f ? 1.f : .40f);
  if (row) planingPitch = sinf(c.spin[0] * 2.f) * .028f * sat(fabsf(vf) / 2.f);
  float airPitch = c.airborne ? clampf(c.v.y * .06f, -.18f, .24f) : 0.f;
  float carveBank = jetski   ? -c.w.y * .22f * (.35f + .65f * speedFrac)
                    : runabout ? -c.w.y * .18f * speedFrac
                    : skiff    ? -c.w.y * .13f * speedFrac
                    : sail     ? (.07f * speedFrac + c.w.y * .22f * speedFrac)
                               : -c.w.y * .07f * speedFrac;

  c.pitch = damp(c.pitch, clampf(waveSlopeP * 1.15f + planingPitch + airPitch, -.36f, .38f), 5.5f, dt);
  c.bank = damp(c.bank, clampf(waveSlopeR * 1.15f + carveBank, -.48f, .48f), 5.5f, dt);
  c.v.x = horiz.x;
  c.v.z = horiz.z;
  c.q = qmul(qaxis({0, 1, 0}, -yaw), qmul(qaxis({0, 0, 1}, c.pitch), qaxis({1, 0, 0}, c.bank)));

  // Engine RPM, throttle readout, and propeller / oar spin
  c.thr = std::max(fabsf(thr), speedFrac * .6f);
  c.rpm = (c.driver == DR_PLAYER && !sail && !row) ? (900.f + 5400.f * clampf(c.thr, 0.f, 1.f)) : 0.f;
  c.spin[0] += dt * (row ? (sp * 2.4f) : (2.f + sp * 4.5f));
  c.lights = (c.driver == DR_PLAYER && c.in.horn && !sail && !row) ? VL_HORN : 0;

  // Wake rooster tail & lateral chine spray when carving
  if (!c.airborne && sp > 2.0f && fmodf(gTime + c.id * .13f, .06f) < dt) {
    vec3 stern = c.p - f * (s.half.x * .95f);
    stern.y = surfY + .05f;
    float sprayK = sat((sp - 2.f) / 14.f);
    fx.burst(stern, -f * (sp * .32f) + vec3{0, .75f + sprayK * 1.5f, 0}, jetski ? 4 : 3, .55f + .35f * sprayK, {.88f, .94f, 1}, .48f, .035f, Fx::DROP,
             9.8f, .55f);
    if (fabsf(vl) > 1.8f && sp > 4.5f) {
      vec3 chine = c.p + f * (s.half.x * .25f) + rt * (sgn(vl) * s.half.z * .98f);
      chine.y = surfY + .08f;
      fx.burst(chine, rt * (sgn(vl) * (1.8f + fabsf(vl) * .35f)) + vec3{0, 1.4f * sprayK, 0}, 4, .48f, {.92f, .97f, 1}, .44f, .032f, Fx::DROP, 9.8f,
               .55f);
    }
  }
  for (bool& wheel : c.contact) wheel = !c.airborne;
}
