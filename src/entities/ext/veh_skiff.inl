namespace veh_ext_skiff {

inline vec4 tDecal;

inline VehSpec spec() {
  return {"Harbor Skiff",
          VC_BOAT,
          {2.80f, .95f, 1.13f},
          .52f,
          .24f,
          .18f,
          1.4f,
          -1.4f,
          .90f,
          1180,
          130,
          16.5f,
          1,
          1,
          .68f,
          .36f,
          0,
          4,
          {-.72f, .98f, -.04f},
          {-.5f, .6f, -1.65f},
          18400};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "skiff";
  m.audioBase = AUDIO_VAN;
  m.feelPreset = FEEL_SEDAN;
  m.hullPreset = HULL_SEDAN;
  m.paintMode = PAINT_FIXED;
  m.fixedColors[0] = 0x3b5872;
  m.fixedColors[1] = 0x224a38;
  m.fixedColors[2] = 0x1d3557;
  m.fixedColors[3] = 0x7a1f24;
  m.fixedColorCount = 4;
  m.wheels[0] = WPR_COVER;
  m.wheelCount = 1;
  m.suspTravel = 0.14f;
  m.hornPitch = 0.85f;
  m.towLabel = "Harbor Skiff";
  m.spawn.cityWeight = m.spawn.hellsWeight = m.spawn.njWeight = m.spawn.parkedWeight = 0;
  return m;
}

inline void paintSigns() {
  tDecal = gAtlas.add(320, 64, [](Paint& p) {
    p.all(0xf0eee6);
    p.text("HARBOR SKIFF", F_COND, 30, 160, 32, 0x162436, 280);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  return CarBuildT::defOf(VK_SEDAN);
}

template <class CarBuildT>
inline void buildArt(CarBuildT& b) {
  buildWatercraft(b, spec(), 2);
}
}  // namespace veh_ext_skiff
