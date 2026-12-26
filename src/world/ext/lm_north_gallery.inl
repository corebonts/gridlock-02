// ============================================================================
//  North Gallery & Sculpture Court — Upper East Side (5th-Madison, 62nd-63rd)
//  Fall 2002 Beaux-Arts Indiana limestone museum facing Central Park with
//  sweeping skateable granite steps, Corinthian colonnade, twin plaza pools,
//  exhibition banners, and a rear sculpture garden.
// ============================================================================

inline static vec4 lm_north_gallery_ped, lm_north_gallery_ban[2];

void lm_north_gallery_paint() {
  lm_north_gallery_ped = gAtlas.add(512, 88, [](Paint &p) {
    p.all(0xd4cbb6);
    p.frame(0xa89e8a, 4, 4);
    p.text("THE NORTH GALLERY OF ART", F_COPPER, 38, 256, 50, 0x3b352c, 476);
    p.text("ESTABLISHED MDCCCLXXXVIII", F_COPPER, 16, 256, 18, 0x5c5346, 440);
  });
  for (int i = 0; i < 2; i++) {
    lm_north_gallery_ban[i] = gAtlas.add(256, 384, [i](Paint &p) {
      p.all(i ? 0x1a3852 : 0x204a34);
      p.frame(0xe4d2a0, 6, 8);
      if (!i) {
        p.text("AUTUMN", F_COPPER, 42, 128, 316, 0xf8f0dc, 220);
        p.text("LIGHT", F_COPPER, 46, 128, 268, 0xf2c654, 220);
        p.text("IMPRESSIONISTS", F_COND, 24, 128, 178, 0xf8f0dc, 224);
        p.text("IN NEW YORK", F_COND, 24, 128, 144, 0xe4d2a0, 224);
        p.text("OCT - DEC 2002", F_HELV, 20, 128, 56, 0xf8f0dc, 210);
      } else {
        p.text("BRONZE", F_COPPER, 42, 128, 316, 0xf8f0dc, 220);
        p.text("& STONE", F_COPPER, 42, 128, 268, 0xe8b468, 220);
        p.text("MODERN SCULPTURE", F_COND, 22, 128, 174, 0xf8f0dc, 224);
        p.text("EAST COURTYARD", F_COND, 22, 128, 140, 0xe4d2a0, 224);
        p.text("FREE FRIDAYS", F_HELV, 20, 128, 56, 0xf8f0dc, 210);
      }
    });
  }
}

