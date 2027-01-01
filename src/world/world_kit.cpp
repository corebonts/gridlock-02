#include "world/kit.h"

static_assert(sizeof(gridlock_kit_impl::Kit) == sizeof(KitData), "KitImpl must not add non-static data members");
static_assert(sizeof(::Kit) == sizeof(KitData), "Kit must not add non-static data members");

vec4 Kit::tBoard;

int Kit::solid(SolidType t, vec3 c, vec3 h, float yaw, float y0, float ya, float yb, int surf, bool thin) {
  gridlock_kit_impl::KitCall k(*this);
  return k->solid(t, c, h, yaw, y0, ya, yb, surf, thin);
}
void Kit::edges() {
  gridlock_kit_impl::KitCall k(*this);
  k->edges();
}
void Kit::settle() {
  gridlock_kit_impl::KitCall k(*this);
  k->settle();
}
void Kit::protoProp(int kind) {
  gridlock_kit_impl::KitCall k(*this);
  k->protoProp(kind);
}

void Kit::paintProps() {
  gridlock_kit_impl::KitCall k(*this);
  k->paintProps();
  Kit::tBoard = gridlock_kit_impl::Kit::tBoard;
}
void Kit::paintShops() {
  gridlock_kit_impl::KitCall k(*this);
  k->paintShops();
}
void Kit::paintCity() {
  gridlock_kit_impl::KitCall k(*this);
  k->paintCity();
}
void Kit::paintWest() {
  gridlock_kit_impl::KitCall k(*this);
  k->paintWest();
}
void Kit::paintEast() {
  gridlock_kit_impl::KitCall k(*this);
  k->paintEast();
}
void Kit::paintJersey() {
  gridlock_kit_impl::KitCall k(*this);
  k->paintJersey();
  k->paintIndustrialKit();
  k->paintTunnel();
  if (!metro::builtDefs().empty()) k->paintMetro();
}
void Kit::paintExt() {
  gridlock_kit_impl::KitCall k(*this);
  k->paintExtLandmarks();
}

// Isolate a registered site from the surrounding streamed terrain for audits.
void Kit::vignette(const ExtVignetteDesc &v, bool fine) {
  gridlock_kit_impl::KitCall k(*this);
  k->extVignettesIn(v.zone, v.x, v.x + .01f, v.z, v.z + .01f, fine);
}
void Kit::blockNear(const Block &b) {
  gridlock_kit_impl::KitCall k(*this);
  k->blockNear(b);
}
void Kit::blockFar(const Block &b) {
  gridlock_kit_impl::KitCall k(*this);
  k->blockFar(b);
}
void Kit::shoreNear(int a) {
  gridlock_kit_impl::KitCall k(*this);
  k->shoreNear(a);
}
void Kit::shoreFar(int a) {
  gridlock_kit_impl::KitCall k(*this);
  k->shoreFar(a);
}
void Kit::eastNear(int a) {
  gridlock_kit_impl::KitCall k(*this);
  k->eastNear(a);
}
void Kit::eastFar(int a) {
  gridlock_kit_impl::KitCall k(*this);
  k->eastFar(a);
}
void Kit::parkNear(float x0, float x1, float z0, float z1) {
  gridlock_kit_impl::KitCall k(*this);
  k->parkNear(x0, x1, z0, z1);
}
void Kit::parkFar(float x0, float x1, float z0, float z1) {
  gridlock_kit_impl::KitCall k(*this);
  k->parkFar(x0, x1, z0, z1);
}
void Kit::edgeNear(bool north, int a, float x0, float x1, float z0, float z1) {
  gridlock_kit_impl::KitCall k(*this);
  k->edgeNear(north, a, x0, x1, z0, z1);
}
void Kit::edgeFar(bool north, int a, float x0, float x1, float z0, float z1) {
  gridlock_kit_impl::KitCall k(*this);
  k->edgeFar(north, a, x0, x1, z0, z1);
}
void Kit::bridgeNear(float x0, float x1) {
  gridlock_kit_impl::KitCall k(*this);
  k->bridgeNear(x0, x1);
}
void Kit::bridgeFar(float x0, float x1) {
  gridlock_kit_impl::KitCall k(*this);
  k->bridgeFar(x0, x1);
}
void Kit::tunnelNear(float x0, float x1) {
  gridlock_kit_impl::KitCall k(*this);
  k->tunnelNear(x0, x1);
}
void Kit::tunnelFar(float x0, float x1) {
  gridlock_kit_impl::KitCall k(*this);
  k->tunnelFar(x0, x1);
}
void Kit::tunnelSkateNear() {
  gridlock_kit_impl::KitCall k(*this);
  k->tunnelSkateNear();
}
void Kit::tunnelSkateFar() {
  gridlock_kit_impl::KitCall k(*this);
  k->tunnelSkateFar();
}
void Kit::jerseyNear(float x0, float x1, float z0, float z1) {
  gridlock_kit_impl::KitCall k(*this);
  k->jerseyNear(x0, x1, z0, z1);
}
void Kit::jerseyFar(float x0, float x1, float z0, float z1) {
  gridlock_kit_impl::KitCall k(*this);
  k->jerseyFar(x0, x1, z0, z1);
}
void Kit::waterFar() {
  gridlock_kit_impl::KitCall k(*this);
  k->waterFar();
}
void Kit::puddles() {
  gridlock_kit_impl::KitCall k(*this);
  k->puddles();
}

