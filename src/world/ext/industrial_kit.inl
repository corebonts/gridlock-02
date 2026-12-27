// ============================================================================
//  GRIDLOCK '02 — Reusable Fall 2002 NYC/NJ Industrial & Maritime Kit
//  Included inside gridlock_kit_impl::Kit (world_kit.cpp).
//
//  Provides modular, LOD-aware industrial, airport-cargo, quarry, and harbor
//  components usable across NJ, Manhattan West Side piers, and the East River.
//
//  IMPORTANT: Do NOT add non-static data members to Kit!
//  All atlas UVs MUST be `inline static vec4`.
// ============================================================================

inline static vec4 tIndAirCargo, tIndFoundry, tIndPortGate, tIndRefinery, tIndQuarry, tIndConPower;

void paintIndustrialKit() {
  tIndAirCargo = gAtlas.add(384, 96, [](Paint &p) {
    p.all(0x1b2d40);
    p.frame(0xe6b42c, 4, 2);
    p.text("PALISADE AIR CARGO", F_COND, 36, 192, 58, 0xf6f0dc, 360);
    p.text("FREIGHT  *  CUSTOMS  *  TRUCK BAYS", F_HELV, 15, 192, 22, 0xe6b42c, 360);
  });
  tIndFoundry = gAtlas.add(384, 96, [](Paint &p) {
    p.all(0x3a241e);
    p.frame(0xd4c4a2, 4, 2);
    p.text("BERGEN IRON & FOUNDRY", F_ROCK, 31, 192, 58, 0xf4e8ce, 360);
    p.text("STRUCTURAL STEEL  *  EST. 1938", F_HELV, 15, 192, 22, 0xd8a854, 356);
  });
  tIndPortGate = gAtlas.add(384, 96, [](Paint &p) {
    p.all(0x16382c);
    p.frame(0xf0ece0, 4, 2);
    p.text("PORT PALISADE", F_IMPACT, 40, 192, 58, 0xf6f4ea, 356);
    p.text("WEIGH STATION  *  TRUCKS & EXPORT ONLY", F_HELV, 14, 192, 21, 0xf2c21a, 360);
  });
  tIndRefinery = gAtlas.add(384, 80, [](Paint &p) {
    p.all(0x8e1e1c);
    p.frame(0xf4f0e4, 3, 2);
    p.text("HUDSON FUEL TERMINAL", F_COND, 32, 192, 48, 0xffffff, 360);
    p.text("NO OPEN FLAMES  *  MARINE TRANSFER WHARF", F_HELV, 13, 192, 18, 0xffe080, 360);
  });
  tIndQuarry = gAtlas.add(384, 96, [](Paint &p) {
    p.all(0x2e3032);
    p.frame(0xe8a824, 4, 2);
    p.text("PALISADE AGGREGATE", F_IMPACT, 34, 192, 58, 0xf6efe0, 360);
    p.text("CRUSHED BASALT  *  READY-MIX  *  SCALE", F_HELV, 14, 192, 21, 0xe8a824, 360);
  });
  tIndConPower = gAtlas.add(384, 80, [](Paint &p) {
    p.all(0x282c30);
    p.frame(0xe6a832, 3, 2);
    p.text("CON-POWER  *  STATION 37", F_COND, 31, 192, 48, 0xf5e2b4, 360);
    p.text("EAST RIVER FUEL BARGE WHARF", F_HELV, 14, 192, 18, 0xe6a832, 360);
  });
}

// 1. Classic pre-war brick sawtooth-roof factory hall with north-light clerestory skylights.
void indSawtoothFactory(vec3 o, float w, float d, float wallH, int bays, unsigned brickCol, bool alongX, bool fine, const vec4 *signUv = nullptr) {
  MB m = mb();
  const float hw = w * .5f, hd = d * .5f, y = o.y;
  const Finish brick = S(brickCol, M_BRICK, .90f, 0, .55f);
  const Finish stone = S(0xbab09c, M_STONE, .84f, 0, .8f);
  const Finish iron = S(0x303538, M_METAL, .52f, 0, .4f);
  const Finish corr = S(0x646c6e, M_CORRUGATE, .65f);

  // Concrete dado plinth + main brick shell
  m.st = S(0x7c7870, M_STONE, .88f, 0, .6f);
  m.bbox({o.x - hw - .08f, y, o.z - hd - .08f}, {o.x + hw + .08f, y + 1.35f, o.z + hd + .08f}, 4);
  m.st = brick;
  m.bbox({o.x - hw, y + 1.35f, o.z - hd}, {o.x + hw, y + wallH, o.z + hd}, 4);
  m.st = stone;
  m.bbox({o.x - hw - .18f, y + wallH - .25f, o.z - hd - .18f}, {o.x + hw + .18f, y + wallH + .28f, o.z + hd + .18f}, 4);
  if (fine) solidBox({o.x - hw, y, o.z - hd}, {o.x + hw, y + wallH + 2.8f, o.z + hd}, SF_BRICK);

  // Sawtooth roof bays (sloped corrugated roof + glowing frosted-glass vertical clerestory)
  const int nb = std::max(2, bays);
  const float toothH = std::min(3.2f, std::max(2.0f, (alongX ? w : d) / (nb * 2.8f)));
  for (int i = 0; i < nb; i++) {
    float t0 = (float)i / nb, t1 = (float)(i + 1) / nb;
    if (alongX) {
      float x0 = lerp(o.x - hw, o.x + hw, t0), x1 = lerp(o.x - hw, o.x + hw, t1);
      m.st = corr;
      m.quad({x0, y + wallH + .2f, o.z + hd}, {x1, y + wallH + toothH, o.z + hd}, {x1, y + wallH + toothH, o.z - hd}, {x0, y + wallH + .2f, o.z - hd});
      m.st = S(0xd8b272, M_GLOW, .25f, .24f);
      m.bbox({x1 - .14f, y + wallH + .2f, o.z - hd + .15f}, {x1, y + wallH + toothH, o.z + hd - .15f});
      m.st = brick;
      for (float z : {o.z - hd, o.z + hd}) {
        m.quad({x0, y + wallH, z}, {x1, y + wallH, z}, {x1, y + wallH + toothH, z}, {x0, y + wallH, z});
        m.quad({x0, y + wallH, z}, {x1, y + wallH + toothH, z}, {x1, y + wallH, z}, {x0, y + wallH, z});
      }
    } else {
      float z0 = lerp(o.z - hd, o.z + hd, t0), z1 = lerp(o.z - hd, o.z + hd, t1);
      m.st = corr;
      m.quad({o.x - hw, y + wallH + .2f, z0}, {o.x + hw, y + wallH + .2f, z0}, {o.x + hw, y + wallH + toothH, z1}, {o.x - hw, y + wallH + toothH, z1});
      m.st = S(0xd8b272, M_GLOW, .25f, .24f);
      m.bbox({o.x - hw + .15f, y + wallH + .2f, z1 - .14f}, {o.x + hw - .15f, y + wallH + toothH, z1});
      m.st = brick;
      for (float x : {o.x - hw, o.x + hw}) {
        m.quad({x, y + wallH, z0}, {x, y + wallH, z1}, {x, y + wallH + toothH, z1}, {x, y + wallH, z0});
        m.quad({x, y + wallH, z0}, {x, y + wallH + toothH, z1}, {x, y + wallH, z1}, {x, y + wallH, z0});
      }
    }
  }

  // Pilasters, tall industrial steel-sash windows, and loading bay doors
  if (fine) {
    const int nx = std::max(2, (int)(w / 8.f)), nz = std::max(2, (int)(d / 8.f));
    for (int i = 0; i < nx; i++) {
      float cx = lerp(o.x - hw + 4.f, o.x + hw - 4.f, nx > 1 ? (float)i / (nx - 1) : .5f);
      for (float s : {-1.f, 1.f}) {
        float fz = o.z + s * hd;
        m.st = S(0x364c56, M_CURTAIN, .22f);
        m.bbox({cx - 2.3f, y + 3.2f, fz + s * .02f - .08f}, {cx + 2.3f, y + wallH - 1.2f, fz + s * .02f + .08f});
        m.st = stone;
        m.bbox({cx - 2.5f, y + 3.0f, fz + s * .08f - .12f}, {cx + 2.5f, y + 3.25f, fz + s * .08f + .12f});
        m.st = brick;
        if (i + 1 < nx) {
          float px = cx + (w - 8.f) / (2 * (nx - 1));
          m.bbox({px - .35f, y + 1.35f, fz + s * .08f - .16f}, {px + .35f, y + wallH, fz + s * .08f + .16f});
        }
      }
    }
    for (int i = 0; i < nz; i++) {
      float cz = lerp(o.z - hd + 4.f, o.z + hd - 4.f, nz > 1 ? (float)i / (nz - 1) : .5f);
      for (float s : {-1.f, 1.f}) {
        float fx = o.x + s * hw;
        m.st = S(0x364c56, M_CURTAIN, .22f);
        m.bbox({fx + s * .02f - .08f, y + 3.2f, cz - 2.2f}, {fx + s * .02f + .08f, y + wallH - 1.2f, cz + 2.2f});
        m.st = stone;
        m.bbox({fx + s * .08f - .12f, y + 3.0f, cz - 2.4f}, {fx + s * .08f + .12f, y + 3.25f, cz + 2.4f});
      }
    }
    // Roll-up freight doors along +z (if alongX) or -x (if !alongX)
    if (alongX) {
      int k = std::max(2, (int)(w / 10.f));
      docks({o.x - hw + 3.f, y, o.z + hd + .04f}, {1, 0, 0}, {0, 0, 1}, w - 6.f, k, 4.2f, 4.0f, 1);
      extCanopy(o.x, o.z + hd + 1.6f, y + 4.4f, hw - 2.f, 1.6f, 0x2e3b40, true);
      extWarmLight({o.x, y + 4.1f, o.z + hd + 2.4f}, 15.f);
    } else {
      int k = std::max(2, (int)(d / 10.f));
      docks({o.x - hw - .04f, y, o.z - hd + 3.f}, {0, 0, 1}, {-1, 0, 0}, d - 6.f, k, 4.2f, 4.0f, 1);
      m.st = iron;
      m.bbox({o.x - hw - 3.0f, y + 4.4f, o.z - hd + 2.f}, {o.x - hw, y + 4.64f, o.z + hd - 2.f});
      extWarmLight({o.x - hw - 2.2f, y + 4.1f, o.z}, 15.f);
    }
    // Brick rooftop exhaust stack on one corner
    vec3 sp{o.x + hw - 3.2f, y + wallH, o.z - hd + 3.2f};
    m.st = brick;
    m.cyl(sp, sp + vec3{0, 11.5f, 0}, 1.35f, .88f, 12);
    m.st = iron;
    m.cyl(sp + vec3{0, 9.2f, 0}, sp + vec3{0, 9.5f, 0}, 1.04f, 1.04f, 12);
    m.cyl(sp + vec3{0, 11.4f, 0}, sp + vec3{0, 11.65f, 0}, .92f, .92f, 12);
    solid(SOL_CYL, {sp.x, 0, sp.z}, {1.35f, 0, 1.35f}, 0, sp.y, sp.y + 11.5f, sp.y + 11.5f, SF_BRICK);
  }
  if (signUv) {
    if (alongX)
      sign({o.x - std::min(12.f, hw - 2.f), y + wallH - 2.4f, o.z + hd + .22f}, {std::min(24.f, w - 4.f), 0, 0}, {0, 2.2f, 0}, *signUv, .22f);
    else
      sign({o.x - hw - .22f, y + wallH - 2.4f, o.z - std::min(12.f, hd - 2.f)}, {0, 0, std::min(24.f, d - 4.f)}, {0, 2.2f, 0}, *signUv, .22f);
  }
}

