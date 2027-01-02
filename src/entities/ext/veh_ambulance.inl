// ============================================================================
//  Reference Extension Vehicle: Metro EMS Ambulance (VK_AMBULANCE)
//
//  Fall 2002 NYC Type-III box ambulance: white cab nose + boxy rear patient
//  module with crimson/orange emergency stripe, painted METRO EMS decals,
//  flashing red/white roof lightbar, rear step bumper, and siren support.
// ============================================================================

namespace veh_ext_ambulance {

inline vec4 tSide, tRear, tRoof, tStar;

inline VehSpec spec() {
  return {
      "Metro EMS Ambulance",
      VC_CAR,
      {2.95f, 1.18f, 1.06f},  // half: length, height, width
      1.38f,                  // cy: body center height above road
      .38f,                   // wheelR
      .24f,                   // wheelW
      1.86f,                  // axF
      -1.74f,                 // axR
      .88f,                   // track
      3400,                   // mass (kg)
      175,                    // power (kW)
      44,                     // vmax (m/s)
      .94f,                   // grip
      .86f,                   // brake
      .56f,                   // steer
      .86f,                   // cgY
      0.0f,                   // RWD
      3,                      // seats
      {1.15f, .96f, -.42f},   // seat
      {1.30f, 0, -1.70f},     // door
      36000                   // value ($)
  };
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "ambulance";
  m.audioBase = AUDIO_VAN;
  m.feelPreset = FEEL_VAN;
  m.hullPreset = HULL_TRUCK;
  m.paintMode = PAINT_FIXED;
  m.isService = true;
  m.fixedColors[0] = 0xf2f2ee;  // NYC EMS glossy white
  m.fixedColorCount = 1;
  m.wheels[0] = WPR_TRUCK;
  m.wheels[1] = WPR_POLICE;
  m.wheelCount = 2;
  m.suspTravel = 0.27f;
  m.hornPitch = 0.88f;
  m.cornering = 0.88f;
  m.hasSiren = true;
  m.isHeavy = true;
  m.isTall = true;
  m.hasRearDoors = false;
  m.hasHood = true;
  m.hasTrunk = false;
  m.hasBackBeep = true;
  m.towLabel = "Ambulance Skitch";
  m.spawn.cityWeight = 1.8f;
  m.spawn.hellsWeight = 1.7f;
  m.spawn.njWeight = 1.2f;
  m.spawn.parkedWeight = 0.015f;
  m.spawn.allowBridge = true;
  m.spawn.allowEastRiverDr = true;
  m.spawn.nightMult = 1.15f;
  return m;
}

inline void paintSigns() {
  auto &A = gAtlas;
  tSide = A.add(640, 220, [](Paint &p) {
    p.all(0xf2f2ee);
    p.fill(0xd94814, 0, 56, 640, 38);   // classic NYC EMS orange/crimson belt
    p.fill(0xb3141b, 0, 42, 640, 14);
    p.fill(0x16387a, 0, 94, 640, 6);
    p.text("METRO EMS", F_FUTURA, 76, 360, 158, 0xb3141b, 480);
    p.text("EMERGENCY  *  CALL 911", F_HELV, 26, 360, 114, 0x16387a, 460);
    p.text("UNIT 18B", F_COND, 30, 560, 22, 0x202226, 140);
    // Red cross emblem on left
    p.fill(0xb3141b, 42, 112, 28, 84);
    p.fill(0xb3141b, 14, 140, 84, 28);
  });
  tRear = A.add(420, 180, [](Paint &p) {
    p.all(0xf2f2ee);
    p.fill(0xd94814, 0, 18, 420, 32);
    p.fill(0xb3141b, 0, 8, 420, 10);
    p.text("AMBULANCE", F_IMPACT, 66, 210, 128, 0xb3141b, 390);
    p.text("KEEP BACK 200 FT", F_COND, 28, 210, 74, 0x16387a, 380);
  });
  tRoof = A.add(280, 120, [](Paint &p) {
    p.all(0xf2f2ee);
    p.text("EMS 18B", F_COND, 74, 140, 60, 0xb3141b, 260);
  });
  tStar = A.add(128, 128, [](Paint &p) {
    p.all(0xf2f2ee);
    p.fill(0xb3141b, 46, 16, 36, 96);
    p.fill(0xb3141b, 16, 46, 96, 36);
  });
}

// Start from the proven Workhorse van nose/cab geometry and scale slightly for the
// Type-III chassis; the rear box module is added directly on top in buildArt().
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
  // 1. Build the proven van cab, doors, hood, windscreen, bumpers, headlights, interior.
  b.van();

  // 2. Add the wider, taller Type-III ambulance patient module behind the cab (x: -2.92 .. +0.34).
  const Finish white = S(0xf2f2ee, M_CARPAINT, .26f);
  const Finish stripe = S(0xd94814, M_PAINT, .35f);
  const Finish crimson = S(0xb3141b, M_PAINT, .35f);
  const Finish chrome = S(0xd4d8dc, M_METAL, .14f, 0, .95f);
  const Finish dark = S(0x1e2024, M_METAL, .55f, 0, .4f);
  const Finish glass = S(0x162028, M_PANE, .08f);

