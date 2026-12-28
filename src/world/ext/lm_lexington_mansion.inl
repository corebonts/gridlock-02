// ============================================================================
//  Extension Landmark: LEXINGTON HOUSE
//  Block: (ALEX, 68) — LEX to 3AV, 68th to 69th St
// ============================================================================

inline static vec4 lm_lexington_mansion_tSign;

void lm_lexington_mansion_paint() {
  auto &A = gAtlas;
  lm_lexington_mansion_tSign = A.add(512, 96, [](Paint &p) {
    p.all(0x18382d);
    p.frame(0xb08d56, 5, 4);
    p.text("LEXINGTON HOUSE", F_COPPER, 42, 256, 54, 0xf6dfb4, 470);
  });
}

void lm_lexington_mansion_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);

  mansionGrounds(pad, nr, lm_lexington_mansion_tSign);
  // Federal brick house with two low service wings and paired chimney stacks.
  mansionWing(pad, nr, 0, 0, 9, 3, 0x884638, 0x49443f, 3);
  for (float s : {-1.f, 1.f}) {
    mansionWing(pad, nr, s * 22, -4, 3, 2, 0x945a44, 0x49443f, 2);
    const vec3 c{pad.cx + s * 13, CURB + 12, pad.cz - 12};
    extBox(c, c + vec3{1.4f, 5, 2}, S(0x884638, M_BRICK, .9f), SF_BRICK, nr);
    extBox(c + vec3{-.15f, 5, -.15f}, c + vec3{1.55f, 5.3f, 2.15f}, S(0xc9bfa8, M_STONE, .85f), -1, nr);
  }
  extCanopy(pad.cx, pad.cz + 1.5f, CURB + 4.25f, 3, 1.6f, 0x1e5037, nr);
}

// Shared by the three residential landmarks. The main door sits at the pad
// centre, with a clear approach from the south and parking on its east side.
void mansionGrounds(const ExtPad &p, bool nr, vec4 plaque) {
  const float x = p.cx, z = p.cz;
  MB m = mb();
  const Finish stone = S(0xbeb39b, M_STONE, .83f, 0, .8f);
  const Finish iron = S(0x24282a, M_METAL, .42f, 0, .6f);
  m.st = S(0x77803c, M_GRASS, .95f);
  m.quad({x - 49, CURB + .014f, p.z1}, {x + 49, CURB + .014f, p.z1},
         {x + 49, CURB + .014f, p.z0}, {x - 49, CURB + .014f, p.z0});
  extPlaza(x - 18, x + 18, z, z + 18, CURB + .03f, 0x9c958a, nr);
  extPlaza(x - 7, x + 7, z + 18, p.z1, CURB + .03f, 0x9c958a, nr);
  for (float s : {-1.f, 1.f}) {
    // Pre-war apartments maintain the avenue street walls.
    float a = x + s * 61.5f;
    extFacadeBox(a - 12, a + 12, p.z0 + .5f, p.z1 - .5f, CURB, CURB + (s < 0 ? 23 : 29),
                 s < 0 ? 0x9c7858 : 0x834739, M_FACADE, 2, 0xc9bfa8, int(a), nr, .8f, true);
    extRooftopKit(a - 12, a + 12, p.z0 + 1, p.z1 - 1, CURB + (s < 0 ? 23.55f : 29.55f), int(a), nr);
    // Box hedges frame a double row of autumn trees.
    a = x + s * 33;
    for (float dz : {5.f, 20.f}) {
      extBox({a - 12, CURB, z + dz}, {a + 12, CURB + .92f, z + dz + 1.2f},
             S(0x415632, M_GRASS, .93f), SF_GRASS, nr);
      for (float dx : {-8.f, 0.f, 8.f})
        extPlanter({a + dx - 1.4f, CURB, z + dz - 4}, {a + dx + 1.4f, CURB + .5f, z + dz - 1.2f},
                   0xb8ae9c, int(a + dx + dz), nr);
    }
    a = x + s * 28;
    extBox({a - 20, CURB, z + 25}, {a + 20, CURB + .62f, z + 25.55f}, stone, -1, nr);
    if (nr) solidBox({a - 20, CURB, z + 25}, {a + 20, CURB + 1.83f, z + 25.55f}, SF_METAL);
    extBox({a - 20, CURB + 1.73f, z + 25.1f}, {a + 20, CURB + 1.83f, z + 25.42f}, iron, -1, nr);
    if (nr) {
      // Open iron pickets along the front wall.
      m.st = iron;
      for (int i = -49; i <= 49; ++i)
        m.box({a + i * .4f, CURB + 1.24f, z + 25.26f}, {.035f, .68f, .035f});
    }
    a = x + s * 8;
    extBox({a - .62f, CURB, z + 24.7f}, {a + .62f, CURB + 2.55f, z + 25.9f}, stone, SF_CONCRETE, nr);
    m.st = iron;
    m.box({a, CURB + 2.6f, z + 25.3f}, {.73f, .11f, .73f});
    m.st = S(0xffdb94, M_GLOW, .42f, .6f);
    m.box({a, CURB + 3, z + 25.3f}, {.24f, .3f, .24f});
    if (nr) extWarmLight({a, CURB + 3, z + 25.3f}, 9);
  }
  // Oak doors, polished brass handles and a backlit transom.
  vec3 o{x, CURB, z};
  m.st = stone;
  m.box(o + vec3{0, 1.95f, .13f}, {1.86f, 1.95f, .22f});
  m.st = S(0x321f18, M_WOOD, .82f);
  m.box(o + vec3{0, 1.5f, .35f}, {1.45f, 1.5f, .08f});
  if (nr) for (float s : {-1.f, 1.f}) {
    m.st = S(0x603824, M_WOOD, .86f);
    for (float y : {.8f, 2.2f}) m.box(o + vec3{s * .73f, y, .43f}, {.54f, .57f, .04f});
    m.st = S(0xc69744, M_METAL, .25f, 0, .85f);
    m.box(o + vec3{s * .13f, 1.37f, .48f}, {.04f, .28f, .07f});
    extWarmLight(o + vec3{s * 2.3f, 3.1f, 1.5f}, 8);
  }
  m.st = S(0xffd393, M_GLOW, .43f, .5f);
  m.box(o + vec3{0, 3.17f, .36f}, {1.44f, .13f, .045f});
  sign(o + vec3{-1.6f, 3.32f, .38f}, {3.2f, 0, 0}, {0, .57f, 0}, plaque, .12f);
  m.st = iron;
  m.box(o + vec3{11.5f, 1.27f, 25.44f}, {2.56f, .52f, .14f});
  sign(o + vec3{9, .8f, 25.6f}, {5, 0, 0}, {0, .94f, 0}, plaque, .1f);
}

