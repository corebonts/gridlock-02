// Reclaimed-metal processing between the scrap crane and the power yard.
inline static vec4 vig_reclamation_tSign;

void vig_reclamation_paint() {
  vig_reclamation_tSign = gAtlas.add(384, 96, [](Paint &p) {
    p.all(0x32443b);
    p.frame(0xd0c8aa, 4, 2);
    p.text("MEADOW METALS", F_IMPACT, 40, 192, 59, 0xf2e5bf, 352);
    p.text("NON-FERROUS   *   COPPER   *   ALUMINUM", F_COND, 16, 192, 20, 0xdcb550, 344);
  });
}

void vig_reclamation_build(bool nr) {
  const float y = terrainY(-2222, 564) + CURB;
  const Finish iron = S(0x3e4847, M_METAL, .57f);
  MB m = mb();
  // Shredder house. A covered separator belt reaches across the truck lane.
  shed(-2264, -2200, 540, 576, y, 14, 0x7d877c, 0x544d42, nr);
  extBox({-2214, y, 542}, {-2193, y + 22, 572}, S(0x894834, M_BRICK, .91f), SF_BRICK, nr);
  extBox({-2214.4f, y + 22, 541.6f}, {-2192.6f, y + 22.55f, 572.4f}, iron, SF_METAL, nr);
  sign({-2192.9f, y + 12, 571}, {0, 0, -27}, {0, 6, 0}, vig_reclamation_tSign, .25f);
  indPipeBridge({-2192, y, 560}, {-2154, y, 560}, 7.06f, 3, nr);
  m.st = S(0x795b3d, M_CORRUGATE, .74f);
  strut(m, {-2263, y + 12, 554}, {-2310, y + 8, 554}, 4.5f, 3, true);
  if (nr) solid(SOL_WEDGE, {-2286.5f, 0, 554}, {23.5f, 0, 2.25f}, 0, y + 6.5f, y + 9.5f, y + 13.5f, SF_METAL);
  // Two cyclone dust collectors and extraction ducts on the service side.
  for (float x : {-2257.f, -2248.f}) {
    m.st = S(0x939893, M_METAL, .53f);
    m.cyl({x, y + 1, 583}, {x, y + 9, 583}, .7f, 3.3f, nr ? 16 : 8);
    m.cyl({x, y + 9, 583}, {x, y + 19, 583}, 3.3f, 3.3f, nr ? 16 : 8);
    m.tube({{x, y + 19, 583}, {x, y + 22, 583}, {x, y + 22, 565}, {x, y + 15, 565}}, 1, nr ? 10 : 6);
    m.st = iron;
    for (float dx : {-2.6f, 2.6f})
      for (float dz : {-2.f, 2.f}) m.box({x + dx, y + 5.2f, 583 + dz}, {.15f, 5.2f, .15f});
    if (nr) solid(SOL_CYL, {x, 0, 583}, {3.3f, 0, 3.3f}, 0, y, y + 22, y + 22, SF_METAL);
  }
  // Sorting bins under the belt, with alternating grades of scrap.
  for (int i = 0; i < 5; ++i) {
    float x = -2309.f - i * 22;
    extBox({x - 10, y, 543}, {x - 9, y + 3.8f, 573}, S(0x868379, M_STONE, .9f), SF_CONCRETE, nr);
    m.st = iron;
    m.cyl({x, y + 4, 554}, {x, y + 7, 554}, 1.8f, 4.5f, 6);
    for (float side : {-1.f, 1.f}) m.box({x + side * 3, y + 3, 554}, {.24f, 3, .3f});
    if (nr) solidBox({x - 3.5f, y, 551}, {x + 3.5f, y + 7, 557}, SF_METAL);
    Rng r(211 + i);
    for (int j = 0; j < (nr ? 34 : 7); ++j) {
      vec3 p{x + r.r(-5, 5), y, 565 + r.r(-3, 3)};
      m.st = S((i + j) % 3 ? 0x695143 : 0x89857a, M_METAL, .78f);
      m.box(p + vec3{0, r.r(.55f, 1.9f), 0}, {r.r(1, 2.8f), r.r(.5f, 1.5f), r.r(1, 2)});
    }
    if (nr) solidBox({x - 6, y, 561}, {x + 6, y + 2.7f, 569}, SF_METAL);
  }
  extBox({-2400, y + 7, 552}, {-2306, y + 8.6f, 556}, iron, SF_METAL, nr);
  indStacks({-2416, y, 489}, 7, 3, 2, 781, nr);
  indHighMastLight({-2320, y, 534}, 18, nr);
  indTrailers({-2257, y, 651}, 8, 7, -1, 4, nr);
  if (!nr) return;
  docks({-2201, y, 539.8f}, {-1, 0, 0}, {0, 0, -1}, 62, 6, 5, 5, 0);
  panes({-2193, y, 572}, {0, 0, -1}, {1, 0, 0}, 30, 5, 2, 4, 2, 3, 4, 72);
  for (float x : {-2312.f, -2352.f, -2394.f}) extWarmLight({x, y + 6.5f, 551}, 17);
}
