// West-bank worksite at the River Road / South Cliff Road junction.
// The capped shaft and temporary barriers leave the existing junction open.
inline static vec4 vig_palisade_works;
void vig_palisade_shaft_paint() {
  vig_palisade_works = gAtlas.add(416, 112, [](Paint &p) {
    p.all(0x164c3c);
    p.frame(0xeee7d4, 3, 3);
    p.text("PALISADE TUNNEL", F_COND, 42, 208, 74, 0xfff6df, 390);
    p.text("NJ SHAFT   *   WORK CREWS ONLY", F_HELV, 19, 208, 28, 0xffc257, 376);
  });
}

void vig_palisade_shaft_build(bool nr) {
  const float x = -1282, z = 1018, y = terrainY(x, z);
  MB m = mb();
  vec3 c{x, y, z};
  m.st = S(0x969184, M_STONE, .88f, 0, .8f);
  m.cyl(c, c + vec3{0, .75f, 0}, 6, 6, 24);
  m.st = S(0x4d5659, M_METAL, .65f);
  m.cyl(c + vec3{0, .75f, 0}, c + vec3{0, .85f, 0}, 5.3f, 5.3f, 24);
  for (int i = -4; i <= 4; ++i)
    m.box(c + vec3{float(i), .91f, 0}, {.09f, .06f, sqrtf(28.f - i * i)});
  if (nr) solid(SOL_CYL, c, {6, 0, 6}, 0, y, y + .93f, y + .93f, SF_CONCRETE);
  // A pair of rust-red steel trestles carry the inspection hoist.
  for (float s : {-1.f, 1.f}) {
    m.st = S(0x884433, M_METAL, .59f);
    for (float d : {-1.f, 1.f})
      extBox(c + vec3{d * 3 - .2f, 0, s * 7 - .2f}, c + vec3{d * 3 + .2f, 8, s * 7 + .2f}, m.st, SF_METAL, nr);
    m.box(c + vec3{0, 8, s * 7}, {3.6f, .25f, .27f});
    m.box(c + vec3{s * .48f, 8.5f, 0}, {.15f, .28f, 8});
  }
  m.st = S(0xd29229, M_METAL, .52f);
  m.box(c + vec3{0, 8, 0}, {1, .45f, .85f});
  m.st = S(0x25292b, M_METAL, .5f);
  m.cyl(c + vec3{0, 7.6f, 0}, c + vec3{0, 4, 0}, .055f, .055f, 6);
  m.box(c + vec3{0, 4, 0}, {.18f, .34f, .28f});
  m.box(c + vec3{-3, 6, 0}, {.12f, 1.24f, 7.2f});
  sign(c + vec3{-3.13f, 4.9f, -4.1f}, {0, 0, 8.2f}, {0, 2.2f, 0}, vig_palisade_works, .18f);
  sign(c + vec3{-2.87f, 4.9f, 4.1f}, {0, 0, -8.2f}, {0, 2.2f, 0}, vig_palisade_works, .18f);
  if (!nr) return;
  for (float s : {-1.f, 1.f}) {
    fence(c + vec3{-8, 0, 8.5f * s}, c + vec3{8, 0, 8.5f * s}, 2.2f);
    prop(PR_CRASHBARREL, c + vec3{-8, 0, 7 * s});
  }
  for (int i = -2; i <= 2; ++i) prop(PR_ORANGE_BARRIER, c + vec3{-8, 0, i * 2.5f}, PI / 2);
  extWarmLight(c + vec3{0, 6.5f, 0}, 14);
}
