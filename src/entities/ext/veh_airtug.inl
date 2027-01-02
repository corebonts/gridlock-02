// ============================================================================
//  Extension Vehicle: Airport Ramp Ops / Follow-Me (VK_AIRTUG)
//
//  Fall 2002 NYC/NJ airport ramp control & Follow-Me vehicle: safety yellow
//  compact body with black-and-white checkered marshalling stripes, heavy
//  rubber push-bumper, rear tow hitch, amber lightbar & illuminated FOLLOW ME
//  rooftop sign.
// ============================================================================

namespace veh_ext_airtug {

inline vec4 tSide, tFollow, tCheck;

inline VehSpec spec() {
  return {
      "Airport Follow-Me",
      VC_CAR,
      {1.98f, .70f, .86f},   // half: length, height, width
      .88f,                  // cy
      .30f,                  // wheelR
      .20f,                  // wheelW
      1.20f,                 // axF
      -1.18f,                // axR
      .74f,                  // track
      1280,                  // mass (kg)
      118,                   // power (kW)
      42,                    // vmax (m/s)
      1.12f,                 // grip
      1.05f,                 // brake
      .66f,                  // steer
      .56f,                  // cgY
      0.2f,                  // AWD-ish nimble ramp feel
      2,                     // seats
      {-.08f, .64f, -.36f},  // seat
      {-.02f, 0, -1.42f},    // door
      18000                  // value ($)
  };
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "airtug";
  m.audioBase = AUDIO_COMPACT;
  m.feelPreset = FEEL_COMPACT;
  m.hullPreset = HULL_HATCH;
  m.paintMode = PAINT_FIXED;
  m.isService = true;
  m.fixedColors[0] = 0xf2b418;  // Airport safety yellow
  m.fixedColorCount = 1;
  m.wheels[0] = WPR_POLICE;
  m.wheels[1] = WPR_COVER;
  m.wheelCount = 2;
  m.suspTravel = 0.22f;
  m.hornPitch = 1.18f;
  m.cornering = 1.08f;
  m.hasSiren = true;
  m.isBeacon = true;
  m.isHeavy = false;
  m.isTall = false;
  m.hasRearDoors = false;
  m.hasHood = true;
  m.hasTrunk = true;
  m.hasBackBeep = true;
  m.towLabel = "Ramp Ops Skitch";
  m.spawn.cityWeight = 0.02f;
  m.spawn.hellsWeight = 0.05f;
  m.spawn.njWeight = 0.08f;
  m.spawn.parkedWeight = 0.0f;
  m.spawn.allowBridge = true;
  m.spawn.allowEastRiverDr = false;
  m.spawn.nightMult = 0.8f;
  return m;
}

inline void paintSigns() {
  auto &A = gAtlas;
  tSide = A.add(512, 160, [](Paint &p) {
    p.all(0xf2b418);
    // Classic black-and-white airport marshalling checker band
    for (int i = 0; i < 16; i++) {
      p.fill((i & 1) ? 0x14161a : 0xf4f4f0, i * 32, 0, 32, 26);
      p.fill((i & 1) ? 0xf4f4f0 : 0x14161a, i * 32, 26, 32, 26);
    }
    p.text("AIRPORT OPS", F_IMPACT, 54, 256, 118, 0x14161a, 470);
    p.text("RAMP CONTROL  *  UNIT 04", F_COND, 28, 256, 72, 0x182e4c, 460);
  });
  tFollow = A.add(420, 100, [](Paint &p) {
    p.all(0x14161a);
    p.frame(0xf2b418, 5, 3);
    p.text("FOLLOW ME", F_IMPACT, 62, 210, 52, 0xffc824, 386);
  });
  tCheck = A.add(256, 128, [](Paint &p) {
    for (int y = 0; y < 4; y++)
      for (int x = 0; x < 8; x++) p.fill(((x + y) & 1) ? 0x14161a : 0xf4f4f0, x * 32, y * 32, 32, 32);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  CarDef d = CarBuildT::defOf(VK_COMPACT);
  const VehSpec s = spec();
  d.axF = s.axF;
  d.axR = s.axR;
  d.wy = s.wheelR;
  d.ra = s.wheelR + .05f;
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  b.compact();

  const Finish dark = S(0x1d2024, M_METAL, .50f, 0, .4f);
  const Finish rubber = S(0x18181a, M_RUBBER, .88f);
  const Finish amber = S(0xffb418, M_GLOW, .35f, .90f);

  MB m(&b.o.body);
  // Heavy front push-bar / rubberized airport ramp bumper
  m.st = rubber;
  m.bbox({1.92f, .34f, -.72f}, {2.05f, .56f, .72f});
  m.st = dark;
  for (float s : {-.42f, .42f}) m.bbox({1.86f, .36f, s - .04f}, {2.04f, .74f, s + .04f});
  // Rear tow-bar hitch & step plate
  m.bbox({-2.08f, .30f, -.22f}, {-1.88f, .40f, .22f});
  m.cyl({-2.06f, .36f, 0}, {-2.06f, .48f, 0}, .045f, .045f, 8);

  // Side AIRPORT OPS & checker stripe decals
  const float sx0 = -.82f, sx1 = .76f, sy0 = .48f, sy1 = .94f, sz = .855f;
  m.st = S(0xffffff, M_SIGN, .30f);
  m.quadUV({sx0, sy0, sz + .008f}, {sx1, sy0, sz + .008f}, {sx1, sy1, sz + .008f}, {sx0, sy1, sz + .008f}, tSide);
  m.quadUV({sx1, sy0, -sz - .008f}, {sx0, sy0, -sz - .008f}, {sx0, sy1, -sz - .008f}, {sx1, sy1, -sz - .008f}, tSide);
  // Checkered hood panel (+y normal)
  m.quadUV({.86f, .96f, .56f}, {1.62f, .88f, .56f}, {1.62f, .88f, -.56f}, {.86f, .96f, -.56f}, tCheck);

  // Rooftop rack + illuminated FOLLOW ME sign board + amber strobe bar
  const float ry = 1.44f;
  m.st = dark;
  m.bbox({-.48f, ry, -.58f}, {.18f, ry + .06f, .58f});
  m.bbox({-.36f, ry + .06f, -.50f}, {-.24f, ry + .34f, .50f});  // sign housing
  m.st = S(0xffffff, M_SIGN, .30f, .35f);
  // Rear-facing FOLLOW ME (-x normal)
  m.quadUV({-.37f, ry + .08f, -.48f}, {-.37f, ry + .08f, .48f}, {-.37f, ry + .32f, .48f}, {-.37f, ry + .32f, -.48f}, tFollow);
  // Front-facing FOLLOW ME (+x normal)
  m.quadUV({-.23f, ry + .08f, .48f}, {-.23f, ry + .08f, -.48f}, {-.23f, ry + .32f, -.48f}, {-.23f, ry + .32f, .48f}, tFollow);

  // Amber beacon lenses + flashing siren emitters (LT_RED / LT_BLUE)
  m.st = amber;
  m.bbox({-.04f, ry + .06f, -.54f}, {.14f, ry + .20f, -.22f});
  m.bbox({-.04f, ry + .06f, .22f}, {.14f, ry + .20f, .54f});
  {
    MB lr(&b.o.lit[LT_RED]);
    lr.st = S(0xffb418, M_GLOW, .2f, 1.f);
    lr.bbox({-.06f, ry + .07f, -.55f}, {.16f, ry + .21f, -.21f});
  }
  {
    MB lb(&b.o.lit[LT_BLUE]);
    lb.st = S(0xfff0a0, M_GLOW, .2f, 1.f);
    lb.bbox({-.06f, ry + .07f, .21f}, {.16f, ry + .21f, .55f});
  }
}

}  // namespace veh_ext_airtug
