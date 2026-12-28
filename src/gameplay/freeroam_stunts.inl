// ============================================================================
//  17b. FREE-ROAM STUNTS & EXPLORATION
//       8 live NYPD Speed Traps, 25 "Lott Corp" Smash Boards (with progressive
//       Fast Travel discount down to FREE at 25/25), and live driving skill
//       chain triggers (100+ MPH Speeding, Oncoming Lane, Prop Wreckage).
// ============================================================================

static constexpr int SPEED_TRAP_N = 8;
static constexpr int SMASH_BOARD_N = 25;

static vec4 tLottBoard, tRadarSign;
static void paintFreeroamStunts() {
  tLottBoard = gAtlas.add(384, 192, [](Paint &p) {
    p.all(0xf5c518);
    // Top & bottom black hazard chevron bands
    p.fill(0x161618, 0, 0, 384, 24);
    p.fill(0x161618, 0, 168, 384, 24);
    for (int i = -1; i < 14; i++) {
      int x = i * 32;
      p.fill(0xf5c518, x, 2, 14, 20);
      p.fill(0xf5c518, x + 10, 170, 14, 20);
    }
    p.frame(0x141414, 6, 4);
    p.text("LOTT PARKING", F_IMPACT, 56, 192, 126, 0x141414, 344);
    p.fill(0xb3141b, 20, 62, 344, 38);
    p.text("NO FREE RIDES", F_COND, 30, 192, 79, 0xfdf6e0, 326);
    p.text("$500 FINE  *  LOTT CORP TOWING", F_HELV, 16, 192, 42, 0x141414, 344);
  });
  tRadarSign = gAtlas.add(256, 192, [](Paint &p) {
    p.all(0xf2efe6);
    p.frame(0x181c24, 6, 4);
    p.fill(0x173a8a, 8, 146, 240, 38);
    p.text("NYPD TRAFFIC", F_COND, 24, 128, 164, 0xf6f6f2, 224);
    p.text("SPEED MONITOR", F_IMPACT, 28, 128, 120, 0x181c24, 228);
    p.fill(0x15181e, 24, 30, 208, 68);
    p.frame(0x3a404a, 3, 24);
    p.text("88 MPH", F_VCR, 40, 128, 62, 0xf5a623, 190);
    p.text("RADAR ENFORCED", F_HELV, 13, 128, 16, 0x181c24, 220);
  });
}

struct SpeedTrap {
  const char *name;
  vec3 p;
  float yaw;    // road travel axis (rad; yawDir(yaw) points along road)
  float halfW;  // lateral half-width of trigger gate (m)
  float star[3];
  bool isTunnel;
  bool isBridge;
};

static const SpeedTrap SPEED_TRAPS[SPEED_TRAP_N] = {
    {"57TH ST BRIDGE",    {-870.f, 43.0f, BR_Z},         0.f,       12.5f, {80.f, 100.f, 120.f}, false, true},
    {"PALISADE TUNNEL",   {-775.f, TUN_Y, TUN_Z},        0.f,       14.0f, {85.f, 105.f, 125.f}, true,  false},
    {"12TH AVE STRAIGHT", {-440.f, 0.f, 570.f},          PI * .5f,  13.5f, {75.f, 95.f,  115.f}, false, false},
    {"EAST RIVER DRIVE",  {EDR_X,  0.f, -190.f},         PI * .5f,  9.0f,  {75.f, 95.f,  115.f}, false, false},
    {"PARK AVE STRAIGHT", {1144.f, 0.f, -266.f},         PI * .5f,  11.5f, {70.f, 90.f,  110.f}, false, false},
    {"BROADWAY RUN",      {538.56f, 0.f, 570.f},         1.3876f,   8.5f,  {65.f, 85.f,  105.f}, false, false},
    {"CASINO BLVD",       {-2018.f, NJ_Y, -1890.f},      0.f,       8.5f,  {75.f, 95.f,  115.f}, false, false},
    {"RIVER ROAD",        {RIVER_RD, NJ_LOW, -200.f},    PI * .5f,  8.5f,  {70.f, 90.f,  110.f}, false, false},
};

