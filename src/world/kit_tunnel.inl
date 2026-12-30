// ============================================================================
//  PALISADE UNDER-RIVER TUNNEL, MAINTENANCE COMPLEX & UNDERGROUND SKATE PARK
//  Included inside gridlock_kit_impl::Kit (world_kit.cpp).
//  Do NOT add non-static data members to Kit; atlas UVs must be inline static.
// ============================================================================

inline static vec4 tTunStateNY, tTunStateNJ, tTunSpeed, tTunMaint, tTunCaisson, tTunNjPortal, tTunExitNJ, tTunWarn;

void paintTunnel() {
  auto &A = gAtlas;
  tTunStateNY = A.add(384, 96, [](Paint &p) {
    p.all(0x164c3c);
    p.frame(0xf0ece0, 4, 3);
    p.text("NEW YORK", F_IMPACT, 48, 192, 60, 0xffffff, 340);
    p.text("MANHATTAN   *   33RD ST", F_COND, 20, 192, 22, 0xf2d27a, 340);
  });
  tTunStateNJ = A.add(384, 96, [](Paint &p) {
    p.all(0x1b3f66);
    p.frame(0xf0ece0, 4, 3);
    p.text("NEW JERSEY", F_IMPACT, 48, 192, 60, 0xffffff, 340);
    p.text("PALISADE PORT   *   RIVER RD", F_COND, 20, 192, 22, 0xf4c85a, 340);
  });
  tTunSpeed = A.add(256, 128, [](Paint &p) {
    p.all(0xedeae0);
    p.frame(0x1c1c1e, 5, 4);
    p.text("SPEED LIMIT 35", F_IMPACT, 34, 128, 86, 0x18181a, 228);
    p.text("STAY IN LANE", F_COND, 28, 128, 36, 0x18181a, 220);
  });
  tTunMaint = A.add(384, 112, [](Paint &p) {
    p.all(0xd99b1e);
    p.frame(0x1a1a1c, 5, 4);
    for (int i = 0; i < 12; ++i) p.poly(0x1a1a1c, {{i * 34.f, 0}, {i * 34.f + 16.f, 0}, {i * 34.f + 26.f, 16}, {i * 34.f + 10.f, 16}});
    p.text("MAINTENANCE BAY 4", F_IMPACT, 38, 192, 74, 0x18181a, 352);
    p.text("SUMP PUMPS  *  AUTHORIZED ONLY", F_COND, 20, 192, 34, 0x18181a, 348);
  });
  tTunCaisson = A.add(512, 128, [](Paint &p) {
    p.all(0x282724);
    p.frame(0xd67d24, 4, 3);
    p.text("THE CAISSON", F_MARK, 66, 256, 80, 0xf4b63c, 470, 0, 0x141210, 5);
    p.text("SUB-HUDSON DIY  *  EST. 2002", F_COND, 24, 256, 26, 0xded8c8, 440);
  });
  tTunNjPortal = A.add(512, 112, [](Paint &p) {
    p.all(0x164c3c);
    p.frame(0xf0ece0, 4, 4);
    p.text("PALISADE TUNNEL", F_COND, 48, 256, 74, 0xffffff, 470);
    p.text("MANHATTAN   *   33RD ST   *   LANTERN MARKET", F_HELV, 20, 256, 28, 0xf2eee2, 476);
  });
  tTunExitNJ = A.add(448, 112, [](Paint &p) {
    p.all(0x164c3c);
    p.frame(0xf0ece0, 4, 3);
    p.text("NEW JERSEY PORT", F_COND, 42, 224, 74, 0xffffff, 410);
    p.text("RIVER RD  *  REFINERY  *  FOUNDRY BLVD", F_HELV, 18, 224, 28, 0xf2d27a, 416);
  });
  tTunWarn = A.add(320, 96, [](Paint &p) {
    p.all(0xd88820);
    p.frame(0x1c1c1e, 4, 3);
    p.text("EMERGENCY PULL-OFF", F_IMPACT, 32, 160, 60, 0x18181a, 290);
    p.text("CROSS PASSAGE AHEAD", F_COND, 20, 160, 24, 0x18181a, 280);
  });
}

// Helper: emit a warm subterranean tunnel light (always active 24/7 on TK_TUNNEL tiles).
void tunLight(vec3 p, float radius = 22.f, vec3 col = {1.55f, 1.12f, 0.62f}) {
  lights.push_back({p, col, radius, {0, 0, 0}, 0});
}

// Helper: axis-aligned box with outward faces + optional collision solid.
void tunWall(vec3 lo, vec3 hi, Finish f, int surf, bool fine, int skip = 0) {
  MB m = mb();
  m.st = f;
  m.bbox(lo, hi, skip);
  if (fine && surf >= 0) solidBox(lo, hi, surf);
}

// Helper: central divider structural piers aligned to an exact 8 m grid from TUN_PORTAL_W (-1212).
// Each pier is 16 m solid concrete separated by a LONG 40 m open divider span with a low curb + destructible barriers!
static inline bool tunDivPier(int k) {
  if (k < 3 || k >= 100) return true;          // 24m/28m solid portal throat walls at both ends
  return (((k + 2) % 7) + 7) % 7 < 2;          // 2 solid segments (16m) + 5 open segments (40m)!
}

// Helper: maintenance bay entrance cutout on the north bore outer wall (exact 8 m grid segments k = 51..53 => x = -804..-780).
static inline bool tunMaintSeg(int k) { return k >= 51 && k <= 53; }

