#pragma once
// ============================================================================
//  GRIDLOCK '02 — 1-File Vehicle Extension API
//
//  Every extension vehicle lives in src/entities/ext/veh_<slug>.inl and
//  provides a single namespace `veh_ext_<slug>` with:
//    - VehSpec spec()
//    - VehExtMeta meta()
//    - void paintSigns()           (optional decals into gAtlas)
//    - CarDef makeDef()            (custom or cloned from CarBuild::defOf)
//    - void buildArt(CarBuild &b)  (geometry, doors, lamps, liveries)
// ============================================================================

#include "entities/vehicle_types.h"

enum VehAudioBase : uint8_t {
  AUDIO_CAB = 0,
  AUDIO_SEDAN = 1,
  AUDIO_COMPACT = 2,
  AUDIO_SPORT = 3,
  AUDIO_MUSCLE = 4,
  AUDIO_SUV = 5,
  AUDIO_LIMO = 6,
  AUDIO_POLICE = 7,
  AUDIO_VAN = 8,
  AUDIO_TRUCK = 9,
  AUDIO_BUS = 10,
  AUDIO_ELECTRIC = 15,  // after the built-in two-wheelers
};

enum VehFeelPreset : uint8_t {
  FEEL_CAB = 0,
  FEEL_SEDAN = 1,
  FEEL_COMPACT = 2,
  FEEL_SPORT = 3,
  FEEL_MUSCLE = 4,
  FEEL_SUV = 5,
  FEEL_LIMO = 6,
  FEEL_POLICE = 7,
  FEEL_VAN = 8,
  FEEL_TRUCK = 9,
  FEEL_BUS = 10,
};

enum VehHullPreset : uint8_t {
  HULL_SEDAN = 0,
  HULL_HATCH = 1,
  HULL_SPORT = 2,
  HULL_MUSCLE = 3,
  HULL_SUV = 4,
  HULL_LIMO = 5,
  HULL_VAN = 6,
  HULL_TRUCK = 7,
  HULL_BUS = 8,
};

enum VehPaintMode : uint8_t {
  PAINT_CIVIL = 0,  // standard NYC muted civilian palette
  PAINT_HOT = 1,    // bright sport/muscle palette
  PAINT_FIXED = 2,  // fixed palette from fixedColors[0..fixedColorCount)
};

enum VehWheelPreset : uint8_t {
  WPR_COVER = 0,
  WPR_POLICE = 1,
  WPR_FIVE = 2,
  WPR_MULTI = 3,
  WPR_AERO = 4,
  WPR_MUSCLE = 5,
  WPR_EXOTIC = 6,
  WPR_SIX = 7,
  WPR_TRUCK = 8,
  WPR_LIMO = 9,
  WPR_BUS = 10,
};

struct VehSpawnRule {
  float cityWeight = 5.0f;     // Midtown / Theater / East rolling traffic weight (normalized within category)
  float hellsWeight = 6.0f;    // Hell's Kitchen / Piers / Freight / Hamilton / South Village weight
  float njWeight = 7.5f;       // Palisade Heights NJ rolling traffic weight
  float parkedWeight = 0.12f;  // kerb & lot parking weight (built-in sedan is 0.26)
  bool allowBridge = true;
  bool allowEastRiverDr = true;
  bool workHoursOnly = false;
  float nightMult = 1.0f;
  float poshMult = 1.0f;
  int homeDistrict = -1;  // optional local traffic weight, before road/time restrictions
  float homeWeight = 0;
};

struct VehExtMeta {
  const char *slug = "";
  VehAudioBase audioBase = AUDIO_SEDAN;
  VehFeelPreset feelPreset = FEEL_SEDAN;
  VehHullPreset hullPreset = HULL_SEDAN;
  VehPaintMode paintMode = PAINT_CIVIL;
  unsigned fixedColors[4] = {0xeef0f2, 0xeef0f2, 0xeef0f2, 0xeef0f2};
  int fixedColorCount = 1;
  VehWheelPreset wheels[3] = {WPR_COVER, WPR_FIVE, WPR_COVER};
  int wheelCount = 1;
  float suspTravel = 0.24f;
  float hornPitch = 1.0f;
  float cornering = 0.95f;  // traffic cornering briskness (HANDS[])
  bool hasSiren = false;
  bool isBeacon = false;  // amber work/airport roof strobe: toggles via K_HORN without siren audio or emergency traffic yielding
  bool isHeavy = false;     // louder distant engine falloff, heavier crash yield
  bool isTall = false;      // upright box/van roofline for softbody tuck
  bool isTaxi = false;   // takes fares: taxi shifts, passengers in the back, roof lamp (LT_ROOF) lit while free
  bool isService = false;  // belongs to a company or the city: no passer-by is its owner (nor of anything with isTaxi, isHeavy or hasSiren)
  bool openCab = false;  // no side doors or side windows
  bool hasRearDoors = false;
  bool hasHood = true;
  bool hasTrunk = false;
  bool hasBackBeep = false; // reverse backup beep (vans/trucks)
  const char *towLabel = "Skitch";
  VehSpawnRule spawn{};
};

// Unified metadata accessor (returns defaults for built-in VK_CAB..VK_BMX and
// registered metadata for VK_EXT_FIRST..VK_N-1).
const VehExtMeta &vehMeta(int kind);
inline bool isTaxiKind(int kind) { return kind == VK_CAB || (kind >= VK_EXT_FIRST && kind < VK_N && vehMeta(kind).isTaxi); }
inline bool isEmergencySirenKind(int kind) {
  return kind == VK_POLICE || (kind >= VK_EXT_FIRST && kind < VK_N && vehMeta(kind).hasSiren && !vehMeta(kind).isBeacon);
}
int audioKindOf(int kind);
const char *vehSlug(int kind);
int vehKindBySlug(const char *slug);
void paintExtCarSigns();
