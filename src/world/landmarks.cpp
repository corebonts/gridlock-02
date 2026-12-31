#include "world/kit.h"

namespace gridlock_kit_impl {
struct Landmarks : Kit {
#include "world/ext/landmarks_includes.inc"

  void paint() {
#define GRIDLOCK_EXT_LANDMARK(id, slug, av, st, avSpan, stSpan, label, tier) lm_##slug##_paint();
#include "world/ext/landmarks_registry.inc"
#undef GRIDLOCK_EXT_LANDMARK
  }
  bool build(const Block &b, bool nr) {
    switch (b.special) {
#define GRIDLOCK_EXT_LANDMARK(id, slug, av, st, avSpan, stSpan, label, tier) \
  case id:                                                                   \
    lm_##slug##_build(b, nr);                                                \
    return true;
#include "world/ext/landmarks_registry.inc"
#undef GRIDLOCK_EXT_LANDMARK
      default:
        return false;
    }
  }
};

void Kit::paintExtLandmarks() {
  KitAs<Landmarks>(*this)->paint();
  paintExtVignettes();
}
bool Kit::extLandmarkBuild(const Block &b, bool nr) { return KitAs<Landmarks>(*this)->build(b, nr); }
}  // namespace gridlock_kit_impl
