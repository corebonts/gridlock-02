// South Village, 25th Street. The outbound lane runs west across the loading apron.
inline static vec4 lm_special_delivery_tSign;

void lm_special_delivery_paint() {
  lm_special_delivery_tSign = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0x193847);
    p.frame(0xe9d9b2, 4, 3);
    p.text("VILLAGE FREIGHT", F_HELV, 48, 256, 62, 0xf6eacb, 470);
    p.text("OVERNIGHT SERVICE   *   NY  NJ  CT", F_COND, 22, 256, 20, 0xeda944, 454);
  });
}

void lm_special_delivery_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.cx, z = pad.cz;
  for (int s : {-1, 1}) {
    float row = z + s * 18;
    extFacadeBox(x - 73, x + 73, row - 8, row + 8, CURB, s > 0 ? 14 : 19, 0x914d3b, M_FACADE, 3, 0xbfb8a7, b.id + s, nr, 5);
    extRooftopKit(x - 60, x + 60, row - 7, row + 7, s > 0 ? 14 : 19, b.id + s, nr);
    sign({x + 73.04f, 5.4f, row + 6}, {0, 0, -12}, {0, 2.25f, 0}, lm_special_delivery_tSign);
    // Street-side receiving bays break up the stone base on both cross streets.
    for (int i = -4; i <= 4; ++i) {
      float u = x + 16 * i, face = row + s * 8.16f;
      if (i % 3 == 0) {
        sign({u - 5 * s, 2, face}, {10.f * s, 0, 0}, {0, 1.88f, 0}, lm_special_delivery_tSign);
      } else {
        extBox({u - 3.2f, CURB, face - .05f}, {u + 3.2f, 4.1f, face + .05f}, S(0x515c60, M_CORRUGATE, .74f), -1, nr);
        extCanopy(u, face + .5f * s, 4.12f, 3.5f, .65f, 0x254655, nr);
      }
    }
    float dock = z + s * 8;
    extGrindLedge({x - 63, CURB, dock - 1.95f}, {x + 63, 1.08f, dock + 1.95f}, 0x999389, 0x352f2d, "Dispatch Dock", nr);
    for (int i = -5; i <= 5; ++i) {
      float bay = x + 11 * i;
      extBox({bay - 2.2f, 1.08f, dock - .12f + s * 1.82f}, {bay + 2.2f, 4.65f, dock + .12f + s * 1.82f},
             S(0x586365, M_CORRUGATE, .7f), -1, nr);
      extCanopy(bay, dock, 4.8f, 4.5f, 2, 0x254655, nr);
      if (!nr) continue;
      if (i % 3 == 0) extWarmLight({bay, 4, dock}, 12);
      for (float a : {-1.f, 1.f})
        extBox({bay + a * 2, CURB, dock - s * 1.98f - .1f}, {bay + a * 2 + .32f, 1, dock - s * 1.98f + .1f},
               S(0x252327, M_RUBBER), -1, nr);
    }
    if (nr)
      for (int i = 0; i < 5; ++i)
        extBox({x + 14 + i * 4, CURB + .01f, z + s * 3.6f}, {x + 16 + i * 4, CURB + .025f, z + s * 3.6f + .3f},
               S(0xebb544, M_PLAIN), -1, nr);
  }
  kicker(x + 5, z, PI, 5, 3.6f, 2.5f, CURB);
}
