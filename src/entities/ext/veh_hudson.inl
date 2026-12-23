namespace veh_ext_hudson {

inline vec4 tDecal;

inline VehSpec spec() {
  return {"Hudson 172",
          VC_AIRCRAFT,
          {4.2f, 1.f, 5.6f},
          1.45f,
          .30f,
          .23f,
          2.184f,
          -.85f,
          1.25f,
          1150,
          250,
          56,
          1,
          1,
          .6f,
          .55f,
          0,
          1,
          {.65f, 1.45f, 0},
          {0, 0, -6.45f},
          0};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "hudson";
  m.audioBase = AUDIO_SEDAN;
  m.feelPreset = FEEL_SEDAN;
  m.hullPreset = HULL_SEDAN;
  m.paintMode = PAINT_CIVIL;
  m.wheels[0] = WPR_COVER;
  m.wheelCount = 1;
  m.suspTravel = 0.24f;
  m.hornPitch = 1.0f;
  m.towLabel = "hudson Skitch";
  m.spawn.cityWeight = m.spawn.hellsWeight = m.spawn.njWeight = m.spawn.parkedWeight = 0;
  return m;
}

inline void paintSigns() {
  tDecal = gAtlas.add(384, 96, [](Paint& p) {
    p.all(0xf2f0e8);
    p.text("HUDSON", F_COND, 44, 192, 48, 0x1a222a, 350);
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
  buildAircraft(b, spec(), false, true);
}
}  // namespace veh_ext_hudson