// 2. Drive-through freight & air-cargo warehouse with open 8.4m central truck lane and grindable loading docks.
void indDriveThruWarehouse(vec3 o, float w, float d, float h, bool driveAlongX, unsigned wallCol, bool fine, const vec4 *signUv = nullptr) {
  MB m = mb();
  const float hw = w * .5f, hd = d * .5f, y = o.y;
  const float laneHW = 4.2f;       // 8.4 m wide drive-through bay
  const float clearH = 5.4f;       // clears box trucks & buses cleanly
  const float roofY = std::max(h, clearH + 1.8f);
  const Finish wall = S(wallCol, M_CORRUGATE, .68f);
  const Finish base = S(0x7e7a72, M_STONE, .88f, 0, .7f);
  const int type = (int(fabsf(o.z)) / 20) % 3;
  const Finish roof = S(type == 0 ? 0x585652 : type == 1 ? 0x686762 : 0x41494b, M_ROOF, .94f);
  const Finish steel = S(0x2c343a, M_METAL, .50f, 0, .45f);

  // Outer bays and roof plant distinguish the freight sheds from the air.
  // Leave the through aisle clear from end to end.
  const float span = driveAlongX ? w : d, depth = driveAlongX ? hd : hw;
  const vec3 along = driveAlongX ? vec3{1, 0, 0} : vec3{0, 0, -1};
  const vec3 across = driveAlongX ? vec3{0, 0, 1} : vec3{1, 0, 0};
  const int bays = std::max(2, int(span / 8));
  for (float s : {-1.f, 1.f}) {
    vec3 n = across * s, r = along * s;
    vec3 corner = o + n * depth - r * (span * .5f);
    if (fine) {
      if (s > 0) docks(corner + n * .1f, r, n, span, bays, 4, 4.1f, 2);
      else panes(corner, r, n, span, bays, 1, 5, 1.8f, 2.45f, 3, 11);
      m.st = steel;
      for (int i = 0; i <= bays; ++i)
        m.box(corner + r * (span * i / bays) + vec3{0, clearH * .5f, 0}, {.17f, clearH * .5f, .17f}, 12);
    }
    vec3 sill = corner + n * .45f + vec3{0, clearH + .35f, 0};
    panes(sill, r, n, span, bays, 1, span / bays - .85f, roofY - clearH - .8f, 0, 3, 36);
    int count = type == 2 ? 2 : bays / 2;
    for (int i = 0; i < count; ++i) {
      vec3 a = o + along * (span * ((i + .5f) / count - .5f)) + n * (depth * .55f) + vec3{0, roofY + .45f, 0};
      if (type == 1 && s < 0) continue;
      vec3 h = driveAlongX ? vec3{3.4f, 0, 1.6f} : vec3{1.6f, 0, 3.4f};
      float rise = type == 0 ? .55f : 1.48f;
      extBox(a - h, a + h + vec3{0, rise, 0}, S(0x858d87, M_CORRUGATE, .74f), SF_METAL, fine);
      m.st = type == 0 ? S(0x74909a, M_PANE, .21f) : steel;
      m.box(a + vec3{0, rise + .07f, 0}, h * .93f + vec3{0, .07f, 0}, 4);
      if (fine && type != 0)
        for (float dx : {-1.65f, 1.65f}) {
          vec3 fan = a + along * dx + vec3{0, rise + .14f, 0};
          m.st = S(0x272d2e, M_METAL, .5f);
          m.cyl(fan, fan + vec3{0, .17f, 0}, 1.1f, 1.1f, 12);
        }
    }
  }

  // Two flanking solid warehouse wings + full-span bridging roof slab
  if (driveAlongX) {
    for (float s : {-1.f, 1.f}) {
      float z0 = s < 0 ? o.z - hd : o.z + laneHW;
      float z1 = s < 0 ? o.z - laneHW : o.z + hd;
      if (z1 - z0 < 1.f) continue;
      m.st = base;
      m.bbox({o.x - hw, y, z0}, {o.x + hw, y + 1.15f, z1}, 4);
      m.st = wall;
      m.bbox({o.x - hw, y + 1.15f, z0}, {o.x + hw, y + clearH, z1}, 12);
      if (fine) {
        // Wing solid ends flush at y + clearH so Fracture::tag joins both wings and bridging roof into one unified load-bearing structure!
        solidBox({o.x - hw, y, z0}, {o.x + hw, y + clearH, z1}, SF_METAL);
        // Grindable concrete loading platform lip along the drive-through lane
        float lz0 = s < 0 ? z1 : z0 - 1.1f;
        float lz1 = s < 0 ? z1 + 1.1f : z0;
        extGrindLedge({o.x - hw + 1.f, y, lz0}, {o.x + hw - 1.f, y + .78f, lz1}, 0x868076, 0xd8a224, "Cargo Dock", true);
        docks({o.x - hw + 3.f, y + .78f, s < 0 ? z1 + .04f : z0 - .04f}, {1, 0, 0}, {0, 0, -s}, w - 6.f, std::max(2, (int)(w / 11.f)), 3.8f, 3.6f, 2);
      }
    }
    // Bridging roof & front/back steel fascia over drive-through portal
    m.st = roof;
    m.bbox({o.x - hw - .4f, y + clearH, o.z - hd - .4f}, {o.x + hw + .4f, y + roofY + .45f, o.z + hd + .4f});
    if (fine) {
      solidBox({o.x - hw - .4f, y + clearH, o.z - hd - .4f}, {o.x + hw + .4f, y + roofY + .45f, o.z + hd + .4f}, SF_METAL);
      for (float sx : {-hw, hw}) {
        m.st = S(0xe6ac22, M_PAINT, .65f);
        m.bbox({o.x + sx - .18f, y + clearH - .22f, o.z - laneHW}, {o.x + sx + .18f, y + clearH + .08f, o.z + laneHW});
        for (float sz : {-laneHW + .4f, laneHW - .4f}) prop(PR_BOLLARD, {o.x + sx + (sx > 0 ? .8f : -.8f), y, o.z + sz}, 0);
      }
      for (float lx : {-hw * .45f, 0.f, hw * .45f}) {
        m.st = S(0xffe298, M_GLOW, .4f, .88f);
        m.box({o.x + lx, y + clearH - .08f, o.z}, {1.2f, .08f, .35f});
      }
      extWarmLight({o.x, y + clearH - .4f, o.z}, 16.f);
    }
    if (signUv) {
      sign({o.x - hw - .44f, y + clearH + .2f, o.z - 5.5f}, {0, 0, 11.f}, {0, 1.8f, 0}, *signUv, .28f);
      sign({o.x + hw + .44f, y + clearH + .2f, o.z + 5.5f}, {0, 0, -11.f}, {0, 1.8f, 0}, *signUv, .28f);
    }
  } else {
    for (float s : {-1.f, 1.f}) {
      float x0 = s < 0 ? o.x - hw : o.x + laneHW;
      float x1 = s < 0 ? o.x - laneHW : o.x + hw;
      if (x1 - x0 < 1.f) continue;
      m.st = base;
      m.bbox({x0, y, o.z - hd}, {x1, y + 1.15f, o.z + hd}, 4);
      m.st = wall;
      m.bbox({x0, y + 1.15f, o.z - hd}, {x1, y + clearH, o.z + hd}, 12);
      if (fine) {
        // Wing solid ends flush at y + clearH so Fracture::tag joins both wings and bridging roof into one unified load-bearing structure!
        solidBox({x0, y, o.z - hd}, {x1, y + clearH, o.z + hd}, SF_METAL);
        float lx0 = s < 0 ? x1 : x0 - 1.1f;
        float lx1 = s < 0 ? x1 + 1.1f : x0;
        extGrindLedge({lx0, y, o.z - hd + 1.f}, {lx1, y + .78f, o.z + hd - 1.f}, 0x868076, 0xd8a224, "Cargo Dock", true);
        docks({s < 0 ? x1 + .04f : x0 - .04f, y + .78f, o.z - hd + 3.f}, {0, 0, 1}, {-s, 0, 0}, d - 6.f, std::max(2, (int)(d / 11.f)), 3.8f, 3.6f, 2);
      }
    }
    m.st = roof;
    m.bbox({o.x - hw - .4f, y + clearH, o.z - hd - .4f}, {o.x + hw + .4f, y + roofY + .45f, o.z + hd + .4f});
    if (fine) {
      solidBox({o.x - hw - .4f, y + clearH, o.z - hd - .4f}, {o.x + hw + .4f, y + roofY + .45f, o.z + hd + .4f}, SF_METAL);
      for (float sz : {-hd, hd}) {
        m.st = S(0xe6ac22, M_PAINT, .65f);
        m.bbox({o.x - laneHW, y + clearH - .22f, o.z + sz - .18f}, {o.x + laneHW, y + clearH + .08f, o.z + sz + .18f});
        for (float sx : {-laneHW + .4f, laneHW - .4f}) prop(PR_BOLLARD, {o.x + sx, y, o.z + sz + (sz > 0 ? .8f : -.8f)}, 0);
      }
      for (float lz : {-hd * .45f, 0.f, hd * .45f}) {
        m.st = S(0xffe298, M_GLOW, .4f, .88f);
        m.box({o.x, y + clearH - .08f, o.z + lz}, {.35f, .08f, 1.2f});
      }
      extWarmLight({o.x, y + clearH - .4f, o.z}, 16.f);
    }
    if (signUv) {
      sign({o.x - 5.5f, y + clearH + .2f, o.z + hd + .44f}, {11.f, 0, 0}, {0, 1.8f, 0}, *signUv, .28f);
      sign({o.x + 5.5f, y + clearH + .2f, o.z - hd - .44f}, {-11.f, 0, 0}, {0, 1.8f, 0}, *signUv, .28f);
    }
  }
}

