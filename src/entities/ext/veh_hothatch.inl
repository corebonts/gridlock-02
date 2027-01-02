// ============================================================================
//  Extension Vehicle: Jackal 16V (VK_HOTHATCH)
//
//  Mid-nineties three-door hot hatch: twin round lamps in a black grille with
//  a red pinstripe, colour-coded bumpers with fog lamps, wide arches and side
//  skirts, a lip over the rear screen and two fat exhausts.
// ============================================================================

namespace veh_ext_hothatch {

inline vec4 tBadge;

// n + 1 evenly spaced values
inline std::vector<float> steps(float a, float b, int n) {
  std::vector<float> c;
  for (int i = 0; i <= n; i++) c.push_back(lerp(a, b, (float)i / n));
  return c;
}

inline VehSpec spec() {
  return {"Jackal 16V", VC_CAR, {1.98f, .65f, .88f}, .78f, .300f, .20f, 1.24f, -1.22f, .755f,
          1085, 128, 59, 1.12f, 1.08f, .66f, .45f, 1, 4, {.05f, .57f, -.34f}, {.15f, 0, -1.45f}, 12500};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "hothatch";
  m.audioBase = AUDIO_COMPACT;
  m.feelPreset = FEEL_COMPACT;
  m.hullPreset = HULL_HATCH;
  m.paintMode = PAINT_FIXED;
  m.fixedColors[0] = 0xb01c1e;
  m.fixedColors[1] = 0x16181b;
  m.fixedColors[2] = 0xe6e6e0;
  m.fixedColors[3] = 0x1e3f7c;
  m.fixedColorCount = 4;
  m.wheels[0] = WPR_FIVE;
  m.wheels[1] = WPR_MULTI;
  m.wheels[2] = WPR_SIX;
  m.wheelCount = 3;
  m.suspTravel = .17f;
  m.hornPitch = 1.18f;
  m.cornering = 1.16f;
  m.hasTrunk = true;
  m.towLabel = "Jackal Skitch";
  m.spawn.cityWeight = 4.5f;
  m.spawn.hellsWeight = 5.5f;
  m.spawn.njWeight = 7.5f;
  m.spawn.parkedWeight = 0.11f;
  m.spawn.nightMult = 1.25f;
  return m;
}

inline void paintSigns() {
  tBadge = gAtlas.add(224, 48, [](Paint &p) {
    p.all(0x121316);
    p.text("JACKAL", F_FUTURA, 32, 78, 24, 0xdce0e4, 138);
    p.text("16V", F_IMPACT, 36, 186, 24, 0xd0201c, 62);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  CarDef d = CarBuildT::defOf(VK_COMPACT);
  const VehSpec s = spec();
  for (auto &p : d.plan) p = {p.x * (1.98f / 1.95f), p.y * (.872f / .84f)};
  d.axF = s.axF;
  d.axR = s.axR;
  d.wy = s.wheelR;
  d.ra = s.wheelR + .046f;
  d.flare = .024f;
  d.y0 = .15f;
  d.yb = .235f;
  // upright tail with a broad pillar behind the side glass
  d.A[2] = {.06f, 1.350f};
  d.C[0] = {-1.82f, .945f};
  d.C[1] = {-1.70f, 1.230f};
  d.C[2] = {-1.50f, 1.358f};
  d.roofUp = .018f;
  d.crown = .042f;
  d.roofW = .590f;
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  const CarDef &c = b.sh.d;
  b.hasLid[1] = false;
  b.seatF = S(0x22252a, M_CLOTH, .88f);
  b.inner = S(0x2c2f34, M_CLOTH, .90f);
  b.handleF = b.trim;
  b.setHelm(.45f, .30f);
  const Finish red = S(0xc01a1c, M_PLAIN, .35f);

  // one black band from wing to wing: grille and twin round lamps
  b.hood(1.77f, 1.03f, c.bowF * .8f);
  const float w0 = .545f, w1 = .672f, l0 = .36f, l1 = b.sh.uOf(1.70f);
  b.fascia(b.o.body, false, 0, b.sh.uOf(1.60f), c.yF + .006f, {{0, l0 - .006f, w0, w1}, {l0, l1, w0, w1}}, b.paint);
  b.grille(0, l0 - .006f, w0, w1, 0, 5, b.trim);
  b.headlamp(l0, l1, w0, w1, .080f, {{.43f, .608f, .056f}, {.56f, .608f, .044f}}, b.sh.uOf(1.79f), l1, S(0x191b1e, M_PLAIN, .40f));
  b.surround(b.o.body, false, 0, l0 - .006f, w0, w1, .009f, red, .008f);

  const float r0 = .50f, r1 = b.sh.L - b.sh.uOf(-1.69f), v0 = .60f, v1 = .880f, va = lerp(v0, v1, .36f), rm = lerp(r0, r1, .5f);
  b.fascia(b.o.body, true, .485f, b.sh.L - b.sh.uOf(-1.60f), c.yR + .006f, {{r0, r1, v0, v1}}, b.paint);
  b.taillamp(r0, r1, va + .004f, v1, 0, 40);
  b.taillamp(r0, rm, v0, va, 2, 0);
  b.taillamp(rm + .004f, r1, v0, va, 1, 40);

  b.bumper(false, .215f, c.yF, .44f, .240f, .345f, b.paint, .014f);
  b.bumper(true, .225f, c.yR, 0, 0, 0, b.paint, .014f);
  b.chin(false, .130f, .219f, b.trim);
  b.chin(true, .150f, .229f, b.trim);
  b.bumperStrip(false, .445f, .030f, .008f, b.trim);
  b.bumperStrip(true, .465f, .030f, .008f, b.trim);
  // fog lamps outside the intake
  b.both(b.o.part[VP_BUMP_F], [&](auto &k) {
    auto lamp = [&](float t0, float t1, float h0, float h1, float off) {
      k.grid(steps(t0, t1, b.n(4)), {h0, h1}, [&](float t, float w) { return b.F(t, w, -off); });
    };
    k.m.st = b.trim;
    lamp(.480f, .610f, .250f, .335f, .019f);
    k.m.st = S(0xded8b8, M_PLAIN, .10f);
    lamp(.495f, .595f, .264f, .321f, .024f);
  });

  const auto front = CarBuildT::line(.865f, .875f), rear = CarBuildT::line(-.40f, -.42f);
  b.wing(b.o.body, .87f, 1.60f, front, false);
  b.wing(b.o.body, -1.60f, -.415f, rear, true);
  b.arches(b.paint);
  b.door(0, rear, front, b.inner, -.24f, .775f);
  b.o.pivot[VP_DOOR_FL] = {.87f, .6f, -.83f};
  b.o.pivot[VP_DOOR_FR] = {.87f, .6f, .83f};
  b.glasshouse({{{0, .05f, 0}, {2, -.38f, -.43f}, 0}, {{2, -.455f, -.49f}, {1, .36f, 0}, -1}}, .865f, .925f, b.trim, b.trim, false);
  b.tailgate(.485f, c.yR + .012f);

  b.seats({b.s.seat, {-.78f, .57f, 0}}, .55f);
  if (b.hi) {
    MB m(&b.o.body);
    m.st = S(0x1e2023, M_CLOTH, .95f);
    m.bbox({-1.70f, .82f, -.70f}, {-1.08f, .835f, .70f});
    m.bbox({-1.12f, .25f, -.70f}, {-1.08f, .82f, .70f}, 8);
  }
  b.cockpit(.96f, -1.12f, .955f, .75f, b.inner, .23f);
  b.underside(.16f, 1.77f, -1.77f, .70f);
  b.exhaust(-1.97f, .20f, .38f, .032f);
  b.exhaust(-1.97f, .20f, .46f, .032f);
  b.engineBay(.98f, 1.66f, .60f, .32f, .80f, 4, 0xa01c1c);
  b.plates(.400f, .72f, VP_TRUNK, .022f);
  b.mirrors(.74f, .985f, b.paint, {.05f, .055f, .088f});

  // red pinstripe in the black rubbing strip
  b.doorStrips(.455f, .050f, .865f, -.40f, 0, 0, b.trim);
  b.moulding(b.o.body, -.84f, -.43f, .455f, .050f, .014f, b.trim);
  if (b.hi) {
    b.pair(b.o.part[VP_DOOR_FL], b.o.part[VP_DOOR_FR], [&](auto &k) { b.strip(k, -.37f, .835f, .455f, .012f, .020f, red); });
    b.moulding(b.o.body, -.84f, -.43f, .455f, .012f, .020f, red);
  }
  // side skirts
  b.both(b.o.body, [&](auto &k) {
    k.m.st = b.paint;
    const float x0 = c.axR + c.ra + .03f, x1 = c.axF - c.ra - .03f, z = b.sh.side(.2f, .22f).z;
    k.m.bbox({x0, .135f, z - .05f}, {x1, .205f, z + .030f});
  });
  // lip over the rear screen, on the tailgate so that it lifts with it
  b.both(b.o.part[VP_TRUNK], [&](auto &k) {
    k.m.st = b.paint;
    k.hy = 1.3f;
    k.grid(steps(0, .90f, b.n(6)), {0, 1, 2, 3, 4}, [&](float s_, float v) {
      static const vec2 pr[] = {{.015f, .012f}, {-.10f, .020f}, {-.20f, .012f}, {-.195f, -.008f}, {.0f, -.020f}};
      const float a = clampf(v, 0, 4);
      const int i = std::min(3, (int)a);
      const vec2 p = pr[i] + (pr[i + 1] - pr[i]) * (a - i);
      return b.sh.roof(1, s_) + vec3{p.x < 0 ? p.x * (1 - .75f * powf(s_ / .90f, 6)) : p.x, p.y, 0};
    });
  });
  b.antenna(b.sh.roof(.10f, 0), .40f, {-1.2f, 1, 0});
  if (b.hi) CarBuildT::flag(b.o.part[VP_TRUNK], b.on(b.sh.L - .30f, .855f, .006f), .22f, .047f, tBadge);
}

}  // namespace veh_ext_hothatch
