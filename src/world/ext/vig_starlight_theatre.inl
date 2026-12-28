// Streamline Moderne concert hall. The high brick fly loft is visible behind
// the auditorium, with rehearsal rooms and offices along the side streets.
inline static vec4 vig_starlight_theatre_tSign, vig_starlight_theatre_tBill, vig_starlight_theatre_tPoster;

void vig_starlight_theatre_paint() {
  vig_starlight_theatre_tSign = gAtlas.add(512, 128, [](Paint &p) {
    p.all(0x731a26);
    p.frame(0xd99e4a, 4, 4);
    p.text("STARLIGHT", F_FUTURA, 85, 256, 77, 0xffedb5, 485, 0, 0x360e1a, 5);
    p.text("T   H   E   A   T   R   E", F_COPPER, 25, 256, 25, 0xffca65, 438);
  });
  vig_starlight_theatre_tBill = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0xffedb9);
    for (int j = 0; j < 4; j++) p.fill(0xbb9e77, 0, 31 * j, 512, 2);
    p.text("TONIGHT   *   THE VELVET ACES", F_COND, 37, 256, 65, 0x271f27, 490);
    p.text("TWO SHOWS    7 & 10 PM", F_COND, 32, 256, 25, 0x96281d, 445);
  });
  vig_starlight_theatre_tPoster = gAtlas.add(160, 256, [](Paint &p) {
    p.all(0x261d28);
    p.frame(0xefbd5c, 4, 4);
    for (int j = 0; j < 15; j++) {
      float a = TAU * j / 15;
      p.line(0x99432a, 80, 145, 80 + 66 * sinf(a), 145 + 66 * cosf(a), 4);
    }
    p.disc(0xffc659, 80, 145, 42);
    p.text("A", F_COPPER, 68, 80, 146, 0x922322, 66);
    p.text("LIVE ON STAGE", F_COND, 18, 80, 229, 0xf7dfbf, 126);
    p.text("VELVET", F_IMPACT, 40, 80, 74, 0xffecc9, 133);
    p.text("ACES", F_IMPACT, 45, 80, 34, 0xffb835, 133);
  });
}

