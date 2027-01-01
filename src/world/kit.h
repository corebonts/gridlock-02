#ifndef GRIDLOCK_KIT_H  // not #pragma once: g++ warns about that in a header it precompiles
#define GRIDLOCK_KIT_H
// The builder of the city as its own pieces see it. The rest of the game knows only world_kit.h.
// Members are declared in the .inl files; bodies longer than a few lines are in the .cpp of the same name.
#include "world/world_kit.h"

namespace gridlock_kit_impl {
struct Kit : KitData {
#include "kit_props.inl"
#include "kit_blocks.inl"
#include "kit_west.inl"
#include "kit_east.inl"
#include "kit_river_nj.inl"
#include "kit_north.inl"
#include "world/ext/land_kit.inl"
#include "world/ext/industrial_kit.inl"
#include "world/ext/airfield.inl"
#include "kit_tunnel.inl"
#include "kit_metro.inl"
};

struct KitCall {
  KitData &dst;
  Kit impl;
  explicit KitCall(KitData &d) : dst(d) { static_cast<KitData &>(impl) = std::move(dst); }
  ~KitCall() { dst = std::move(static_cast<KitData &>(impl)); }
  Kit *operator->() { return &impl; }
};

// Runs a member of a class on top of Kit (landmarks, vignettes) on this one. It must not add data.
template <class T>
struct KitAs {
  Kit &k;
  T impl;
  explicit KitAs(Kit &kit) : k(kit) {
    static_assert(sizeof(T) == sizeof(Kit), "landmarks and vignettes must not add non-static data members");
    static_cast<Kit &>(impl) = std::move(k);  // all of it: farView is not in KitData
  }
  ~KitAs() { k = std::move(static_cast<Kit &>(impl)); }
  T *operator->() { return &impl; }
};
}  // namespace gridlock_kit_impl

#endif
