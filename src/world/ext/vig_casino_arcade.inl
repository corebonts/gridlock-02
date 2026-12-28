// North-south shopping passage. The glass vault stays open at both ends.
inline static vec4 vig_casino_arcade_tSign;

void vig_casino_arcade_paint() {
  vig_casino_arcade_tSign = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0x173d3c);
    p.frame(0xd3a05d, 4, 3);
    p.text("CASINO ARCADE", F_COPPER, 53, 256, 58, 0xffe6ad, 472);
    p.text("S H O P S    *    D I N I N G    *    C O C K T A I L S", F_COND, 17, 256, 20, 0xf6c77d, 453);
  });
}

void vig_casino_arcade_build(bool nr) {
  const vec3 o{-1650, terrainY(-1650, -1822.5f) + CURB, -1822.5f};
  const Finish brass = S(0xb78d52, M_METAL, .34f, 0, .8f), steel = S(0x224744, M_METAL, .42f, 0, .55f), stone = S(0xd1c4a8, M_STONE, .82f, 0, .8f);
  MB m = mb();
  m.X = mTrans(o);
  for (float s : {-1.f, 1.f}) {
    // The pair of former packing houses behind the display windows.
    float x = 33 * s;
    bluffFacade(o.x + x - 22, o.x + x + 22, o.z - 34, o.z + 34, o.y, o.y + 15, 0x894637, M_FACADE, 2, 0xc3b79f, 741, nr, 4.8f);
    bluffFacade(o.x + x - 17, o.x + x + 17, o.z - 29, o.z + 29, o.y + 15, o.y + 22, 0xad7c52, M_FACADE, 3, 0xd1c4a8, 756, nr, 0);
    extRooftopKit(o.x + x - 17, o.x + x + 17, o.z - 29, o.z + 29, o.y + 22.55f, 434, nr);
    extBox(o + vec3{9 * s - 2, 4.6f, -34}, o + vec3{9 * s + 2, 9, 34}, stone, SF_CONCRETE, nr);
    if (nr) solidBox(o + vec3{9 * s - 2, 0, -34}, o + vec3{9 * s + 2, 4.6f, 34}, SF_CONCRETE);
    for (float z : {-34.f, 34.f}) {
      float d = z / 34;
      panes(o + vec3{x - 21 * d, 0, z + d * .14f}, {d, 0, 0}, {0, 0, d}, 42, 9, 1, 3.6f, 3, .7f, 4, 341);
      extCanopy(o.x + x, o.z + z + d * 1.35f, o.y + 3.7f, 21, 1.42f, 0x275048, nr);
      extGrindLedge(o + vec3{x - 12, 0, z + d * 10 - .6f}, o + vec3{x + 12, .53f, z + d * 10 + .6f}, 0x897e71, 0xbc9966, "Arcade Run", nr);
      for (float dx : {-17.f, 17.f})
        extPlanter(o + vec3{x + dx - 2, 0, z + d * 10 - 2}, o + vec3{x + dx + 2, .5f, z + d * 10 + 2}, 0xc5b99d, int(410 + x + dx + z), nr);
    }
    panes(o + vec3{55.14f * s, 0, 32 * s}, {0, 0, -s}, {s, 0, 0}, 64, 15, 1, 3.3f, 3, .7f, 4, 386);
    // Each bay is recessed between wide stone piers. Keep the 3.5 m deep
    // display rooms clear of the main building's solid outer wall.
    for (int j = 0; j < 4; ++j) {
      float z = -24.f + j * 16;
      int si = shopIndex((s < 0 ? 0 : 4) + j, DS_JERSEY);
      MB front = facade(o + vec3{s * 7, 0, z}, {0, 0, s}, {-s, 0, 0});
      if (nr) {
        Rng r(710 + j + (s < 0 ? 4 : 0));
        storefront(front, -5, 10, si, 4.6f, 0xcbbba1, r, false);
        // Ace High's velvet necklace forms sit just inside the glass.
        if (s > 0 && j == 1) {
          front.st = S(0x291e32, M_CLOTH, .88f);
          front.box({0, .74f, -.55f}, {3, .19f, .4f});
          front.box({0, 1.4f, -.86f}, {3, .52f, .05f});
          for (int i = -2; i <= 2; ++i) {
            float u = 1.13f * i;
            front.st = S(0x18202d, M_CLOTH, .85f);
            front.cyl({u, .93f, -.5f}, {u, 1.63f, -.5f}, .33f, .2f, 10);
            front.st = brass;
            for (float side : {-1.f, 1.f}) front.cyl({u + .2f * side, 1.54f, -.34f}, {u, 1.18f, -.19f}, .016f, .016f, 5);
            front.st = S(i % 2 ? 0xf3dbbc : 0x92d0c0, M_METAL, .21f, .4f);
            front.ball({u, 1.15f, -.19f}, {.08f, .1f, .075f}, 8, 4);
          }
        }
        bladeSign(front, 6, 3.25f, 1.55f, .76f, tNeon[si], shops()[si].bg);
        extWarmLight(o + vec3{s * 5, 3.25f, z}, 8);
      } else {
        front.st = steel;
        front.bbox({-5, 0, -.2f}, {5, 4.6f, 0});
        shopFrontFar(front, -4.7f, 4.7f, 2.75f, 2.7f, SHOP_LATE, false);
        decal(front, {-4.8f, 3.05f, .1f}, {9.6f, 0, 0}, {0, .9f, 0}, tShop[si], .14f);
      }
    }
    m.st = stone;
    for (float z : {-30.5f, -16.f, 0.f, 16.f, 30.5f}) {
      float hd = fabsf(z) > 29 ? 3.5f : 3.f;
      m.box({9 * s, 2.3f, z}, {2, 2.3f, hd});
      m.st = steel;
      m.box({6.85f * s, 3.5f, z}, {.22f, 3.5f, .6f});
      m.st = brass;
      for (float y : {.4f, 4.5f, 6.85f}) m.box({6.84f * s, y, z}, {.3f, .11f, .75f});
      m.st = stone;
    }
    extBox(o + vec3{-9, 5.45f, 33.8f * s - .4f}, o + vec3{9, 8.6f, 33.8f * s + .4f}, steel, SF_METAL, nr);
    sign(o + vec3{-8 * s, 5.58f, 34.23f * s}, {16 * s, 0, 0}, {0, 2.88f, 0}, vig_casino_arcade_tSign, .27f);
    if (nr) {
      prop(PR_PHONE, o + vec3{11 * s, 0, 36 * s}, s * PI / 2);
      prop(PR_NEWSBOX, o + vec3{13 * s, 0, 36 * s}, s * PI / 2);
      for (float z : {-25.f, 0.f, 25.f}) prop(PR_BENCH, o + vec3{59 * s, 0, z}, s < 0 ? PI : 0);
    }
  }

  // Ribbed barrel vault with suspended schoolhouse globes.
  auto rib = [](float a, float z) { return vec3{7 * cosf(a), 7 + 4.4f * sinf(a), z}; };
  MB pane(&glass);
  pane.X = mTrans(o);
  pane.st = S(0x8db3aa, M_PANE, .13f);
  for (int i = 0; i < 10; i++) {
    vec3 a = rib(i * PI / 10, -34), b = rib((i + 1) * PI / 10, -34), span{0, 0, 68};
    pane.quad(a, b, b + span, a + span);
    pane.quad(a + span, b + span, b, a);
    m.st = steel;
    m.box(a + span * .5f, {.065f, .07f, 34});
    for (int j = 0; j <= 8; j += nr ? 1 : 4) {
      vec3 d{0, 0, 8.5f * j};
      strut(m, a + d, b + d, .17f, .17f);
    }
  }
  if (nr) {
    for (float x : {-5.6f, -5.3f, 5.3f, 5.6f}) {
      m.st = brass;
      m.box({x, .008f, 0}, {.065f, .005f, 34});
    }
    for (int j = -3; j <= 3; ++j) {
      float z = j * 8.5f;
      m.st = brass;
      m.cyl({0, 6.1f, z}, {0, 11.4f, z}, .05f, .05f, 6);
      m.cyl({0, 6, z}, {0, 6.35f, z}, .55f, .2f, 10);
      m.st = S(0xffdfae, M_GLOW, .5f, .55f);
      m.ball({0, 5.86f, z}, {.44f, .38f, .44f}, 10, 6);
      extWarmLight(o + vec3{0, 5.5f, z}, 10);
    }
  }
}
