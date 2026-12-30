// ============================================================================
//  17. THINGS TO FIND, PLACES TO GO
//      Pick-ups, lost tapes, stunt jumps, the spray shops, the surplus stall
//      and the safehouse, and the light that marks a spot in the street.
// ============================================================================

struct Keys {
  bool act = false, retry = false, ok = false;
};  // E, T and Return, pressed since the last tick
static Keys gKeys;
static float len2(vec3 a) { return dot(a, a); }
static mat4 mScale(float k) {
  mat4 m;
  m.m[0] = m.m[5] = m.m[10] = k;
  return m;
}
static bool near2(vec3 a, vec3 b, float r, float h = 3) { return len2(flat(a - b)) < r * r && fabsf(a.y - b.y) < h; }
static vec3 onLand(vec3 p) {
  p.y = W.ground(p.x, p.z, p.y + .02f).y;
  return p;
}  // p.y comes in as the highest ground to stand on

// ---- a column of light over a ring on the ground, and an arrow that can be seen from far away ----
struct Beacon {
  vec3 p;
  float r;
  vec3 col;
  bool arrow;
};
struct AerialRing {
  vec3 p, dir;
  float r;
  vec3 col;
};
struct Beacons {
  static constexpr float TAG = 777;
  std::vector<Beacon> list;
  std::vector<AerialRing> rings;
  void add(vec3 p, float r, unsigned col, bool arrow = true) { list.push_back({p, r, rgb(col), arrow}); }  // emptied before every tick
  void addRing(vec3 p, float r, vec3 dir, unsigned col) {
    vec3 d = len2(dir) > 1e-4f ? norm(dir) : vec3{0, 0, -1};
    rings.push_back({p, d, r, rgb(col)});
  }
  // The light itself is additive, so it goes through the particles: put in for one frame, taken out at the start of the next.
  void clear() const {
    auto &ps = fx.ps;
    ps.erase(std::remove_if(ps.begin(), ps.end(), [](const Particle &p) { return p.rot == TAG; }), ps.end());
  }
  void draw(MB &b, const View &v, float t) const {
    for (auto &q : rings) {
      float d = len(q.p - v.eye);
      if (d > 1450) continue;
      float beat = .5f + .5f * sinf(t * 4.2f);
      vec3 up0 = fabsf(q.dir.y) > .9f ? vec3{1, 0, 0} : vec3{0, 1, 0};
      vec3 rt = norm(cross(up0, q.dir)), up = cross(q.dir, rt);
      const int N = d < 320 ? 28 : 16;
      float r0 = q.r, r1 = q.r + std::max(.65f, q.r * .10f);
      b.X = mat4();
      b.st = S(q.col, M_GLOW, .4f, .72f + .22f * beat);
      for (int i = 0; i < N; i++) {
        float a0 = TAU * i / N, a1 = TAU * (i + 1) / N;
        vec3 u0 = rt * cosf(a0) + up * sinf(a0), u1 = rt * cosf(a1) + up * sinf(a1);
        vec3 p00 = q.p + u0 * r0, p01 = q.p + u0 * r1, p11 = q.p + u1 * r1, p10 = q.p + u1 * r0;
        // Double-sided luminous hoop so it reads clearly from both front and back approaches.
        b.quad(p00, p01, p11, p10);
        b.quad(p10, p11, p01, p00);
      }
    }
    for (auto &q : list) {
      float d = len(q.p - v.eye);
      if (d > 420) continue;
      float beat = .5f + .5f * sinf(t * 3.4f),
            k = sat((d - 1.5f) * .4f) * sat((len(flat(q.p - v.eye)) - q.r * 1.2f - 1) * .4f) *
                lerp(.14f, 1.f, smooth(q.r * .6f, q.r + 3.5f, len(q.p - hero.p)));  // never in the lens, and only a hint of it around whoever stands in it

      if (d < 118) {
        float H = 5.5f + q.r;
        for (int i = 0; i < 9; i++) {
          float a = TAU * i / 9 + t * .5f;
          vec3 o{cosf(a) * q.r * .8f, 0, sinf(a) * q.r * .8f};
          Particle p{
              q.p + o + vec3{0, H * .5f - .15f, 0}, {0, H * 25, 0}, 1, 1, .10f + q.r * .30f, .1f, q.col * (.75f * k), .18f + .05f * beat, Fx::SPARK, 0, 0, TAG};
          p.s1 = p.s0;
          fx.ps.push_back(p);
        }
      }
      if (d < 160) {
        b.X = mTrans(q.p + vec3{0, .035f, 0});
        b.st = S(q.col, M_GLOW, .5f, .55f + .25f * beat);
        const int N = d < 50 ? 32 : 16;
        float r0 = q.r, r1 = q.r + .09f + .02f * q.r;
        for (int i = 0; i < N; i++) {
          float a = TAU * i / N, c = TAU * (i + 1) / N;
          b.quad({cosf(c) * r0, 0, sinf(c) * r0}, {cosf(c) * r1, 0, sinf(c) * r1}, {cosf(a) * r1, 0, sinf(a) * r1}, {cosf(a) * r0, 0, sinf(a) * r0});
        }
      }
      if (q.arrow) {
        float s = std::max(.34f, d * .011f);
        b.X = mTrans(q.p + vec3{0, 2.6f + s * 2 + .16f * sinf(t * 3), 0}) * mYaw(t * 1.6f);
        b.st = S(q.col, M_GLOW, .5f, .75f);
        for (int i = 0; i < 4; i++) {
          float a = TAU * i / 4, c = TAU * (i + 1) / 4;
          vec3 A{cosf(a) * s, s * .5f, sinf(a) * s}, C{cosf(c) * s, s * .5f, sinf(c) * s};
          uint32_t n = b.vert({0, -s, 0}, norm(A + C), {0, 0});
          b.vert(A, norm(A + C), {0, 0});
          b.vert(C, norm(A + C), {0, 0});
          b.tri(n, n + 1, n + 2);
          uint32_t m = b.vert({0, s * .5f, 0}, {0, 1, 0}, {0, 0});
          b.vert(C, {0, 1, 0}, {0, 0});
          b.vert(A, {0, 1, 0}, {0, 0});
          b.tri(m, m + 1, m + 2);
        }
      }
    }
    b.X = mat4();
  }
};
static Beacons beacons;

// ---- painted signs of our own ----
static void paintFreeroamStunts();
static void syncOwnedTune(const Vehicle &c, unsigned hexCol, bool updateCol);
static int safehouseOwnedCount();
static const char *safehouseNextRideName();
static int safehouseSummonRide(vec3 nearPos, bool cycleNext);
static vec4 tSpraySign, tSurplus, tTapeLabel, tWanted, tLottSign, tMotors, tHospSign, tApothSign, tCopSign, tRedCross, tGreenCross;
static void paintPlaces() {
  tSpraySign = gAtlas.add(512, 112, [](Paint &p) {
    p.all(0x14233a);
    for (int i = 0; i < 9; i++) p.disc(i % 3 == 0 ? 0xe8467c : i % 3 == 1 ? 0x2fb8a6 : 0xf5b52a, 24 + i * 58.f, i & 1 ? 26 : 88, 20 + i % 4 * 5.f, -1, .55f);
    p.text("NO QUESTIONS", F_FUTURA, 60, 256, 68, 0xfdf6e0, 480, 0, 0x14233a, 9);
    p.text("AUTO PAINT  *  IN & OUT  *  CASH", F_HELV, 21, 256, 24, 0xf5b52a, 480, 0, 0x14233a, 6);
  });
  tSurplus = gAtlas.add(384, 96, [](Paint &p) {
    p.all(0x3d4a2c);
    p.frame(0xe8dfb8, 5, 3);
    p.text("SAL'S SURPLUS", F_IMPACT, 46, 192, 60, 0xe8dfb8, 350);
    p.text("FELL OFF AN ARMY", F_HELV, 19, 192, 22, 0xe0b84a, 350);
  });
  tTapeLabel = gAtlas.add(128, 48, [](Paint &p) {
    p.all(0xf6f1df);
    p.fill(0xe8467c, 0, 36, 128, 12);
    p.text("SK8 '02", F_MARK, 28, 64, 18, 0x1c2a6a, 118);
  });
  tWanted = gAtlas.add(256, 320, [](Paint &p) {
    p.all(0x2f4a3a);
    p.frame(0x9a7a4a, 7, 14);
    p.text("LORRAINE'S", F_MARK, 34, 128, 282, 0xf6f1df, 220);
    p.text("ADOPTION LIST", F_MARK, 26, 128, 250, 0xf5b52a, 220);
    static const char *l[] = {"a sporty one",          "a long one",      "a loud one",         "something with a siren",
                              "two wheels, big heart", "a van. any van.", "a bus (long story)", "a truck. with a hat."};
    for (int i = 0; i < 8; i++) p.text(l[i], F_MARK, 20, 34, 214 - i * 25.f, 0xe8e6da, 200, -1);
  });
  tMotors = gAtlas.add(192, 256, [](Paint &p) {
    p.all(0xf5c22a);
    p.frame(0x141414, 6, 7);
    p.text("MURRAY'S", F_IMPACT, 40, 96, 206, 0x141414, 164);
    p.text("MOTORS", F_IMPACT, 40, 96, 162, 0x141414, 164);
    p.fill(0xb3141b, 18, 142, 156, 6);
    p.text("ONE OWNER.", F_HELV, 19, 96, 112, 0x141414, 160);
    p.text("SEVERAL NAMES.", F_HELV, 19, 96, 88, 0x141414, 160);
    p.text("no refunds, no returns,", F_MARK, 15, 96, 50, 0xb3141b, 166);
    p.text("no eye contact", F_MARK, 15, 96, 30, 0xb3141b, 166);
  });
  tLottSign = gAtlas.add(320, 128, [](Paint &p) {
    p.all(0xf5c518);
    p.frame(0x141414, 6, 6);
    p.text("LOTT PARKING", F_IMPACT, 52, 160, 84, 0x141414, 296);
    p.text("WE PUT THE LOT IN LOTT", F_HELV, 18, 160, 34, 0xb3141b, 296);
  });
  tHospSign = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0xf7f3ea);
    p.fill(0xc62828, 0, 0, 512, 22);
    p.text("HOSPITAL", F_FUTURA, 52, 256, 58, 0xc62828, 460);
    p.text("EMERGENCY  *  24 HOURS", F_HELV, 16, 256, 11, 0xf7f3ea, 460);
  });
  tApothSign = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0x145238);
    p.frame(0xd8c694, 4, 3);
    p.text("APOTHECARY", F_FUTURA, 48, 256, 58, 0xf7f3ea, 460);
    p.text("PHARMACY  *  FIRST AID  *  OPEN LATE", F_HELV, 16, 256, 20, 0xd8c694, 460);
  });
  tCopSign = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0x162c54);
    p.frame(0xe8d070, 4, 3);
    p.text("POLICE PRECINCT", F_FUTURA, 46, 256, 56, 0xf6f6f2, 470);
    p.text("MIDTOWN PATROL  *  24 HRS", F_HELV, 16, 256, 20, 0xe8d070, 460);
  });
  tRedCross = gAtlas.add(128, 128, [](Paint &p) {
    p.all(0xf8f5ec);
    p.frame(0xc62828, 6, 4);
    p.fill(0xd93025, 48, 22, 32, 84);
    p.fill(0xd93025, 22, 48, 84, 32);
  });
  tGreenCross = gAtlas.add(128, 128, [](Paint &p) {
    p.all(0xf8f5ec);
    p.frame(0x16804a, 6, 4);
    p.fill(0x189c54, 48, 22, 32, 84);
    p.fill(0x189c54, 22, 48, 84, 32);
  });
  paintFreeroamStunts();
}