// 3. Contained concrete berm tank farm (vertical or horizontal industrial storage tanks).
void indTankFarm(vec3 o, int cols, int rows, float r, float h, bool horizontal, unsigned tankCol, unsigned bandCol, bool fine, const vec4 *signUv = nullptr) {
  MB m = mb();
  const float y = o.y;
  const float sx = horizontal ? h + 4.4f : r * 2.55f;
  const float sz = horizontal ? r * 2.8f : r * 2.55f;
  const float hw = cols * sx * .5f + 2.2f, hd = rows * sz * .5f + 2.2f;

  // Concrete containment pad + perimeter safety berm wall
  m.st = S(0x88847c, M_STONE, .90f, 0, .7f);
  m.bbox({o.x - hw, y, o.z - hd}, {o.x + hw, y + .22f, o.z + hd}, 4);
  const float bh = .72f, bt = .34f;
  m.bbox({o.x - hw, y, o.z - hd}, {o.x + hw, y + bh, o.z - hd + bt}, 4);
  m.bbox({o.x - hw, y, o.z + hd - bt}, {o.x + hw, y + bh, o.z + hd}, 4);
  m.bbox({o.x - hw, y, o.z - hd + bt}, {o.x - hw + bt, y + bh, o.z + hd - bt}, 4);
  m.bbox({o.x + hw - bt, y, o.z - hd + bt}, {o.x + hw, y + bh, o.z + hd - bt}, 4);
  if (fine) {
    solidBox({o.x - hw, y, o.z - hd}, {o.x + hw, y + bh, o.z - hd + bt}, SF_CONCRETE);
    solidBox({o.x - hw, y, o.z + hd - bt}, {o.x + hw, y + bh, o.z + hd}, SF_CONCRETE);
    solidBox({o.x - hw, y, o.z - hd}, {o.x - hw + bt, y + bh, o.z + hd}, SF_CONCRETE);
    solidBox({o.x + hw - bt, y, o.z - hd}, {o.x + hw, y + bh, o.z + hd}, SF_CONCRETE);
  }

  for (int j = 0; j < rows; j++)
    for (int i = 0; i < cols; i++) {
      float tx = o.x + ((i + .5f) - cols * .5f) * sx;
      float tz = o.z + ((j + .5f) - rows * .5f) * sz;
      if (horizontal) {
        float cy = y + .6f + r;
        m.st = S(tankCol, M_METAL, .42f, 0, .4f);
        m.cyl({tx - h * .5f, cy, tz}, {tx + h * .5f, cy, tz}, r, r, fine ? 14 : 8);
        m.st = S(bandCol, M_METAL, .45f);
        m.cyl({tx - .9f, cy, tz}, {tx + .9f, cy, tz}, r + .04f, r + .04f, fine ? 14 : 8);
        if (fine) {
          m.st = S(0x76746e, M_STONE, .9f);
          for (float dx : {-h * .32f, h * .32f}) m.box({tx + dx, y + .45f, tz}, {.38f, .45f, r * .92f});
          solidBox({tx - h * .5f, y, tz - r}, {tx + h * .5f, cy + r, tz + r}, SF_METAL);
        }
      } else {
        int seg = fine ? 22 : 10;
        m.st = S((i + j) & 1 ? tankCol : 0xcfd4d0, M_METAL, .52f, 0, .35f);
        m.cyl({tx, y + .2f, tz}, {tx, y + h, tz}, r, r, seg);
        m.st = S(0x8e9694, M_METAL, .55f);
        m.cyl({tx, y + h, tz}, {tx, y + h + .55f, tz}, r + .16f, r * .88f, seg);
        m.st = S(bandCol, M_METAL, .48f);
        m.cyl({tx, y + h * .72f, tz}, {tx, y + h * .80f, tz}, r + .06f, r + .06f, seg, false);
        if (fine) {
          solid(SOL_CYL, {tx, 0, tz}, {r, 0, r}, 0, y, y + h + .5f, y + h + .5f, SF_METAL);
          // Exterior spiral stair flights on alternate tanks
          if (((i + j) & 1) == 0) {
            m.st = S(0xc89a24, M_METAL, .5f);
            const int steps = 16;
            for (int k = 0; k < steps; k++) {
              float ang = -.5f + 2.2f * k / steps;
              vec3 q{tx + cosf(ang) * (r + .55f), y + .3f + h * (k + 1) / steps, tz + sinf(ang) * (r + .55f)};
              m.box(q, {.55f, .05f, .55f});
            }
          }
          // Overhead manifold pipe joining adjacent tanks
          if (i + 1 < cols) {
            m.st = S(0x7c8284, M_METAL, .5f);
            m.cyl({tx + r * .8f, y + 2.1f, tz}, {tx + sx - r * .8f, y + 2.1f, tz}, .26f, .26f, 6);
          }
          if (j + 1 < rows) {
            m.st = S(0x7c8284, M_METAL, .5f);
            m.cyl({tx, y + 1.6f, tz + r * .8f}, {tx, y + 1.6f, tz + sz - r * .8f}, .24f, .24f, 6);
          }
        }
      }
    }
  if (signUv) sign({o.x - 4.2f, y + 1.3f, o.z - hd - .12f}, {8.4f, 0, 0}, {0, 1.75f, 0}, *signUv, .18f);
}

