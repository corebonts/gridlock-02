// Hudson Cove, Palisade Heights. Local +x runs from River Road out to the
// Music Pier, +z runs south along the boards. Heights start at sidewalk level.
struct OceanCity {
  Kit &k;
  bool nr;
  vec3 o;
  MB m;
  OceanCity(Kit &kit, bool nearView)
      : k(kit), nr(nearView), o{-1252, terrainY(-1252, -1162) + CURB, -1162}, m(kit.mb()) {
    m.X = mTrans(o);
  }

  inline static vec4 gate, music, tickets, closed, mural, fascia[5];
  static constexpr unsigned colors[] = {0x9d3028, 0x184563, 0x287067, 0x9d4c23, 0x663344};
  const Finish cream = S(0xf1e5c9, M_WOOD, .88f), navy = S(0x163951, M_METAL, .46f, 0, .5f),
               gold = S(0xd89a36, M_METAL, .42f, 0, .55f), bulb = S(0xffde90, M_GLOW, .42f, .67f),
               timber = S(0x634936, M_WOOD, .91f);

  static void paint() {
    gate = gAtlas.add(512, 144, [](Paint &p) {
      p.all(0x12304a);
      p.frame(0xefbd5c, 5, 3);
      for (float x : {54.f, 458.f}) {
        p.disc(0xf6ae4b, x, 89, 29);
        for (int j = 0; j < 4; ++j) p.fill(0x12304a, x - 30, 60 + j * 6, 60, 3);
        for (int j = 0; j < 3; ++j) p.line(0x8ccac1, x - 31 + 6*j, 54 - 7*j, x + 31 - 6*j, 54 - 7*j, 3);
      }
      p.text("OCEAN CITY", F_IMPACT, 76, 256, 91, 0xfff0cc, 320);
      p.text("B O A R D W A L K", F_ROCK, 32, 256, 32, 0xffbb4e, 313);
    });
    auto plaque = [](const char *name, unsigned color) {
      return gAtlas.add(320, 80, [=](Paint &p) {
        p.all(color);
        p.frame(0xf4c26c, 4, 3);
        p.text(name, F_COPPER, 46, 160, 40, 0xffedcc, 298);
      });
    };
    music = plaque("MUSIC PIER", 0x155655);
    tickets = plaque("TICKETS", 0x96281d);
    closed = plaque("RIDES CLOSED FOR FALL", 0x192f44);
    mural = gAtlas.add(512, 224, [](Paint &p) {
      p.all(0xdf7640);
      p.disc(0xfac870, 391, 119, 88);
      p.fill(0x34787a, 0, 0, 512, 92);
      for (int j = 0; j < 5; ++j) {
        p.fill(0x83b4a0, 315 + 10*j, 85 - j*7, 152 - 20*j, 3);
        float x = 278 + j * 32, y = 172 + 12*sinf(j * 2.f);
        p.line(0x203441, x - 10, y + 3, x, y - 2, 3);
        p.line(0x203441, x, y - 2, x + 10, y + 5, 3);
      }
      p.fill(0x173749, 0, 0, 512, 47);
      p.text("GREETINGS FROM", F_ROCK, 24, 132, 170, 0xffebc3, 224);
      p.text("OCEAN CITY", F_IMPACT, 82, 189, 103, 0xffefce, 344, 0, 0x173749, 8);
      p.text("PALISADE HEIGHTS   *   NEW JERSEY", F_COND, 26, 256, 25, 0xffcf78, 462);
      p.frame(0xffe6bc, 5, 6);
    });
    const char *names[] = {"PENNY PALACE", "SALTWATER TAFFY", "SHORELINE PIZZA", "BOARDWALK FRIES", "SAND DOLLAR"};
    const char *subs[] = {"ARCADE   *   25 CENT PLAY", "PULLED FRESH DAILY", "SLICES   *   SODA", "CUT BY HAND   *   $2", "SOUVENIRS   *   FILM"};
    for (int i = 0; i < 5; ++i) {
      fascia[i] = gAtlas.add(384, 96, [=](Paint &p) {
        p.all(colors[i]);
        p.frame(0xffdf96, 3, 2);
        p.text(names[i], i % 2 ? F_ROCK : F_IMPACT, 47, 192, 62, 0xfff4cd, 356);
        p.text(subs[i], F_COND, 20, 192, 21, 0xffce73, 342);
      });
    }
  }

