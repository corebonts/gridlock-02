// Three stretches of 33rd Street. A covered arcade, produce court and
// late-night music row share a scale and a palette, but different tenants.
inline static vec4 lm_lantern_window[12], lm_lantern_seoul, lm_lantern_shop[12], lm_lantern_blade[6], lm_lantern_gate[3];

void lm_lantern_market_paint() {
  // Hand-painted 서울 (Seoul). The embedded Latin fonts lack Hangul.
  lm_lantern_seoul = gAtlas.add(128, 256, [](Paint &p) {
    const unsigned cream = 0xffe6af, ink = 0x8c211c;
    p.all(ink);
    p.frame(0xe4b96c, 4, 4);
    p.line(cream, 45, 229, 45, 201, 9);
    p.line(cream, 45, 201, 21, 161, 9);
    p.line(cream, 45, 201, 70, 165, 9);
    p.line(cream, 67, 196, 98, 196, 9);
    p.line(cream, 98, 236, 98, 148, 9);
    p.disc(cream, 64, 112, 31, 16);
    p.disc(ink, 64, 112, 21, 9);
    p.line(cream, 18, 85, 110, 85, 8);
    p.line(cream, 64, 85, 64, 69, 8);
    for (float v : {60.f, 42.f, 24.f}) p.line(cream, 31, v, 97, v, 8);
    p.line(cream, 94, 60, 94, 42, 8);
    p.line(cream, 34, 42, 34, 24, 8);
  });
  const char *names[] = {"SEOUL TABLE",      "HAN RIVER BOOKS", "MOON RICE CAKES", "BELLFLOWER TEA", "LUCKY PEAR",  "JADE BAKERY",
                         "EASTERN FISH CO.", "LIN'S NOODLES",   "33 KARAOKE",      "STAR VHS",       "TOKYO DISCS", "KIM'S PHOTO"};
  const char *subs[] = {"KOREAN BBQ   *   OPEN 24 HOURS",
                        "KOREAN PAPERS & MAGAZINES",
                        "FRESH TTEOK   *   SINCE 1974",
                        "GINSENG & HERBS",
                        "FRUIT & VEGETABLES",
                        "PINEAPPLE BUNS   *   EGG TARTS",
                        "FRESH DAILY   *   WHOLESALE",
                        "HAND PULLED   *   SOUP DUMPLINGS",
                        "PRIVATE ROOMS   *   2ND FLOOR",
                        "HONG KONG MOVIES   *   RENTALS",
                        "IMPORT CDS & VINYL",
                        "ONE HOUR FILM   *   PASSPORTS"};
  const char *blades[] = {"BBQ", "TEA", "BUNS", "FISH", "VHS", "CDS"};
  const char *gates[] = {"SEOUL ARCADE", "LANTERN MARKET", "STAR PLAZA"};
  unsigned paint[] = {0x952820, 0x184f49, 0x943124, 0x26415c};
  for (int i = 0; i < 12; ++i)
    lm_lantern_shop[i] = gAtlas.add(384, 88, [&](Paint &p) {
      p.all(paint[(i + i / 4) % 4]);
      p.frame(0xe4b96c, 2, 3);
      p.text(names[i], i % 3 ? F_COND : F_ROCK, 44, 192, 56, 0xfff0ce, 352);
      p.text(subs[i], F_HELV, 16, 192, 20, 0xf3cb80, 352);
    });
  const char *offers[] = {"BULGOGI",   "DAILIES", "TTEOK", "GREEN TEA", "LYCHEES", "EGG TARTS",
                          "LIVE CRAB", "WONTONS", "SING!", "RENTALS",   "IMPORTS", "1 HOUR"};
  for (int i = 0; i < 12; ++i)
    lm_lantern_window[i] = gAtlas.add(192, 128, [&](Paint &p) {
      Rng r(533 + i);
      p.all(0x282926);
      p.text(offers[i], F_COND, 26, 96, 105, i % 2 ? 0xf3b24c : 0xe9d992, 178);
      for (int k = 0; k < 2; ++k) {
        float v = k * 40.f;
        p.fill(0x775139, 0, v, 192, 7);
        if (i == 1 || i >= 8) {
          for (int j = 0; j < 17; ++j) {
            float u = j * 11.f + 3;
            p.fill(paint[r.i(4)], u, v + 7, 10, r.r(24, 33));
            p.fill(0xeed5a5, u, v + 10, 10, 5);
          }
        } else {
          for (int j = 0; j < 3; ++j) {
            float u = j * 62.f + 32;
            p.disc(0xcabda6, u, v + 17, 28, 8);
            for (int l = 0; l < 7; ++l) p.disc(i == 4 ? 0x9a3922 : i == 3 ? 0x81944b : 0xe7ac62, u + r.r(-18, 18), v + r.r(19, 31), 6, 5);
          }
        }
      }
    });
  for (int i = 0; i < 6; ++i)
    lm_lantern_blade[i] = gAtlas.add(80, 256, [&](Paint &p) {
      p.all(paint[i % 4]);
      p.frame(0xffcf77, 3, 3);
      int n = (int)strlen(blades[i]);
      for (int j = 0; j < n; ++j) {
        char c[] = {blades[i][j], 0};
        p.text(c, F_IMPACT, 58, 40, 246 - (j + .5f) * 236 / n, 0xffefcd, 58);
      }
    });
  for (int i = 0; i < 3; ++i)
    lm_lantern_gate[i] = gAtlas.add(448, 96, [&](Paint &p) {
      p.all(0x173f3b);
      p.frame(0xc89142, 5, 3);
      p.text(gates[i], F_COPPER, 48, 224, 50, 0xffda82, 410);
    });
}

