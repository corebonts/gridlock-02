#pragma once
// ============================================================================
//  BUILDING & ENVIRONMENTAL DESTRUCTION (Tier 1 + Tier 2)
//  - Shader blast-damage zones (shattered windows, soot plumes, craters, embers)
//    shared seamlessly across near and far tile meshes.
//  - Instanced building rubble pool (brick, limestone, concrete, glass frames,
//    window AC units, cedar water-tower planks, torn awnings).
//  - Skateable/driveable ground rubble mounds with pooled dynamic solids.
//  - Long-range smoldering skyscraper smoke vents & rooftop water-tower deluges.
//  - Pure silent offscreen reset (>420m & outside camera frustum & >=45s age).
// ============================================================================

struct DestructionMgr {
  static constexpr int MAX_BLASTS = FrameU::BLAST_MAX;
  static constexpr int RUBBLE_N = 96;
  static constexpr int RUBBLE_LITE_N = 40;
  static constexpr int MAX_MOUNDS = 14;
  static constexpr int MAX_VENTS = 18;
  static constexpr int MAX_DELUGES = 6;
  static constexpr int MOUND_VARIANTS = 3;
  static constexpr int MAX_LOTS = 32;
  static constexpr int MAX_ACTORS = 3;
  static constexpr int MAX_MAINS = 6;
  static constexpr int MAX_CHARGES = 8;
  static constexpr float EVICT_DIST = 420.f;
  static constexpr float EVICT_AGE = 45.f;

  enum RubbleKind {
    RB_BRICK,
    RB_STONE,
    RB_CONCRETE,
    RB_GLASS_FRAME,
    RB_AC_UNIT,
    RB_PLANK,
    RB_AWNING,
    RB_COUNT
  };

  struct BlastZone {
    bool on = false;
    vec3 p{};
    float r = 0.f;
    float heat = 0.f;       // 0..1 glowing interior fire embers
    float style = 0.f;      // 0 = blast crater/shatter, 1 = storefront/glass smash, 2 = masonry chip
    float seed = 0.f;
    float sootScale = 1.f;
    float createdAt = 0.f;
    float touchedAt = 0.f;
  };

  struct RubbleBit {
    bool on = false, still = false;
    uint8_t kind = 0;
    vec3 c{}, v{}, w{}, h{}, tint{1, 1, 1};
    quat q{};
    float scale = 1.f, t = 0.f, rest = 0.f;
    bool hitDustDone = false;
  };

  struct RubbleMound {
    bool on = false;
    int variant = 0;
    vec3 p{};
    float yaw = 0.f, scale = 1.f;
    vec3 tint{0.65f, 0.55f, 0.48f};
    int dynSol = -1;
    float createdAt = 0.f;
    float touchedAt = 0.f;
  };

  struct SmolderVent {
    bool on = false;
    vec3 p{}, n{0, 1, 0};
    float scale = 1.f;
    float life = 0.f, maxLife = 40.f;
    float acc = 0.f;
    bool hasFire = true;
  };

  struct WaterDeluge {
    bool on = false;
    vec3 p{};
    float t = 0.f, life = 22.f;
    float acc = 0.f;
  };

  struct PinnedTile {
    int tileId = -1;
    vec3 p{};
    float touchedAt = 0.f;
  };

  struct LotTrack {
    bool on = false;
    int blockId = -1, lotIdx = -1, tileId = -1;
    float hp = 0.f, maxHp = 200.f;
    float topHp = 0.f, maxTopHp = 180.f;
    bool hasUpperTier = false;
    bool topCollapsed = false;
    bool collapsed = false;
    bool telegraphing = false;
    int pendingCollapseId = -1;
    int pendingStartTier = 0;
    float telegraphT = 0.f;
    vec3 impactDir{1, 0, 0};
    vec3 footCenter{};
    float height = 0.f, radius = 10.f;
    uint32_t wallCol = 0;
    float touchedAt = 0.f;
  };

  struct CollapseChunk {
    GpuMesh mesh;
    vec3 pivot0{}, pos{}, vel{}, angVel{};
    vec3 vel0{}, angVel0{};
    quat q{};
    float y0 = 0.f, y1 = 0.f;
    float delay = 0.f, sink = 0.f;
    bool hitBottom = false, on = false;
  };

  struct CollapseActor {
    bool on = false, liveDone = false;
    int blockId = -1, lotIdx = -1, startTier = 0;
    vec3 footCenter{}, tiltAxis{0, 0, 1}, tint{.72f, .66f, .58f};
    float height = 20.f, radius = 10.f, t = 0.f, maxT = 4.2f, dustAcc = 0.f, startTime = 0.f;
    bool tipMode = false, crushFired = false, isCurtain = false;
    int nChunks = 0;
    CollapseChunk ch[4];
    void freeMeshes() {
      for (int i = 0; i < 4; i++) {
        ch[i].mesh.free();
        ch[i].on = false;
      }
      nChunks = 0;
      on = false;
      liveDone = false;
    }
  };

  struct MainJet {
    bool on = false;
    bool fire = false;  // true = ruptured NYC gas main flame jet, false = pressurized steam main
    vec3 p{};
    float t = 0.f, life = 26.f, acc = 0.f;
  };

  struct Charge {
    bool on = false, stuck = false, armed = false;
    vec3 p{}, v{}, n{0, 1, 0};
    quat q{};
    int stickSol = -1;
    int stickCar = -1;
    uint32_t stickGen = 0;
    vec3 stickLocal{};
    float fuse = -1.f;  // >= 0 once remote detonator triggered (staggered controlled demolition!)
    float age = 0.f;
  };

  struct ChargeDet {
    vec3 p{}, n{0, 1, 0};
    int hitSol = -1;
  };

  BlastZone blasts[MAX_BLASTS]{};
  RubbleBit rubble[RUBBLE_N]{};
  RubbleMound mounds[MAX_MOUNDS]{};
  SmolderVent vents[MAX_VENTS]{};
  WaterDeluge deluges[MAX_DELUGES]{};
  MainJet mains[MAX_MAINS]{};
  Charge charges[MAX_CHARGES]{};
  LotTrack lots[MAX_LOTS]{};
  CollapseActor actors[MAX_ACTORS]{};
  std::vector<World::RebuildResult> readyRebuilds;
  std::vector<vec4> crushWaves;  // xyz = center, w = radius (drained by game_loop for car crush, props, shake, police)
  std::vector<ChargeDet> pendingDets;
  std::vector<PinnedTile> pinnedTiles;
  int nextCollapseId = 1;
  // Rolling Fall 2002 NYC property-damage mayhem tally (ephemeral per spree, zero save.txt changes)
  long mayhemCash = 0;
  int mayhemBuildings = 0;
  float mayhemT = 0.f;
  std::string bannerTitle, bannerSub;
  float bannerT = 0.f;

  GpuMesh rubbleMesh[RB_COUNT];
  GpuMesh moundMesh[MOUND_VARIANTS];
  GpuMesh chargeMesh;
  bool initialized = false;
  float lastEvict = 0.f;
  vec3 lastCamPos{0, 0, 0}, lastCamFwd{1, 0, 0};
  Rng r{2002};

