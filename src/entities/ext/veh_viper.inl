namespace veh_ext_viper {

inline vec4 tName, tNumber, tStar, tClaw;

inline VehSpec spec() {
  return {"Talon J-14",
          VC_AIRCRAFT,
          {7.4f, 1.f, 5.1f},
          1.75f,
          .30f,
          .23f,
          4.35f,
          -1.75f,
          1.45f,
          9000,
          250,
          167,
          1,
          1,
          .6f,
          .55f,
          0,
          1,
          {3.42f, 1.68f, 0},
          {0, 0, -5.95f},
          0};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "viper";
  m.audioBase = AUDIO_TRUCK;
  m.feelPreset = FEEL_SEDAN;
  m.hullPreset = HULL_SEDAN;
  m.paintMode = PAINT_CIVIL;
  m.wheels[0] = WPR_COVER;
  m.wheelCount = 1;
  m.suspTravel = 0.24f;
  m.hornPitch = 1.0f;
  m.towLabel = "viper Skitch";
  m.spawn.cityWeight = m.spawn.hellsWeight = m.spawn.njWeight = m.spawn.parkedWeight = 0;
  return m;
}

inline void paintSigns() {
  tName = gAtlas.add(512, 74, [](Paint& p) { p.text("USS VIGILANCE", F_COND, 66, 256, 37, 0x2c363d, 500); });
  tNumber = gAtlas.add(256, 88, [](Paint& p) { p.text("114", F_IMPACT, 86, 128, 44, 0x2c363d, 250); });
  tStar = gAtlas.add(384, 192, [](Paint& p) {  // subdued star and bars
    const unsigned c = 0x3c474e;
    p.fill(c, 8, 74, 368, 60);
    p.fill(0x8f999e, 18, 84, 348, 40);
    p.disc(c, 192, 96, 92);
    std::vector<vec2> q;
    for (int i = 0; i < 10; i++) {
      const float a = PI / 2 + i * PI / 5, r = i & 1 ? 33.f : 86.f;
      q.push_back({192 + cosf(a) * r, 96 + sinf(a) * r});
    }
    p.poly(0x9fa8ac, q);
  });
  tClaw = gAtlas.add(192, 192, [](Paint& p) {  // three talons
    for (int i = 0; i < 3; i++) {
      const float x = 34 + i * 50.f, y = i == 1 ? 8.f : 26.f;
      p.poly(0x1d2a36, {{x + 22, y + 158}, {x + 44, y + 150}, {x + 42, y + 100}, {x + 26, y + 46}, {x - 6, y}, {x + 6, y + 56}, {x + 12, y + 108}});
    }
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
  return d;
}

template <class CarBuildT>
inline void buildArt(CarBuildT& b) {
  Airframe<CarBuildT>(b, VEH[VK_VIPER], 0x4a4a3c).fighter(tName, tNumber, tStar, tClaw);
}
}  // namespace veh_ext_viper
