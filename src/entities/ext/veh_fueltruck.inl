// ============================================================================
//  Extension Vehicle: Airport Fuel Tanker (VK_FUELTRUCK)
//
//  Fall 2002 NYC/NJ aviation refueler: safety-yellow cab + brushed aluminum
//  cylindrical Jet-A / AvGas tank, top catwalk & manways, rear pump bay,
//  hazard placards, and amber ramp beacon.
// ============================================================================

namespace veh_ext_fueltruck {

inline vec4 tSide, tRear, tHazard;

inline VehSpec spec() {
  return {
      "Airport Fuel Tanker",
      VC_CAR,
      {3.22f, 1.24f, 1.08f},  // half: length, height, width
      1.42f,                  // cy
      .40f,                   // wheelR
      .25f,                   // wheelW
      1.92f,                  // axF
      -1.84f,                 // axR
      .90f,                   // track
      5400,                   // mass (kg)
      185,                    // power (kW)
      36,                     // vmax (m/s)
      .90f,                   // grip
      .82f,                   // brake
      .54f,                   // steer
      .92f,                   // cgY
      0.0f,                   // RWD
      2,                      // seats
      {1.18f, .98f, -.42f},   // seat
      {1.32f, 0, -1.72f},     // door
      48000                   // value ($)
  };
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "fueltruck";
  m.audioBase = AUDIO_TRUCK;
  m.feelPreset = FEEL_TRUCK;
  m.hullPreset = HULL_TRUCK;
  m.paintMode = PAINT_FIXED;
  m.fixedColors[0] = 0xebb018;  // Airport safety yellow cab
  m.fixedColorCount = 1;
  m.wheels[0] = WPR_TRUCK;
  m.wheelCount = 1;
  m.suspTravel = 0.28f;
  m.hornPitch = 0.72f;
  m.cornering = 0.80f;
  m.hasSiren = false;
  m.isHeavy = true;
  m.isTall = true;
  m.hasRearDoors = false;
  m.hasHood = true;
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
  CarDef d = CarBuildT::defOf(VK_VAN);
  const VehSpec s = spec();
  d.axF = s.axF;
  d.axR = s.axR;
  d.wy = s.wheelR;
  d.ra = s.wheelR + .055f;
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  b.van();

  const Finish alum = S(0xd2d6da, M_METAL, .22f, 0, .85f);
  const Finish steel = S(0x2c3036, M_METAL, .52f, 0, .45f);
  const Finish yellow = S(0xebb018, M_CARPAINT, .28f);
  const Finish red = S(0xb81c1c, M_PAINT, .35f);
  const Finish amber = S(0xffaa14, M_GLOW, .35f, .85f);

  MB m(&b.o.body);
  // Heavy chassis rail deck behind cab
  m.st = steel;
  m.bbox({-3.16f, .54f, -.98f}, {.34f, .84f, .98f});
  // Side tool & hose lockers under the tank
  m.st = yellow;
  for (float s : {-1.f, 1.f}) {
    m.bbox({-2.50f, .58f, s * .92f - .10f}, {-.10f, 1.06f, s * .92f + .10f});
  }
  // Cylindrical polished aluminum aviation fuel tank barrel
  m.st = alum;
  m.cyl({-2.52f, 1.78f, 0}, {.22f, 1.78f, 0}, .92f, .92f, 16);
  // Tapered end domes
  m.cyl({-2.66f, 1.78f, 0}, {-2.52f, 1.78f, 0}, .74f, .92f, 16);
  m.cyl({.22f, 1.78f, 0}, {.34f, 1.78f, 0}, .92f, .74f, 16);
  // Crimson hazard bands around tank ends
  m.st = red;
  m.cyl({-2.36f, 1.78f, 0}, {-2.14f, 1.78f, 0}, .932f, .932f, 16);
  m.cyl({-.14f, 1.78f, 0}, {.08f, 1.78f, 0}, .932f, .932f, 16);
  // Top catwalk & twin filler manway domes
  m.st = steel;
  m.bbox({-2.42f, 2.66f, -.44f}, {.14f, 2.74f, .44f});
  for (float mx : {-1.85f, -.55f}) {
    m.st = alum;
    m.cyl({mx, 2.68f, 0}, {mx, 2.86f, 0}, .24f, .24f, 10);
  }
  // Rear pump & hose reel cabinet
  m.st = yellow;
  m.roundBox({-2.88f, 1.38f, 0}, {.30f, .56f, .96f}, .04f);
  m.st = steel;
  m.bbox({-3.24f, .46f, -.98f}, {-3.12f, .58f, .98f});  // rear step bumper

  // Flat sign boards mounted on tank flanks
  const float sx0 = -2.10f, sx1 = -.18f, sy0 = 1.48f, sy1 = 2.08f, sz = .96f;
  m.st = steel;
  for (float s : {-1.f, 1.f}) m.bbox({sx0 - .04f, sy0 - .03f, s * sz - .02f}, {sx1 + .04f, sy1 + .03f, s * sz + .02f});
  m.st = S(0xffffff, M_SIGN, .30f);
  m.quadUV({sx0, sy0, sz + .025f}, {sx1, sy0, sz + .025f}, {sx1, sy1, sz + .025f}, {sx0, sy1, sz + .025f}, tSide);
  m.quadUV({sx1, sy0, -sz - .025f}, {sx0, sy0, -sz - .025f}, {sx0, sy1, -sz - .025f}, {sx1, sy1, -sz - .025f}, tSide);
  // Rear hazard placard
  m.quadUV({-3.19f, 1.02f, -.82f}, {-3.19f, 1.02f, .82f}, {-3.19f, 1.72f, .82f}, {-3.19f, 1.72f, -.82f}, tRear);
  // Front cab brow hazard diamond
  m.quadUV({.36f, 2.12f, .22f}, {.36f, 2.12f, -.22f}, {.36f, 2.52f, -.22f}, {.36f, 2.52f, .22f}, tHazard);

  // Amber roof safety beacon bar on cab
  m.st = steel;
  m.bbox({.68f, 2.02f, -.52f}, {.92f, 2.08f, .52f});
  m.st = amber;
  m.bbox({.72f, 2.08f, -.46f}, {.88f, 2.22f, -.14f});
  m.bbox({.72f, 2.08f, .14f}, {.88f, 2.22f, .46f});
}

}  // namespace veh_ext_fueltruck
