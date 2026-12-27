// The mariners' memorial at the fork in the Battery promenade. A pair
// of crossed bronze armillary rings frames a gilded north star.
inline static vec4 vig_battery_point_plate;
void vig_battery_point_paint() {
  vig_battery_point_plate = gAtlas.add(384, 144, [](Paint &p) {
    p.all(0x273b35);
    p.frame(0xc39556, 6, 4);
    p.text("BATTERY POINT", F_COPPER, 39, 192, 99, 0xffe6b4, 346);
    p.text("TO THE MARINERS OF THIS HARBOR", F_COND, 21, 192, 56, 0xe7bd79, 338);
    p.text("MCMXXIV", F_COPPER, 16, 192, 26, 0xc39556, 180);
  });
}
void vig_battery_point_build(bool nr) {
  const float x = SOUTH_X, z = 2056;
  MB m = mb();
  Finish stone = S(0xc4b49b, M_STONE, .87f, 0, .8f), bronze = S(0x3e7064, M_METAL, .58f), gold = S(0xd49d42, M_METAL, .32f);
  auto base = [&](float a, float b, float r, float s, Finish f) {
    m.st = f;
    m.cyl({x, a, z}, {x, b, z}, r, s, nr ? 48 : 24);
    if (nr) solid(SOL_CYL, {x, 0, z}, {r, 0, r}, 0, a, b, b, SF_CONCRETE);
  };
  base(-.15f, .08f, 18, 18, S(0xb5a490, M_PAVER, .87f));
  base(.08f, .24f, 6, 6, stone);
  base(.24f, .4f, 5.5f, 5.5f, stone);
  base(.4f, .56f, 5, 5, stone);
  base(.56f, 1, 3.8f, 3.6f, bronze);
  extBox({x - 2.25f, 1, z - 2.25f}, {x + 2.25f, 4.3f, z + 2.25f}, stone, SF_CONCRETE, nr);
  base(4.3f, 4.8f, 3.25f, 3, bronze);
  base(4.8f, 10.6f, 2, 1.48f, stone);
  base(10.6f, 11.1f, 1.5f, 2.1f, bronze);
  base(11.1f, 11.4f, 2.1f, 2.1f, gold);
  for (int s : {-1, 1}) {
    sign({x - s * 1.76f, 2, z + s * 2.26f}, {s * 3.52f, 0, 0}, {0, 1.32f, 0}, vig_battery_point_plate, .13f);
    sign({x + s * 2.26f, 2, z + s * 1.76f}, {0, 0, -s * 3.52f}, {0, 1.32f, 0}, vig_battery_point_plate, .13f);
    extGrindLedge({x + s * 14 - .46f, .08f, z - 6}, {x + s * 14 + .46f, .56f, z + 6}, 0x897761, 0x353931, "Mariners' Ledge", nr);
    if (nr) {
      prop(PR_BINOCULARS, {x + s * 5, .08f, z + 15}, -PI / 2);
      for (int t : {-1, 1}) {
        prop(PR_LANTERN, {x + s * 12, .08f, z + t * 10});
        prop(PR_BENCH, {x + s * 4, .08f, z + t * 11}, t > 0 ? 0 : PI);
        extWarmLight({x + s * 3, 3, z + t * 3}, 9);
      }
    }
  }
  vec3 center{x, 15, z};
  for (int k = 0; k < 3; ++k) {
    vec3 u = k == 1 ? vec3{0, 0, 1} : vec3{1, 0, 0}, v = k == 2 ? vec3{0, .4f, .9165f} : vec3{0, 1, 0};
    auto at = [&](float a) { return center + (u * cosf(a) + v * sinf(a)) * (k == 2 ? 3.9f : 3.64f); };
    int count = nr ? 48 : 24;
    for (int i = 0; i < count; ++i) {
      float a = i * TAU / count;
      m.st = k == 2 ? gold : bronze;
      strut(m, at(a), at(a + TAU / count), .28f, .23f);
      if (k == 2 && i % (count / 12) == 0) m.ball(at(a), {.23f, .23f, .23f}, 6, 4);
    }
  }
  m.st = bronze;
  m.cyl(center - vec3{0, 3.65f, 0}, center + vec3{0, 4.4f, 0}, .09f, .09f, 8);
  m.st = gold;
  m.ball(center, {.85f, .85f, .85f}, 12, 8);
  for (int i = 0; i < 8; ++i) {
    float a = i * TAU / 8;
    m.cyl(center, center + vec3{cosf(a), sinf(a), 0} * (i % 2 ? 1.66f : 2.72f), .66f, .02f, 6);
  }
  if (nr) extWarmLight(center, 12, {1.45f, .99f, .41f});
}
