// ============================================================================
//  17k. FLIGHT SCHOOL
//       14 courses offered from Hangar 2 at Hudson Municipal and Palisade
//       Airfield (7 per field: 1 very easy + 6 across easy, medium, hard and
//       expert, including 4 Kestrel H-4 helicopter courses).
//       Save bit indices 0..7 are preserved for existing saves; new courses
//       are appended at 8..13. The desk menu is in flight_desk.inl; active
//       course flight runs in Missions::flightSchool() (side_jobs.cpp).
// ============================================================================

struct FlightDef {
  const char *name, *brief;
  int plane;                  // the VK_* the school lends for this course; its gold time is set for that plane
  int startField, landField;  // landField >= 0: a flightStrip() to land on after the final ring
  int tier;                   // 0=Very Easy, 1=Easy, 2=Medium, 3=Hard, 4=Expert
  float time, goldTime;
  long pay;
  std::vector<vec3> rings;
  float gate = 20;  // how close to the middle of a ring the aircraft has to pass
};
static inline const char *flightTierName(int tier) {
  static const char *const N[] = {"VERY EASY", "EASY", "MEDIUM", "HARD", "EXPERT"};
  return N[tier < 0 ? 0 : tier > 4 ? 4 : tier];
}
// Where a course can end: runways (0..1), USS Vigilance deck (2), and helipads (3..5).
struct FlightStrip {
  vec3 at;
  float hx, hz;
  const char *name;
};
static FlightStrip flightStrip(int i) {
  if (i == 2) return {CARRIER_STERN + vec3{-132, 0, 0}, 80, 16, "USS Vigilance"};
  if (i == 3) return {helipadSpot(0), 13, 13, "Hudson Helipad"};
  if (i == 4) return {helipadSpot(1), 13, 13, "Palisade Helipad"};
  if (i == 5) return {{-502.f, CURB, 948.f}, 11, 11, "Midtown Heliport"};
  return {AIRFIELD[i], 44, 182, i ? "Palisade Airfield" : "Hudson Municipal"};
}
// Indices 0..7 are preserved in save.txt (`flights`, `flight_gold`, `flight_best`). New courses go at 8..13.
static const FlightDef FLIGHTS[] = {
    // 0: Hudson Very Easy (Plane)
    {"HUDSON RIVER SLALOM",
     "Weave up the Hudson, duck under the bridge, and bank back over the river.",
     VK_HUDSON,
     0,
     -1,
     0,
     110,
     52,
     1200,
     {{-760, 42, 40}, {-840, 38, -280}, {-870, 22, -620}, {-870, 18, -760}, {-920, 48, -1040}, {-760, 56, -540}, {-740, 36, -60}}},
    // 1: Hudson Easy (Plane)
    {"MIDTOWN SKYLINE TOUR",
     "Climb over Hell's Kitchen, thread past Midtown and Central Park, then drop back to the Hudson.",
     VK_HUDSON,
     0,
     -1,
     1,
     125,
     70,
     1800,
     {{-520, 72, 120}, {-140, 118, -80}, {320, 148, -280}, {620, 136, -720}, {520, 115, -1060}, {-60, 108, -960}, {-680, 68, -420}}},
    // 2: Palisade Very Easy (Plane)
    {"PALISADE APPROACH TEST",
     "Fly the pattern over the plateau, line up on the glide slope, and touch down cleanly on Palisade Airfield.",
     VK_HUDSON,
     1,
     1,
     0,
     110,
     45,
     1600,
     {{-2340, 92, -680}, {-2080, 108, -560}, {-2040, 104, -100}, {-2220, 92, 140}, {-2340, 74, 160}, {-2340, 56, -30}}},
    // 3: Palisade Medium (Plane)
    {"TWO-STATE BRIDGE RUN",
     "Cross from New Jersey, swoop under the Hudson Bridge, skim past USS Vigilance, and land at Hudson Municipal.",
     VK_FALCON,
     1,
     0,
     2,
     115,
     51,
     2400,
     {{-2020, 88, -580}, {-1520, 74, -740}, {-1230, 55, -920}, {-920, 22, -760}, {-660, 32, -420}, {-620, 34, 40}, {-736, 22, 620}}},
    // 4: Hudson Hard (Plane)
    {"SIXTH AVENUE CANYON",
     "Up Sixth Avenue between the towers, around over the park and back down Madison. Stay off the glass.",
     VK_FALCON,
     0,
     -1,
     3,
     165,
     78,
     3000,
     {{-620, 70, 700}, {-80, 120, 960}, {360, 110, 930}, {616, 85, 760}, {616, 40, 480}, {616, 22, 230},
      {616, 55, -30}, {616, 24, -300}, {616, 45, -600}, {616, 80, -900}, {660, 135, -1050}, {800, 170, -1110},
      {930, 140, -1010}, {968, 75, -830}, {968, 28, -620}, {968, 60, -340}, {968, 24, -60}, {968, 40, 230},
      {968, 110, 500}},
     11},
    // 5: Hudson Expert (Plane)
    {"NEEDLE THREADER",
     "Corkscrew up the broadcast mast, then thread the Midtown towers.",
     VK_FALCON,
     0,
     -1,
     4,
     165,
     74,
     3500,
     {{-420, 100, 200}, {-176, 135, 133}, {-81, 180, 38}, {-176, 230, -57}, {-271, 280, 38}, {-176, 330, 133},
      {40, 300, -40}, {200, 220, -320}, {346, 125, -404}, {530, 120, -402}, {714, 120, -384}, {770, 120, -372},
      {794, 120, -296}, {872, 120, -258}, {928, 118, -240}, {957, 112, -220}, {967, 105, -188}, {968, 95, -110},
      {971, 115, 30}, {971, 120, 54}, {964, 120, 71}, {946, 120, 79}, {874, 120, 77}, {814, 120, 79},
      {797, 120, 72}, {789, 120, 54}, {791, 120, 34}, {787, 118, 17}, {775, 116, 5}, {756, 115, -1},
      {700, 115, -1}, {642, 112, -3}, {621, 110, 4}, {613, 106, 24}, {614, 100, 110}, {614, 120, 240},
      {614, 140, 370}, {616, 165, 520}},
     13},
    // 6: Palisade Hard (Jet)
    {"BRIDGE WEAVE",
     "Under the Hudson Bridge, over the top and under again. Watch the cables.",
     VK_VIPER,
     1,
     -1,
     3,
     120,
     45,
     4000,
     {{-1600, 70, -560}, {-1000, 16, -620}, {-1000, 14, -760}, {-1000, 20, -880}, {-935, 55, -950}, {-870, 80, -870},
      {-870, 82, -760}, {-870, 55, -640}, {-805, 25, -570}, {-740, 12, -660}, {-740, 12, -760}, {-740, 16, -880},
      {-830, 30, -970}, {-1000, 22, -960}, {-1060, 12, -860}, {-1060, 12, -760}, {-1060, 18, -640}},
     12},
    // 7: Palisade Expert (Jet)
    {"CARRIER QUALIFICATION",
     "Under the bridge, skim the river, then put her down on the deck of USS Vigilance.",
     VK_VIPER,
     1,
     2,
     4,
     110,
     36,
     4500,
     {{-1600, 75, -640}, {-1230, 55, -920}, {-1020, 18, -880}, {-1000, 12, -760}, {-920, 8, -560}, {-1040, 8, -360},
      {-920, 8, -180}, {-1060, 14, -60}, {-1000, 26, 40}, {-880, 26, 46}, {-780, 22, 46}},
     12},
    // 8: Hudson Easy (Chopper)
    {"HARBOR HELIPORT HOP",
     "Lift off from Hudson Helipad, sweep past USS Vigilance and the Cruise Terminal, and set down at Midtown Heliport.",
     VK_HELI,
     0,
     5,
     1,
     120,
     53,
     1600,
     {{-760, 34, 280}, {-700, 40, 80}, {-680, 40, -140}, {-710, 38, -340}, {-830, 38, -220}, {-830, 32, 140},
      {-810, 32, 520}, {-800, 32, 820}, {-610, 22, 920}},
     16},
    // 9: Hudson Medium (Chopper)
    {"MIDTOWN & PARK PATROL",
     "Thread 42nd Street to Bryant Park, sweep up Madison Avenue to Central Park Pond, duck under the bridge and land on USS Vigilance.",
     VK_HELI,
     0,
     2,
     2,
     180,
     114,
     2600,
     {{-560, 44, 380}, {-120, 54, 380}, {440, 54, 380}, {792, 54, 380}, {968, 54, 380}, {968, 48, 40},
      {968, 52, -420}, {968, 60, -912}, {792, 56, -912}, {655, 34, -1010}, {264, 56, -912}, {-264, 62, -912},
      {-740, 44, -920}, {-740, 20, -760}, {-730, 28, -260}, {-700, 26, 46}},
     15},
    // 10: Hudson Expert (Jet)
    {"MANHATTAN AFTERBURNER",
     "Full-throttle jet loop past Liberty Island, up the East River, round North Headland, under the bridge and home.",
     VK_VIPER,
     0,
     0,
     4,
     190,
     95,
     5000,
     {{-736, 36, 860}, {-460, 48, 1480}, {160, 62, 1980}, {620, 56, 2020}, {1480, 48, 1820}, {1918, 42, 1320},
      {1922, 36, 760}, {1922, 34, 160}, {1922, 34, -460}, {1920, 38, -1080}, {1915, 44, -1520}, {1620, 60, -1980},
      {915, 62, -2240}, {-180, 52, -1860}, {-870, 28, -1180}, {-870, 16, -760}, {-820, 26, -240}, {-736, 26, 110}},
     18},
    // 11: Palisade Easy (Chopper)
    {"LINKS & BOARDWALK HOVER",
     "Sweep over Palisade Golf Club, plunge down the bluff to Ocean City Boardwalk, and touch down on Palisade Helipad.",
     VK_HELI,
     1,
     4,
     1,
     150,
     88,
     1800,
     {{-2360, 64, -340}, {-2620, 64, -860}, {-2580, 66, -1280}, {-2120, 74, -1380}, {-1560, 68, -1320},
      {-1210, 22, -1162}, {-1200, 24, -680}, {-1320, 52, -420}, {-1780, 66, -280}, {-2180, 56, -160}},
     16},
    // 12: Palisade Medium (Plane)
    {"CASINO & GOLF CIRCUIT",
     "Bank low over the Golf Club, buzz Casino Boulevard, dive past North Shoal and the Quarry, and land back at Palisade.",
     VK_FALCON,
     1,
     1,
     2,
     165,
     92,
     2800,
     {{-2380, 74, -760}, {-2720, 78, -1140}, {-2500, 96, -1660}, {-2018, 92, -1890}, {-1560, 82, -1890},
      {-1168, 34, -1235}, {-1110, 26, -420}, {-1110, 28, 340}, {-1340, 62, 610}, {-1696, 62, 610},
      {-2180, 74, 420}, {-2340, 62, 60}},
     14},
    // 13: Palisade Hard (Chopper)
    {"QUARRY & CLIFF SLALOM",
     "Dive into the NJ Quarry pit, skim the waterfront under the bridge, climb through Casino City, and land on Palisade Helipad.",
     VK_HELI,
     1,
     4,
     3,
     190,
     114,
     3400,
     {{-2100, 62, 160}, {-1820, 56, 480}, {-1696, 36, 606}, {-1560, 54, 650}, {-1140, 22, 660},
      {-1120, 18, 120}, {-1110, 18, -420}, {-1070, 16, -760}, {-1160, 24, -1120}, {-1420, 74, -1560},
      {-1740, 72, -1620}, {-2110, 72, -1485}, {-2280, 66, -860}, {-2306, 56, -340}},
     13}};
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
