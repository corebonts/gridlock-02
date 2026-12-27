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
  const float cutZ0 = z - (TUN_HW + .65f), cutZ1 = z + (TUN_HW + .65f);  // 1013.5 .. 1041.5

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
  // West cap over the buried portal mouth (bottom stays above portal ceiling y = -0.635!)
  deckSlab(x0, TUN_PORTAL_E, cutZ0, cutZ1, -.35f);
  // East level plaza asphalt linking 11th Ave (x1 = -272) smoothly to ramp top (TUN_E0 = -282)
  m.st = road;
  m.quad({TUN_E0 - .2f, .006f, cutZ1}, {x1 + .2f, .006f, cutZ1}, {x1 + .2f, .006f, cutZ0}, {TUN_E0 - .2f, .006f, cutZ0});
  if (nr) solidBox({TUN_E0 - .2f, -1.2f, cutZ0}, {x1, .006f, cutZ1}, SF_ASPHALT);

  // Open-cut descending twin-bore ramp (x = TUN_PORTAL_E .. TUN_E0 = -384 .. -282)
  const float step = nr ? 6.f : 17.f;
  const float hw = TUN_HW + .15f;  // 13.50 m half-width
  for (float xa = TUN_PORTAL_E; xa < TUN_E0 - .01f; xa += step) {
    const float xb = std::min(TUN_E0, xa + step);
    const float ya = tunnelY(xa), yb = tunnelY(xb);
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
      m.quad({xa, ya + mh, z + TUN_DIV_HW}, {xb, yb + mh, z + TUN_DIV_HW}, {xb, yb + mh, z - TUN_DIV_HW}, {xa, ya + mh, z - TUN_DIV_HW});
      m.quad({xb, yb, z - TUN_DIV_HW}, {xa, ya, z - TUN_DIV_HW}, {xa, ya + mh, z - TUN_DIV_HW}, {xb, yb + mh, z - TUN_DIV_HW});
      m.quad({xa, ya, z + TUN_DIV_HW}, {xb, yb, z + TUN_DIV_HW}, {xb, yb + mh, z + TUN_DIV_HW}, {xa, ya + mh, z + TUN_DIV_HW});
      if (nr && mh > .25f) slope({xa, ya, z}, {xb, yb, z}, TUN_DIV_HW, .6f, mh, SF_CONCRETE, true);
    }
    // Lane markings on descending ramp
    if (nr) {
      if (xb > TUN_E0 - 10.f) {
        m.st = yellow;
        m.quad({xa, ya + .018f, z + .16f}, {xb, yb + .018f, z + .16f}, {xb, yb + .018f, z - .16f}, {xa, ya + .018f, z - .16f});
      }
      if (((int)floorf(xa / 6.f) & 1) == 0) {
        m.st = white;
        for (float dz : {-TUN_BORE_OFF, TUN_BORE_OFF})
          m.quad({xa, ya + .018f, z + dz + .09f}, {xb, yb + .018f, z + dz + .09f}, {xb, yb + .018f, z + dz - .09f}, {xa, ya + .018f, z + dz - .09f});
      }
    }
  }

  // Twin Concrete Portal Headwall & Limestone Lintel at x = TUN_PORTAL_E (-384)
  const float px = TUN_PORTAL_E, py = tunnelY(px);
  extBox({px - 18.f, py + TUN_H, z - 15.2f}, {px + .8f, 6.8f, z + 15.2f}, stone, SF_CONCRETE, nr);
  for (float dz : {-14.3f, 0.f, 14.3f})
    extBox({px - 1.5f, py - .4f, z + dz - TUN_DIV_HW}, {px + 1.0f, 6.8f, z + dz + TUN_DIV_HW}, stone, SF_CONCRETE, nr);
  // Giant green overhead guide sign facing Manhattan drivers entering westbound (clear of center pier at px + 1.0)!
  sign({px + 1.08f, 2.45f, z + 10.2f}, {0, 0, -20.4f}, {0, 3.8f, 0}, lm_tunnel_guide, .24f);

  // Classic 2002 Toll / Inspection Gantry Canopy straddling the ramp at x = -302 (plenty of clearance!)
  const float gx = -302.f, gy = tunnelY(gx);
  extBox({gx - 3.6f, gy + 5.8f, z - 15.2f}, {gx + 3.6f, gy + 7.4f, z + 15.2f}, S(0xc6bfb0, M_STONE, .82f, 0, .8f), SF_CONCRETE, nr);
  for (float s : {-1.f, 1.f}) extBox({gx - 1.2f, CURB, z + s * 14.6f - .6f}, {gx + 1.2f, gy + 5.8f, z + s * 14.6f + .6f}, stone, SF_CONCRETE, nr);
  // Central toll booth pod on the median divider (clear of both twin roadways!)
  extBox({gx - 2.6f, gy, z - TUN_DIV_HW}, {gx + 2.6f, gy + 3.4f, z + TUN_DIV_HW}, S(0x3a4854, M_METAL, .48f), SF_METAL, nr);
  sign({gx + 3.65f, gy + 5.95f, z + 6.4f}, {0, 0, -12.8f}, {0, 1.35f, 0}, lm_tunnel_toll, .22f);
  sign({gx - 3.65f, gy + 5.95f, z - 7.8f}, {0, 0, 15.6f}, {0, 1.55f, 0}, lm_tunnel_east, .24f);

  // Iconic Brick Exhaust Ventilation Towers flanking the west end of the block (x = -418..-396)
  for (float s : {-1.f, 1.f}) {
    const float tz = z + s * 22.0f;  // 1005.5 & 1049.5 (+/- 5.0 -> strictly inside [997, 1058]!)
    extFacadeBox(x0 + 9.f, x0 + 29.f, tz - 5.0f, tz + 5.0f, y, 26.f, 0x823f32, M_BRICK, 0, 0xb7ab98, b.id + (s > 0), nr, 2.5f);
    if (nr) {
      m.st = steel;
      for (int j = 0; j < 8; ++j) {
        m.box({x0 + 29.15f, 15.f + j * 1.15f, tz}, {.23f, .38f, 3.6f});
        m.box({x0 + 19.f, 15.f + j * 1.15f, tz + s * 5.16f}, {7.2f, .38f, .24f});
      }
      // Red aviation warning beacons on vent tower crowns
      m.st = S(0xff3824, M_GLOW, .35f, .85f);
      m.ball({x0 + 19.f, 27.1f, tz}, {.35f, .35f, .35f}, 8, 6);
    }
  }

  // Tunnel Control & Maintenance Annex on the north plaza apron (clear of the ramp!)
  extFacadeBox(-366.f, -334.f, z0 + 4.5f, cutZ0 - 1.8f, y, 6.8f, 0x9b8064, M_FACADE, 0, 0xa89d8d, b.id + 7, nr, 1.2f);
  indHighMastLight({-356.f, y, cutZ1 + 8.5f}, 16.f, nr);
  if (nr) {
    // Perimeter streetlamps along 34th & 33rd Streets + ramp sodium lamps
    for (float lx : {-404.f, -366.f, -328.f, -292.f}) {
      prop(PR_LAMP, {lx, 0, z0 + .7f}, -PI / 2);
      prop(PR_LAMP, {lx, 0, z1 - .7f}, PI / 2);
    }
    for (float s : {-1.f, 1.f}) {
      prop(PR_CRASHBARREL, {TUN_E0 - 7.f, 0.f, z + s * (hw + .5f)});
      // Portal approach warm lights (underground lights stay lit 24/7!)
      for (float lx : {-372.f, -342.f, -312.f}) {
        const float ly = tunnelY(lx);
        extWarmLight({lx, ly + 5.4f, z + s * TUN_BORE_OFF}, 22.f, {1.45f, 1.05f, .58f});
      }
    }
    extWarmLight({gx, gy + 5.3f, z - TUN_BORE_OFF}, 18.f);
    extWarmLight({gx, gy + 5.3f, z + TUN_BORE_OFF}, 18.f);
  }
}
