// Turnpike entrance to the air freight campus and the tank terminal.
void vig_turnpike_dispatch_paint() {}

void vig_turnpike_dispatch_build(bool nr) {
  const float y = terrainY(-2050, -851) + CURB;
  extFacadeBox(-2119, -2084, -886, -838, y, y + 15.6f, 0xab7849, M_FACADE, 3, 0xc5b99d, 62, nr, 1.35f);
  extFacadeBox(-2107, -2092, -882, -865, y + 16.15f, y + 20, 0x976441, M_BRICK, 0, 0xa59a84, 5, nr, 0);
  sign({-2119.18f, y + 7, -879}, {0, 0, 32}, {0, 6, 0}, tIndAirCargo, .2f);
  indTrailers({-2116, y, -794}, 9, 6, -1, 3, nr);
  indTrailers({-2036, y, -794}, 8, 6, -1, 8, nr);
  indStacks({-2008, y, -879}, 2, 4, 3, 95, nr);
  indStacks({-2008, y, -853}, 2, 3, 2, 34, nr);
  indHighMastLight({-2065, y, -817}, 17, nr);
  indHighMastLight({-1994, y, -908}, 18, nr);
  if (!nr) return;
  for (float x : {-2116.f, -2036.f}) fence({x, y, -789}, {x + 48, y, -789}, 2.4f);
  prop(PR_PHONE, {-2110, y, -837});
  prop(PR_BENCH, {-2107, y, -837});
  prop(PR_DUMPSTER, {-2101, y, -888});
  for (float z : {-912.f, -896.f}) line(-2128, z, -2021, z, .19f, 0xd9b157, y + .012f);
}