  void box(vec3 lo, vec3 hi, Finish f, int surf = -1) {
    m.st = f;
    m.bbox(lo, hi);
    if (nr && surf >= 0) k.solidBox(o + lo, o + hi, surf);
  }
  // Centred on the face, looking out towards the river (+1) or road (-1).
  void lettering(vec3 c, float w, float h, vec4 uv, float face = 1) {
    vec3 r{0, 0, -w * face}, u{0, h, 0};
    k.sign(o + c - (r + u) * .5f, r, u, uv, .22f);
  }
  void globe(vec3 p, float r) {
    m.st = bulb;
    m.ball(p, {r, r, r}, r < .1f ? 5 : 8, r < .1f ? 3 : 5);
  }

  void deck(float x0, float x1, float z0, float z1) {
    // One collision surface per span. Map one 14 cm shader plank onto each
    // board and stagger the butt joints over the joists.
    box({x0, -.54f, z0}, {x1, nr ? -.022f : 0.f, z1}, nr ? timber : S(0xa58868, M_WOOD, .9f));
    if (!nr) return;
    k.solidBox(o + vec3{x0, -.54f, z0}, o + vec3{x1, 0, z1}, SF_WOOD);
    Rng r(2002);
    int rows = int(roundf((z1 - z0) / .24f));
    for (int j = 0; j < rows; ++j) {
      float a = lerp(z0, z1, float(j) / rows), b = lerp(z0, z1, float(j + 1) / rows) - .012f;
      for (float x = x0; x < x1;) {
        float e = std::min(x1, x + (x == x0 ? 2.f + j % 4 : 5.f));
        m.st = S(rgb(0xa98969) * r.r(.88f, 1.06f), M_WOOD, .91f);
        m.quadUV({x, 0, b}, {e - .01f, 0, b}, {e - .01f, 0, a}, {x, 0, a},
                 {x, j*.14f + .003f, e, (j+1)*.14f - .003f});
        x = e;
      }
    }
    for (float x = x1 - .6f; x > std::max(x0, 7.f); x -= 5) {
      m.st = timber;
      m.bbox({x - .17f, -.94f, z0}, {x + .17f, -.52f, z1});
      int n = int(ceilf((z1 - z0) / 5));
      for (int j = 0; j <= n; ++j) {
        float z = lerp(z0 + .5f, z1 - .5f, float(j) / n);
        m.st = timber;
        m.cyl({x, RIVERBED - o.y, z}, {x, -.76f, z}, .26f, .23f, 7, false);
        m.st = navy;
        m.cyl({x, -1.6f, z}, {x, -1.4f, z}, .26f, .26f, 7, false);
        if (j == 0 || j == n || x == x1 - .6f)
          k.solidBox(o + vec3{x - .24f, RIVERBED - o.y, z - .24f}, o + vec3{x + .24f, -.54f, z + .24f}, SF_WOOD);
      }
    }
  }

  void fence(vec3 a, vec3 b) {
    m.st = cream;
    strut(m, a + vec3{0, 1.1f, 0}, b + vec3{0, 1.1f, 0}, .16f, .12f);
    if (!nr) return;
    strut(m, a + vec3{0, .44f, 0}, b + vec3{0, .44f, 0}, .1f, .1f);
    int n = int(ceilf(len(b - a) / 2.5f));
    for (int i = 0; i <= n; ++i) m.box(lerp(a, b, float(i) / n) + vec3{0, .59f, 0}, {.087f, .59f, .087f});
    vec3 pad{.08f, 0, .08f};
    k.solidBox(o + a - pad, o + b + pad + vec3{0, 1.16f, 0}, SF_WOOD, true);
    k.rail({o + a + vec3{0, 1.16f, 0}, o + b + vec3{0, 1.16f, 0}}, SF_WOOD, "Boardwalk Rail");
  }

