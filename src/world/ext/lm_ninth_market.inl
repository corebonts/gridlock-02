inline static vec4 lm_ninth_diner;
inline static vec4 lm_ninth_market_sign;
void lm_ninth_market_paint() {
  lm_ninth_diner = gAtlas.add(320, 80, [](Paint& p) {
    p.all(0x721821);
    p.frame(0xd7b67b, 3, 2);
    p.text("MOONLIGHT DINER", F_BRUSH, 39, 160, 50, 0xffefd9, 300);
    p.text("OPEN ALL NIGHT", F_COND, 18, 160, 17, 0xffca69, 270);
  });
  lm_ninth_market_sign = gAtlas.add(384, 96, [](Paint& p) {
    p.all(0x193e34);
    p.frame(0xe4bd77, 4, 3);
    p.text("NINTH AVE MARKET", F_COND, 46, 192, 60, 0xffefd1, 350);
    p.text("FARM FRESH  *  OPEN DAILY", F_HELV, 17, 192, 22, 0xffcb76, 346);
  });
}
void lm_ninth_market_build(const Block& b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.cx, z = pad.cz, y = CURB + .025f;
  extPlaza(pad.x0, pad.x1, pad.z0, pad.z1, y, 0xa89f92, nr);
  MB m = mb();

  for (int i = 0; i < 5; i++) {
    float a = x - 74 + i * 29.6f, h = 16 + i % 3 * 4;
    extFacadeBox(a, a + 29.5f, z - 25, z - 4, y, h, i % 2 ? 0xa87a55 : 0x884638, M_FACADE, i % 3, 0xd8c6ae, b.id + i, nr);
    if (nr) extRooftopKit(a, a + 29, z - 25, z - 4, h, b.id + i, true);
    extCanopy(a + 15, z - 3, 4, 14, 1.7f, 0x245338, nr);
  }
  sign({x - 10, 5, z - 3.6f}, {20, 0, 0}, {0, 5, 0}, lm_ninth_market_sign, .14f);
  // Chrome lunch counter on Ninth.
  float d = x - 58;
  m.st = S(0x383531, M_METAL);
  m.bbox({d - 6, 4, z + 22}, {d + 6, 7, z + 22.3f});
  sign({d - 6, 4, z + 22.31f}, {12, 0, 0}, {0, 3, 0}, lm_ninth_diner, .46f);
  if (nr) extWarmLight({d, 4, z + 24}, 14);
  extBox({d - 15, y, z + 6}, {d + 15, 4, z + 23}, S(0xb6b8af, M_METAL, .24f, 0, .8f), SF_METAL, nr);
  for (float h : {1.f, 3.7f, 4.2f}) {
    m.st = S(0x92261c, M_METAL);
    m.bbox({d - 15.3f, h, z + 5.7f}, {d + 15.3f, h + .18f, z + 23.3f});
  }
  // Wrap the row of diner booths around the avenue corner.
  m.st = S(0x594434, M_GLOW, .3f, .52f);
  for (int i = 0; i < 6; ++i) {
    float c = z + 6.4f + 2.7f * i;
    m.bbox({d - 15.1f, 1.3f, c}, {d - 15, 3.45f, c + 2.45f});
  }
  m.st = S(0x4e4541, M_ROOF, .95f);
  m.bbox({d - 15, 4.38f, z + 6}, {d + 15, 4.43f, z + 22});
  m.st = S(0x383531, M_METAL);
  m.bbox({d - 15, 4, z + 9}, {d - 14.7f, 7, z + 21});
  sign({d - 15.01f, 4, z + 9}, {0, 0, 12}, {0, 3, 0}, lm_ninth_diner, .46f);
  for (int i = -5; i <= 5; i++) {
    float a = d + i * 2.65f;
    m.st = S(0x594434, M_GLOW, .3f, .52f);
    m.bbox({a - 1.22f, i ? 1.3f : y, z + 23}, {a + 1.22f, 3.45f, z + 23.1f});
  }
  for (int j = 0; j < 2; j++)
    for (int i = 0; i < 4; i++) {
      float a = x - 31 + i * 27 + j * 7, c = z + 5 + j * 13;
      extBox({a - 7, y, c - 1}, {a + 7, 1.1f, c + 1}, S(0x81532f, M_WOOD), SF_WOOD, nr);
      for (int k = 0; k < 14; k++) {
        m.st = S(k % 2 ? 0x216043 : 0xead8ae, M_CLOTH);
        m.bbox({a - 7 + k, 3, c - 2}, {a - 6 + k, 3.2f, c + 2});
        if (!nr) continue;
        m.st = S(k % 3 == 0 ? 0xc33819 : k % 3 == 1 ? 0xe99521 : 0x749239);
        for (int l = -2; l <= 2; l++) m.ball({a - 6.5f + k, 1.24f, c + l * .35f}, {.4f, .24f, .2f}, 5, 3);
      }
      for (float s : {-6.7f, 6.7f}) m.cyl({a + s, 1, c}, {a + s, 3, c}, .07f, .07f, 5, false);
      if (nr) extWarmLight({a, 2.7f, c}, 9);
    }
  extGrindLedge({x - 33, y, z + 24}, {x - 11, y + .52f, z + 25}, 0xab9680, 0x514b44, "Apple Run", nr);
}
