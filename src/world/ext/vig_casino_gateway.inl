// Motorist welcome sign, visitors' bureau and an adjoining bus ticket hall.
inline static vec4 vig_casino_gateway_tSign, vig_casino_gateway_tBureau;

void vig_casino_gateway_paint() {
  vig_casino_gateway_tSign = gAtlas.add(512, 256, [](Paint &p) {
    p.all(0x751f25);
    p.frame(0xf5b73f, 5, 5);
    p.frame(0xffedb2, 14, 2);
    for (int i = 0; i < 32; ++i)
      for (float y : {9.f, 247.f}) p.disc(0xffefa8, 16 + i * 15.5f, y, 3);
    p.text("Welcome to", F_BRUSH, 55, 256, 207, 0xffcf73, 330);
    p.text("CASINO CITY", F_IMPACT, 102, 256, 126, 0xfff0bd, 464, 0, 0x331b1f, 6);
    p.text("PALISADE HEIGHTS  *  NEW JERSEY", F_COND, 30, 256, 46, 0xffca64, 440);
  });
  vig_casino_gateway_tBureau = gAtlas.add(512, 88, [](Paint &p) {
    p.all(0x173b40);
    p.frame(0xd09f42, 4, 3);
    p.text("VISITOR CENTER", F_COPPER, 45, 256, 55, 0xffedc4, 476);
    p.text("BUS TICKETS    *    HOTEL RESERVATIONS    *    FREE MAPS", F_COND, 18, 256, 20, 0xffc966, 455);
  });
}

void vig_casino_gateway_build(bool nr) {
  const vec3 o{-1490, terrainY(-1490, -1822.5f) + CURB, -1822.5f};
  MB m = mb();
  m.X = mTrans(o);
  const Finish brass = S(0xc49341, M_METAL, .31f, 0, .8f), red = S(0x83202a, M_METAL, .44f, 0, .4f), stone = S(0xd3c5a5, M_STONE, .87f, 0, .8f),
               bulb = S(0xffdf89, M_GLOW, .4f, .55f);
  // Double-faced porcelain enamel over a riveted ladder frame at the crest.
  extBox(o + vec3{42, 0, -54}, o + vec3{49, 1.3f, -28}, stone, SF_CONCRETE, nr);
  for (float z : {-49.f, -33.f}) {
    extBox(o + vec3{44.6f, 1, z - .85f}, o + vec3{46.4f, 24, z + .85f}, red, SF_METAL, nr);
    m.st = brass;
    for (float y : {1.5f, 3.f, 8.f, 22.f}) m.box({45.5f, y, z}, {1.08f, .23f, 1.05f});
    m.st = bulb;
    m.ball({45.5f, 24, z}, {1, 1, 1}, 10, 6);
    if (nr) extWarmLight(o + vec3{47, 6, z}, 16);
  }
  extBox(o + vec3{44, 8, -54}, o + vec3{47, 21, -28}, brass, SF_METAL, nr);
  for (float s : {-1.f, 1.f}) {
    float x = 45.5f + s * 1.52f;
    sign(o + vec3{x, 8.48f, -41 + 12 * s}, {0, 0, -24 * s}, {0, 12, 0}, vig_casino_gateway_tSign, .36f);
    if (nr) {
      m.st = bulb;
      for (float z : {-53.45f, -28.55f})
        for (int j = 0; j < 20; ++j) m.ball({x, 8.7f + j * .61f, z}, {.13f, .13f, .13f}, 6, 4);
    }
  }
  // Eight-point finial and tiered pedestal.
  m.st = red;
  m.box({45.5f, 23, -41}, {.5f, 2, .52f});
  for (int j = 0; j < 8; j++) {
    float a = PI * j / 4, l = j % 2 ? 3.2f : 5.2f;
    m.st = brass;
    m.cyl({45.5f, 25.5f, -41}, {45.5f, 25.5f + l * sinf(a), -41 + l * cosf(a)}, 1.05f, .04f, 6);
  }
  m.st = bulb;
  m.ball({45.5f, 25.5f, -41}, {1.25f, 1.25f, 1.25f}, 12, 8);

  bluffFacade(o.x - 52, o.x - 18, o.z - 46, o.z + 45, o.y, o.y + 20, 0xa37e58, M_FACADE, 2, 0xd1c2a3, 450, nr);
  bluffFacade(o.x - 48, o.x - 22, o.z - 39, o.z - 6, o.y + 20, o.y + 29, 0x956643, M_FACADE, 2, 0xd1c2a3, 453, nr, 0);
  extRooftopKit(o.x - 48, o.x - 22, o.z - 39, o.z - 6, o.y + 29.55f, 534, nr);
  bluffFacade(o.x - 18, o.x + 23, o.z - 18, o.z + 33, o.y, o.y + 8, 0x546d6b, M_CURTAIN, 0, 0xd9cdae, 446, nr, 0);
  extBox(o + vec3{23, 4, -21}, o + vec3{30, 4.55f, 36}, brass, SF_METAL, nr);
  extBox(o + vec3{29.5f, 4.55f, -4}, o + vec3{30, 8.6f, 19}, red, SF_METAL, nr);
  sign(o + vec3{30.03f, 4.63f, 18.8f}, {0, 0, -22.6f}, {0, 3.8f, 0}, vig_casino_gateway_tBureau, .25f);
  for (float z = -16; z <= 32; z += 6) {
    extBox(o + vec3{28.55f, 0, z - .28f}, o + vec3{29.15f, 4, z + .28f}, stone, SF_CONCRETE, nr);
    if (nr) {
      m.st = brass;
      m.box({23.1f, 2, z}, {.16f, 2, .13f});
      extWarmLight(o + vec3{26, 3.8f, z}, 8);
    }
  }
  for (float z : {-36.f, 44.f}) {
    extGrindLedge(o + vec3{-9, 0, z}, o + vec3{18, .54f, z + 1.3f}, 0x897566, 0xd1a24a, "Ticket Line", nr);
    for (float x : {-11.f, 22.f}) extPlanter(o + vec3{x - 1.6f, 0, z - 1.6f}, o + vec3{x + 1.6f, .55f, z + 1.6f}, 0xb8a78e, int(180 + x + z), nr);
  }
  for (float z : {-14.f, 12.f, 37.f}) {
    extPlanter(o + vec3{44, 0, z - 2}, o + vec3{48, .5f, z + 2}, 0xb5a889, int(567 + z), nr);
    if (nr) {
      prop(PR_BENCH, o + vec3{42, 0, z}, PI);
      prop(PR_LANTERN, o + vec3{46, 0, z + 4});
    }
  }
  if (nr) {
    prop(PR_NEWSSTAND, o + vec3{6, 0, -23}, -PI / 2);
    prop(PR_PHONE, o + vec3{36, 0, 26}, PI);
    prop(PR_BIKERACK, o + vec3{36, 0, 32}, PI);
  }
}
