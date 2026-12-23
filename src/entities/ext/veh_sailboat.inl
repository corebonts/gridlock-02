namespace veh_ext_sailboat {

inline vec4 tDecal;

inline VehSpec spec() {
  return {"Harbor Sloop",
          VC_BOAT,
          {3.40f, 1.25f, 1.23f},
          .62f,
          .24f,
          .18f,
          1.7f,
          -1.7f,
          .95f,
          1650,
          75,
          11.5f,
          1,
          1,
          .58f,
          .34f,
          0,
          4,
          {-2.05f, .64f, .44f},
          {-1.8f, .7f, -1.75f},
          29000};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "sailboat";
  m.audioBase = AUDIO_SEDAN;
  m.feelPreset = FEEL_SEDAN;
  m.hullPreset = HULL_SEDAN;
  m.paintMode = PAINT_FIXED;
  m.fixedColors[0] = 0x1d3557;
  m.fixedColors[1] = 0x224a38;
  m.fixedColors[2] = 0x7a1f24;
  m.fixedColors[3] = 0x3b5872;
  m.fixedColorCount = 4;
  m.wheels[0] = WPR_COVER;
  m.wheelCount = 1;
  m.suspTravel = 0.14f;
  m.hornPitch = 0.72f;
  m.towLabel = "Harbor Sloop";
  m.spawn.cityWeight = m.spawn.hellsWeight = m.spawn.njWeight = m.spawn.parkedWeight = 0;
  return m;
}

inline void paintSigns() {
  tDecal = gAtlas.add(320, 64, [](Paint& p) {
    p.all(0xf2f0ea);
    p.text("HARBOR SLOOP", F_COND, 30, 160, 32, 0x162436, 280);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  return CarBuildT::defOf(VK_SEDAN);
}

template <class CarBuildT>
inline void buildArt(CarBuildT& b) {
  buildWatercraft(b, spec(), 3);
}
}  // namespace veh_ext_sailboat
