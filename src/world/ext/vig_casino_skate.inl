// High Roller, in the garden between Showplace and Arcade. The block supplies
// a single continuous concrete surface, flush with the entry walks.
inline static vec4 vig_casino_skate_tSign;

void vig_casino_skate_paint() {
  vig_casino_skate_tSign = gAtlas.add(512, 128, [](Paint &p) {
    p.all(0x193e36);
    p.frame(0xd5a358, 4, 3);
    for (int x : {54, 458}) {
      p.fill(0x912f25, x - 33, 31, 66, 66);
      for (int d : {-20, 0, 20}) {
        p.disc(0xffedc4, x + d, 64 + d, 6);
        if (d) p.disc(0xffedc4, x - d, 64 + d, 6);
      }
    }
    p.text("HIGH ROLLER", F_IMPACT, 63, 256, 81, 0xffedc4, 306);
    p.text("CASINO CITY  *  SKATEPARK", F_COND, 26, 256, 31, 0xf2bc59, 306);
  });
}

void vig_casino_skate_build(bool nr) {
  const auto lot = CasinoCity::lot(3, 2);
  const float x = lot.cx(), z = lot.cz(), y = terrainY(x, z) + CURB;
  const vec3 o{x, y, z};
  const Finish brick = S(0x884638, M_BRICK, .9f);
  for (float s : {-1.f, 1.f}) {
    // Offset entry walls keep the approach open from both cross streets.
    float u = 13 * s, v = 25 * s;
    extBox(o + vec3{u - 5, 0, v - .4f}, o + vec3{u + 5, 2.8f, v + .4f}, brick, SF_BRICK, nr);
    extGrindLedge(o + vec3{u - 5.2f, 2.8f, v - .5f}, o + vec3{u + 5.2f, 3, v + .5f}, 0xb8ae9c, 0x383934, "High Roller Wall", nr);
    for (float d : {-1.f, 1.f})
      sign(o + vec3{u - 4.4f * d, .32f, v + .43f * d}, {8.8f * d, 0, 0}, {0, 2.2f, 0}, vig_casino_skate_tSign, .15f);

    // Low pads lead into the long bar along the south side.
    extGrindLedge(o + vec3{16 * s - 4, 0, 11}, o + vec3{16 * s + 4, .32f, 14}, 0xa89f92, 0x454947, "High Roller Manual", nr);
    if (!nr) {
      extBox(o + vec3{28 * s - 1.8f, 0, -18}, o + vec3{28 * s + 1.8f, 2.3f, 6}, S(0xb08a5a, M_PLY, .6f), -1, false);
      continue;
    }

    quarter(x + 27 * s, z - 6, s > 0 ? 0 : PI, 1.6f, 12, 2.3f, 1.6f, "High Roller Coping", y);
    // Opposed kickers leave a three-metre gap under the bonus reel.
    kicker(x + 3.25f * s, z - 12, s > 0 ? PI : 0, 1.75f, 3, 1.05f, y);
    fence(o + vec3{32 * s, 0, -21}, o + vec3{32 * s, 0, 21}, 2.6f);
    fence(o + vec3{32 * s, 0, 25 * s}, o + vec3{18 * s, 0, 25 * s}, 2.6f);
    prop(PR_BENCH, o + vec3{-13 * s, 0, 23 * s}, s > 0 ? -PI / 2 : PI / 2);
    prop(PR_TRASH, o + vec3{-16 * s, 0, 23 * s});
    for (float d : {-1.f, 1.f}) {
      prop(PR_LANTERN, o + vec3{24 * s, 0, 22 * d});
      extWarmLight(o + vec3{24 * s, 4, 22 * d}, 18);
    }
    prop(PR_LANTERN, o + vec3{6 * s, 0, 25 * s});
    extWarmLight(o + vec3{6 * s, 4, 25 * s}, 19);
  }
  extGrindLedge(o + vec3{-6, 0, -4}, o + vec3{6, .56f, -2.6f}, 0x9c958a, 0x36413e, "House Edge", nr);
  if (!nr) return;
  pipeRail(o + vec3{-7, .46f, 12.5f}, o + vec3{7, .46f, 12.5f}, .045f, S(0xe4a327, M_METAL, .34f), "Jackpot Rail", 2.8f, true);
  groundArt(o + vec3{0, 0, 4}, {8, 0, 0}, {0, 0, -2}, vig_casino_skate_tSign, .016f);
}
