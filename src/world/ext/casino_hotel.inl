#pragma once
// Local +z points out of the lobby onto the strip. Each hotel owns one
// Jersey vignette, including its reception, gaming floor and forecourt.
struct CasinoHotel {
  enum Style { IMPERIAL, MARINER, CAVALIER };
  Kit &k;
  bool nearView;
  Style style;
  vec3 o;
  float dir;
  MB m;
  inline static vec4 name[3], crest[3], attraction[3], reels, reception;
  inline static constexpr unsigned colors[] = {0x143c34, 0x10385a, 0x781f2c};
  const Finish brass = S(0xd0a24e, M_METAL, .32f, .03f, .75f), stone = S(0xd6cbb0, M_STONE, .82f, 0, .85f), lamp = S(0xffdf9a, M_GLOW, .42f, .68f),
               dark = S(0x28272a, M_METAL, .42f, 0, .45f), glass = S(0x344647, M_PANE, .12f), wood = S(0x6a3924, M_WOOD, .82f);
  Finish accent;

  CasinoHotel(Kit &kit, bool nr, Style s, float x, float z)
      : k(kit),
        nearView(nr),
        style(s),
        o{x, terrainY(x, z) + CURB, z},
        dir(s == IMPERIAL ? -1.f : 1.f),
        m(k.mb()),
        accent(S(colors[s], M_METAL, .47f, 0, .3f)) {
    m.X = mAt(o, dir < 0 ? PI : 0.f);
  }

  static void paint(Style s, const char *title, const char *headline, const char *sub) {
    const unsigned c = colors[s], gold = 0xffc763, ivory = 0xfff0cc;
    name[s] = gAtlas.add(512, 120, [=](Paint &p) {
      p.all(c);
      p.frame(gold, 4, 3);
      p.frame(gold, 10, 1);
      p.text(title, s == IMPERIAL ? F_COPPER : s == MARINER ? F_FUTURA : F_ROCK, 65, 256, 78, ivory, 466);
      p.text("C A S I N O   *   H O T E L", F_COND, 26, 256, 32, gold, 304);
      for (int i = 0; i < 3; ++i) {
        p.line(gold, 24, 26 + 6 * i, 110 - i * 10, 26 + 6 * i, 2);
        p.line(gold, 488, 26 + 6 * i, 402 + i * 10, 26 + 6 * i, 2);
      }
    });
    crest[s] = gAtlas.add(192, 192, [=](Paint &p) {
      p.all(c);
      p.ring(gold, 96, 96, 88, 4);
      p.ring(gold, 96, 96, 80, 2);
      if (s == IMPERIAL) {
        for (int i = -6; i <= 6; ++i) {
          float a = i * .19f;
          p.line(gold, 96, 68, 96 + 71 * sinf(a), 68 + (i % 2 ? 80 : 95) * cosf(a), 4);
        }
        for (int j = 0; j < 4; ++j) p.fill(ivory, 52 + 8 * j, 43 + 8 * j, 88 - 16 * j, 5);
      } else if (s == MARINER) {
        p.ring(ivory, 96, 146, 12, 6);
        p.line(ivory, 96, 134, 96, 38, 9);
        p.line(ivory, 66, 118, 126, 118, 8);
        for (float a : {-1.f, 1.f}) {
          p.line(ivory, 96, 38, 96 + 40 * a, 61, 8);
          p.poly(gold, {{96 + 52 * a, 84}, {96 + 52 * a, 50}, {96 + 20 * a, 68}});
        }
      } else {
        p.poly(gold, {{36, 124}, {73, 99}, {96, 149}, {119, 99}, {156, 124}, {134, 69}, {58, 69}});
        p.line(ivory, 60, 59, 132, 59, 6);
        for (int i = -1; i <= 1; i++) p.disc(c, 96 + 26 * i, 86, 6);
      }
    });
    attraction[s] = gAtlas.add(384, 160, [=](Paint &p) {
      p.all(0x201c1a);
      p.frame(gold, 4, 5);
      p.text("P A L I S A D E   H E I G H T S", F_HELV, 15, 192, 136, ivory, 320);
      p.text(headline, F_IMPACT, 64, 192, 85, gold, 354);
      p.text(sub, F_ROCK, 25, 192, 30, ivory, 350);
    });
    if (s != IMPERIAL) return;
    reception = gAtlas.add(384, 56, [](Paint &p) {
      p.all(0x402213);
      p.text("HOTEL   *   RECEPTION", F_COPPER, 34, 192, 28, 0xffdd94, 366);
    });
    reels = gAtlas.add(144, 176, [](Paint &p) {
      p.all(0x541323);
      p.frame(0xffac29, 4, 4);
      p.text("LUCKY", F_IMPACT, 36, 72, 143, 0xfed955, 122);
      for (int i = 0; i < 3; i++) {
        p.fill(0xffedc4, 12 + 41 * i, 53, 38, 61);
        p.text("7", F_ROCK, 57, 31 + 41 * i, 84, 0xb22216);
      }
      p.text("25 CENTS", F_VCR, 18, 72, 30, 0xfed955, 116);
    });
  }

