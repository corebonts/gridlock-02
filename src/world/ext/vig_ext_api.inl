// ============================================================================
//  GRIDLOCK '02 — Vignette Dispatch Helpers (included inside Kit)
// ============================================================================

#include "world/ext/vignettes_includes.inc"

void paintExtVignettes() {
#define GRIDLOCK_EXT_VIGNETTE(slug, zone, ax, az, rad) vig_##slug##_paint();
#include "world/ext/vignettes_registry.inc"
#undef GRIDLOCK_EXT_VIGNETTE
}

void extVignettesIn(int zone, float x0, float x1, float z0, float z1, bool nr) {
  (void)zone;
  (void)x0;
  (void)x1;
  (void)z0;
  (void)z1;
  (void)nr;
#define GRIDLOCK_EXT_VIGNETTE(slug, z, ax, az, rad) \
  if (zone == (z) && (ax) >= x0 && (ax) < x1 && (az) >= z0 && (az) < z1) vig_##slug##_build(nr);
#include "world/ext/vignettes_registry.inc"
#undef GRIDLOCK_EXT_VIGNETTE
}
