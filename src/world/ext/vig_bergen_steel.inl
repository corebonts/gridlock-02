// Open steel service yard between the foundry substation and rail spur.
void vig_bergen_steel_paint() {}

void vig_bergen_steel_build(bool nr) {
  const float x = -2036, z = 142, y = terrainY(x, z) + CURB;
  const Finish rust = S(0x884530, M_METAL, .58f);
  const Finish girder = S(0x46535b, M_METAL, .53f, 0, .35f);
  MB m = mb();
  // Travelling crane over the clear east-west aisle.
  indYardCrane({x - 9, y, z}, 19, 12, true, 0xbb6525, nr);
  for (float side : {-1.f, 1.f}) {
    const float rz = z + side * 9.5f;
    m.st = girder;
    m.box({x, y + .055f, rz}, {32, .055f, .13f});
    if (nr) rail({{x - 32, y + .11f, rz}, {x + 32, y + .11f, rz}}, SF_METAL, "Bergen Crane Rail");
    for (int i = 0; i < 3; ++i) {
      float cx = x - 22 + i * 22, cz = z + side * 18;
      int rows = i == 1 ? 3 : side > 0 ? 2 : 4;
      for (int j = 0; j < rows; ++j) {
        float base = y + j * 1.1f;
        m.st = S(0x735336, M_WOOD, .9f);
        for (float dx : {-7.f, 0.f, 7.f}) m.box({cx + dx, base + .1f, cz}, {.28f, .1f, 3.4f});
        m.st = (i + j) & 1 ? rust : girder;
        if (!nr) {
          m.box({cx, base + .65f, cz}, {9, .45f, 3.2f});
          continue;
        }
        // Exposed flanges and webs at the cut ends of the beams.
        for (int k = -3; k <= 3; ++k) {
          float bz = cz + k * .94f;
          m.box({cx, base + .65f, bz}, {9, .4f, .07f});
          for (float h : {.26f, 1.04f}) m.box({cx, base + h, bz}, {9, .06f, .4f});
        }
      }
      if (nr) {
        solidBox({cx - 9, y, cz - 3.2f}, {cx + 9, y + rows * 1.1f, cz + 3.2f}, SF_METAL);
        rail({{cx - 9, y + rows * 1.1f, cz + 3.2f}, {cx + 9, y + rows * 1.1f, cz + 3.2f}}, SF_METAL, "Bergen I-Beams");
      }
    }
  }
  // Brick pattern shop and dispatch apron facing the stock.
  indSawtoothFactory({x, y, z - 40}, 56, 20, 8, 6, 0x754032, true, nr, &tIndFoundry);
  if (nr) {
    indHighMastLight({x + 33, y, z + 12}, 16, true);
    indHighMastLight({x - 33, y, z - 12}, 16, true);
  }
}