struct SmashBoard {
  const char *area;
  vec3 p;
  float yaw;
};

// 25 authentic Fall 2002 Lott Corp wooden/illuminated smash boards across Manhattan & NJ.
// Every coordinate sits on open ground (plazas, alleys, piers, parks, ramp aprons, yards).
static const SmashBoard SMASH_BOARDS[SMASH_BOARD_N] = {
    {"HELL'S KITCHEN LOT",     {-42.f,   1.f,   22.f},    0.f},
    {"WEST SIDE SPRAY LOT",    {-291.f,  1.f,   -44.f},   PI * .5f},
    {"CLINTON COURTYARD",      {-20.f,   1.f,   -174.f},  0.f},
    {"TIMES SQUARE PLAZA",     {422.f,   1.f,   76.f},    PI * .5f},
    {"BRYANT PARK LAWN",       {662.f,   1.f,   412.f},   0.f},
    {"HERALD SQUARE",          {598.f,   1.f,   988.f},   PI * .5f},
    {"PARK AVE PLAZA",         {1132.f,  1.f,   -955.f},  0.f},
    {"EAST 42ND RAMP",         {1882.f,  1.f,   380.f},   PI * .5f},
    {"HUDSON SHORT PIER",      {-676.f,  1.f,   8.f},     PI * .5f},
    {"HUDSON AIRFIELD PIER",   {-572.f,  1.f,   365.f},   PI * .5f},
    {"SOUTH HUDSON PIER",      {-554.f,  1.f,   828.f},   0.f},
    {"CENTRAL PARK WEST",      {415.f,   2.f,   -1045.f}, PI * .25f},
    {"CENTRAL PARK POND",      {594.f,   2.f,   -1020.f}, PI * .5f},
    {"CENTRAL PARK NORTH",     {536.f,   4.f,   -1245.f}, 0.f},
    {"UPPER WEST SIDE",        {-232.f,  1.f,   -1054.f}, PI * .5f},
    {"UPPER EAST ESPLANADE",   {1838.f,  4.f,   -1026.f}, 0.f},
    {"LANTERN DISTRICT",       {1144.f,  1.f,   1140.f},  0.f},
    {"BATTERY PROMENADE",      {616.f,   2.f,   1848.f},  0.f},
    {"57TH BRIDGE APPROACH",   {-440.f,  1.f,   -456.f},  0.f},
    {"PALISADE OVERLOOK",      {-1392.f, 41.f,  -548.f},  PI * .5f},
    {"BERGENLINE LOT",         {-1712.f, 41.f,  152.f},   0.f},
    {"NJ QUARRY FLOOR",        {-1698.f, 28.f,  560.f},   PI * .5f},
    {"NJ EXPORT YARD",         {-1246.f, 3.f,   590.f},   PI * .5f},
    {"SOUTH PORT WHARF",       {-1178.f, 3.f,   900.f},   PI * .5f},
    {"CASINO CITY STRIP",      {-1975.f, 41.f,  -1755.f}, 0.f},
};

struct FreeroamStunts {
  int speedStars[SPEED_TRAP_N] = {};
  float speedBest[SPEED_TRAP_N] = {};
  uint64_t boardsMask = 0;
  int boardsSmashed = 0;

  // Runtime tracking
  float trapCool[SPEED_TRAP_N] = {};
  float prevS[SPEED_TRAP_N] = {};
  bool hasPrev[SPEED_TRAP_N] = {};
  uint32_t prevVehGen = 0;
  float flashT[SPEED_TRAP_N] = {};

  // Live driving skill chains
  float speedChainT = 0.f, speedAwardCool = 0.f;
  float oncomingT = 0.f, oncomingAwardCool = 0.f;
  float wreckT = 0.f;
  int wreckCnt = 0;