// A bay is 3.6 m wide. A zero roof rise gives a flat limestone parapet.
void mansionWing(const ExtPad &p, bool nr, float dx, float dz, int bays, int floors, unsigned wall, unsigned roof, float rise) {
  const float x = p.cx + dx, z = p.cz + dz, w = bays * 1.8f, h = CURB + floors * 4.2f;
  MB m = mb();
  const Finish stone = S(0xd8d0be, M_STONE, .82f, 0, .8f);
  extBox({x - w, CURB, z - 20}, {x + w, h, z}, S(wall, rise ? M_BRICK : M_STONE, .89f), SF_BRICK, nr);
  m.st = stone;
  m.box({x, h, z - 10}, {w + .34f, .29f, 10.34f});
  m.box({x, CURB + .28f, z - 10}, {w + .1f, .28f, 10.1f});
  const float e = h + .29f, t = e + rise, r = w - rise * .55f, d = 10 - rise * .55f;
  m.st = S(roof, M_ROOF, .95f);
  vec3 top[] = {{x - r, t, z - 10 + d}, {x + r, t, z - 10 + d}, {x + r, t, z - 10 - d}, {x - r, t, z - 10 - d}};
  vec3 low[] = {{x - w, e, z}, {x + w, e, z}, {x + w, e, z - 20}, {x - w, e, z - 20}};
  if (rise > 0) {
    for (int i = 0; i < 4; ++i) {
      int j = (i + 1) % 4;
      m.quad(low[i], low[j], top[j], top[i]);
    }
    m.quad(top[0], top[1], top[2], top[3]);
  } else {
    m.box({x, e, z - 10}, {w - .5f, .04f, 9.5f});
  }
  for (int side = 0; side < 4; ++side) {
    vec3 dir = norm(low[(side + 1) % 4] - low[side]);
    MB f = facade({low[side].x, CURB, low[side].z}, dir, cross(dir, vec3{0, 1, 0}));
    int n = side % 2 ? 5 : bays;
    float pitch = side % 2 ? 4.f : 3.6f;
    for (int row = 0; row < floors; ++row) {
      for (int i = 0; i < n; ++i) {
        if (dx == 0 && !side && !row && i == n / 2) continue;
        float a = (i + .5f) * pitch, y = 2.12f + row * 4.2f;
        f.st = S(0xffffff, M_WINDOW, .1f);
        float u = 4.f * (side * 16 + i), v = row * 4.f;
        f.quadUV({a - .81f, y - 1.18f, .045f}, {a + .81f, y - 1.18f, .045f},
                 {a + .81f, y + 1.18f, .045f}, {a - .81f, y + 1.18f, .045f}, {u, v, u + 1.62f, v + 2.36f});
        if (!nr) continue;
        f.st = stone;
        for (float dy : {-1.25f, 1.25f}) f.box({a, y + dy, .08f}, {1, .09f, .15f});
        f.box({a, y, .06f}, {.035f, 1.18f, .035f});
        f.box({a, y, .06f}, {.81f, .035f, .035f});
      }
    }
  }
}
