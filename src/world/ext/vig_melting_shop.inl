// The melt shop links the two old sawtooth halls, west of the rail spur.
void vig_melting_shop_paint() {}

void vig_melting_shop_build(bool nr) {
  const float y = terrainY(-2024, -2) + CURB;
  const Finish steel = S(0x424c4d, M_METAL, .58f);
  const Finish oxide = S(0x803e2c, M_BRICK, .92f);
  MB m = mb();
  extFacadeBox(-2021, -2001, -70, 72, y, y + 15, 0x844c37, M_FACADE, 2, 0x958975, 17, nr, 1.5f);
  extBox({-2030, y, -20}, {-2000, y + 24, 27}, oxide, SF_BRICK, nr);
  extBox({-2030.35f, y + 24, -20.35f}, {-1999.65f, y + 24.7f, 27.35f}, steel, SF_METAL, nr);
  shed(-2022, -2006, -14, 21, y + 24.7f, 5, 0x69716c, 0x433f38, nr);
  for (int i = 0; i <= 6; ++i) {
    float z = -19.5f + i * 7.65f;
    m.st = oxide;
    m.box({-2030.2f, y + 12, z}, {.38f, 12, .48f});
    if (i == 6) break;
    m.st = S(0x426071, M_CURTAIN, .24f);
    m.box({-2030.15f, y + 13, z + 3.8f}, {.17f, 5, 2.45f});
  }
  sign({-2030.65f, y + 18.5f, -13}, {0, 0, 32}, {0, 4.9f, 0}, tIndFoundry, .23f);
  // Tapered brick flues, iron hoops, and breeching over the service aisle.
  for (float z : {-12.f, 19.f}) {
    vec3 base{-2041, y, z};
    float h = z < 0 ? 46 : 38;
    m.st = oxide;
    m.cyl(base, base + vec3{0, h, 0}, 3.75f, 2, nr ? 20 : 10);
    m.st = steel;
    m.cyl(base + vec3{0, h - 1, 0}, base + vec3{0, h + .4f, 0}, 2.26f, 2.26f, 12);
    m.cyl(base + vec3{0, 11, 0}, base + vec3{12, 14, 0}, 2, 2, nr ? 14 : 7);
    m.st = S(0xff4624, M_GLOW, .42f, .98f);
    m.box(base + vec3{0, h + .65f, 0}, {.23f, .25f, .23f});
    if (!nr) continue;
    solid(SOL_CYL, base, {3.4f, 0, 3.4f}, 0, y, y + h + .4f, y + h + .4f, SF_BRICK);
    solidBox({-2041, y + 9, z - 2}, {-2030, y + 16, z + 2}, SF_METAL);
    m.st = steel;
    for (float k = 6; k < h - 2; k += 5) {
      float r = 3.86f - 1.75f * k / h;
      m.cyl(base + vec3{0, k, 0}, base + vec3{0, k + .32f, 0}, r, r, 20, false);
    }
    extWarmLight({-2032, y + 6, z}, 14);
  }
  // Old time office tucked inside the Airport Road fence.
  extFacadeBox(-2118, -2090, -89, -47, y, y + 12, 0x965c42, M_FACADE, 3, 0xb7af9b, 26, nr, 1.1f);
  vec3 tank{-2100, y + 12.55f, -79};
  if (nr) waterTower(tank, 1.5f);
  else waterTankFar(tank, 1.5f);
  if (!nr) return;
  docks({-2030.1f, y, -19.5f}, {0, 0, 1}, {-1, 0, 0}, 45.9f, 6, 4.3f, 5.4f, 1);
  poleSign({-2118, y, -37}, PI * .5f, 10, 2.5f, tIndFoundry, 3, true);
  prop(PR_PHONE, {-2104, y, -46});
  prop(PR_DUMPSTER, {-2094, y, -46});
  for (float z : {-24.f, 32.f})
    line(-2129, z, -2049, z, .24f, 0xd0a447, y + .012f);
}
