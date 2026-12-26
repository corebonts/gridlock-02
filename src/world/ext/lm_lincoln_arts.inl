// ============================================================================
//  Lincoln Arts Plaza — Upper West Side (10th-9th Ave, 62nd-63rd St)
//  Fall 2002 travertine-limestone performing arts colonnade, grand circular
//  plaza fountain with skateable rim, reflecting pool, and granite steps.
// ============================================================================

inline static vec4 lm_lincoln_arts_banner, lm_lincoln_arts_marq;

void lm_lincoln_arts_paint() {
  lm_lincoln_arts_banner = gAtlas.add(256, 384, [](Paint &p) {
    p.all(0x6e1824);
    p.frame(0xe4c47a, 6, 8);
    p.fill(0xe4c47a, 24, 246, 208, 4);
    p.text("LINCOLN", F_COPPER, 44, 128, 326, 0xf8eed4, 224);
    p.text("ARTS", F_COPPER, 46, 128, 280, 0xf2c85b, 224);
    p.text("AUTUMN", F_FUTURA, 30, 128, 206, 0xf8eed4, 210);
    p.text("SEASON", F_FUTURA, 30, 128, 170, 0xf8eed4, 210);
    p.text("2002", F_COPPER, 38, 128, 118, 0xe4c47a, 180);
    p.text("OPERA * SYMPHONY", F_COND, 20, 128, 52, 0xf8eed4, 220);
  });
  lm_lincoln_arts_marq = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0x1b1a1c);
    p.frame(0xd8bd82, 4, 4);
    p.text("LINCOLN ARTS PLAZA", F_COPPER, 44, 256, 60, 0xf6ebd0, 470);
    p.text("CONCERT HALL  *  OPERA HOUSE  *  THEATER", F_HELV, 16, 256, 22, 0xd8bd82, 470);
  });
}

