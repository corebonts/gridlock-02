inline static vec4 vig_night_shift_sign;
void vig_night_shift_paint() {
  vig_night_shift_sign = gAtlas.add(384, 96, [](Paint& p) {
    p.all(0x1e3541);
    p.frame(0xe4bd77, 4, 3);
    p.text("NIGHT SHIFT", F_COND, 46, 192, 60, 0xffefd1, 350);
    p.text("COFFEE  *  DISPATCH  *  24 HRS", F_HELV, 17, 192, 22, 0xffcb76, 346);
  });
}
void vig_night_shift_build(bool nr) {
  MB m = mb();

  const float x = -1264, z = 588, y = NJ_LOW;
  extBox({x - 9, y, z - 4}, {x + 9, y + 4, z + 4}, S(0x854433, M_BRICK), SF_BRICK, nr);
  for (int i = -3; i < 3; i++) {
    float a = x + i * 3;
    m.st = S(0x99a59e, M_CORRUGATE);
    m.quad({a, y + 4, z + 4}, {a + 3, y + 6, z + 4}, {a + 3, y + 6, z - 4}, {a, y + 4, z - 4});
    m.st = S(0xc89458, M_GLOW, .2f, .38f);
    m.bbox({a + 2.9f, y + 4, z - 4}, {a + 3, y + 6, z + 4});
    for (float c : {z - 4, z + 4}) {
      vec3 t{a, y + 4, c}, u{a + 3, y + 4, c};
      m.st = S(0x743c2e, M_BRICK);
      m.quad(t, u, u + vec3{0, 2, 0}, t);
      m.quad(t, u + vec3{0, 2, 0}, u, t);
    }
    m.st = S(0xbf8243, M_GLOW, .2f, .42f);
    m.bbox({a + .2f, y + 1, z + 4}, {a + 2.8f, y + 2.6f, z + 4.1f});
  }
  extCanopy(x, z + 5, y + 2.9f, 9, 1, 0x263e46, nr);
  sign({x - 4, y + 3, z + 4.2f}, {8, 0, 0}, {0, 2, 0}, vig_night_shift_sign, .3f);
  extGrindLedge({x - 10, y, z + 7}, {x + 10, y + .52f, z + 8}, 0x817872, 0xd19326, "Night Shift", nr);
  if (nr)
    for (float a : {x - 6, x, x + 6}) extWarmLight({a, y + 2.6f, z + 5}, 10);
}
