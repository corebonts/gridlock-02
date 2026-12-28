namespace veh_ext_jetski {

inline vec4 tDecal;

inline VehSpec spec() {
  return {"Wave Dart",
          VC_BOAT,
          {1.56f, .52f, .61f},
          .36f,
          .20f,
          .16f,
          .8f,
          -.8f,
          .45f,
          290,
          95,
          23,
          1,
          1,
          .85f,
          .24f,
          0,
          2,
          {-.46f, .70f, 0},
          {-.3f, .4f, -1.1f},
          6800};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "jetski";
  m.audioBase = AUDIO_SPORT;
  m.feelPreset = FEEL_SPORT;
  m.hullPreset = HULL_HATCH;
  m.paintMode = PAINT_FIXED;
  m.fixedColors[0] = 0x1b7a7e;
  m.fixedColors[1] = 0xb82424;
  m.fixedColors[2] = 0x1f4a8a;
  m.fixedColors[3] = 0xe2ae1a;
  m.fixedColorCount = 4;
  m.wheels[0] = WPR_COVER;
  m.wheelCount = 1;
  m.suspTravel = 0.12f;
  m.hornPitch = 1.35f;
  m.towLabel = "Wave Dart Tow";
  m.spawn.cityWeight = m.spawn.hellsWeight = m.spawn.njWeight = m.spawn.parkedWeight = 0;
  return m;
}

inline void paintSigns() {
  tDecal = gAtlas.add(256, 64, [](Paint& p) {
    p.all(0xf2f0ea);
    p.text("WAVE DART", F_COND, 30, 128, 32, 0x162436, 230);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  return CarBuildT::defOf(VK_COMPACT);
}

template <class CarBuildT>
inline void buildArt(CarBuildT& b) {
  buildWatercraft(b, spec(), 0);
}
}  // namespace veh_ext_jetski
