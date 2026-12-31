// ============================================================================
//  17d. HOMES
//       What he can buy to live in, the tour of a new one, and where a loaded
//       game begins.
// ============================================================================

static int safehouseOwnedCount();
static const char *safehouseNextRideName();
static int safehouseSummonRide(vec3 nearPos, bool cycleNext);
// Save IDs are append-only. Zero is the original apartment, always available.
// The marker is on the walk facing out. Arrivals stand clear of the action ring.
struct Residence {
  const char *name;
  vec3 p;
  float yaw;
  long price;
  float depth = 8.f;
  float focusY = 9.f;
  float outD = 18.f;
  float sideR = 26.f;
  float y0 = 7.f;
  float y1 = 22.f;
  std::string listing = std::string(name) + "  $" + commas(price);
  vec3 arrival() const { return p + yawDir(yaw) * 2.6f; }
};
static const Residence HOMES[] = {
    {"HOME", {54.6f, 1, -11.2f}, PI / 2, 0, 8.f, 9.f, 18.f, 26.f, 7.f, 22.f},
    {"HELL'S KITCHEN FLAT", {-188, 1, 237.8f}, -PI / 2, 1500, 8.f, 11.f, 17.f, 26.f, 6.5f, 23.f},
    {"228 EAST 40TH FLAT", {1754.9f, 1, 541.8f}, -PI / 2, 3500, 10.f, 18.f, 19.f, 32.f, 8.5f, 34.f},
    {"BERGENLINE HOUSE", {-1655.3f, NJ_Y + 1, -1049}, -PI / 2, 6000, 9.f, 5.f, 20.f, 24.f, 5.5f, 15.f},
    {"PALISADE HOUSE", {-1491.4f, NJ_Y + 1, 29}, PI / 2, 9500, 9.f, 5.f, 20.f, 24.f, 5.5f, 15.f},
    {"LEXINGTON HOUSE", {1408, 1, -1631}, PI / 2, 15000, 30.f, 10.5f, 24.f, 52.f, 11.f, 30.f},
    {"ASHFORD HALL", {176, 1, -1251}, PI / 2, 24000, 30.f, 12.f, 24.f, 52.f, 11.f, 32.f},
    {"FIFTH AVENUE COURT", {880, 1, -1403}, PI / 2, 40000, 30.f, 11.5f, 24.f, 52.f, 11.f, 32.f},
};
static constexpr int HOME_N = sizeof HOMES / sizeof *HOMES;
static_assert(HOME_N <= 64, "home ownership fits in a save set");
static constexpr unsigned HOME_GREEN = 0x5fe07a, SALE_GOLD = 0xffc531;

struct HomesSaved {
  uint64_t deeds = 0;
  int lastHome = 0;
  template <class V>
  void each(V &v) {
    v.set("homes", deeds, HOME_N);
    v.num("last_home", lastHome, 0, HOME_N - 1);
  }
  void mend() {
    if (!(deeds >> lastHome & 1)) lastHome = 0;
  }
};
struct Homes : Feature, HomesSaved {
  using Saved = HomesSaved;
  static constexpr float TOUR_DUR = 6.2f;
  int offer = -1, menuHome = -1, tourHome = -1;
  float offerUntil = 0, tourT = 0, tourBack = 1.f;
  bool owns(int i) const { return i == 0 || (deeds >> i & 1); }
  bool touring() const { return tourHome >= 0 && tourHome < HOME_N; }
  void startTour(int i) {
    if (i < 0 || i >= HOME_N) return;
    tourHome = i;
    tourT = 0;
  }

  void tourView(int i, float t, View &v) const {
    const auto &h = HOMES[i];
    const vec3 base = onLand(h.p);
    const vec3 fwd = yawDir(h.yaw);
    const vec3 rt = rightOf(fwd);
    const float u = sat(t / TOUR_DUR);
    const float s = lerp(u, smooth(0.f, 1.f, u), .65f);
    const float ang = lerp(-1.10f, 1.10f, s);
    const float out = (.55f + .45f * cosf(ang)) * h.outD;
    const float lat = sinf(ang) * h.sideR;
    const float ey = base.y + lerp(h.y0, h.y1, smooth(0.f, 1.f, u));
    vec3 at = base - fwd * h.depth + vec3{0, h.focusY + 1.2f * s, 0};
    vec3 eye = base + fwd * out + rt * lat;
    eye.y = ey;
    vec3 probe = base + fwd * 2.5f + vec3{0, std::max(3.f, h.y0 * .5f), 0};
    vec3 d = eye - probe;
    float L = len(d);
    if (L > 1.f) {
      float hit = W.ray(probe, d / L, L + .6f, false);
      if (hit < L + .6f) eye = probe + (d / L) * std::max(3.f, hit - .6f);
    }
    eye.y = std::max(eye.y, W.ground(eye.x, eye.z, eye.y + 1.5f).y + 1.5f);
    v = View();
    v.eye = eye;
    v.at = at;
    v.fov = lerp(.96f, .88f, s);
    v.fade = sat(t / .35f) * sat((TOUR_DUR - t) / .35f);
  }

