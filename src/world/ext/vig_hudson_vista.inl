// The east side of Boulevard East. Keep the centre aisle clear from the
// street through the bandstand to the coin viewers above Ocean City Drive.
inline static vec4 vig_hudson_vista_tSign, vig_hudson_vista_tMap;

void vig_hudson_vista_paint() {
  vig_hudson_vista_tSign = gAtlas.add(384, 80, [](Paint &p) {
    p.all(0x173b34);
    p.frame(0xd8aa58, 3, 3);
    p.text("HUDSON VISTA", F_COPPER, 51, 192, 41, 0xffe6af, 352);
  });
  vig_hudson_vista_tMap = gAtlas.add(448, 256, [](Paint &p) {
    p.all(0xeee0bf);
    p.fill(0x265347, 0, 204, 448, 52);
    p.text("THE PALISADE BLUFFS", F_COPPER, 31, 224, 231, 0xffedc4, 414);
    p.fill(0x528698, 219, 10, 112, 194);
    for (int j = 0; j < 5; ++j) p.fill(0xc29d71, 23 + j * 38, 67, 5, 120);
    for (int j = 0; j < 4; ++j) p.fill(0xc29d71, 23, 67 + j * 38, 156, 5);
    for (int j = 0; j < 6; ++j) p.fill(0xc29d71, 344, 36 + j * 29, 86, 4);
    for (int j = 0; j < 3; ++j) p.fill(0xc29d71, 355 + j * 30, 25, 4, 165);
    p.fill(0x839658, 375, 98, 53, 78);
    p.fill(0x765643, 204, 14, 35, 9);
    p.line(0x983f2e, 179, 145, 203, 140, 5);
    p.line(0x983f2e, 203, 140, 210, 19, 5);
    p.disc(0xfff5e1, 180, 107, 13);
    p.disc(0x9e241d, 180, 107, 9);
    p.text("CASINO CITY", F_IMPACT, 23, 92, 161, 0x254338, 132);
    p.text("YOU ARE HERE", F_COND, 20, 98, 108, 0x8c2119, 133);
    p.text("OCEAN CITY", F_ROCK, 19, 122, 23, 0x384849, 148);
    p.text("HUDSON", F_COPPER, 19, 275, 117, 0xf2e5bf, 96);
    p.text("RIVER", F_COPPER, 19, 275, 95, 0xf2e5bf, 92);
    p.text("NYC", F_IMPACT, 25, 387, 80, 0x293d32, 75);
    p.frame(0xb78a40, 4, 3);
  });
}

void vig_hudson_vista_build(bool nr) {
  const vec3 o{-1401, terrainY(-1401, -1687.5f) + CURB, -1687.5f};
  const Finish iron = S(0x203532, M_METAL, .46f, 0, .45f), brass = S(0xba8d45, M_METAL, .32f, 0, .8f), copper = S(0x44796e, M_METAL, .52f, 0, .45f),
               granite = S(0x8c8173, M_STONE, .85f, 0, 1);
  MB m = mb();
  m.X = mTrans(o);
  auto tier = [&](float y, float top, float r, float r2, Finish f) {
    m.st = f;
    m.cyl({0, y, 0}, {0, top, 0}, r, r2, 16);
  };
  // Shallow granite dais, standing seam roof and lantern cupola.
  tier(0, .12f, 6, 6, granite);
  tier(.12f, .15f, 5.55f, 5.55f, S(0xc5b79e, M_PAVER, .9f));
  tier(4, 4.28f, 6.1f, 6.1f, iron);
  tier(4.28f, 4.39f, 6.16f, 6.16f, brass);
  tier(4.39f, 6.6f, 6.1f, 1.24f, copper);
  tier(6.6f, 7.42f, 1, 1, S(0xffdf8f, M_GLOW, .45f, .52f));
  tier(7.42f, 8.55f, 1.49f, .13f, copper);
  tier(8.55f, 9.5f, .14f, .035f, brass);
  if (nr) {
    solid(SOL_CYL, o, {6, 0, 6}, 0, o.y, o.y + .15f, o.y + .15f, SF_CONCRETE);
    solid(SOL_CYL, o, {6, 0, 6}, 0, o.y + 4, o.y + 4.39f, o.y + 4.39f, SF_METAL);
    extWarmLight(o + vec3{0, 3.55f, 0}, 15);
  }
  for (int i = 0; i < 8; ++i) {
    float a = (i + .5f) * PI / 4;
    vec3 n{cosf(a), 0, sinf(a)}, post = n * 5.1f;
    m.st = iron;
    m.cyl(post, post + vec3{0, 4, 0}, .12f, .09f, 8);
    m.cyl(n + vec3{0, 6.6f, 0}, n + vec3{0, 7.44f, 0}, .055f, .055f, 5);
    if (!nr) continue;
    solid(SOL_CYL, o + post, {.22f, 0, .22f}, 0, o.y, o.y + 4, o.y + 4, SF_METAL, true);
    for (float s : {-1.f, 1.f}) m.cyl(post + vec3{0, 2.95f, 0}, post * .91f + vec3{-n.z * s, 4, n.x * s}, .05f, .05f, 6);
    m.st = brass;
    m.cyl(post, post + vec3{0, .74f, 0}, .25f, .19f, 8);
    m.cyl(post + vec3{0, 3.7f, 0}, post + vec3{0, 4, 0}, .13f, .26f, 8);
    m.cyl(n * 6.1f + vec3{0, 4.4f, 0}, n * 1.24f + vec3{0, 6.61f, 0}, .04f, .04f, 5);
  }
  m.st = iron;
  m.box({-5.38f, 3.62f, 0}, {.09f, .47f, 2.12f});
  decal(m, {-5.48f, 3.2f, -2}, {0, 0, 4}, {0, .84f, 0}, vig_hudson_vista_tSign, .25f);
  for (float s : {-1.f, 1.f}) {
    for (float v : {13.f, 27.f, 42.f}) {
      float z = s * v;
      extPlanter(o + vec3{-8, 0, z - 2.7f}, o + vec3{-4, .48f, z + 2.7f}, 0xab9f90, int(v * 41 + s), nr);
      extGrindLedge(o + vec3{3, 0, z - 2.6f}, o + vec3{3.75f, .49f, z + 2.6f}, 0x978c83, 0xd8d0be, "Vista Bench", nr);
      if (nr) {
        prop(PR_BINOCULARS, o + vec3{10, 0, z}, 0);
        prop(PR_LANTERN, o + vec3{4, 0, z + 4 * s}, 0);
        extWarmLight(o + vec3{4, 3, z + 4 * s}, 10);
      }
    }
    // A two-sided painted trail map, readable from the road and the terrace.
    float z = s * 8;
    extBox(o + vec3{-6.12f, .85f, z - 1.6f}, o + vec3{-5.88f, 2.7f, z + 1.6f}, iron, SF_METAL, nr);
    for (float d : {-1.f, 1.f}) {
      extBox(o + vec3{-6.15f, 0, z + 1.46f * d - .1f}, o + vec3{-5.85f, 2.8f, z + 1.46f * d + .1f}, granite, SF_CONCRETE, nr);
      decal(m, {-6 + .13f * d, .92f, z + 1.49f * d}, {0, 0, -2.98f * d}, {0, 1.7f, 0}, vig_hudson_vista_tMap, .14f);
    }
  }
}