  GpuMesh radarPost, radarTunnel, lottBoard;
  Rng rng{2002};

  void resetProgress() {
    for (int i = 0; i < SPEED_TRAP_N; i++) {
      speedStars[i] = 0;
      speedBest[i] = 0.f;
      trapCool[i] = 0.f;
      hasPrev[i] = false;
      flashT[i] = 0.f;
    }
    boardsMask = 0;
    boardsSmashed = 0;
    speedChainT = speedAwardCool = oncomingT = oncomingAwardCool = wreckT = 0.f;
    wreckCnt = 0;
  }

  int totalSpeedStars() const {
    int n = 0;
    for (int i = 0; i < SPEED_TRAP_N; i++) n += speedStars[i];
    return n;
  }
  static unsigned starCol(int stars) {
    return stars >= 3 ? 0xffd24a : stars == 2 ? 0xd8e2ec : stars == 1 ? 0xe89448 : 0x42b8ff;
  }
  bool boardDone(int i) const { return i >= 0 && i < SMASH_BOARD_N && ((boardsMask >> i) & 1ull) != 0; }
  int fastTravelCost() const { return std::max(0, 500 - 20 * boardsSmashed); }

  static float trapGroundY(int i) {
    const SpeedTrap &t = SPEED_TRAPS[i];
    if (t.isTunnel) return TUN_Y;
    if (t.isBridge) return bridgeY(t.p.x);
    return W.ground(t.p.x, t.p.z, t.p.y + 4.f).y;
  }
  static vec3 boardPos(int i) {
    const SmashBoard &sb = SMASH_BOARDS[i];
    vec3 p = sb.p;
    p.y = W.ground(p.x, p.z, p.y + 3.f).y;
    return p;
  }

  void init() {
    makeMeshes();
  }