// ---- what lies about ----
enum PickKind { PU_TAPE, PU_FOOD, PU_ARMOR, PU_BAT, PU_PISTOL, PU_SMG, PU_LAUNCHER, PU_BRIBE, PU_CASH, PU_MEDKIT, PU_CHARGE, PU_N };
static const unsigned PICK_COL[PU_N] = {0xff5fa2, 0x5fe07a, 0x4aa8ff, 0xffa24a, 0xffa24a, 0xff6a3a, 0xeb8130, 0xffd84a, 0x7af08a, 0xf45a5a, 0xc86428};
struct Pick {
  int kind;
  vec3 p;
  long price;
};  // price 0: free, comes back after a while. p.y: highest ground
// ---- where everything is ----
// y is always the highest ground a thing may stand on: it is put down on whatever lies below that. `placescheck` walks to every one of these.
static const Pick PICKS[] = {
    {PU_FOOD, {30, 1, 40}, 0},
    {PU_ARMOR, {-291, 1, -62}, 0},
    {PU_BRIBE, {-43.4f, 1, 272.4f}, 0},
    {PU_BAT, {-62, 1, 7.6f}, 0},
    {PU_BRIBE, {-172, 1, 126}, 0},
    {PU_PISTOL, {-600, 10, -262}, 0},
    {PU_BRIBE, {-650, 10, -284}, 0},
    {PU_ARMOR, {-1212, 3, 580}, 0},
    {PU_SMG, {-1262, 3, 690}, 0},
    {PU_FOOD, {-1392, 41, -556}, 0},
    {PU_BRIBE, {-1700, 41, -800}, 0},
    {PU_BRIBE, {-1690, 41, 82}, 0},
    {PU_BAT, {-1588, 41, -330}, 0},
    {PU_ARMOR, {-1222, 3, -878}, 0},
    {PU_BRIBE, {-1293, 3, -1006}, 0},
    {PU_FOOD, {532, 1, -1040}, 0},
    {PU_PISTOL, {500, 2, -985}, 0},
    {PU_BRIBE, {556, 3, -1180}, 0},
    {PU_ARMOR, {319, 1, 655}, 0},
    {PU_BRIBE, {6, 1, 116}, 0},
    {PU_BRIBE, {-20, 1, -178}, 0},
    {PU_BRIBE, {978, 1, 392}, 0},
    {PU_BRIBE, {1861, 1, 30}, 0},
    {PU_FOOD, {1868, 1, 380}, 0},
    {PU_SMG, {1900, 1, -1000}, 0},
    {PU_BRIBE, {-870, 43, -748.6f}, 0},
    {PU_BRIBE, {440, 1, 200}, 0},
    // on the tables of the surplus stalls
    {PU_CHARGE, {-78.6f, 1, 39.8f}, 800},
    {PU_SMG, {-78.6f, 1, 40.4f}, 1500},
    {PU_BAT, {-78.6f, 1, 41.0f}, 40},
    {PU_LAUNCHER, {-78.6f, 1, 41.6f}, 3000},
    {PU_PISTOL, {-78.6f, 1, 42.2f}, 220},
    {PU_ARMOR, {-78.6f, 1, 42.8f}, 250},
    // free demolition satchels in Hell's Kitchen & Midtown
    {PU_CHARGE, {-62, 1, 10.5f}, 0},
    {PU_CHARGE, {30, 1, 44}, 0},
    // full-heal medkits at the 4 hospitals
    {PU_MEDKIT, {-76.6f, 1, -888}, 0},
    {PU_MEDKIT, {1836.6f, 1, 961}, 0},
    {PU_MEDKIT, {979.4f, 1, 345}, 0},
    {PU_MEDKIT, {-1545.2f, 41, -180}, 0},
    // full-heal medkits at the 3 neighborhood apothecaries
    {PU_MEDKIT, {76.6f, 1, 114}, 0},
    {PU_MEDKIT, {275.4f, 1, 722}, 0},
    {PU_MEDKIT, {1331.4f, 1, -570}, 0},
    // body armor vests beside the 4 police stations
    {PU_ARMOR, {172.0f, 1, -542.2f}, 0},
    {PU_ARMOR, {172.0f, 1, 901.8f}, 0},
    {PU_ARMOR, {1404.0f, 1, -314.2f}, 0},
    {PU_ARMOR, {-1725.2f, 41, -185.0f}, 0},
};
static const int PICK_N = sizeof PICKS / sizeof *PICKS;

struct Booth {
  const char *name;
  vec3 p;
  float yaw;
};  // yaw: the way its front looks
static const Booth SPRAY[] = {{"NO QUESTIONS AUTO PAINT", {-298.6f, CURB, -52}, 0},
                              {"NO QUESTIONS, SOUTH", {312, CURB, 649.5f}, PI / 2},
                              {"NO QUESTIONS, NEW JERSEY", {-1724.4f, NJ_Y, 177}, 0}};
static const int SPRAY_N = 3;
static const Booth APOTH[] = {{"HELL'S KITCHEN APOTHECARY", {75.0f, CURB, 114}, 0},
                              {"GARMENT DISTRICT PHARMACY", {277.0f, CURB, 722}, PI},
                              {"BEEKMAN APOTHECARY", {1333.0f, CURB, -570}, PI}};
static const int APOTH_N = 3;
static const Booth STALL[] = {{"SAL'S SURPLUS", {-78.6f, CURB, 41.6f}, 0}};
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

static const Booth WANTED{"ADOPTION LIST", {-1221, NJ_LOW, 604}, 0}, MOTORS{"MURRAY'S MOTORS", {-77, 1, 31.5f}, PI};

// Sixty-four tapes of the skate video Mina shot all summer, distributed across all 19 walkable regions
// (including car-lot aisles, drive-up roofs, under bridges, runways, islands, piers, parks & boardwalk).
static const vec3 TAPES[] = {
    // 0..7: Hell's Kitchen / West Midtown (rebalanced & repaired)
    {-17.0f,    0.20f,    25.0f},   // 0: The Block fountain court
    {4.5f,      0.20f,   247.9f},   // 1: West 43rd car lot aisle (repaired parked-car proximity)
    {-39.0f,    1.50f,    40.0f},   // 2: The Block deck
    {-177.4f,   0.20f,   131.4f},   // 3: West 45th car lot aisle (repaired wall clip)
    {6.0f,      0.20f,    90.0f},   // 4: Hell's Kitchen courtyard
    {-238.5f,   0.20f,   798.7f},   // 5: West 36th car lot aisle (repaired parked-car overlap)
    {-310.0f,   0.15f,  -760.0f},   // 6: Under 57th St Bridge viaduct (11th Ave)
    {-205.9f,   0.20f,  -659.5f},   // 7: West 55th car lot aisle (repaired parked-car overlap)
    // 8..16: Hudson Piers, Cruise Terminal Roof, Carrier Deck, Airfields & South Breakwater
    {-517.3f,   0.20f,    22.5f},   // 8: Hudson Pier gangway apron
    {-610.0f,   9.10f,  -273.5f},   // 9: Cruise Terminal Pier 50 roof aisle (repaired parked-car clip)
    {-650.0f,  15.10f,    50.0f},   // 10: USS Vigilance flight deck
    {-736.0f,   0.20f,   535.0f},   // 11: Hudson Municipal Airfield south runway blast pad
    {-531.8f,   0.20f,  -899.2f},   // 12: North Hudson Pier
    {-544.7f,   0.20f,  -130.2f},   // 13: Mid Hudson Pier
    {-599.7f,   0.20f,   633.6f},   // 14: Pier 38 Tow Pound west apron
    {-676.0f,   0.20f,   265.0f},   // 15: Hudson Municipal Airfield east apron (repaired wall clip)
    {-566.0f,   0.20f,  1058.0f},   // 16: South Breakwater pier
    // 17..24: West Midtown / South Manhattan / North Headland / UWS
    {-349.0f,   6.50f,   960.9f},   // 17: 34th St Gap ramp
    {-339.4f,   0.20f,  1083.4f},   // 18: South West 32nd car lot (relocated off 57th viaduct traffic lane)
    {-212.2f,   0.20f,  1236.7f},   // 19: South West 30th car lot
    {-63.0f,    0.20f,  1085.2f},   // 20: Hudson Freight / 32nd car lot
    {-231.0f,   0.20f, -1054.7f},   // 21: Upper West Side courtyard (clear of boards)
    {-289.2f,   0.20f,  -811.9f},   // 22: West 57th / 12th Ave car lot
    {134.9f,    0.20f,  -252.4f},   // 23: Theater District 50th car lot
    {203.5f,    0.20f,  -885.3f},   // 24: Columbus Circle 58th car lot
    // 25..31: Bus Terminal Roofs, Midtown Core & North Headland
    {200.0f,   13.60f,   500.0f},   // 25: Port Authority Bus Terminal south roof
    {184.0f,   12.40f,   424.0f},   // 26: Port Authority Bus Terminal north roof
    {211.5f,    3.60f,  1028.1f},   // 27: Main Post Office terrace
    {566.3f,    0.20f, -1652.5f},   // 28: North Headland 68th car lot
    {1090.8f,   0.20f, -1728.4f},   // 29: North Headland 69th car lot
    {401.0f,    0.20f,   141.0f},   // 30: Times Square south
    {355.8f,    0.20f,  -857.5f},   // 31: Central Park South west
    // 32..35: Central Park
    {398.8f,    5.40f,  -988.9f},   // 32: Central Park south-west ridge
    {524.0f,    5.80f, -1169.9f},   // 33: Central Park Terrace Leap
    {578.0f,    1.00f,  -962.0f},   // 34: Central Park south bowl
    {682.0f,    7.15f, -2200.0f},   // 35: Northwood Park carriage loop (repaired CP wall clip & covers Northwood)
    // 36..44: Midtown Core, Liberty Island & South Manhattan
    {550.4f,    0.20f,    41.7f},   // 36: Midtown 46th plaza
    {573.2f,    0.20f,   338.7f},   // 37: Bryant Park north edge
    {313.9f,    0.20f,   814.0f},   // 38: Midtown 36th car lot (repaired wall clip)
    {719.4f,    2.30f,  -193.2f},   // 39: Rink Side plaza
    {764.0f,    2.70f,   420.9f},   // 40: Library terrace
    {702.8f,    0.20f,  -491.9f},   // 41: Midtown 53rd plaza
    {821.0f,    1.60f,  -265.2f},   // 42: Fifth Ave 50th steps
    {980.3f,    3.40f,   792.8f},   // 43: Murray Hill terrace
    {1021.5f,   0.80f,  -650.9f},   // 44: Midtown East 56th plaza
    // 45..54: East Midtown, UES, North Headland, Battery & Liberty Island
    {272.0f,    0.25f,  2096.0f},   // 45: Liberty Island west lawn (repaired wall clip)
    {1132.5f,   0.20f,  -955.1f},   // 46: Park Ave 59th plaza (now clear of boards)
    {1160.0f,   6.50f,   300.0f},   // 47: Grand Central viaduct ledge
    {1303.4f,   4.40f,   276.4f},   // 48: Lexington 43rd terrace
    {1391.0f,   1.30f,  -492.7f},   // 49: Citicorp plaza
    {1431.7f,   1.20f,   491.7f},   // 50: East 40th court
    {1408.0f,   0.25f, -1620.0f},   // 51: Lexington House lawn, North Headland (repaired wall clip)
    {1836.3f,   0.20f, -1027.2f},   // 52: Upper East Side 60th court (now clear of boards)
    {616.0f,    0.20f,  1848.0f},   // 53: Battery Promenade center
    {1883.7f,   0.20f,   759.7f},   // 54: East River Station south
    // 55..59: New Jersey (Heights, Quarry, Palisade Airfield, Casino City, Waterfront)
    {-1802.3f, 51.90f,  -611.0f},   // 55: NJ Dead End Flyover ramp
    {-1697.8f, 26.20f,   550.4f},   // 56: NJ Quarry north floor
    {-1583.0f, 40.20f,  -345.0f},   // 57: Palisade Heights Firehouse plaza
    {-1650.0f, 40.20f, -1905.0f},   // 58: Casino City Royal Mariner plaza (repaired low-water NJ shore)
    {-1277.4f,  3.60f,   106.2f},   // 59: NJ Waterfront marina deck
    // 60..63: Appended indices (must sit on valid walkable ground > WATER_Y+1 for test-destruction)
    {-2094.0f, 41.20f,  -422.0f},   // 60: Foundry Banks DIY skatepark (NJ Industrial)
    {-1271.0f,  2.10f,   734.0f},   // 61: Portside DIY skate plaza (NJ Waterfront)
    {-2340.0f, 40.15f,  -130.0f},   // 62: Palisade Airfield south runway blast pad (repaired cliff drop)
    {-1401.0f, 40.40f, -1687.5f},   // 63: Casino City Hudson Vista overlook
};
static const int TAPE_N = sizeof TAPES / sizeof *TAPES;

