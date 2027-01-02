// ============================================================================
//  Extension Vehicle: Briarwood Estate (VK_WAGON)
//
//  Fall 2002 NYC/NJ classic 1990s full-size 4-door family station wagon:
//  sedan ride height with an extended long-roof 3-window greenhouse, warm
//  woodgrain side panels framed in brushed chrome, roof luggage rack with
//  crossbars, and full-height rear tailgate with wiper.
// ============================================================================

namespace veh_ext_wagon {

inline vec4 tBadge;

inline VehSpec spec() {
  return {
      "Briarwood Estate",
      VC_CAR,
      {2.66f, .66f, .97f},   // half: length, height, width (5.32m x 1.94m)
      .84f,                  // cy
      .33f,                  // wheelR
      .22f,                  // wheelW
      1.56f,                 // axF
      -1.44f,                // axR
      .80f,                  // track
      1840,                  // mass (kg)
      155,                   // power (kW)
      48,                    // vmax (m/s)
      .98f,                  // grip
      .90f,                  // brake
      .58f,                  // steer
      .55f,                  // cgY
      0.0f,                  // RWD plush family cruiser
      6,                     // seats
      {.10f, .62f, -.38f},   // seat
      {.25f, 0, -1.55f},     // door
      15500                  // value ($)
  };
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "wagon";
  m.audioBase = AUDIO_SEDAN;
  m.feelPreset = FEEL_SEDAN;
  m.hullPreset = HULL_SUV;
  m.paintMode = PAINT_CIVIL;
  m.wheels[0] = WPR_COVER;
  m.wheels[1] = WPR_LIMO;
  m.wheelCount = 2;
  m.suspTravel = 0.25f;
  m.hornPitch = 0.92f;
  m.cornering = 0.92f;
  m.hasSiren = false;
  m.isHeavy = false;
  m.isTall = false;
  m.hasRearDoors = true;
  m.hasHood = true;
  m.hasTrunk = true;
  m.hasBackBeep = false;
  m.towLabel = "Wagon Skitch";
  m.spawn.cityWeight = 4.0f;
  m.spawn.hellsWeight = 4.5f;
  m.spawn.njWeight = 8.0f;
  m.spawn.parkedWeight = 0.12f;
  m.spawn.allowBridge = true;
  m.spawn.allowEastRiverDr = true;
  m.spawn.nightMult = 0.9f;
  return m;
}

inline void paintSigns() {
  auto &A = gAtlas;
  tBadge = A.add(256, 64, [](Paint &p) {
    p.all(0x3a2412);
    p.frame(0xd4d8dc, 3, 2);
    p.text("BRIARWOOD", F_COPPER, 34, 128, 32, 0xeae6dc, 236);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  CarDef d = CarBuildT::defOf(VK_SEDAN);
  const VehSpec s = spec();
  d.axF = s.axF;
  d.axR = s.axR;
  d.wy = s.wheelR;
  d.ra = s.wheelR + .055f;

  // Slightly fuller tail beltline & extended long-roof wagon greenhouse
  d.sh = {{-2.64f, .945f}, {-2.45f, .965f}, {-1.7f, .975f}, {0, .945f}, {1.0f, .91f},
          {1.7f, .835f},   {2.1f, .760f},   {2.35f, .728f}, {2.64f, .715f}};
  d.over = {{-2.64f, .016f}, {1.08f, .014f}, {1.22f, .070f}};
  d.overR = .016f;
  d.C[0] = {-2.48f, .960f};
  d.C[1] = {-2.38f, 1.295f};
  d.C[2] = {-2.16f, 1.400f};
  d.roofUp = .028f;
  d.crown = .052f;
  d.roofW = .655f;
  d.bowR = .055f;
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  const CarDef &c = b.sh.d;
  b.seatF = S(0x827462, M_CLOTH, .85f);
  b.inner = S(0x90826e, M_CLOTH, .90f);
  b.handleF = b.chrome;
  b.setHelm();

  // Hood & classic chrome-accented front fascia
  b.hood(2.40f, 1.24f, c.bowF * .8f);
  const float w0 = .578f, w1 = .652f, l0 = .36f, l1 = b.sh.uOf(2.30f);
  b.fascia(b.o.body, false, 0, b.sh.uOf(2.22f), c.yF + .006f, {{0, .27f, w0 + .004f, w1 - .004f}, {l0, l1, w0, w1}}, b.paint);
  b.grille(0, .27f, w0 + .004f, w1 - .004f, 1, 8, b.chrome);
  b.surround(b.o.body, false, 0, .27f, w0 + .004f, w1 - .004f, .014f, b.chrome);
  b.headlamp(l0, l1, w0, w1, .085f, {{.45f, .615f, .040f}, {.57f, .615f, .040f}}, b.sh.uOf(2.44f), l1);

  // Tall rear corner wagon taillamps flanking the tailgate
  const float r0 = .58f, r1 = b.sh.L - b.sh.uOf(-2.34f), v0 = .625f, v1 = .885f;
  b.fascia(b.o.body, true, .56f, b.sh.L - b.sh.uOf(-2.26f), c.yR + .006f, {{r0, r1, v0, v1}}, b.paint);
  b.taillamp(r0, r1, .72f, v1, 0, 40);
  b.taillamp(r0, r1, .67f, .715f, 1, 0);
  b.taillamp(r0, r1, v0, .665f, 2, 0);

  // Chrome-topped bumpers
  b.bumper(false, .255f, c.yF, .56f, .275f, .36f, b.paint);
  b.bumper(true, .27f, c.yR, 0, 0, 0, b.paint);
  b.chin(false, .185f, .259f, b.trim);
  b.chin(true, .205f, .274f, b.trim);
  b.bumperStrip(false, .462f, .036f, .010f, b.chrome);
  b.bumperStrip(true, .478f, .036f, .010f, b.chrome);

  // 4-door wagon flanks & 3-window greenhouse (front door, rear door, cargo quarter glass)
  b.side4(CarBuildT::line(1.03f, 1.045f), CarBuildT::line(-.12f, -.15f), CarBuildT::line(-.13f, -.16f),
          CarBuildT::line(-.985f, -1.16f, .3f, .95f, .03f), 2.22f, -2.26f, b.paint);
  b.glasshouse({{{0, .055f, 0}, {2, -.105f, -.175f}, 0},
                {{2, -.195f, -.245f}, {2, -1.12f, -1.10f}, 1},
                {{2, -1.20f, -1.18f}, {1, .16f, 0}, -1}},
               .865f, .925f, b.chrome, b.trim, false);
  b.tailgate(.56f, c.yR + .012f, .06f);

  // Interior, rear cargo bay, mechanicals
  b.seats({b.s.seat, {-.82f, .60f, 0}}, .62f);
  b.cockpit(1.12f, -2.42f, .965f, .84f, b.inner);
  if (b.hi) {
    MB m(&b.o.body);
    m.st = S(0x564c40, M_CLOTH, .95f);
    m.bbox({-2.40f, .44f, -.76f}, {-1.12f, .48f, .76f});  // carpeted wagon cargo floor
    m.bbox({-1.16f, .44f, -.76f}, {-1.12f, .86f, .76f});  // rear seatback divider
  }
  b.underside(.20f, 2.40f, -2.45f, .80f);
  b.exhaust(-2.60f, .23f, .42f, .030f);
  b.engineBay(1.16f, 2.32f, .72f, .34f, .82f, 6, 0x8a8c90);
  b.plates(.44f, .74f, VP_TRUNK);
  b.mirrors(.90f, 1.005f, b.chrome);
  b.antenna({1.22f, .92f, .82f}, .62f, {-.28f, 1, 0});

  // Classic 90s woodgrain side panels (M_WOOD) framed by brushed-chrome trim rails!
  // Applied via doorStrips + moulding so the wood panels swing cleanly with all 4 doors.
  const Finish wood = S(0x744622, M_WOOD, .82f, 0, .65f);
  const Finish rail = S(0xd4d8dc, M_METAL, .18f, 0, .92f);
  b.doorStrips(.625f, .340f, 1.03f, -.12f, -.13f, -.985f, wood);
  b.doorStrips(.800f, .024f, 1.03f, -.12f, -.13f, -.985f, rail);
  b.doorStrips(.450f, .024f, 1.03f, -.12f, -.13f, -.985f, rail);
  // Front & rear quarter woodie inlays (behind front wheel arch and aft of rear wheel arch)
  b.moulding(b.o.body, 1.055f, 1.16f, .625f, .340f, .010f, wood);
  b.moulding(b.o.body, 1.055f, 1.16f, .800f, .024f, .014f, rail);
  b.moulding(b.o.body, 1.055f, 1.16f, .450f, .024f, .014f, rail);
  b.moulding(b.o.body, -2.20f, -1.84f, .640f, .330f, .010f, wood);
  b.moulding(b.o.body, -2.20f, -1.84f, .810f, .024f, .014f, rail);
  b.moulding(b.o.body, -2.20f, -1.84f, .470f, .024f, .014f, rail);
  // Subtle woodgrain inlay strip across the rear tailgate + badge + rear wiper
  {
    MB g(&b.o.part[VP_TRUNK]);
    g.st = wood;
    g.bbox({-2.634f, .625f, -.44f}, {-2.580f, .845f, .44f});
    g.st = rail;
    g.bbox({-2.638f, .840f, -.45f}, {-2.578f, .862f, .45f});
    g.bbox({-2.638f, .610f, -.45f}, {-2.578f, .632f, .45f});
    if (b.hi) {
      CarBuildT::flag(b.o.part[VP_TRUNK], b.on(b.sh.L - .28f, .895f, .008f), .28f, .054f, tBadge);
      vec3 p = b.sh.screen(true, .05f, .03f), q_ = b.sh.screen(true, .52f, .15f);
      g.st = b.rubber;
      g.cyl(p + vec3{-.022f, .01f, 0}, q_ + vec3{-.018f, .01f, 0}, .006f, .006f, 6);
    }
  }

  // Rooftop luggage rack (longitudinal rails + twin crossbars)
  MB rk(&b.o.body);
  if (!b.hi) {
    rk.st = b.trim;
    for (float q_ : {-1.f, 1.f}) {
      vec3 a_ = b.sh.roof(.16f, q_ * .84f), e_ = b.sh.roof(.92f, q_ * .84f);
      rk.box((a_ + e_) * .5f + vec3{0, .048f, 0}, {(a_.x - e_.x) * .5f, .014f, .014f});
    }
  } else {
    rk.st = b.chrome;
    for (float q_ : {-1.f, 1.f}) {
      std::vector<vec3> r;
      for (int i = 0; i <= 6; i++) {
        vec3 p = b.sh.roof(.14f + i * .13f, q_ * .84f);
        p.y += (i == 0 || i == 6) ? .0f : .052f;
        r.push_back(p);
      }
      rk.tube(r, .013f, 6);
    }
    rk.st = b.trim;
    for (float a_ : {.36f, .72f}) {
      vec3 p = b.sh.roof(a_, .84f), m_ = b.sh.roof(a_, 0);
      rk.bbox({p.x - .022f, m_.y + .024f, -p.z}, {p.x + .022f, m_.y + .044f, p.z});
    }
  }
}

}  // namespace veh_ext_wagon
