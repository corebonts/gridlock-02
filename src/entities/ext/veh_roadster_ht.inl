// ============================================================================
//  Extension Vehicle: Stradmann 500R HT (VK_ROADSTER_HT)
//
//  The 500R with its removable aluminium hardtop on for the winter: a slim
//  roof, thin pillars and a large rear window. The shell is in veh_roadster.inl.
// ============================================================================

namespace veh_ext_roadster_ht {

inline VehSpec spec() {
  VehSpec s = veh_ext_roadster::spec();
  s.name = "Stradmann 500R HT";
  s.mass = 1825;
  s.value = 56000;
  return s;
}

inline VehExtMeta meta() {
  VehExtMeta m = veh_ext_roadster::meta();
  m.slug = "roadster_ht";
  m.towLabel = "Hardtop Skitch";
  m.spawn.cityWeight = 1.6f;
  m.spawn.hellsWeight = 1.0f;
  m.spawn.njWeight = 1.6f;
  m.spawn.parkedWeight = 0.032f;
  m.spawn.nightMult = 1.2f;
  return m;
}

inline void paintSigns() {}  // shares the roadster's badge

template <class CarBuildT>
inline CarDef makeDef() {
  return veh_ext_roadster::shell<CarBuildT>(true);
}

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  veh_ext_roadster::dress(b, true);
  b.glasshouse({{{0, .05f, 0}, {2, -.440f, -.405f}, 0}, {{2, -.490f, -.450f}, {1, .20f, 0}, -1}}, .865f, .925f, b.chrome, b.trim);
  b.shelf(-.62f, .865f, .74f);
}

}  // namespace veh_ext_roadster_ht
