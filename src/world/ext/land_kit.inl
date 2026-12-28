// ============================================================================
//  GRIDLOCK '02 — LandKit Architectural Helper Facade
//  Included inside gridlock_kit_impl::Kit so extension landmarks can build
//  authentic Fall 2002 NYC buildings, plazas, and skateable ledges safely
//  without touching 4,000-line core kit_*.inl files.
//
//  IMPORTANT: Do NOT add non-static data members to Kit!
//  Any atlas UVs in lm_<slug>.inl MUST be `inline static vec4`.
// ============================================================================

struct ExtPad {
  float x0, x1, z0, z1;  // safe buildable interior rectangle (inset from sidewalks)
  float cx, cz;          // center of buildable rectangle
  float w, d;            // width (east-west, x) and depth (north-south, z)
  float kx0, kx1, kz0, kz1;  // full kerb rectangle (for clamping)
};

struct ExtTier {
  float hw, hd;  // half-width (x), half-depth (z)
  float y0, y1;  // bottom and top height above CURB
};

// Lays surrounding roads, sidewalks, kerbs, and street furniture clearance,
// and returns the exact safe buildable pad inside the sidewalk.
ExtPad extBlockBase(const Block &b, bool nr, float walkInset = 5.2f) {
  roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
  for (auto &p : b.pad) {
    pavement(p, {}, 0, nr);
  }
  if (nr) {
    // Perimeter streetlamps and trees along sidewalks (safe inset from corners)
    Rng r(b.id * 37 + 11);
    for (float x = b.x0 + 18; x < b.x1 - 14; x += 34) {
      prop(PR_LAMP, {x, 0, b.z0 + .65f}, -PI / 2);
      prop(PR_LAMP, {x + 12, 0, b.z1 - .65f}, PI / 2);
    }
    for (float z = b.z0 + 14; z < b.z1 - 12; z += 26) {
      prop(PR_LAMP, {b.x0 + .65f, 0, z}, PI);
      prop(PR_LAMP, {b.x1 - .65f, 0, z}, 0);
    }
    for (float x = b.x0 + 12; x < b.x1 - 10; x += 22) {
      if (r.chance(.65f)) prop(PR_TREE_A + r.i(3), {x, CURB, b.z0 + 1.4f}, r.r(0, TAU));
      if (r.chance(.65f)) prop(PR_TREE_A + r.i(3), {x + 6, CURB, b.z1 - 1.4f}, r.r(0, TAU));
    }
  }
  ExtPad pad;
  pad.kx0 = b.x0;
  pad.kx1 = b.x1;
  pad.kz0 = b.z0;
  pad.kz1 = b.z1;
  pad.x0 = b.x0 + walkInset;
  pad.x1 = b.x1 - walkInset;
  pad.z0 = b.z0 + walkInset;
  pad.z1 = b.z1 - walkInset;
  pad.cx = (pad.x0 + pad.x1) * .5f;
  pad.cz = (pad.z0 + pad.z1) * .5f;
  pad.w = pad.x1 - pad.x0;
  pad.d = pad.z1 - pad.z0;
  return pad;
}

// Draws an axis-aligned box and adds its collision solid when nr == true.
void extBox(vec3 lo, vec3 hi, Finish f, int surf, bool nr, bool thin = false) {
  MB m = mb();
  m.st = f;
  m.bbox(lo, hi);
  if (nr && surf >= 0) solidBox(lo, hi, surf, thin);
}

