// ============================================================================
//  Extension Vehicle: Ashford LE (VK_BOXSEDAN)
//
//  A 1991 front-drive family four-door that is still going in 2002: upright
//  glass, flat hood and deck, one-piece lamps beside a chrome grille, grey
//  plastic bumpers with a bright inlay, and velour inside.
// ============================================================================

namespace veh_ext_boxsedan {

inline vec4 tBadge;

inline VehSpec spec() {
  return {"Ashford LE", VC_CAR, {2.32f, .61f, .86f}, .79f, .305f, .19f, 1.36f, -1.28f, .725f,
          1270, 92, 46, .96f, .88f, .62f, .50f, 1, 5, {.05f, .58f, -.34f}, {.20f, 0, -1.44f}, 2900};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "boxsedan";
  m.audioBase = AUDIO_COMPACT;
  m.feelPreset = FEEL_SEDAN;
  m.hullPreset = HULL_SEDAN;
  m.paintMode = PAINT_FIXED;  // what they sold in 1991, ten winters later
  m.fixedColors[0] = 0x8d8471;
  m.fixedColors[1] = 0x5e2226;
  m.fixedColors[2] = 0x969da2;
  m.fixedColors[3] = 0x2f4658;
  m.fixedColorCount = 4;
  m.wheels[0] = WPR_COVER;
  m.wheels[1] = WPR_POLICE;
  m.wheelCount = 2;
  m.suspTravel = .25f;
  m.hornPitch = 1.08f;
  m.cornering = .92f;
  m.hasRearDoors = m.hasTrunk = true;
  m.towLabel = "Ashford Skitch";
  m.spawn.cityWeight = 6.5f;
  m.spawn.hellsWeight = 9.0f;
  m.spawn.njWeight = 11.0f;
  m.spawn.parkedWeight = 0.18f;
  m.spawn.poshMult = 0.75f;
  return m;
}

inline void paintSigns() {
  tBadge = gAtlas.add(224, 48, [](Paint &p) {
    p.all(0x17191c);
    p.text("ASHFORD LE", F_HELV, 30, 112, 24, 0xd4d8dc, 206);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  CarDef d = CarBuildT::defOf(VK_CAB);
  const VehSpec s = spec();
  d.plan = {{2.32f, 0},    {2.31f, .34f},   {2.27f, .60f},   {2.18f, .745f}, {1.98f, .820f},  {1.34f, .845f}, {.5f, .857f},
            {-.5f, .858f}, {-1.3f, .846f}, {-1.95f, .820f}, {-2.20f, .745f}, {-2.29f, .60f}, {-2.315f, .34f}, {-2.32f, 0}};
  d.sh = {{-2.32f, .925f}, {-2.1f, .940f}, {-1.5f, .945f}, {0, .915f}, {.95f, .885f}, {1.5f, .840f}, {2.0f, .785f}, {2.32f, .750f}};
  d.ctr = {{-2.32f, .935f}, {-2.15f, .965f}, {-1.5f, .985f}, {.95f, .945f}, {1.5f, .905f}, {2.05f, .830f}, {2.32f, .750f}};
  d.nose = {{.16f, .12f}, {.24f, .045f}, {.31f, .012f}, {.36f, .002f}, {.50f, 0}, {.54f, .020f}, {.57f, .038f}, {.68f, .050f}, {.75f, .065f}};
  d.over = {{-1.64f, .075f}, {-1.40f, .014f}, {.93f, .014f}, {1.07f, .065f}};
  d.axF = s.axF;
  d.axR = s.axR;
  d.wy = s.wheelR;
  d.ra = s.wheelR + .050f;
  d.y0 = .18f;
  d.yb = .26f;
  d.yF = .530f;
  d.yR = .560f;
  d.rs = .038f;
  d.flare = .008f;
  d.A[0] = {.93f, .886f};
  d.A[1] = {.52f, 1.190f};
  d.A[2] = {.17f, 1.325f};
  d.C[0] = {-1.46f, .944f};
  d.C[1] = {-1.26f, 1.240f};
  d.C[2] = {-1.04f, 1.335f};
  d.roofUp = .018f;
  d.crown = .045f;
  d.roofW = .590f;
  d.bulge = .008f;
  d.bowF = .14f;
  d.bowR = .08f;
  d.bowT = .05f;
  d.edge = .042f;
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  const CarDef &c = b.sh.d;
  b.seatF = S(0x54343a, M_CLOTH, .92f);
  b.inner = S(0x6a4a4c, M_CLOTH, .92f);
  b.handleF = b.trim;
  b.setHelm(.45f, .29f);
  const Finish plastic = S(0x3b3e41, M_PLAIN, .72f);

  b.hood(2.13f, 1.07f, c.bowF * .8f);
  b.trunk(-2.13f, -1.59f, c.bowR * .9f, .42f, c.yR + .012f);

  const float w0 = .566f, w1 = .690f, g1 = .30f, l0 = .325f, l1 = b.sh.uOf(2.03f);
  b.fascia(b.o.body, false, 0, b.sh.uOf(1.94f), c.yF + .006f, {{0, g1, w0, w1}, {l0, l1, w0, w1}}, b.paint);
  b.grille(0, g1, w0, w1, 2, 9, b.chrome);
  b.surround(b.o.body, false, 0, g1, w0, w1, .012f, b.chrome);
  b.headlamp(l0, l1, w0, w1, .080f, {{.42f, .628f, .050f}, {.55f, .628f, .050f}}, b.sh.uOf(2.20f), l1);

  // lamps: red over a clear and amber row
  const float r0 = .44f, r1 = b.sh.L - b.sh.uOf(-2.08f), v0 = .605f, v1 = .855f, vm = .70f, a = lerp(r0, r1, .40f);
  b.fascia(b.o.body, true, .425f, b.sh.L - b.sh.uOf(-1.98f), c.yR + .006f, {{r0, r1, v0, v1}}, b.paint);
  b.taillamp(r0, r1, vm + .004f, v1, 0, 50);
  b.taillamp(r0, a, v0, vm, 2, 0);
  b.taillamp(a + .004f, r1, v0, vm, 1, 50);

  b.bumper(false, .250f, c.yF, .42f, .272f, .345f, plastic);
  b.bumper(true, .260f, c.yR, 0, 0, 0, plastic);
  b.chin(false, .180f, .254f, b.trim);
  b.chin(true, .195f, .264f, b.trim);
  b.bumperStrip(false, .452f, .022f, .008f, b.chrome);
  b.bumperStrip(true, .470f, .022f, .008f, b.chrome);

  b.side4(CarBuildT::line(.890f, .900f), CarBuildT::line(-.14f, -.16f), CarBuildT::line(-.15f, -.17f),
          CarBuildT::line(-.870f, -1.070f, .3f, .95f, .02f), 1.94f, -1.98f, b.paint);
  b.glasshouse({{{0, .05f, 0}, {2, -.125f, -.175f}, 0}, {{2, -.205f, -.245f}, {1, .15f, 0}, 1}}, .865f, .925f, b.chrome, b.trim);

  b.seats({b.s.seat, {-.78f, .56f, 0}}, .55f);
  b.shelf(-1.06f, .915f, .70f);
  b.cockpit(.97f, -1.08f, .935f, .75f, b.inner, .26f);
  b.underside(.19f, 2.10f, -2.12f, .70f);
  b.exhaust(-2.28f, .22f, .40f, .024f);
  b.engineBay(1.00f, 2.04f, .60f, .32f, .80f, 4, 0x6a6e70);
  b.boot(-2.10f, -1.48f, .60f, .40f, .90f);
  b.plates(.400f, .735f, VP_TRUNK, .020f);
  b.mirrors(.77f, .965f, b.trim, {.05f, .055f, .09f});

  // rubbing strip along the widest line, grey like the bumpers
  b.doorStrips(.500f, .046f, .890f, -.14f, -.15f, -.870f, plastic);
  b.moulding(b.o.body, .915f, .990f, .500f, .046f, .014f, plastic);
  b.antenna({1.10f, .90f, .70f}, .70f, {-.25f, 1, .05f});
  if (b.hi) CarBuildT::flag(b.o.part[VP_TRUNK], b.on(b.sh.L - .28f, .835f, .006f), .20f, .043f, tBadge);
}

}  // namespace veh_ext_boxsedan
