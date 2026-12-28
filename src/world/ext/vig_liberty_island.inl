// The western tip of the Battery's last shoreline tile includes open water.
// Liberty looks east across the landing. The figure's local front is +Z.
inline static vec4 vig_liberty_island_sign, vig_liberty_island_ferry;

void vig_liberty_island_paint() {
  vig_liberty_island_sign = gAtlas.add(512, 132, [](Paint &p) {
    p.all(0x173b38);
    p.frame(0xd0a76a, 5, 5);
    p.text("LIBERTY ISLAND", F_COPPER, 51, 256, 85, 0xffedc6, 468);
    p.text("NATIONAL MONUMENT    *    NEW YORK HARBOR", F_COND, 21, 256, 35, 0xd9b379, 455);
  });
  vig_liberty_island_ferry = gAtlas.add(512, 64, [](Paint &p) {
    p.all(0x183744);
    p.text("LIBERTY   *   FERRY", F_ROCK, 46, 256, 33, 0xfff0cc, 490);
  });
}

// The board replaces the tablet. Its underside faces the harbor, with the
// fingers curled around the lower edge between the trucks.
void libertyBoard(MB m, bool nr) {
  m.X = m.X * mTrans({4.3f, 22.8f, 6}) * mQuat(qaxis({0, 0, 1}, .66f)) * mQuat(qaxis({1, 0, 0}, -.20f));
  const Finish lacquer = S(0x992d21, M_CARPAINT, .38f), ply = S(0xe4b266, M_WOOD, .69f);
  const Finish brass = S(0xd69842, M_METAL, .34f, 0, .66f);
  // Rounded nose and tail, both kicked up toward the grip tape.
  struct Section {
    float x, w, kick;
  };
  const Section profile[] = {{-8.5f, .05f, -.89f}, {-8.25f, 1.18f, -.8f}, {-7.5f, 1.96f, -.54f}, {-6.3f, 2.28f, -.15f}, {-5.6f, 2.3f, 0},
                             {5.6f, 2.3f, 0},      {6.3f, 2.28f, -.15f},  {7.5f, 1.96f, -.54f},  {8.25f, 1.18f, -.8f},  {8.5f, .05f, -.89f}};
  for (size_t i = 1; i < std::size(profile); ++i) {
    Section a = profile[i - 1], b = profile[i];
    vec3 bl{a.x, -a.w, a.kick}, br{b.x, -b.w, b.kick}, tl{a.x, a.w, a.kick}, tr{b.x, b.w, b.kick}, d{0, 0, -.32f};
    m.st = lacquer;
    m.quad(bl, br, tr, tl);
    m.st = S(0x25312e, M_RUBBER, .93f);
    m.quad(br + d, bl + d, tl + d, tr + d);
    m.st = ply;
    m.quad(bl + d, br + d, br, bl);
    m.quad(tl, tr, tr + d, tl + d);
    if (i == 1) m.quad(tl + d, bl + d, bl, tl);
    if (i + 1 == std::size(profile)) m.quad(br + d, tr + d, tr, br);
    if (nr) {
      vec3 inset{0, .13f, .01f};
      m.quad(bl, br, br + inset, bl + inset);
      m.quad(tr, tl, tl + vec3{0, -.13f, .01f}, tr + vec3{0, -.13f, .01f});
    }
  }
  // An enamel star medallion and racing stripes.
  m.st = brass;
  for (float s : {-1.f, 1.f}) m.box({s * 3.35f, 0, .025f}, {1.86f, .29f, .02f});
  m.cyl({0, 0, 0}, {0, 0, .07f}, 1.94f, 1.94f, nr ? 32 : 12);
  m.st = S(0x153b42, M_CARPAINT, .36f);
  m.cyl({0, 0, .06f}, {0, 0, .1f}, 1.74f, 1.74f, nr ? 32 : 12);
  m.st = S(0xffdf96, M_METAL, .4f);
  auto star = [](int i) {
    float a = PI * .5f + i * TAU / 10, r = i % 2 ? .72f : 1.58f;
    return vec3{cosf(a) * r, sinf(a) * r, .12f};
  };
  for (int i = 0; i < 10; i += 2) m.quad(star(i - 1), star(i), star(i + 1), {0, 0, .2f});
  for (float s : {-1.f, 1.f}) {
    float x = s * 5.15f;
    m.st = S(0x293a39, M_METAL, .48f);
    m.box({x, 0, .13f}, {.69f, .64f, .14f});
    m.st = S(0xb7bdad, M_METAL, .32f, 0, .68f);
    m.cyl({x - s * .25f, 0, .24f}, {x, 0, 1.01f}, .57f, .32f, nr ? 10 : 5, false);
    m.cyl({x, -2.36f, 1}, {x, 2.36f, 1}, .23f, .23f, nr ? 10 : 5, false);
    for (float t : {-1.f, 1.f}) {
      m.st = S(0xffe6a3, M_RUBBER, .63f);
      m.cyl({x, t * 1.52f, 1}, {x, t * 2.52f, 1}, .78f, .78f, nr ? 20 : 8);
      if (nr) {
        m.st = lacquer;
        m.cyl({x, t * 2.51f, 1}, {x, t * 2.56f, 1}, .48f, .48f, 14);
        m.st = brass;
        m.cyl({x, t * 2.55f, 1}, {x, t * 2.66f, 1}, .24f, .24f, 6);
      }
    }
  }
  m.st = S(0x63ac92, M_METAL, .6f);
  m.ball({0, -2.26f, -.51f}, {1.09f, .77f, .76f}, nr ? 12 : 6, 5);
  for (int i = 0; i < 4; ++i) {
    float x = (i - 1.5f) * .43f;
    m.cyl({x, -2.65f, -.31f}, {x, -2.41f, .35f}, .25f, .24f, 6);
    m.cyl({x, -2.41f, .35f}, {x, -1.62f + .14f * std::abs(i - 1), .29f}, .25f, .18f, 6);
  }
}

