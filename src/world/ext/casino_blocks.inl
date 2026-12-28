// The bluff's ordinary blocks and streets. Landmark lots are furnished by
// VZ_JERSEY vignettes after the common paving has been built.
inline static vec4 tBluff[6];
void paintBluff() {
  const char *names[] = {"THE PORTICO", "HOTEL BELLE", "PARK ARMS", "HARBOR INN", "PUBLIC PARKING", "CASINO CITY"};
  const char *sub[] = {"SUITES  *  COCKTAIL LOUNGE", "ROOMS  *  LIVE JAZZ",        "VACANCY  *  CABLE TV",
                       "ROOMS BY THE NIGHT",         "$5 ALL DAY  *  OPEN 24 HRS", "HOTELS  *  SHOWS  *  DINING"};
  const unsigned colors[] = {0x342539, 0x7f2722, 0x21342d, 0x173659, 0x134670, 0x571a20};
  for (int i = 0; i < 6; ++i)
    tBluff[i] = gAtlas.add(352, 88, [&](Paint &p) {
      p.all(colors[i]);
      p.frame(0xd1a557, 3, 2);
      p.text(names[i], i == 4 ? F_IMPACT : F_COPPER, 43, 176, 55, 0xffebbe, 325);
      p.text(sub[i], F_COND, 18, 176, 20, 0xffc15e, 324);
    });
}

// Set the tar roof inside the pale cornice on the district's flat roofs.
void bluffFacade(float x0, float x1, float z0, float z1, float y0, float y1, unsigned col, Mat mat, int style, unsigned trim, int seed, bool nr,
                 float baseH = 4.2f) {
  extFacadeBox(x0, x1, z0, z1, y0, y1, col, mat, style, trim, seed, nr, baseH);
  MB m = mb();
  m.st = S(0x67605a, M_ROOF, .95f);
  float y = y1 + .59f;
  m.quad({x0 + .55f, y, z1 - .55f}, {x1 - .55f, y, z1 - .55f}, {x1 - .55f, y, z0 + .55f}, {x0 + .55f, y, z0 + .55f});
}

// Opening down the centre of the ground floor lets cars drive through.
// Each upper storey has its own parapet and dark recessed window band.
void bluffGarage(vec3 c, int floors, bool fine) {
  const Finish stone = S(0xb4a99b, M_STONE, .9f, 0, .7f), iron = S(0x273337, M_METAL, .55f);
  MB m = mb();
  m.X = mTrans(c);
  auto box = [&](vec3 a, vec3 b, Finish f, bool collision) {
    m.st = f;
    m.bbox(a, b);
    if (collision && fine) solidBox(c + a, c + b, SF_CONCRETE);
  };
  float top = 5 + 3.4f * floors;
  box({-47, 4.7f, -28}, {47, top, 28}, iron, true);
  for (int i = 0; i <= floors; ++i) {
    float h = 4.65f + i * 3.4f;
    box({-47.4f, h, -28.4f}, {47.4f, h + 1.15f, 28.4f}, stone, false);
  }
  for (int s : {-1, 1}) {
    float z = 28.6f * s;
    for (int x = -44; x <= 44; x += 8) box({x - .55f, 0, z - .55f}, {x + .55f, top + .8f, z + .55f}, stone, true);
    for (int i = -2; i <= 2; ++i) box({47.4f * s - .6f, 0, i * 10.f - .7f}, {47.4f * s + .6f, top + .8f, i * 10.f + .7f}, stone, true);
    float x = 35.f * s;
    box({x - 5, 0, -30}, {x + 5, top + 3, 30}, S(0x854639, M_BRICK, .91f), true);
    box({-11, 5, z - 1}, {11, 10.5f, z + 1}, iron, false);
    decal(m, {-10.8f * s, 5.08f, z + s * 1.03f}, {21.6f * s, 0, 0}, {0, 5.3f, 0}, tBluff[4], .42f);
    if (fine) {
      extWarmLight(c + vec3{0, 4, z * .7f}, 15);
      for (int i = -2; i <= 2; ++i) box({10.f * i - 1, 4.52f, z * .7f - .16f}, {10.f * i + 1, 4.7f, z * .7f + .16f}, S(0xffebc3, M_GLOW, .5f, .5f), false);
    }
  }
  if (fine) solidBox(c + vec3{-47.4f, top, -28.4f}, c + vec3{47.4f, top + .8f, 28.4f}, SF_CONCRETE);
}

