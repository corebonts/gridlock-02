// ============================================================================
//  Reference Extension Landmark: Engine 48 Firehouse & Clinton Pocket Plaza
//  Block: (A10, 48) — 10th Ave to 9th Ave, W 48th St to W 49th St
//  (Immediately north of the Hell's Kitchen Skate Block!)
//
//  Layout (west to east along the block):
//   - West third:   4-story red-brick Engine 48 / Ladder 14 Firehouse with
//                   twin crimson apparatus doors, limestone cornice, hose
//                   tower, globe lamps, and painted stone transom plaque.
//   - Center third: Sunlit Clinton Pocket Plaza with stepped granite fountain
//                   wall, painted neighborhood mural, skateable ledges, fall
//                   planters, benches, and warm park lanterns.
//   - East third:   Two classic Hell's Kitchen pre-war brick tenements with
//                   rooftop water tower & street-level awnings for seamless
//                   street-wall continuity.
// ============================================================================

inline static vec4 lm_clinton_firehouse_tPlaque, lm_clinton_firehouse_tMural, lm_clinton_firehouse_tBay;

void lm_clinton_firehouse_paint() {
  auto &A = gAtlas;
  lm_clinton_firehouse_tPlaque = A.add(512, 96, [](Paint &p) {
    p.all(0xc9bfa8);  // carved Indiana limestone
    p.frame(0x7c7260, 5, 4);
    p.text("ENGINE 48  *  LADDER 14", F_COPPER, 38, 256, 62, 0x2a2420, 470);
    p.text("CLINTON  -  EST. 1898", F_HELV, 19, 256, 24, 0x5c241c, 450);
  });
  lm_clinton_firehouse_tMural = A.add(512, 256, [](Paint &p) {
    p.all(0xd8ccb4);
    // Warm sunlit NYC skyline & autumn leaves neighborhood mural
    p.fill(0xe09a48, 0, 128, 512, 128);
    p.fill(0xc46032, 0, 88, 512, 40);
    p.fill(0x3a4a62, 0, 0, 512, 88);
    // Stylized water tower & tenement silhouettes
    p.fill(0x23262e, 24, 52, 58, 118);
    p.fill(0x2c303a, 96, 52, 74, 148);
    p.fill(0x23262e, 356, 52, 68, 134);
    p.fill(0x2c303a, 434, 52, 56, 108);
    p.text("CLINTON", F_IMPACT, 88, 256, 172, 0xf6eed8, 440, 0, 0x241c18, 7);
    p.text("COMMUNITY PLAZA  *  W 48 ST", F_COND, 30, 256, 98, 0xf5c518, 460, 0, 0x1a1818, 5);
    p.text("KEEP THE BLOCK ALIVE", F_MARK, 28, 256, 38, 0xf2e8d2, 420);
  });
  lm_clinton_firehouse_tBay = A.add(256, 256, [](Paint &p) {
    p.all(0x9e1b1b);  // glossy firehouse red apparatus door
    p.frame(0x5c1010, 4, 8);
    // 4 upper glass panes
    for (int i = 0; i < 4; i++) {
      p.fill(0x1c262e, 18 + i * 56.f, 168, 44, 62);
      p.frame(0xd8d0c0, 0, 0);
    }
    // Lower recessed panels
    for (int r = 0; r < 2; r++)
      for (int c = 0; c < 2; c++) p.fill(0x7c1414, 22 + c * 114.f, 22 + r * 66.f, 98, 52);
    p.fill(0xd8b448, 104, 146, 48, 10);  // brass door handle bar
  });
}