  void makeMeshes() {
    Mesh m;
    MB b(&m);

    // 1) Roadside NYPD radar tripod + speed-monitor sign (faces +x toward oncoming lane)
    b.st = S(0x282c32, M_METAL, .45f, 0, .65f);
    // Tripod legs
    b.cyl({-.42f, 0, -.36f}, {0, 1.55f, 0}, .032f, .026f, 6, false);
    b.cyl({-.42f, 0,  .36f}, {0, 1.55f, 0}, .032f, .026f, 6, false);
    b.cyl({ .44f, 0,  0.f},  {0, 1.55f, 0}, .032f, .026f, 6, false);
    // Vertical mast
    b.cyl({0, 1.45f, 0}, {0, 2.95f, 0}, .042f, .042f, 8, false);
    // Sign backing box
    b.st = S(0x22262c, M_METAL, .45f, 0, .55f);
    b.box({0, 2.25f, 0}, {.07f, .52f, .64f});
    // Double-sided NYPD Speed Monitor sign
    b.st = S(0xffffff, M_SIGN, .38f, .24f, 1);
    b.quadUV({.076f, 1.75f,  .60f}, {.076f, 1.75f, -.60f}, {.076f, 2.75f, -.60f}, {.076f, 2.75f,  .60f}, tRadarSign);
    b.quadUV({-.076f, 1.75f, -.60f}, {-.076f, 1.75f,  .60f}, {-.076f, 2.75f,  .60f}, {-.076f, 2.75f, -.60f}, tRadarSign);
    // Top radar camera head & amber warning strobe domes
    b.st = S(0x1f242c, M_METAL, .42f, 0, .6f);
    b.box({0, 2.98f, 0}, {.18f, .15f, .22f});
    b.st = S(0xf5a824, M_GLOW, .35f, .72f);
    b.ball({0, 3.18f, -.12f}, {.07f, .08f, .07f}, 8, 6);
    b.ball({0, 3.18f,  .12f}, {.07f, .08f, .07f}, 8, 6);
    // White camera flash lens on front/back
    b.st = S(0xeef6ff, M_GLOW, .25f, .55f);
    b.box({.185f, 2.98f, 0}, {.015f, .08f, .11f});
    b.box({-.185f, 2.98f, 0}, {.015f, .08f, .11f});
    radarPost.upload(m);

    // 2) Compact wall/divider radar box for Palisade Tunnel bore
    m.clear();
    b.st = S(0x282c32, M_METAL, .45f, 0, .65f);
    b.box({0, 1.15f, 0}, {.14f, 1.15f, .14f});
    b.box({0, 2.55f, 0}, {.16f, .46f, .52f});
    b.st = S(0xffffff, M_SIGN, .38f, .35f, 1);
    b.quadUV({.165f, 2.12f,  .48f}, {.165f, 2.12f, -.48f}, {.165f, 2.98f, -.48f}, {.165f, 2.98f,  .48f}, tRadarSign);
    b.quadUV({-.165f, 2.12f, -.48f}, {-.165f, 2.12f,  .48f}, {-.165f, 2.98f,  .48f}, {-.165f, 2.98f, -.48f}, tRadarSign);
    b.st = S(0xf5a824, M_GLOW, .30f, .80f);
    b.ball({0, 3.10f, 0}, {.09f, .09f, .09f}, 8, 6);
    radarTunnel.upload(m);

    // 3) Lott Corp Wooden & Illuminated Smash Board (2.8m wide, 2.25m tall)
    m.clear();
    // Wooden support legs + angled rear struts
    b.st = S(0x6e5234, M_WOOD, .88f, 0, .6f);
    for (float s : {-1.f, 1.f}) {
      b.box({0, 1.12f, s * 1.16f}, {.06f, 1.12f, .06f});
      b.cyl({-.52f, 0, s * 1.16f}, {-.04f, 1.28f, s * 1.16f}, .038f, .038f, 6, false);
      b.cyl({ .52f, 0, s * 1.16f}, { .04f, 1.28f, s * 1.16f}, .038f, .038f, 6, false);
    }
    // Dark steel frame backing
    b.st = S(0x202226, M_METAL, .48f, 0, .5f);
    b.box({0, 1.38f, 0}, {.07f, .78f, 1.44f});
    // Crisp double-sided Lott Parking sign face
    b.st = S(0xffffff, M_SIGN, .36f, .22f, 1);
    b.quadUV({ .076f, .62f,  1.38f}, { .076f, .62f, -1.38f}, { .076f, 2.14f, -1.38f}, { .076f, 2.14f,  1.38f}, tLottBoard);
    b.quadUV({-.076f, .62f, -1.38f}, {-.076f, .62f,  1.38f}, {-.076f, 2.14f,  1.38f}, {-.076f, 2.14f, -1.38f}, tLottBoard);
    // Subtle Fall 2002 warm sodium rim bar + twin top work-lamps
    b.st = S(0xffc938, M_GLOW, .38f, .62f);
    b.box({0, 2.19f, 0}, {.09f, .04f, 1.46f});
    b.box({0, 1.38f, -1.46f}, {.09f, .80f, .035f});
    b.box({0, 1.38f,  1.46f}, {.09f, .80f, .035f});
    b.st = S(0x282c32, M_METAL, .45f, 0, .6f);
    for (float s : {-.72f, .72f}) {
      b.cyl({0, 2.20f, s}, {.28f, 2.34f, s}, .022f, .022f, 6, false);
      b.cyl({0, 2.20f, s}, {-.28f, 2.34f, s}, .022f, .022f, 6, false);
    }
    b.st = S(0xffe8a8, M_GLOW, .30f, .85f);
    for (float s : {-.72f, .72f}) {
      b.ball({ .28f, 2.32f, s}, {.06f, .05f, .06f}, 6, 5);
      b.ball({-.28f, 2.32f, s}, {.06f, .05f, .06f}, 6, 5);
    }
    lottBoard.upload(m);
  }

