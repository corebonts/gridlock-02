// Planked fishing stage with a sloping gangway and floating boat dock.
inline static vec4 vig_anglers_landing_sign;
void vig_anglers_landing_paint() {
  vig_anglers_landing_sign = gAtlas.add(384, 104, [](Paint &p) {
    p.all(0x203851);
    p.frame(0xe1c48c, 5, 4);
    p.text("ANGLERS LANDING", F_ROCK, 34, 192, 67, 0xffefd6, 351);
    p.text("NO WAKE   *   KEEP THE PIER CLEAN", F_COND, 18, 192, 24, 0xf5c458, 333);
  });
}
void vig_anglers_landing_build(bool nr) {
  float z = -2280, y = terrainY(757, z) + .14f;
  MB m = mb();
  Finish wood = S(0x937557, M_WOOD, .9f, 0, .8f), tar = S(0x503b2b, M_WOOD, .88f, 0, 1);
  extBox({753, y - .35f, z - 3}, {767, y, z + 3}, wood, SF_WOOD, nr);
  vec3 a{767, y, z}, b{774, -1.2f, z};
  m.st = wood;
  strut(m, a - vec3{0, .1f, 0}, b - vec3{0, .1f, 0}, 2.4f, .2f, true);
  if (nr) slope(a, b, 1.2f, .21f, 0, SF_WOOD);
  extBox({774, -1.65f, z - 3}, {783, -1.2f, z + 3}, wood, SF_WOOD, nr);
  for (float s : {-1.f, 1.f}) {
    m.st = tar;
    for (float x : {754.f, 760.f, 766.5f, 774.5f, 782.5f}) {
      float r = z + 2.76f * s, h = x < 770 ? y + 1.03f : -.58f;
      m.cyl({x, RIVERBED, r}, {x, h, r}, .17f, .17f, 8);
      if (nr) solid(SOL_CYL, {x, 0, r}, {.17f, 0, .17f}, 0, RIVERBED, h, h, SF_WOOD, true);
    }
    extBox({754, y + .83f, z + 2.76f * s - .09f}, {766.5f, y + 1, z + 2.76f * s + .09f}, tar, SF_WOOD, nr, true);
    if (nr) {
      rail({{754, y + 1, z + 2.76f * s}, {766.5f, y + 1, z + 2.76f * s}}, SF_WOOD, "Anglers Rail");
      prop(PR_LANTERN, {758, y, z + 2.3f * s});
      extWarmLight({758, y + 3, z + 2.3f * s}, 11);
    }
    m.st = S(0x8c8d86, M_METAL, .55f);
    strut(m, a + vec3{0, .9f, s * 1.14f}, b + vec3{0, .9f, s * 1.14f}, .07f, .07f);
    for (vec3 end : {a, b}) {
      vec3 u = end + vec3{0, 0, s * 1.14f};
      m.cyl(u, u + vec3{0, .9f, 0}, .045f, .045f, 6, false);
    }
  }
  if (!nr) return;
  for (float x = 753.3f; x < 783; x += .32f)
    if (x < 767 || x > 774) line(x, z - 3, x, z + 3, .018f, 0x423629, x < 767 ? y + .009f : -1.19f);
  ladder({783, WATER_Y, z}, 0, -1.2f - WATER_Y);
  prop(PR_CRATES, {764, y, z - 1.9f});
  prop(PR_BENCH, {762, y, z + 2}, PI);
  m.st = tar;
  for (float dx : {-1.65f, 1.65f}) m.box({751 + dx, 1.4f, z + 4}, {.09f, 1.6f, .09f});
  m.box({751, 2.45f, z + 4}, {2.14f, .62f, .095f});
  sign({749, 1.91f, z + 4.11f}, {4, 0, 0}, {0, 1.08f, 0}, vig_anglers_landing_sign, .1f);
  sign({753, 1.91f, z + 3.89f}, {-4, 0, 0}, {0, 1.08f, 0}, vig_anglers_landing_sign, .1f);
}
