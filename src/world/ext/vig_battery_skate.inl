// ============================================================================
//  Extension Street Vignette: Battery Banks Skatepark
//  Zone: VZ_SOUTH at (728.0, 1864.0), radius 28.0m
//  Fall 2002 NYC concrete & brick-banked skatepark in Battery Park.
// ============================================================================

inline static vec4 vig_battery_skate_tSign;

void vig_battery_skate_paint() {
  vig_battery_skate_tSign = gAtlas.add(384, 112, [](Paint &p) {
    p.all(0x23382e);
    p.frame(0xd2c094, 5, 4);
    p.text("BATTERY BANKS SKATEPARK", F_IMPACT, 30, 192, 72, 0xf6eed6, 352);
    p.text("NYC PARKS & REC  *  SKATE AT YOUR OWN RISK", F_COND, 16, 192, 30, 0xe0c888, 348);
  });
}

void vig_battery_skate_build(bool nr) {
  const float ax = 728.00f, az = 1864.00f;
  const float y = terrainY(ax, az) + .04f;
  MB m = mb();
  const Finish con = S(0xb4afa4, M_SIDEWALK, .74f);
  const Finish smoothC = S(0xc2bdb0, M_STONE, .62f, 0, .7f);
  const Finish brick = S(0x8e3a2c, M_BRICK, .86f);
  const Finish iron = S(0xb8bcc0, M_METAL, .28f, 0, .9f);

  // Main concrete slab (44m x 32m) with low bevelled apron so skaters roll right in.
  m.st = con;
  m.quad({ax - 22, y, az + 16}, {ax + 22, y, az + 16}, {ax + 22, y, az - 16}, {ax - 22, y, az - 16});
  m.st = S(0x989184, M_STONE, .86f, 0, .6f);
  m.bbox({ax - 22.4f, y - .25f, az - 16.4f}, {ax + 22.4f, y - .01f, az + 16.4f}, 4);
  if (nr) solidBox({ax - 22.4f, y - .25f, az - 16.4f}, {ax + 22.4f, y, az + 16.4f}, SF_CONCRETE);

  // Park entrance signboard on the south-west corner (both LODs)
  extBox({ax - 20.5f, y, az + 14.5f}, {ax - 15.5f, y + 2.15f, az + 15.1f}, smoothC, SF_CONCRETE, nr);
  sign({ax - 20.2f, y + .65f, az + 15.12f}, {4.4f, 0, 0}, {0, 1.28f, 0}, vig_battery_skate_tSign, .08f);
  sign({ax - 15.8f, y + .65f, az + 14.48f}, {-4.4f, 0, 0}, {0, 1.28f, 0}, vig_battery_skate_tSign, .08f);

  if (!nr) {
    // Low-poly far silhouette: quarter pipes, spine, and central pyramid
    m.st = smoothC;
    for (float s : {-1.f, 1.f}) m.bbox({ax + s * 19.2f - 1.4f, y, az - 10.5f}, {ax + s * 19.2f + 1.4f, y + 2.0f, az + 7.5f});
    m.bbox({ax - 2.6f, y, az - 13.5f}, {ax + 2.6f, y + 1.65f, az - 5.5f});
    m.st = brick;
    m.bbox({ax - 3.6f, y, az - 1.8f}, {ax + 3.6f, y + .95f, az + 5.4f});
    return;
  }

  // 1. East & West Quarter Pipes facing each other
  quarter(ax + 18.2f, az - 1.5f, 0, 1.3f, 9.0f, 2.15f, 1.0f, "Battery East Quarter", y);
  quarter(ax - 18.2f, az - 1.5f, PI, 1.3f, 9.0f, 1.95f, 1.0f, "Battery West Quarter", y);

  // 2. Concrete Spine on the north side (air out here to grab Secret Tape!)
  quarter(ax - 1.3f, az - 9.5f, 0, 1.2f, 4.0f, 1.65f, .05f, "Battery Spine", y);
  quarter(ax + 1.3f, az - 9.5f, PI, 1.2f, 4.0f, 1.65f, .05f, "Battery Spine", y);

  // 3. Central Brick-Banked Pyramid with granite hubba & double-kink yellow rail
  const float h = .95f, bx = 2.6f, cz = az + 1.8f;
  m.st = brick;
  for (int i = 0; i < 4; i++) {
    vec3 f = yawDir(i * PI / 2), r{-f.z, 0, f.x};
    vec3 o{ax, y, cz};
    m.quad(o + f * (bx + 3.0f) + r * -bx + vec3{0, .004f, 0}, o + f * bx + r * -bx + vec3{0, h, 0},
           o + f * bx + r * bx + vec3{0, h, 0}, o + f * (bx + 3.0f) + r * bx + vec3{0, .004f, 0});
    m.quad(o + f * (bx + 3.0f) + r * bx + vec3{0, .004f, 0}, o + f * bx + r * bx + vec3{0, h, 0},
           o + r * (bx + 3.0f) + f * bx + vec3{0, .004f, 0}, o + r * (bx + 3.0f) + f * bx + vec3{0, .004f, 0});
    solid(SOL_WEDGE, o + f * (bx + 1.5f), {1.5f, 0, bx}, i * PI / 2 + PI, y - .1f, y, y + h, SF_BRICK);
  }
  m.st = smoothC;
  m.quad({ax - bx, y + h, cz + bx}, {ax + bx, y + h, cz + bx}, {ax + bx, y + h, cz - bx}, {ax - bx, y + h, cz - bx});
  solidBox({ax - bx, y - .1f, cz - bx}, {ax + bx, y + h, cz + bx}, SF_CONCRETE);
  ledge({ax - bx, y + h, cz - bx + .15f}, {ax + bx, y + h + .38f, cz - bx + .72f}, smoothC, SF_CONCRETE, "Battery Pyramid Hubba", iron);

  std::vector<vec3> kink{{ax - bx - 2.6f, y + .62f, cz + 1.75f},
                         {ax - bx + .2f, y + h + .46f, cz + 1.75f},
                         {ax + bx - .2f, y + h + .46f, cz + 1.75f},
                         {ax + bx + 2.6f, y + .62f, cz + 1.75f}};
  for (int i = 0; i < 3; i++) {
    pipeRail(kink[i], kink[i + 1], .036f, S(0xf2b21a, M_METAL, .34f), nullptr, 1.8f);
    rails.pop_back();
  }
  rail(kink, SF_METAL, "Battery Kink Rail");

  // 4. South Manual Pads & Granite Plaza Ledges
  slab({ax - 11.5f, y, az + 10.0f}, {ax - 5.5f, y + .34f, az + 12.8f}, smoothC, SF_CONCRETE);
  m.st = iron;
  for (float z : {az + 10.0f, az + 12.8f}) {
    m.bbox({ax - 11.5f, y + .29f, z - .02f}, {ax - 5.5f, y + .345f, z + .02f});
    rail({{ax - 11.5f, y + .345f, z}, {ax - 5.5f, y + .345f, z}}, SF_METAL, "Battery Manual Pad");
  }
  extGrindLedge({ax + 3.0f, y, az + 10.2f}, {ax + 12.5f, y + .56f, az + 11.4f}, 0x9c958a, 0x3c4a4a, "Harbor Plaza Ledge", nr);

  // 5. Flat Bar & Kicker Ramp
  pipeRail({ax + 6.5f, y + .42f, az - 5.8f}, {ax + 13.5f, y + .42f, az - 5.8f}, .034f, S(0xc83220, M_METAL, .36f), "Battery Flat Bar", 3.0f, true);
  kicker(ax + 10.8f, az - 12.4f, PI, 1.25f, 1.25f, .64f, y);

  // 6. Angled Concrete Wallride with 2002 NYC Graffiti Tags
  m.st = S(0x9a958b, M_STONE, .82f, 0, 1);
  m.quad({ax - 14.5f, y, az - 14.0f}, {ax - 5.5f, y, az - 14.0f}, {ax - 5.5f, y + 2.4f, az - 15.1f}, {ax - 14.5f, y + 2.4f, az - 15.1f});
  m.bbox({ax - 14.5f, y, az - 15.4f}, {ax - 5.5f, y + 2.4f, az - 15.1f});
  solid(SOL_WEDGE, {ax - 10.0f, 0, az - 14.55f}, {.55f, 0, 4.5f}, -PI / 2, y - .1f, y, y + 2.4f, SF_CONCRETE);
  rail({{ax - 14.5f, y + 2.42f, az - 15.15f}, {ax - 5.5f, y + 2.42f, az - 15.15f}}, SF_CONCRETE, "Battery Wallride Lip");
  const vec3 wUp = norm(vec3{0, 2.4f, -1.1f});
  for (int i = 0; i < 2; i++) decal(m, vec3{ax - 13.7f + i * 4.3f, y + .25f, az - 14.08f}, {3.6f, 0, 0}, wUp * 1.5f, tTags[i * 3 + 1]);
  groundArt({ax + 8.5f, 0, az + 3.2f}, {3.2f, 0, 0}, {0, 0, -3.2f}, tTags[2], y + .012f);

  // 7. Chain-link backdrop fence (north & east edges) + seating & sodium lights
  fence({ax - 22.0f, y, az - 16.0f}, {ax + 22.0f, y, az - 16.0f}, 2.8f);
  fence({ax + 22.0f, y, az - 16.0f}, {ax + 22.0f, y, az + 16.0f}, 2.8f);
  prop(PR_BENCH, {ax - 1.5f, y, az + 14.2f}, 0);
  prop(PR_BENCH, {ax + 15.5f, y, az + 14.2f}, 0);
  prop(PR_TRASH, {ax - 4.2f, y, az + 14.4f}, 0);
  for (float sx : {-19.5f, 0.f, 19.5f}) {
    prop(PR_LANTERN, {ax + sx, y, az + 15.2f});
    extWarmLight({ax + sx, y + 3.8f, az + 13.5f}, 14.f);
  }
  prop(PR_LANTERN, {ax + 19.5f, y, az - 14.6f});
  extWarmLight({ax + 19.5f, y + 3.8f, az - 13.0f}, 14.f);
  prop(PR_LANTERN, {ax - 19.5f, y, az - 14.6f});
  extWarmLight({ax - 19.5f, y + 3.8f, az - 13.0f}, 14.f);
}