  void promenade() {
    deck(-14, 25, -60, 60);
    deck(25, 55, -12, 12);
    for (float z : {-31.f, 0.f, 43.f}) {
      float w = z == 0 ? 6.f : 1.6f;
      box({-38.9f, -.22f, z - w}, {-14, 0, z + w}, S(0xac9f87, M_PAVER, .9f, 0, .5f), SF_CONCRETE);
    }
    for (float s : {-1.f, 1.f}) {
      fence({7, 0, s * 59.8f}, {24.8f, 0, s * 59.8f});
      fence({24.8f, 0, s * 11.8f}, {54.8f, 0, s * 11.8f});
    }
    fence({24.8f, 0, -59.8f}, {24.8f, 0, -11.8f});
    fence({24.8f, 0, 11.8f}, {24.8f, 0, 59.8f});
    fence({54.8f, 0, -11.8f}, {54.8f, 0, 5});
    fence({54.8f, 0, 7}, {54.8f, 0, 11.8f});
    if (!nr) return;
    k.ladder(o + vec3{55, WATER_Y - o.y, 6}, 0, o.y - WATER_Y);
    for (float s : {-1.f, 1.f}) {
      k.extGrindLedge(o + vec3{6, 0, 21*s - 7}, o + vec3{6.9f, .52f, 21*s + 7}, 0xb19d83, 0x495660, "Taffy Ledge", nr);
      k.extGrindLedge(o + vec3{19, 0, 39*s - 8}, o + vec3{19.9f, .57f, 39*s + 8}, 0xb19d83, 0x495660, "Cove Coping", nr);
      for (float z : {17.f, 29.f, 51.f}) {
        k.bench(o.x + 22, o.z + z*s, PI / 2, "Ocean City Bench");
        k.prop(PR_BINOCULARS, o + vec3{23.8f, 0, (z + 2.5f)*s});
      }
      for (float z : {13.f, 27.f, 42.f, 57.f}) {
        vec3 p{23.8f, 0, z*s};
        m.st = navy;
        m.cyl(p, p + vec3{0, 3.65f, 0}, .1f, .06f, 8);
        m.cyl(p, p + vec3{0, .67f, 0}, .23f, .145f, 8);
        m.cyl(p + vec3{0, 3.5f, 0}, p + vec3{0, 3.77f, 0}, .09f, .24f, 8);
        k.solidBox(o + p - vec3{.12f, 0, .12f}, o + p + vec3{.12f, 3.9f, .12f}, SF_METAL, true);
        globe(p + vec3{0, 4, 0}, .32f);
        k.extWarmLight(o + p + vec3{0, 3.8f, 0}, 12);
      }
      k.prop(PR_TRASH, o + vec3{4, 0, s * 8});
      k.prop(PR_TREE_B, o + vec3{-23, -.14f, s * 16});
      k.prop(PR_TREE_A, o + vec3{-30, -.14f, s * 37});
      for (float z : {13.f, 27.f}) {
        // Keep the low point above the skate line and clear of the awnings.
        auto cable = sag(o + vec3{1, 5.86f, z*s}, o + vec3{23.8f, 3.58f, z*s}, .92f, 26);
        k.wire(cable, .018f);
        m.st = bulb;
        for (int j = 1; j < 26; ++j) m.box(cable[j] - o - vec3{0, .065f, 0}, {.055f, .074f, .055f});
      }
      k.wTable(o.x + 5, o.z + 34*s, o.y, 482, true);
      k.wTable(o.x + 5, o.z + 38*s, o.y, 131, false);
    }
    Rng r(102002);
    for (int i = 0; i < 140; ++i) {
      float x = i % 2 ? r.r(-36, -15) : r.r(2, 7), z = i % 2 ? r.r(-5.9f, 5.9f) : r.r(-39, 39);
      MB leaf = k.mb();
      leaf.X = mAt(o + vec3{x, .024f, z}, r.r(0, TAU));
      leaf.st = S(i % 3 ? 0xb56421 : 0xd49926, M_LEAF, .9f, 0, .25f);
      leaf.quadUV({-.17f,0,.17f}, {.17f,0,.17f}, {.17f,0,-.17f}, {-.17f,0,-.17f}, {0,0,1,1});
    }
  }