  void buildPrototypes() {
    auto upload = [](GpuMesh &dst, const Mesh &m) {
      if (!m.i.empty()) dst.upload(m);
    };
    // 0: Brick masonry chunk (white base so per-instance tint matches building l.wall)
    {
      Mesh m;
      MB b(&m);
      b.st = S(0xffffff, M_BRICK, .92f);
      b.box({0, 0, 0}, {.24f, .14f, .18f});
      b.box({.10f, .07f, .05f}, {.14f, .10f, .12f});
      b.st = S(0x7c7872, M_STONE, .94f);
      b.box({-.11f, -.04f, -.06f}, {.11f, .09f, .10f});
      upload(rubbleMesh[RB_BRICK], m);
    }
    // 1: Limestone cornice / facade slab (white base for building tint)
    {
      Mesh m;
      MB b(&m);
      b.st = S(0xffffff, M_STONE, .85f, 0, .7f);
      b.box({0, 0, 0}, {.42f, .14f, .24f});
      b.box({-.14f, .10f, .04f}, {.22f, .09f, .16f});
      upload(rubbleMesh[RB_STONE], m);
    }
    // 2: Fractured concrete slab with dark soot edge
    {
      Mesh m;
      MB b(&m);
      b.st = S(0x9a968e, M_STONE, .92f, 0, .5f);
      b.box({0, 0, 0}, {.36f, .12f, .30f});
      b.st = S(0x3a3836, M_METAL, .65f, 0, .4f);
      b.cyl({-.38f, 0, -.06f}, {.48f, .02f, .04f}, .018f, .016f, 5, false);
      b.cyl({-.26f, -.02f, .12f}, {.42f, .03f, .14f}, .016f, .016f, 5, false);
      upload(rubbleMesh[RB_CONCRETE], m);
    }
    // 3: Twisted dark aluminum window mullion frame
    {
      Mesh m;
      MB b(&m);
      b.st = S(0x282d30, M_METAL, .42f, 0, .65f);
      b.box({0, .46f, 0}, {.52f, .04f, .04f});
      b.box({0, -.46f, 0}, {.48f, .04f, .04f});
      b.box({-.48f, 0, 0}, {.04f, .48f, .04f});
      b.box({.48f, .04f, 0}, {.04f, .44f, .04f});
      b.box({0, .02f, 0}, {.46f, .028f, .03f});
      upload(rubbleMesh[RB_GLASS_FRAME], m);
    }
    // 4: Fall 2002 NYC tenement window AC unit
    {
      Mesh m;
      MB b(&m);
      b.st = S(0xc6c1b4, M_METAL, .55f, 0, .35f);
      b.box({0, 0, 0}, {.32f, .21f, .27f});
      b.st = S(0x242628, M_METAL, .60f, 0, .4f);
      b.box({.31f, .02f, -.05f}, {.025f, .15f, .18f});
      b.st = S(0x4a4d50, M_METAL, .50f, 0, .5f);
      b.box({.315f, -.05f, .19f}, {.02f, .09f, .04f});
      upload(rubbleMesh[RB_AC_UNIT], m);
    }
    // 5: Splintered cedar water-tower plank
    {
      Mesh m;
      MB b(&m);
      b.st = S(0x745036, M_WOOD, .92f, 0, .6f);
      b.box({0, 0, 0}, {.68f, .035f, .10f});
      b.box({.18f, .01f, .04f}, {.32f, .028f, .06f});
      upload(rubbleMesh[RB_PLANK], m);
    }
    // 6: Torn storefront awning / canopy strip
    {
      Mesh m;
      MB b(&m);
      b.st = S(0xffffff, M_CLOTH, .88f);
      b.box({0, 0, 0}, {.55f, .025f, .28f});
      b.st = S(0x363a3c, M_METAL, .45f, 0, .7f);
      b.cyl({-.54f, -.01f, -.25f}, {.54f, -.01f, -.25f}, .018f, .018f, 5, false);
      upload(rubbleMesh[RB_AWNING], m);
    }
    // Ground rubble mound variants (organic jagged rubble heap + scattered masonry slabs + rebar, tinted to wallCol)
    for (int v = 0; v < MOUND_VARIANTS; v++) {
      Mesh m;
      MB b(&m);
      Rng mr(901 + v * 37);
      // Irregular sculpted gravel/dust core built from tapered faceted rings (no stepped boxes!)
      b.st = S(0x5c5750, M_ROCK, .96f);
      const int segs = 12;
      vec3 peak{mr.r(-.25f, .25f), .86f + mr.r(0.f, .18f), mr.r(-.2f, .2f)};
      std::vector<vec3> ring0(segs), ring1(segs);
      for (int i = 0; i < segs; i++) {
        float a = TAU * i / segs;
        float r0 = (1.75f + mr.r(-.28f, .38f)) * (1.f + .18f * cosf(a * 2.f + v));
        float r1 = r0 * mr.r(.48f, .64f);
        ring0[i] = {cosf(a) * r0, 0.f, sinf(a) * r0 * .78f};
        ring1[i] = {cosf(a) * r1 + peak.x * .4f, .44f + mr.r(-.08f, .14f), sinf(a) * r1 * .78f + peak.z * .4f};
      }
      for (int i = 0; i < segs; i++) {
        int j = (i + 1) % segs;
        b.quad(ring0[j], ring0[i], ring1[i], ring1[j]);
        vec3 n = norm(cross(ring1[i] - peak, ring1[j] - peak));
        uint32_t k0 = b.vert(ring1[j], n, {ring1[j].x, ring1[j].z});
        b.vert(ring1[i], n, {ring1[i].x, ring1[i].z});
        b.vert(peak, n, {peak.x, peak.z});
        b.tri(k0, k0 + 1, k0 + 2);
      }
      // 24 varied-angle masonry/brick/concrete slabs & spilled edge rubble
      for (int i = 0; i < 24; i++) {
        float a = mr.r(0, TAU);
        bool edge = i >= 16;
        float dist = edge ? mr.r(1.35f, 2.25f) : mr.r(.10f, 1.45f);
        float px = cosf(a) * dist * 1.05f, pz = sinf(a) * dist * .80f;
        float py = edge ? mr.r(.05f, .16f) : std::max(.12f, .78f * (1.f - dist / 1.9f)) + mr.r(-.06f, .12f);
        b.X = mTrans({px, py, pz}) * mQuat(qnorm(qaxis(mr.dir(), mr.r(.15f, 3.0f))));
        int matPick = i % 4;
        if (matPick == 0)
          b.st = S(0x7c7872, M_STONE, .94f, 0, .5f);
        else if (matPick == 1)
          b.st = S(0xc8c0b2, M_STONE, .88f, 0, .6f);
        else
          b.st = S(0xffffff, M_BRICK, .92f);
        float s = edge ? mr.r(.55f, .95f) : mr.r(.75f, 1.25f);
        b.box({0, 0, 0}, {mr.r(.16f, .38f) * s, mr.r(.07f, .16f) * s, mr.r(.14f, .32f) * s});
      }
      // Protruding twisted dark steel rebar & broken frame struts
      b.X = mat4();
      b.st = S(0x282624, M_METAL, .70f, 0, .5f);
      for (int i = 0; i < 5; i++) {
        vec3 s0{mr.r(-.9f, .9f), .22f, mr.r(-.65f, .65f)};
        vec3 s1 = s0 + vec3{mr.r(-.8f, .8f), mr.r(.42f, 1.05f), mr.r(-.8f, .8f)};
        b.cyl(s0, s1, .020f, .015f, 5, false);
      }
      upload(moundMesh[v], m);
    }
    // Fall 2002 olive-drab canvas demolition satchel charge with dark straps & blinking LED module
    {
      Mesh m;
      MB b(&m);
      b.st = S(0x4b5338, M_CLOTH, .88f);
      b.roundBox({0, 0, 0}, {.18f, .075f, .13f}, .02f);
      b.st = S(0x202224, M_METAL, .55f, 0, .4f);
      for (float sx : {-.09f, .09f}) b.box({sx, 0, 0}, {.022f, .082f, .136f});
      b.box({0, .085f, 0}, {.055f, .018f, .045f});
      b.st = S(0xff2a1a, M_GLOW, .35f, .85f);
      b.box({.025f, .105f, 0}, {.014f, .012f, .014f});
      upload(chargeMesh, m);
    }
  }

  void init() {
    clear();
    if (!initialized) {
      buildPrototypes();
      initialized = true;
    }
  }

  void clear() {
    for (auto &b : blasts) b = BlastZone();
    for (auto &o : rubble) o = RubbleBit();
    for (auto &m : mounds) {
      if (m.dynSol >= 0 && m.dynSol < (int)W.sol.size()) hideMoundSolid(m.dynSol);
      m.on = false;
      m.touchedAt = 0.f;
    }
    for (auto &v : vents) v = SmolderVent();
    for (auto &d : deluges) d = WaterDeluge();
    for (auto &mj : mains) mj = MainJet();
    for (auto &ch : charges) ch = Charge();
    for (auto &l : lots) l = LotTrack();
    for (auto &a : actors) a.freeMeshes();
    readyRebuilds.clear();
    crushWaves.clear();
    pendingDets.clear();
    mayhemCash = 0;
    mayhemBuildings = 0;
    mayhemT = 0.f;
    bannerT = 0.f;
    pinnedTiles.clear();
    for (auto &t : W.tile) {
      t->pinned = false;
      t->collapseMask = LotCollapseMask();
    }
    R.nBlasts = 0;
    lastEvict = 0.f;
  }

  static void hideMoundSolid(int id) {
    Solid s{};
    s.t = SOL_BOX;
    s.cx = s.cz = 0;
    s.hx = s.hz = .1f;
    s.cs = 1;
    s.sn = 0;
    s.y0 = 1e6f;
    s.ya = s.yb = -1e6f;
    s.surf = SF_BRICK;
    W.updateDynSolid(id, s);
  }

