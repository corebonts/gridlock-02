#include "world/kit.h"

namespace gridlock_kit_impl {
struct Vignettes : Kit {
#include "world/ext/vig_ext_api.inl"
};

void Kit::paintExtVignettes() { KitAs<Vignettes>(*this)->paint(); }
void Kit::extVignettesIn(int zone, float x0, float x1, float z0, float z1, bool nr) { KitAs<Vignettes>(*this)->build(zone, x0, x1, z0, z1, nr); }
}  // namespace gridlock_kit_impl
