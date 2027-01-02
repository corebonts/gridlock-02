#pragma once
// ============================================================================
//  BUILDING & ENVIRONMENTAL DESTRUCTION
//  - Load-bearing bays, breakable joints and collision-driven debris.
//  - Shader blast-damage zones (shattered windows, soot plumes, craters, embers)
//    shared seamlessly across near and far tile meshes.
//  - Instanced building rubble pool (brick, limestone, concrete, glass frames,
//    window AC units, cedar water-tower planks, torn awnings).
//  - Skateable/driveable ground rubble mounds with pooled dynamic solids.
//  - Long-range smoldering skyscraper smoke vents & rooftop water-tower deluges.
//  - Pure silent offscreen reset (>420m & outside camera frustum & >=45s age).
// ============================================================================

#include "structure.inl"

struct DestructionMgr {
  static constexpr int MAX_BLASTS = FrameU::BLAST_MAX;
  static constexpr int RUBBLE_N = 96;
  static constexpr int RUBBLE_LITE_N = 40;
  static constexpr int MAX_MOUNDS = 14;
  static constexpr int MAX_VENTS = 18;
  static constexpr int MAX_DELUGES = 6;
  static constexpr int MOUND_VARIANTS = 3;
  static constexpr int MAX_LOTS = 32;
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
    int stickCar = -1;
    uint32_t stickGen = 0;
    vec3 stickLocal{};
    float fuse = -1.f;  // >= 0 once remote detonator triggered (staggered controlled demolition!)
    float age = 0.f;
    int by = DR_PLAYER;  // who is blamed when it goes off
  };

  struct ChargeDet {
    vec3 p{}, n{0, 1, 0};
    int hitSol = -1;
    int by = DR_PLAYER;
  };
  struct CrushWave {
    vec3 p{};
    float r = 0;
    bool owned = false;  // the player brought it down, and has not died or been arrested since
  };

  BlastZone blasts[MAX_BLASTS]{};
  RubbleBit rubble[RUBBLE_N]{};
  RubbleMound mounds[MAX_MOUNDS]{};
  SmolderVent vents[MAX_VENTS]{};
  WaterDeluge deluges[MAX_DELUGES]{};
  MainJet mains[MAX_MAINS]{};
  Charge charges[MAX_CHARGES]{};
  std::vector<CrushWave> crushWaves; // (drained by game_loop for props, shake, police)
  std::vector<ChargeDet> pendingDets;
  std::vector<PinnedTile> pinnedTiles;

  // Rolling Fall 2002 NYC property-damage mayhem tally (ephemeral per spree) + pending deltas drained into Tally
  long mayhemCash = 0;
  int mayhemBuildings = 0;
  float mayhemT = 0.f;
  long pendingDamage = 0;
  int pendingBuildings = 0;
  std::string bannerTitle, bannerSub;
  float bannerT = 0.f;

  GpuMesh rubbleMesh[RB_COUNT];
  GpuMesh moundMesh[MOUND_VARIANTS];
  GpuMesh chargeMesh;
  bool initialized = false;
  float lastEvict = 0.f;
  vec3 lastCamPos{0, 0, 0}, lastCamFwd{1, 0, 0};
  Rng r{2002};

  void buildPrototypes();

  void init();

  void clear();

  static void hideMoundSolid(int id);

  static int clampInt(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
  static void sfxAt(int sfx, vec3 p, float vol, float pitch = 1.f) { snd.at(sfx, p, std::min(vol, 1.2f), pitch); }
  static mat4 scaleMat(float k);

  static vec3 wallTintOf(uint32_t hex);

  void pinNear(vec3 p);

  bool isOutOfSightForEvict(vec3 p, float touchedAt, vec3 camPos, vec3 camFwd) const;

  void addBlastZone(vec3 p, float radius, float heat, float style, float sootScale = 1.f);

  void addRubble(int kind, vec3 pos, vec3 vel, vec3 spin, vec3 tint, float scale = 1.f);

  void addSmolder(vec3 p, vec3 n, float scale, float life, bool hasFire = true);

  void addWaterDeluge(vec3 p);

  void addRubbleMound(vec3 at, vec3 tint, float scale = 1.f);

  // ---- Gameplay impact hooks ------------------------------------------------

  void noteMayhem(long dollars, bool building = false);
  bool throwOff(Mesh &m, vec3 kick, float density);  // something that came off and stays lying about; m in the world

  void addMainJet(vec3 p, bool isFire);

  int armedChargeCount() const;

  void throwCharge(vec3 pos, vec3 vel);

  bool detonateCharges();

  void spawnWaterTowerBurst(vec3 p, vec3 vel);

  void spawnBillboardBurst(vec3 p, vec3 vel);

  void onBullet(vec3 at, vec3 dir, int solidId, float dmg, int by);

  // Things that break one by one (struct Fitting). See fittings.cpp
  bool shootFit(vec3 o, vec3 d, float t, float dmg, int by);           // a bullet, fist or bat from o along d, which came t far
  void blastFits(vec3 at, float power, int by);
  bool ramFit(vec3 at, vec3 away, float speed, float mass, int by);    // driven into
  void breakFit(Tile &t, Fitting &f, vec3 push, int by);

  void onVehicleWallHit(vec3 at, vec3 away, float speed, float mass, int by);

#include "fracture_runtime.inl"

  void disown();

  void onRocketHit(vec3 at, vec3 normal, int hitSol, float power, bool fromJet, int by = DR_PLAYER);

  void onBlast(vec3 at, float power, int by, vec3 dirHint = {0, 1, 0}, int hitSol = -1);

  // ---- Per-tick simulation --------------------------------------------------

  void step(float dt);

  void updateOffscreen(vec3 camPos, vec3 camFwd);

  void draw(const View &v, bool inReplay = false, float playTime = 0.f);

  void syncRenderer(bool inReplay = false, float playTime = 0.f) const;
};
SHARED DestructionMgr gDestruct;
