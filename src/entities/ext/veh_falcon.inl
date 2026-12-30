namespace veh_ext_falcon {

inline vec4 tName, tReg;

inline VehSpec spec() {
  return {"Merlin S-300",
          VC_AIRCRAFT,
          {3.6f, 1.f, 4.2f},
          1.35f,
          .30f,
          .23f,
          2.25f,
          .30f,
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
          {-.38f, 1.13f, 0},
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
  tName = gAtlas.add(448, 76, [](Paint& p) { p.text("MERLIN", F_IMPACT, 70, 224, 38, 0xb3231b, 440); });
  tReg = gAtlas.add(448, 60, [](Paint& p) { p.text("N300MS", F_COND, 58, 224, 30, 0x18222e, 440); });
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
  Airframe<CarBuildT>(b, VEH[VK_FALCON], 0x38444a).sport(tName, tReg);
}
}  // namespace veh_ext_falcon
