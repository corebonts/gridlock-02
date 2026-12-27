// A neighborhood recreation hall, a pair of outdoor courts and a public forecourt.
inline static vec4 lm_hamilton_hall_title, lm_hamilton_hall_league;
void lm_hamilton_hall_paint() {
  lm_hamilton_hall_title = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0xd0c6ae);
    p.frame(0x95836b, 5, 3);
    p.text("HAMILTON HALL", F_COPPER, 45, 256, 61, 0x3c3126, 474);
    p.text("PUBLIC  RECREATION   *   1936", F_COND, 18, 256, 19, 0x635244, 418);
  });
  lm_hamilton_hall_league = gAtlas.add(192, 256, [](Paint &p) {
    p.all(0x1e463e);
    p.frame(0xe9cd84, 6, 6);
    p.text("HEIGHTS", F_IMPACT, 36, 96, 209, 0xf6e6c6, 155);
    p.text("HOOPS", F_COND, 40, 96, 163, 0xe5ae41, 160);
    p.disc(0xc86433, 96, 102, 39);
    for (int i : {-1, 1}) p.line(0x462e22, 96 + i * 29, 75, 96 - i * 29, 129, 3);
    p.text("FALL  LEAGUE  '02", F_COND, 20, 96, 32, 0xffefd7, 155);
  });
}

void lm_hamilton_hall_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.cx, z = pad.cz, y = CURB + .03f;
  extPlaza(pad.x0, pad.x1, pad.z0, pad.z1, y, 0xa79d91, nr);
  MB m = mb();
  Finish stone = S(0xc9bfa8, M_STONE, .84f, 0, .8f), bronze = S(0x38584e, M_METAL, .42f, 0, .68f);
  extFacadeBox(x - 30, x + 30, z - 25, z + 2, y, 18, 0x8c4334, M_FACADE, 6, 0xc9bfa8, 72, nr);
  extFacadeBox(x - 12, x + 12, z - 19, z - 4, 18, 24, 0x884638, M_FACADE, 3, 0xbaab92, 75, nr, 0);
  // Three recessed bronze doors under a limestone portico.
  for (int i = -1; i <= 1; ++i) {
    float a = x + i * 4.8f;
    m.st = bronze;
    m.bbox({a - 1.6f, y, z + 2.1f}, {a + 1.6f, 4.6f, z + 2.28f});
    m.st = S(0x26373a, M_PANE, .1f);
    for (float j : {-1.f, 1.f}) m.box({a + j * .74f, 2.4f, z + 2.3f}, {.65f, 1.66f, .04f});
  }
  for (int i : {-3, -1, 1, 3}) {
    float a = x + i * 2.4f;
    extBox({a - .55f, y, z + 4}, {a + .55f, 7.4f, z + 5.1f}, stone, SF_CONCRETE, nr);
    m.st = stone;
    m.box({a, 7.1f, z + 4.55f}, {.77f, .3f, .77f});
  }
  extBox({x - 9, 7.3f, z + 1.9f}, {x + 9, 9.7f, z + 5.8f}, stone, SF_CONCRETE, nr);
  sign({x - 6, 7.39f, z + 5.82f}, {12, 0, 0}, {0, 2.24f, 0}, lm_hamilton_hall_title, .09f);
  for (float s : {-1.f, 1.f}) {
    for (int i = 0; i < 4; i++) {
      float a = x + s * (10 + i * 6);
      m.st = stone;
      m.bbox({a - .45f, y, z + 1.97f}, {a + .45f, 18, z + 2.65f});
    }
    sign({x + s * 13 - 1.5f, 6, z + 2.4f}, {3, 0, 0}, {0, 4, 0}, lm_hamilton_hall_league, .1f);
    float a = x + s * 19;
    extGrindLedge({a - 6, y, z + 12}, {a + 6, y + .53f, z + 13}, 0x9c958a, 0x525354, "Hamilton Marble", nr);
    extPlanter({a - 3, y, z + 18}, {a + 3, y + .55f, z + 22}, 0x938a7d, 81 + (int)s, nr);
    if (nr) {
      prop(PR_BENCH, {a, y, z + 16}, PI);
      prop(PR_LANTERN, {x + s * 9, y, z + 11});
      extWarmLight({x + s * 5, 5, z + 4}, 15);
      extWarmLight({a, 5, z + 16}, 14);
    }
    // Local apartment wings backing onto the schoolyard.
    float cx = x + s * 53;
    extFacadeBox(cx - 18, cx + 18, z - 25, z - 7, y, 22 + s * 3, 0x9e6648, M_FACADE, 5, 0xc3b59f, 91 + (int)s, nr);
    extRooftopKit(cx - 18, cx + 18, z - 25, z - 7, 22 + s * 3, 99 + (int)s, nr);
    float cz = z + 10;
    extBox({cx - 16, y, cz - 10}, {cx + 16, y + .045f, cz + 10}, S(0x41665b, M_ASPHALT, .91f), SF_ASPHALT, nr);
    if (!nr) continue;
    auto stripe = [&](float a, float b, float c, float d) { line(cx + a, cz + b, cx + c, cz + d, .105f, 0xe6dfc7, y + .055f); };
    stripe(0, -7.5f, 0, 7.5f);
    for (float t : {-1.f, 1.f}) {
      stripe(-14, t * 7.5f, 14, t * 7.5f);
      stripe(14 * t, -7.5f, 14 * t, 7.5f);
      stripe(8 * t, -2.5f, 8 * t, 2.5f);
      for (float j : {-2.5f, 2.5f}) stripe(8 * t, j, 14 * t, j);
      prop(PR_HOOP, {cx + t * 13.4f, y + .045f, cz}, t > 0 ? PI : 0);
      prop(PR_LAMP, {cx + t * 15, y, cz + 11}, PI / 2);
      extWarmLight({cx + t * 12, 6, cz}, 15);
    }
    for (float dx : {-8.f, 0.f, 8.f})
      for (int i = 0; i < 20; ++i) {
        float a = i * TAU / 20, b = (i + 1) * TAU / 20;
        stripe(dx + 1.8f * cosf(a), 1.8f * sinf(a), dx + 1.8f * cosf(b), 1.8f * sinf(b));
      }
    tileRun(PR_WOOD_FENCE, {cx - 16, y, cz - 10.5f}, {cx + 16, y, cz - 10.5f}, 3);
  }
  // Patinated cupola, visible above the side streets.
  m.st = bronze;
  m.cyl({x, 24, z - 12}, {x, 26, z - 12}, 4.6f, 3.8f, 12);
  m.cyl({x, 26, z - 12}, {x, 32, z - 12}, 3.8f, .42f, 12);
  m.cyl({x, 32, z - 12}, {x, 35, z - 12}, .19f, .08f, 8);
  m.st = S(0xc4a363, M_METAL, .3f);
  m.ball({x, 35, z - 12}, {.34f, .34f, .34f}, 8, 5);
}