void lm_lantern_market_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const int row = b.i - A5;
  const float y = CURB + .025f, cx = pad.cx + (row - 1) * 9, cz = pad.cz;
  extPlaza(pad.x0, pad.x1, pad.z0, pad.z1, y, 0xa69786, nr);
  MB m = mb();
  Finish iron = S(0x24282a, M_METAL, .46f), red = S(0x87251d, M_WOOD, .82f);
  const unsigned brick[] = {0x884638, 0x9c7858, 0x764331, 0xb48f68, 0x814636};
  const unsigned cloth[] = {0x942421, 0x1e5a3a, 0x973922, 0x1a345c};
  // Separate narrow lots, with a north-south cut through the middle.
  for (int side : {-1, 1}) {
    float a = side < 0 ? pad.x0 + .5f : cx + 10, e = side < 0 ? cx - 10 : pad.x1 - .5f;
    float w = (e - a) / 4;
    for (int i = 0; i < 4; ++i) {
      int j = (i + row + (side > 0 ? 2 : 0)) % 4, seed = b.id + 11 * i + side;
      float x = a + (i + .5f) * w, h = 16 + 3.4f * ((i * 3 + row + side + 5) % 5) + row * 2;
      float d = 21 - j * .4f;
      extFacadeBox(x - w * .5f + .09f, x + w * .5f - .09f, cz - d, cz + d, y, h, brick[(i + side + row + 5) % 5], M_FACADE, j, 0xb7a58d, seed, nr,
                   4.65f);
      if (nr && (i + row) % 2) extRooftopKit(x - w * .5f, x + w * .5f, cz - d, cz + d, h + .55f, seed, true);
      // Shop windows turn the corner onto the avenues and into the arcade.
      if (i == 0 || i == 3) {
        float t = i == 0 ? -1.f : 1.f;
        MB end = facade({x + t * w * .5f, y, cz}, {0, 0, -t}, {t, 0, 0});
        for (int k = -1; k <= 1; ++k) {
          float u = k * 12.f;
          end.st = iron;
          end.box({u, 2.1f, .1f}, {5.84f, 2.1f, .06f});
          decal(end, {u - 5.7f, 2.93f, .18f}, {11.4f, 0, 0}, {0, 1.22f, 0}, lm_lantern_shop[row * 4 + (k + j + 1) % 4], .17f);
          if (!nr) continue;
          for (int l : {-2, 0, 2})
            decal(end, {u + l * 2.25f - 1.08f, .36f, .18f}, {2.16f, 0, 0}, {0, 2.35f, 0}, lm_lantern_window[row * 4 + (k + j + 1) % 4], .12f);
          end.st = S(cloth[(k + j + 1) % 4], M_CLOTH, .82f);
          end.box({u, 2.79f, .84f}, {5.76f, .1f, .74f});
        }
        if (row == 0) decal(end, {-2.4f, 5, .25f}, {4.8f, 0, 0}, {0, 9.6f, 0}, lm_lantern_seoul, .32f);
      }
      for (int s : {-1, 1}) {
        int shop = (j + (s < 0 ? 2 : 0)) % 4;
        MB f = facade({x, y, cz + s * d}, {(float)s, 0, 0}, {0, 0, (float)s});
        float hw = w * .5f - .55f;
        f.st = iron;
        f.bbox({-hw, 0, .12f}, {hw, 4.4f, .26f});
        f.st = S(0x49605c, M_PANE, .14f, .09f);
        f.bbox({-hw + .15f, .4f, .27f}, {hw - .15f, 2.85f, .3f});
        decal(f, {-hw, 3, .32f}, {2 * hw, 0, 0}, {0, 1.4f, 0}, lm_lantern_shop[row * 4 + shop], .23f);
        f.st = S(cloth[shop], M_CLOTH, .83f);
        f.quad({-hw, 2.62f, 1.85f}, {hw, 2.62f, 1.85f}, {hw, 3, .3f}, {-hw, 3, .3f});
        f.bbox({-hw, 2.4f, 1.8f}, {hw, 2.62f, 1.86f});
        if (!nr) continue;
        for (int k : {-3, 2}) {
          float u = hw * k / 4;
          decal(f, {u + .08f, .52f, .315f}, {hw / 4 - .16f, 0, 0}, {0, 1.47f, 0}, lm_lantern_window[row * 4 + shop], .16f);
        }
        f.st = S(0xc7b99b, M_METAL, .44f);
        for (int k = -3; k <= 3; ++k) f.box({hw * k / 4, 1.44f, .33f}, {.04f, 1.4f, .035f});
        f.st = iron;
        f.bbox({-1, 0, .34f}, {1, 2.55f, .39f});
        f.st = S(0x674737, M_WOOD);
        for (float u : {-.48f, .48f}) {
          f.box({u, 1.23f, .4f}, {.44f, 1.22f, .03f});
          decal(f, {u - .35f, .83f, .44f}, {.7f, 0, 0}, {0, 1.28f, 0}, tPosters[(j + i * 2) % 12]);
        }
        if (s > 0 && i == 1) fireEscape(f, -2.7f, 5.4f, 5, 3, 3.4f, seed);
        if ((i + (s > 0)) % 2) {
          float u = hw - .9f;
          f.st = iron;
          for (float v : {5.4f, 10.f}) f.box({u, v, 1.23f}, {.08f, .1f, 1.23f});
          f.box({u, 7.7f, 1.6f}, {.17f, 2.72f, .81f});
          for (int t : {-1, 1})
            decal(f, {u + t * .18f, 5.08f, 1.6f + t * .77f}, {0, 0, -t * 1.54f}, {0, 5.24f, 0},
                  row == 0 && i == 2 ? lm_lantern_seoul : lm_lantern_blade[row * 2 + i / 2], .38f);
          extWarmLight({x, 3.8f, cz + s * (d + 2.6f)}, 10);
        }
        if (s > 0) prop(row == 1 ? PR_FRUITSTAND : row == 2 ? PR_CDTABLE : PR_AFRAME, {x + 4, y, cz + d + 3}, PI / 2);
      }
    }
  }

  // Timber gateway with raised roof ends, looking down the market lane.
  float z = cz + 19;
  for (int s : {-1, 1}) {
    float x = cx + s * 6;
    extBox({x - .48f, y, z - .48f}, {x + .48f, 1.1f, z + .48f}, S(0x948b80, M_STONE), SF_CONCRETE, nr);
    extBox({x - .31f, 1, z - .31f}, {x + .31f, 7.6f, z + .31f}, red, SF_WOOD, nr);
    extGrindLedge({cx + (s < 0 ? -8 : 7), y, cz - 10}, {cx + (s < 0 ? -7 : 8), y + .51f, cz + 8}, 0x9d8e7c, 0x443832, "Market Bench", nr);
    if (nr) {
      prop(PR_LANTERN, {x, y, cz - 17});
      for (int k = -1; k <= 1; ++k) {
        float u = cx + s * 4.8f, v = cz + k * 10.f + s * 1.5f;
        if (row == 0) {
          prop(k == 0 ? PR_CAFE_TABLE : PR_CAFE_UMBRELLA, {u, y, v});
          for (float dz : {-1.f, 1.f}) prop(PR_CHAIR, {u, y, v + dz}, dz * PI / 2);
          continue;
        }
        // Side stalls flank a clear aisle. Canvas ridgepoles straddle the
        // produce or record tables, leaving the facade signs visible.
        prop(row == 1 ? PR_FRUITSTAND : PR_CDTABLE, {u, y, v}, -s * PI / 2);
        prop(PR_CRATES, {u + s * .55f, y, v + 1.4f}, 0);
        for (float dz : {-1.65f, 1.65f}) {
          m.st = iron;
          for (float dx : {-.73f, .73f}) m.box({u + dx, y + 1.23f, v + dz}, {.04f, 1.23f, .04f});
        }
        for (int j = 0; j < 8; ++j) {
          float a = v - 1.92f + .48f * j;
          m.st = S(j % 2 ? 0xddd2ae : cloth[(row + k + s + 4) % 4], M_CLOTH, .82f);
          for (float dx : {-1.1f, 1.1f}) {
            float b = dx < 0 ? a : a + .48f, c = dx < 0 ? a + .48f : a;
            m.quad({u, 3.05f, b}, {u + dx, 2.45f, b}, {u + dx, 2.45f, c}, {u, 3.05f, c});
            m.box({u + dx, 2.36f, a + .24f}, {.024f, .09f, .24f});
          }
        }
      }
    }
  }
  m.st = red;
  m.box({cx, 6.45f, z}, {7.5f, 1, .32f});
  for (int s : {-1, 1}) sign({cx - s * 4.4f, 5.58f, z + s * .34f}, {s * 8.8f, 0, 0}, {0, 1.76f, 0}, lm_lantern_gate[row], .24f);
  auto eave = [&](float dx) {
    float end = std::max(0.f, fabsf(dx) - 5);
    return vec3{cx + dx, 7.6f + .09f * end * end, z};
  };
  for (int i = -8; i < 8; ++i) {
    vec3 a = eave(i), b = eave(i + 1), trim{0, .22f, 0};
    m.st = S(0x244d43, M_METAL, .5f);
    strut(m, a, b, 2.9f, .44f, true);
    m.st = S(0xba8838, M_METAL, .38f);
    strut(m, a - trim, b - trim, 3, .12f, true);
  }
  if (!nr) return;
  for (int r = -2; r <= 2; ++r) {
    float v = cz + r * 7.f;
    auto cord = [&](int i) { return vec3{cx + i * 2.f, 6.2f + i * i * .066f, v}; };
    for (int i = -5; i < 5; ++i) {
      m.st = iron;
      m.cyl(cord(i), cord(i + 1), .023f, .023f, 5, false);
      if (i == -5) continue;
      vec3 p = cord(i);
      m.st = S(i % 2 ? 0xb92814 : 0xe37926, M_GLOW, .5f, .5f);
      m.ball(p - vec3{0, .49f, 0}, {.35f, .46f, .35f}, 10, 6);
      m.st = S(0xaa7725, M_METAL, .45f);
      for (float dy : {.08f, .9f}) m.box(p - vec3{0, dy, 0}, {.16f, .06f, .16f});
      m.cyl(p - vec3{0, .94f, 0}, p - vec3{0, 1.21f, 0}, .025f, .055f, 6);
    }
    extWarmLight({cx, 4.8f, v}, 12, {1, .56f, .27f});
  }
}