  // Trigger a speed trap at a measured speed in MPH (also callable directly in tests).
  void triggerSpeedTrap(int i, float mph) {
    if (i < 0 || i >= SPEED_TRAP_N || mph < 20.f) return;
    const SpeedTrap &t = SPEED_TRAPS[i];
    trapCool[i] = 5.0f;
    flashT[i] = 0.55f;

    const float gy = trapGroundY(i);
    const vec3 fwd = yawDir(t.yaw);
    const vec3 rt{-fwd.z, 0, fwd.x};
    const vec3 camPos = vec3{t.p.x, gy + 2.95f, t.p.z} + rt * (t.halfW + 1.15f);
    fx.burst(camPos, {0, .6f, 0}, 18, 4.5f, {1.f, .99f, .95f}, .45f, .16f, Fx::SPARK, 0.f, .32f);
    fx.burst(vec3{t.p.x, gy + 2.95f, t.p.z} - rt * (t.halfW + 1.15f), {0, .6f, 0}, 18, 4.5f, {1.f, .99f, .95f}, .45f, .16f, Fx::SPARK, 0.f, .32f);
    snd.play(SX_SHUTTER, .80f, 0, 1.05f);

    const int stars = mph >= t.star[2] ? 3 : mph >= t.star[1] ? 2 : mph >= t.star[0] ? 1 : 0;
    const bool newPB = mph > speedBest[i] + 0.05f;
    if (newPB) speedBest[i] = mph;

    static const long STAR_PAY[3] = {400, 900, 1800};
    long payout = 0;
    if (stars > speedStars[i]) {
      for (int s = speedStars[i]; s < stars; s++) payout += STAR_PAY[s];
      speedStars[i] = stars;
    }
    if (payout > 0) {
      places.pay(payout);
      snd.play(SX_STAR, .75f, 0, 1.15f);
    } else if (stars > 0) {
      snd.play(SX_BELL, .55f, 0, 1.15f);
    }

    const char *tier = stars == 3 ? "*** GOLD" : stars == 2 ? "** SILVER" : stars == 1 ? "* BRONZE" : "";
    std::string head = fmt("SPEED TRAP  -  %.0f MPH", mph);
    std::string sub = t.name;
    if (stars > 0) {
      sub += std::string("  -  ") + tier;
      if (stars < 3) sub += fmt("  (%.0f MPH for %s)", t.star[stars], stars == 1 ? "**" : "***");
      if (newPB) sub += "  -  NEW PB!";
      if (payout > 0) sub += "  +$" + commas(payout);
    } else {
      sub += fmt("  (need %.0f MPH for *)", t.star[0]);
      if (newPB) sub += "  -  NEW PB!";
    }
    unsigned col = starCol(stars);
    gDash.say(head, sub, col, 3.8f);

    if (hero.riding()) {
      sk8.trick("SPEED TRAP", 250.f + stars * 200.f);
      sk8.cb.timer = 3.2f;
    }
  }

