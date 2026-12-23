inline static vec4 lm_piece_goods_sign;
void lm_piece_goods_paint() {
  lm_piece_goods_sign = gAtlas.add(384, 96, [](Paint& p) {
    p.all(0x692426);
    p.frame(0xe4bd77, 4, 3);
    p.text("STEIN & SONS", F_COND, 46, 192, 60, 0xffefd1, 350);
    p.text("WOOL  *  SILK  *  WHOLESALE", F_HELV, 17, 192, 22, 0xffcb76, 346);
  });
}
void lm_piece_goods_build(const Block& b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.cx, z = pad.cz, y = CURB + .025f;
  extPlaza(pad.x0, pad.x1, pad.z0, pad.z1, y, 0xa89f92, nr);
  MB m = mb();

  for (int side : {-1, 1}) {
    float a = x + side * 40, h = side < 0 ? 34 : 46;
    extFacadeBox(a - 33, a + 33, z - 25, z + 9, y, h, 0x915643, M_FACADE, 2, 0xbcab95, b.id + side, nr, 6);
    if (nr) extRooftopKit(a - 33, a + 33, z - 25, z + 9, h, b.id + side, true);
    sign({a - 11, 7, z + 9.4f}, {22, 0, 0}, {0, 5.5f, 0}, lm_piece_goods_sign, .14f);
    extGrindLedge({a - 31, y, z + 9}, {a + 31, y + .62f, z + 15}, 0x807970, 0x393735, "Freight Dock", nr);
    for (int i = -2; i <= 2; i++) {
      float c = a + i * 12;
      m.st = S(0x424749, M_CORRUGATE);
      m.bbox({c - 4, y, z + 9}, {c + 4, 5.5f, z + 9.3f});
      extCanopy(c, z + 11, 5.6f, 5.8f, 2, 0x693331, nr);
      if (!nr) continue;
      extWarmLight({c, 5, z + 12}, 8);
      for (float s : {-4.4f, 4.4f}) prop(PR_BOLLARD, {c + s, y + .62f, z + 12}, 0);
      if (i % 2) continue;
      for (int k = 0; k < 12; k++) {
        float u = c - 3 + k * .5f;
        m.st = S(k % 3 == 0 ? 0xb87734 : k % 3 == 1 ? 0x623648 : 0x344961, M_CLOTH);
        m.cyl({u, y + .88f, z + 10}, {u, y + .88f, z + 12.6f}, .25f, .25f, 10, true);
      }
    }
    if (nr) {
      vec3 p{a - 12, y + .65f, z + 20}, q{a + 12, y + .65f, z + 20};
      m.st = S(0xe5a235, M_METAL);
      m.cyl(p, q, .07f, .07f, 8, true);
      for (int i = 0; i <= 6; i++) {
        vec3 t = p + vec3{i * 4.f, 0, 0};
        m.cyl(t, t - vec3{0, .65f, 0}, .06f, .06f, 6, false);
      }
      rail({p, q}, SF_METAL, "Spool Rail");
    }
  }
}
