// Palisade Under-River Tunnel — Manhattan Portal & Toll Plaza (block A12, 33rd St).
// Connects 11th Ave / 33rd St (corridor from Lantern Market) down a twin-bore open-cut
// ramp under 12th Ave & the Hudson River into NJ South Port / River Rd & South Cliff Rd.
inline static vec4 lm_tunnel_guide, lm_tunnel_east, lm_tunnel_toll;

void lm_jersey_tunnel_paint() {
  lm_tunnel_guide = gAtlas.add(512, 112, [](Paint &p) {
    p.all(0x164c3c);
    p.frame(0xecebdd, 4, 4);
    p.text("PALISADE TUNNEL", F_COND, 49, 256, 74, 0xffffff, 472);
    p.text("WEST   *   NEW JERSEY PORT", F_HELV, 24, 256, 28, 0xf2eee2, 448);
  });
  lm_tunnel_east = gAtlas.add(512, 112, [](Paint &p) {
    p.all(0x164c3c);
    p.frame(0xecebdd, 4, 4);
    p.text("33RD ST  *  LANTERN MARKET", F_COND, 40, 256, 74, 0xffffff, 472);
    p.text("MIDTOWN MANHATTAN   *   11TH AVE", F_HELV, 22, 256, 28, 0xf4d27a, 448);
  });
  lm_tunnel_toll = gAtlas.add(384, 88, [](Paint &p) {
    p.all(0x203c68);
    p.frame(0xeee8d8, 3, 3);
    p.text("E-ZPASS  *  CASH", F_IMPACT, 38, 192, 56, 0xffffff, 356);
    p.text("NEW JERSEY BOUND  *  KEEP MOVING", F_COND, 18, 192, 20, 0xf5cc62, 352);
  });
}

