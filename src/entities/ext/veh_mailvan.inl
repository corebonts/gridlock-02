// ============================================================================
//  Extension Vehicle: Metro Post Van (VK_MAILVAN)
//
//  Fall 2002 NYC postal delivery van: crisp postal white Workhorse body with
//  navy & crimson horizontal belt stripes, curved METRO POST * U.S. MAIL
//  side liveries, rear FREQUENT STOPS warning sign, roof unit ID, rooftop
//  cargo vent, rubber step bumper, and rear amber caution beacon.
// ============================================================================

namespace veh_ext_mailvan {

inline vec4 tSide, tRear, tRoof;

inline VehSpec spec() {
  return {
      "Metro Post Van",
      VC_CAR,
      {2.74f, 1.00f, 1.00f},  // half: length, height, width (5.48m x 2.00m)
      1.20f,                  // cy
      .36f,                   // wheelR
      .22f,                   // wheelW
      1.74f,                  // axF
      -1.62f,                 // axR
      .84f,                   // track
      2450,                   // mass (kg)
      135,                    // power (kW)
      41,                     // vmax (m/s)
      .92f,                   // grip
      .85f,                   // brake
      .58f,                   // steer
      .78f,                   // cgY
      0.0f,                   // RWD delivery van
      2,                      // seats
      {1.05f, .92f, -.42f},   // seat
      {1.20f, 0, -1.65f},     // door
      21000                   // value ($)
  };
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "mailvan";
  m.audioBase = AUDIO_VAN;
  m.feelPreset = FEEL_VAN;
  m.hullPreset = HULL_VAN;
  m.paintMode = PAINT_FIXED;
  m.isService = true;
  m.fixedColors[0] = 0xf2f2ee;  // Crisp NYC postal white
  m.fixedColorCount = 1;
  m.wheels[0] = WPR_POLICE;
  m.wheels[1] = WPR_COVER;
  m.wheelCount = 2;
  m.suspTravel = 0.26f;
  m.hornPitch = 0.94f;
  m.cornering = 0.90f;
  m.hasSiren = false;
  m.isHeavy = false;
  m.isTall = true;
  m.hasRearDoors = false;
  m.hasHood = true;
  m.hasTrunk = true;
  m.hasBackBeep = true;
  m.towLabel = "Mail Van Skitch";
  m.spawn.cityWeight = 2.6f;
  m.spawn.hellsWeight = 2.4f;
  m.spawn.njWeight = 3.0f;
  m.spawn.parkedWeight = 0.045f;
  m.spawn.allowBridge = true;
  m.spawn.allowEastRiverDr = true;
  m.spawn.nightMult = 0.35f;  // Primarily daytime postal rounds
  return m;
}

inline void paintSigns() {
  auto &A = gAtlas;
  tSide = A.add(640, 200, [](Paint &p) {
    p.all(0xf2f2ee);
    // Classic NYC postal navy & crimson horizontal speed stripes
    p.fill(0x16387a, 0, 26, 640, 34);
    p.fill(0xb3141b, 0, 12, 640, 14);
    // Stylized postal wing/envelope emblem on left
    p.fill(0x16387a, 24, 78, 92, 92);
    p.fill(0xf2f2ee, 34, 92, 72, 14);
    p.fill(0xf2f2ee, 34, 114, 58, 12);
    p.fill(0xb3141b, 34, 134, 72, 18);
    p.text("METRO POST", F_IMPACT, 64, 378, 146, 0x16387a, 470);
    p.text("U.S. MAIL  *  EXPRESS DELIVERY", F_COND, 30, 378, 92, 0xb3141b, 470);
  });
  tRear = A.add(420, 120, [](Paint &p) {
    p.all(0xf2f2ee);
    p.fill(0x16387a, 0, 0, 420, 24);
    p.fill(0xb3141b, 0, 24, 420, 10);
    p.text("U.S. MAIL", F_IMPACT, 48, 210, 88, 0x16387a, 380);
    p.text("CAUTION  *  FREQUENT STOPS", F_COND, 24, 210, 48, 0xb3141b, 390);
  });
  tRoof = A.add(260, 110, [](Paint &p) {
    p.all(0xf2f2ee);
    p.text("MP-204", F_COND, 74, 130, 56, 0x16387a, 240);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  CarDef d = CarBuildT::defOf(VK_VAN);
  const VehSpec s = spec();
  d.axF = s.axF;
  d.axR = s.axR;
  d.wy = s.wheelR;
  d.ra = s.wheelR + .06f;
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  // 1. Build the proven panel van body, doors, windscreen, interior, shelves & lights.
  b.van();

  const Finish navy = S(0x16387a, M_PAINT, .34f);
  const Finish crimson = S(0xb3141b, M_PAINT, .34f);
  const Finish rubber = S(0x1c1e22, M_RUBBER, .88f);
  const Finish dark = S(0x22252a, M_METAL, .50f, 0, .42f);
  const Finish amber = S(0xffaa18, M_GLOW, .35f, .78f);

  // 2. Curved skin-conforming METRO POST side liveries on both upper flanks
  for (int lr : {1, -1}) b.sheetSign(b.o.body, -2.36f, .24f, .10f, .86f, tSide, lr);

  // 3. Wrap-around lower postal belt stripes along cargo sides and front cab doors
  b.moulding(b.o.body, -2.54f, .34f, .94f, .090f, .009f, navy);
  b.moulding(b.o.body, -2.54f, .34f, 1.005f, .032f, .009f, crimson);
  b.doorStrips(.94f, .090f, 1.56f, .42f, 0, 0, navy);
  b.doorStrips(1.005f, .032f, 1.56f, .42f, 0, 0, crimson);

  // 4. Rear door warning sign (above license plate, below twin rear windows) on VP_TRUNK
  if (b.hi) {
    CarBuildT::flag(b.o.part[VP_TRUNK], b.on(b.sh.L, 1.01f, .012f), 1.32f, .30f, tRear);
  }

  // 5. Roof ID stencil, aerodynamic cargo vent scoop, rear caution beacon & step bumper
  MB m(&b.o.body);
  const float ry = b.sh.roof(.55f, 0).y;
  // Roof unit stencil (+y outward normal)
  m.st = S(0xffffff, M_SIGN, .32f);
  m.quadUV({-1.55f, ry + .008f, .48f}, {-.25f, ry + .008f, .48f}, {-.25f, ry + .008f, -.48f}, {-1.55f, ry + .008f, -.48f}, tRoof);

  // Rooftop cargo ventilation scoop & front roof rack bars
  m.st = S(0xd8dcd8, M_METAL, .40f, 0, .55f);
  m.roundBox({.32f, ry + .055f, 0}, {.22f, .055f, .26f}, .025f);
  m.st = dark;
  m.bbox({.52f, ry + .025f, -.22f}, {.55f, ry + .085f, .22f});

  // Compact rear-roof amber caution beacon housing & glowing lens
  const float by = b.sh.roof(.92f, 0).y;
  m.st = dark;
  m.roundBox({-2.26f, by + .030f, 0}, {.12f, .028f, .16f}, .012f);
  m.st = amber;
  m.cyl({-2.26f, by + .055f, 0}, {-2.26f, by + .155f, 0}, .072f, .062f, 10);

  // Heavy rubberized rear parcel-loading step extension on rear bumper
  {
    MB rb(&b.o.part[VP_BUMP_R]);
    rb.st = rubber;
    rb.roundBox({-2.79f, .46f, 0}, {.09f, .045f, .86f}, .018f);
    rb.st = dark;
    for (float z : {-.56f, .56f}) rb.bbox({-2.76f, .40f, z - .03f}, {-2.68f, .50f, z + .03f});
  }
}

}  // namespace veh_ext_mailvan
