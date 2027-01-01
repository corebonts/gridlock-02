namespace veh_ext_heli {

inline vec4 tName, tReg;

inline VehSpec spec() {
  return {"Kestrel H-4",
          VC_AIRCRAFT,
          {4.6f, .95f, 1.f},
          1.45f,
          .30f,
          .23f,
          2.2f,
          -.55f,
          1.05f,
          1450,
          310,
          58,
          1,
          1,
          .6f,
          .55f,
          0,
          1,
          {1.50f, 1.02f, -.36f},
          {1.4f, 0, -2.05f},
          0};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "heli";
  m.audioBase = AUDIO_TRUCK;
  m.feelPreset = FEEL_SEDAN;
  m.hullPreset = HULL_SEDAN;
  m.paintMode = PAINT_FIXED;
  m.fixedColors[0] = 0x8e1f1c;  // oxide red, harbor blue, bottle green: parked ones are given theirs by AirTraffic::stands()
  m.fixedColors[1] = 0x1f4a8a;
  m.fixedColors[2] = 0x1f4a38;
  m.fixedColorCount = 3;
  m.wheels[0] = WPR_COVER;
  m.wheelCount = 1;
  m.suspTravel = 0.24f;
  m.hornPitch = 1.0f;
  m.isService = true;
  m.towLabel = "heli Skitch";
  m.spawn.cityWeight = m.spawn.hellsWeight = m.spawn.njWeight = m.spawn.parkedWeight = 0;
  return m;
}

inline void paintSigns() {
  tName = gAtlas.add(448, 76, [](Paint& p) { p.text("KESTREL", F_FUTURA, 66, 224, 38, 0xf2efe8, 440); });
  tReg = gAtlas.add(384, 76, [](Paint& p) { p.text("N402KH", F_COND, 72, 192, 38, 0xf2efe8, 376); });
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
  Airframe<CarBuildT>(b, VEH[VK_HELI], 0x2c3a42).helicopter(tName, tReg, LawSigns::side, LawSigns::tail);
}
}  // namespace veh_ext_heli
