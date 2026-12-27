// West-bank NJ Tunnel Control & Inspection Hoist perched on the south apron of the
// Palisade Tunnel Quay, clear of the live NJ portal ramp & River Rd junction.
inline static vec4 vig_palisade_works;
void vig_palisade_shaft_paint() {
  vig_palisade_works = gAtlas.add(416, 112, [](Paint &p) {
    p.all(0x164c3c);
    p.frame(0xeee7d4, 3, 3);
    p.text("PALISADE TUNNEL", F_COND, 42, 208, 74, 0xfff6df, 390);
    p.text("NJ VENTILATION  *  CONTROL", F_HELV, 19, 208, 28, 0xffc257, 376);
  });
}

void vig_palisade_shaft_build(bool nr) {
  const float x = -1278.f, z = 1047.f, y = NJ_LOW;
  MB m = mb();
  vec3 c{x, y, z};
  // Concrete maintenance access hatch & inspection gantry beside the NJ portal quay
  m.st = S(0x969184, M_STONE, .88f, 0, .8f);
  m.cyl(c, c + vec3{0, .75f, 0}, 4.5f, 4.5f, 20);
  m.st = S(0x4d5659, M_METAL, .65f);
  m.cyl(c + vec3{0, .75f, 0}, c + vec3{0, .85f, 0}, 3.9f, 3.9f, 20);
  for (int i = -3; i <= 3; ++i)
    m.box(c + vec3{float(i), .91f, 0}, {.09f, .06f, sqrtf(std::max(.5f, 15.f - i * i))});
  if (nr) solid(SOL_CYL, c, {4.5f, 0, 4.5f}, 0, y, y + .93f, y + .93f, SF_CONCRETE);
  // Rust-red steel inspection hoist trestle
  for (float s : {-1.f, 1.f}) {
    m.st = S(0x884433, M_METAL, .59f);
    for (float d : {-1.f, 1.f})
      extBox(c + vec3{d * 2.5f - .18f, 0, s * 5.2f - .18f}, c + vec3{d * 2.5f + .18f, 7.2f, s * 5.2f + .18f}, m.st, SF_METAL, nr);
    m.box(c + vec3{0, 7.2f, s * 5.2f}, {3.0f, .24f, .24f});
    m.box(c + vec3{s * .42f, 7.65f, 0}, {.14f, .25f, 5.8f});
  }
  m.st = S(0xd29229, M_METAL, .52f);
  m.box(c + vec3{0, 7.2f, 0}, {.9f, .42f, .75f});
  m.st = S(0x25292b, M_METAL, .5f);
  m.cyl(c + vec3{0, 6.8f, 0}, c + vec3{0, 3.6f, 0}, .05f, .05f, 6);
  m.box(c + vec3{0, 3.6f, 0}, {.16f, .32f, .25f});
  m.box(c + vec3{-2.5f, 5.4f, 0}, {.12f, 1.15f, 5.8f});
  sign(c + vec3{-2.63f, 4.4f, -3.4f}, {0, 0, 6.8f}, {0, 2.0f, 0}, vig_palisade_works, .18f);
  sign(c + vec3{-2.37f, 4.4f, 3.4f}, {0, 0, -6.8f}, {0, 2.0f, 0}, vig_palisade_works, .18f);
  if (!nr) return;
  prop(PR_CRASHBARREL, c + vec3{-6.f, 0, -4.5f});
  prop(PR_CRASHBARREL, c + vec3{6.f, 0, -4.5f});
  extWarmLight(c + vec3{0, 6.2f, 0}, 14);
}
