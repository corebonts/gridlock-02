// Low freight house between the two spurs under the Runway 36 approach.
inline static vec4 vig_rail_transfer_tSign;

void vig_rail_transfer_paint() {
  vig_rail_transfer_tSign = gAtlas.add(384, 80, [](Paint &p) {
    p.all(0x243b3a);
    p.frame(0xc3ac78, 4, 2);
    p.text("NORTH JERSEY TRANSFER", F_ROCK, 29, 192, 49, 0xeee1bc, 362);
    p.text("CARLOAD LOTS   *   TRACKS  3  &  4", F_COND, 16, 192, 18, 0xe9aa3b, 342);
  });
}

void vig_rail_transfer_build(bool nr) {
  const float y = terrainY(-2352, 182) + CURB;
  const Finish iron = S(0x334643, M_METAL, .56f);
  MB m = mb();
  // Offset the roof to shelter the loading platform at the east end.
  extGrindLedge({-2416, y, 162}, {-2284, y + 1.15f, 188}, 0x8d8376, 0x827969, "Freight Platform", nr);
  extBox({-2414, y + 1.15f, 165}, {-2334, y + 6.3f, 185}, S(0x99533d, M_BRICK, .91f), SF_BRICK, nr);
  extBox({-2417, y + 6.3f, 161}, {-2283, y + 6.8f, 189}, iron, SF_METAL, nr);
  for (float z : {163.f, 187.f})
    for (float x = -2330; x <= -2286; x += 11) {
      extBox({x - .18f, y + 1.15f, z - .18f}, {x + .18f, y + 6.3f, z + .18f}, iron, SF_METAL, nr);
      if (nr) {
        m.st = iron;
        for (float s : {-1.f, 1.f}) strut(m, {x, y + 4.7f, z}, {x + s * 2, y + 6.35f, z}, .13f, .16f);
      }
    }
  for (int i = 0; i < 7; ++i) {
    float x = -2408 + 11.f * i;
    m.st = S(0x828684, M_CORRUGATE, .74f);
    m.box({x, y + 7, 175}, {2.35f, .2f, 8});
  }
  sign({-2414.1f, y + 2.2f, 166}, {0, 0, 18}, {0, 3.75f, 0}, vig_rail_transfer_tSign, .18f);
  indTrailers({-2414, y, 188}, 10, 8, 1, 5, nr);
  indTrailers({-2252, y, 96}, 7, 6, 1, 3, nr);
  indStacks({-2426, y, 75}, 8, 3, 3, 62, nr);
  indStacks({-2400, y, 110}, 8, 4, 2, 23, nr);
  indStacks({-2426, y, 254}, 9, 4, 3, 87, nr);
  indStacks({-2411, y, 338}, 7, 3, 2, 77, nr);
  if (!nr) return;
  docks({-2414, y + 1.15f, 185.03f}, {1, 0, 0}, {0, 0, 1}, 80, 10, 4, 4, 3);
  docks({-2334, y + 1.15f, 164.97f}, {-1, 0, 0}, {0, 0, -1}, 80, 8, 5, 4);
  for (float x : {-2326.f, -2311.f, -2293.f}) {
    extWarmLight({x, y + 5.9f, 175}, 14);
    for (float z : {166.f, 169.f, 183.f}) prop(PR_CRATES, {x, y + 1.15f, z});
    m.st = S(0xffdf96, M_GLOW, .46f, .72f);
    m.box({x, y + 6.23f, 175}, {.25f, .08f, 2});
  }
  for (float z : {135.f, 232.f})
    line(-2428, z, -2260, z, .24f, 0xc69b43, y + .012f);
  fence({-2441, y, 62}, {-2285, y, 62}, 2.4f);
  fence({-2438, y, 368}, {-2321, y, 368}, 2.4f);
}