// 4. Overhead steel-truss pipe bridge spanning roads or truck lanes with clearY headroom (supports at ends only).
void indPipeBridge(vec3 a, vec3 b, float clearY, int pipes, bool fine) {
  MB m = mb();
  vec3 d = b - a;
  d.y = 0;
  const float L = len(d);
  if (L < 3.f) return;
  vec3 f = d / L, s{-f.z, 0, f.x};
  const float y0 = std::min(a.y, b.y), yt = y0 + clearY;
  const float hw = 1.45f;
  const Finish iron = S(0x3a4044, M_METAL, .52f, 0, .4f);
  const Finish yel = S(0xe4a824, M_PAINT, .65f);

  // Twin braced stanchions at both ends (strictly at a & b, outside roadway!)
  for (vec3 end : {a, b}) {
    for (float side : {-1.f, 1.f}) {
      vec3 p = end + s * (side * hw);
      m.st = iron;
      m.cyl({p.x, y0, p.z}, {p.x, yt + 1.6f, p.z}, .28f, .24f, 8);
      if (fine) {
        m.st = yel;
        m.cyl({p.x, y0 + .2f, p.z}, {p.x, y0 + 1.4f, p.z}, .30f, .30f, 8, false);
        solidBox({p.x - .34f, y0, p.z - .34f}, {p.x + .34f, yt + 1.6f, p.z + .34f}, SF_METAL);
      }
    }
    m.st = iron;
    strut(m, end - s * hw + vec3{0, clearY, 0}, end + s * hw + vec3{0, clearY, 0}, .35f, .4f, true);
    strut(m, end - s * hw + vec3{0, clearY + 1.5f, 0}, end + s * hw + vec3{0, clearY + 1.5f, 0}, .28f, .3f, true);
  }
  // Longitudinal steel truss chords
  m.st = iron;
  for (float side : {-1.f, 1.f}) {
    vec3 off = s * (side * hw);
    strut(m, {a.x + off.x, yt, a.z + off.z}, {b.x + off.x, yt, b.z + off.z}, .26f, .34f, true);
    strut(m, {a.x + off.x, yt + 1.5f, a.z + off.z}, {b.x + off.x, yt + 1.5f, b.z + off.z}, .22f, .26f, true);
    if (fine) {
      int segs = std::max(3, (int)(L / 4.5f));
      for (int i = 0; i < segs; i++) {
        vec3 p0 = lerp(a, b, (float)i / segs) + off;
        vec3 p1 = lerp(a, b, (float)(i + 1) / segs) + off;
        strut(m, {p0.x, yt, p0.z}, {p1.x, yt + 1.5f, p1.z}, .14f, .14f);
      }
    }
  }
  // Insulated overhead steam/fuel pipes
  const int np = std::max(1, std::min(4, pipes));
  static const unsigned pcol[4] = {0xa66432, 0x92968e, 0x7a8890, 0xb89a64};
  for (int i = 0; i < np; i++) {
    float off = np > 1 ? lerp(-hw + .45f, hw - .45f, (float)i / (np - 1)) : 0.f;
    vec3 p0{a.x + s.x * off, yt + .62f, a.z + s.z * off};
    vec3 p1{b.x + s.x * off, yt + .62f, b.z + s.z * off};
    m.st = S(pcol[i & 3], M_METAL, .45f, 0, .4f);
    m.cyl(p0, p1, .34f, .34f, fine ? 10 : 6);
    if (fine) {
      m.st = iron;
      for (float dist = 4.f; dist < L - 3.f; dist += 6.f) {
        vec3 q = p0 + f * dist;
        m.cyl(q - f * .08f, q + f * .08f, .42f, .42f, 8);
      }
    }
  }
  // Solid collision overhead span + underslung warm sodium lamp
  if (fine) {
    vec3 mid = (a + b) * .5f;
    solid(SOL_BOX, {mid.x, 0, mid.z}, {L * .5f, 0, hw + .2f}, atan2f(f.z, f.x), yt - .2f, yt + 1.7f, yt + 1.7f, SF_METAL);
    m.st = S(0xffe096, M_GLOW, .4f, .9f);
    m.box({mid.x, yt - .18f, mid.z}, {.45f, .10f, .45f});
    extWarmLight({mid.x, yt - .5f, mid.z}, 16.f);
  }
}

