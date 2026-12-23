inline static vec4 tAirfield[2];
void airfield(int i, bool fine) {
  MB m = mb();
  vec3 o = AIRFIELD[i];
  float side = i ? -1 : 1, shore = (i ? AIRPORT_RD : SHORE_W) - o.x;
  auto block = [&](vec3 c, vec3 h, unsigned color, int mat, bool solid) {
    m.st = S(color, (Mat)mat, .76f);
    m.box(o + c, h);
    if (fine && solid) solidBox(o + c - h, o + c + h, SF_ASPHALT);
  };
  block({0, -6, 0}, {42, 6, 180}, 0x494848, M_ASPHALT, true);
  block({(shore + 42) / 2, -6, 0}, {(fabsf(shore) - 42) / 2, 6, 6}, 0x787777, M_STONE, true);
  for (float a : {-1.f, 1.f}) {
    block({a * 24, .012f, 0}, {.17f, .01f, 179}, 0xeee9da, M_PLAIN, false);
    for (int j = -4; j <= 4; j++) block({j * 4.f, .012f, a * 163}, {1, .01f, 7}, 0xe4e1dc, M_PLAIN, false);
    for (int j = -5; j <= 5; j++) {
      vec3 p = o + vec3{a * 25, .18f, j * 34.f};
      m.st = S(0xffda86, M_GLOW, .5f, .95f);
      m.box(p, {.18f, .18f, .18f});
      if (fine) extWarmLight(p, 6);
    }
    block({side * 34, 4, a * 48}, {7, 4, 22}, i ? 0x68706b : 0x894834, M_BRICK, true);
    block({side * 34, 8, a * 48}, {7.4f, .3f, 22.4f}, 0x393935, M_ROOF, false);
    block({side * 26.9f, 3, a * 48}, {.15f, 3, 17}, 0x858785, M_METAL, false);
    sign(o + vec3{side * 26.78f, 6.1f, a * 48 - side * 5}, {0, 0, side * 10}, {0, 1.7f, 0}, tAirfield[i], .32f);
    for (int j = -3; j <= 3; j++) block({side * 26.7f, 4, a * 48 + j * 4}, {.1f, .55f, 1.8f}, 0x364757, M_METAL, false);
  }
  for (int bay = 0; bay < 3; bay++) {
    vec3 stand = aircraftStand(i, bay) - o;
    for (float a : {-1.f, 1.f}) block(stand + vec3{a * 6.6f, .016f, 0}, {.09f, .01f, 10}, 0xf3bd32, M_PLAIN, false);
    block(stand + vec3{0, .016f, 10}, {6.7f, .01f, .09f}, 0xf3bd32, M_PLAIN, false);
  }
  if (!i) {
    // The north side opens into the skate plaza.
    block({(shore + 42) / 2, .32f, 5.8f}, {(fabsf(shore) - 42) / 2, .32f, .2f}, 0x9b9791, M_STONE, true);
    block({(shore + 42) / 2, .014f, 4.9f}, {(fabsf(shore) - 42) / 2, .01f, .1f}, 0xf4cf73, M_PLAIN, false);
  }
  // Pier plaza faces the river. Bergenline has a long downhill-style street line and two facing quarter pipes.
  vec3 c = AIR_PARK[i], pad = c - o;
  float width = i ? 10 : 23, depth = i ? 30 : 18;
  block(pad + vec3{0, -6, 0}, {width, 6, depth}, i ? 0xaaa79c : 0xb7af9f, M_SIDEWALK, true);
  auto edge = [&](float x0, float z0, float x1, float z1, float h, const char *name) {
    extGrindLedge(c + vec3{x0, 0, z0}, c + vec3{x1, h, z1}, i ? 0x864939 : 0x797675, 0xb8b8b2, name, fine);
  };
  if (i) {
    edge(-8, -14, -6.5f, 4, .44f, "Bergenline Bench");
    edge(5, 1, 7, 17, .58f, "Hangar Ledge");
    if (fine) {
      for (float a : {-1.f, 1.f})
        quarter(c.x, c.z + a * 26, a * PI / 2, 1.65f, 8, a > 0 ? 2.8f : 2.1f, 1.5f, "Palisade Halfpipe", c.y);
      kicker(c.x - 3, c.z + 5, PI / 2, 1.8f, 2, .95f, c.y);
      kicker(c.x - 3, c.z + 12, -PI / 2, 1.8f, 2, .95f, c.y);
      pipeRail(c + vec3{2,.48f,-16}, c + vec3{2,.48f,-2}, .045f, S(0xd39422,M_METAL,.4f), "Taxiway Rail", 3, true);
    }
  } else {
    edge(-14, 5, -4, 6.6f, .52f, "Pier Bench");
    edge(5, 5, 14, 6.6f, .38f, "Pier Bench");
    edge(-5, -11, 5, -9, .65f, "Riverfront Ledge");
    if (fine) {
      for (float a : {-1.f, 1.f}) {
        quarter(c.x + a * 19, c.z - 1, a > 0 ? 0 : PI, 1.45f, 11, 2, 1.25f, "Hudson Quarter", c.y);
        kicker(c.x + a * 2, c.z - 2, a > 0 ? PI : 0, 2, 3, 1.1f, c.y);
      }
      pipeRail(c + vec3{-8,.47f,2.1f}, c + vec3{8,.47f,2.1f}, .044f, S(0x22456a,M_METAL,.4f), "Hudson Flat Bar", 3, true);
      pipeRail(c + vec3{-22,1,-17.6f},c + vec3{22,1,-17.6f},.055f,S(0x33404a,M_METAL),"Pier Edge",3,true);
    }
  }
  for(float a : {-1.f,1.f}) {
    vec3 lamp = c + vec3{a * (width - 1),0,-depth + 1};
    m.st=S(0x353934,M_METAL);
    m.cyl(lamp,lamp+vec3{0,6,0},.11f,.07f,8);
    m.st=S(0xffdb94,M_GLOW,.5f,.85f);
    m.box(lamp+vec3{0,6,0},{.4f,.12f,.4f});
    if(fine)extWarmLight(lamp+vec3{0,5.7f,0},15);
  }
  for (int j = -9; j <= 9; j++) block({0, .012f, j * 15.f}, {.3f, .01f, 4}, 0xffffff, M_PLAIN, false);
  block({side * 34, 8, 15}, {3, 8, 3}, 0xb7af97, M_STONE, true);
  block({side * 34, 16, 15}, {5, 2, 5}, 0x466476, M_METAL, true);
  block({side * 34, 14, 15}, {5.4f, .35f, 5.4f}, 0xaaa799, M_STONE, false);
  for (float a : {-1.f,1.f}) for (int j = -2; j <= 2; j++) {
    block({side * 34 + a * 5, 16, 15 + j * 2.45f}, {.11f, 2, .11f}, 0x22272b, M_METAL, false);
    block({side * 34 + j * 2.45f, 16, 15 + a * 5}, {.11f, 2, .11f}, 0x22272b, M_METAL, false);
  }
  block({side * 34, 20, 15}, {.10f, 2, .10f}, 0x36393c, M_METAL, false);
  m.st = S(0xff3514, M_GLOW, .4f, .92f);
  m.box(o + vec3{side * 34, 22, 15}, {.24f, .24f, .24f});
  block({side * 34, 18, 15}, {5.4f, .3f, 5.4f}, 0x373737, M_ROOF, false);
  vec3 pole = o + vec3{side * 38, 0, -89};
  m.cyl(pole, pole + vec3{0, 7, 0}, .1f, .07f, 8);
  for (int j = 0; j < 6; j++) {
    m.st = S(j % 2 ? 0xffffff : 0xe05020, M_CLOTH);
    vec3 p = pole + vec3{0, 7 - j * .14f, j * .55f};
    m.cyl(p, p + vec3{0, -.14f, .55f}, .46f - j * .05f, .41f - j * .05f, 10);
  }
}
