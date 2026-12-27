// Container interchange. Leave the stunt run below the gantry unobstructed.
void vig_box_depot_paint() {}

void vig_box_depot_build(bool nr) {
  const float y = terrainY(-2048, 300) + CURB;
  for (int side : {-1, 1}) {
    for (int row = 0; row < 2; ++row) {
      float z = 300.f + side * (32 + row * 28) - 5;
      indStacks({-2092.f + row * 13, y, z}, 8 - row, 4, row ? 3 : 4, 57 + side + row * 8, nr);
      if (nr)
        for (float edge : {z - 1, z + 13.4f}) line(-2095, edge, -1986, edge, .18f, 0xdcb464, y + .012f);
    }
    indHighMastLight({-1986, y, 300.f + side * 46}, 18, nr);
  }
  indYardCrane({-2011, y, 240}, 19, 16, true, 0x9c4920, nr);
  extFacadeBox(-2124, -2109, 263, 286, y, y + 8.5f, 0xb38758, M_FACADE, 3, 0xbdb7a1, 48, nr, 0);
  sign({-2124.15f, y + 3.2f, 265}, {0, 0, 19}, {0, 4, 0}, tIndPortGate, .2f);
  indWeighGate({-2116, y, 330}, 0, nr, &tIndPortGate);
  if (!nr) return;
  prop(PR_PHONE, {-2119, y, 287});
  prop(PR_DUMPSTER, {-2118, y, 261});
  for (float z : {294.f, 306.f}) line(-2129, z, -2096, z, .2f, 0xdcb464, y + .012f);
  for (float z : {219.f, 379.f}) fence({-2098, y, z}, {-1986, y, z}, 2.4f);
}