  // The same masonry arch profile frames the entrance and the open concert hall.
  void arch(vec3 center, vec3 right, float width, float spring, float rise, float top) {
    East e(k, nr);
    vec3 out = cross(right, {0, 1, 0});
    East::Arch a{0, width * .5f - .35f, 0, spring, rise};
    vec3 reach = right * (width*.5f) + vec3{fabsf(out.x)*.3f, 0, fabsf(out.z)*.3f};
    if (nr) k.solidBox(o + center - reach + vec3{0, spring + rise, 0}, o + center + reach + vec3{0, top, 0}, SF_CONCRETE);
    for (float s : {-1.f, 1.f}) {
      MB w = k.facade(o + center + out * (.3f*s), right * s, out * s);
      e.arched(w, -width*.5f, width*.5f, 0, top, a, s > 0 ? .6f : 0, East::lime(1.13f), East::lime(.9f));
      e.archTrim(w, a, .15f, .08f, cream);
      vec3 p = center + right * ((width*.5f - .175f) * s);
      if (nr) k.solidBox(o + p - vec3{.25f, 0, .25f}, o + p + vec3{.25f, top, .25f}, SF_CONCRETE);
    }
  }

  void entrance() {
    arch({-29, 0, 0}, {0, 0, 1}, 12, 3.1f, 1.65f, 5.2f);
    box({-29.52f, 4.93f, -5.8f}, {-28.48f, 7.95f, 5.8f}, navy, SF_METAL);
    for (float s : {-1.f, 1.f}) {
      lettering({-29 + s*.54f, 6.44f, 0}, 10.1f, 2.75f, gate, s);
      vec3 p{-29, 0, 5.95f*s};
      box(p - vec3{.67f, 0, .64f}, p + vec3{.67f, 7.8f, .64f}, cream, SF_WOOD);
      for (float y : {0.f, 3.f, 7.67f})
        box(p + vec3{-.8f, y, -.77f}, p + vec3{.8f, y + .27f, .77f}, navy);
      m.st = gold;
      m.cyl(p + vec3{0, 7.94f, 0}, p + vec3{0, 8.86f, 0}, 1.06f, .12f, 4);
      if (nr) {
        globe(p + vec3{0, 9.02f, 0}, .24f);
        k.extWarmLight(o + p + vec3{-1, 4.5f, 0}, 13);
        k.pennants(o + p + vec3{.6f, 7.4f, 0}, o + vec3{-7, 5.7f, 6*s}, 1.2f, 321);
        for (int j = -12; j <= 12; ++j) {
          float z = j*.4f;
          globe({-29 + .345f*s, 3.14f + 1.74f*sqrtf(1 - z*z/(5.8f*5.8f)), z}, .085f);
        }
      }
    }
  }