  vec3 pos(vec3 v) const { return o + vec3{dir * v.x, v.y, dir * v.z}; }
  vec3 corner(vec3 c, vec3 h, float s) const { return pos(c) + h * s; }
  void box(vec3 c, vec3 h, Finish f, int surf = -1) {
    m.st = f;
    m.box(c, h);
    if (nearView && surf >= 0) k.solidBox(corner(c, h, -1), corner(c, h, 1), surf);
  }
  void panel(vec3 c, vec3 right, float height, vec4 uv, float emit = .27f) {
    vec3 up{0, height, 0};
    Kit::decal(m, c - (right + up) * .5f, right, up, uv, emit);
  }
  void tower(float x, float z, float w, float d, float bottom, float top, unsigned color, Mat mat = M_FACADE, int pattern = 0, unsigned trim = 0xcbbfa6) {
    vec3 p = pos({x, 0, z});
    k.bluffFacade(p.x - w, p.x + w, p.z - d, p.z + d, p.y + bottom, p.y + top, color, mat, pattern, trim, int(x + 100 + bottom), nearView, 0);
  }
  void column(float x, float z, float h, float r) {
    m.st = style == MARINER ? brass : stone;
    m.cyl({x, 0, z}, {x, h, z}, r, r * .83f, nearView ? 12 : 6, false);
    if (!nearView) return;
    for (float y : {.28f, h - .28f}) {
      m.st = brass;
      m.cyl({x, y - .28f, z}, {x, y + .28f, z}, r * 1.24f, r * 1.24f, 12);
    }
    vec3 p = pos({x, 0, z});
    k.solid(SOL_CYL, p, {r, 0, r}, 0, p.y, p.y + h, p.y + h, SF_CONCRETE);
  }

  void machines(float side) {
    const float x = side * 14;
    for (int i = 0; i < 6; i++) {
      float z = 16 + 2.25f * i;
      box({x, 1.05f, z}, {.43f, 1.05f, .51f}, dark, SF_METAL);
      box({x - side * .47f, .88f, z}, {.16f, .10f, .5f}, brass);
      box({x, 2.1f, z}, {.45f, .08f, .52f}, brass);
      panel({x - side * .44f, 1.54f, z}, {0, 0, side * .88f}, 1.04f, reels, .49f);
      m.st = i % 2 ? lamp : S(0xe1452b, M_GLOW, .4f, .55f);
      m.ball({x, 2.26f, z}, {.1f, .14f, .1f}, 6, 4);
      for (int b = -1; b <= 1; b++) box({x - side * .53f, 1, z + .13f * b}, {.04f, .02f, .045f}, b ? lamp : accent);
      float sx = x - side * 1.2f;
      m.st = brass;
      m.cyl({sx, .05f, z}, {sx, .65f, z}, .12f, .06f, 8);
      m.st = accent;
      m.cyl({sx, .63f, z}, {sx, .76f, z}, .3f, .3f, 10);
    }
    // A felt table with a padded rim, card hands and stacks of chips.
    vec3 t{7 * side, 0, 17};
    box(t + vec3{0, .49f, 0}, {1.6f, .49f, 1}, wood, SF_WOOD);
    box(t + vec3{0, 1, 0}, {1.8f, .065f, 1.15f}, dark);
    box(t + vec3{0, 1.06f, 0}, {1.64f, .02f, 1}, S(0x156039, M_CLOTH, .87f));
    for (int j = -1; j <= 1; j++) {
      for (int i = 0; i < 2; i++) box(t + vec3{j * .97f + .116f * i, 1.09f, .34f + i * .05f}, {.047f, .005f, .079f}, stone);
      vec3 chip = t + vec3{j * .97f, 1.08f, -.2f};
      m.st = j ? accent : brass;
      m.cyl(chip, chip + vec3{0, .12f, 0}, .06f, .06f, 8);
    }
  }

