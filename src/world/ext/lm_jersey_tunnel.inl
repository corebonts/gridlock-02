// The reserved east-west alignment runs through pad.cz to the Hudson.
// No road graph link until the crossing and NJ landing are built.
inline static vec4 lm_tunnel_guide, lm_tunnel_closed;

void lm_jersey_tunnel_paint() {
  lm_tunnel_guide = gAtlas.add(512, 112, [](Paint &p) {
    p.all(0x164c3c);
    p.frame(0xecebdd, 4, 4);
    p.text("PALISADE TUNNEL", F_COND, 49, 256, 74, 0xffffff, 472);
    p.text("WEST   *   NEW JERSEY", F_HELV, 25, 256, 28, 0xf2eee2, 448);
  });
  lm_tunnel_closed = gAtlas.add(320, 96, [](Paint &p) {
    p.all(0xe78328);
    p.frame(0x201e1c, 4, 3);
    p.text("TUNNEL CLOSED", F_IMPACT, 40, 160, 59, 0x201e1c, 290);
    p.text("CONSTRUCTION ACCESS ONLY", F_COND, 17, 160, 23, 0x201e1c, 288);
  });
}

void lm_jersey_tunnel_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.x0 + 32, z = pad.cz, y = CURB + .025f;
  MB m = mb();
  Finish stone = S(0x938b7c, M_STONE, .87f, 0, .8f), steel = S(0x384043, M_METAL, .52f);
  extBox({pad.x0, CURB, pad.z0}, {pad.x1, y, pad.z1}, S(0x565450, M_ASPHALT, .9f), SF_CONCRETE, nr);
  // Twin bores, capped in corrugated steel behind a deep concrete lintel.
  for (float dz : {-11.f, 0.f, 11.f}) extBox({x - 30, y, z + dz - 1}, {x, 8, z + dz + 1}, stone, SF_CONCRETE, nr);
  extBox({x - 30, 6, z - 12}, {x, 10, z + 12}, stone, SF_CONCRETE, nr);
  sign({x + .04f, 6.35f, z + 8}, {0, 0, -16}, {0, 3.3f, 0}, lm_tunnel_guide, .2f);
  for (float s : {-1.f, 1.f}) {
    float q = z + s * 5.5f;
    extBox({x - 30, y, q - 4.5f}, {x - 13, 6, q + 4.5f}, S(0x303535, M_CORRUGATE, .78f), SF_METAL, nr);
    extBox({x + 6, y, q - 4.5f}, {x + 6.6f, 1.3f, q + 4.5f}, stone, SF_CONCRETE, nr);
    for (int i = -4; i <= 4; ++i) {
      m.st = S(i % 2 ? 0xd75c1b : 0xe6d9bb, M_PAINT, .72f);
      m.box({x + 6.62f, .78f, q + i}, {.035f, .46f, .49f});
    }
    m.st = steel;
    for (float d : {-1.65f, 1.65f}) m.box({x + 6.3f, 2, q + d}, {.07f, 1, .07f});
    sign({x + 6.42f, 1.55f, q + 2.55f}, {0, 0, -5.1f}, {0, 1.5f, 0}, lm_tunnel_closed, .21f);
    extGrindLedge({x, y, z + s * 11 - .55f}, {pad.x1 - 15, 1.08f, z + s * 11 + .55f}, 0x857f76, 0x595854, "Tunnel Wall", nr);
    // Brick exhaust towers with banks of black louvres.
    float a = z + s * 17;
    extFacadeBox(x - 27, x - 10, a - 5, a + 5, y, 25, 0x823f32, M_BRICK, 0, 0xb7ab98, b.id, nr, 2);
    for (int j = 0; j < 8; ++j) {
      m.st = steel;
      m.box({x - 9.85f, 15 + j * 1.1f, a}, {.23f, .38f, 3.8f});
      m.box({x - 18.5f, 15 + j * 1.1f, a + s * 5.18f}, {7, .38f, .25f});
    }
    if (!nr) continue;
    for (int i = 0; i < 9; ++i) {
      float u = x + 13 + i * 11;
      line(u, q, u + 5, q, .15f, 0xdedacc, y + .012f);
      prop(PR_CONE, {u, y, z + s * (1 + i * .7f)});
    }
    line(x, z + s * .18f, pad.x1 - 2, z + s * .18f, .15f, 0xe6ac22, y + .012f);
    for (float u : {x - 9, x - 3}) {
      m.st = S(0xffbe71, M_GLOW, .4f, .63f);
      m.box({u, 5.9f, q}, {.24f, .1f, 2});
      extWarmLight({u, 4.7f, q}, 11);
    }
    for (float u : {x + 28, x + 72}) prop(PR_LAMP, {u, y, z + s * 12.5f}, s * PI / 2);
    prop(PR_CRASHBARREL, {pad.x1 - 14, y, z + s * 11});
  }
  extFacadeBox(x + 14, x + 43, z - 23, z - 14, y, 6, 0x9d8164, M_FACADE, 0, 0xa19585, b.id, nr, 1);
  sign({x + 21, 1.75f, z - 13.8f}, {15, 0, 0}, {0, 3.5f, 0}, lm_tunnel_closed, .15f);
  indStacks({x + 16, y, z + 15}, 4, 2, 2, 41, nr);
  indHighMastLight({x + 7, y, z + 20}, 16, nr);
  for (float q : {-17.f, 17.f}) {
    extBox({x + 83, y, z + q - 1}, {x + 94, 3, z + q + 1}, S(0x836953, M_WOOD, .9f), SF_WOOD, nr);
    if (nr) prop(PR_SAWHORSE, {x + 80, y, z + q});
  }
}