  void shop(int i, float z, float w) {
    float a = z - w*.5f, b = z + w*.5f, h = i == 0 ? 6.9f : 5.95f + .46f*(i % 2);
    Finish accent = S(colors[i], M_WOOD, .88f);
    box({-13, 0, a}, {-.45f, h, b}, S(i%2 ? 0xb47c54 : 0x91503c, M_BRICK, .9f), SF_BRICK);
    box({-13.25f, h, a}, {1.35f, h + .18f, b}, S(0x584a40, M_ROOF, .95f));
    box({-.46f, 3.18f, a}, {1, h - .004f, b}, accent, SF_WOOD);
    box({-13.2f, h - .21f, a}, {1.42f, h - .008f, b}, cream);
    box({-13.1f, .24f, a + .1f}, {-13, .57f, b - .1f}, cream);
    lettering({1.02f, h - 1.43f, z}, w - .6f, 2.28f, fascia[i]);
    lettering({-13.03f, h - 1.63f, z}, w - 1, 2.24f, fascia[i], -1);
    // Recessed serving window and a narrow glazed door on the right.
    box({-.44f, .12f, a + .1f}, {-.39f, 3.2f, b - .1f}, S(0x243139, M_PANE, .12f));
    box({-.42f, 0, a + 2}, {1, .99f, b}, accent, SF_WOOD);
    box({-.44f, .99f, a + 1.9f}, {1.3f, 1.12f, b}, cream);
    for (float t : {a + .14f, a + 1.96f, b - .14f})
      box({-.45f, 0, t - .13f}, {1.06f, 3.23f, t + .13f}, cream, SF_WOOD);
    int n = nr ? 23 : 1;
    for (int j = 0; j < n; ++j) {
      float u = a + w*j/n, v = a + w*(j+1)/n;
      m.st = S(j%2 ? 0xf3ddad : colors[i], M_CLOTH, .86f);
      m.quad({3, 2.82f, v}, {3, 2.82f, u}, {.98f, 3.47f, u}, {.98f, 3.47f, v});
      m.quad({3, 2.56f, v}, {3, 2.56f, u}, {3, 2.82f, u}, {3, 2.82f, v});
    }
    if (!nr) return;
    if (i == 1 || i == 2) {
      float s = i == 1 ? 1.f : -1.f;
      float wall = i == 1 ? b : a;
      k.sign(o + vec3{-6.7f - 5.13f*s, .79f, wall + .03f*s}, {10.26f*s, 0, 0}, {0, 4.49f, 0}, mural, .06f);
    }
    box({-9, h + .18f, z - 1}, {-6, h + 1, z + 1}, S(0x887f71, M_CORRUGATE, .68f));
    m.st = navy;
    for (float x : {-8.2f, -6.8f})
      m.cyl({x, h + 1, z}, {x, h + 1.16f, z}, .56f, .57f, 10);
    box({-.36f, 0, a + .31f}, {-.26f, 2.46f, a + 1.8f}, navy);
    box({-.25f, .58f, a + .45f}, {-.22f, 2.29f, a + 1.63f}, S(0x567071, M_PANE, .09f));
    box({-.23f, .92f, a + 1.54f}, {-.12f, 1.33f, a + 1.6f}, gold);
    box({.48f, 3.1f, a + .3f}, {.65f, 3.19f, b - .3f}, bulb);
    k.extWarmLight(o + vec3{2, 2.63f, z}, 10);
    k.panes(o + vec3{-13, 0, a}, {0, 0, 1}, {-1, 0, 0}, w, 4, 1, 1.54f, 1.86f, 1, 3, 310 + i, 0xe9d5a5);
    // Coin-op cabinets, jars of candy, pizza pies, fry cartons and souvenir boxes.
    int count = i == 0 ? 7 : 12;
    for (int j = 0; j < count; ++j) {
      vec3 c{.26f, 1.12f, a + 2.24f + (j + .5f)*(w - 2.55f)/count};
      Finish paint = S(colors[(j + i) % 5], M_METAL, .46f);
      if (i == 0) {
        m.st = navy;
        m.box(c + vec3{0, .66f, 0}, {.49f, .66f, .47f});
        m.st = S(j%2 ? 0xffc258 : 0x87cdc1, M_SCREEN, .4f, .26f, (j+1)/16.f);
        m.box(c + vec3{.5f, .72f, 0}, {.02f, .31f, .37f});
        m.st = paint;
        m.box(c + vec3{.1f, 1.29f, 0}, {.57f, .11f, .49f});
      } else if (i == 2) {
        m.st = gold;
        m.cyl(c, c + vec3{0, .08f, 0}, .29f, .28f, 10);
        m.st = paint;
        m.cyl(c + vec3{0, .08f, 0}, c + vec3{0, .1f, 0}, .22f, .22f, 10);
      } else {
        m.st = paint;
        float hBox = i == 1 ? .57f : .31f;
        m.box(c + vec3{0, hBox*.5f, 0}, {.2f, hBox*.5f, .18f});
        m.st = i == 3 ? gold : cream;
        m.box(c + vec3{0, hBox, 0}, {.21f, .045f, .2f});
      }
    }
  }