  void lobby() {
    // Layered ceiling, brass inlays and a deep carpet runner leading to check-in.
    box({0, 7.89f, 19}, {19, .11f, 14}, wood);
    box({0, .012f, 19}, {19, .012f, 14}, S(0xceb997, M_PAVER, .75f, 0, .4f));
    box({0, .032f, 29}, {3, .007f, 18}, S(colors[style], M_CLOTH, .93f));
    for (float s : {-1.f, 1.f}) {
      box({s * 2.7f, .042f, 29}, {.06f, .003f, 18}, brass);
      box({s * 18.9f, 3.8f, 19}, {.11f, 3.8f, 14}, wood);
      for (float z : {8.f, 14.f, 20.f, 26.f, 32.f}) {
        box({s * 18.7f, 3.75f, z}, {.13f, 3.75f, .2f}, brass);
        box({s * 18.46f, 3.8f, z}, {.13f, .64f, .16f}, lamp);
      }
      machines(s);
      for (float z : {11.f, 22.f, 31.f}) k.extWarmLight(pos({s * 9, 4.2f, z}), 12);
      panel({s * 10, 4.6f, 5.04f}, {7, 0, 0}, 3, attraction[style]);
      panel({s * 14.8f, 4.6f, 5.04f}, {2, 0, 0}, 2, crest[style]);
    }
    box({0, .53f, 9}, {5, .53f, .6f}, wood, SF_WOOD);
    box({0, 1.1f, 9}, {5.1f, .05f, .7f}, stone);
    box({0, .84f, 9.61f}, {5, .024f, .02f}, brass);
    panel({0, 3.2f, 5.05f}, {8, 0, 0}, 1.2f, reception);
    for (int j = -1; j <= 1; ++j) {
      box({j * 3.f, 1.38f, 9}, {.29f, .23f, .22f}, stone);
      box({j * 3.f, 1.38f, 9.22f}, {.21f, .14f, .01f}, dark);
    }
    for (float z : {14.f, 25.f}) {
      m.st = brass;
      m.cyl({0, 5.5f, z}, {0, 8, z}, .09f, .09f, 8);
      for (int j = 0; j < 3; j++) {
        float y = 4.9f + .55f * j, r = .9f + .6f * j;
        m.st = brass;
        m.cyl({0, y, z}, {0, y + .23f, z}, r, r, 16);
        m.st = lamp;
        for (int i = 0; i < 16; i++) {
          float x = r * .88f * cosf(TAU * i / 16), q = z + r * .88f * sinf(TAU * i / 16);
          m.cyl({x, y - .49f, q}, {x, y, q}, .06f, .14f, 5);
        }
      }
      k.extWarmLight(pos({0, 4.2f, z}), 12);
    }
  }

  void arcade(float side) {
    // Rooms sit over the two wings. Put the show posters in the illuminated
    // display cases at grade and make the service side read as a hotel too.
    float x = 42 * side;
    box({x, 4, 19}, {23, 4, 14}, stone, SF_CONCRETE);
    box({x, 3.54f, 33.11f}, {22.95f, 2.95f, .115f}, glass);
    box({x, 7.15f, 33.4f}, {22.95f, .59f, .45f}, accent);
    box({x, 6.6f, 33.7f}, {22.95f, .075f, .2f}, brass);
    panel({x, 3.8f, 33.39f}, {11, 0, 0}, 4.75f, attraction[style]);
    for (float dx : {-15.f, 15.f}) panel({x + dx, 4, 33.39f}, {3.6f, 0, 0}, 3.6f, crest[style]);
    for (int i = 0; i <= 6; i++) {
      float a = side * (19.5f + i * 7.5f);
      if (i == 3) continue;
      if (style == CAVALIER)
        column(a, 34, 8, .52f);
      else {
        box({a, 4, 33.54f}, {.44f, 4, .54f}, style == IMPERIAL ? stone : brass, SF_CONCRETE);
        if (nearView) box({a, 3.7f, 34.1f}, {.11f, 1.15f, .08f}, lamp);
      }
    }
    for (int j = 0; j < 7; j++) {
      float a = -37 + 9.f * j;
      box({65.05f * side, 3.2f, a}, {.12f, 2.4f, 3.5f}, glass);
      box({65.25f * side, 5.6f, a}, {.52f, .22f, 3.65f}, accent);
      if (nearView)
        for (float dz : {-2.f, 0.f, 2.f}) box({65.19f * side, 3.1f, a + dz}, {.042f, 2.3f, .06f}, brass);
    }
    if (!nearView) return;
    for (int i = 1; i < 30; ++i) {
      float a = 19.5f + i * 1.5f;
      if (fabsf(a - 42) < 6) continue;
      box({a * side, 3.51f, 33.25f}, {.045f, 2.99f, .035f}, brass);
    }
    for (float a : {25.f, 39.f, 53.f}) {
      k.extWarmLight(pos({a * side, 4.7f, 37}), 10);
      k.prop(PR_BENCH, pos({a * side, 0, 39}), dir * PI * .5f);
    }
    for (float a : {10.f, 27.f, 44.f, 58.f}) {
      box({a * side, 2.45f, -43.05f}, {4, 2.45f, .13f}, dark);
      for (int j = 0; j < 6; j++) box({a * side, .6f + .66f * j, -43.19f}, {4, .085f, .06f}, S(0x646161, M_METAL));
      box({a * side, 5.1f, -43.6f}, {4.2f, .17f, .9f}, accent);
      k.prop(PR_BOLLARD, pos({a * side + 4.4f, 0, -44}), 0);
    }
    k.prop(PR_DUMPSTER, pos({18 * side, 0, -45}), 0);
    vec3 e = pos({side * 53, 17.55f, -21});
    k.extRooftopKit(e.x - 9, e.x + 9, e.z - 10, e.z + 10, e.y, 103 + int(side + style * 3), true);
  }

