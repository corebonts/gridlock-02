// Turnpike fuel dispatch. Tanker lanes run north-south, west of the
// existing warehouse's through route and the four big storage tanks.
inline static vec4 vig_fuel_rack_tSign;

void vig_fuel_rack_paint() {
  vig_fuel_rack_tSign = gAtlas.add(384, 80, [](Paint &p) {
    p.all(0x802a21);
    p.frame(0xe4cba3, 3, 2);
    p.text("HUDSON FUEL", F_IMPACT, 33, 192, 49, 0xf6efdc, 354);
    p.text("TANKER DISPATCH  *  NO SMOKING", F_COND, 15, 192, 18, 0xffc963, 346);
  });
}

void vig_fuel_rack_build(bool nr) {
  const float x = -2095, z = -946, y = terrainY(x, z) + CURB;
  const Finish red = S(0x9e3b2d, M_METAL, .5f);
  const Finish iron = S(0x3e4544, M_METAL, .54f);
  MB m = mb();
  indTankFarm({x + 22, y, z}, 1, 4, 2.4f, 12, true, 0xd5d3c7, 0x99392a, nr);
  extFacadeBox(x - 29, x - 16, z - 17, z + 12, y, y + 5.2f, 0x955940, M_FACADE, 2, 0xb7ac94, 13, nr, 0);
  sign({x - 29.1f, y + 1.4f, z - 11}, {0, 0, 17}, {0, 3.4f, 0}, vig_fuel_rack_tSign, .16f);
  extBox({x - 11, y + 7, z - 16}, {x + 11, y + 7.8f, z + 16}, red, SF_METAL, nr);
  m.st = S(0x8e9290, M_CORRUGATE, .74f);
  m.box({x, y + 7.86f, z}, {10.8f, .09f, 15.8f});
  extGrindLedge({x - 1.6f, y, z - 14}, {x + 1.6f, y + .48f, z + 14}, 0x88847b, 0xe7a834, "Tanker Island", nr);
  for (float dz : {-12.f, 0.f, 12.f}) {
    for (float dx : {-10.f, 0.f, 10.f}) {
      extBox({x + dx - .2f, y, z + dz - .2f}, {x + dx + .2f, y + 7, z + dz + .2f}, iron, SF_METAL, nr);
      if (nr) {
        m.st = S(0xe4a62b, M_PAINT);
        m.box({x + dx, y + 1, z + dz}, {.24f, .95f, .24f});
      }
    }
    if (nr) {
      m.st = S(0xffde9c, M_GLOW, .42f, .74f);
      for (float dx : {-5.f, 5.f}) m.box({x + dx, y + 6.9f, z + dz}, {1.2f, .1f, .22f});
      extWarmLight({x, y + 6.5f, z + dz}, 16);
    }
  }
  for (float s : {-1.f, 1.f}) {
    extBox({x - 6, y + 6.1f, z + s * 16 - .1f}, {x + 6, y + 8.6f, z + s * 16 + .1f}, iron, SF_METAL, nr);
    sign({x - s * 6, y + 6.1f, z + s * 16.13f}, {s * 12, 0, 0}, {0, 2.5f, 0}, vig_fuel_rack_tSign, .19f);
    m.st = red;
    float px = x + s * .85f;
    m.cyl({px, y + 5.8f, z - 13}, {px, y + 5.8f, z + 13}, .23f, .23f, 8);
    for (float dz : {-9.f, -4.f, 4.f, 9.f}) {
      m.cyl({px, y + .45f, z + dz}, {px, y + 5.8f, z + dz}, .18f, .18f, 8);
      if (nr) {
        solidBox({px - .18f, y + .48f, z + dz - .18f}, {px + .18f, y + 5.8f, z + dz + .18f}, SF_METAL);
        m.cyl({px, y + 5.8f, z + dz}, {x + s * 5, y + 5.8f, z + dz}, .18f, .18f, 7);
      }
    }
  }
  if (nr) {
    docks({x - 28, y, z + 12.02f}, {1, 0, 0}, {0, 0, 1}, 11, 2, 3.4f, 3.5f);
    prop(PR_PHONE, {x - 16, y, z + 14});
    extWarmLight({x - 22, y + 4, z + 14}, 10);
  }
}