  void musicPier() {
    // The concert pavilion has a through arcade along both axes.
    for (float s : {-1.f, 1.f}) {
      for (float x : {32.f, 38.f, 44.f}) arch({x, 0, s*7.5f}, {1, 0, 0}, 6, 3.2f, 1.86f, 5.62f);
      float x = 38 + s*9;
      for (float z : {-5.f, 0.f, 5.f}) arch({x, 0, z}, {0, 0, 1}, 5, 3.2f, 1.86f, 5.62f);
      box({x - .47f, 5.24f, -3.2f}, {x + .47f, 6.85f, 3.2f}, cream);
      lettering({x + s*.49f, 6.04f, 0}, 6.13f, 1.45f, music, s);
      m.st = cream;
      m.quad({x, 5.6f, -7.5f*s}, {x, 5.6f, 7.5f*s}, {x, 7.9f, .01f*s}, {x, 7.9f, -.01f*s});
      if (nr) {
        k.prop(PR_BINOCULARS, o + vec3{53, 0, 3*s});
        k.extWarmLight(o + vec3{x + s*1.1f, 4.8f, 0}, 13);
        k.bench(o.x + 38, o.z + 5.7f*s, s < 0 ? PI : 0, "Music Pier Bench");
      }
    }
    box({28.6f, 5.52f, -7.98f}, {47.4f, 5.66f, 7.98f}, cream, SF_WOOD);
    Finish tile = S(0xac5035, M_ROOF, .94f);
    roof2(m, 29, 47, -7.5f, 7.5f, 5.82f, 2.2f, true, .77f, tile);
    if (nr) {
      m.st = S(0xc86c44, M_ROOF, .94f);
      for (float x = 28.3f; x < 47.8f; x += .31f)
        for (float s : {-1.f, 1.f}) m.cyl({x, 8.02f, 0}, {x, 5.61f, s*8.23f}, .055f, .055f, 5, false);
      for (float x : {32.f, 38.f, 44.f}) {
        m.st = navy;
        m.cyl({x, 4.4f, 0}, {x, 5.53f, 0}, .04f, .04f, 6);
        globe({x, 4.27f, 0}, .34f);
      }
      k.extWarmLight(o + vec3{38, 4, 0}, 16);
    }
    vec3 c{38, 0, 0};
    auto turret = [&](float a, float b, float r, float t, Finish f) {
      m.st = f;
      m.cyl(c + vec3{0, a, 0}, c + vec3{0, b, 0}, r, t, 8);
    };
    turret(7, 8.52f, 2.15f, 2.15f, cream);
    turret(8.52f, 10.36f, 1.92f, 1.92f, navy);
    for (int i = 0; i < 8; ++i) {
      vec3 p = c + yawDir(i*PI/4) * 1.92f;
      m.st = cream;
      m.cyl(p + vec3{0, 8.5f, 0}, p + vec3{0, 10.44f, 0}, .19f, .19f, 6, false);
    }
    turret(10.36f, 10.72f, 2.12f, 2.37f, cream);
    turret(10.72f, 12.62f, 2.57f, .17f, tile);
    turret(12.62f, 15, .076f, .055f, gold);
    m.st = S(0xb12f24, M_CLOTH, .86f);
    plate(m, {38, 13.74f, 0}, {40.8f, 14.15f, .8f}, {40.8f, 14.28f, .8f}, {38, 14.95f, 0}, .025f);
  }

  void wheel() {
    vec3 hub{-6, 15.8f, -45}, axis{1, 0, 0};
    auto spoke = [](int i) { return vec3{0, cosf(i*TAU/32), sinf(i*TAU/32)}; };
    box({-11, 0, -57.7f}, {-.5f, .92f, -32.3f}, navy, SF_METAL);
    m.st = navy;
    m.cyl(hub - axis*3, hub + axis*3, .92f, .92f, 12);
    for (float s : {-1.f, 1.f}) {
      vec3 center = hub + axis * (1.7f*s), axle = hub + axis * (2.65f*s);
      for (float t : {-1.f, 1.f}) {
        vec3 foot{-6 + 4.2f*s, .92f, -45 + 6*t};
        m.st = navy;
        strut(m, foot, axle, .85f, .85f, true);
        if (nr) k.solidBox(o + foot - vec3{.42f, 0, .42f}, o + foot + vec3{.42f, 3, .42f}, SF_METAL);
      }
      m.st = gold;
      m.cyl(axle + axis*(.4f*s), axle + axis*(.6f*s), 1.34f, 1.34f, 16);
      for (int i = 0; i < 32; ++i) {
        vec3 a = spoke(i), b = spoke(i + 1);
        m.st = cream;
        strut(m, center + a*12, center + b*12, .23f, .23f);
        if (!(i % 2)) strut(m, center, center + a*12, .15f, .15f);
        if (nr) {
          m.st = gold;
          strut(m, center + a*11, center + b*11, .13f, .13f);
          strut(m, center + a*11, center + b*12, .09f, .09f);
          m.st = bulb;
          m.box(center + a*12 + axis*(.14f*s), {.095f, .14f, .14f});
        }
      }
    }
    for (int i = 0; i < 16; ++i) {
      vec3 p = hub + spoke(i*2)*12;
      m.st = S(colors[i % 5], M_METAL, .42f, .06f, .5f);
      m.box(p - vec3{0, 1.63f, 0}, {1.15f, .41f, .86f});
      m.box(p - vec3{0, .12f, 0}, {1.25f, .12f, .96f});
      m.st = cream;
      strut(m, p - axis*1.8f, p + axis*1.8f, .15f, .15f);
      if (nr) {
        m.box(p - vec3{0, 1.23f, 0}, {1.17f, .055f, .9f});
        for (float x : {-1.f, 1.f})
          for (float z : {-.74f, .74f}) m.box(p + vec3{x, -.73f, z}, {.047f, .52f, .047f});
      }
    }
    // A shuttered ticket kiosk faces the promenade.
    box({.8f, 0, -47}, {3.8f, 3.6f, -43}, cream, SF_WOOD);
    box({.4f, 3.52f, -47.4f}, {4.2f, 3.85f, -42.6f}, navy);
    lettering({3.82f, 3, -45}, 3.6f, .86f, tickets);
    if (nr) {
      box({3.8f, .97f, -46.6f}, {3.87f, 2.46f, -43.4f}, S(0x807d72, M_CORRUGATE, .56f));
      box({3.8f, .92f, -46.7f}, {4.16f, 1.03f, -43.3f}, gold);
      lettering({3.9f, 1.73f, -45}, 2.73f, .64f, closed);
      k.extWarmLight(o + vec3{4.5f, 3.3f, -45}, 12);
    }
  }

