// East Side Steam. The truck lane between the turbine and boiler halls runs north-south.
inline static vec4 lm_east_steam_name, lm_east_steam_warning;
void lm_east_steam_paint() {
  lm_east_steam_name = gAtlas.add(512, 112, [](Paint& p) {
    p.all(0x302d28);
    p.frame(0xdcb279, 5, 4);
    p.text("EAST SIDE STEAM", F_ROCK, 51, 256, 69, 0xf5dfb0, 482);
    p.text("CON-POWER   *   STATION 37", F_COND, 23, 256, 23, 0xeead46, 455);
  });
  lm_east_steam_warning = gAtlas.add(256, 64, [](Paint& p) {
    p.all(0xe4aa37);
    p.frame(0x25231f, 4, 3);
    p.text("TRUCK ENTRANCE", F_COND, 27, 128, 41, 0x211e19, 230);
    p.text("CLEARANCE  20 FT", F_HELV, 14, 128, 16, 0x211e19, 224);
  });
}
void lm_east_steam_build(const Block& b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.cx, z = pad.cz, y = CURB + .02f;
  const vec3 o{x, y, z};
  MB m = mb();
  auto box = [&](vec3 a, vec3 c, Finish f, int surf = -1) { extBox(o + a, o + c, f, surf, nr); };
  const auto iron = S(0x383939, M_METAL, .55f), stone = S(0xb8a786, M_STONE, .87f), yellow = S(0xe7a735, M_PAINT);
  extPlaza(pad.x0, pad.x1, pad.z0, pad.z1, y, 0x7d7770, nr);
  // Tall steel-sash windows and brick pilasters facing both cross streets.
  auto hall = [&](float a, float c, int bays, float h) {
    float end = a + bays * 8;
    extFacadeBox(x + a, x + end, z - 24, z + c, y, y + h, 0x813e2e, M_BRICK, 0, 0x997d66, b.id, nr, 3);
    for (float s : {-1.f, 1.f}) {
      float f = s > 0 ? c : -24;
      for (int i = 0; i < bays; i++) {
        float u = a + 4 + 8 * i;
        box({u - 3, 4, f - .2f}, {u + 3, h - 3, f + .2f}, S(0x36474a, M_CURTAIN, .23f));
        box({u - 3.2f, 3.8f, f - .35f}, {u + 3.2f, 4.2f, f + .35f}, stone);
        box({u - 4, 2, f - .32f}, {u - 3.45f, h - 1, f + .32f}, S(0x924735, M_BRICK));
        if (!nr) continue;
        for (float v = 7; v < h - 3; v += 3) box({u - 3, v, f - .28f}, {u + 3, v + .12f, f + .28f}, iron);
        for (float v : {-1.f, 1.f}) box({u + v, 4, f - .27f}, {u + v + .12f, h - 3, f + .27f}, iron);
      }
    }
  };
  hall(-73, 14, 5, 21);
  hall(1, 9, 9, 29);
  box({14, 13, 9.4f}, {60, 23, 9.9f}, iron);
  sign(o + vec3{14, 13, 9.94f}, {46, 0, 0}, {0, 10, 0}, lm_east_steam_name, .1f);
  // Two tapered stacks rise out of the boiler hall, with maintenance bands and obstruction lights.
  for (float a : {17.f, 57.f}) {
    vec3 p = o + vec3{a, 29, -9};
    int n = nr ? 28 : 12;
    m.st = S(0x833e2e, M_BRICK, .9f);
    m.cyl(p, p + vec3{0, 62, 0}, 5, 2.7f, n, true);
    if (nr) solid(SOL_CYL, p, {5, 0, 5}, 0, p.y, p.y + 62, p.y + 62, SF_BRICK);
    for (float h : {5.f, 19.f, 33.f, 47.f, 56.f, 60.f}) {
      float r = 5.16f - 2.3f * h / 62;
      m.st = h >= 56 ? stone : iron;
      m.cyl(p + vec3{0, h, 0}, p + vec3{0, h + (h >= 56 ? 1.8f : .44f), 0}, r, r, n, true);
    }
    m.st = iron;
    m.cyl(p + vec3{0, 62, 0}, p + vec3{0, 62.2f, 0}, 2.75f, 2.75f, n, true);
    if (nr) {
      m.st = S(0xe02a18, M_GLOW, .4f, .78f);
      for (float s : {-1.f, 1.f}) m.ball(p + vec3{s * 2.6f, 62.45f, 0}, {.24f, .32f, .24f}, 8, 5);
    }
  }
  // Pipe bridges keep the full width of the truck lane clear.
  for (float c : {-13.f, 6.f}) {
    box({-33, 6.6f, c - 2}, {1, 7, c + 2}, iron, SF_METAL);
    for (float a : {-30.f, -2.f}) {
      box({a - .35f, 0, c - .35f}, {a + .35f, 6.6f, c + .35f}, iron, SF_METAL);
      for (float h : {.4f, 1.2f}) box({a - .37f, h, c - .37f}, {a + .37f, h + .35f, c + .37f}, yellow);
      if (nr) extWarmLight(o + vec3{a, 6, c}, 16);
    }
    for (int i = -1; i <= 1; i++) {
      vec3 p = o + vec3{-33, 7.65f, c + 1.3f * i};
      m.st = S(i ? 0x958e81 : 0xb06330, M_METAL, .45f);
      m.cyl(p, p + vec3{34, 0, 0}, .58f, .58f, nr ? 14 : 7, true);
      if (nr)
        for (int j = 3; j < 34; j += 5) {
          m.st = iron;
          m.cyl(p + vec3{float(j), 0, 0}, p + vec3{j + .22f, 0, 0}, .68f, .68f, 12, true);
        }
    }
    float s = c > 0 ? 1.f : -1.f;
    box({-20, 6.5f, c + 2 * s - .16f}, {-12, 8.5f, c + 2 * s + .16f}, iron);
    sign(o + vec3{-16 - 4 * s, 6.5f, c + 2.18f * s}, {8 * s, 0, 0}, {0, 2, 0}, lm_east_steam_warning, .2f);
  }
  for (float a : {-24.f, -8.f}) box({a, .01f, -26}, {a + .15f, .025f, 26}, yellow);
  for (float a : {12.f, 37.f, 62.f}) {
    box({a - 5, 0, 9}, {a + 5, 6, 9.6f}, S(0x484947, M_CORRUGATE), SF_METAL);
    extCanopy(x + a, z + 11, 6.4f, 6, 2, 0x374245, nr);
    if (nr) {
      extWarmLight(o + vec3{a, 5, 12}, 14);
      for (float s : {-1.f, 1.f}) prop(PR_BOLLARD, o + vec3{a + 5 * s, 0, 12}, 0);
    }
    extGrindLedge(o + vec3{a - 8, 0, 17}, o + vec3{a + 8, .56f, 18}, 0x887f73, 0x473e36, "Boiler Row", nr);
  }
  extGrindLedge(o + vec3{-70, 0, 19}, o + vec3{-36, .48f, 20}, 0x998e81, 0xae7635, "Turbine Run", nr);
}