void libertyFigure(vec3 base, bool nr) {
  MB m = mb();
  m.X = mAt(base, -PI / 2);
  const Finish patina = S(0x63aa91, M_METAL, .63f, 0, .25f), ridge = S(0x80bea3, M_METAL, .58f), shadow = S(0x37786b, M_METAL, .69f),
               recess = S(0x214f47, M_METAL, .72f);
  const int n = nr ? 16 : 7;
  // Horizontal sections with varying centers and pleats keep the weight
  // on the straight leg while the other knee lifts the front of the robe.
  struct Ring {
    float y, x, z, rx, rz, pleat = 0, twist = 0;
  };
  auto loft = [&](std::initializer_list<Ring> rings, int sides) {
    auto point = [nr, sides](Ring r, int i) {
      float a = i * TAU / sides + r.twist;
      float f = 1 + r.pleat * (.68f * cosf((a - r.twist) * (nr ? 13 : 7)) + .32f * sinf(5 * a));
      return vec3{r.x + r.rx * f * sinf(a), r.y, r.z + r.rz * f * cosf(a)};
    };
    for (auto r = rings.begin() + 1; r != rings.end(); ++r)
      for (int i = 0; i < sides; ++i) m.quad(point(r[-1], i), point(r[-1], i + 1), point(*r, i + 1), point(*r, i));
  };
  m.st = patina;
  loft({{-.1f, 0, -.65f, 6.9f, 5.95f, .15f},
        {1.4f, 0, -.6f, 6.5f, 5.6f, .16f, .03f},
        {6, -.46f, 0, 5.9f, 4.8f, .14f, .13f},
        {11, -.68f, .42f, 5.55f, 4.32f, .11f, .24f},
        {15, -.6f, 0, 5.34f, 4.05f, .12f, .4f},
        {18, -.34f, -.12f, 4.96f, 3.8f, .1f, .53f},
        {21, 0, 0, 4.27f, 3.2f, .09f, .66f},
        {25, 0, .12f, 4.76f, 3.49f, .07f, .54f},
        {27.4f, 0, 0, 5.33f, 3.1f, .06f, .47f},
        {28.65f, 0, 0, 4.68f, 2.5f, .08f, .38f},
        {29.65f, 0, 0, 1.53f, 1.55f, .03f, .3f}},
       nr ? 64 : 21);
  // Swags sweep up from the left hip, then fall over the back.
  for (int i = 0; i < (nr ? 7 : 4); ++i) {
    float t = i / (nr ? 6.f : 3.f);
    int seg = nr ? 36 : 14;
    auto fold = [=](int j, float h, float bulge) {
      float a = j * TAU / seg, s = sinf(a), c = cosf(a);
      float y = 16.3f + 7.5f * t + (4.6f - 1.35f * t) * s + 1.32f * s * s + h;
      float w = 5.3f - .76f * t + bulge + .22f * c * c;
      return vec3{w * s - .52f * (1 - t), y, (w * .76f + .32f) * c};
    };
    for (int j = 0; j < seg; ++j) {
      m.st = shadow;
      m.quad(fold(j, -.91f, -.63f), fold(j + 1, -.91f, -.63f), fold(j + 1, -.42f, .57f), fold(j, -.42f, .57f));
      m.st = i % 3 ? patina : ridge;
      m.quad(fold(j, -.42f, .57f), fold(j + 1, -.42f, .57f), fold(j + 1, 1.45f, -1.15f), fold(j, 1.45f, -1.15f));
    }
  }
  m.st = patina;
  loft({{20, -4.4f, 0, .15f, .15f},
        {23, -4.93f, 0, 1.76f, 2.72f, .13f},
        {27, -5.24f, 0, 2.34f, 3, .14f, .21f},
        {30, -5.56f, 0, 2.26f, 2.53f, .12f, .4f},
        {31.5f, -5.9f, 0, 1.4f, 1.6f}},
       nr ? 36 : 12);
  loft({{14, 4.55f, -.61f, .22f, .3f},
        {18, 5.17f, -.7f, 2.22f, 2.95f, .16f},
        {23, 5.45f, 0, 2.36f, 2.59f, .14f, .3f},
        {27, 4.63f, 0, 2.76f, 2.75f, .15f, .42f},
        {29.4f, 3.84f, 0, .1f, .15f}},
       nr ? 36 : 12);
  if (nr) {
    // Roll the mantle over the shoulder and gather it below the neckline.
    for (int j = 0; j < 3; ++j) {
      float y = 27.8f - .48f * j;
      m.st = j == 1 ? patina : ridge;
      m.tube({{-4.75f, y + 1.23f, 1.58f},
              {-3.42f, y + .47f, 2.38f},
              {-1.15f, y, 3.16f},
              {1.32f, y + .21f, 3.08f},
              {3.11f, y + 1.13f, 2.53f},
              {4.24f, y + 1.25f, 1.2f}},
             .29f, 7);
    }
  }
  m.ball({6.35f, 19, 1.25f}, {1.6f, 1.7f, 1.7f}, n, 6);
  m.cyl({6.35f, 19, 1.25f}, {5.67f, 20.86f, 5.2f}, 1.59f, .87f, n);
  libertyBoard(m, nr);
  // Head, chignon and a parted fringe under the diadem.
  m.st = patina;
  m.cyl({0, 28, 0}, {0, 32, .18f}, 1.95f, 1.56f, n);
  m.st = shadow;
  m.ball({0, 32.8f, -.73f}, {2.91f, 3.27f, 2.65f}, n, 8);
  m.ball({0, 31.7f, -2.55f}, {2.03f, 1.97f, 1.6f}, n, 6);
  m.st = ridge;
  loft({{30.32f, 0, 1.04f, .74f, 1.18f},
        {30.8f, 0, .88f, 1.49f, 1.68f},
        {31.74f, 0, .65f, 2.06f, 1.98f},
        {32.55f, 0, .5f, 2.33f, 2.22f},
        {33.45f, 0, .39f, 2.36f, 2.26f},
        {35.5f, 0, .12f, 2.44f, 2.32f}},
       nr ? 24 : 10);
  loft({{31.9f, 0, 2.59f, .45f, .42f}, {32.17f, 0, 2.76f, .37f, .59f}, {33.57f, 0, 2.46f, .23f, .27f}}, 8);
  for (float s : {-1.f, 1.f}) {
    m.st = shadow;
    m.cyl({s * .25f, 33.32f, 2.65f}, {s * 1.08f, 33.51f, 2.47f}, .12f, .15f, 7);
    m.cyl({s * 1.08f, 33.51f, 2.47f}, {s * 1.72f, 33.38f, 2.01f}, .15f, .08f, 7);
    m.st = recess;
    m.ball({s * .95f, 33, 2.45f}, {.54f, .17f, .17f}, 8, 4);
    if (nr) {
      m.st = patina;
      m.ball({s * .92f, 32.96f, 2.54f}, {.4f, .095f, .13f}, 10, 4);
      m.st = ridge;
      m.ball({s * .31f, 32.03f, 2.68f}, {.24f, .14f, .22f}, 10, 5);
    }
    m.st = patina;
    for (int i = 0; i < (nr ? 4 : 1); ++i) {
      float d = i * .38f;
      vec3 temple{s * (2.18f + d * .32f), 33.85f, 1.65f - d};
      if (nr) {
        m.st = i % 2 ? shadow : patina;
        m.tube({{s * .1f, 35.14f, 2.14f - d},
                {s * 1.42f, 34.65f, 2.11f - d},
                temple,
                {s * (2.31f + d * .26f), 32.76f, 1.12f - d},
                {s * 2.26f, 31.53f, .31f - d},
                {s * 1.95f, 30.86f, -.53f - d}},
               .51f, 8);
      } else {
        m.cyl({s * .08f, 35.27f, 2.24f - d}, temple, .5f, .62f, 8);
        m.cyl(temple, {s * 2.06f, 30.74f, .25f - d}, .61f, .33f, 8);
      }
    }
  }
  m.st = shadow;
  m.ball({0, 31.45f, 2.61f}, {.67f, .13f, .15f}, 8, 4);
  m.st = patina;
  m.ball({0, 35.59f, 0}, {3.11f, 1.75f, 3.1f}, n, 6);
  m.st = recess;
  m.cyl({0, 35.1f, 0}, {0, 36.34f, 0}, 3.12f, 3.25f, n * 2);
  m.st = ridge;
  for (float y : {35.05f, 36.27f}) m.cyl({0, y, 0}, {0, y + .24f, 0}, 3.34f, 3.42f, n * 2);
  if (nr)
    for (int i = 0; i < 25; ++i) {
      float a = i * TAU / 25;
      vec3 p{3.16f * cosf(a), 35.2f, 3.16f * sinf(a)};
      m.cyl(p, p + vec3{0, 1.16f, 0}, .17f, .19f, 6, false);
    }
  for (int i = -3; i <= 3; ++i) {
    float a = i * .456f;
    vec3 ray{sinf(a), cosf(a), .13f};
    m.st = patina;
    m.cyl(vec3{0, 35.43f, 0} + ray * 1.68f, vec3{0, 35.43f, 0} + ray * 7.37f, .81f, .035f, nr ? 6 : 4, false);
  }
  // Raised right arm and the torch's fluted cup, balcony and gilt flame.
  m.st = ridge;
  loft({{30, -5.87f, 0, 1.59f, 1.62f}, {34.1f, -6.76f, .31f, 1.25f, 1.3f}, {36, -7.11f, .54f, 1.28f, 1.32f}, {39.8f, -7.91f, .86f, .91f, .95f}}, n);
  m.st = shadow;
  m.cyl({-8.17f, 37.7f, 1.23f}, {-8.17f, 43.32f, 1.23f}, .69f, .95f, n);
  m.st = patina;
  m.ball({-8.12f, 40.31f, 1.13f}, {1.22f, 1.6f, 1.25f}, n, 6);
  if (nr)
    for (int i = 0; i < 4; ++i) m.ball({-8.37f, 39.58f + i * .47f, 2.02f}, {.92f, .3f, .49f}, 10, 6);
  auto cup = [&](float y, float h, float a, float b, Finish f) {
    m.st = f;
    m.cyl({-8.17f, y, 1.23f}, {-8.17f, y + h, 1.23f}, a, b, n);
  };
  cup(41.96f, 1.66f, 1.02f, 2.28f, patina);
  cup(43.6f, .38f, 2.53f, 2.53f, ridge);
  cup(43.98f, .95f, 1.59f, 1.35f, shadow);
  if (nr)
    for (int i = 0; i < 16; ++i) {
      auto rim = [](int k) { return vec3{-8.17f + 2.35f * cosf(k * TAU / 16), 44.86f, 1.23f + 2.35f * sinf(k * TAU / 16)}; };
      m.cyl(rim(i), rim(i + 1), .07f, .07f, 5, false);
      m.cyl(rim(i), rim(i) - vec3{0, .93f, 0}, .07f, .07f, 5, false);
    }
  if (nr) {
    m.st = S(0xf78620, M_GLOW, .37f, .55f);
    loft({{44.82f, -8.17f, 1.23f, 1.44f, 1.48f}, {45.9f, -7.55f, 1.29f, 1.32f, 1.41f}, {46.72f, -6.84f, 1.4f, .68f, .78f}, {48.29f, -6.66f, 1.55f, .01f, .01f}},
         12);
  }
  m.st = S(0xffb52c, M_GLOW, .34f, .73f);
  loft({{44.85f, -8.17f, 1.23f, 1.25f, 1.25f},
        {46.1f, -8.22f, 1.23f, 1.7f, 1.55f, .12f},
        {47.43f, -8.76f, 1.32f, 1.21f, 1.16f, .14f, .25f},
        {48.67f, -8.61f, 1.18f, .61f, .61f},
        {50, -7.97f, 1.21f, .01f, .01f}},
       n);
  if (nr) {
    extWarmLight(xform(m.X, {-8.17f, 46, 1.23f}), 14, {1.5f, .84f, .24f});
    // Aircraft and rooftop landings use the same local frame as the sculpture.
    auto copper = [&](float u, float v, float y, float top, float radius) {
      solid(SOL_CYL, xform(m.X, {u, 0, v}), {radius, 0, radius}, 0, base.y + y, base.y + top, base.y + top, SF_METAL);
    };
    copper(0, 0, 0, 12, 5.5f);
    copper(0, 0, 12, 28.7f, 4.4f);
    copper(5.1f, 0, 17, 28, 2.3f);
    copper(-5.3f, 0, 23, 31, 2.1f);
    copper(0, 0, 28.7f, 35, 2.4f);
    copper(0, 0, 35, 37, 3.2f);
    copper(-6.7f, .4f, 31, 36, 1.33f);
    copper(-8, 1, 36, 43, 1.1f);
    copper(-8.17f, 1.23f, 43, 44.9f, 2.34f);
    vec3 tail = xform(m.X, {-1.93f, 18, 5.8f}), nose = xform(m.X, {10.53f, 27.6f, 5.8f});
    slope(tail, nose, .53f, 2.5f, 2.5f, SF_WOOD);
  }
}

