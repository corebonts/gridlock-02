// The electric two-seater of the Palisade Heights Golf Club: a steel roof on four thin posts, a bench, and two bags strapped on behind.
namespace veh_ext_golfcart {
inline vec4 crest, number;

inline VehSpec spec() {
  return {"Golf Cart", VC_CAR, {1.20f, .83f, .60f}, 1.03f, .225f, .19f, .84f, -.80f, .485f,
          430, 11, 6.9f, .90f, .78f, .66f, .36f, 0, 2, {-.16f, .78f, -.27f}, {.0f, 0, -1.18f}, 2400};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "golfcart";
  m.audioBase = AUDIO_ELECTRIC;
  m.feelPreset = FEEL_COMPACT;
  m.hullPreset = HULL_HATCH;
  m.paintMode = PAINT_FIXED;
  m.isService = true;
  m.fixedColors[0] = 0xe8e0cb;
  m.fixedColors[1] = 0x24513c;
  m.fixedColorCount = 2;
  m.wheels[0] = WPR_COVER;
  m.suspTravel = .12f;
  m.hornPitch = 1.45f;
  m.cornering = .8f;
  m.isTall = true;
  m.openCab = true;
  m.hasHood = false;
  m.towLabel = "Cart Skitch";
  m.spawn.cityWeight = m.spawn.hellsWeight = m.spawn.njWeight = m.spawn.parkedWeight = 0;  // only where the club parks them
  m.spawn.allowBridge = m.spawn.allowEastRiverDr = false;
  return m;
}

inline void paintSigns() {
  crest = gAtlas.add(192, 192, [](Paint &p) {
    p.all(0x1d4633);
    p.disc(0xd9b866, 96, 96, 88, 88);
    p.disc(0x1d4633, 96, 96, 81, 81);
    p.line(0xf3ead2, 92, 42, 92, 116, 5);
    p.disc(0xc8362c, 108, 52, 16, 9);
    p.disc(0x4f8a4a, 96, 122, 40, 10);
    p.disc(0xffffff, 112, 112, 6, 6);
    p.text("PALISADE HTS", F_COND, 22, 96, 152, 0xf3ead2, 120);
  });
  number = gAtlas.add(256, 64, [](Paint &p) {
    p.all(0xf0e9d6);
    p.frame(0x1d4633, 3, 3);
    p.text("PALISADE HEIGHTS G.C.", F_COND, 30, 128, 32, 0x1d4633, 234);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  CarDef d = CarBuildT::defOf(VK_COMPACT);
  d.plan = {{1.19f, 0}, {1.10f, .36f}, {.90f, .52f}, {.40f, .59f}, {-.60f, .59f}, {-1.08f, .56f}, {-1.17f, .46f}, {-1.18f, 0}};
  d.sh = d.ctr = {{-1.18f, .74f}, {-.40f, .74f}, {.56f, .92f}, {1.00f, .78f}, {1.19f, .60f}};
  d.A[0] = {.60f, .92f}; d.A[1] = {.52f, 1.35f}; d.A[2] = {.44f, 1.78f};
  d.C[0] = {-.50f, .74f}; d.C[1] = {-.56f, 1.30f}; d.C[2] = {-.62f, 1.78f};
  d.roofW = .50f;
  d.axF = spec().axF;
  d.axR = spec().axR;
  d.wy = spec().wheelR;
  d.ra = .27f;
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  MB m(&b.o.body), nose(&b.o.part[VP_BUMP_F]), tail(&b.o.part[VP_BUMP_R]), glass(&b.o.pane[VP_GLASS_F]);
  const int n = b.hi ? 12 : 6;
  b.o.head = {1.17f, .66f, .34f};
  b.o.tail = {-1.16f, .62f, .44f};
  b.o.floorY = .36f;
  b.o.roofY = 1.80f;
  b.o.helmR = .165f;
  b.setHelm(.47f, .27f);
  const Finish roofPaint = S(0xf1ecdd, M_PAINT, .35f), vinyl = S(0xd9ceb2, M_PLAIN, .6f), steel = S(0xb9bec2, M_METAL, .32f), rubber = S(0x1c1c1d, M_RUBBER, .85f),
               sign = S(0xffffff, M_SIGN, .35f), mat = S(0x2b2c2c, M_RUBBER, .9f);

  // the frame, its axles and the floor
  m.st = b.pan;
  m.box({0, .29f, 0}, {.98f, .045f, .27f});
  m.cyl({-.80f, .225f, -.42f}, {-.80f, .225f, .42f}, .05f, .05f, 8);
  m.cyl({.84f, .225f, -.42f}, {.84f, .225f, .42f}, .03f, .03f, 6);
  m.roundBox({-.72f, .25f, .05f}, {.17f, .10f, .13f}, .05f);  // the motor and its gearbox
  m.st = mat;
  m.box({.27f, .345f, 0}, {.345f, .022f, .575f});
  m.st = b.trim;
  for (float s : {-1.f, 1.f}) m.roundBox({.24f, .325f, s * .595f}, {.36f, .035f, .022f}, .016f);

  // the cowl: a round nose that carries the front wheels, and the dashboard behind it
  m.st = b.paint;
  m.roundBox({.865f, .665f, 0}, {.275f, .145f, .575f}, .11f);
  m.roundBox({.600f, .640f, 0}, {.045f, .285f, .570f}, .04f);
  m.roundBox({.985f, .505f, 0}, {.145f, .115f, .285f}, .05f);
  m.st = b.trim;
  m.roundBox({.520f, .875f, 0}, {.088f, .052f, .545f}, .03f);
  if (b.hi) {
    m.st = S(0x0c0c0d, M_PLAIN, .9f);
    m.box({.437f, .880f, .27f}, {.008f, .030f, .16f});  // open tray for balls and tees
    for (float z : {-.06f, .035f}) m.cyl({.49f, .927f, z}, {.49f, .935f, z}, .036f, .036f, 10);  // cup holders
    m.st = S(0xf4f4ee, M_PLAIN, .35f);
    for (float z : {.18f, .235f, .33f}) m.ball({.44f, .872f, z}, {.0215f, .0215f, .0215f}, 7, 5);
    m.st = sign;  // the score card on the wheel's hub side of the dash
    m.st = S(0xefe7cf, M_PLAIN, .8f);
    m.X = mTrans({.475f, .945f, .17f}) * mQuat(qaxis({0, 0, 1}, .18f));
    m.box({0, 0, 0}, {.045f, .004f, .07f});
    m.X = mat4();
  }
  m.st = b.trim;
  m.cyl({.56f, .78f, b.s.seat.z}, {b.s.seat.x + .485f, b.s.seat.y + .255f, b.s.seat.z}, .024f, .020f, 8);
  m.box({.47f, .385f, -.30f}, {.018f, .045f, .045f});
  m.box({.47f, .385f, -.17f}, {.018f, .055f, .035f});

  // the bench on its battery box
  m.st = b.paint;
  m.roundBox({-.21f, .485f, 0}, {.270f, .165f, .555f}, .04f);
  m.roundBox({-.83f, .630f, 0}, {.345f, .105f, .585f}, .07f);
  m.st = b.trim;
  m.box({-.235f, .655f, 0}, {.25f, .012f, .53f});
  m.st = vinyl;
  for (float s : {-1.f, 1.f}) {
    m.roundBox({-.175f, .710f, s * .272f}, {.265f, .055f, .264f}, .045f);
    m.X = mTrans({-.445f, .99f, s * .272f}) * mQuat(qaxis({0, 0, 1}, .14f));
    m.roundBox({0, 0, 0}, {.045f, .165f, .262f}, .04f);
    m.X = mat4();
  }
  m.st = steel;
  for (float s : {-1.f, 1.f}) {
    m.cyl({-.47f, .70f, s * .40f}, {-.500f, 1.07f, s * .40f}, .014f, .014f, 6);
    m.tube({{-.30f, .68f, s * .572f}, {-.30f, .89f, s * .572f}, {-.06f, .89f, s * .572f}, {.02f, .70f, s * .572f}}, .013f, 6);  // hip rail
  }

  // roof, posts and a folding windscreen
  m.st = roofPaint;
  m.roundBox({-.09f, 1.825f, 0}, {.80f, .036f, .59f}, .034f);
  if (b.hi) m.roundBox({-.09f, 1.858f, 0}, {.62f, .016f, .42f}, .014f);
  for (float s : {-1.f, 1.f}) {
    m.st = steel;
    m.cyl({.625f, .80f, s * .525f}, {.470f, 1.80f, s * .515f}, .017f, .017f, 8);
    m.cyl({-.600f, .70f, s * .525f}, {-.640f, 1.80f, s * .515f}, .017f, .017f, 8);
  }
  glass.st = b.pane;
  glass.quad({.612f, .93f, .505f}, {.612f, .93f, -.505f}, {.482f, 1.76f, -.495f}, {.482f, 1.76f, .495f});
  m.st = b.trim;
  m.cyl({.547f, 1.345f, -.50f}, {.547f, 1.345f, .50f}, .010f, .010f, 6);

  // the bag well: two bags stand on a shelf, strapped to a bar
  m.st = rubber;
  m.box({-1.045f, .445f, 0}, {.125f, .025f, .45f});
  m.st = steel;
  m.tube({{-.62f, 1.10f, -.50f}, {-.90f, 1.10f, -.50f}, {-.90f, 1.10f, .50f}, {-.62f, 1.10f, .50f}}, .013f, 6);
  const unsigned bag[2] = {0x6e2420, 0x1e2c4a}, cap[2] = {0x14402c, 0xc9a23c};
  for (int i = 0; i < 2; i++) {
    const float z = i ? .25f : -.25f;
    const vec3 lo{-1.06f, .47f, z}, hi{-.985f, 1.30f, z}, up = norm(hi - lo);
    m.st = S(bag[i], M_PLAIN, .62f);
    m.cyl(lo, hi, .125f, .135f, n);
    m.st = S(0xe7e0cf, M_PLAIN, .6f);
    m.cyl(lo + up * .70f, lo + up * .745f, .1385f, .1395f, n, false);
    m.st = S(bag[i], M_PLAIN, .7f);
    m.roundBox(lo + vec3{-.115f, .25f, 0}, {.045f, .155f, .085f}, .03f);  // ball pocket
    if (!b.hi) {
      m.st = steel;
      m.cyl(hi, hi + up * .20f, .07f, .09f, 5);
      continue;
    }
    for (int k = 0; k < 9; k++) {  // three woods under knitted covers and six irons
      const float a = k * 2.4f + i, r = .030f + .0085f * k;
      const vec3 foot = hi + vec3{cosf(a) * r, -.02f, sinf(a) * r}, top = foot + up * (.13f + .020f * ((k * 5) % 7)) + vec3{cosf(a), 0, sinf(a)} * .02f;
      m.st = steel;
      m.cyl(foot, top, .0055f, .0055f, 4, false);
      if (k < 3) {
        m.st = S(k == 1 ? 0xe9e2d0 : cap[i], M_PLAIN, .95f);
        m.ball(top + up * .05f, {.038f, .062f, .036f}, 8, 6);
      } else {
        m.X = mTrans(top) * mQuat(qaxis({0, 1, 0}, a));
        m.box({.024f, .010f, 0}, {.034f, .022f, .007f});
        m.X = mat4();
      }
    }
  }
  m.st = b.trim;
  for (float z : {-.25f, .25f}) m.cyl({-1.007f, 1.085f, z}, {-1.004f, 1.115f, z}, .1385f, .1385f, n, false);  // the straps

  // the club's crest, and its name on both sides of the battery box
  m.st = sign;
  for (float s : {-1.f, 1.f})
    m.quadUV({-.835f - s * .26f, .590f, s * .5905f}, {-.835f + s * .26f, .590f, s * .5905f}, {-.835f + s * .26f, .690f, s * .5905f}, {-.835f - s * .26f, .690f, s * .5905f}, number);
  m.quadUV({1.1455f, .60f, .075f}, {1.1455f, .60f, -.075f}, {1.1455f, .75f, -.075f}, {1.1455f, .75f, .075f}, crest);

  nose.st = rubber;
  nose.roundBox({1.165f, .445f, 0}, {.030f, .045f, .47f}, .025f);
  tail.st = rubber;
  tail.roundBox({-1.178f, .445f, 0}, {.018f, .045f, .50f}, .015f);
  for (float s : {-1.f, 1.f}) {
    MB head(&b.o.lit[s < 0 ? LT_HEAD_L : LT_HEAD_R]), brake(&b.o.lit[LT_BRAKE]), lamp(&b.o.lit[LT_TAIL]);
    m.st = b.chrome;
    m.cyl({1.09f, .675f, s * .34f}, {1.150f, .675f, s * .34f}, .068f, .068f, n);
    m.st = S(0x8e1418, M_PLAIN, .25f);
    m.box({-1.172f, .625f, s * .47f}, {.012f, .040f, .062f});
    head.st = S(0xffecc8, M_GLOW, .3f, .78f);
    head.cyl({1.150f, .675f, s * .34f}, {1.155f, .675f, s * .34f}, .056f, .056f, n);
    brake.st = lamp.st = S(0xff2112, M_GLOW, .3f, .73f);
    brake.box({-1.189f, .625f, s * .445f}, {.004f, .034f, .030f});
    lamp.box({-1.189f, .625f, s * .507f}, {.004f, .034f, .022f});
  }
  b.o.plate[0] = mTrans({1.197f, .445f, 0}) * mQuat(qaxis({0, 1, 0}, PI / 2));
  b.o.plate[1] = mTrans({-1.200f, .445f, 0}) * mQuat(qaxis({0, 1, 0}, -PI / 2));
  b.o.plateOn[0] = VP_BUMP_F;
  b.o.plateOn[1] = VP_BUMP_R;
}
}  // namespace veh_ext_golfcart