void bluffInfill(const Rect &t, CasinoCity::Lot b, int id, bool fine) {
  namespace cc = CasinoCity;
  float y = NJ_Y + CURB, x = b.cx(), z = b.cz(), w = b.x1 - b.x0;
  bool owner = t.has(x, z);
  if (b.use == cc::Garden) {
    // Four lawns separated by a broad stone promenade.
    for (int a : {-1, 1})
      for (int d : {-1, 1}) {
        float u = x + a * w * .246f, v = z + d * 28;
        if (!t.has(u, v)) continue;
        float r = .19f * w;
        extPlanter({u - r, y, v - 20}, {u + r, y + .48f, v + 20}, 0xb5aa98, id, fine, false);
        MB lawn = mb();
        lawn.st = S(0x6a7645, M_GRASS, .95f);
        lawn.quad({u - r + 1, y + .52f, v + 19}, {u + r - 1, y + .52f, v + 19}, {u + r - 1, y + .52f, v - 19}, {u - r + 1, y + .52f, v - 19});
        for (int i : {-1, 0, 1}) {
          Rng rng(id * 193 + i * 53 + d * 37 + a);
          grove(u + i * r * .73f, y + .48f, v + rng.r(-11, 11), rng.r(8, 14), fall(rng), i + id * 8, fine);
        }
        if (fine) {
          prop(PR_BENCH, {u, y, v - d * 21.2f}, d > 0 ? -PI / 2 : PI / 2);
          prop(PR_LANTERN, {u - r + 2, y, v - d * 22}, 0);
        }
      }
    if (owner) {
      extGrindLedge({x - 3, y, z - 3}, {x + 3, y + .55f, z + 3}, 0xb4a79a, 0x443832, "Garden Square", fine);
      MB m = mb();
      m.st = S(0x836637, M_METAL, .3f, 0, .8f);
      m.cyl({x, y + .55f, z}, {x, y + 7, z}, 1.6f, .68f, 8);
      m.ball({x, y + 8, z}, {1.6f, 1.6f, 1.6f}, 12, 8);
    }
    return;
  }
  if (b.use == cc::Garage) {
    if (owner) bluffGarage({x, y, z}, id % 3 + 2, fine);
    for (int s : {-1, 1}) {
      float a = z + s * 44;
      for (int d : {-1, 1}) {
        float u = x + d * 29;
        carPark(t, {u - 20, u + 20, a - 6, a + 6}, y, .4f, id, fine, {a});
      }
    }
    return;
  }
  if (b.use == cc::MotorInn) {
    motel(t, {x - 14, y, z - 16}, fine);
    diner(t, {x + 35, y, z + 22}, fine);
    stripMall(t, {x, y, z + 50}, w - 22, fine);
    if (owner) {
      bluffFacade(b.x0 + 9, b.x1 - 9, z - 53, z - 32, y, y + 10.2f, 0xb38a69, M_FACADE, 3, 0xe3c99a, id, fine);
      extRooftopKit(b.x0 + 9, b.x1 - 9, z - 53, z - 32, y + 10.2f, id, fine);
    }
    return;
  }
  if (b.use == cc::Shops) {
    // Two short runs leave a service alley. Keep each run on one tile so
    // storefront randomisation is independent of the order tiles load in.
    for (int s : {-1, 1}) {
      float u = x + s * w * .24f, len = w * .38f;
      if (!t.has(u, z)) continue;
      Rect all{b.x0, b.x1, b.z0, b.z1};
      mainStreet(all, {u + len * .5f, y, z - 52}, {-1, 0, 0}, {0, 0, -1}, len, 500 + id * 7 + s, fine);
      mainStreet(all, {u - len * .5f, y, z + 52}, {1, 0, 0}, {0, 0, 1}, len, 900 + id * 11 + s, fine);
      float h = 16 + (id + 3 * s) % 5 * 3.4f;
      bluffFacade(u - len * .5f, u + len * .5f, z - 23, z + 20, y, y + h, s < 0 ? 0x9c6150 : 0xb78d64, M_FACADE, id % 7, 0xcac0b2, id, fine);
      extRooftopKit(u - len * .5f, u + len * .5f, z - 23, z + 20, y + h, id, fine);
      if (fine) prop(PR_DUMPSTER, {u, y, z + 23}, 0);
    }
    return;
  }
  if (b.use != cc::Hotel || !owner) return;
  int k = id == 7 ? 0 : id == 14 ? 1 : id == 17 ? 2 : 3;
  const unsigned wall[] = {0xc8b79c, 0x9b624c, 0xa37e60, 0x718986};
  const unsigned awning[] = {0x432037, 0x821f16, 0x1b4b37, 0x15294b};
  const float h[] = {48, 39, 29, 34};
  float hw = w * .39f;
  bluffFacade(x - hw, x + hw, z - 36, z + 34, y, y + 12, wall[k], M_FACADE, id, 0xd3c2a8, id, fine);
  bluffFacade(x - hw * .7f, x + hw * .7f, z - 25, z + 9, y + 12, y + h[k], wall[k], k == 3 ? M_CURTAIN : M_FACADE, k, 0xe2d7ba, id, fine, 0);
  extRooftopKit(x - hw * .7f, x + hw * .7f, z - 25, z + 9, y + h[k], id, fine);
  for (int s : {-1, 1}) {
    panes({x + s * (hw + .14f), y, z + 31 * s}, {0, 0, float(-s)}, {float(s), 0, 0}, 62, 14, 1, 3.8f, 3.2f, .65f, 4, id);
    float f = s < 0 ? z - 36 : z + 34;
    extCanopy(x, f + 4 * s, y + 4.2f, 12, 4, awning[k], fine);
    MB m = facade({x, y, f}, {float(s), 0, 0}, {0, 0, float(s)});
    m.st = S(0x283433, M_METAL, .45f);
    m.bbox({-11, 4.4f, 7.6f}, {11, 9.9f, 8.1f});
    decal(m, {-10.8f, 4.5f, 8.12f}, {21.6f, 0, 0}, {0, 5.3f, 0}, tBluff[k], .38f);
    for (int i = -3; i <= 3; ++i) {
      m.st = S(0x456372, M_WINDOW, .24f);
      m.bbox({i * 3.f - 1.42f, .1f, .12f}, {i * 3.f + 1.42f, 4, .26f});
    }
    if (fine) extWarmLight({x, y + 3.7f, f + s * 5}, 12);
    for (int d : {-1, 1}) {
      float u = x + d * (hw - 8), v = f + s * 10;
      extPlanter({u - 5, y, v - 2}, {u + 5, y + .52f, v + 2}, 0xc5bdaa, id + d + s * 2, fine);
    }
  }
}