  // Smash a Lott Corp board (also callable directly in tests).
  void smashBoard(int i, vec3 impactVel) {
    if (i < 0 || i >= SMASH_BOARD_N || boardDone(i)) return;
    boardsMask |= (1ull << i);
    boardsSmashed++;

    const vec3 bp = boardPos(i);
    vec3 dir = len2(flat(impactVel)) > 1.f ? norm(flat(impactVel)) : yawDir(SMASH_BOARDS[i].yaw);
    float spd = clampf(len(flat(impactVel)), 6.f, 26.f);

    for (int k = 0; k < 10; k++) {
      vec3 off{rng.r(-.9f, .9f), rng.r(.5f, 2.0f), rng.r(-.9f, .9f)};
      vec3 vel = dir * (spd * rng.r(.35f, .85f)) + vec3{rng.r(-3.f, 3.f), rng.r(2.2f, 6.5f), rng.r(-3.f, 3.f)};
      vec3 tint = (k % 3 == 0) ? rgb(0x6e5234) : rgb(0xf5c518);
      gDestruct.addRubble(DestructionMgr::RB_PLANK, bp + off, vel, rng.dir() * rng.r(5.f, 14.f), tint, rng.r(.75f, 1.25f));
    }
    fx.sparks(bp + vec3{0, 1.6f, 0}, dir * (spd * .4f) + vec3{0, 2.f, 0}, 18);
    fx.dust(bp + vec3{0, 1.2f, 0}, dir * (spd * .2f), .7f);
    snd.play(SX_CRASH, .75f, 0, rng.r(.95f, 1.12f));

    long totalPay = 500;
    bool milestone = (boardsSmashed % 5 == 0);
    if (milestone) totalPay += 2500;
    if (boardsSmashed == SMASH_BOARD_N) totalPay += 10000;
    places.pay(totalPay);

    const int ftCost = fastTravelCost();
    if (boardsSmashed == SMASH_BOARD_N) {
      snd.play(SX_CHEER, .85f);
      gDash.say("ALL 25 LOTT BOARDS SMASHED!", "Fast Travel is now FREE everywhere!  +$" + commas(totalPay), 0xffd24a, 5.0f);
    } else if (milestone) {
      snd.play(SX_STAR, .75f);
      gDash.say(fmt("SMASH BOARD %d/%d  -  BONUS!", boardsSmashed, SMASH_BOARD_N),
                fmt("+$%s  *  Fast Travel now $%d", commas(totalPay).c_str(), ftCost), 0xffd24a, 4.2f);
    } else {
      gDash.say(fmt("SMASH BOARD %d/%d", boardsSmashed, SMASH_BOARD_N),
                fmt("+$500  *  Fast Travel now %s", ftCost == 0 ? "FREE!" : ("$" + std::to_string(ftCost)).c_str()), 0xf5c518, 3.2f);
    }

    sk8.trick("SMASH BOARD", 350.f);
    sk8.cb.timer = 3.2f;
  }

