// Tractor service and trailer staging. Keep the cross-dock lane at x=-2204 open.
inline static vec4 vig_freight_line_tSign;

void vig_freight_line_paint() {
  vig_freight_line_tSign = gAtlas.add(384, 96, [](Paint &p) {
    p.all(0x832d21);
    p.frame(0xe4cc85, 3, 2);
    p.text("LOU'S DIESEL", F_IMPACT, 44, 192, 59, 0xfff0ce, 340);
    p.text("TRUCK TIRES   *   BRAKES   *   ROAD CALLS", F_COND, 17, 192, 21, 0xffca55, 354);
  });
}

void vig_freight_line_build(bool nr) {
  const float y = terrainY(-2220, 320) + CURB;
  shed(-2266, -2218, 298, 318, y, 5.6f, 0xa59d84, 0x68534a, nr);
  extFacadeBox(-2218, -2208, 302, 318, y, y + 4.6f, 0x93412d, M_FACADE, 2, 0xb4a791, 29, nr, 0);
  extBox({-2253, y + 5.5f, 318}, {-2231, y + 9.9f, 318.25f}, S(0x352f2d, M_METAL), SF_METAL, nr);
  sign({-2253, y + 5.5f, 318.28f}, {22, 0, 0}, {0, 4.4f, 0}, vig_freight_line_tSign, .24f);
  // Reserve the gap for the playable truck parked at (-2246, 360).
  indTrailers({-2280, y, 373}, 4, 6, -1, 3, nr);
  indTrailers({-2238, y, 373}, 4, 6, -1, 5, nr);
  indTrailers({-2196, y, 352}, 6, 5, -1, 1, nr);
  indStacks({-2275, y, 266}, 4, 2, 2, 81, nr);
  poleSign({-2163, y, 317}, PI * .5f, 8, 2, vig_freight_line_tSign, 3.8f, nr);
  if (!nr) return;
  docks({-2266, y, 318.22f}, {1, 0, 0}, {0, 0, 1}, 48, 5, 4.8f, 4.4f);
  for (int i = 0; i <= 5; ++i) {
    float x = -2266.f + i * 9.6f;
    line(x, 319, x, 337, .16f, 0xebcc71, y + .012f);
    if (i % 2) extWarmLight({x - 4.8f, y + 5, 320}, 14);
  }
  for (float z : {303.f, 308.f, 313.f}) prop(PR_TIREWALL, {-2269, y, z}, PI * .5f);
  prop(PR_PHONE, {-2213, y, 319});
  prop(PR_DUMPSTER, {-2224, y, 296});
  fence({-2283, y, 378}, {-2170, y, 378}, 2.4f);
}
