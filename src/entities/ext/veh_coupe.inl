// ============================================================================
//  Extension Vehicle: Kestrel DX (VK_COUPE)
//
//  Fall 2002 NYC/NJ everyday late-90s compact 2-door notchback coupe
//  (Civic/Integra commuter silhouette): sleek 4.36m proportions, raked
//  greenhouse with rear quarter glass, subtle trunk lip spoiler, twin chrome
//  exhaust tips, and nimble FWD handling.
// ============================================================================

namespace veh_ext_coupe {

inline vec4 tBadge;

inline VehSpec spec() {
  return {
      "Kestrel DX",
      VC_CAR,
      {2.18f, .58f, .89f},   // half: length, height, width (4.36m x 1.78m)
      .74f,                  // cy
      .30f,                  // wheelR
      .20f,                  // wheelW
      1.34f,                 // axF
      -1.28f,                // axR
      .76f,                  // track
      1140,                  // mass (kg)
      98,                    // power (kW)
      49,                    // vmax (m/s)
      1.04f,                 // grip
      .98f,                  // brake
      .65f,                  // steer
      .46f,                  // cgY
      1.0f,                  // FWD nimble commuter
      4,                     // seats
      {-.04f, .55f, -.35f},  // seat
      {.06f, 0, -1.46f},     // door
      11500                  // value ($)
  };
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "coupe";
  m.audioBase = AUDIO_COMPACT;
  m.feelPreset = FEEL_COMPACT;
  m.hullPreset = HULL_SEDAN;
  m.paintMode = PAINT_CIVIL;
  m.wheels[0] = WPR_FIVE;
  m.wheels[1] = WPR_MULTI;
  m.wheels[2] = WPR_COVER;
  m.wheelCount = 3;
  m.suspTravel = 0.21f;
  m.hornPitch = 1.14f;
  m.cornering = 1.06f;
  m.hasSiren = false;
  m.isHeavy = false;
  m.isTall = false;
  m.hasRearDoors = false;
  m.hasHood = true;
  m.hasTrunk = true;
  m.hasBackBeep = false;
  m.towLabel = "Coupe Skitch";
  m.spawn.cityWeight = 3.2f;
  m.spawn.hellsWeight = 3.4f;
  m.spawn.njWeight = 3.6f;
  m.spawn.parkedWeight = 0.08f;
  m.spawn.allowBridge = true;
  m.spawn.allowEastRiverDr = true;
  m.spawn.nightMult = 1.05f;
  return m;
}

inline void paintSigns() {
  auto &A = gAtlas;
  tBadge = A.add(256, 64, [](Paint &p) {
    p.all(0x16181c);
    p.text("KESTREL DX", F_FUTURA, 38, 128, 32, 0xdce0e4, 236);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  CarDef d = CarBuildT::defOf(VK_SEDAN);
  const VehSpec s = spec();
  const float sx = s.half.x / 2.64f;
  const float sz = s.half.z / 0.97f;
  const float sy = 0.94f;
  for (auto &p : d.plan) {
    p.x *= sx;
    p.y *= sz;
  }
  for (auto &p : d.sh) {
    p.x *= sx;
    p.y *= sy;
  }
  for (auto &p : d.ctr) {
    p.x *= sx;
    p.y *= sy;
  }
  for (auto &p : d.over) p.x *= sx;
  for (auto &p : d.side) p.x *= sy;
  for (auto &p : d.nose) p.x *= sy;
  for (auto &p : d.tail) p.x *= sy;

  d.axF = s.axF;
  d.axR = s.axR;
  d.wy = s.wheelR;
  d.ra = s.wheelR + .052f;
  d.y0 = .17f;
  d.yb = .245f;
  d.yF = .505f;
  d.yR = .550f;
  d.rs = .050f;

  // Sleek 2-door notchback coupe greenhouse
  d.A[0] = {.90f, .860f};
  d.A[1] = {.44f, 1.180f};
  d.A[2] = {.02f, 1.290f};
  d.C[0] = {-1.58f, .915f};
  d.C[1] = {-1.12f, 1.225f};
  d.C[2] = {-.68f, 1.300f};
  d.roofUp = .032f;
  d.crown = .050f;
  d.roofW = .545f;
  d.bowF = .16f;
  d.bowR = .12f;
  d.edge = .052f;
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  const CarDef &c = b.sh.d;
  b.seatF = S(0x3a4048, M_CLOTH, .85f);
  b.inner = S(0x4e545c, M_CLOTH, .90f);
  b.handleF = b.paint;
  b.setHelm(.44f, .29f);

  // Hood & notched rear trunk lid
  b.hood(1.98f, 1.02f, c.bowF * .8f);
  b.trunk(-1.98f, -1.68f, c.bowR * .9f, .42f, c.yR + .012f);

  // Front fascia, dark horizontal-slat grille & sleek 90s headlamps
  const float w0 = .536f, w1 = .606f, l0 = .32f, l1 = b.sh.uOf(1.90f);
  b.fascia(b.o.body, false, 0, b.sh.uOf(1.83f), c.yF + .006f, {{0, .24f, w0 + .006f, w1 - .004f}, {l0, l1, w0, w1}}, b.paint);
  b.grille(0, .24f, w0 + .006f, w1 - .004f, 0, 2, b.trim);
  b.surround(b.o.body, false, 0, .24f, w0 + .006f, w1 - .004f, .008f, b.chrome);
  b.headlamp(l0, l1, w0, w1, .080f, {{.40f, .571f, .036f}, {.51f, .571f, .036f}}, b.sh.uOf(2.02f), l1);

  // Rear fascia & wide late-90s wrap-around taillamps
  const float r0 = .38f, r1 = b.sh.L - b.sh.uOf(-1.92f), v0 = .620f, v1 = b.sh.sh(b.sh.L) - .068f, a = lerp(r0, r1, .44f);
  b.fascia(b.o.body, true, .36f, b.sh.L - b.sh.uOf(-1.86f), c.yR + .006f, {{r0, r1, v0, v1}}, b.paint);
  b.taillamp(r0, a, v0, lerp(v0, v1, .44f), 2, 0);
  b.taillamp(r0, a, lerp(v0, v1, .46f), v1, 0, 40);
  b.taillamp(a + .004f, r1, lerp(v0, v1, .34f), v1, 0, 40);
  b.taillamp(a + .010f, r1 - .010f, v0, lerp(v0, v1, .32f), 1, 0);

  // Body-colored bumpers with dark lower chin valances
  b.bumper(false, .235f, c.yF, .48f, .255f, .335f, b.paint);
  b.bumper(true, .250f, c.yR, 0, 0, 0, b.paint);
  b.chin(false, .165f, .239f, b.trim);
  b.chin(true, .185f, .254f, b.trim);
  b.bumperStrip(false, .430f, .028f, .007f, b.trim);
  b.bumperStrip(true, .450f, .028f, .007f, b.trim);

  // 2-door coupe flanks: long single doors + sweeping rear quarter fenders
  const auto frontEdge = CarBuildT::line(.860f, .870f);
  const auto rearEdge = CarBuildT::line(-.420f, -.450f);
  b.wing(b.o.body, .865f, 1.83f, frontEdge, false);
  b.wing(b.o.body, -1.86f, -.435f, rearEdge, true);
  b.arches(b.paint);
  b.door(0, rearEdge, frontEdge, b.inner, -.26f, .765f);
  b.o.pivot[VP_DOOR_FL] = {.865f, .56f, -.84f};
  b.o.pivot[VP_DOOR_FR] = {.865f, .56f, .84f};

  // Glasshouse: frameless-look B-pillar + rear fixed quarter glass
  b.glasshouse({{{0, .05f, 0}, {2, -.38f, -.43f}, 0}, {{2, -.47f, -.50f}, {1, .26f, 0}, -1}}, .865f, .925f, b.trim, b.trim);

  // Interior, chassis, twin chrome exhaust & under-hood bay
  b.seats({b.s.seat, {-.76f, .55f, 0}}, .56f);
  b.shelf(-.98f, .90f, .72f);
  b.cockpit(.92f, -.98f, .91f, .76f, b.inner, .22f);
  b.underside(.18f, 1.98f, -2.02f, .72f);
  b.exhaust(-2.14f, .20f, .38f, .026f);
  b.exhaust(-2.14f, .20f, .46f, .026f);
  b.engineBay(.96f, 1.92f, .64f, .30f, .76f, 4, 0x505458);
  b.boot(-1.98f, -1.48f, .62f, .38f, .88f);
  b.plates(.405f, .720f, VP_TRUNK);
  b.mirrors(.74f, .945f, b.paint, {.05f, .055f, .090f});

  // Crisp black side rub strips
  b.doorStrips(.455f, .036f, .860f, -.420f, 0, 0, b.trim);
  b.moulding(b.o.body, -.90f, -.445f, .455f, .036f, .012f, b.trim);
  b.antenna({-1.66f, .94f, .58f}, .48f, {-.35f, 1, 0});

  // Subtle factory low-profile trunk deck lip spoiler & rear badge (on VP_TRUNK so it opens with the boot)
  {
    MB tr(&b.o.part[VP_TRUNK]);
    const float sy = b.sh.topY(-1.98f, 0);
    tr.st = b.paint;
    tr.roundBox({-1.98f, sy + .055f, 0}, {.070f, .014f, .57f}, .008f);
    for (float s : {-.44f, .44f}) tr.roundBox({-1.97f, sy + .022f, s}, {.060f, .028f, .026f}, .008f);
    if (b.hi) {
      CarBuildT::flag(b.o.part[VP_TRUNK], b.on(b.sh.L - .26f, .815f, .006f), .22f, .048f, tBadge);
    }
  }
}

}  // namespace veh_ext_coupe