  void doors(float s) {
    vec3 c{11.75f * s, 3.92f, 32.85f}, h{7.25f, 3.92f, .12f};
    if (nearView) {
      MB pane(&k.glass);
      pane.X = m.X;
      pane.st = glass;
      pane.box(c, h);
      k.solidBox(corner(c, h, -1), corner(c, h, 1), SF_METAL);
    } else
      box(c, h, glass);
    for (int i = 0; i < 6; i++) box({s * (4.5f + i * 2.88f), 3.94f, 32.85f}, {.095f, 3.94f, .18f}, brass);
    box({s * 11.75f, 3.7f, 32.84f}, {7.25f, .095f, .22f}, brass);
    for (float a : {6.f, 14.6f}) panel({s * a, 2.1f, 33.04f}, {1.4f, 0, 0}, 1.4f, crest[style]);
    if (nearView) {
      k.prop(PR_BOLLARD, pos({s * 4, 0, 35}), 0);
      k.prop(PR_BOLLARD, pos({s * 5.5f, 0, 35}), 0);
      k.extWarmLight(pos({s * 4.8f, 4.25f, 38}), 11);
      k.extWarmLight(pos({s * 10.6f, 5.2f, 43.4f}), 10);
    }
  }

  void podium(const char *ledgeName) {
    box({0, 4, -19}, {65, 4, 24}, stone, SF_CONCRETE);
    tower(0, -5, 65, 38, 8, 17, style == IMPERIAL ? 0xb9ac94 : style == MARINER ? 0x517981 : 0x904537, style == MARINER ? M_CURTAIN : M_FACADE, 2);
    box({0, 8.22f, -5}, {65.5f, .28f, 38.5f}, brass);
    box({0, 16.08f, -5}, {65.3f, .2f, 38.3f}, accent);
    panel({0, 12.4f, -43.09f}, {-25, 0, 0}, 6, name[style]);
    for (float s : {-1.f, 1.f}) {
      arcade(s);
      doors(s);
      panel({65.09f * s, 12.4f, -5}, {0, 0, -23 * s}, 5.55f, name[style]);
      vec3 l = pos({s * 28, 0, 50}), r{10, 0, .65f};
      k.extGrindLedge(l - r, l + r + vec3{0, .56f, 0}, 0x9b9184, 0xc1ab78, ledgeName, nearView);
      for (float x : {46.f, 59.f}) {
        vec3 p = pos({s * x, 0, 48});
        k.extPlanter(p - vec3{2, 0, 2}, p + vec3{2, .57f, 2}, 0xbeaf9a, int(x + style * 8), nearView);
      }
    }
    // A projecting double-sided theatre marquee over a clear taxi drop-off.
    float reach = style == MARINER ? 47.f : style == CAVALIER ? 44.f : 45.f;
    float hw = style == IMPERIAL ? 16.f : 13.8f;
    box({0, 6.06f, (reach + 32) * .5f}, {hw, .34f, (reach - 32) * .5f}, accent, SF_METAL);
    box({0, 6.4f, (reach + 32) * .5f}, {hw + .2f, .13f, (reach - 32) * .5f + .18f}, brass);
    box({0, 8.54f, reach - .3f}, {10, .2f + 2.f, .31f}, brass, SF_METAL);
    panel({0, 8.54f, reach + .05f}, {19.65f, 0, 0}, 4.18f, name[style], .38f);
    panel({0, 8.54f, reach - .66f}, {-19.65f, 0, 0}, 4.18f, name[style]);
    for (float s : {-1.f, 1.f}) {
      column(s * (hw - 1), reach - 1, 5.74f, .64f);
      if (nearView) {
        for (int i = 0; i < 9; i++) box({s * (hw - .35f), 5.68f, reach - 1 - i * 1.25f}, {.1f, .075f, .1f}, lamp);
        for (int i = 0; i < 4; i++) box({s * (2.f + i * 3), 5.68f, (reach + 33) * .5f}, {.13f, .06f, (reach - 34) * .5f}, lamp);
      }
    }
    if (nearView) {
      for (int i = -31; i <= 31; i++) box({hw * i / 32, 6.06f, reach + .03f}, {.085f, .085f, .065f}, lamp);
      lobby();
    }
  }
};
