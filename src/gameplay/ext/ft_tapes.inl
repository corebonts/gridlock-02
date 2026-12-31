// ============================================================================
//  17e. LOST TAPES
//       The skate video Mina shot all summer, and the bonus reels that are
//       well hidden. A tape shows on the map once he has been near it.
// ============================================================================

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
static_assert(TAPE_N <= 64 && SECRET_TAPE_N <= 64, "a set has 64 places");

struct LostTapesSaved {
  uint64_t tapes = 0, secretTapes = 0, seenTapes = 0, seenSecretTapes = 0;  // a bit for each
  bool secretTape = false;                                                  // the first secret one, as old saves have it
  template <class V>
  void each(V &v) {
    v.set("tapes", tapes, TAPE_N);
    v.num("secret_tape", secretTape, 0, 1);
    v.set("secret_tapes", secretTapes, SECRET_TAPE_N);
    v.set("seen_tapes", seenTapes, TAPE_N);
    v.set("seen_secret_tapes", seenSecretTapes, SECRET_TAPE_N);
  }
  void mend() {
    if (secretTape) secretTapes |= 1ull;
    secretTape = (secretTapes & 1ull) != 0;
    seenTapes |= tapes;
    seenSecretTapes |= secretTapes;
  }
};
struct LostTapes : Feature, LostTapesSaved {
  using Saved = LostTapesSaved;
  static constexpr float TAPE_DISCOVER_R = 75.f;
  static constexpr float TAPE_DISCOVER_DY = 22.f;
  static constexpr float SECRET_DISCOVER_R = 65.f;
  static constexpr float SECRET_DISCOVER_DY = 14.f;
  int found() const { return __builtin_popcountll(tapes); }
  int secrets() const { return __builtin_popcountll(secretTapes); }

  void step(float, bool up, bool) {
    const float reach = hero.riding() ? 2.6f : 1.5f;
    for (int i = 0; i < SECRET_TAPE_N; i++) {
      if (secretTapes >> i & 1) continue;
      const vec3 raw = SECRET_TAPES[i].p;
      const float d2 = len2(flat(raw - hero.p));
      const bool near45 = d2 < 45.f * 45.f;
      vec3 p = (near45 && SECRET_TAPES[i].snap) ? onLand(raw) : raw;
      const bool sameLayer = (raw.y < -6.f) == (hero.p.y < -6.f);
      if (sameLayer && d2 <= SECRET_DISCOVER_R * SECRET_DISCOVER_R && fabsf(raw.y - hero.p.y) <= SECRET_DISCOVER_DY)
        seenSecretTapes |= (1ull << i);
      if (seenSecretTapes >> i & 1ull) gDash.blip(p, 0xffd24a, BI_SECRET_TAPE, false, "SECRET TAPE");
      if (near45 && up && near2(p, hero.p, reach + .25f, 2.6f)) {
        secretTapes |= 1ull << i;
        seenSecretTapes |= (1ull << i);
        places.pay(SECRET_TAPES[i].reward, "Secret tape");
        snd.play(SX_TAPE, .85f, 0, 1.38f);
        gDash.say("SECRET TAPE FOUND!", SECRET_TAPES[i].sub, 0xffd24a, 4.5f);
      }
    }
    for (int i = 0; i < TAPE_N; i++) {
      if (tapes >> i & 1) continue;
      const vec3 raw = TAPES[i];
      const float d2 = len2(flat(raw - hero.p));
      const bool near45 = d2 < 45.f * 45.f;
      vec3 p = near45 ? onLand(raw) : raw;
      const bool sameLayer = (raw.y < -6.f) == (hero.p.y < -6.f);
      if (sameLayer && d2 <= TAPE_DISCOVER_R * TAPE_DISCOVER_R && fabsf(raw.y - hero.p.y) <= TAPE_DISCOVER_DY)
        seenTapes |= (1ull << i);
      if (seenTapes >> i & 1ull) gDash.blip(p, PICK_COL[PU_TAPE], BI_TAPE, false, "LOST TAPE");
      if (near45 && up && near2(p, hero.p, reach + .2f, 2.6f)) {
        tapes |= 1ull << i;
        seenTapes |= (1ull << i);
        const int n = found();
        places.pay(50 + 5 * n);
        snd.play(SX_TAPE, .7f, 0, 1.3f);
        gDash.say(fmt("TAPE %d OF %d", n, TAPE_N),
                  n == TAPE_N ? "That is the whole video. Mina is crying. In a good way."
                  : n == 1    ? "Somebody lost the summer's skate video. All sixty-four reels of it."
                                  : "",
                  0xff5fa2, 3);
        if (n % 10 == 0) places.pay(1000 * (n / 10), "Ten more tapes back");
        if (n == TAPE_N) places.pay(20000, "The world premiere");
      }
    }
  }
  void draw(MB &b, const Snap &s, const View &v) const {
    if (replay.on) return;
    auto near_ = [&](vec3 p, float d) { return len2(p - v.eye) < d * d; };
    for (int i = 0; i < SECRET_TAPE_N; i++)
      if (!(secretTapes >> i & 1) && near_(SECRET_TAPES[i].p, 95) &&
          ((SECRET_TAPES[i].p.y < -6.f) == (hero.p.y < -6.f)) && fabsf(SECRET_TAPES[i].p.y - hero.p.y) < 48.f)
        places.item(b, v, PU_TAPE, SECRET_TAPES[i].snap ? onLand(SECRET_TAPES[i].p) : SECRET_TAPES[i].p, s.t * 1.4f + i, false);
    for (int i = 0; i < TAPE_N; i++)
      if (!(tapes >> i & 1) && near_(TAPES[i], 110)) places.item(b, v, PU_TAPE, onLand(TAPES[i]), s.t + i, false);
  }
  std::vector<FeatureStat> stats() const {
    return {{"Lost tapes", fmt("%d / %d", found(), TAPE_N), (float)found() / TAPE_N, 0xff5fa2, "SKATE TAPES"},
            {"Secret tapes", fmt("%d / %d", secrets(), SECRET_TAPE_N), (float)secrets() / SECRET_TAPE_N, 0xffd24a, "SECRET TAPES"}};
  }
};
SHARED LostTapes lostTapes;