  static int clampInt(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
  static void sfxAt(int sfx, vec3 p, float vol, float pitch = 1.f) { snd.at(sfx, p, std::min(vol, 1.2f), pitch); }
  static mat4 scaleMat(float k) {
    mat4 m;
    m.m[0] = m.m[5] = m.m[10] = k;
    return m;
  }

  static vec3 wallTintOf(uint32_t hex) {
    if (!hex) return {.74f, .66f, .58f};
    vec3 c = rgb(hex);
    // Keep rubble readable in sunlight/shadow (avoid pitch black)
    return {clampf(c.x * 1.15f, .28f, 1.f), clampf(c.y * 1.15f, .25f, 1.f), clampf(c.z * 1.15f, .22f, 1.f)};
  }

  void pinNear(vec3 p) {
    for (auto &t : W.tile) {
      if (t->kind == TK_WATER || t->state != Tile::LIVE) continue;
      if (t->dist(p) < 18.f) {
        t->pinned = true;
        bool found = false;
        for (auto &pt : pinnedTiles) {
          if (pt.tileId == t->id) {
            pt.p = p;
            pt.touchedAt = gTime;
            found = true;
            break;
          }
        }
        if (!found && pinnedTiles.size() < 32) pinnedTiles.push_back({t->id, p, gTime});
      }
    }
  }

  bool isOutOfSightForEvict(vec3 p, float touchedAt, vec3 camPos, vec3 camFwd) const {
    if (gTime - touchedAt < EVICT_AGE) return false;
    vec3 d = p - camPos;
    float dist = len(d);
    if (dist <= EVICT_DIST) return false;
    return dot(d / std::max(dist, 1e-3f), camFwd) < -0.15f;
  }

  // Register or merge a shader blast scar / shattered-window zone.
  void addBlastZone(vec3 p, float radius, float heat, float style, float sootScale = 1.f) {
    // 1. Merge into nearby blast of compatible style so multi-rocket barrages carve a larger, deeper wound.
    for (auto &b : blasts) {
      if (!b.on) continue;
      if (fabsf(b.style - style) < .5f && len(b.p - p) < (b.r + radius) * .42f) {
        float w = radius / std::max(.1f, b.r + radius);
        b.p = lerp(b.p, p, w * .45f);
        b.r = std::min(12.0f, std::max(b.r, radius) + radius * .28f);
        b.heat = std::max(b.heat, heat);
        b.sootScale = std::max(b.sootScale, sootScale);
        b.touchedAt = gTime;
        pinNear(b.p);
        return;
      }
    }
    // 2. Find an empty slot, or evict the best out-of-frustum / farthest slot.
    int pick = -1;
    for (int i = 0; i < MAX_BLASTS; i++) {
      if (!blasts[i].on) {
        pick = i;
        break;
      }
    }
    if (pick < 0) {
      float bestScore = -1e9f;
      for (int i = 0; i < MAX_BLASTS; i++) {
        vec3 d = blasts[i].p - lastCamPos;
        float dist = len(d);
        float behind = dot(d / std::max(dist, 1e-3f), lastCamFwd) < -0.1f ? 500.f : 0.f;
        float minor = blasts[i].style >= 1.5f ? 220.f : 0.f;
        float score = dist + behind + minor + (gTime - blasts[i].touchedAt) * 1.5f;
        if (score > bestScore) {
          bestScore = score;
          pick = i;
        }
      }
    }
    BlastZone &z = blasts[pick];
    z.on = true;
    z.p = p;
    z.r = radius;
    z.heat = heat;
    z.style = style;
    z.seed = r.r(0.f, 100.f);
    z.sootScale = sootScale;
    z.createdAt = z.touchedAt = gTime;
    pinNear(p);
  }

  void addRubble(int kind, vec3 pos, vec3 vel, vec3 spin, vec3 tint, float scale = 1.f) {
    const int cap = R.lite ? RUBBLE_LITE_N : RUBBLE_N;
    int pick = -1;
    float worst = -1.f;
    for (int i = 0; i < cap; i++) {
      if (!rubble[i].on) {
        pick = i;
        break;
      }
      float score = rubble[i].t + (rubble[i].still ? 60.f : 0.f) + len(rubble[i].c - lastCamPos) * .45f;
      if (score > worst) {
        worst = score;
        pick = i;
      }
    }
    if (pick < 0) return;
    static const vec3 H[RB_COUNT] = {
        {.26f, .16f, .20f}, {.42f, .16f, .24f}, {.38f, .14f, .30f}, {.50f, .46f, .06f},
        {.32f, .21f, .27f}, {.68f, .05f, .10f}, {.55f, .04f, .28f},
    };
    RubbleBit &o = rubble[pick];
    o.on = true;
    o.still = false;
    o.kind = (uint8_t)clampInt(kind, 0, RB_COUNT - 1);
    o.c = pos;
    o.v = vel;
    o.w = spin;
    o.h = H[o.kind] * scale;
    o.tint = tint;
    o.q = qnorm(qaxis(r.dir(), r.r(0, TAU)));
    o.scale = scale;
    o.t = 0.f;
    o.rest = 0.f;
    o.hitDustDone = false;
  }

  void addSmolder(vec3 p, vec3 n, float scale, float life, bool hasFire = true) {
    // Merge if already smoldering right next to this spot
    for (auto &v : vents) {
      if (v.on && len(v.p - p) < 4.5f) {
        v.life = std::max(v.life, life);
        v.maxLife = std::max(v.maxLife, life);
        v.scale = std::max(v.scale, scale);
        v.hasFire |= hasFire;
        return;
      }
    }
    int pick = -1;
    float best = 1e9f;
    for (int i = 0; i < MAX_VENTS; i++) {
      if (!vents[i].on) {
        pick = i;
        break;
      }
      if (vents[i].life < best) {
        best = vents[i].life;
        pick = i;
      }
    }
    if (pick < 0) return;
    vents[pick] = {true, p, norm(n + vec3{0, .25f, 0}), scale, life, life, 0.f, hasFire};
  }

  void addWaterDeluge(vec3 p) {
    int pick = 0;
    float best = 1e9f;
    for (int i = 0; i < MAX_DELUGES; i++) {
      if (!deluges[i].on) {
        pick = i;
        break;
      }
      if (deluges[i].life - deluges[i].t < best) {
        best = deluges[i].life - deluges[i].t;
        pick = i;
      }
    }
    deluges[pick] = {true, p, 0.f, 22.f, 0.f};
    pinNear(p);
  }

  void addRubbleMound(vec3 at, vec3 tint, float scale = 1.f) {
    // Avoid stacking mounds on top of each other
    for (auto &m : mounds) {
      if (m.on && len(flat(m.p - at)) < 3.6f) {
        m.touchedAt = gTime;
        m.scale = std::min(1.45f, std::max(m.scale, scale) + .12f);
        return;
      }
    }
    float gy = W.ground(at.x, at.z, at.y + 1.5f).y;
    if (gy < -1.f || at.y - gy > 6.f) return;  // only place mounds on ground/sidewalk/plaza
    vec3 mp{at.x, gy, at.z};
    int pick = -1;
    float worst = -1.f;
    for (int i = 0; i < MAX_MOUNDS; i++) {
      if (!mounds[i].on) {
        pick = i;
        break;
      }
      float score = len(mounds[i].p - lastCamPos) + (gTime - mounds[i].touchedAt) * 2.f;
      if (score > worst) {
        worst = score;
        pick = i;
      }
    }
    if (pick < 0) return;
    RubbleMound &m = mounds[pick];
    m.on = true;
    m.variant = r.i(MOUND_VARIANTS);
    m.p = mp;
    m.yaw = r.r(0, TAU);
    m.scale = clampf(scale, .75f, 1.35f);
    m.tint = tint;
    m.createdAt = m.touchedAt = gTime;
    // Low skateable/jumpable collision mound
    Solid s{};
    s.t = SOL_CYL;
    s.cx = mp.x;
    s.cz = mp.z;
    s.hx = 1.45f * m.scale;
    s.hz = 1.45f * m.scale;
    s.cs = 1;
    s.sn = 0;
    s.y0 = mp.y;
    s.ya = s.yb = mp.y + .58f * m.scale;
    s.surf = SF_BRICK;
    s.thin = true;
    if (m.dynSol < 0)
      m.dynSol = W.addDynSolid(s);
    else
      W.updateDynSolid(m.dynSol, s);
    pinNear(mp);
  }

  // ---- Gameplay impact hooks ------------------------------------------------

  void noteMayhem(long dollars, bool building = false, bool upperOnly = false) {
    if (dollars <= 0) return;
    if (mayhemT <= 0.f) {
      mayhemCash = 0;
      mayhemBuildings = 0;
    }
    mayhemCash += dollars;
    mayhemT = 18.f;
    if (building) {
      mayhemBuildings++;
      bannerTitle = upperOnly ? "TOWER SHEARED!" : mayhemBuildings >= 3 ? "MIDTOWN MAYHEM!" : mayhemBuildings == 2 ? "SKYLINE ALTERED!" : "DEMOLITION!";
      bannerSub = upperOnly ? "Upper floors brought down" : "Procedural block leveled";
      bannerT = 3.2f;
    }
  }

  void addMainJet(vec3 p, bool isFire) {
    // Avoid overlapping jets
    for (auto &mj : mains) {
      if (mj.on && len(flat(mj.p - p)) < 7.f) {
        mj.t = 0.f;
        mj.fire |= isFire;
        return;
      }
    }
    int pick = 0;
    float best = 1e9f;
    for (int i = 0; i < MAX_MAINS; i++) {
      if (!mains[i].on) {
        pick = i;
        break;
      }
      if (mains[i].life - mains[i].t < best) {
        best = mains[i].life - mains[i].t;
        pick = i;
      }
    }
    float gy = W.ground(p.x, p.z, p.y + 1.5f).y;
    mains[pick] = {true, isFire, {p.x, gy + .06f, p.z}, 0.f, isFire ? 26.f : 28.f, 0.f};
    noteMayhem(85000);
    sfxAt(isFire ? SX_BOOM : SX_BLOWER, mains[pick].p, .85f, isFire ? 1.15f : .85f);
  }

  int armedChargeCount() const {
    int n = 0;
    for (const auto &ch : charges)
      if (ch.on && ch.fuse < 0.f) n++;
    return n;
  }

  void throwCharge(vec3 pos, vec3 vel) {
    int pick = -1;
    float oldest = -1.f;
    for (int i = 0; i < MAX_CHARGES; i++) {
      if (!charges[i].on) {
        pick = i;
        break;
      }
      if (charges[i].fuse < 0.f && charges[i].age > oldest) {
        oldest = charges[i].age;
        pick = i;
      }
    }
    if (pick < 0) return;
    Charge &c = charges[pick] = Charge();
    c.on = true;
    c.armed = true;
    c.p = pos;
    c.v = vel;
    c.q = qnorm(qaxis(r.dir(), r.r(0, TAU)));
    sfxAt(SX_SWING, pos, .55f, 1.25f);
  }

  bool detonateCharges() {
    int n = 0;
    for (auto &c : charges) {
      if (c.on && c.fuse < 0.f) {
        c.fuse = .04f + n * .18f;  // crisp staggered controlled-demolition sequence!
        n++;
      }
    }
    if (n > 0) sfxAt(SX_CLICK, lastCamPos, .9f, 1.35f);
    return n > 0;
  }

  void applyDominoShock(vec3 center, float radius, float height, int skipBlock, int skipLot) {
    const float reach = radius + 9.5f;
    const float dmg = clampf(45.f + height * 1.1f, 50.f, 95.f);
    int seenLots[8][2];
    int nSeen = 0;
    W.near(center.x, center.z, reach, [&](int si, const Solid &s) {
      if (s.blockId < 0 || s.lotIdx < 0) return false;
      if (s.blockId == skipBlock && s.lotIdx == skipLot) return false;
      for (int k = 0; k < nSeen; k++)
        if (seenLots[k][0] == s.blockId && seenLots[k][1] == s.lotIdx) return false;
      if (nSeen >= 8) return true;
      vec2 push{};
      if (!s.push(center.x, center.z, reach, push)) return false;
      seenLots[nSeen][0] = s.blockId;
      seenLots[nSeen][1] = s.lotIdx;
      nSeen++;
      vec3 dir = len(push) > 1e-3f ? norm(vec3{-push.x, 0, -push.y}) : vec3{1, 0, 0};
      damageLot(si, {s.cx, CURB + 4.f, s.cz}, dir, dmg, false, false);
      return false;
    });
  }

  void spawnWaterTowerBurst(vec3 p, vec3 vel) {
    noteMayhem(55000);
    vec3 top = p + vec3{0, 4.8f, 0};
    fx.splash(top, 2.8f, vel * .35f);
    addWaterDeluge(p + vec3{0, 3.4f, 0});
    for (int i = 0; i < 20; i++) {
      vec3 d = r.dir();
      d.y = fabsf(d.y) * .65f + .18f;
      addRubble(RB_PLANK, top + d * r.r(.4f, 1.8f), vel * .45f + d * r.r(5.f, 15.f), r.dir() * r.r(4.f, 13.f), {1, 1, 1}, r.r(.95f, 1.55f));
    }
    for (int i = 0; i < 4; i++) {
      vec3 d = r.dir();
      d.y = fabsf(d.y) * .5f + .15f;
      addRubble(RB_GLASS_FRAME, p + vec3{0, 2.2f, 0} + d * 1.2f, vel * .4f + d * r.r(4.f, 10.f), r.dir() * r.r(3.f, 9.f), {1, 1, 1}, 1.2f);
    }
    sfxAt(SX_CRASH, top, 1.05f, .76f);
  }

  void spawnBillboardBurst(vec3 p, vec3 vel) {
    noteMayhem(42000);
    vec3 mid = p + vec3{0, 3.8f, 0};
    fx.sparks(mid, vel * .4f + vec3{0, 2.f, 0}, 34);
    fx.shards(mid, vel * .4f, 22);
    for (int i = 0; i < 8; i++) {
      vec3 d = r.dir();
      addRubble(i < 4 ? RB_GLASS_FRAME : RB_CONCRETE, mid + d * r.r(.5f, 2.5f), vel * .5f + d * r.r(3.f, 11.f), r.dir() * r.r(3.f, 10.f), {1, 1, 1},
                r.r(.9f, 1.3f));
    }
  }

  // Bullet hits static world geometry (buildings, storefronts, masonry)
  void onBullet(vec3 at, vec3 dir, int solidId, float dmg, int by) {
    (void)by;
    if (solidId < 0 || solidId >= (int)W.sol.size()) return;
    const Solid &s = W.sol[solidId];
    if (!(s.bldFlags & 1)) return;
    vec3 tint = wallTintOf(s.wallCol);
    const bool curtain = (s.bldFlags & 2) != 0;
    const bool storefront = !curtain && s.wallG > .5f && at.y > CURB + .35f && at.y < s.wallG - .85f;
    if (storefront || (curtain && at.y > CURB + 1.5f)) {
      // Shatter storefront / curtain-wall glass pane!
      fx.shards(at - dir * .08f, dir * -2.6f + vec3{0, 1.1f, 0}, storefront ? 18 : 12);
      sfxAt(SX_GLASS, at, storefront ? .78f : .60f, r.r(.92f, 1.12f));
      addBlastZone(at, storefront ? 1.55f : 1.35f, 0.f, 1.f, .35f);
      noteMayhem(storefront ? 4500 : 2500);
      if (r.chance(.45f)) fx.litter(at - dir * .5f, .9f, .55f, {.65f, .82f, .84f});
    } else {
      // Masonry / limestone bullet chip + building-tinted dust puff
      fx.burst(at - dir * .05f, dir * -1.1f, 7, 1.0f, tint * .85f, .42f, .09f, Fx::VAPOUR, .35f, .75f);
      if (dmg >= .25f && r.chance(.45f)) addBlastZone(at, .65f, 0.f, 2.f, .2f);
      if (r.chance(.35f)) {
        addRubble(RB_BRICK, at - dir * .12f, dir * -r.r(1.5f, 4.f) + r.dir() * 1.4f + vec3{0, 1.2f, 0}, r.dir() * 8.f, tint, r.r(.28f, .45f));
      }
    }
  }

  // Heavy vehicle slam into a building wall / storefront
  void onVehicleWallHit(vec3 at, vec3 away, float speed, float mass, int by) {
    (void)by;
    const float energy = speed * sqrtf(clampf(mass / 1700.f, .4f, 3.5f));
    if (energy < 10.5f) return;
    // Find nearest building solid around impact
    int hitSol = -1;
    float bestD = 3.2f;
    W.near(at.x, at.z, 2.8f, [&](int i, const Solid &s) {
      if (!(s.bldFlags & 1) || at.y < s.y0 - .5f || at.y > s.yb + .5f) return false;
      float u, v;
      if (s.local(at.x, at.z, u, v, 2.5f)) {
        hitSol = i;
        bestD = 0;
        return true;
      }
      return false;
    });
    if (hitSol < 0 && bestD > 3.f) return;
    const Solid &s = W.sol[hitSol];
    vec3 tint = wallTintOf(s.wallCol);
    const bool storefront = !(s.bldFlags & 2) && s.wallG > .5f && at.y < s.wallG;
    const float k = clampf((energy - 10.f) / 14.f, .25f, 1.4f);
    if (storefront) {
      // Smash right through the storefront glass & rip awning fabric!
      fx.shards(at + vec3{0, .8f, 0}, away * 3.5f + vec3{0, 2.2f, 0}, (int)(26 + 20 * k));
      sfxAt(SX_GLASS, at, .95f, r.r(.85f, 1.05f));
      addBlastZone(at + vec3{0, .9f, 0}, 2.4f + 1.1f * k, 0.f, 1.f, .45f);
      if (r.chance(.65f)) {
        static const unsigned awnCol[] = {0x1e5a3a, 0x8a2424, 0x1a345c, 0xb87a24};
        addRubble(RB_AWNING, at + vec3{0, 2.5f, 0} + away * .6f, away * r.r(2.f, 5.f) + vec3{0, 2.f, 0}, r.dir() * 6.f, rgb(awnCol[r.i(4)]), 1.f);
      }
    } else {
      addBlastZone(at + vec3{0, .6f, 0}, 1.8f + .9f * k, 0.f, 2.f, .4f);
    }
    int nChunks = clampInt((int)(4 + 6 * k), 4, 12);
    for (int i = 0; i < nChunks; i++) {
      vec3 d = norm(away + r.dir() * .75f + vec3{0, r.r(.25f, .9f), 0});
      addRubble(i % 3 == 0 ? RB_STONE : RB_BRICK, at + away * .3f + vec3{0, r.r(.3f, 2.f), 0}, d * r.r(2.5f, 7.5f + 3.f * k), r.dir() * r.r(3.f, 9.f), tint,
                r.r(.55f, 1.05f));
    }
    fx.burst(at + away * .4f, away * 2.f + vec3{0, 1.5f, 0}, 14, 2.2f, tint * .85f, .45f, .45f, Fx::VAPOUR, .15f, 1.5f);
  }

  // ---- Tier 3: Structural integrity & procedural building collapse ----------

  LotCollapseMask maskForBlock(int blockId) const {
    LotCollapseMask m;
    m.blockId = blockId;
    for (const auto &lt : lots) {
      if (!lt.on || lt.blockId != blockId || lt.lotIdx < 0 || lt.lotIdx >= 32) continue;
      if (lt.collapsed || (lt.telegraphing && lt.pendingStartTier == 0)) m.collapsedBits |= (1u << lt.lotIdx);
      else if (lt.topCollapsed || (lt.telegraphing && lt.pendingStartTier > 0)) m.topBrokenBits |= (1u << lt.lotIdx);
    }
    return m;
  }

  void damageLot(int solidId, vec3 hitAt, vec3 hitDir, float dmg, bool fromJet, bool instantCollapse = false) {
    if (solidId < 0 || solidId >= (int)W.sol.size()) return;
    const Solid &s = W.sol[solidId];
    if (s.blockId < 0 || s.lotIdx < 0 || s.lotIdx >= 32) return;
    Tile *tile = W.findBlockTile(s.blockId);
    if (!tile) return;

    // Find or allocate LotTrack for (blockId, lotIdx)
    int idx = -1;
    for (int i = 0; i < MAX_LOTS; i++) {
      if (lots[i].on && lots[i].blockId == s.blockId && lots[i].lotIdx == s.lotIdx) {
        idx = i;
        break;
      }
    }
    if (idx < 0) {
      for (int i = 0; i < MAX_LOTS; i++) {
        if (!lots[i].on) {
          idx = i;
          break;
        }
      }
      if (idx < 0) {
        float oldest = 1e9f;
        for (int i = 0; i < MAX_LOTS; i++) {
          if (!lots[i].collapsed && !lots[i].telegraphing && lots[i].touchedAt < oldest) {
            oldest = lots[i].touchedAt;
            idx = i;
          }
        }
      }
      if (idx < 0) return;
      LotTrack &lt = lots[idx] = LotTrack();
      lt.on = true;
      lt.blockId = s.blockId;
      lt.lotIdx = s.lotIdx;
      lt.tileId = tile->id;
      lt.wallCol = s.wallCol;
      // Measure full lot height across all tiers on this tile
      float maxY = s.yb;
      bool upper = (s.tierIdx > 0);
      for (int k = tile->sol0; k < tile->sol0 + tile->nsol; k++) {
        const Solid &o = W.sol[k];
        if (o.blockId == s.blockId && o.lotIdx == s.lotIdx) {
          maxY = std::max(maxY, o.yb);
          if (o.tierIdx > 0) upper = true;
        }
      }
      lt.height = maxY;
      lt.radius = std::max(5.f, len(s.reach()));
      lt.footCenter = {s.cx, CURB, s.cz};
      lt.hasUpperTier = upper;
      lt.maxHp = maxY <= 18.f ? 135.f : maxY <= 42.f ? 235.f : 350.f;
      lt.hp = lt.maxHp;
      lt.maxTopHp = 195.f;
      lt.topHp = lt.maxTopHp;
    }

    LotTrack &lt = lots[idx];
    if (lt.collapsed || lt.telegraphing) return;
    lt.touchedAt = gTime;
    vec3 flatDir = flat(hitDir);
    if (len(flatDir) > .05f) lt.impactDir = norm(flatDir);

    const bool hitUpper = lt.hasUpperTier && !lt.topCollapsed && s.tierIdx > 0 && !instantCollapse;
    bool trigger = false;
    int startTier = 0;
    if (hitUpper) {
      lt.topHp = std::max(0.f, lt.topHp - dmg);
      lt.hp = std::max(lt.maxHp * .25f, lt.hp - dmg * .45f);
      if (lt.topHp <= 0.f) {
        trigger = true;
        startTier = 1;
      }
    } else {
      lt.hp = std::max(0.f, lt.hp - dmg);
      if (lt.hp <= 0.f) {
        trigger = true;
        startTier = 0;
      }
    }

    if (!trigger) {
      // Structural stress telegraph once weakened below 50% HP
      if (lt.hp < lt.maxHp * .50f || (hitUpper && lt.topHp < lt.maxTopHp * .55f)) {
        sfxAt(SX_CREAK, hitAt, .85f, r.r(.90f, 1.08f));
        vec3 tint = wallTintOf(lt.wallCol);
        for (int i = 0; i < 6; i++) {
          vec3 p = lt.footCenter + vec3{r.r(-lt.radius, lt.radius) * .6f, r.r(2.f, std::min(14.f, lt.height * .6f)), r.r(-lt.radius, lt.radius) * .6f};
          fx.smoke(p, {r.r(-1, 1), r.r(-.5f, 1.2f), r.r(-1, 1)}, r.r(1.5f, 3.0f), .45f, 1.8f);
          if (i < 3) addRubble(RB_BRICK, p, {r.r(-2, 2), r.r(-1, 1), r.r(-2, 2)}, r.dir() * 6.f, tint, .7f);
        }
      }
      return;
    }

    // Trigger Phase 1: Structural failure telegraph + immediate async worker rebuild!
    lt.telegraphing = true;
    lt.pendingStartTier = startTier;
    lt.pendingCollapseId = nextCollapseId++;
    lt.telegraphT = (instantCollapse || fromJet) ? .32f : .55f;
    tile->pinned = true;
    pinNear(lt.footCenter);

    sfxAt(SX_CREAK, hitAt, 1.15f, r.r(.85f, 1.0f));
    gEvents.push(EV_EXPLODE, lt.footCenter + vec3{0, 4.f, 0}, 1.8f, -1, 0);

    // Base mortar dust burst during telegraph
    for (int i = 0; i < 12; i++) {
      float a = TAU * i / 12.f;
      vec3 sp = lt.footCenter + vec3{cosf(a) * lt.radius * .72f, startTier > 0 ? lt.height * .45f : 1.5f, sinf(a) * lt.radius * .72f};
      fx.smoke(sp, {cosf(a) * 3.5f, r.r(.5f, 2.5f), sinf(a) * 3.5f}, r.r(2.4f, 4.6f), .42f, r.r(1.8f, 3.2f));
    }

    World::RebuildJob job;
    job.tileId = tile->id;
    job.blockId = lt.blockId;
    job.collapseId = lt.pendingCollapseId;
    job.mask = maskForBlock(lt.blockId);
    job.buildNear = (tile->state == Tile::LIVE);
    job.buildFar = true;
    job.buildActor = true;
    job.actorLotIdx = lt.lotIdx;
    job.actorStartTier = startTier;
    job.actorEndTier = (startTier == 0 && lt.topCollapsed) ? 1 : -1;
    W.enqueueRebuild(job);
  }

  void launchActor(LotTrack &lt, World::RebuildResult &res) {
    const int cap = R.lite ? 1 : MAX_ACTORS;
    int pick = -1;
    float oldest = -1.f;
    for (int i = 0; i < cap; i++) {
      if (!actors[i].on) {
        pick = i;
        break;
      }
      float score = actors[i].liveDone ? (1000.f + (gTime - actors[i].startTime)) : actors[i].t;
      if (score > oldest) {
        oldest = score;
        pick = i;
      }
    }
    if (pick < 0) return;
    CollapseActor &ac = actors[pick];
    ac.freeMeshes();
    ac.on = true;
    ac.liveDone = false;
    ac.startTime = gTime;
    ac.blockId = lt.blockId;
    ac.lotIdx = lt.lotIdx;
    ac.startTier = res.actorStartTier;
    ac.footCenter = res.footCenter;
    ac.height = res.height;
    ac.radius = res.radius;
    ac.tint = wallTintOf(res.wallCol);
    ac.isCurtain = res.isCurtain;
    ac.t = 0.f;
    ac.maxT = clampf(2.9f + res.height * .038f, 3.2f, 5.2f);
    ac.dustAcc = 0.f;
    ac.crushFired = false;
    vec3 tiltDir = len(flat(lt.impactDir)) > .1f ? norm(flat(lt.impactDir)) : vec3{1, 0, 0};
    ac.tiltAxis = norm(cross(vec3{0, 1, 0}, tiltDir));
    ac.tipMode = (res.actorStartTier > 0) || (res.height > res.radius * 2.15f && res.height < 42.f);
    ac.nChunks = std::min(4, (int)res.actorChunks.size());
    for (int i = 0; i < ac.nChunks; i++) {
      CollapseChunk &c = ac.ch[i];
      c.mesh.commit(res.actorChunks[i]);
      c.pivot0 = c.pos = res.chunkPivots[i];
      c.y0 = res.chunkY[i].x;
      c.y1 = res.chunkY[i].y;
      c.vel0 = c.vel = tiltDir * (ac.tipMode ? (1.2f + i * 1.4f) : (.4f + i * .35f));
      c.q = quat();
      float tiltRate = ac.tipMode ? (.16f + i * .10f) : (.05f + i * .035f) * ((i & 1) ? 1.f : -.7f);
      c.angVel0 = c.angVel = ac.tiltAxis * tiltRate + vec3{0, r.r(-.06f, .06f), 0};
      c.delay = i * (ac.tipMode ? .10f : .18f);
      c.sink = 0.f;
      c.hitBottom = false;
      c.on = true;
    }

    // Big acoustic concrete collapse roar + blast smoke + sky-visible smolder column + replay beat!
    sfxAt(SX_COLLAPSE, ac.footCenter + vec3{0, ac.height * .3f, 0}, 1.2f, clampf(1.08f - ac.height * .004f, .76f, 1.06f));
    gEvents.push(EV_EXPLODE, ac.footCenter + vec3{0, 3.f, 0}, 2.4f, -1, 0);
    gEvents.push(EV_COLLAPSE, ac.footCenter + vec3{0, ac.height * .35f, 0}, ac.height, ac.blockId, 0);
    const long bldVal = ac.startTier > 0 ? 1450000L : (long)(2400000.f + ac.height * 165000.f);
    noteMayhem(bldVal, true, ac.startTier > 0);
    addSmolder(ac.footCenter + vec3{0, 3.2f, 0}, {0, 1, 0}, clampf(1.25f + ac.radius * .04f, 1.3f, 2.2f), 58.f, true);
    if (ac.height > 28.f) {
      addSmolder(ac.footCenter + vec3{ac.radius * .35f, 4.5f, -ac.radius * .25f}, {0, 1, 0}, 1.5f, 48.f, false);
    }
    crushWaves.push_back({ac.footCenter.x, ac.footCenter.y, ac.footCenter.z, ac.radius});
  }

  void pollRebuilds() {
    World::RebuildResult res;
    while (W.popRebuild(res)) {
      if (res.collapseId < 0) {
        W.applyTileRebuild(res);
      } else {
        readyRebuilds.push_back(std::move(res));
      }
    }
    // Check if any telegraphing lot has both finished its telegraph AND received its cooked worker result
    for (auto &lt : lots) {
      if (!lt.on || !lt.telegraphing || lt.telegraphT > 0.f) continue;
      for (size_t i = 0; i < readyRebuilds.size(); i++) {
        if (readyRebuilds[i].collapseId != lt.pendingCollapseId) continue;
        World::RebuildResult ready = std::move(readyRebuilds[i]);
        readyRebuilds.erase(readyRebuilds.begin() + (long)i);
        lt.telegraphing = false;
        if (lt.pendingStartTier == 0)
          lt.collapsed = true;
        else
          lt.topCollapsed = true;
        lt.touchedAt = gTime;
        // Atomic same-frame swap: replace tile with ruined stump + start falling CollapseActor!
        W.applyTileRebuild(ready);
        if (ready.hasActor) launchActor(lt, ready);
        break;
      }
    }
  }

  // Dedicated high-impact strike handler for RPGs, Viper jet rockets, and plane crashes.
  void onRocketHit(vec3 at, vec3 normal, int hitSol, float power, bool fromJet) {
    const bool hitSolidValid = hitSol >= 0 && hitSol < (int)W.sol.size();
    uint32_t wcol = hitSolidValid ? W.sol[hitSol].wallCol : 0;
    const bool isBuilding = hitSolidValid && ((W.sol[hitSol].bldFlags & 1) != 0 || W.sol[hitSol].surf == SF_BRICK || W.sol[hitSol].surf == SF_CONCRETE);
    const bool isCurtain = hitSolidValid && (W.sol[hitSol].bldFlags & 2) != 0;
    vec3 tint = wallTintOf(wcol);
    const float pwr = clampf(power, .9f, 2.6f);
    const float rad = (fromJet ? 6.6f : 5.2f) * clampf(pwr * .72f, .85f, 1.55f);
    const float soot = fromJet ? 1.55f : 1.25f;

    addBlastZone(at, rad, 1.0f, 0.f, soot);

    // Extra dramatic high-altitude skyscraper strike visuals (reads crisply from Viper cockpit!)
    const bool highWall = at.y > 6.0f && isBuilding;
    vec3 outN = len(normal) > .1f ? norm(normal) : vec3{0, 1, 0};

    // Apply structural building damage (Tier 3 real-time procedural collapse!)
    if (hitSolidValid && W.sol[hitSol].blockId >= 0) {
      const bool jetCrash = pwr >= 2.0f;
      const float structDmg = jetCrash ? 460.f : (fromJet ? 130.f : 110.f);
      damageLot(hitSol, at, -outN, structDmg, fromJet, jetCrash);
    }

    // Glass blowout shower
    if (isBuilding || at.y > 4.0f) {
      int nShards = fromJet ? 56 : 36;
      fx.shards(at + outN * .4f, outN * (fromJet ? 9.5f : 6.5f) + vec3{0, 2.5f, 0}, nShards);
      sfxAt(SX_GLASS, at, fromJet ? 1.15f : .9f, r.r(.82f, 1.02f));
    }

    // Billowing masonry dust & dark smoke burst outward from the skyscraper facade
    int nPlume = fromJet ? 22 : 14;
    for (int i = 0; i < nPlume; i++) {
      vec3 sp = at + outN * r.r(.3f, 2.2f) + r.dir() * r.r(.5f, 2.4f);
      vec3 sv = outN * r.r(3.f, fromJet ? 14.f : 9.f) + r.dir() * r.r(1.5f, 5.f) + vec3{0, r.r(.5f, 4.5f), 0};
      fx.smoke(sp, sv, r.r(2.4f, fromJet ? 5.8f : 4.2f), r.r(.55f, .92f), r.r(2.8f, 5.6f));
    }

    // Falling building rubble chunks (brick, cornice stone, concrete, twisted glass frames, AC units)
    int nDeb = fromJet ? (R.lite ? 10 : 22) : (R.lite ? 8 : 14);
    for (int i = 0; i < nDeb; i++) {
      int rk = RB_BRICK;
      if (isCurtain) {
        rk = (i % 3 == 0) ? RB_GLASS_FRAME : (i % 2 == 0) ? RB_CONCRETE : RB_STONE;
      } else {
        int roll = i % 6;
        if (roll == 0) rk = RB_STONE;
        else if (roll == 1) rk = RB_CONCRETE;
        else if (roll == 2 && highWall) rk = RB_AC_UNIT;
        else if (roll == 3) rk = RB_GLASS_FRAME;
        else rk = RB_BRICK;
      }
      vec3 d = norm(outN * r.r(.6f, 1.4f) + r.dir() * .7f + vec3{0, r.r(-.1f, .8f), 0});
      float spd = r.r(4.5f, (fromJet ? 18.f : 13.f) * clampf(pwr * .75f, .8f, 1.4f));
      addRubble(rk, at + outN * .5f + r.dir() * r.r(.2f, 1.8f), d * spd, r.dir() * r.r(3.f, 11.f),
                (rk == RB_BRICK || rk == RB_STONE) ? tint : vec3{1, 1, 1}, r.r(.75f, fromJet ? 1.45f : 1.15f));
    }

    // Long-range smoldering skyscraper smoke plume + interior fire glow
    addSmolder(at + outN * .35f, outN, fromJet ? 1.45f : 1.15f, fromJet ? 44.f : 32.f, true);

    // Ground rubble mound at the base of the wall (or directly below a high-altitude strike!)
    if (at.y < 12.f) {
      addRubbleMound(at + outN * 1.4f, tint, clampf(pwr * .72f, .85f, 1.3f));
    } else if (isBuilding) {
      // Falling masonry from upper floors piles up on the sidewalk directly beneath the breach
      vec3 foot = at + outN * 2.2f;
      foot.y = W.ground(foot.x, foot.z, at.y).y;
      addRubbleMound(foot, tint, fromJet ? 1.15f : .95f);
    }
  }

  // General explosion hook (car bombs, fuel trucks, gas pumps, RPG ground impacts, plane crashes)
  void onBlast(vec3 at, float power, int by, vec3 dirHint = {0, 1, 0}, int hitSol = -1) {
    (void)by;
    const float pwr = clampf(power, .75f, 2.5f);
    uint32_t nearCol = 0;
    bool nearBuilding = false;
    bool nearCurtain = false;
    int nearSol = hitSol;
    vec3 wallOut = dirHint;

    if (hitSol >= 0 && hitSol < (int)W.sol.size() && (W.sol[hitSol].bldFlags & 1)) {
      nearBuilding = true;
      nearCol = W.sol[hitSol].wallCol;
      nearCurtain = (W.sol[hitSol].bldFlags & 2) != 0;
    } else {
      // Check if blast occurred adjacent to any building facade
      const float probeR = 6.5f * pwr;
      W.near(at.x, at.z, probeR, [&](int si, const Solid &s) {
        if (!(s.bldFlags & 1)) return false;
        if (at.y > s.yb + probeR || at.y < s.y0 - probeR) return false;
        vec2 push{};
        if (s.push(at.x, at.z, probeR, push)) {
          nearBuilding = true;
          nearSol = si;
          nearCol = s.wallCol;
          nearCurtain = (s.bldFlags & 2) != 0;
          if (len(push) > 1e-3f) wallOut = norm(vec3{push.x, .35f, push.y});
          return true;
        }
        return false;
      });
    }

    const float rad = (nearBuilding ? 5.6f : 4.2f) * clampf(pwr * .82f, .8f, 1.55f);
    addBlastZone(at, rad, clampf(pwr * .75f, .65f, 1.f), 0.f, nearBuilding ? 1.35f : .9f);
    vec3 tint = wallTintOf(nearCol);

    if (nearBuilding) {
      if (nearSol >= 0 && nearSol < (int)W.sol.size() && W.sol[nearSol].blockId >= 0) {
        damageLot(nearSol, at, -wallOut, 68.f * pwr * pwr, false, false);
      }
      fx.shards(at + vec3{0, 1.5f, 0}, wallOut * 5.5f + vec3{0, 2.f, 0}, (int)(22 * pwr));
      sfxAt(SX_GLASS, at, clampf(.65f * pwr, .5f, 1.1f), r.r(.85f, 1.08f));
      int nDeb = R.lite ? 6 : clampInt((int)(9 * pwr), 6, 18);
      for (int i = 0; i < nDeb; i++) {
        int rk = nearCurtain ? (i & 1 ? RB_GLASS_FRAME : RB_CONCRETE)
                             : (i % 5 == 0 ? RB_STONE : i % 5 == 1 ? RB_CONCRETE : i % 5 == 2 ? RB_AC_UNIT : RB_BRICK);
        vec3 d = norm(wallOut * .8f + r.dir() * .85f + vec3{0, r.r(.35f, 1.1f), 0});
        addRubble(rk, at + wallOut * .5f + vec3{0, r.r(.5f, 2.8f), 0}, d * r.r(4.f, 13.f * pwr), r.dir() * r.r(3.f, 10.f),
                  (rk == RB_BRICK || rk == RB_STONE) ? tint : vec3{1, 1, 1}, r.r(.65f, 1.25f));
      }
      if (pwr >= 1.15f) addRubbleMound(at + wallOut * .9f, tint, clampf(pwr * .72f, .8f, 1.3f));
      addSmolder(at + vec3{0, 1.4f, 0}, wallOut, clampf(pwr * .88f, .85f, 1.55f), 28.f + 10.f * pwr, true);
      noteMayhem((long)(18000.f * pwr));
    } else if (pwr >= 1.25f) {
      addSmolder(at + vec3{0, .6f, 0}, {0, 1, 0}, pwr * .75f, 22.f, true);
      if (at.y < 4.5f && at.x > -470.f && at.x < 1900.f && r.chance(.42f)) addMainJet(at, true);
    }
  }

  // ---- Per-tick simulation --------------------------------------------------

  void step(float dt) {
    // 0. Advance structural collapse telegraphs & poll async worker results
    for (auto &lt : lots) {
      if (lt.on && lt.telegraphing && lt.telegraphT > 0.f) lt.telegraphT = std::max(0.f, lt.telegraphT - dt);
    }
    pollRebuilds();

    // 0b. Animate active collapsing buildings (pancake / shear tip-over + horizontal pyroclastic dust surge!)
    for (auto &ac : actors) {
      if (!ac.on) continue;
      if (ac.liveDone) {
        if (gTime - ac.startTime > 36.f) ac.freeMeshes();
        continue;
      }
      ac.t += dt;
      bool anyLive = false;
      const float baseFloor = ac.footCenter.y + 1.8f;
      for (int i = 0; i < ac.nChunks; i++) {
        CollapseChunk &c = ac.ch[i];
        if (!c.on) continue;
        if (ac.t < c.delay) {
          anyLive = true;
          continue;
        }
        const float grav = ac.tipMode ? 7.6f : (8.6f + i * .8f);
        c.vel.y -= grav * dt;
        c.pos += c.vel * dt;
        float lw = len(c.angVel);
        if (lw > 1e-4f) c.q = qnorm(qmul(qaxis(c.angVel / lw, lw * dt), c.q));
        if (ac.tipMode) c.angVel *= 1.f + .28f * dt;
        const float chunkHalfH = (c.y1 - c.y0) * .5f;
        const float bottomY = c.pos.y - chunkHalfH;
        if (bottomY <= baseFloor) {
          if (!c.hitBottom) {
            c.hitBottom = true;
            // Massive ground-hugging pyroclastic dust wave rolling outward along the streets!
            const int nRing = R.lite ? 10 : 22;
            const vec3 dustCol = ac.tint * .72f + vec3{.22f, .21f, .19f};
            for (int k = 0; k < nRing; k++) {
              float a = TAU * k / nRing + r.r(-.15f, .15f);
              vec3 dir{cosf(a), 0, sinf(a)};
              vec3 sp = ac.footCenter + dir * (ac.radius * r.r(.45f, .95f)) + vec3{0, r.r(.6f, 3.2f), 0};
              vec3 sv = dir * r.r(8.f, 18.f) + vec3{0, r.r(.8f, 3.5f), 0};
              fx.burst(sp, sv, 1, .9f, dustCol, r.r(.58f, .82f), r.r(3.2f, 5.2f), Fx::VAPOUR, -.28f, r.r(3.6f, 6.2f));
            }
            // Shower of tumbling masonry, stone slabs & shattered glass frames!
            const int nDeb = R.lite ? 6 : 14;
            for (int k = 0; k < nDeb; k++) {
              float a = r.r(0, TAU);
              vec3 dir{cosf(a), r.r(.2f, .85f), sinf(a)};
              int rk = ac.isCurtain ? (k & 1 ? RB_GLASS_FRAME : RB_CONCRETE)
                                    : (k % 4 == 0 ? RB_STONE : k % 4 == 1 ? RB_CONCRETE : k % 4 == 2 ? RB_GLASS_FRAME : RB_BRICK);
              addRubble(rk, ac.footCenter + vec3{cosf(a) * ac.radius * .75f, r.r(1.5f, 5.f), sinf(a) * ac.radius * .75f},
                        norm(dir) * r.r(6.f, 17.f), r.dir() * r.r(3.f, 11.f), (rk == RB_BRICK || rk == RB_STONE) ? ac.tint : vec3{1, 1, 1},
                        r.r(.9f, 1.55f));
            }
            fx.shards(ac.footCenter + vec3{0, 3.f, 0}, {0, 6.f, 0}, R.lite ? 24 : 52);
            if (!ac.crushFired) {
              ac.crushFired = true;
              crushWaves.push_back({ac.footCenter.x, ac.footCenter.y, ac.footCenter.z, ac.radius + 3.f});
              if (ac.height > 16.f) applyDominoShock(ac.footCenter, ac.radius, ac.height, ac.blockId, ac.lotIdx);
            }
          }
          c.sink += dt * 1.45f;
          c.vel.y = std::max(c.vel.y, -4.5f);
          if (c.sink >= 1.f) {
            c.on = false;
            continue;
          }
        }
        anyLive = true;
      }
      // Continuous vertical dust & smoke curtains streaming off the descending tiers
      const float dustRate = (R.lite ? 14.f : 34.f) * smooth(ac.maxT, ac.maxT - 1.2f, ac.t);
      ac.dustAcc += dustRate * dt;
      while (ac.dustAcc >= 1.f) {
        ac.dustAcc -= 1.f;
        float a = r.r(0, TAU);
        float y = ac.footCenter.y + r.r(1.f, std::max(4.f, ac.height * (1.f - sat(ac.t / ac.maxT) * .75f)));
        vec3 sp = ac.footCenter + vec3{cosf(a) * ac.radius * r.r(.4f, .9f), y - ac.footCenter.y, sinf(a) * ac.radius * r.r(.4f, .9f)};
        vec3 sv = {cosf(a) * r.r(2.f, 7.5f), r.r(1.5f, 5.8f), sinf(a) * r.r(2.f, 7.5f)};
        vec3 dc = lerp(ac.tint * .65f + vec3{.2f, .19f, .17f}, vec3{.22f, .21f, .20f}, r.r(0.f, .55f));
        fx.burst(sp, sv, 1, .6f, dc, r.r(.45f, .72f), r.r(2.6f, 4.6f), Fx::VAPOUR, -.35f, r.r(3.0f, 5.8f));
      }
      if (!anyLive || ac.t >= ac.maxT) ac.liveDone = true;
    }

    // 1. Decay blast ember heat slowly so freshly struck skyscrapers glow dramatically
    for (auto &b : blasts) {
      if (!b.on) continue;
      if (b.heat > 0.f) b.heat = std::max(0.f, b.heat - dt * .026f);
    }

    // 2. Step instanced building rubble physics (lightweight bounce + settle)
    const int cap = R.lite ? RUBBLE_LITE_N : RUBBLE_N;
    for (int i = 0; i < cap; i++) {
      RubbleBit &o = rubble[i];
      if (!o.on) continue;
      o.t += dt;
      if (o.t > 140.f || len(o.c - lastCamPos) > 280.f) {
        o.on = false;
        continue;
      }
      if (o.still) continue;
      o.v.y -= 9.81f * dt;
      o.v *= 1.f - .10f * dt;
      o.w *= 1.f - .45f * dt;
      o.c += o.v * dt;
      float lw = len(o.w);
      if (lw > 1e-4f) o.q = qnorm(qmul(qaxis(o.w / lw, lw * dt), o.q));
      vec3 wn{};
      vec3 c0 = o.c;
      if (W.collide(c0, std::min(.35f, len(o.h) * .5f), .25f, .35f, wn)) {
        o.c.x = c0.x;
        o.c.z = c0.z;
        float vn = dot(o.v, wn);
        if (vn < 0) o.v -= wn * (vn * 1.28f);
      }
      float gy = W.ground(o.c.x, o.c.z, o.c.y + .6f).y;
      float minH = std::min(o.h.x, std::min(o.h.y, o.h.z));
      if (o.c.y - minH <= gy) {
        float impact = -o.v.y;
        o.c.y = gy + minH;
        if (impact > 6.5f && !o.hitDustDone) {
          o.hitDustDone = true;
          fx.burst(o.c, {0, 1.4f, 0}, 5, 1.4f, o.tint * .82f, .38f, .38f, Fx::VAPOUR, .1f, 1.2f);
          if (len(o.c - lastCamPos) < 95.f) sfxAt(SX_THUD, o.c, clampf(impact / 22.f, .18f, .55f), r.r(.85f, 1.25f));
        }
        o.v.y = impact > 2.2f ? impact * .24f : 0.f;
        o.v.x *= .68f;
        o.v.z *= .68f;
        o.w *= .65f;
        if (len(o.v) < .35f && len(o.w) < .7f) {
          o.rest += dt;
          if (o.rest > .45f) o.still = true;
        } else {
          o.rest = 0.f;
        }
      } else {
        o.rest = 0.f;
      }
    }

    // 3. Emit long-range smoldering smoke plumes & occasional flickering fires
    for (auto &v : vents) {
      if (!v.on) continue;
      v.life -= dt;
      if (v.life <= 0.f) {
        v.on = false;
        continue;
      }
      const float camD = len(v.p - lastCamPos);
      if (camD > 460.f) continue;
      const float fade = sat(v.life / 8.f);
      const float rate = (R.lite ? 4.5f : 10.5f) * fade * (camD > 220.f ? .75f : 1.f);
      v.acc += rate * dt;
      while (v.acc >= 1.f) {
        v.acc -= 1.f;
        vec3 sp = v.p + r.dir() * (.85f * v.scale);
        vec3 sv = v.n * r.r(.9f, 2.8f) + vec3{r.r(-.9f, 1.6f), r.r(3.6f, 7.2f) * (.75f + .3f * v.scale), r.r(-.9f, .9f)};
        fx.smoke(sp, sv, r.r(2.8f, 6.2f) * v.scale * (.65f + .35f * fade), r.r(.86f, .98f), r.r(4.4f, 7.6f));
        if (v.hasFire && v.life > v.maxLife * .35f && r.chance(.48f)) {
          fx.fire(v.p + r.dir() * (.45f * v.scale), v.n * .9f + vec3{r.r(-.5f, .5f), r.r(1.8f, 4.2f), r.r(-.5f, .5f)},
                  r.r(.85f, 1.75f) * v.scale * fade, r.r(.38f, .82f));
        }
      }
    }

    // 4. Rooftop water-tower deluges (cascading droplets + mist)
    for (auto &d : deluges) {
      if (!d.on) continue;
      d.t += dt;
      if (d.t >= d.life) {
        d.on = false;
        continue;
      }
      if (len(d.p - lastCamPos) > 220.f) continue;
      float k = smooth(d.life, d.life - 5.f, d.t);
      d.acc += (R.lite ? 36.f : 90.f) * k * dt;
      while (d.acc >= 1.f) {
        d.acc -= 1.f;
        float a = r.r(0, TAU), rad = r.r(.2f, 1.45f);
        vec3 sp = d.p + vec3{cosf(a) * rad, r.r(-.3f, 1.2f), sinf(a) * rad};
        vec3 sv = {cosf(a) * r.r(.8f, 2.8f), r.r(-.5f, 2.4f) * k, sinf(a) * r.r(.8f, 2.8f)};
        fx.add(sp, sv, r.r(1.1f, 2.2f), r.r(.02f, .06f), .04f, {.88f, .95f, 1.f}, .78f * k, Fx::DROP, 9.8f, .18f);
        if (r.chance(.14f)) {
          fx.add(sp + vec3{0, -1.f, 0}, sv * .4f + vec3{0, -.6f, 0}, r.r(.9f, 1.8f), .5f, 1.8f, {.92f, .96f, 1.f}, .16f * k, Fx::VAPOUR, 1.4f, .6f);
        }
      }
    }

    // 5. Ruptured underground NYC gas & steam mains
    for (auto &mj : mains) {
      if (!mj.on) continue;
      mj.t += dt;
      if (mj.t >= mj.life) {
        mj.on = false;
        continue;
      }
      const float camD = len(mj.p - lastCamPos);
      if (camD > 360.f) continue;
      const float k = smooth(mj.life, mj.life - 4.f, mj.t);
      mj.acc += (R.lite ? 16.f : 34.f) * k * dt;
      while (mj.acc >= 1.f) {
        mj.acc -= 1.f;
        if (mj.fire) {
          vec3 sp = mj.p + vec3{r.r(-.35f, .35f), r.r(0.f, .5f), r.r(-.35f, .35f)};
          fx.fire(sp, {r.r(-.9f, .9f), r.r(7.5f, 13.5f) * k, r.r(-.9f, .9f)}, r.r(.75f, 1.45f) * k, r.r(.45f, .85f));
          if (r.chance(.45f)) {
            fx.smoke(sp + vec3{0, 2.5f, 0}, {r.r(-1.f, 1.f), r.r(5.5f, 9.5f), r.r(-1.f, 1.f)}, r.r(2.0f, 4.4f), .90f, r.r(2.4f, 4.2f));
          }
        } else {
          vec3 sp = mj.p + vec3{r.r(-.28f, .28f), r.r(0.f, .4f), r.r(-.28f, .28f)};
          fx.add(sp, {r.r(-1.1f, 1.1f), r.r(10.f, 16.f) * k, r.r(-1.1f, 1.1f)}, r.r(1.2f, 2.4f), .38f, r.r(2.2f, 3.8f), {.93f, .95f, .96f}, .44f * k,
                 Fx::VAPOUR, -.6f, .65f);
        }
      }
    }

    // 6. Throwable / sticky demolition charges (arc flight, wall/ground stick, blinking red LED, staggered remote detonation)
    for (auto &c : charges) {
      if (!c.on) continue;
      c.age += dt;
      if (c.age > 180.f && c.fuse < 0.f) {
        c.on = false;
        continue;
      }
      if (!c.stuck) {
        c.v.y -= 14.5f * dt;
        vec3 stepV = c.v * dt;
        float dist = len(stepV);
        if (dist > 1e-4f) {
          int hitSol = -1;
          float tHit = W.ray(c.p, stepV / dist, dist, true, &hitSol);
          if (tHit < dist) {
            c.p += (stepV / dist) * std::max(0.f, tHit - .06f);
            c.n = norm(-stepV);
            c.v = {};
            c.stuck = true;
            c.stickSol = hitSol;
            sfxAt(SX_CLICK, c.p, .7f, 1.1f);
          } else {
            c.p += stepV;
            float gy = W.ground(c.p.x, c.p.z, c.p.y + .4f).y;
            if (c.p.y <= gy + .08f) {
              c.p.y = gy + .08f;
              c.n = {0, 1, 0};
              c.v = {};
              c.stuck = true;
              sfxAt(SX_THUD, c.p, .45f, 1.35f);
            }
          }
        }
        c.q = qnorm(qmul(qaxis({1, .4f, .2f}, 9.f * dt), c.q));
      }
      // Blinking red LED pulse on armed charges
      const float period = c.fuse >= 0.f ? .10f : .55f;
      if (fmodf(c.age, period) < dt && len(c.p - lastCamPos) < 90.f) {
        fx.add(c.p + c.n * .09f, {0, .05f, 0}, .11f, .05f, .09f, {9.f, .7f, .3f}, 1.f, Fx::SPARK, 0.f, 0.f);
      }
      if (c.fuse >= 0.f) {
        c.fuse -= dt;
        if (c.fuse <= 0.f) {
          pendingDets.push_back({c.p, c.n, c.stickSol});
          c.on = false;
        }
      }
    }

    // 7. Decay mayhem tally timer
    if (mayhemT > 0.f) {
      mayhemT = std::max(0.f, mayhemT - dt);
      if (mayhemT <= 0.f) {
        mayhemCash = 0;
        mayhemBuildings = 0;
      }
    }
    if (bannerT > 0.f) bannerT = std::max(0.f, bannerT - dt);
  }

  // Pure silent offscreen reset: only clear scars/mounds/pinned tiles when >420m away, outside frustum, and >=45s old.
  void updateOffscreen(vec3 camPos, vec3 camFwd) {
    lastCamPos = camPos;
    lastCamFwd = camFwd;
    if (gTime - lastEvict < 1.f) return;
    lastEvict = gTime;

    for (auto &b : blasts) {
      if (b.on && isOutOfSightForEvict(b.p, b.touchedAt, camPos, camFwd)) b.on = false;
    }
    for (auto &m : mounds) {
      if (m.on && isOutOfSightForEvict(m.p, m.touchedAt, camPos, camFwd)) {
        m.on = false;
        if (m.dynSol >= 0) hideMoundSolid(m.dynSol);
      }
    }
    // Silently evict collapsed procedural lots once >420m away, behind camera, and >=45s old -> restore far & near offscreen!
    std::vector<int> restoredBlocks;
    for (auto &lt : lots) {
      if (!lt.on || lt.telegraphing) continue;
      if (!isOutOfSightForEvict(lt.footCenter, lt.touchedAt, camPos, camFwd)) continue;
      bool wasCollapsed = lt.collapsed || lt.topCollapsed;
      int bid = lt.blockId;
      lt = LotTrack();
      if (wasCollapsed && std::find(restoredBlocks.begin(), restoredBlocks.end(), bid) == restoredBlocks.end()) {
        restoredBlocks.push_back(bid);
      }
    }
    for (int bid : restoredBlocks) {
      Tile *tile = W.findBlockTile(bid);
      if (!tile) continue;
      LotCollapseMask m = maskForBlock(bid);
      World::RebuildJob job;
      job.tileId = tile->id;
      job.blockId = bid;
      job.collapseId = -1;
      job.mask = m;
      job.buildNear = (tile->state == Tile::LIVE);
      job.buildFar = true;
      job.buildActor = false;
      W.enqueueRebuild(job);
    }

    // Unpin tiles whose damage has been silently evicted out of sight (keep pinned while any collapsed lot remains in block)
    pinnedTiles.erase(std::remove_if(pinnedTiles.begin(), pinnedTiles.end(),
                                     [&](const PinnedTile &pt) {
                                       if (!isOutOfSightForEvict(pt.p, pt.touchedAt, camPos, camFwd)) return false;
                                       if (pt.tileId >= 0 && pt.tileId < (int)W.tile.size()) {
                                         Tile *t = W.tile[pt.tileId].get();
                                         if (t->kind == TK_BLOCK && !maskForBlock(t->a).empty()) return false;
                                         t->pinned = false;
                                       }
                                       return true;
                                     }),
                      pinnedTiles.end());
  }

  static bool evalCollapseChunk(const CollapseActor &ac, int idx, float rt, vec3 &posOut, quat &qOut, float &sinkOut) {
    if (idx < 0 || idx >= ac.nChunks) return false;
    const CollapseChunk &c = ac.ch[idx];
    posOut = c.pivot0;
    qOut = quat();
    sinkOut = 0.f;
    if (rt <= c.delay) return true;
    if (rt >= ac.maxT) return false;
    const float grav = ac.tipMode ? 7.6f : (8.6f + idx * .8f);
    const float baseFloor = ac.footCenter.y + 1.8f;
    const float chunkHalfH = (c.y1 - c.y0) * .5f;
    vec3 vel = c.vel0, angVel = c.angVel0;
    float el = rt - c.delay;
    const float stepDt = 1.f / 60.f;
    while (el > 1e-4f) {
      float h = std::min(stepDt, el);
      el -= h;
      vel.y -= grav * h;
      posOut += vel * h;
      float lw = len(angVel);
      if (lw > 1e-4f) qOut = qnorm(qmul(qaxis(angVel / lw, lw * h), qOut));
      if (ac.tipMode) angVel *= 1.f + .28f * h;
      if (posOut.y - chunkHalfH <= baseFloor) {
        sinkOut += h * 1.45f;
        vel.y = std::max(vel.y, -4.5f);
        if (sinkOut >= 1.f) return false;
      }
    }
    return true;
  }

  void draw(const View &v, bool inReplay = false, float playTime = 0.f) {
    vec3 fwd = norm(v.at - v.eye);
    // Draw active collapsing building chunks (with exact facade UVs + blast damage shader!)
    for (const auto &ac : actors) {
      if (!ac.on) continue;
      if (inReplay) {
        const float rt = playTime - ac.startTime;
        if (rt >= ac.maxT) continue;
        for (int i = 0; i < ac.nChunks; i++) {
          const CollapseChunk &c = ac.ch[i];
          if (!c.mesh.n) continue;
          vec3 pos;
          quat q;
          float sink = 0.f;
          if (!evalCollapseChunk(ac, i, rt, pos, q, sink)) continue;
          float sc = 1.f - sink * .35f;
          mat4 X = mTrans(pos - vec3{0, sink * 2.5f, 0}) * mQuat(q) * scaleMat(sc);
          R.inst(&c.mesh, X);
        }
        continue;
      }
      if (ac.liveDone) continue;
      for (int i = 0; i < ac.nChunks; i++) {
        const CollapseChunk &c = ac.ch[i];
        if (!c.on || !c.mesh.n) continue;
        float sc = 1.f - c.sink * .35f;
        mat4 X = mTrans(c.pos - vec3{0, c.sink * 2.5f, 0}) * mQuat(c.q) * scaleMat(sc);
        R.inst(&c.mesh, X);
      }
    }
    if (!inReplay) {
      const int cap = R.lite ? RUBBLE_LITE_N : RUBBLE_N;
      for (int i = 0; i < cap; i++) {
        const RubbleBit &o = rubble[i];
        if (!o.on) continue;
        vec3 d = o.c - v.eye;
        float L = len(d);
        if (L > 220.f || dot(d, fwd) < -8.f) continue;
        mat4 X = mTrans(o.c) * mQuat(o.q) * scaleMat(o.scale);
        bool useTint = (o.kind == RB_BRICK || o.kind == RB_STONE || o.kind == RB_AWNING);
        R.inst(&rubbleMesh[o.kind], X, useTint ? vec4{o.tint.x, o.tint.y, o.tint.z, 2.f} : vec4{1, 1, 1, 0});
      }
    }
    for (const auto &m : mounds) {
      if (!m.on) continue;
      if (inReplay && m.createdAt > playTime + .05f) continue;
      vec3 d = m.p - v.eye;
      float L = len(d);
      if (L > 260.f || dot(d, fwd) < -12.f) continue;
      mat4 X = mAt(m.p, m.yaw) * scaleMat(m.scale);
      R.inst(&moundMesh[m.variant], X, {m.tint.x, m.tint.y, m.tint.z, 2.f});
    }
    for (const auto &c : charges) {
      if (!c.on || !chargeMesh.n) continue;
      vec3 d = c.p - v.eye;
      if (len(d) > 120.f || dot(d, fwd) < -4.f) continue;
      R.inst(&chargeMesh, mTrans(c.p) * mQuat(c.q));
      const float period = c.fuse >= 0.f ? .10f : .55f;
      if (fmodf(c.age, period) < period * .45f) R.light(c.p + c.n * .12f, {2.8f, .18f, .08f}, 3.2f);
    }
    for (const auto &mj : mains) {
      if (!mj.on || !mj.fire) continue;
      if (len(mj.p - v.eye) < 160.f) {
        float fl = .85f + .15f * sinf(gTime * 27.f + mj.p.x);
        R.light(mj.p + vec3{0, 2.4f, 0}, vec3{4.8f, 1.9f, .45f} * fl, 18.f);
      }
    }
  }

  void syncRenderer(bool inReplay = false, float playTime = 0.f) const {
    int n = 0;
    for (int i = 0; i < MAX_BLASTS; i++) {
      if (!blasts[i].on) continue;
      if (inReplay && blasts[i].createdAt > playTime + .05f) continue;
      float heat = inReplay ? clampf(1.f - std::max(0.f, playTime - blasts[i].createdAt) * .026f, 0.f, 1.f) * (blasts[i].style < .5f ? 1.f : 0.f) : blasts[i].heat;
      R.blastP[n] = {blasts[i].p.x, blasts[i].p.y, blasts[i].p.z, blasts[i].r};
      R.blastI[n] = {heat, blasts[i].style, blasts[i].seed, blasts[i].sootScale};
      n++;
    }
    R.nBlasts = n;
  }
};
static DestructionMgr gDestruct;
