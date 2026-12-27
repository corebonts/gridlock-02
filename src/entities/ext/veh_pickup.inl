// ============================================================================
//  Extension Vehicle: Palisade 1500 (VK_PICKUP)
//
//  Fall 2002 NYC/NJ boxy 1990s regular-cab pickup truck: 2-door steel cab
//  with rear window + true recessed open rear cargo bed with dark bedliner,
//  wheelhouse tubs, black bed-rail caps, diamond-plate crossover toolbox,
//  strapped wooden work crates, and rugged chrome bumpers.
// ============================================================================

namespace veh_ext_pickup {

inline vec4 tBadge;

inline VehSpec spec() {
  return {
      "Palisade 1500",
      VC_CAR,
      {2.54f, .80f, 1.01f},  // half: length, height, width (5.08m x 2.02m)
      1.04f,                 // cy
      .40f,                  // wheelR
      .25f,                  // wheelW
      1.54f,                 // axF
      -1.50f,                // axR
      .85f,                  // track
      2280,                  // mass (kg)
      195,                   // power (kW)
      47,                    // vmax (m/s)
      .96f,                  // grip
      .88f,                  // brake
      .56f,                  // steer
      .70f,                  // cgY
      0.35f,                 // 4x4 utility traction
      3,                     // seats
      {.36f, .92f, -.42f},   // seat
      {.45f, 0, -1.62f},     // door
      24000                  // value ($)
  };
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "pickup";
  m.audioBase = AUDIO_SUV;
  m.feelPreset = FEEL_SUV;
  m.hullPreset = HULL_SUV;
  m.paintMode = PAINT_CIVIL;
  m.wheels[0] = WPR_SIX;
  m.wheels[1] = WPR_TRUCK;
  m.wheelCount = 2;
  m.suspTravel = 0.27f;
  m.hornPitch = 0.86f;
  m.cornering = 0.90f;
  m.hasSiren = false;
  m.isHeavy = false;
  m.isTall = true;
  m.hasRearDoors = false;
  m.hasHood = true;
  m.hasTrunk = false;
  m.hasBackBeep = false;
  m.towLabel = "Pickup Skitch";
  m.spawn.cityWeight = 1.6f;
  m.spawn.hellsWeight = 2.8f;
  m.spawn.njWeight = 3.8f;
  m.spawn.parkedWeight = 0.055f;
  m.spawn.allowBridge = true;
  m.spawn.allowEastRiverDr = true;
  m.spawn.nightMult = 0.95f;
  return m;
}

inline void paintSigns() {
  auto &A = gAtlas;
  tBadge = A.add(320, 64, [](Paint &p) {
    p.all(0x181a1e);
    p.frame(0xc8ccd0, 3, 2);
    p.text("PALISADE 1500", F_IMPACT, 36, 160, 32, 0xe8eaec, 296);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  CarDef d = CarBuildT::defOf(VK_SUV);
  const VehSpec s = spec();
  d.axF = s.axF;
  d.axR = s.axR;
  d.wy = s.wheelR;
  d.ra = s.wheelR + .075f;

  // Shorten greenhouse to a crisp 2-door regular pickup cab ending just behind the front doors
  d.C[0] = {-.20f, 1.135f};
  d.C[1] = {-.24f, 1.545f};
  d.C[2] = {-.30f, 1.755f};
  d.roofUp = .012f;
  d.roofW = .72f;
  d.bowR = .025f;
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  const CarDef &c = b.sh.d;
  b.hasLid[1] = false;
  b.seatF = S(0x5e5850, M_CLOTH, .82f);
  b.inner = S(0x524e48, M_PLAIN, .75f);
  b.setHelm(.46f, .32f);

  // Hood, rugged chrome grille & headlamps (classic 90s truck nose)
  b.hood(2.36f, 1.17f, c.bowF * .8f);
  const Finish clad = S(0x3a3d42, M_PLAIN, .65f);
  const Finish chrBump = S(0xc6cacf, M_METAL, .20f, 0, .92f);
  const float w0 = .735f, w1 = .915f, l0 = .54f, l1 = b.sh.uOf(2.24f);
  b.fascia(b.o.body, false, 0, b.sh.uOf(2.16f), c.yF + .006f, {{0, .50f, w0, w1 + .01f}, {l0, l1, w0 + .02f, w1}}, b.paint);
  b.grille(0, .50f, w0, w1 + .01f, 0, 4, b.chrome, .07f);
  b.surround(b.o.body, false, 0, .50f, w0, w1 + .01f, .022f, b.chrome, .012f);
  b.headlamp(l0, l1, w0 + .02f, w1, .09f, {{.65f, .835f, .066f}}, b.sh.uOf(2.40f), l1);

  // Rear corner taillights flanking the pickup drop tailgate
  const float r0 = .80f, r1 = b.sh.L - b.sh.uOf(-2.27f), v0 = .74f, v1 = 1.07f;
  b.fascia(b.o.body, true, .785f, b.sh.L - b.sh.uOf(-2.18f), c.yR + .006f, {{r0, r1, v0, v1}}, b.paint);
  b.taillamp(r0, r1, .86f, v1, 0, 40);
  b.taillamp(r0, r1, .80f, .855f, 1, 0);
  b.taillamp(r0, r1, v0, .795f, 2, 0);

  // Chrome steel truck bumpers
  b.bumper(false, .38f, c.yF, .55f, .45f, .55f, chrBump, .014f);
  b.bumper(true, .40f, c.yR, 0, 0, 0, chrBump, .014f);

  // 2-door cab front wings, doors, rear bedside outer panels & wheel arches
  const auto frontEdge = CarBuildT::line(.985f, .995f);
  const auto rearEdge = CarBuildT::line(-.11f, -.12f);
  b.wing(b.o.body, .99f, 2.16f, frontEdge, false);
  b.wing(b.o.body, -2.18f, -.115f, rearEdge, true);
  b.arches(clad);
  b.door(0, rearEdge, frontEdge, b.inner, .04f, .98f);
  b.o.pivot[VP_DOOR_FL] = {.99f, .80f, -.98f};
  b.o.pivot[VP_DOOR_FR] = {.99f, .80f, .98f};

  // Regular-cab 1-window glasshouse with built-in rear cab window (rearScreen = true)
  b.glasshouse({{{0, .06f, 0}, {1, .16f, 0}, 0}}, .86f, .92f, b.trim, b.trim, true);

  // Cab interior, underside, exhaust & engine bay
  b.seats({b.s.seat}, 0);
  b.cockpit(1.08f, -.22f, 1.17f, .88f, b.inner, .48f, false);
  b.underside(.36f, 2.25f, -2.35f, .84f);
  b.exhaust(-2.42f, .40f, .58f, .034f);
  b.engineBay(1.12f, 2.28f, .74f, .48f, 1.08f, 8, 0x3a3c40);
  b.plates(.585f, .585f, VP_BUMP_R, .022f, .022f);
  b.mirrors(.80f, 1.24f, b.trim, {.06f, .095f, .12f});
  b.doorStrips(.62f, .08f, .985f, -.11f, 0, 0, clad);
  b.moulding(b.o.body, -2.17f, -1.98f, .62f, .08f, .014f, clad);
  b.antenna({1.30f, 1.13f, .86f}, .70f, {-.3f, 1, 0});

  // --------------------------------------------------------------------------
  //  True Recessed Open Cargo Bed (x: -2.48 .. -0.26) + Drop Tailgate + Cargo
  // --------------------------------------------------------------------------
  const Finish liner = S(0x1e2024, M_RUBBER, .88f);
  const Finish bedCap = S(0x16181a, M_PLAIN, .70f);
  const Finish alum = S(0xc8cdd2, M_METAL, .24f, 0, .88f);
  const Finish woodCrate = S(0x8c683e, M_WOOD, .88f, 0, .60f);

  // Body-colored exterior tailgate face spanning between the rear lamps (t: 0..0.785)
  b.both(b.o.body, [&](auto &h) {
    h.m.st = b.paint;
    std::vector<float> U;
    const int nu = b.hi ? 6 : 2;
    for (int i = 0; i <= nu; i++) U.push_back(.785f * i / nu);
    const std::vector<float> V = b.hi ? std::vector<float>{0, .25f, .55f, .85f, 1.0f} : std::vector<float>{0, .85f, 1.0f};
    h.grid(U, V, [&](float t, float v) {
      float u = b.sh.L - t, y1 = b.sh.sh(u) - c.rs;
      float w = v < .85f ? lerp(c.yR + .010f, y1, v / .85f) : lerp(y1, b.sh.sh(u) + .005f, (v - .85f) / .15f);
      return b.sh.tub(u, w);
    });
  });

  MB m(&b.o.body);
  // Cab rear lower bulkhead wall & narrow cab-to-bed gap seam (x = -0.22 .. -0.26)
  m.st = b.paint;
  m.bbox({-.26f, .46f, -.94f}, {-.16f, 1.14f, .94f});
  // Black rubber cab-to-bed gap strip along both sides
  m.st = bedCap;
  for (float s : {-1.f, 1.f}) m.bbox({-.28f, .46f, s * .985f - .015f}, {-.23f, 1.14f, s * .985f + .015f});

  // Recessed open bed floor, inner walls, wheelhouse tubs & top rail caps
  m.st = liner;
  m.bbox({-2.40f, .62f, -.90f}, {-.28f, .67f, .90f});         // main cargo bed floor
  m.bbox({-.33f, .66f, -.90f}, {-.27f, 1.13f, .90f});         // front bed bulkhead
  m.bbox({-2.41f, .66f, -.86f}, {-2.35f, 1.12f, .86f});       // inner tailgate liner (clear of outer skin at x ~ -2.44)
  for (float s : {-1.f, 1.f}) {
    m.bbox({-2.40f, .66f, s * .90f - .04f}, {-.28f, 1.14f, s * .90f + .04f});  // inner bedside walls
    m.roundBox({-1.50f, .78f, s * .76f}, {.42f, .14f, .14f}, .03f);            // inner wheelhouse tubs
  }
  if (b.hi) {
    // Longitudinal bedliner floor ribs
    for (float z = -.52f; z <= .53f; z += .13f) m.bbox({-2.34f, .67f, z - .022f}, {-.34f, .69f, z + .022f});
  }
  // Black molded bed-rail caps along left, right, and tailgate top edges
  m.st = bedCap;
  for (float s : {-1.f, 1.f}) m.roundBox({-1.35f, 1.145f, s * .94f}, {1.08f, .024f, .055f}, .010f);
  m.roundBox({-2.39f, 1.140f, 0}, {.042f, .024f, .86f}, .010f);
  // Tailgate recessed handle & badge on outer tailgate face
  m.bbox({-2.465f, 1.00f, -.11f}, {-2.425f, 1.07f, .11f});
  if (b.hi) {
    CarBuildT::flag(b.o.body, b.on(b.sh.L, .86f, .008f), .42f, .082f, tBadge);
  }

  // Brushed-aluminum diamond-plate crossover toolbox mounted behind the cab
  m.st = alum;
  m.roundBox({-.58f, .98f, 0}, {.22f, .16f, .88f}, .025f);
  m.roundBox({-.58f, 1.17f, 0}, {.24f, .04f, .96f}, .020f);  // flanged top lid resting on bed rails
  m.st = bedCap;
  for (float s : {-.72f, .72f}) m.bbox({-.63f, 1.14f, s - .05f}, {-.53f, 1.19f, s + .05f});

  // Everyday worksite cargo resting cleanly inside the open bed (wooden crate + pallet box + tie-down strap)
  if (b.hi) {
    m.st = woodCrate;
    m.roundBox({-1.26f, .86f, -.22f}, {.28f, .18f, .24f}, .015f);
    m.roundBox({-1.92f, .83f, .24f}, {.24f, .15f, .26f}, .015f);
    m.st = S(0xd87a14, M_CLOTH, .85f);  // orange nylon cargo tie-down strap across the crates
    m.bbox({-1.30f, .68f, -.86f}, {-1.22f, 1.055f, .86f});
  }
}

}  // namespace veh_ext_pickup
