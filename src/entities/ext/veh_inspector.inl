// Buildings Department pool sedan, with a magnetic door placard and survey gear.
namespace veh_ext_inspector {
inline vec4 badge;

inline VehSpec spec() {
  return {"City Inspector", VC_CAR, {2.64f, .62f, .97f}, .80f, .33f, .22f, 1.56f, -1.42f, .80f,
          1720, 150, 48, 1.02f, .95f, .60f, .51f, 0, 5, {.10f, .62f, -.38f}, {.25f, 0, -1.55f}, 12800};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "inspector";
  m.paintMode = PAINT_FIXED;
  m.isService = true;
  m.fixedColors[0] = 0xd8d6cc;
  m.wheels[0] = WPR_POLICE;
  m.hasRearDoors = m.hasTrunk = true;
  m.towLabel = "Inspector Skitch";
  m.spawn.cityWeight = 1.6f;
  m.spawn.hellsWeight = 1.8f;
  m.spawn.njWeight = 0.8f;
  m.spawn.parkedWeight = 0.018f;
  m.spawn.workHoursOnly = true;
  m.spawn.nightMult = .35f;
  return m;
}

inline void paintSigns() {
  badge = gAtlas.add(384, 136, [](Paint &p) {
    p.all(0x203857);
    p.frame(0xd8b679, 5, 3);
    for (int i = 0; i < 3; i++)
      p.fill(0xe4bc74, 25 + i*25, 30, 21, i == 1 ? 80 : i == 0 ? 53 : 39);
    p.text("BUILDINGS", F_COND, 48, 237, 87, 0xfff5dc, 244);
    p.text("CITY INSPECTOR", F_HELV, 23, 237, 40, 0xe4bc74, 244);
  });
}

template <class CarBuildT>
inline CarDef makeDef() { return CarBuildT::defOf(VK_SEDAN); }

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  b.sedan();
  for (int s : {-1, 1}) {
    b.decal(b.o.part[s < 0 ? VP_DOOR_FL : VP_DOOR_FR], b.sh.uOf(.46f), .673f, .76f, .266f, badge, s);
  }
  // A removable two-bar rack with a capped tube of building plans and a folded tripod.
  MB m(&b.o.body);
  const vec3 roof = b.sh.roof(.5f, 0);
  m.st = b.trim;
  for (float x : {-.43f, .43f}) {
    for (float z : {-.55f, .55f}) m.box(roof + vec3{x, -.01f, z}, {.06f, .07f, .04f});
    m.box(roof + vec3{x, .056f, 0}, {.033f, .02f, .69f});
  }
  auto rail = [&](float y, float z, float r, Finish f) {
    const vec3 p = roof + vec3{0, y, z};
    m.st = f;
    m.cyl(p - vec3{.82f, 0, 0}, p + vec3{.82f, 0, 0}, r, r, 12);
    m.st = b.trim;
    for (float x : {-.82f, -.43f, .43f, .82f})
      m.cyl(p + vec3{x-.024f, 0, 0}, p + vec3{x+.024f, 0, 0}, r+.008f, r+.008f, 12);
  };
  rail(.148f, .36f, .074f, S(0xb9bdbb, M_PLAIN, .58f));
  for (float z : {-.24f, -.31f, -.38f}) rail(.105f, z, .029f, S(0xd68923, M_PAINT, .4f));
}
}  // namespace veh_ext_inspector
