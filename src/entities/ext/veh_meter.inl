// Short wheelbase curb patrol car. Amber beacon and unit number for the dispatcher.
namespace veh_ext_meter {
inline vec4 badge, number;

inline VehSpec spec() {
  return {"Meter Patrol", VC_CAR, {1.95f, .72f, .84f}, .86f, .29f, .18f, 1.22f, -1.20f, .72f,
          1020, 72, 39, .98f, .92f, .66f, .50f, 1, 4, {.05f, .58f, -.33f}, {.15f, 0, -1.4f}, 7500};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "meter";
  m.audioBase = AUDIO_COMPACT;
  m.feelPreset = FEEL_COMPACT;
  m.hullPreset = HULL_HATCH;
  m.paintMode = PAINT_FIXED;
  m.isService = true;
  m.fixedColors[0] = 0xeef0f2;
  m.wheels[0] = WPR_COVER;
  m.hornPitch = 1.18f;
  m.hasTrunk = true;
  m.towLabel = "Meter Patrol Skitch";
  m.spawn.cityWeight = 2.2f;
  m.spawn.hellsWeight = 1.5f;
  m.spawn.njWeight = .25f;
  m.spawn.parkedWeight = 0.020f;
  m.spawn.allowBridge = m.spawn.allowEastRiverDr = false;
  m.spawn.workHoursOnly = true;
  m.spawn.nightMult = .20f;
  return m;
}

inline void paintSigns() {
  badge = gAtlas.add(384, 112, [](Paint &p) {
    p.all(0x193e6b);
    p.fill(0xf2ab27, 0, 0, 384, 12);
    p.ring(0xffc241, 53, 61, 38, 6);
    p.text("P", F_HELV, 63, 53, 61, 0xffffff);
    p.text("PARKING", F_IMPACT, 56, 235, 78, 0xffffff, 252);
    p.text("ENFORCEMENT", F_HELV, 28, 235, 34, 0xffcc53, 248);
  });
  number = gAtlas.add(160, 80, [](Paint &p) {
    p.all(0x193e6b);
    p.text("M-26", F_COND, 60, 80, 40, 0xffffff, 144);
  });
}

template <class CarBuildT>
inline CarDef makeDef() { return CarBuildT::defOf(VK_COMPACT); }

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  b.compact();
  for (int s : {-1, 1}) {
    b.decal(b.o.part[s < 0 ? VP_DOOR_FL : VP_DOOR_FR], b.sh.uOf(.31f), .635f, .986f, .255f, badge, s);
    b.decal(b.o.body, b.sh.uOf(-1.22f), .75f, .34f, .14f, number, s);
  }
  MB m(&b.o.body);
  vec3 p = b.sh.roof(.42f, 0);
  m.st = b.trim;
  m.roundBox(p + vec3{0, .04f, 0}, {.115f, .04f, .44f}, .021f);
  m.st = S(0xd47e10, M_GLOW, .21f, .24f);
  for (float z : {-.27f, .27f}) m.roundBox(p + vec3{0, .13f, z}, {.103f, .054f, .157f}, .03f);
  m.st = b.alu;
  m.box(p + vec3{0, .125f, 0}, {.096f, .046f, .11f});
  b.flag(b.o.part[VP_TRUNK], b.on(b.sh.L, .856f, .009f), .30f, .105f, number);
}
}  // namespace veh_ext_meter