// Eleven projecting bastions around a raised terrace. A separate solid
// for each wedge leaves the reentrant corners open to the promenade.
void libertyFort(float x, float z, bool nr) {
  MB m = mb();
  const Finish stone = S(0xb6a58c, M_STONE, .87f, 0, .85f), trim = S(0xdacbb0, M_STONE, .82f, 0, .8f), rusticated = S(0x887761, M_STONE, .92f, 0, .92f),
               bronze = S(0x334641, M_METAL, .55f);
  auto corner = [=](int i) {
    float a = i * TAU / 22, r = i % 2 ? 27.f : 21.f;
    return vec2{x + r * cosf(a), z + r * sinf(a)};
  };
  for (int i = 0; i < 22; i += 2) {
    vec2 a = corner(i), b = corner(i + 1), c = corner(i + 2);
    Poly wedge{{x, z}, a, b, c};
    padPoly(wedge, 4, S(0xb39c7c, M_PAVER, .9f), stone, 0);
    if (nr) solidPoly(wedge, CURB, 4, SF_CONCRETE);
    for (auto edge : {std::pair<vec2, vec2>{a, b}, {b, c}}) {
      vec3 u{edge.first.x, 0, edge.first.y}, v{edge.second.x, 0, edge.second.y};
      m.st = rusticated;
      m.quad(v, u, u + vec3{0, 4, 0}, v + vec3{0, 4, 0});
      m.st = trim;
      strut(m, u + vec3{0, 3.8f, 0}, v + vec3{0, 3.8f, 0}, .52f, .39f, true);
      if (nr) {
        vec3 out = norm(cross(vec3{0, 1, 0}, v - u));
        for (float f : {.28f, .72f}) {
          vec3 q = lerp(u, v, f) + out * .03f + vec3{0, 2.4f, 0};
          m.st = bronze;
          strut(m, q, q + vec3{0, .74f, 0}, .28f, .24f, true);
        }
      }
    }
  }
  // The stair bridges the notch between the two eastern bastions.
  extBox({x + 21, CURB, z - 3.4f}, {x + 23.5f, 4.015f, z + 3.4f}, stone, SF_CONCRETE, nr);
  if (nr) {
    for (int i = 0; i < 22; ++i) {
      float u = x + 34.5f - .5f * i;
      float h = lerp(CURB, 4, (i + 1) / 22.f);
      extBox({u - .5f, CURB, z - 3.4f}, {u, h, z + 3.4f}, stone, SF_CONCRETE, true);
    }
  } else {
    m.st = stone;
    strut(m, {x + 34.5f, CURB - .15f, z}, {x + 23.5f, 3.85f, z}, 6.8f, .3f, true);
  }
  for (float s : {-1.f, 1.f}) {
    vec3 a{x + 34.5f, .8f, z + 3.54f * s}, b{x + 23.5f, 4.66f, z + 3.54f * s};
    m.st = trim;
    strut(m, a - vec3{0, .32f, 0}, b - vec3{0, .32f, 0}, .54f, .64f, true);
    if (nr) {
      slope(a, b, .27f, .66f, 0, SF_CONCRETE);
      rail({a, b}, SF_CONCRETE, "Liberty Steps");
    }
  }
  // Battered granite shaft and the open colonnade below the crown molding.
  auto course = [&](float y, float top, float r, Finish f) { extBox({x - r, y, z - r}, {x + r, top, z + r}, f, SF_CONCRETE, nr); };
  course(4, 4.5f, 14.7f, trim);
  course(4.5f, 5.3f, 14, rusticated);
  course(5.3f, 9.3f, 13, stone);
  course(9.3f, 10.1f, 13.55f, trim);
  course(10.1f, 11.4f, 12.25f, rusticated);
  course(24, 24.85f, 10.85f, trim);
  course(24.85f, 29.3f, 8.52f, bronze);
  course(29.3f, 30.2f, 10.56f, stone);
  course(30.2f, 30.85f, 11.2f, trim);
  course(30.85f, 33.4f, 9.25f, stone);
  course(33.4f, 34, 9.65f, trim);
  if (nr) solidBox({x - 10.7f, 11.4f, z - 10.7f}, {x + 10.7f, 24, z + 10.7f}, SF_CONCRETE);
  for (int i = 0; i < 4; ++i) {
    m.X = mAt({x, 0, z}, i * PI / 2);
    m.st = stone;
    m.quad({-11.82f, 11.4f, 11.82f}, {11.82f, 11.4f, 11.82f}, {9.86f, 24, 9.86f}, {-9.86f, 24, 9.86f});
    m.st = trim;
    for (int k = -3; k <= 3; ++k) {
      float u = k * 3.12f;
      m.box({u, 27.1f, 9.52f}, {.58f, 2.25f, .6f}, 12);
      if (nr) {
        m.box({u, 28.95f, 9.52f}, {.83f, .32f, .78f});
        m.box({u, 25.25f, 9.52f}, {.81f, .46f, .78f});
      }
    }
    if (!nr) continue;
    for (float s : {-1.f, 1.f}) {
      m.st = trim;
      strut(m, {s * 8.9f, 11.4f, 11.8f}, {s * 7.42f, 24, 9.84f}, 1.42f, .51f);
      m.box({s * 3.7f, 7.3f, 13.18f}, {.62f, 2, .48f});
      for (int k = 0; k < 5; ++k) {
        m.st = bronze;
        m.box({s * (5.6f + k * 1.52f), 7.4f, 13.03f}, {.34f, .82f, .06f});
      }
    }
    m.st = bronze;
    m.box({0, 6.94f, 13.04f}, {2.2f, 1.64f, .08f});
    decal(m, {-3.13f, 7.65f, 13.21f}, {6.26f, 0, 0}, {0, 1.61f, 0}, vig_liberty_island_sign, .16f);
    m.st = trim;
    for (int k = -7; k <= 7; ++k) m.box({k * 1.4f, 29.25f, 10.42f}, {.34f, .33f, .39f});
    m.st = bronze;
    for (int k = -10; k <= 10; ++k) m.box({k * 1.05f, 31.43f, 10.52f}, {.055f, .58f, .055f});
    m.box({0, 32, 10.52f}, {10.54f, .065f, .07f});
    extWarmLight(xform(m.X, {0, 12, 16}), 20);
    extWarmLight(xform(m.X, {0, 38, 10}), 22, {.93f, 1, .83f});
  }
  libertyFigure({x, 34, z}, nr);
}