void lm_jersey_tunnel_build(const Block &b, bool nr) {
  const float x0 = b.x0, x1 = b.x1, z0 = b.z0, z1 = b.z1;
  const float z = TUN_Z;  // 1027.5 == (z0 + z1) * 0.5f
  const float y = CURB + .025f;
  const float cutZ0 = z - 10.6f, cutZ1 = z + 10.6f;

  // Lay surrounding street asphalt & markings WITHOUT covering the open-cut tunnel ramp!
  roads(avX(b.i), TUN_PORTAL_E, stZ(b.n + 1), stZ(b.n));
  roads(TUN_E0, avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
  roads(TUN_PORTAL_E, TUN_E0, stZ(b.n + 1), cutZ0);
  roads(TUN_PORTAL_E, TUN_E0, cutZ1, stZ(b.n));

  MB m = mb();
  const Finish stone = S(0x938b7c, M_STONE, .87f, 0, .8f);
  const Finish steel = S(0x384043, M_METAL, .52f, 0, .5f);
  const Finish road = S(0x3a3b3e, M_ASPHALT, .88f);
  const Finish walk = S(0xb0a89c, M_SIDEWALK, .90f);
  const Finish white = S(0xdcdad0, M_PAINT, .70f);
  const Finish yellow = S(0xe2a824, M_PAINT, .72f);

  // Flanking sidewalks & plaza decks around the open-cut ramp (leaving x = -384..-282, z = cutZ0..cutZ1 open!)
  auto deckSlab = [&](float ax0, float ax1, float az0, float az1, float bot) {
    m.st = walk;
    m.quad({ax0, CURB, az1}, {ax1, CURB, az1}, {ax1, CURB, az0}, {ax0, CURB, az0});
    m.st = stone;
    m.bbox({ax0, bot, az0}, {ax1, CURB, az1}, 8);
    if (nr) solidBox({ax0, bot, az0}, {ax1, CURB, az1}, SF_CONCRETE);
  };
  deckSlab(x0, x1, z0, cutZ0, -.25f);
  deckSlab(x0, x1, cutZ1, z1, -.25f);
  // West cap over the buried portal mouth (bottom stays above portal ceiling y = -0.94!)
  deckSlab(x0, TUN_PORTAL_E, cutZ0, cutZ1, -.40f);
  // East level plaza asphalt linking 11th Ave (x1 = -272) smoothly to ramp top (TUN_E0 = -282)
  m.st = road;
  m.quad({TUN_E0 - .2f, .006f, cutZ1}, {x1 + .2f, .006f, cutZ1}, {x1 + .2f, .006f, cutZ0}, {TUN_E0 - .2f, .006f, cutZ0});
  if (nr) solidBox({TUN_E0 - .2f, -1.2f, cutZ0}, {x1, .006f, cutZ1}, SF_ASPHALT);

  // Open-cut descending twin-bore ramp (x = TUN_PORTAL_E .. TUN_E0 = -384 .. -282)
  const float step = nr ? 6.f : 17.f;
  for (float xa = TUN_PORTAL_E; xa < TUN_E0 - .01f; xa += step) {
    const float xb = std::min(TUN_E0, xa + step);
    const float ya = tunnelY(xa), yb = tunnelY(xb);
    const float hw = 10.2f;
    m.st = road;
    m.quad({xa, ya, z + hw}, {xb, yb, z + hw}, {xb, yb, z - hw}, {xa, ya, z - hw});
    if (nr) slope({xa, ya, z}, {xb, yb, z}, hw, 2.2f, 0.f, SF_ASPHALT);

    // Granite retaining side walls rising to CURB + 1.05m parapet
    const float top = CURB + 1.05f;
    for (float s : {-1.f, 1.f}) {
      const float wz = z + s * hw, oz = z + s * (hw + .55f);
      m.st = stone;
      if (s < 0) {
        m.quad({xa, ya, wz}, {xb, yb, wz}, {xb, top, wz}, {xa, top, wz});
        m.quad({xa, top, wz}, {xb, top, wz}, {xb, top, oz}, {xa, top, oz});
        m.quad({xb, CURB, oz}, {xa, CURB, oz}, {xa, top, oz}, {xb, top, oz});
      } else {
        m.quad({xb, yb, wz}, {xa, ya, wz}, {xa, top, wz}, {xb, top, wz});
        m.quad({xa, top, oz}, {xb, top, oz}, {xb, top, wz}, {xa, top, wz});
        m.quad({xa, CURB, oz}, {xb, CURB, oz}, {xb, top, oz}, {xa, top, oz});
      }
      if (nr) {
        slope({xa, top, (wz + oz) * .5f}, {xb, top, (wz + oz) * .5f}, .32f, top - std::min(ya, yb) + 1.f, 0.f, SF_CONCRETE);
        rail({{xa, top + .01f, wz}, {xb, top + .01f, wz}}, SF_CONCRETE, "Tunnel Wall");
      }
    }
    // Center concrete divider island between westbound (north) and eastbound (south) bores
    if (xb < TUN_E0 - 8.f) {
      const float mh = 1.05f * smooth(TUN_E0 - 8.f, TUN_E0 - 20.f, (xa + xb) * .5f);
      m.st = S(0x888378, M_STONE, .85f, 0, .8f);
      m.quad({xa, ya + mh, z + .98f}, {xb, yb + mh, z + .98f}, {xb, yb + mh, z - .98f}, {xa, ya + mh, z - .98f});
      m.quad({xb, yb, z - .98f}, {xa, ya, z - .98f}, {xa, ya + mh, z - .98f}, {xb, yb + mh, z - .98f});
      m.quad({xa, ya, z + .98f}, {xb, yb, z + .98f}, {xb, yb + mh, z + .98f}, {xa, ya + mh, z + .98f});
      if (nr && mh > .25f) slope({xa, ya, z}, {xb, yb, z}, .98f, .6f, mh, SF_CONCRETE, true);
    }
    // Lane markings on descending ramp
    if (nr) {
      if (xb > TUN_E0 - 10.f) {
        m.st = yellow;
        m.quad({xa, ya + .018f, z + .16f}, {xb, yb + .018f, z + .16f}, {xb, yb + .018f, z - .16f}, {xa, ya + .018f, z - .16f});
      }
      if (((int)floorf(xa / 6.f) & 1) == 0) {
        m.st = white;
        for (float dz : {-5.5f, 5.5f})
          m.quad({xa, ya + .018f, z + dz + .09f}, {xb, yb + .018f, z + dz + .09f}, {xb, yb + .018f, z + dz - .09f}, {xa, ya + .018f, z + dz - .09f});
      }
    }
  }

  // Twin Concrete Portal Headwall & Limestone Lintel at x = TUN_PORTAL_E (-384)
  const float px = TUN_PORTAL_E, py = tunnelY(px);
  extBox({px - 18.f, py + TUN_H, z - 12.f}, {px + .8f, 6.4f, z + 12.f}, stone, SF_CONCRETE, nr);
  for (float dz : {-11.f, 0.f, 11.f}) extBox({px - 1.5f, py - .4f, z + dz - 1.0f}, {px + 1.0f, 6.4f, z + dz + 1.0f}, stone, SF_CONCRETE, nr);
  // Giant green overhead guide sign facing Manhattan drivers entering westbound (clear of center pier at px + 1.0)!
  sign({px + 1.08f, 2.35f, z + 8.2f}, {0, 0, -16.4f}, {0, 3.4f, 0}, lm_tunnel_guide, .24f);

  // Classic 2002 Toll / Inspection Gantry Canopy straddling the ramp at x = -302 (plenty of clearance!)
  const float gx = -302.f, gy = tunnelY(gx);
  extBox({gx - 3.6f, gy + 5.6f, z - 12.f}, {gx + 3.6f, gy + 7.2f, z + 12.f}, S(0xc6bfb0, M_STONE, .82f, 0, .8f), SF_CONCRETE, nr);
  for (float s : {-1.f, 1.f}) extBox({gx - 1.2f, CURB, z + s * 11.4f - .6f}, {gx + 1.2f, gy + 5.6f, z + s * 11.4f + .6f}, stone, SF_CONCRETE, nr);
  // Central toll booth pod on the median divider (clear of both twin roadways!)
  extBox({gx - 2.6f, gy, z - .95f}, {gx + 2.6f, gy + 3.4f, z + .95f}, S(0x3a4854, M_METAL, .48f), SF_METAL, nr);
  sign({gx + 3.65f, gy + 5.75f, z + 5.4f}, {0, 0, -10.8f}, {0, 1.3f, 0}, lm_tunnel_toll, .22f);
  sign({gx - 3.65f, gy + 5.75f, z - 6.8f}, {0, 0, 13.6f}, {0, 1.5f, 0}, lm_tunnel_east, .24f);

  // Iconic Brick Exhaust Ventilation Towers flanking the west end of the block (x = -418..-396)
  for (float s : {-1.f, 1.f}) {
    const float tz = z + s * 17.5f;
    extFacadeBox(x0 + 9.f, x0 + 29.f, tz - 5.2f, tz + 5.2f, y, 26.f, 0x823f32, M_BRICK, 0, 0xb7ab98, b.id + (s > 0), nr, 2.5f);
    if (nr) {
      m.st = steel;
      for (int j = 0; j < 8; ++j) {
        m.box({x0 + 29.15f, 15.f + j * 1.15f, tz}, {.23f, .38f, 3.8f});
        m.box({x0 + 19.f, 15.f + j * 1.15f, tz + s * 5.36f}, {7.2f, .38f, .24f});
      }
      // Red aviation warning beacons on vent tower crowns
      m.st = S(0xff3824, M_GLOW, .35f, .85f);
      m.ball({x0 + 19.f, 27.1f, tz}, {.35f, .35f, .35f}, 8, 6);
    }
  }

  // Tunnel Control & Maintenance Annex on the north plaza apron (clear of the ramp!)
  extFacadeBox(-366.f, -334.f, z0 + 6.f, cutZ0 - 2.f, y, 6.8f, 0x9b8064, M_FACADE, 0, 0xa89d8d, b.id + 7, nr, 1.2f);
  indHighMastLight({-356.f, y, cutZ1 + 9.f}, 16.f, nr);
  if (nr) {
    // Perimeter streetlamps along 34th & 33rd Streets + ramp sodium lamps
    for (float lx : {-404.f, -366.f, -328.f, -292.f}) {
      prop(PR_LAMP, {lx, 0, z0 + .7f}, -PI / 2);
      prop(PR_LAMP, {lx, 0, z1 - .7f}, PI / 2);
    }
    for (float s : {-1.f, 1.f}) {
      prop(PR_CRASHBARREL, {TUN_E0 - 7.f, 0.f, z + s * 10.7f});
      // Portal approach warm lights (underground lights stay lit 24/7!)
      for (float lx : {-372.f, -342.f, -312.f}) {
        const float ly = tunnelY(lx);
        extWarmLight({lx, ly + 4.8f, z + s * 5.5f}, 19.f, {1.45f, 1.05f, .58f});
      }
    }
    extWarmLight({gx, gy + 5.1f, z - 5.5f}, 16.f);
    extWarmLight({gx, gy + 5.1f, z + 5.5f}, 16.f);
  }
}
