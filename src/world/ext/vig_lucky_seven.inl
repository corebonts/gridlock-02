// The four dials are stopped at seven past seven, a local good-luck charm.
inline static vec4 vig_lucky_seven_tClock, vig_lucky_seven_tSign;

void vig_lucky_seven_paint() {
  vig_lucky_seven_tClock = gAtlas.add(256, 256, [](Paint &p) {
    p.all(0x244640);
    p.frame(0xc19653, 4, 5);
    p.disc(0xd0a457, 128, 128, 121);
    p.disc(0x202c2b, 128, 128, 114);
    p.disc(0xffedc4, 128, 128, 110);
    for (int j = 0; j < 60; j++) {
      float a = TAU * j / 60, r = j % 5 ? 98 : 82;
      p.line(0x201e20, 128 + r * sinf(a), 128 + r * cosf(a), 128 + 106 * sinf(a), 128 + 106 * cosf(a), j % 5 ? 2 : 6);
    }
    p.text("7", F_ROCK, 51, 128, 173, 0xb32620, 56);
    p.line(0x1f2925, 128, 128, 92, 76, 13);
    p.line(0x1f2925, 128, 128, 190, 196, 7);
    p.disc(0xbc3c23, 128, 128, 10);
  });
  vig_lucky_seven_tSign = gAtlas.add(384, 80, [](Paint &p) {
    p.all(0x183932);
    p.frame(0xe4ba65, 3, 3);
    p.text("LUCKY SEVEN PLAZA", F_COPPER, 38, 192, 40, 0xffdb94, 353);
  });
}

void vig_lucky_seven_build(bool nr) {
  const vec3 o{-1832.5f, terrainY(-1832.5f, -1822.5f) + CURB, -1822.5f};
  MB m = mb();
  m.X = mTrans(o);
  const Finish brass = S(0xb68940, M_METAL, .31f, 0, .7f), copper = S(0x39655c, M_METAL, .53f, 0, .43f), stone = S(0xccc1a9, M_STONE, .87f, 0, .8f),
               granite = S(0x766b62, M_STONE, .76f, 0, .5f);
  // Stepped campanile, north of the reflecting pool.
  auto tier = [&](float r, float a, float b, Finish f) { extBox(o + vec3{-r, a, -16 - r}, o + vec3{r, b, -16 + r}, f, SF_CONCRETE, nr); };
  tier(10, 0, .6f, granite);
  tier(9, .6f, 1.3f, stone);
  tier(7, 1.3f, 6, granite);
  tier(7.5f, 6, 7, stone);
  tier(5.6f, 7, 38, S(0xa98258, M_BRICK, .9f));
  tier(6.7f, 38, 39, brass);
  tier(6.1f, 39, 51, copper);
  tier(7, 51, 52, stone);
  tier(6.6f, 52, 53, brass);
  m.st = copper;
  m.cyl({0, 53, -16}, {0, 65, -16}, 7.8f, 1.2f, 8);
  m.st = brass;
  m.cyl({0, 65, -16}, {0, 73, -16}, .58f, .1f, 8);
  m.ball({0, 66, -16}, {1.4f, 1.4f, 1.4f}, 10, 6);
  for (vec3 n : {vec3{0, 0, 1}, {0, 0, -1}, {1, 0, 0}, {-1, 0, 0}}) {
    vec3 r{n.z, 0, -n.x}, p = o + vec3{0, 0, -16};
    MB wall = facade(p, r, n);
    decal(wall, {-5.75f, 39.25f, 6.12f}, {11.5f, 0, 0}, {0, 11.5f, 0}, vig_lucky_seven_tClock, .34f);
    decal(wall, {-6, 2.4f, 7.03f}, {12, 0, 0}, {0, 2.5f, 0}, vig_lucky_seven_tSign, .17f);
    for (int i = -2; i <= 2; ++i) {
      float h = 37 - abs(i) * 2.5f;
      wall.st = stone;
      wall.box({2.35f * i, (h + 7) * .5f, 5.75f}, {.43f, (h - 7) * .5f, .28f});
      wall.st = brass;
      wall.box({2.35f * i, h, 5.75f}, {.54f, .24f, .37f});
    }
    if (nr) extWarmLight(p + n * 9 + vec3{0, 3, 0}, 13);
  }

  // Tiered bronze fountain and four smaller jets.
  const vec3 c{0, 0, 17};
  auto basin = [&](float a, float b, float r, float s, Finish f) {
    m.st = f;
    m.cyl(c + vec3{0, a, 0}, c + vec3{0, b, 0}, r, s, nr ? 40 : 20);
  };
  basin(0, .62f, 13, 13, granite);
  basin(.62f, .72f, 13.2f, 13.2f, stone);
  basin(.72f, .755f, 12.5f, 12.5f, S(0x488988, M_WATER, .08f));
  basin(.76f, 4, 2.5f, 1.15f, copper);
  basin(4, 5, 1.15f, 4.6f, brass);
  basin(5, 7, 1.5f, .65f, copper);
  basin(7, 7.75f, .65f, 2.4f, brass);
  if (nr) {
    solid(SOL_CYL, o + c, {13.2f, 0, 13.2f}, 0, o.y, o.y + .75f, o.y + .75f, SF_CONCRETE);
    solid(SOL_CYL, o + c, {2, 0, 2}, 0, o.y, o.y + 7.75f, o.y + 7.75f, SF_METAL);
    emit.push_back({1, o + c + vec3{0, 7.8f, 0}});
    for (float x : {-6.f, 6.f})
      for (float z : {-6.f, 6.f}) {
        emit.push_back({4, o + c + vec3{x, .76f, z}});
        extWarmLight(o + c + vec3{x, 1, z}, 11, {.66f, .85f, 1.f});
      }
  }
  for (float s : {-1.f, 1.f}) {
    float x = 48 * s;
    // Two rows of trees framing a long, clear skating run.
    for (int j = -2; j <= 2; ++j) {
      float z = 19.f * j;
      for (float dx : {-15.f, 15.f}) extPlanter(o + vec3{x + dx - 3, 0, z - 2.5f}, o + vec3{x + dx + 3, .52f, z + 2.5f}, 0x9f907c, int(821 + x + dx + z), nr);
      if (nr) {
        prop(PR_BENCH, o + vec3{29 * s, 0, z}, s > 0 ? PI : 0);
        prop(PR_LANTERN, o + vec3{33 * s, 0, z + 4});
      }
    }
    for (float z : {-21.f, 21.f}) extGrindLedge(o + vec3{x - .75f, 0, z - 13}, o + vec3{x + .75f, .52f, z + 13}, 0xb0a38d, 0xc79946, "Lucky Seven", nr);
    if (nr) {
      prop(PR_HOTDOG, o + vec3{19 * s, 0, 39}, -PI / 2);
      prop(PR_TRASH, o + vec3{23 * s, 0, 39});
    }
  }
}