void libertyLanding(float x, float z, bool nr) {
  MB m = mb();
  const Finish wood = S(0x967555, M_WOOD, .88f, 0, .9f), tar = S(0x49392e, M_WOOD, .92f, 0, 1);
  extBox({x, CURB - .65f, z - 3}, {x + 30, CURB, z + 3}, wood, SF_WOOD, nr);
  // North berth for the excursion ferry, lower south float for the sloop.
  tourBoat({x + 1, 0, z - 7.9f}, 0, 31, 8.6f, 2, 0x183744, 0xc35729, -1, nr);
  smallBoat({x + 19, 0, z + 5.25f}, 0, SB_SAILBOAT, 1776, nr);
  const float low = WATER_Y + .94f;
  vec3 start{x + 9, CURB, z + 3}, end{x + 9, low, z + 11};
  m.st = wood;
  strut(m, start - vec3{0, .12f, 0}, end - vec3{0, .12f, 0}, 3, .24f, true);
  if (nr) slope(start, end, 1.5f, .24f, 0, SF_WOOD);
  extBox({x + 7.5f, low - .46f, z + 11}, {x + 18, low, z + 14}, wood, SF_WOOD, nr);
  smallBoat({x + 10, 0, z + 16}, 0, SB_RUNABOUT, 1886, nr);
  if (!nr) return;
  for (float s : {-1.f, 1.f}) {
    m.st = tar;
    for (int i = 0; i < 6; ++i) {
      float u = x + 1 + i * 5.7f, v = z + s * 2.88f;
      m.cyl({u, RIVERBED, v}, {u, 1, v}, .23f, .23f, 8);
      solid(SOL_CYL, {u, 0, v}, {.23f, 0, .23f}, 0, RIVERBED, 1, 1, SF_WOOD, true);
    }
    vec3 h{s * 1.42f, .92f, 0};
    m.st = S(0x797b73, M_METAL, .55f);
    strut(m, start + h, end + h, .08f, .08f);
    for (vec3 p : {start, end}) m.cyl(p + h, p + h - vec3{0, .92f, 0}, .05f, .05f, 6, false);
  }
  for (float a = .2f; a < 30; a += .32f) line(x + a, z - 3, x + a, z + 3, .017f, 0x47372b, CURB + .008f);
  ladder({x + 30, WATER_Y, z}, 0, CURB - WATER_Y);
  ladder({x + 18, WATER_Y, z + 12.5f}, 0, low - WATER_Y);
  for (float s : {-1.f, 1.f}) sign({x + (s > 0 ? 6 : 18), -1.42f, z - 7.9f + s * 4.34f}, {s * 12, 0, 0}, {0, 1.5f, 0}, vig_liberty_island_ferry, .12f);
  // Spring lines from the ferry to the piles and bow lines to the float.
  auto moor = [&](vec3 a, vec3 b) { wire(sag(a, b, .19f, 6), .046f, 0xc0ad86); };
  // Fairleads fixed to the painted hull, clear of the cabin windows.
  m.st = S(0xc0b596, M_METAL, .42f);
  for (vec3 p : {vec3{x + 5.5f, .39f, z - 3.5f}, vec3{x + 24, .39f, z - 3.71f}}) {
    m.box(p - vec3{0, 0, .28f}, {.36f, .13f, .32f});
    moor({x + (p.x < x + 10 ? 1.f : 29.5f), .74f, z - 2.88f}, p);
  }
  moor({x + 18.1f, .74f, z + 2.88f}, {x + 19.36f, WATER_Y + .77f, z + 4.64f});
  moor({x + 23.8f, .74f, z + 2.88f}, {x + 25.15f, WATER_Y + 1, z + 5.25f});
  for (float a : {8.f, 16.9f}) {
    m.st = tar;
    m.cyl({x + a, RIVERBED, z + 13.8f}, {x + a, low + .61f, z + 13.8f}, .17f, .17f, 8);
    moor({x + a, low + .42f, z + 13.8f}, {x + (a < 10 ? 10.3f : 14.8f), WATER_Y + .66f, z + 15.6f});
  }
  for (float a : {2.f, 17.f, 27.f}) {
    prop(PR_LANTERN, {x + a, CURB, z + 2.35f});
    extWarmLight({x + a, 3.6f, z + 2.35f}, 12);
  }
  prop(PR_CRATES, {x + 4, CURB, z - 1.75f});
  m.st = tar;
  for (float s : {-1.f, 1.f}) m.box({x - 1, 1.75f, z + 4.8f + s * 2.5f}, {.13f, 1.62f, .13f});
  extBox({x - 1.16f, 1.67f, z + 1.84f}, {x - .84f, 3.29f, z + 7.76f}, tar, SF_WOOD, true);
  sign({x - .82f, 1.73f, z + 7.71f}, {0, 0, -5.82f}, {0, 1.5f, 0}, vig_liberty_island_sign, .16f);
}

