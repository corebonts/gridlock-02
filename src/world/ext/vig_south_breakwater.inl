// The old granite rubble mole wraps around a pocket of sheltered water
// south of the 33rd Street freight shed. Walk in from the pier apron.
inline static vec4 vig_south_breakwater_plate;
void vig_south_breakwater_paint() {
  vig_south_breakwater_plate = gAtlas.add(352, 88, [](Paint &p) {
    p.all(0x22423e);
    p.frame(0xcca55d, 3, 3);
    p.text("SOUTH BREAKWATER", F_COPPER, 32, 176, 55, 0xf6edd4, 328);
    p.text("PIER 33    *    HUDSON RIVER", F_COND, 18, 176, 21, 0xe9bf72, 320);
  });
}

void vig_south_breakwater_build(bool nr) {
  // The apron sits above the riverbed, level with the existing deck.
  const float y = terrainY(avX(A12), stZ(33)) + CURB;
  const Finish granite = S(0x877f71, M_STONE, .87f, 0, .7f);
  MB m = mb();
  struct Bank {
    float west, east, z;
  };
  const Bank profile[] = {{-600, -495, 1050}, {-606, -502, 1057}, {-612, -533, 1063}, {-609, -562, 1067},
                          {-614, -569, 1075}, {-607, -561, 1084}, {-596, -568, 1091}, {-578, -575, 1094}};
  Rng r(3319);
  for (int i = 0; i + 1 < (int)std::size(profile); ++i) {
    Bank a = profile[i], b = profile[i + 1];
    Poly p{{a.west, a.z}, {a.east, a.z}, {b.east, b.z}, {b.west, b.z}};
    padPoly(p, y, S(0x827967, M_PAVER, .92f, 0, .5f), granite, y - RIVERBED);
    if (nr) solidPoly(p, RIVERBED, y, SF_CONCRETE);
    for (int side : {-1, 1}) {
      vec3 u{side < 0 ? a.west : a.east, y, a.z}, v{side < 0 ? b.west : b.east, y, b.z};
      if (side > 0 && i == 1) {
        indQuayEdge(v, u, y, nr, true);
        continue;
      }
      int count = (int)ceilf(len(v - u) / 2.4f);
      for (int k = 0; k < count; ++k) {
        vec3 c = lerp(u, v, (k + .5f) / count);
        float h = r.r(1.2f, 2.1f);
        m.st = S(rgb(0x736b60) * r.r(.7f, 1.1f), M_ROCK, .96f);
        m.ball(c + vec3{side * .6f, -1.7f, .4f}, {1.95f, h, 2}, nr ? 8 : 5, 4);
      }
    }
  }
  indHarborBeacon({-581, y, 1089}, true, nr);
  extPlanter({-597, y, 1056}, {-589, y + .57f, 1063}, 0xa29785, 117, nr);
  extPlanter({-580, y, 1055}, {-573, y + .57f, 1061}, 0xa29785, 129, nr);
  extGrindLedge({-603, y, 1079}, {-581, y + .56f, 1080}, 0xa09889, 0x444441, "Breakwater Ledge", nr);
  m.st = granite;
  m.box({-592, 1.1f, 1079.5f}, {2.5f, .64f, .4f});
  sign({-594.4f, .63f, 1079.92f}, {4.8f, 0, 0}, {0, 1.04f, 0}, vig_south_breakwater_plate, .13f);
  sign({-589.6f, .63f, 1079.08f}, {-4.8f, 0, 0}, {0, 1.04f, 0}, vig_south_breakwater_plate, .13f);
  if (!nr) return;
  solidBox({-594.5f, y, 1079.1f}, {-589.5f, 1.74f, 1079.9f}, SF_CONCRETE);
  for (int k = 0; k < 4; ++k) {
    prop(PR_BENCH, {-603 + k * 8.f, y, 1074}, PI / 2);
    prop(PR_LANTERN, {-600 + k * 12.f, y, 1065});
  }
  prop(PR_BINOCULARS, {-602, y, 1083}, PI);
  extWarmLight({-593, y + 3, 1077}, 13);
}