  MB m(&b.o.body);
  // Main patient box (sits flush over the rear chassis, overhangs slightly wider than cab)
  const float x0 = -2.92f, x1 = 0.34f, y0 = 0.56f, y1 = 2.48f, zW = 1.05f;
  m.st = white;
  m.roundBox({(x0 + x1) * .5f, (y0 + y1) * .5f, 0}, {(x1 - x0) * .5f, (y1 - y0) * .5f, zW}, .05f);

  // Lower aluminum diamond-plate rub rails & rear step bumper
  m.st = chrome;
  m.bbox({x0 - .10f, .44f, -.98f}, {x0 + .02f, .54f, .98f});  // rear step bumper
  for (float s : {-1.f, 1.f}) {
    m.bbox({x0 + .12f, .52f, s * (zW - .01f) - .02f}, {x1 - .06f, .62f, s * (zW - .01f) + .02f});
  }

  // Painted side decals (METRO EMS + red cross + stripe) on both flanks
  const float sx0 = x0 + .14f, sx1 = x1 - .14f, sy0 = 1.02f, sy1 = 2.04f;
  m.st = S(0xffffff, M_SIGN, .30f);
  // Right flank (+z, outward normal +z)
  m.quadUV({sx0, sy0, zW + .006f}, {sx1, sy0, zW + .006f}, {sx1, sy1, zW + .006f}, {sx0, sy1, zW + .006f}, tSide);
  // Left flank (-z, outward normal -z)
  m.quadUV({sx1, sy0, -zW - .006f}, {sx0, sy0, -zW - .006f}, {sx0, sy1, -zW - .006f}, {sx1, sy1, -zW - .006f}, tSide);

  // Rear ambulance graphic + twin dark rear door windows + door seam
  m.quadUV({x0 - .006f, 1.02f, -.88f}, {x0 - .006f, 1.02f, .88f}, {x0 - .006f, 1.72f, .88f}, {x0 - .006f, 1.72f, -.88f}, tRear);
  // Roof unit number (+y outward normal)
  m.quadUV({-1.95f, y1 + .008f, .52f}, {-0.65f, y1 + .008f, .52f}, {-0.65f, y1 + .008f, -.52f}, {-1.95f, y1 + .008f, -.52f}, tRoof);
  // Front box brow cross (above cab roof)
  m.quadUV({x1 + .006f, 2.02f, .24f}, {x1 + .006f, 2.02f, -.24f}, {x1 + .006f, 2.42f, -.24f}, {x1 + .006f, 2.42f, .24f}, tStar);

  // Twin rear windows & vertical door seam
  m.st = dark;
  m.bbox({x0 - .012f, .64f, -.015f}, {x0, 2.32f, .015f});
  m.st = glass;
  for (float s : {-1.f, 1.f}) {
    m.bbox({x0 - .010f, 1.80f, s * .42f - .28f}, {x0 + .005f, 2.24f, s * .42f + .28f});
  }

  // Side compartment latches & crimson belt accents on cab doors
  m.st = dark;
  for (float s : {-1.f, 1.f}) {
    for (float x : {-2.45f, -1.55f, -.55f}) {
      m.bbox({x - .05f, .82f, s * (zW + .004f) - .008f}, {x + .05f, .87f, s * (zW + .004f) + .008f});
    }
  }
  m.st = stripe;
  m.bbox({x0 + .04f, 1.18f, -zW - .003f}, {x0 + .14f, 1.38f, zW + .003f});
  m.st = crimson;
  m.bbox({x0 + .04f, 1.12f, -zW - .003f}, {x0 + .14f, 1.18f, zW + .003f});

  // 3. Emergency roof lightbar on the front brow of the patient module + rear flashers
  const vec3 lb{x1 - .08f, y1 + .06f, 0};
  m.st = dark;
  m.roundBox(lb - vec3{0, .03f, 0}, {.12f, .025f, .78f}, .015f);
  for (float s : {-1.f, 1.f}) {
    m.st = S(0xc61c1c, M_PLAIN, .12f);
    m.roundBox(lb + vec3{0, .035f, s * .50f}, {.10f, .048f, .24f}, .02f);
    // Glow meshes tied to LT_RED / LT_BLUE so VL_SIREN flashes them automatically!
    MB lg(&b.o.lit[s < 0 ? LT_RED : LT_BLUE]);
    lg.st = S(s < 0 ? 0xff2418 : 0xffffff, M_GLOW, .35f, .75f);
    lg.roundBox(lb + vec3{0, .035f, s * .50f}, {.105f, .052f, .245f}, .02f);
    // Rear upper corner flashers
    lg.roundBox({x0 - .015f, y1 - .14f, s * .82f}, {.025f, .065f, .09f}, .015f);
  }
  // Center white strobe pod
  m.st = S(0xf0f2f4, M_PLAIN, .12f);
  m.roundBox(lb + vec3{0, .035f, 0}, {.10f, .045f, .18f}, .02f);

  // Rear brake/tail lamps on the box lower corners
  for (float s : {-1.f, 1.f}) {
    m.st = S(0x881414, M_PLAIN, .18f);
    m.bbox({x0 - .02f, .70f, s * .84f - .09f}, {x0, .92f, s * .84f + .09f});
    MB tb(&b.o.lit[LT_BRAKE]);
    tb.st = S(0xff2014, M_GLOW, .35f, .70f);
    tb.bbox({x0 - .024f, .70f, s * .84f - .09f}, {x0 - .002f, .92f, s * .84f + .09f});
  }
}

}  // namespace veh_ext_ambulance