// Builds a classic NYC building mass using the game's procedural M_FACADE or
// M_CURTAIN shader, complete with stone base, cornice, gravel roof, and solid.
void extFacadeBox(float x0, float x1, float z0, float z1, float y0, float y1, unsigned wallCol, Mat mat, int style, unsigned trimCol, int seed, bool nr,
                  float baseH = 4.2f, bool insetRoof = false) {
  MB m = mb();
  const float H = y1 - y0;
  if (H <= 0.2f || x1 <= x0 + 0.2f || z1 <= z0 + 0.2f) return;
  const float stParam = (style & 7) / 8.f;
  const Finish wallF = S(wallCol, mat, mat == M_CURTAIN ? .18f : .88f, 0, mat == M_FACADE ? stParam : 0.f);
  const Finish trimF = S(trimCol, M_STONE, .82f, 0, 1.f);

  vec3 cr[4] = {{x0, y0, z1}, {x1, y0, z1}, {x1, y0, z0}, {x0, y0, z0}};
  for (int s = 0; s < 4; s++) {
    vec3 p = cr[s], q = cr[(s + 1) % 4], d = norm(q - p);
    float w = len(q - p);
    MB g = facade(p, d, cross(d, vec3{0, 1, 0}));
    g.st = wallF;
    float U = (seed * 7 + s * 3) * 32.f;
    g.quadUV({0, 0, 0}, {w, 0, 0}, {w, H, 0}, {0, H, 0}, {U, 0, U + w, H});
  }

  // An inset roof shares edges with the cornice instead of covering its top.
  const float top = y1 + .55f;
  auto roofFace = [&](float l, float r, float back, float front, float y) {
    m.quad({l, y, front}, {r, y, front}, {r, y, back}, {l, y, back});
  };
  m.st = S(0x5a554e, M_ROOF, .95f);
  if (insetRoof) {
    const float l = x0 + .55f, r = x1 - .55f, back = z0 + .55f, front = z1 - .55f;
    roofFace(l, r, back, front, top);
    m.st = trimF;
    roofFace(x0 - .22f, x1 + .22f, z0 - .22f, back, top);
    roofFace(x0 - .22f, x1 + .22f, front, z1 + .22f, top);
    roofFace(x0 - .22f, l, back, front, top);
    roofFace(r, x1 + .22f, back, front, top);
  } else {
    roofFace(x0, x1, z0, z1, y1);
  }

  // Stone base plinth & top cornice
  if (baseH > 0.f && baseH < H - 1.f) {
    m.st = trimF;
    m.bbox({x0 - .10f, y0, z0 - .10f}, {x1 + .10f, y0 + baseH, z1 + .10f}, 4 | 8);
  }
  m.st = trimF;
  const float cornH = nr ? .75f : .65f;
  m.bbox({x0 - .22f, y1 - cornH, z0 - .22f}, {x1 + .22f, top, z1 + .22f}, insetRoof ? 4 | 8 : 4);

  if (nr) {
    solidBox({x0, y0, z0}, {x1, y1 + .55f, z1}, mat == M_CURTAIN ? SF_METAL : SF_BRICK);
  }
}

// Builds a classic stepped NYC wedding-cake / Art Deco setback tower.
void extSetbackTower(float cx, float cz, const ExtTier *tiers, int nTiers, unsigned wallCol, unsigned trimCol, Mat mat, int style, int seed, bool nr) {
  for (int i = 0; i < nTiers; i++) {
    const ExtTier &t = tiers[i];
    extFacadeBox(cx - t.hw, cx + t.hw, cz - t.hd, cz + t.hd, CURB + t.y0, CURB + t.y1, wallCol, mat, style, trimCol, seed + i * 19, nr, i == 0 ? 4.4f : 0.f);
  }
}

// Stone/granite plaza slab with collision.
void extPlaza(float x0, float x1, float z0, float z1, float y, unsigned stoneCol, bool nr) {
  MB m = mb();
  m.st = S(stoneCol, M_PAVER, .88f, 0, .5f);
  m.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0});
  if (nr) solidBox({x0, -.2f, z0}, {x1, y, z1}, SF_CONCRETE);
}

// Skateable granite/concrete ledge with metal coping and grindable Rails.
void extGrindLedge(vec3 lo, vec3 hi, unsigned stoneCol, unsigned capCol, const char *name, bool nr) {
  if (!nr) {
    MB m = mb();
    m.st = S(stoneCol, M_STONE, .85f, 0, .7f);
    m.bbox(lo, hi, 4);
    return;
  }
  ledge(lo, hi, S(stoneCol, M_STONE, .85f, 0, .8f), SF_CONCRETE, name, S(capCol, M_METAL, .42f, 0, .7f), true);
}

// Stone planter box with dirt, shrubs/tree, and skateable rim.
void extPlanter(vec3 lo, vec3 hi, unsigned stoneCol, int seed, bool nr, bool withTree = true) {
  MB m = mb();
  m.st = S(stoneCol, M_STONE, .85f, 0, .8f);
  m.bbox(lo, hi, 4);
  m.st = S(0x3a2e24, M_GRASS, .96f);
  m.quad({lo.x + .2f, hi.y + .01f, hi.z - .2f}, {hi.x - .2f, hi.y + .01f, hi.z - .2f}, {hi.x - .2f, hi.y + .01f, lo.z + .2f},
         {lo.x + .2f, hi.y + .01f, lo.z + .2f});
  if (nr) {
    solidBox(lo, hi, SF_CONCRETE, true);
    if (hi.x - lo.x >= 2.2f) {
      rail({{lo.x, hi.y, lo.z}, {hi.x, hi.y, lo.z}}, SF_CONCRETE, "Planter Ledge");
      rail({{lo.x, hi.y, hi.z}, {hi.x, hi.y, hi.z}}, SF_CONCRETE, "Planter Ledge");
    }
  }
  if (withTree) {
    Rng r(seed);
    const vec3 c{(lo.x + hi.x) * .5f, hi.y, (lo.z + hi.z) * .5f};
    if (nr)
      prop(PR_TREE_A + r.i(3), c, r.r(0, TAU));
    else
      farTree(c, (const unsigned[]){0xb7a52a, 0xd99a1e, 0xc8761c}[r.i(3)]);
  }
}