void Kit::tourBoat(vec3 p, float yaw, float L, float B, int decks, unsigned hullC, unsigned band_, int name, bool fine) {
  gridlock_kit_impl::KitCall k(*this);
  k->tourBoat(p, yaw, L, B, decks, hullC, band_, name, fine);
}
void Kit::sailBoat(vec3 p, float yaw, float L, int seed, bool fine) {
  gridlock_kit_impl::KitCall k(*this);
  k->sailBoat(p, yaw, L, seed, fine);
}
void Kit::smallBoat(vec3 p, float yaw, int kind, int seed, bool fine) {
  gridlock_kit_impl::KitCall k(*this);
  k->smallBoat(p, yaw, kind, seed, fine);
}

void Kit::hull(MB &m, float L, float B, float yd, float rake, Finish paint, unsigned boot, int n, float full, float sheer, float stern) {
  gridlock_kit_impl::Kit::hull(m, L, B, yd, rake, paint, boot, n, full, sheer, stern);
}
void Kit::deckTop(MB &m, float L, float B, float y, float full, float stern, float sheer, int n) {
  gridlock_kit_impl::Kit::deckTop(m, L, B, y, full, stern, sheer, n);
}
float Kit::cableY(float x) { return gridlock_kit_impl::Kit::cableY(x); }
float Kit::cableZ(float x) { return gridlock_kit_impl::Kit::cableZ(x); }
int Kit::parkSurf(float x, float z) { return gridlock_kit_impl::Kit::parkSurf(x, z); }
std::vector<Kit::Lot> Kit::plan(const Block &b) { return gridlock_kit_impl::Kit::plan(b); }
Kit::Street Kit::furnish(const Block &b, const std::vector<Lot> &lots) { return gridlock_kit_impl::Kit::furnish(b, lots); }
void Kit::kerbSpots(const Block &b, std::vector<Spot> &out) { gridlock_kit_impl::Kit::kerbSpots(b, out); }
void Kit::extraSpots(std::vector<Spot> &out) { gridlock_kit_impl::Kit::extraSpots(out); }
void Kit::signalHeads(int node, std::vector<SignalHead> &out) { gridlock_kit_impl::Kit::signalHeads(node, out); }
void Kit::westLive(MB &b, vec3 eye) { gridlock_kit_impl::Kit::westLive(b, eye); }

const std::vector<Kit::East::Way> &Kit::East::ways() { return gridlock_kit_impl::Kit::East::ways(); }
void Kit::metroNear(int line, float s0, float s1) {
  gridlock_kit_impl::KitCall k(*this);
  k->metroNear(line, s0, s1);
}
void Kit::metroFar(int line, float s0, float s1) {
  gridlock_kit_impl::KitCall k(*this);
  k->metroFar(line, s0, s1);
}
void Kit::metroHead(int way) {
  gridlock_kit_impl::KitCall k(*this);
  k->metroHead(way);
}
void Kit::airfield(int i, bool fine) {
  gridlock_kit_impl::KitCall k(*this);
  k->airfield(i, fine);
}

#ifndef GRIDLOCK_SPLIT  // a development build compiles these by themselves
#include "world/kit_props.cpp"
#include "world/kit_blocks.cpp"
#include "world/kit_west.cpp"
#include "world/kit_east.cpp"
#include "world/kit_river_nj.cpp"
#include "world/kit_north.cpp"
#include "world/kit_tunnel.cpp"
#include "world/kit_metro.cpp"
#include "world/ext/land_kit.cpp"
#include "world/ext/industrial_kit.cpp"
#include "world/ext/airfield.cpp"
#include "world/ext/casino_blocks.cpp"
#include "world/ext/golf_blocks.cpp"
#include "world/landmarks.cpp"
#include "world/vignettes.cpp"
#endif