void vig_starlight_theatre_build(bool nr) {
  const vec3 o{-2210, terrainY(-2210, -1957.5f) + CURB, -1957.5f};
  MB m = mb();
  m.X = mTrans(o);
  const Finish red = S(0x831c29, M_METAL, .42f, 0, .4f), brass = S(0xba8a4c, M_METAL, .32f, 0, .8f), stone = S(0xd9cfb8, M_STONE, .87f, 0, .8f),
               glow = S(0xffdf96, M_GLOW, .4f, .63f);
  bluffFacade(o.x - 42, o.x + 42, o.z - 46, o.z + 29, o.y, o.y + 21, 0x944937, M_BRICK, 0, 0xceb798, 273, nr);
  bluffFacade(o.x - 28, o.x + 28, o.z - 43, o.z - 16, o.y + 21, o.y + 35, 0x853c2d, M_BRICK, 0, 0xbbab94, 276, nr, 0);
  extRooftopKit(o.x - 28, o.x + 28, o.z - 43, o.z - 16, o.y + 35.55f, 283, nr);
  extBox(o + vec3{-30, 0, 29}, o + vec3{30, 16, 34}, stone, SF_CONCRETE, nr);
  for (float s : {-1.f, 1.f}) {
    float x = 54 * s;
    bluffFacade(o.x + x - 12, o.x + x + 12, o.z - 46, o.z + 33, o.y, o.y + 16, 0xae835b, M_FACADE, 2, 0xd3c7b1, 307, nr);
    panes(o + vec3{x - 12, 0, 33.15f}, {1, 0, 0}, {0, 0, 1}, 24, 6, 1, 3.2f, 2.7f, .65f, 3, 382);
    panes(o + vec3{66.16f * s, 0, 32 * s}, {0, 0, -s}, {s, 0, 0}, 76, 16, 1, 3.1f, 2.7f, .65f, 3, 383);
    extCanopy(o.x + x, o.z + 34.6f, o.y + 3.45f, 11.75f, 1.56f, 0x84212b, nr);
    extGrindLedge(o + vec3{x - 10, 0, 45}, o + vec3{x + 10, .53f, 46.6f}, 0xb6ab9a, 0xc39c5c, "Stage Door", nr);
    for (float dx : {-14.f, 14.f}) extPlanter(o + vec3{x + dx - 2, 0, 44}, o + vec3{x + dx + 2, .55f, 48}, 0xaaa090, int(271 + x + dx), nr);
    for (int j = 0; j < 4; j++) {
      float a = s * (18 + j * 3);
      float h = 30 - 3.4f * j;
      extBox(o + vec3{a - 1.42f, 0, 31}, o + vec3{a + 1.42f, h, 35}, stone, SF_CONCRETE, nr);
      m.st = brass;
      m.box({a, h - .7f, 33.1f}, {1.5f, .3f, 2.1f});
      m.box({a, h * .5f + 3, 35.04f}, {.4f, h * .5f - 5, .09f});
      m.st = glow;
      m.box({a, h * .5f + 3, 35.16f}, {.13f, h * .5f - 5, .05f});
      decal(m, {a - 1.08f, .75f, 35.05f}, {2.16f, 0, 0}, {0, 3.46f, 0}, vig_starlight_theatre_tPoster, .18f);
    }
    if (nr) {
      prop(PR_BENCH, o + vec3{32 * s, 0, 42}, PI / 2);
      prop(PR_NEWSBOX, o + vec3{30 * s, 0, 42}, PI / 2);
      prop(PR_PHONE, o + vec3{64 * s, 0, 38}, PI / 2);
      extWarmLight(o + vec3{22 * s, 4, 37}, 11);
    }
  }

  // Brass lobby doors, canopy, changeable letter board and backlit crown.
  for (int j = -7; j <= 7; ++j) {
    float x = 2.1f * j;
    m.st = brass;
    m.box({x, 2, 34.1f}, {1, 2, .14f});
    m.st = S(0x263839, M_CURTAIN, .17f);
    m.box({x, 2.2f, 34.26f}, {.89f, 1.65f, .04f});
    m.st = brass;
    m.box({x, 1.2f, 34.35f}, {.88f, .055f, .06f});
  }
  extBox(o + vec3{-18, 4.6f, 34}, o + vec3{18, 9.3f, 45}, red, SF_METAL, nr);
  extBox(o + vec3{-16, 9.3f, 34}, o + vec3{16, 17.4f, 37}, brass, SF_METAL, nr);
  decal(m, {-15.7f, 9.57f, 37.05f}, {31.4f, 0, 0}, {0, 7.56f, 0}, vig_starlight_theatre_tSign, .34f);
  for (float s : {-1.f, 1.f}) {
    decal(m, {s * 8.6f - 8.3f, 5.25f, 45.03f}, {16.6f, 0, 0}, {0, 3.3f, 0}, vig_starlight_theatre_tBill, .29f);
    decal(m, {18.03f * s, 5.6f, 39.5f + 5.25f * s}, {0, 0, -10.5f * s}, {0, 2.65f, 0}, vig_starlight_theatre_tSign, .28f);
    if (nr) {
      m.st = glow;
      for (int i = 0; i < 60; ++i) m.ball({-17.7f + .6f * i, 7 + s * 2, 45.04f}, {.12f, .12f, .12f}, 6, 4);
      for (float x : {3.f, 10.f, 16.f}) {
        m.box({x * s, 4.58f, 39.5f}, {.18f, .06f, 4.7f});
        extWarmLight(o + vec3{x * s, 4.2f, 40}, 12);
      }
    }
  }
  // Five tapered points edged with incandescent globes.
  for (int i = 0; i < 5; i++) {
    float a = TAU * i / 5;
    vec3 c{0, 23, 33}, tip{8 * sinf(a), 23 + 8 * cosf(a), 33};
    m.st = brass;
    m.cyl(c, tip, 2.65f, .07f, 8);
    if (nr) {
      m.st = glow;
      for (int j = 0; j < 8; j++) m.ball(lerp(c, tip, (j + 1) * .11f) + vec3{0, 0, 2.6f - j * .3f}, {.21f, .21f, .21f}, 6, 4);
    }
  }
  m.st = red;
  m.box({0, 19, 32}, {1.5f, 3, .6f});
}
