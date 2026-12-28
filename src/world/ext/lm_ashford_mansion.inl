// ============================================================================
//  Extension Landmark: ASHFORD HALL
//  Block: (A9, 63) — 9AV to 8AV, 63th to 64th St
// ============================================================================

inline static vec4 lm_ashford_mansion_tSign;

void lm_ashford_mansion_paint() {
  auto &A = gAtlas;
  lm_ashford_mansion_tSign = A.add(512, 96, [](Paint &p) {
    p.all(0x18382d);
    p.frame(0xb08d56, 5, 4);
    p.text("ASHFORD HALL", F_COPPER, 42, 256, 54, 0xf6dfb4, 470);
  });
}

void lm_ashford_mansion_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);

  mansionGrounds(pad, nr, lm_ashford_mansion_tSign);
  // A pair of steep slate-roofed pavilions frame the carriage court.
  mansionWing(pad, nr, 0, 0, 9, 3, 0x9c7858, 0x37424c, 4);
  for (float s : {-1.f, 1.f}) {
    mansionWing(pad, nr, s * 25.2f, 1, 5, 4, 0xa8825a, 0x37424c, 6);
    float x = pad.cx + s * 3.6f;
    extBox({x - .36f, CURB, pad.cz + 2.6f}, {x + .36f, CURB + 4.1f, pad.cz + 3.32f},
           S(0xc9bfa8, M_STONE, .83f), SF_CONCRETE, nr);
  }
  extBox({pad.cx - 4.3f, CURB + 4, pad.cz}, {pad.cx + 4.3f, CURB + 4.48f, pad.cz + 3.7f},
         S(0xc9bfa8, M_STONE, .83f), SF_CONCRETE, nr);
  if (nr) {
    MB m = mb();
    m.st = S(0x24282a, M_METAL, .42f);
    m.box({pad.cx, CURB + 5.5f, pad.cz + 3.5f}, {4.1f, .06f, .06f});
    for (int i = -16; i <= 16; ++i)
      m.box({pad.cx + i * .25f, CURB + 5, pad.cz + 3.5f}, {.035f, .52f, .035f});
  }
}