void casinoStreets(const Rect &t, bool fine, std::vector<Rect> &ground) {
  namespace cc = CasinoCity;
  const float h = NJ_HW, y = NJ_Y + CURB;
  const Finish walk = S(0xb5afa6, M_SIDEWALK, .92f);
  auto slab = [&](Rect b, const Rect *bed = nullptr, Finish soil = Finish()) {
    cutGround(ground, b);
    slabIn(t, b.x0, b.x1, b.z0, b.z1, NJ_Y, walk, fine, bed, soil);
  };
  // Give north-south roads the junction squares. Trim the crossing streets
  // exactly to the kerbs even where a tile straddles the old industrial edge.
  for (int i = 0; i <= cc::NX; ++i) {
    float x = cc::X[i], end = cc::Z[cc::NZ] + h;
    std::vector<float> gaps(std::begin(cc::Z), std::end(cc::Z));
    if (i == 1) {
      end = cc::airportZ + h;
      gaps.push_back(cc::airportZ);
      street_(t, {x + h, NJ_Y, cc::airportZ}, {AIRPORT_RD - 22, NJ_Y, cc::airportZ}, h, {x, AIRPORT_RD}, fine, &ground);
    } else if (i >= cc::NX - 2) {
      end = NJ_ST_N[1] - h;
      gaps.push_back(NJ_ST_N[1]);
    }
    street_(t, {x, NJ_Y, cc::Z[0] - h}, {x, NJ_Y, end}, h, gaps, fine, &ground);
    if (!i) continue;
    for (float z : cc::Z) street_(t, {cc::X[i - 1] + h, NJ_Y, z}, {x - h, NJ_Y, z}, h, {cc::X[i - 1], x}, fine, &ground);
  }
  cutGround(ground, {cc::X[cc::NX] + h, NjLand::CX0, cc::Z[1] - h, cc::Z[1] + h});
  for (int j = 0; j <= cc::NZ; ++j)
    for (int i = 0; i < cc::NX; ++i) {
      // Two landscaped blocks connect the sidewalks to North Bluff Road.
      if (j == cc::NZ && i < cc::NX - 2) continue;
      auto b = j < cc::NZ ? cc::lot(i, j) : cc::Lot{cc::X[i] + h, cc::X[i + 1] - h, cc::Z[j] + h, NJ_ST_N[1] - h, cc::Garden};
      if (!t.meets(b.x0, b.x1, b.z0, b.z1)) continue;
      Rect bed{b.x0 + 5, b.x1 - 5, b.z0 + 5, b.z1 - 5};
      bool park = j == cc::NZ;
      slab({b.x0, b.x1, b.z0, b.z1}, &bed, park ? S(0x697646, M_GRASS, .95f) : S(0xa2988c, M_PAVER, .88f, 0, .5f));
      if (park)
        woods(t, bed.x0 + 5, bed.x1 - 5, bed.z0 + 5, bed.z1 - 5, y, 16, fine);
      else
        bluffInfill(t, b, j * cc::NX + i, fine);
      if (!fine) continue;
      for (float d : {-1.f, 1.f}) {
        float u = d < 0 ? b.x0 + .65f : b.x1 - .65f, v = d < 0 ? b.z0 + .65f : b.z1 - .65f;
        for (float z = b.z0 + 15; z < b.z1 - 10; z += 31)
          if (t.has(u, z)) prop(PR_LAMP, {u, y, z}, d < 0 ? PI : 0);
        for (float x = b.x0 + 17; x < b.x1 - 12; x += 33)
          if (t.has(x, v) && fabsf(x - b.cx()) > 8) prop(PR_LAMP, {x, y, v}, d * PI / 2);
        if (t.has(u, v)) prop(d < 0 ? PR_TRASH : PR_NEWSBOX, {u, y, v - 6 * d}, 0);
      }
      if (t.has(b.x0, b.z1)) prop(PR_PHONE, {b.x0 + .7f, y, b.z1 - 9}, 0);
    }
  for (int j = 0; j <= cc::NZ; ++j)
    for (int i = 0; i <= cc::NX; ++i) {
      float x = cc::X[i], z = cc::Z[j];
      if (!fine || !t.has(x, z)) continue;
      for (float d : {-1.f, 1.f}) {
        if (cc::signal(i, j))
          prop(PR_SIGNAL, {x + d * (h + .8f), NJ_Y, z + d * (h + .8f)}, d > 0 ? PI : 0);
        else if ((d > 0 && j > 0) || (d < 0 && (j < cc::NZ || i == 1 || i >= cc::NX - 2)))
          prop(PR_STOPSIGN, {x + d * (h + .8f), NJ_Y, z - d * (h + 5)}, d > 0 ? 0 : PI);
      }
    }
  // Vista, eastern cliff walk and a clear mouth for the ascent.
  for (int j = 0; j < cc::NZ; ++j) {
    // At the last bend the inner shoulder still sweeps south of the grid.
    float x0 = cc::X[cc::NX] + h, z0 = cc::Z[j] + h;
    if (j == 1) {
      slab({x0, -1394, z0, z0 + 1.35f});
      z0 += 1.35f;
    }
    slab({x0, NjLand::CX0, z0, cc::Z[j + 1] - h});
  }
  for (float z = cc::Z[0]; z < cc::Z[cc::NZ]; z += 2.5f)
    if (fine && t.has(-1387, z) && fabsf(z - cc::Z[1]) > 10) prop(PR_CLIFF_RAIL, {-1387, y, z}, PI / 2);
  woods(t, MAP_X0 + 15, -1396, -2128, cc::Z[0] - 15, NJ_Y, 16, fine);
  woods(t, MAP_X0 + 15, cc::X[0] - 15, cc::Z[0], cc::Z[cc::NZ], NJ_Y, 17, fine);
  woods(t, MAP_X0 + 15, cc::X[1] - 15, cc::Z[cc::NZ] + 16, -1390, NJ_Y, 18, fine);
  woods(t, cc::X[1] + 15, cc::X[4] - 15, cc::Z[cc::NZ] + 16, -1390, NJ_Y, 18, fine);
  for (float x : {cc::X[1], cc::X[4], cc::X[5], cc::X[6]}) {
    if (t.has(x, -1454)) poleSign({x + 10, y, -1454}, 0, 6, 1.5f, tBluff[5], 3.2f, fine);
    if (fine)
      for (float z = -1467; z < -1366; z += 34)
        if (t.has(x, z)) prop(PR_LAMP, {x - 7.2f, NJ_Y, z}, PI);
  }
}