  void step(float dt, bool freeroamActive) {
    for (int i = 0; i < SPEED_TRAP_N; i++) {
      trapCool[i] = std::max(0.f, trapCool[i] - dt);
      flashT[i] = std::max(0.f, flashT[i] - dt);
    }
    speedAwardCool = std::max(0.f, speedAwardCool - dt);
    oncomingAwardCool = std::max(0.f, oncomingAwardCool - dt);
    if (wreckT > 0.f) {
      wreckT -= dt;
      if (wreckT <= 0.f) wreckCnt = 0;
    }

    // Blips for City Map & radar (blue = 0*, bronze = 1*, silver = 2*, gold + check = 3*)
    for (int i = 0; i < SPEED_TRAP_N; i++) {
      const SpeedTrap &t = SPEED_TRAPS[i];
      const int stars = speedStars[i];
      gDash.blip(t.p, starCol(stars), BI_SPEED, false, t.name, stars >= 3);
    }
    for (int i = 0; i < SMASH_BOARD_N; i++) {
      const bool done = boardDone(i);
      const float d2 = len2(flat(SMASH_BOARDS[i].p - hero.p));
      if (!done || d2 < 240.f * 240.f)
        gDash.blip(SMASH_BOARDS[i].p, 0xf5c518, BI_BOARD, false, SMASH_BOARDS[i].area, done);
    }

    const bool alive = !hero.dead && !hero.busted && hero.mode != PM_RAGDOLL;
    if (!alive) return;

    // 1) Smash Boards (active in any mode: car, bike, skateboard, on-foot, paraglider)
    const float hitR = (hero.riding() && hero.veh >= 0) ? (cars.v[hero.veh].s().half.x + 1.45f) : 1.75f;
    for (int i = 0; i < SMASH_BOARD_N; i++) {
      if (boardDone(i)) continue;
      if (len2(flat(SMASH_BOARDS[i].p - hero.p)) > 40.f * 40.f) continue;
      vec3 bp = boardPos(i);
      if (len2(flat(hero.p - bp)) < hitR * hitR && hero.p.y >= bp.y - 1.2f && hero.p.y <= bp.y + 3.1f) {
        vec3 vel = (hero.riding() && hero.veh >= 0) ? cars.v[hero.veh].v : hero.v;
        smashBoard(i, vel);
      }
    }

    // 2) Speed Traps & Live Driving Skill Chains (cars & motorcycles in free-roam)
    const bool driving = hero.riding() && hero.veh >= 0 && cars.v[hero.veh].on &&
                         (cars.v[hero.veh].s().cls == VC_CAR || cars.v[hero.veh].s().cls == VC_MOTO);
    if (!driving) {
      prevVehGen = 0;
      for (int i = 0; i < SPEED_TRAP_N; i++) hasPrev[i] = false;
      speedChainT = oncomingT = 0.f;
      return;
    }
    const Vehicle &c = cars.v[hero.veh];
    if (c.gen != prevVehGen) {
      prevVehGen = c.gen;
      for (int i = 0; i < SPEED_TRAP_N; i++) hasPrev[i] = false;
    }

    const float mph = len(flat(c.v)) * 2.23694f;

    if (freeroamActive && !c.wrecked) {
      for (int i = 0; i < SPEED_TRAP_N; i++) {
        const SpeedTrap &t = SPEED_TRAPS[i];
        const vec3 d = flat(c.p - t.p);
        if (len2(d) > 120.f * 120.f) {
          hasPrev[i] = false;
          continue;
        }
        const vec3 fwd = yawDir(t.yaw);
        const vec3 rt{-fwd.z, 0, fwd.x};
        const float curS = dot(d, fwd);
        const float lat = fabsf(dot(d, rt));
        const float gy = trapGroundY(i);
        const bool crossed = hasPrev[i] && ((prevS[i] < 0.f && curS >= 0.f) || (prevS[i] > 0.f && curS <= 0.f));
        prevS[i] = curS;
        hasPrev[i] = true;
        if (crossed && trapCool[i] <= 0.f && lat <= t.halfW && fabsf(c.p.y - gy) < 4.8f && mph >= 20.f) {
          triggerSpeedTrap(i, mph);
        }
      }
    }

    // 3) Live Driving Skill Chain feeds (Speeding 100+ MPH, Oncoming Lane, Prop Wreckage)
    if (!c.wrecked && (c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3])) {
      if (mph >= 100.f) {
        speedChainT += dt;
        if (speedChainT >= 2.0f && speedAwardCool <= 0.f) {
          sk8.trick("SPEEDING 100+ MPH", 180.f);
          sk8.cb.timer = 3.2f;
          speedAwardCool = 3.0f;
          speedChainT = 0.f;
        }
      } else {
        speedChainT = std::max(0.f, speedChainT - dt * 2.f);
      }

      if (mph >= 45.f) {
        float ls = 0.f;
        int l = gMap.nearest(c.p, &ls, {0, 0, 0}, false, 6.5f);
        if (l >= 0) {
          vec3 ldir{0, 0, 0};
          gMap.at(l, ls, &ldir);
          if (dot(norm(flat(c.fwd())), norm(flat(ldir))) < -.65f) {
            oncomingT += dt;
            if (oncomingT >= 2.0f && oncomingAwardCool <= 0.f) {
              sk8.trick("ONCOMING", 220.f);
              sk8.cb.timer = 3.2f;
              oncomingAwardCool = 2.8f;
              oncomingT = 0.f;
            }
          } else {
            oncomingT = std::max(0.f, oncomingT - dt * 2.f);
          }
        }
      } else {
        oncomingT = 0.f;
      }
    }