void lm_lincoln_arts_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.0f);
  const float x0 = pad.x0, x1 = pad.x1, z0 = pad.z0, z1 = pad.z1;
  const float cx = pad.cx, cz = pad.cz, y = CURB + .025f;
  extPlaza(x0, x1, z0, z1, y, 0xb8afa0, nr);

  MB m = mb();
  const Finish trav = S(0xd8cfbc, M_STONE, .78f, 0, .8f);
  const Finish travDk = S(0xc2b8a4, M_STONE, .84f, 0, .9f);
  const Finish gran = S(0x8a847a, M_STONE, .82f, 0, .9f);
  const Finish iron = S(0x26292c, M_METAL, .42f, 0, .65f);

  // ---- West Opera House (facing east onto the grand plaza) ----
  const float hx0 = x0 + 2.f, hx1 = cx - 22.f, hz0 = z0 + 2.f, hz1 = z1 - 2.f;
  const float hallH = 26.f;
  // Main travertine auditorium block behind the colonnade
  extFacadeBox(hx0, hx1 - 7.f, hz0, hz1, y, hallH, 0xd4cab6, M_STONE, 0, 0xc8bea8, b.id + 1, nr, 6.f);
  // Architectural travertine pilasters, rusticated plinth & recessed dark-glass bays on west, north & south walls
  extBox({hx0 - .25f, y, hz0 - .25f}, {hx1 - 6.8f, y + 3.6f, hz1 + .25f}, travDk, SF_CONCRETE, false);
  for (int i = 0; i <= 5; i++) {
    float pz = lerp(hz0 + 2.2f, hz1 - 2.2f, (float)i / 5.f);
    m.st = trav;
    m.bbox({hx0 - .45f, y + 3.6f, pz - .65f}, {hx0 + .1f, y + hallH - .5f, pz + .65f});
    if (i < 5) {
      float mz = lerp(hz0 + 2.2f, hz1 - 2.2f, (i + .5f) / 5.f);
      m.st = S(0x3a525e, M_CURTAIN, .16f);
      m.bbox({hx0 - .12f, y + 5.f, mz - 2.6f}, {hx0 + .05f, y + hallH - 3.6f, mz + 2.6f});
    }
  }
  for (int i = 0; i <= 4; i++) {
    float px = lerp(hx0 + 2.5f, hx1 - 9.f, (float)i / 4.f);
    for (float sz : {hz0, hz1}) {
      float s = sz == hz0 ? -1.f : 1.f;
      m.st = trav;
      m.bbox({px - .65f, y + 3.6f, sz + (s < 0 ? -.45f : -.1f)}, {px + .65f, y + hallH - .5f, sz + (s > 0 ? .45f : .1f)});
      if (i < 4) {
        float mx = lerp(hx0 + 2.5f, hx1 - 9.f, (i + .5f) / 4.f);
        m.st = S(0x3a525e, M_CURTAIN, .16f);
        m.bbox({mx - 2.2f, y + 5.f, sz + (s < 0 ? -.12f : -.05f)}, {mx + 2.2f, y + hallH - 3.6f, sz + (s > 0 ? .12f : .05f)});
      }
    }
  }
  // Fly tower rising above the stage house
  extBox({hx0 + 4.f, y + hallH, hz0 + 8.f}, {hx0 + 28.f, y + hallH + 11.f, hz1 - 8.f}, travDk, SF_CONCRETE, nr);
  // Recessed tall glass lobby facade facing east into the plaza
  extBox({hx1 - 7.2f, y + .6f, hz0 + 3.f}, {hx1 - 6.6f, y + hallH - 2.6f, hz1 - 3.f}, S(0x4a6470, M_CURTAIN, .16f), SF_CONCRETE, false);
  // Warm illuminated lobby ceiling soffit
  m.st = S(0xffd288, M_GLOW, .45f, .52f);
  m.quad({hx1 - 6.8f, y + hallH - 2.5f, hz0 + 1.5f}, {hx1 - .4f, y + hallH - 2.5f, hz0 + 1.5f},
         {hx1 - .4f, y + hallH - 2.5f, hz1 - 1.5f}, {hx1 - 6.8f, y + hallH - 2.5f, hz1 - 1.5f});
  // Iconic 5-bay travertine colonnade & deep crown cornice
  extBox({hx1 - 7.2f, y + hallH - 2.4f, hz0}, {hx1, y + hallH + 1.0f, hz1}, trav, SF_CONCRETE, nr);
  const int bays = 5;
  for (int i = 0; i <= bays; i++) {
    float pz = lerp(hz0 + 2.2f, hz1 - 2.2f, (float)i / bays);
    extBox({hx1 - 1.6f, y, pz - .75f}, {hx1, y + hallH - 2.2f, pz + .75f}, trav, SF_CONCRETE, nr);
    if (nr && i < bays) {
      float mz = lerp(hz0 + 2.2f, hz1 - 2.2f, (i + .5f) / bays);
      extWarmLight({hx1 - 3.2f, y + 6.5f, mz}, 14.f);
    }
  }
  // Opera marquee & hanging cloth banners
  sign({hx1 + .08f, y + hallH - 1.9f, cz + 7.f}, {0, 0, -14.f}, {0, 2.5f, 0}, lm_lincoln_arts_marq, .18f);
  for (float s : {-1.f, 1.f}) {
    float bz = cz + s * 15.f;
    m.st = S(0xffffff, M_SIGN, .82f, .05f);
    sign({hx1 + .15f, y + 12.f, bz + 1.8f}, {0, 0, -3.6f}, {0, 5.4f, 0}, lm_lincoln_arts_banner, .08f);
  }
  // Raised travertine terrace steps in front of colonnade
  for (int s = 0; s < 3; s++) {
    float sx = hx1 + .4f + s * .85f, sy = y + (.66f - s * .22f);
    extBox({hx1, y, hz0 + 1.f}, {sx + .85f, sy, hz1 - 1.f}, gran, SF_CONCRETE, nr);
  }

  // ---- Central Grand Circular Plaza Fountain ----
  const float fx = cx + 10.f, fz = cz, fR = 9.2f;
  m.st = trav;
  lathe(m, {fx, y, fz}, {0, 1, 0}, {{fR, 0}, {fR, .58f}, {fR - .55f, .58f}, {fR - .55f, .18f}}, nr ? 36 : 16);
  m.st = S(0x3a7a88, M_WATER, .06f);
  m.cyl({fx, y, fz}, {fx, y + .42f, fz}, fR - .55f, fR - .55f, nr ? 36 : 16);
  m.st = S(0x7a766e, M_STONE, .75f, 0, .9f);
  lathe(m, {fx, y + .35f, fz}, {0, 1, 0}, {{2.2f, 0}, {1.6f, .9f}, {2.6f, 1.4f}, {.4f, 1.8f}}, nr ? 20 : 10);
  if (nr) {
    solid(SOL_CYL, {fx, 0, fz}, {fR, 0, fR}, 0, y - .2f, y + .58f, y + .58f, SF_CONCRETE);
    std::vector<vec3> rim;
    for (int i = 0; i < 32; i++) {
      float a = TAU * i / 32;
      rim.push_back({fx + cosf(a) * (fR - .18f), y + .60f, fz + sinf(a) * (fR - .18f)});
    }
    rail(rim, SF_CONCRETE, "Arts Plaza Fountain", true);
    emit.push_back({1, {fx, y + 2.1f, fz}});
    extWarmLight({fx, y + 3.2f, fz}, 16.f, {1.f, .86f, .62f});
  }

  // ---- North & South Flanking Pavilions / Reflecting Pool & Skateable Ledges ----
  // South reflecting pool & low granite seating ledges
  extBox({cx + 28.f, y, z0 + 4.f}, {x1 - 3.f, y + .48f, cz - 7.f}, gran, SF_CONCRETE, nr);
  m.st = S(0x3a6e7a, M_WATER, .07f);
  m.quad({cx + 28.6f, y + .49f, cz - 7.6f}, {x1 - 3.6f, y + .49f, cz - 7.6f},
         {x1 - 3.6f, y + .49f, z0 + 4.6f}, {cx + 28.6f, y + .49f, z0 + 4.6f});
  extGrindLedge({cx + 28.f, y, z0 + 3.2f}, {x1 - 3.f, y + .54f, z0 + 4.0f}, 0xc8bfa8, 0x524e48, "Reflecting Ledge", nr);

  // North side chamber hall pavilion (smaller limestone wing)
  extBox({cx + 28.f, y, cz + 7.f}, {x1 - 3.f, y + 14.5f, z1 - 3.f}, trav, SF_CONCRETE, nr);
  extBox({cx + 27.8f, y + 1.2f, cz + 9.f}, {cx + 28.1f, y + 11.5f, z1 - 5.f}, S(0x4a6874, M_CURTAIN, .16f), SF_CONCRETE, false);
  extBox({cx + 27.4f, y + 14.5f, cz + 6.4f}, {x1 - 2.4f, y + 15.6f, z1 - 2.4f}, travDk, SF_CONCRETE, nr);
  extGrindLedge({cx - 12.f, y, z1 - 4.2f}, {cx + 22.f, y + .52f, z1 - 3.2f}, 0xc8bfa8, 0x524e48, "Plaza Bench Ledge", nr);

  // Autumn trees, bollards & plaza lamps
  if (nr) {
    for (float tz : {z0 + 4.5f, z1 - 4.5f}) {
      for (float tx : {cx - 14.f, cx + 10.f, cx + 22.f}) prop(PR_TREE_A + ((int)(tx + tz) & 1), {tx, y, tz}, tx);
    }
    for (float lz : {z0 + 7.f, cz, z1 - 7.f}) {
      prop(PR_LANTERN, {x1 - 1.8f, y, lz}, 0);
      extWarmLight({x1 - 2.f, y + 3.6f, lz}, 13.f);
    }
    for (float bz = z0 + 5.f; bz <= z1 - 5.f; bz += 6.5f) {
      m.st = iron;
      m.cyl({x1 - .8f, y, bz}, {x1 - .8f, y + .92f, bz}, .11f, .09f, 8);
    }
  }
}
