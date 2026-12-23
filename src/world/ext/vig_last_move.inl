inline static vec4 vig_last_move_sign;
void vig_last_move_paint() {
  vig_last_move_sign = gAtlas.add(384, 96, [](Paint& p) {
    p.all(0x193e34);
    p.frame(0xe4bd77, 4, 3);
    p.text("LAST MOVE", F_COND, 46, 192, 60, 0xffefd1, 350);
    p.text("IN MEMORY OF ELI KATZ", F_HELV, 17, 192, 22, 0xffcb76, 346);
  });
}
void vig_last_move_build(bool nr) {
  MB m = mb();

  const float x = 484, z = -1039, y = terrainY(x, z) + .45f;
  extBox({x - 5, y - 2, z - 3}, {x + 5, y, z + 3}, S(0xa89b86, M_PAVER), SF_CONCRETE, nr);
  for (float a : {x - 3, x, x + 3}) {
    extBox({a - .46f, y, z - .46f}, {a + .46f, y + .81f, z + .46f}, S(0xc3b69f, M_STONE), SF_CONCRETE, nr);
    for (float s : {-1.f, 1.f}) extBox({a - .35f, y, z + s - .28f}, {a + .35f, y + .45f, z + s + .28f}, S(0x756e62, M_STONE), SF_CONCRETE, nr);
    if (nr)
      for (int i = -4; i < 4; i++)
        for (int j = -4; j < 4; j++) {
          m.st = S((i + j) % 2 ? 0x292c27 : 0xf7e5be, M_STONE);
          m.bbox({a + i * .1f, y + .81f, z + j * .1f}, {a + i * .1f + .1f, y + .83f, z + j * .1f + .1f});
        }
  }
  m.st = S(0x536049, M_METAL, .37f, 0, .7f);
  vec3 p{x, y, z - 1};
  m.ball(p + vec3{0, .86f, .08f}, {.29f, .42f, .22f}, 10, 7);
  m.ball(p + vec3{0, 1.39f, .21f}, {.155f, .2f, .17f}, 10, 7);
  for (float s : {-.18f, .18f}) {
    vec3 k = p + vec3{s, .48f, .44f}, e = p + vec3{s, .91f, .38f};
    m.cyl(p + vec3{s, .56f, 0}, k, .13f, .1f, 8, true);
    m.cyl(k, k - vec3{0, .48f, 0}, .1f, .075f, 8, true);
    m.cyl(p + vec3{s, 1.12f, .1f}, e, .1f, .075f, 8, true);
    m.cyl(e, p + vec3{s, s > 0 ? .89f : 1.28f, s > 0 ? .92f : .38f}, .07f, .05f, 8, true);
  }
  sign({x - .45f, y + .35f, z + .47f}, {.9f, 0, 0}, {0, .225f, 0}, vig_last_move_sign);
  if (nr)
    for (float a : {x - 4.5f, x + 4.5f}) {
      prop(PR_LANTERN, {a, y, z - 2}, 0);
      extWarmLight({a, y + 3, z - 2}, 9);
    }
}
