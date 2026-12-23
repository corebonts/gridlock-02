// West Side Depot, 41st to 42nd. Local coordinates in metres above the apron.
inline static vec4 lm_west_depot_name, lm_west_depot_bays[4];
void lm_west_depot_paint() {
  lm_west_depot_name = gAtlas.add(512, 96, [](Paint& p) {
    p.all(0x16314b);
    p.frame(0xe4c679, 4, 3);
    p.text("WEST SIDE BUS DEPOT", F_COND, 50, 256, 61, 0xffefd1, 484);
    p.text("METROPOLITAN TRANSIT   *   41 STREET", F_HELV, 18, 256, 21, 0xf6bf46, 468);
  });
  for (int i = 0; i < 4; i++)
    lm_west_depot_bays[i] = gAtlas.add(96, 48, [i](Paint& p) {
      p.all(0xf0af32);
      const char* numbers[] = {"01", "02", "03", "04"};
      p.text(numbers[i], F_IMPACT, 40, 48, 24, 0x182634, 82);
    });
}
void lm_west_depot_build(const Block& b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.cx, z = pad.cz, y = CURB + .02f;
  const vec3 o{x, y, z};
  MB m = mb();
  auto box = [&](vec3 a, vec3 c, Finish f, int surf = -1) { extBox(o + a, o + c, f, surf, nr); };
  const auto brick = S(0x884638, M_BRICK, .9f), stone = S(0xb9ae99, M_STONE, .84f), steel = S(0x263645, M_METAL, .45f),
             gold = S(0xe7a329, M_PAINT), white = S(0xf0e3c9, M_PAINT);
  extPlaza(pad.x0, pad.x1, pad.z0, pad.z1, y, 0x88847b, nr);
  // Dispatch offices and the old brick stack.
  extFacadeBox(x - 73, x - 42, z - 20, z + 16, y, 19, 0x934838, M_FACADE, 2, 0xcac0a8, b.id, nr);
  if (nr) extRooftopKit(x - 73, x - 42, z - 20, z + 16, 19, b.id, true);
  box({-69, 18, -16}, {-65, 34, -12}, brick, SF_BRICK);
  box({-69.2f, 33, -16.2f}, {-64.8f, 33.6f, -11.8f}, stone);
  extCanopy(x - 57, z + 18, 4, 10, 2, 0x16314b, nr);
  sign(o + vec3{-69, 5, 16.3f}, {23, 0, 0}, {0, 4.3f, 0}, lm_west_depot_name, .18f);
  // Continuous roof slab leaves six metres of headroom under the beams.
  box({-37, 6, -17}, {37, 7, 17}, stone, SF_CONCRETE);
  for (int i = -2; i <= 2; i++) {
    float a = i * 18.f;
    box({a - 1, 0, -17}, {a + 1, 6, 17}, brick, SF_BRICK);
    for (float s : {-1.f, 1.f}) {
      box({a - 1.1f, 0, s * 17 - .18f}, {a + 1.1f, 1, s * 17 + .18f}, steel);
      if (nr)
        for (float t : {-1.35f, 1.35f}) prop(PR_BOLLARD, o + vec3{a + t, 0, s * 17.6f}, 0);
    }
    if (i == 2) break;
    float c = a + 9;
    for (float s : {-1.f, 1.f}) {
      sign(o + vec3{c - 1.5f * s, 6.01f, s * 17.05f}, {3 * s, 0, 0}, {0, .98f, 0}, lm_west_depot_bays[i + 2], .14f);
      box({c + s * 4, .01f, -23}, {c + s * 4 + .14f, .025f, 23}, gold);
      if (nr) {
        box({c - 2, 5.88f, 10 * s - .2f}, {c + 2, 6, 10 * s + .2f}, S(0xffe6ae, M_GLOW, .4f, .7f));
        extWarmLight(o + vec3{c, 5.5f, 10 * s}, 14);
      }
    }
  }
  // Eastern access ramp with two continuous coping rails.
  vec3 foot = o + vec3{72, 0, 0}, top = o + vec3{37, 7, 0}, w{0, 0, 3};
  m.st = stone;
  m.quad(foot - w, top - w, top + w, foot + w);
  if (nr) slope(foot, top, 3, .4f, 0, SF_CONCRETE);
  for (float s : {-1.f, 1.f}) {
    vec3 a = foot + w * s, c = top + w * s;
    m.st = stone;
    vec3 base = c - vec3{0, 7, 0};
    if (s > 0) m.quad(a, c, base, a);
    else m.quad(a, base, c, a);
    vec3 h{0, .65f, 0};
    m.st = steel;
    m.cyl(a + h, c + h, .065f, .065f, 6, true);
    if (nr) {
      rail({a + h, c + h}, SF_METAL, "Depot Descent");
      for (int i = 0; i <= 10; i++) {
        vec3 p = a + (c - a) * (i * .1f);
        m.cyl(p, p + h, .045f, .045f, 5, false);
      }
    }
    extGrindLedge(o + vec3{43, 0, s * 14}, o + vec3{64, .52f, s * 14 + 1}, 0x9b9389, 0x414044, "Bus Apron", nr);
  }
  // Rooftop asphalt court and perimeter skate line.
  box({-16, 7, -9}, {16, 7.035f, 9}, S(0x416859, M_ASPHALT));
  for (float a : {-14.f, 0.f, 14.f}) box({a - .06f, 7.04f, -7.5f}, {a + .06f, 7.05f, 7.5f}, white);
  for (float s : {-1.f, 1.f}) {
    box({-14, 7.04f, 7.5f * s - .06f}, {14, 7.05f, 7.5f * s + .06f}, white);
    box({15 * s - .1f, 7, -.1f}, {15 * s + .1f, 10.8f, .1f}, steel, SF_METAL);
    box({13.7f * s - .06f, 9.95f, -.95f}, {13.7f * s + .06f, 11.1f, .95f}, white);
    box({14.35f * s - .65f, 10.5f, -.07f}, {14.35f * s + .65f, 10.65f, .07f}, steel);
    extGrindLedge(o + vec3{-12, 7, 12 * s}, o + vec3{12, 7.5f, 12 * s + 1}, 0xaca394, 0x464644, "Overtime", nr);
    if (nr) {
      extWarmLight(o + vec3{15 * s, 12, 0}, 20);
      for (int i = 0; i < 24; i++) {
        auto ring = [&](int j, float r, float a) { return o + vec3{a + r * cosf(TAU * j / 24), 0, r * sinf(TAU * j / 24)}; };
        m.st = S(0xc8491c, M_METAL);
        m.cyl(ring(i, .24f, 13.4f * s) + vec3{0, 10.08f, 0}, ring(i + 1, .24f, 13.4f * s) + vec3{0, 10.08f, 0}, .025f, .025f, 5, false);
        if (s < 0) continue;  // Draw the center circle once.
        m.st = white;
        m.cyl(ring(i, 1.8f, 0) + vec3{0, 7.04f, 0}, ring(i + 1, 1.8f, 0) + vec3{0, 7.04f, 0}, .05f, .05f, 5, false);
      }
    }
  }
  auto fence = [&](vec3 a, vec3 c, int n) {
    vec3 h{0, 3, 0};
    a = a + o;
    c = c + o;
    m.st = steel;
    m.cyl(a + h, c + h, .05f, .05f, 5, false);
    for (int i = 0; i <= n; i++) {
      vec3 p = a + (c - a) * (float(i) / n);
      m.cyl(p, p + h, .06f, .06f, 5, false);
    }
    if (!nr) return;
    solidBox({std::min(a.x, c.x) - .05f, a.y, std::min(a.z, c.z) - .05f}, {std::max(a.x, c.x) + .05f, a.y + 3, std::max(a.z, c.z) + .05f},
             SF_METAL, true);
    m.st = S(0x333b40, M_FENCE);
    m.quadUV(a, c, c + h, a + h, {0, 0, len(c - a), 3});
    m.quadUV(c, a, a + h, c + h, {0, 0, len(c - a), 3});
  };
  for (float s : {-1.f, 1.f}) {
    fence({-36, 7, 16 * s}, {36, 7, 16 * s}, 18);
    fence({36, 7, 3 * s}, {36, 7, 16 * s}, 4);
  }
  fence({-36, 7, -16}, {-36, 7, 16}, 8);
}
