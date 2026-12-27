// ============================================================================
//  Extension Landmark: SOUTH BANKS PLAZA
//  Block: (APARK, 26) — PARK to LEX, 26th to 27th St (South Village / East Side)
//  Pre-war red-brick loft & annex fronting an open brick-banked civic skate plaza.
// ============================================================================

inline static vec4 lm_south_banks_tSign;
inline static vec4 lm_south_banks_tStore;

void lm_south_banks_paint() {
  auto &A = gAtlas;
  lm_south_banks_tSign = A.add(512, 112, [](Paint &p) {
    p.all(0xc9bfa8);
    p.frame(0x6c6356, 6, 4);
    p.text("SOUTH BANKS PLAZA", F_COPPER, 40, 256, 72, 0x24201c, 464);
    p.text("LOWER MANHATTAN  *  EST. 1931", F_COND, 18, 256, 28, 0x52493f, 380);
  });
  lm_south_banks_tStore = A.add(384, 96, [](Paint &p) {
    p.all(0x283a2e);
    p.frame(0xd4b878, 4, 3);
    p.text("MERCER HARDWARE & SKATE", F_ROCK, 24, 192, 62, 0xf6eed8, 356);
    p.text("TOOLS * DECKS * BEARINGS * KEYS", F_COND, 16, 192, 24, 0xd8c48a, 340);
  });
}

