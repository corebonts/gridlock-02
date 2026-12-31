// ============================================================================
//  GRIDLOCK '02 — Reusable Fall 2002 NYC/NJ Industrial & Maritime Kit
//  Included inside gridlock_kit_impl::Kit (world_kit.cpp).
//
//  Provides modular, LOD-aware industrial, airport-cargo, quarry, and harbor
//  components usable across NJ, Manhattan West Side piers, and the East River.
//
//  IMPORTANT: Do NOT add non-static data members to Kit!
//  All atlas UVs MUST be `inline static vec4`.
// ============================================================================

inline static vec4 tIndAirCargo, tIndFoundry, tIndPortGate, tIndRefinery, tIndQuarry, tIndConPower;

void paintIndustrialKit();

void indSawtoothFactory(vec3 o, float w, float d, float wallH, int bays, unsigned brickCol, bool alongX, bool fine, const vec4 *signUv = nullptr);

void indDriveThruWarehouse(vec3 o, float w, float d, float h, bool driveAlongX, unsigned wallCol, bool fine, const vec4 *signUv = nullptr);

void indTankFarm(vec3 o, int cols, int rows, float r, float h, bool horizontal, unsigned tankCol, unsigned bandCol, bool fine, const vec4 *signUv = nullptr);

void indPipeBridge(vec3 a, vec3 b, float clearY, int pipes, bool fine);

void indSubstation(vec3 o, float w, float d, bool fine);

void indWeighGate(vec3 o, float yaw, bool fine, const vec4 *signUv = nullptr);

void indYardCrane(vec3 o, float span, float height, bool alongX, unsigned col, bool fine);

void indRailSpur(vec3 a, vec3 b, bool fine, int numCars = 0, int seed = 0);

void indAggregateHopper(vec3 o, float yaw, bool fine);

void indHighMastLight(vec3 p, float h, bool fine, bool emitLight = true);

void indHarborBeacon(vec3 p, bool red, bool fine);

void indQuayEdge(vec3 a, vec3 b, float y, bool fine, bool addLadder = true);

void indCoastalTanker(vec3 p, float yaw, float L, float B, bool fine, bool selfPropelled = true);

void indPaving(const Rect &t, Rect bed, float y, Finish asphalt, bool fine);

void indTrailers(vec3 start, int bays, float pitch, float facing, int seed, bool fine);

void indStacks(vec3 origin, int bays, int rows, int tiers, int seed, bool fine);
