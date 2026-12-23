namespace veh_ext_runabout {

inline vec4 tDecal;

inline VehSpec spec() {
  return {"Hudson Runabout",
          VC_BOAT,
          {2.70f, .68f, 1.08f},
          .46f,
          .24f,
          .18f,
          1.4f,
          -1.4f,
          .85f,
          980,
          150,
          20,
          1,
          1,
          .72f,
          .32f,
          0,
          4,
          {-.44f, .56f, .44f},
          {-.3f, .6f, -1.6f},
          22500};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "runabout";
  m.audioBase = AUDIO_SPORT;
  m.feelPreset = FEEL_SPORT;
  m.hullPreset = HULL_SEDAN;
  m.paintMode = PAINT_FIXED;
  m.fixedColors[0] = 0x1b3c6e;
  m.fixedColors[1] = 0x9e2222;
  m.fixedColors[2] = 0x1e5a3e;
  m.fixedColors[3] = 0x1b7278;
  m.fixedColorCount = 4;
  m.wheels[0] = WPR_COVER;
  m.wheelCount = 1;
  m.suspTravel = 0.14f;
  m.hornPitch = 0.92f;
  m.towLabel = "Runabout Tow";
  m.spawn.cityWeight = m.spawn.hellsWeight = m.spawn.njWeight = m.spawn.parkedWeight = 0;
  return m;
}

inline void paintSigns() {
  tDecal = gAtlas.add(320, 64, [](Paint& p) {
    p.all(0xf2f0ea);
    p.text("HUDSON RUNABOUT", F_COND, 28, 160, 32, 0x162436, 290);
  });
}

template <class CarBuildT>
inline CarDef makeDef() {
  return CarBuildT::defOf(VK_SEDAN);
}

template <class CarBuildT>
inline void buildArt(CarBuildT& b) {
  buildWatercraft(b, spec(), 1);
}
}  // namespace veh_ext_runabout
