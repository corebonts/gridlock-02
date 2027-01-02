// Clinton's Engine 48. A short-wheelbase cab-over pumper with a split windshield,
// exposed pump panel, roll-up lockers, hose bed and a roof-mounted extension ladder.
namespace veh_ext_firetruck {
inline vec4 company, number, rear;

inline VehSpec spec() {
  return {"Engine 48 Pumper", VC_CAR, {3.78f, 1.36f, 1.18f}, 1.69f, .46f, .29f, 1.86f, -2.04f, .99f,
          9700, 315, 34, .94f, .84f, .56f, 1.02f, 0, 5, {2.68f, 1.54f, -.61f}, {2.85f, 0, -1.84f}, 85000};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "firetruck";
  m.audioBase = AUDIO_TRUCK;
  m.feelPreset = FEEL_TRUCK;
  m.hullPreset = HULL_BUS;
  m.paintMode = PAINT_FIXED;
  m.isService = true;
  m.fixedColors[0] = 0xb3141b;
  m.wheels[0] = WPR_TRUCK;
  m.suspTravel = .28f;
  m.hornPitch = .72f;
  m.cornering = .76f;
  m.hasSiren = m.isHeavy = m.isTall = m.hasBackBeep = true;
  m.hasHood = false;
  m.towLabel = "Fire Engine Skitch";
  m.spawn.cityWeight = 0.9f;
  m.spawn.hellsWeight = 1.4f;
  m.spawn.njWeight = 0.45f;
  m.spawn.parkedWeight = 0;  // too long for normal curb spaces
  return m;
}

inline void paintSigns() {
  company = gAtlas.add(352, 128, [](Paint &p) {
    p.all(0x97171b);
    p.frame(0xe4b35a, 5, 4);
    p.text("CLINTON", F_COPPER, 34, 176, 98, 0xffe6aa, 304);
    p.text("ENGINE 48", F_ROCK, 57, 176, 48, 0xffd079, 310);
  });
  number = gAtlas.add(144, 96, [](Paint &p) {
    p.all(0xa8161b);
    p.text("48", F_ROCK, 94, 72, 48, 0xffd676, 130);
  });
  rear = gAtlas.add(448, 96, [](Paint &p) {
    p.all(0x99131a);
    p.frame(0xf4c166, 4, 4);
    p.text("KEEP BACK 200 FT", F_COND, 54, 224, 48, 0xffedd4, 404);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  CarDef d = CarBuildT::defOf(VK_BUS);
  for (auto &p : d.plan) p = {p.x*.66f, p.y*.92f};
  d.sh = d.ctr = {{-3.74f, 2.26f}, {.38f, 2.26f}, {.62f, 1.85f}, {3.74f, 1.85f}};
  d.A[0] = {3.53f, 1.85f}; d.A[1] = {3.50f, 2.26f}; d.A[2] = {3.48f, 2.78f};
  d.C[0] = {.53f, 1.85f}; d.C[1] = {.53f, 2.26f}; d.C[2] = {.53f, 2.78f};
  d.axF = spec().axF;
  d.axR = spec().axR;
  d.wy = spec().wheelR;
  d.ra = .55f;
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  const Finish ivory = S(0xf4efe0, M_PAINT, .34f), gold = S(0xe4af4a, M_PAINT, .35f);
  const Finish red = S(0xa40812, M_PLAIN, .16f), sign = S(0xffffff, M_SIGN, .35f);
  MB m(&b.o.body), front(&b.o.part[VP_BUMP_F]), back(&b.o.part[VP_BUMP_R]), glass(&b.o.pane[VP_GLASS_F]);
  b.o.head = {3.59f, 1.12f, .85f};
  b.o.tail = {-3.56f, 1.15f, .96f};
  b.o.floorY = 1.09f;
  b.o.roofY = 2.77f;
  b.o.helmR = .22f;
  b.o.helmTilt = .86f;
  b.setHelm(.47f, .33f);
  b.seats({b.s.seat, {1.19f, 1.52f, 0}}, .87f);

  // The frame stays inboard of the tires. Leave the lower bays open at both axles.
  m.st = b.pan;
  m.box({0, .74f, 0}, {3.51f, .31f, .66f});
  for (float x : {b.s.axF, b.s.axR}) m.cyl({x, .46f, -.91f}, {x, .46f, .91f}, .085f, .085f, 8);
  m.st = b.paint;
  m.bbox({-3.54f, .50f, -1.14f}, {-2.65f, 1.12f, 1.14f});
  m.bbox({-1.43f, .50f, -1.14f}, {1.25f, 1.12f, 1.14f});
  m.bbox({2.47f, .50f, -1.14f}, {3.54f, 1.12f, 1.14f});
  m.roundBox({-1.56f, 1.69f, 0}, {1.99f, .59f, 1.15f}, .036f);
  m.roundBox({2.00f, 1.46f, 0}, {1.55f, .36f, 1.15f}, .04f);
  m.box({.52f, 2.29f, 0}, {.06f, .53f, 1.14f});
  m.st = b.trim;
  m.box({3.37f, 1.81f, 0}, {.17f, .07f, 1.10f});
  m.box({3.51f, 2.31f, 0}, {.035f, .47f, .033f});
  m.st = ivory;
  m.roundBox({2, 2.8f, 0}, {1.56f, .10f, 1.17f}, .075f);
  m.st = b.trim;
  m.box({2.99f, 2.94f, 0}, {.16f, .04f, .97f});
  front.st = back.st = b.chrome;
  front.roundBox({3.61f, .62f, 0}, {.17f, .16f, 1.18f}, .04f);
  back.box({-3.64f, .49f, 0}, {.14f, .065f, 1.17f});
  b.o.plate[0] = mTrans({3.79f, .62f, 0}) * mQuat(qaxis({0, 1, 0}, PI/2));
  b.o.plate[1] = mTrans({-3.56f, .72f, 0}) * mQuat(qaxis({0, 1, 0}, -PI/2));
  b.o.plateOn[0] = VP_BUMP_F;
  m.st = b.chrome;
  m.roundBox({3.555f, 1.26f, 0}, {.04f, .455f, .58f}, .03f);
  m.st = b.dark;
  m.box({3.60f, 1.26f, 0}, {.01f, .41f, .54f});
  m.st = b.chrome;
  for (int i = -6; i <= 6; i++) m.box({3.62f, 1.26f + i*.061f, 0}, {.018f, .014f, .54f});
  m.st = sign;
  m.quadUV({3.645f, 1.1f, .24f}, {3.645f, 1.1f, -.24f}, {3.645f, 1.42f, -.24f}, {3.645f, 1.42f, .24f}, number);
  m.quadUV({-3.56f, .99f, -.77f}, {-3.56f, .99f, .77f}, {-3.56f, 1.32f, .77f}, {-3.56f, 1.32f, -.77f}, rear);

  // Rear hose access with a company plate, chrome grab rails and folding steps.
  m.st = b.trim;
  m.box({-3.553f, 1.81f, 0}, {.012f, .412f, .815f});
  m.st = b.alu;
  m.box({-3.57f, 1.81f, 0}, {.014f, .38f, .78f});
  if (b.hi) {
    m.st = b.chrome;
    for (int i = -4; i <= 4; i++) m.box({-3.589f, 1.81f + .08f*i, 0}, {.006f, .008f, .78f});
  }
  m.st = sign;
  m.quadUV({-3.60f, 1.57f, -.66f}, {-3.60f, 1.57f, .66f}, {-3.60f, 2.05f, .66f}, {-3.60f, 2.05f, -.66f}, company);

  for (float s : {-1.f, 1.f}) {
    m.st = b.chrome;
    m.box({-3.63f, .78f, s*.63f}, {.09f,.033f,.135f});
    m.cyl({-3.62f, 1.61f, s*.98f}, {-3.62f, 2.19f, s*.98f}, .022f, .022f, 8);
    for (float y : {1.61f, 2.19f}) m.box({-3.58f, y, s*.98f}, {.05f, .018f, .022f});
    // Split windshield, sliding side glass and separate hinged front doors.
    glass.st = b.pane;
    glass.quad({3.51f, 1.85f, s*.55f+.52f}, {3.51f, 1.85f, s*.55f-.52f},
               {3.49f, 2.73f, s*.55f-.52f}, {3.49f, 2.73f, s*.55f+.52f});
    m.st = ivory;
    for (float x : {.62f, 1.69f, 2.42f, 3.46f}) m.box({x, 2.26f, s*1.085f}, {.055f, .46f, .066f});
    m.box({2.05f, 1.824f, s*1.11f}, {1.46f, .035f, .044f});
    MB side(&b.o.pane[s < 0 ? VP_GLASS_L : VP_GLASS_RT]), window(&b.o.dpane[s < 0 ? 0 : 1]);
    side.st = window.st = b.pane;
    side.quad({1.52f-s*.93f, 1.85f, s*1.12f}, {1.52f+s*.93f, 1.85f, s*1.12f},
              {1.52f+s*.93f, 2.71f, s*1.12f}, {1.52f-s*.93f, 2.71f, s*1.12f});
    window.quad({2.94f-s*.48f, 1.85f, s*1.12f}, {2.94f+s*.48f, 1.85f, s*1.12f},
                {2.94f+s*.48f, 2.71f, s*1.12f}, {2.94f-s*.48f, 2.71f, s*1.12f});
    const int part = s < 0 ? VP_DOOR_FL : VP_DOOR_FR;
    b.o.pivot[part] = {3.43f, 1.51f, s*1.16f};
    MB door(&b.o.part[part]);
    door.st = b.paint;
    door.box({2.95f, 1.33f, s*1.148f}, {.48f, .47f, .012f});
    door.st = sign;
    door.quadUV({2.95f-s*.38f, 1.07f, s*1.166f}, {2.95f+s*.38f, 1.07f, s*1.166f},
                {2.95f+s*.38f, 1.57f, s*1.166f}, {2.95f-s*.38f, 1.57f, s*1.166f}, number);
    door.st = b.chrome;
    door.box({2.61f, 1.65f, s*1.174f}, {.09f, .025f, .018f});
    door.box({3.37f, 1.97f, s*1.23f}, {.023f, .022f, .14f});
    door.st = b.trim;
    door.roundBox({3.37f, 2.12f, s*1.36f}, {.052f, .18f, .095f}, .03f);
    m.st = b.trim;
    m.cyl({3.54f, 1.91f, s*.91f}, {3.54f, 2.31f, s*.47f}, .015f, .015f, 6);
    m.st = ivory;
    m.box({1.96f, 1.725f, s*1.164f}, {1.52f, .055f, .008f});
    m.st = gold;
    m.box({1.96f, 1.635f, s*1.164f}, {1.52f, .014f, .008f});
    m.st = sign;
    m.quadUV({1.36f-s*.68f, 1.15f, s*1.157f}, {1.36f+s*.68f, 1.15f, s*1.157f},
             {1.36f+s*.68f, 1.59f, s*1.157f}, {1.36f-s*.68f, 1.59f, s*1.157f}, company);

    // Polished fender lips, running boards and roll-up equipment lockers.
    m.st = b.chrome;
    for (float x : {b.s.axF, b.s.axR}) {
      m.box({x, 1.099f, s*1.145f}, {.64f, .045f, .056f});
      for (float a : {-1.f, 1.f}) m.box({x + a*.614f, .81f, s*1.145f}, {.032f, .26f, .05f});
    }
    m.box({-.09f, .51f, s*1.13f}, {1.30f, .045f, .095f});
    for (float y : {.51f, .79f}) m.box({2.95f, y, s*1.145f}, {.45f, .037f, .065f});
    for (float x : {-3.09f, -2.06f, -1.03f}) {
      float w = x == -2.06f ? .64f : .36f;
      float low = x == -2.06f ? 1.18f : .62f;
      m.st = b.trim;
      m.box({x, (low+2.10f)*.5f, s*1.15f}, {w, (2.10f-low)*.5f, .012f});
      m.st = b.alu;
      m.box({x, (low+2.10f)*.5f, s*1.165f}, {w-.03f, (2.04f-low)*.5f, .01f});
      if (b.hi) {
        m.st = b.chrome;
        for (float y = low+.09f; y < 2.07f; y += .085f) m.box({x, y, s*1.18f}, {w-.03f, .006f, .005f});
        m.st = b.trim;
        m.box({x, low+.13f, s*1.19f}, {.14f, .036f, .012f});
      }
    }
    m.st = b.trim;
    m.box({-.11f, 1.36f, s*1.15f}, {.49f, .75f, .016f});
    if (b.hi) {
      for (float x : {-.39f, -.11f, .17f}) {
        for (float y : {1.49f, 1.82f}) {
          m.st = b.chrome;
          m.cyl({x,y,s*1.16f}, {x,y,s*1.195f}, .112f, .112f, 12);
          m.st = ivory;
          m.cyl({x,y,s*1.19f}, {x,y,s*1.20f}, .087f, .087f, 12);
          m.st = b.dark;
          m.cyl({x,y,s*1.21f}, {x+.04f,y+.05f,s*1.21f}, .009f, .009f, 5);
        }
        m.st = b.chrome;
        m.cyl({x,.99f,s*1.16f}, {x,.99f,s*1.25f}, .125f, .097f, 10);
        m.st = red;
        m.cyl({x,.99f,s*1.25f}, {x,.99f,s*1.27f}, .08f, .08f, 8);
      }
    }
    // Red/white alternating lightbar, front strobes, rear beacons and road lamps.
    MB flash(&b.o.lit[s < 0 ? LT_RED : LT_BLUE]), head(&b.o.lit[s < 0 ? LT_HEAD_L : LT_HEAD_R]);
    MB brake(&b.o.lit[LT_BRAKE]), tail(&b.o.lit[LT_TAIL]), turn(&b.o.lit[s < 0 ? LT_IND_L : LT_IND_R]);
    auto beacon = [&](vec3 p, vec3 size) {
      m.st = red;
      m.roundBox(p, size, .025f);
      flash.st = S(s < 0 ? 0xff2318 : 0xfff4e4, M_GLOW, .24f, .85f);
      flash.roundBox(p, size + vec3{.005f,.005f,.005f}, .025f);
    };
    beacon({2.99f, 3.055f, s*.61f}, {.14f,.09f,.35f});
    beacon({-3.39f, 2.36f, s*.98f}, {.13f,.095f,.13f});
    beacon({3.56f, 1.5f, s*.85f}, {.04f,.092f,.19f});
    m.st = b.chrome;
    m.box({3.55f, 1.12f, s*.86f}, {.038f,.16f,.245f});
    for (float z : {.75f, .97f}) {
      m.st = ivory;
      m.box({3.595f, 1.12f, s*z}, {.012f,.094f,.092f});
      head.st = S(0xfff1cc, M_GLOW, .3f, .85f);
      head.box({3.61f, 1.12f, s*z}, {.01f,.095f,.093f});
    }
    m.st = red;
    m.box({-3.56f, 1.13f, s*.97f}, {.03f,.20f,.105f});
    brake.st = tail.st = S(0xff241a, M_GLOW, .3f, .76f);
    brake.box({-3.60f, 1.2f, s*.97f}, {.01f,.12f,.1f});
    tail.box({-3.60f, 1.00f, s*.97f}, {.01f,.061f,.1f});
    m.st = S(0xd07814, M_PLAIN, .24f);
    turn.st = S(0xff9612, M_GLOW, .3f, .7f);
    for (float x : {-3.56f, 3.56f}) {
      float y = x < 0 ? 1.45f : .87f;
      m.box({x,y,s*.97f}, {.036f,.06f,.10f});
      turn.box({x,y,s*.97f}, {.04f,.062f,.102f});
    }
  }
  m.st = ivory;
  m.box({2.99f, 3.05f, 0}, {.14f,.08f,.26f});
  // Stacked canvas lines in the open bed, retaining straps, ladder and deck gun.
  for (int i = 0; i < 6; i++) {
    float z = -.89f + .205f*i;
    m.st = S(i < 3 ? 0xd5ab5f : 0xb98338, M_CLOTH, .86f);
    for (int j = 0; j < 3; j++) m.roundBox({-1.81f, 2.32f+j*.081f, z}, {1.67f,.04f,.10f}, .034f);
  }
  for (float x : {-3.01f, -1.52f, -.44f}) {
    m.st = b.trim;
    m.box({x, 2.40f, -.375f}, {.04f,.129f,.64f});
    m.box({x, 2.37f, .684f}, {.055f,.095f,.32f});
  }
  m.st = b.alu;
  for (float z : {.41f, .96f}) m.box({-1.56f, 2.51f, z}, {1.96f,.075f,.038f});
  for (int i = 0; i < 13; i++) m.cyl({-3.4f+i*.30f,2.51f,.41f}, {-3.4f+i*.30f,2.51f,.96f}, .026f,.026f, 8);
  m.st = b.chrome;
  m.tube({{.15f,2.27f,0}, {.15f,2.77f,0}, {-.12f,2.90f,0}}, .085f, 10);
  m.st = b.trim;
  m.cyl({-.12f,2.90f,0}, {-.43f,3.05f,0}, .12f,.075f, 12);
}
}  // namespace veh_ext_firetruck