void lm_clinton_firehouse_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  MB m = mb();

  // Split block west -> east into three balanced zones:
  //   [x0 .. xA] Engine 48 Firehouse (~44m wide)
  //   [xA .. xB] Clinton Pocket Plaza (~42m wide)
  //   [xB .. x1] Flanking Hell's Kitchen Tenements (~59m wide)
  const float xA = pad.x0 + pad.w * .31f;
  const float xB = pad.x0 + pad.w * .61f;

  // --------------------------------------------------------------------------
  // 1. WEST THIRD: Engine 48 / Ladder 14 Historic Brick Firehouse
  // --------------------------------------------------------------------------
  const float fx0 = pad.x0 + 1.0f, fx1 = xA - 1.5f;
  const float fz0 = pad.z0 + 1.5f, fz1 = pad.z1 - 2.0f;
  const float fh = 15.8f;  // 4 stories
  extFacadeBox(fx0, fx1, fz0, fz1, CURB, CURB + fh, 0x8e3a2c, M_FACADE, 1, 0xc9bfa8, b.id + 3, nr, 4.6f);

  // Hose-drying tower rising from the northwest corner of the firehouse
  extFacadeBox(fx0 + 1.5f, fx0 + 9.5f, fz0 + 1.5f, fz0 + 9.5f, CURB + fh, CURB + fh + 9.5f, 0x823428, M_BRICK, 0, 0xc9bfa8, b.id + 9, nr, 0.f);

  // Front south facade (facing W 48th St, z = fz1) & west facade (10th Ave) details
  const float fcx = (fx0 + fx1) * .5f;
  // Twin crimson apparatus bay doors facing south (W 48th St)
  for (float off : {-7.2f, 7.2f}) {
    const float dx = fcx + off;
    // Limestone arch surround
    m.st = S(0xc9bfa8, M_STONE, .82f, 0, 1.f);
    m.bbox({dx - 3.6f, CURB, fz1 - .1f}, {dx + 3.6f, CURB + 4.4f, fz1 + .32f}, 4);
    // Recessed red apparatus bay door decal
    sign({dx - 3.0f, CURB + .05f, fz1 + .34f}, {6.0f, 0, 0}, {0, 3.85f, 0}, lm_clinton_firehouse_tBay);
  }
  // Carved limestone transom plaque above the bays
  sign({fcx - 7.5f, CURB + 4.9f, fz1 + .22f}, {15.0f, 0, 0}, {0, 2.1f, 0}, lm_clinton_firehouse_tPlaque);
  // Secondary plaque facing 10th Ave (west)
  sign({fx0 - .22f, CURB + 4.9f, (fz0 + fz1) * .5f - 6.0f}, {0, 0, 12.0f}, {0, 1.8f, 0}, lm_clinton_firehouse_tPlaque);

  if (nr) {
    // Classic firehouse entrance lamps & bollards in front of apparatus apron
    for (float off : {-11.5f, 0.f, 11.5f}) {
      prop(PR_PRECINCT_LAMP, {fcx + off, CURB, fz1 + 1.1f}, PI / 2);
      extWarmLight({fcx + off, CURB + 3.2f, fz1 + 1.8f}, 12.f, {1.f, .62f, .36f});
    }
    for (float off : {-10.8f, -3.6f, 3.6f, 10.8f}) {
      prop(PR_BOLLARD, {fcx + off, CURB, fz1 + 1.7f}, 0);
    }
    prop(PR_HYDRANT, {fx0 + 2.f, CURB, b.z1 - 1.2f}, 0);
    extRooftopKit(fx0 + 10.f, fx1 - 1.f, fz0 + 1.f, fz1 - 1.f, CURB + fh, b.id + 21, nr);
  }

  // --------------------------------------------------------------------------
  // 2. CENTER THIRD: Clinton Pocket Plaza (skateable ledges, fountain, mural)
  // --------------------------------------------------------------------------
  const float px0 = xA - 0.5f, px1 = xB + 0.5f;
  const float pz0 = pad.z0 + 0.5f, pz1 = pad.z1 - 0.5f;
  const float pcx = (px0 + px1) * .5f, pcz = (pz0 + pz1) * .5f;

  // Warm granite & brick paved plaza deck
  extPlaza(px0, px1, pz0, pz1, CURB + .04f, 0xa89f92, nr);

  // Back north brick wall (against W 49th St side) with neighborhood mural & stepped fountain basin
  const float wallZ = pz0 + 4.5f;
  extBox({px0 + 1.5f, CURB, pz0}, {px1 - 1.5f, CURB + 7.2f, wallZ}, S(0x884638, M_BRICK, .90f), SF_BRICK, nr);
  extBox({px0 + 1.2f, CURB + 7.2f, pz0 - .15f}, {px1 - 1.2f, CURB + 7.7f, wallZ + .20f}, S(0xc6bca8, M_STONE, .82f, 0, 1.f), SF_CONCRETE, nr);
  sign({pcx - 9.0f, CURB + 1.6f, wallZ + .05f}, {18.0f, 0, 0}, {0, 5.2f, 0}, lm_clinton_firehouse_tMural);

  // Stepped fountain basin directly beneath the mural
  const float fW = 6.5f;
  extBox({pcx - fW, CURB, wallZ}, {pcx + fW, CURB + .58f, wallZ + 4.2f}, S(0x7c7872, M_STONE, .84f, 0, .9f), SF_CONCRETE, nr, true);
  m.st = S(0x3a6f7e, M_WATER, .08f);
  m.quad({pcx - fW + .4f, CURB + .48f, wallZ + 3.8f}, {pcx + fW - .4f, CURB + .48f, wallZ + 3.8f},
         {pcx + fW - .4f, CURB + .48f, wallZ + .3f}, {pcx - fW + .4f, CURB + .48f, wallZ + .3f});
  if (nr) {
    rail({{pcx - fW, CURB + .60f, wallZ + 4.2f}, {pcx + fW, CURB + .60f, wallZ + 4.2f}}, SF_CONCRETE, "Clinton Fountain Rim");
    emit.push_back({4, {pcx, CURB + .55f, wallZ + 1.8f}});
  }

  // Two parallel skateable granite ledges framing the open central court
  extGrindLedge({pcx - 10.5f, CURB, pcz - 1.2f}, {pcx - 3.5f, CURB + .56f, pcz + 1.2f}, 0x9c958a, 0x5c6268, "Clinton West Ledge", nr);
  extGrindLedge({pcx + 3.5f, CURB, pcz - 1.2f}, {pcx + 10.5f, CURB + .56f, pcz + 1.2f}, 0x9c958a, 0x5c6268, "Clinton East Ledge", nr);

  // Corner stone planters with autumn trees
  extPlanter({px0 + 1.8f, CURB, pz1 - 7.5f}, {px0 + 6.4f, CURB + .72f, pz1 - 2.5f}, 0xa89f8e, b.id + 41, nr, true);
  extPlanter({px1 - 6.4f, CURB, pz1 - 7.5f}, {px1 - 1.8f, CURB + .72f, pz1 - 2.5f}, 0xa89f8e, b.id + 42, nr, true);

  if (nr) {
    // Seating, warm park lanterns, cafe tables & neighborhood street life props
    for (float sx : {-12.5f, 12.5f}) {
      prop(PR_LANTERN, {pcx + sx, CURB + .04f, pcz - 5.0f}, 0);
      prop(PR_LANTERN, {pcx + sx, CURB + .04f, pcz + 7.5f}, 0);
      extWarmLight({pcx + sx, CURB + 3.6f, pcz + 7.5f}, 14.f);
    }
    prop(PR_BENCH, {pcx - 7.0f, CURB + .04f, pz1 - 3.8f}, 0);
    prop(PR_BENCH, {pcx + 7.0f, CURB + .04f, pz1 - 3.8f}, 0);
    prop(PR_CAFE_UMBRELLA, {px0 + 4.5f, CURB + .04f, pcz - 5.5f}, .4f);
    prop(PR_CAFE_UMBRELLA, {px1 - 4.5f, CURB + .04f, pcz - 5.5f}, -.3f);
    prop(PR_TRASH, {pcx - 14.5f, CURB + .04f, pz1 - 1.4f}, 0);
    prop(PR_BIKERACK, {pcx + 13.5f, CURB + .04f, pz1 - 1.8f}, 0);
  }

  // --------------------------------------------------------------------------
  // 3. EAST THIRD: Flanking Pre-War Hell's Kitchen Tenements (street-wall fit)
  // --------------------------------------------------------------------------
  const float tx0 = xB + 1.5f, tx1 = pad.x1 - 0.5f;
  const float tmid = (tx0 + tx1) * .5f;
  extFacadeBox(tx0, tmid - .3f, pad.z0 + .5f, pad.z1 - .5f, CURB, CURB + 19.5f, 0x945a44, M_FACADE, 2, 0xc2b6a0, b.id + 61, nr, 4.0f);
  extFacadeBox(tmid + .3f, tx1, pad.z0 + .5f, pad.z1 - .5f, CURB, CURB + 23.0f, 0x7c6858, M_FACADE, 3, 0xb8ae9c, b.id + 62, nr, 4.2f);
  extCanopy((tx0 + tmid) * .5f, pad.z1 + 1.0f, CURB + 3.2f, 4.2f, 1.3f, 0x1e5a3a, nr);
  extCanopy((tmid + tx1) * .5f, pad.z1 + 1.0f, CURB + 3.2f, 4.5f, 1.3f, 0x8a2424, nr);
  if (nr) {
    extRooftopKit(tx0 + 1.f, tmid - 1.f, pad.z0 + 1.f, pad.z1 - 1.f, CURB + 19.5f, b.id + 71, nr);
    extRooftopKit(tmid + 1.f, tx1 - 1.f, pad.z0 + 1.f, pad.z1 - 1.f, CURB + 23.0f, b.id + 72, nr);
  }
}