// 5. Fenced industrial electrical transformer substation yard.
void indSubstation(vec3 o, float w, float d, bool fine) {
  MB m = mb();
  const float hw = w * .5f, hd = d * .5f, y = o.y;
  // Crushed gravel & concrete pad
  m.st = S(0x6e6a62, M_ROOF, .95f);
  m.quad({o.x - hw, y + .02f, o.z + hd}, {o.x + hw, y + .02f, o.z + hd}, {o.x + hw, y + .02f, o.z - hd}, {o.x - hw, y + .02f, o.z - hd});
  // Perimeter chain-link fence (leaving a 4 m service opening on the +z face)
  if (fine) {
    fence({o.x - hw, y, o.z - hd}, {o.x + hw, y, o.z - hd}, 2.6f);
    fence({o.x - hw, y, o.z - hd}, {o.x - hw, y, o.z + hd}, 2.6f);
    fence({o.x + hw, y, o.z - hd}, {o.x + hw, y, o.z + hd}, 2.6f);
    if (w > 10.f) {
      fence({o.x - hw, y, o.z + hd}, {o.x - 2.2f, y, o.z + hd}, 2.6f);
      fence({o.x + 2.2f, y, o.z + hd}, {o.x + hw, y, o.z + hd}, 2.6f);
    }
  }
  // Ribbed dark-steel oil transformers + ceramic insulator stacks + overhead steel busbar A-frames
  const int nt = w > 18.f ? 3 : 2;
  for (int i = 0; i < nt; i++) {
    float tx = lerp(o.x - hw + 4.5f, o.x + hw - 4.5f, nt > 1 ? (float)i / (nt - 1) : .5f);
    float tz = o.z - hd * .22f;
    m.st = S(0x4a5256, M_METAL, .52f, 0, .4f);
    m.bbox({tx - 1.7f, y, tz - 1.3f}, {tx + 1.7f, y + 3.0f, tz + 1.3f}, 4);
    if (fine) {
      solidBox({tx - 1.75f, y, tz - 1.35f}, {tx + 1.75f, y + 3.1f, tz + 1.35f}, SF_METAL);
      // Cooling radiator fins & porcelain HV bushings
      m.st = S(0x3a4044, M_METAL, .56f);
      for (float fx = -1.4f; fx <= 1.41f; fx += .7f) m.box({tx + fx, y + 1.5f, tz + 1.48f}, {.08f, 1.05f, .24f});
      m.st = S(0x885c44, M_STONE, .35f);
      for (float bx : {-.9f, 0.f, .9f}) m.cyl({tx + bx, y + 3.0f, tz}, {tx + bx, y + 4.5f, tz}, .14f, .09f, 7);
    }
  }
  // Galvanized steel busbar portal frames
  m.st = S(0x8a9296, M_METAL, .48f, 0, .55f);
  for (float bz : {o.z - hd + 2.2f, o.z + hd * .32f}) {
    for (float sx : {-hw + 2.5f, hw - 2.5f}) {
      m.cyl({o.x + sx, y, bz}, {o.x + sx, y + 7.2f, bz}, .18f, .14f, 6);
      if (fine) solidBox({o.x + sx - .22f, y, bz - .22f}, {o.x + sx + .22f, y + 7.2f, bz + .22f}, SF_METAL);
    }
    strut(m, {o.x - hw + 2.5f, y + 6.9f, bz}, {o.x + hw - 2.5f, y + 6.9f, bz}, .26f, .32f, true);
  }
  // Small brick control house on one corner + security light
  m.st = S(0x8a4636, M_BRICK, .9f);
  m.bbox({o.x + hw - 5.2f, y, o.z + hd - 4.2f}, {o.x + hw - 1.2f, y + 3.2f, o.z + hd - 1.2f}, 4);
  if (fine) {
    solidBox({o.x + hw - 5.2f, y, o.z + hd - 4.2f}, {o.x + hw - 1.2f, y + 3.2f, o.z + hd - 1.2f}, SF_BRICK);
    extWarmLight({o.x, y + 6.2f, o.z}, 15.f);
  }
}

// 6. Industrial/Port truck weighbridge gatehouse straddling a 2-lane roadway (oriented along yaw).
void indWeighGate(vec3 o, float yaw, bool fine, const vec4 *signUv = nullptr) {
  MB m = mb();
  m.X = mAt(o, yaw);
  const float clearH = 5.4f, laneSpan = 7.4f;  // 14.8 m clear width between columns!
  // Concrete weighbridge scale deck flush with roadway (+0.02m)
  m.st = S(0x7c7a74, M_STONE, .88f, 0, .6f);
  m.quad({-6.5f, .02f, 5.2f}, {6.5f, .02f, 5.2f}, {6.5f, .02f, -5.2f}, {-6.5f, .02f, -5.2f});
  m.st = S(0xe4ae22, M_PAINT, .7f);
  for (float s : {-1.f, 1.f}) {
    m.quad({-6.5f, .026f, s * 5.2f + .16f}, {6.5f, .026f, s * 5.2f + .16f}, {6.5f, .026f, s * 5.2f - .16f}, {-6.5f, .026f, s * 5.2f - .16f});
  }
  // Twin galvanized steel canopy columns outside the roadway + high canopy roof
  m.st = S(0x3a444a, M_METAL, .48f, 0, .5f);
  for (float sz : {-laneSpan, laneSpan}) {
    m.bbox({-.45f, 0, sz - .45f}, {.45f, clearH, sz + .45f}, 4);
    if (fine) {
      vec3 wp = xform(m.X, {0, 0, sz});
      solid(SOL_BOX, {wp.x, 0, wp.z}, {.5f, 0, .5f}, yaw, o.y, o.y + clearH, o.y + clearH, SF_METAL);
    }
  }
  // Canopy fascia & roof deck
  m.st = S(0x283842, M_METAL, .46f, 0, .4f);
  m.bbox({-2.6f, clearH, -laneSpan - 1.2f}, {2.6f, clearH + .95f, laneSpan + 1.2f});
  if (fine) {
    solid(SOL_BOX, {o.x, 0, o.z}, {2.6f, 0, laneSpan + 1.2f}, yaw, o.y + clearH, o.y + clearH + 1.0f, o.y + clearH + 1.0f, SF_METAL);
  }
  // Brick/steel guard booth tucked strictly outside the south/left column (z = -10.4 .. -7.8)
  m.st = S(0xb8b09c, M_STONE, .84f);
  m.bbox({-2.1f, 0, -10.5f}, {2.1f, 3.1f, -7.85f}, 4);
  m.st = S(0x344e5c, M_PANE, .12f);
  m.bbox({-1.6f, 1.15f, -7.86f}, {1.6f, 2.55f, -7.80f});
  m.st = S(0x2a343a, M_METAL, .5f);
  m.bbox({-2.4f, 3.1f, -10.8f}, {2.4f, 3.35f, -7.55f});
  if (fine) {
    vec3 bp = xform(m.X, {0, 0, -9.18f});
    solid(SOL_BOX, {bp.x, 0, bp.z}, {2.15f, 0, 1.35f}, yaw, o.y, o.y + 3.35f, o.y + 3.35f, SF_CONCRETE);
    prop(PR_CONE, xform(m.X, {-3.4f, 0, -laneSpan + .6f}));
    prop(PR_CONE, xform(m.X, {3.4f, 0, -laneSpan + .6f}));
    prop(PR_CONE, xform(m.X, {-3.4f, 0, laneSpan - .6f}));
    prop(PR_CONE, xform(m.X, {3.4f, 0, laneSpan - .6f}));
    m.st = S(0xffe096, M_GLOW, .4f, .9f);
    for (float sz : {-3.2f, 3.2f}) m.box({0, clearH - .06f, sz}, {.45f, .08f, 1.3f});
    extWarmLight(xform(m.X, {0, clearH - .4f, 0}), 16.f);
  }
  if (signUv) {
    // Sign on both approach faces of the overhead canopy
    sign(xform(m.X, {2.65f, clearH + .05f, 4.8f}), xdir(m.X, {0, 0, -9.6f}), {0, 1.8f, 0}, *signUv, .32f);
    sign(xform(m.X, {-2.65f, clearH + .05f, -4.8f}), xdir(m.X, {0, 0, 9.6f}), {0, 1.8f, 0}, *signUv, .32f);
  }
}

// 7. Rubber-tired / rail-mounted container yard gantry crane (RTG) straddling container rows + truck lane.
void indYardCrane(vec3 o, float span, float height, bool alongX, unsigned col, bool fine) {
  MB m = mb();
  m.X = mAt(o, alongX ? 0.f : PI * .5f);
  const float hs = span * .5f, hw = 4.4f;
  const Finish paint = S(col, M_METAL, .50f, 0, .35f);
  const Finish dark = S(0x282b2e, M_METAL, .55f);

  // Twin wheel bogies & A-frame steel legs at z = ±hs
  for (float sz : {-hs, hs}) {
    m.st = dark;
    m.bbox({-hw - .6f, .5f, sz - .75f}, {hw + .6f, 1.45f, sz + .75f});
    if (fine) {
      for (float wx : {-hw, hw}) {
        m.st = S(0x161718, M_RUBBER, .9f);
        m.cyl({wx, .65f, sz - .95f}, {wx, .65f, sz + .95f}, .65f, .65f, 10);
      }
      vec3 wp = xform(m.X, {0, 0, sz});
      solid(SOL_BOX, {wp.x, 0, wp.z}, {hw + .65f, 0, .85f}, alongX ? 0.f : PI * .5f, o.y, o.y + height, o.y + height, SF_METAL);
    }
    m.st = paint;
    for (float sx : {-hw * .72f, hw * .72f}) {
      strut(m, {sx, 1.3f, sz}, {sx * .36f, height, sz}, .55f, .55f, true);
    }
    strut(m, {-hw * .5f, height * .52f, sz}, {hw * .5f, height * .52f, sz}, .35f, .4f);
  }
  // Top twin box girders bridging across z = -hs .. +hs
  m.st = paint;
  for (float sx : {-1.4f, 1.4f}) {
    strut(m, {sx, height + .4f, -hs - 1.2f}, {sx, height + .4f, hs + 1.2f}, .55f, 1.15f, true);
  }
  // Machinery house on top + glass operator cab + yellow container spreader beam (clear height ≥ height - 4.2m)
  m.st = S(0xe8e4d8, M_PLAIN, .55f);
  m.bbox({-2.2f, height + .95f, -hs + .4f}, {2.2f, height + 3.0f, -hs + 4.0f}, 4);
  m.st = S(0x283e48, M_PANE, .12f);
  m.bbox({-1.1f, height - 1.9f, .6f}, {1.1f, height - .15f, 2.8f});
  m.st = S(0xe4b21c, M_METAL, .48f);
  m.box({0, height - 4.1f, -1.8f}, {1.35f, .24f, 5.6f});
  if (fine) {
    m.st = S(0x1c1e20, M_METAL, .6f);
    for (float dz : {-4.2f, .6f}) m.cyl({0, height - 3.95f, dz}, {0, height + .2f, dz}, .04f, .04f, 4, false);
    solid(SOL_BOX, {o.x, 0, o.z}, {2.2f, 0, hs + 1.2f}, alongX ? 0.f : PI * .5f, o.y + height - .2f, o.y + height + 1.2f, o.y + height + 1.2f, SF_METAL);
  }
}