void vig_liberty_island_build(bool nr) {
  const float x = 312, z = 2096;
  MB m = mb();
  const Finish wall = S(0x82796c, M_STONE, .91f, 0, .85f), cap = S(0xb1a797, M_STONE, .88f, 0, .83f);
  Poly shore{{47, -16}, {47, 16}, {34, 37}, {13, 48}, {-21, 48}, {-43, 33}, {-55, 9}, {-55, -16}, {-40, -39}, {-9, -49}, {27, -42}};
  for (vec2 &p : shore) p = p + vec2{x, z};
  padPoly(shore, CURB, S(0xa89880, M_PAVER, .89f, 0, .5f), wall, CURB - RIVERBED);
  // One fan per pair of seawall segments, inside solidPoly's vertex limit.
  Rng r(1886), rock(304);
  for (int i = 0; i < (int)shore.size(); ++i) {
    vec2 a = shore[i], b = shore[(i + 1) % shore.size()];
    if (nr && i % 2 == 0) {
      Poly p{{x, z}, a, b};
      if (i + 1 < (int)shore.size()) p.push_back(shore[(i + 2) % shore.size()]);
      solidPoly(p, RIVERBED, CURB, SF_CONCRETE);
    }
    vec3 u{a.x, CURB, a.y}, v{b.x, CURB, b.y};
    m.st = cap;
    strut(m, u - vec3{0, .22f, 0}, v - vec3{0, .22f, 0}, .42f, .52f, true);
    if (!i) continue;  // clear berth at the eastern seawall
    auto lawn = [=](vec2 p, float t) { return vec2{x, z} + (p - vec2{x, z}) * t; };
    Poly plot{lawn(a, .58f), lawn(a, .89f), lawn(b, .89f), lawn(b, .58f)};
    padPoly(plot, CURB + .055f, S(0x78823b, M_GRASS, .96f), cap, .055f);
    if (nr) solidPoly(plot, CURB, CURB + .055f, SF_GRASS);
    for (float f : {.22f, .72f}) {
      vec2 p = lawn(a + (b - a) * f, .76f);
      float h = r.r(7.5f, 12);
      grove(p.x, CURB + .055f, p.y, h, fall(r), 1886 + int(f * 10) + i * 13, nr);
    }
    if (!nr) continue;
    for (int j = 0; j < 8; ++j) {
      vec3 c = lerp(u, v, j * .125f);
      m.st = S(rgb(0x736859) * rock.r(.7f, 1.12f), M_ROCK, .95f);
      m.ball(c + vec3{0, -2.14f, 0}, {rock.r(1.7f, 2.6f), rock.r(.84f, 1.76f), 2.1f}, 7, 4);
    }
    vec2 p = lawn(a, .94f);
    prop(PR_LANTERN, {p.x, CURB, p.y});
  }
  for (float s : {-1.f, 1.f}) {
    float v = z + s * 6.6f;
    extGrindLedge({x + 30, CURB, v - .49f}, {x + 41, CURB + .56f, v + .49f}, 0x9c9083, 0x43433c, "Liberty Ledge", nr);
    if (nr) {
      prop(PR_BENCH, {x + 35, CURB, v + s * 3}, s > 0 ? PI : 0);
      prop(PR_LANTERN, {x + 28, CURB, v});
      extWarmLight({x + 28, 3.55f, v}, 13);
    }
  }
  libertyFort(x, z, nr);
  libertyLanding(x + 47, z, nr);
}
