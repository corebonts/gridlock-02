// ============================================================================
//  Extension Landmark: FIFTH AVENUE COURT
//  Block: (A5, 65) — 5AV to MAD, 65th to 66th St
// ============================================================================

inline static vec4 lm_fifth_mansion_tSign;

void lm_fifth_mansion_paint() {
  auto &A = gAtlas;
  lm_fifth_mansion_tSign = A.add(512, 96, [](Paint &p) {
    p.all(0x18382d);
    p.frame(0xb08d56, 5, 4);
    p.text("FIFTH AVENUE COURT", F_COPPER, 42, 256, 54, 0xf6dfb4, 470);
  });
}

void lm_fifth_mansion_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);

  mansionGrounds(pad, nr, lm_fifth_mansion_tSign);
  mansionWing(pad, nr, 0, 0, 11, 4, 0xc3b69e, 0x54504a, 0);
  MB m = mb();
  const Finish stone = S(0xded7c7, M_STONE, .83f, 0, .9f);
  for (float s : {-1.f, 1.f}) {
    mansionWing(pad, nr, s * 28.8f, -2, 5, 3, 0xb8ae9c, 0x54504a, 0);
    // Two-storey colonnade under a stepped limestone entablature.
    for (float a : {2.8f, 5.6f, 8.4f}) {
      vec3 foot{pad.cx + s * a, CURB, pad.cz + 3.6f};
      m.st = stone;
      m.cyl(foot, foot + vec3{0, 8.1f, 0}, .46f, .36f, nr ? 16 : 6, false);
      for (float y : {.28f, 7.85f}) m.box(foot + vec3{0, y, 0}, {.63f, .28f, .63f});
      if (nr) solidBox(foot - vec3{.46f, 0, .46f}, foot + vec3{.46f, 8.1f, .46f}, SF_CONCRETE);
    }
    if (nr) extWarmLight({pad.cx + s * 7, CURB + 5, pad.cz + 2}, 12);
  }
  for (int i = 0; i < 4; ++i) {
    float w = 9.5f - i * 1.65f;
    float y = CURB + 8.1f + i * .65f;
    extBox({pad.cx - w, y, pad.cz}, {pad.cx + w, y + .65f, pad.cz + 4.7f}, stone, SF_CONCRETE, nr);
  }
}