// 8. Modular industrial freight rail spur with ballast bed, timber ties, steel rails, bumper, and optional cars.
void indRailSpur(vec3 a, vec3 b, bool fine, int numCars = 0, int seed = 0) {
  MB m = mb();
  vec3 d = b - a;
  d.y = 0;
  const float L = len(d);
  if (L < 6.f) return;
  const float yaw = atan2f(d.z, d.x);
  m.X = mAt(a, yaw);
  // Crushed stone ballast bed
  m.st = S(0x6c665c, M_ROOF, .95f);
  m.quad({0, .02f, 1.65f}, {L, .02f, 1.65f}, {L, .02f, -1.65f}, {0, .02f, -1.65f});
  // Twin steel rails (1.44m standard gauge)
  m.st = S(0x5c4434, M_METAL, .72f);
  for (float rz : {-.72f, .72f}) m.bbox({0, .02f, rz - .06f}, {L, .13f, rz + .06f}, 4);
  if (fine) {
    m.st = S(0x4a3b2e, M_WOOD, .95f);
    for (float x = .6f; x < L - .4f; x += 1.3f) m.box({x, .045f, 0}, {.12f, .035f, 1.25f});
    // Yellow/iron wheel-stop bumping post at end b
    m.st = S(0xd8a020, M_METAL, .55f);
    m.box({L - .6f, .55f, 0}, {.55f, .55f, 1.05f});
    vec3 bp = xform(m.X, {L - .6f, 0, 0});
    solid(SOL_BOX, {bp.x, 0, bp.z}, {.6f, 0, 1.05f}, yaw, a.y, a.y + 1.15f, a.y + 1.15f, SF_METAL);
  }
  // Parked freight boxcars / container flatcars along the spur
  if (numCars > 0) {
    static const unsigned cols[] = {0x7c3a26, 0x2a4a6a, 0x6a5a36, 0x3a5a44, 0x8a5426};
    Rng r(seed * 97 + 13);
    for (int i = 0; i < numCars; i++) {
      float dist = L - 10.f - i * 16.5f;
      if (dist < 8.f) break;
      vec3 cp = xform(m.X, {dist, 0, 0});
      MB q = mb();
      q.X = mAt(cp, yaw);
      unsigned c = cols[r.i(5)];
      q.st = S(c, M_CORRUGATE, .75f);
      q.bbox({-7.f, 1.05f, -1.48f}, {7.f, 4.15f, 1.48f});
      q.st = S(0x282624, M_METAL, .7f);
      q.bbox({-7.35f, .75f, -1.30f}, {7.35f, 1.05f, 1.30f});
      if (fine) {
        for (float wx : {-5.2f, -3.6f, 3.6f, 5.2f})
          for (float wz : {-.74f, .74f}) q.cyl({wx, .52f, wz - .06f}, {wx, .52f, wz + .06f}, .40f, .40f, 10);
        solid(SOL_BOX, {cp.x, 0, cp.z}, {7.1f, 0, 1.5f}, yaw, cp.y, cp.y + 4.15f, cp.y + 4.15f, SF_METAL);
        vec3 r0 = xform(q.X, {-7.f, 4.18f, 1.46f}), r1 = xform(q.X, {7.f, 4.18f, 1.46f});
        rail({r0, r1}, SF_METAL, "Freight Boxcar");
      }
    }
  }
}

// 9. Quarry / concrete batch plant aggregate silos, inclined conveyor truss, and drive-under chute.
void indAggregateHopper(vec3 o, float yaw, bool fine) {
  MB m = mb();
  m.X = mAt(o, yaw);
  const float clearH = 4.8f;
  const Finish galv = S(0x8e9698, M_METAL, .48f, 0, .45f);
  const Finish iron = S(0x3a4044, M_METAL, .55f);

  // Twin cylindrical aggregate silos supported above an open 5.2m wide drive-under truck chute
  for (float sx : {-3.6f, 3.6f}) {
    m.st = galv;
    m.cyl({sx, clearH + 1.6f, 0}, {sx, clearH + 11.2f, 0}, 2.8f, 2.8f, fine ? 18 : 10);
    m.cyl({sx, clearH + 11.2f, 0}, {sx, clearH + 12.6f, 0}, 2.85f, .6f, fine ? 18 : 10);
    // Lower conical discharge hopper
    m.st = S(0x6e7476, M_METAL, .58f);
    m.cyl({sx, clearH + .1f, 0}, {sx, clearH + 1.6f, 0}, .65f, 2.75f, fine ? 14 : 8);
  }
  // Support frame columns flanking the truck lane (z = ±3.2m, clear width 5.8m)
  m.st = iron;
  for (float sx : {-6.2f, 0.f, 6.2f})
    for (float sz : {-3.2f, 3.2f}) {
      m.cyl({sx, 0, sz}, {sx, clearH + 3.2f, sz}, .24f, .22f, 6);
      if (fine) {
        vec3 wp = xform(m.X, {sx, 0, sz});
        solid(SOL_BOX, {wp.x, 0, wp.z}, {.3f, 0, .3f}, yaw, o.y, o.y + clearH + 3.2f, o.y + clearH + 3.2f, SF_METAL);
      }
    }
  m.bbox({-6.5f, clearH + 1.4f, -3.5f}, {6.5f, clearH + 2.2f, 3.5f});
  if (fine) solid(SOL_BOX, {o.x, 0, o.z}, {6.5f, 0, 3.5f}, yaw, o.y + clearH + 1.3f, o.y + clearH + 12.5f, o.y + clearH + 12.5f, SF_METAL);

  // Inclined steel-truss conveyor belt rising from feed hopper at (-19, 0, 0) up to silo top
  m.st = iron;
  strut(m, {-19.f, 1.4f, -.55f}, {-3.6f, clearH + 11.4f, -.55f}, .22f, .55f, true);
  strut(m, {-19.f, 1.4f, .55f}, {-3.6f, clearH + 11.4f, .55f}, .22f, .55f, true);
  m.st = S(0x242628, M_RUBBER, .85f);
  strut(m, {-18.8f, 1.65f, 0}, {-3.6f, clearH + 11.6f, 0}, .92f, .12f);
  // Intermediate conveyor support trestle + ground feed hopper + crushed stone pile
  m.st = iron;
  for (float sz : {-.6f, .6f}) m.cyl({-11.5f, 0, sz}, {-11.5f, 7.6f, sz}, .16f, .14f, 6);
  m.st = S(0x64686a, M_METAL, .65f);
  m.cyl({-19.5f, 0, 0}, {-19.5f, 2.4f, 0}, 1.8f, 2.8f, 8);
  m.st = S(0x8a7d6c, M_ROOF, .95f);
  m.cyl({-23.5f, 0, 4.5f}, {-23.5f, 4.2f, 4.5f}, 5.2f, .5f, fine ? 14 : 8);
  if (fine) {
    vec3 hp = xform(m.X, {-19.5f, 0, 0});
    solid(SOL_CYL, {hp.x, 0, hp.z}, {2.6f, 0, 2.6f}, 0, o.y, o.y + 2.5f, o.y + 2.5f, SF_METAL);
    vec3 pp = xform(m.X, {-23.5f, 0, 4.5f});
    solid(SOL_CYL, {pp.x, 0, pp.z}, {4.6f, 0, 4.6f}, 0, o.y, o.y + 3.6f, o.y + 3.6f, SF_DIRT);
    extWarmLight(xform(m.X, {0, clearH + .6f, 0}), 16.f);
  }
  sign(xform(m.X, {-4.2f, clearH + 5.8f, 3.05f}), xdir(m.X, {8.4f, 0, 0}), {0, 2.1f, 0}, tIndQuarry, .24f);
}

