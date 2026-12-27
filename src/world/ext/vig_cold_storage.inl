// Refrigerated freight on the apron south of the weigh station.
inline static vec4 vig_cold_storage_tSign;

void vig_cold_storage_paint() {
  vig_cold_storage_tSign = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0xeee9d6);
    p.frame(0x26415c, 5, 2);
    p.fill(0x295a72, 6, 6, 500, 32);
    p.text("NORTH STAR COLD STORAGE", F_COND, 39, 256, 64, 0x203e58, 480);
    p.text("FROZEN FOODS   *   OVERNIGHT RECEIVING   *   24 HRS", F_HELV, 16, 256, 22, 0xfff4da, 476);
  });
}

void vig_cold_storage_build(bool nr) {
  const float x = -2050, z = -513, y = terrainY(x, z) + CURB;
  const Finish navy = S(0x25445c, M_METAL, .5f);
  MB m = mb();
  // Insulated freezer, low office wing and raised shipping platform.
  extBox({x - 30, y, z - 23}, {x + 42, y + 13, z + 11}, S(0xc8cbc0, M_CORRUGATE, .74f), SF_METAL, nr);
  m.st = navy;
  m.box({x + 6, y + 12.f, z - 6}, {36.1f, .45f, 17.1f});
  m.st = S(0x514f4b, M_ROOF, .95f);
  m.box({x + 6, y + 13, z - 6}, {36.4f, .18f, 17.4f});
  extFacadeBox(x - 47, x - 30, z - 23, z + 6, y, y + 7, 0xa57954, M_FACADE, 2, 0xb4a995, 35, nr, 0);
  sign({x - 47.15f, y + 2.4f, z - 19}, {0, 0, 21}, {0, 3.8f, 0}, vig_cold_storage_tSign, .14f);
  sign({x - 10, y + 6, z + 11.12f}, {32, 0, 0}, {0, 5.3f, 0}, vig_cold_storage_tSign, .14f);
  sign({x + 22, y + 6, z - 23.12f}, {-32, 0, 0}, {0, 5.3f, 0}, vig_cold_storage_tSign, .14f);
  extGrindLedge({x - 29, y, z + 11}, {x + 41, y + .95f, z + 14}, 0x89857e, 0xcd9222, "Freezer Dock", nr);
  extBox({x - 29, y + 5.5f, z + 11}, {x + 41, y + 5.85f, z + 16}, navy, SF_METAL, nr);

  // Condenser banks with paired cooling fans and return ducts.
  for (int i = 0; i < 5; ++i) {
    float cx = x - 18 + i * 12;
    extBox({cx - 4, y + 13.18f, z - 9}, {cx + 4, y + 15.6f, z - 4}, S(0x8c9492, M_CORRUGATE), SF_METAL, nr);
    m.st = S(0x717777, M_METAL, .5f);
    m.box({cx, y + 13.8f, z - 13}, {1, .63f, 4});
    if (!nr) continue;
    for (float dx : {-2.f, 2.f}) {
      m.st = S(0x272e34, M_METAL, .55f);
      m.cyl({cx + dx, y + 15.6f, z - 6.5f}, {cx + dx, y + 16, z - 6.5f}, 1.65f, 1.65f, 12);
      m.st = S(0x939994, M_METAL, .46f);
      for (int k = -2; k <= 2; k++)
        m.box({cx + dx, y + 16.04f, z - 6.5f + k * .5f}, {1.5f, .045f, .05f});
    }
  }
  if (!nr) return;
  docks({x - 29, y + .95f, z + 11.04f}, {1, 0, 0}, {0, 0, 1}, 70, 10, 4, 3.8f);
  docks({x - 42, y, z + 6.04f}, {1, 0, 0}, {0, 0, 1}, 7, 1, 3, 3);
  for (int i = 0; i <= 10; ++i) {
    float cx = x - 29 + i * 7;
    m.st = S(0xd7b559, M_PAINT, .78f);
    m.quad({cx - .08f, y + .025f, z + 30}, {cx + .08f, y + .025f, z + 30},
           {cx + .08f, y + .025f, z + 14}, {cx - .08f, y + .025f, z + 14});
    m.st = navy;
    strut(m, {cx, y + 5.5f, z + 15.8f}, {cx, y + 4.1f, z + 11}, .12f, .12f);
    if (i % 2) {
      m.st = S(0xffdf99, M_GLOW, .42f, .75f);
      m.box({cx, y + 5.45f, z + 14}, {1.1f, .07f, .18f});
      extWarmLight({cx, y + 5.1f, z + 14}, 13);
    }
  }
  prop(PR_TRASH, {x - 44, y, z + 7});
  prop(PR_PHONE, {x - 34, y, z + 7});
  prop(PR_DUMPSTER, {x + 44, y, z - 18}, PI / 2);
  for (float dx : {-22.f, 6.f, 27.f}) prop(PR_CRATES, {x + dx, y + .95f, z + 12.5f});
}
