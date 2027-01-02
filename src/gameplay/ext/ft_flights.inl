// ============================================================================
//  17k. FLIGHT SCHOOL
//       The courses offered from Hangar 2 at Hudson Municipal and Palisade
//       Airfield: course definitions, landing strips, pass/gold records and
//       best times. The desk menu is in flight_desk.inl; active course flight
//       runs in Missions::flightSchool() (side_jobs.cpp).
// ============================================================================

struct FlightDef {
  const char *name, *brief;
  int plane;                  // the VK_* the school lends for this course; its gold time is set for that plane
  int startField, landField;  // landField >= 0: a flightStrip() to land on after the final ring
  float time, goldTime;
  long pay;
  std::vector<vec3> rings;
  float gate = 20;  // how close to the middle of a ring the plane has to pass
};
// Where a course can end: the two airfields and the deck of USS Vigilance, clear of its island and of the planes parked at the stern.
struct FlightStrip {
  vec3 at;
  float hx, hz;
  const char *name;
};
static FlightStrip flightStrip(int i) {
  if (i == 2) return {CARRIER_STERN + vec3{-132, 0, 0}, 80, 16, "USS Vigilance"};
  return {AIRFIELD[i], 44, 182, i ? "Palisade Airfield" : "Hudson Municipal"};
}
static const FlightDef FLIGHTS[] = {
    {"HUDSON RIVER SLALOM",
     "Weave up the Hudson, duck under the bridge, and bank back over the river.",
     VK_HUDSON,
     0,
     -1,
     110,
     68,
     1200,
     {{-760, 42, 40}, {-840, 38, -280}, {-870, 22, -620}, {-870, 18, -760}, {-920, 48, -1040}, {-760, 56, -540}, {-740, 36, -60}}},
    {"MIDTOWN SKYLINE TOUR",
     "Climb over Hell's Kitchen, thread past Midtown and Central Park, then drop back to the Hudson.",
     VK_HUDSON,
     0,
     -1,
     130,
     84,
     1800,
     {{-520, 72, 120}, {-140, 118, -80}, {320, 148, -280}, {620, 136, -720}, {520, 115, -1060}, {-60, 108, -960}, {-680, 68, -420}}},
    {"PALISADE APPROACH TEST",
     "Fly the pattern over the plateau, line up on the glide slope, and touch down cleanly on Palisade Airfield.",
     VK_HUDSON,
     1,
     1,
     120,
     76,
     1600,
     {{-2340, 92, -680}, {-2080, 108, -560}, {-2040, 104, -100}, {-2220, 92, 140}, {-2340, 74, 160}, {-2340, 56, -30}}},
    {"TWO-STATE BRIDGE RUN",
     "Cross from New Jersey, swoop under the Hudson Bridge, skim past USS Vigilance, and land at Hudson Municipal.",
     VK_FALCON,
     1,
     0,
     135,
     88,
     2400,
     {{-2020, 88, -580}, {-1520, 74, -740}, {-1230, 55, -920}, {-920, 22, -760}, {-660, 32, -420}, {-620, 34, 40}, {-736, 22, 620}}},
    // Advanced courses, two to a field like the four above. Saves hold a bit for each course, so new ones go at the end.
    {"SIXTH AVENUE CANYON",
     "Up Sixth Avenue between the towers, around over the park and back down Madison. Stay off the glass.",
     VK_FALCON,
     0,
     -1,
     200,
     120,
     3000,
     {{-620, 70, 700}, {-80, 120, 960}, {360, 110, 930}, {616, 85, 760}, {616, 40, 480}, {616, 22, 230},
      {616, 55, -30}, {616, 24, -300}, {616, 45, -600}, {616, 80, -900}, {660, 135, -1050}, {800, 170, -1110},
      {930, 140, -1010}, {968, 75, -830}, {968, 28, -620}, {968, 60, -340}, {968, 24, -60}, {968, 40, 230},
      {968, 110, 500}},
     11},
    {"NEEDLE THREADER",
     "Corkscrew up the broadcast mast, then thread the Midtown towers.",
     VK_FALCON,
     0,
     -1,
     200,
     110,
     3500,
     {{-420, 100, 200}, {-176, 135, 133}, {-81, 180, 38}, {-176, 230, -57}, {-271, 280, 38}, {-176, 330, 133},
      {40, 300, -40}, {200, 220, -320}, {346, 125, -404}, {530, 120, -402}, {714, 120, -384}, {770, 120, -372},
      {794, 120, -296}, {872, 120, -258}, {928, 118, -240}, {957, 112, -220}, {967, 105, -188}, {968, 95, -110},
      {971, 115, 30}, {971, 120, 54}, {964, 120, 71}, {946, 120, 79}, {874, 120, 77}, {814, 120, 79},
      {797, 120, 72}, {789, 120, 54}, {791, 120, 34}, {787, 118, 17}, {775, 116, 5}, {756, 115, -1},
      {700, 115, -1}, {642, 112, -3}, {621, 110, 4}, {613, 106, 24}, {614, 100, 110}, {614, 120, 240},
      {614, 140, 370}, {616, 165, 520}},
     13},
    {"BRIDGE WEAVE",
     "Under the Hudson Bridge, over the top and under again. Watch the cables.",
     VK_VIPER,
     1,
     -1,
     170,
     90,
     4000,
     {{-1600, 70, -560}, {-1000, 16, -620}, {-1000, 14, -760}, {-1000, 20, -880}, {-935, 55, -950}, {-870, 80, -870},
      {-870, 82, -760}, {-870, 55, -640}, {-805, 25, -570}, {-740, 12, -660}, {-740, 12, -760}, {-740, 16, -880},
      {-830, 30, -970}, {-1000, 22, -960}, {-1060, 12, -860}, {-1060, 12, -760}, {-1060, 18, -640}},
     12},
    {"CARRIER QUALIFICATION",
     "Under the bridge, skim the river, then put her down on the deck of USS Vigilance.",
     VK_VIPER,
     1,
     2,
     150,
     80,
     4500,
     {{-1600, 75, -640}, {-1230, 55, -920}, {-1020, 18, -880}, {-1000, 12, -760}, {-920, 8, -560}, {-1040, 8, -360},
      {-920, 8, -180}, {-1060, 14, -60}, {-1000, 26, 40}, {-880, 26, 46}, {-780, 22, 46}},
     12}};
