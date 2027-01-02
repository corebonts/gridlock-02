// ============================================================================
//  Extension Vehicle: Stradmann 500R (VK_ROADSTER)
//
//  Early-nineties German V8 two-seater with the top folded away: long flat
//  hood, slatted grille, ribbed lamps, two-tone lower panels and tan leather.
//  veh_roadster_ht.inl is the same car wearing its removable hardtop, so the
//  shell and its trim live here for both.
// ============================================================================

namespace veh_ext_roadster {

inline vec4 tBadge;

// n + 1 evenly spaced values
inline std::vector<float> steps(float a, float b, int n) {
  std::vector<float> c;
  for (int i = 0; i <= n; i++) c.push_back(lerp(a, b, (float)i / n));
  return c;
}

inline VehSpec spec() {
  return {"Stradmann 500R", VC_CAR, {2.24f, .53f, .91f}, .76f, .320f, .23f, 1.30f, -1.215f, .775f,
          1790, 235, 69, 1.10f, 1.08f, .62f, .44f, 0, 2, {-.06f, .50f, -.37f}, {.10f, 0, -1.50f}, 54000};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "roadster";
  m.audioBase = AUDIO_MUSCLE;
  m.feelPreset = FEEL_SPORT;
  m.hullPreset = HULL_SPORT;
  m.paintMode = PAINT_FIXED;
  m.fixedColors[0] = 0xb2b6ba;
  m.fixedColors[1] = 0x14161a;
  m.fixedColors[2] = 0x7a161c;
  m.fixedColors[3] = 0x1c2a48;
  m.fixedColorCount = 4;
  m.wheels[0] = WPR_MULTI;
  m.wheels[1] = WPR_FIVE;
  m.wheelCount = 2;
  m.suspTravel = .17f;
  m.hornPitch = .94f;
  m.cornering = 1.10f;
  m.hasTrunk = true;
  m.towLabel = "Roadster Skitch";
  m.spawn.cityWeight = 1.4f;
  m.spawn.hellsWeight = 0.8f;
  m.spawn.njWeight = 1.3f;
  m.spawn.parkedWeight = 0.025f;
  m.spawn.nightMult = .5f;  // October nights
  m.spawn.poshMult = 1.6f;
  return m;
}

inline void paintSigns() {
  tBadge = gAtlas.add(224, 48, [](Paint &p) {
    p.all(0x17191c);
    p.text("500 R", F_FUTURA, 36, 112, 24, 0xe2e5e8, 190);
  });
}

template <class CarBuildT>
inline CarDef shell(bool hardtop) {
  CarDef d = CarBuildT::defOf(VK_SEDAN);
  const VehSpec s = spec();
  d.plan = {{2.24f, 0},    {2.225f, .32f}, {2.16f, .60f},   {2.02f, .775f},  {1.76f, .865f}, {1.30f, .895f},  {.5f, .905f},
            {-.4f, .905f}, {-1.2f, .90f},  {-1.75f, .865f}, {-2.05f, .775f}, {-2.18f, .60f}, {-2.23f, .32f}, {-2.24f, 0}};
  d.sh = {{-2.24f, .835f}, {-2.0f, .865f}, {-1.2f, .880f}, {-.3f, .860f}, {.7f, .845f}, {1.3f, .805f}, {1.75f, .745f}, {2.05f, .690f}, {2.24f, .660f}};
  d.ctr = {{-2.24f, .845f}, {-2.05f, .890f}, {-1.4f, .915f}, {-.5f, .905f}, {.7f, .895f}, {1.3f, .860f}, {1.8f, .785f}, {2.1f, .715f}, {2.24f, .660f}};
  d.side = {{.15f, .11f}, {.22f, .06f}, {.30f, .022f}, {.42f, .003f}, {.52f, 0}, {.65f, .008f}, {.78f, .026f}, {.88f, .045f}};
  d.nose = {{.15f, .13f}, {.23f, .035f}, {.30f, .004f}, {.42f, 0}, {.47f, .012f}, {.51f, .034f}, {.60f, .050f}, {.68f, .080f}};
  d.tail = {{.17f, .12f}, {.26f, .03f}, {.36f, 0}, {.49f, .008f}, {.55f, .035f}, {.62f, .045f}, {.75f, .055f}, {.85f, .08f}};
  d.over = {{-1.46f, .070f}, {-1.22f, .014f}, {.70f, .014f}, {.84f, .065f}};
  d.axF = s.axF;
  d.axR = s.axR;
  d.wy = s.wheelR;
  d.ra = s.wheelR + .050f;
  d.y0 = .155f;
  d.yb = .235f;
  d.yF = .470f;
  d.yR = .510f;
  d.rs = .045f;
  d.flare = .014f;
  d.A[0] = {.70f, .845f};
  d.A[1] = {.34f, 1.095f};
  d.A[2] = {.02f, 1.215f};
  if (hardtop) {
    d.C[0] = {-1.26f, .880f};
    d.C[1] = {-.98f, 1.110f};
    d.C[2] = {-.62f, 1.225f};
    d.roofUp = .012f;
  } else {  // top down: the sheet between the edges is no more than the frame of the windscreen
    d.C[0] = {.615f, .845f};
    d.C[1] = {.255f, 1.095f};
    d.C[2] = {-.055f, 1.215f};
    d.roofUp = 0;
  }
  d.crown = .040f;
  d.roofW = .565f;
  d.bulge = .010f;
  d.bowF = .16f;
  d.bowR = .09f;
  d.bowT = .035f;
  d.edge = .045f;
  return d;
}

// Everything below the belt, and what both versions have inside.
template <class CarBuildT>
inline void dress(CarBuildT &b, bool hardtop) {
  const CarDef &c = b.sh.d;
  b.seatF = S(0x8c6a46, M_PLAIN, .55f);
  b.inner = S(0x7c603f, M_PLAIN, .65f);
  b.handleF = b.paint;
  b.setHelm(.47f, .28f);
  b.o.helmTilt = .38f;
  b.o.helmR = .178f;

  b.hood(2.04f, .84f, c.bowF * .8f);
  {  // the deck is cut to the foot of the hardtop's rear window, whether it is fitted or not
    vec2 keep[3];
    const CarDef closed = shell<CarBuildT>(true);
    for (int i = 0; i < 3; i++) keep[i] = b.sh.d.C[i], b.sh.d.C[i] = closed.C[i];
    b.trunk(-2.06f, -1.40f, c.bowR * .9f, .45f, c.yR + .012f);
    if (!hardtop) {
      const float x0 = -.63f;  // the lid over the folded top
      b.both(b.o.body, [&](auto &k) {
        k.hy = 0;
        k.m.st = b.paint;
        k.grid(steps(0, 1, b.n(6)), steps(0, 1, b.n(6)), [&](float a, float t) {
          const float x = lerp(x0, b.sh.screen(true, t, 0).x, a);
          return b.sh.top(x, t * b.lidZ(x));
        }, 1);
      });
      // door windows wound half down, without frames
      b.pair(b.o.dpane[0], b.o.dpane[1], [&](auto &g) {
        g.m.st = b.pane;
        g.grid(steps(0, 1, b.hi ? 5 : 1), steps(0, .36f, b.hi ? 2 : 1), [&](float t, float h) {
          vec3 p = b.sh.G(lerp(b.sh.sA(.10f, h), b.sh.sX(-.44f, -.42f, h), t), h);
          p.z -= .012f;
          return p;
        });
      });
    }
    for (int i = 0; i < 3; i++) b.sh.d.C[i] = keep[i];
  }

  const float w0 = .502f, w1 = .606f, g1 = .36f, l0 = .385f, l1 = b.sh.uOf(1.95f);
  b.fascia(b.o.body, false, 0, b.sh.uOf(1.86f), c.yF + .006f, {{0, g1, w0, w1}, {l0, l1, w0, w1}}, b.paint);
  b.grille(0, g1, w0, w1, 0, 5, b.chrome);
  b.surround(b.o.body, false, 0, g1, w0, w1, .012f, b.chrome, .008f);
  if (b.hi)  // the upright bar in the middle of the slats
    b.both(b.o.body, [&](auto &k) {
      k.m.st = b.chrome;
      k.grid({0, .011f}, {w0, w1}, [&](float t, float w) { return b.F(t, w, .010f * sat(t / .011f) - .006f); });
    });
  b.headlamp(l0, l1, w0, w1, .075f, {{.47f, .554f, .044f}, {.59f, .554f, .044f}}, b.sh.uOf(2.055f), l1);

  // wide ribbed lamps: red above, clear and amber below
  const float r0 = .47f, r1 = b.sh.L - b.sh.uOf(-1.98f), v0 = .560f, v1 = .765f, vm = .655f, a = lerp(r0, r1, .42f);
  b.fascia(b.o.body, true, .455f, b.sh.L - b.sh.uOf(-1.88f), c.yR + .006f, {{r0, r1, v0, v1}}, b.paint);
  b.taillamp(r0, r1, vm + .004f, v1, 0, 70);
  b.taillamp(r0, a, v0, vm, 2, 70);
  b.taillamp(a + .004f, r1, v0, vm, 1, 70);

  b.bumper(false, .225f, c.yF, .55f, .245f, .320f, b.paint);
  b.bumper(true, .235f, c.yR, 0, 0, 0, b.paint);
  b.chin(false, .145f, .229f, b.trim);
  b.chin(true, .165f, .239f, b.trim);
  b.bumperStrip(false, .410f, .026f, .008f, b.trim);
  b.bumperStrip(true, .430f, .026f, .008f, b.trim);

  const auto front = CarBuildT::line(.665f, .675f), rear = CarBuildT::line(-.46f, -.48f);
  b.wing(b.o.body, .674f, 1.86f, front, false);
  b.wing(b.o.body, -1.88f, -.478f, rear, true);
  b.arches(b.paint);
  b.door(0, rear, front, b.inner, -.32f, .705f);
  b.o.pivot[VP_DOOR_FL] = {.67f, .55f, -.87f};
  b.o.pivot[VP_DOOR_FR] = {.67f, .55f, .87f};
  // lower panels a shade darker than the body
  const Finish lower = S(0x9a9a9a, M_CARPAINT, .42f);
  b.doorStrips(.390f, .190f, .665f, -.46f, 0, 0, lower);
  b.moulding(b.o.body, .700f, .905f, .390f, .190f, .014f, lower);
  b.moulding(b.o.body, -.820f, -.495f, .390f, .190f, .014f, lower);

  b.seats({b.s.seat}, .5f);
  b.cockpit(.76f, -.62f, .870f, hardtop ? .76f : .80f, b.inner, .22f);
  b.underside(.160f, 2.02f, -2.04f, .72f);
  b.exhaust(-2.20f, .195f, .36f, .030f);
  b.exhaust(-2.20f, .195f, .44f, .030f);
  b.engineBay(.80f, 1.94f, .60f, .24f, .72f, 8, 0x3a3d40);
  b.boot(-2.04f, -1.34f, .62f, .34f, .83f);
  b.plates(.355f, .630f, VP_TRUNK, .018f);
  b.mirrors(.545f, .925f, b.paint, {.055f, .055f, .095f});
  if (b.hi) CarBuildT::flag(b.o.part[VP_TRUNK], b.on(b.sh.L - .30f, .750f, .006f), .16f, .034f, tBadge);
}

template <class CarBuildT>
inline CarDef makeDef() {
  return shell<CarBuildT>(false);
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  dress(b, false);
  b.o.roofY = 1.30f;  // the sky is the limit, but he sits behind the glass

  // windscreen with its frame
  b.screen(false, b.o.body, b.o.pane[VP_GLASS_F]);
  b.both(b.o.body, [&](auto &k) {
    k.m.st = b.paint;
    k.grid(steps(0, 1, b.n(5)), steps(0, 1, b.n(8)), [&](float s_, float h) { return b.sh.G(s_, h); }, 2);
    if (!b.hi) return;
    k.in = true;
    k.m.st = b.trim;
    k.grid(steps(.05f, .95f, 2), steps(0, .97f, 6), [&](float s_, float h) { return b.sh.G(s_, h) - vec3{0, 0, .024f}; });
  });
  b.both(b.o.body, [&](auto &k) {
    k.hy = 0;
    k.m.st = b.paint;
    k.grid(steps(0, 1, b.n(4)), steps(0, 1, b.n(6)), [&](float s_, float t) { return b.sh.roof(s_, t); }, 2);
  });

  // wall behind the seats, trimmed sides beside it and the roll bar
  MB m(&b.o.body);
  m.st = b.inner;
  m.bbox({-.66f, .22f, -.79f}, {-.625f, .855f, .79f});
  for (float q : {-1.f, 1.f}) m.box({-.545f, .535f, q * .775f}, {.078f, .305f, .022f});
  m.st = b.trim;
  m.tube({{-.645f, .86f, -.62f}, {-.645f, 1.03f, -.60f}, {-.645f, 1.075f, -.54f}, {-.645f, 1.08f, 0}, {-.645f, 1.075f, .54f}, {-.645f, 1.03f, .60f}, {-.645f, .86f, .62f}},
         .022f, b.hi ? 8 : 4);
}

}  // namespace veh_ext_roadster
