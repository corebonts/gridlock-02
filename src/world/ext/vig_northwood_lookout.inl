inline static vec4 vig_northwood_lookout_sign;
void vig_northwood_lookout_paint() {
  vig_northwood_lookout_sign = gAtlas.add(384, 112, [](Paint &p) {
    p.all(0x193e34);
    p.frame(0xd9bf82, 5, 3);
    p.text("NORTHWOOD PARK", F_COPPER, 34, 192, 71, 0xfff1d8, 348);
    p.text("PALISADE OVERLOOK   *   WEST TRAIL", F_COND, 19, 192, 24, 0xf3cb7e, 346);
  });
}
void vig_northwood_lookout_build(bool nr) {
  const float x = 510, z = -2120, y = terrainY(x, z) + .14f;
  extBox({x - 10, y - 1, z - 6}, {x + 10, y, z + 6}, S(0xa69b88, M_PAVER, .87f), SF_CONCRETE, nr);
  MB m = mb();
  for (float s : {-1.f, 1.f}) {
    extGrindLedge({x - 10, y, z + s * 5 - .43f}, {x + 9, y + .56f, z + s * 5 + .43f}, 0x81796a, 0x414844, "West Trail", nr);
    if (nr) {
      prop(PR_BINOCULARS, {x - 8, y, z + s * 3}, PI);
      prop(PR_BENCH, {x + 4, y, z + s * 3}, s > 0 ? PI : 0);
      prop(PR_LANTERN, {x + 8, y, z + s * 3});
      extWarmLight({x + 8, y + 3, z + s * 3}, 13);
    }
    m.st = S(0x594637, M_WOOD, .9f);
    m.box({x + s * 2, y + 1.44f, z - 4}, {.12f, 1.44f, .14f});
  }
  m.box({x, y + 2.03f, z - 4}, {2.55f, .81f, .14f});
  sign({x - 2.42f, y + 1.32f, z - 3.84f}, {4.84f, 0, 0}, {0, 1.41f, 0}, vig_northwood_lookout_sign, .1f);
}
