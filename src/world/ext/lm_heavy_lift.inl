// Hamilton Heights, 70th Street. Run east under the traveling hoist.
inline static vec4 lm_heavy_lift_tSign;

void lm_heavy_lift_paint() {
  lm_heavy_lift_tSign = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0xedb339);
    p.frame(0x28251f, 4, 4);
    p.text("HAMILTON HOIST", F_IMPACT, 53, 256, 63, 0x28251f, 476);
    p.text("RIGGING  *  STEEL ERECTION  *  LOCAL 70", F_COND, 20, 256, 20, 0x28251f, 460);
  });
}

void lm_heavy_lift_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.cx, z = pad.cz;
  indYardCrane({x + 8, CURB, z}, 19, 16, true, 0xd89526, nr);
  sign({x + 5.96f, 15.95f, z - 5}, {0, 0, 10}, {0, 1.8f, 0}, lm_heavy_lift_tSign);
  for (int s : {-1, 1}) {
    float row = z + 19 * s;
    indSawtoothFactory({x - 39, CURB, row}, 68, 14, 9, 6, 0x894637, true, nr, &lm_heavy_lift_tSign);
    extFacadeBox(x + 24, x + 73, row - 7, row + 7, CURB, 23, 0x99624a, M_FACADE, 2, 0xc3b69e, b.id + s, nr);
    extRooftopKit(x + 25, x + 72, row - 6, row + 6, 23, b.id + s, nr);
    extGrindLedge({x - 2, CURB, row - 1}, {x + 21, .85f, row + 1}, 0x938d80, 0x393636, "Hoist Footing", nr);
    // Stacked steel beams flank the low work bay below the lip.
    for (int i = 0; i < 3; ++i)
      extBox({x + 1, CURB + i * .45f, z + s * 6 - .55f}, {x + 14, CURB + (i + 1) * .45f, z + s * 6 + .55f},
             S(i == 1 ? 0x85432e : 0x613631, M_METAL, .64f), SF_METAL, nr);
    if (!nr) continue;
    extWarmLight({x + 8, 8, z + s * 8}, 19);
    for (int i = -6; i <= 5; ++i)
      extBox({x + i * 10, CURB + .01f, z + s * 4}, {x + i * 10 + 5, CURB + .025f, z + s * 4 + .16f},
             S(0xf1ba45, M_PLAIN), -1, nr);
  }
  kicker(x - 6, z, 0, 6, 4, 3.15f, CURB);
}
