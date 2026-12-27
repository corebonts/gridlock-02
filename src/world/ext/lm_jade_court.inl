// Jade Court, 30th & Madison. A Chinese merchants' association maintains
// the open pavilion between two rows of old walk-ups.
inline static vec4 lm_jade_court_plate;
void lm_jade_court_paint() {
  lm_jade_court_plate = gAtlas.add(384, 96, [](Paint &p) {
    p.all(0x78211d);
    p.frame(0xd79c43, 4, 3);
    p.text("JADE COURT", F_COPPER, 48, 192, 59, 0xffdc89, 350);
    p.text("MERCHANTS ASSOCIATION   *   1968", F_COND, 16, 192, 21, 0xffe6b1, 352);
  });
}

void lm_jade_court_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.cx, z = pad.cz, y = CURB + .025f;
  extPlaza(pad.x0, pad.x1, pad.z0, pad.z1, y, 0xad9b83, nr);
  MB m = mb();
  Finish red = S(0x91251c, M_WOOD, .76f), gold = S(0xd2963a, M_METAL, .43f), green = S(0x23544a, M_ROOF, .48f);
  Finish granite = S(0xbab1a1, M_STONE, .9f), iron = S(0x272529, M_METAL, .51f);
  for (int s : {-1, 1}) {
    unsigned brick[] = {0x963c2b, 0x985e46, 0xb38254, 0x7d4637};
    for (int i = 0; i < 4; ++i) {
      float a = x + s * (25 + 13.5f * i), h = 16 + 3.4f * ((i * 3 + s + 6) % 5);
      extFacadeBox(a - 6.7f, a + 6.7f, z - 21, z + 21, y, h, brick[(i + s + 4) % 4], M_FACADE, i, 0xb89c7b, b.id + i + s, nr, 4.6f);
      if (nr && (i & 1)) extRooftopKit(a - 6, a + 6, z - 20, z + 20, h + .55f, b.id + i, true);
      auto shop = [&](vec3 p, vec3 right, vec3 out, int j) {
        MB f = facade(p, right, out);
        f.st = iron;
        f.box({0, 2.2f, .19f}, {6.35f, 2.2f, .08f});
        decal(f, {-6.3f, 3.01f, .29f}, {12.6f, 0, 0}, {0, 1.34f, 0}, lm_lantern_shop[4 + j], .28f);
        f.st = j % 2 ? red : green;
        f.quad({-6.3f, 2.42f, 2}, {6.3f, 2.42f, 2}, {6.3f, 2.97f, .26f}, {-6.3f, 2.97f, .26f});
        f.box({0, 2.31f, 2}, {6.3f, .11f, .05f});
        if (!nr) return;
        f.st = S(0x476166, M_PANE, .2f, .14f);
        f.box({0, 1.38f, .29f}, {6.15f, 1.08f, .04f});
        for (int k : {-2, -1, 1, 2}) decal(f, {k * 2.48f - 1.17f, .49f, .34f}, {2.34f, 0, 0}, {0, 1.67f, 0}, lm_lantern_window[4 + j], .2f);
        f.st = gold;
        for (int k = -3; k < 3; ++k) f.box({(k + .5f) * 2.48f, 1.27f, .36f}, {.04f, 1.27f, .04f});
        f.box({0, 1.27f, .36f}, {.045f, 1.27f, .04f});
      };
      for (int t : {-1, 1}) {
        int j = (i + s + t + 4) % 4;
        shop({a, y, z + t * 21}, {float(t), 0, 0}, {0, 0, float(t)}, j);
        if (nr && i == 2) {
          MB front = facade({a, y, z + t * 21}, {float(t), 0, 0}, {0, 0, float(t)});
          fireEscape(front, -3, 6, 5, 3, 3.4f, b.id + i);
        }
      }
      if (i == 0 || i == 3)
        for (int k = -1; k <= 1; ++k) {
          float t = i == 0 ? -s : s;
          shop({a + t * 6.7f, y, z + 13.5f * k}, {0, 0, -t}, {t, 0, 0}, (k + i + s + 4) % 4);
        }
    }
    for (int t : {-1, 1}) {
      float a = x + s * 13.4f, c = z + t * 14;
      extPlanter({a - 1.6f, y, c - 2}, {a + 1.6f, y + .65f, c + 2}, 0x887568, b.id + s + 3 * t, nr);
      if (nr) {
        prop(PR_LANTERN, {a, y, c + 4 * t});
        prop(PR_FRUITSTAND, {a, y, z + t * 6}, s * PI / 2);
        prop(PR_CRATES, {a, y, z + t * 8}, 0);
        prop(PR_CAFE_TABLE, {x + 4 * s, y, z + 16 * t});
        for (float dx : {-1.f, 1.f}) prop(PR_CHAIR, {x + 4 * s + dx, y, z + 16 * t}, dx > 0 ? PI : 0);
        extWarmLight({a, 4, c}, 12);
      }
    }
    extGrindLedge({x + 10 * s - .42f, y, z - 6}, {x + 10 * s + .42f, y + .54f, z + 6}, 0x938574, 0x443d38, "Jade Bench", nr);
  }

  // Octagonal timber frame. Each of the two tiled roofs flares at the
  // corners, with an exposed ridge and a gold edge above the lanterns.
  auto polar = [&](int i, float r, float h) {
    float a = (i + .5f) * TAU / 8;
    return vec3{x + r * cosf(a), h, z + r * sinf(a)};
  };
  for (int i = 0; i < 8; ++i) {
    vec3 a = polar(i, 6, 0), c = polar(i + 1, 6, 0);
    m.st = granite;
    m.cyl(a, a + vec3{0, .85f, 0}, .68f, .53f, 8);
    m.st = red;
    m.cyl(a + vec3{0, .8f, 0}, a + vec3{0, 6, 0}, .33f, .33f, 12);
    strut(m, a + vec3{0, 5.1f, 0}, c + vec3{0, 5.1f, 0}, .42f, .75f);
    if (nr) solid(SOL_CYL, a, {.49f, 0, .49f}, 0, 0, 6, 6, SF_WOOD);
    for (float h : {1.f, 4.6f, 5.52f}) {
      m.st = gold;
      m.cyl(a + vec3{0, h, 0}, a + vec3{0, h + .14f, 0}, .39f, .39f, 10);
    }
    for (int layer = 0; layer < 2; ++layer) {
      float r = layer ? 6 : 9, h = layer ? 9.5f : 5.8f;
      auto edge = [&](float t, float u) {
        vec3 p = lerp(polar(i, r, 0), polar(i + 1, r, 0), t);
        p = lerp(p, vec3{x, 0, z}, u * (layer ? .96f : .62f));
        p.y = h + (1 - u) * .8f * (2 * t - 1) * (2 * t - 1) + u * (1.3f + 2.35f * u);
        return p;
      };
      int slices = nr ? 12 : 4;
      for (int j = 0; j < slices; ++j) {
        float t = float(j) / slices, b = float(j + 1) / slices;
        for (int k = 0; k < 3; ++k) {
          float u = k / 3.f, v = (k + 1) / 3.f;
          vec3 l = edge(t, u), r0 = edge(b, u), l1 = edge(t, v), r1 = edge(b, v);
          m.st = green;
          m.quad(l, l1, r1, r0);
          m.st = red;
          vec3 drop{0, .13f, 0};
          m.quad(l - drop, r0 - drop, r1 - drop, l1 - drop);
          if (nr || !j) {
            m.st = j ? S(0x477462, M_METAL, .46f) : gold;
            float w = j ? .075f : .23f;
            strut(m, l, l1, w, w);
          }
        }
        m.st = gold;
        strut(m, edge(t, 0), edge(b, 0), .21f, .19f);
      }
    }
    vec3 lamp = polar(i, 7.5f, 4.68f);
    m.st = iron;
    m.cyl(lamp, lamp + vec3{0, 2, 0}, .04f, .04f, 5);
    m.st = S(0xc73216, M_GLOW, .5f, .54f);
    m.ball(lamp, {.46f, .65f, .46f}, nr ? 12 : 6, nr ? 8 : 4);
    m.st = gold;
    m.cyl(lamp - vec3{0, .59f, 0}, lamp - vec3{0, 1, 0}, .08f, .13f, 6);
    if (nr && i % 2) extWarmLight(lamp, 10, {1.2f, .53f, .21f});
  }
  m.st = red;
  m.cyl({x, 8, z}, {x, 10, z}, 4, 4, 8);
  m.st = gold;
  m.ball({x, 13.4f, z}, {.5f, .63f, .5f}, 10, 6);
  m.cyl({x, 13, z}, {x, 15, z}, .19f, .03f, 8);
  for (int s : {-1, 1}) {
    m.box({x, 4.88f, z + s * 5.87f}, {2.15f, .59f, .09f});
    sign({x - s * 2.1f, 4.35f, z + s * 5.98f}, {s * 4.2f, 0, 0}, {0, 1.05f, 0}, lm_jade_court_plate, .26f);
  }
  if (nr) solidBox({x - 5.8f, 4.35f, z - 5.8f}, {x + 5.8f, 10, z + 5.8f}, SF_WOOD);
}
