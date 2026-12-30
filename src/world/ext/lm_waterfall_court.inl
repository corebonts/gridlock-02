inline static vec4 lm_waterfall_court_sign;
void lm_waterfall_court_paint() {
  lm_waterfall_court_sign = gAtlas.add(384, 96, [](Paint& p) {
    p.all(0x193e34);
    p.frame(0xe4bd77, 4, 3);
    p.text("FIFTY SECOND", F_COND, 46, 192, 60, 0xffefd1, 350);
    p.text("WATERFALL COURT", F_HELV, 17, 192, 22, 0xffcb76, 346);
  });
}
void lm_waterfall_court_build(const Block& b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.cx, z = pad.cz, y = CURB + .025f;
  extPlaza(pad.x0, pad.x1, pad.z0, pad.z1, y, 0xa89f92, nr);
  MB m = mb();

  for (int side : {-1, 1}) {
    float a = x + side * 46, h = side < 0 ? 64 : 88;
    extFacadeBox(a - 27, a + 27, z - 25, z + 25, y, h, 0x628889, M_CURTAIN, 1, 0xd7cab0, b.id + side, nr, 5);
    if (nr) extRooftopKit(a - 27, a + 27, z - 25, z + 25, h, b.id + side, true);
    for (int i = -4; i <= 4; i++) {
      m.st = S(0xdacfb9, M_STONE);
      m.bbox({a + i * 6 - .35f, y, z - 25.4f}, {a + i * 6 + .35f, h - .02f, z + 25.4f});
    }
    for (int i = -2; i <= 2; i++) {
      float u = x + side * 14, c = z + i * 10;
      extPlanter({u - 2, y, c - 2}, {u + 2, y + .55f, c + 2}, 0xc5b49e, b.id + i + side * 9, nr);
      if (nr) {
        extWarmLight({u, 3, c}, 10);
        if (side > 0) prop(PR_CAFE_UMBRELLA, {u - 5, y, c}, 0);
      }
    }
  }
  extBox({x - 10, y, z - 14}, {x - 8, 8, z + 14}, S(0x454947, M_STONE), SF_CONCRETE, nr);
  extBox({x - 8, y, z - 14}, {x - 4, .56f, z + 14}, S(0x495e61, M_WATER, .07f), SF_CONCRETE, nr);
  for (int i = 0; i < 56; i++) {
    float c = z - 14 + i * .5f;
    m.st = S(i % 2 ? 0x87b2b4 : 0xb5cece, M_WATER, .09f, .08f);
    m.bbox({x - 8, .55f, c}, {x - 7.7f + i % 3 * .05f, 7.85f, c + .49f});
    if (nr) {
      m.st = S(0xdce9dd);
      m.ball({x - 7.5f, .58f, c}, {.55f, .29f, .48f}, 6, 4);
    }
  }
  sign({x - 9.98f, 2, z + 14.1f}, {1.96f, 0, 0}, {0, .49f, 0}, lm_waterfall_court_sign);
  for (float c : {-16.f, 2.f}) extGrindLedge({x + 3, y, z + c}, {x + 4, y + .52f, z + c + 14}, 0xb6aba0, 0x565351, "Cascade Line", nr);
  extGrindLedge({x - 4, y, z - 14}, {x - 3, y + .55f, z + 14}, 0xb6aba0, 0x565351, "Falls Rim", nr);
}