static const int FLIGHT_N = sizeof FLIGHTS / sizeof *FLIGHTS;
static_assert(FLIGHT_N <= 32, "FlightSchool keeps a bit and a best time for each course");

struct FlightsSaved {
  uint64_t done = 0;    // a bit for each course passed
  uint64_t gold = 0;    // a bit for each course flown within its gold time
  float best[32] = {};  // seconds; 0: none on record
  template <class V>
  void each(V &v) {
    v.set("flights", done, FLIGHT_N);
    v.set("flight_gold", gold, FLIGHT_N);
    v.row("flight_best", best, FLIGHT_N, 0, 3600);
  }
  void mend() { gold &= done; }
};

struct FlightSchool : Feature, FlightsSaved {
  using Saved = FlightsSaved;
  int lastFlight = -1;  // the course flown last, since the game was started
  int desk = -1;        // set while he asks at a Flight School: field (0 or 1), for Game::menu
  int passed() const { return __builtin_popcountll(done); }
  int golds() const { return __builtin_popcountll(gold); }
  void loaded() { lastFlight = desk = -1; }
  std::vector<FeatureStat> stats() const {
    return {{"Flight courses", fmt("%d / %d", passed(), FLIGHT_N), (float)passed() / FLIGHT_N, 0x48c4ff, "FLIGHT SCHOOL"}};
  }
};
SHARED FlightSchool flights;
