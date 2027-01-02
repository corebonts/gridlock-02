// Tamarack four-wheel drive with a brush guard, roof work lights and a rescue basket.
namespace veh_ext_parks {
inline vec4 badge, unit;

inline VehSpec spec() {
  return {"Parks Ranger", VC_CAR, {2.52f, .88f, 1.02f}, 1.12f, .40f, .26f, 1.52f, -1.50f, .86f,
          2630, 220, 46, .96f, .90f, .56f, .74f, .5f, 5, {.25f, .92f, -.42f}, {.40f, 0, -1.65f}, 28500};
}

inline VehExtMeta meta() {
  VehExtMeta m;
  m.slug = "parks";
  m.audioBase = AUDIO_SUV;
  m.feelPreset = FEEL_SUV;
  m.hullPreset = HULL_SUV;
  m.paintMode = PAINT_FIXED;
  m.isService = true;
  m.fixedColors[0] = 0x174c38;
  m.wheels[0] = WPR_SIX;
  m.suspTravel = .29f;
  m.hornPitch = .89f;
  m.isTall = m.hasRearDoors = m.hasTrunk = true;
  m.towLabel = "Ranger Skitch";
  m.spawn.cityWeight = 0.7f;
  m.spawn.hellsWeight = 0.5f;
  m.spawn.njWeight = 0.4f;
  m.spawn.parkedWeight = 0.012f;
  m.spawn.nightMult = .55f;
  return m;
}

inline void paintSigns() {
  badge = gAtlas.add(352, 128, [](Paint &p) {
    p.all(0xf6ebcb);
    p.frame(0xc69b4c, 4, 6);
    p.disc(0x174c38, 64, 64, 47);
    p.fill(0xf6ebcb, 60, 29, 8, 24);
    for (float y : {42.f, 59.f, 76.f})
      p.poly(0xf6ebcb, {{64, y + 28}, {64 - (105-y)*.5f, y}, {64 + (105-y)*.5f, y}});
    p.text("PARKS", F_ROCK, 58, 225, 83, 0x174c38, 194);
    p.text("CITY RANGER", F_HELV, 24, 225, 33, 0x174c38, 190);
  });
  unit = gAtlas.add(192, 64, [](Paint &p) {
    p.all(0x174c38);
    p.text("UNIT 07", F_COND, 49, 96, 32, 0xffe6ac, 180);
  });
}

template <class CarBuildT>
inline CarDef makeDef() { return CarBuildT::defOf(VK_SUV); }

template <class CarBuildT>
inline void buildArt(CarBuildT &b) {
  b.suv();
  MB guard(&b.o.part[VP_BUMP_F]), rack(&b.o.body);
  guard.st = b.trim;
  for (int s : {-1, 1}) {
    b.decal(b.o.part[s < 0 ? VP_DOOR_FL : VP_DOOR_FR], b.sh.uOf(.45f), .86f, .80f, .29f, badge, s);
    b.decal(b.o.part[s < 0 ? VP_DOOR_RL : VP_DOOR_RR], b.sh.uOf(-.50f), .85f, .46f, .15f, unit, s);
    guard.tube({{2.41f, .43f, s*.41f}, {2.58f, .49f, s*.41f}, {2.58f, 1.02f, s*.41f}, {2.42f, 1.05f, s*.41f}}, .036f, 8);
  }
  for (float y : {.65f, .98f}) guard.cyl({2.56f, y, -.77f}, {2.56f, y, .77f}, .024f, .024f, 8);

  const vec3 p = b.sh.roof(.51f, 0) + vec3{0, .068f, 0};
  rack.st = b.trim;
  rack.box(p, {.79f, .025f, .54f});
  for (float s : {-1.f, 1.f}) {
    rack.box(p + vec3{0, .065f, s*.53f}, {.79f, .055f, .015f});
    rack.box(p + vec3{s*.78f, .065f, 0}, {.015f, .055f, .52f});
    vec3 lamp = p + vec3{.80f, .08f, s*.39f};
    rack.cyl(lamp, lamp + vec3{.08f, 0, 0}, .085f, .085f, 12);
    rack.st = b.chrome;
    rack.cyl(lamp + vec3{.08f, 0, 0}, lamp + vec3{.09f, 0, 0}, .074f, .074f, 12);
    MB lit(&b.o.lit[s < 0 ? LT_HEAD_L : LT_HEAD_R]);
    lit.st = S(0xfff1cd, M_GLOW, .3f, .7f);
    lit.cyl(lamp + vec3{.09f, 0, 0}, lamp + vec3{.095f, 0, 0}, .072f, .072f, 12);
    rack.st = b.trim;
  }
  rack.st = S(0xc57629, M_CLOTH, .78f);
  rack.roundBox(p + vec3{-.21f, .112f, .15f}, {.46f, .09f, .25f}, .07f);
  rack.st = b.trim;
  for (float x : {-.48f, .06f}) rack.box(p + vec3{x, .12f, .15f}, {.028f, .09f, .26f});
}
}  // namespace veh_ext_parks
