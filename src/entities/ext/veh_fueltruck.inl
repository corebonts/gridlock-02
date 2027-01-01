// ============================================================================
//  Extension Vehicle: Airport Fuel Tanker (VK_FUELTRUCK)
//
//  Fall 2002 NYC/NJ full-size cab-over aviation refueler: standalone yellow
//  commercial truck cab + steel ladder-frame chassis + full-length brushed
//  aluminum cylindrical Jet-A / AvGas tank, saddle bolsters, top catwalk &
//  manways, rear pump bay & ladder, hazard placards, and amber roof beacons.
// ============================================================================

namespace veh_ext_fueltruck {

inline vec4 tSide, tRear, tHazard;

inline VehSpec spec() {
  return {
      "Airport Fuel Tanker",
      VC_CAR,
      {3.75f, 1.50f, 1.12f},  // half: full-size 7.5m tanker truck
      1.60f,                  // cy
      .46f,                   // wheelR
      .28f,                   // wheelW
      2.40f,                  // axF
      -2.20f,                 // axR
      .95f,                   // track
      6800,                   // mass (kg)
      215,                    // power (kW)
      35,                     // vmax (m/s)
      .88f,                   // grip
      .80f,                   // brake
      .52f,                   // steer
      1.02f,                  // cgY
      0.0f,                   // RWD
      2,                      // seats
      {2.35f, 1.48f, -.52f},  // seat (inside cab-over truck cab)
      {2.35f, 0, -1.78f},     // door
      54000                   // value ($)
  };
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "fueltruck";
  m.audioBase = AUDIO_TRUCK;
  m.feelPreset = FEEL_TRUCK;
  m.hullPreset = HULL_TRUCK;
  m.paintMode = PAINT_FIXED;
  m.isService = true;
  m.fixedColors[0] = 0xebb018;  // Airport safety yellow cab
  m.fixedColorCount = 1;
  m.wheels[0] = WPR_TRUCK;
  m.wheelCount = 1;
  m.suspTravel = 0.28f;
  m.hornPitch = 0.70f;
  m.cornering = 0.78f;
  m.hasSiren = false;
  m.isHeavy = true;
  m.isTall = true;
  m.hasRearDoors = false;
  m.hasHood = false;
  m.hasTrunk = false;
  m.hasBackBeep = true;
  m.towLabel = "Fuel Tanker Skitch";
  m.spawn.cityWeight = 0.04f;
  m.spawn.hellsWeight = 0.08f;
  m.spawn.njWeight = 0.14f;
  m.spawn.parkedWeight = 0.0f;
  m.spawn.allowBridge = true;
  m.spawn.allowEastRiverDr = false;
  m.spawn.nightMult = 0.8f;
  return m;
}

inline void paintSigns() {
  auto &A = gAtlas;
  tSide = A.add(640, 180, [](Paint &p) {
    p.all(0xe8eaec);
    p.fill(0xb81c1c, 0, 14, 640, 26);
    p.fill(0xebb018, 0, 40, 640, 12);
    p.text("HUDSON AVIATION", F_IMPACT, 62, 320, 126, 0x18283c, 590);
    p.text("JET-A  *  AVGAS 100LL  *  FLAMMABLE", F_COND, 30, 320, 74, 0xb81c1c, 590);
  });
  tRear = A.add(420, 180, [](Paint &p) {
    p.all(0xebb018);
    p.frame(0x18181a, 8, 4);
    p.fill(0xb81c1c, 16, 86, 388, 72);
    p.text("FLAMMABLE", F_IMPACT, 54, 210, 122, 0xffffff, 360);
    p.text("JET FUEL  *  1863  *  NO SMOKING", F_COND, 28, 210, 48, 0x18181a, 380);
  });
  tHazard = A.add(128, 128, [](Paint &p) {
    p.all(0xb81c1c);
    p.frame(0xffffff, 6, 4);
    p.text("1863", F_IMPACT, 44, 64, 72, 0xffffff, 110);
    p.text("FLAM", F_COND, 22, 64, 30, 0xffe066, 110);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  CarDef d = CarBuildT::defOf(VK_TRUCK);
  const VehSpec s = spec();
  d.axF = s.axF;
  d.wy = s.wheelR;
  d.ra = s.wheelR + .07f;
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  // 1. Standalone cab-over commercial truck cab + steel ladder-frame chassis + axles.
  b.truckCab();

  const Finish alum = S(0xd2d6da, M_METAL, .20f, 0, .86f);
  const Finish steel = S(0x22252a, M_METAL, .56f, 0, .42f);
  const Finish yellow = S(0xebb018, M_CARPAINT, .28f);
  const Finish red = S(0xb81c1c, M_PAINT, .35f);
  const Finish amber = S(0xffaa14, M_GLOW, .35f, .88f);

  MB m(&b.o.body);
  // Steel subframe bed & 4 heavy tank saddle bolsters sitting on the ladder rails
  m.st = steel;
  m.bbox({-3.66f, .90f, -.54f}, {1.12f, 1.04f, .54f});
  for (float bx : {-2.90f, -1.65f, -.40f, .82f}) {
    m.bbox({bx - .12f, .96f, -.88f}, {bx + .12f, 1.48f, .88f});
  }
  // Side hose-storage tubes & under-tank equipment lockers (ahead of rear wheels)
  for (float s : {-1.f, 1.f}) {
    m.st = yellow;
    m.bbox({-1.25f, .62f, s * .94f - .16f}, {.95f, 1.14f, s * .94f + .16f});
    m.st = alum;
    m.cyl({-3.15f, 1.18f, s * 1.02f}, {.92f, 1.18f, s * 1.02f}, .10f, .10f, 8);
  }

  // Full-length polished aluminum cylindrical aviation fuel tank (x: -3.25 .. +1.05)
  const float ty = 2.02f, tr = 1.00f;
  m.st = alum;
  m.cyl({-3.10f, ty, 0}, {.96f, ty, 0}, tr, tr, 20);
  // Rounded dished tank end domes
  m.cyl({-3.28f, ty, 0}, {-3.10f, ty, 0}, .80f, tr, 20);
  m.cyl({.96f, ty, 0}, {1.12f, ty, 0}, tr, .80f, 20);
  // Crimson & yellow aviation hazard bands around the tank
  m.st = red;
  m.cyl({-2.92f, ty, 0}, {-2.64f, ty, 0}, tr + .012f, tr + .012f, 20);
  m.cyl({.56f, ty, 0}, {.84f, ty, 0}, tr + .012f, tr + .012f, 20);
  m.st = yellow;
  m.cyl({-2.64f, ty, 0}, {-2.50f, ty, 0}, tr + .010f, tr + .010f, 20);
  m.cyl({.42f, ty, 0}, {.56f, ty, 0}, tr + .010f, tr + .010f, 20);

  // Top safety catwalk, side spill-rails & 3 aluminum filler manway domes
  m.st = steel;
  m.bbox({-3.02f, ty + tr - .04f, -.48f}, {.90f, ty + tr + .05f, .48f});
  for (float s : {-.46f, .46f}) {
    m.bbox({-3.00f, ty + tr + .16f, s - .025f}, {.88f, ty + tr + .21f, s + .025f});
    for (float px : {-2.85f, -1.60f, -.35f, .80f}) m.bbox({px - .02f, ty + tr + .04f, s - .02f}, {px + .02f, ty + tr + .18f, s + .02f});
  }
  for (float mx : {-2.40f, -1.08f, .24f}) {
    m.st = alum;
    m.cyl({mx, ty + tr, 0}, {mx, ty + tr + .18f, 0}, .24f, .24f, 10);
  }

  // Rear pump & metering cabinet + steel access ladder to top catwalk
  m.st = yellow;
  m.roundBox({-3.44f, 1.44f, 0}, {.24f, .54f, 1.00f}, .04f);
  m.st = steel;
  for (float lz : {.36f, .72f}) m.cyl({-3.68f, 1.05f, lz}, {-3.26f, ty + tr + .10f, lz}, .025f, .025f, 6);
  for (int r = 0; r < 6; r++) {
    float f = r / 5.f;
    m.cyl({lerp(-3.66f, -3.28f, f), lerp(1.22f, ty + tr - .05f, f), .36f},
          {lerp(-3.66f, -3.28f, f), lerp(1.22f, ty + tr - .05f, f), .72f}, .02f, .02f, 5);
  }

  // Flat sign boards mounted cleanly on both flanks of the aluminum tank
  const float sx0 = -2.42f, sx1 = .36f, sy0 = 1.70f, sy1 = 2.34f, sz = 1.03f;
  m.st = steel;
  for (float s : {-1.f, 1.f}) m.bbox({sx0 - .05f, sy0 - .03f, s * sz - .02f}, {sx1 + .05f, sy1 + .03f, s * sz + .02f});
  m.st = S(0xffffff, M_SIGN, .30f);
  m.quadUV({sx0, sy0, sz + .026f}, {sx1, sy0, sz + .026f}, {sx1, sy1, sz + .026f}, {sx0, sy1, sz + .026f}, tSide);
  m.quadUV({sx1, sy0, -sz - .026f}, {sx0, sy0, -sz - .026f}, {sx0, sy1, -sz - .026f}, {sx1, sy1, -sz - .026f}, tSide);
  // Rear hazard placard on pump cabinet
  m.quadUV({-3.69f, 1.08f, -.88f}, {-3.69f, 1.08f, .30f}, {-3.69f, 1.82f, .30f}, {-3.69f, 1.82f, -.88f}, tRear);
  // Front tank dome hazard diamond (visible above cab roof)
  m.quadUV({1.14f, 2.32f, .26f}, {1.14f, 2.32f, -.26f}, {1.14f, 2.78f, -.26f}, {1.14f, 2.78f, .26f}, tHazard);

  // Rear steel ICC bumper + taillights / brake lights
  {
    MB rb(&b.o.part[VP_BUMP_R]);
    rb.st = steel;
    rb.bbox({-3.74f, .46f, -1.04f}, {-3.64f, .58f, 1.04f});
    for (float z : {-.52f, .52f}) rb.bbox({-3.72f, .52f, z - .03f}, {-3.64f, .96f, z + .03f});
    rb.st = S(0xc02a20, M_PLAIN, .4f);
    for (int i = -4; i <= 4; i += 2) rb.box({-3.745f, .52f, i * .20f}, {.003f, .03f, .10f});
  }
  {
    MB br(&b.o.lit[LT_BRAKE]);
    br.st = S(0xff2818, M_GLOW, .2f, .95f);
    for (float s : {-1.f, 1.f}) br.bbox({-3.71f, .76f, s * .82f - .12f}, {-3.66f, .90f, s * .82f + .12f});
  }
  b.o.plateOn[1] = -1;
  b.o.plate[0] = b.on(0, .63f, .024f);
  b.o.tail = {-3.70f, .86f, .85f};

  // Amber roof safety beacon bar on top of the truck cab (x ~ 2.45, y ~ 2.44)
  m.st = steel;
  m.bbox({2.24f, 2.42f, -.60f}, {2.52f, 2.48f, .60f});
  m.st = amber;
  m.bbox({2.28f, 2.48f, -.54f}, {2.48f, 2.64f, -.18f});
  m.bbox({2.28f, 2.48f, .18f}, {2.48f, 2.64f, .54f});
}

}  // namespace veh_ext_fueltruck
