// ============================================================================
//  Extension Vehicle: Con-Power Bucket Truck (VK_BUCKET_TRUCK)
//
//  Fall 2002 NYC street utility cherry-picker truck: safety-orange commercial
//  cab-over chassis + steel service utility bed with recessed side tool
//  lockers, pedestal turret, 2-stage folded articulated fiberglass aerial
//  boom resting on an overhead cab boom cradle, white insulated work bucket,
//  rear safety cones, and toggleable amber roof strobe bar.
// ============================================================================

namespace veh_ext_bucket_truck {

inline vec4 tSide, tRear, tCab;

inline VehSpec spec() {
  return {
      "Con-Power Bucket Truck",
      VC_CAR,
      {3.75f, 1.52f, 1.12f},  // half: length, height, width (7.50m x 2.24m)
      1.62f,                  // cy
      .46f,                   // wheelR
      .28f,                   // wheelW
      2.40f,                  // axF
      -2.20f,                 // axR
      .95f,                   // track
      5600,                   // mass (kg)
      190,                    // power (kW)
      35,                     // vmax (m/s)
      .88f,                   // grip
      .80f,                   // brake
      .52f,                   // steer
      .98f,                   // cgY
      0.0f,                   // RWD commercial utility chassis
      2,                      // seats
      {2.35f, 1.48f, -.52f},  // seat (inside cab-over truck cab)
      {2.35f, 0, -1.78f},     // door
      48000                   // value ($)
  };
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "bucket_truck";
  m.audioBase = AUDIO_TRUCK;
  m.feelPreset = FEEL_TRUCK;
  m.hullPreset = HULL_TRUCK;
  m.paintMode = PAINT_FIXED;
  m.isService = true;
  m.fixedColors[0] = 0xe86414;  // NYC Con-Power utility safety orange
  m.fixedColorCount = 1;
  m.wheels[0] = WPR_TRUCK;
  m.wheelCount = 1;
  m.suspTravel = 0.28f;
  m.hornPitch = 0.72f;
  m.cornering = 0.78f;
  m.hasSiren = true;  // Toggles amber work-zone roof strobe bar!
  m.isBeacon = true;
  m.isHeavy = true;
  m.isTall = true;
  m.hasRearDoors = false;
  m.hasHood = false;
  m.hasTrunk = false;
  m.hasBackBeep = true;
  m.towLabel = "Utility Truck Skitch";
  m.spawn.cityWeight = 1.3f;
  m.spawn.hellsWeight = 2.0f;
  m.spawn.njWeight = 1.8f;
  m.spawn.parkedWeight = 0.018f;
  m.spawn.allowBridge = true;
  m.spawn.allowEastRiverDr = false;
  m.spawn.nightMult = 0.85f;
  return m;
}

inline void paintSigns() {
  auto &A = gAtlas;
  tSide = A.add(640, 160, [](Paint &p) {
    p.all(0xf0f2f4);
    p.fill(0x16387a, 0, 0, 640, 24);
    p.fill(0xe86414, 0, 24, 640, 14);
    // Yellow/black high-voltage diamond badge on left
    p.fill(0xf2b418, 22, 54, 78, 78);
    p.frame(0x16387a, 4, 2);
    p.text("HV", F_IMPACT, 44, 61, 93, 0x16181c, 68);
    p.text("CON-POWER", F_IMPACT, 64, 372, 118, 0x16387a, 490);
    p.text("UTILITY OPS  *  HIGH VOLTAGE", F_COND, 28, 372, 62, 0xb3141b, 490);
  });
  tRear = A.add(420, 140, [](Paint &p) {
    p.all(0xf2b418);
    for (int i = 0; i < 14; i += 2) p.fill(0x16181c, i * 30, 0, 30, 34);
    p.fill(0x16181c, 16, 48, 388, 76);
    p.text("CAUTION  *  WORK TRUCK", F_IMPACT, 38, 210, 102, 0xf2b418, 372);
    p.text("STAY BACK 100 FT  *  WIDE TURNS", F_COND, 22, 210, 64, 0xf0f2f4, 372);
  });
  tCab = A.add(240, 96, [](Paint &p) {
    p.all(0xe86414);
    p.fill(0xf0f2f4, 8, 8, 224, 80);
    p.text("UNIT 37-U", F_IMPACT, 44, 120, 48, 0x16387a, 210);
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

  // Note: b.paint uses M_CARPAINT with 0xffffff so it cleanly takes fixedColors[0] (0xe86414) without double-tinting.
  const Finish bodyPaint = b.paint;
  const Finish steel = S(0x22252a, M_METAL, .54f, 0, .44f);
  const Finish deck = S(0x30343a, M_METAL, .62f, 0, .35f);
  const Finish chrome = S(0xd2d6da, M_METAL, .18f, 0, .92f);
  const Finish navy = S(0x16387a, M_PAINT, .36f);
  const Finish fgWhite = S(0xf0f0ec, M_PLAIN, .30f);
  const Finish coneOrg = S(0xf05814, M_PLAIN, .42f);
  const Finish amberOff = S(0xd88814, M_PLAIN, .16f);

  MB m(&b.o.body);

  // --------------------------------------------------------------------------
  //  2. Steel Utility Service Body with Side Tool Lockers & Wheel-Arch Cutout
  // --------------------------------------------------------------------------
  // Flat walk-in utility deck floor between side locker banks
  m.st = deck;
  m.bbox({-3.64f, .92f, -.66f}, {1.10f, 1.04f, .66f});
  m.bbox({-3.66f, 1.04f, -.66f}, {-3.56f, 1.40f, .66f});  // rear tailgate lip

  // Left & right side locker cabinets (split around rear wheel well x = -2.20 +/- 0.56)
  for (float s : {-1.f, 1.f}) {
    const float z0 = s < 0 ? -1.08f : .64f;
    const float z1 = s < 0 ? -.64f : 1.08f;
    const float zOut = s * 1.08f;
    m.st = bodyPaint;
    // Upper continuous locker cabinet rail above wheel arch
    m.bbox({-3.64f, 1.10f, z0}, {1.10f, 1.88f, z1});
    // Forward lower tool compartment (ahead of rear tires)
    m.bbox({-1.62f, .62f, z0}, {1.10f, 1.12f, z1});
    // Rear lower tool compartment (behind rear tires)
    m.bbox({-3.64f, .62f, z0}, {-2.78f, 1.12f, z1});

    // Dark wheel-well eyebrow trim & brushed-chrome top rail on locker cabinets
    m.st = steel;
    m.bbox({-2.78f, 1.04f, zOut - .015f}, {-1.62f, 1.12f, zOut + .015f});
    m.st = chrome;
    m.bbox({-3.64f, 1.88f, z0 + .02f}, {1.10f, 1.92f, z1 - .02f});

    // Recessed side tool-locker door outlines & chrome T-handles
    if (b.hi) {
      for (float lx : {-3.20f, -1.16f, -.26f, .64f}) {
        const float lw = lx < -2.f ? .34f : .38f;
        m.st = steel;
        m.bbox({lx - lw, 1.16f, zOut - .010f}, {lx + lw, 1.78f, zOut + .010f});
        m.st = bodyPaint;
        m.bbox({lx - lw + .02f, 1.18f, zOut - .012f}, {lx + lw - .02f, 1.76f, zOut + .012f});
        m.st = chrome;
        m.bbox({lx - .05f, 1.46f, zOut - .020f}, {lx + .05f, 1.50f, zOut + .020f});
      }
      // Over-wheel horizontal compartment
      m.st = steel;
      m.bbox({-2.66f, 1.24f, zOut - .010f}, {-1.74f, 1.78f, zOut + .010f});
      m.st = bodyPaint;
      m.bbox({-2.64f, 1.26f, zOut - .012f}, {-1.76f, 1.76f, zOut + .012f});
      m.st = chrome;
      m.bbox({-2.25f, 1.48f, zOut - .020f}, {-2.15f, 1.52f, zOut + .020f});
    }

    // Reflective CON-POWER sign board mounted cleanly on the upper side bulkhead
    const float sx0 = -1.56f, sx1 = .98f, sy0 = 1.28f, sy1 = 1.76f;
    m.st = S(0xffffff, M_SIGN, .30f);
    if (s > 0)
      m.quadUV({sx0, sy0, zOut + .018f}, {sx1, sy0, zOut + .018f}, {sx1, sy1, zOut + .018f}, {sx0, sy1, zOut + .018f}, tSide);
    else
      m.quadUV({sx1, sy0, zOut - .018f}, {sx0, sy0, zOut - .018f}, {sx0, sy1, zOut - .018f}, {sx1, sy1, zOut - .018f}, tSide);
  }

  // Front bulkhead behind cab + steel overhead cab boom-cradle gantry
  m.st = bodyPaint;
  m.bbox({.96f, 1.04f, -1.04f}, {1.10f, 1.90f, 1.04f});
  m.st = steel;
  // Vertical gantry posts rising behind cab & overhead crossbar cradle
  for (float s : {-.72f, .72f}) {
    m.cyl({1.08f, 1.88f, s}, {1.44f, 2.66f, s * .62f}, .042f, .042f, 8);
    m.cyl({.56f, 1.88f, s}, {1.44f, 2.66f, s * .62f}, .032f, .032f, 6);
  }
  m.bbox({1.36f, 2.62f, -.52f}, {1.54f, 2.72f, .52f});
  // V-cradle pads holding the upper fiberglass boom over the cab
  for (float s : {-.18f, .18f}) m.bbox({1.38f, 2.70f, s - .03f}, {1.52f, 2.86f, s + .03f});

  // --------------------------------------------------------------------------
  //  3. Hydraulic Pedestal Turret, 2-Stage Articulated Boom & Fiberglass Bucket
  // --------------------------------------------------------------------------
  // Heavy central turret pedestal & rotating slew ring
  m.st = steel;
  m.cyl({-.20f, 1.04f, 0}, {-.20f, 1.24f, 0}, .40f, .38f, 14);
  m.st = navy;
  m.cyl({-.20f, 1.24f, 0}, {-.20f, 1.94f, 0}, .30f, .24f, 12);
  m.st = steel;
  m.roundBox({-.20f, 2.02f, 0}, {.22f, .14f, .22f}, .03f);  // turret pivot clevis

  // Rear boom support stanchion on utility deck
  m.bbox({-2.86f, 1.04f, -.14f}, {-2.70f, 2.50f, .14f});
  m.bbox({-2.92f, 2.48f, -.22f}, {-2.64f, 2.58f, .22f});

  // Stage 1: Lower steel boom arm (angles aft & upward from turret to rear articulated elbow)
  const vec3 pTurret{-.20f, 2.04f, 0};
  const vec3 pElbow{-2.82f, 2.66f, 0};
  m.st = navy;
  m.cyl(pTurret, pElbow, .135f, .120f, 10);
  // Hydraulic lift cylinder ram beneath lower boom
  m.st = steel;
  m.cyl({-.52f, 1.48f, 0}, {-1.42f, 2.02f, 0}, .058f, .058f, 8);
  m.st = chrome;
  m.cyl({-1.42f, 2.02f, 0}, {-1.92f, 2.34f, 0}, .034f, .034f, 8);
  // Articulated knuckle joint housing
  m.st = steel;
  m.roundBox(pElbow + vec3{0, .06f, 0}, {.18f, .16f, .18f}, .04f);

  // Stage 2: Upper white insulated fiberglass boom arm (folds forward snugly onto cab cradle!)
  const vec3 pTip{2.16f, 2.84f, 0};
  m.st = fgWhite;
  m.cyl(pElbow + vec3{.04f, .14f, 0}, pTip, .112f, .102f, 10);
  m.st = navy;
  m.cyl({1.76f, 2.83f, 0}, {1.98f, 2.84f, 0}, .118f, .118f, 10);  // collar band

  // White insulated fiberglass aerial work bucket nested cleanly at the rear knuckle
  const vec3 bCtr{-3.18f, 2.20f, .24f};
  m.st = steel;
  m.cyl(pElbow, {-3.10f, 2.38f, .12f}, .055f, .055f, 8);  // bucket mounting yoke
  m.st = fgWhite;
  m.roundBox(bCtr, {.34f, .44f, .36f}, .05f);             // outer fiberglass basket
  m.st = steel;
  m.bbox(bCtr + vec3{-.28f, .38f, -.30f}, bCtr + vec3{.28f, .45f, .30f});  // dark recessed basket interior top
  m.st = S(0xf2b418, M_PAINT, .35f);
  m.roundBox(bCtr + vec3{0, .44f, 0}, {.36f, .035f, .38f}, .015f);  // high-vis yellow bucket lip rail

  // --------------------------------------------------------------------------
  //  4. Rear Work-Zone Deck Props (Traffic Cones, Cable Reel, Hazard Sign)
  // --------------------------------------------------------------------------
  if (b.hi) {
    // Stacked safety cones on left rear locker top
    for (int i = 0; i < 3; i++) {
      float cy_ = 1.92f + i * .07f;
      m.st = coneOrg;
      m.cyl({-3.36f, cy_, -.86f}, {-3.36f, cy_ + .34f, -.86f}, .11f, .022f, 8);
      if (i == 0) {
        m.st = steel;
        m.bbox({-3.49f, 1.92f, -.99f}, {-3.23f, 1.95f, -.73f});
      }
    }
    // Utility cable spool on right rear deck
    m.st = S(0x8a6a42, M_WOOD, .88f, 0, .6f);
    m.cyl({-3.16f, 1.40f, -.44f}, {-3.16f, 1.40f, -.14f}, .32f, .32f, 12);
    m.st = steel;
    m.cyl({-3.16f, 1.40f, -.40f}, {-3.16f, 1.40f, -.18f}, .24f, .24f, 10);
  }

  // Rear CAUTION chevron sign on tailgate & UNIT 37-U sign on cab brow
  m.st = S(0xffffff, M_SIGN, .32f);
  m.quadUV({-3.672f, 1.06f, -.62f}, {-3.672f, 1.06f, .62f}, {-3.672f, 1.42f, .62f}, {-3.672f, 1.42f, -.62f}, tRear);
  m.quadUV({1.46f, 2.60f, .38f}, {1.46f, 2.60f, -.38f}, {1.46f, 2.86f, -.38f}, {1.46f, 2.86f, .38f}, tCab);

  // Rear steel ICC step bumper + DOT reflector strip + brake/tail lamps
  {
    MB rb(&b.o.part[VP_BUMP_R]);
    rb.st = steel;
    rb.bbox({-3.74f, .46f, -1.04f}, {-3.62f, .58f, 1.04f});
    for (float z : {-.54f, .54f}) rb.bbox({-3.72f, .52f, z - .035f}, {-3.62f, .96f, z + .035f});
    rb.st = S(0xc8241c, M_PLAIN, .4f);
    for (int i = -4; i <= 4; i += 2) rb.box({-3.745f, .52f, i * .20f}, {.003f, .03f, .10f});
  }
  {
    MB br(&b.o.lit[LT_BRAKE]);
    br.st = S(0xff2818, M_GLOW, .2f, .95f);
    for (float s : {-1.f, 1.f}) br.bbox({-3.68f, .76f, s * .84f - .12f}, {-3.63f, .92f, s * .84f + .12f});
  }
  b.o.plateOn[1] = -1;
  b.o.plate[0] = b.on(0, .63f, .024f);
  b.o.tail = {-3.68f, .86f, .85f};

  // --------------------------------------------------------------------------
  //  5. Amber Work-Zone Cab Roof Strobe Bar (wired to LT_RED / LT_BLUE!)
  // --------------------------------------------------------------------------
  m.st = steel;
  m.bbox({2.20f, 2.40f, -.68f}, {2.48f, 2.46f, .68f});
  for (float s : {-1.f, 1.f}) {
    m.st = amberOff;
    m.roundBox({2.34f, 2.53f, s * .42f}, {.11f, .065f, .20f}, .02f);
    MB lg(&b.o.lit[s < 0 ? LT_RED : LT_BLUE]);
    lg.st = S(s < 0 ? 0xffaa14 : 0xffe066, M_GLOW, .25f, .95f);
    lg.roundBox({2.34f, 2.53f, s * .42f}, {.115f, .070f, .205f}, .02f);
    // Rear amber work flashers on upper utility locker corners
    lg.roundBox({-3.65f, 1.80f, s * .86f}, {.025f, .055f, .095f}, .012f);
  }
}

}  // namespace veh_ext_bucket_truck