    for (const auto &e : gEvents.last) {
      if (e.type == EV_PROP && e.by == DR_PLAYER && len2(flat(e.p - c.p)) < 16.f * 16.f) {
        wreckCnt++;
        wreckT = 2.6f;
        if (wreckCnt == 3 || (wreckCnt > 3 && wreckCnt % 3 == 0)) {
          sk8.trick(wreckCnt >= 6 ? "MEGA WRECKAGE" : "WRECKAGE", 140.f + std::min(wreckCnt, 12) * 20.f);
          sk8.cb.timer = 3.2f;
        }
      }
    }
  }

  void draw(MB &b, const View &v, float t) const {
    auto nearEye = [&](vec3 p, float d) { return len2(p - v.eye) < d * d; };

    // 1) NYPD Speed Trap roadside radar monitors & subtle road gate strip (within 180m)
    for (int i = 0; i < SPEED_TRAP_N; i++) {
      const SpeedTrap &st = SPEED_TRAPS[i];
      if (!nearEye(st.p, 180.f)) continue;
      const float gy = trapGroundY(i);
      const vec3 ctr{st.p.x, gy, st.p.z};
      const vec3 fwd = yawDir(st.yaw);
      const vec3 rt{-fwd.z, 0, fwd.x};

      if (st.isTunnel) {
        // Mount compact radar monitor on center divider wall between bores
        R.inst(&radarTunnel, mAt(ctr, st.yaw));
        if (nearEye(ctr, 70.f)) R.light(ctr + vec3{0, 3.1f, 0}, {1.0f, .82f, .45f}, 9.f);
      } else {
        const float sideOff = st.halfW + 1.15f;
        for (float s : {-1.f, 1.f}) {
          vec3 rp = ctr + rt * (s * sideOff);
          if (!st.isBridge) rp.y = W.ground(rp.x, rp.z, gy + 3.f).y;
          R.inst(&radarPost, mAt(rp, st.yaw));
          if (nearEye(rp, 75.f)) {
            const float fl = flashT[i] > 0.f ? 2.4f * (flashT[i] / .55f) : 0.f;
            R.light(rp + vec3{0, 3.1f, 0}, fl > 0.f ? vec3{1.f + fl, 1.f + fl, 1.f + fl} : vec3{1.f, .78f, .38f}, fl > 0.f ? 18.f : 7.f);
          }
        }
      }

      // Subtle dashed road gate line across the roadway, colored by best star tier
      const float beat = .55f + .25f * sinf(t * 4.f + i);
      const vec3 gateCol = rgb(starCol(speedStars[i]));
      b.X = mat4();
      b.st = S(gateCol, M_GLOW, .45f, .42f * beat);
      const float hw = st.isTunnel ? st.halfW - 1.0f : st.halfW - .4f;
      const int segs = 7;
      for (int k = 0; k < segs; k++) {
        float u0 = lerp(-hw, hw, (float)k / segs) + .35f;
        float u1 = lerp(-hw, hw, (float)(k + 1) / segs) - .35f;
        if (u1 <= u0) continue;
        vec3 p0 = ctr + rt * u0 - fwd * .26f + vec3{0, .045f, 0};
        vec3 p1 = ctr + rt * u1 - fwd * .26f + vec3{0, .045f, 0};
        vec3 p2 = ctr + rt * u1 + fwd * .26f + vec3{0, .045f, 0};
        vec3 p3 = ctr + rt * u0 + fwd * .26f + vec3{0, .045f, 0};
        b.quad(p0, p1, p2, p3);
      }
    }

    // 2) Intact "Lott Corp" Smash Boards (within 180m)
    for (int i = 0; i < SMASH_BOARD_N; i++) {
      if (boardDone(i)) continue;
      if (!nearEye(SMASH_BOARDS[i].p, 180.f)) continue;
      const vec3 bp = boardPos(i);
      R.inst(&lottBoard, mAt(bp, SMASH_BOARDS[i].yaw));
      if (nearEye(bp, 65.f)) R.light(bp + vec3{0, 2.3f, 0}, {1.05f, .86f, .42f}, 8.f);
    }
  }
};
static FreeroamStunts freeroam;