void lm_south_banks_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float y = CURB;
  MB m = mb();
  const Finish stone = S(0xc9bfa8, M_STONE, .82f, 0, .9f);
  const Finish brick = S(0x8e3a2c, M_BRICK, .88f);
  const Finish granite = S(0xa49c90, M_STONE, .84f, 0, .7f);

  // ---- 1. WEST HALF: Pre-war Brick Loft & Corner Setback Annex ----
  const float bx0 = pad.x0, bx1 = pad.cx - 5.5f;  // ~67.8m wide
  const float midX = bx0 + 30.f;
  // Corner 10-story warm ochre brick tower (northwest)
  const ExtTier cornerTiers[] = {
      {15.0f, pad.d * .5f, 0.f, 22.f},
      {12.8f, pad.d * .42f, 22.f, 33.f},
      {9.2f, pad.d * .32f, 33.f, 40.f},
  };
  extSetbackTower(bx0 + 15.f, pad.cz, cornerTiers, 3, 0xa8825a, 0xc9bfa8, M_FACADE, 2, b.id + 3, nr);

  // Flanking 6-story red-brick loft facing the plaza
  extFacadeBox(midX + .4f, bx1, pad.z0, pad.z1, y, y + 22.5f, 0x8e3a2c, M_FACADE, 5, 0xc9bfa8, b.id + 11, nr, 4.4f);

  // Storefront awnings & shop sign facing 26th St and the plaza
  extCanopy(midX + 18.f, pad.z1 + 1.2f, y + 3.6f, 9.5f, 1.2f, 0x1e5a3a, nr);
  extCanopy(bx0 + 14.f, pad.z1 + 1.2f, y + 3.6f, 8.0f, 1.2f, 0x8a2424, nr);
  sign({midX + 10.f, y + 4.1f, pad.z1 + .15f}, {16.f, 0, 0}, {0, 2.0f, 0}, lm_south_banks_tStore, .08f);

  if (nr) {
    extRooftopKit(midX + 1.5f, bx1 - 1.5f, pad.z0 + 2.f, pad.z1 - 2.f, y + 22.5f, b.id + 29, nr);
    extRooftopKit(bx0 + 6.5f, bx0 + 23.5f, pad.cz - 8.f, pad.cz + 8.f, y + 40.f, b.id + 41, nr);
  }

  // ---- 2. EAST HALF: South Banks Civic Skate Plaza ----
  const float px0 = bx1 + 2.0f, px1 = pad.x1;  // ~77m x 53.6m open granite plaza
  const float pcx = (px0 + px1) * .5f, pcz = pad.cz;
  extPlaza(px0, px1, pad.z0, pad.z1, y + .03f, 0xa89f92, nr);
  const float py = y + .03f;

  // Monumental stone plaza entry marker on the south edge (26th St)
  extBox({pcx - 5.5f, py, pad.z1 - 2.2f}, {pcx + 5.5f, py + 2.35f, pad.z1 - 1.2f}, stone, SF_CONCRETE, nr);
  sign({pcx - 5.0f, py + .65f, pad.z1 - 1.18f}, {10.f, 0, 0}, {0, 1.45f, 0}, lm_south_banks_tSign, .08f);
  sign({pcx + 5.0f, py + .65f, pad.z1 - 2.22f}, {-10.f, 0, 0}, {0, 1.45f, 0}, lm_south_banks_tSign, .08f);

  // Raised brick-banked central terrace (classic Brooklyn Banks feel)
  const float tx0 = pcx - 14.f, tx1 = pcx + 14.f, tz0 = pcz - 10.f, tz1 = pcz + 6.f;
  const float th = 1.45f;
  extBox({tx0, py, tz0}, {tx1, py + th, tz1}, granite, SF_CONCRETE, nr);

  // Sloped red-brick banks on West, East, and North sides of the terrace
  const float bw = 4.2f;
  auto bankSlope = [&](vec3 a0, vec3 a1, vec3 b1, vec3 b0, vec3 ctr, vec3 half, float yaw) {
    m.st = brick;
    m.quad(a0, a1, b1, b0);
    if (nr) solid(SOL_WEDGE, ctr, half, yaw, py - .1f, py, py + th, SF_BRICK);
  };
  // West bank (rises +x from tx0-bw to tx0)
  bankSlope({tx0 - bw, py, tz1}, {tx0, py + th, tz1}, {tx0, py + th, tz0}, {tx0 - bw, py, tz0},
            {tx0 - bw * .5f, 0, (tz0 + tz1) * .5f}, {bw * .5f, 0, (tz1 - tz0) * .5f}, 0);
  // East bank (rises -x from tx1+bw to tx1)
  bankSlope({tx1, py + th, tz1}, {tx1 + bw, py, tz1}, {tx1 + bw, py, tz0}, {tx1, py + th, tz0},
            {tx1 + bw * .5f, 0, (tz0 + tz1) * .5f}, {bw * .5f, 0, (tz1 - tz0) * .5f}, PI);
  // North bank (rises +z from tz0-bw to tz0)
  bankSlope({tx0, py + th, tz0}, {tx1, py + th, tz0}, {tx1, py, tz0 - bw}, {tx0, py, tz0 - bw},
            {(tx0 + tx1) * .5f, 0, tz0 - bw * .5f}, {bw * .5f, 0, (tx1 - tx0) * .5f}, PI * .5f);

  // South granite stair set descending from the terrace + center grindable handrail
  const float sx0 = pcx - 5.5f, sx1 = pcx + 5.5f, sd = 4.2f;
  const int nSteps = 6;
  for (int i = 0; i < nSteps; i++) {
    float f0 = (float)i / nSteps, f1 = (float)(i + 1) / nSteps;
    float sy = py + th * (1.f - f0);
    extBox({sx0, py, tz1 + sd * f0}, {sx1, sy, tz1 + sd * f1}, stone, nr ? -1 : -1, false);
  }
  if (nr) {
    solid(SOL_WEDGE, {pcx, 0, tz1 + sd * .5f}, {sd * .5f, 0, (sx1 - sx0) * .5f}, -PI * .5f, py - .1f, py, py + th, SF_CONCRETE);
    // Flanking hubba ledges beside the stairs
    for (float s : {-1.f, 1.f}) {
      float hx = pcx + s * 6.0f;
      m.st = granite;
      m.quad({hx - .45f, py + .45f, tz1 + sd}, {hx + .45f, py + .45f, tz1 + sd}, {hx + .45f, py + th + .45f, tz1}, {hx - .45f, py + th + .45f, tz1});
      m.bbox({hx - .45f, py, tz1}, {hx + .45f, py + th + .45f, tz1 + .3f});
      solid(SOL_WEDGE, {hx, 0, tz1 + sd * .5f}, {sd * .5f, 0, .45f}, -PI * .5f, py, py + .45f, py + th + .45f, SF_CONCRETE);
      rail({{hx, py + th + .47f, tz1}, {hx, py + .47f, tz1 + sd}}, SF_CONCRETE, "South Banks Hubba");
    }
    // Center kinked stair handrail
    std::vector<vec3> hr{{pcx, py + th + .78f, tz1 - 1.2f}, {pcx, py + th + .78f, tz1 + .1f}, {pcx, py + .78f, tz1 + sd + .2f}};
    for (int i = 0; i < 2; i++) {
      pipeRail(hr[i], hr[i + 1], .034f, S(0xb8bcc0, M_METAL, .28f, 0, .9f), nullptr, 1.6f);
      rails.pop_back();
    }
    rail(hr, SF_METAL, "South Banks Rail");
  }

  // Grindable terrace ledges & perimeter plaza ledges
  extGrindLedge({tx0 + 1.5f, py + th, tz0 + 1.2f}, {tx1 - 1.5f, py + th + .52f, tz0 + 2.2f}, 0xc2b8a6, 0x3c4a4a, "Terrace Ledge", nr);
  extGrindLedge({px1 - 4.2f, py, pcz - 14.f}, {px1 - 3.0f, py + .54f, pcz + 12.f}, 0x9c958a, 0x3c4a4a, "Lexington Plaza Ledge", nr);
  extGrindLedge({px0 + 4.f, py, pad.z1 - 5.5f}, {pcx - 10.f, py + .50f, pad.z1 - 4.5f}, 0x9c958a, 0x3c4a4a, "Mercer Curb", nr);

  // Corner stone planters with autumn trees
  extPlanter({px0 + 2.5f, py, pad.z0 + 2.5f}, {px0 + 9.5f, py + .58f, pad.z0 + 7.5f}, 0xa89f92, b.id + 51, nr);
  extPlanter({px1 - 9.5f, py, pad.z0 + 2.5f}, {px1 - 2.5f, py + .58f, pad.z0 + 7.5f}, 0xa89f92, b.id + 53, nr);
  extPlanter({px1 - 9.5f, py, pad.z1 - 8.5f}, {px1 - 2.5f, py + .58f, pad.z1 - 3.0f}, 0xa89f92, b.id + 57, nr);

  if (!nr) return;

  // Plaza life: benches, payphone, trash cans, lanterns & warm sodium lights (<= 10 lights)
  for (float z : {pcz - 8.f, pcz + 4.f}) prop(PR_BENCH, {px1 - 5.5f, py, z}, PI * .5f);
  prop(PR_BENCH, {px0 + 11.f, py, pad.z1 - 6.8f}, 0);
  prop(PR_PHONE, {bx1 + 1.2f, py, pad.z1 - 3.5f}, 0);
  prop(PR_TRASH, {pcx + 8.5f, py, pad.z1 - 3.5f}, 0);
  for (vec2 lp : {vec2{px0 + 6.f, pcz - 14.f}, vec2{px1 - 6.f, pcz - 14.f}, vec2{px0 + 6.f, pcz + 14.f}, vec2{px1 - 6.f, pcz + 14.f}}) {
    prop(PR_LANTERN, {lp.x, py, lp.y});
    extWarmLight({lp.x, py + 3.8f, lp.y}, 15.f);
  }
  extWarmLight({pcx, py + th + 3.2f, pcz - 2.f}, 16.f);
  extWarmLight({midX + 18.f, y + 3.8f, pad.z1 + .8f}, 12.f);
}
