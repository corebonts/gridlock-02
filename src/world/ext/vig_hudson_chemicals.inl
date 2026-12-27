// South of the turnpike. Two truck lanes pass under the pipe rack between
// the blending hall, the stills and the tank farm.
inline static vec4 vig_hudson_chemicals_tSign, vig_hudson_chemicals_tWarning;

void vig_hudson_chemicals_paint() {
  vig_hudson_chemicals_tSign = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0x1c4545);
    p.frame(0xdacba1, 4, 3);
    p.text("HUDSON CHEMICAL WORKS", F_IMPACT, 42, 256, 60, 0xf6eed7, 482);
    p.text("PIGMENTS   *   RESINS   *   INDUSTRIAL COATINGS", F_HELV, 16, 256, 22, 0xffc664, 478);
  });
  vig_hudson_chemicals_tWarning = gAtlas.add(192, 96, [](Paint &p) {
    p.all(0xf4ebd0);
    p.fill(0x9e261c, 4, 48, 184, 44);
    p.text("DANGER", F_IMPACT, 31, 96, 70, 0xffffff, 170);
    p.text("NO SMOKING", F_COND, 24, 96, 24, 0x262724, 170);
  });
}

void vig_hudson_chemicals_build(bool nr) {
  const float x = -2050, z = -682, y = terrainY(x, z) + CURB;
  const Finish iron = S(0x364244, M_METAL, .54f, 0, .45f);
  const Finish zinc = S(0xa6abaa, M_METAL, .44f, 0, .5f);
  const Finish ochre = S(0xe4a52c, M_METAL, .48f);
  MB m = mb();
  indSawtoothFactory({x - 41, y, z - 7}, 38, 42, 12, 4, 0x874838, true, nr);
  sign({x - 60.26f, y + 6, z - 21}, {0, 0, 28}, {0, 5, 0}, vig_hudson_chemicals_tSign, .15f);
  sign({x - 55, y + 6.1f, z + 14.28f}, {28, 0, 0}, {0, 5, 0}, vig_hudson_chemicals_tSign, .15f);
  indTankFarm({x + 41, y, z}, 3, 2, 4.7f, 12, false, 0xd5cfb8, 0x37716b, nr);
  extFacadeBox(x - 15, x + 15, z - 29, z - 14, y, y + 15, 0x996c49, M_FACADE, 3, 0xb7ae9a, 72, nr, 3.8f);
  sign({x + 12, y + 8, z - 29.08f}, {-24, 0, 0}, {0, 4.4f, 0}, vig_hudson_chemicals_tSign, .15f);

  // Tapered heads, red bands, side risers and circular maintenance galleries.
  const int sides = nr ? 20 : 10;
  for (int i = 0; i < 3; ++i) {
    const float cx = x + (i - 1) * 9, h = i == 1 ? 36 : i == 0 ? 23 : 29;
    auto at = [&](float level) { return vec3{cx, y + level, z}; };
    m.st = iron;
    m.cyl(at(0), at(3), 3.5f, 3.1f, sides);
    m.st = zinc;
    m.cyl(at(3), at(h), 2.85f, 2.85f, sides, false);
    m.cyl(at(h), at(h + 1.6f), 2.85f, .95f, sides);
    m.st = S(0xa53d27, M_METAL, .5f);
    m.cyl(at(h - 3.6f), at(h - 1), 2.9f, 2.9f, sides, false);
    if (nr) solid(SOL_CYL, {cx, 0, z}, {3.15f, 0, 3.15f}, 0, y, y + h + 1.6f, y + h + 1.6f, SF_METAL);
    for (float level : {11.f, h - 4}) {
      m.st = iron;
      m.cyl(at(level - .32f), at(level), 3.9f, 3.9f, sides);
      if (!nr) continue;
      m.st = ochre;
      for (int k = 0; k < 16; ++k) {
        auto rim = [&](int j) {
          float a = TAU * j / 16;
          return at(level + 1) + vec3{3.75f * cosf(a), 0, 3.75f * sinf(a)};
        };
        strut(m, rim(k), rim(k + 1), .09f, .09f);
        if (!(k & 1)) strut(m, rim(k), rim(k) - vec3{0, 1, 0}, .09f, .09f);
      }
    }
    m.st = S(0x834e34, M_METAL, .52f);
    m.cyl({cx, y, z + 3.3f}, {cx, y + h - 2, z + 3.3f}, .32f, .32f, 8);
    m.cyl({cx, y + h - 2, z + 3.3f}, at(h - 2), .32f, .32f, 8);
    if (nr) {
      // Weld seams and a ladder on the opposite side from the riser.
      m.st = iron;
      for (float level = 5; level < h - 4; level += 3)
        m.cyl(at(level), at(level + .12f), 2.91f, 2.91f, sides, false);
      for (float dx : {-.35f, .35f})
        m.box({cx + dx, y + (h - 3) * .5f, z - 3.2f}, {.05f, (h - 3) * .5f, .05f});
      m.st = ochre;
      for (float level = .4f; level < h - 4; level += .44f)
        m.box({cx, y + level, z - 3.2f}, {.35f, .035f, .05f});
      m.st = S(0xe6421e, M_GLOW, .42f, .75f);
      m.cyl(at(h + 1.6f), at(h + 2.1f), .22f, .22f, 6);
      m.st = iron;
      m.box({cx, y + 1.7f, z + 3.62f}, {1.03f, .53f, .06f});
      sign({cx - 1, y + 1.2f, z + 3.7f}, {2, 0, 0}, {0, 1, 0}, vig_hudson_chemicals_tWarning);
      extWarmLight({cx, y + 8, z + 4}, 13);
    }
  }

  // The rack connects the hall wall to the stills and the first tank.
  for (float dz : {-1.25f, 1.25f}) {
    m.st = iron;
    extBox({x + 29.8f, y, z + dz - .2f}, {x + 30.2f, y + 8.2f, z + dz + .2f}, iron, SF_METAL, nr);
    for (float h : {6.5f, 8.2f}) m.box({x + 4, y + h, z + dz}, {27, .18f, .16f});
    if (nr)
      for (int j = 0; j < 18; ++j) {
        float a = x - 23 + j * 3;
        strut(m, {a, y + 6.5f, z + dz}, {a + 3, y + 8.2f, z + dz}, .15f, .15f);
      }
  }
  for (int i = -1; i <= 1; ++i) {
    m.st = i ? zinc : ochre;
    const float pz = z + i * .78f;
    m.cyl({x - 23, y + 7.3f, pz}, {x + 29, y + 7.3f, pz}, .36f, .36f, 8);
    m.cyl({x + 29, y + 7.3f, pz}, {x + 29, y + 7.3f, z + 6}, .36f, .36f, 8);
  }
  extGrindLedge({x - 13, y, z + 6}, {x + 13, y + .55f, z + 7}, 0x918a7a, 0xd49b2e, "Hudson Works", nr);
  if (!nr) return;
  emit.push_back({2, {x - 25.2f, y + 23.7f, z - 24.8f}});
  solidBox({x - 22, y + 6.3f, z - 1.4f}, {x + 31, y + 8.4f, z + 1.4f}, SF_METAL);
  // Banded paint drums on timber pallets beside the loading doors.
  for (float dx : {-58.f, -47.f, -35.f, -24.f}) {
    vec3 pallet{x + dx, y, z + 18};
    m.st = S(0x876542, M_WOOD, .9f);
    m.box(pallet + vec3{0, .1f, 0}, {1.1f, .1f, .8f});
    for (float u : {-.68f, 0.f, .68f})
      for (float v : {-.34f, .34f}) {
        vec3 base = pallet + vec3{u, .2f, v};
        m.st = S(u == 0 ? 0x98432c : 0x396062, M_METAL, .54f);
        m.cyl(base, base + vec3{0, .94f, 0}, .31f, .31f, 10);
        m.st = zinc;
        for (float h : {.25f, .68f}) m.cyl(base + vec3{0, h, 0}, base + vec3{0, h + .05f, 0}, .33f, .33f, 10, false);
      }
    solidBox(pallet - vec3{1.1f, 0, .8f}, pallet + vec3{1.1f, 1.14f, .8f}, SF_METAL);
  }
  fence({x + 19, y, z + 17}, {x + 61, y, z + 17}, 2.4f);
  fence({x + 61, y, z + 17}, {x + 61, y, z - 16}, 2.4f);
  for (float dx : {24.f, 54.f}) {
    sign({x + dx, y + 1, z + 17.1f}, {2, 0, 0}, {0, 1, 0}, vig_hudson_chemicals_tWarning);
    prop(PR_BOLLARD, {x + dx, y, z + 18});
  }
  indHighMastLight({x + 21, y, z + 19}, 15, nr);
}