// 20 hidden bonus reels across rooftops, jump apexes, under bridges, islands, tunnels & runways.
// Bit 0 preserves legacy save.txt `secret_tape` (tunnel check); bit 4 preserves casino_skate check.
struct SecretTape {
  vec3 p;
  bool snap;
  const char *sub;
  int reward;
};
static const SecretTape SECRET_TAPES[] = {
    {SECRET_TAPE_POS, true, "Sump Session '02 — hidden reel under the Hudson. $2,500", 2500},
    {{728.0f, 2.25f, 1854.5f}, false, "Battery Banks '02 — hidden reel over the South Point spine. $2,500", 2500},
    {{1268.4f, 1.90f, 1556.0f}, true, "South Banks '02 — lost B-roll from South Village. $2,500", 2500},
    {{1935.0f, 1.20f, 1068.0f}, true, "East River Cut '02 — bonus reel at Ginkgo Point. $2,500", 2500},
    {{-1832.5f, NJ_Y + CURB + 3.1f, -1699.5f}, false, "High Roller '02 — over the Casino City gap. $2,500", 2500},
    // Appended indices 5..19 (rooftops, jump apexes, under bridges, islands, runways & remote piers)
    {{184.0f, 16.20f, 450.0f}, false, "Skyline Gap '02 — mid-air over the 41st St Bus Terminal jump. $2,500", 2500},
    {{-676.0f, 15.10f, 46.0f}, true, "Flight Deck '02 — catapult bow of USS Vigilance. $2,500", 2500},
    {{-590.0f, 116.10f, -760.0f}, true, "Suspension Cut '02 — atop the 57th St Bridge East Tower. $2,500", 2500},
    {{1584.0f, 145.80f, 342.0f}, true, "Front Page '02 — high atop the Daily Globe roof. $2,500", 2500},
    {{-352.0f, 28.25f, 798.0f}, true, "Glass Span '02 — on the Convention Center roof. $2,500", 2500},
    {{176.0f, 30.25f, 1026.0f}, true, "Special Delivery '02 — atop the Main Post Office roof. $2,500", 2500},
    {{312.0f, 30.95f, 2106.0f}, true, "Harbor Crown '02 — high on the Liberty Island pedestal. $2,500", 2500},
    {{-2017.5f, 140.75f, -1822.5f}, true, "Penthouse Cut '02 — sky-high on the Imperial Casino roof. $2,500", 2500},
    {{-2405.0f, 50.55f, -380.0f}, true, "Airspace '02 — perched on the Palisade Airfield hangar roof. $2,500", 2500},
    {{-670.0f, -1.15f, 527.0f}, true, "Floatplane '02 — down on the Hudson Municipal seaplane dock. $2,500", 2500},
    {{-1205.0f, 2.25f, -1162.0f}, true, "Saltwater Session '02 — end of the Ocean City Music Pier. $2,500", 2500},
    {{1075.0f, 0.25f, -2280.0f}, true, "North Channel '02 — out at Anglers Landing. $2,500", 2500},
    {{-1790.0f, 40.25f, -622.0f}, true, "Underpass '02 — tucked beneath the NJ Dead End Flyover. $2,500", 2500},
    {{-762.0f, -17.10f, 995.0f}, true, "Valve Room '02 — hidden inside the Palisade Tunnel valve room. $2,500", 2500},
    {{-2378.0f, 40.25f, 748.0f}, true, "Scrapyard Cut '02 — buried deep in Meadow Scrap. $2,500", 2500},
};
static const int SECRET_TAPE_N = sizeof SECRET_TAPES / sizeof *SECRET_TAPES;

// Plywood ramps somebody left where the ground ends, all of one size: p on the ground under the middle, yaw the way up.
static const vec3 RAMP_SIZE{5.5f, 2.3f, 3};  // half length, height at the lip, half width
static const struct Plywood {
  vec3 p;
  float yaw;
} RAMPS[] = {{{-1277, 2, -984}, 0},      {{-1384, 40, -548}, 0}, {{1908, CURB, 380}, 0},  {{-694, CURB, 8}, PI},
             {{-1738, 40, 441}, PI / 2}, {{606, .9f, -1020}, 0}, {{-1263.6f, 2, 590}, 0}, {{-1182, 2, 694.4f}, PI / 2},
             {{-1156, NJ_LOW, 900}, 0},  {{-2076, NJ_Y + CURB, 300}, 0}};

// Unique jumps: take-off within r of p while heading along yaw; d: metres to fly. wet: coming down in the river counts.
struct Jump {
  const char *name;
  vec3 p;
  float r, yaw, d;
  bool wet;
  bool barge = false;
  float required() const { return d * .9f - .5f; }
};
static const Jump JUMPS[] = {
    {"34TH ST GAP", {-352, 9, 961}, 14, PI, 40, false},
    {"ROOF TO ROOF", {184, 14, 466}, 12, -PI / 2, 20, false},
    {"THE MAIL RUN", {241, 5, 1027.5f}, 14, 0, 14, false},
    {"UNFINISHED BUSINESS", {1153.4f, 10, 369}, 10, 1.905f, 14, false},
    {"TERRACE LEAP", {546, 6, -1174}, 13, -PI / 2, 15, false},
    {"WHALE ROCK", {513, 4, -958}, 9, 0, 12, false},
    {"CATAPULT", {-698, 20, 45}, 16, PI, 40, true},
    {"TERMINAL SPEED", {-690, 13, -273}, 10, PI, 22, true},
    {"DEAD END FLYOVER", {-1806, 54, -622}, 10, -PI / 2, 30, false},
    {"DUER DILIGENCE", {brink(-440) + .6f, NJ_Y + 3.4f, -440}, 10, 0, 45, true},
    {"EXPORT QUALITY", {-1182, 5, 700}, 8, PI / 2, 14, true},
    {"END OF THE ROAD", {-1271, 5, -984}, 8, 0, 14, true},
    {"LOOKOUT BELOW", {-1378, 43, -548}, 8, 0, 40, true},
    {"FORTY-SECOND AND OUT", {1913, 3, 380}, 9, 0, 14, true},
    {"SHORT PIER, LONG DRIVE", {-700, 3, 8}, 8, PI, 14, true},
    {"QUARRY LEAP", {-1738, 43, 447}, 8, PI / 2, 40, false},
    {"DUCK, DUCK, DEX", {612, 4, -1020}, 8, 0, 14, true},
    {"PICNIC TABLE", {-47, 1, .8f}, 3, 0, 4.5f, false},
    {"HEIGHTS FUNBOX", {-1510.5f, 42, 170.5f}, 3, 0, 5, false},
    {"EIGHT CARS, ONE DEX", {-1242, NJ_LOW + 3.2f, 628}, 6, 0, 19, false},
    // Appended indices 20..21 (preserves existing save.txt bit indices 0..19!)
    {"TANKER LAUNCH", {-1150, NJ_LOW + 3, 900}, 9, 0, 14, true},
    {"AIRPARK OVERPASS", {-2070, NJ_Y + 3, 300}, 9, 0, 16, false},
    // Save bits 22..24. Anchors are the high edges of the plywood ramps.
    {"HEAVY LIFT", {528, CURB + 3.15f, -1786}, 6, 0, 18, false},
    {"SPECIAL DELIVERY", {704, CURB + 2.5f, 1634}, 6, PI, 16, false},
    {"DRIVING RANGE", {-690, CURB + 2.6f, 781}, 6, PI, 14, false, true},
};
static const int JUMP_N = sizeof JUMPS / sizeof *JUMPS;

struct Places {
  GpuMesh mesh[PU_N], booth, door, stall, board, easel, ramp, hospPortal, apothPortal, copPortal;
  struct CopSlot {
    int i = -1;
    uint32_t gen = 0;
  };
  CopSlot copCar[Player::REFUGE_N];
  float back[PICK_N] = {};
  bool tape[TAPE_N] = {};
  uint64_t seenTapes = 0;
  int tapes = 0;
  bool secretTape[SECRET_TAPE_N] = {};
  uint64_t seenSecretTapes = 0;
  int secretTapes = 0;
  static constexpr float TAPE_DISCOVER_R = 75.f;
  static constexpr float TAPE_DISCOVER_DY = 22.f;
  static constexpr float SECRET_DISCOVER_R = 65.f;
  static constexpr float SECRET_DISCOVER_DY = 14.f;
  bool jump[JUMP_N] = {};
  int jumps = 0;
  float clock = 0;
  struct Coin {
    vec3 p, v;
    long amt;
    float t;
  };
  std::vector<Coin> coins;
  Rng r{1977};
  // the spray shop / street tuning bay at work, and the dip to black that hides what must not be seen
  int spray = -1;
  float sprayT = 0;
  uint32_t sprayed = 0;
  bool freebie = false;
  bool tuneOpen = false;
  int tuneBooth = -1, tuneSel = 0;
  std::string tuneMsg;
  float tuneMsgT = 0;
  float dipT = -1;
  std::function<void()> dipDo;
  long spent = 0, earned = 0;
  int hues = 0;
  // the jump he is in the middle of
  int fly = -1;
  float airT = 0, landT = -1;
  vec3 from, camAt;
  bool camOn = false;
  float flyD = 0;
  long fly0 = 0;
  bool wasUp = false;
  int flyVeh = -2, approach = -1, armed = -1;
  uint32_t flyGen = 0;
  float armT = 0, settleT = 0, bounceT = 0;
  vec3 previous, touchdown, rolled;
  long touchTick = 0;
  // breaking things for money
  float rageT = 0;
  int rage = 0;
  long rageSum = 0;

  static void solid(vec3 c, vec3 h, float yaw, bool ramp = false) {
    Kit k;
    if (ramp)
      k.solid(SOL_WEDGE, c, h, yaw, c.y - 1.5f, c.y, c.y + h.y, SF_WOOD);
    else
      k.solid(SOL_BOX, c, h, yaw, c.y - h.y, c.y + h.y, c.y + h.y, SF_CONCRETE);
    int i = W.sSol.take(1);
    if (W.sSol.top > (int)W.sol.size()) W.sol.resize(W.sSol.top);
    W.mark.resize(W.sol.size(), 0);
    W.sol[i] = k.sol[0];
    vec2 q = k.sol[0].reach();
    for (int b = World::cz(c.z - q.y - 1.3f); b <= World::cz(c.z + q.y + 1.3f); b++)
      for (int a = World::cx(c.x - q.x - 1.3f); a <= World::cx(c.x + q.x + 1.3f); a++) W.cell[b * World::GX + a].push_back(i);
  }

