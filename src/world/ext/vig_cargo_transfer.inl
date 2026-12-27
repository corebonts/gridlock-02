// Bonded storage between the two cargo sheds. The central aisle lines up
// with the airfield entrance, with turning space at both ends.
void vig_cargo_transfer_paint() {}

void vig_cargo_transfer_build(bool nr) {
  const float x = -2044, z = -301, y = terrainY(x, z) + CURB;
  static const unsigned paint[] = {0x344c65, 0x903d2b, 0x356258, 0xa97737, 0x889192, 0x762922};
  MB m = mb();
  for (int side : {-1, 1}) {
    for (int row = 0; row < 3; ++row) {
      for (int bay = 0; bay < 5; ++bay) {
        const int load = (bay * 7 + row * 3 + side + 1) % 5;
        if (!load && row != 1) continue;
        vec3 base{x - 39 + 16.f * bay, y, z + side * (10.f + row * 12) - 1.22f};
        int count = 1 + (load + row) % 3;
        for (int layer = 0; layer < count; ++layer) {
          int id = (bay + layer * 3 + row + side + 1) % 6;
          container(m, base + vec3{0, 2.6f * layer, 0}, true, paint[id], nr ? id * 2 + (side < 0) : -1);
        }
        if (nr) solidBox(base, base + vec3{12.2f, count * 2.6f, 2.44f}, SF_METAL);
      }
    }
  }
  indYardCrane({x + 14, y, z}, 30, 14, true, 0x427679, nr);
  for (float dx : {-43.f, 42.f}) indHighMastLight({x + dx, y, z + (dx < 0 ? 29 : -29)}, 17, nr);
  // Outbound trailers back up to the southern cross-dock. Incoming pallets
  // wait alongside the north shed, outside the Foundry Banks skate park.
  indTrailers({-2080, y, -214}, 8, 8.5f, 1, 2, nr);
  indStacks({-2056, y, -433}, 5, 3, 2, 6, nr);
  indStacks({-2056, y, -411}, 4, 2, 2, 21, nr);
  extFacadeBox(-2091, -2061, -191, -169, y, y + 9, 0x9a6547, M_FACADE, 2, 0xaaa18f, 19, nr, 1);
  sign({-2091.2f, y + 3, -190}, {0, 0, 20}, {0, 4, 0}, tIndAirCargo, .2f);
  if (!nr) return;
  for (float dz : {-25.f, -19.f, 16.f, 22.f}) prop(PR_CRATES, {x - 46, y, z + dz});
  for (float dx : {-43.f, 42.f})
    for (float dz : {-6.f, 6.f}) prop(PR_CRASHBARREL, {x + dx, y, z + dz});
  for (float dz : {-6.f, 6.f}) {
    m.st = S(0xc39538, M_PAINT, .78f);
    m.box({x, y + .02f, z + dz}, {41, .01f, .09f}, 4);
  }
  fence({x - 43, y, z - 38}, {x + 41, y, z - 38}, 2.4f);
  fence({x - 43, y, z + 38}, {x + 41, y, z + 38}, 2.4f);
}