// Builds one streaming slice [x0, x1] of the twin-bore Palisade Tunnel + NJ Portal Quay & Open-Cut Ramp.
void tunnelSlice(float x0, float x1, bool fine) {
  MB m = mb();
  const Finish road = S(0x3a3b3e, M_ASPHALT, .88f);
  const Finish tile = S(0xd2cec0, M_STONE, .58f, 0, .4f);
  const Finish dado = S(0x5d5a53, M_STONE, .86f, 0, .7f);
  const Finish stripe = S(0x1f524a, M_PAINT, .55f);
  const Finish hazard = S(0xd89624, M_PAINT, .62f);
  const Finish ceilF = S(0x3a3d40, M_STONE, .92f, 0, .8f);
  const Finish catF = S(0x888378, M_STONE, .85f, 0, .8f);
  const Finish iron = S(0x282c2f, M_METAL, .52f, 0, .5f);
  const Finish lampF = S(0xffc978, M_GLOW, .35f, .85f);
  const Finish white = S(0xdcdad0, M_PAINT, .70f);
  const Finish yellow = S(0xe2a824, M_PAINT, .72f);

  // ---- 1. Enclosed Twin-Bore Under-River Section (TUN_PORTAL_W .. TUN_PORTAL_E) ----
  const float bx0 = std::max(x0, TUN_PORTAL_W), bx1 = std::min(x1, TUN_PORTAL_E);
  if (bx1 > bx0 + .05f) {
    const int k0 = (int)floorf((bx0 - TUN_PORTAL_W) / 8.f);
    const int k1 = (int)ceilf((bx1 - TUN_PORTAL_W) / 8.f);
    for (int k = k0; k < k1; ++k) {
      const float gx0 = TUN_PORTAL_W + k * 8.f;
      const float gx1 = gx0 + 8.f;
      const float xa = std::max(bx0, gx0);
      const float xb = std::min(bx1, gx1);
      if (xb <= xa + .01f) continue;
      const float xm = (xa + xb) * .5f;
      const float ya = tunnelY(xa), yb = tunnelY(xb), ym = (ya + yb) * .5f;
      const float ca = ya + TUN_H, cb = yb + TUN_H;
      const bool pier = tunDivPier(k);
      const bool maint = tunMaintSeg(k);
      const bool ownWest = xa <= gx0 + .01f;
      const bool ownEast = xb >= gx1 - .01f;

      // Floor + ceiling across both widened bores
      for (int b = 0; b < 2; ++b) {
        const float zc = TUN_Z + (b ? TUN_BORE_OFF : -TUN_BORE_OFF);
        const float zn = zc - TUN_BORE_HW, zs = zc + TUN_BORE_HW;
        // Roadway asphalt
        m.st = road;
        m.quad({xa, ya, zs}, {xb, yb, zs}, {xb, yb, zn}, {xa, ya, zn});
        if (fine) slope({xa, ya, zc}, {xb, yb, zc}, TUN_BORE_HW + .2f, 2.2f, 0.f, SF_ASPHALT);

        // Ceiling soffit (facing -y into bore) + protective roof slab solid
        m.st = ceilF;
        m.quad({xa, ca, zn}, {xb, cb, zn}, {xb, cb, zs}, {xa, ca, zs});
        // Dark roof cap above (seen only if anything ever approaches from riverbed)
        m.quad({xa, ca + .85f, zs}, {xb, cb + .85f, zs}, {xb, cb + .85f, zn}, {xa, ca + .85f, zn});
        if (fine) slope({xa, ca + .85f, zc}, {xb, cb + .85f, zc}, TUN_BORE_HW + 1.2f, .85f, 0.f, SF_CONCRETE);

        // Side concrete maintenance catwalks/curbs (grindable!) — only against solid walls/piers
        for (float s : {-1.f, 1.f}) {
          if (b == 0 && s < 0 && maint) continue;                           // open into Maintenance Bay 4
          if (((b == 0 && s > 0) || (b == 1 && s < 0)) && !pier) continue;  // open 40m divider span
          const float w = .65f, h = .34f;
          const float za = s < 0 ? zn : zs - w, zb = s < 0 ? zn + w : zs;
          m.st = catF;
          m.quad({xa, ya + h, zb}, {xb, yb + h, zb}, {xb, yb + h, za}, {xa, ya + h, za});
          if (s < 0)
            m.quad({xa, ya, zb}, {xb, yb, zb}, {xb, yb + h, zb}, {xa, ya + h, zb});
          else
            m.quad({xb, yb, za}, {xa, ya, za}, {xa, ya + h, za}, {xb, yb + h, za});
          // Cap the ends of the catwalk wherever it stops at an opening!
          const bool capW = ownWest && (((b == 0 && s < 0) && tunMaintSeg(k - 1)) || (((b == 0 && s > 0) || (b == 1 && s < 0)) && !tunDivPier(k - 1)));
          const bool capE = ownEast && (((b == 0 && s < 0) && tunMaintSeg(k + 1)) || (((b == 0 && s > 0) || (b == 1 && s < 0)) && !tunDivPier(k + 1)));
          if (capW) m.quad({xa, ya, za}, {xa, ya, zb}, {xa, ya + h, zb}, {xa, ya + h, za});
          if (capE) m.quad({xb, yb, zb}, {xb, yb, za}, {xb, yb + h, za}, {xb, yb + h, zb});
          if (fine) {
            slope({xa, ya, (za + zb) * .5f}, {xb, yb, (za + zb) * .5f}, w * .5f, .5f, h, SF_CONCRETE, true);
            const float rz = s < 0 ? zb : za;
            rail({{xa, ya + h + .01f, rz}, {xb, yb + h + .01f, rz}}, SF_CONCRETE, "Tunnel Catwalk");
          }
        }

        // Lane markings (dashed center white + edge yellow)
        if (fine) {
          if ((k & 1) == 0 && xb - xa > 3.f) {
            m.st = white;
            const float lx0 = xa + 1.4f, lx1 = xb - 1.4f;
            const float ly0 = tunnelY(lx0) + .014f, ly1 = tunnelY(lx1) + .014f;
            m.quad({lx0, ly0, zc + .09f}, {lx1, ly1, zc + .09f}, {lx1, ly1, zc - .09f}, {lx0, ly0, zc - .09f});
          }
          m.st = yellow;
          for (float ez : {zn + .95f, zs - .95f})
            m.quad({xa, ya + .014f, ez + .07f}, {xb, yb + .014f, ez + .07f}, {xb, yb + .014f, ez - .07f}, {xa, ya + .014f, ez - .07f});

          // Ceiling ventilation louvre duct + sodium luminaire housing
          m.st = iron;
          m.box({xm, (ca + cb) * .5f - .08f, zc}, {(xb - xa) * .48f, .08f, 1.65f});
          m.st = lampF;
          for (float lz : {zc - 3.2f, zc + 3.2f}) m.box({xm, (ca + cb) * .5f - .10f, lz}, {1.6f, .07f, .18f});
        }
      }

      // Outer tunnel walls (north at TUN_Z - TUN_HW, south at TUN_Z + TUN_HW)
      auto tiledWall = [&](float zw, bool faceSouth, bool hasSolid) {
        const float yDado = 1.40f, yStr0 = 3.35f, yStr1 = 3.78f;
        auto band = [&](float h0, float h1, Finish f) {
          m.st = f;
          if (faceSouth)
            m.quad({xa, ya + h0, zw}, {xb, yb + h0, zw}, {xb, yb + h1, zw}, {xa, ya + h1, zw});
          else
            m.quad({xb, yb + h0, zw}, {xa, ya + h0, zw}, {xa, ya + h1, zw}, {xb, yb + h1, zw});
        };
        band(0.f, yDado, dado);
        band(yDado, yStr0, tile);
        band(yStr0, yStr1, stripe);
        band(yStr1, TUN_H, tile);
        if (fine && hasSolid) {
          const float cz = zw + (faceSouth ? -.65f : .65f);
          slope({xa, ya + TUN_H + .6f, cz}, {xb, yb + TUN_H + .6f, cz}, .65f, TUN_H + 1.4f, 0.f, SF_CONCRETE);
        }
      };

      // Properly wound vertical end-cap faces (-x west or +x east) so NO wall opening is ever hollow or see-through!
      auto tiledCap = [&](float xc, float yc, float z0, float z1, bool faceEast) {
        const float yDado = 1.40f, yStr0 = 3.35f, yStr1 = 3.78f;
        auto band = [&](float h0, float h1, Finish f) {
          m.st = f;
          if (faceEast)
            m.quad({xc, yc + h0, z1}, {xc, yc + h0, z0}, {xc, yc + h1, z0}, {xc, yc + h1, z1});
          else
            m.quad({xc, yc + h0, z0}, {xc, yc + h0, z1}, {xc, yc + h1, z1}, {xc, yc + h1, z0});
        };
        band(0.f, yDado, hazard);
        band(yDado, yStr0, tile);
        band(yStr0, yStr1, stripe);
        band(yStr1, TUN_H, tile);
      };

      const float zOuterN = TUN_Z - TUN_HW, zOuterS = TUN_Z + TUN_HW;
      if (!maint) {
        tiledWall(zOuterN, true, true);
        // Solid jamb end-caps framing the Maintenance Bay 4 opening at x = -804 (+x face) and x = -780 (-x face)
        if (ownEast && tunMaintSeg(k + 1)) tiledCap(xb, yb, zOuterN - 1.2f, zOuterN, true);
        if (ownWest && tunMaintSeg(k - 1)) tiledCap(xa, ya, zOuterN - 1.2f, zOuterN, false);
      }
      tiledWall(zOuterS, false, true);

      // Central divider: 16m closed structural piers OR 40m LONG open crossover spans with low curb & destructible barriers!
      const float zDivN = TUN_Z - TUN_DIV_HW, zDivS = TUN_Z + TUN_DIV_HW;
      if (pier) {
        tiledWall(zDivN, false, false);
        tiledWall(zDivS, true, false);
        // Watertight closed -x / +x pier noses with outward normals facing into the open crossover spans!
        if (ownWest && !tunDivPier(k - 1)) tiledCap(xa, ya, zDivN, zDivS, false);
        if (ownEast && !tunDivPier(k + 1)) tiledCap(xb, yb, zDivN, zDivS, true);
        if (fine) slope({xa, ya + TUN_H + .6f, TUN_Z}, {xb, yb + TUN_H + .6f, TUN_Z}, TUN_DIV_HW + .02f, TUN_H + 1.4f, 0.f, SF_CONCRETE);
      } else {
        // Long open divider span linking North & South bores!
        m.st = road;
        m.quad({xa, ya, zDivS + .08f}, {xb, yb, zDivS + .08f}, {xb, yb, zDivN - .08f}, {xa, ya, zDivN - .08f});
        // Overhead structural concrete spine beam (top 0.9m of ceiling -> 5.7m clear height!)
        const float beamH = TUN_H - .90f;
        m.st = ceilF;
        m.quad({xa, ya + beamH, zDivN - .05f}, {xb, yb + beamH, zDivN - .05f}, {xb, yb + beamH, zDivS + .05f}, {xa, ya + beamH, zDivS + .05f});
        m.st = hazard;
        m.quad({xb, yb + beamH, zDivN}, {xa, ya + beamH, zDivN}, {xa, ya + TUN_H, zDivN}, {xb, yb + TUN_H, zDivN});
        m.quad({xa, ya + beamH, zDivS}, {xb, yb + beamH, zDivS}, {xb, yb + TUN_H, zDivS}, {xa, ya + TUN_H, zDivS});

        // Low drive-over & grindable center separator curb (0.80m wide, 0.16m tall, properly closed!)
        const float ch = .16f, cz0 = TUN_Z - .40f, cz1 = TUN_Z + .40f;
        m.st = catF;
        m.quad({xa, ya + ch, cz1}, {xb, yb + ch, cz1}, {xb, yb + ch, cz0}, {xa, ya + ch, cz0});
        m.quad({xb, yb, cz0}, {xa, ya, cz0}, {xa, ya + ch, cz0}, {xb, yb + ch, cz0});
        m.quad({xa, ya, cz1}, {xb, yb, cz1}, {xb, yb + ch, cz1}, {xa, ya + ch, cz1});
        if (fine) {
          slope({xa, ya, TUN_Z}, {xb, yb, TUN_Z}, TUN_DIV_HW + .15f, 2.2f, 0.f, SF_ASPHALT);
          slope({xa, ya + TUN_H + .6f, TUN_Z}, {xb, yb + TUN_H + .6f, TUN_Z}, TUN_DIV_HW + .02f, .90f + .6f, 0.f, SF_CONCRETE);
          slope({xa, ya, TUN_Z}, {xb, yb, TUN_Z}, .40f, .4f, .15f, SF_CONCRETE, true);
          rail({{xa, ya + ch + .01f, cz0}, {xb, yb + ch + .01f, cz0}}, SF_CONCRETE, "Tunnel Divider Curb");
          rail({{xa, ya + ch + .01f, cz1}, {xb, yb + ch + .01f, cz1}}, SF_CONCRETE, "Tunnel Divider Curb");

          // Destructible separator props along the 40m open span (cars smash straight through them!)
          const int slot = (((k + 2) % 7) + 7) % 7;  // 2..6 across the 5 open segments
          const float px = gx0 + 4.0f;
          if (px > xa + .4f && px < xb - .4f) {
            const float py = tunnelY(px) + ch;
            if (slot == 2) {
              if (gx0 + 1.4f > xa && gx0 + 1.4f < xb) prop(PR_CRASHBARREL, {gx0 + 1.4f, tunnelY(gx0 + 1.4f) + ch, TUN_Z});
              prop(PR_ORANGE_BARRIER, {px + 1.2f, tunnelY(px + 1.2f) + ch, TUN_Z}, 0.f);
            } else if (slot == 3) {
              prop(PR_BOLLARD, {px - 1.5f, tunnelY(px - 1.5f) + ch, TUN_Z});
              prop(PR_ORANGE_BARRIER, {px + 1.8f, tunnelY(px + 1.8f) + ch, TUN_Z}, 0.f);
            } else if (slot == 4) {
              // Wide open center crossover gap with light knockable cones!
              prop(PR_CONE, {px - 2.2f, tunnelY(px - 2.2f) + ch, TUN_Z});
              prop(PR_CONE, {px + 2.2f, tunnelY(px + 2.2f) + ch, TUN_Z});
            } else if (slot == 5) {
              prop(PR_ORANGE_BARRIER, {px - 1.8f, tunnelY(px - 1.8f) + ch, TUN_Z}, 0.f);
              prop(PR_BOLLARD, {px + 1.5f, tunnelY(px + 1.5f) + ch, TUN_Z});
            } else if (slot == 6) {
              prop(PR_ORANGE_BARRIER, {px - 1.2f, tunnelY(px - 1.2f) + ch, TUN_Z}, 0.f);
              if (gx1 - 1.4f > xa && gx1 - 1.4f < xb) prop(PR_CRASHBARREL, {gx1 - 1.4f, tunnelY(gx1 - 1.4f) + ch, TUN_Z});
            }
          }
        }
      }

      // Warm sodium tunnel lights spaced every 24m (keeps light count lean on Android)
      if (fine && ownWest) {
        if ((k % 3) == 0) {
          tunLight({xm, ym + 5.6f, TUN_Z - TUN_BORE_OFF}, 28.f, {1.55f, 1.12f, 0.60f});
          tunLight({xm, ym + 5.6f, TUN_Z + TUN_BORE_OFF}, 28.f, {1.55f, 1.12f, 0.60f});
        }
        // Periodic wall signs & emergency call boxes
        if ((k % 12) == 4 && !maint) {
          sign({xm - 1.1f, ym + 2.5f, zOuterN + .06f}, {2.2f, 0, 0}, {0, 1.1f, 0}, tTunSpeed, .22f);
          sign({xm + 1.1f, ym + 2.5f, zOuterS - .06f}, {-2.2f, 0, 0}, {0, 1.1f, 0}, tTunSpeed, .22f);
          // Orange emergency call cabinet on solid pier walls
          if (pier) {
            m.st = S(0xd6541e, M_METAL, .48f);
            m.box({xm, ym + 1.65f, zDivN - .12f}, {.34f, .52f, .12f});
            m.box({xm, ym + 1.65f, zDivS + .12f}, {.34f, .52f, .12f});
            m.st = S(0x46e68a, M_GLOW, .4f, .75f);
            m.box({xm, ym + 2.35f, zDivN - .08f}, {.14f, .14f, .08f});
            m.box({xm, ym + 2.35f, zDivS + .08f}, {.14f, .14f, .08f});
          }
        }
      }
    }

    // Halfway NY / NJ State Line arch & plaques (x = -874)
    if (fine && bx0 <= -874.f && bx1 >= -874.f) {
      const float sx = -874.f, sy = TUN_Y;
      m.st = S(0x204878, M_PAINT, .55f);
      for (float zc : {TUN_Z - TUN_BORE_OFF, TUN_Z + TUN_BORE_OFF}) {
        m.box({sx, sy + TUN_H - .22f, zc}, {.35f, .22f, 5.6f});
        sign({sx + .38f, sy + 4.85f, zc + 2.5f}, {0, 0, -5.0f}, {0, 1.2f, 0}, tTunStateNJ, .28f);
        sign({sx - .38f, sy + 4.85f, zc - 2.5f}, {0, 0, 5.0f}, {0, 1.2f, 0}, tTunStateNY, .28f);
      }
      // Wall state-line vertical band
      m.st = S(0xe2b228, M_PAINT, .6f);
      m.box({sx, sy + 3.3f, TUN_Z - TUN_HW + .05f}, {.22f, 3.3f, .06f});
      m.box({sx, sy + 3.3f, TUN_Z + TUN_HW - .05f}, {.22f, 3.3f, .06f});
    }

    // Emergency pull-off warning signs near Maintenance Bay 4 opening (x = -804..-780)
    if (fine && bx0 <= -776.f && bx1 >= -806.f) {
      const float zOuterN = TUN_Z - TUN_HW;
      sign({-775.f, TUN_Y + 3.5f, zOuterN + .06f}, {3.6f, 0, 0}, {0, 1.1f, 0}, tTunWarn, .25f);
      // Flashing amber work beacons flanking the Maintenance Bay 4 mouth
      m.st = S(0xffaa24, M_GLOW, .35f, .9f);
      m.ball({-780.2f, TUN_Y + 4.9f, zOuterN + .2f}, {.24f, .24f, .24f}, 8, 6);
      m.ball({-803.8f, TUN_Y + 4.9f, zOuterN + .2f}, {.24f, .24f, .24f}, 8, 6);
    }
  }

  // ---- 2. NJ Tunnel Quay Landfill, Ventilation House & Open-Cut Portal Ramp (-1296 .. -1150) ----
  if (x0 < TUN_NJ_X1 && x1 > TUN_W0 - 12.f) {
    const float Y = NJ_LOW;
    const Finish quayTop = S(0x5a5956, M_ASPHALT, .92f);
    const Finish stone = S(0x8c8578, M_STONE, .88f, 0, .75f);
    const Finish seawall = S(0x6b6154, M_STONE, .95f, 0, .6f);

    // NJ Tunnel Quay landfill slab (x = NJ_SHORE - 3 .. -1150, z = 1002..1054)
    const float qx0 = std::max(x0, NJ_SHORE - 3.f), qx1 = std::min(x1, TUN_NJ_X1);
    if (qx1 > qx0 + .05f) {
      // North quay deck (always solid, north of open-cut ramp)
      const float step = fine ? 8.f : 16.f;
      for (float xa = qx0; xa < qx1 - .01f; xa += step) {
        const float xb = std::min(qx1, xa + step);
        const float xm = (xa + xb) * .5f;
        const bool cut = xm < TUN_PORTAL_W;
        if (!cut) {
          // Over buried tunnel portal & vent building: full solid deck across 1002..1054
          m.st = quayTop;
          m.quad({xa, Y, TUN_NJ_Z1}, {xb, Y, TUN_NJ_Z1}, {xb, Y, TUN_NJ_Z0}, {xa, Y, TUN_NJ_Z0});
          if (fine) solidBox({xa, Y - 1.2f, TUN_NJ_Z0}, {xb, Y, TUN_NJ_Z1}, SF_CONCRETE);
        } else {
          // Flanking decks on either side of the open-cut ramp
          const float za = tunnelZ(xa), zb = tunnelZ(xb);
          const float hw = TUN_HW + .60f;  // 13.95 m
          m.st = quayTop;
          // North apron
          m.quad({xa, Y, za - hw}, {xb, Y, zb - hw}, {xb, Y, TUN_NJ_Z0}, {xa, Y, TUN_NJ_Z0});
          // South apron
          m.quad({xa, Y, TUN_NJ_Z1}, {xb, Y, TUN_NJ_Z1}, {xb, Y, zb + hw}, {xa, Y, za + hw});
          if (fine) {
            solidPoly({{xa, TUN_NJ_Z0}, {xb, TUN_NJ_Z0}, {xb, zb - hw}, {xa, za - hw}}, RIVERBED, Y, SF_CONCRETE);
            solidPoly({{xa, za + hw}, {xb, zb + hw}, {xb, TUN_NJ_Z1}, {xa, TUN_NJ_Z1}}, RIVERBED, Y, SF_CONCRETE);
          }
        }
        // North and south seawall bulkheads down to riverbed
        m.st = seawall;
        m.quad({xb, RIVERBED, TUN_NJ_Z0}, {xa, RIVERBED, TUN_NJ_Z0}, {xa, Y, TUN_NJ_Z0}, {xb, Y, TUN_NJ_Z0});
        m.quad({xa, RIVERBED, TUN_NJ_Z1}, {xb, RIVERBED, TUN_NJ_Z1}, {xb, Y, TUN_NJ_Z1}, {xa, Y, TUN_NJ_Z1});
        if (fine) {
          solidBox({xa, RIVERBED, TUN_NJ_Z0}, {xb, Y, TUN_NJ_Z0 + 1.2f}, SF_CONCRETE);
          solidBox({xa, RIVERBED, TUN_NJ_Z1 - 1.2f}, {xb, Y, TUN_NJ_Z1}, SF_CONCRETE);
        }
      }
      // East riverfront bulkhead face at x = TUN_NJ_X1 (-1150), notched above the submerged tunnel roof!
      if (qx1 >= TUN_NJ_X1 - .1f) {
        const float notch = TUN_HW + 1.2f;
        m.st = seawall;
        // North & south full-depth bulkhead wings + upper fascia above tunnel ceiling (-4.4..Y)
        m.quad({TUN_NJ_X1, RIVERBED, TUN_Z - notch}, {TUN_NJ_X1, RIVERBED, TUN_NJ_Z0}, {TUN_NJ_X1, Y, TUN_NJ_Z0}, {TUN_NJ_X1, Y, TUN_Z - notch});
        m.quad({TUN_NJ_X1, RIVERBED, TUN_NJ_Z1}, {TUN_NJ_X1, RIVERBED, TUN_Z + notch}, {TUN_NJ_X1, Y, TUN_Z + notch}, {TUN_NJ_X1, Y, TUN_NJ_Z1});
        m.quad({TUN_NJ_X1, -4.2f, TUN_Z + notch}, {TUN_NJ_X1, -4.2f, TUN_Z - notch}, {TUN_NJ_X1, Y, TUN_Z - notch}, {TUN_NJ_X1, Y, TUN_Z + notch});
        if (fine) {
          solidBox({TUN_NJ_X1 - 1.2f, RIVERBED, TUN_NJ_Z0}, {TUN_NJ_X1, Y, TUN_Z - notch}, SF_CONCRETE);
          solidBox({TUN_NJ_X1 - 1.2f, RIVERBED, TUN_Z + notch}, {TUN_NJ_X1, Y, TUN_NJ_Z1}, SF_CONCRETE);
          solidBox({TUN_NJ_X1 - 1.2f, -4.2f, TUN_Z - notch}, {TUN_NJ_X1, Y, TUN_Z + notch}, SF_CONCRETE);
          indQuayEdge({TUN_NJ_X1 - .8f, Y, TUN_NJ_Z0 + 1.f}, {TUN_NJ_X1 - .8f, Y, TUN_NJ_Z1 - 1.f}, Y, true, true);
          indHarborBeacon({TUN_NJ_X1 - 3.f, Y, TUN_NJ_Z1 - 3.f}, false, true);
        }
      }
    }

    // NJ Portal Headwall & Twin Brick Ventilation Towers (x = -1212..-1162)
    if (x0 <= -1162.f && x1 >= TUN_PORTAL_W) {
      const float px = TUN_PORTAL_W;
      // Portal headwall fascia & lintel rising from portal ceiling (+1.10) to Y + 5.2m
      tunWall({px, 1.10f, TUN_Z - 15.2f}, {px + 18.f, Y + 5.2f, TUN_Z + 15.2f}, stone, SF_CONCRETE, fine);
      // Center pier & outer portal cheeks
      for (float dz : {-14.3f, 0.f, 14.3f})
        tunWall({px - 1.2f, tunnelY(px) - .5f, TUN_Z + dz - TUN_DIV_HW}, {px + 2.f, Y + 5.2f, TUN_Z + dz + TUN_DIV_HW}, stone, SF_CONCRETE, fine);
      // Giant green highway guide sign facing NJ drivers entering eastbound into Manhattan (clear of center pier at px - 1.2)!
      sign({px - 1.28f, Y + 1.15f, TUN_Z - 10.2f}, {0, 0, 20.4f}, {0, 3.8f, 0}, tTunNjPortal, .24f);
      // Twin brick exhaust ventilation towers straddling the NJ quay (mirroring Manhattan's!)
      for (float s : {-1.f, 1.f}) {
        const float tz = TUN_Z + s * 22.0f;
        extFacadeBox(px + 6.f, px + 24.f, tz - 5.0f, tz + 5.0f, Y, Y + 24.f, 0x823f32, M_BRICK, 0, 0xb7ab98, 910 + (s > 0), fine, 3.f);
        if (fine) {
          m.st = iron;
          for (int j = 0; j < 7; ++j) {
            m.box({px + 5.85f, Y + 13.f + j * 1.15f, tz}, {.24f, .38f, 3.6f});
            m.box({px + 15.f, Y + 13.f + j * 1.15f, tz + s * 5.15f}, {7.2f, .38f, .24f});
          }
          // Glowing red aircraft warning beacons on vent tower roofs
          m.st = S(0xff3824, M_GLOW, .35f, .85f);
          m.ball({px + 15.f, Y + 25.0f, tz}, {.35f, .35f, .35f}, 8, 6);
        }
      }
      if (fine) {
        indHighMastLight({px + 44.f, Y, TUN_Z - 21.f}, 16.f, true);
        indHighMastLight({px + 44.f, Y, TUN_Z + 22.f}, 16.f, true);
      }
    }

    // NJ Open-Cut Approach Ramp (TUN_W0 - 6 .. TUN_PORTAL_W = -1296 .. -1212), smoothly curving z: 1018 -> 1027.5!
    const float rx0 = std::max(x0, TUN_W0 - 6.f), rx1 = std::min(x1, TUN_PORTAL_W);
    if (rx1 > rx0 + .05f) {
      const float step = fine ? 6.f : 12.f;
      const float hw = TUN_HW + .15f;  // 13.50 m half-width
      for (float xa = rx0; xa < rx1 - .01f; xa += step) {
        const float xb = std::min(rx1, xa + step);
        const float ya = tunnelY(xa), yb = tunnelY(xb);
        const float za = tunnelZ(xa), zb = tunnelZ(xb);
        // Road deck across full twin-bore width
        m.st = road;
        m.quad({xa, ya, za + hw}, {xb, yb, zb + hw}, {xb, yb, zb - hw}, {xa, ya, za - hw});
        if (fine) slope({xa, ya, za}, {xb, yb, zb}, hw, 2.2f, 0.f, SF_ASPHALT);

        // Retaining granite side walls rising up to Y + 1.05m parapet
        const float top = Y + 1.05f;
        for (float s : {-1.f, 1.f}) {
          const float w0 = za + s * hw, w1 = zb + s * hw;
          const float o0 = za + s * (hw + .75f), o1 = zb + s * (hw + .75f);
          m.st = stone;
          if (s < 0) {
            m.quad({xa, ya, w0}, {xb, yb, w1}, {xb, top, w1}, {xa, top, w0});
            m.quad({xa, top, w0}, {xb, top, w1}, {xb, top, o1}, {xa, top, o0});
            m.quad({xb, Y, o1}, {xa, Y, o0}, {xa, top, o0}, {xb, top, o1});
          } else {
            m.quad({xb, yb, w1}, {xa, ya, w0}, {xa, top, w0}, {xb, top, w1});
            m.quad({xa, top, o0}, {xb, top, o1}, {xb, top, w1}, {xa, top, w0});
            m.quad({xa, Y, o0}, {xb, Y, o1}, {xb, top, o1}, {xa, top, o0});
          }
          if (fine) {
            slope({xa, top, (w0 + o0) * .5f}, {xb, top, (w1 + o1) * .5f}, .42f, top - std::min(ya, yb) + 1.f, 0.f, SF_CONCRETE);
            rail({{xa, top + .01f, w0}, {xb, top + .01f, w1}}, SF_CONCRETE, "NJ Portal Wall");
          }
        }
        // Center concrete median divider tapering down before River Rd junction
        if (xa > TUN_W0 + 10.f) {
          const float mh = 1.05f * smooth(TUN_W0 + 10.f, TUN_W0 + 24.f, (xa + xb) * .5f);
          m.st = catF;
          m.quad({xa, ya + mh, za + TUN_DIV_HW}, {xb, yb + mh, zb + TUN_DIV_HW}, {xb, yb + mh, zb - TUN_DIV_HW}, {xa, ya + mh, za - TUN_DIV_HW});
          m.quad({xb, yb, zb - TUN_DIV_HW}, {xa, ya, za - TUN_DIV_HW}, {xa, ya + mh, za - TUN_DIV_HW}, {xb, yb + mh, zb - TUN_DIV_HW});
          m.quad({xa, ya, za + TUN_DIV_HW}, {xb, yb, zb + TUN_DIV_HW}, {xb, yb + mh, zb + TUN_DIV_HW}, {xa, ya + mh, za + TUN_DIV_HW});
          if (fine && mh > .25f) slope({xa, ya, za}, {xb, yb, zb}, TUN_DIV_HW, .6f, mh, SF_CONCRETE, true);
        }
        // Double-yellow (only before median divider starts) & lane dashes on open-cut ramp
        if (fine) {
          if (xa <= TUN_W0 + 10.f) {
            m.st = yellow;
            m.quad({xa, ya + .018f, za + .18f}, {xb, yb + .018f, zb + .18f}, {xb, yb + .018f, zb - .18f}, {xa, ya + .018f, za - .18f});
          }
          if (((int)floorf(xa / 6.f) & 1) == 0) {
            m.st = white;
            for (float dz : {-TUN_BORE_OFF, TUN_BORE_OFF})
              m.quad({xa, ya + .018f, za + dz + .09f}, {xb, yb + .018f, zb + dz + .09f}, {xb, yb + .018f, zb + dz - .09f},
                     {xa, ya + .018f, za + dz - .09f});
          }
        }
      }
      // Overhead exit gantry facing westbound drivers emerging into NJ Port & Industrial area!
      if (fine && rx0 <= -1258.f && rx1 >= -1258.f) {
        const float gx = -1258.f, gy = tunnelY(gx), gz = tunnelZ(gx);
        m.st = iron;
        for (float s : {-1.f, 1.f}) m.cyl({gx, Y, gz + s * 14.8f}, {gx, gy + 7.6f, gz + s * 14.8f}, .26f, .24f, 8);
        m.box({gx, gy + 7.3f, gz}, {.22f, .26f, 15.2f});
        sign({gx + .24f, gy + 6.0f, gz + 6.6f}, {0, 0, -13.2f}, {0, 2.9f, 0}, tTunExitNJ, .24f);
        sign({gx - .24f, gy + 6.0f, gz - 6.6f}, {0, 0, 13.2f}, {0, 2.9f, 0}, tTunNjPortal, .24f);
        tunLight({gx, gy + 6.1f, gz - TUN_BORE_OFF}, 24.f);
        tunLight({gx, gy + 6.1f, gz + TUN_BORE_OFF}, 24.f);
      }
      // Smooth asphalt apron filling the gap to River Road edge (x = -1296..-1286)
      if (rx0 <= TUN_W0) {
        const float az = 1018.f;
        m.st = road;
        m.quad({RIVER_RD + NJ_HW - .5f, Y + .008f, az + 14.2f}, {TUN_W0 + 1.f, Y + .008f, az + 13.8f}, {TUN_W0 + 1.f, Y + .008f, az - 13.8f},
               {RIVER_RD + NJ_HW - .5f, Y + .008f, az - 14.2f});
        if (fine) solidBox({RIVER_RD + NJ_HW - .5f, Y - 1.5f, az - 14.2f}, {TUN_W0 + 1.f, Y + .008f, az + 14.2f}, SF_ASPHALT);
      }
    }
  }
}

