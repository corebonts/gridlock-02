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
  const float ox = 1075, z = -2280, y = terrainY(ox, z) + .14f;
  MB m = mb();
  Finish wood = S(0x937557, M_WOOD, .9f, 0, .8f), tar = S(0x503b2b, M_WOOD, .88f, 0, 1);
  extBox({ox - 4, y - .35f, z - 3}, {ox + 10, y, z + 3}, wood, SF_WOOD, nr);
  vec3 a{ox + 10, y, z}, b{ox + 17, -1.2f, z};
  m.st = wood;
  strut(m, a - vec3{0, .1f, 0}, b - vec3{0, .1f, 0}, 2.4f, .2f, true);
  if (nr) slope(a, b, 1.2f, .21f, 0, SF_WOOD);
  extBox({ox + 17, -1.65f, z - 3}, {ox + 26, -1.2f, z + 3}, wood, SF_WOOD, nr);
  for (float s : {-1.f, 1.f}) {
    m.st = tar;
    for (float dx : {-3.f, 3.f, 9.5f, 17.5f, 25.5f}) {
      float x = ox + dx, r = z + 2.76f * s, h = dx < 13 ? y + 1.03f : -.58f;
      m.cyl({x, RIVERBED, r}, {x, h, r}, .17f, .17f, 8);
      if (nr) solid(SOL_CYL, {x, 0, r}, {.17f, 0, .17f}, 0, RIVERBED, h, h, SF_WOOD, true);
    }
    extBox({ox - 3, y + .83f, z + 2.76f * s - .09f}, {ox + 9.5f, y + 1, z + 2.76f * s + .09f}, tar, SF_WOOD, nr, true);
    if (nr) {
      rail({{ox - 3, y + 1, z + 2.76f * s}, {ox + 9.5f, y + 1, z + 2.76f * s}}, SF_WOOD, "Anglers Rail");
      prop(PR_LANTERN, {ox + 1, y, z + 2.3f * s});
      extWarmLight({ox + 1, y + 3, z + 2.3f * s}, 11);
    }
    m.st = S(0x8c8d86, M_METAL, .55f);
    strut(m, a + vec3{0, .9f, s * 1.14f}, b + vec3{0, .9f, s * 1.14f}, .07f, .07f);
    for (vec3 end : {a, b}) {
      vec3 u = end + vec3{0, 0, s * 1.14f};
      m.cyl(u, u + vec3{0, .9f, 0}, .045f, .045f, 6, false);
    }
  }
  if (!nr) return;
  for (float dx = -3.7f; dx < 26; dx += .32f)
    if (dx < 10 || dx > 17) line(ox + dx, z - 3, ox + dx, z + 3, .018f, 0x423629, dx < 10 ? y + .009f : -1.19f);
  ladder({ox + 26, WATER_Y, z}, 0, -1.2f - WATER_Y);
  prop(PR_CRATES, {ox + 7, y, z - 1.9f});
  prop(PR_BENCH, {ox + 5, y, z + 2}, PI);
  m.st = tar;
  for (float dx : {-1.65f, 1.65f}) m.box({ox - 6 + dx, 1.4f, z + 4}, {.09f, 1.6f, .09f});
  m.box({ox - 6, 2.45f, z + 4}, {2.14f, .62f, .095f});
  sign({ox - 8, 1.91f, z + 4.11f}, {4, 0, 0}, {0, 1.08f, 0}, vig_anglers_landing_sign, .1f);
  sign({ox - 4, 1.91f, z + 3.89f}, {-4, 0, 0}, {0, 1.08f, 0}, vig_anglers_landing_sign, .1f);
}
