#pragma once
// ============================================================================
//  17a. GAMEPLAY FEATURES
//       A feature is one struct in src/gameplay/ext/ft_<slug>.inl and one line
//       in features_registry.inc. Every hook below is optional: a feature that
//       has a function of the same name and parameters gets called, the others
//       cost nothing. Saving, "saved soon after a change", a new game, the pause
//       statistics and the City Mastery card need no code outside the feature.
// ============================================================================

// A row of the pause menu's COLLECTIBLES & CITY page. frac: how much of it is done, below 0 for no bar.
// card: its name on the City Mastery card of the big map, or null to stay off it.
struct FeatureStat {
  const char *name;
  std::string value;
  float frac;
  unsigned col;
  const char *card = nullptr;
};
struct NothingSaved {
  template <class V>
  void each(V &) {}
  void mend() {}
};
struct Feature : NothingSaved {
  using Saved = NothingSaved;  // or the feature's own struct, which it also derives from: see ft_stunts.inl
  void paint() {}              // signs for the atlas
  void init() {}               // meshes
  void early(float) {}         // before anything else looks at the keys
  void step(float, bool, bool) {}  // dt; able: alive, free and on his feet or at a wheel; roaming: not on a job. After Places
  void draw(MB &, const Snap &, const View &) const {}
  bool busy() const { return false; }        // it has taken over the keys, nobody drives just now
  bool film(View &) const { return false; }  // true: it holds the camera
  void show(Snap &) const {}                 // writes what replays need of it into the picture of this tick
  bool hud(const Snap &, float) const { return false; }  // drawn with `ink` after the world; true: it has the whole screen, nothing else of the HUD shows
  std::vector<FeatureStat> stats() const { return {}; }
  void loaded() {}  // the saved fields have just been set (a save, or the defaults of a new game): count again, drop what was under way
};

// Known to code that comes before the features.
static void featuresPaint();
static bool featuresBusy();
static bool featuresFilm(View &v);
static bool featuresHud(const Snap &s, float dt);
static void featuresShow(Snap &s);
