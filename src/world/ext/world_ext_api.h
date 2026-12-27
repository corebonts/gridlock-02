#pragma once
// ============================================================================
//  GRIDLOCK '02 — Shared Extension Landmark & Vignette Metadata
//  Included by roadmap.inl, world_kit.cpp, city_plan.inl, and linux_main.cpp.
// ============================================================================

struct ExtLandmarkDesc {
  int specialId;
  const char *slug;
  int av;
  int st;
  int avSpan;
  int stSpan;
  const char *mapLabel;
  int mapTier;  // 0 = major, 1 = secondary
};

static const ExtLandmarkDesc EXT_LANDMARKS[] = {
#define GRIDLOCK_EXT_LANDMARK(id, slug, av, st, avSpan, stSpan, label, tier) {id, #slug, av, st, avSpan, stSpan, label, tier},
#include "world/ext/landmarks_registry.inc"
#undef GRIDLOCK_EXT_LANDMARK
    {-1, "", -1, -1, 0, 0, "", 1}};

static constexpr int EXT_LANDMARK_N = (int)(sizeof(EXT_LANDMARKS) / sizeof(EXT_LANDMARKS[0])) - 1;

static inline int extLandmarkSpecialAt(int av, int st) {
  for (int i = 0; i < EXT_LANDMARK_N; i++) {
    const ExtLandmarkDesc &d = EXT_LANDMARKS[i];
    if (av >= d.av && av < d.av + d.avSpan && st >= d.st && st < d.st + d.stSpan) return d.specialId;
  }
  return BK_CITY;
}

static inline const ExtLandmarkDesc *extLandmarkBySlug(const char *slug) {
  if (!slug || !slug[0]) return nullptr;
  for (int i = 0; i < EXT_LANDMARK_N; i++) {
    if (strcmp(EXT_LANDMARKS[i].slug, slug) == 0) return &EXT_LANDMARKS[i];
  }
  return nullptr;
}

static inline const ExtLandmarkDesc *extLandmarkBySpecial(int specialId) {
  for (int i = 0; i < EXT_LANDMARK_N; i++) {
    if (EXT_LANDMARKS[i].specialId == specialId) return &EXT_LANDMARKS[i];
  }
  return nullptr;
}

enum VigZone { VZ_BLOCK, VZ_PARK, VZ_SHORE, VZ_EAST, VZ_JERSEY, VZ_NORTH, VZ_SOUTH };

struct ExtVignetteDesc {
  const char *slug;
  int zone;
  float x, z, r;
};

static const ExtVignetteDesc EXT_VIGNETTES[] = {
#define GRIDLOCK_EXT_VIGNETTE(slug, zone, ax, az, rad) {#slug, zone, (float)(ax), (float)(az), (float)(rad)},
#include "world/ext/vignettes_registry.inc"
#undef GRIDLOCK_EXT_VIGNETTE
    {"", -1, 0, 0, 0}};

static constexpr int EXT_VIGNETTE_N = (int)(sizeof(EXT_VIGNETTES) / sizeof(EXT_VIGNETTES[0])) - 1;

static inline const ExtVignetteDesc *extVignetteBySlug(const char *slug) {
  if (!slug || !slug[0]) return nullptr;
  for (int i = 0; i < EXT_VIGNETTE_N; i++) {
    if (strcmp(EXT_VIGNETTES[i].slug, slug) == 0) return &EXT_VIGNETTES[i];
  }
  return nullptr;
}
