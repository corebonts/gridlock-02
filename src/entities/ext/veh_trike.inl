// Lucky Pear's single-seat, three-wheel produce carrier from the 33rd Street arcade.
namespace veh_ext_trike {
inline vec4 market, fruit;

inline VehSpec spec() {
  return {"Lucky Pear Trike", VC_CAR, {1.57f, .82f, .71f}, .99f, .25f, .145f, 1.15f, -.91f, .60f,
          550, 23, 23, .86f, .83f, .70f, .41f, 0, 1, {.46f, .76f, 0}, {.54f, 0, -1.32f}, 3800, true};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "trike";
  m.audioBase = AUDIO_COMPACT;
  m.feelPreset = FEEL_COMPACT;
  m.hullPreset = HULL_HATCH;
  m.paintMode = PAINT_FIXED;
  m.isService = true;
  m.fixedColors[0] = 0x226152;
  m.fixedColors[1] = 0x97392a;
  m.fixedColorCount = 2;
  m.wheels[0] = WPR_COVER;
  m.suspTravel = .16f;
  m.hornPitch = 1.36f;
  m.cornering = .83f;
  m.isTall = true;
  m.openCab = true;
  m.hasHood = false;
  m.towLabel = "Trike Skitch";
  m.spawn.cityWeight = .02f;
  m.spawn.homeDistrict = DS_LANTERN;
  m.spawn.homeWeight = 7.5f;
  m.spawn.hellsWeight = m.spawn.njWeight = m.spawn.parkedWeight = 0;
  m.spawn.allowBridge = m.spawn.allowEastRiverDr = false;
  m.spawn.nightMult = .15f;
  return m;
}

inline void paintSigns() {
  market = gAtlas.add(400, 100, [](Paint &p) {
    p.all(0x184f49);
    p.frame(0xe4b96c, 3, 4);
    p.disc(0xe6bc4f, 54, 43, 29, 24);
    p.disc(0xe6bc4f, 54, 59, 18, 19);
    p.line(0xffefd0, 54, 74, 65, 87, 5);
    p.disc(0x9eb94b, 45, 80, 12, 6);
    p.text("LUCKY PEAR", F_ROCK, 46, 238, 62, 0xfff0ce, 282);
    p.text("33RD ST  *  FRESH PRODUCE", F_COND, 20, 238, 24, 0xf3cb80, 280);
  });
  fruit = gAtlas.add(256, 64, [](Paint &p) {
    p.all(0x952820);
    p.frame(0xffda82, 3, 3);
    p.text("LANTERN MARKET", F_COND, 35, 128, 32, 0xffe6af, 228);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  CarDef d = CarBuildT::defOf(VK_COMPACT);
  d.plan = {{1.55f,0}, {1.37f,.33f}, {.99f,.52f}, {.16f,.60f}, {0,.69f}, {-1.39f,.69f}, {-1.54f,.56f}, {-1.55f,0}};
  d.sh = d.ctr = {{-1.55f,1.08f}, {.10f,1.08f}, {1.14f,1.05f}, {1.55f,.71f}};
  d.A[0] = {1.15f,1.04f}; d.A[1] = {1.07f,1.40f}; d.A[2] = {.91f,1.75f};
  d.C[0] = {.04f,1.07f}; d.C[1] = {.04f,1.40f}; d.C[2] = {.04f,1.75f};
  d.roofW = .47f;
  d.axF = spec().axF;
  d.axR = spec().axR;
  d.wy = spec().wheelR;
  d.ra = .31f;
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  MB m(&b.o.body), nose(&b.o.part[VP_BUMP_F]), tail(&b.o.part[VP_BUMP_R]), glass(&b.o.pane[VP_GLASS_F]);
  b.o.head = {1.36f, .84f, .33f};
  b.o.tail = {-1.53f, .56f, .53f};
  b.o.floorY = .36f;
  b.o.roofY = 1.74f;
  b.o.helmR = .15f;
  b.setHelm(.40f, .23f);
  if (b.hi) b.seat(b.o.body, b.s.seat, .26f, b.seatF, .16f, .27f, false);
  const Finish cream = S(0xf0dda8, M_PAINT, .33f), sign = S(0xffffff, M_SIGN, .35f);
  m.st = b.pan;
  m.box({-.37f,.38f,0}, {.99f,.16f,.39f});
  m.cyl({-.91f,.25f,-.57f}, {-.91f,.25f,.57f}, .055f,.055f, 8);
  m.st = b.paint;
  m.roundBox({.43f,.34f,0}, {.36f,.063f,.55f}, .036f);
  m.roundBox({.27f,.52f,0}, {.23f,.16f,.48f}, .05f);
  m.roundBox({.05f,.75f,0}, {.044f,.44f,.56f}, .03f);
  m.roundBox({1.09f,.855f,0}, {.27f,.22f,.51f}, .115f);
  m.st = b.trim;
  m.box({.95f,1.057f,0}, {.16f,.036f,.458f});
  m.cyl({.83f,.42f,0}, {.92f,.97f,0}, .036f,.042f, 8);
  m.st = cream;
  m.roundBox({.52f,1.776f,0}, {.58f,.064f,.594f}, .053f);
  glass.st = b.pane;
  glass.quad({1.162f,1.07f,.468f}, {1.162f,1.07f,-.468f}, {.954f,1.73f,-.492f}, {.954f,1.73f,.492f});
  m.st = b.trim;
  m.cyl({1.17f,1.08f,-.33f}, {1.05f,1.49f,.13f}, .012f,.012f, 6);
  nose.st = S(0xa9aeb2, M_METAL, .32f);
  nose.roundBox({1.363f,.71f,0}, {.056f,.048f,.48f}, .025f);
  tail.st = b.trim;
  tail.box({-1.497f,.53f,0}, {.052f,.10f,.67f});
  // Low-sided steel bed with a drop tailgate and slatted crates.
  m.st = b.paint;
  m.roundBox({-.77f,.647f,0}, {.77f,.042f,.70f}, .022f);
  m.box({-1.51f,.88f,0}, {.03f,.20f,.69f});
  m.st = sign;
  m.quadUV({-1.548f,.76f,-.49f}, {-1.548f,.76f,.49f}, {-1.548f,1.0f,.49f}, {-1.548f,1.0f,-.49f}, fruit);
  for (float s : {-1.f,1.f}) {
    m.st = b.paint;
    m.box({-.76f,.88f,s*.67f}, {.75f,.20f,.03f});
    m.box({.062f,1.45f,s*.511f}, {.034f,.32f,.033f});
    m.cyl({1.158f,1.04f,s*.47f}, {.951f,1.75f,s*.50f}, .033f,.033f, 8);
    m.st = cream;
    m.box({-.76f,1.085f,s*.67f}, {.77f,.018f,.04f});
    m.st = sign;
    m.quadUV({-.76f-s*.64f,.72f,s*.706f}, {-.76f+s*.64f,.72f,s*.706f},
             {-.76f+s*.64f,1.04f,s*.706f}, {-.76f-s*.64f,1.04f,s*.706f}, market);
    m.st = b.chrome;
    m.cyl({1.1f,1.18f,s*.46f}, {.99f,1.29f,s*.66f}, .013f,.013f, 6);
    m.cyl({1.15f,.25f,s*.121f}, {1.09f,.68f,s*.121f}, .023f,.034f, 8);
    m.st = b.trim;
    m.ball({.99f,1.29f,s*.66f}, {.032f,.081f,.059f}, 8, 5);
    m.st = b.chrome;
    m.cyl({1.30f,.88f,s*.33f}, {1.37f,.88f,s*.33f}, .125f,.115f, 14);
    m.st = cream;
    m.cyl({1.37f,.88f,s*.33f}, {1.39f,.88f,s*.33f}, .094f,.088f, 14);
    tail.st = S(0x98151a, M_PLAIN, .2f);
    tail.box({-1.55f,.53f,s*.52f}, {.013f,.069f,.101f});
  }
  for (float x : {-.39f,-1.11f})
    for (float z : {-.31f,.31f}) {
      m.st = S(0x804d2b, M_WOOD, .82f);
      m.box({x,.91f,z}, {.336f,.22f,.281f});
      m.st = S(0xcb9250, M_WOOD, .77f);
      for (float y : {1.06f,1.16f}) m.box({x,y,z}, {.344f,.04f,.290f});
      m.st = S(z < 0 ? 0xb9b247 : 0xe58924, M_PLAIN, .72f);
      if (b.hi) {
        for (int i = -2; i <= 2; i++)
          for (int j = -1; j <= 1; j++)
            m.ball({x+i*.121f,1.20f,z+j*.147f}, {.061f,.078f,.066f}, 7, 5);
      } else m.box({x,1.21f,z}, {.29f,.04f,.23f});
    }
  b.o.plate[0] = mTrans({1.37f,.91f,0}) * mQuat(qaxis({0,1,0}, PI/2));
  b.o.plate[1] = mTrans({-1.56f,.53f,0}) * mQuat(qaxis({0,1,0}, -PI/2));
  b.o.plateOn[0] = VP_BUMP_F;
  b.o.plateOn[1] = VP_BUMP_R;

  for (float s : {-1.f,1.f}) {
    MB head(&b.o.lit[s < 0 ? LT_HEAD_L : LT_HEAD_R]), brake(&b.o.lit[LT_BRAKE]), lamp(&b.o.lit[LT_TAIL]);
    head.st = S(0xffecc8, M_GLOW, .3f, .78f);
    head.cyl({1.39f,.88f,s*.33f}, {1.395f,.88f,s*.33f}, .088f,.088f, 14);
    brake.st = lamp.st = S(0xff2112, M_GLOW, .3f, .73f);
    brake.box({-1.566f,.53f,s*.52f}, {.01f,.065f,.055f});
    lamp.box({-1.566f,.53f,s*.60f}, {.01f,.065f,.022f});
  }
}
}  // namespace veh_ext_trike