void lm_north_gallery_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.0f);
  const float x0 = pad.x0, x1 = pad.x1, z0 = pad.z0, z1 = pad.z1;
  const float cx = pad.cx, cz = pad.cz, y = CURB + .025f;
  extPlaza(x0, x1, z0, z1, y, 0xb6aea0, nr);

  MB m = mb();
  const Finish lime = S(0xd8d0be, M_STONE, .80f, 0, .85f);
  const Finish limeDk = S(0xc0b6a2, M_STONE, .85f, 0, .95f);
  const Finish gran = S(0x9a9386, M_STONE, .82f, 0, .9f);
  const Finish bronze = S(0x4a5e4e, M_METAL, .38f, 0, .72f);

  // ---- Main Beaux-Arts Limestone Museum (facing West onto 5th Ave & Central Park) ----
  const float mx0 = x0 + 18.f, mx1 = cx + 22.f, mz0 = z0 + 4.f, mz1 = z1 - 4.f;
  const float baseH = 3.2f, mainH = 22.f;
  // Rusticated stone plinth + grand main gallery hall
  extBox({mx0, y, mz0}, {mx1, y + baseH, mz1}, limeDk, SF_CONCRETE, nr);
  extBox({mx0 + 4.f, y + baseH, mz0 + 1.f}, {mx1, y + mainH, mz1 - 1.f}, lime, SF_CONCRETE, nr);
  // Beaux-Arts limestone pilasters, stringcourse & recessed gallery windows along north, south & east facades
  m.st = limeDk;
  m.bbox({mx0 + 3.8f, y + baseH + 7.2f, mz0 + .7f}, {mx1 + .3f, y + baseH + 8.0f, mz1 - .7f});
  for (int i = 0; i <= 6; i++) {
    float px = lerp(mx0 + 6.5f, mx1 - 2.5f, (float)i / 6.f);
    for (float sz : {mz0 + 1.f, mz1 - 1.f}) {
      float s = sz < cz ? -1.f : 1.f;
      m.st = lime;
      m.bbox({px - .6f, y + baseH, sz + (s < 0 ? -.45f : -.1f)}, {px + .6f, y + mainH, sz + (s > 0 ? .45f : .1f)});
      if (i < 6) {
        float mx = lerp(mx0 + 6.5f, mx1 - 2.5f, (i + .5f) / 6.f);
        m.st = S(0x30424c, M_PANE, .10f);
        m.bbox({mx - 1.8f, y + baseH + 9.2f, sz + (s < 0 ? -.12f : -.05f)}, {mx + 1.8f, y + mainH - 2.4f, sz + (s > 0 ? .12f : .05f)});
        m.bbox({mx - 1.6f, y + baseH + 1.4f, sz + (s < 0 ? -.12f : -.05f)}, {mx + 1.6f, y + baseH + 6.4f, sz + (s > 0 ? .12f : .05f)});
      }
    }
  }
  for (int i = 0; i <= 4; i++) {
    float pz = lerp(mz0 + 4.f, mz1 - 4.f, (float)i / 4.f);
    m.st = lime;
    m.bbox({mx1 - .1f, y + baseH, pz - .6f}, {mx1 + .45f, y + mainH, pz + .6f});
    if (i < 4) {
      float mz = lerp(mz0 + 4.f, mz1 - 4.f, (i + .5f) / 4.f);
      m.st = S(0x30424c, M_PANE, .10f);
      m.bbox({mx1 - .05f, y + baseH + 9.2f, mz - 2.0f}, {mx1 + .12f, y + mainH - 2.4f, mz + 2.0f});
    }
  }
  // Entablature, heavy Beaux-Arts cornice, and recessed skylit roof
  extBox({mx0 - .4f, y + mainH, mz0 - .5f}, {mx1 + .4f, y + mainH + 2.2f, mz1 + .5f}, limeDk, SF_CONCRETE, nr);
  m.st = S(0x607882, M_CURTAIN, .15f);
  m.bbox({mx0 + 12.f, y + mainH + 2.2f, mz0 + 9.f}, {mx1 - 8.f, y + mainH + 4.6f, mz1 - 9.f});
  // Classical triangular pediment centered above the west 5th Ave entrance
  {
    const float px = mx0 - .2f, py = y + mainH + 2.2f, hw = 13.f, ph = 4.2f;
    m.st = lime;
    m.quad({px, py, cz - hw}, {px, py, cz + hw}, {px, py + ph, cz}, {px, py + ph, cz});
    m.quad({px + 4.5f, py, cz + hw}, {px + 4.5f, py, cz - hw}, {px + 4.5f, py + ph, cz}, {px + 4.5f, py + ph, cz});
    m.quad({px, py, cz - hw}, {px, py + ph, cz}, {px + 4.5f, py + ph, cz}, {px + 4.5f, py, cz - hw});
    m.quad({px, py + ph, cz}, {px, py, cz + hw}, {px + 4.5f, py, cz + hw}, {px + 4.5f, py + ph, cz});
  }
  // Corinthian colonnade along the 5th Ave facade
  const int cols = 8;
  for (int i = 0; i < cols; i++) {
    float cz_ = lerp(mz0 + 3.2f, mz1 - 3.2f, (float)i / (cols - 1));
    m.st = lime;
    m.cyl({mx0 + 1.4f, y + baseH, cz_}, {mx0 + 1.4f, y + mainH, cz_}, .72f, .62f, nr ? 14 : 8);
    m.st = limeDk;
    m.box({mx0 + 1.4f, y + mainH - .3f, cz_}, {.95f, .35f, .95f});
    if (nr) solid(SOL_CYL, {mx0 + 1.4f, 0, cz_}, {.75f, 0, .75f}, 0, y + baseH, y + mainH, y + mainH, SF_CONCRETE);
  }
  // Tall recessed arched bronze-framed entry portals
  for (float s : {-8.5f, 0.f, 8.5f}) {
    extBox({mx0 + 3.8f, y + baseH, cz + s - 2.4f}, {mx0 + 4.2f, y + baseH + 9.2f, cz + s + 2.4f}, S(0x28363c, M_PANE, .08f), SF_CONCRETE, false);
  }
  // Inscribed frieze plaque & hanging exhibition banners facing 5th Ave
  sign({mx0 - .48f, y + mainH + .15f, cz - 8.5f}, {0, 0, 17.f}, {0, 2.0f, 0}, lm_north_gallery_ped, .08f);
  for (int i = 0; i < 2; i++) {
    float bz = cz + (i ? 13.5f : -13.5f);
    sign({mx0 - .2f, y + baseH + 6.5f, bz - 1.9f}, {0, 0, 3.8f}, {0, 5.7f, 0}, lm_north_gallery_ban[i], .06f);
  }

  // ---- Sweeping Monumental Granite Front Steps (5th Ave side, skateable!) ----
  const int steps = 8;
  for (int s = 0; s < steps; s++) {
    float sx = mx0 - (s + 1) * 1.15f;
    float sy = y + baseH * (1.f - (float)s / steps);
    extBox({sx, y, cz - 14.f}, {mx0, sy, cz + 14.f}, gran, SF_CONCRETE, nr);
  }
  // Cheek walls flanking the grand steps (grindable rails!)
  for (float s : {-1.f, 1.f}) {
    float wz = cz + s * 14.8f;
    extGrindLedge({mx0 - 9.4f, y, wz - .7f}, {mx0, y + .68f, wz + .7f}, 0xd0c6b2, 0x5c5850, "Museum Cheek Ledge", nr);
  }

  // ---- Twin Shallow Granite Fountains Flanking the 5th Ave Plaza ----
  for (float s : {-1.f, 1.f}) {
    float fz = cz + s * 20.5f, fx = x0 + 8.5f;
    extBox({fx - 5.2f, y, fz - 3.6f}, {fx + 5.2f, y + .52f, fz + 3.6f}, gran, SF_CONCRETE, nr);
    m.st = S(0x3a7a88, M_WATER, .06f);
    m.quad({fx - 4.7f, y + .53f, fz + 3.1f}, {fx + 4.7f, y + .53f, fz + 3.1f},
           {fx + 4.7f, y + .53f, fz - 3.1f}, {fx - 4.7f, y + .53f, fz - 3.1f});
    if (nr) {
      emit.push_back({4, {fx, y + 1.0f, fz}});
      extWarmLight({fx, y + 2.8f, fz}, 12.f);
    }
  }

  // ---- East Rear Sculpture Courtyard (Madison Ave side) ----
  const float sx0 = mx1 + 3.f, sx1 = x1 - 2.f;
  extBox({sx0, y, z0 + 3.f}, {sx1, y + .12f, z1 - 3.f}, S(0x5c6e3c, M_GRASS, .94f), SF_GRASS, false);
  // Central modernist bronze sculpture on granite plinth
  const float scx = (sx0 + sx1) * .5f;
  extBox({scx - 2.6f, y, cz - 2.6f}, {scx + 2.6f, y + 1.35f, cz + 2.6f}, gran, SF_CONCRETE, nr);
  m.st = bronze;
  m.cyl({scx - 1.1f, y + 1.35f, cz - .4f}, {scx + 1.1f, y + 5.8f, cz + .4f}, .55f, .38f, nr ? 12 : 6);
  m.cyl({scx + 1.0f, y + 1.35f, cz + .6f}, {scx - .9f, y + 5.2f, cz - .5f}, .48f, .32f, nr ? 12 : 6);
  m.ball({scx, y + 4.6f, cz}, {1.25f, .85f, 1.0f}, nr ? 12 : 6, nr ? 8 : 5);
  extGrindLedge({sx0 + 1.f, y, z0 + 3.f}, {sx1 - 1.f, y + .54f, z0 + 4.1f}, 0xc8bfa8, 0x524e48, "Sculpture Court Ledge", nr);

  if (nr) {
    for (float tz : {z0 + 5.f, z1 - 5.f}) {
      prop(PR_TREE_A, {sx0 + 4.f, y, tz}, tz);
      prop(PR_TREE_B, {sx1 - 4.f, y, tz}, tz + 1.f);
    }
    for (float lz : {cz - 14.f, cz, cz + 14.f}) {
      prop(PR_LANTERN, {x0 + 1.8f, y, lz}, PI);
      extWarmLight({mx0 - 1.2f, y + baseH + 5.f, lz}, 15.f);
    }
    prop(PR_BENCH, {scx - 6.f, y, cz - 10.f}, 0);
    prop(PR_BENCH, {scx + 6.f, y, cz + 10.f}, PI);
    extWarmLight({scx, y + 4.2f, cz}, 14.f);
  }
}