// 10a. High-mast port / airpark galvanized floodlight tower (14-18m tall).
void indHighMastLight(vec3 p, float h, bool fine, bool emitLight = true) {
  MB m = mb();
  m.st = S(0x7c8286, M_METAL, .48f, 0, .5f);
  m.cyl(p, p + vec3{0, h, 0}, .28f, .14f, fine ? 8 : 5);
  m.st = S(0x3a4044, M_METAL, .52f);
  m.cyl(p + vec3{0, h - .25f, 0}, p + vec3{0, h + .15f, 0}, 1.05f, 1.05f, 8);
  m.st = S(0xffe096, M_GLOW, .4f, .95f);
  for (int k = 0; k < 4; k++) {
    float a = k * PI * .5f + .4f;
    m.box(p + vec3{cosf(a) * .95f, h - .15f, sinf(a) * .95f}, {.26f, .14f, .26f});
  }
  if (fine) {
    solid(SOL_CYL, {p.x, 0, p.z}, {.32f, 0, .32f}, 0, p.y, p.y + h, p.y + h, SF_METAL, true);
    if (emitLight) extWarmLight(p + vec3{0, h - .8f, 0}, 22.f);
  }
}

// 10b. Brick-and-steel harbor range beacon / mini pier lighthouse.
void indHarborBeacon(vec3 p, bool red, bool fine) {
  MB m = mb();
  const unsigned c = red ? 0xb8241e : 0x1e6e42;
  m.st = S(0xc4b8a2, M_STONE, .86f);
  m.cyl(p, p + vec3{0, 1.2f, 0}, 1.45f, 1.35f, fine ? 12 : 8);
  m.st = S(c, M_METAL, .52f);
  m.cyl(p + vec3{0, 1.2f, 0}, p + vec3{0, 5.4f, 0}, 1.15f, .78f, fine ? 12 : 8);
  m.st = S(0xf2eee4, M_PLAIN, .55f);
  m.cyl(p + vec3{0, 2.7f, 0}, p + vec3{0, 3.9f, 0}, 1.04f, .94f, fine ? 12 : 8, false);
  m.st = S(0x283034, M_METAL, .48f);
  m.cyl(p + vec3{0, 5.4f, 0}, p + vec3{0, 5.75f, 0}, 1.05f, 1.05f, 10);
  m.st = S(red ? 0xff3b28 : 0x38f07c, M_GLOW, .35f, .98f);
  m.cyl(p + vec3{0, 5.75f, 0}, p + vec3{0, 6.75f, 0}, .46f, .46f, 10);
  m.st = S(c, M_METAL, .5f);
  m.cyl(p + vec3{0, 6.75f, 0}, p + vec3{0, 7.65f, 0}, .66f, .08f, 10);
  if (fine) {
    solid(SOL_CYL, {p.x, 0, p.z}, {1.4f, 0, 1.4f}, 0, p.y, p.y + 7.6f, p.y + 7.6f, SF_METAL);
    extWarmLight(p + vec3{0, 6.3f, 0}, 15.f, red ? vec3{1.4f, .38f, .28f} : vec3{.35f, 1.35f, .62f});
  }
}

// 10c. Maritime quay edge: cast-iron mooring bollards, rubber dock fenders, and climbable water ladder.
void indQuayEdge(vec3 a, vec3 b, float y, bool fine, bool addLadder = true) {
  if (!fine) return;
  MB m = mb();
  vec3 d = b - a;
  d.y = 0;
  const float L = len(d);
  if (L < 4.f) return;
  vec3 f = d / L, out{-f.z, 0, f.x};
  for (float s = 6.f; s < L - 4.f; s += 16.f) {
    vec3 p = a + f * s;
    m.st = S(0x2a2d30, M_METAL, .58f);
    m.cyl({p.x, y, p.z}, {p.x, y + .56f, p.z}, .20f, .16f, 8);
    m.cyl({p.x, y + .48f, p.z}, {p.x, y + .58f, p.z}, .26f, .24f, 8);
    solidBox({p.x - .24f, y, p.z - .24f}, {p.x + .24f, y + .6f, p.z + .24f}, SF_METAL, true);
    vec3 fp = p + out * .42f;
    m.st = S(0x161718, M_RUBBER, .9f);
    m.cyl({fp.x, WATER_Y + .3f, fp.z}, {fp.x, y - .15f, fp.z}, .34f, .34f, 8);
  }
  if (addLadder) {
    vec3 mid = (a + b) * .5f + out * .15f;
    ladder({mid.x, WATER_Y, mid.z}, atan2f(out.z, out.x), y - WATER_Y);
  }
}

// 10d. Moored Fall 2002 coastal fuel tanker / bunker barge (reusable at NJ Refinery Jetty & East River Station 37).
void indCoastalTanker(vec3 p, float yaw, float L, float B, bool fine, bool selfPropelled = true) {
  MB m = mb();
  m.X = mAt(p, yaw);
  const float deckY = selfPropelled ? 2.6f : 1.15f;
  hull(m, L, B, deckY, selfPropelled ? 5.2f : 2.2f, S(selfPropelled ? 0x202c38 : 0x5c362e, M_METAL, .62f), 0x6e201a, fine ? 18 : 8, .72f,
       selfPropelled ? .9f : .25f, .90f);
  m.st = S(0x64382c, M_METAL, .76f);
  deckTop(m, L, B, deckY, .72f, .90f, selfPropelled ? .9f : .25f, fine ? 12 : 6);
  // Deck cargo tank domes & central pipe manifold catwalk
  m.st = S(0xd8d6ce, M_METAL, .48f, 0, .4f);
  const float x0 = L * (selfPropelled ? .26f : .14f), x1 = L * .84f;
  const int nt = std::max(2, (int)((x1 - x0) / 14.f));
  for (int i = 0; i < nt; i++) {
    float cx = lerp(x0 + 4.f, x1 - 4.f, nt > 1 ? (float)i / (nt - 1) : .5f);
    m.bbox({cx - 3.6f, deckY, -B * .32f}, {cx + 3.6f, deckY + 1.35f, B * .32f}, 4);
  }
  m.st = S(0xb84828, M_METAL, .52f);
  m.cyl({x0, deckY + 1.65f, 0}, {x1, deckY + 1.65f, 0}, .28f, .28f, 8);
  // Stern wheelhouse & smokestack if self-propelled coastal tanker
  if (selfPropelled) {
    m.st = S(0xf0ece2, M_PLAIN, .52f);
    m.bbox({L * .06f, deckY, -B * .36f}, {L * .22f, deckY + 6.4f, B * .36f}, 4);
    m.bbox({L * .08f, deckY + 6.4f, -B * .42f}, {L * .20f, deckY + 8.8f, B * .42f}, 4);
    m.st = S(0x20343c, M_PANE, .12f);
    m.bbox({L * .078f, deckY + 7.2f, -B * .425f}, {L * .204f, deckY + 8.3f, B * .425f}, 12);
    m.st = S(0x8e241c, M_METAL, .55f);
    m.cyl({L * .11f, deckY + 6.4f, 0}, {L * .10f, deckY + 11.4f, 0}, 1.15f, .92f, 10);
    m.st = S(0x181a1c, M_METAL, .6f);
    m.cyl({L * .102f, deckY + 10.2f, 0}, {L * .10f, deckY + 11.45f, 0}, .96f, .92f, 10, false);
  }
  if (fine) {
    hullSolid(p, yaw, L, B, deckY, SF_METAL);
    if (selfPropelled) {
      vec3 cp = xform(m.X, {L * .14f, 0, 0});
      solid(SOL_BOX, {cp.x, 0, cp.z}, {L * .08f, 0, B * .4f}, yaw, deckY, deckY + 8.8f, deckY + 8.8f, SF_METAL);
    }
  }
}

