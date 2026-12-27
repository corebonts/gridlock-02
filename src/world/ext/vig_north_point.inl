// North Point Light. Painted iron daymark, lantern gallery and brick keeper's cottage.
inline static vec4 vig_north_point_plate;
void vig_north_point_paint() {
  vig_north_point_plate = gAtlas.add(384, 112, [](Paint &p) {
    p.all(0x213735);
    p.frame(0xd0b577, 6, 4);
    p.text("NORTH POINT LIGHT", F_COPPER, 32, 192, 73, 0xffefcf, 350);
    p.text("HARBOR SERVICE   *   1891", F_COND, 19, 192, 29, 0xe9c57b, 333);
  });
}
void vig_north_point_build(bool nr) {
  const float x = TIP_X, z = -2300, y = terrainY(x, z);
  MB m = mb();
  Finish red = S(0x963b2a, M_METAL, .61f, 0, .4f), white = S(0xe4ddca, M_STONE, .87f, 0, .8f), iron = S(0x272d2c, M_METAL, .38f, 0, .65f),
         patina = S(0x466960, M_METAL, .5f, 0, .58f);
  auto ring = [&](float a, float b, float r, float s, Finish f) {
    m.st = f;
    m.cyl({x, y + a, z}, {x, y + b, z}, r, s, nr ? 24 : 14);
  };
  ring(-.3f, .21f, 6, 6, S(0x8c867c, M_STONE, .9f));
  ring(.21f, 1.2f, 4.4f, 4.1f, iron);
  ring(1.2f, 7, 4.1f, 3.54f, white);
  ring(7, 12, 3.54f, 3.05f, red);
  ring(12, 17, 3.05f, 2.55f, white);
  ring(17, 18, 2.55f, 3.7f, iron);
  ring(18, 18.3f, 3.8f, 3.8f, iron);
  ring(18.3f, 19, 2.22f, 2.22f, red);
  ring(19, 22, 2, 2, S(0xffda86, M_GLOW, .3f, .83f));
  ring(22, 22.35f, 2.45f, 2.45f, iron);
  ring(22.35f, 24.4f, 2.45f, .34f, patina);
  ring(24.4f, 26, .17f, .07f, iron);
  m.st = iron;
  for (int i = 0; i < 16; ++i) {
    float a = i * TAU / 16;
    auto q = [&](float r, float h, float angle) { return vec3{x + r * cosf(angle), y + h, z + r * sinf(angle)}; };
    if (!(i & 1)) m.cyl(q(2, 19, a), q(2, 22, a), .11f, .11f, 5, false);
    if (!nr) continue;
    m.cyl(q(3.55f, 18.3f, a), q(3.55f, 19.36f, a), .04f, .04f, 5, false);
    for (float h : {18.81f, 19.36f}) strut(m, q(3.55f, h, a), q(3.55f, h, a + TAU / 16), .065f, .065f);
  }
  m.box({x, y + 1.65f, z + 4.14f}, {.9f, 1.45f, .28f});
  m.st = red;
  m.box({x, y + 1.55f, z + 4.44f}, {.68f, 1.34f, .045f});
  sign({x - 1.6f, y + 3.18f, z + 4.04f}, {3.2f, 0, 0}, {0, .94f, 0}, vig_north_point_plate, .12f);
  for (float h : {5.f, 9.5f, 14.f}) {
    m.st = iron;
    m.box({x, y + h, z + 4.26f - .098f * h}, {.46f, .77f, .14f});
    m.st = S(0xdda858, M_GLOW, .4f, .42f);
    m.box({x, y + h, z + 4.41f - .098f * h}, {.29f, .56f, .03f});
  }
  if (nr) {
    solid(SOL_CYL, {x, 0, z}, {6, 0, 6}, 0, y - .3f, y + .21f, y + .21f, SF_CONCRETE);
    solid(SOL_CYL, {x, 0, z}, {4.14f, 0, 4.14f}, 0, y, y + 18.3f, y + 18.3f, SF_METAL);
    solid(SOL_CYL, {x, 0, z}, {2.25f, 0, 2.25f}, 0, y + 18.3f, y + 24, y + 24, SF_METAL);
    extWarmLight({x, y + 20.4f, z}, 24, {1.9f, 1.36f, .59f});
    extWarmLight({x, y + 4.3f, z + 5}, 11);
    prop(PR_BINOCULARS, {x + 5, y, z - 10}, -PI / 2);
    prop(PR_BENCH, {x - 6, y, z - 9}, PI);
  }
  float a = x - 13, b = z + 4;
  extBox({a - 5, y, b - 4}, {a + 5, y + 4, b + 4}, S(0x884638, M_BRICK, .9f), SF_BRICK, nr);
  m.st = S(0x484441, M_ROOF, .93f);
  for (float s : {-1.f, 1.f}) {
    float side = b + 4.5f * s;
    m.quad({a - 5.5f * s, y + 4, side}, {a + 5.5f * s, y + 4, side}, {a + 5.5f * s, y + 6.6f, b}, {a - 5.5f * s, y + 6.6f, b});
    m.st = white;
    m.quad({a + 5 * s, y + 4, b + 4 * s}, {a + 5 * s, y + 4, b - 4 * s}, {a + 5 * s, y + 6.6f, b}, {a + 5 * s, y + 6.6f, b});
    m.box({a + 3 * s, y + 2.2f, b + 4}, {.89f, 1.1f, .14f});
    m.st = S(0x34434a, M_PANE, .2f);
    m.box({a + 3 * s, y + 2.2f, b + 4.15f}, {.71f, .91f, .035f});
    m.st = S(0x484441, M_ROOF, .93f);
  }
  m.st = patina;
  m.box({a, y + 1.3f, b + 4}, {.81f, 1.3f, .12f});
  m.st = S(0x7f4532, M_BRICK, .9f);
  m.box({a - 3, y + 6, b + 1}, {.55f, 1.6f, .46f});
}
