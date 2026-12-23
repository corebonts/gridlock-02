namespace veh_ext_falcon {

inline vec4 tDecal;

inline VehSpec spec() {
  return {"Falcon S-300",
          VC_AIRCRAFT,
          {3.6f, 1.f, 4.2f},
          1.35f,
          .30f,
          .23f,
          1.872f,
          -.85f,
          1.25f,
          850,
          250,
          89,
          1,
          1,
          .6f,
          .55f,
          0,
          1,
          {.65f, 1.35f, 0},
          {0, 0, -5.05f},
          0};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "falcon";
  m.audioBase = AUDIO_SPORT;
  m.feelPreset = FEEL_SEDAN;
  m.hullPreset = HULL_SEDAN;
  m.paintMode = PAINT_CIVIL;
  m.wheels[0] = WPR_COVER;
  m.wheelCount = 1;
  m.suspTravel = 0.24f;
  m.hornPitch = 1.0f;
  m.towLabel = "falcon Skitch";
  m.spawn.cityWeight = m.spawn.hellsWeight = m.spawn.njWeight = m.spawn.parkedWeight = 0;
  return m;
}

inline void paintSigns() {
  tDecal = gAtlas.add(384, 96, [](Paint& p) {
    p.all(0xf2f0e8);
    p.text("FALCON", F_COND, 44, 192, 48, 0x1a222a, 350);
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
  buildAircraft(b, spec(), false, false);
}
}  // namespace veh_ext_falcon
