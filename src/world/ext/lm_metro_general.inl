// Metropolitan General. A public garden on 37th, ambulance access on both streets.
inline static vec4 lm_metro_general_name, lm_metro_general_er, lm_metro_general_h;
void lm_metro_general_paint() {
  lm_metro_general_name = gAtlas.add(512, 96, [](Paint& p) {
    p.all(0x163951);
    p.frame(0xdac6a0, 4, 3);
    p.text("METROPOLITAN GENERAL", F_COPPER, 38, 256, 61, 0xffefd7, 484);
    p.text("MAIN ENTRANCE   *   EAST 37 STREET", F_HELV, 17, 256, 22, 0xc0e2e4, 468);
  });
  lm_metro_general_er = gAtlas.add(384, 80, [](Paint& p) {
    p.all(0x98221f);
    p.frame(0xffe6ce, 3, 2);
    p.text("EMERGENCY", F_IMPACT, 43, 192, 50, 0xffffff, 352);
    p.text("AMBULANCES ONLY", F_COND, 16, 192, 15, 0xffead5, 340);
  });
  lm_metro_general_h = gAtlas.add(128, 128, [](Paint& p) {
    p.all(0x153b79);
    p.frame(0xffffff, 6, 4);
    p.text("H", F_IMPACT, 102, 64, 64, 0xffffff, 92);
  });
}
void lm_metro_general_build(const Block& b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.cx, z = pad.cz, y = CURB + .025f;
  const vec3 o{x, y, z};
  auto box = [&](vec3 a, vec3 c, Finish f, int surf = -1) { extBox(o + a, o + c, f, surf, nr); };
  const auto stone = S(0xd2c5ad, M_STONE, .84f), steel = S(0x273b42, M_METAL, .4f), blue = S(0x183950, M_METAL, .48f);
  extPlaza(pad.x0, pad.x1, pad.z0, pad.z1, y, 0xaaa297, nr);
  // Old west pavilion and stepped ward tower with limestone piers.
  extFacadeBox(x - 73, x - 46, z - 24, z + 23, y, 33, 0x975544, M_FACADE, 2, 0xd3c5ac, b.id, nr);
  extFacadeBox(x - 46, x + 22, z - 24, z + 1, y, 53, 0xbfb5a1, M_FACADE, 5, 0xd6cbb7, b.id + 1, nr, 6);
  extFacadeBox(x - 37, x + 13, z - 21, z - 2, 53, 67, 0xd3c5ad, M_FACADE, 5, 0xb9ac98, b.id + 2, nr, 0);
  extFacadeBox(x - 21, x - 3, z - 18, z - 5, 67, 74, 0xbcae96, M_STONE, 0, 0x968d80, b.id + 3, nr, 0);
  for (int i = -4; i <= 4; i++) {
    float a = -12 + 8 * i;
    box({a - .4f, 0, 1}, {a + .4f, 52, 1.42f}, stone);
  }
  for (float s : {-1.f, 1.f}) {
    sign(o + vec3{-12 - 2.5f * s, 68, s > 0 ? -4.94f : -18.06f}, {5 * s, 0, 0}, {0, 5, 0}, lm_metro_general_h, .28f);
    sign(o + vec3{-12 + 9.06f * s, 67.5f, -11.5f + 3 * s}, {0, 0, -6 * s}, {0, 6, 0}, lm_metro_general_h, .28f);
  }
  extFacadeBox(x + 46, x + 73, z - 24, z + 22, y, 26, 0x63868a, M_CURTAIN, 0, 0xc9bea8, b.id + 4, nr, 5);
  if (nr) {
    extRooftopKit(x - 72, x - 47, z - 23, z + 22, 33, b.id, true);
    extRooftopKit(x + 47, x + 72, z - 22, z + 20, 26, b.id + 4, true);
  }
  // Recessed lobby and paired garden ledges.
  box({-24, 0, 1.45f}, {0, 5, 1.7f}, steel, SF_METAL);
  for (int i = 0; i < 10; i++) {
    float a = -23.85f + i * 2.4f;
    box({a, i == 4 || i == 5 ? .05f : .48f, 1.7f}, {a + 2.1f, 4.4f, 1.76f}, S(0x486063, M_GLOW, .35f, .2f));
  }
  box({-25, 4.6f, 1}, {1, 5, 9}, blue, SF_METAL);
  sign(o + vec3{-24, 5.4f, 1.5f}, {24, 0, 0}, {0, 4.5f, 0}, lm_metro_general_name, .15f);
  for (float s : {-1.f, 1.f}) {
    float a = -12 + s * 11;
    box({a - .2f, 0, 8}, {a + .2f, 4.6f, 8.4f}, steel, SF_METAL);
    extGrindLedge(o + vec3{a - .55f, 0, 11}, o + vec3{a + .55f, .5f, 24}, 0xc5b69d, 0x65625b, "Garden Walk", nr);
    for (float c : {7.f, 19.f}) {
      float u = -12 + s * 23;
      extPlanter(o + vec3{u - 3, 0, c - 3}, o + vec3{u + 3, .6f, c + 3}, 0xb8ab96, b.id + int(u + c), nr);
      if (nr) {
        prop(PR_BENCH, o + vec3{u - s * 5, 0, c}, s * PI / 2);
        extWarmLight(o + vec3{a, 4, c}, 12);
      }
    }
  }
  // The enclosed link spans the drive without a ground-level collision box.
  box({22, 9, -11}, {46, 14, -4}, S(0x567983, M_CURTAIN, .22f), SF_METAL);
  for (float h : {9.f, 13.7f}) box({22, h - .006f, -11.2f}, {46, h + .35f, -3.8f}, stone);
  box({22, 6, 8}, {46, 6.6f, 21}, steel, SF_METAL);
  for (float s : {-1.f, 1.f}) {
    float a = 34 + s * 9;
    for (float c : {9.f, 20.f}) box({a - .35f, 0, c - .35f}, {a + .35f, 6, c + .35f}, stone, SF_CONCRETE);
    box({a - s, 0.01f, -26}, {a - s + .16f, .02f, 26}, S(0xe4b851, M_PAINT));
    float c = s > 0 ? 21 : -11.2f, h = s > 0 ? 5.8f : 10;
    box({24, h, c - .12f}, {44, h + 3, c + .12f}, blue);
    sign(o + vec3{34 - 7 * s, h + .05f, c + .14f * s}, {14 * s, 0, 0}, {0, 2.9f, 0}, lm_metro_general_er, .42f);
    if (nr)
      for (float t : {-8.f, 10.f, 18.f}) {
        float ceiling = t < 0 ? 9.f : 6.f;
        box({a - s * 2 - 1, ceiling - .1f, t - .18f}, {a - s * 2 + 1, ceiling, t + .18f}, S(0xfff2d5, M_GLOW, .3f, .6f));
        extWarmLight(o + vec3{a - s * 2, 5.6f, t}, 13);
      }
  }
}
