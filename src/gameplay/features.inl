// ============================================================================
//  17c. ALL FEATURES TOGETHER
//       The loops over features_registry.inc. Nothing here knows any of them.
// ============================================================================
#include "gameplay/ext/features_includes.inc"

namespace Features {
template <class F>
static void all(F &&f) {
#define GRIDLOCK_FEATURE(T, name) f(name);
#include "gameplay/ext/features_registry.inc"
#undef GRIDLOCK_FEATURE
}
// The part of a feature that is kept in the save file.
template <class T>
static typename T::Saved &kept(T &f) {
  return f;
}
// What a save holds of them: save.freeroam.boardsMask and so on. SaveData derives from it.
struct Saved {
#define GRIDLOCK_FEATURE(T, name) T::Saved name;
#include "gameplay/ext/features_registry.inc"
#undef GRIDLOCK_FEATURE
  template <class V>
  void each(V &v) {
#define GRIDLOCK_FEATURE(T, name) name.each(v);
#include "gameplay/ext/features_registry.inc"
#undef GRIDLOCK_FEATURE
  }
  void mend() {
#define GRIDLOCK_FEATURE(T, name) name.mend();
#include "gameplay/ext/features_registry.inc"
#undef GRIDLOCK_FEATURE
  }
};
static void take(Saved &d) {
#define GRIDLOCK_FEATURE(T, name) d.name = kept(::name);
#include "gameplay/ext/features_registry.inc"
#undef GRIDLOCK_FEATURE
}
static void apply(const Saved &d) {
#define GRIDLOCK_FEATURE(T, name) kept(::name) = d.name;
#include "gameplay/ext/features_registry.inc"
#undef GRIDLOCK_FEATURE
  all([](auto &f) { f.loaded(); });
}
// A number that changes with any saved value, which has the game saved soon. What has only been seen
// (keys that begin with "seen_") can wait for the save of the minute.
struct Mark {
  uint64_t h = 1469598103934665603ull;
  static bool waits(const char *k) { return !strncmp(k, "seen_", 5); }
  void mix(uint64_t q) { h = (h ^ q) * 1099511628211ull; }
  template <class T>
  void one(const T &v) {
    static_assert(sizeof(T) <= 8, "a number");
    uint64_t q = 0;
    memcpy(&q, &v, sizeof v);
    mix(q);
  }
  void set(const char *k, uint64_t &v, int) {
    if (!waits(k)) one(v);
  }
  template <class T>
  void num(const char *k, T &v, double, double) {
    if (!waits(k)) one(v);
  }
  template <class T>
  void row(const char *k, T *v, int n, double, double) {
    if (!waits(k))
      for (int i = 0; i < n; i++) one(v[i]);
  }
};
static uint64_t mark() {
  Mark m;
  all([&](auto &f) { kept(f).each(m); });
  return m.h;
}
static void init() {
  all([](auto &f) { f.init(); });
}
static void early(float dt) {
  all([&](auto &f) { f.early(dt); });
}
static void step(float dt, bool roaming) {
  all([&](auto &f) { f.step(dt, !hero.dead && !hero.busted && hero.mode != PM_RAGDOLL, roaming); });
}
static void draw(MB &b, const Snap &s, const View &v) {
  all([&](auto &f) { f.draw(b, s, v); });
}
static std::vector<FeatureStat> stats() {
  std::vector<FeatureStat> r;
  all([&](auto &f) {
    for (auto &q : f.stats()) r.push_back(std::move(q));
  });
  return r;
}
}  // namespace Features
static void featuresPaint() {
  Features::all([](auto &f) { f.paint(); });
}
static bool featuresBusy() {
  bool r = false;
  Features::all([&](auto &f) { r |= f.busy(); });
  return r;
}
static bool featuresFilm(View &v) {
  bool r = false;
  Features::all([&](auto &f) { r = r || f.film(v); });
  return r;
}
static bool featuresHud(const Snap &s, float dt) {
  bool r = false;
  Features::all([&](auto &f) { r |= f.hud(s, dt); });
  return r;
}
static void featuresShow(Snap &s) {
  Features::all([&](auto &f) { f.show(s); });
}
