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

ExtPad extBlockBase(const Block &b, bool nr, float walkInset = 5.2f);

void extBox(vec3 lo, vec3 hi, Finish f, int surf, bool nr, bool thin = false);

void extFacadeBox(float x0, float x1, float z0, float z1, float y0, float y1, unsigned wallCol, Mat mat, int style, unsigned trimCol, int seed, bool nr,
                  float baseH = 4.2f, bool insetRoof = false);

void extSetbackTower(float cx, float cz, const ExtTier *tiers, int nTiers, unsigned wallCol, unsigned trimCol, Mat mat, int style, int seed, bool nr);

void extPlaza(float x0, float x1, float z0, float z1, float y, unsigned stoneCol, bool nr);

void extGrindLedge(vec3 lo, vec3 hi, unsigned stoneCol, unsigned capCol, const char *name, bool nr);

void extPlanter(vec3 lo, vec3 hi, unsigned stoneCol, int seed, bool nr, bool withTree = true);

void extCanopy(float cx, float cz, float y, float hw, float hd, unsigned col, bool nr);

void extRooftopKit(float x0, float x1, float z0, float z1, float roofY, int seed, bool nr);

void extWarmLight(vec3 p, float radius = 14.f, vec3 col = {1.f, .82f, .54f});

// Landmarks and vignettes are classes of their own, on top of this one, so that an edit there compiles nothing else.
void paintExtLandmarks();  // these two in landmarks.cpp
bool extLandmarkBuild(const Block &b, bool nr);
void paintExtVignettes();  // and these in vignettes.cpp
void extVignettesIn(int zone, float x0, float x1, float z0, float z1, bool nr);