  void carousel() {
    vec3 base{-5, 0, 51.5f}, up{0, 1, 0};
    m.st = navy;
    m.cyl(base, base + up*.65f, 6.5f, 6.5f, 24);
    m.st = gold;
    m.cyl(base + up*.65f, base + up*4.3f, 1.65f, 1.65f, 12);
    if (nr) k.solid(SOL_CYL, o + base, {6.5f, 0, 6.5f}, 0, o.y, o.y + 4.3f, o.y + 4.3f, SF_WOOD);
    for (int i = 0; i < 24; ++i) {
      vec3 a = yawDir(i*TAU/24), b = yawDir((i+1)*TAU/24);
      vec3 p = base + a*7 + up*4.8f, q = base + b*7 + up*4.8f;
      m.st = S(i%2 ? 0x9d3028 : 0xf4daa1, M_CLOTH, .86f);
      m.quad(q, p, base + a*.4f + up*7.7f, base + b*.4f + up*7.7f);
      m.quad(q - up*.65f, p - up*.65f, p, q);
      if (i%2) continue;
      m.st = gold;
      vec3 pole = base + a*4.8f;
      m.cyl(pole + up*.65f, pole + up*4.75f, .075f, .075f, 6, false);
      if (!nr) continue;
      // Carved horses hang at alternating heights on their brass poles.
      MB horse = k.mb();
      horse.X = mAt(o + pole + up*(i%4 ? 1.64f : 1.97f), i*TAU/24 + PI/2);
      horse.st = i%4 ? cream : timber;
      horse.ball({}, {.79f, .3f, .27f}, 8, 5);
      strut(horse, {.45f, 0, 0}, {.74f, .67f, 0}, .34f, .36f);
      horse.ball({.87f, .64f, 0}, {.32f, .18f, .17f}, 7, 4);
      for (float s : {-1.f, 1.f})
        for (float z : {-.16f, .16f}) strut(horse, {.45f*s, 0, z}, {.89f*s + z, -.67f, z}, .1f, .13f, true);
      horse.st = S(colors[(i/2)%5], M_CLOTH, .85f);
      horse.box({0, .21f, 0}, {.28f, .12f, .27f});
    }
    m.st = cream;
    m.cyl(base + up*4.11f, base + up*4.17f, 7, 7, 24);
    m.st = gold;
    m.cyl(base + up*7.65f, base + up*8.46f, .59f, .07f, 8);
    if (nr) k.extWarmLight(o + base + vec3{4, 3.8f, 0}, 12);
  }
};

void vig_ocean_city_boardwalk_paint() { OceanCity::paint(); }

void vig_ocean_city_boardwalk_build(bool nr) {
  OceanCity pier(*this, nr);
  pier.promenade();
  pier.entrance();
  pier.shop(0, -23.5f, 11);
  pier.shop(1, -12, 12);
  pier.shop(2, 12, 12);
  pier.shop(3, 23.5f, 11);
  pier.shop(4, 35, 12);
  pier.musicPier();
  pier.wheel();
  pier.carousel();
}