  void init() {
    for (auto &s : SPRAY) {
      quat q = qaxis({0, 1, 0}, -s.yaw);
      auto wall = [&](vec3 c, vec3 h) { solid(s.p + qrot(q, c), h, s.yaw); };
      wall({0, 1.7f, -2.75f}, {4.4f, 1.7f, .12f});
      wall({0, 1.7f, 2.75f}, {4.4f, 1.7f, .12f});
      wall({-4.4f, 1.7f, 0}, {.12f, 1.7f, 2.87f});
      wall({0, 3.5f, 0}, {4.6f, .10f, 3});
    }
    for (auto &s : STALL) solid(s.p + vec3{0, .45f, 0}, {1.5f, .45f, .4f}, s.yaw - PI / 2);
    solid(WANTED.p + vec3{0, 1.1f, 0}, {.08f, 1.1f, .9f}, WANTED.yaw);
    for (auto &q : RAMPS) solid(q.p, RAMP_SIZE, q.yaw, true);
    auto postSolids = [&](vec3 wall, float yaw, float reach, float hz) {
      quat q = qaxis({0, 1, 0}, -yaw);
      for (float s : {-1.f, 1.f}) solid(wall + qrot(q, {reach, 1.55f, s * hz}), {.12f, 1.55f, .12f}, yaw);
    };
    for (int i = 0; i < Player::REFUGE_N; i++) {
      const auto &h = Player::refuges(false)[i];
      if (h.portal) postSolids(h.wall, h.faceYaw, 2.25f, 2.55f);
      const auto &p = Player::refuges(true)[i];
      if (p.portal) postSolids(p.wall, p.faceYaw, 2.25f, 2.55f);
    }
    for (int i = 0; i < APOTH_N; i++) postSolids(APOTH[i].p, APOTH[i].yaw, 2.15f, 2.25f);
    makePicks();
    makeBooth();
    makeStall();
    makeRamp();
    makePortals();
  }
  void makePicks() {
    Mesh m;
    MB b(&m);
    auto done = [&](int k) {
      mesh[k].upload(m);
      m.clear();
      b.X = mat4();
    };
    b.st = S(0x17181c, M_PLAIN, .45f);
    b.roundBox({0, 0, 0}, {.19f, .105f, .026f}, .008f);
    b.st = S(0xffffff, M_SIGN, .6f, .1f, 1);
    b.quadUV({-.15f, .03f, .0275f}, {.15f, .03f, .0275f}, {.15f, .09f, .0275f}, {-.15f, .09f, .0275f}, tTapeLabel);
    b.quadUV({.15f, .03f, -.0275f}, {-.15f, .03f, -.0275f}, {-.15f, .09f, -.0275f}, {.15f, .09f, -.0275f}, tTapeLabel);
    for (float x : {-.075f, .075f})
      for (float z : {-1.f, 1.f}) {
        b.st = S(0xe9e6dd, M_PLAIN, .5f);
        b.cyl({x, -.03f, z * .022f}, {x, -.03f, z * .0285f}, .036f, .036f, 14);
        b.st = S(0x2a2c32, M_PLAIN, .5f);
        b.cyl({x, -.03f, z * .024f}, {x, -.03f, z * .030f}, .016f, .016f, 6);
      }
    done(PU_TAPE);
    b.st = S(0xd99a4e, M_PLAIN, .6f);
    for (float z : {-.04f, .04f}) {
      b.cyl({-.15f, 0, z}, {.15f, 0, z}, .05f, .05f, 12);
      b.ball({-.15f, 0, z}, {.05f, .05f, .05f}, 10, 6);
      b.ball({.15f, 0, z}, {.05f, .05f, .05f}, 10, 6);
    }
    b.st = S(0xa8402a, M_PLAIN, .35f);
    b.cyl({-.2f, .045f, 0}, {.2f, .045f, 0}, .036f, .036f, 12);
    b.ball({-.2f, .045f, 0}, {.036f, .036f, .036f}, 10, 6);
    b.ball({.2f, .045f, 0}, {.036f, .036f, .036f}, 10, 6);
    b.st = S(0xf5c21a, M_PLAIN, .4f);
    for (int i = 0; i < 9; i++) {
      float x = -.17f + i * .038f, z = i & 1 ? .018f : -.018f;
      b.cyl({x, .083f, z}, {x + .038f, .083f, -z}, .009f, .009f, 6);
    }
    done(PU_FOOD);
    b.st = S(0x1f3558, M_CLOTH, .9f);
    b.roundBox({0, 0, 0}, {.20f, .19f, .10f}, .05f);
    for (float x : {-.13f, .13f}) b.roundBox({x, .22f, 0}, {.05f, .07f, .09f}, .03f);
    b.st = S(0x2b4a78, M_CLOTH, .9f);
    for (float y : {-.10f, .02f})
      for (float z : {-1.f, 1.f}) b.roundBox({0, y, z * .10f}, {.16f, .045f, .015f}, .012f);
    b.st = S(0xe8e4d4, M_PLAIN, .5f);
    b.box({0, .12f, .104f}, {.07f, .022f, .004f});
    b.box({0, .12f, -.104f}, {.07f, .022f, .004f});
    done(PU_ARMOR);
    b.st = S(0xf5c22a, M_METAL, .28f, .12f, .8f);
    {
      vec3 c[10];
      for (int i = 0; i < 10; i++) {
        float a = PI / 2 + TAU * i / 10, q = i & 1 ? .10f : .23f;
        c[i] = {cosf(a) * q, sinf(a) * q, 0};
      }
      for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 10; i++) {
          vec3 A = c[i], B = c[(i + 1) % 10], O{0, 0, s * .06f};
          if (s < 0) std::swap(A, B);
          vec3 n = norm(cross(A - O, B - O));
          uint32_t k = b.vert(O, n, {0, 0});
          b.vert(A, n, {0, 0});
          b.vert(B, n, {0, 0});
          b.tri(k, k + 1, k + 2);
        }
    }
    done(PU_BRIBE);
    b.st = S(0x4f8a56, M_PLAIN, .7f);
    b.roundBox({0, 0, 0}, {.12f, .035f, .055f}, .006f);
    b.st = S(0x9cc79a, M_PLAIN, .7f);
    b.box({0, .0355f, 0}, {.10f, .002f, .040f});
    b.st = S(0xe8dcb0, M_PLAIN, .7f);
    b.box({0, 0, 0}, {.022f, .038f, .058f});
    done(PU_CASH);
    // first-aid medkit: white case with raised red cross on both faces and metallic carry handle
    b.st = S(0xf6f3ea, M_PLAIN, .35f);
    b.roundBox({0, 0, 0}, {.21f, .16f, .085f}, .024f);
    b.st = S(0xd93025, M_PAINT, .4f);
    for (float s : {-1.f, 1.f}) {
      b.box({0, 0, s * .088f}, {.036f, .105f, .008f});
      b.box({0, 0, s * .088f}, {.105f, .036f, .008f});
    }
    b.st = S(0xb8bcc2, M_METAL, .3f, 0, .7f);
    b.box({0, .185f, 0}, {.075f, .018f, .016f});
    for (float s : {-.065f, .065f}) b.box({s, .165f, 0}, {.012f, .025f, .016f});
    done(PU_MEDKIT);
  }
  void makePortals() {
    auto buildCanopy = [&](GpuMesh &dst, unsigned bodyCol, unsigned trimCol, unsigned frameCol, vec4 signUv, vec4 bladeUv, float reach, float hw,
                           bool globes) {
      Mesh m;
      MB b(&m);
      // flush vestibule framing against the building wall (local x = 0, projecting toward +x)
      b.st = S(frameCol, M_STONE, .75f);
      b.box({.08f, 1.55f, -hw - .18f}, {.10f, 1.55f, .22f});
      b.box({.08f, 1.55f, hw + .18f}, {.10f, 1.55f, .22f});
      b.box({.08f, 3.05f, 0}, {.12f, .22f, hw + .40f});
      // recessed double glass doors
      b.st = S(0x88b0c2, M_PLAIN, .08f);
      b.box({.04f, 1.40f, 0}, {.03f, 1.40f, 1.55f});
      b.st = S(0x282c32, M_METAL, .4f, 0, .6f);
      b.box({.06f, 1.40f, 0}, {.03f, 1.42f, .04f});
      b.box({.06f, 1.40f, -1.56f}, {.03f, 1.42f, .05f});
      b.box({.06f, 1.40f, 1.56f}, {.03f, 1.42f, .05f});
      // canopy box + front accent trim
      b.st = S(bodyCol, M_PAINT, .5f);
      b.box({reach * .5f, 3.48f, 0}, {reach * .5f, .38f, hw + .22f});
      b.st = S(trimCol, M_PAINT, .45f);
      b.box({reach * .5f + .03f, 3.16f, 0}, {reach * .5f + .03f, .08f, hw + .26f});
      // front fascia sign
      b.st = S(0xffffff, M_SIGN, .5f, .28f, 1);
      b.quadUV({reach + .03f, 3.18f, hw}, {reach + .03f, 3.18f, -hw}, {reach + .03f, 3.82f, -hw}, {reach + .03f, 3.82f, hw}, signUv);
      // canopy corner posts
      b.st = S(globes ? 0x262c32u : 0xd4d8dc, M_METAL, .4f, 0, .65f);
      for (float s : {-1.f, 1.f}) b.cyl({reach - .15f, 0, s * (hw - .08f)}, {reach - .15f, 3.12f, s * (hw - .08f)}, .085f, .085f, 8, false);
      // under-canopy ceiling light bar
      b.st = S(0xfff4dc, M_GLOW, .4f, .85f);
      b.box({reach * .55f, 3.09f, 0}, {.22f, .02f, 1.2f});
      if (globes) {
        // classic NYC twin glowing blue-green precinct globe lamps flanking the entrance
        for (float s : {-1.f, 1.f}) {
          float gz = s * (hw - .08f);
          b.st = S(0x22282e, M_METAL, .45f, 0, .6f);
          b.cyl({reach - .15f, 0, gz}, {reach - .15f, 2.45f, gz}, .14f, .10f, 10, false);
          b.st = S(0x4ee0ba, M_GLOW, .25f, .95f);
          b.ball({reach - .15f, 2.72f, gz}, {.22f, .24f, .22f}, 10, 8);
        }
      } else {
        // perpendicular glowing cross blade sign visible from down the avenue
        b.st = S(0x282c32, M_METAL, .45f);
        b.box({reach + .52f, 4.18f, 0}, {.52f, .52f, .05f});
        b.st = S(0xffffff, M_SIGN, .45f, .55f, 1);
        b.quadUV({reach + .06f, 3.72f, .055f}, {reach + .98f, 3.72f, .055f}, {reach + .98f, 4.64f, .055f}, {reach + .06f, 4.64f, .055f}, bladeUv);
        b.quadUV({reach + .98f, 3.72f, -.055f}, {reach + .06f, 3.72f, -.055f}, {reach + .06f, 4.64f, -.055f}, {reach + .98f, 4.64f, -.055f}, bladeUv);
      }
      dst.upload(m);
    };
    buildCanopy(hospPortal, 0xf2eee4, 0xc62828, 0xe4dfd2, tHospSign, tRedCross, 2.4f, 2.65f, false);
    buildCanopy(apothPortal, 0x145238, 0xd8c694, 0xdad4c2, tApothSign, tGreenCross, 2.3f, 2.35f, false);
    buildCanopy(copPortal, 0x162c54, 0xd4ccb8, 0xc8c2b4, tCopSign, tRedCross, 2.4f, 2.65f, true);
  }
  // Sheets of plywood on scaffold tubes; the skirt goes on into the ground, which is not level everywhere.
  void makeRamp() {
    Mesh m;
    MB b(&m);
    const float L = RAMP_SIZE.x, H = RAMP_SIZE.y, w = RAMP_SIZE.z;
    auto P = [&](float x, float z, float d = 0) { return vec3{x, H * (x + L) / (2 * L) + d, z}; };
    Rng q(47);
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 2; j++) {
        float x0 = -L + i * L * .5f, x1 = x0 + L * .5f - .02f, z0 = j ? .01f : -w, z1 = j ? w : -.01f;
        float k = q.r(.86f, 1.08f);
        b.st = S(rgb(0xc49a62) * k, M_PLY, .55f);
        b.quad(P(x0, z1, .012f), P(x1, z1, .012f), P(x1, z0, .012f), P(x0, z0, .012f));
      }
    b.st = S(0xf2ead6, M_PAINT, .6f);
    for (float x : {-2.2f, .1f, 2.4f})
      for (float s : {-1.f, 1.f}) {
        vec3 a = P(x + .9f, 0, .02f), c = P(x + 1.5f, 0, .02f), e = P(x, s * 1.5f, .02f), f = P(x + .6f, s * 1.5f, .02f);
        if (s > 0)
          b.quad(e, f, c, a);
        else
          b.quad(a, c, f, e);
      }
    b.st = S(0xe8501a, M_PAINT, .5f);
    b.quad(P(L - .35f, w, .022f), P(L, w, .022f), P(L, -w, .022f), P(L - .35f, -w, .022f));
    b.quad({L, 0, w}, {L, 0, -w}, {L, H, -w}, {L, H, w});
    b.st = S(0x7c5c38, M_WOOD, .8f);
    b.quad({L, -1.5f, w}, {L, -1.5f, -w}, {L, 0, -w}, {L, 0, w});
    for (float s : {-1.f, 1.f}) {
      vec3 a{-L, -1.5f, w * s}, c{L, -1.5f, w * s}, d = P(L, w * s), e = P(-L, w * s);
      if (s > 0)
        b.quad(a, c, d, e);
      else
        b.quad(c, a, e, d);
      for (float x : {-1.5f, 1.8f, 4.9f}) {
        b.st = S(0xb8bcc0, M_METAL, .35f, 0, .9f);
        b.cyl({x, -1.5f, (w + .08f) * s}, P(x, (w + .08f) * s, -.03f), .045f, .045f, 7, false);
      }
      b.cyl({-L + .4f, .06f, (w + .08f) * s}, {L, .3f, (w + .08f) * s}, .035f, .035f, 6, false);
      b.st = S(0x7c5c38, M_WOOD, .8f);
    }
    ramp.upload(m);
  }
  void makeBooth() {
    Mesh m;
    MB b(&m);
    Finish tin = S(0x8f9aa0, M_CORRUGATE, .6f, 0, .4f), teal = S(0x2f8f86, M_CORRUGATE, .55f), post = S(0xd8d2c0, M_PAINT, .6f),
           dark = S(0x2a2d32, M_METAL, .5f);
    for (float z : {-1.f, 1.f}) {
      b.st = teal;
      b.box({0, 1.75f, z * 2.75f}, {4.4f, 1.75f, .10f});
      b.st = post;
      b.box({4.42f, 1.75f, z * 2.75f}, {.14f, 1.78f, .20f});
      b.st = S(0xf5b52a, M_PAINT, .6f);
      b.box({4.60f, .45f, z * 2.72f}, {.10f, .45f, .10f});
    }
    b.st = teal;
    b.box({-4.4f, 1.75f, 0}, {.10f, 1.75f, 2.85f});
    b.st = tin;
    b.box({0, 3.52f, 0}, {4.65f, .08f, 3.05f});
    b.st = post;
    b.box({4.42f, 3.15f, 0}, {.14f, .30f, 2.9f});
    b.st = S(0x55585c, M_SIDEWALK, .95f);
    b.box({0, .01f, 0}, {4.4f, .012f, 2.7f}, 4);
    b.st = dark;
    b.box({4.36f, 4.10f, 0}, {.07f, .62f, 2.84f});
    b.st = S(0xffffff, M_SIGN, .55f, .30f, 1);
    b.quadUV({4.44f, 3.52f, 2.8f}, {4.44f, 3.52f, -2.8f}, {4.44f, 4.70f, -2.8f}, {4.44f, 4.70f, 2.8f}, tSpraySign);
    static const unsigned drip[] = {0xe8467c, 0xf5b52a, 0x2fb8a6, 0x4a68d8, 0xf0641a, 0x9ad84a};
    Rng q(5);
    for (int i = 0; i < 26; i++) {
      b.st = S(drip[i % 6], M_PAINT, .7f);
      float x = q.r(-4, 3.9f), y = q.r(.4f, 2.8f), s = q.r(.10f, .5f);
      int side = i % 3;
      if (side == 2) {
        float z = q.r(-2.4f, 2.4f);
        b.quad({-4.29f, y, z + s}, {-4.29f, y, z - s}, {-4.29f, y + s, z - s * .7f}, {-4.29f, y + s, z + s * .7f});
      } else {
        float z = side ? -2.64f : 2.64f, e = side ? 1.f : -1.f;
        b.quad({x - s * e, y, z}, {x + s * e, y, z}, {x + s * .7f * e, y + s * .8f, z}, {x - s * .7f * e, y + s * .8f, z});
      }
    }
    b.st = S(0xfff4d8, M_GLOW, .5f, .8f);
    for (float x : {-2.4f, 1.6f})
      for (float z : {-1.8f, 1.8f}) b.box({x, 3.40f, z}, {.7f, .03f, .07f});
    for (int i = 0; i < 8; i++) {
      b.st = S(drip[i % 6], M_METAL, .4f, 0, .3f);
      float x = -4.0f + i * .28f, z = i & 1 ? 2.45f : 2.28f;
      b.cyl({x, .02f, z}, {x, .32f, z}, .11f, .11f, 10);
    }
    booth.upload(m);
    m.clear();
    b.st = S(0xb8bcc0, M_CORRUGATE, .5f, 0, .3f);
    b.box({4.30f, 1.45f, 0}, {.03f, 1.45f, 2.62f});
    door.upload(m);
  }
  void makeStall() {
    Mesh m;
    MB b(&m);
    b.st = S(0x4a5a34, M_CLOTH, .95f);
    b.box({0, .86f, 0}, {1.5f, .03f, .42f});
    b.box({0, .5f, .43f}, {1.5f, .36f, .01f});
    b.st = S(0x6a6e74, M_METAL, .5f);
    for (float x : {-1.4f, 1.4f})
      for (float z : {-.36f, .36f}) b.cyl({x, 0, z}, {x, 2.5f, z}, .025f, .025f, 8);
    b.st = S(0x3d4a2c, M_CLOTH, .9f);
    b.quad({-1.7f, 2.42f, .8f}, {1.7f, 2.42f, .8f}, {1.7f, 2.72f, -.5f}, {-1.7f, 2.72f, -.5f});
    b.quad({-1.7f, 2.70f, -.5f}, {1.7f, 2.70f, -.5f}, {1.7f, 2.40f, .8f}, {-1.7f, 2.40f, .8f});
    b.st = S(0xffffff, M_SIGN, .6f, .12f, 1);
    b.quadUV({-1.3f, 1.98f, .42f}, {1.3f, 1.98f, .42f}, {1.3f, 2.44f, .42f}, {-1.3f, 2.44f, .42f}, tSurplus);
    b.quadUV({1.3f, 1.98f, .40f}, {-1.3f, 1.98f, .40f}, {-1.3f, 2.44f, .40f}, {1.3f, 2.44f, .40f}, tSurplus);
    b.st = S(0x5a4a2c, M_WOOD, .9f);
    for (int i = 0; i < 3; i++) b.box({-1.0f + i * .9f, .25f, -.75f}, {.36f, .25f, .24f});
    stall.upload(m);
    m.clear();
    b.st = S(0x6a4a2c, M_WOOD, .85f);
    for (float z : {-.92f, .92f}) b.box({0, 1.15f, z}, {.05f, 1.15f, .05f});
    b.box({-.03f, 1.55f, 0}, {.03f, .82f, .88f});
    b.st = S(0xffffff, M_SIGN, .8f, .10f, 1);
    b.quadUV({.005f, .76f, .82f}, {.005f, .76f, -.82f}, {.005f, 2.34f, -.82f}, {.005f, 2.34f, .82f}, tWanted);
    board.upload(m);
    m.clear();
    for (float s : {-1.f, 1.f}) {
      b.X = mYaw(s < 0 ? PI : 0) * mTrans({.26f, 0, 0}) * mQuat(qaxis({0, 0, 1}, .22f));
      b.st = S(0x5a4632, M_WOOD, .85f);
      b.box({-.012f, .58f, 0}, {.012f, .60f, .43f});
      b.st = S(0xffffff, M_SIGN, .7f, .06f, 1);
      b.quadUV({.003f, .10f, .40f}, {.003f, .10f, -.40f}, {.003f, 1.15f, -.40f}, {.003f, 1.15f, .40f}, tMotors);
    }
    b.X = mat4();
    easel.upload(m);  // a sandwich board on the sidewalk
  }

  // ---- money, and what it says about it ----
  void pay(long d, const char *why = nullptr) {
    hero.cash += d;
    earned += d;
    gEvents.push(EV_CASH, hero.p, (float)d, -1, 0);
    snd.play(SX_CASH, .7f);
    if (why) gDash.say("$" + commas(d), why, 0x7af08a, 2.4f);
  }
  bool spend(long d) {
    if (hero.cash < d) {
      gDash.hint(fmt("That is $%s. You have $%s.", commas(d).c_str(), commas(hero.cash).c_str()), 2.5f);
      snd.play(SX_CLICK, .6f, 0, .7f);
      return false;
    }
    hero.cash -= d;
    spent += d;
    snd.play(SX_CASH, .6f);
    return true;
  }
  void dip(std::function<void()> f) {
    if (dipT < 0) {
      dipT = 0;
      dipDo = std::move(f);
    }
  }
  float dark() const { return dipT < 0 ? 0 : dipT < .5f ? smooth(0, .4f, dipT) : 1 - smooth(.55f, 1.05f, dipT); }
  bool busy() const { return spray >= 0 || tuneOpen || homeTour() || (dipT >= 0 && dipT < .6f); }  // nobody drives just now

  void closeTune() {
    if (!tuneOpen) return;
    tuneOpen = false;
    tuneBooth = -1;
    if (hero.veh >= 0 && cars.v[hero.veh].on) sprayed = cars.v[hero.veh].gen;
  }

  static constexpr int TUNE_ITEM_N = 6;
  static const int *customRimCycle(int &count) {
    static const int rims[] = {-1, WS_FIVE, WS_MULTI, WS_MUSCLE, WS_AERO, WS_EXOTIC, WS_SIX, WS_LIMO, WS_POLICE, WS_COVER};
    count = (int)(sizeof(rims) / sizeof(*rims));
    return rims;
  }
  bool tuneBuy(int idx) {
    if (!tuneOpen || hero.veh < 0 || !cars.v[hero.veh].on) return false;
    Vehicle &c = cars.v[hero.veh];
    if (idx == TUNE_ITEM_N) {
      snd.play(SX_CLICK, .5f, 0, .85f);
      closeTune();
      return true;
    }
    if (idx == 0) {
      // 1. Respray & Repair ($100)
      const long price = std::min(100L, hero.cash);
      if (price < 100 && hero.cash < 100)
        gDash.talk("NO QUESTIONS", price > 0 ? "A hundred bucks. You have that much? Fine. I'll take that much." : "No money? No questions.");
      if (price > 0) spend(price);
      spray = tuneBooth >= 0 ? tuneBooth : 0;
      sprayT = 0;
      tuneOpen = false;
      tuneBooth = -1;
      snd.play(SX_SHUTTER, .6f);
      return true;
    }
    if (idx >= 1 && idx <= 4) {
      static const uint8_t bits[4] = {MOD_TURBO, MOD_TIRES, MOD_RAM, MOD_SUSP};
      static const long prices[4] = {3500, 2000, 3000, 1800};
      static const char *names[4] = {"TURBO & ECU TUNE", "SPORT TIRES", "REINFORCED RAM BUMPER", "SPORT SUSPENSION"};
      const uint8_t bit = bits[idx - 1];
      const long cost = prices[idx - 1];
      const bool owned = (c.boughtMods & bit) != 0;
      if (owned) {
        c.modBits ^= bit;
        syncOwnedTune(c, 0, false);
        snd.play(SX_CLICK, .6f, 0, (c.modBits & bit) ? 1.25f : .85f);
        tuneMsg = std::string(names[idx - 1]) + ((c.modBits & bit) ? " ENABLED" : " DISABLED");
        tuneMsgT = 2.4f;
        return true;
      }
      if (!spend(cost)) {
        tuneMsg = fmt("NEED $%s FOR %s", commas(cost).c_str(), names[idx - 1]);
        tuneMsgT = 2.4f;
        return false;
      }
      c.modBits |= bit;
      c.boughtMods |= bit;
      syncOwnedTune(c, 0, false);
      snd.play(SX_BELL, .6f, 0, 1.15f);
      tuneMsg = std::string(names[idx - 1]) + " INSTALLED!";
      tuneMsgT = 2.8f;
      return true;
    }
    if (idx == 5) {
      if (c.s().cls != VC_CAR) {
        tuneMsg = "CUSTOM RIMS ARE FOR FOUR-WHEELERS";
        tuneMsgT = 2.2f;
        snd.play(SX_CLICK, .5f, 0, .7f);
        return false;
      }
      int nRims = 0;
      const int *rims = customRimCycle(nRims);
      int curPos = 0;
      for (int i = 0; i < nRims; i++)
        if (rims[i] == (int)c.wheelStyle) {
          curPos = i;
          break;
        }
      int nextStyle = rims[(curPos + 1) % nRims];
      const long cost = nextStyle < 0 ? 0L : 800L;
      if (cost > 0 && !spend(cost)) {
        tuneMsg = "NEED $800 FOR CUSTOM RIMS";
        tuneMsgT = 2.4f;
        return false;
      }
      c.wheelStyle = (int8_t)nextStyle;
      syncOwnedTune(c, 0, false);
      snd.play(SX_BELL, .55f, 0, 1.22f);
      tuneMsg = std::string("RIMS: ") + wheelStyleName(nextStyle);
      tuneMsgT = 2.6f;
      return true;
    }
    return false;
  }

  static void mend(Vehicle &c) {
    c.health = 1;
    c.burn = c.fireT = c.crushT = 0;
    c.broken = c.loose = 0;
    c.dent = -1;
    c.soft = false;
    c.hitT = 9;
    c.lights &= ~VL_FIRE;
    memset(c.d, 0, sizeof c.d);
    memset(c.dv, 0, sizeof c.dv);
    memset(c.set, 0, sizeof c.set);
    memset(c.toe, 0, sizeof c.toe);
  }
  void sprayStep(float dt) {
    static const struct {
      const char *n;
      unsigned c;
    } hue[] = {{"SALMON REGRET", 0xf08a80}, {"MUSTARD ALIBI", 0xd8a21a},    {"MINT CONDITION", 0x7ad8b0}, {"PLAUSIBLE BLUE", 0x3a6ad0},
               {"GETAWAY GRAY", 0x8a9096},  {"PURPLE TESTIMONY", 0x7a4ab8}, {"HEARING ORANGE", 0xe8641a}, {"BACHELOR BEIGE", 0xc8b48a},
               {"ROOT BEER", 0x5a2e1c},     {"LAWYER GREEN", 0x1f6a48}};
    if (tuneMsgT > 0) tuneMsgT = std::max(0.f, tuneMsgT - dt);
    if (tuneOpen) {
      if (hero.veh < 0 || !cars.v[hero.veh].on || cars.v[hero.veh].wrecked || hero.dead || hero.busted) {
        closeTune();
      } else {
        cars.v[hero.veh].v *= .85f;
        cars.v[hero.veh].w *= .85f;
      }
      return;
    }
    if (spray < 0) {
      for (int i = 0; i < SPRAY_N; i++) {
        const Booth &s = SPRAY[i];
        if (len2(flat(s.p - hero.p)) > 900) continue;
        vec3 l = qrot(qaxis({0, 1, 0}, s.yaw), hero.p - s.p);
        if (len(flat(s.p - hero.p)) > 9) sprayed = 0;
        if (hero.veh < 0) {
          if (fabsf(l.x) < 5.5f && fabsf(l.z) < 3) gDash.hint("Drive in for Respray ($100) & Street Tuning — No Questions.", .2f);
          continue;
        }
        Vehicle &c = cars.v[hero.veh];
        bool in = l.x < 3.0f && l.x > -4.2f && fabsf(l.z) < 2.5f && fabsf(l.y) < 2;
        if (!in || c.s().cls == VC_BICYCLE || c.wrecked) {
          if (in && c.s().cls == VC_BICYCLE) gDash.hint("\"We don't do bicycles. Buy it some stickers.\"", .2f);
          continue;
        }
        if (c.s().half.x > 3) {
          gDash.hint("\"That does not fit in here, pal. Something smaller.\"", .2f);
          continue;
        }
        if (freebie) {
          if (len(c.v) > 1.2f) {
            c.v *= .985f;
            continue;
          }
          spray = i;
          sprayT = 0;
          snd.play(SX_SHUTTER, .6f);
          return;
        }
        if (sprayed == c.gen) {
          gDash.hint("E: Open No Questions Tuning Bay", .2f);
          if (gKeys.act) {
            gKeys.act = false;
            tuneOpen = true;
            tuneBooth = i;
            tuneSel = 0;
            tuneMsg.clear();
            tuneMsgT = 0;
            snd.play(SX_CLICK, .6f, 0, 1.15f);
          }
          continue;
        }
        if (len(c.v) > 1.8f && !gKeys.act) {
          c.v *= .98f;
          continue;
        }
        gKeys.act = false;
        tuneOpen = true;
        tuneBooth = i;
        tuneSel = 0;
        tuneMsg.clear();
        tuneMsgT = 0;
        snd.play(SX_CLICK, .6f, 0, 1.15f);
      }
      return;
    }
    Vehicle &c = cars.v[std::max(0, hero.veh)];
    const Booth &s = SPRAY[spray];
    vec3 f = yawDir(s.yaw);
    float t0 = sprayT;
    sprayT += dt;
    if (hero.veh >= 0) c.v *= .9f;
    if (t0 < .8f && sprayT >= .8f) {
      snd.play(SX_SPRAY, .55f);
      snd.play(SX_BLOWER, .30f);
    }
    if (t0 < 2.55f && sprayT >= 2.55f) snd.play(SX_SHUTTER, .55f, 0, 1.12f);
    if (sprayT > .8f && sprayT < 2.6f && fmodf(sprayT, .24f) < dt) {
      fx.burst(s.p + f * 4.7f + vec3{0, r.r(.1f, .5f), r.r(-1.8f, 1.8f)}, f * .8f, 2, .6f, rgb(hue[(hues + 1) % 10].c) * .8f, .30f, .5f, Fx::VAPOUR, -.2f,
               1.6f);
    }
    if (t0 < 1.5f && sprayT >= 1.5f && hero.veh >= 0) {
      hues = (hues + 1) % 10;
      if (freebie) hues = 0;
      mend(c);
      c.col = rgb(hue[hues].c);
      syncOwnedTune(c, hue[hues].c, true);
      c.p = s.p + f * -.2f;
      c.p.y = W.ground(c.p.x, c.p.z, c.p.y + .5f).y;
      c.q = qaxis({0, 1, 0}, -s.yaw);
      c.v = c.w = {0, 0, 0};
      c.stolen = false;
      hero.heat = 0;
      mcam.yaw = s.yaw;
    }
    if (sprayT > 3.1f) {
      gDash.say(hue[hues].n, "New paint. New plates. Nobody saw anything.", hue[hues].c, 3);
      snd.play(SX_BELL, .5f);
      sprayed = c.gen;
      spray = -1;
      freebie = false;
    }
  }
  float shutter() const { return spray < 0 ? 0 : smooth(0, .7f, sprayT) - smooth(2.6f, 3.1f, sprayT); }

  // ---- everything that is walked into ----
  void take(int kind) {
    switch (kind) {
      case PU_FOOD:
        hero.hp = std::min(1.f, hero.hp + .4f);
        snd.play(SX_CATCH, .6f, 0, 1.3f);
        break;
      case PU_MEDKIT:
        hero.hp = 1.f;
        snd.play(SX_CATCH, .7f, 0, 1.4f);
        gDash.hint("Medkit: full health", 2.0f);
        break;
      case PU_ARMOR:
        hero.armor = 1;
        snd.play(SX_RELOAD, .6f, 0, .8f);
        break;
      case PU_BRIBE:
        hero.heat = std::max(0.f, ceilf(hero.heat - .01f) - 1);
        snd.play(SX_STAR, .7f, 0, .8f);
        gDash.say("LOOK, SQUIRREL!", "One star forgets you", 0xffd84a, 2);
        break;
      default:
        break;
    }
    int w = kind >= PU_BAT && kind <= PU_LAUNCHER ? kind - PU_BAT + WP_BAT : kind == PU_CHARGE ? WP_CHARGE : 0;
    if (w) {
      if (!hero.has[w]) hero.weapon = w;
      hero.has[w] = true;
      hero.ammo[w] = std::min(MAX_AMMO, hero.ammo[w] + (w == WP_BAT ? 1 : w == WP_PISTOL ? 34 : w == WP_LAUNCHER ? 5 : w == WP_CHARGE ? 4 : 90));
      snd.play(SX_RELOAD, .7f);
    }
  }
  static const char *label(int kind) {
    static const char *n[] = {"Tape", "Hot dog", "Vest", "Bat", "Pistol", "Submachine gun", "Rocket launcher", "Bribe", "Cash", "Medkit", "Satchel charge"};
    return n[kind];
  }
  bool full(int kind) const {
    return kind == PU_FOOD || kind == PU_MEDKIT ? hero.hp > .99f : kind == PU_ARMOR ? hero.armor > .99f : kind == PU_BRIBE ? hero.heat <= 0 : false;
  }
  static constexpr float HOME_TOUR_DUR = 6.2f;
  uint64_t deeds = 0;
  int lastHome = 0, offer = -1, menuHome = -1, tourHome = -1;
  float offerUntil = 0, tourT = 0, tourBack = 1.f;
  bool ownsHome(int i) const { return i == 0 || (deeds >> i & 1); }
  bool homeTour() const { return tourHome >= 0 && tourHome < HOME_N; }
  void startHomeTour(int i) {
    if (i < 0 || i >= HOME_N) return;
    tourHome = i;
    tourT = 0;
  }

  void homeTourView(int i, float t, View &v) const {
    const auto &h = HOMES[i];
    const vec3 base = onLand(h.p);
    const vec3 fwd = yawDir(h.yaw);
    const vec3 rt = rightOf(fwd);
    const float u = sat(t / HOME_TOUR_DUR);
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
    v.fade = sat(t / .35f) * sat((HOME_TOUR_DUR - t) / .35f);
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
    if (!ownsHome(i)) {
      if (hero.cash < h.price) {
        offer = -1;
        gDash.hint(h.listing + "  (short $" + commas(h.price - hero.cash) + ")", .2f);
        return;
      }
      if (act && offer == i && clock < offerUntil) {
        offer = -1;
        if (spend(h.price)) {
          deeds |= 1ull << i;
          lastHome = i;
          startHomeTour(i);
        }
        return;
      }
      if (act) {
        offer = i;
        offerUntil = clock + 5;
      }
      gDash.hint((offer == i && clock < offerUntil ? "E: confirm purchase  " : "E: buy  ") + h.listing, .2f);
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
    dip([this, i] {
      lastHome = i;
      gEnv.hour = fmodf(gEnv.hour + 6, 24.f);
      hero.hp = 1;
      gDash.say(fmt("%d:%02d", (int)gEnv.hour % 12 ? (int)gEnv.hour % 12 : 12, (int)(fmodf(gEnv.hour, 1) * 60)) + (gEnv.hour < 12 ? " AM" : " PM"),
                "You slept. The city did not.", HOME_GREEN, 3);
    });
  }

  void homesStep(bool up) {
    int at = -1;
    for (int i = 0; i < HOME_N; ++i) {
      const auto &h = HOMES[i];
      bool nearby = len2(flat(h.p - hero.p)) < 90 * 90;
      vec3 p = nearby ? onLand(h.p) : h.p;
      if (nearby && up && hero.veh < 0 && spray < 0 && dipT < 0 && !homeTour() && near2(p, hero.p, 1.5f)) {
        at = i;
        useHome(i);
      }
      bool owned = ownsHome(i);
      unsigned col = owned ? HOME_GREEN : SALE_GOLD;
      gDash.blip(h.p, col, owned ? BI_HOME : BI_FOR_SALE, false, owned ? h.name : h.listing.c_str());
      if (nearby && !homeTour()) beacons.add(p, .7f, col, false);
    }
    if (offer != at) offer = -1;
  }

  void step(float dt) {
    clock += dt;
    if (homeTour()) {
      tourT += dt;
      const bool skip = tourT > .55f && (gKeys.ok || gKeys.act);
      gKeys.ok = gKeys.act = false;
      if (skip) tourT = std::max(tourT, HOME_TOUR_DUR - .32f);
      if (hero.dead || hero.busted || tourT >= HOME_TOUR_DUR) {
        tourHome = -1;
        tourT = 0;
        tourBack = 0;
      }
    } else if (tourBack < 1.f) {
      tourBack = std::min(1.f, tourBack + dt);
    }
    if (dipT >= 0) {
      float a = dipT;
      dipT += dt;
      if (a < .45f && dipT >= .45f && dipDo) {
        auto f = std::move(dipDo);
        dipDo = nullptr;
        f();
      }
      if (dipT > 1.1f) dipT = -1;
    }
    sprayStep(dt);
    const bool up = !hero.dead && !hero.busted && hero.mode != PM_RAGDOLL;
    const float reach = hero.riding() ? 2.6f : 1.5f;
    int buy = -1;
    for (int i = 0; i < PICK_N; i++)
      if (PICKS[i].price && near2(onLand(PICKS[i].p), hero.p, reach, 2.4f) && (buy < 0 || len2(PICKS[i].p - hero.p) < len2(PICKS[buy].p - hero.p)))
        buy = i;  // of the goods on a table only the nearest is offered
    for (int i = 0; i < PICK_N; i++) {
      back[i] = std::max(0.f, back[i] - dt);
      const Pick &q = PICKS[i];
      if (back[i] > 0 || len2(flat(q.p - hero.p)) > 60 * 60) continue;
      if (!q.price && (q.kind != PU_BRIBE || hero.heat > 0))
        gDash.blip(q.p, PICK_COL[q.kind], (q.kind >= PU_BAT && q.kind <= PU_LAUNCHER) || q.kind == PU_CHARGE ? BI_GUN : BI_DOT);
      if (!up || !near2(onLand(q.p), hero.p, reach, 2.4f)) continue;
      if (q.price) {
        if (i == buy && (gDash.tipT <= 0 || gDash.tip.compare(0, 7, "That is")))
          gDash.hint(full(q.kind) ? std::string(label(q.kind)) + (q.kind == PU_FOOD ? ": you are not hungry" : ": you are wearing one")
                                  : fmt("E: %s, $%ld", label(q.kind), q.price),
                     .2f);
        if (i == buy && gKeys.act && !full(q.kind) && spend(q.price)) {
          gKeys.act = false;
          take(q.kind);
          back[i] = 4;
        }
      } else if (!full(q.kind)) {
        take(q.kind);
        back[i] = q.kind == PU_MEDKIT ? 60 : q.kind == PU_BRIBE ? 180 : 120;
      }
    }
    for (int i = 0; i < SECRET_TAPE_N; i++) {
      if (secretTape[i]) continue;
      const vec3 raw = SECRET_TAPES[i].p;
      const float d2 = len2(flat(raw - hero.p));
      const bool near45 = d2 < 45.f * 45.f;
      vec3 p = (near45 && SECRET_TAPES[i].snap) ? onLand(raw) : raw;
      const bool sameLayer = (raw.y < -6.f) == (hero.p.y < -6.f);
      if (sameLayer && d2 <= SECRET_DISCOVER_R * SECRET_DISCOVER_R && fabsf(raw.y - hero.p.y) <= SECRET_DISCOVER_DY)
        seenSecretTapes |= (1ull << i);
      if (seenSecretTapes >> i & 1ull) gDash.blip(p, 0xffd24a, BI_SECRET_TAPE, false, "SECRET TAPE");
      if (near45 && up && near2(p, hero.p, reach + .25f, 2.6f)) {
        secretTape[i] = true;
        seenSecretTapes |= (1ull << i);
        secretTapes++;
        pay(SECRET_TAPES[i].reward, "Secret tape");
        snd.play(SX_TAPE, .85f, 0, 1.38f);
        gDash.say("SECRET TAPE FOUND!", SECRET_TAPES[i].sub, 0xffd24a, 4.5f);
      }
    }
    for (int i = 0; i < TAPE_N; i++) {
      if (tape[i]) continue;
      const vec3 raw = TAPES[i];
      const float d2 = len2(flat(raw - hero.p));
      const bool near45 = d2 < 45.f * 45.f;
      vec3 p = near45 ? onLand(raw) : raw;
      const bool sameLayer = (raw.y < -6.f) == (hero.p.y < -6.f);
      if (sameLayer && d2 <= TAPE_DISCOVER_R * TAPE_DISCOVER_R && fabsf(raw.y - hero.p.y) <= TAPE_DISCOVER_DY)
        seenTapes |= (1ull << i);
      if (seenTapes >> i & 1ull) gDash.blip(p, PICK_COL[PU_TAPE], BI_TAPE, false, "LOST TAPE");
      if (near45 && up && near2(p, hero.p, reach + .2f, 2.6f)) {
        tape[i] = true;
        seenTapes |= (1ull << i);
        tapes++;
        pay(50 + 5 * tapes);
        snd.play(SX_TAPE, .7f, 0, 1.3f);
        gDash.say(fmt("TAPE %d OF %d", tapes, TAPE_N),
                  tapes == TAPE_N ? "That is the whole video. Mina is crying. In a good way."
                  : tapes == 1    ? "Somebody lost the summer's skate video. All sixty-four reels of it."
                                  : "",
                  0xff5fa2, 3);
        if (tapes % 10 == 0) pay(1000 * (tapes / 10), "Ten more tapes back");
        if (tapes == TAPE_N) pay(20000, "The world premiere");
      }
    }
    for (size_t i = 0; i < coins.size();) {
      Coin &c = coins[i];
      c.t += dt;
      c.v.y -= 9.8f * dt;
      c.p += c.v * dt;
      float g = W.ground(c.p.x, c.p.z, c.p.y + .4f).y + .12f;
      if (c.p.y < g) {
        c.p.y = g;
        c.v = {c.v.x * .4f, c.v.y < -1.5f ? -c.v.y * .35f : 0, c.v.z * .4f};
      }
      bool got = up && c.t > .35f && near2(c.p, hero.p, reach + .3f, 2);
      if (got) {
        hero.cash += c.amt;
        earned += c.amt;
        snd.play(SX_CASH, .35f, 0, 1.4f);
      }
      if (got || c.t > 45) {
        coins[i] = coins.back();
        coins.pop_back();
      } else
        i++;
    }
    for (int i = 0; i < SPRAY_N; i++) gDash.blip(SPRAY[i].p, 0x4aa8ff, BI_SPRAY, false, SPRAY[i].name);
    for (int i = 0; i < APOTH_N; i++) gDash.blip(APOTH[i].p, 0xf7f0de, BI_PHARMACY, false, APOTH[i].name);
    for (auto &s : STALL) gDash.blip(s.p, 0xffa24a, BI_GUN, false, s.name);
    for (int i = 0; i < JUMP_N; i++) gDash.blip(JUMPS[i].p, 0xffc531, BI_STUNT, false, JUMPS[i].name, jump[i]);
    // parked police cruiser outside each precinct when nearby and clear
    auto tileLoaded = [](vec3 p) {
      for (auto &tl : W.tile)
        if (tl->state == Tile::LIVE && tl->dist(p) <= 0) return true;
      return false;
    };
    for (int i = 0; i < Player::REFUGE_N; i++) {
      const auto &pr = Player::refuges(true)[i];
      float D = len(flat(pr.cruiser - hero.p));
      Vehicle *c = copCar[i].i >= 0 && cars.v[copCar[i].i].on && cars.v[copCar[i].i].gen == copCar[i].gen ? &cars.v[copCar[i].i] : nullptr;
      if (copCar[i].i >= 0 && (!c || c->driver >= 0 || len(flat(c->p - pr.cruiser)) > 6.f)) {
        if (D > 140) copCar[i] = CopSlot();
      } else if (copCar[i].i < 0 && D < 120 && hero.heat < 1.f && tileLoaded(pr.cruiser)) {
        bool clear = true;
        for (auto &v : cars.v)
          if (v.on && len(flat(v.p - pr.cruiser)) < 5.5f) {
            clear = false;
            break;
          }
        if (clear) {
          int id = cars.spawn(VK_POLICE, onLand(pr.cruiser + vec3{0, .5f, 0}), pr.cruiserYaw, VM_PARKED);
          if (id >= 0) copCar[i] = {id, cars.v[id].gen};
        }
      }
    }
    homesStep(up);
    if (up && hero.veh < 0 && (hero.hp < .99f || len(flat(hero.v)) < 1)) {
      int near_ = -1;
      for (auto &tl : W.tile)
        if (tl->state == Tile::LIVE && tl->dist(hero.p) < 3)
          for (int i = 0; i < tl->nprop; i++) {
            const Prop &q = W.props[tl->prop0 + i];
            if ((q.kind == PR_HOTDOG || q.kind == PR_CART) && !q.broken && near2(q.p, hero.p, 2.3f, 1.5f)) near_ = i;
          }
      if (near_ >= 0) {
        gDash.hint(full(PU_FOOD) ? "Hot dog: you are not hungry" : "E: hot dog, $3. Breakfast, lunch, first aid.", .2f);
        if (gKeys.act && !full(PU_FOOD) && spend(3)) {
          gKeys.act = false;
          take(PU_FOOD);
        }
      }
    }
    breakage(dt);
    flying(dt);
  }
  // Parking meters and pay phones are full of quarters. Breaking a lot in a short time is an art form.
  void breakage(float dt) {
    rageT = std::max(0.f, rageT - dt);
    if (rageT <= 0 && rage) {
      if (rageSum >= 400) {
        long d = rageSum / 2;
        pay(d, fmt("Property damage, %d pieces", rage).c_str());
      }
      rage = 0;
      rageSum = 0;
    }
    for (auto &e : gEvents.last) {
      if (e.type == EV_PROP && e.who >= 0 && e.who < (int)W.props.size()) {
        const Prop &q = W.props[e.who];
        int k = q.kind;
        bool his = e.by == 0 || len2(flat(e.p - hero.p)) < 100;
        if (!his) continue;
        int n = k == PR_METER                                                        ? 3
                : k == PR_PHONE                                                      ? 4
                : k == PR_NEWSBOX || k == PR_NEWS2 || k == PR_NEWS3 || k == PR_NEWS4 ? 1
                : k == PR_TOLLARM || k == PR_GUMBALL                                 ? 2
                : k == PR_HOTDOG || k == PR_CART                                     ? 3
                                                                                     : 0;
        for (int i = 0; i < n && coins.size() < 60; i++)
          coins.push_back({q.p + vec3{0, .9f, 0}, vec3{r.r(-1.6f, 1.6f), r.r(2, 4), r.r(-1.6f, 1.6f)}, (long)r.i(6) + (k == PR_PHONE ? 4 : 2), 0});
        rage++;
        rageSum += 15 + 5 * std::min(rage, 20);
        rageT = 6;
      } else if (e.type == EV_WRECKED && e.by == 0) {
        rage++;
        rageSum += 200;
        rageT = 8;
      }
    }
  }
  // ---- the unique jumps ----
  static bool airborne() {
    if (hero.mode == PM_BOARD) return sk8.st == SK_AIR;
    if (!hero.riding() || hero.veh < 0) return false;
    const Vehicle &c = cars.v[hero.veh];
    for (int w = 0; w < 4; w++)
      if (c.contact[w]) return false;
    return hero.p.y > W.ground(hero.p.x, hero.p.z, hero.p.y + .5f).y + .25f;
  }
  void resetJump() {
    fly = armed = approach = -1;
    flyVeh = -2;  // -1 is the skateboard
    camOn = wasUp = false;
    armT = settleT = bounceT = 0;
    landT = -1;
  }
  void finishJump(const char *failure = nullptr) {
    if (failure)
      gDash.say(JUMPS[fly].name, failure, 0xff8a4a, 2.5f);
    else
      land();
    resetJump();
  }
  std::string jumpHint() const {
    int i = fly >= 0 ? fly : approach;
    if (i < 0) return {};
    const Jump &j = JUMPS[i];
    std::string goal = fmt("%.1f FT", j.required() * 3.28f);
    if (j.barge) goal += " ONTO BARGE";
    if (j.wet && flyVeh >= 0) goal += " OR SPLASH";
    return std::string(j.name) + "  " + (fly >= 0 ? fmt("%.1f / ", flyD * 3.28f) : "") + goal;
  }
  // Sweep only the approach, never pick up a second jump in mid-flight.
  void trackRamp(vec3 p, vec3 v, float dt) {
    armT -= dt;
    if (armT <= 0) armed = -1;
    approach = -1;
    vec3 h = flat(v), step = flat(p - previous);
    if (len(h) <= 4.5f) {
      armed = -1;
      return;
    }
    h = norm(h);
    float bestAhead = 1e9f;
    for (int i = 0; i < JUMP_N; ++i) {
      const Jump &j = JUMPS[i];
      vec3 delta = flat(j.p - p);
      if (len2(delta) > 48 * 48 || fabsf(j.p.y - p.y) > 8) continue;
      vec3 dir = yawDir(j.yaw);
      if (dot(h, dir) <= .72f) continue;
      float ahead = dot(delta, dir);
      if (ahead >= 0 && ahead < bestAhead && len(flat(delta - dir * ahead)) <= std::min(j.r, 5.f) &&
          dot(delta, h) > .9f * len(delta)) {
        approach = i;
        bestAhead = ahead;
      }
      float t = sat(dot(-delta, step) / std::max(.0001f, len2(step)));
      if (near2(j.p, p - (p - previous) * t, j.r, 6)) {
        armed = i;
        armT = .25f;
      }
    }
  }
  void flying(float dt) {
    const bool board = hero.mode == PM_BOARD;
    const Vehicle *car = hero.riding() && hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
    if (hero.dead || hero.busted || (!board && !car) || (car && (!car->on || car->wrecked || car->s().cls > VC_BICYCLE)) ||
        (board && sk8.st == SK_BAIL)) {
      if (fly >= 0) {
        const Vehicle *prevCar =
            flyVeh >= 0 && flyVeh < VEH_MAX && cars.v[flyVeh].on && cars.v[flyVeh].gen == flyGen ? &cars.v[flyVeh] : nullptr;
        if ((car && car->wrecked) || (prevCar && prevCar->wrecked)) return finishJump("VEHICLE WRECKED");
        if (!hero.dead && !hero.busted && !board && !car && flyVeh >= 0 && airT > .08f && landT < 0 &&
            (waterY(hero.p) >= hero.p.y - 1.5f || (prevCar && waterY(prevCar->p) >= prevCar->p.y - .5f))) {
          const Jump &j = JUMPS[fly];
          vec3 wp = prevCar ? prevCar->p : hero.p;
          flyD = len(flat(wp - from - rolled));
          touchTick = recd.count;
          return finishJump(j.wet ? nullptr : j.barge ? "LAND ON THE BARGE" : "LAND ON YOUR WHEELS");
        }
        return finishJump("RIDER DOWN");
      }
      resetJump();
      return;
    }
    int id = car ? hero.veh : -1;
    uint32_t gen = car ? car->gen : 0;
    const Bike *bike = hero.mode == PM_BIKE && car && gBikes[id].gen == gen ? &gBikes[id] : nullptr;
    vec3 p = board ? hero.p : bike ? bikePos(*car) : car->p;
    if (id != flyVeh || gen != flyGen || len2(p - previous) > 12 * 12) {
      if (fly >= 0) return finishJump("STAY WITH YOUR RIDE");
      resetJump();
      flyVeh = id;
      flyGen = gen;
      previous = p;
    }
    int wheels = 0;
    if (car)
      for (bool contact : car->contact) wheels += contact;
    // A charged BMX hop can retain both contact flags throughout BM_AIR.
    bool up = board ? sk8.st == SK_AIR : bike ? bike->mode == BM_AIR : wheels == 0;
    vec3 last = previous;
    if (fly < 0 && !wasUp) {
      vec3 velocity = car ? car->v : hero.v;
      trackRamp(p, velocity, dt);
      if (up && armed >= 0 && dot(norm(flat(velocity)), yawDir(JUMPS[armed].yaw)) > .72f) {
        fly = armed;
        from = previous;
        rolled = {};
        fly0 = recd.count;
        airT = flyD = settleT = bounceT = 0;
        landT = -1;
      }
    }
    previous = p;
    wasUp = up;
    if (up) approach = -1;
    if (fly < 0) return;
    const Jump &j = JUMPS[fly];
    if (car && airT > .08f && landT < 0 && (waterY(p) >= p.y || waterY(car->p) >= car->p.y)) {
      flyD = len(flat(p - from - rolled));
      touchTick = recd.count;
      finishJump(j.wet ? nullptr : j.barge ? "LAND ON THE BARGE" : "LAND ON YOUR WHEELS");
      return;
    }
    if (car && (car->driver != DR_PLAYER || (bike && bike->mode == BM_TUMBLE))) return finishJump("RIDER DOWN");
    if (car && car->up().y <= .3f &&
        (!up || p.y <= W.ground(p.x, p.z, p.y + .5f).y + car->s().cy + car->s().half.y + .4f))
      return finishJump("LAND ON YOUR WHEELS");
    if (landT >= 0 || settleT > 0) {
      if (!up || bounceT < .45f) {
        settleT += dt;
        if (settleT > 1.5f) return finishJump("LAND ON YOUR WHEELS");
      }
    }
    if (up) {
      if (landT >= 0) {
        // A wheel may skim a lip or rebound. Never include a grounded run in the distance.
        rolled += last - touchdown;
        landT = -1;
        bounceT = 0;
      }
      if (settleT > 0) {
        bounceT += dt;
        if (bounceT >= .45f && settleT < .15f) settleT = bounceT = 0;
      }
      airT += dt;
      flyD = len(flat(p - from - rolled));
      if (airT > 12) return finishJump("LAND ON YOUR WHEELS");
      if (airT > .28f && !camOn) {
        camOn = true;
        vec3 d = yawDir(j.yaw), sd{-d.z, 0, d.x};
        float best = -1;
        for (float q : {1.f, -1.f})
          for (float up_ : {2.5f, 7.f}) {
            vec3 e = from + d * (j.d * .7f + 6) + sd * (q * 13) + vec3{0, up_, 0}, o = from + d * (j.d * .4f) + vec3{0, 2, 0}, w = e - o;
            float L = len(w), t = W.ray(o, w / L, L);
            if (t > best) {
              best = t;
              camAt = o + w * ((std::max(1.f, t - .5f)) / L);
            }
          }
        float g = W.ground(camAt.x, camAt.z, camAt.y + 2).y;
        camAt.y = std::max(camAt.y, g + 1);
      }
      return;
    }
    if (landT < 0) {
      if (airT < .08f) {  // ignore suspension chatter without wiping the armed ramp grace window
        fly = -1;
        camOn = false;
        settleT = bounceT = 0;
        return;
      }
      touchdown = p;
      touchTick = recd.count;
      flyD = len(flat(p - from - rolled));
      landT = 0;
    }
    if (car && (wheels < (bike ? 1 : 2) || (bike && bike->mode != BM_ROLL))) {
      landT = 0;
      return;
    }
    landT += dt;
    if (landT < .25f) return;
    if (j.barge && (p.x < -782 || p.x > -702 || fabsf(p.z - 781) > 10))
      return finishJump("LAND ON THE BARGE");
    if (flyD < j.required())
      return finishJump(fmt("%.0f FT SHORT", std::max(1.f, ceilf((j.required() - flyD) * 3.28f))).c_str());
    finishJump();
  }
  void land() {
    const Jump &j = JUMPS[fly];
    sk8.last = TrickRec();
    sk8.last.valid = true;
    sk8.last.t0 = std::max(recd.oldest(), fly0 - 90);
    sk8.last.t1 = recd.count - 1;
    sk8.last.title = j.name;
    sk8.last.pts = (long)(flyD * 40);
    sk8.last.ev = {{fly0, 0}, {touchTick, 3}};
    if (!jump[fly]) {
      jump[fly] = true;
      jumps++;
      long d = 500 + 100 * jumps;
      hero.cash += d;
      earned += d;
      snd.play(SX_CASH, .7f);
      snd.play(SX_CHEER, .8f);
      gDash.say(fmt("%s  %d/%d", j.name, jumps, JUMP_N), fmt("%.0f ft, %.1f s in the air. $%s. Z: watch it again", flyD * 3.28f, airT, commas(d).c_str()),
                0xffd84a, 4.5f);
      if (jumps == JUMP_N) pay(15000, "Every jump in two states");
    } else
      gDash.say(j.name, fmt("%.0f ft, %.1f s", flyD * 3.28f, airT), 0xffd84a, 2);
  }

  // ---- the picture ----
  void draw(MB &b, const Snap &s, const View &v) {
    auto near_ = [&](vec3 p, float d) { return len2(p - v.eye) < d * d; };
    for (int i = 0; i < SPRAY_N; i++)
      if (near_(SPRAY[i].p, 260)) {
        mat4 X = mAt(SPRAY[i].p, SPRAY[i].yaw);
        R.inst(&booth, X);
        vec3 f = yawDir(SPRAY[i].yaw);
        if (near_(SPRAY[i].p, 90)) R.light(SPRAY[i].p + f * 1.f + vec3{0, 3.1f, 0}, {1.1f, 1.0f, .8f}, 8);
        float h = spray == i && !replay.on ? shutter() : 0;
        if (h > .01f) R.inst(&door, X * mTrans({0, 2.9f * (1 - h), 0}));
      }
    for (auto &q : STALL)
      if (near_(q.p, 160)) {
        R.inst(&stall, mAt(q.p, q.yaw - PI / 2));
      }
    if (near_(WANTED.p, 160)) R.inst(&board, mAt(WANTED.p, WANTED.yaw));
    if (near_(MOTORS.p, 90)) R.inst(&easel, mAt(MOTORS.p + vec3{0, 0, -1.3f}, MOTORS.yaw));
    for (auto &q : RAMPS)
      if (near_(q.p, 420)) R.inst(&ramp, mAt(q.p, q.yaw));
    for (int i = 0; i < Player::REFUGE_N; i++) {
      const auto &h = Player::refuges(false)[i];
      if (h.portal && near_(h.wall, 240)) {
        R.inst(&hospPortal, mAt(h.wall, h.faceYaw));
        if (near_(h.wall, 85)) R.light(h.wall + yawDir(h.faceYaw) * 1.4f + vec3{0, 2.9f, 0}, {1.05f, .96f, .92f}, 8);
      }
      const auto &pr = Player::refuges(true)[i];
      if (pr.portal && near_(pr.wall, 240)) {
        R.inst(&copPortal, mAt(pr.wall, pr.faceYaw));
        if (near_(pr.wall, 85)) R.light(pr.wall + yawDir(pr.faceYaw) * 2.1f + vec3{0, 2.8f, 0}, {.40f, .95f, .88f}, 8.5f);
      }
    }
    for (int i = 0; i < APOTH_N; i++)
      if (near_(APOTH[i].p, 220)) {
        R.inst(&apothPortal, mAt(APOTH[i].p, APOTH[i].yaw));
        if (near_(APOTH[i].p, 80)) R.light(APOTH[i].p + yawDir(APOTH[i].yaw) * 1.3f + vec3{0, 2.8f, 0}, {.72f, 1.0f, .78f}, 7.5f);
      }
    beacons.clear();
    if (replay.on) return;
    if (!player.gun[WP_BAT].n) player.makeGuns();
    auto item = [&](int kind, vec3 p, float t, bool lying) {
      float h = lying ? 1.02f : .85f + .07f * sinf(t * 2.2f);
      mat4 X = mTrans(p + vec3{0, h, 0}) * mYaw(lying ? 0 : t * 1.9f);
      vec3 c = rgb(PICK_COL[kind]);
      if ((kind >= PU_BAT && kind <= PU_LAUNCHER) || kind == PU_CHARGE) {
        int w = kind == PU_CHARGE ? WP_CHARGE : kind - PU_BAT + WP_BAT;
        mat4 G = w == WP_BAT ? mTrans({-.28f, 0, 0}) * mQuat(qaxis({0, 1, 0}, PI / 2))
               : w == WP_CHARGE ? mTrans({-.04f, 0, 0})
                                : mTrans({-.09f, -.08f, 0}) * mQuat(qaxis({1, 0, 0}, -PI / 2));
        R.inst(&player.gun[w], X * mScale(w == WP_LAUNCHER && lying ? .8f : w == WP_CHARGE ? 1.65f : 1.5f) * G);
      } else
        R.inst(&mesh[kind], X * mScale(kind == PU_TAPE ? 1.25f : 1.35f));
      if (lying) return;
      b.X = mTrans(p + vec3{0, .03f, 0});
      b.st = S(c, M_GLOW, .5f, .5f);
      for (int i = 0; i < 16; i++) {
        float a = TAU * i / 16, e = TAU * (i + 1) / 16;
        b.quad({cosf(e) * .42f, 0, sinf(e) * .42f}, {cosf(e) * .48f, 0, sinf(e) * .48f}, {cosf(a) * .48f, 0, sinf(a) * .48f},
               {cosf(a) * .42f, 0, sinf(a) * .42f});
      }
      b.X = mat4();
      if (near_(p, 40)) {
        Particle g{p + vec3{0, h, 0}, {0, .1f, 0}, 1, 1, .55f, .55f, c * 1.6f, .30f + .08f * sinf(t * 3), Fx::SPARK, 0, 0, Beacons::TAG};
        fx.ps.push_back(g);
      }
    };
    for (int i = 0; i < PICK_N; i++)
      if (back[i] <= 0 && near_(PICKS[i].p, 110) && (PICKS[i].kind != PU_BRIBE || hero.heat > 0 || near_(PICKS[i].p, 40)))
        item(PICKS[i].kind, onLand(PICKS[i].p), s.t + i, PICKS[i].price > 0);
    for (int i = 0; i < SECRET_TAPE_N; i++)
      if (!secretTape[i] && near_(SECRET_TAPES[i].p, 95) &&
          ((SECRET_TAPES[i].p.y < -6.f) == (hero.p.y < -6.f)) && fabsf(SECRET_TAPES[i].p.y - hero.p.y) < 48.f)
        item(PU_TAPE, SECRET_TAPES[i].snap ? onLand(SECRET_TAPES[i].p) : SECRET_TAPES[i].p, s.t * 1.4f + i, false);
    for (int i = 0; i < TAPE_N; i++)
      if (!tape[i] && near_(TAPES[i], 110)) item(PU_TAPE, onLand(TAPES[i]), s.t + i, false);
    for (auto &c : coins)
      if (near_(c.p, 60)) R.inst(&mesh[PU_CASH], mTrans(c.p) * mYaw(c.t * 2));
    beacons.draw(b, v, s.t);
  }
  // The panoramic house showcase and the television camera beside a unique jump.
  void film(View &v) const {
    if (dipT >= 0) v.fade *= 1 - dark();
    if (homeTour()) {
      homeTourView(tourHome, tourT, v);
      if (dipT >= 0) v.fade *= 1 - dark();
      return;
    }
    if (tourBack < .28f) v.fade *= sat(tourBack / .28f);
    if (!camOn || fly < 0) return;
    vec3 at = game_at();
    float d = len(at - camAt);
    v = View();
    v.eye = camAt;
    v.at = at;
    v.fov = clampf(9.f / std::max(4.f, d) * 1.6f, .35f, .95f);
  }
  static vec3 game_at() { return hero.p + vec3{0, .8f, 0}; }
};
static Places places;