  void useHome(int i) {
    const auto &h = HOMES[i];
    const bool act = gKeys.act;
    gKeys.act = false;
    if (hero.heat > 0) {
      offer = -1;
      gDash.hint("Lose the police first.", .2f);
      return;
    }
    if (!owns(i)) {
      if (hero.cash < h.price) {
        offer = -1;
        gDash.hint(h.listing + "  (short $" + commas(h.price - hero.cash) + ")", .2f);
        return;
      }
      if (act && offer == i && places.clock < offerUntil) {
        offer = -1;
        if (places.spend(h.price)) {
          deeds |= 1ull << i;
          lastHome = i;
          startTour(i);
        }
        return;
      }
      if (act) {
        offer = i;
        offerUntil = places.clock + 5;
      }
      gDash.hint((offer == i && places.clock < offerUntil ? "E: confirm purchase  " : "E: buy  ") + h.listing, .2f);
      return;
    }
    const int ownedCars = safehouseOwnedCount();
    if (ownedCars > 0) {
      const char *nextName = safehouseNextRideName();
      gDash.hint(fmt("E: safe house  *  T: %s %s", ownedCars > 1 ? "swap to" : "summon", nextName), .2f);
      if (gKeys.retry) {
        gKeys.retry = false;
        safehouseSummonRide(h.p, ownedCars > 1);
      }
    } else {
      gDash.hint("E: safe house  *  Wardrobe and sleep", .2f);
    }
    if (act) menuHome = i;
  }

  void sleepAt(int i) {
    places.dip([this, i] {
      lastHome = i;
      gEnv.hour = fmodf(gEnv.hour + 6, 24.f);
      hero.hp = 1;
      gDash.say(fmt("%d:%02d", (int)gEnv.hour % 12 ? (int)gEnv.hour % 12 : 12, (int)(fmodf(gEnv.hour, 1) * 60)) + (gEnv.hour < 12 ? " AM" : " PM"),
                "You slept. The city did not.", HOME_GREEN, 3);
    });
  }

  void step(float, bool up, bool) {
    int at = -1;
    for (int i = 0; i < HOME_N; ++i) {
      const auto &h = HOMES[i];
      bool nearby = len2(flat(h.p - hero.p)) < 90 * 90;
      vec3 p = nearby ? onLand(h.p) : h.p;
      if (nearby && up && hero.veh < 0 && places.spray < 0 && places.dipT < 0 && !touring() && near2(p, hero.p, 1.5f)) {
        at = i;
        useHome(i);
      }
      bool owned = owns(i);
      unsigned col = owned ? HOME_GREEN : SALE_GOLD;
      gDash.blip(h.p, col, owned ? BI_HOME : BI_FOR_SALE, false, owned ? h.name : h.listing.c_str());
      if (nearby && !touring()) beacons.add(p, .7f, col, false);
    }
    if (offer != at) offer = -1;
  }
  void early(float dt) {
    if (touring()) {
      tourT += dt;
      const bool skip = tourT > .55f && (gKeys.ok || gKeys.act);
      gKeys.ok = gKeys.act = false;
      if (skip) tourT = std::max(tourT, TOUR_DUR - .32f);
      if (hero.dead || hero.busted || tourT >= TOUR_DUR) {
        tourHome = -1;
        tourT = 0;
        tourBack = 0;
      }
    } else if (tourBack < 1.f) {
      tourBack = std::min(1.f, tourBack + dt);
    }
  }
  bool busy() const { return touring(); }
  bool film(View &v) const {
    if (touring()) {
      tourView(tourHome, tourT, v);
      return true;
    }
    if (tourBack < .28f) v.fade *= sat(tourBack / .28f);
    return false;
  }
  std::vector<FeatureStat> stats() const {
    int n = 0;
    for (int i = 0; i < HOME_N; i++) n += owns(i);
    return {{"Homes", fmt("%d / %d", n, HOME_N), (float)n / HOME_N, HOME_GREEN}};
  }
  void loaded() { offer = -1; }
};
SHARED Homes homes;
