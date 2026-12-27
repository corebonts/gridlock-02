// Sand, crushed stone and bagged cement beside the existing batch hopper.
void vig_batch_yard_paint() {}

void vig_batch_yard_build(bool nr) {
  const float y = terrainY(-2047, 718) + CURB;
  MB m = mb();
  const Finish cast = S(0x968e7d, M_STONE, .9f);
  extBox({-2092, y, 759}, {-2002, y + 4, 760}, cast, SF_CONCRETE, nr);
  for (int i = 0; i <= 4; ++i) {
    float x = -2092 + i * 22.5f;
    extBox({x - .5f, y, 722}, {x + .5f, y + 4, 759}, cast, SF_CONCRETE, nr);
    if (i == 4) break;
    static const unsigned stone[] = {0x9b8666, 0x655f57, 0xad9d76, 0x878379};
    float h = 9 - i % 3 * 2;
    m.st = S(stone[i], M_ROOF, .98f);
    for (int j = 0; j < 2; ++j) {
      vec3 p{x + 11, y, 748.f - j * 11};
      m.cyl(p, p + vec3{1, h - j * 2, 0}, 10.5f, 1.8f, nr ? 16 : 8);
      if (nr) solid(SOL_CYL, p, {9, 0, 9}, 0, y, y + h - j * 2, y + h - j * 2, SF_DIRT);
    }
  }
  // Open-sided bagging shed and loading apron east of the drive-under chute.
  const Finish iron = S(0x464a49, M_METAL, .58f);
  extBox({-2020, y + 8, 650}, {-1986, y + 8.6f, 698}, S(0x9c5e40, M_CORRUGATE), SF_METAL, nr);
  for (float x : {-2019.f, -1987.f})
    for (int j = 0; j <= 4; ++j) {
      float z = 651 + 11.5f * j;
      extBox({x - .26f, y, z - .26f}, {x + .26f, y + 8, z + .26f}, iron, SF_METAL, nr);
      m.st = iron;
      strut(m, {x, y + 6, z}, {x + (x < -2000 ? 3 : -3), y + 8, z}, .25f, .3f);
    }
  for (float z : {655.f, 669.f, 683.f}) {
    for (float x : {-2012.f, -1994.f}) {
      float h = x < -2000 ? 2.6f : 4;
      extBox({x - 3, y, z}, {x + 3, y + h, z + 6}, cast, SF_CONCRETE, nr);
      if (!nr) continue;
      m.st = iron;
      for (float dx : {-2.f, 2.f}) m.box({x + dx, y + h * .5f, z + 3}, {.09f, h * .5f + .02f, 3.03f});
    }
    if (nr) extWarmLight({-2003, y + 7.6f, z}, 17);
  }
  extFacadeBox(-2124, -2101, 658, 691, y, y + 7.8f, 0xb5986e, M_FACADE, 2, 0xb7af98, 42, nr, 0);
  sign({-2124.2f, y + 2.6f, 662}, {0, 0, 22}, {0, 4.2f, 0}, vig_precast_tSign, .25f);
  poleSign({-2114, y, 773}, 0, 12, 3, vig_precast_tSign, 3.5f, nr);
  indHighMastLight({-1992, y, 747}, 19, nr);
  if (nr) {
    fence({-2097, y, 769}, {-1988, y, 769}, 2.4f);
    prop(PR_PHONE, {-2110, y, 692});
    for (float z : {704.f, 716.f}) line(-2126, z, -1986, z, .19f, 0xd7bb6c, y + .012f);
  }
}
