// An old stone groyne beyond East River Drive, converted to a small
// public garden. The raised timber walk clears the esplanade railing.
inline static vec4 vig_ginkgo_sign;
void vig_ginkgo_point_paint() {
  vig_ginkgo_sign = gAtlas.add(320, 96, [](Paint &p) {
    p.all(0x284539);
    p.frame(0xcba462, 3, 3);
    p.text("GINKGO POINT", F_COPPER, 36, 160, 60, 0xf5ebca, 297);
    p.text("EAST RIVER   *   EST. 1938", F_COND, 16, 160, 23, 0xe5ca89, 288);
  });
}

void vig_ginkgo_point_build(bool nr) {
  const float y = terrainY(1905, 1054) + CURB, z = 1057;
  MB m = mb();
  Finish stone = S(0x857d72, M_STONE, .87f, 0, .7f), iron = S(0x293533, M_METAL, .52f);
  // Convex slices share the same end points for the ground and its collision.
  const vec2 rim[] = {{1916, 1045}, {1926, 1038}, {1940, 1036}, {1957, 1040}, {1962, 1047}, {1956, 1056},
                      {1960, 1064}, {1952, 1077}, {1930, 1085}, {1919, 1080}, {1914, 1064}, {1916, 1045}};
  Rng r(331);
  for (int i = 0; i + 1 < (int)std::size(rim); ++i) {
    vec2 a = rim[i], b = rim[i + 1];
    Poly p{{1935, 1056}, a, b};
    padPoly(p, y, S(0x717735, M_GRASS, .93f), stone, y - RIVERBED);
    if (nr) solidPoly(p, RIVERBED, y, SF_GRASS);
    if (i == 10) continue;
    vec3 u{a.x, y, a.y}, v{b.x, y, b.y};
    if (i == 3) {
      indQuayEdge(v, u, y, nr, true);
      continue;
    }
    for (float j = 0; j < len(v - u); j += 2.2f) {
      vec3 c = u + norm(v - u) * j;
      m.st = S(rgb(0x716c62) * r.r(.7f, 1.3f), M_ROCK, .92f);
      m.ball(c - vec3{0, 1.35f, 0}, {2.6f, r.r(1.05f, 1.9f), 2.3f}, nr ? 8 : 5, 4);
    }
  }
  // Two short ramps to a flat crossing over the existing river rail.
  Finish timber = S(0x987558, M_WOOD, .88f, 0, .7f);
  for (int side : {-1, 1}) {
    vec3 a{1910 + side * 2.f, y + 1.52f, z}, b{side < 0 ? EDR_X + EDR_HW + 1.6f : 1919.f, y, z};
    m.st = timber;
    strut(m, a - vec3{0, .1f, 0}, b - vec3{0, .1f, 0}, 3.4f, .2f, true);
    if (nr) slope(a, b, 1.7f, .22f, 0, SF_WOOD);
    m.st = iron;
    for (float d : {-1.6f, 1.6f}) {
      strut(m, a + vec3{0, 1, d}, b + vec3{0, 1, d}, .09f, .09f);
      for (int i = 0; i <= 4; ++i) {
        vec3 c = lerp(a, b, i * .25f) + vec3{0, 0, d};
        m.cyl(c, c + vec3{0, 1, 0}, .046f, .046f, 6);
      }
    }
  }
  extBox({1908, y + 1.3f, z - 1.7f}, {1912, y + 1.52f, z + 1.7f}, timber, SF_WOOD, nr);
  for (float d : {-1.6f, 1.6f}) {
    m.st = iron;
    m.box({1910, y + 2.52f, z + d}, {2, .05f, .05f});
  }
  extPlaza(1919, 1954, z - 1.7f, z + 1.7f, y + .02f, 0xada08d, nr);
  extPlaza(1933, 1937, 1041, 1080, y + .021f, 0xa99e8e, nr);
  for (vec2 q : {vec2{1924, 1046}, vec2{1930, 1043}, vec2{1948, 1044}, vec2{1949, 1069}, vec2{1921, 1065}, vec2{1926, 1076}}) {
    grove(q.x, y, q.y, r.r(8, 12), fall(r), int(q.x + q.y), nr);
  }
  // Octagonal bandstand with a weathered copper roof.
  vec3 c{1935, y, 1068};
  m.st = stone;
  m.cyl(c, c + vec3{0, .23f, 0}, 6, 6, 8);
  if (nr) solid(SOL_CYL, c, {5.8f, 0, 5.8f}, 0, y, y + .23f, y + .23f, SF_CONCRETE);
  for (int i = 0; i < 8; ++i) {
    float a = (i + .5f) * TAU / 8;
    vec3 p = c + vec3{cosf(a) * 5.2f, 0, sinf(a) * 5.2f};
    m.st = iron;
    m.cyl(p, p + vec3{0, 4.7f, 0}, .17f, .12f, 8);
    if (nr) solid(SOL_CYL, p, {.17f, 0, .17f}, 0, y, y + 4.7f, y + 4.7f, SF_METAL);
  }
  m.st = S(0x427167, M_METAL, .58f);
  m.cyl(c + vec3{0, 4.6f, 0}, c + vec3{0, 6.8f, 0}, 6.6f, 1.1f, 8);
  m.cyl(c + vec3{0, 6.8f, 0}, c + vec3{0, 7.8f, 0}, 1.1f, .12f, 8);
  if (nr) solid(SOL_CYL, c, {6.2f, 0, 6.2f}, 0, y + 4.6f, y + 6.6f, y + 6.6f, SF_METAL);
  extGrindLedge({1924, y, 1059}, {1931, y + .56f, 1060}, 0x9d9588, 0x47514b, "Garden Ledge", nr);
  extBox({1921, y, 1048}, {1921.6f, 1.9f, 1052}, stone, SF_CONCRETE, nr);
  sign({1920.98f, .54f, 1048.1f}, {0, 0, 3.8f}, {0, 1.14f, 0}, vig_ginkgo_sign, .12f);
  if (!nr) return;
  for (float x : {1923.f, 1931.f, 1943.f, 1952.f}) prop(PR_LANTERN, {x, y, 1051});
  prop(PR_BENCH, {1944, y, 1061}, PI / 2);
  prop(PR_BINOCULARS, {1953, y + .02f, z});
  extWarmLight(c + vec3{0, 4, 0}, 12);
}