void tunnelNear(float x0, float x1) { tunnelSlice(x0, x1, true); }
void tunnelFar(float x0, float x1) { tunnelSlice(x0, x1, false); }

// ============================================================================
//  MAINTENANCE BAY 4, DEWATERING PUMP ROOM, SERVICE TUNNEL & "THE CAISSON"
//  UNDERGROUND DIY SKATE PARK (beneath the Hudson River, north of North Bore)
// ============================================================================
void tunnelSkateBuild(bool fine) {
  MB m = mb();
  const Finish conc = S(0x7c7972, M_STONE, .86f, 0, .7f);
  const Finish floorC = S(0x6b6a66, M_PAVER, .84f, 0, .5f);
  const Finish tile = S(0xc6c3b6, M_STONE, .65f, 0, .4f);
  const Finish brick = S(0x7a3d30, M_BRICK, .90f);
  const Finish ceilF = S(0x323538, M_STONE, .94f, 0, .8f);
  const Finish iron = S(0x2b3034, M_METAL, .50f, 0, .55f);
  const Finish pumpGreen = S(0x2c5c50, M_METAL, .48f, 0, .4f);
  const Finish pipeYel = S(0xc88e24, M_METAL, .46f, 0, .35f);
  const Finish pipeRed = S(0x9a3028, M_METAL, .48f, 0, .35f);
  const Finish lampWarm = S(0xffc46c, M_GLOW, .35f, .88f);
  const Finish lampCool = S(0xcfe8f2, M_GLOW, .35f, .82f);

  // ---- 1. Maintenance Bay 4 Entry & Dewatering Pump Room (x=-820..-770, z=982..1017.5, y=-16.5..-10.5) ----
  {
    const float x0 = TUN_MAINT_X0, x1 = TUN_MAINT_X1, z0 = TUN_MAINT_Z0, z1 = TUN_MAINT_Z1;
    const float y = TUN_Y, cy = TUN_Y + TUN_H;

    // Floor & ceiling
    m.st = floorC;
    m.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0});
    m.st = ceilF;
    m.quad({x0, cy, z0}, {x1, cy, z0}, {x1, cy, z1}, {x0, cy, z1});
    if (fine) {
      solidBox({x0 - 1.f, y - 2.f, z0 - 1.f}, {x1 + 1.f, y, z1 + .5f}, SF_CONCRETE);
      solidBox({x0 - 1.f, cy, z0 - 1.f}, {x1 + 1.f, cy + 1.2f, z1 + .5f}, SF_CONCRETE);
    }

    // South wall facing tunnel (offset 0.15m north of z1 so it never z-fights with the tunnel's tiled north wall at z1!)
    tunWall({x0 - 1.f, y, z1 - 1.2f}, {-804.f, cy, z1 - .15f}, conc, SF_CONCRETE, fine);
    tunWall({-780.f, y, z1 - 1.2f}, {x1 + 1.f, cy, z1 - .15f}, conc, SF_CONCRETE, fine);
    // Security roll-up gate partition at z = 1008.5 (leaves 12m wide x 4.6m tall open drive/skate portal x = -801..-789!)
    tunWall({x0, y, 1008.0f}, {-801.f, cy, 1009.2f}, conc, SF_CONCRETE, fine);
    tunWall({-789.f, y, 1008.0f}, {x1, cy, 1009.2f}, conc, SF_CONCRETE, fine);
    tunWall({-801.f, y + 4.6f, 1008.0f}, {-789.f, cy, 1009.2f}, S(0x4a5256, M_CORRUGATE, .72f), SF_METAL, fine);
    // Yellow/black hazard frame + Maintenance Bay 4 sign facing tunnel traffic!
    sign({-799.2f, y + 4.7f, 1009.3f}, {8.4f, 0, 0}, {0, 1.35f, 0}, tTunMaint, .30f);

    // West wall
    tunWall({x0 - 1.2f, y, z0}, {x0, cy, z1 - .15f}, tile, SF_CONCRETE, fine);
    // East wall (with 10m opening z = 990..1000 into Side Valve Vault!)
    tunWall({x1, y, z0}, {x1 + 1.2f, cy, 990.f}, tile, SF_CONCRETE, fine);
    tunWall({x1, y, 1000.f}, {x1 + 1.2f, cy, z1 - .15f}, tile, SF_CONCRETE, fine);
    // North wall (with 16m opening x = -803..-787 into Maintenance Service Tunnel!)
    tunWall({x0, y, z0 - 1.2f}, {TUN_CORR_X0, cy, z0}, tile, SF_CONCRETE, fine);
    tunWall({TUN_CORR_X1, y, z0 - 1.2f}, {x1, cy, z0}, tile, SF_CONCRETE, fine);

    // East Side Valve Vault Alcove (x = -770..-758, z = 988..1002)
    const float vx1 = TUN_VALVE_X1, vz0 = TUN_VALVE_Z0, vz1 = TUN_VALVE_Z1;
    m.st = floorC;
    m.quad({x1, y, vz1}, {vx1, y, vz1}, {vx1, y, vz0}, {x1, y, vz0});
    m.st = ceilF;
    m.quad({x1, cy, vz0}, {vx1, cy, vz0}, {vx1, cy, vz1}, {x1, cy, vz1});
    if (fine) {
      solidBox({x1 - .5f, y - 2.f, vz0 - .5f}, {vx1 + 1.f, y, vz1 + .5f}, SF_CONCRETE);
      solidBox({x1 - .5f, cy, vz0 - .5f}, {vx1 + 1.f, cy + 1.2f, vz1 + .5f}, SF_CONCRETE);
    }
    tunWall({vx1, y, vz0 - 1.f}, {vx1 + 1.2f, cy, vz1 + 1.f}, brick, SF_BRICK, fine);
    tunWall({x1, y, vz0 - 1.f}, {vx1, cy, vz0}, brick, SF_BRICK, fine);
    tunWall({x1, y, vz1}, {vx1, cy, vz1 + 1.f}, brick, SF_BRICK, fine);

    if (fine) {
      // Twin massive Dewatering Sump Pumps on west side of Pump Room
      for (float pz : {987.f, 1001.f}) {
        // Concrete plinth
        tunWall({-816.f, y, pz - 3.2f}, {-807.5f, y + .75f, pz + 3.2f}, conc, SF_CONCRETE, true);
        // Cast-iron pump volute + motor cylinder
        m.st = pumpGreen;
        m.cyl({-814.5f, y + 1.95f, pz}, {-809.f, y + 1.95f, pz}, 1.05f, 1.05f, 14);
        m.box({-811.8f, y + 1.25f, pz}, {2.6f, .55f, 1.15f});
        // Vertical riser pipe into overhead manifold
        m.st = pipeYel;
        m.cyl({-810.f, y + 2.4f, pz}, {-810.f, cy - .65f, pz}, .36f, .36f, 10);
        // Flange rings
        m.st = iron;
        for (float fy : {y + 3.4f, y + 4.8f}) m.cyl({-810.f, fy, pz}, {-810.f, fy + .14f, pz}, .48f, .48f, 10);
        solidBox({-815.f, y + .75f, pz - 1.3f}, {-808.5f, y + 3.1f, pz + 1.3f}, SF_METAL);
      }
      // Overhead discharge manifold running east-west & north into the service tunnel
      m.st = pipeYel;
      m.cyl({-814.f, cy - .65f, 987.f}, {-762.f, cy - .65f, 987.f}, .32f, .32f, 10);
      m.cyl({-814.f, cy - .65f, 1001.f}, {-762.f, cy - .65f, 1001.f}, .32f, .32f, 10);
      m.st = pipeRed;
      m.cyl({-785.f, cy - .85f, 1005.f}, {-785.f, cy - .85f, 944.f}, .24f, .24f, 8);
      m.cyl({-805.f, cy - .85f, 1005.f}, {-805.f, cy - .85f, 944.f}, .24f, .24f, 8);

      // Steel grate sump trench across the middle of the Pump Room (z = 993..995.4)
      m.st = S(0x282d30, M_METAL, .65f, 0, .6f);
      m.quad({-806.f, y + .018f, 995.4f}, {-772.f, y + .018f, 995.4f}, {-772.f, y + .018f, 993.0f}, {-806.f, y + .018f, 993.0f});

      // Electrical switchgear cabinets along north-east pump wall + glowing status LEDs
      tunWall({-783.f, y, 980.5f}, {-772.f, y + 2.4f, 982.2f}, S(0x4f5a5c, M_METAL, .52f), SF_METAL, true);
      m.st = S(0x38e272, M_GLOW, .35f, .8f);
      for (int i = 0; i < 6; ++i) m.box({-781.5f + i * 1.7f, y + 1.85f, 982.25f}, {.10f, .06f, .03f});
      m.st = S(0xf09224, M_GLOW, .35f, .8f);
      for (int i = 0; i < 3; ++i) m.box({-780.8f + i * 3.4f, y + 1.65f, 982.25f}, {.08f, .06f, .03f});

      // Side Valve Vault: massive red vertical standpipes, valve wheels & skateable workbench ledge
      for (float vz : {991.f, 995.f, 999.f}) {
        m.st = pipeRed;
        m.cyl({-761.f, y, vz}, {-761.f, cy, vz}, .42f, .42f, 10);
        m.st = pipeYel;
        m.cyl({-761.6f, y + 1.55f, vz}, {-761.45f, y + 1.55f, vz}, .55f, .55f, 12);
        solid(SOL_CYL, {-761.f, 0, vz}, {.5f, 0, .5f}, 0, y, cy, cy, SF_METAL, true);
      }
      extGrindLedge({-775.f, y, 1003.f}, {-771.f, y + .56f, 1007.f}, 0x7b7870, 0x454a4d, "Pump Room Bench", true);

      // Industrial props & cones near entrance
      prop(PR_CONE, {-802.5f, y, 1011.f});
      prop(PR_CONE, {-787.5f, y, 1011.f});
      prop(PR_CRATES, {-775.f, y, 985.f}, .3f);
      prop(PR_CRATES, {-764.f, y, 990.f}, 1.1f);
      prop(PR_BENCH, {-784.f, y, 1003.f}, PI / 2);

      // Caged ceiling work lights (warm + cool industrial mix)
      for (vec3 lp : {vec3{-806.f, cy - .18f, 1000.f}, vec3{-784.f, cy - .18f, 1000.f}, vec3{-795.f, cy - .18f, 987.f},
                      vec3{-764.f, cy - .18f, 995.f}}) {
        m.st = lp.x > -770.f ? lampWarm : lampCool;
        m.box(lp, {.95f, .09f, .24f});
        tunLight(lp - vec3{0, .7f, 0}, 20.f, lp.x > -770.f ? vec3{1.5f, 1.05f, .55f} : vec3{1.25f, 1.35f, 1.40f});
      }
    }
  }

  // ---- 2. Maintenance Service Tunnel (x = -803..-787, z = 944..982, y = -16.5..-10.8) ----
  {
    const float x0 = TUN_CORR_X0, x1 = TUN_CORR_X1, z0 = TUN_CORR_Z0, z1 = TUN_CORR_Z1;
    const float y = TUN_Y, cy = TUN_Y + 5.7f;
    m.st = floorC;
    m.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0});
    m.st = ceilF;
    m.quad({x0, cy, z0}, {x1, cy, z0}, {x1, cy, z1}, {x0, cy, z1});
    if (fine) {
      solidBox({x0 - 1.f, y - 2.f, z0}, {x1 + 1.f, y, z1}, SF_CONCRETE);
      solidBox({x0 - 1.f, cy, z0}, {x1 + 1.f, cy + 1.2f, z1}, SF_CONCRETE);
    }
    tunWall({x0 - 1.2f, y, z0 + .004f}, {x0 - .004f, cy, z1 - .004f}, conc, SF_CONCRETE, fine);  // just clear of the rooms' walls
    tunWall({x1 + .004f, y, z0 + .004f}, {x1 + 1.2f, cy, z1 - .004f}, conc, SF_CONCRETE, fine);

    if (fine) {
      // Concrete support ribs & overhead conduits every 7.5m
      for (float rz = z0 + 3.5f; rz < z1 - 1.f; rz += 7.5f) {
        m.st = S(0x52524e, M_STONE, .9f);
        m.bbox({x0, y, rz - .35f}, {x0 + .55f, cy, rz + .35f});
        m.bbox({x1 - .55f, y, rz - .35f}, {x1, cy, rz + .35f});
        m.bbox({x0, cy - .55f, rz - .35f}, {x1, cy, rz + .35f});
      }
      // Overhead pipe runs + cable tray
      m.st = pipeYel;
      m.cyl({x0 + 1.2f, cy - .9f, z0}, {x0 + 1.2f, cy - .9f, z1}, .22f, .22f, 8);
      m.st = pipeRed;
      m.cyl({x1 - 1.2f, cy - .9f, z0}, {x1 - 1.2f, cy - .9f, z1}, .22f, .22f, 8);

      // Long grindable steel utility rails flanking the tunnel aisle!
      pipeRail({x0 + 1.6f, y + .52f, z0 + 3.f}, {x0 + 1.6f, y + .52f, z1 - 3.f}, .045f, S(0xd89c24, M_METAL, .38f), "Sump Utility Rail", 4.f);
      pipeRail({x1 - 1.6f, y + .52f, z0 + 3.f}, {x1 - 1.6f, y + .52f, z1 - 3.f}, .045f, S(0x3a647a, M_METAL, .38f), "Tunnel Pipe Rail", 4.f);

      // Graffiti & Caisson welcome sign near the north entrance to the skate park
      sign({x0 + .06f, y + 1.5f, 956.f}, {0, 0, -5.6f}, {0, 1.7f, 0}, tTags[2], .05f);
      sign({x1 - .06f, y + 1.6f, 964.f}, {0, 0, 5.6f}, {0, 1.7f, 0}, tTags[5], .05f);
      sign({-799.5f, cy - 1.75f, z0 + .4f}, {9.0f, 0, 0}, {0, 1.5f, 0}, tTunCaisson, .28f);

      // Warm hanging tunnel lights
      for (float lz : {975.f, 962.f, 949.f}) {
        m.st = lampWarm;
        m.box({-795.f, cy - .16f, lz}, {.85f, .08f, .22f});
        tunLight({-795.f, cy - .85f, lz}, 19.f, {1.5f, 1.05f, .56f});
      }
    }
  }

  // ---- 3. Underground DIY Skate Park — "THE CAISSON" (x = -836..-754, z = 874..944, y = -19.0..-9.5) ----
  {
    const float x0 = TUN_SKATE_X0, x1 = TUN_SKATE_X1, z0 = TUN_SKATE_Z0, z1 = TUN_SKATE_Z1;
    const float Y = TUN_SKATE_Y;          // -19.0m main skate floor
    const float CY = TUN_SKATE_CEIL;      // -9.5m vaulted ceiling (9.5m clear air!)
    const float MEZ = TUN_Y;              // -16.5m entry mezzanine deck height

    // Main poured-concrete floor & vaulted ceiling
    m.st = S(0x7c7a74, M_PAVER, .78f, 0, .5f);
    m.quad({x0, Y, z1}, {x1, Y, z1}, {x1, Y, z0}, {x0, Y, z0});
    m.st = ceilF;
    m.quad({x0, CY, z0}, {x1, CY, z0}, {x1, CY, z1}, {x0, CY, z1});
    if (fine) {
      solidBox({x0 - 1.5f, Y - 2.f, z0 - 1.5f}, {x1 + 1.5f, Y, z1 + 1.5f}, SF_CONCRETE);
      solidBox({x0 - 1.5f, CY, z0 - 1.5f}, {x1 + 1.5f, CY + 1.2f, z1 + 1.5f}, SF_CONCRETE);
    }

    // Perimeter caisson walls (weathered concrete lower + industrial brick upper)
    tunWall({x0 - 1.4f, Y, z0 - 1.4f}, {x0, CY, z1 + 1.4f}, conc, SF_CONCRETE, fine);
    tunWall({x1, Y, z0 - 1.4f}, {x1 + 1.4f, CY, z1 + 1.4f}, conc, SF_CONCRETE, fine);
    tunWall({x0, Y, z0 - 1.4f}, {x1, CY, z0}, brick, SF_BRICK, fine);
    // South wall flanks the 16m Service Tunnel opening (x = -803..-787, y = -16.5..-10.8)
    tunWall({x0, Y, z1}, {TUN_CORR_X0, CY, z1 + 1.4f}, conc, SF_CONCRETE, fine);
    tunWall({TUN_CORR_X1, Y, z1}, {x1, CY, z1 + 1.4f}, conc, SF_CONCRETE, fine);
    tunWall({TUN_CORR_X0, TUN_Y + 5.7f, z1}, {TUN_CORR_X1, CY, z1 + 1.4f}, conc, SF_CONCRETE, fine);
    tunWall({TUN_CORR_X0, Y, z1}, {TUN_CORR_X1, MEZ, z1 + 1.4f}, conc, SF_CONCRETE, fine);

    // Entry Mezzanine Deck at south end (z = 935..944, y = -16.5) with Roll-In Ramp + 6-Stair Set!
    tunWall({x0, Y, 935.f}, {x1, MEZ, z1}, conc, SF_CONCRETE, fine);
    if (fine) {
      // Wide Concrete Roll-In Ramp (x = -803..-794, z = 926..935, smoothly drops -16.5 -> -19.0!)
      m.st = S(0x8a867e, M_STONE, .82f, 0, .6f);
      m.quad({-803.f, MEZ, 935.f}, {-794.f, MEZ, 935.f}, {-794.f, Y, 926.f}, {-803.f, Y, 926.f});
      // Side cheeks of roll-in
      {
        uint32_t i0 = m.vert({-803.f, Y, 935.f}, {-1, 0, 0}, {0, 0});
        m.vert({-803.f, Y, 926.f}, {-1, 0, 0}, {9, 0});
        m.vert({-803.f, MEZ, 935.f}, {-1, 0, 0}, {0, MEZ - Y});
        m.tri(i0, i0 + 1, i0 + 2);
        uint32_t i1 = m.vert({-794.f, Y, 926.f}, {1, 0, 0}, {0, 0});
        m.vert({-794.f, Y, 935.f}, {1, 0, 0}, {9, 0});
        m.vert({-794.f, MEZ, 935.f}, {1, 0, 0}, {9, MEZ - Y});
        m.tri(i1, i1 + 1, i1 + 2);
      }
      slope({-798.5f, MEZ, 935.f}, {-798.5f, Y, 926.f}, 4.5f, 2.6f, 0.f, SF_CONCRETE);

      // 6-Stair Set (x = -792.5..-785.5, z = 928..935) + Hubba Ledge + Steel Downrail!
      const int steps = 6;
      for (int i = 0; i < steps; ++i) {
        const float t0 = (float)i / steps, t1 = (float)(i + 1) / steps;
        const float sz0 = lerp(935.f, 928.f, t1), sz1 = lerp(935.f, 928.f, t0);
        const float sy = lerp(MEZ, Y, (i + 1.f) / (steps + 1.f));
        tunWall({-792.5f, Y, sz0}, {-785.5f, sy, sz1}, conc, SF_CONCRETE, true);
      }
      // Smooth wedge underlay for fluid rolling/ollieing down stairs
      slope({-789.f, MEZ - .15f, 935.f}, {-789.f, Y, 928.f}, 3.5f, 1.f, 0.f, SF_CONCRETE, true);
      // Sloped Hubba Ledge on the west edge of the stairs (x = -793.4..-792.5)
      m.st = S(0x9a9488, M_STONE, .82f, 0, .8f);
      m.quad({-793.4f, MEZ + .65f, 935.f}, {-792.5f, MEZ + .65f, 935.f}, {-792.5f, Y + .65f, 928.f}, {-793.4f, Y + .65f, 928.f});
      m.quad({-793.4f, Y, 935.f}, {-793.4f, Y, 928.f}, {-793.4f, Y + .65f, 928.f}, {-793.4f, MEZ + .65f, 935.f});
      m.quad({-792.5f, Y, 928.f}, {-792.5f, Y, 935.f}, {-792.5f, MEZ + .65f, 935.f}, {-792.5f, Y + .65f, 928.f});
      slope({-792.95f, MEZ + .65f, 935.f}, {-792.95f, Y + .65f, 928.f}, .45f, 3.2f, 0.f, SF_CONCRETE, true);
      rail({{-792.5f, MEZ + .66f, 935.f}, {-792.5f, Y + .66f, 928.f}}, SF_CONCRETE, "Caisson Hubba");
      // Steel Down-Rail on the east edge of the stairs!
      pipeRail({-785.5f, MEZ + .78f, 934.8f}, {-785.5f, Y + .78f, 928.2f}, .042f, S(0xd83a24, M_METAL, .36f), "Caisson 6-Stair Rail", 3.f);
      // Mezzanine coping ledges overlooking the park
      extGrindLedge({x0 + 6.f, MEZ, 935.f}, {-804.f, MEZ + .52f, 936.1f}, 0x8d877c, 0xd8a224, "Mezzanine Ledge", true);
      extGrindLedge({-784.f, MEZ, 935.f}, {x1 - 6.f, MEZ + .52f, 936.1f}, 0x8d877c, 0x305e78, "East Mezzanine Ledge", true);

      // ---- Opposing Concrete/Ply Quarter Pipes on West & East Walls ----
      // West Quarter Pipe (faces east, rises west: yaw = PI)
      quarter(-830.6f, 909.f, PI, 2.2f, 18.f, 2.2f, 1.6f, "West Caisson Quarter", Y);
      // East Quarter Pipe (faces west, rises east: yaw = 0)
      quarter(-759.4f, 909.f, 0.f, 2.2f, 18.f, 2.2f, 1.6f, "East Caisson Quarter", Y);

      // ---- Centerpiece Pyramid & A-Frame Funbox (centered at -795, 909) ----
      {
        const float fx = -795.f, fz = 909.f, fh = 1.25f;
        const Finish deckF = S(0x908b82, M_STONE, .82f, 0, .6f);
        // Flat top table (6m x 6m)
        tunWall({fx - 3.f, Y, fz - 3.f}, {fx + 3.f, Y + fh, fz + 3.f}, deckF, SF_CONCRETE, true);
        // 4 sloped banks (E, W, N, S)
        const float run = 3.8f;
        m.st = S(0x848078, M_STONE, .84f, 0, .6f);
        // West bank
        m.quad({fx - 3.f - run, Y, fz + 3.f}, {fx - 3.f, Y + fh, fz + 3.f}, {fx - 3.f, Y + fh, fz - 3.f}, {fx - 3.f - run, Y, fz - 3.f});
        slope({fx - 3.f - run, Y, fz}, {fx - 3.f, Y + fh, fz}, 3.f, 1.5f, 0.f, SF_CONCRETE);
        // East bank
        m.quad({fx + 3.f, Y + fh, fz + 3.f}, {fx + 3.f + run, Y, fz + 3.f}, {fx + 3.f + run, Y, fz - 3.f}, {fx + 3.f, Y + fh, fz - 3.f});
        slope({fx + 3.f, Y + fh, fz}, {fx + 3.f + run, Y, fz}, 3.f, 1.5f, 0.f, SF_CONCRETE);
        // South bank
        m.quad({fx - 3.f, Y, fz + 3.f + run}, {fx + 3.f, Y, fz + 3.f + run}, {fx + 3.f, Y + fh, fz + 3.f}, {fx - 3.f, Y + fh, fz + 3.f});
        slope({fx, Y, fz + 3.f + run}, {fx, Y + fh, fz + 3.f}, 3.f, 1.5f, 0.f, SF_CONCRETE);
        // North bank
        m.quad({fx - 3.f, Y + fh, fz - 3.f}, {fx + 3.f, Y + fh, fz - 3.f}, {fx + 3.f, Y, fz - 3.f - run}, {fx - 3.f, Y, fz - 3.f - run});
        slope({fx, Y + fh, fz - 3.f}, {fx, Y, fz - 3.f - run}, 3.f, 1.5f, 0.f, SF_CONCRETE);
        // Sloped corner triangles filling pyramid hips visually
        m.st = S(0x76726a, M_STONE, .88f, 0, .6f);
        for (float sx : {-1.f, 1.f})
          for (float sz : {-1.f, 1.f}) {
            vec3 top{fx + sx * 3.f, Y + fh, fz + sz * 3.f};
            vec3 p1{fx + sx * (3.f + run), Y, fz + sz * 3.f};
            vec3 p2{fx + sx * 3.f, Y, fz + sz * (3.f + run)};
            vec3 a = top, b = sx * sz > 0 ? p2 : p1, c = sx * sz > 0 ? p1 : p2;
            vec3 n = norm(cross(b - a, c - a));
            if (n.y < 0) {
              std::swap(b, c);
              n = -n;
            }
            uint32_t k = m.vert(a, n, {a.x, a.z});
            m.vert(b, n, {b.x, b.z});
            m.vert(c, n, {c.x, c.z});
            m.tri(k, k + 1, k + 2);
          }
        // Center A-Frame rail running across the pyramid!
        pipeRail({fx - 6.6f, Y + .52f, fz - 1.4f}, {fx - 3.0f, Y + fh + .52f, fz - 1.4f}, .042f, S(0xe2a822, M_METAL, .36f), "Caisson A-Frame", 2.5f);
        pipeRail({fx - 3.0f, Y + fh + .52f, fz - 1.4f}, {fx + 3.0f, Y + fh + .52f, fz - 1.4f}, .042f, S(0xe2a822, M_METAL, .36f), "Caisson A-Frame", 3.f);
        pipeRail({fx + 3.0f, Y + fh + .52f, fz - 1.4f}, {fx + 6.6f, Y + .52f, fz - 1.4f}, .042f, S(0xe2a822, M_METAL, .36f), "Caisson A-Frame", 2.5f);
        // Pyramid Hubba Ledge along south edge of table
        extGrindLedge({fx - 3.f, Y + fh, fz + 2.2f}, {fx + 3.f, Y + fh + .48f, fz + 3.0f}, 0xa49e92, 0x383c40, "Sump Pyramid Ledge", true);
      }

      // ---- Street Tech Plaza Obstacles ----
      // Two-tier Granite Manual Pad & Ledge (west flank)
      ledge({-820.f, Y, 916.f}, {-809.f, Y + .46f, 923.f}, S(0x8e887d, M_STONE, .86f, 0, .7f), SF_CONCRETE, "Caisson Manny Pad",
            S(0xa49e92, M_STONE, .80f, 0, .8f), false);
      extGrindLedge({-818.f, Y + .46f, 916.5f}, {-811.f, Y + .92f, 918.2f}, 0x8e887d, 0xd89e24, "Manny High Ledge", true);
      // Long Yellow Steel Flatbar (east flank)
      pipeRail({-781.f, Y + .48f, 920.f}, {-769.f, Y + .48f, 920.f}, .044f, S(0xe2a822, M_METAL, .36f), "Sump Flatbar", 3.5f, true);
      // Low Concrete Slappy Ledge & Bank-to-Ledge (north-west)
      extGrindLedge({-821.f, Y, 894.f}, {-811.f, Y + .54f, 896.f}, 0x8c867c, 0x2a5876, "Caisson Slappy Ledge", true);
      // DIY Plywood Kicker-to-Kicker Gap over recessed sump grate (east flank)
      kicker(-775.f, 897.f, -PI / 2, 1.9f, 2.6f, .92f, Y);
      kicker(-775.f, 907.f, PI / 2, 1.9f, 2.6f, .92f, Y);
      m.st = S(0x282d30, M_METAL, .62f, 0, .6f);
      m.quad({-778.f, Y + .018f, 904.f}, {-772.f, Y + .018f, 904.f}, {-772.f, Y + .018f, 900.f}, {-778.f, Y + .018f, 900.f});
      // Classic NYC Jersey Barrier slappy spot
      prop(PR_JERSEY, {-814.f, Y, 906.f}, .2f);

      // ---- Big North Quarter Pipe + Elevated Secret Maintenance Catwalk (for the Secret Tape!) ----
      const float CAT_Y = -16.7f;
      // Elevated catwalk deck along the north wall (x = -828..-762, z = 874.2..881.5)
      tunWall({-828.f, Y, 874.2f}, {-762.f, CAT_Y - .004f, 881.5f}, conc, SF_CONCRETE, true);  // the ramps' decks lap over it
      // Safety pipe handrails flanking the elevated catwalk (with gap at center for Big Quarter Pipe drop-in!)
      pipeRail({-827.f, CAT_Y + .95f, 881.2f}, {-809.f, CAT_Y + .95f, 881.2f}, .04f, pipeYel, "Secret Catwalk Rail", 3.5f);
      pipeRail({-781.f, CAT_Y + .95f, 881.2f}, {-763.f, CAT_Y + .95f, 881.2f}, .04f, pipeYel, "Secret Catwalk Rail", 3.5f);
      // Big North Quarter Pipe (rises north toward -z, yaw = -PI/2, lip at y = -16.2 flush with catwalk!)
      quarter(-795.f, 884.2f, -PI / 2, 2.6f, 13.f, 2.8f, 1.8f, "Caisson Big Quarter", Y);
      // West Service Ramp climbing up to the Elevated Catwalk so on-foot & bike players can also reach the Secret Tape!
      m.st = S(0x88837b, M_STONE, .84f, 0, .7f);
      m.quad({-827.f, Y, 892.f}, {-822.f, Y, 892.f}, {-822.f, CAT_Y, 881.5f}, {-827.f, CAT_Y, 881.5f});
      slope({-824.5f, Y, 892.f}, {-824.5f, CAT_Y, 881.5f}, 2.5f, 2.8f, 0.f, SF_CONCRETE);
      // Industrial valve cluster & graffiti banner framing the Secret Tape alcove at (-795, -16.2, 878.5)!
      for (float sx : {-7.2f, 7.2f}) {
        m.st = pipeRed;
        m.cyl({-795.f + sx, CAT_Y, 875.4f}, {-795.f + sx, CY, 875.4f}, .38f, .38f, 10);
        m.st = pipeYel;
        m.cyl({-795.f + sx, CAT_Y + 1.5f, 875.85f}, {-795.f + sx, CAT_Y + 1.5f, 876.0f}, .48f, .48f, 12);
      }
      sign({-801.f, CAT_Y + 2.2f, 874.35f}, {12.f, 0, 0}, {0, 3.0f, 0}, tTunCaisson, .32f);

      // ---- Cathedral Caisson Architecture: Steel Roof Trusses, Giant Vent Fans, Graffiti & Floodlights ----
      m.st = iron;
      for (float tz = z0 + 6.f; tz < z1 - 4.f; tz += 12.f) {
        m.bbox({x0, CY - .9f, tz - .32f}, {x1, CY, tz + .32f});
        m.bbox({x0, Y, tz - .45f}, {x0 + .75f, CY, tz + .45f});
        m.bbox({x1 - .75f, Y, tz - .45f}, {x1, CY, tz + .45f});
      }
      // Giant rusted ventilation exhaust fans mounted high on the west & east caisson walls
      for (float fz : {896.f, 922.f}) {
        for (float s : {-1.f, 1.f}) {
          const float fx = s < 0 ? x0 + .22f : x1 - .22f;
          m.st = iron;
          m.cyl({fx - s * .2f, Y + 5.8f, fz}, {fx + s * .25f, Y + 5.8f, fz}, 2.4f, 2.4f, 16);
          m.st = S(0x16181a, M_PLAIN, .95f);
          m.cyl({fx + s * .15f, Y + 5.8f, fz}, {fx + s * .28f, Y + 5.8f, fz}, 2.0f, 2.0f, 16);
          m.st = S(0x6c4c3a, M_METAL, .65f);
          for (int k = 0; k < 6; ++k) {
            float a = k * PI / 3.f;
            m.box({fx + s * .22f, Y + 5.8f + cosf(a) * .95f, fz + sinf(a) * .95f}, {.08f, .24f, .24f});
          }
        }
      }
      // Underground DIY Graffiti Murals centered cleanly between steel roof pillars (pillars at z = 880, 892, 904, 916, 928)
      sign({x0 + .08f, Y + 2.6f, 926.f}, {0, 0, -8.f}, {0, 2.5f, 0}, tTags[0], .08f);
      sign({x0 + .08f, Y + 2.6f, 902.f}, {0, 0, -8.f}, {0, 2.5f, 0}, tTags[3], .08f);
      sign({x1 - .08f, Y + 2.6f, 894.f}, {0, 0, 8.f}, {0, 2.5f, 0}, tTags[1], .08f);
      sign({x1 - .08f, Y + 2.6f, 918.f}, {0, 0, 8.f}, {0, 2.5f, 0}, tTags[4], .08f);

      // DIY Boombox & seating on the south mezzanine deck
      m.st = S(0x202226, M_METAL, .45f);
      m.box({-806.5f, MEZ + .22f, 938.5f}, {.42f, .22f, .16f});
      m.st = S(0xef4438, M_GLOW, .35f, .65f);
      m.box({-806.5f, MEZ + .34f, 938.33f}, {.16f, .04f, .02f});
      prop(PR_BENCH, {-812.f, MEZ, 940.f}, 0);
      prop(PR_CRATES, {-808.f, MEZ, 939.5f}, .4f);
      prop(PR_CRATES, {-782.f, MEZ, 939.5f}, -.3f);
      prop(PR_TIREWALL, {-832.f, Y, 931.f}, PI / 2);
      prop(PR_TIREWALL, {-758.f, Y, 931.f}, PI / 2);

      // High-bay industrial sodium floodlights + dedicated Secret Tape spotlight (all active 24/7!)
      for (float lx : {-818.f, -795.f, -772.f})
        for (float lz : {894.f, 916.f, 934.f}) {
          m.st = lampWarm;
          m.box({lx, CY - .22f, lz}, {.95f, .12f, .55f});
          tunLight({lx, CY - 1.0f, lz}, 26.f, {1.55f, 1.16f, .68f});
        }
      // Dedicated warm-magenta spotlight directly over the Secret Tape alcove!
      m.st = S(0xffd088, M_GLOW, .3f, .95f);
      m.box({-795.f, CY - .22f, 878.5f}, {.7f, .12f, .45f});
      tunLight({-795.f, CAT_Y + 3.8f, 878.5f}, 18.f, {1.65f, 1.25f, .88f});
    }
  }
}

void tunnelSkateNear() { tunnelSkateBuild(true); }
void tunnelSkateFar() { tunnelSkateBuild(false); }
