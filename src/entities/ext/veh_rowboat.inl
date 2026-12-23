namespace veh_ext_rowboat {

inline vec4 tDecal;

inline VehSpec spec() {
  return {"Park Rowboat",
          VC_BOAT,
          {1.80f, .38f, .68f},
          .26f,
          .16f,
          .14f,
          .8f,
          -.8f,
          .50f,
          140,
          18,
          5.2f,
          1,
          1,
          .95f,
          .18f,
          0,
          2,
          {-.12f, .28f, 0},
          {0, .3f, -1.15f},
          1800};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "rowboat";
  m.audioBase = AUDIO_SEDAN;
  m.feelPreset = FEEL_COMPACT;
  m.hullPreset = HULL_HATCH;
  m.paintMode = PAINT_FIXED;
  m.fixedColors[0] = 0x2a6a4a;
  m.fixedColors[1] = 0xb8342a;
  m.fixedColors[2] = 0x2a5a8a;
  m.fixedColors[3] = 0xc88a2a;
  m.fixedColorCount = 4;
  m.wheels[0] = WPR_COVER;
  m.wheelCount = 1;
  m.suspTravel = 0.10f;
  m.hornPitch = 1.2f;
  m.towLabel = "Park Rowboat";
  m.spawn.cityWeight = m.spawn.hellsWeight = m.spawn.njWeight = m.spawn.parkedWeight = 0;
  return m;
}

inline void paintSigns() {
  tDecal = gAtlas.add(256, 64, [](Paint& p) {
    p.all(0xf0ece0);
    p.text("LOEB BOATHOUSE", F_COND, 24, 128, 32, 0x2a4a36, 236);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  return CarBuildT::defOf(VK_COMPACT);
}

template <class CarBuildT>
inline void buildArt(CarBuildT& b) {
  buildWatercraft(b, spec(), 4);
}
}  // namespace veh_ext_rowboat
