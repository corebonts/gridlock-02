// ============================================================================
//  Extension Vehicle: Yellow Cab '87 (VK_OLDCAB)
//
//  One of the last square full-size cabs still on a medallion: upright grille
//  between paired sealed-beam lamps, chrome bumpers, a checker band along the
//  doors, sun-bleached yellow and a partition behind the driver.
// ============================================================================

namespace veh_ext_oldcab {

inline vec4 tChecker;

inline VehSpec spec() {
  return {"Yellow Cab '87", VC_CAR, {2.69f, .64f, .98f}, .82f, .34f, .22f, 1.56f, -1.42f, .80f,
          1810, 127, 43, .95f, .86f, .60f, .55f, 0, 5, {.10f, .63f, -.39f}, {.25f, 0, -1.56f}, 4200};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "oldcab";
  m.audioBase = AUDIO_CAB;
  m.feelPreset = FEEL_CAB;
  m.hullPreset = HULL_SEDAN;
  m.paintMode = PAINT_FIXED;
  m.fixedColors[0] = 0xe8a81c;
  m.fixedColors[1] = 0xdc9c22;
  m.fixedColors[2] = 0xf2b21a;
  m.fixedColorCount = 3;
  m.wheels[0] = WPR_COVER;
  m.wheels[1] = WPR_POLICE;
  m.wheelCount = 2;
  m.suspTravel = .28f;
  m.hornPitch = .92f;
  m.cornering = .90f;
  m.isTaxi = m.hasRearDoors = m.hasTrunk = true;
  m.towLabel = "Old Cab Skitch";
  m.spawn.cityWeight = 6.0f;
  m.spawn.hellsWeight = 5.5f;
  m.spawn.njWeight = 0.4f;
  m.spawn.parkedWeight = 0.030f;
  m.spawn.nightMult = 1.3f;
  return m;
}

inline void paintSigns() {
  tChecker = gAtlas.add(384, 24, [](Paint &p) {
    p.all(0xf0e6c8);
    for (int i = 0; i < 32; i++) p.fill(0x141517, i * 12, i & 1 ? 12 : 0, 12, 12);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  CarDef d = CarBuildT::defOf(VK_CAB);
  const VehSpec s = spec();
  d.plan = {{2.69f, 0},    {2.685f, .40f}, {2.665f, .70f}, {2.60f, .855f},  {2.40f, .930f},  {1.56f, .955f},  {.6f, .970f},
            {-.5f, .972f}, {-1.42f, .958f}, {-2.2f, .935f}, {-2.55f, .865f}, {-2.655f, .71f}, {-2.685f, .40f}, {-2.69f, 0}};
  d.sh = {{-2.69f, .945f}, {-2.45f, .965f}, {-1.7f, .970f}, {-.3f, .960f}, {1.0f, .945f}, {1.7f, .925f}, {2.3f, .895f}, {2.69f, .865f}};
  d.ctr = {{-2.69f, .955f}, {-2.5f, .985f}, {-1.75f, 1.010f}, {1.0f, 1.005f}, {1.6f, .985f}, {2.3f, .935f}, {2.55f, .905f}, {2.69f, .865f}};
  d.nose = {{.18f, .12f}, {.25f, .05f}, {.31f, .018f}, {.36f, .004f}, {.50f, 0}, {.535f, .010f}, {.56f, .035f}, {.60f, .042f}, {.80f, .046f}, {.87f, .055f}};
  d.tail = {{.20f, .13f}, {.27f, .055f}, {.33f, .018f}, {.38f, .004f}, {.51f, 0}, {.545f, .010f}, {.572f, .035f}, {.62f, .042f}, {.94f, .060f}};
  d.over = {{-1.79f, .080f}, {-1.54f, .014f}, {.98f, .014f}, {1.12f, .070f}};
  d.axF = s.axF;
  d.axR = s.axR;
  d.wy = s.wheelR;
  d.ra = s.wheelR + .055f;
  d.rs = .035f;
  d.flare = .006f;
  d.A[0] = {.98f, .945f};
  d.A[1] = {.58f, 1.250f};
  d.A[2] = {.27f, 1.385f};
  d.C[0] = {-1.60f, .970f};
  d.C[1] = {-1.40f, 1.280f};
  d.C[2] = {-1.20f, 1.392f};
  d.roofUp = .014f;
  d.crown = .042f;
  d.roofW = .665f;
  d.bulge = .006f;
  d.bowF = .13f;
  d.bowR = .06f;
  d.bowT = .05f;
  d.edge = .036f;
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  const CarDef &c = b.sh.d;
  b.seatF = S(0x2a1c18, M_PLAIN, .50f);
  b.inner = S(0x5c5348, M_PLAIN, .75f);
  b.handleF = b.chrome;
  b.setHelm();

  b.hood(2.50f, 1.13f, c.bowF * .8f);
  b.trunk(-2.48f, -1.74f, c.bowR * .9f, .44f, c.yR + .012f);

  // egg-crate grille, two square lamps a side and the indicator round the corner
  const float w0 = .600f, w1 = .795f, g1 = .44f, l0 = .475f, l1 = b.sh.uOf(2.44f);
  b.fascia(b.o.body, false, 0, b.sh.uOf(2.28f), c.yF + .006f, {{0, g1, w0, w1}, {l0, l1, w0, w1}}, b.paint);
  b.grille(0, g1, w0, w1, 1, 12, b.chrome);
  b.surround(b.o.body, false, 0, g1, w0, w1, .016f, b.chrome, .010f);
  b.headlamp(l0, l1, w0, w1, .085f, {{.555f, .698f, .068f}, {.715f, .698f, .068f}}, .805f, l1);
  b.surround(b.o.body, false, l0, l1, w0, w1, .010f, b.chrome, .006f);

  // three square lamps a side
  const float r0 = .46f, r1 = b.sh.L - b.sh.uOf(-2.50f), v0 = .625f, v1 = .870f, vm = .705f;
  b.fascia(b.o.body, true, .445f, b.sh.L - b.sh.uOf(-2.34f), c.yR + .006f, {{r0, r1, v0, v1}}, b.paint);
  for (int i = 0; i < 3; i++) {
    const float a = lerp(r0, r1, i / 3.f) + (i ? .005f : 0), e = lerp(r0, r1, (i + 1) / 3.f);
    b.taillamp(a, e, vm + .004f, v1, 0, 50);
    b.taillamp(a, e, v0, vm, i == 0 ? 2 : i == 1 ? 0 : 1, 50);
  }
  b.surround(b.o.body, true, r0, r1, v0, v1, .010f, b.chrome, .006f);

  b.bumper(false, .300f, c.yF, 0, 0, 0, b.chrome, .030f);
  b.bumper(true, .310f, c.yR, 0, 0, 0, b.chrome, .030f);
  b.chin(false, .200f, .304f, b.paint);
  b.chin(true, .215f, .314f, b.paint);

  b.side4(CarBuildT::line(.955f, .965f), CarBuildT::line(-.17f, -.19f), CarBuildT::line(-.18f, -.20f),
          CarBuildT::line(-.985f, -1.17f, .3f, .95f, .02f), 2.28f, -2.34f, b.paint);
  b.glasshouse({{{0, .05f, 0}, {2, -.145f, -.200f}, 0}, {{2, -.235f, -.275f}, {1, .15f, 0}, 1}}, .875f, .930f, b.chrome, b.trim);

  b.seats({b.s.seat, {-.84f, .61f, 0}}, .64f);
  b.shelf(-1.16f, .945f, .82f);
  b.cockpit(1.02f, -1.18f, 1.000f, .86f, b.inner);
  b.underside(.200f, 2.45f, -2.48f, .82f);
  b.exhaust(-2.64f, .23f, .44f, .030f);
  b.engineBay(1.05f, 2.42f, .74f, .34f, .90f, 8, 0xa8501c);
  b.boot(-2.44f, -1.62f, .72f, .42f, .94f);
  b.plates(.430f, .735f, VP_TRUNK, .040f);
  b.mirrors(.80f, 1.04f, b.chrome);
  b.antenna({1.35f, .96f, .80f}, .75f, {-.25f, 1, .05f});
  if (b.hi) {  // partition
    MB m(&b.o.body);
    m.st = S(0x3a3c3e, M_METAL, .5f, 0, .4f);
    for (float z : {-.68f, 0.f, .68f}) m.cyl({-.36f, .5f, z}, {-.38f, 1.36f, z * .9f}, .012f, .012f, 6);
    m.cyl({-.36f, .97f, -.74f}, {-.36f, .97f, .74f}, .012f, .012f, 6);
    MB g(&b.o.pane[VP_GLASS_L]);
    g.st = b.pane;
    g.quad({-.37f, .99f, -.70f}, {-.37f, .99f, .70f}, {-.385f, 1.36f, .60f}, {-.385f, 1.36f, -.60f});
  }

  // rubbing strip, checker band, door signs
  b.doorStrips(.480f, .036f, .955f, -.17f, -.18f, -.985f, b.trim);
  b.moulding(b.o.body, .99f, 1.14f, .480f, .036f, .014f, b.trim);
  for (int q : {1, -1}) {
    auto &front = b.o.part[q > 0 ? VP_DOOR_FR : VP_DOOR_FL], &rear = b.o.part[q > 0 ? VP_DOOR_RR : VP_DOOR_RL];
    b.decal(front, b.sh.uOf(.390f), .752f, 1.06f, .050f, tChecker, q);
    b.decal(rear, b.sh.uOf(-.625f), .752f, .80f, .050f, tChecker, q);
    b.decal(front, b.sh.uOf(.420f), .612f, .46f, .200f, CarSigns::cabDoor, q);
    if (b.hi) b.decal(rear, b.sh.uOf(-.500f), .630f, .24f, .112f, CarSigns::cabMedal, q);
  }
  {  // roof lamp with the medallion number, lit while he is free
    const vec3 p = b.sh.roof(.16f, 0);
    MB m(&b.o.body), l(&b.o.lit[LT_ROOF]);
    m.st = b.trim;
    m.box(p + vec3{0, .010f, 0}, {.075f, .018f, .23f});
    m.st = S(0xf4f0e0, M_PLAIN, .4f);
    m.roundBox(p + vec3{0, .092f, 0}, {.055f, .066f, .20f}, .02f);
    for (int q : {1, -1}) {
      const mat4 turn = mQuat(qbasis({0, 0, (float)-q}, {0, 1, 0}));
      CarBuildT::flag(m, mTrans(p + vec3{q * .061f, .092f, 0}) * turn, .34f, .100f, CarSigns::cabRoof[0], .02f);
      CarBuildT::flag(l, mTrans(p + vec3{q * .066f, .092f, 0}) * turn, .34f, .100f, CarSigns::cabRoof[0], .32f);
    }
  }
}

}  // namespace veh_ext_oldcab