// Classic NYC fabric awning or steel marquee canopy.
void extCanopy(float cx, float cz, float y, float hw, float hd, unsigned col, bool nr) {
  MB m = mb();
  m.st = S(col, M_CLOTH, .82f);
  m.bbox({cx - hw, y, cz - hd}, {cx + hw, y + .24f, cz + hd});
  if (nr) {
    m.st = S(0x282c30, M_METAL, .48f, 0, .5f);
    for (float sx : {-hw + .2f, hw - .2f}) {
      m.cyl({cx + sx, y + .24f, cz - hd + .2f}, {cx + sx, y + 1.1f, cz - hd}, .025f, .025f, 6, false);
    }
  }
}

// Rooftop water tower, stair bulkhead, and HVAC boxes (near LOD only).
void extRooftopKit(float x0, float x1, float z0, float z1, float roofY, int seed, bool nr) {
  if (!nr) return;
  Rng r(seed);
  MB m = mb();
  const float w = x1 - x0, d = z1 - z0;
  // Stair bulkhead
  if (w > 10.f && d > 10.f) {
    const float bx = lerp(x0 + 3.f, x1 - 6.f, r.f()), bz = lerp(z0 + 3.f, z1 - 6.f, r.f());
    Fracture::Fixture bulkhead(mesh, {bx + 1.9f, roofY, bz + 1.7f});
    m.st = S(0x7c7468, M_BRICK, .9f);
    m.bbox({bx, roofY, bz}, {bx + 3.8f, roofY + 3.1f, bz + 3.4f}, 4);
    m.st = S(0x464440, M_ROOF, .95f);
    m.bbox({bx - .12f, roofY + 3.1f, bz - .12f}, {bx + 3.92f, roofY + 3.25f, bz + 3.52f}, 4);
  }
  // Classic wooden NYC water tower
  if (w > 14.f && d > 14.f) {
    waterTower({x0 + w * .28f, roofY, z0 + d * .32f}, 1.0f);
  }
  // HVAC units
  m.st = S(0x888e92, M_METAL, .58f, 0, .35f);
  for (int i = 0; i < 2; i++) {
    float hx = lerp(x0 + 2.5f, x1 - 3.5f, r.f()), hz = lerp(z0 + 2.5f, z1 - 3.5f, r.f());
    Fracture::Fixture hvac(mesh, {hx + .9f, roofY, hz + .7f});
    m.bbox({hx, roofY, hz}, {hx + 1.8f, roofY + 1.1f, hz + 1.4f}, 4);
  }
}

// Clamped warm light for night-time atmosphere (cannot blow out bloom).
void extWarmLight(vec3 p, float radius = 14.f, vec3 col = {1.f, .82f, .54f}) {
  radius = clampf(radius, 4.f, 24.f);
  col = {clampf(col.x, 0.f, 2.2f), clampf(col.y, 0.f, 2.2f), clampf(col.z, 0.f, 2.2f)};
  lights.push_back({p, col, radius, {0, 0, 0}, 0});
}

// Dispatch hooks for extension landmarks & street vignettes
#include "world/ext/landmarks_includes.inc"
#include "world/ext/vig_ext_api.inl"

void paintExtLandmarks() {
#define GRIDLOCK_EXT_LANDMARK(id, slug, av, st, avSpan, stSpan, label, tier) lm_##slug##_paint();
#include "world/ext/landmarks_registry.inc"
#undef GRIDLOCK_EXT_LANDMARK
  paintExtVignettes();
}

bool extLandmarkBuild(const Block &b, bool nr) {
  switch (b.special) {
#define GRIDLOCK_EXT_LANDMARK(id, slug, av, st, avSpan, stSpan, label, tier) \
    case id:                                                                 \
      lm_##slug##_build(b, nr);                                              \
      return true;
#include "world/ext/landmarks_registry.inc"
#undef GRIDLOCK_EXT_LANDMARK
    default:
      return false;
  }
}
