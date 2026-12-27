// Precast yard north of the existing aggregate hopper. Leave the west
// apron open for parked trucks and the east-west route to the pipe bridge.
inline static vec4 vig_precast_tSign;

void vig_precast_paint() {
  vig_precast_tSign = gAtlas.add(384, 96, [](Paint &p) {
    p.all(0x9a4427);
    p.frame(0xefd2a1, 4, 3);
    p.text("PALISADE PRECAST", F_ROCK, 37, 192, 60, 0xfff1cf, 360);
    p.text("DRAIN PIPE   *   SLABS   *   BARRIERS", F_COND, 18, 192, 22, 0xffda83, 360);
  });
}

void vig_precast_build(bool nr) {
  const float x = -2040, z = 604, y = terrainY(x, z) + CURB;
  const Finish stone = S(0xb5afa3, M_STONE, .9f, 0, .6f);
  const Finish steel = S(0x485152, M_METAL, .54f);
  MB m = mb();
  // Batch house and silo bank, linked by a covered conveyor.
  extBox({x - 46, y, z - 22}, {x - 21, y + 16, z + 6}, S(0xc29d69, M_CORRUGATE), SF_METAL, nr);
  m.st = steel;
  m.box({x - 33.5f, y + 16, z - 8}, {13, .33f, 14.5f});
  m.box({x - 33.5f, y + 6, z - 8}, {12.65f, .4f, 14.15f});
  sign({x - 44, y + 8, z + 6.1f}, {21, 0, 0}, {0, 5.25f, 0}, vig_precast_tSign, .14f);
  sign({x - 46.1f, y + 8, z - 19}, {0, 0, 21}, {0, 5.25f, 0}, vig_precast_tSign, .14f);
  if (nr) {
    docks({x - 45, y, z + 6.05f}, {1, 0, 0}, {0, 0, 1}, 23, 3, 5, 4.7f, 2);
    extWarmLight({x - 33, y + 5.4f, z + 8}, 16);
  }
  for (int i = 0; i < 4; ++i) {
    float cx = x - 5 + i * 8, cz = z - 10;
    auto at = [&](float h) { return vec3{cx, y + h, cz}; };
    const int seg = nr ? 18 : 10;
    m.st = stone;
    m.cyl(at(0), at(23), 3.8f, 3.8f, seg);
    m.st = S(0xb0512e, M_METAL, .55f);
    m.cyl(at(18), at(20), 3.86f, 3.86f, seg, false);
    m.st = steel;
    m.cyl(at(23), at(24), 3.95f, 2.5f, seg);
    if (nr) {
      solid(SOL_CYL, {cx, 0, cz}, {3.8f, 0, 3.8f}, 0, y, y + 24, y + 24, SF_CONCRETE);
      m.cyl(at(0) + vec3{0, 0, 3.9f}, at(23) + vec3{0, 0, 3.9f}, .19f, .19f, 7);
      for (float h : {5.f, 10.f, 15.f}) m.cyl(at(h), at(h + .16f), 3.88f, 3.88f, seg, false);
    }
  }
  m.st = S(0x69716e, M_CORRUGATE);
  m.box({x + 7, y + 25.2f, z - 10}, {14, 1.25f, 1.8f});
  strut(m, {x - 25, y + 16, z - 10}, {x - 6, y + 25, z - 10}, 3.2f, 2.4f, true);
  if (nr) {
    solidBox({x - 7, y + 24, z - 11.8f}, {x + 21, y + 26.45f, z - 8.2f}, SF_METAL);
    solid(SOL_WEDGE, {x - 15.5f, 0, z - 10}, {9.5f, 0, 1.6f}, 0, y + 14.7f, y + 17.3f, y + 26.3f, SF_METAL);
  }

  // Hollow drain pipes stacked three, two, one on timber chocks.
  for (float cx : {x - 15, x, x + 15, x + 30, x + 45}) {
    float cz = z + (cx < x + 30 ? 23 : 8);
    m.st = S(0x6a4833, M_WOOD, .9f);
    for (float dz : {-2.f, 2.f}) m.box({cx, y + .14f, cz + dz}, {4, .14f, .3f});
    for (int row = 0; row < 3; ++row) {
      float h = y + .28f + row * 2.08f;
      if (nr) solidBox({cx - (3 - row) * 1.2f, h, cz - 3}, {cx + (3 - row) * 1.2f, h + 2.4f, cz + 3}, SF_CONCRETE);
      for (int j = 0; j < 3 - row; ++j) {
        vec3 a{cx + (2 * j + row - 2) * 1.2f, h + 1.2f, cz - 3}, b = a + vec3{0, 0, 6};
        m.st = stone;
        m.cyl(a, b, 1.2f, 1.2f, nr ? 16 : 8, !nr);
        if (!nr) continue;
        for (int k = 0; k < 16; ++k) {
          auto rim = [](int i) { return vec3{cosf(TAU * i / 16), sinf(TAU * i / 16), 0}; };
          vec3 u = rim(k), v = rim(k + 1);
          m.st = stone;
          m.quad(b + u, b + u * 1.2f, b + v * 1.2f, b + v);
          m.quad(a + v, a + v * 1.2f, a + u * 1.2f, a + u);
          m.st = S(0x5c5952, M_STONE, .93f);
          m.quad(a + u, b + u, b + v, a + v);
        }
      }
    }
  }
  extGrindLedge({x - 46, y, z + 22}, {x - 26, y + .62f, z + 24}, 0xa39d90, 0x564f45, "Precast Slab", nr);
  indHighMastLight({x + 39, y, z - 18}, 17, nr);
}