// Surface changes follow the work areas. Cut pads out of the asphalt so
// aprons, ballast and dirt never compete with it at flight distances.
void indPaving(const Rect &t, Rect bed, float y, Finish asphalt, bool fine) {
  Rect clip{std::max(t.x0, bed.x0), std::min(t.x1, bed.x1), std::max(t.z0, bed.z0), std::min(t.z1, bed.z1)};
  if (clip.x1 <= clip.x0 || clip.z1 <= clip.z0) return;
  std::vector<Rect> rest{clip};
  const Finish concrete = S(0x87847a, M_STONE, .93f, 0, .6f);
  const Finish ballast = S(0x756957, M_ROOF, .98f);
  const Finish worn = S(0x62615e, M_ASPHALT, .97f);
  auto pad = [&](Rect r, Finish f) {
    if (!clip.meets(r.x0, r.x1, r.z0, r.z1)) return;
    cutGround(rest, r);
    floor_(clip, r, y, f);
  };
  auto verge = [&](Rect r) {
    if (!clip.meets(r.x0, r.x1, r.z0, r.z1)) return;
    pad(r, S(0x757447, M_GRASS, .95f));
    woods(clip, r.x0 + 1, r.x1 - 1, r.z0 + 1, r.z1 - 1, y, 7, fine);
  };
  if (bed.x1 < AIRPORT_RD) {
    verge({-2447, -2436, 66, 131});
    verge({-2447, -2436, 237, 356});
    verge({-2294, -2165, 414, 430});
    verge({-2446, -2429, 625, 775});
    verge({-2316, -2173, 770, 786});
    verge({-2172, -2160, 479, 540});
    verge({-2172, -2160, 589, 686});
    pad({-2435, -2256, 64, 130}, worn);
    pad({-2435, -2260, 139, 151}, ballast);
    pad({-2424, -2274, 154, 209}, concrete);
    pad({-2435, -2260, 216, 228}, ballast);
    pad({-2434, -2295, 245, 354}, worn);
    pad({-2251, -2167, 174, 261}, concrete);
    pad({-2275, -2168, 288, 377}, worn);
    pad({-2436, -2284, 434, 582}, ballast);
    pad({-2423, -2297, 590, 649}, worn);
    pad({-2268, -2190, 482, 615}, concrete);
    pad({-2428, -2329, 718, 774}, ballast);
    pad({-2327, -2263, 666, 724}, worn);
    pad({-2260, -2180, 706, 766}, ballast);
  } else {
    verge({-2124, -1983, -1075, -1052});
    verge({-2127, -2116, -726, -652});
    verge({-2125, -2103, -565, -498});
    verge({-2124, -2113, -118, -96});
    verge({-2110, -1985, 425, 446});
    verge({-2125, -2107, 492, 531});
    verge({-2125, -2105, 608, 642});
    pad({-2114, -1988, -1048, -924}, concrete);
    pad({-2092, -2008, -900, -820}, worn);
    pad({-2115, -1980, -726, -657}, ballast);
    pad({-2119, -1986, -621, -578}, worn);
    pad({-2099, -1991, -539, -478}, concrete);
    pad({-2090, -1997, -392, -210}, worn);
    pad({-2100, -1988, -203, -162}, concrete);
    pad({-2092, -2000, -89, 84}, worn);
    pad({-1996, -1988, -118, 170}, ballast);
    pad({-2074, -1999, 90, 169}, concrete);
    pad({-2098, -1982, 222, 279}, worn);
    pad({-2098, -1982, 322, 380}, worn);
    pad({-2092, -1987, 466, 542}, concrete);
    pad({-2096, -1981, 573, 637}, worn);
    pad({-2098, -1980, 648, 777}, ballast);
    // Scrubby strip against the residential edge, broken at access lanes.
    for (auto span : {std::pair<int, int>{-1068,-932}, {-910,-790}, {-733,-636}, {-573,-485}, {-434,-388}, {-353,-253},
                      {-208,-162}, {-117,172}, {220,280}, {325,377}, {425,540}, {582,774}}) {
      pad({-1979, -1970, float(span.first), float(span.second)}, S(0x71713e, M_GRASS, .95f));
      for (int z = span.first + 8; z < span.second - 5; z += 17) {
        float x = -1975.f + z % 3;
        if (!clip.has(x, z)) continue;
        Rng r(1800 + z);
        float h = r.r(5.f, 9.f);
        grove(x, y, z, h, fall(r), 1800 + z, fine);
      }
    }
  }
  for (Rect r : rest) floor_(t, r, y, asphalt);
}

// Dropped 45-foot van trailers. The rear doors sit against the loading
// platform, with the landing gear and kingpin facing the tractor aisle.
void indTrailers(vec3 start, int bays, float pitch, float facing, int seed, bool fine) {
  static const unsigned liveries[] = {0xd4d0bf, 0x918b7a, 0xc3c6c1, 0xdcd9ca, 0x69787b};
  for (int i = 0; i <= bays; ++i) {
    vec3 a = start + vec3{pitch * i, 0, 0};
    if (fine) line(a.x, a.z, a.x, a.z + facing * 17, .14f, 0xc8b780, a.y + .012f);
    if (i == bays || (i * 3 + seed) % 7 < 2) continue;
    vec3 p = a + vec3{pitch * .5f, 0, facing * 7.3f};
    MB m = mb();
    m.X = mAt(p);
    m.st = S(liveries[(i + seed) % 5], M_CORRUGATE, .74f);
    m.box({0, 2.64f, 0}, {1.28f, 1.44f, 6.85f});
    m.st = S(0x2d3031, M_METAL, .55f);
    m.box({0, 1.09f, 0}, {1.19f, .11f, 6.88f});
    if (!fine) m.box({0, .5f, -facing * 4.7f}, {1.2f, .5f, 1.15f});
    if (!fine) continue;
    solidBox(p - vec3{1.28f, 0, 6.85f}, p + vec3{1.28f, 4.08f, 6.85f}, SF_METAL);
    for (float s : {-1.f, 1.f}) {
      m.st = S(0x373a38, M_METAL, .52f);
      m.box({s * .91f, .5f, facing * 4}, {.09f, .5f, .12f});
      m.box({s * .55f, 2.6f, -facing * 6.89f}, {.035f, 1.29f, .04f});
      decal(m, {s * 1.3f, 2.18f, s * 3.2f}, {0, 0, -s * 6.4f}, {0, 1.28f, 0}, tSay[32 + (i + seed) % 6]);
      for (float dz : {4.f, 5.4f}) {
        m.st = S(0x19191b, M_RUBBER, .92f);
        m.cyl({s * .68f, .51f, -facing * dz}, {s * 1.24f, .51f, -facing * dz}, .51f, .51f, 10);
        m.st = S(0x91908a, M_METAL, .5f);
        m.cyl({s * 1.24f, .51f, -facing * dz}, {s * 1.26f, .51f, -facing * dz}, .27f, .27f, 8);
      }
    }
  }
}

// Staggered container blocks with gaps for a lift truck.
void indStacks(vec3 origin, int bays, int rows, int tiers, int seed, bool fine) {
  MB m = mb();
  static const unsigned paint[] = {0x344c65, 0x903d2b, 0x356258, 0xa97737, 0x889192, 0x762922};
  Rng r(seed);
  for (int j = 0; j < rows; ++j)
    for (int i = 0; i < bays; ++i) {
      vec3 a = origin + vec3{13.f * i, 0, 3.3f * j};
      int count = 1 + r.i(tiers);
      if (r.chance(.16f)) continue;
      for (int k = 0; k < count; ++k) {
        int id = r.i(6);
        container(m, a + vec3{0, k * 2.6f, 0}, true, paint[id], fine ? id * 2 + (j > 0) : -1);
      }
      if (fine) solidBox(a, a + vec3{12.2f, count * 2.6f, 2.44f}, SF_METAL);
    }
}
