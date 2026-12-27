// End of the salvage yard, south of the cross-dock's drive-through.
inline static vec4 vig_meadow_scrap_tSign;

void vig_meadow_scrap_paint() {
  vig_meadow_scrap_tSign = gAtlas.add(384, 96, [](Paint &p) {
    p.all(0xe4b448);
    p.frame(0x302c25, 4, 2);
    p.text("MEADOW AUTO SALVAGE", F_IMPACT, 38, 192, 59, 0x372c25, 358);
    p.text("CASH FOR WRECKS  *  WE TOW", F_ROCK, 17, 192, 22, 0x782719, 348);
  });
}

void vig_meadow_scrap_build(bool nr) {
  const float x = -2378, z = 748, y = terrainY(x, z) + CURB;
  const Finish iron = S(0x393e3d, M_METAL, .54f);
  const Finish red = S(0x9b442b, M_METAL, .55f);
  MB m = mb();
  indSawtoothFactory({x - 24, y, z - 11}, 40, 26, 7.2f, 4, 0x735047, true, nr);
  sign({x - 44.26f, y + 1.6f, z - 21}, {0, 0, 20}, {0, 4.9f, 0}, vig_meadow_scrap_tSign, .14f);
  sign({x - 36, y + 4.8f, z + 2.26f}, {24, 0, 0}, {0, 2.4f, 0}, vig_meadow_scrap_tSign, .16f);

  // Hydraulic press, open on both sides, with a crushed sedan on the bed.
  vec3 press{x + 16, y, z - 9};
  MB p = mb();
  p.X = mAt(press, 0);
  auto pressBox = [&](vec3 lo, vec3 hi, Finish f) { extBox(press + lo, press + hi, f, SF_METAL, nr); };
  pressBox({-8, 0, -4}, {8, 1.3f, 4}, iron);
  pressBox({-8, 7, -4}, {8, 8.6f, 4}, red);
  pressBox({-6, 3.6f, -3.8f}, {6, 4.5f, 3.8f}, iron);
  for (float dx : {-7.f, 7.f}) {
    pressBox({dx - .8f, 1.3f, -4}, {dx + .8f, 7, 4}, red);
    p.st = S(0xe2a831, M_PAINT, .64f);
    for (int j = 0; j < 5; j++) p.box({dx, 1.8f + j, 0}, {.82f, .22f, 4.03f});
    float px = dx * .5f;
    p.st = S(0xc0c6c4, M_METAL, .25f, 0, .85f);
    p.cyl({px, 4.5f, 0}, {px, 7, 0}, .64f, .64f, 10);
    p.st = iron;
    p.cyl({px, 8.6f, 0}, {px, 11, 0}, 1, 1, 10);
    if (nr) solid(SOL_CYL, {press.x + px, 0, press.z}, {1, 0, 1}, 0, y + 4.5f, y + 11, y + 11, SF_METAL);
  }
  if (nr) {
    // Hydraulic lines and the operator's panel on the outer face of the frame.
    p.st = iron;
    for (float dz : {-1.f, 1.f}) {
      p.cyl({3.5f, 10.1f, 0}, {8.4f, 10.1f, dz}, .14f, .14f, 7);
      p.cyl({8.4f, 10.1f, dz}, {8.4f, 1, dz}, .14f, .14f, 7);
    }
    pressBox({8, 0, -2}, {9, 2.4f, 2}, iron);
    p.box({7, 1.7f, 4.12f}, {.64f, .65f, .16f});
    p.st = S(0xc3b89b, M_METAL, .46f);
    p.box({7, 1.7f, 4.3f}, {.57f, .58f, .04f});
    for (int i = 0; i < 3; ++i) {
      p.st = S(i == 2 ? 0x9b2717 : 0x283131, M_METAL);
      p.box({6.65f + i * .35f, 1.5f, 4.37f}, {.1f, .12f, .06f});
    }
    p.st = S(0xffde9c, M_GLOW, .42f, .74f);
    p.box({0, 6.95f, 3.8f}, {1.8f, .08f, .18f});
    prop(PR_DUMPSTER, {x - 2, y, z - 14}, PI / 2);
    prop(PR_TIREWALL, {x - 40, y, z + 8});
  }
  // Jagged stacks of flattened shells, alternating orientation and paint.
  auto wrecks = [&](vec3 base, int count, int seed) {
    static const unsigned paint[] = {0x97452f, 0x787b6f, 0x364753, 0xb19d7f, 0x35534a, 0x6a3635};
    for (int j = 0; j < count; ++j) {
      vec3 q = base + vec3{0, j * .85f, 0};
      unsigned c = paint[(seed + j) % 6];
      m.X = mAt(q, ((seed * 3 + j) % 5 - 2) * .06f);
      m.st = S(c, M_METAL, .62f);
      m.box({0, .25f, 0}, {2.35f, .25f, 1});
      m.box({.15f, .79f, 0}, {1.38f, .06f, .94f});
      m.st = iron;
      m.box({.15f, .61f, 0}, {1.41f, .12f, .89f});
      if (!nr) continue;
      for (float dx : {-1.5f, 1.5f}) {
        m.cyl({dx, .25f, -1.03f}, {dx, .25f, 1.03f}, .25f, .25f, 8);
        m.box({dx * 1.56f, .19f, 0}, {.08f, .09f, 1.06f});
      }
    }
    if (nr) solidBox(base - vec3{2.4f, 0, 1.1f}, base + vec3{2.4f, count * .85f, 1.1f}, SF_METAL);
  };
  wrecks(press + vec3{0, 1.3f, 0}, 1, 1);
  for (int i = 0; i < 6; ++i) {
    wrecks({x + 38, y, z - 20 + i * 4.f}, 2 + i % 4, i);
    for (float dx : {-40.f, 10.f}) wrecks({x + dx + i * 6, y, z + 20}, 3 + i % 3, i + (dx > 0));
  }
  // Incoming wrecks, staged by the tow entrance north of the press.
  for (int i = 0; i < 9; ++i) {
    wrecks({-2416.f + i * 7, y, 663}, 2 + i % 3, i);
    wrecks({-2416.f + i * 7, y, 676}, 2 + (i * 3) % 4, i + 1);
  }
  // Parts counter and garage bays on Foundry Boulevard.
  extFacadeBox(-2229, -2190, 717, 739, y, y + 8.6f, 0x916145, M_FACADE, 2, 0xb7af97, 87, nr, 1.1f);
  sign({-2226, y + 3.4f, 739.14f}, {32, 0, 0}, {0, 4.7f, 0}, vig_meadow_scrap_tSign, .2f);
  extCanopy(-2209, 741, y + 3, 18, 2, 0x82402b, nr);
  shed(-2254, -2230, 713, 735, y, 6, 0x836953, 0x53463c, nr);
  if (nr) {
    docks({-2254, y, 735.2f}, {1, 0, 0}, {0, 0, 1}, 24, 3, 4, 4);
    for (int i = 0; i <= 10; ++i) line(-2226 + i * 3.4f, 745, -2226 + i * 3.4f, 751, .12f, 0xd4cac0, y + .012f);
    prop(PR_TIREWALL, {-2227, y, 741});
    prop(PR_PHONE, {-2193, y, 741});
    extWarmLight({-2212, y + 2.8f, 741}, 14);
    fence({-2420, y, 655}, {-2346, y, 655}, 2.4f);
  }
  if (nr) {
    fence({x - 47, y, z + 24}, {x - 5, y, z + 24}, 2.4f);
    fence({x + 7, y, z + 24}, {x + 46, y, z + 24}, 2.4f);
    extWarmLight(press + vec3{0, 6, 5}, 14);
    indHighMastLight({x + 31, y, z + 11}, 15, true);
  }
}
